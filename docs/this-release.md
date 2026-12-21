# Wren Runtime 0.8.2

- **Chromium:** 159.0.8154.113
- **API versions:** `WREN_API_VERSION` 110, `WREN_UNSTABLE_UI_VERSION` 6
- **Targets:** macOS 13+ on Apple silicon (`mac-arm64`) and Intel (`mac-x64`), Windows 10+ on x64 (`windows-x64`)
- **Rust SDK:** Rust 1.85+

This release adds `--icon-out` to `wren bundle` on Windows, fixes Windows icon scaling ringing, makes `:state(drawn)` wait for frame presentation, and fixes macOS Sign in with Apple approval and cancellation bugs.

## What's new

- `wren bundle --icon-out PATH`: On Windows, also writes the app's generated `.ico` file to `PATH`, for installers such as Velopack.

## Breaking changes

None. See `docs/compatibility.md` for breaking changes in earlier releases.

## Fixes

- `<wren-view>` now matches `:state(drawn)` once its page's first frame is presented on screen instead of when the page submits it, so placeholders under `wren-view:not(:state(drawn))` no longer disappear before the page shows.
- `wren bundle` on Windows now scales PNG icons without the faint ringing outline that showed as bright specks around icon edges in Explorer's details pane.
- Sign in with Apple (macOS, Experimental) no longer crashes when Apple's response has no cookies, keeps `SameSite=None` on Apple's cookies, delivers an immediate cancel to the page, stops hanging if the network service restarts mid-response, and reports a cancel in Apple's sign-in frame on iCloud.com as cancelled rather than failed.

## Known issues

- Reopening a Profile immediately after releasing its last reference (with no open Browsers) can leave its pages unable to load; keep a reference to Profiles you expect to reuse.
- Session-excluded tabs inside a tab group still restore with the group.
- On macOS, Chromium's crash handler can outlive the app's exit by over a minute.
- On macOS, bundled apps create an empty `~/Library/Application Support/<name>` folder.

See `docs/limitations.md` for unsupported platforms and features.
