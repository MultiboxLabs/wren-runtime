// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: the app's life after startup, and its place in the system (C API).
// Wren.h includes this header. Wren.h also explains threads and handles.
//
// This header has quitting, with Warn Before Quitting and the app's own
// warning, relaunching and the app's updates, and being the default browser.

#ifndef WREN_PUBLIC_WREN_APP_H_
#define WREN_PUBLIC_WREN_APP_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// --- Quitting ---------------------------------------------------------------

// Asks the app to quit. A page may cancel the quit with beforeunload. With
// downloads in progress, the user or the app may cancel it
// (on_downloads_prompt). Otherwise on_quit_committed runs, every Browser gets
// on_browser_closed, then on_will_quit runs, and Wren_Main returns
// WREN_EXIT_NORMAL.
//
// It never warns, whether or not Warn Before Quitting is on: only the Quit
// item's key does (on_quit_prompt). An app that wants the user to confirm
// asks first, then calls this.
WREN_API void Wren_Quit(void);

// Warn Before Quitting, Chrome's setting. While it is on, the Quit item's key
// warns before quitting (on_quit_prompt). It is on unless the user or policy
// turned it off. Chrome's menu item and chrome://settings change it too, and
// WREN_CHANGE_QUIT_WARNING reports every change.
//
// Windows has no Warn Before Quitting. There it reads off and not managed,
// Wren_SetQuitWarning returns WREN_ERROR_NOT_ALLOWED, and on_quit_prompt never
// runs.
typedef struct WrenQuitWarningState {
  // ⌘Q warns before quitting.
  bool on;
  // Policy sets it, and Wren_SetQuitWarning refuses to change it.
  bool managed;
} WrenQuitWarningState;

// Fills `state`. Returns WREN_ERROR_INVALID_ARGUMENT for NULL `state`, and
// WREN_ERROR_NOT_ALLOWED before on_ready or after quit.
WREN_API WrenResult Wren_GetQuitWarningState(WrenQuitWarningState* state);

// Turns Warn Before Quitting on or off for every Profile, and for later
// launches. Returns WREN_ERROR_NOT_ALLOWED when policy sets it, as Chrome's
// menu item is disabled then, or inside a callback that runs inside
// Chromium's call.
WREN_API WrenResult Wren_SetQuitWarning(bool on);

// The ID of a quit prompt, unique for the life of the process.
typedef uint64_t WrenQuitPromptID;

// Chromium is about to warn before quitting (on_quit_prompt).
struct WrenQuitPrompt {
  WrenQuitPromptID prompt;
  // The key was pressed again while this prompt, which the app answered
  // WREN_POPOVER_APP, is open.
  bool again;
};

// Answers a prompt for which the app answered WREN_POPOVER_APP. With `quit`,
// the app quits, as Wren_Quit does, without a warning. Without it, the app
// keeps running.
//
// One prompt is open at a time, and Wren never withdraws it. A quit from
// elsewhere goes on while it is open. If a page's beforeunload cancels that
// quit, the prompt is still open.
//
// Returns WREN_ERROR_POPOVER_CLOSED for a prompt already answered, or once the
// app has quit, and WREN_ERROR_NOT_ALLOWED inside a callback that runs inside
// Chromium's call.
WREN_API WrenResult Wren_AnswerQuitPrompt(WrenQuitPromptID prompt, bool quit);

// --- Relaunching and updates ------------------------------------------------
//
// The app updates itself with an updater of its own, such as Sparkle. Wren
// does not check for or install updates. It lets the app:
//
// - Tell Chromium's About page (Settings > About) what its updater is doing.
//   With no updater, the page has no update line.
// - Hear when the About page asks for a check (on_update_check).
// - Relaunch as Chrome does, keeping the session, and hand a relaunch to its
//   updater, which installs before it launches the app again.
// - Learn at the next launch that the last session ended in a relaunch
//   (WrenSessionState.relaunched).
//
// About's Relaunch button, chrome://restart and chrome://flags relaunch the
// same way as Wren_Relaunch.

// What the app's updater is doing.
typedef enum WrenUpdateStatus {
  // The app has no updater, or tells Chromium nothing. About has no update
  // line. The state at launch.
  WREN_UPDATE_NONE = 0,
  // Checking for an update.
  WREN_UPDATE_CHECKING = 1,
  // Downloading or installing an update, with `progress`.
  WREN_UPDATE_DOWNLOADING = 2,
  // The app is up to date.
  WREN_UPDATE_UP_TO_DATE = 3,
  // An update is ready, and a relaunch finishes it. About shows its Relaunch
  // button.
  WREN_UPDATE_READY = 4,
  // The check or the update failed, with `message`.
  WREN_UPDATE_FAILED = 5,
} WrenUpdateStatus;

typedef struct WrenUpdateState {
  WrenUpdateStatus status;
  // WREN_UPDATE_DOWNLOADING: done so far, from 0 to 100, or -1 if not known.
  // 0 otherwise.
  int progress;
  // WREN_UPDATE_READY: the update's version, or NULL. UTF-8.
  const char* version;
  // WREN_UPDATE_FAILED: what went wrong, as plain text, or NULL. UTF-8.
  const char* message;
} WrenUpdateState;

// Tells Chromium's About page what the app's updater is doing. Every open
// About page shows it at once, and later ones show it as they open. Wren
// copies the strings.
//
// Allowed inside Chromium's calls, as it changes no Browser. Returns
// WREN_ERROR_INVALID_ARGUMENT for an unknown status, a progress out of range,
// a string that is not UTF-8, or a field the status does not take.
WREN_API WrenResult Wren_SetUpdateState(const WrenUpdateState* state);

// Quits and launches the app again, as Chrome's Relaunch does. Each Profile's
// session is kept, session-only cookies and site data included. Pages are
// asked first with beforeunload, and one may cancel, as for Wren_Quit. A
// relaunch a page cancels is forgotten, as in Chrome. Then on_quit_committed
// runs, and Wren_IsRelaunching is true from there.
WREN_API void Wren_Relaunch(void);

// True while the app quits to relaunch, by Wren_Relaunch or by Chromium's
// own relaunch. The app's on_quit_committed reads it to tell a relaunch from
// a quit.
WREN_API bool Wren_IsRelaunching(void);

// Hands the relaunch to the app: Chromium will not launch the app again.
// Something else does, such as an updater that installs the update first.
// Everything else stays as for Chromium's relaunch: the session is kept, and
// the next launch's last session reads `relaunched`.
//
// Only inside on_quit_committed while relaunching. Returns
// WREN_ERROR_NOT_ALLOWED elsewhere. An app that hands a relaunch over must
// also tell its updater to launch the app, or the app stays quit.
WREN_API WrenResult Wren_LeaveRelaunchToApp(void);

// --- The default browser ----------------------------------------------------
//
// Whether the app is the browser the system opens web links with, and asking
// the user to make it so, as Chrome's Settings do. The app is the default
// browser when it opens http links. For macOS to offer it, its Info.plist
// declares the http and https schemes and the HTML type (`wren bundle`'s
// `urlSchemes` and `documentTypes`). On Windows only Windows' Settings can
// make an app the default browser, and the user chooses there for http and
// https.

typedef enum WrenDefaultBrowser {
  // The system did not say, or on macOS the app has no bundle ID.
  WREN_DEFAULT_BROWSER_UNKNOWN = 0,

  WREN_DEFAULT_BROWSER_NO = 1,
  WREN_DEFAULT_BROWSER_YES = 2,
} WrenDefaultBrowser;

typedef struct WrenDefaultBrowserState {
  WrenDefaultBrowser state;
  // False where the DefaultBrowserSettingEnabled policy is off. Chrome's
  // Settings disable their button then, and Wren_SetDefaultBrowser refuses.
  bool can_set;
} WrenDefaultBrowserState;

// Receives the answer of Wren_GetDefaultBrowserState or
// Wren_SetDefaultBrowser, from the event loop. `state` is NULL unless
// `result` is WREN_OK, and borrowed until the callback returns.
typedef void (*WrenDefaultBrowserCallback)(
    void* context,
    WrenResult result,
    const WrenDefaultBrowserState* state);

// Asks the system whether the app is the default browser, off the main thread,
// and gives the answer to `callback` from the event loop. The call returns at
// once. `callback` is required. It is not called before on_ready, or once the
// app quits.
//
// From the first call, or the first Wren_SetDefaultBrowser, Wren asks again
// each time the app becomes active, and reports WREN_CHANGE_DEFAULT_BROWSER
// whenever an answer differs from the one before. Someone who changes the
// default browser in System Settings, or in Windows' Settings, leaves the app
// to do so. A change made while the app stays active is seen the next time it
// becomes active.
WREN_API void Wren_GetDefaultBrowserState(WrenDefaultBrowserCallback callback,
                                          void* context);

// Asks macOS to make the app the default browser, as Chrome's Settings do.
// macOS asks the user, and `callback` gets the answer from the event loop
// about when its prompt goes away: WREN_DEFAULT_BROWSER_YES if the user
// accepted, else what the default browser is. The call returns at once.
// `callback` is required. It is not called before on_ready, or once the app
// quits. There is no time limit: the user may leave the prompt open.
//
// - While a prompt is open, another call does not ask macOS again. It gets
//   the open prompt's answer.
// - The app's windows stay where they are. macOS's prompt comes in front.
//
// On Windows, Wren opens Windows' Settings at the app's page, as Chrome does,
// and Settings comes in front. Settings says nothing when the user closes it
// unchanged. So `callback` gets the answer once the user has chosen for both
// http and https, once the app next becomes active, or after two minutes,
// whichever comes first.
//
// `callback` gets WREN_ERROR_NOT_ALLOWED where the DefaultBrowserSettingEnabled
// policy is off, or for a call made inside a callback that runs inside
// Chromium's call.
WREN_API void Wren_SetDefaultBrowser(WrenDefaultBrowserCallback callback,
                                     void* context);

#if defined(_WIN32)
// --- Windows: the app's registration ----------------------------------------
//
// The app's installer registers it with Windows, which then lists it in
// Default Apps and Open With and opens it for its URL schemes and file types
// (wren-app.json's urlSchemes, and documentTypes with their extensions). A
// browser, an app that lists http and https, is also in Windows' list of
// browsers. Only what the manifest lists is registered, never Chromium's own
// schemes and file types. An app installed under Program Files is registered
// for every user of the computer, which needs an administrator's rights, and
// any other for the user who runs the call. The keys, ProgIDs and
// AppUserModelID are named from the manifest's bundleId. A registered app's
// notifications are Windows' own, with its name and icon, and a click on
// one, even after the app quits, starts the app and reaches the page; an
// app that isn't registered shows Chromium's own popups.
//
// Both run before Wren_Main, from WrenAppMain, as an installer's hook does,
// and return WREN_ERROR_NOT_ALLOWED once it has started, or in an executable
// `wren bundle` did not make. An installer that only runs commands can run
// the app's executable with --wren-register-app or --wren-unregister-app
// (=state for WREN_WINDOWS_UNREGISTER_APP_STATE) instead, which do the same
// without loading the app's DLL and exit with the WrenResult. Neither opens a
// window.

// Registers the app, replacing what an earlier registration wrote, so an
// installer runs it on install and on every update. A URL scheme another
// program already opens is left to it, and the user can choose the app for
// it in Windows' Settings. WREN_ERROR_NOT_ALLOWED for an app installed
// machine-wide without an administrator's rights; WREN_ERROR_SYSTEM if
// Windows refused a write, which leaves nothing registered.
// Wren_SetDefaultBrowser and a page's navigator.registerProtocolHandler write
// the same registration.
WREN_API WrenResult Wren_WindowsRegisterApp(void);

typedef enum WrenWindowsUnregisterFlags {
  // Also delete the app's own registry key, Software\<company>\<bundleId>,
  // where Chromium keeps state of the app's profiles: for an uninstall that
  // also deletes the app's data folder.
  WREN_WINDOWS_UNREGISTER_APP_STATE = 1u << 0,
} WrenWindowsUnregisterFlags;

// Removes the app's registration and its Jump List, as an installer's
// uninstall does. Removing what isn't there succeeds. `flags` is a mask of
// WrenWindowsUnregisterFlags; WREN_ERROR_INVALID_ARGUMENT for any other bit.
WREN_API WrenResult Wren_WindowsUnregisterApp(uint32_t flags);
#endif

// --- Requests to open URLs --------------------------------------------------
//
// What on_open_urls gets (WrenAppDelegate.h): the URLs, and where the request
// came from when the system says. Only macOS says. On a platform that cannot
// tell, every request is WREN_OPEN_URLS_SOURCE_UNKNOWN, with no app. On Windows
// a request is a launch's arguments, the one that started the app (after
// on_ready) or a later one: each URL, whatever its scheme, and each file, as a
// file: URL. Nothing names its sender.

// Where a request to open URLs came from.
typedef enum WrenOpenURLsSource {
  // The system did not say, or the sender had gone, as a command such as
  // `open` has by the time the app reads it. A call the app makes itself to
  // its NSApplicationDelegate's -application:openURLs: is also unknown.
  WREN_OPEN_URLS_SOURCE_UNKNOWN = 0,
  // An app on this computer: a link clicked in it, or a file it opened.
  WREN_OPEN_URLS_SOURCE_APP = 1,
  // Handoff from another device. The system does not say which device.
  WREN_OPEN_URLS_SOURCE_HANDOFF = 2,
} WrenOpenURLsSource;

// The system asked the app to open URLs (on_open_urls). Valid only during the
// call. The strings are UTF-8.
struct WrenOpenURLsRequest {
  // 1 or more.
  const char* const* urls;
  size_t url_count;
  WrenOpenURLsSource source;
  // For WREN_OPEN_URLS_SOURCE_APP. Each is NULL when unknown. On macOS,
  // app_id is the bundle ID, app_name the name Finder shows, and app_path
  // the .app. A helper inside an app reports the app around it. A program
  // in no app has only its file name, as app_name.
  const char* app_id;
  const char* app_name;
  const char* app_path;
};

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_APP_H_
