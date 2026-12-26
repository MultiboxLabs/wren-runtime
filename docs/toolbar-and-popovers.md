# Toolbar, popovers, and prompts

Chromium owns dozens of toolbar indicators, bubbles, permission prompts, and toasts. In Wren Runtime you decide for each one whether to let Chromium draw its built-in native bubble anchored to your toolbar button, draw your own UI from Wren Runtime's stable data API, or suppress it.

## Bubble anchors

Whenever Chromium opens a bubble (page info, permission prompt, extension popup, bookmark editor, downloads bubble, find bar, zoom), it positions the bubble relative to a named anchor on the Browser.

Register anchors for your toolbar buttons so bubbles appear in the right place:

- **Native UI (AppKit / Win32):** Call `try browser.setAnchor(.location, to: addressBarView)` / `browser.set_anchor(BubbleAnchor::LOCATION, Some(native_view))?`.
- **HTML UI (WebView):** Mark elements with `<embed type="application/x-wren-anchor" name="location">` (on a web view created with `anchors: true`) and call `try browser.setAnchor(.location, in: webView, element: "location")`. See [HTML UI and web views](html-ui-and-web-views.md#anchoring-bubbles-to-html-elements).

Standard anchor names (`WREN_ANCHOR_*` in `WrenToolbar.h`):

| Anchor name | Used by |
| --- | --- |
| `location` | The site icon in your address field: page info, permission prompts, device choosers |
| `address-field` | Your whole address field: content-setting bubbles, the bookmark star, opening the page in an app, Chromium's find bar, and any feature below that does not have its own anchor set |
| `extensions` | Extensions menu, and popups of extensions without their own button |
| `extension:<id>` | That extension's popup and dialogs (falls back to `extensions`) |
| `passwords` | Saving and managing passwords |
| `addresses` | Saving addresses |
| `payments` | Saving cards and IBANs, and virtual cards |
| `translate` | Translate |
| `qr-code` | The page's QR code |
| `send-tab-to-self` | Sending the page to another device |
| `zoom` | Zoom |
| `cast` | Cast's dialog and device picker |
| `downloads` | Downloads bubble |
| `toast` | Chromium toasts |

An unknown name returns `.invalidArgument`.

Check `try browser.anchorState(anchor)` (reported by `.anchors`) to highlight a toolbar button while Chromium currently has a bubble attached to that anchor (`bubbleOpen`).

## Page actions and content-setting icons

Two toolbar icon lists appear inside Chrome's address bar for the active tab:

- **Page actions:** Read with `try browser.pageActions()` (reported by `.pageActions`): translate, open in an app, zoom, passwords, the bookmark star, Cast, and find. Render each visible action's icon with `browser.pageActionIconPNG(action, points:scale:)`, and trigger it with `try browser.clickPageAction(action)`.
- **Content-setting icons:** Read with `try browser.contentSettingIcons()` (reported by `.contentSettings`): blocked popups, cookies, notifications, camera/mic in use, MIDI, sensors, etc. Render with `browser.contentSettingIconPNG(setting, points:scale:)`, and open its bubble with `try browser.showContentSettingBubble(setting)`.

## Intercepting Chromium's 14 popovers (`on_popover`)

Before Chromium opens any toolbar popover, prompt, find bar, or toast, it calls your synchronous `popover(request)` callback:

**Swift**

```swift
delegate.popover = { request in
    switch request.kind {
    case .zoom, .toast:
        // Draw our own zoom popover and toast UI on the next turn of the event loop.
        DispatchQueue.main.async { showCustomPopover(request) }
        return .app
    default:
        // Let Chromium draw everything else natively.
        return .chromium
    }
}
```

**Rust**

```rust
// Inside `impl wren::App`:
fn popover(&self, mt: wren::MainThread, request: &wren::PopoverRequest) -> wren::PopoverAnswer {
    match request.kind {
        wren::PopoverKind::Zoom | wren::PopoverKind::Toast => {
            let req = request.clone();
            mt.later(move |mt| show_custom_popover(mt, req));
            wren::PopoverAnswer::App
        }
        _ => wren::PopoverAnswer::Chromium,
    }
}
```

Return values:

- `.chromium`: Chromium shows its own native bubble at the matching anchor.
- `.app`: Your app draws the UI. Call `try popover.close()` when the user dismisses it (Escape, clicking outside, Done). Watch `.popover` changes to detect when Chromium withdraws the popover (for example when switching tabs or navigating away).
- `.none`: Suppress the popover completely.

Check `request.trigger`: when it is `.automatic` (such as a save prompt, permission prompt, or toast), show your UI **without** stealing keyboard focus from the page.

> **Standalone dialogs always stay Chromium's:** Device choosers (WebUSB/Bluetooth/HID/Serial), passkey dialogs, HTTP Basic Auth, JavaScript `alert`/`confirm`/`prompt`, extension install/uninstall dialogs, and `<permission>` element prompts never call `on_popover`.

## All 14 popover kinds and their stable data APIs

Every popover kind has a stable state and action API in `WrenUI.h` and `WrenPrompts.h` so you can build completely custom UI without touching the unstable header:

| `PopoverKind` | Read state | Actions |
| --- | --- | --- |
| `.pageInfo` | `browser.site()` (security, origin, permissions, devices, cookies, reload flag) | `setSitePermission`, `forgetSiteDevice`, `siteAction` (settings, certificate, data, reload, etc.); trigger via `tab.showPageInfo()` |
| `.extensionsMenu` | `browser.extensionsSite()`, `browser.extensionsButton()` | `setExtensionsSiteSetting`, `setExtensionSiteAccess`, `setExtensionSiteAllowed`, `answerExtensionRequest`, `reloadForExtensions`, `grantRequestedSiteAccess` |
| `.zoom` | `browser.zoom()` (percent, default/can-zoom flags, extension ID) | `browser.zoom(page:_:)` (in, out, reset) |
| `.find` | `browser.findInfo()` (open state, match count, active match, query text) | `browser.find(page:_:)` (open, next, previous, end), `browser.setFindString(page:_:)` |
| `.bookmark` | `browser.pageBookmark()` (bookmarked state, folder, title, suggestions) | `movePageBookmark`, `setPageBookmarkTitle`, `removePageBookmark`, `editPageBookmark` |
| `.contentSetting` | `browser.contentSetting(setting)` (blocked items, value, allowed actions) | `setContentSettingValue`, `openContentSettingItem` |
| `.translate` | `popover.translate()` (languages, status, never-translate flags) | `setTranslateLanguages`, `translateAction` |
| `.passwords` | `popover.passwords()` (prompt kind, candidates, usernames) | `savePassword`, `updateSavedPassword`, `passwordsAction`, `revealPasswords`, `showPasswordDetails` |
| `.saveAddress` | `popover.addressState()` | `answerAddressPrompt` (save, no thanks, edit) |
| `.saveCard` | `popover.card()` (network, last 4 digits, expiration, name) | `saveCard`, `declineCard` |
| `.permission` | `popover.permissionPrompt()` (requested permissions, one-time option, quiet state) | `answerPermissionPrompt` (allow, allow this time, block, dismiss), `showFullPermissionPrompt` |
| `.downloads` | `profile.downloads()` / `request.download` (for single-download warning) | `download.perform(action)` |
| `.qrCode` | `request.url` + `WrenApp.qrCodePNG(text, points:scale:)` | Render QR PNG for any text (up to ~2,300 UTF-8 bytes) |
| `.toast` | `popover.toast()` + `popover.toastIconPNG(...)` | `pressToastButton`, `chooseToastMenuItem`; show your own via `browser.showToast(...)` |

### Reading page state outside popovers

Page-state APIs (`site`, `extensionsSite`, `zoom`, `findInfo`, `pageBookmark`, `contentSetting`) can be read at any time, even without an open popover, so you can surface them inline in your own toolbar or inspector panel. Always pass back the `page` (`PageToken`) you read; if the tab navigated or switched, the call safely returns `.stalePage`.

## The look of Chromium's dialogs and popovers

Chromium's built-in dialogs and popovers (including JavaScript `alert()` and `confirm()`, permission prompts, page info, password prompts, the certificate viewer, and the fullscreen exit toast) can use native platform styling instead of Chromium's default theme. Configure this once at startup:

**Swift**

```swift
startup.dialogLook = .platform
```

**Rust**

```rust
startup.dialog_look = DialogLook::Platform;
```

With `.platform` (`DialogLook::Platform`):

- Dialogs use the operating system's dialog background, the user's system accent color for the primary button, and neutral fills for secondary buttons in both light and dark mode. Accent colors update live if the user changes system settings while your app is running.
- Every dialog (including the certificate viewer) has rounded corners matching native macOS alerts and Windows 11 dialogs. The fullscreen exit bubble renders as a compact rounded rectangle.
- Windows High Contrast mode preserves Chromium's high-contrast colors.
- The default, `.chromium` (`DialogLook::Chromium`), keeps Chromium's standard styling.
- This option does not change `chrome://` pages (such as Settings) or custom popovers drawn by your app.

## Unstable UI text (`WrenUnstableUI.h`)

The stable headers intentionally omit Chrome's localized English/translated sentences (such as `"Connection is secure"`, `"example.com wants to"`, `"2.1/10 MB, 3 secs left"`) and Chrome-specific bubble layouts because Chromium redesigns and rewords them frequently.

If you want to reuse Chrome's localized strings or Chrome's exact bubble layouts in your custom UI, Wren Runtime exposes them in a separate **unstable** surface:

- **C:** `WrenUnstableUI.h` (`WREN_UNSTABLE_UI_VERSION`, `Wren_Copy*UIText`)
- **Swift:** Methods marked `"Unstable."` (`siteText`, `uiText`, `bookmarkFolderText`, etc.)
- **Rust:** `wren::unstable_ui`

Any Wren Runtime release, including minor releases, may change or remove symbols in `WrenUnstableUI.h` (bumping `WREN_UNSTABLE_UI_VERSION`). If you write your own copy or let Chromium draw the popovers, you never need the unstable surface. See [Compatibility](compatibility.md#stability-tiers).

## Header reference

- [`WrenToolbar.h`](../include/WrenToolbar.h)
- [`WrenUI.h`](../include/WrenUI.h)
- [`WrenPrompts.h`](../include/WrenPrompts.h)
- [`WrenUnstableUI.h`](../include/WrenUnstableUI.h)
