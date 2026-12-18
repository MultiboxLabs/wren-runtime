# Wren Runtime 0.8.0

- **Chromium:** 159.0.8154.59 -> 159.0.8154.113
- **API versions:** `WREN_API_VERSION` 108, `WREN_UNSTABLE_UI_VERSION` 6
- **Targets:** macOS 13+ on Apple silicon (`mac-arm64`) and Intel (`mac-x64`), Windows 10+ on x64 (`windows-x64`)
- **Rust SDK:** Rust 1.85+

This release adds Intel Mac and Windows support, redesigns the C API and both SDKs around single-call snapshots, and adds infobars drawn by your app, page colour sampling, iCloud Keychain passkeys, and a system look for dialogs and Picture in Picture.

## What's new

- **Intel Mac support (Experimental):** A `mac-x64` package for Intel Macs; `wren install --arch x64` installs it beside the Apple silicon package, so one project builds for both.
- **Windows support:** A `windows-x64` package for Windows 10+ on x64, with the C API and Rust SDK; `install.ps1` installs `wren`, and `wren bundle --dll` makes your app's folder with its icon and version information, Authenticode-signed if you ask.
- **Infobars drawn by your app:** Read every infobar Chromium raises in a tab (`WrenInfoBars.h`) and draw it yourself, then press its buttons, follow its links, or close it.
- **Page colour sampling:** `Wren_WatchTabPixels` (`WrenCapture.h`) reports the colours of a region of a page whenever they change, and `Wren_ReadTabPixels` reads them once, so your UI can match the page.
- **iCloud Keychain passkeys (macOS):** With Apple's browser passkey entitlement, pages use iCloud Keychain passkeys through macOS's own sheet over your window.
- **Sign in with Apple (macOS, Experimental):** `WrenStartup.sign_in_with_apple` sends a page's Sign in with Apple to Apple's sheet.
- **System look for dialogs and popovers:** `WrenStartup.dialog_look` gives Chromium's dialogs and popovers the system's background, the user's accent colour, and rounded corners, on macOS and Windows.
- **System look for Picture in Picture:** `WrenStartup.picture_in_picture_look` gives a page's video window rounded corners and controls laid out like the system player's, with Liquid Glass on macOS.
- **Dolby audio decoding:** AC-3 and E-AC-3 (Dolby Atmos) audio, decoded by the platform on macOS and Windows.

## Breaking changes

See `docs/compatibility.md` for every renamed and replaced call, in C, Swift, and Rust.

- Multi-field and list getters are replaced by single-call `Wren_Copy*` snapshots freed with `Wren_Free` (tabs, omnibox, profiles, side panel, downloads, extensions, bookmarks, popovers, context menus, shortcuts); the Swift and Rust SDKs return native values.
- `WrenBrowser.h` is split into `WrenProfile.h`, `WrenHistory.h`, and `WrenBrowser.h`; nothing changes if you include `Wren.h`.
- Calls and types are renamed for consistency: action calls are `Wren_Run*Action`, bitmask types are plural (`WrenTabAlerts`), and indices and counts are `size_t` with `WREN_INDEX_END`.
- More calls return `WrenResult` with out-parameters, and every C completion callback takes `(context, result, ...)` first.
- Closing your own page info popover after a change that needs a reload now raises Chrome's reload infobar in the tab, and `WrenSiteState.reload_needed` goes back to false.

## Fixes

- Chromium 159.0.8154.113 brings Chromium's security and stability fixes since 159.0.8154.59.
- Fixed a possible crash when a navigation your app opens in a new tab starts while a tab loads, such as a discarded tab becoming active.
- Fixed `<wren-view>` capture and close pictures being empty while a tab navigated to another site.
- Fixed `Wren_CaptureTab` answering `WREN_ERROR_NO_IMAGE` instead of `WREN_ERROR_TAB_UNAVAILABLE` for a tab that closed while it was captured.
- Fixed web view pages slowing down as they held more `<wren-view>` elements.
- Fixed Chromium's certificate viewer ignoring dark mode.
- Fixed a page receiving hover events through a window in front of it, such as another app's Picture in Picture window, on macOS.
- Fixed drag areas not always moving their window on macOS 27.2, due to a macOS bug that can stop window drags until the user logs out.

## Known issues

- Reopening a Profile immediately after releasing its last reference (with no open Browsers) can leave its pages unable to load; keep a reference to Profiles you expect to reuse.
- Session-excluded tabs inside a tab group still restore with the group.
- On macOS, Chromium's crash handler can outlive the app's exit by over a minute.
- On macOS, bundled apps create an empty `~/Library/Application Support/<name>` folder.

See `docs/limitations.md` for unsupported platforms and features.
