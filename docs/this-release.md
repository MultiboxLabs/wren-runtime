# Wren Runtime 0.9.0

- **Chromium:** 159.0.8154.113
- **API versions:** `WREN_API_VERSION` 120, `WREN_UNSTABLE_UI_VERSION` 6
- **Targets:** macOS 13+ on Apple silicon (`mac-arm64`), Windows 10+ on x64 (`windows-x64`)
- **Rust SDK:** Rust 1.85+

This release opens Wren Runtime to free public commercial and non-commercial app distribution with attribution, drops experimental Intel macOS support, and adds page styles and scripts, in-process DevTools Protocol sessions, omnibox pedals and search engine management, tab discard/popup/history APIs, transparent `<wren-view>`, `border-shape` backdrop blur, and quick script, fetch, and download APIs.

## What's new

- **Public app distribution with attribution (`LICENSE`):** Build and publicly distribute commercial and non-commercial end-user apps containing Wren Runtime for free with attribution in the app's About or legal notices (alongside `LICENSES/Wren.txt`) and public website or README; no separate written license is required.
- **Page styles and scripts (`WrenPageScripts.h`):** Inject per-Profile CSS and JavaScript by Chrome match pattern (`setPageStyles`, `setPageScripts`), applying CSS before first paint with live updates across open tabs and running scripts at start, end, or idle in the page world or named isolated worlds (with opt-in `WebView` support).
- **In-process DevTools Protocol sessions (`WrenDevToolsProtocol.h`):** Open CDP sessions directly in-process with no exposed port on tabs, web views, or the whole browser for relaying external tools such as Puppeteer, plus two-way mapping between tab IDs and CDP target IDs.
- **One-off script execution, Profile HTTP fetch, programmatic downloads, and web-view page info:** Evaluate JavaScript for a JSON result or `ScriptError` (`runScript`), send HTTP/HTTPS requests with a Profile's cookies, proxy, and cache without a tab (`WrenFetch.h`, `profile.fetch`), start downloads from a URL (`startDownload`), and read a web view's current URL and title (`webView.url`, `webView.title`).
- **Omnibox pedals, Paste and Go, search engines, and prefetching (`WrenSearchEngines.h`):** Enable Chromium pedals by name and register custom app pedals (`setPedals`), open pasted text as a URL or search (`openText`, `textDestination`), list, add, edit, and remove search engines and toggle site search or suggestions, prefetch high-confidence search suggestions, and receive entity images via `suggestionIconPNG`.
- **Tab discard, move to popup, navigation history, and page replacement:** Free background tab memory (`discard`), move normal tabs into popup Browsers without reloading (`moveToNewPopup`), read, navigate, and open per-tab back/forward history entries with favicons (`navigationHistory`), and replace the current page in history (`replacePage`, `replacePage` open disposition).
- **Transparent `<wren-view>` and `border-shape` backdrop blur:** Set the `transparent` attribute on `<wren-view>` so host HTML shows through unpainted areas of tabs and side panels (keeping docked DevTools opaque), and follow `border-shape` live in `backdrop-filter` so popovers and arrows blur as one outline (keeping macOS Liquid Glass active on non-uniform corner radii).
- **Extension tab IDs, localized Chrome labels, and Rust `Cookie::new`:** Map `chrome.tabs.Tab.id` to and from `BrowserTab` (`extensionTabID`), read Chrome's localized labels for browser commands and menu roles (`chromiumCommandLabel`, `menuRoleLabel`), and construct Rust cookies with `Cookie::new`.

## Breaking changes

- Removed the experimental Intel macOS (`mac-x64`) package and `wren install --arch` flag (0.8.2 is the last release with a `mac-x64` package).
- `openSuggestion` now accepts a tab index and returns the newly opened `BrowserTab` (C and Rust).
- Renamed the tab history change flag to `TabFields.navigationHistory` (`WREN_TAB_FIELD_NAVIGATION_HISTORY`).
- Default unlabeled macOS labels for `newTabToRight` and `closeTabsToRight` changed from "Below" to "to the Right".

See `docs/compatibility.md` for migration details.

## Fixes

- Pointer drags started in a host web view that cross onto a `<wren-view>` now deliver pointer moves and `mouseup` back to the web view, preventing stuck hover, active, and drag states.
- Busy `<wren-view>` tabs no longer stall clicks, hover, drags, or scrolling in surrounding host HTML UI for up to 5 seconds, and tab-targeted clicks no longer leak to the host web view.
- Page context-menu requests now report `containerPoint` relative to the hosting web view or tab view, accounting for docked DevTools and device emulation.
- Fixed crashes when opening a blocked pop-up through `openContentSettingItem` and when loading `chrome://newtab` with a non-Google default search engine that has no custom New Tab page.
- Fixed premature app quit when promoting a popup tab via `movePopupTabToNewBrowser`, and preserved `setUserAgent` overrides when moving a popup tab into a normal Browser.
- Fixed tab DevTools Protocol sessions accessing cookies from the most recently used Profile instead of the tab's own Profile.
- Fixed a race where `setCookies` on a newly opened Profile could report failure before the cookie store finished loading.
- Fixed `<wren-view>` elements that never matched `:state(drawn)` after switching to a tab that was already loaded and idle.
- Fixed 1-pixel page jitter during window moves at fractional display scales on Windows, attached Save dialogs for background-tab or pageless downloads to the app's window on Windows, and updated the Windows getting-started example and sample to handle hidden launches (`ShowWindow`).

## Known issues

- Reopening a Profile immediately after releasing its last reference (with no open Browsers) can leave its pages unable to load; keep a reference to Profiles you expect to reuse.
- Session-excluded tabs inside a tab group still restore with the group.
- On macOS, Chromium's crash handler can outlive the app's exit by over a minute.
- On macOS, bundled apps create an empty `~/Library/Application Support/<name>` folder.

See `docs/limitations.md` for unsupported platforms and features.
