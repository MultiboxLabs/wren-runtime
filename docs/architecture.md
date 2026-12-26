# How a Wren Runtime app works

Wren Runtime embeds Chromium's browser process directly inside your native executable. Understanding a few core rules makes the rest of the API predictable and prevents the most common bugs.

## Process model and event loop

When you call `WrenApp.run` (Swift), `wren::run` (Rust), or `Wren_Main` (C), Chromium's browser process starts inside your own process:

- **Your code runs in the browser process.** Renderer, GPU, network, and utility processes still run as separate sandboxed child processes, just like in Chrome.
- **Wren Runtime owns the main event loop.** On macOS, `run` creates `NSApplication` and drives its event loop until the app quits. Do not call `NSApplicationMain` or use a SwiftUI `@main App`. You can still use SwiftUI anywhere inside your windows via `NSHostingView`.
- **Main thread only.** Call Wren Runtime APIs only on the main thread after `ready` fires (except `versionInfo`, `frameworkAPIVersion`, and `postToMainThread`). Every delegate callback and completion closure runs on the main thread.
- **Calling from background threads.** To send work from a worker thread or async runtime onto Chromium's main thread, use `WrenApp.postToMainThread` / `wren::post_to_main_thread` (or the delayed `after` variant). Posted work runs in order from the event loop; unrun items are dropped when the app quits.

**Swift**

```swift
try WrenApp.postToMainThread {
    // Runs on Chromium's main thread.
}

try WrenApp.postToMainThread(after: .milliseconds(250)) {
    // Runs after 250 ms.
}
```

**Rust**

```rust
wren::post_to_main_thread(|_mt| {
    // Runs on Chromium's main thread.
})?;

wren::post_to_main_thread_after(std::time::Duration::from_millis(250), |_mt| {
    // Runs after 250 ms.
})?;
```

## Profiles, Browsers, and tabs

Wren Runtime preserves Chromium's three-level hierarchy while leaving window creation entirely to you:

```text
Application (one process per userDataDirectory)
 └── Profile (cookies, history, bookmarks, extensions, passwords, downloads)
      ├── Off-the-record Profile (incognito, owned by its parent Profile)
      └── Browser (a tab strip: normal, popup, app, appPopup, devtools, or pictureInPicture)
           └── Tab (a single web page, navigation history, view, and optional DevTools)
```

- **Profile:** Holds all persistent user state on disk. You can open the startup Profile, create additional persistent Profiles, create temporary ephemeral Profiles, or open an off-the-record (incognito) Profile tied to an existing one.
- **Browser:** Holds an ordered list of tabs, tab groups, splits, omnibox state, and a side panel. In Chrome, one Browser always equals one window. In Wren Runtime, a Browser has no window of its own until you create one and attach the Browser to a view inside it. You can even host several Browsers in one window (see [Multiple Browsers in one window (workspaces)](windows-and-tabs.md#multiple-browsers-in-one-window-workspaces)).
- **Tab:** Holds a web page and its native view (`NSView` on macOS, `HWND` on Windows). Tabs live inside a Browser and can move between normal Browsers of the same Profile.
- **WebView:** A standalone Chromium page placed directly in your window that is not a tab (no tab strip, no Browser required). Used for HTML-based browser UI, sidebars, settings panels, or embedded web content.

## Nothing opens by itself

Unlike Chrome, Wren Runtime never opens windows automatically:

- Launching the app calls `ready` with no windows open.
- Clicking the macOS Dock icon calls `reopen(hasVisibleWindows:)`.
- Receiving a URL or file from the OS calls `openURLs(request:)`.
- Restoring the previous session happens only when you call `profile.restoreLastSession`.

The only time Chromium creates a Browser on its own is when a page or extension triggers one (such as `window.open`, an extension popup window, undocked DevTools, or session restore). Those always arrive in `browserOpened`, where you either show them in a window or close them.

## Handles, IDs, and lifetimes

Wren Runtime uses two kinds of references:

- **Reference-counted handles:** `Profile` and `Browser`. In Swift and Rust, these are managed automatically. Keeping a `Profile` handle keeps that Profile loaded; releasing your last handle to a Profile (with no open Browsers) unloads it. Note: a Profile that Chromium loaded on its own (such as the startup Profile) stays loaded until its first Browser opens.
- **Value IDs:** `BrowserTab`, `TabGroup`, `TabSplit`, `Download`, `Popover`, `ContextMenu`, `BookmarkID`, and `NavigationID` are lightweight integer IDs unique for the process lifetime. Holding an ID does not keep the underlying object alive. If the tab, download, or popover closes before you use the ID, the call fails cleanly with `.tabUnavailable`, `.downloadUnavailable`, `.popoverClosed`, `.contextMenuClosed`, or `.closed`.

In the C API, `WrenProfile*` and `WrenBrowser*` are retained and released manually with `Wren_Retain*` and `Wren_Release*`. See [The C API](c-api.md).

## State is change-driven, not mirrored

Wren Runtime does not push full state snapshots inside `changed` callbacks. Instead, Chromium is the source of truth:

1. Something changes inside Chromium.
2. Wren Runtime batches changes from the current turn of the event loop and calls `changed(changes)`. Each `Change` names what changed (for example `.tabs`, `.tab` with `tabFields`, `.omnibox`, `.downloads`, or `.bookmarks`) and which Browser, Profile, tab, or download it applies to.
3. Your app reads the current state with a snapshot call (`browser.tabs()`, `tab.info()`, `browser.omnibox()`, `profile.downloads()`, etc.) and updates its UI.

### First-read opt-in

Several subsystems do not emit change notifications until your app reads them at least once. This avoids building models and sending events for UI you never render.

| Subsystem | First read that enables notifications | Change kind emitted |
| --- | --- | --- |
| Location bar | `browser.location()` | `.location` |
| Page info / site state | `browser.site()` | `.site` |
| Extensions menu state | `browser.extensionsSite()` | `.extensionsSite` |
| Zoom | `browser.zoom()` | `.zoom` |
| The active page's bookmark | `browser.pageBookmark()` | `.bookmark` |
| Recently closed tabs | `browser.canReopenClosedTab` | `.closedTabs` |
| Downloads | `profile.downloads()` or `profile.downloadHistory()` | `.downloads`, `.download` |
| Download button | `browser.downloadButtonState()` | `.downloadButton` |
| Bookmarks | `profile.bookmarksState()` | `.bookmarks` |
| Installed extensions | `profile.extensions()` | `.extensions` |
| Default browser | `WrenApp.defaultBrowserState` or `WrenApp.setDefaultBrowser` | `.defaultBrowser` |
| Autofill state | `profile.autofillState()` | `.autofill` |
| Cookie settings | `profile.cookieSettings()` | `.cookieSettings` |
| Search engines | `profile.searchEngines()` | `.searchEngines` |
| Chromium commands | `browser.isChromiumCommandEnabled(...)` | `.chromiumCommands` |

Suggestions (`.omnibox`) arrive while a query you started with `browser.queryOmnibox(...)` runs.

## Callback rules: synchronous vs. event loop

Every callback runs on the main thread, but callbacks fall into two strict categories:

### 1. Event-loop callbacks (call anything)

These run cleanly from the event loop outside Chromium's internal call stack. You may call any Wren Runtime API from inside them:

- `ready`, `changed`, `browserOpened`, `browserClosed`
- `reopen`, `openURLs`, `willQuit`
- `focusLocationBar`, `menuCommand`, `windowRequest`, `updateCheckRequested`
- All async completion closures (`openProfile`, `createBrowser`, `close`, `cookies`, etc.)
- Scheme handlers, web-view page call handlers, and native messaging host handlers

### 2. Synchronous callbacks (decide and return)

These run _inside_ Chromium's own call stack while Chromium is waiting for your immediate answer:

- `popover`
- `fullscreen`
- `downloadsPrompt`
- `quitPrompt`
- `quitCommitted`
- `navigation`
- `openTab`
- `contextMenu`
- `shortcut`
- `key`

**Rules for synchronous callbacks:**

- You may read state, inspect the request, and return your decision.
- Do **not** mutate Profiles, Browsers, tabs, navigation, anchors, popovers, shortcuts, or fullscreen inside them; Wren Runtime refuses those calls with `.notAllowed` (`WREN_ERROR_NOT_ALLOWED`).
- Keep `shortcut` and `key` fast, because Chromium holds key delivery until they return.
- If your decision needs follow-up work (for example showing a window or opening a custom context menu), schedule it for the next turn of the event loop (`DispatchQueue.main.async` in Swift, `mt.later(...)` in Rust).

**Special case:** `profileExtensions` runs while a Profile is still loading (and may fire before `ready`). Modify the request's entries in place and make **no** Wren Runtime calls inside it.

## Expect stale tokens and races

Because web pages navigate asynchronously, an action triggered by a user click can arrive right after the page or suggestion list changed. Wren Runtime protects you with tokens:

- `PageToken` identifies a specific document in a Browser's active tab. Actions on site info, zoom, find, bookmarks, extensions site access, and content settings take the `PageToken` you read. If the tab switched or navigated in the meantime, the call returns `.stalePage` instead of acting on the wrong site.
- `OmniboxResult` identifies one generation of omnibox suggestions. Opening or deleting a suggestion takes that generation ID and returns `.staleResult` if newer suggestions arrived.
- **Popovers and context menus** can close while your UI is still visible. Calls on a closed popover or menu return `.popoverClosed` or `.contextMenuClosed`.

Treat these errors as normal race conditions: re-read the state and refresh your UI rather than crashing or showing an error alert.

## Closing and quitting are requests

Closing a tab, closing a Browser, or quitting the app does not happen instantaneously when you call the function:

- A page's `beforeunload` handler can show a confirmation dialog and cancel the close.
- Active downloads can trigger a cancel confirmation prompt (`downloadsPrompt`) when quitting or closing the last Browser of an incognito Profile.
- `browser.close` and `Browser.close([browsers])` return `.cancelled` in their completion closure if a page or download prompt stopped the close.
- Wait for `browserClosed`, `changed`, or `willQuit` rather than tearing down state immediately after calling `close()` or `quit()`.

## One process per data directory

Each `userDataDirectory` can only be opened by one running Wren Runtime process at a time. If a second instance of your app launches against the same directory:

- On macOS and Windows, Chromium forwards any launch URLs to the already-running process (arriving in `openURLs` on Windows; macOS delivers URLs through Apple Events).
- The second process's `run` returns `.alreadyRunning` (`WREN_EXIT_ALREADY_RUNNING`) immediately so it can exit cleanly.
