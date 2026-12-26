// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: Browsers and their windows (C API). Wren.h includes this header.
// Wren.h also explains threads, handles and strings.
//
// This header covers Browsers and the windows that show them, including
// several Browsers in one window, full screen and the side panel. Profiles are
// in WrenProfile.h and history in WrenHistory.h.

#ifndef WREN_PUBLIC_WREN_BROWSER_H_
#define WREN_PUBLIC_WREN_BROWSER_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// --- Browsers ---------------------------------------------------------------

// Creates a Browser on `profile` with one tab showing `initial_url`. If
// `initial_url` is NULL or empty, the tab shows Chromium's New Tab page.
WREN_API void Wren_CreateBrowser(WrenProfile* profile,
                                 const char* initial_url,
                                 WrenBrowserCallback callback,
                                 void* context);

// Creates a popup Browser on `profile` with one tab showing `url`, as
// Chromium makes a page's popup: WREN_BROWSER_POPUP, with a title bar and a
// location bar (Wren_GetWindowFeatures), kept in the session and restored as
// a popup. The page has no opener. `x`, `y`, `width` and `height` are the
// frame Wren_GetRequestedBounds then gives, in its coordinates: `x` and `y`
// NAN for no position, and `width` and `height` 0 for Chromium's own size.
// The callback gives the Browser, as Wren_CreateBrowser's does, and
// on_browser_opened does not run for it.
//
// A link the page opens in a new tab, and Chromium's New Tab command in the
// popup, open in a normal Browser of the Profile, as Chrome's do; that
// Browser reaches on_browser_opened if Chromium makes it.
// Wren_MovePopupTabToBrowser and Wren_MovePopupTabToNewBrowser move its tab
// to a normal Browser.
//
// The callback gets WREN_ERROR_INVALID_ARGUMENT for a NULL, empty or invalid
// `url`, or a size below 0 or not a number, and otherwise
// Wren_CreateBrowser's errors.
WREN_API void Wren_CreatePopupBrowser(WrenProfile* profile,
                                      const char* url,
                                      double x,
                                      double y,
                                      double width,
                                      double height,
                                      WrenBrowserCallback callback,
                                      void* context);

WREN_API void Wren_RetainBrowser(WrenBrowser* browser);
WREN_API void Wren_ReleaseBrowser(WrenBrowser* browser);

// Closes `count` Browsers, all or none, as quitting closes them. `callback`
// gets the answer, from the event loop.
//
// First each page's beforeunload may ask, one Browser at a time. Then, if
// the close would leave an off-the-record Profile with no Browser while it
// has downloads in progress, Chromium asks whether to cancel them, through
// on_downloads_prompt with WREN_DOWNLOADS_PROMPT_CLOSE. Only once every page
// and that question have agreed do the Browsers close.
//
// - WREN_OK comes after on_browser_closed has run for each one.
// - WREN_ERROR_CANCELLED means a page or the downloads question kept them.
//   Every Browser stays open, none closed by the request, and each page asks
//   again next time. Keeping the downloads shows chrome://downloads in that
//   Profile's Browser, as Chrome does.
//
// A Browser that closes by itself meanwhile, because its last tab closed,
// counts as closed. A quit that starts while the request asks takes it over:
// `callback` gets WREN_ERROR_CANCELLED, and the quit asks the same pages.
//
// `callback` gets one of these errors without anything being done:
//
// - WREN_ERROR_INVALID_ARGUMENT for no Browsers, or a NULL one.
// - WREN_ERROR_CLOSED if one has closed already.
// - WREN_ERROR_NOT_ALLOWED if one is in a request already or its Profile is
//   being deleted, while a quit is under way, or inside on_popover.
//
// Chromium also closes a Browser when its last tab closes, as Chrome closes
// the window. on_browser_closed reports that close too. Wren has no way to
// keep a Browser open with no tabs.
WREN_API void Wren_CloseBrowsers(WrenBrowser* const* browsers,
                                 size_t count,
                                 WrenResultCallback callback,
                                 void* context);

WREN_API bool Wren_IsBrowserOpen(WrenBrowser* browser);
// The Browser's ID, which is also the ID extensions know its window by:
// chrome.windows.Window.id, and the windowId of its tabs. Returns
// WREN_NO_BROWSER once the Browser has closed.
WREN_API WrenBrowserID Wren_GetBrowserID(WrenBrowser* browser);
WREN_API WrenBrowserType Wren_GetBrowserType(WrenBrowser* browser);
// Returns the WrenWindowFeatures bits that Chromium's own rule gives the
// Browser. The rule is Chromium's WindowFeatureController:
//
// - A page's popup has a title bar and a location bar.
// - An extension's popup window, or a window Chromium opened itself, has only
//   a title bar.
// - A normal Browser has everything except a title bar.
//
// The value does not change while the Browser is open. It ignores full
// screen, where Chrome hides them all (see Full screen below). Returns 0 once
// the Browser has closed.
WREN_API uint32_t Wren_GetWindowFeatures(WrenBrowser* browser);
// Borrowed. NULL once the Browser has closed.
WREN_API WrenProfile* Wren_GetBrowserProfile(WrenBrowser* browser);

// The open Browsers the app knows, oldest first. The app knows a Browser if it
// created it or Wren told it about it. Borrowed.
WREN_API size_t Wren_GetBrowserCount(void);
WREN_API WrenBrowser* Wren_GetBrowserAt(size_t index);

// The screen rectangle a Browser's window should have, in AppKit screen
// coordinates (Wren_GetRequestedBounds).
typedef struct WrenRequestedBounds {
  // True if Chromium asked for a size (and optionally an origin).
  bool has_bounds;
  // True if `x` and `y` hold a requested position.
  bool has_origin;
  double x;
  double y;
  double width;
  double height;
} WrenRequestedBounds;

// Reads the screen rectangle the Browser's window should have, in AppKit
// screen coordinates. For a popup, that is what the page asked for in
// window.open's features. For a restored Browser, it is the frame its window
// had (WrenSession.h). Returns WREN_ERROR_CLOSED once the Browser has closed.
WREN_API WrenResult Wren_GetRequestedBounds(WrenBrowser* browser,
                                            WrenRequestedBounds* bounds);

// A window's state, as Chromium reads it and asks for it. Full screen is apart
// from these (Wren_SetFullscreen).
typedef enum WrenWindowState {
  WREN_WINDOW_STATE_NORMAL = 0,
  WREN_WINDOW_STATE_MINIMIZED = 1,
  // Zoomed, as by the green button or Window > Zoom. Chromium calls it
  // maximised, and on Windows it is a maximised window.
  WREN_WINDOW_STATE_ZOOMED = 2,
} WrenWindowState;

// Reads the state Chromium wants the Browser's new window in, for
// on_browser_opened. A restored window that was minimised asks for
// WREN_WINDOW_STATE_MINIMIZED, and so does an extension's
// chrome.windows.create with state "minimized". Returns
// WREN_WINDOW_STATE_NORMAL once the Browser has closed.
WREN_API WrenWindowState Wren_GetRequestedWindowState(WrenBrowser* browser);

// What Chromium asks of a Browser's window (on_window_request,
// WrenAppDelegate.h).
typedef enum WrenWindowRequestKind {
  // Move or resize the window to the request's frame.
  WREN_WINDOW_REQUEST_FRAME = 0,
  // Put the window in the request's state.
  WREN_WINDOW_REQUEST_STATE = 1,
} WrenWindowRequestKind;

struct WrenWindowRequest {
  WrenWindowRequestKind kind;
  // STATE. WREN_WINDOW_STATE_NORMAL also takes the window out of full screen,
  // as Chrome does.
  WrenWindowState state;
  // FRAME. The window's frame, in AppKit screen coordinates.
  double x;
  double y;
  double width;
  double height;
};

// Places Chromium's own browser UI over `ns_view`, the app's view that holds
// the tab views. That UI is dialogs, and permission and passkey prompts.
// Attach every Browser the app shows.
//
// - The UI follows the view as the view or its ancestors move or resize. It
//   shows only while the view's window is on screen.
// - `ns_view` must be in a window. NULL detaches the Browser, and so does
//   closing the window. Attaching again moves the UI to the new view.
// - The view's window becomes the Browser's window. The Browser is active
//   while that window, or a Chromium window over it, is key.
// - When Chromium asks to activate the Browser, Wren makes the window key,
//   once the app has shown it. If the app is not active, Wren activates it
//   first, as Chrome does, so a hidden app comes forward. A window the app has
//   not shown yet, such as one waiting for its page to draw, is left to the
//   app. So is a window the app has taken off screen itself.
// - Chromium also asks when it shows a Browser that is already shown, for
//   example for a switch to one of its tabs, or for Settings opened from an
//   off-the-record Browser.
// - Browser-modal dialogs, and the file panels Chromium opens, are sheets of
//   the view's window. See Wren_HasModalDialog. On Windows a browser-modal
//   dialog is a window of Chromium's that the Browser's root owns, and the
//   view's window owns the root. A file dialog is Windows' own, and the view's
//   window owns it.
// - Bubbles hang off the app's views named with Wren_SetAnchor.
WREN_API void Wren_AttachBrowserToView(WrenBrowser* browser, void* ns_view);

// Returns true if the Browser is active, as Chromium counts it. It is active
// when its window, or one of Chromium's windows over it such as a bubble, a
// dialog or a sheet, is key, and it is not in the background.
//
// Chrome draws its window's frame as in use by this value, not by the key
// window alone. That way its bars do not look inactive while page info is
// open. Draw yours by it too.
//
// A Browser counts as active from when it is shown until its window's key
// state is known. It also counts as active while Chromium has asked to
// activate it and the app has not shown its window. WREN_CHANGE_ACTIVE reports
// each change. Returns false once the Browser has closed.
//
// In on_browser_opened, it is false only for a Browser Chromium showed
// without activating it. A request to stay back, such as an extension's
// chrome.windows.update with focused false, changes nothing, as in Chrome.
WREN_API bool Wren_IsBrowserActive(WrenBrowser* browser);

// Returns true while one of Chromium's browser-modal dialogs is open for the
// Browser, whether shown or waiting for its window to be on screen. Examples
// are an extension's install prompt and its uninstall confirmation.
// WREN_CHANGE_MODAL_DIALOG reports each change. Returns false once the Browser
// has closed.
//
// While such a dialog is open, Chrome blocks the whole window. Do the same in
// your UI: block New Tab, Close Tab, the address field and switching tabs.
// Leave New Window and Quit working. Wren already refuses clicks below the
// window's title bar, and disables Chromium's commands in its menus.
//
// Dialogs that belong to one page, such as HTTP authentication or a page's
// alert, block only that page. Chromium handles them.
WREN_API bool Wren_HasModalDialog(WrenBrowser* browser);

// --- Several Browsers in one window -----------------------------------------
//
// A window can show several Browsers in turn, for example one workspace per
// Profile. It attaches each of them to the same view and keeps all but one in
// the background.
//
// A Browser in the background still belongs to the window. Until it comes
// forward:
//
// - It is never active, whichever window is key.
// - It has no keyboard focus. Putting it in the background takes the
//   keyboard from its tabs that elements show, and gives it to the page of
//   each such element. A tab in a view of its own loses the keyboard when the
//   app hides the view.
// - Chromium's commands in the menus do not reach it. They reach the window's
//   Browser that is in front.
// - Its browser-modal dialogs, its pages' dialogs and its bubbles are not
//   shown and block nothing. They wait, and show once it is in front.
// - When Chromium asks to activate it, it stays where it is, and Wren tells
//   the app. The app decides whether to bring it forward. Such requests come
//   from a click on a notification, an extension's chrome.windows.update, a
//   page focusing a window it opened, a switch to one of its tabs, or Settings
//   opened from an off-the-record Browser.
//
// Its tabs stay open and loaded, like the tabs of a window behind another.
// What its tabs' views or elements show is up to the app and its page.
//
// Keep exactly one Browser of a window in front. Wren does not put the others
// in the background for you. Two Browsers in front share the window as two
// attached Browsers always have.

// Puts the Browser in the background, or brings it forward. Bringing it
// forward also forgets a request to come forward. A new Browser is in front.
WREN_API WrenResult Wren_SetBrowserBackgrounded(WrenBrowser* browser,
                                                bool backgrounded);
// Returns false once the Browser has closed.
WREN_API bool Wren_IsBrowserBackgrounded(WrenBrowser* browser);

// Returns true if Chromium has asked for the Browser to come forward since it
// went into the background, or since the app last called
// Wren_ClearForegroundRequest. WREN_CHANGE_FOREGROUND_REQUEST reports the
// first such request. Returns false once the Browser has closed.
WREN_API bool Wren_HasForegroundRequest(WrenBrowser* browser);
// Forgets the Browser's request to come forward, and leaves it in the
// background. Chromium's next request is reported again. Use it for a
// request the app will not act on, such as the one a session restore makes
// for the Browser it activates. Reports no change, and may be called from
// any callback. A Browser in front has no request: returns WREN_OK.
WREN_API WrenResult Wren_ClearForegroundRequest(WrenBrowser* browser);

// --- Full screen ------------------------------------------------------------
//
// A page in full screen has the app's whole window, as in Chrome. While
// Wren_GetFullscreenTab names a tab, the app hides its tab strip and toolbar
// and gives the tab's view the whole window.
//
// Chromium asks the app to take the window into full screen and out of it,
// through on_fullscreen. It shows its own "Press Esc to exit full screen"
// notice over the page. When the user presses Escape, it asks the app to
// leave. If the window is already in full screen, a page asks nothing. It just
// takes the window.

// Tells Wren that `browser`'s window entered full screen, if `fullscreen`, or
// left it. Call it whether the change came from on_fullscreen or from the
// user, through the window's green button or the app's menu.
//
// Call it once the change has finished, from windowDidEnterFullScreen: or
// windowDidExitFullScreen:, or once it has failed. Leaving full screen also
// takes the page out of full screen. Returns WREN_ERROR_CLOSED once the
// Browser has closed.
WREN_API WrenResult Wren_SetFullscreen(WrenBrowser* browser, bool fullscreen);

// Returns the tab whose page is in full screen in `browser`'s window, from the
// moment the app agrees to it. WREN_CHANGE_FULLSCREEN reports each change.
// Returns WREN_NO_TAB if there is none, or once the Browser has closed.
WREN_API WrenTabID Wren_GetFullscreenTab(WrenBrowser* browser);

// --- Side panels ------------------------------------------------------------
//
// Chromium's side panels include Customize Chromium on the New Tab page, the
// reading list, bookmarks, history, reading mode and extensions' panels.
//
// A Browser shows at most one panel at a time, as Chrome does. The app
// decides where. It puts the Browser's side panel view where the panel
// belongs, and shows it while WrenSidePanel.open is true. Wren puts each
// panel's page in that view.
//
// Panels open from Chromium, such as from the New Tab page's Customize button,
// Chrome's menu or chrome.sidePanel.open. They also open with
// Wren_ShowSidePanel.
//
// On a tab switch, per-tab panels follow Chromium's rule. The new tab's own
// panel shows, or else the window's panel, or else none. Switching back shows
// the first tab's panel again.
//
// Panels that Chromium draws without a page, such as Lens and About this site,
// are not shown.

typedef struct WrenSidePanel {
  bool open;
  // The tab a per-tab panel belongs to. WREN_NO_TAB for a window's panel.
  WrenTabID tab;
  // Chromium's width for the panel, in points, set when the panel opens.
  // Reading mode's is half its page's width at that moment.
  double default_width;
  // The width to show the panel at, in points. It is the width the user gave
  // this panel through Wren_SetSidePanelWidth, which Chromium remembers, or
  // else default_width.
  double width;
  // Chromium's setting for which side the panel goes on, from Settings >
  // Appearance. It is a hint the app may follow.
  bool right_aligned;
  // Chromium's name for the open panel, or "" when none is open. Names include
  // "ReadingList", "Bookmarks", "CustomizeChrome", and "Extension" followed by
  // the extension's ID.
  const char* id;
  // The open panel's title, in Chromium's language, or "" when none is open.
  const char* title;
} WrenSidePanel;

// Returns the Browser's side panel view, the same view for every panel.
// Borrowed, and valid while the Browser handle is. NULL once the Browser has
// closed.
WREN_API void* Wren_GetSidePanelView(WrenBrowser* browser);
// Reads the Browser's side panel state, ID and title into an owned copy, freed
// with Wren_Free. Returns WREN_ERROR_CLOSED once the Browser has closed.
WREN_API WrenResult Wren_CopySidePanel(WrenBrowser* browser,
                                       WrenSidePanel** panel);
// Opens the panel with this ID, as Chromium names it, in the Browser or for
// its active tab. WREN_CHANGE_SIDE_PANEL follows once the panel's page is
// ready.
//
// Returns WREN_ERROR_PANEL_UNAVAILABLE if there is no such panel here now. An
// extension's panel needs the extension loaded. Returns WREN_ERROR_NOT_ALLOWED
// in any Browser that is not a normal one.
WREN_API WrenResult Wren_ShowSidePanel(WrenBrowser* browser, const char* id);
// Closes the open panel.
WREN_API WrenResult Wren_CloseSidePanel(WrenBrowser* browser);
// Records the width the user gave the open panel, in points, as dragging the
// edge of Chrome's side panel does. Call it as the user drags the app's own
// resize handle.
//
// Chromium keeps one width per kind of panel in the Browser's Profile, across
// launches. Every extension's panel shares one width. Chromium makes it no
// narrower than its narrowest panel, 360 points. WREN_CHANGE_SIDE_PANEL
// follows in every Browser of the Profile with a panel open. Read
// WrenSidePanel.width there.
//
// Returns WREN_ERROR_PANEL_UNAVAILABLE when no panel is open.
WREN_API WrenResult Wren_SetSidePanelWidth(WrenBrowser* browser, double width);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_BROWSER_H_
