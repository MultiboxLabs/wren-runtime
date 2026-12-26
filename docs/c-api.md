# The C API

Both the Swift SDK and the Rust SDK are thin wrappers over Wren Runtime's C API. You can call the C API directly from C, Objective-C, or C++, or write bindings for another language. Every feature documented in these guides maps to functions in `include/Wren.h` and the headers it includes.

The header comments are the complete contract. Every release ships the headers in `include/` with a Clang module map (`CWren`).

## Minimal Objective-C example

This is the [Getting started](getting-started.md) single-window browser written directly against the C API in Objective-C:

```objc
#import <AppKit/AppKit.h>
#include "Wren.h"

static WrenProfile* g_profile;
static WrenBrowser* g_browser;
static NSWindow* g_window;

static void OnBrowserCreated(void* context, WrenResult result, WrenBrowser* browser) {
  if (result != WREN_OK || !browser) {
    Wren_Quit();
    return;
  }
  g_browser = browser;  // caller owns one reference
  g_window = [[NSWindow alloc]
      initWithContentRect:NSMakeRect(0, 0, 1100, 760)
                styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                          NSWindowStyleMaskResizable
                  backing:NSBackingStoreBuffered
                    defer:NO];
  NSView* content = g_window.contentView;
  Wren_AttachBrowserToView(browser, (__bridge void*)content);
  NSView* page = (__bridge NSView*)Wren_GetTabView(Wren_GetActiveTab(browser));
  [content addSubview:page];
  page.frame = content.bounds;
  page.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
  [g_window makeKeyAndOrderFront:nil];
}

static void OnProfileOpened(void* context, WrenResult result, WrenProfile* profile) {
  if (result != WREN_OK || !profile) {
    Wren_Quit();
    return;
  }
  g_profile = profile;  // caller owns one reference
  Wren_CreateBrowser(profile, "https://example.com", OnBrowserCreated, NULL);
}

static void OnReady(void* context) {
  Wren_OpenProfile(NULL, OnProfileOpened, NULL);
}

static void OnClosed(void* context, WrenResult result) {}

static void OnBrowserOpened(void* context, WrenBrowser* browser, WrenBrowserType type,
                            WrenBrowser* opener) {
  Wren_CloseBrowsers(&browser, 1, OnClosed, NULL);
  Wren_ReleaseBrowser(browser);
}

static void OnChanged(void* context, const WrenChange* changes, size_t count) {
  for (size_t i = 0; i < count; i++) {
    if (changes[i].kind != WREN_CHANGE_TAB ||
        !(changes[i].tab_fields & WREN_TAB_FIELD_TITLE)) {
      continue;
    }
    char title[256];
    Wren_CopyTabText(changes[i].tab, WREN_TAB_TEXT_TITLE, title, sizeof(title));
    g_window.title = @(title);
  }
}

static void OnBrowserClosed(void* context, WrenBrowser* browser) {
  if (browser == g_browser) {
    Wren_Quit();
  }
}

int main(void) {
  WrenStartup startup = {
      .api_version = WREN_API_VERSION,
      .unstable_ui_version = WREN_UNSTABLE_UI_VERSION,
      .user_data_dir = "/Users/me/Library/Application Support/MyBrowser",
      .keychain = WREN_KEYCHAIN_MOCK,
  };
  WrenAppDelegate delegate = {
      .on_ready = OnReady,
      .on_browser_opened = OnBrowserOpened,
      .on_changed = OnChanged,
      .on_browser_closed = OnBrowserClosed,
  };
  WrenExitStatus status = Wren_Main(&startup, &delegate);
  if (g_browser) Wren_ReleaseBrowser(g_browser);
  if (g_profile) Wren_ReleaseProfile(g_profile);
  return status == WREN_EXIT_NORMAL ? 0 : (int)status;
}
```

Compile and bundle against the release linked by `wren install`:

```sh
wren install
xcrun clang -fobjc-arc -I .wren/runtime/include -F .wren/runtime \
  -framework "Wren Framework" -framework AppKit main.m -o MyBrowser
wren bundle --executable MyBrowser --manifest wren-app.json --output MyBrowser.app
```

## Header map

Include `Wren.h` only; it includes every other public header:

| Header | Contents |
| --- | --- |
| `Wren.h` | Core types (`WrenResult`, IDs, `WREN_INDEX_END`), API versions, `Wren_Free`, `Wren_PostToMainThread` |
| `WrenStartup.h` | `Wren_Main`, `WrenStartup`, branding, keychain, DRM, switches, extensions, schemes, native hosts |
| `WrenChanges.h` | `WrenChange`, `WrenChangeKind`, `WrenTabFields` |
| `WrenAppDelegate.h` | `WrenAppDelegate` callbacks and answer enums |
| `WrenProfile.h` | Persistent, ephemeral, and off-the-record Profiles, avatars, colors, browsing data, passwords, autofill |
| `WrenHistory.h` | Importing browsing history from another browser |
| `WrenBrowser.h` | Browser lifecycle, attaching views, workspaces, window bounds/state, fullscreen, side panels |
| `WrenCookies.h` | Cookie CRUD, change watches, and third-party cookie / site data settings |
| `WrenFetch.h` | HTTP requests sent as a Profile |
| `WrenTabs.h` | Tab snapshots, views, media controls, groups, DevTools, input blocking |
| `WrenSplitTabs.h` | Side-by-side split tabs |
| `WrenInfoBars.h` | Per-tab infobars: messages, icons, buttons, links, and actions |
| `WrenNavigation.h` | Navigation actions, `on_navigation`, `on_open_tab` |
| `WrenCapture.h` | Asynchronous PNG/JPEG tab screenshots and reading or watching page pixel colors |
| `WrenExtensions.h` | Installed extensions, toolbar actions, Web Store install, app extensions, in-process native messaging |
| `WrenToolbar.h` | Named bubble anchors (`WREN_ANCHOR_*`), page actions, content-setting icons |
| `WrenDownloads.h` | Recent downloads, download history, toolbar button state, cancel prompts |
| `WrenUI.h` | Popover requests, QR codes, and stable data/actions for page info, extensions menu, zoom, find, bookmarks, content settings |
| `WrenPrompts.h` | Stable data/actions for passwords, address, card, translate, permissions, and toasts |
| `WrenOmnibox.h` | Address bar location state, autocomplete suggestions, pedals, and paste and go |
| `WrenSearchEngines.h` | Profile search engines, default search engine, site search, and search suggestions |
| `WrenBookmarks.h` | Reading, searching, editing, and opening bookmarks |
| `WrenSession.h` | Session restoration, tags, persistent IDs, excluded tabs, and recently closed tabs |
| `WrenSchemes.h` | Custom URL scheme handlers |
| `WrenUserAgent.h` | Default, per-site, and per-tab user agents and client hints |
| `WrenPageScripts.h` | Injecting CSS and JavaScript by match pattern, plus one-off script execution |
| `WrenDevToolsProtocol.h` | In-process DevTools Protocol sessions for tabs, web views, and the browser |
| `WrenWebView.h` | Web views, `<wren-view>`, anchors, Liquid Glass, scroll phases, and `wren` page messaging |
| `WrenCommands.h` | Chromium's 64 built-in commands |
| `WrenKeyboard.h` | Shortcut list (`Wren_SetShortcuts`) and raw page key events |
| `WrenMenus.h` | Main menu and Dock / Jump List menu |
| `WrenContextMenus.h` | App and page context menus |
| `WrenClipboard.h` | System clipboard read and write |
| `WrenApp.h` | Quitting, Warn Before Quitting, relaunching, About-page update status, default browser |
| `WrenUnstableUI.h` | Unstable Chrome localized strings and bubble layouts (`WREN_UNSTABLE_UI_VERSION`) |

## Core conventions

### Struct initialization and versions

- Always initialize structs by field name (designated initializers in C) rather than by position; new fields can be added anywhere in a struct across releases.
- Set `startup.api_version = WREN_API_VERSION` and `startup.unstable_ui_version = WREN_UNSTABLE_UI_VERSION`. Mismatches exit immediately with `WREN_EXIT_API_MISMATCH`.

### Threads and re-entrancy

- Call Wren Runtime only on the main thread after `on_ready`. Exceptions: `Wren_Main`, `Wren_GetAPIVersion`, `Wren_GetVersionInfo`, group/split ID formatting/parsing, and `Wren_PostToMainThread`.
- Every async completion callback uses `(void* context, WrenResult result, ...)` as its first two parameters and runs on a later turn of the event loop.
- Synchronous callbacks invoked inside Chromium (`on_popover`, `on_fullscreen`, `on_downloads_prompt`, `on_quit_prompt`, `on_quit_committed`, `on_navigation`, `on_context_menu`, `on_shortcut`, `on_key`, `on_open_tab`) reject mutating calls with `WREN_ERROR_NOT_ALLOWED`; defer mutations with `Wren_PostToMainThread`. `on_profile_extensions` cannot make any Wren Runtime calls at all.

### Handles, IDs, and memory ownership

- **`WrenProfile*` and `WrenBrowser*` are reference-counted.** Creation callbacks (`WrenProfileCallback`, `WrenBrowserCallback`, `on_browser_opened`) transfer one reference that you release with `Wren_ReleaseProfile` / `Wren_ReleaseBrowser`. Every other handle is borrowed; retain it if you store it. Pointer equality (`==`) compares identity.
- **`WrenWebView*` is uniquely owned.** Created by `Wren_CreateWebView`, destroyed by `Wren_DestroyWebView`.
- **Plain value IDs:** `WrenTabID`, `WrenTabGroupID`, `WrenSplitID`, `WrenPopoverID`, `WrenContextMenuID`, `WrenBookmarkID`, and `WrenDownloadID` need no release and are never reused within a process.
- **Snapshots (`Wren_Copy*` returning a struct pointer):** Multi-field and list reads allocate one contiguous snapshot containing all nested arrays and strings. Release it with a single call to `Wren_Free(ptr)`.
- **Two-pass string and PNG copies:** For `Wren_Copy*Text` and `Wren_Copy*PNG`, pass `(NULL, 0)` to query the required byte length (including the trailing NUL for UTF-8 strings; 0 if no image exists), allocate a buffer, and call again.

### Native views

Native views are passed as `void*`: an `NSView*` on macOS, or an `HWND` on Windows. Views returned by Wren Runtime (`Wren_GetTabView`, `Wren_GetSidePanelView`, `Wren_GetWebViewNativeView`) are borrowed; views you pass in (`Wren_AttachBrowserToView`, `Wren_SetAnchor`) are held weakly.

## Writing bindings for another language

The C API uses plain C types, avoids function-like macros, passes `void* context` to every callback, and follows uniform memory rules. See the Swift SDK (`wren-swift/Sources/Wren`) and Rust SDK (`wren-rust/src`, which generates raw bindings via `bindgen` under `wren::sys`) in any release for complete examples.
