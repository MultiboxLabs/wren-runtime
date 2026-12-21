# Compatibility

Use this guide when upgrading your app to a newer Wren Runtime release. It explains framework version matching, stability guarantees across API tiers, and every breaking change since v0.2.0.

## Framework version matching

Every app bundles its own copy of `Wren Framework.framework` via `wren bundle` and runs only against that exact build. At startup, `Wren_Main` verifies both `WrenStartup.api_version` (`WREN_API_VERSION`) and `WrenStartup.unstable_ui_version` (`WREN_UNSTABLE_UI_VERSION`). Any mismatch exits immediately with `WREN_EXIT_API_MISMATCH` (`.apiMismatch`). Both SDKs populate these fields automatically.

To upgrade:

1. Update `"wren"` in `wren-app.json`.
2. Run `wren install`.
3. Apply any breaking changes listed below for the target release.
4. Rebuild and re-bundle your app.

## Stability tiers

- **Core:** `Wren.h` and every header it includes except `WrenUnstableUI.h`. Minor releases do not remove or break symbols except as listed under [Breaking changes](#breaking-changes). Releases may add struct fields anywhere, so always initialize C structs by field name (designated initializers).
- **Unstable UI:** `WrenUnstableUI.h`, `WREN_UNSTABLE_UI_VERSION`, Swift methods marked `"Unstable."`, and Rust `wren::unstable_ui`. Tracks Chrome's localized bubble copy (`Wren_Copy*UIText`) and Chrome-specific bubble layouts. Any release may change or remove symbols here. Not needed if you write your own copy or let Chromium draw popovers.
- **Experimental:** Marked `"Experimental."` in headers and SDKs. Currently DRM (`Startup.drm`), Sign in with Apple's macOS sheet (`Startup.signInWithApple`), the `mac-x64` package for Intel Macs, and Liquid Glass (Swift `WebView(glass:)` and Rust `WebViewOptions.glass`, `WebView.canDrawGlass` / `Wren_CanDrawGlass`, `-wren-glass`, `-wren-glass-tint`). No stability promise before v1.0; any release may change or remove them. Always provide a CSS `background` fallback when using Liquid Glass.

Each release pins one Chromium version (readable at runtime via `Wren_GetVersionInfo`). Upstream web-platform and extension changes come from that Chromium version.

## Breaking changes

Releases not listed here introduced no Core breaking changes.

### v0.8.1

Build against `WREN_API_VERSION` 110 (and `WREN_UNSTABLE_UI_VERSION` 6 if using `WrenUnstableUI.h`).

#### Windows apps are named by their bundle ID

Bundle your app again with this release's `wren bundle`: an executable stamped by an older one is not an app to this release's runtime.

- **Registry key and crash reports:** The app's registry key moved from `Software\<company>\<displayName>` to `Software\<company>\<bundleId>`, and its crash reports from `%LOCALAPPDATA%\<company>\<displayName>` to `%LOCALAPPDATA%\<company>\<bundleId>`.
- **Policies:** Read from `SOFTWARE\Policies\<company>\<name>`, which was `SOFTWARE\Policies\<company>\<displayName>`.
- **AppUserModelID:** `appUserModelId` in `wren-app.json`, or `bundleId`, the same for every window and profile. Give your installer's shortcuts the new ID.
  - It was `<company>.<displayName>` with spaces as underscores, with a suffix for the user, and the profile's name for a profile other than the first.

#### A Windows app registers only what its manifest lists

`setDefaultBrowser` and a page's `registerProtocolHandler` register the app from `wren-app.json`: its own name and description, `urlSchemes`, and `documentTypes`, where they registered Chromium's name, schemes and file types under Chromium's ProgIDs. An app whose `urlSchemes` lacks `http` or `https` is not a browser on Windows, and `setDefaultBrowser` answers not allowed, as on macOS. List both, and register the app from your installer ([The `wren` CLI](wren-cli.md#registering-with-windows)).

#### A registered Windows app's notifications are Windows'

Once your installer registers the app, its pages' notifications are Windows' own, with your app's name and icon, in Windows' notification center, and a click reaches the page after the app quits too. They were Chromium's popups, which they still are in an app that isn't registered. Bundle again with this release's `wren bundle`, which adds `notification_helper.exe` and `<name>.png` beside the executable, and register on install and each update ([The `wren` CLI](wren-cli.md#registering-with-windows)).

#### `on_open_urls` on Windows gets every launch's URLs, whatever their scheme

The URLs and files the app was launched with reach `on_open_urls` after `on_ready`, as a later launch's already did, and a URL of any scheme reaches it, such as your app's own, where only URLs Chromium would open in a tab did. Check a URL's scheme before you open it in a tab, as on macOS.

### v0.8.0

Build against `WREN_API_VERSION` 108 (and `WREN_UNSTABLE_UI_VERSION` 6 if using `WrenUnstableUI.h`).

#### Single-call `Wren_Copy*` snapshots freed with `Wren_Free`

Multi-field and list getters were replaced by single-call `Wren_Copy*` functions, each returning a snapshot struct that Wren Runtime allocates and one `Wren_Free(ptr)` call frees. The Swift and Rust SDKs copy snapshots into native value types and free automatically.

- **Tabs and splits:** `Wren_GetTabGroupVisuals`, `Wren_CopyTabGroupTitle`, `Wren_Unsplit`, `Wren_MoveTabSplit`, and `WrenSplitState.tabs[2]` were replaced by `Wren_CopyTabs`, `Wren_CopyTab`, `Wren_CopyTabGroup`, `Wren_UnsplitTabs`, `Wren_MoveSplit`, and `WrenSplitState.first`/`second`. Counts and indices use `size_t` with `WREN_INDEX_END` (`SIZE_MAX`, Swift `Int?`, Rust `Option<usize>`). Cheap per-tab reads remain (`Wren_GetTabCount`, `Wren_GetTabAt`, `Wren_GetActiveTab`, `Wren_GetTabState`, `Wren_CopyTabText`). Swift/Rust: `browser.tabs()`, `tab.info()`, `group.info()`.
- **Omnibox:** `Wren_GetLocationState`, `Wren_CopyLocationText`, `Wren_GetOmniboxState`, `Wren_GetSuggestion`, `Wren_CopySuggestionText`, `Wren_GetSuggestionStyles`, `Wren_OmniboxQuery`, and `Wren_OmniboxStop` were replaced by `Wren_CopyLocation`, `Wren_CopyOmnibox`, `Wren_QueryOmnibox`, and `Wren_StopOmnibox` (Swift/Rust: `browser.location()`, `browser.omnibox()`).
- **Profiles and avatars:** Profile-list and avatar N+1 getters were replaced by `Wren_CopyProfileList`, `Wren_CopyAvatars`, and named `WrenAvatarID` (`WREN_NO_AVATAR`).
- **Side panel:** `Wren_GetSidePanelState` and `Wren_CopySidePanelText` were replaced by `Wren_CopySidePanel` (`browser.sidePanel()` / `browser.side_panel()`).
- **Downloads:** Download N+1 getters and `Wren_GetDownloadHistory` were replaced by `Wren_CopyDownloads`, `Wren_CopyDownload`, and `Wren_CopyDownloadHistory` (`profile.downloads()`, `profile.downloadHistory()` / `download_history()`, `download.info()`). `DownloadState.actions` is now typed directly as `DownloadActions`.
- **Extensions and toolbar:** N+1 getters for extension actions, installed extensions, page actions, and content-setting icons were replaced by `Wren_CopyExtensionActions`, `Wren_CopyExtensions`, `Wren_CopyPageActions`, and `Wren_CopyContentSettingIcons`. Added `WREN_ANCHOR_*` constants in `WrenToolbar.h`.
- **Bookmarks:** `WrenBookmarkFolderID` and bookmark N+1 getters were replaced by unified `WrenBookmarkID`, `Wren_CopyBookmarkItem`, `Wren_CopyBookmarkChildren`, `Wren_FindBookmarksByURL`, and `Wren_SearchBookmarks`.
- **UI and prompts:** N+1 state/text/list getters, `Wren_CopyPopoverText`, and `Wren_CopyToastMenuItemText` were replaced by `Wren_CopySite`, `Wren_CopyExtensionsSite`, `Wren_CopyExtensionsButton`, `Wren_CopyZoom`, `Wren_CopyFind`, `Wren_CopyPageBookmark`, `Wren_CopyContentSetting`, `Wren_CopyPasswords`, `Wren_CopyCard`, `Wren_CopyTranslate`, `Wren_CopyPermissionPrompt`, and `Wren_CopyToast`. The active page's bookmark actions were renamed: `Wren_MovePageBookmark`, `Wren_SetPageBookmarkTitle`, `Wren_RemovePageBookmark`, and `Wren_EditPageBookmark` (were `Wren_MoveBookmark`, `Wren_SetBookmarkTitle`, `Wren_RemoveBookmark`, and `Wren_EditBookmark`).
- **Context menus, shortcuts, and user agent:** `Wren_ReadContextMenu`, `WrenContextMenuReadCallback`, and 2-pass `Wren_GetDefaultShortcuts` / `Wren_GetDefaultUserAgent` were replaced by `Wren_CopyContextMenu`, `Wren_CopyDefaultShortcuts`, and `Wren_CopyDefaultUserAgent`.

#### Header splits, renames, bitmasks, and callbacks

- **Header splits:** No change if you include `Wren.h`. `WrenBrowser.h` split into `WrenProfile.h`, `WrenHistory.h`, and `WrenBrowser.h`. `Wren_ShowPageInfo` moved to `WrenUI.h`, `Wren_SetTabSessionExcluded` to `WrenSession.h`, and `WrenSplitLayout` to `Wren.h`.
- **Consistent verb-noun renames:** Action dispatchers now use `Wren_Run*Action` (`Wren_RunSiteAction`, `Wren_RunContentSettingAction`, `Wren_RunPasswordsAction`, `Wren_RunTranslateAction`, `Wren_RunDownloadAction`). Also renamed: `Wren_RespondSchemeRequestData`/`File` (was `Wren_RespondWithData`/`File`), `Wren_SetFindText` (was `Wren_SetFindString`), `Wren_MovePinnedExtension` (was `Wren_MoveExtension`), `Wren_SetDefaultBrowser` (was `Wren_SetAsDefaultBrowser`; Swift `setDefaultBrowser`, Rust `set_default_browser`), `Wren_RenderQRCodePNG` (was `Wren_CopyQRCodePNG`), `Wren_CopyTranslateLanguageName` (was `Wren_CopyTranslateLanguage`).
- **Typed bitmasks and naming:** Pluralized bitmask types (`WrenTabFields`, `WrenTabAlerts`, `WrenMediaActions`, `WrenOmniboxFlags`, `WrenTextStyles`, `WrenWindowFeatures`, `WrenDownloadActions`, `WrenShortcutModifiers`, `WrenContextMenuMediaFlags`, `WrenContextMenuEditFlags`), `WrenDownloadStatus` (`WREN_DOWNLOAD_STATUS_*`), `WrenZoomStep` (was `WrenZoom`), `WrenDefaultMenu` (was `WrenMenu`; Swift and Rust `AppMenu` is now `DefaultMenu`), and `WrenExitStatus` (was `WrenExit`). `WrenTextStyles` was `WrenTextStyleBits`. Swift/Rust structs now expose bitmasks directly (removing `.alertSet`/`.actionSet`/`.available`), and Swift acronyms use consistent casing (`showURL`, `persistentID`, `extensionID`).
- `WrenResult` returns with out-params: `Wren_CreateWebView`, `Wren_WatchCookies`, `Wren_GetQuitWarningState`, `Wren_GetProfileColor`, and `Wren_GetRequestedBounds`.
- **Unified C async callback order:** Every async completion callback in C now takes `(void* context, WrenResult result, ...)` first (`WrenProfileCallback`, `WrenBrowserCallback`, `WrenClipboardCallback`, `WrenDefaultBrowserCallback`, `WrenSessionCallback`, `WrenTabImageCallback`, `WrenMovedTabCallback`). Swift and Rust closures are unaffected.

#### Page info's reload offer when your page info closes

When your app closes its own page info request (`Wren_ClosePopover`, `popover.close()` in Swift and Rust) after a change that needs a reload, the tab now gets Chrome's page info infobar with its Reload button, as Chrome's page info does when it closes, and `WrenSiteState.reload_needed` (`SiteState.reloadNeeded`, `reload_needed`) goes back to false. Before, `reload_needed` stayed true until the page reloaded. An app that drew its own reload banner from `reload_needed` after closing page info should draw the tab's infobars instead (see the infobars section of the windows and tabs guide). While your page info is open, and for an app that shows site state without a popover, `reload_needed` works as before.

### v0.7.0

Build against `WREN_API_VERSION` 101 (98 for shortcuts, 92 for `chromium_switches`).

- `opened_for_navigation` renamed to `opened_for_request`: Rename in C (`WrenTabState.opened_for_request`), Swift (`openedForRequest`), and Rust (`opened_for_request`). Now also reports `on_open_tab` request IDs; compare against your own navigation request IDs if you distinguish them.
- **Menu items no longer bind keys:** `WrenMenuItem.key`/`modifiers`/`hidden` and `WrenMenuModifier` were removed. Register keys in `Wren_SetShortcuts` starting from `Wren_CopyDefaultShortcuts` and handle them in `on_shortcut`; menu items automatically display the first matching shortcut key. `ContextMenuItem.key` is now the key name paired with `modifiers`.
- **Default Chrome shortcuts run automatically:** Chrome's built-in shortcuts (including Command-W/T/Shift-T before pages, Command-1..9, and Windows shortcuts) now run whether or not your menu lists them. To reassign a Chrome key, replace the list with `Wren_SetShortcuts`.
- `development_switches` renamed to `chromium_switches`: Rename on `WrenStartup` (C/Rust) and `Startup.chromiumSwitches` (Swift).
- `Wren_FocusWebView` and `Wren_SetBrowserBackgrounded(true)` take focus from `<wren-view>` tabs: Do not call `webView.focus()` simply because your window became key; the window restores the last focused tab/control automatically.
- **A moved element keeps its tab:** Reordering `<wren-view>` with `insertBefore` within one task no longer detaches the tab or toggles `in_element`.
- **Internal extensions can be pinned:** `Wren_SetExtensionPinned` and `Wren_MovePinnedExtension` now accept internal extensions with toolbar actions, and pinned lists include them.
- **Chromium-loaded Profiles stay alive until first Browser opens:** Releasing an unused startup Profile no longer unloads it immediately; open and release it explicitly if you want it closed.
- **Windows x64 API support added:** Same C API and Rust SDK; Windows apps compile as DLLs exporting `WrenAppMain` (`wren::app_main!`), use child `HWND`s, physical screen pixels, Jump List for Dock menu, and omit macOS-only features (see [Limitations and platform support](limitations.md#windows-differences-api-reference)).

### v0.6.0

- **Context menus redesigned:** In `WrenContextMenus.h`, create app context menus with `Wren_CreateContextMenu` (`ContextMenu(view:at:)` / `mt.create_context_menu`), then call `show(items)` receiving `ContextMenuChoice` (`app_item` / `chromium_item`). Handle new `MenuItem.page` (`WREN_MENU_ITEM_PAGE`), `Error.contextMenuClosed`, `ChangeKind.contextMenu`, and optional `on_context_menu` for page menus.
- **Cookies moved:** They are in `WrenCookies.h`. `Wren_AddCookies` renamed to `Wren_SetCookies` (`profile.setCookies` / `profile.set_cookies`). `Cookie` gains `priority` (defaults to `.medium` in Swift; name in Rust literals).
- `on_open_urls` takes `OpenURLsRequest`: Read `request.urls` (plus `source`, `appID`, `appName`, `appPath`) instead of a raw URL array.
- `--user-agent` switch reserved: Passing `--user-agent` in `chromium_switches` exits with `.invalidStartup`. Use `Startup.userAgent` (`ClientHints.default`) instead.
- `hidden` on `<wren-view>` keeps its tab attached: `hidden` now uses `visibility: hidden` so background tabs stay mounted at layout size. Remove the element or clear `data-id` to detach a tab; stack tab views in a CSS grid cell (see [Switching tabs without blank frames](wren-view.md#switching-tabs-without-blank-frames)).
- **New fields and change kinds:** Rust struct literals/matches must include `Startup.{user_agent, drm}`, `TabState`/`WebViewState.{shows_loading, load_progress}`, and `ChangeKind::{CookieSettings, Autofill}`.
- **Behavioral updates:** `unload` runs only where allowed by `Permissions-Policy` (use `pagehide` in app pages); failed renderer start reports `TabCrash.killed`; admin-blocked downloads report `DownloadFailure.blocked`; Paste and Match Style defaults to Shift-Command-V.

### v0.5.0

- **31 `Wren_Copy*` string getters consolidated into 10 enum-based `Wren_Copy*Text` functions:** Replace old C functions (such as `Wren_CopyTabTitle`, `Wren_CopyDownloadPath`) with `Wren_CopyTabText(tab, kind, ...)`, `Wren_CopyDownloadText`, etc. In Swift/Rust, replace `MediaText`/`mediaText` with `tab.text(.mediaTitle)` / `tab.text(TabText::MediaTitle)`.
- `WrenUpdates.h` merged into `WrenApp.h`; prompts moved to `WrenPrompts.h`: Include `Wren.h` (or `WrenApp.h`) instead of `WrenUpdates.h`.
- **Liquid Glass marked experimental:** Gate `glass: true` on `WebView.canDrawGlass` / `WebView::can_draw_glass()` and provide a CSS fallback.
- **Certificate Transparency enforced:** Public certificates must be logged; opt out only if required via `--disable-features=CertificateTransparencyAskBeforeEnabling`.
- **New startup fields and behaviors:** Rust `Startup` literals add `channel` and `google_api_key` (or use `Startup::new`). Deleting the startup Profile now falls back automatically on `openProfile(nil)`. Quitting during `restoreLastSession` waits for restore to finish before quitting. Unstable UI text methods renamed to `Wren_Copy*UIText` / `uiText` (`WREN_UNSTABLE_UI_VERSION` 5).

### v0.4.0

- `Wren_CloseBrowsers` replaces `Wren_CloseBrowser`: Pass a completion callback (`browser.close { result in ... }` / `Browser.close(browsers) { ... }`) and close your OS window on `.ok`. `Wren_DeleteProfile` now returns `.notAllowed` during close/quit.
- **Extension pinning, moving, and requests moved from Browser to Profile:** Call `setExtensionPinned`, `moveExtension` (v0.8.0 C: `Wren_MovePinnedExtension`), and `setExtensionShowsRequests` on `browser.profile` instead of `browser`.
- `ProfileExtension` gains `id` (first field): Use designated initializers in C; clone instead of copy in Rust.
- **New tab state fields and behaviors:** Rust `TabState` matches/literals gain `unloaded`, `ignores_input`, `opened_by`, `opened_as`, `watches_navigations`, `opened_for_navigation` (renamed `opened_for_request` in v0.7.0), and `media`. Active tabs always report current time for `last_active_ms`. `opener` in `browserOpened` now reflects Chromium's opener record (including `noopener` links).

### v0.3.0

- **Installed extensions moved from Browser to Profile:** Call extension list/state/enable methods on `Profile` and watch `ChangeKind.extensions` (Profile-scoped) instead of `extensionActions`.
- `on_profile_extensions` takes `ProfileExtensionsRequest`: Update `request.extensions[i].gets` instead of the old raw `bool*` array.
- **Per-download progress has its own change:** Refresh single downloads on `.download` (`change.download`) instead of reloading the full list on `.downloads`.
- **Window state requests decoupled:** Extensions and DevTools now read real window geometry; handle `windowRequest` and `requestedWindowState` if you want to honor resize/state requests.
- **Rust and C struct additions:** `Startup` adds `native_hosts`, `app_version`; `SessionState` adds `relaunched`; `AppExtension` adds `allowed_in_incognito_on_install`; `WebViewOptions` adds `wheel_phases`, `glass`, `drag_area_clicks`; `DownloadState` adds `start_ms`, `end_ms`, `off_the_record` and `DownloadAction.remove`; `TabState` adds `last_active_ms`, `alerts`, `muted`, `may_ask_before_close`, `session_excluded`; `ChangeKind` adds `defaultBrowser`.
- **Other signature and manifest changes:** Rust `Browser::show_toast` takes `&ToastOptions`; `MainThread::later` uses `Wren_PostToMainThread`; missing favicons return `nil`/`None` instead of a default globe; `wren-app.json` validates `usageDescriptions` keys and moves UTI declarations to `importedTypes`/`exportedTypes`.

### v0.2.0

- `disable_devtools` renamed to `disallow_user_devtools_activation`: Update option name in C (`disallow_user_devtools_activation`), Swift (`disallowUserDevToolsActivation`), and Rust (`disallow_user_devtools_activation`).
- `Startup.profile_directory` removed: `openProfile(nil)` now opens Chromium's last active Profile (or `"Default"` on first run). Pass `"Default"` explicitly if you always want the default Profile.
- **Pages no longer receive Command-Q:** Use [page messaging](page-messaging.md) or `quitPrompt` ([Startup and configuration](startup-and-configuration.md#quitting-warn-before-quitting-and-relaunching)) to customize quit confirmation.
- **One session restore per launch:** Calling `restoreLastSession` a second time in the same launch returns `.notAllowed` so persistent tab IDs stay unique (see [Tagging Browsers and identifying tabs across launches](navigation-and-sessions.md#tagging-browsers-and-identifying-tabs-across-launches)).
