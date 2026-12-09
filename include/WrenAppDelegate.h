// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: the app's callbacks, and the answers some of them return (C API).
// Wren.h includes this header. Wren.h also explains threads and handles. This
// header says which callbacks run inside Chromium's call, and what they may
// do there.

#ifndef WREN_PUBLIC_WREN_APP_DELEGATE_H_
#define WREN_PUBLIC_WREN_APP_DELEGATE_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// What the app wants for a popover Chromium is about to open (WrenUI.h).
typedef enum WrenPopoverAnswer {
  // Chromium's own popover, as if there were no handler.
  WREN_POPOVER_CHROMIUM = 0,
  // The app shows its own popover. The request stays open until the app
  // closes it or Wren withdraws it.
  WREN_POPOVER_APP = 1,
  // Nothing is shown. A prompt counts as dismissed without a decision.
  WREN_POPOVER_NONE = 2,
} WrenPopoverAnswer;

// What the app wants for a watched tab's navigation (WrenNavigation.h).
typedef enum WrenNavigationAnswer {
  // The navigation goes ahead.
  WREN_NAVIGATION_ALLOW = 0,
  // The navigation stops. The tab stays on its page, with no error page.
  WREN_NAVIGATION_CANCEL = 1,
  // The navigation stops, and its URL opens in a new tab in front, as a link
  // with target=_blank opens. The tab stays on its page.
  WREN_NAVIGATION_OPEN_IN_NEW_TAB = 2,
} WrenNavigationAnswer;

// Callbacks inside Chromium's call. Most callbacks run from the event loop,
// and may call any function. Those whose comments say they run inside
// Chromium's call run while Chromium is in the middle of its own work, and
// answer it before it goes on. They are on_popover, on_fullscreen,
// on_downloads_prompt, on_quit_prompt, on_quit_committed, on_navigation,
// on_context_menu, on_shortcut, on_key and on_open_tab. Each may read anything.
// But until it returns, Wren refuses calls that change Profiles, Browsers,
// tabs, navigation, anchors, extension actions, popovers or full screen. They
// return WREN_ERROR_NOT_ALLOWED, or report it to their callback.
// Wren_AttachBrowserToView does nothing. So answer at once, and do that work
// afterwards, for example from a dispatched block or Wren_PostToMainThread.
// Wren_Quit, which takes effect later, is allowed, and so are retaining and
// releasing handles.
//
// on_profile_extensions also runs inside Chromium's call, and may make no Wren
// calls at all.

// What the app wants for a key that ran an entry of its shortcut list
// (WrenKeyboard.h).
typedef enum WrenShortcutAnswer {
  // The app handled the key. Wren runs a command entry's command, and the key
  // goes no further.
  WREN_SHORTCUT_HANDLED = 0,
  // The key goes on as if no entry matched: to the page, or past it.
  WREN_SHORTCUT_PASS = 1,
} WrenShortcutAnswer;

// What the app wants for a key in a page, which on_key heard
// (WrenKeyboard.h).
typedef enum WrenKeyAnswer {
  // The key goes on: to the page before it, or to the entries after the page
  // after it.
  WREN_KEY_PASS = 0,
  // The app takes the key, and it goes no further. Before the page, the page
  // sees none of that key press. After the page, the shortcut list's entries
  // after the page do not run. It does nothing for a key the page used.
  WREN_KEY_TAKE = 1,
} WrenKeyAnswer;

// The app's callbacks. They run on the main thread. Only on_browser_opened is
// required.
struct WrenAppDelegate {
  void* context;
  // Chromium's browser process is running. Create windows now. Wren opens no
  // Browser and no window by itself.
  //
  // On macOS it runs before AppKit's event loop starts. So an accessory app
  // sets its activation policy here, because a Wren app cannot declare
  // LSUIElement.
  void (*on_ready)(void* context);
  // Required. Chromium opened a Browser the app did not create, and wants it
  // shown. It may be a popup, a window.open, an extension's window, undocked
  // DevTools, or a restored window.
  //
  // The app receives one reference. It shows the Browser in a window of its
  // own, or closes it with Wren_CloseBrowsers. `opener` is the Browser of the
  // tab that opened the Browser's first tab (WrenTabState.opened_by, set
  // already), or NULL when no tab opened it or the app does not know that
  // tab's Browser.
  //
  // Wren_IsBrowserActive tells how Chromium wants it shown. If true, show the
  // window and make it key. If false, Chromium showed it without activating
  // it, as for a window an extension opens unfocused. Order the window in
  // behind the key window, without making it key.
  void (*on_browser_opened)(void* context,
                            WrenBrowser* browser,
                            WrenBrowserType type,
                            WrenBrowser* opener);
  // Something Wren reports changed. See WrenChange. `changes` is valid only
  // during the call.
  void (*on_changed)(void* context, const WrenChange* changes, size_t count);
  // The Browser closed, for any reason. Wren reports no more changes to it.
  void (*on_browser_closed)(void* context, WrenBrowser* browser);
  // The user clicked the Dock icon while the app was running. AppKit's default
  // handling also runs. Windows has no such click, so it never runs there.
  void (*on_reopen)(void* context, bool has_visible_windows);
  // The system asked the app to open URLs, through an open-URL Apple Event, a
  // file or Handoff. Wren opens nothing itself. The app declares its own URL
  // schemes and document types in Info.plist. `request` says where the URLs
  // came from, and is valid only during the call (WrenApp.h).
  //
  // On Windows the request is a second launch of the app with URLs on its
  // command line. The second launch hands them to the running app and ends,
  // and they arrive here.
  void (*on_open_urls)(void* context, const WrenOpenURLsRequest* request);
  // The app is quitting. Runs once, after on_quit_committed and every
  // on_browser_closed.
  void (*on_will_quit)(void* context);
  // Chromium wants the app's address field focused for the Browser's active
  // tab, such as when Wren_FocusTab finds the New Tab page, or for Search the
  // Web in Chrome's menu. Wren_GetLocationFocus says which (WrenOmnibox.h).
  // Runs from the event loop.
  void (*on_focus_location_bar)(void* context, WrenBrowser* browser);
  // Chromium is about to open one of its popovers. The app answers whether the
  // popover is Chromium's, the app's, or none. NULL leaves every popover to
  // Chromium. Runs inside Chromium's call, with the rules at the top of
  // WrenAppDelegate.h. WrenUI.h has the requests.
  WrenPopoverAnswer (*on_popover)(void* context,
                                  const WrenPopoverRequest* request);
  // Chromium wants `browser`'s window in full screen, if `fullscreen`, or out
  // of it. A page asked, through requestFullscreen or exitFullscreen, the
  // user pressed Escape, or Chromium's command ran.
  //
  // The app returns whether it will make the change. If it will, it starts
  // the change with NSWindow's toggleFullScreen:, and reports it with
  // Wren_SetFullscreen. If it will not, or this callback is NULL, the page
  // leaves full screen at once.
  //
  // Windows has no full screen of its own. There the app takes the window's
  // caption and sizing border away and sizes it over all of its display, as
  // Chrome does, then reports it the same way.
  //
  // Runs inside Chromium's call, with the rules at the top of
  // WrenAppDelegate.h. Wren_SetFullscreen is among the calls refused until it
  // returns.
  bool (*on_fullscreen)(void* context, WrenBrowser* browser, bool fullscreen);
  // The user chose an APP item of the main menu the app set (Wren_SetMainMenu,
  // WrenMenus.h), by a click, or of the Dock menu
  // (Wren_SetDockMenu), which is the taskbar's Jump List on Windows. The key
  // an item shows runs its entry in the list of shortcuts instead, and
  // on_shortcut reports it (WrenKeyboard.h). `id` is
  // the item's ID, valid only during the call. `browser` is the Browser in the
  // key window, the one Chromium's commands in the menu act on, or NULL. Runs
  // from the event loop.
  void (*on_menu_command)(void* context, const char* id, WrenBrowser* browser);
  // Downloads in progress would be cancelled, because the app is quitting or
  // an off-the-record Profile's last Browser is closing (WrenDownloads.h).
  // The app answers whose prompt it is, as for a popover:
  //
  // - WREN_POPOVER_CHROMIUM shows Chrome's alert or dialog, as if there were
  //   no handler.
  // - WREN_POPOVER_APP means the app asks the user, then answers with
  //   Wren_AnswerDownloadsPrompt. The quit or close waits until it does.
  // - WREN_POPOVER_NONE cancels the downloads without asking.
  //
  // Runs inside Chromium's call, with the rules at the top of
  // WrenAppDelegate.h.
  WrenPopoverAnswer (*on_downloads_prompt)(void* context,
                                           const WrenDownloadsPrompt* prompt);
  // A persistent or ephemeral Profile is loading, and Wren asks which of
  // WrenStartup.extensions it gets, and how each starts there. The request
  // names the Profile and its kind, and has one entry for each extension.
  // The app changes the entries before it returns. The request is valid only
  // during the call. WrenExtensions.h, "App extensions", has the details.
  //
  // Wren asks once for each Profile in a launch, before Chromium loads the
  // Profile's extensions, and so before Wren has a WrenProfile for it. It may
  // run before on_ready. It runs inside Chromium's call. Make no Wren calls
  // from it. An off-the-record Profile has what its original has, and is
  // never asked about.
  //
  // NULL gives every Profile every extension, each as WrenAppExtension says.
  // Wren never asks without extensions.
  void (*on_profile_extensions)(void* context,
                                WrenProfileExtensionsRequest* request);
  // The user pressed the Quit item's key, ⌘Q, while Warn Before Quitting is
  // on (Wren_GetQuitWarningState), and Chromium would warn. The app answers
  // whose warning it is, as for a popover:
  //
  // - WREN_POPOVER_CHROMIUM shows Chrome's "Hold ⌘Q to Quit", as if there
  //   were no handler.
  // - WREN_POPOVER_APP means the app asks the user, then answers with
  //   Wren_AnswerQuitPrompt. The quit waits until it does.
  // - WREN_POPOVER_NONE quits without a warning.
  //
  // Chromium warns only for the key, as Chrome does. A click on Quit, the
  // Dock's Quit, logging out and Wren_Quit never ask. Windows has no Warn
  // Before Quitting, so it never runs there.
  //
  // The key pressed again while the app's prompt is open asks again, with
  // `again` set and the open prompt's ID, as Chrome's warning quits on a
  // second press. WREN_POPOVER_NONE quits, and the prompt is closed. Any other
  // answer leaves the prompt open and the app running.
  //
  // Runs inside Chromium's call, with the rules at the top of
  // WrenAppDelegate.h.
  WrenPopoverAnswer (*on_quit_prompt)(void* context,
                                      const WrenQuitPrompt* prompt);
  // The app is quitting, and the quit can no longer be cancelled. Every
  // page's beforeunload and the downloads prompt have passed. Runs once, before
  // the quit's first on_browser_closed. Then each Browser closes and
  // on_will_quit runs.
  //
  // It runs for ⌘Q, Quit in a menu or the Dock, logging out and Wren_Quit.
  // With no Browser open, it runs just before on_will_quit. When the system
  // ends the process with SIGTERM, as launchd may at logout or shutdown, it
  // runs and then the process ends, with no on_browser_closed and no
  // on_will_quit. On Windows the same happens when Windows ends the session,
  // at log off or shutdown.
  //
  // An app that shows several Browsers in one window hides its windows here,
  // so they do not empty one Browser at a time. It may also save its own
  // records.
  //
  // Runs inside Chromium's call, with the rules at the top of
  // WrenAppDelegate.h.
  void (*on_quit_committed)(void* context);
  // Chromium asks for `browser`'s window to move, resize, minimise, zoom or
  // restore (WrenWindowRequest, WrenBrowser.h). An extension's
  // chrome.windows.update, a debugging tool, or a popup's resizeTo or moveTo
  // asked. Wren does nothing itself. The app does what was asked, adapts it,
  // or ignores it, and Chromium then reads the window as it is. NULL ignores
  // every request, as before 0.3.0.
  //
  // A frame, or the normal state, for a window in full screen means leaving
  // full screen first, as Chrome does. A Browser in the background shares its
  // window, so ignore its requests, or bring it forward first.
  //
  // Wren asks only for a Browser attached to a view, and only for what its
  // window is not already. Runs from the event loop. `request` is valid only
  // during the call.
  void (*on_window_request)(void* context,
                            WrenBrowser* browser,
                            const WrenWindowRequest* request);
  // Chromium's About page asks for an update check: a page opened, or asked
  // again. Never while the update state is WREN_UPDATE_NONE (WrenApp.h).
  // The app decides whether to check, and tells the page what its updater
  // does with Wren_SetUpdateState. Runs from the event loop.
  void (*on_update_check)(void* context);
  // A tab that watches its navigations (Wren_SetTabWatchesNavigations) is
  // about to go to another page, or a server redirected it. The app answers
  // whether it goes ahead, stops, or opens in a new tab. WrenNavigation.h says
  // which navigations are asked. `request` is valid only
  // during the call. NULL lets every navigation go ahead.
  //
  // Runs inside Chromium's call, with the rules at the top of
  // WrenAppDelegate.h. Calls that navigate, such as Wren_Navigate, are among
  // those refused until it returns. Work that follows, such as closing a tab
  // left blank, goes in Wren_PostToMainThread.
  WrenNavigationAnswer (*on_navigation)(void* context,
                                        const WrenNavigationRequest* request);
  // Chromium is about to show a page's context menu (WrenContextMenus.h). The
  // app answers whose menu it is, as for a popover:
  //
  // - WREN_POPOVER_CHROMIUM shows Chromium's menu, as if there were no
  //   handler.
  // - WREN_POPOVER_APP means the app shows its own: a native one with
  //   Wren_ShowContextMenu, from the event loop, or one it draws.
  // - WREN_POPOVER_NONE shows nothing.
  //
  // `request` is valid only during the call. NULL shows Chromium's menu every
  // time. Runs inside Chromium's call, with the rules at the top of
  // WrenAppDelegate.h.
  WrenPopoverAnswer (*on_context_menu)(void* context,
                                       const WrenContextMenuRequest* request);
  // A key ran an entry of the shortcut list (WrenKeyboard.h). `event` names
  // the entry and where the key was, and is valid only during the call. The
  // app answers WREN_SHORTCUT_HANDLED, and Wren then runs a command entry's
  // command, or WREN_SHORTCUT_PASS, and the key goes on as if no entry
  // matched. A command entry is reported only while its command is enabled.
  // NULL answers WREN_SHORTCUT_HANDLED for every entry.
  //
  // Runs inside Chromium's call, with the rules at the top of
  // WrenAppDelegate.h, while the key waits. Answer at once, and do the app's
  // own action afterwards, for example from a dispatched block.
  WrenShortcutAnswer (*on_shortcut)(void* context,
                                    const WrenShortcutEvent* event);
  // A key in the page of a tab or a web view (WrenKeyboard.h). `event` says
  // where the key was and which key it was, and is valid only during the
  // call. Every page reports its keys, with no setting. NULL hears no keys.
  //
  // Each key down and key up is reported twice. First before the page, after
  // the shortcut list's entries before the page, unless one of them ran.
  // WREN_KEY_TAKE there keeps the key from the page. Then after the page,
  // with whether the page used it. WREN_KEY_TAKE there keeps a key the page
  // left from the entries after the page. A key the app takes before the
  // page is not reported after it, and neither is the key up of a key down
  // it took.
  //
  // Runs inside Chromium's call, with the rules at the top of
  // WrenAppDelegate.h, while the key waits. A slow answer delays typing in
  // every page. Answer at once, and do the app's own work afterwards, for
  // example from a dispatched block.
  WrenKeyAnswer (*on_key)(void* context, const WrenKeyEvent* event);
  // A page in a tab is about to open a new tab or window (WrenNavigation.h),
  // before Chromium makes a Browser for it. `answer` holds Chromium's choice,
  // and the app changes it to open the tab in one of its Browsers, in a new
  // Browser or popup, or nowhere. An answer that breaks a rule of
  // WrenOpenTabAnswer opens as Chromium would. Both are valid only during the
  // call. NULL opens every tab as Chromium would.
  //
  // Runs inside Chromium's call, with the rules at the top of
  // WrenAppDelegate.h. Work that follows, such as showing the Browser that
  // got the tab, goes in Wren_PostToMainThread. The new tab reads the
  // request's ID in WrenTabState.opened_for_request.
  void (*on_open_tab)(void* context,
                      const WrenOpenTabRequest* request,
                      WrenOpenTabAnswer* answer);
};

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_APP_DELEGATE_H_
