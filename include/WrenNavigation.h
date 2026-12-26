// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: a tab's navigation (C API). Wren.h includes this header. Wren.h also
// explains threads, handles and strings.
//
// This header has the calls that take a tab to a page, back and forward, a
// tab's back and forward list, the watch that asks the app about a tab's
// navigations (on_navigation), and where a page's new tab or window opens
// (on_open_tab).

#ifndef WREN_PUBLIC_WREN_NAVIGATION_H_
#define WREN_PUBLIC_WREN_NAVIGATION_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// Loads `url` in the tab.
WREN_API WrenResult Wren_Navigate(WrenTabID tab, const char* url);
// Loads `url` in the tab in place of its current page, as location.replace
// does in a page: the new page takes the old one's entry in the tab's back and
// forward list, so Back goes to the page before it, if any. Entries after it
// stay. Until the new page arrives, and if it never does, as for a download,
// the old page and its entry stay.
WREN_API WrenResult Wren_ReplacePage(WrenTabID tab, const char* url);

// Each returns WREN_ERROR_NAVIGATION_UNAVAILABLE if there is no page to go to.
WREN_API WrenResult Wren_GoBack(WrenTabID tab);
WREN_API WrenResult Wren_GoForward(WrenTabID tab);
// Reloads the page. Chromium may ask the user before sending a form again.
WREN_API WrenResult Wren_Reload(WrenTabID tab);
WREN_API WrenResult Wren_Stop(WrenTabID tab);

// --- A tab's navigation history
// --------------------------------------------------------
//
// A tab's back and forward list, as holding down Chrome's Back button shows
// it: this tab's pages, oldest first, not the Profile's history
// (WrenHistory.h). Chromium keeps at most 50 entries a tab, and the session
// restores them. WREN_TAB_FIELD_NAVIGATION_HISTORY reports each change of the
// list or of the current entry. A title that comes later is a
// WREN_TAB_FIELD_TITLE.

typedef struct WrenNavigationEntry {
  // Valid while the tab has the entry. A discard, a restore and a copy of the
  // tab give their entries new IDs.
  WrenNavigationEntryID id;
  // The page's title, or its URL, shortened as Chrome's menu does, if it has
  // none.
  const char* title;
  const char* url;
} WrenNavigationEntry;

// A tab's list, as Wren_CopyNavigationHistory returns it.
typedef struct WrenNavigationHistory {
  // Every entry. Wren_GoBack and Wren_GoForward skip one that a page added
  // without a user action, so WrenTabState.can_go_back may be false with
  // entries before the current one. Wren_GoToNavigationEntry goes to any.
  const WrenNavigationEntry* entries;
  size_t entry_count;
  // The index of the page the tab is on. While the tab goes to another entry,
  // it is the one it leaves until the new page arrives. WREN_INDEX_END for a
  // tab that has had no page yet, which has no entries.
  size_t current;
} WrenNavigationHistory;

// Reads the tab's list into an owned copy, freed with Wren_Free. Returns
// WREN_ERROR_TAB_UNAVAILABLE if no open tab has this ID.
WREN_API WrenResult Wren_CopyNavigationHistory(WrenTabID tab,
                                               WrenNavigationHistory** history);

// Goes to an entry of the tab, as choosing it from Chrome's menu does. The
// list stays, and the entry becomes the current one once its page arrives. The
// page may keep the tab with beforeunload. The current entry loads again.
//
// - WREN_ERROR_TAB_UNAVAILABLE if no open tab has the ID.
// - WREN_ERROR_NAVIGATION_UNAVAILABLE if the tab has no such entry now.
// - WREN_ERROR_NOT_ALLOWED inside on_popover.
WREN_API WrenResult Wren_GoToNavigationEntry(WrenTabID tab,
                                             WrenNavigationEntryID entry);

// Opens an entry of the tab in a new tab of its Browser, as choosing it from
// Chrome's menu with Command or Control held does. The new tab is a copy of
// the tab, as Wren_DuplicateTab makes one, with the whole list, on that entry.
// The tab itself does not move.
//
// `options` is as for Wren_AddTab, but the tab goes after the pinned tabs and
// never between a split's two. It joins a group it lands inside, and the tab's
// own right after it. NULL `options` puts it right after the tab, active. If
// `new_tab` is not NULL, it receives the new tab's ID.
//
// - WREN_ERROR_TAB_UNAVAILABLE if no open tab has the ID.
// - WREN_ERROR_NAVIGATION_UNAVAILABLE if the tab has no such entry now.
// - WREN_ERROR_NOT_ALLOWED if the tab's Browser is not normal, such as a
//   popup, or is closing, and inside on_popover.
WREN_API WrenResult Wren_OpenNavigationEntry(WrenTabID tab,
                                             WrenNavigationEntryID entry,
                                             const WrenTabOptions* options,
                                             WrenTabID* new_tab);

// Reads an entry's favicon as a PNG, at the largest scale Chromium keeps, 2x
// on a Mac. Draw it at 16 points. An entry visited since the launch has its
// icon. A restored one's comes from the Profile's favicon database. `callback`
// gets it from the event loop. The call may be made anywhere, inside any
// callback. `callback` is required, and is not called once the app quits.
//
// `callback` gets one of these errors without a picture:
//
// - WREN_ERROR_TAB_UNAVAILABLE if no open tab has the ID, or it closes first.
// - WREN_ERROR_NAVIGATION_UNAVAILABLE if the tab has no such entry.
// - WREN_ERROR_NO_IMAGE if Chromium knows no icon for the page.
WREN_API void Wren_ReadNavigationEntryFavicon(WrenTabID tab,
                                              WrenNavigationEntryID entry,
                                              WrenTabImageCallback callback,
                                              void* context);

// --- Watching navigations ---------------------------------------------------

// A navigation of a watched tab, as on_navigation gets it (WrenAppDelegate.h).
// Strings are UTF-8, valid only during the call.
struct WrenNavigationRequest {
  // Unique for the life of the process. A tab opened for the request reads it
  // in WrenTabState.opened_for_request.
  WrenNavigationID id;
  WrenTabID tab;
  // Where the tab would go: at a redirect, the redirect's target.
  const char* url;
  // The origin of the page that started the navigation, "null" for an opaque
  // one, such as a sandboxed frame's, or NULL when no page started it.
  const char* initiator_origin;
  // A server redirected the navigation. It was asked about when it started.
  bool redirect;
  // A click, a key or another user action started it.
  bool user_gesture;
  // A page or an extension started it: a link, a form, a page's script, or
  // an extension's chrome.tabs.update, with initiator_origin naming it. False
  // for the browser's own commands, such as Chrome's Home.
  bool by_page;
  // The request is a POST, such as a form's. A new tab the answer opens sends
  // the same body and Content-Type, once.
  bool post;
};

// Makes the tab ask the app about its navigations, through on_navigation, or
// stop asking. Off by default.
//
// Asked: each navigation of the tab's page to another document, when it
// starts and at each redirect, whether a page or Chromium started it.
//
// Not asked:
//
// - navigations the app starts with a Wren call, such as Wren_Navigate,
//   Wren_OpenSuggestion, Wren_OpenText and Wren_OpenBookmarkItem
// - a reload, going back or forward, or a discarded or restored page loading
//   again
// - a frame inside the page, a fragment or history.pushState, and about:blank
//
// A watched tab does not prerender pages: a page the tab would show at once
// from a prerender is asked about as any other. Watching stops the tab's
// prerenders.
//
// The setting stays with the tab when it moves to another Browser, and when
// its page is replaced, as a discard does. The session does not keep it.
// WREN_TAB_FIELD_WATCHES_NAVIGATIONS reports a change.
//
// - WREN_ERROR_TAB_UNAVAILABLE if no open tab has the ID.
// - WREN_ERROR_NOT_ALLOWED inside on_popover or on_navigation.
WREN_API WrenResult Wren_SetTabWatchesNavigations(WrenTabID tab, bool watches);

// --- Where a page's new tab opens -------------------------------------------

// A page in a tab is about to open a new tab or window, as on_open_tab gets
// it (WrenAppDelegate.h). Strings are UTF-8, valid only during the call.
//
// Asked: a link the person opens in a new tab or window, with a Cmd-click, a
// middle click, a Shift-click, or Open Link in New Tab or New Window from the
// page's context menu, even when Wren_RunContextMenuItem runs the item, a
// link with target=_blank, and window.open, with or without noopener or a
// size, from any frame of a tab's page.
//
// Not asked:
//
// - an open the app starts with another Wren call, such as Wren_AddTab,
//   Wren_OpenSuggestion, Wren_OpenText and Wren_OpenBookmarkItem, and the
//   tab WREN_NAVIGATION_OPEN_IN_NEW_TAB opens
// - an extension's, such as chrome.tabs.create
// - Open Link in Incognito Window, which opens in another Profile, a
//   window.open into a split view, and Picture-in-Picture
// - Chromium's own windows for a tab, such as a payment provider's
// - a popup Chromium's popup blocker stops, unless the person lets it through
// - an installed web app's link capturing, which Chromium decides first
//
// Open Link in Split View from the page's context menu is asked as a
// background tab, and makes a split only if the tab opens in the page's
// Browser.
//
// The popup blocker, the opener's tab group, and on the Mac Chromium's rule
// that a popup from a page in full screen opens as a tab, all run before the
// request, which says what they decided.
struct WrenOpenTabRequest {
  // Unique for the life of the process, from on_navigation's counter. The
  // tab that opens for the request reads it in WrenTabState.opened_for_request.
  WrenNavigationID id;
  // The tab whose page opens it.
  WrenTabID tab;
  // The URL it opens. Empty for a window.open with no URL, and about:blank
  // for one that opens it.
  const char* url;
  // How Chromium would open it: WREN_TAB_OPENED_AS_FOREGROUND_TAB,
  // _BACKGROUND_TAB, _WINDOW or _POPUP.
  WrenTabOpenedAs opened_as;
  // A click, a key or another user action started it.
  bool user_gesture;
  // The page's context menu started it: Open Link in New Tab, New Window or
  // Split View, whoever ran the item. A Shift-click and Open Link in New
  // Window both open as WREN_TAB_OPENED_AS_WINDOW, and this tells them apart.
  bool from_context_menu;
};

// Where the app opens a page's new tab (WrenOpenTabAnswer.place).
typedef enum WrenOpenTabPlace {
  // As Chromium would, as the request's opened_as says.
  WREN_OPEN_TAB_AS_CHROMIUM = 0,
  // A tab in the answer's browser, at its index, in front if active.
  WREN_OPEN_TAB_IN_BROWSER = 1,
  // The only tab of a new normal Browser of the tab's Profile, which
  // on_browser_opened gives. A popup opens as a normal Browser.
  WREN_OPEN_TAB_IN_NEW_BROWSER = 2,
  // The only tab of a new popup Browser of the tab's Profile, which
  // on_browser_opened gives as WREN_BROWSER_POPUP. Its window starts at the
  // size a window.open asked for, or else Chromium's default for a popup.
  WREN_OPEN_TAB_IN_NEW_POPUP = 3,
  // Nothing opens. A window.open page closes, and its opener reads closed.
  WREN_OPEN_TAB_NOWHERE = 4,
} WrenOpenTabPlace;

// The app's answer to a WrenOpenTabRequest. Wren fills it in with Chromium's
// choice before on_open_tab runs, so an app that changes nothing gets that.
struct WrenOpenTabAnswer {
  // Where it opens. WREN_OPEN_TAB_AS_CHROMIUM to begin with.
  WrenOpenTabPlace place;
  // WREN_OPEN_TAB_IN_BROWSER: the Browser to open the tab in, borrowed. A
  // normal Browser of the tab's Profile that is not closing. NULL to begin
  // with.
  WrenBrowser* browser;
  // WREN_OPEN_TAB_IN_BROWSER: the tab's index in the browser, or
  // WREN_INDEX_END where Chromium would put it. Clamped to the Browser's tabs,
  // and kept after the pinned tabs. WREN_INDEX_END to begin with.
  size_t index;
  // WREN_OPEN_TAB_IN_BROWSER: the tab becomes the browser's active tab.
  // WREN_OPEN_TAB_IN_NEW_BROWSER and _IN_NEW_POPUP: the new window is shown
  // active, or else behind the app's key window. Wren never brings an
  // existing Browser's window forward, which is the app's to do. True to
  // begin with, but for a WREN_TAB_OPENED_AS_BACKGROUND_TAB.
  bool active;
};

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_NAVIGATION_H_
