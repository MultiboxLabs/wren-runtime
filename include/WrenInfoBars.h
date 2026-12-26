// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: Chromium's infobars as tab state (C API). Wren.h includes this
// header. Wren.h also explains threads, handles and strings.
//
// Chromium puts infobars above a tab's page, such as "[extension] started
// debugging this browser", whose Cancel ends the debugging, or page info's
// offer to reload after a setting changed. Chrome draws them. Wren Runtime
// draws nothing, and passes on every infobar Chromium raises, as it raises
// it: the app reads a tab's infobars, draws them as it likes, and acts on
// them.
//
// Each infobar has what Chrome's bar shows, in Chrome's order and wording.
// Chrome draws a bar as
//
//   [icon] [message] [link, if before_buttons] [buttons] ... [link] [x]
//
// with its first button prominent and the rest tonal, unless a button says
// otherwise, and the message truncated as it says. The wording is Chrome's,
// in Chromium's language, and may change in any release.
//
// A tab's infobars change with WREN_TAB_FIELD_INFOBARS. Most go when their
// page navigates, when a button or the link is used, or when they are
// closed. Some stay, such as an extension's debugging, which shows in every
// tab of every Browser until the debugging ends.

#ifndef WREN_PUBLIC_WREN_INFOBARS_H_
#define WREN_PUBLIC_WREN_INFOBARS_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// One infobar in one tab, for the life of the process, and never reused.
// WREN_NO_INFOBAR means none.
typedef uint64_t WrenInfoBarID;
#define WREN_NO_INFOBAR 0

// Kinds (WrenInfoBarState.kind), named after Chromium's identifiers. A name
// never changes once it has shipped. Chromium may add kinds in any release;
// they reach the app with their own names. These are the kinds Chrome raises on
// the desktop.
#define WREN_INFOBAR_KIND_ALTERNATE_NAV "AlternateNav"
#define WREN_INFOBAR_KIND_AUTOMATION "Automation"
#define WREN_INFOBAR_KIND_BAD_FLAGS "BadFlags"
#define WREN_INFOBAR_KIND_CHROME_FOR_TESTING "ChromeForTesting"
#define WREN_INFOBAR_KIND_COLLECTED_COOKIES "CollectedCookies"
#define WREN_INFOBAR_KIND_DEFAULT_BROWSER "DefaultBrowser"
#define WREN_INFOBAR_KIND_DEV_TOOLS "DevTools"
#define WREN_INFOBAR_KIND_DEV_TOOLS_REMOTE_DEBUGGING "DevToolsRemoteDebugging"
#define WREN_INFOBAR_KIND_DEV_TOOLS_SHARED_PROCESS "DevToolsSharedProcess"
#define WREN_INFOBAR_KIND_ENABLE_LINK_CAPTURING "EnableLinkCapturing"
#define WREN_INFOBAR_KIND_EXTENSION_DEV_TOOLS "ExtensionDevTools"
#define WREN_INFOBAR_KIND_EXTENSIONS_WEB_AUTH_FLOW "ExtensionsWebAuthFlow"
#define WREN_INFOBAR_KIND_FILE_ACCESS_DISABLED "FileAccessDisabled"
#define WREN_INFOBAR_KIND_GOOGLE_API_KEYS "GoogleApiKeys"
#define WREN_INFOBAR_KIND_INCOGNITO_CONNECTABILITY "IncognitoConnectability"
#define WREN_INFOBAR_KIND_INSTALLATION_ERROR "InstallationError"
#define WREN_INFOBAR_KIND_INSTALLER_DOWNLOADER "InstallerDownloader"
#define WREN_INFOBAR_KIND_JS_OPTIMIZATIONS "JsOptimizations"
#define WREN_INFOBAR_KIND_KEYSTONE_PROMOTION "KeystonePromotion"
#define WREN_INFOBAR_KIND_KNOWN_INTERCEPTION_DISCLOSURE \
  "KnownInterceptionDisclosure"
#define WREN_INFOBAR_KIND_LOCAL_TEST_POLICIES_APPLIED "LocalTestPoliciesApplied"
#define WREN_INFOBAR_KIND_OBSOLETE_SYSTEM "ObsoleteSystem"
#define WREN_INFOBAR_KIND_OS_CRYPT_ASYNC_AVAILABILITY "OSCryptAsyncAvailability"
#define WREN_INFOBAR_KIND_PAGE_INFO "PageInfo"
#define WREN_INFOBAR_KIND_PDF "Pdf"
#define WREN_INFOBAR_KIND_PIN "Pin"
#define WREN_INFOBAR_KIND_SESSION_RESTORE "SessionRestore"
#define WREN_INFOBAR_KIND_STARTUP_LAUNCH "StartupLaunch"
#define WREN_INFOBAR_KIND_TAB_SHARING "TabSharing"
#define WREN_INFOBAR_KIND_THEME_INSTALLED "ThemeInstalled"
#define WREN_INFOBAR_KIND_WEB_APP_BLOCKED_MIGRATION "WebAppBlockedMigration"

// How Chrome ranks an infobar. Chrome shows at most two critical, one normal
// and one low at a time, and queues the rest (WrenInfoBarState.queued).
typedef enum WrenInfoBarPriority {
  WREN_INFOBAR_PRIORITY_LOW = 0,
  WREN_INFOBAR_PRIORITY_NORMAL = 1,
  // Such as a page's connection being monitored.
  WREN_INFOBAR_PRIORITY_CRITICAL = 2,
} WrenInfoBarPriority;

// How Chrome shortens the message when it doesn't fit.
typedef enum WrenInfoBarTruncation {
  // Not shortened.
  WREN_INFOBAR_TRUNCATE_NONE = 0,
  // Cut off at the end.
  WREN_INFOBAR_TRUNCATE_CLIP = 1,
  // An ellipsis at the start, in the middle or at the end.
  WREN_INFOBAR_TRUNCATE_HEAD = 2,
  WREN_INFOBAR_TRUNCATE_MIDDLE = 3,
  WREN_INFOBAR_TRUNCATE_TAIL = 4,
  // An ellipsis in an email address's name and in its domain.
  WREN_INFOBAR_TRUNCATE_EMAIL = 5,
  // The end fades out.
  WREN_INFOBAR_TRUNCATE_FADE = 6,
} WrenInfoBarTruncation;

// How Chrome draws a link inside the message.
typedef enum WrenInfoBarLinkStyle {
  // As a link.
  WREN_INFOBAR_LINK_TEXT = 0,
  // As a small tonal button with a tab's name, which switches to that tab.
  // Tab sharing names the shared and the sharing tabs so.
  WREN_INFOBAR_LINK_CHIP = 1,
} WrenInfoBarLinkStyle;

// A run of the message: plain text, or a link inside it.
typedef struct WrenInfoBarMessagePart {
  const char* text;
  bool is_link;

  // For a link: Wren_FollowInfoBarMessageLink takes this index. The links are
  // numbered from 0 in the order they come.
  size_t link_index;
  WrenInfoBarLinkStyle link_style;

  // For a chip, the tab it switches to, or WREN_NO_TAB for a tab the app
  // doesn't have.
  WrenTabID tab;

  // What a screen reader says for the link, or NULL for its text.
  const char* accessible_name;
} WrenInfoBarMessagePart;

// The infobar's own link, such as "Learn more".
typedef struct WrenInfoBarLink {
  const char* text;

  // Where it goes, or "" when Chromium decides as it is followed.
  const char* url;

  // What a screen reader says for it, or NULL for its text.
  const char* accessible_name;

  // True to put it right after the message, before the buttons. Chrome puts
  // it at the end of the bar otherwise.
  bool before_buttons;
} WrenInfoBarLink;

// Which of Chromium's buttons a button is.
typedef enum WrenInfoBarButtonRole {
  WREN_INFOBAR_BUTTON_OK = 0,
  WREN_INFOBAR_BUTTON_CANCEL = 1,
  WREN_INFOBAR_BUTTON_EXTRA = 2,

  // Tab sharing's: stop sharing, share this tab instead, and the indicator
  // that the sharing page controls the shared one (scrolling, zooming).
  WREN_INFOBAR_BUTTON_STOP = 3,
  WREN_INFOBAR_BUTTON_SHARE_THIS_TAB_INSTEAD = 4,
  WREN_INFOBAR_BUTTON_CAPTURED_SURFACE_CONTROL = 5,
} WrenInfoBarButtonRole;

// How Chrome draws a button.
typedef enum WrenInfoBarButtonStyle {
  // Text only.
  WREN_INFOBAR_BUTTON_STYLE_TEXT = 0,
  // A plain button.
  WREN_INFOBAR_BUTTON_STYLE_DEFAULT = 1,
  // A softly filled button.
  WREN_INFOBAR_BUTTON_STYLE_TONAL = 2,
  // The main action, filled with the accent colour.
  WREN_INFOBAR_BUTTON_STYLE_PROMINENT = 3,
} WrenInfoBarButtonStyle;

typedef struct WrenInfoBarButton {
  WrenInfoBarButtonRole role;
  const char* label;
  WrenInfoBarButtonStyle style;
  bool enabled;

  // What shows when the pointer rests on it, or "".
  const char* tooltip;

  // True if it has an icon before its label (Wren_CopyInfoBarButtonIconPNG),
  // such as a tab's favicon.
  bool has_icon;

  // True if Chrome tints that icon with the label's colour.
  bool icon_uses_text_color;
} WrenInfoBarButton;

typedef struct WrenInfoBarState {
  WrenInfoBarID id;
  // Its kind, such as WREN_INFOBAR_KIND_PAGE_INFO.
  const char* kind;
  WrenInfoBarPriority priority;

  // Not 0 for an infobar in every tab of every Browser, such as an
  // extension's debugging. Each tab has its own copy, with its own id, and
  // every copy has the same global_id. Using or closing one copy acts on all.
  uint64_t global_id;

  // True while Chrome would hold it back behind higher-priority infobars of
  // the tab. It shows once they go.
  bool queued;

  // True if Chrome shows a close button (Wren_CloseInfoBar).
  bool closeable;

  // True if Chrome hides it while the window is in full screen.
  bool hides_in_full_screen;

  // False for the few Chrome shows without sliding them in.
  bool animates;

  // A bold title before the message, or "". Rare on the desktop.
  const char* title;

  // The message, as runs of text and links. Empty for an infobar with only a
  // link or buttons.
  const WrenInfoBarMessagePart* message;
  size_t message_part_count;
  WrenInfoBarTruncation truncation;

  bool has_link;
  WrenInfoBarLink link;

  // The buttons, in Chrome's order. Wren_PressInfoBarButton takes an index.
  const WrenInfoBarButton* buttons;
  size_t button_count;

  // True if it has an icon (Wren_CopyInfoBarIconPNG).
  bool has_icon;
} WrenInfoBarState;

typedef struct WrenInfoBars {
  WrenTabID tab;
  // In Chrome's order, top to bottom.
  const WrenInfoBarState* infobars;
  size_t count;
} WrenInfoBars;

// Reads the tab's infobars into an owned copy, freed with Wren_Free.
// WREN_TAB_FIELD_INFOBARS reports a change. Returns WREN_ERROR_TAB_UNAVAILABLE
// for a tab the app doesn't have.
WREN_API WrenResult Wren_CopyTabInfoBars(WrenTabID tab,
                                         WrenInfoBars** infobars);

// Copies the infobar's icon as a PNG, `points` square at `scale`, in Chrome's
// infobar colours for a light or a dark bar. `points` is 1 to 1024 and
// `scale` is at most 4. Returns the PNG's size, and copies it only if `size`
// is large enough. Returns 0 when there is no icon, or the infobar has gone.
WREN_API size_t Wren_CopyInfoBarIconPNG(WrenInfoBarID infobar,
                                        bool dark,
                                        int points,
                                        double scale,
                                        uint8_t* buffer,
                                        size_t size);
// As Wren_CopyInfoBarIconPNG, for the icon of the button at `button`.
WREN_API size_t Wren_CopyInfoBarButtonIconPNG(WrenInfoBarID infobar,
                                              size_t button,
                                              bool dark,
                                              int points,
                                              double scale,
                                              uint8_t* buffer,
                                              size_t size);

// Each call below acts as a click on Chrome's bar does, through the same
// Chromium code. Most then close the infobar, and some keep it, as Chrome's
// do. WREN_TAB_FIELD_INFOBARS follows any change.
//
// They return WREN_ERROR_CLOSED once the infobar has gone, and
// WREN_ERROR_NOT_ALLOWED from a callback that answers inside Chromium's call
// (WrenAppDelegate.h).

// Presses the button at `button`. Returns WREN_ERROR_INVALID_ARGUMENT for no
// such button, and WREN_ERROR_NOT_ALLOWED for a disabled one.
WREN_API WrenResult Wren_PressInfoBarButton(WrenInfoBarID infobar,
                                            size_t button);
// Follows the infobar's link (WrenInfoBarState.link), opening its page as
// `disposition` says, as a click (WREN_OPEN_CURRENT_TAB) or a Cmd-click does.
// Returns WREN_ERROR_INVALID_ARGUMENT for an infobar without a link, or for
// WREN_OPEN_SWITCH_TO_TAB and WREN_OPEN_REPLACE_PAGE.
WREN_API WrenResult Wren_FollowInfoBarLink(WrenInfoBarID infobar,
                                           WrenOpenDisposition disposition);
// Follows the link at `link_index` in the message. A chip switches to its tab
// and ignores `disposition`. Returns WREN_ERROR_INVALID_ARGUMENT for no such
// link, or for WREN_OPEN_SWITCH_TO_TAB and WREN_OPEN_REPLACE_PAGE.
WREN_API WrenResult
Wren_FollowInfoBarMessageLink(WrenInfoBarID infobar,
                              size_t link_index,
                              WrenOpenDisposition disposition);
// Closes the infobar, as Chrome's close button does. Returns
// WREN_ERROR_NOT_ALLOWED for one that can't be closed (closeable false).
WREN_API WrenResult Wren_CloseInfoBar(WrenInfoBarID infobar);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_INFOBARS_H_
