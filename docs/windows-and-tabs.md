# Windows and tabs

In Wren Runtime, your app owns every native window and draws the tab strip, while Chromium manages the tab model, web pages, popups, tab groups, split tabs, side panels, and DevTools.

## Creating and attaching a Browser

Create a normal Browser with `profile.createBrowser(url:)` (or `nil`/`None` for the New Tab page) or a popup Browser with `profile.createPopupBrowser(url:origin:size:)`. Then create a native window, attach the Browser to its content area, and insert the active tab's view:

**Swift**

```swift
browser.attach(to: contentArea)

if let view = browser.activeTab?.view {
    contentArea.addSubview(view)
    view.frame = contentArea.bounds
    view.autoresizingMask = [.width, .height]
    try? browser.activeTab?.focus()
}
```

**Rust**

```rust
browser.attach_to_view(content_native_view);

if let Some(tab) = browser.active_tab() {
    if let Some(view) = tab.view() {
        // Add `view` as a child of your content view (NSView on macOS, HWND on Windows)
        // and size it to fill the content area.
        let _ = tab.focus();
    }
}
```

### Native view embedding rules

- **One view per tab for its lifetime:** `tab.view` returns the same `NSView` (macOS) or `HWND` (Windows) until the tab closes.
- **Keep background tabs hidden or removed:** Chromium renders a tab only while its view is inside a visible window and neither it nor any ancestor is hidden. Remove or hide background tabs' views so Chromium can throttle background timers and save GPU memory.
- **Add before sizing:** Add a tab's view to its superview _before_ setting its frame. Sizing a detached background tab view first can leave it rendering at its previous size.
- **Round frames to whole points (macOS):** Fractional coordinates can leave a 1-pixel gap along the edge.
- **Never place a tab view inside a visual effect view:** In an `NSVisualEffectView`, AppKit vibrancy blends through the web page and washes out its colors. Keep visual effect views as siblings behind the tab view.
- **Active window styling:** Draw your window chrome as active based on `browser.isActive` (and `.active` changes), not your native window's key state alone. `browser.isActive` stays `true` while a Chromium bubble, sheet, or dialog is open over your window.
- **Browser-modal dialogs:** When `browser.hasModalDialog` is `true` (reported by `.modalDialog`), disable tab switching, new/close tab, and address-bar input for that Browser while keeping Quit and New Window working.

## Browsers Chromium opens

Chromium creates Browsers on its own for `window.open`, extension popups, undocked DevTools, and session restore. Every one arrives in `browserOpened(browser, type, opener)`:

| `BrowserType`        | Meaning                                          |
| -------------------- | ------------------------------------------------ |
| `.normal`            | A standard tabbed browser window                 |
| `.popup`             | A popup window opened by a page or extension     |
| `.app` / `.appPopup` | An app-style window or popup without a tab strip |
| `.devtools`          | An undocked DevTools window                      |
| `.pictureInPicture`  | A Document Picture-in-Picture window             |

When deciding how to style the window:

- Check `browser.windowFeatures` (`titleBar`, `locationBar`, `tabStrip`, `toolbar`, `bookmarkBar`) for the chrome Chrome gives that window type.
- Check `browser.requestedBounds` for the position and size requested by `window.open` (if any).
- Check `browser.requestedWindowState` (`normal`, `minimized`, `maximized`, `fullscreen`) for restored or extension-created windows.
- Check `opener` (the Browser of the tab that opened this Browser) to place popups near their parent window.
- If you do not want to show a Browser (for example in a single-window app), call `browser.close { _ in }` inside `browserOpened`.

### Window requests from pages and extensions

Handle `windowRequest(browser, request)` to respond when a page or extension asks to move, resize, minimize, maximize, or restore a Browser's window:

- `.frame(rect)`: Move and resize the window to `rect` (leave fullscreen first if needed).
- `.state(state)`: Minimize, maximize, restore (`.normal`, leaving fullscreen if needed), or enter fullscreen.

You can honor, clamp, or ignore any request; Chromium reads back the window's actual geometry afterward.

## Multiple Browsers in one window (workspaces)

Because a Browser is not tied 1:1 to an OS window, you can attach several Browsers (even from different Profiles) to the same window and switch between them like workspaces:

1. Attach every workspace's Browser to your window's content view with `browser.attach(to: contentView)`.
2. Mark inactive workspaces as backgrounded with `browser.isBackgrounded = true` / `browser.set_backgrounded(true)?`, and set the active workspace's to `false`. Marking a Browser backgrounded hides its Chromium overlay/dialogs, takes keyboard focus off its tabs, and keeps it from stealing activation when the window is key.
3. Watch `.foregroundRequest` in `changed` (read `browser.wantsForeground` / `browser.wants_foreground()`). Chromium sets this flag when a backgrounded workspace asks for user attention (such as a permission prompt, dialog, or opening a tab there). Either switch to that workspace and set `browser.isBackgrounded = false` / `browser.set_backgrounded(false)?`, or show a badge on the workspace switcher and clear it with `try browser.clearForegroundRequest()`.
4. When the user closes the window, close all attached Browsers in one atomic call using `Browser.close(allWorkspaceBrowsers) { result in ... }` / `Browser::close_all(&browsers, |res| ...)` so a single cancelled `beforeunload` keeps the whole window intact.

## Fullscreen

Pages enter fullscreen via the Fullscreen API (for example a video player), or the user enters window fullscreen via your window controls.

1. Handle `fullscreen(browser, entering)`. Return `true` if your app will transition the window into or out of fullscreen, or `false` to refuse. Because this is a synchronous callback, start the native window transition on the next turn of the event loop (`DispatchQueue.main.async` / `mt.later`).
2. Once the transition finishes (or fails), call `try browser.setFullscreen(isNowFullscreen)`. Also call `setFullscreen` whenever the user toggles native fullscreen directly via the macOS green button or menu.
3. Read `browser.fullscreenTab` (reported by `.fullscreen`) to know when a web page itself is fullscreen so you can hide your toolbar and tab strip.

## Managing tabs

### Reading tab state

- **Whole tab strip in one call:** `try browser.tabs()` returns a `Tabs` snapshot with `activeTab`, all `tabs` (`TabInfo` including state, title, URL, status text, persistent ID), all `groups`, and all `splits`.
- **Single tab snapshot:** `try tab.info()` reads one tab's state and strings in one call.
- **Incremental updates on large strips:** When `.tab` fires, check `change.tabFields` (bits for title, URL, loading progress, favicon, audio/muted, pinned, alerts, media, status, crashed, etc.; full list in `WrenTabs.h`) and read only what changed (`tab.title`, `tab.url`, `tab.faviconPNG`, `tab.state()`).

### Common tab operations

| Action | Swift | Rust |
| --- | --- | --- |
| Add tab | `browser.addTab(url:at:activate:)` | `browser.add_tab(url, index, activate)` |
| New Tab command | `browser.newTab()` | `browser.new_tab()` |
| Activate tab | `tab.activate()` | `tab.activate()` |
| Focus page | `tab.focus()` | `tab.focus()` |
| Move in Browser | `tab.move(to: index)` | `tab.move_to(index)` |
| Move across Browsers | `target.moveTabs(tabs, at:activate:)` | `target.move_tabs(&tabs, index, activate)` |
| Pop out / Show as Tab | `target.movePopupTab(popupTab, at:activate:)` | `target.move_popup_tab(popup_tab, index, activate)` |
| Duplicate tab | `tab.duplicate(activate:)` | `tab.duplicate(activate)` |
| Pin / unpin | `tab.setPinned(true)` | `tab.set_pinned(true)` |
| Mute / unmute | `tab.setMuted(true)` | `tab.set_muted(true)` |
| Close (asks `beforeunload`) | `tab.close()` or `BrowserTab.close(tabs) { result in ... }` | `tab.close()` or `BrowserTab::close_all(&tabs, cb)` |
| Close without asking | `tab.closeWithoutAsking()` | `tab.close_without_asking()` |
| Terminate renderer | `tab.killRenderer()` | `tab.kill_renderer()` |
| Block page input | `tab.setIgnoresInput(true)` | `tab.set_ignores_input(true)` |

- **Popups to normal tabs:** `movePopupTab` moves a popup's page into a normal Browser without reloading, preserving history and `window.opener`. It returns a new `BrowserTab` ID (while keeping the same `persistentID`), and the popup Browser closes automatically. To move tabs into a brand-new Browser, use `BrowserTab.moveToNewBrowser` / `BrowserTab.movePopupTabToNewBrowser`.
- **Idle and unloaded tabs:** `TabState.lastActiveMs` reports the last time a background tab was active (an active tab always reads the current time). `TabState.unloaded` is `true` while a restored or discarded tab has not loaded its page yet.

## Tab groups

Group related tabs with a title, color (`TabGroupColor`), and collapsed state:

- Create a group from one or more tabs: `BrowserTab.group(tabs)` / `BrowserTab::group(mt, &tabs)`.
- Add or remove tabs: `group.add(tabs)` / `BrowserTab.ungroup(tabs)`.
- Update appearance: `group.setVisuals(title:color:collapsed:)` / `group.set_visuals(title, color, collapsed)`.
- Move a whole group: `group.move(to: index)` / `group.move_to(index)`.
- Read group details: `group.info()` (reported by `.group` and `.tabs`).

## Split tabs

Display two tabs side by side inside one Browser, just like Chrome's split view:

- Create a split from two existing tabs: `first.split(with: second, layout: .sideBySide)`, then set its ratio with `split.setRatio(_:)`.
- Or trigger Chrome's New Split Tab flow (opens a picker beside the active tab): `browser.newSplitTab()`.
- Adjust an existing split: `split.setRatio(0.4, dragging: false)`, `split.swapTabs()`, `split.setLayout(.stacked)`, `split.move(to: index)`, or `split.unsplit()`.
- Watch `.split` and `.tabs` changes. While a split is active, show both tabs' views side by side at `split.ratio` (the fraction given to `first`).

## Side panels

Chromium and extensions can open a side panel (reading mode, bookmarks, reading list, history, or an extension's `chrome.sidePanel`):

- Embed `browser.sidePanelView` beside your tab area whenever `browser.sidePanel().open` is `true` (reported by `.sidePanel`).
- Read `sidePanel.id`, `sidePanel.title`, `sidePanel.width`, `sidePanel.defaultWidth`, `sidePanel.rightAligned`, and `sidePanel.tab`.
- Open a panel by ID with `browser.showSidePanel(id)`, close it with `browser.closeSidePanel()`, and persist user drag-resizing with `browser.setSidePanelWidth(width)` (minimum 360 points).

If your UI is written in HTML, you can embed the side panel directly with `<wren-view data-id="sidepanel-<browser.id>">` (see [Embedding tabs with `<wren-view>`](wren-view.md)).

## Tab media controls and metadata

When a tab plays audio or video, `TabState.media` reports playback state (`playing`, `paused`, `durationMs`, `positionMs`, available `actions`).

- Read metadata with `tab.text(...)` (media title, artist, album, source) and album artwork with `tab.mediaArtworkPNG` (updates emit `.tab` with `tabFields` containing `.media` or `.mediaMetadata`).
- Control playback with `tab.controlMedia(_:)` (play, pause, previous/next track, stop, or enter/exit Picture-in-Picture), or seek with `tab.seekMedia(to:)`.

### The look of a video's Picture-in-Picture window

A page's video in Picture in Picture plays in a window of its own, as in Chrome. It can take the platform's look instead of Chromium's. Set it once at startup:

**Swift**

```swift
startup.pictureInPictureLook = .platform
```

**Rust**

```rust
startup.picture_in_picture_look = PictureInPictureLook::Platform;
```

- The window has rounded corners. While the pointer is over it, its controls fade in over the video, laid out as the system's own player lays them out: back to the tab, minimize and close in the corners; previous track, back 10 seconds, play, forward 10 seconds and next track in the middle, those the page offers; and a bar with the elapsed and remaining time, a slim progress track (a live bar for a live stream), mute and captions.
- On macOS the controls are Liquid Glass. Two fingers on the trackpad move the window, and when they lift it springs into a corner of the screen: the nearest one, or the one a flick throws it towards. This works while your app is in the background too, and clicking the window doesn't bring your app to the front, as with the system's own Picture in Picture.
- On Windows the controls are plain glyphs, with a circle under the pointer.
- A double-click on the video goes back to its tab. The page's address doesn't show in the window.
- The default, `.chromium` (`PictureInPictureLook::Chromium`), keeps Chromium's window.
- A Document Picture-in-Picture window is a Browser your app draws (`.pictureInPicture`), so this doesn't change it.

## Infobars

Chromium shows some messages as an infobar across the top of a tab, such as an extension saying it started debugging the browser (its Cancel ends the debugging), page info's offer to reload after a site setting changed, a page sharing a tab, or a warning about an unsafe command-line flag. Chrome draws these bars itself. Wren Runtime draws nothing: it passes on every infobar Chromium raises as state of its tab, with Chrome's wording, and your app draws and acts on them.

- **Reading:** `tab.infoBars()` / `tab.info_bars()` returns the tab's infobars in Chrome's order, as `InfoBarState` values. A `.tab` change whose fields contain `.infobars` (`TabFields::INFOBARS`) says they changed.
- **What each has:** its `kind` (Chromium's name, such as `"ExtensionDevTools"` or `"PageInfo"`, with constants in `InfoBarKind` / `infobar_kind`), its `priority`, the `message` as runs of text and links, a `title`, its own `link` and whether it goes before the buttons, its `buttons` (label, role, style, enabled, tooltip), whether it is `closeable`, and whether it has an icon (`iconPNG(dark:points:scale:)`, in Chrome's colours for a light or a dark bar).
- **Chrome's queue:** Chrome shows at most two critical infobars, one normal and one low at a time, and holds the rest back. `queued` says which ones it would hold back; Chrome shows how many wait as a count on the last bar.
- **Every tab at once:** an infobar like an extension's debugging has a copy in every tab of every Browser. Each copy has its own handle, and all of them share one nonzero `globalID`, so you can show it once per window. Using or closing any copy acts on all of them.
- **Acting:** `infobar.press(index)`, `followLink(_:)` (a Command-click opens it in a new tab), `followMessageLink(_:_:)` for a link inside the message, and `close()` do what Chrome's bar does, through the same Chromium code. Most close the infobar; some stay, such as tab sharing's, which goes when the sharing stops.
- **Laying them out:** Chrome draws the icon, the message, the link if it goes before the buttons, the buttons with the first one prominent, then the link at the end, and a close button. A tab sharing message names the shared and the sharing tab as chips (`linkStyle` `.chip`) that switch to that tab, and each chip carries the tab's `BrowserTab` when the tab is one of yours.

```swift
// In AppDelegate.changed(_:), for each change.
if change.kind == .tab, change.tabFields.contains(.infobars), let tab = change.tab {
    let bars = try tab.infoBars()
    for bar in bars where !bar.queued {
        let text = bar.message.map(\.text).joined()
        print(bar.kind, text, bar.buttons.map(\.label))
    }
    // Closing the first one, as Chrome's close button does.
    if let first = bars.first, first.closeable {
        try first.infobar.close()
    }
}
```

```rust
// In App::changed, for each change.
if change.kind == ChangeKind::Tab && change.tab_fields.contains(TabFields::INFOBARS) {
    if let Some(tab) = change.tab {
        let bars = tab.info_bars()?;
        for bar in bars.iter().filter(|bar| !bar.queued) {
            let text: String = bar.message.iter().map(|part| part.text.as_str()).collect();
            let labels: Vec<&str> = bar.buttons.iter().map(|button| button.label.as_str()).collect();
            println!("{} {text} {labels:?}", bar.kind);
        }
        // Closing the first one, as Chrome's close button does.
        if let Some(first) = bars.first().filter(|bar| bar.closeable) {
            first.infobar.close()?;
        }
    }
}
```

Page info's offer to reload comes in two forms. While your own page info is open, `SiteState.reloadNeeded` says a change applies only once the page reloads. When your page info closes (`Popover.close()`), the tab gets Chrome's `"PageInfo"` infobar with its Reload button, and `reloadNeeded` goes back to `false`, as Chrome's own page info does when it closes.

The infobars Chrome raises as it starts (a command-line flag that weakens security, missing Google API keys, encryption that is unavailable) come on the first Browser's tab once it has a page. Filter any by `kind` that your app doesn't want to show.

## Tab screenshots

Capture a tab's page as PNG or JPEG asynchronously with `tab.capture(maxWidth:maxHeight:format:quality:ignorePolicy:)` / `tab.capture(...)`. Pass 0 for `maxWidth` and `maxHeight` to capture at the page's full resolution. Note: protected DRM video frames are blanked in screenshots.

For HTML UIs showing tabs in `<wren-view>`, prefer `<wren-view>.capture()` which stays on the GPU without encoding a PNG (see [Embedding tabs with `<wren-view>`](wren-view.md#capturing-snapshots-and-close-animations)).

## Tab pixels

Read the raw pixels of a region of a tab's page when your app decides something from them, such as tinting its toolbar to match the top of the page, as Safari does. Wren Runtime hands you sRGB pixels and decides nothing about colour.

- **The region** is in points of the tab's view, from its top left, so it stays on the same part of the screen however the page scrolls. It is clamped to the view: a width such as 32767 follows the view's width as the window resizes.
- **The output size** gives evenly spaced samples, each the average of the pixels it covers: 16 by 2 of the top 6 points is 32 colours across the page's top edge. Pass 0 for the region's own pixels in that direction.
- **Pixels** are RGBA, 4 bytes each, with straight alpha (an opaque page reads alpha 255), as Chromium drew them for the display. They can differ from the page's CSS colours by a few levels.
- **The page's scroll bar is part of its pixels.** With classic scroll bars, the bar is drawn at the right edge of the view, and a page at its top has the thumb in the top-right corner. If your rule compares the row's ends, leave out the right 17 points: read the region's own pixels across (0 for the output width) and drop that many columns.

Watch a region with `tab.watchPixels(...)` (Swift) or `tab.watch_pixels(...)` (Rust). Your handler gets the current pixels soon after the call, then new ones about a frame after the page draws something inside the region that changes them. An idle page costs nothing, and so does a page that changes only outside the region, such as a video playing below the header. A watch never makes a page draw: while its tab is hidden it is quiet. It survives navigations, crashes and discards, and ends when you stop it, release it (Swift) or drop it (Rust), or when its tab closes.

**Swift**

```swift
final class PageTop {
    // The watch ends when released.
    private var watch: PixelWatch?

    func follow(_ tab: BrowserTab) throws {
        watch = try tab.watchPixels(
            x: 0, y: 0, width: 32767, height: 6,
            outputWidth: 16, outputHeight: 2, ignorePolicy: true
        ) { pixels in
            let bytes = [UInt8](pixels.data)
            // The first sample of the top row.
            let red = bytes[0], green = bytes[1], blue = bytes[2]
            print("top left is \(red), \(green), \(blue)")
        }
    }
}
```

**Rust**

```rust
// Keep the watch: it ends when dropped.
fn watch_top(tab: wren::BrowserTab) -> Result<wren::PixelWatch, wren::Error> {
    let options = wren::PixelWatchOptions {
        width: 32767.0,
        height: 6.0,
        output_width: 16,
        output_height: 2,
        ignore_policy: true,
        ..Default::default()
    };
    tab.watch_pixels(&options, |pixels| {
        // The first sample of the top row.
        let (red, green, blue) = (pixels.data[0], pixels.data[1], pixels.data[2]);
        println!("top left is {red}, {green}, {blue}");
    })
}
```

Read a region once with `tab.readPixels(...)` / `tab.read_pixels(...)`, which takes the same region and output size. A hidden tab's page draws once first, without being told it is shown, unless you pass `hiddenTab: .fail` (Swift) or set `hidden_tab: HiddenTab::Fail` (Rust), which fails at once instead. For anything you read more than once, watch instead: each read costs a copy, while a watch only copies when the region changes.

Mind the cost of large regions:

- A small region, such as a header's top 6 points at 16 by 2, costs one tiny GPU copy for each frame the page draws inside it.
- A whole-tab watch at full size copies megabytes for every frame the page draws, so give it a small output size or a `maxPerSecond` / `max_per_second`, and use `tab.capture(...)` for single pictures.

Both reads and watches are refused under the enterprise `DisableScreenshots` policy unless you set `ignorePolicy` / `ignore_policy`. Set it only for pixels that stay in your app's own UI, such as a tint, never for pixels you share or save.

## DevTools

- Open DevTools for a tab with `tab.openDevTools(_:)` (`.left`, `.right`, `.bottom`, `.undocked`, or `.closed` to reopen in its last position), or close it with `tab.closeDevTools()`.
- **Docked DevTools** renders inside the tab's own view; Chromium manages the split between the page and DevTools automatically.
- **Undocked DevTools** opens a new Browser of type `.devtools` and arrives in `browserOpened`.

## User agent

Wren Runtime lets you configure the `User-Agent` header, `navigator.userAgent`, and User-Agent Client Hints (`Sec-CH-UA*`) at three levels, evaluated from most specific to most general when a top-level navigation starts:

1. **Per-tab override:** `try tab.setUserAgent(agent)` (pass `nil`/`None` to clear). Applies from the tab's next navigation or `reload()` and persists across discards, but does not copy to duplicates, popups, or restored sessions.
2. **Per-site rules:** `try WrenApp.setUserAgentRules(rules)` / `mt.set_user_agent_rules(&rules)?`. Applies across all Profiles to `http` and `https` pages. Each `UserAgentRule` matches a lowercase domain and all its subdomains (longest matching domain wins; IP addresses match only themselves).
3. **App-wide default:** `Startup.userAgent` (set at launch before processes start). Shared and service workers always use this default.

Start from Chromium's own default using `WrenApp.defaultUserAgent()` / `mt.default_user_agent()`. Choose how Client Hints behave with `UserAgent.clientHints`:

- `.default`: Send Chromium's built-in Client Hints.
- `.none`: Omit Client Hints (useful when mimicking a non-Chromium browser such as Safari).
- `.custom`: Send custom `brands`, `platform`, `platformVersion`, `architecture`, `bitness`, `model`, and `mobile` values.

**Swift**

```swift
let safariUA = UserAgent(
    "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.0 Safari/605.1.15",
    clientHints: .none
)
try WrenApp.setUserAgentRules([
    UserAgentRule("example.com", safariUA)
])
```

**Rust**

```rust
let safari_ua = wren::UserAgent::new(
    "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.0 Safari/605.1.15",
    wren::ClientHints::None,
);
mt.set_user_agent_rules(&[wren::UserAgentRule {
    domain: "example.com".into(),
    user_agent: safari_ua,
}])?;
```

## Header reference

- [`WrenBrowser.h`](../include/WrenBrowser.h)
- [`WrenTabs.h`](../include/WrenTabs.h)
- [`WrenSplitTabs.h`](../include/WrenSplitTabs.h)
- [`WrenCapture.h`](../include/WrenCapture.h)
- [`WrenInfoBars.h`](../include/WrenInfoBars.h)
- [`WrenUserAgent.h`](../include/WrenUserAgent.h)
