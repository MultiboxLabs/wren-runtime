# Wren Runtime 0.8.1

- **Chromium:** 159.0.8154.113
- **API versions:** `WREN_API_VERSION` 110, `WREN_UNSTABLE_UI_VERSION` 6
- **Targets:** macOS 13+ on Apple silicon (`mac-arm64`) and Intel (`mac-x64`), Windows 10+ on x64 (`windows-x64`)
- **Rust SDK:** Rust 1.85+

This release makes Windows apps ready to ship with an installer, adds `:state(drawn)` to `<wren-view>`, aligns macOS Sign in with Apple with Safari, and fixes Windows focus, find bar clicks, and print preview rounding.

## What's new

- **Windows app registration:** `Wren_WindowsRegisterApp` and `Wren_WindowsUnregisterApp` (or `--wren-register-app` and `--wren-unregister-app[=state]`) register and remove a Windows app from `wren-app.json` for Default Apps, Open With, URL schemes, file types, and Windows' list of browsers.
- **Native Windows notifications:** A registered Windows app's notifications now go through Windows with its own name and icon, and clicks reach the page even after the app quits.
- **Windows launch URLs and files:** URLs of any scheme and files passed when launching a closed Windows app now reach `on_open_urls` after `on_ready`.
- **Drawn state for web views:** `<wren-view>` matches `:state(drawn)` once its page has drawn until it switches pages or clears, so placeholder styling can apply only before first paint (`wren-view:not(:state(drawn))`).

## Breaking changes

See `docs/compatibility.md` for full upgrade details.

- Bundle Windows apps again with this release's `wren bundle`; executables stamped by 0.8.0 are not recognized by this runtime.
- Windows registry keys, crash reports, policies, and `AppUserModelID` are now derived from `bundleId` (and optional `appUserModelId`) instead of `displayName`.
- `setDefaultBrowser` and `registerProtocolHandler` on Windows register only the schemes and file types listed in `wren-app.json`, and `setDefaultBrowser` requires `http` and `https` in `urlSchemes`.
- `on_open_urls` on Windows now receives every launch URL regardless of scheme; check a URL's scheme before opening it in a tab.

## Fixes

- Sign in with Apple (macOS, Experimental) now opens on Apple's own sites (iCloud.com, iCloud.com.cn) without timing out, shows Apple's sign-in form on cancel, keeps the sheet open until macOS ends it, disables Chromium commands while open, waits for background tabs to be shown, and no longer leaves windows dimmed when a tab closes.
- Fixed keyboard shortcuts stopping on Windows after closing print preview or returning with Alt+Tab, and fixed clicks over Chromium's find bar passing through to the page.
- Rounded print preview's upper corners to match the platform dialog look.

## Known issues

- Reopening a Profile immediately after releasing its last reference (with no open Browsers) can leave its pages unable to load; keep a reference to Profiles you expect to reuse.
- Session-excluded tabs inside a tab group still restore with the group.
- On macOS, Chromium's crash handler can outlive the app's exit by over a minute.
- On macOS, bundled apps create an empty `~/Library/Application Support/<name>` folder.

See `docs/limitations.md` for unsupported platforms and features.
