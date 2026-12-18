// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: restoring sessions and closed tabs (C API). Wren.h includes this
// header. Wren.h also explains threads and handles.
//
// Chromium records each Browser of a persistent or ephemeral Profile as the
// app uses it. The record holds the Browser's tabs, each tab's history, which
// tabs are pinned, the groups and the active tab.
//
// Chromium never restores a session by itself. The app decides when to ask:
// at launch, from a Restore button, or never.
//
// - The last session is what the Profile's Browsers held when the app last
//   quit or crashed. It leaves out windows the user closed before quitting,
//   except the last one closed.
// - If a launch opens a Browser and never restores, its own session replaces
//   the last session when the app quits.
// - Chromium also keeps a list of recently closed tabs and windows, across
//   launches, for Reopen Closed Tab.
// - The app can tag each Browser with a short string. Chromium keeps the tag
//   with the Browser in the session and in the list of closed windows.
// - Each tab has a persistent ID, which a restored tab has again.
// - A launch keeps the last session's session cookies and sessionStorage for a
//   Profile set to keep them (Wren_SetProfileKeepsSessionData), and for every
//   Profile after a relaunch, as Chrome does. Otherwise it deletes them as the
//   Profile loads, before the app can restore.
//
// An off-the-record Profile has no last session and no closed tabs.

#ifndef WREN_PUBLIC_WREN_SESSION_H_
#define WREN_PUBLIC_WREN_SESSION_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// --- The last session -------------------------------------------------------

typedef struct WrenSessionState {
  // The number of windows with tabs, and of their tabs, that a restore would
  // bring back.
  size_t window_count;
  size_t tab_count;
  // True if the app did not quit but crashed or was killed. In that case
  // Chrome offers to restore instead of restoring.
  bool crashed;
  // True if the last session ended in a relaunch: Chromium's own, from
  // Wren_Relaunch or About's Relaunch, or one handed to the app
  // (Wren_LeaveRelaunchToApp). Chrome restores after a relaunch, and every
  // Profile keeps its session data for the app's restore. The same for every
  // Profile.
  bool relaunched;
} WrenSessionState;

// `state` is valid only during the call. It is NULL unless `result` is
// WREN_OK.
typedef void (*WrenSessionCallback)(void* context,
                                    WrenResult result,
                                    const WrenSessionState* state);

// Reads what `profile`'s last session holds, without restoring it. Returns
// WREN_ERROR_NOT_ALLOWED for an off-the-record Profile.
WREN_API void Wren_GetLastSession(WrenProfile* profile,
                                  WrenSessionCallback callback,
                                  void* context);

// `tab_count` is the number of tabs restored. It is 0 if the last session
// held none.
typedef void (*WrenRestoreCallback)(void* context,
                                    WrenResult result,
                                    size_t tab_count);

// Restores `profile`'s last session.
//
// Each window of the session becomes a new Browser with its tabs in place.
// Each one reaches on_browser_opened, like any Browser Chromium opens. A
// restored tab loads its page the first time it becomes active. `callback`
// runs after the last Browser has opened.
//
// A launch restores a Profile's last session once, as Chrome does. Once a
// restore has started, later calls for the same Profile return
// WREN_ERROR_NOT_ALLOWED until the app quits, even if the Profile closes and
// opens again. A call that returns another error, or WREN_ERROR_NOT_ALLOWED for
// an off-the-record Profile or from inside a callback, restored nothing, and
// can be made again.
//
// A quit asked while a restore is under way waits for it. `callback` runs, and
// the restored Browsers open, before the quit goes on.
WREN_API void Wren_RestoreLastSession(WrenProfile* profile,
                                      WrenRestoreCallback callback,
                                      void* context);

// --- Session data -----------------------------------------------------------
//
// A Profile's session data is its session cookies, the ones with no expiry,
// and its pages' sessionStorage. A Profile set to keep it keeps the last
// session's for the app's restore, as Chrome does when it continues where it
// left off. It is Chrome's own setting, which chrome://settings/onStartup also
// changes, and WREN_CHANGE_PROFILES reports a change from the app or from
// Chromium's pages. The setting restores nothing by itself. A Profile reads it
// as it loads, so a change applies from the Profile's next load.
//
// With the setting on, closing the Profile's last window keeps the data of the
// sites the user set to clear on exit, as Chrome does. It deletes only what
// policy marks to clear.

// Turns the setting on or off, as chrome://settings/onStartup does: on chooses
// Continue where you left off, and off chooses the New Tab page when the
// setting is on. The list of pages chrome://settings keeps for Open a specific
// set of pages stays as it is. Returns
// WREN_ERROR_INVALID_ARGUMENT for an off-the-record or ephemeral Profile,
// WREN_ERROR_NOT_ALLOWED when policy sets it, and WREN_ERROR_CLOSED once the
// Profile has closed.
WREN_API WrenResult Wren_SetProfileKeepsSessionData(WrenProfile* profile,
                                                    bool on);
// Whether the setting is on, by the app or in Chromium's pages. It reads the
// setting, even after a relaunch. Returns false if the Profile has closed, or
// is not persistent.
WREN_API bool Wren_GetProfileKeepsSessionData(WrenProfile* profile);

// --- A Browser's tag --------------------------------------------------------
//
// A Browser can carry a short string of the app's, its session tag. Chromium
// saves the tag with the Browser in the session, and with the window in the
// list of closed windows. A Browser that a restore or Reopen Closed Tab brings
// back has its tag already when it reaches on_browser_opened.
//
// Use it to put a window back together. A window that shows several Browsers
// in turn ("Several Browsers in one window", WrenBrowser.h) tags each of them
// with the window and the Browser's place in it. When restored Browsers reach
// on_browser_opened, the app reads their tags and attaches each one to the
// window it names.
//
// Chromium records each Browser as a window of its own. A restore brings back
// all of them, but Reopen Closed Tab brings back one Browser at a time, from
// the list of the Browser's own Profile.

// Sets `browser`'s tag, or removes it if `tag` is "". A Browser has no tag
// until the app sets one, unless a restore or Reopen Closed Tab brought it back
// with one. A Browser Chromium opens from a tagged one, such as a new window or
// a popup, has no tag.
//
// The tag is at most 128 bytes of UTF-8, not counting the terminating NUL.
// That is the most Chromium keeps with a closed window across a relaunch.
// Returns WREN_ERROR_INVALID_ARGUMENT for a longer tag, for one that is not
// UTF-8, or for NULL. The Browser keeps its old tag then. Returns
// WREN_ERROR_CLOSED once the Browser has closed.
//
// The tag is saved wherever Chromium saves the Browser. An off-the-record
// Profile has no session, so its Browser keeps its tag only while it is open.
// It can be set at any time, also from inside on_popover and the other
// callbacks inside Chromium's call. No change is reported, since only the app
// sets it.
WREN_API WrenResult Wren_SetBrowserSessionTag(WrenBrowser* browser,
                                              const char* tag);
// Copies `browser`'s tag. "" if it has none, or once it has closed.
WREN_API size_t Wren_CopyBrowserSessionTag(WrenBrowser* browser,
                                           char* buffer,
                                           size_t size);

// --- A tab's persistent ID --------------------------------------------------
//
// A WrenTabID lasts one process. A tab's persistent ID lasts as long as the
// tab, across launches. Key what the app keeps for each tab by it, such as a
// name the user gave the tab, to find the record again after a restore.
//
// - A tab keeps its ID through navigation, moves, also to another Browser,
//   pinning, grouping and discards.
// - A tab that a restore brings back has its ID again, and so does one that
//   Reopen Closed Tab brings back in the same launch.
// - A new tab and a duplicate have a new ID, and so does a tab reopened from
//   the closed tabs of an earlier launch.
//
// An off-the-record Profile has no session, so its tabs' IDs last only while
// the tabs are open.
//
// Wren_CopyTabText copies a tab's persistent ID, with
// WREN_TAB_TEXT_PERSISTENT_ID (WrenTabs.h).

// Keeps the tab out of the session, or puts it back. Use it for a tab the app
// makes again from its own records each launch, which the session would
// otherwise restore a second time.
//
// - The session the next launch restores (Wren_RestoreLastSession) leaves the
//   tab out. So does Wren_GetLastSession's count. Its window keeps the other
//   tabs, in their order, and the active tab is the nearest kept tab, to the
//   right first. A split with one tab left out restores the other as a plain
//   tab. A window of only such tabs is not restored.
// - Closed, the tab is kept in memory: Reopen Closed Tab brings it back in
//   this launch, still kept out, with its persistent ID. Its closed tab is
//   never written to disk. A closed window or group leaves it out.
// - It stays out when it moves to another Browser, from a popup too, and when
//   Chromium discards its page.
// - Its history is kept, and its persistent ID's records
//   (WREN_TAB_TEXT_PERSISTENT_ID) are as for any tab.
// - A tab in a group is also in Chrome's saved copy of that group, which
//   brings the group's tabs back when the group is restored, this tab too.
//   Keep such a tab out of groups.
//
// Wren cannot keep a tab out before Chromium adds it, so call this right after
// Wren_AddTab. Wren takes what was written for the tab out of the session at
// once, before it reaches disk. Each call rewrites the Profile's session, so
// a call per tab for hundreds of tabs costs more than for a few. An
// off-the-record tab may be kept out too; it has no session anyway.
WREN_API WrenResult Wren_SetTabSessionExcluded(WrenTabID tab, bool excluded);

// --- Closed tabs ------------------------------------------------------------

// Returns true if Chromium has a closed tab, group or window to reopen for
// `browser`'s Profile. Chrome enables its Reopen Closed Tab command on the
// same condition.
//
// WREN_CHANGE_CLOSED_TABS reports each change, once the app has read this
// value. Returns false for an off-the-record Profile's Browser, and after the
// Browser has closed. Just after launch, Chromium loads the list of tabs
// closed in earlier launches. The first read starts that load, and returns
// true until it finishes.
WREN_API bool Wren_CanReopenClosedTab(WrenBrowser* browser);

// Reopens what was closed last, as Chrome's Reopen Closed Tab does.
//
// - A tab goes back to its Browser at its old place, with its history. If its
//   Browser has closed, it opens in `browser`.
// - A group comes back with its tabs.
// - A window comes back as a new Browser, which reaches on_browser_opened.
//
// Just after launch, the reopen waits until the list of closed tabs has
// loaded. Returns WREN_ERROR_NOT_ALLOWED if there is nothing to reopen.
//
// A reopened window reaches on_browser_opened before Chromium has taken it off
// the list. Do not call this again from inside that callback, or the same
// window opens twice. Call it from a later turn of the main loop.
//
// After a quit, the list also holds the windows the quit closed, as in Chrome.
WREN_API WrenResult Wren_ReopenClosedTab(WrenBrowser* browser);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_SESSION_H_
