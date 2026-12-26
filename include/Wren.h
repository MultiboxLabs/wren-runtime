// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: Chromium's browser layer in your app's process (C API).
//
// Wren runs Chromium's browser layer, the part of Chrome under its windows,
// inside the app's own process. That layer is //chrome, not only //content. It
// has Chrome's Profiles, tabs, history, extensions, passwords, downloads,
// DevTools and permission prompts. The app owns its windows and draws its own
// browser UI. Wren draws no window of its own, and opens no Browser by itself.
//
// This header has the types every other header uses, the version, and running
// work from other threads. It includes the other headers, listed at its end.
// Startup is in WrenStartup.h, the changes Wren reports in WrenChanges.h, the
// app's callbacks in WrenAppDelegate.h, and quitting in WrenApp.h.
//
// Threads and timing:
//
// - Call every function on the main thread, after on_ready. The exceptions
//   are Wren_Main, Wren_GetAPIVersion, Wren_GetVersionInfo, the ID
//   formatting functions below, and Wren_PostToMainThread, which hands the
//   main thread work from any thread.
// - Completion callbacks, such as those of Wren_OpenProfile and
//   Wren_CreateBrowser, always run later from the event loop. They never run
//   inside the call that started them.
// - on_changed, on_reopen and on_open_urls run from the event loop, never
//   inside a Chromium notification. So these callbacks may call any function.
// - on_popover, on_fullscreen, on_downloads_prompt, on_quit_prompt,
//   on_quit_committed, on_navigation, on_context_menu and on_shortcut are the
//   exceptions. They run inside Chromium's call. WrenAppDelegate.h says what
//   they may do.
// - on_profile_extensions runs inside Chromium's call too, and may make no
//   Wren calls.
// - Closing, through Wren_CloseTab, Wren_CloseTabs or Wren_CloseBrowsers,
//   and Wren_Quit are requests. They take effect after the caller returns, and
//   a page may cancel them.
// - Every other call takes effect before it returns. The matching on_changed
//   record follows later.
//
// Handles and identity:
//
// - WrenProfile and WrenBrowser handles are reference-counted. A callback that
//   creates or opens one gives the app one reference. Handles passed to other
//   callbacks, or returned by Get functions, are borrowed.
// - A handle stays valid until its last reference is released, even after
//   what it names has closed. Calls on it then return WREN_ERROR_CLOSED, or do
//   nothing.
// - A Chromium Profile or Browser always has the same handle.
// - A tab is a WrenTabID value. An ID is unique for the life of the process,
//   and never reused. It stays with the tab when the tab moves, including to
//   another Browser. Calls with the ID of a closed tab return
//   WREN_ERROR_TAB_UNAVAILABLE.
//
// Platforms:
//
// Wren runs on macOS on arm64 and x86_64 and on Windows on x64, with the same
// calls. The headers use macOS's words where the two differ. On Windows they
// mean these:
//
// - A view, an NSView on macOS, is a window handle, an HWND. The app places a
//   view of Wren's by making it a child window of its own window, with
//   SetParent, and sizes it with SetWindowPos. A view's window is the
//   top-level window that holds it.
// - The key window, the one that takes the keyboard on macOS, is the active
//   window.
// - Screen coordinates, AppKit's on macOS, are physical pixels of the virtual
//   screen, with y down from the top of the primary display.
// - Points, within a view, are device-independent pixels.
// - The app is a DLL, and its entry is WrenAppMain (WrenAppMainFunction).
//
// Where a header names something only macOS has, such as the Dock, the
// Keychain or AppKit, the header says what Windows does instead, or that
// Windows has none.

#ifndef WREN_PUBLIC_WREN_H_
#define WREN_PUBLIC_WREN_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Marks each function Wren exports. On Windows an app imports them from Wren's
// DLL, and Wren's own build defines WREN_IMPLEMENTATION.
#if defined(_WIN32)
#if defined(WREN_IMPLEMENTATION)
#define WREN_API
#else
#define WREN_API __declspec(dllimport)
#endif
#else
#define WREN_API __attribute__((visibility("default")))
#endif

// The version of the API this header and the ones it includes describe.
// WrenUnstableUI.h has its own version, WREN_UNSTABLE_UI_VERSION. Set
// WrenStartup.api_version to this. Wren_Main refuses any other version. The
// Compatibility guide has the details.
#define WREN_API_VERSION 120

typedef struct WrenProfile WrenProfile;
typedef struct WrenBrowser WrenBrowser;

// A Profile's kind (Wren_GetProfileKind, WrenProfile.h).
typedef enum WrenProfileKind {
  // Stored in user_data_dir, and listed.
  WREN_PROFILE_PERSISTENT = 0,
  // Chromium's incognito Profile of a persistent one. Its session ends when
  // Chromium closes its last Browser. A later request starts a new session.
  WREN_PROFILE_OFF_THE_RECORD = 1,
  // Stored in user_data_dir, but not listed. Chromium deletes it once its last
  // handle and its last Browser are gone, or at the next launch after a crash.
  WREN_PROFILE_EPHEMERAL = 2,
} WrenProfileKind;

// A page the app places that is not a tab. See WrenWebView.h.
typedef struct WrenWebView WrenWebView;

typedef int32_t WrenTabID;
#define WREN_NO_TAB 0
// Sentinel index meaning "at the end", or Chromium's own placement
// (WrenTabOptions.index, WrenOpenTabAnswer.index).
#define WREN_INDEX_END SIZE_MAX
// One on_navigation or on_open_tab request (WrenNavigation.h). Unique for
// the life of the process, and never reused. WREN_NO_NAVIGATION means none.
typedef uint64_t WrenNavigationID;
#define WREN_NO_NAVIGATION 0
// One entry of a tab's back and forward list (Wren_CopyNavigationHistory).
// Unique for the life of the process, and never reused. Never 0.
typedef uint64_t WrenNavigationEntryID;

// A Browser's ID. A web view's page names a Browser by this ID, because a
// handle cannot reach a page (WrenWebView.h). Unique for the life of the
// process.
typedef int32_t WrenBrowserID;
#define WREN_NO_BROWSER 0

// A tab group's ID. It is unique, and stays the same while the group exists,
// including when the group moves. All zero means no group.
typedef struct WrenTabGroupID {
  uint64_t high;
  uint64_t low;
} WrenTabGroupID;

// A split's ID. A split is two tabs shown side by side as one. The ID is
// unique while the split exists. All zero means no split.
typedef struct WrenSplitID {
  uint64_t high;
  uint64_t low;
} WrenSplitID;

// How two tabs of a split are arranged (WrenSplitTabs.h, WrenTabs.h).
typedef enum WrenSplitLayout {
  // The first tab on the left, the second on the right.
  WREN_SPLIT_SIDE_BY_SIDE = 0,
  // The first tab above the second.
  WREN_SPLIT_STACKED = 1,
} WrenSplitLayout;

// A group's or a split's ID as text, for a page or a file. The text is
// Chromium's own form: 32 upper-case hexadecimal digits, `high` first. An ID of
// all zeros, meaning none, is 32 zeros. The size includes the NUL. These four
// functions may be called on any thread at any time.
#define WREN_ID_TEXT_SIZE 33
WREN_API void Wren_FormatTabGroupID(WrenTabGroupID id,
                                    char text[WREN_ID_TEXT_SIZE]);
// Reads what Wren_FormatTabGroupID writes. For any other text, it returns
// false and sets `id` to all zeros. Other text includes another length, lower
// case, and anything but hexadecimal digits.
WREN_API bool Wren_ParseTabGroupID(const char* text, WrenTabGroupID* id);
WREN_API void Wren_FormatSplitID(WrenSplitID id, char text[WREN_ID_TEXT_SIZE]);
WREN_API bool Wren_ParseSplitID(const char* text, WrenSplitID* id);

typedef enum WrenResult {
  WREN_OK = 0,
  // The Profile or Browser has closed.
  WREN_ERROR_CLOSED = 1,
  // No open tab has this ID.
  WREN_ERROR_TAB_UNAVAILABLE = 2,
  // No such Profile, or Chromium could not load it.
  WREN_ERROR_PROFILE_UNAVAILABLE = 3,
  // The call is not allowed here. Chromium's policy may forbid it, such as
  // off-the-record browsing, or the call is not allowed in this state.
  WREN_ERROR_NOT_ALLOWED = 4,
  // An argument is missing or malformed. Examples are an invalid URL, and
  // tabs from different Browsers in one call.
  WREN_ERROR_INVALID_ARGUMENT = 5,
  // No open tab group has this ID.
  WREN_ERROR_GROUP_UNAVAILABLE = 6,
  // The tab cannot go back or forward now, has no page yet, or has no history
  // entry with this ID.
  WREN_ERROR_NAVIGATION_UNAVAILABLE = 7,
  // No open split has this ID.
  WREN_ERROR_SPLIT_UNAVAILABLE = 8,
  // No side panel with this ID is available in the Browser now.
  WREN_ERROR_PANEL_UNAVAILABLE = 9,
  // The popover request has closed. See WrenUI.h.
  WREN_ERROR_POPOVER_CLOSED = 10,
  // The page token is not that of the Browser's current page (WrenUI.h). The
  // tab navigated, or another tab became active, since it was read.
  WREN_ERROR_STALE_PAGE = 11,
  // The suggestions have changed since this WrenOmniboxResult was read. See
  // WrenOmnibox.h.
  WREN_ERROR_STALE_RESULT = 12,
  // Chromium does not have this download. See WrenDownloads.h.
  WREN_ERROR_DOWNLOAD_UNAVAILABLE = 13,
  // No bookmark or folder of the Profile has this ID. See WrenBookmarks.h.
  WREN_ERROR_BOOKMARK_UNAVAILABLE = 14,
  // A page cancelled the call with beforeunload, or the downloads warning
  // did, so nothing was done. See Wren_CloseBrowsers, Wren_CloseTabs and
  // Wren_DeleteProfile.
  WREN_ERROR_CANCELLED = 15,
  // The tab's page gave no picture: it is discarded, crashed or of no size,
  // or drew nothing in time. See Wren_CaptureTab.
  WREN_ERROR_NO_IMAGE = 16,
  // The context menu has closed, or never existed. See WrenContextMenus.h.
  WREN_ERROR_CONTEXT_MENU_CLOSED = 17,
  // The system refused, such as Windows' registry a write. See
  // Wren_WindowsRegisterApp.
  WREN_ERROR_SYSTEM = 18,
  // The tab's or web view's page is not loaded, or went before the call was
  // done. See Wren_RunScript (WrenPageScripts.h).
  WREN_ERROR_PAGE_UNAVAILABLE = 19,
  // The script threw. See Wren_RunScript.
  WREN_ERROR_SCRIPT = 20,
  // No whole answer came from the network. See Wren_Fetch (WrenFetch.h).
  WREN_ERROR_NETWORK = 21,
  // The answer is larger than the call takes. See Wren_Fetch.
  WREN_ERROR_TOO_LARGE = 22,
} WrenResult;

// Receives the result of a call that answers later, from the event loop.
typedef void (*WrenResultCallback)(void* context, WrenResult result);
// Receives a Browser a call made, from the event loop, as Wren_CreateBrowser
// does (WrenBrowser.h). On success `browser` carries one reference. On failure
// `browser` is NULL and `result` says why.
typedef void (*WrenBrowserCallback)(void* context,
                                    WrenResult result,
                                    WrenBrowser* browser);

// Where a call puts a new or a moved tab.
typedef struct WrenTabOptions {
  // Where to insert the tab. WREN_INDEX_END, or an index past the end, adds it
  // at the end.
  size_t index;

  bool activate;
} WrenTabOptions;

// A picture of a tab's page (WrenCapture.h), or the icon of one of its history
// entries (WrenNavigation.h).
typedef struct WrenTabImage {
  // The encoded picture, borrowed until the callback returns.
  const uint8_t* data;
  size_t size;
  // In pixels.
  int width;
  int height;
} WrenTabImage;

// Receives the result of Wren_CaptureTab, or of Wren_ReadNavigationEntryFavicon
// (WrenNavigation.h), from the event loop. `image` is NULL unless `result` is
// WREN_OK.
typedef void (*WrenTabImageCallback)(void* context,
                                     WrenResult result,
                                     WrenTabID tab,
                                     const WrenTabImage* image);

// Why a page is gone, for a tab (WrenTabs.h) or a web view (WrenWebView.h).
typedef enum WrenTabCrash {
  WREN_TAB_CRASH_NONE = 0,
  // The page's renderer crashed.
  WREN_TAB_CRASH_CRASHED = 1,
  // The system or chrome://kill killed the page's renderer, or the renderer
  // failed to start.
  WREN_TAB_CRASH_KILLED = 2,
  // The renderer ran out of memory.
  WREN_TAB_CRASH_OUT_OF_MEMORY = 3,
} WrenTabCrash;

// How a tab was opened from another (WrenTabState.opened_as in WrenTabs.h),
// or would be (WrenOpenTabRequest.opened_as in WrenNavigation.h).
typedef enum WrenTabOpenedAs {
  // No tab opened it: the app, an extension or a restore made it.
  WREN_TAB_OPENED_AS_NONE = 0,
  // A tab in front, as a link with target=_blank opens.
  WREN_TAB_OPENED_AS_FOREGROUND_TAB = 1,
  // A tab behind, as a Cmd-click, a middle click or Open Link in New Tab
  // opens.
  WREN_TAB_OPENED_AS_BACKGROUND_TAB = 2,
  // A new window, as a Shift-click or Open Link in New Window opens.
  WREN_TAB_OPENED_AS_WINDOW = 3,
  // A popup, as window.open with a size or "popup" opens.
  WREN_TAB_OPENED_AS_POPUP = 4,
} WrenTabOpenedAs;

// Where a page opens, for a suggestion (WrenOmnibox.h) or a bookmark
// (WrenBookmarks.h).
typedef enum WrenOpenDisposition {
  WREN_OPEN_CURRENT_TAB = 0,
  // A new tab, shown. In Chrome, Alt-Enter or a middle click.
  WREN_OPEN_NEW_TAB = 1,
  // A new tab, behind the current one.
  WREN_OPEN_BACKGROUND_TAB = 2,
  // A new window, as Shift-Enter opens in Chrome. That is a new normal
  // Browser, which on_browser_opened gives the app.
  WREN_OPEN_NEW_WINDOW = 3,
  // The tab that already has the suggestion's page (has_tab), in whichever
  // Browser it is.
  WREN_OPEN_SWITCH_TO_TAB = 4,
  // The current tab, in place of its page in the back and forward list, as
  // Wren_ReplacePage (WrenNavigation.h). For the first page opened from a New
  // Tab page that Back should not return to.
  WREN_OPEN_REPLACE_PAGE = 5,
} WrenOpenDisposition;

// A content setting. Each has an icon in the address field (WrenToolbar.h),
// and a bubble whose content is in WrenUI.h.
typedef enum WrenContentSetting {
  WREN_CONTENT_SETTING_COOKIES = 0,
  WREN_CONTENT_SETTING_IMAGES = 1,
  WREN_CONTENT_SETTING_JAVASCRIPT = 2,
  WREN_CONTENT_SETTING_POPUPS = 3,
  WREN_CONTENT_SETTING_GEOLOCATION = 4,
  // Insecure content on a secure page.
  WREN_CONTENT_SETTING_MIXED_SCRIPT = 5,

  WREN_CONTENT_SETTING_PROTOCOL_HANDLERS = 6,
  // The camera or microphone.
  WREN_CONTENT_SETTING_MEDIA = 7,

  WREN_CONTENT_SETTING_ADS = 8,
  WREN_CONTENT_SETTING_AUTOMATIC_DOWNLOADS = 9,
  WREN_CONTENT_SETTING_MIDI = 10,
  WREN_CONTENT_SETTING_SOUND = 11,
  // A redirect by a frame was blocked.
  WREN_CONTENT_SETTING_REDIRECT = 12,

  WREN_CONTENT_SETTING_SENSORS = 13,
  WREN_CONTENT_SETTING_CLIPBOARD = 14,
  WREN_CONTENT_SETTING_STORAGE_ACCESS = 15,
  WREN_CONTENT_SETTING_NOTIFICATIONS = 16,
} WrenContentSetting;

// A bookmark or folder (WrenBookmarks.h, WrenUI.h). WREN_NO_BOOKMARK means
// none.
typedef int64_t WrenBookmarkID;
#define WREN_NO_BOOKMARK 0

// A download (WrenDownloads.h). Unique for the life of the process, and never
// reused. WREN_NO_DOWNLOAD means none.
typedef uint64_t WrenDownloadID;
#define WREN_NO_DOWNLOAD 0
// A prompt before closing or quitting with downloads in progress
// (WrenDownloads.h). Unique for the life of the process.
typedef uint64_t WrenDownloadsPromptID;

// A popover request (WrenUI.h). Unique for the life of the process, and never
// reused. WREN_NO_POPOVER means none.
typedef uint64_t WrenPopoverID;
#define WREN_NO_POPOVER 0

// A context menu, the app's or Chromium's (WrenContextMenus.h). Unique for the
// life of the process, and never reused. WREN_NO_CONTEXT_MENU means none.
typedef uint64_t WrenContextMenuID;
#define WREN_NO_CONTEXT_MENU ((WrenContextMenuID)0)

// Structs other headers define, declared here so each header compiles alone.
typedef struct WrenChange WrenChange;              // WrenChanges.h
typedef struct WrenAppDelegate WrenAppDelegate;    // WrenAppDelegate.h
typedef struct WrenScheme WrenScheme;              // WrenSchemes.h
typedef struct WrenAppExtension WrenAppExtension;  // WrenExtensions.h
typedef struct WrenNativeHost WrenNativeHost;      // WrenExtensions.h
typedef struct WrenUserAgent WrenUserAgent;        // WrenUserAgent.h
typedef struct WrenPopoverRequest WrenPopoverRequest;
typedef struct WrenNavigationRequest WrenNavigationRequest;
typedef struct WrenOpenTabRequest WrenOpenTabRequest;
typedef struct WrenOpenTabAnswer WrenOpenTabAnswer;
typedef struct WrenDownloadsPrompt WrenDownloadsPrompt;
typedef struct WrenQuitPrompt WrenQuitPrompt;
typedef struct WrenWindowRequest WrenWindowRequest;
// Defined in WrenExtensions.h, "App extensions".
typedef struct WrenProfileExtensionsRequest WrenProfileExtensionsRequest;
// Defined in WrenApp.h, "Requests to open URLs".
typedef struct WrenOpenURLsRequest WrenOpenURLsRequest;
// Defined in WrenContextMenus.h, "Chromium's context menus".
typedef struct WrenContextMenuRequest WrenContextMenuRequest;
typedef struct WrenShortcutEvent WrenShortcutEvent;  // WrenKeyboard.h
typedef struct WrenKeyEvent WrenKeyEvent;            // WrenKeyboard.h

// Chromium's kinds of Browser. Chromium's floating kind is a Document
// Picture-in-Picture window or a page's always-on-top popup, and is
// WREN_BROWSER_PICTURE_IN_PICTURE or WREN_BROWSER_POPUP. What a Browser's
// window shows comes from Wren_GetWindowFeatures, not from its type, because
// two popups can differ.
typedef enum WrenBrowserType {
  // A tabbed window.
  WREN_BROWSER_NORMAL = 0,
  // A page's popup, opened by window.open with features, or a window
  // Chromium opened.
  WREN_BROWSER_POPUP = 1,
  // Undocked DevTools.
  WREN_BROWSER_DEVTOOLS = 2,
  // An installed web app's window.
  WREN_BROWSER_APP = 3,
  // An extension's popup window, from chrome.windows.create with type
  // "popup", or a web app's popup.
  WREN_BROWSER_APP_POPUP = 4,
  // A Document Picture-in-Picture window, when Chromium gives it a Browser.
  WREN_BROWSER_PICTURE_IN_PICTURE = 5,
} WrenBrowserType;

// The parts of a window Chrome gives a Browser. Bits of
// Wren_GetWindowFeatures.
typedef enum WrenWindowFeatures {
  WREN_WINDOW_FEATURE_TITLE_BAR = 1u << 0,
  WREN_WINDOW_FEATURE_TAB_STRIP = 1u << 1,
  // Navigation buttons, extensions and the rest of Chrome's toolbar.
  WREN_WINDOW_FEATURE_TOOLBAR = 1u << 2,
  // The address. Without a toolbar, Chrome shows it read-only, as in a popup.
  WREN_WINDOW_FEATURE_LOCATION_BAR = 1u << 3,

  WREN_WINDOW_FEATURE_BOOKMARK_BAR = 1u << 4,
} WrenWindowFeatures;

// --- Version ----------------------------------------------------------------

// Returns the framework's WREN_API_VERSION. May be called at any time.
WREN_API uint32_t Wren_GetAPIVersion(void);

typedef struct WrenVersionInfo {
  const char* wren_version;      // "0.1.0" in a release, "0.1.0-dev" otherwise
  const char* chromium_version;  // for example "155.0.8059.12"
  const char* chromium_commit;
  uint32_t patch_revision;  // Wren's Chromium patch series
} WrenVersionInfo;

// Fills `info` with static strings. May be called at any time.
WREN_API void Wren_GetVersionInfo(WrenVersionInfo* info);

// --- Owned copies -----------------------------------------------------------

// Frees memory returned by a Wren_Copy* function that allocates a struct for
// the caller, such as Wren_CopyTabs or Wren_CopyOmnibox. NULL is ignored. May
// be called on any thread at any time, including after Wren_Main returns.
WREN_API void Wren_Free(const void* memory);

// --- Work from other threads -------------------------------------------------
//
// For an app that runs another event loop beside Wren's, such as an embedded
// runtime's: its thread waits for its own work, then hands the work to the
// main thread, where Wren's calls are made.

// Runs or discards work an app posted. `context` is the app's.
typedef void (*WrenPostedWork)(void* context);

// Asks Wren to run `run` on the main thread, from the event loop. It may be
// called on any thread, the main thread included, and wakes the event loop if
// it is waiting. It makes no other function callable off the main thread.
//
// - `run` never runs inside this call, or inside a Chromium notification. So
//   it may call any function, as on_changed may.
// - Work posted from one thread runs in the order it was posted. There is no
//   order between threads, or against Wren's own callbacks.
// - It also runs inside a nested loop where Chromium lets tasks run, such as
//   while a context menu is open.
// - Work that has not run when the event loop ends is discarded: `discard`
//   runs instead, on the main thread, before Wren_Main returns. `discard` may
//   be NULL. On SIGTERM nothing more runs, as on_will_quit does not.
//
// Returns WREN_OK once Wren has the work. Then exactly one of `run` and
// `discard` runs. Otherwise neither runs, and `context` is still the app's:
//
// - WREN_ERROR_NOT_ALLOWED before on_ready
// - WREN_ERROR_CLOSED once the event loop has ended
// - WREN_ERROR_INVALID_ARGUMENT for a NULL `run`
WREN_API WrenResult Wren_PostToMainThread(WrenPostedWork run,
                                          WrenPostedWork discard,
                                          void* context);

// As Wren_PostToMainThread, but `run` runs once `delay_ms` milliseconds have
// passed, by a clock that stops while the Mac sleeps, as GCD's does. Work
// due at the same time runs in the order it was posted. There is no way to
// cancel it: an app that may not want it keeps a flag in `context`. A delay
// of 0 is Wren_PostToMainThread's. Work still waiting when the event loop
// ends is discarded, as there. It also returns WREN_ERROR_INVALID_ARGUMENT
// for a negative delay.
WREN_API WrenResult Wren_PostToMainThreadAfter(int64_t delay_ms,
                                               WrenPostedWork run,
                                               WrenPostedWork discard,
                                               void* context);

#ifdef __cplusplus
}  // extern "C"
#endif

// What changed, as on_changed reports it.
#include "WrenChanges.h"
// The app's callbacks.
#include "WrenAppDelegate.h"
// Profiles, avatars, colours, clearing data, passwords and autofill.
#include "WrenProfile.h"
// A Profile's browsing history.
#include "WrenHistory.h"
// Browsers, windows, full screen and side panels.
#include "WrenBrowser.h"
// A Profile's cookies and its cookie settings.
#include "WrenCookies.h"
// HTTP requests sent as a Profile.
#include "WrenFetch.h"
// Two tabs side by side.
#include "WrenSplitTabs.h"
// Tabs, groups, a tab's view and DevTools.
#include "WrenTabs.h"
// A tab's navigation, and watching it.
#include "WrenNavigation.h"
// Pictures of a tab's page.
#include "WrenCapture.h"
// Chromium's infobars as tab state.
#include "WrenInfoBars.h"
// Extensions' actions and the installed list.
#include "WrenExtensions.h"
// Anchors, page actions and content setting icons.
#include "WrenToolbar.h"
// Downloads, the download button, and the prompts before closing or quitting.
#include "WrenDownloads.h"
// Chromium's popovers as requests and data. It includes WrenUnstableUI.h,
// which has Chrome's sentences and the layout of its bubbles, and is
// unstable.
#include "WrenUI.h"
// Prompts and toasts as data, for the app that draws its own.
#include "WrenPrompts.h"
// Chromium's omnibox as data.
#include "WrenOmnibox.h"
// A Profile's search engines.
#include "WrenSearchEngines.h"
// A Profile's bookmarks as state.
#include "WrenBookmarks.h"
// Chromium's session restore and closed tabs.
#include "WrenSession.h"
// The app's own URL schemes.
#include "WrenSchemes.h"
// The app's own CSS and JavaScript in pages.
#include "WrenPageScripts.h"
// The user agent pages see, by site and by tab.
#include "WrenUserAgent.h"
// Pages the app places that are not tabs.
#include "WrenWebView.h"
// Chromium's DevTools Protocol, for a tab, a web view or the browser.
#include "WrenDevToolsProtocol.h"
// Chromium's commands, run by the app.
#include "WrenCommands.h"
// The app's shortcuts.
#include "WrenKeyboard.h"
// Menus the app describes as data.
#include "WrenMenus.h"
// Context menus, the app's and Chromium's.
#include "WrenContextMenus.h"
// The system clipboard.
#include "WrenClipboard.h"
// Quitting, relaunching and updates, and the default browser.
#include "WrenApp.h"
// Wren_Main and the startup settings. It comes after WrenSchemes.h,
// WrenExtensions.h and WrenUserAgent.h, whose types it uses.
#include "WrenStartup.h"

#endif  // WREN_PUBLIC_WREN_H_
