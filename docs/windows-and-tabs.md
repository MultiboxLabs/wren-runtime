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
| Move to a popup | `BrowserTab.moveToNewPopup(tab, origin:size:) { result in ... }` | `BrowserTab::move_to_new_popup(mt, tab, bounds, cb)` |
| Duplicate tab | `tab.duplicate(activate:)` | `tab.duplicate(activate)` |
| Pin / unpin | `tab.setPinned(true)` | `tab.set_pinned(true)` |
| Mute / unmute | `tab.setMuted(true)` | `tab.set_muted(true)` |
| Close (asks `beforeunload`) | `tab.close()` or `BrowserTab.close(tabs) { result in ... }` | `tab.close()` or `BrowserTab::close_all(&tabs, cb)` |
| Close without asking | `tab.closeWithoutAsking()` | `tab.close_without_asking()` |
| Discard (free its memory) | `tab.discard()` | `tab.discard()` |
| Terminate renderer | `tab.killRenderer()` | `tab.kill_renderer()` |
| Block page input | `tab.setIgnoresInput(true)` | `tab.set_ignores_input(true)` |

- **Popups to normal tabs:** `movePopupTab` moves a popup's page into a normal Browser without reloading, preserving history and `window.opener`. It returns a new `BrowserTab` ID (while keeping the same `persistentID`), and the popup Browser closes automatically. To move tabs into a brand-new Browser, use `BrowserTab.moveToNewBrowser` / `BrowserTab.movePopupTabToNewBrowser`.
- **Tabs to popups:** `moveToNewPopup` moves a tab from a normal Browser into a new popup Browser, and `movePopupTab` moves it back. The page stays live in both directions, preserving its history, `window.opener`, and DevTools. Each move assigns a new `BrowserTab` ID and view while keeping the same `persistentID`. Moving a tab to a popup removes it from any group or split and unpins it, so record its original position if you want to restore it later. Present the new popup from the completion callback; `browserOpened` does not fire for it.
- **Discarding tabs:** `tab.discard()` frees a background tab's memory while keeping its ID, title, favicon, and history; the tab reloads automatically when activated. Visible tabs cannot be discarded. Because discarding does not run `beforeunload`, check `alerts`, `media`, `devtools`, and `mayAskBeforeClose` in `TabState` before discarding a tab automatically.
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

Videos played in Picture-in-Picture open in their own floating window, just like in Chrome. You can opt into a platform-styled window instead of Chromium's default chrome at startup:

**Swift**

```swift
startup.pictureInPictureLook = .platform
```

**Rust**

```rust
startup.picture_in_picture_look = PictureInPictureLook::Platform;
```

With `.platform` (`PictureInPictureLook::Platform`):

- The window has rounded corners and hides the page's URL. Hovering over the video fades in native-style controls: return-to-tab, minimize, and close buttons in the corners; previous track, skip back 10 seconds, play/pause, skip forward 10 seconds, and next track in the center (showing whichever actions the page provides); and a bottom bar with elapsed/remaining time, a progress scrubber (or live indicator for live streams), mute, and captions.
- **macOS:** Controls use Liquid Glass styling. Dragging with two fingers on a trackpad moves the window and snaps it to the nearest screen corner (or the corner you flick toward) on release. Moving and clicking the window works even while your app is in the background without activating your app, matching macOS's native Picture-in-Picture window.
- **Windows:** Controls render as clean flat glyphs with circular hover backgrounds.
- Double-clicking the video returns to its source tab.
- The default, `.chromium` (`PictureInPictureLook::Chromium`), keeps Chromium's built-in Picture-in-Picture window.
- Document Picture-in-Picture windows (`.pictureInPicture`) are Browsers drawn by your app, so this setting does not affect them.

## Infobars

Chromium surfaces certain page and browser notices as infobars across the top of a tab, such as an extension debugging the browser (with a Cancel button that stops debugging), page info's reload prompt after changing a site setting, an active tab-sharing indicator, or a warning about an unsafe command-line flag. Wren Runtime does not draw these bars; instead, it exposes every active infobar as tab state with Chrome's localized wording so your app can draw and handle them itself.

- **Reading:** Call `tab.infoBars()` / `tab.info_bars()` to get the tab's infobars in Chrome's display order as `InfoBarState` values. Watch `.tab` changes where `tabFields` contains `.infobars` (`TabFields::INFOBARS`).
- **Fields:** Each `InfoBarState` provides `kind` (Chromium's stable string identifier such as `"ExtensionDevTools"` or `"PageInfo"`, with constants in `InfoBarKind` / `infobar_kind`), `priority`, `message` (runs of plain text and inline links), optional `title`, optional standalone `link` (with `beforeButtons` placement), `buttons` (label, role, style, enabled state, tooltip), `closeable`, and optional icon via `iconPNG(dark:points:scale:)` rendered in Chrome's light or dark infobar colors.
- **Priority queueing:** Chrome displays at most two critical, one normal, and one low-priority infobar at a time and holds the rest back. `queued` marks infobars Chrome would hide behind higher-priority ones (Chrome shows the hidden count on the last visible bar).
- **Global infobars:** Notices that apply browser-wide (such as extension debugging) appear on every tab across all Browsers. Each tab's copy has its own `InfoBar` handle, and all copies share the same non-zero `globalID` so you can deduplicate them per window. Pressing a button or closing any copy applies to all of them.
- **Actions:** `infobar.press(index)`, `followLink(_:)` (Command-click opens in a new tab), `followMessageLink(_:_:)`, and `close()` execute the same Chromium handlers as Chrome's bar. Most actions dismiss the infobar, while persistent notices (such as tab sharing) remain until the underlying activity stops.
- **Layout reference:** Chrome arranges an infobar left to right as icon, message, optional link (when `beforeButtons` is `true`), buttons (with the first styled prominently), trailing link, and close button. Tab-sharing messages include interactive chips (`linkStyle == .chip`) for the shared and sharing tabs, carrying the corresponding `BrowserTab` handle when the tab belongs to your app.

**Swift**

```swift
// In AppDelegate.changed(_:), for each change.
if change.kind == .tab, change.tabFields.contains(.infobars), let tab = change.tab {
    let bars = try tab.infoBars()
    for bar in bars where !bar.queued {
        let text = bar.message.map(\.text).joined()
        print(bar.kind, text, bar.buttons.map(\.label))
    }
    // Dismiss the first closeable infobar, like Chrome's close button.
    if let first = bars.first, first.closeable {
        try first.infobar.close()
    }
}
```

**Rust**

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
        // Dismiss the first closeable infobar, like Chrome's close button.
        if let Some(first) = bars.first().filter(|bar| bar.closeable) {
            first.infobar.close()?;
        }
    }
}
```

Page info's reload prompt appears in two stages. While your custom page-info popover is open, `SiteState.reloadNeeded` indicates that a site-setting change requires a reload. Once you close that popover (`Popover.close()`), Chromium adds Chrome's `"PageInfo"` infobar with a Reload button and resets `reloadNeeded` to `false`, matching Chrome's behavior.

Startup infobars raised by Chromium (such as unsafe command-line flags, missing Google API keys, or unavailable encryption) attach to the first Browser's tab once it loads a page. Filter by `kind` to hide any startup notices your app does not want to show.

## Tab screenshots

Capture a tab's page as PNG or JPEG asynchronously with `tab.capture(maxWidth:maxHeight:format:quality:ignorePolicy:)` / `tab.capture(...)`. Pass 0 for `maxWidth` and `maxHeight` to capture at the page's full resolution. Note: protected DRM video frames are blanked in screenshots.

For HTML UIs showing tabs in `<wren-view>`, prefer `<wren-view>.capture()` which stays on the GPU without encoding a PNG (see [Embedding tabs with `<wren-view>`](wren-view.md#capturing-snapshots-and-close-animations)).

## Tab pixels

Read raw pixels from a region of a tab's page when your app needs to sample page colors, such as tinting a toolbar to match the top of the page like Safari. Wren Runtime returns raw sRGB pixels and leaves color analysis to your app.

- **Region:** Coordinates are in points relative to the top-left corner of the tab's view, so the sampled area stays fixed on screen regardless of scrolling. The region is clamped to the view bounds: passing a large width such as 32767 tracks the full view width as the window resizes.
- **Output size:** Each output pixel is the average of the source pixels it covers. For example, sampling the top 6 points into a 16 by 2 output returns 32 averaged color samples along the top edge. Pass 0 for `outputWidth` or `outputHeight` to keep the region's native pixel resolution along that axis.
- **Pixel format:** Straight-alpha sRGB RGBA (4 bytes per pixel, alpha 255 for opaque pages), captured as Chromium rendered them for the display. Values may differ slightly from the page's CSS colors due to display color-space conversion.
- **Classic scroll bars:** When classic scroll bars are visible, the vertical scrollbar sits along the right edge of the view (with the thumb in the top-right corner when scrolled to the top). If your color logic compares the left and right edges of a row, exclude the rightmost 17 points by passing 0 for `outputWidth` and discarding those columns.

Use `tab.watchPixels(...)` (Swift) or `tab.watch_pixels(...)` (Rust) to observe a region continuously. Your callback receives an initial snapshot shortly after starting, then fires about one frame after the page paints a change inside the region. Idle pages and updates outside the region (such as a video playing below a header) incur no copy cost. Watching never forces a hidden tab to render. A watch survives navigations, crashes, and discards, and stops when you cancel it, release/drop the watch handle, or close the tab.

**Swift**

```swift
final class PageTop {
    // Keep the watch alive; releasing it stops updates.
    private var watch: PixelWatch?

    func follow(_ tab: BrowserTab) throws {
        watch = try tab.watchPixels(
            x: 0, y: 0, width: 32767, height: 6,
            outputWidth: 16, outputHeight: 2, ignorePolicy: true
        ) { pixels in
            let bytes = [UInt8](pixels.data)
            // First sample of the top row.
            let red = bytes[0], green = bytes[1], blue = bytes[2]
            print("top left is \(red), \(green), \(blue)")
        }
    }
}
```

**Rust**

```rust
// Keep the watch alive; dropping it stops updates.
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
        // First sample of the top row.
        let (red, green, blue) = (pixels.data[0], pixels.data[1], pixels.data[2]);
        println!("top left is {red}, {green}, {blue}");
    })
}
```

For a single snapshot, call `tab.readPixels(...)` / `tab.read_pixels(...)` with the same region and output-size options. By default, reading a hidden tab triggers a single off-screen draw without firing `visibilitychange`; pass `hiddenTab: .fail` (`hidden_tab: HiddenTab::Fail`) to fail immediately instead. Prefer `watchPixels` over repeated `readPixels` calls: every read forces a GPU copy, whereas a watch copies only when the region actually changes.

Keep region and output sizes small:

- Sampling a narrow strip (such as the top 6 points at 16 by 2) requires only a tiny GPU copy when that strip changes.
- Watching a full tab at native resolution copies megabytes on every painted frame. Limit `outputWidth`/`outputHeight` or cap frequency with `maxPerSecond` (`max_per_second`), and use `tab.capture(...)` for one-off screenshots.

Both reads and watches are blocked when the enterprise `DisableScreenshots` policy is active unless you set `ignorePolicy` (`ignore_policy`) to `true`. Set `ignorePolicy` only for internal UI effects like toolbar tinting, never for pixels your app saves or shares.

## DevTools

- Open DevTools for a tab with `tab.openDevTools(_:)` (`.left`, `.right`, `.bottom`, `.undocked`, or `.closed` to reopen in its last position), or close it with `tab.closeDevTools()`.
- **Docked DevTools** renders inside the tab's own view; Chromium manages the split between the page and DevTools automatically.
- **Undocked DevTools** opens a new Browser of type `.devtools` and arrives in `browserOpened`.
- **Popups:** Opening DevTools for a popup tab always opens an undocked window (matching Chrome), which stays undocked if the tab later moves to a normal Browser. Docked DevTools on a normal tab stays docked if you move that tab into a popup.
- **Programmatic access:** To send DevTools Protocol commands from code or connect tools like Puppeteer, see [DevTools Protocol](devtools-protocol.md).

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
