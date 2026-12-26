// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: the changes Wren reports to on_changed (C API). Wren.h includes this
// header. Wren.h also explains threads and handles.

#ifndef WREN_PUBLIC_WREN_CHANGES_H_
#define WREN_PUBLIC_WREN_CHANGES_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// What changed. Each kind names what to read again. Wren reports a kind that
// says "Reported once the app has read it" only after the app's first read of
// what it names. From then on, it reports every change.
typedef enum WrenChangeKind {
  // The list of persistent Profiles changed. See Wren_CopyProfileList.
  WREN_CHANGE_PROFILES = 0,
  // `profile` closed.
  WREN_CHANGE_PROFILE_CLOSED = 1,
  // Tabs were added to `browser`, removed or moved, or its active tab
  // changed. Read its tabs again with Wren_GetTabCount and Wren_GetTabAt.
  WREN_CHANGE_TABS = 2,
  // The fields in `tab_fields` changed for `tab`, which is now in `browser`.
  WREN_CHANGE_TAB = 3,
  // `group`'s title, colour, collapsed state or tabs changed, or it closed.
  // `browser` is its Browser, or NULL once it has closed.
  WREN_CHANGE_GROUP = 4,
  // `split`'s tabs, order, layout or ratio changed, or it ended. `browser` is
  // its Browser, or NULL once it has ended.
  WREN_CHANGE_SPLIT = 5,
  // `browser`'s side panel opened, closed or changed to another panel, or the
  // open panel's width changed. See Wren_CopySidePanel.
  WREN_CHANGE_SIDE_PANEL = 6,
  // A browser-modal dialog opened or closed over `browser`. See
  // Wren_HasModalDialog.
  WREN_CHANGE_MODAL_DIALOG = 7,
  // `browser`'s extension actions changed. An action was added, removed,
  // pinned or reordered, or its icon, name, tooltip, badge, enabled state,
  // popup or pop-out changed, including on a tab switch. Read them again.
  // WREN_CHANGE_EXTENSIONS reports the installed extensions.
  WREN_CHANGE_EXTENSION_ACTIONS = 8,
  // A page action of `browser`'s active tab changed, or the active tab did.
  // An action may have been shown or hidden, or its label, tooltip, icon or
  // bubble changed. Read them again.
  WREN_CHANGE_PAGE_ACTIONS = 9,
  // `browser`'s content setting icons changed, for its active tab. Read them
  // again.
  WREN_CHANGE_CONTENT_SETTINGS = 10,
  // A popover request of `browser`'s, `popover`, changed or closed. Only
  // requests the app answered with WREN_POPOVER_APP report this. See
  // WrenUI.h.
  WREN_CHANGE_POPOVER = 11,
  // What `browser`'s active tab's site shows changed: its security,
  // permissions, devices or cookies. Or the active tab, or its page, changed.
  // See Wren_CopySite. Reported once the app has read it.
  WREN_CHANGE_SITE = 12,
  // What `browser`'s extensions may do on its active tab's site changed: the
  // site setting, their access or their requests. Or the page changed. See
  // Wren_CopyExtensionsSite (WrenUI.h). Reported once the app has read it.
  WREN_CHANGE_EXTENSIONS_SITE = 13,
  // The zoom of `browser`'s active tab changed, or the active tab did. See
  // Wren_CopyZoom. Reported once the app has read it.
  WREN_CHANGE_ZOOM = 14,
  // Whether the page of `browser`'s active tab is bookmarked changed, or its
  // bookmark did. Or the page, or the active tab, changed. See
  // Wren_CopyPageBookmark (WrenUI.h). Reported once the app has read it.
  WREN_CHANGE_BOOKMARK = 15,
  // A page in `browser` entered or left full screen. See
  // Wren_GetFullscreenTab.
  WREN_CHANGE_FULLSCREEN = 16,
  // What `browser`'s address field shows changed: the active tab's address,
  // the active tab, or the default search engine. See Wren_CopyLocation
  // (WrenOmnibox.h). Reported once the app has read it.
  WREN_CHANGE_LOCATION = 17,
  // `browser`'s suggestions changed, or a suggestion's icon arrived. See
  // Wren_CopyOmnibox (WrenOmnibox.h).
  WREN_CHANGE_OMNIBOX = 18,
  // Whether `browser` has a closed tab to reopen changed. See
  // Wren_CanReopenClosedTab (WrenSession.h). Reported once the app has read
  // it.
  WREN_CHANGE_CLOSED_TABS = 19,
  // Chromium asked for `browser`, which is in the background, to come
  // forward. See Wren_HasForegroundRequest. By the time the app hears it,
  // the app may have forgotten it (Wren_ClearForegroundRequest): the getter
  // says what stands.
  WREN_CHANGE_FOREGROUND_REQUEST = 20,
  // `web_view`'s page began or stopped loading, failed to load, drew, or its
  // DevTools opened or closed. Or its process ended or started again. Or its
  // URL or title changed. See Wren_GetWebViewState and Wren_CopyWebViewPage
  // (WrenWebView.h).
  WREN_CHANGE_WEB_VIEW = 21,
  // The state of one or more of `browser`'s anchors changed. An anchor was
  // named or placed, or one of Chromium's bubbles opened or closed at it. See
  // Wren_GetAnchorState (WrenToolbar.h).
  WREN_CHANGE_ANCHORS = 22,
  // `browser` became active or inactive. See Wren_IsBrowserActive
  // (WrenBrowser.h).
  WREN_CHANGE_ACTIVE = 23,
  // `browser`'s find changed. It opened or ended, its text or its matches
  // changed, or the active tab did. See Wren_CopyFind (WrenUI.h).
  WREN_CHANGE_FIND = 24,
  // `profile`'s lists of downloads changed: one was added or went, one
  // entered, left or moved in a list, or the history loaded. See
  // Wren_CopyDownloads and Wren_CopyDownloadHistory (WrenDownloads.h).
  // Reported once the app has read either. A change to one download that
  // leaves the lists as they were is WREN_CHANGE_DOWNLOAD.
  WREN_CHANGE_DOWNLOADS = 25,
  // `browser`'s download button changed. See Wren_GetDownloadButtonState
  // (WrenDownloads.h). Reported once the app has read it.
  WREN_CHANGE_DOWNLOAD_BUTTON = 26,
  // `profile`'s bookmarks changed. An item was added, removed, moved, renamed
  // or given another URL, an item's icon loaded, or the bookmarks loaded. See
  // Wren_GetBookmarksState (WrenBookmarks.h). Reported once the app has read
  // them.
  WREN_CHANGE_BOOKMARKS = 27,
  // Warn Before Quitting was turned on or off, by the app, Chrome's menu
  // item, chrome://settings or policy, or policy began or stopped setting it.
  // See Wren_GetQuitWarningState.
  WREN_CHANGE_QUIT_WARNING = 28,
  // `profile`'s installed extensions changed. One was installed, removed,
  // turned on or off, allowed in incognito or not, pinned, unpinned or
  // moved, or allowed to show its requests or not, or its icon loaded.
  // See Wren_CopyExtensions (WrenExtensions.h). An off-the-record
  // Profile's extensions are its original's, and each of the two the app has
  // read hears the change. Reported once the app has read them.
  WREN_CHANGE_EXTENSIONS = 29,
  // `download`'s progress or state changed. See Wren_CopyDownload
  // (WrenDownloads.h). `profile` is the download's own. Reported once the app
  // has read a list that has it, that of its Profile or of an off-the-record
  // Profile of its Profile's.
  WREN_CHANGE_DOWNLOAD = 30,
  // Whether the app is the default browser changed, as Wren_SetDefaultBrowser
  // or Wren_GetDefaultBrowserState found, or as Wren found when the app became
  // active. Reported once the app has asked.
  WREN_CHANGE_DEFAULT_BROWSER = 31,
  // Chromium loaded `profile` in this launch: persistent, ephemeral or off
  // the record, whoever asked, the ones Wren_OpenProfile and
  // Wren_CreateProfile open included. Each is reported once, and its
  // PROFILE_CLOSED follows when it closes. Profiles loaded before on_ready
  // come in the first on_changed. A Browser Chromium shows for a Profile it
  // has just loaded, as a restore may, reaches on_browser_opened first.
  // Wren_RetainProfile says how long the Profile stays loaded.
  WREN_CHANGE_PROFILE_OPENED = 32,
  // Either of `profile`'s autofill switches was turned on or off, by the app,
  // chrome://settings or policy. See Wren_GetAutofillState (WrenProfile.h).
  // An off-the-record Profile's autofill is its original's, and each of the
  // two the app has read hears the change. Reported once the app has read it.
  WREN_CHANGE_AUTOFILL = 33,
  // `profile`'s cookie settings changed, by the app, chrome://settings,
  // policy or an extension. See Wren_GetCookieSettings (WrenCookies.h). An
  // off-the-record Profile's are its original's, and each of the two the app
  // has read hears the change. Reported once the app has read them.
  WREN_CHANGE_COOKIE_SETTINGS = 34,
  // A context menu request of Chromium's, `context_menu`, changed or closed.
  // One of its items turned on or off, was shown or hidden, or was
  // relabelled, or the request closed. Only requests the app answered with
  // WREN_POPOVER_APP report this. See Wren_CopyContextMenu
  // (WrenContextMenus.h).
  WREN_CHANGE_CONTEXT_MENU = 35,
  // Some of Chromium's commands turned on or off for `browser`. Read again
  // the ones the app shows with Wren_IsChromiumCommandEnabled
  // (WrenCommands.h). Reported once the app has read one of `browser`'s
  // commands.
  WREN_CHANGE_CHROMIUM_COMMANDS = 36,
  // `profile`'s search engines changed, or whether they suggest, by the app,
  // chrome://settings, sync, policy, an extension or a site the user searched.
  // Or they loaded. See Wren_CopySearchEngines (WrenSearchEngines.h). An
  // off-the-record Profile's are its original's, and each of the two the app
  // has read hears the change. Reported once the app has read them.
  WREN_CHANGE_SEARCH_ENGINES = 37,
} WrenChangeKind;

// Bits of WrenChange.tab_fields.
typedef enum WrenTabFields {
  WREN_TAB_FIELD_TITLE = 1u << 0,
  WREN_TAB_FIELD_URL = 1u << 1,
  // Loading started or stopped.
  WREN_TAB_FIELD_LOADING = 1u << 2,
  // The tab's back and forward list changed (Wren_CopyNavigationHistory), or
  // its place in it, and with it whether the tab can go back or forward.
  WREN_TAB_FIELD_NAVIGATION_HISTORY = 1u << 3,
  // The favicon may have changed: Chromium found the page's icon, or a
  // navigation committed, and the new page may have none. Read it again with
  // Wren_CopyTabFaviconPNG.
  WREN_TAB_FIELD_FAVICON = 1u << 4,

  WREN_TAB_FIELD_PINNED = 1u << 5,
  WREN_TAB_FIELD_GROUP = 1u << 6,
  // The page was discarded to save memory, or loaded again after. See
  // WrenTabState.discarded.
  WREN_TAB_FIELD_DISCARDED = 1u << 7,
  // 1u << 8 is unused. It reported a tab's view changing; a tab's view now
  // stays the same for the whole life of the tab.
  //
  // The page's renderer crashed or was killed, or the tab loaded again after
  // it. See WrenTabState.crash.
  WREN_TAB_FIELD_CRASHED = 1u << 9,
  // DevTools for the tab opened, closed, docked to another side or undocked,
  // through Wren_OpenDevTools or DevTools' own dock menu. See
  // WrenTabState.devtools.
  WREN_TAB_FIELD_DEVTOOLS = 1u << 10,
  // The tab joined or left a split. See WrenTabState.split.
  WREN_TAB_FIELD_SPLIT = 1u << 11,
  // What Chrome's status bubble would show for the tab changed, such as the
  // link under the pointer or the loading line. See WrenTabState.status and
  // WREN_TAB_TEXT_STATUS.
  WREN_TAB_FIELD_STATUS = 1u << 12,
  // The tab's page went into a <wren-view> element of a web view's page, or
  // left it. See WrenTabState.in_element.
  WREN_TAB_FIELD_IN_ELEMENT = 1u << 13,
  // WrenTabState.alerts changed: any of its bits, not only the one Chrome
  // shows.
  WREN_TAB_FIELD_ALERTS = 1u << 14,
  // The tab was muted or unmuted. See WrenTabState.muted.
  WREN_TAB_FIELD_MUTED = 1u << 15,
  // The tab was kept out of the session or put back. See
  // WrenTabState.session_excluded.
  WREN_TAB_FIELD_SESSION_EXCLUDED = 1u << 16,
  // The app set the tab to ignore input or take it again. See
  // WrenTabState.ignores_input.
  WREN_TAB_FIELD_IGNORES_INPUT = 1u << 17,
  // The app set the tab to watch its navigations or stop. See
  // WrenTabState.watches_navigations.
  WREN_TAB_FIELD_WATCHES_NAVIGATIONS = 1u << 18,
  // WrenTabState.media changed. See "A tab's media" in WrenTabs.h.
  WREN_TAB_FIELD_MEDIA = 1u << 19,
  // The media's title, artist, album, source or artwork changed.
  WREN_TAB_FIELD_MEDIA_METADATA = 1u << 20,
  // Chrome's spinner for the tab started or stopped. See
  // WrenTabState.shows_loading.
  WREN_TAB_FIELD_SHOWS_LOADING = 1u << 21,
  // WrenTabState.load_progress changed.
  WREN_TAB_FIELD_LOAD_PROGRESS = 1u << 22,
  // An infobar came, went, changed, or was queued or shown. Read them again
  // with Wren_CopyTabInfoBars (WrenInfoBars.h).
  WREN_TAB_FIELD_INFOBARS = 1u << 23,
  // WrenTabState.sign_in_with_apple or sign_in_with_apple_result changed.
  WREN_TAB_FIELD_SIGN_IN_WITH_APPLE = 1u << 24,
} WrenTabFields;

// One change. Wren coalesces changes. Each on_changed call has at most one
// record per Profile, Browser, tab, group, split, popover request, web view,
// download and context menu, in the order of each one's first change. A tab's
// fields are combined into one record. Handles are borrowed.
//
// Wren keeps no copy of Chromium's state for the app. When a change arrives,
// read again what it names.
struct WrenChange {
  WrenChangeKind kind;
  // PROFILE_CLOSED, PROFILE_OPENED, DOWNLOADS, BOOKMARKS, EXTENSIONS,
  // DOWNLOAD, AUTOFILL, COOKIE_SETTINGS, SEARCH_ENGINES
  WrenProfile* profile;
  // Every kind but PROFILES, PROFILE_CLOSED, PROFILE_OPENED, WEB_VIEW,
  // DOWNLOADS, BOOKMARKS, QUIT_WARNING, EXTENSIONS, DOWNLOAD,
  // DEFAULT_BROWSER, AUTOFILL, COOKIE_SETTINGS, SEARCH_ENGINES and
  // CONTEXT_MENU.
  WrenBrowser* browser;
  WrenTabID tab;                   // TAB
  uint32_t tab_fields;             // TAB
  WrenTabGroupID group;            // GROUP
  WrenSplitID split;               // SPLIT
  WrenPopoverID popover;           // POPOVER
  WrenWebView* web_view;           // WEB_VIEW
  WrenDownloadID download;         // DOWNLOAD
  WrenContextMenuID context_menu;  // CONTEXT_MENU
};

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_CHANGES_H_
