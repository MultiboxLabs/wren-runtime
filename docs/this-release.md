# Wren Runtime 0.9.1

- **Chromium:** 159.0.8154.113
- **API versions:** `WREN_API_VERSION` 123, `WREN_UNSTABLE_UI_VERSION` 6
- **Targets:** macOS 13+ on Apple silicon (`mac-arm64`), Windows 10+ on x64 (`windows-x64`)
- **Rust SDK:** Rust 1.85+

This release adds a backdrop-blur option for translucent web views and a disk check for deleted downloads, restores Windows keyboard focus automatically, and fixes stalled page loads, a `chrome://extensions` drag crash, macOS blur bugs, and slow Windows shutdowns.

## What's new

- **Backdrop blurs on translucent pages:** Create a web view with `wrenBackdropBlur` (`wren_backdrop_blur` in C and Rust) so `backdrop-filter` blurs replace the page pixels behind them instead of letting sharp content show through, such as in a popover over Mica on Windows. On macOS, it also renders supported blurs with Core Animation without enabling Liquid Glass.
- **Checking for deleted download files:** Call `profile.checkDownloadFiles()` (`Wren_CheckDownloadFiles` in C, `check_download_files` in Rust) to check finished downloads on disk in the background; moved or deleted files emit a download change with `fileRemoved` (`file_removed`) set and actions updated.

## Breaking changes

- Renamed the experimental web view option `glass` to `wrenGlass` (`wren_glass` in C and Rust); it includes `wrenBackdropBlur`.

See `docs/compatibility.md` for migration details, including guidance on removing custom Windows focus-restoration code.

## Fixes

- Fixed lost keyboard input on Windows after an app window was minimized and restored. Wren Runtime now restores focus to the last focused page, element, or `<wren-view>` tab whenever the window activates or restores, so apps can remove their own focus-restoration code.
- `webView.focus()` and `tab.focus()` (`Wren_FocusWebView`, `Wren_FocusTab`) on Windows no longer report success while leaving keyboard focus elsewhere, and now take effect when called before the window is shown.
- Fixed page loads stalling across all Profiles after a Profile closed before its extension content scripts finished loading, such as when an app creates and immediately releases a Profile.
- Fixed an app crash when dragging a file or folder over `chrome://extensions` in a `<wren-view>` with developer mode enabled; dropping an unpacked extension folder there now loads it.
- `<wren-view>`'s `whenDrawn()` now waits until the frame is presented on screen rather than resolving on submission, which could fire hundreds of milliseconds early on GPU-heavy pages.
- Fixed tinted rectangles flashing inside `backdrop-filter` blurs on macOS when content in an iframe inside a blurred element repainted, such as hovering a button in an extension's blurred panel over a `<wren-view>`.
- Fixed chained color filters in `backdrop-filter` on macOS, such as `blur(16px) brightness(0.7) saturate(2.3)`, turning off Core Animation blurs and Liquid Glass in web views using `wrenGlass` or `wrenBackdropBlur`; colors are now clipped after each filter to match CSS.
- Fixed Chromium's background worker threads on Windows dropping back to background priority during shutdown, reducing multi-second exit delays under heavy disk load.

## Known issues

- Reopening a Profile immediately after releasing its last reference (with no open Browsers) can leave its pages unable to load; keep a reference to Profiles you expect to reuse.
- Session-excluded tabs inside a tab group still restore with the group.
- On macOS, Chromium's crash handler can outlive the app's exit by over a minute.
- On macOS, bundled apps create an empty `~/Library/Application Support/<name>` folder.

See `docs/limitations.md` for unsupported platforms and features.
