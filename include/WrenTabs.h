// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: tabs (C API). Wren.h includes this header. Wren.h also explains
// threads, handles and strings.
//
// This header covers tabs: their state, pictures of their favicons, media,
// the session, moving tabs, groups, a tab's view and DevTools. A tab's
// navigation is in WrenNavigation.h, a picture of its page in WrenCapture.h,
// and splits in WrenSplitTabs.h.

#ifndef WREN_PUBLIC_WREN_TABS_H_
#define WREN_PUBLIC_WREN_TABS_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// --- Tabs -------------------------------------------------------------------

// The number of the Browser's tabs. 0 once the Browser has closed.
WREN_API size_t Wren_GetTabCount(WrenBrowser* browser);
// The tab at `index`. WREN_NO_TAB if `index` is out of range.
WREN_API WrenTabID Wren_GetTabAt(WrenBrowser* browser, size_t index);
WREN_API WrenTabID Wren_GetActiveTab(WrenBrowser* browser);

// Returns the tab's Browser, borrowed. NULL if no open tab has this ID.
WREN_API WrenBrowser* Wren_GetTabBrowser(WrenTabID tab);
// Returns the tab's index in its Browser, or WREN_INDEX_END if not open.
WREN_API size_t Wren_GetTabIndex(WrenTabID tab);

// Which of a tab's strings Wren_CopyTabText copies.
typedef enum WrenTabText {
  // The page's title, and the URL the tab shows.
  WREN_TAB_TEXT_TITLE = 0,
  WREN_TAB_TEXT_URL = 1,
  // The text of WrenTabState.status, or "" for none. A link's address is
  // whole, formatted as Chrome shows it. Chrome's bubble shortens it to a
  // third of the page's width. Once the pointer has rested on the link for
  // 1.6 seconds, the bubble grows to fit the whole address.
  WREN_TAB_TEXT_STATUS = 2,
  // The tab's persistent ID (WrenSession.h). Compare the ID whole. Its form
  // may change, so do not parse it. It never changes while the tab lives, so
  // no change is reported. It can be read at any time, also from inside
  // on_popover and the other callbacks inside Chromium's call.
  WREN_TAB_TEXT_PERSISTENT_ID = 3,
  // The texts of the tab's media (see "A tab's media"), or "" if it has
  // none. The title is the page's title for its media, else the page's own
  // title. The artist and the album are "" unless the page sets them.
  WREN_TAB_TEXT_MEDIA_TITLE = 4,
  WREN_TAB_TEXT_MEDIA_ARTIST = 5,
  WREN_TAB_TEXT_MEDIA_ALBUM = 6,
  // Where the media comes from, as Chrome's media controls show it: the
  // site, such as "example.com", or an app's or extension's name.
  WREN_TAB_TEXT_MEDIA_SOURCE = 7,
} WrenTabText;

// Copies one of the tab's strings, in UTF-8. Returns the length needed,
// including the NUL. A tab that is not available copies "", and so does a
// value outside WrenTabText.
WREN_API size_t Wren_CopyTabText(WrenTabID tab,
                                 WrenTabText text,
                                 char* buffer,
                                 size_t size);

// Adds a tab showing `url`. If `url` is NULL or empty, the tab shows
// Chromium's New Tab page. NULL `options` adds an active tab at the end. If
// `tab` is not NULL, it receives the new tab's ID.
WREN_API WrenResult Wren_AddTab(WrenBrowser* browser,
                                const char* url,
                                const WrenTabOptions* options,
                                WrenTabID* tab);

// Duplicates the tab, as Chrome's Duplicate Tab command does for the active
// tab. The copy is a new tab with a new ID. It goes after the original. It
// becomes the active tab if `activate` is true, and stays in the background
// otherwise. It has the original's history, pinning and group, and loads its
// page again. If `duplicate` is not NULL, it receives the copy's ID.
//
// The copy is in no split. The copy of a split's first tab goes between the
// split's two tabs, and the split ends, as with Chrome's command. The copy of
// a split's second tab goes after the split.
//
// A tab of a Browser without a tab strip, such as a popup or an app's
// window, is copied to a new Browser of the same type, which reaches
// on_browser_opened. The copy is that Browser's only tab, so it is active
// whatever `activate` is.
//
// The copy has none of the app's settings for the original, such as
// Wren_SetTabSessionExcluded, Wren_SetTabIgnoresInput and
// Wren_SetTabWatchesNavigations. The app sets them on the copy if it needs
// them. The copy's opened_by is WREN_NO_TAB.
//
// Returns WREN_ERROR_TAB_UNAVAILABLE if no open tab has this ID. Returns
// WREN_ERROR_NOT_ALLOWED for a tab of a WREN_BROWSER_APP_POPUP,
// WREN_BROWSER_PICTURE_IN_PICTURE or WREN_BROWSER_DEVTOOLS Browser, and
// inside on_popover.
WREN_API WrenResult Wren_DuplicateTab(WrenTabID tab,
                                      bool activate,
                                      WrenTabID* duplicate);

// Runs Chromium's New Tab command, as Cmd-T does in Chrome. It opens a tab in
// front, showing the New Tab page or an extension's replacement for it. A
// Browser without a tab strip, such as a popup, opens the tab in a normal
// Browser instead.
WREN_API WrenResult Wren_NewTab(WrenBrowser* browser);

WREN_API WrenResult Wren_ActivateTab(WrenTabID tab);
// Asks the tab to close. Its page may cancel the close with beforeunload
// (WrenTabState.may_ask_before_close). When
// a Browser's last tab closes, the Browser closes too (WrenBrowser.h).
// Nothing reports whether the page kept the tab. Wren_CloseTabs does.
// Wren_CloseTabWithoutAsking closes a tab without asking its page.
WREN_API WrenResult Wren_CloseTab(WrenTabID tab);
// Closes the tab without asking its page, as Chrome closes a tab whose page
// has agreed in beforeunload. The page runs its pagehide, and its unload
// where its permissions policy allows unload, which by default an http or
// https page's does not. Chromium waits up to half a second for them. Reopen
// Closed Tab can bring the tab back, as after Wren_CloseTab. If the page is
// showing its beforeunload dialog, the dialog closes with the tab.
//
// It is for a tab the app closes by itself, such as one it no longer needs.
// When the user closes a tab, call Wren_CloseTab or Wren_CloseTabs, so the
// page can ask.
//
// The tab closes from the event loop, and WREN_CHANGE_TABS reports it. When a
// Browser's last tab closes, the Browser closes too.
//
// Returns WREN_ERROR_TAB_UNAVAILABLE if no open tab has this ID. Returns
// WREN_ERROR_NOT_ALLOWED if the tab is in a Wren_CloseTabs request or cannot
// be closed, if its Browser is in a Wren_CloseBrowsers request or closing,
// while a quit is under way, and inside on_popover.
WREN_API WrenResult Wren_CloseTabWithoutAsking(WrenTabID tab);
// Closes `count` tabs, all or none, in any Browsers. `callback` gets the
// answer, from the event loop.
//
// Each tab's page may ask in beforeunload, one page at a time, in the order
// given. Only once every page has agreed do the tabs close. Each page then
// runs its pagehide, and its unload where its permissions policy allows
// unload, as for Wren_CloseTabWithoutAsking. Reopen Closed Tab can bring each
// tab back, as after Wren_CloseTab.
//
// - WREN_OK comes once every tab has left its Browser.
// - WREN_ERROR_CANCELLED means a page kept them. Every tab stays open, none
//   closed by the request, and each page asks again next time.
//
// A tab that closes by itself meanwhile counts as closed, and one that moves
// to another Browser stays in the request. When a Browser's last tab closes,
// the Browser closes too. A quit or a close of a tab's Browser that starts
// while the request asks takes it over: `callback` gets
// WREN_ERROR_CANCELLED, and that close asks the same pages.
//
// `callback` gets one of these errors without anything being done:
//
// - WREN_ERROR_INVALID_ARGUMENT for no tabs, NULL, or WREN_NO_TAB.
// - WREN_ERROR_TAB_UNAVAILABLE if a tab is not open.
// - WREN_ERROR_NOT_ALLOWED if a tab is in a request already, cannot be
//   closed, or its Browser is in a Wren_CloseBrowsers request or closing,
//   while a quit is under way, or inside on_popover.
//
// A tab named twice counts once.
WREN_API void Wren_CloseTabs(const WrenTabID* tabs,
                             size_t count,
                             WrenResultCallback callback,
                             void* context);

// Where a tab's DevTools is.
typedef enum WrenDevTools {
  WREN_DEVTOOLS_CLOSED = 0,
  // Docked in the tab's view, on that side of the page.
  WREN_DEVTOOLS_RIGHT = 1,
  WREN_DEVTOOLS_LEFT = 2,
  WREN_DEVTOOLS_BOTTOM = 3,
  // In a WREN_BROWSER_DEVTOOLS Browser of its own, which reaches
  // on_browser_opened.
  WREN_DEVTOOLS_UNDOCKED = 4,
} WrenDevTools;

// What Chrome's status bubble, at the bottom left of its window, would show
// for a tab. Chromium draws no status bubble in a Wren window. The app draws
// its own from this, or none.
typedef enum WrenTabStatus {
  WREN_TAB_STATUS_NONE = 0,
  // The address of the link under the pointer, or of the link with keyboard
  // focus.
  WREN_TAB_STATUS_LINK = 1,
  // What Chromium is doing for a loading page, such as "Waiting for
  // example.com…", while there is no link to show.
  WREN_TAB_STATUS_LOADING = 2,
} WrenTabStatus;

// What a tab is doing that Chrome marks on its tab. Bits of
// WrenTabState.alerts. Chrome shows one icon: the first of these that
// applies, in this order, with the muted speaker for an audible tab that is
// muted.
typedef enum WrenTabAlerts {
  // The page captures a window or a screen.
  WREN_TAB_ALERT_CAPTURING_SCREEN = 1u << 0,
  // Something captures the page, such as a call it is shared to.
  WREN_TAB_ALERT_BEING_CAPTURED = 1u << 1,
  // The page records from a microphone, a camera, or both.
  WREN_TAB_ALERT_MICROPHONE = 1u << 2,
  WREN_TAB_ALERT_CAMERA = 1u << 3,
  // The page is connected to a device, or scans for Bluetooth ones.
  WREN_TAB_ALERT_BLUETOOTH = 1u << 4,
  WREN_TAB_ALERT_BLUETOOTH_SCANNING = 1u << 5,
  WREN_TAB_ALERT_USB = 1u << 6,
  WREN_TAB_ALERT_HID = 1u << 7,
  WREN_TAB_ALERT_SERIAL = 1u << 8,
  // A video of the page plays in Picture in Picture.
  WREN_TAB_ALERT_PICTURE_IN_PICTURE = 1u << 9,
  // The page plays sound, or did in the last 2 seconds, muted or not.
  WREN_TAB_ALERT_AUDIBLE = 1u << 10,
} WrenTabAlerts;

// Whether a tab's media plays (WrenTabMedia.playback).
typedef enum WrenMediaPlayback {
  // Nothing the person can play or pause: no media, only short sounds, media
  // that has stopped, or a call's stream. WrenTabMedia.actions may still
  // name what the page offers, such as a call's, and the devices may be set.
  WREN_MEDIA_NONE = 0,

  WREN_MEDIA_PLAYING = 1,
  WREN_MEDIA_PAUSED = 2,
} WrenMediaPlayback;

// What the page lets a person do with its media now, whatever its playback:
// an action named here can be asked for. Bits of WrenTabMedia.actions, and
// the action Wren_ControlTabMedia takes. Play,
// pause, stop and the seeks come with any media that can be played; the
// tracks, skip ad and a call's three only when the page handles them
// (navigator.mediaSession.setActionHandler); Picture in Picture when the
// page has one video, or handles it.
typedef enum WrenMediaActions {
  WREN_MEDIA_ACTION_PLAY = 1u << 0,
  WREN_MEDIA_ACTION_PAUSE = 1u << 1,
  // Ends the media, as Chrome's media controls' close button does.
  WREN_MEDIA_ACTION_STOP = 1u << 2,

  WREN_MEDIA_ACTION_PREVIOUS_TRACK = 1u << 3,
  WREN_MEDIA_ACTION_NEXT_TRACK = 1u << 4,
  // 5 seconds back or forward.
  WREN_MEDIA_ACTION_SEEK_BACKWARD = 1u << 5,
  WREN_MEDIA_ACTION_SEEK_FORWARD = 1u << 6,
  // Seeking to a position is offered (Wren_SeekTabMedia). Not an action
  // for Wren_ControlTabMedia.
  WREN_MEDIA_ACTION_SEEK_TO = 1u << 7,

  WREN_MEDIA_ACTION_SKIP_AD = 1u << 8,
  WREN_MEDIA_ACTION_ENTER_PICTURE_IN_PICTURE = 1u << 9,
  WREN_MEDIA_ACTION_EXIT_PICTURE_IN_PICTURE = 1u << 10,
  // A call's microphone and camera, on or off, and ending the call.
  WREN_MEDIA_ACTION_TOGGLE_MICROPHONE = 1u << 11,
  WREN_MEDIA_ACTION_TOGGLE_CAMERA = 1u << 12,
  WREN_MEDIA_ACTION_HANG_UP = 1u << 13,
} WrenMediaActions;

// A call's microphone or camera, as its page says
// (navigator.mediaSession.setMicrophoneActive and setCameraActive).
typedef enum WrenMediaDevice {
  // The page has not said.
  WREN_MEDIA_DEVICE_UNKNOWN = 0,

  WREN_MEDIA_DEVICE_ON = 1,
  WREN_MEDIA_DEVICE_OFF = 2,
} WrenMediaDevice;

// A tab's media (WrenTabState.media). WREN_TAB_FIELD_MEDIA reports a change.
typedef struct WrenTabMedia {
  WrenMediaPlayback playback;
  // WrenMediaActions bits.
  uint32_t actions;
  // True if Chromium knows the media's position. The rest of the position
  // is 0 without it.
  bool has_position;
  // Where the media is at the read, in milliseconds. Chromium reports a
  // change only when the position jumps or the rate changes, not as the
  // media plays: between reports, the position moves by `rate` times the
  // time since the read.
  int64_t position_ms;
  // The media's length in milliseconds, 0 for a stream with no end
  // (`live`).
  int64_t duration_ms;
  // 1 at normal speed, 0 while paused.
  double rate;
  // True for a stream with no end. Seeking is not offered.
  bool live;

  WrenMediaDevice microphone;
  WrenMediaDevice camera;
} WrenTabMedia;

// Whether a tab's page is signing in with Apple through macOS's own sheet
// (WrenStartup.sign_in_with_apple). WREN_TAB_FIELD_SIGN_IN_WITH_APPLE reports
// a change.
typedef enum WrenSignInWithApple {
  WREN_SIGN_IN_WITH_APPLE_NONE = 0,
  // Apple's sheet is open over the app's window for the tab's page, from when
  // it opens until the user finishes or cancels it. An app can show its own
  // effect over the tab meanwhile. A popup's page that signs in reports it on
  // the popup's tab.
  WREN_SIGN_IN_WITH_APPLE_SIGNING_IN = 1,
} WrenSignInWithApple;

// How a tab's last Sign in with Apple through macOS's sheet ended.
// WREN_TAB_FIELD_SIGN_IN_WITH_APPLE reports a change.
typedef enum WrenSignInWithAppleResult {
  // None has ended in this tab yet.
  WREN_SIGN_IN_WITH_APPLE_RESULT_NONE = 0,
  // Apple approved it, and its answer went to the page. Whether the site
  // then signs the user in is up to the site.
  WREN_SIGN_IN_WITH_APPLE_RESULT_APPROVED = 1,
  // The user cancelled the sheet. The page stays where it was.
  WREN_SIGN_IN_WITH_APPLE_RESULT_CANCELLED = 2,
  // macOS reported an error, or its answer was not Apple's. The page goes on
  // to Apple's sign-in page.
  WREN_SIGN_IN_WITH_APPLE_RESULT_FAILED = 3,
} WrenSignInWithAppleResult;

typedef struct WrenTabState {
  // True while any frame of the page loads, an iframe's included, also after
  // the page itself has finished. Draw a spinner from shows_loading instead.
  bool loading;
  // True while Chrome shows the tab's spinner and its Stop button: while the
  // page itself loads, from the start of a navigation to a new document until
  // the page's load event. An iframe that loads later does not count, and
  // neither does a change of the URL's fragment.
  // WREN_TAB_FIELD_SHOWS_LOADING reports a change.
  bool shows_loading;
  // How far the page's load has got, as a whole percent from 1 to 100, while
  // shows_loading is true, and 0 otherwise. Chromium starts it at 10 when a
  // navigation starts. WREN_TAB_FIELD_LOAD_PROGRESS reports a change.
  int load_progress;

  bool can_go_back;
  bool can_go_forward;
  bool pinned;
  // True if Chromium, an extension or Wren_DiscardTab discarded the page to
  // save memory. Activating or reloading the tab loads it again.
  bool discarded;
  // All zero if the tab is in no group.
  WrenTabGroupID group;
  // Why the page is gone, if it is. A crashed tab's view shows nothing. The
  // app shows its own crashed state, and Wren_Reload loads the page again.
  WrenTabCrash crash;

  WrenDevTools devtools;
  // All zero if the tab is in no split.
  WrenSplitID split;
  // Only a tab the Browser shows has a status. That is its active tab, and
  // the other tab of the active tab's split.
  WrenTabStatus status;
  // True while the tab's page is in a <wren-view> element of a web view's
  // page ("Views in a web view", WrenWebView.h). Wren_FocusTab gives it the
  // keyboard there.
  //
  // An element gets its page only after the page's script asks for it. So
  // give a newly active tab the keyboard once this is true. It is false while
  // the page is in the tab's own view. It is also false from when the page
  // leaves the element, or is replaced by a discard, until the new page is in
  // an element.
  bool in_element;
  // When the tab was last in use, in milliseconds since 1970, UTC, by
  // Chromium's clock. On Windows that clock can differ from the system clock
  // by up to a millisecond. While the tab is shown, or is its Browser's active
  // tab, it is the current time.
  // Otherwise it is when the tab was hidden or stopped being active,
  // whichever came later. So the active tab of a Browser whose window is
  // minimised, covered or on another Space, or that is in the background
  // (Wren_SetBrowserBackgrounded), reads the current time, as Chrome never
  // takes the active tab for idle. A restored tab keeps its time from the
  // launch before until it is shown. A tab added in the background has the
  // time it was made. No change is reported: read it when deciding.
  int64_t last_active_ms;
  // WrenTabAlerts bits. WREN_TAB_FIELD_ALERTS reports a change.
  uint32_t alerts;
  // True while the tab's sound is muted: by Wren_SetTabMuted, by its site's
  // sound setting (WREN_CHROMIUM_COMMAND_MUTE_SITE) or by an extension.
  // WREN_TAB_FIELD_MUTED reports a change.
  bool muted;
  // True if closing the tab may show its page's "Leave site?" prompt: a frame
  // of the page has a beforeunload handler, and the user has used that frame.
  // The handler may still let the tab close. No change is reported: read it
  // when deciding.
  bool may_ask_before_close;
  // True while the tab is kept out of the session (Wren_SetTabSessionExcluded).
  // WREN_TAB_FIELD_SESSION_EXCLUDED reports a change.
  bool session_excluded;
  // True while the page waits to load until it is shown: a tab a restore
  // left in the background, a discarded tab, or a background tab whose
  // frame crashed. Showing, reloading or capturing the tab loads it. After a
  // restore, Chromium also loads background tabs itself, as Chrome does: at
  // least 4, and up to 20 while memory allows, of those used in the last 30
  // days. A change comes with WREN_TAB_FIELD_LOADING or
  // WREN_TAB_FIELD_DISCARDED, except a background tab's crashed frame, which
  // Chromium does not report.
  bool unloaded;
  // True while the app has set the tab to ignore input
  // (Wren_SetTabIgnoresInput). A block of Chromium's own, such as DevTools',
  // does not show here. WREN_TAB_FIELD_IGNORES_INPUT reports a change.
  bool ignores_input;
  // The tab whose page opened this one, or WREN_NO_TAB: by a link, a script,
  // a click with a key held or the page's context menu. It names the opener
  // even when a noopener link hides it from the page, and after the opener
  // closes. Open Link in Incognito Window names a tab of the original
  // Profile. It is set by the time on_changed or on_browser_opened first
  // gives the tab, never changes, and stays when the tab moves to another
  // Browser or its page is discarded. The session does not keep it.
  WrenTabID opened_by;
  // How opened_by opened it; WREN_TAB_OPENED_AS_NONE without opened_by.
  WrenTabOpenedAs opened_as;
  // True while the app has set the tab to watch its navigations
  // (Wren_SetTabWatchesNavigations). WREN_TAB_FIELD_WATCHES_NAVIGATIONS
  // reports a change.
  bool watches_navigations;
  // The request whose answer opened this tab, or WREN_NO_NAVIGATION: an
  // on_navigation request answered WREN_NAVIGATION_OPEN_IN_NEW_TAB, or any
  // on_open_tab request (WrenNavigation.h). Set, with opened_by, by the time
  // on_changed or on_browser_opened first gives the tab, and kept as
  // opened_by is.
  WrenNavigationID opened_for_request;
  // What the tab's media is doing. See "A tab's media".
  WrenTabMedia media;
  // Whether macOS's Sign in with Apple sheet is open for the tab's page.
  WrenSignInWithApple sign_in_with_apple;
  // How the tab's last one ended. It changes, with sign_in_with_apple going
  // back to NONE, in the same WREN_TAB_FIELD_SIGN_IN_WITH_APPLE record.
  WrenSignInWithAppleResult sign_in_with_apple_result;
} WrenTabState;

WREN_API WrenResult Wren_GetTabState(WrenTabID tab, WrenTabState* state);

// A tab's ID, state and strings, as Wren_CopyTab and Wren_CopyTabs return it.
typedef struct WrenTabInfo {
  WrenTabID id;
  WrenTabState state;
  const char* title;
  const char* url;
  const char* status_text;
  const char* persistent_id;
  const char* media_title;
  const char* media_artist;
  const char* media_album;
  const char* media_source;
} WrenTabInfo;

// Reads one tab's full state and strings into an owned copy, freed with
// Wren_Free. Returns WREN_ERROR_TAB_UNAVAILABLE if no open tab has this ID.
WREN_API WrenResult Wren_CopyTab(WrenTabID tab, WrenTabInfo** info);

// Copies the tab's favicon as a PNG into `buffer` if it fits, and returns the
// PNG's size in bytes. Returns 0 if the tab has no favicon, or none yet. The
// PNG is at the largest scale Chromium keeps, 2x on a Mac. Draw it at 16
// points.
WREN_API size_t Wren_CopyTabFaviconPNG(WrenTabID tab,
                                       uint8_t* buffer,
                                       size_t size);

// Moves the tab to `index` within its Browser. Chromium keeps pinned tabs
// first and a group's tabs together, so the tab may end up at another index.
// Wren_GetTabIndex gives the index it ends up at.
WREN_API WrenResult Wren_MoveTab(WrenTabID tab, size_t index);
// Pins or unpins the tab. Pinning moves the tab to the end of the pinned
// tabs. Unpinning moves it to the start of the others.
WREN_API WrenResult Wren_SetTabPinned(WrenTabID tab, bool pinned);
// Mutes or unmutes the tab's sound, as Chrome's speaker on a tab does. It
// unmutes a tab its site's sound setting muted, too. Chromium does not keep
// it in the session.
WREN_API WrenResult Wren_SetTabMuted(WrenTabID tab, bool muted);

// Makes the tab's page ignore input, or take it again. While it ignores,
// Chromium drops the mouse, the wheel, keys, drags and accessibility actions
// meant for the page, as under one of its own tab-modal dialogs. A screen
// reader can still read the page. The setting stays with the tab when it
// moves to another Browser, and when its page is replaced, as a discard
// does. The session does not keep it. WREN_TAB_FIELD_IGNORES_INPUT reports
// a change.
//
// The page can still take the keyboard and an input method's text. Keep the
// keyboard off the tab while it ignores: Wren_FocusTab refuses it, but the
// Tab key from a view beside it and AppKit's key view loop can still give it
// the keyboard.
//
// A block of Chromium's own, such as DevTools', is separate: lifting the
// app's leaves it.
//
// - WREN_ERROR_TAB_UNAVAILABLE if no open tab has the ID.
// - WREN_ERROR_NOT_ALLOWED inside on_popover.
WREN_API WrenResult Wren_SetTabIgnoresInput(WrenTabID tab, bool ignores);

// --- A tab's media ----------------------------------------------------------
//
// What a tab plays, from Chromium's media session for the tab, as Chrome's
// media controls in its toolbar show it: WrenTabState.media, the media kinds
// of WrenTabText, the artwork, and calls that act on it. The app draws the
// controls. macOS's Now Playing, the keyboard's media keys and the Picture in
// Picture window's buttons stay Chromium's, and act on the same media, so
// every change reaches the app as a WREN_TAB_FIELD_MEDIA or
// WREN_TAB_FIELD_MEDIA_METADATA record.

// Copies the artwork the page gives its media as a PNG into `buffer` if it
// fits, and returns the PNG's size in bytes. Returns 0 if the page gives
// none, or while Wren is still fetching it: WREN_TAB_FIELD_MEDIA_METADATA
// reports it when it arrives. It is the image Chrome's media controls pick,
// at least 114 pixels and as near 512 as the page has.
WREN_API size_t Wren_CopyTabMediaArtworkPNG(WrenTabID tab,
                                            uint8_t* buffer,
                                            size_t size);

// Asks the tab's media to do one action of WrenTabMedia.actions, as Chrome's
// media controls do. The call sends it to the page and returns: the result
// comes as a WREN_TAB_FIELD_MEDIA record, or as the page's own change. It
// may be made anywhere, inside any callback.
//
// - WREN_ERROR_TAB_UNAVAILABLE if no open tab has the ID.
// - WREN_ERROR_INVALID_ARGUMENT for none or more than one bit, or for
//   WREN_MEDIA_ACTION_SEEK_TO, which is Wren_SeekTabMedia.
// - WREN_ERROR_NOT_ALLOWED if the tab's media does not offer the action now.
WREN_API WrenResult Wren_ControlTabMedia(WrenTabID tab,
                                         WrenMediaActions action);

// Seeks the tab's media to `position_ms` from its start, as
// Wren_ControlTabMedia acts. A position past the end goes to the end.
//
// - WREN_ERROR_TAB_UNAVAILABLE if no open tab has the ID.
// - WREN_ERROR_INVALID_ARGUMENT for a negative position.
// - WREN_ERROR_NOT_ALLOWED unless the media offers WREN_MEDIA_ACTION_SEEK_TO.
WREN_API WrenResult Wren_SeekTabMedia(WrenTabID tab, int64_t position_ms);

// --- Moving tabs ------------------------------------------------------------

// Moves tabs to `target`, another Browser. The tabs keep their pages, their
// history, their IDs and their views. What a tab carries comes with it: a
// dialog over its page, and DevTools docked to it.
//
// - The tabs must all be in one Browser. Both Browsers must be normal
//   (WREN_BROWSER_NORMAL) and of the same Profile. An off-the-record Profile
//   is its own, apart from its original.
// - `options->index` is where the first tab goes in `target`. The others
//   follow it, in the order they had in their Browser. WREN_INDEX_END, or an
//   index past the end, puts them at the end. NULL `options` puts them at the
//   end and activates one.
// - Pinned tabs stay pinned, and go among the target's pinned tabs. The
//   others go after those.
// - A group all of whose tabs move goes with them, keeping its ID, title,
//   colour and collapsed state. Tabs that leave others of their group behind
//   leave the group.
// - Naming either tab of a split moves the whole split, keeping its ID.
// - A tab or split that lands between two tabs of one group joins that
//   group, as with Wren_MoveTab. A whole group that would land inside another
//   goes to that group's nearer end.
// - With `options->activate`, the tabs' Browser's active tab becomes the
//   target's active tab if it moves, and otherwise the first tab moved does.
//   Without it, the target keeps its active tab. The tabs' Browser picks a
//   new active tab, as when a tab closes.
// - Wren does not bring the target's window forward.
// - If every tab of their Browser moves, that Browser closes after the call
//   returns, as when its last tab closes. on_browser_closed reports it.
//
// Nothing moves when the call fails. It returns WREN_ERROR_INVALID_ARGUMENT
// if `count` is 0, an ID repeats, the tabs are in different Browsers, or
// `target` is their own Browser. It returns WREN_ERROR_TAB_UNAVAILABLE if a
// tab is not open, and WREN_ERROR_CLOSED if either Browser has closed or is
// closing. It returns WREN_ERROR_NOT_ALLOWED if either Browser is not normal,
// or if their Profiles differ.
WREN_API WrenResult Wren_MoveTabsToBrowser(const WrenTabID* tabs,
                                           size_t count,
                                           WrenBrowser* target,
                                           const WrenTabOptions* options);
// Moves tabs to a new normal Browser of their Profile, as
// Wren_MoveTabsToBrowser moves them. The tabs' Browser's active tab becomes
// the new Browser's active tab if it moves, and otherwise the first tab moved
// does. The app shows the new Browser as it shows one it creates
// (Wren_CreateBrowser). on_browser_opened does not run for it.
//
// `callback` runs from the event loop. It receives the new Browser, with one
// reference, or NULL and the error. The errors are those of
// Wren_MoveTabsToBrowser, and WREN_ERROR_NOT_ALLOWED if the tabs would leave
// their Browser with none, or if Chromium's policy forbids a new window for
// the Profile.
WREN_API void Wren_MoveTabsToNewBrowser(const WrenTabID* tabs,
                                        size_t count,
                                        WrenBrowserCallback callback,
                                        void* context);

// Moves the tab of a popup into `target`, a normal Browser of its Profile, as
// Chrome's Show as Tab does. The page keeps its history, its state and
// window.opener, and does not load again. A dialog over the page comes with
// it, and so does its DevTools.
//
// The tab cannot keep its ID across kinds of Browser: it becomes a new tab,
// with a new ID and a new view. `*moved_tab` receives the new ID. Its
// persistent ID (WREN_TAB_TEXT_PERSISTENT_ID) stays the same.
//
// - The tab's Browser must be WREN_BROWSER_POPUP or WREN_BROWSER_APP_POPUP.
// - `options` as for Wren_MoveTabsToBrowser: the tab is never pinned, and
//   joins a group it lands inside. NULL `options` appends it and activates
//   it.
// - A page in full screen leaves it.
// - Wren does not bring the target's window forward.
// - The popup, left with no tabs, closes after the call returns.
//   on_browser_closed reports it.
//
// Nothing moves when the call fails. It returns WREN_ERROR_INVALID_ARGUMENT
// if `moved_tab` is NULL or `target` is the tab's own Browser,
// WREN_ERROR_TAB_UNAVAILABLE if no open tab has the ID, and WREN_ERROR_CLOSED
// if either Browser has closed or is closing. It returns
// WREN_ERROR_NOT_ALLOWED if the tab's Browser is of another kind, or if
// `target` is not normal or is of another Profile.
WREN_API WrenResult Wren_MovePopupTabToBrowser(WrenTabID tab,
                                               WrenBrowser* target,
                                               const WrenTabOptions* options,
                                               WrenTabID* moved_tab);
// Receives the new Browser of Wren_MovePopupTabToNewBrowser or
// Wren_MoveTabToNewPopup, with one reference, and the moved tab's new ID. On an
// error, `browser` is NULL and `tab` is WREN_NO_TAB.
typedef void (*WrenMovedTabCallback)(void* context,
                                     WrenResult result,
                                     WrenBrowser* browser,
                                     WrenTabID tab);
// Moves the tab of a popup into a new normal Browser of its Profile, as
// Wren_MovePopupTabToBrowser moves it. The tab is the new Browser's only tab,
// and active. The app shows the new Browser as it shows one it creates
// (Wren_CreateBrowser). on_browser_opened does not run for it.
//
// `callback` runs from the event loop, before on_browser_closed reports the
// popup. The errors are those of Wren_MovePopupTabToBrowser, and
// WREN_ERROR_NOT_ALLOWED if Chromium's policy forbids a new window for the
// Profile.
WREN_API void Wren_MovePopupTabToNewBrowser(WrenTabID tab,
                                            WrenMovedTabCallback callback,
                                            void* context);

// Moves a tab of a normal Browser into a new popup Browser of its Profile, as
// its only tab. The page does not load again: it keeps its history, its state
// and window.opener. A dialog over the page and its DevTools come with it.
// Wren_MovePopupTabToBrowser and Wren_MovePopupTabToNewBrowser move it back.
//
// As there, the tab becomes a new tab, with a new ID and a new view. Its
// persistent ID (WREN_TAB_TEXT_PERSISTENT_ID) stays the same.
//
// - The popup is a WREN_BROWSER_POPUP as Wren_CreatePopupBrowser makes it,
//   with `x`, `y`, `width` and `height` as there. The app shows it, and
//   on_browser_opened does not run for it.
// - The tab leaves its group and its split, and is not pinned. An app that
//   puts it back in its place remembers the place.
// - A page in full screen leaves it.
// - A Browser left with no tabs closes. on_browser_closed reports it, after
//   `callback` has given the app the popup.
//
// `callback` runs from the event loop. Nothing moves on an error:
//
// - WREN_ERROR_TAB_UNAVAILABLE if no open tab has the ID.
// - WREN_ERROR_CLOSED if the tab's Browser is closing.
// - WREN_ERROR_NOT_ALLOWED if the tab's Browser is not normal, if the tab is
//   in a Wren_CloseTabs request, if Chromium's policy forbids a new window for
//   the Profile, and inside on_popover.
// - WREN_ERROR_INVALID_ARGUMENT for a size below 0 or not a number.
WREN_API void Wren_MoveTabToNewPopup(WrenTabID tab,
                                     double x,
                                     double y,
                                     double width,
                                     double height,
                                     WrenMovedTabCallback callback,
                                     void* context);

// --- A tab's renderer -------------------------------------------------------

// Discards the tab's page to free its memory, as chrome.tabs.discard does.
// The tab keeps its ID, its view, its history, its title and its favicon, and
// loads its page again when it is activated or reloaded. What the page held
// in memory is lost. WrenTabState.discarded and unloaded read true once the
// call returns, and WREN_TAB_FIELD_DISCARDED reports it. A tab discarded
// already stays so, and the call returns WREN_OK.
//
// The page is not asked: its beforeunload does not run, and sound, a call or
// a half-filled form does not stop it. An app that discards tabs by itself
// reads WrenTabState first, such as alerts, media, devtools and
// may_ask_before_close.
//
// - WREN_ERROR_TAB_UNAVAILABLE if no open tab has the ID.
// - WREN_ERROR_NOT_ALLOWED for a tab that would be left blank on screen: its
//   Browser's active tab, the other tab of the active tab's split, and one
//   whose page is visible, such as in a <wren-view>. A popup's tab is always
//   its active one.
// - WREN_ERROR_NOT_ALLOWED if the tab is in a Wren_CloseTabs request, if its
//   Browser is in a Wren_CloseBrowsers request or closing, while a quit is
//   under way, and inside on_popover.
WREN_API WrenResult Wren_DiscardTab(WrenTabID tab);

// Ends the renderer process of the tab's page, as Chrome's task manager's End
// Process does. The page's state reads WREN_TAB_CRASH_KILLED, and
// Wren_Reload loads it again. Every other page and frame in that process,
// other tabs' and web views' included, ends with it, each reading killed too,
// as in Chrome. Returns WREN_ERROR_NOT_ALLOWED for a tab whose page has no
// live renderer (not loaded, discarded, crashed, or still starting one), and
// inside on_popover or on_fullscreen.
WREN_API WrenResult Wren_KillTabRenderer(WrenTabID tab);

// --- Tab groups -------------------------------------------------------------

typedef enum WrenTabGroupColor {
  WREN_TAB_GROUP_GREY = 0,
  WREN_TAB_GROUP_BLUE = 1,
  WREN_TAB_GROUP_RED = 2,
  WREN_TAB_GROUP_YELLOW = 3,
  WREN_TAB_GROUP_GREEN = 4,
  WREN_TAB_GROUP_PINK = 5,
  WREN_TAB_GROUP_PURPLE = 6,
  WREN_TAB_GROUP_CYAN = 7,
  WREN_TAB_GROUP_ORANGE = 8,
} WrenTabGroupColor;

// Puts the tabs in a new group. They must all be in one Browser. `*group`
// receives the group's ID. Pinned tabs are unpinned, and the tabs move next to
// each other. Returns WREN_ERROR_NOT_ALLOWED if the Browser has no tab strip,
// such as a popup.
WREN_API WrenResult Wren_GroupTabs(const WrenTabID* tabs,
                                   size_t count,
                                   WrenTabGroupID* group);
// Adds the tabs to an existing group in their Browser.
WREN_API WrenResult Wren_AddTabsToGroup(const WrenTabID* tabs,
                                        size_t count,
                                        WrenTabGroupID group);
// Takes the tabs out of their groups. A group closes when its last tab leaves
// it.
WREN_API WrenResult Wren_UngroupTabs(const WrenTabID* tabs, size_t count);

// Moves the group's tabs together within its Browser, as dragging its header
// in Chrome's tab strip does. The group keeps its ID, title, colour and
// collapsed state, and a split in it stays a split.
//
// `index` is where the group's first tab goes, counted among the tabs that do
// not move. Wren makes it valid as Chrome's strip does: never among the pinned
// tabs or past the end, never inside another group but at its nearer end, and
// never between a split's two tabs but at the split's nearer end.
// Wren_GetTabIndex gives where the group's tabs end up.
WREN_API WrenResult Wren_MoveTabGroup(WrenTabGroupID group, size_t index);

// Returns the group's Browser, borrowed. NULL if no open group has this ID.
WREN_API WrenBrowser* Wren_GetTabGroupBrowser(WrenTabGroupID group);

// A tab group's ID, title, colour and collapsed state, as Wren_CopyTabGroup
// and Wren_CopyTabs return it.
typedef struct WrenTabGroupInfo {
  WrenTabGroupID id;
  const char* title;
  WrenTabGroupColor color;
  bool collapsed;
} WrenTabGroupInfo;

// Reads the group's title, colour and collapsed state into an owned copy,
// freed with Wren_Free. Returns WREN_ERROR_GROUP_UNAVAILABLE if no open group
// has this ID.
WREN_API WrenResult Wren_CopyTabGroup(WrenTabGroupID group,
                                      WrenTabGroupInfo** info);
// Sets the group's title, colour and collapsed state. `title` may be NULL or
// empty for a group with no title.
WREN_API WrenResult Wren_SetTabGroupVisuals(WrenTabGroupID group,
                                            const char* title,
                                            WrenTabGroupColor color,
                                            bool collapsed);

// A split's ID, two tabs, layout and ratio, as Wren_CopyTabs returns it.
typedef struct WrenTabSplitInfo {
  WrenSplitID id;
  WrenTabID first;
  WrenTabID second;
  WrenSplitLayout layout;
  double ratio;
} WrenTabSplitInfo;

// A Browser's whole tab strip: its active tab, tabs in order, groups and
// splits, as Wren_CopyTabs returns it. Freed with Wren_Free.
typedef struct WrenTabs {
  WrenTabID active_tab;
  const WrenTabInfo* tabs;
  size_t tab_count;
  const WrenTabGroupInfo* groups;
  size_t group_count;
  const WrenTabSplitInfo* splits;
  size_t split_count;
} WrenTabs;

// Reads a Browser's whole tab strip (tabs, groups and splits) into an owned
// copy, freed with Wren_Free. Returns WREN_ERROR_CLOSED once the Browser has
// closed.
WREN_API WrenResult Wren_CopyTabs(WrenBrowser* browser, WrenTabs** tabs);

// --- Tab views --------------------------------------------------------------
//
// A tab's view is an NSView on macOS and an HWND on Windows. The app places it
// in its own window, like any other view. It holds the tab's page. While
// DevTools is docked to the tab, it holds DevTools too, which Wren lays out on
// the side that DevTools' own dock menu chose: right, left or below the page.
//
// - Chromium draws the page only while the view is in a window, no ancestor
//   of the view is hidden, and the window is not covered. Otherwise the page
//   is hidden and stops drawing. Remove or hide the views of tabs that are not
//   on screen. Wren_CaptureTab draws a hidden page once, for its picture.
// - The page is the view's size. A view taken out of its window keeps its
//   size. While the app has given the view no size, a page that left a
//   <wren-view> element keeps the element's size. Set the view's
//   frame or its autoresizing mask, or on Windows its size with SetWindowPos.
//   A background tab whose view has never had a size, and whose page has
//   never been in an element, draws at the size Chromium gave its page.
// - Give the view, and the side panel view, a whole number of points each
//   way. Chromium sizes a page in whole points and drops any fraction. In a
//   view 600.5 points tall the page is 600 points tall, and whatever is behind
//   the view shows in a strip along its bottom edge, one pixel at 2x.
// - The page's scale, its devicePixelRatio, follows the window's screen.
// - The view stays the same for the whole life of the tab. That includes when
//   Chromium replaces the page inside it by discarding it, and when the tab
//   moves to another Browser. A popup's tab that moves to a normal Browser
//   becomes a new tab, with a new view (Wren_MovePopupTabToBrowser), and so
//   does a tab that moves to a popup (Wren_MoveTabToNewPopup).

// Returns the tab's view, or NULL. Borrowed, and valid until the tab closes.
WREN_API void* Wren_GetTabView(WrenTabID tab);

// Gives the tab's page keyboard focus within its view's window. It restores
// focus to the element that had it, as Chrome does when switching tabs.
// If the window is not key, not yet shown, or minimised, the page has the
// keyboard once the window is key, as with Wren_FocusWebView.
//
// A page that wants the address field to have focus instead, such as the New
// Tab page, gets on_focus_location_bar. The call does not make the window key.
// It does nothing while the view is in no window. A tab that a web view's page
// shows (WrenWebView.h) takes focus there, in that web view's window. A tab
// that ignores input (Wren_SetTabIgnoresInput) gets WREN_ERROR_NOT_ALLOWED.
WREN_API WrenResult Wren_FocusTab(WrenTabID tab);

// --- DevTools ---------------------------------------------------------------
//
// DevTools stays with the page it inspects. Docked, it is part of the tab's
// view. DevTools' own dock menu moves it to another side, or to a window of
// its own, and back. That window is a WREN_BROWSER_DEVTOOLS Browser, which
// reaches on_browser_opened.
//
// Only DevTools opened for a tab of a normal Browser can dock. For any other
// tab, it opens in its own window and stays in one, also once a popup's tab
// moves to a normal Browser: close it and open it again to dock it. DevTools
// docked to a tab stays docked when the tab moves to a popup.

// Opens DevTools for the tab, docked on the side `place` names, or in its own
// window for WREN_DEVTOOLS_UNDOCKED. WREN_DEVTOOLS_CLOSED opens it where
// DevTools was last, which is on the right the first time. If DevTools is
// already open, it is shown where it is, not moved.
//
// Returns WREN_ERROR_NOT_ALLOWED if Chromium's policy forbids DevTools for the
// page.
WREN_API WrenResult Wren_OpenDevTools(WrenTabID tab, WrenDevTools place);
// Closes the tab's DevTools, docked or not. DevTools may cancel the close, as
// it can when the user clicks its own close button.
WREN_API WrenResult Wren_CloseDevTools(WrenTabID tab);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_TABS_H_
