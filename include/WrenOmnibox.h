// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: Chromium's omnibox as data (C API). Wren.h includes this header.
// Wren.h also explains threads, handles and strings.
//
// The omnibox is Chrome's address field and the list of suggestions under it.
// A Wren app draws its own field and its own list, and Chromium draws none of
// it. Wren gives the app what Chrome's would show:
//
// - The location. That is the address to show while the user is not editing
//   the field. It comes from Chromium's location bar model, trimmed as Chrome
//   trims it.
// - Suggestions. These are Chromium's autocomplete results for the text the
//   app queries, as Chrome's list shows them. They come from history,
//   bookmarks, open tabs, search engines and extensions' keywords. Wren leaves
//   out suggestions that open Chrome's own UI instead of a page, such as "Ask
//   Google about this page", Lens and AI Mode, because a Wren browser does not
//   have that UI.
// - Opening and deleting a suggestion as Chrome does. Chromium's history,
//   shortcuts and search engines learn from it as they do in Chrome.
//
// The app handles typing itself, as Chrome's field does:
//
// - It queries after each edit.
// - It shows the default suggestion's inline completion after the caret,
//   selected.
// - The arrow keys move through the list, and put each suggestion's text in
//   the field.
// - Escape brings back what the user typed.
// - Tab on a suggestion with a keyword enters keyword mode, such as "Search
//   YouTube".
//
// A normal or popup Browser has an omnibox. An app Browser has none, and calls
// on it return WREN_ERROR_NOT_ALLOWED.
//
// Offsets in the text, such as the caret and the ranges of a style, count
// UTF-16 code units, as NSString does. Strings are UTF-8.

#ifndef WREN_PUBLIC_WREN_OMNIBOX_H_
#define WREN_PUBLIC_WREN_OMNIBOX_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// --- Location ---------------------------------------------------------------

typedef struct WrenLocation {
  // True if Chrome shows the address. It does not on the New Tab page, where
  // the field is empty and shows the placeholder.
  bool show_url;
  // The active tab's address as Chrome shows it while the user is not editing
  // the field, such as "example.com/page", without "https://" or "www.".
  const char* display;
  // The address to put in the field when editing starts, as Chrome does. That
  // is the whole URL, such as "https://www.example.com/page". It leaves out
  // only "http://", a user name and password, and the trailing slash of a
  // bare host.
  const char* edit;
  // What Chrome shows in an empty field, such as "Search Google or type a
  // URL", naming the default search engine. "" with no default search engine.
  const char* placeholder;
  // The full URL the address is about. That is the page's URL, or the one a
  // tab is loading because the user asked for it. "about:blank" while
  // show_url is false.
  const char* url;
  // The default search engine's keyword, such as "google.com", and its name
  // for the chip, such as "Google", as a suggestion's keyword texts give them.
  // Query with the keyword to enter its keyword mode, as Search the Web does
  // (Wren_GetLocationFocus). Each is "" with no default search engine.
  const char* search_keyword;
  const char* search_keyword_name;
} WrenLocation;

// Reads the location state and texts of the Browser's active tab into an
// owned copy, freed with Wren_Free. Returns WREN_ERROR_NAVIGATION_UNAVAILABLE
// while the Browser has no tab. Once the app has read it,
// WREN_CHANGE_LOCATION reports each change.
WREN_API WrenResult Wren_CopyLocation(WrenBrowser* browser,
                                      WrenLocation** location);

// Why on_focus_location_bar runs (WrenAppDelegate.h).
typedef enum WrenLocationFocus {
  // Focus the field, as for ⌘L or the New Tab page.
  WREN_LOCATION_FOCUS_ADDRESS = 0,
  // Focus the field in the default search engine's keyword mode, as Chrome's
  // Search the Web does. Query with WrenLocation.search_keyword.
  WREN_LOCATION_FOCUS_SEARCH = 1,
} WrenLocationFocus;

// Why on_focus_location_bar runs for `browser`. Outside that callback,
// WREN_LOCATION_FOCUS_ADDRESS.
WREN_API WrenLocationFocus Wren_GetLocationFocus(WrenBrowser* browser);

// --- Suggestions ------------------------------------------------------------

// One set of suggestions. Its value changes whenever the list changes. Calls
// that act on a suggestion take it back, and return WREN_ERROR_STALE_RESULT
// for an older set. So a click that lands as the list changes never opens the
// suggestion that took the clicked one's place.
typedef uint64_t WrenOmniboxResult;

typedef enum WrenOmniboxFlags {
  // Do not complete inline, as Chrome's field does not after a deletion or a
  // paste.
  WREN_OMNIBOX_NO_INLINE = 1u << 0,
  // Control is held, as for Ctrl-Enter in Chrome. A typed name becomes
  // "www.<name>.com".
  WREN_OMNIBOX_ADD_COM = 1u << 1,
  // The user has just focused the field, not edited it. Chrome then lists
  // suggestions for an empty field or for the page's address, such as recent
  // and most visited pages, when Chromium has them.
  WREN_OMNIBOX_ON_FOCUS = 1u << 2,
} WrenOmniboxFlags;

typedef struct WrenOmniboxQuery {
  // What the field holds, in UTF-8. In keyword mode, the text after the chip.
  const char* text;
  // The caret, in UTF-16 code units. SIZE_MAX for the end.
  size_t cursor;
  // The keyword whose chip the field shows, or NULL. It is the
  // WrenSuggestion.keyword of the suggestion the user pressed Tab on.
  const char* keyword;
  // WrenOmniboxFlags bits.
  uint32_t flags;
} WrenOmniboxQuery;

// --- Pedals -----------------------------------------------------------------
//
// A pedal is a suggestion that does something instead of opening a page, such
// as "Clear browsing data". Chromium suggests one below a suggestion whose
// text is a way to ask for it. As in Chrome, the list then loses its last
// suggestion, unless that is the pedal itself.
//
// No pedal is suggested until the app calls Wren_SetPedals. Many of Chromium's
// open its own pages, such as chrome://settings, which an app may not want.

// Chromium's pedals. Chrome's others need UI or an account that a Wren
// browser does not have. Chromium offers some only where they apply, such as
// CloseIncognitoWindows off the record.
#define WREN_PEDAL_CLEAR_BROWSING_DATA "ClearBrowsingData"
#define WREN_PEDAL_CLOSE_INCOGNITO_WINDOWS "CloseIncognitoWindows"
#define WREN_PEDAL_CUSTOMIZE_FONTS "CustomizeFonts"
#define WREN_PEDAL_CUSTOMIZE_SEARCH_ENGINES "CustomizeSearchEngines"
#define WREN_PEDAL_MANAGE_ACCESSIBILITY "ManageAccessibility"
#define WREN_PEDAL_MANAGE_ADDRESSES "ManageAddresses"
#define WREN_PEDAL_MANAGE_COOKIES "ManageCookies"
#define WREN_PEDAL_MANAGE_DOWNLOADS "ManageDownloads"
#define WREN_PEDAL_MANAGE_PASSWORDS "ManagePasswords"
#define WREN_PEDAL_MANAGE_PAYMENTS "ManagePayments"
#define WREN_PEDAL_MANAGE_SECURITY "ManageSecurity"
#define WREN_PEDAL_MANAGE_SETTINGS "ManageSettings"
#define WREN_PEDAL_MANAGE_SITE_SETTINGS "ManageSiteSettings"
#define WREN_PEDAL_MANAGE_SYNC "ManageSync"
#define WREN_PEDAL_MANAGE_THEMES "ManageThemes"
#define WREN_PEDAL_NEW_INCOGNITO_WINDOW "NewIncognitoWindow"
#define WREN_PEDAL_PLAY_DINO_GAME "PlayDinoGame"
#define WREN_PEDAL_RUN_SAFETY_CHECK "RunSafetyCheck"
#define WREN_PEDAL_SEE_TIPS "SeeTips"
#define WREN_PEDAL_SET_DEFAULT_BROWSER "SetDefaultBrowser"
#define WREN_PEDAL_TRANSLATE "Translate"
#define WREN_PEDAL_UPDATE "Update"
#define WREN_PEDAL_VIEW_HISTORY "ViewHistory"

// A pedal of the app's own. Strings are UTF-8.
typedef struct WrenPedal {
  // The app's name for it, which WrenSuggestion.pedal gives back. Not "".
  const char* id;
  // The suggestion's text, in the user's language.
  const char* label;
  // What the user may type for it, in the user's language, such as "new
  // space" and "create a space". A suggestion's whole text must be one of
  // them. Case does not matter, nor do the small words Chromium ignores in the
  // language it runs in, such as "the" and "my" in English. At least one.
  const char* const* phrases;
  size_t phrase_count;
} WrenPedal;

// Sets the pedals that every Browser's omnibox suggests, from its next query.
// It replaces the ones set before. Wren copies the strings. Two counts of 0
// suggest none.
//
// - Wren_OpenSuggestion runs one of Chromium's (WREN_SUGGESTION_PEDAL). Or the
//   app does something of its own for that name, and calls Wren_StopOmnibox.
// - The app runs its own (WREN_SUGGESTION_APP_PEDAL), and calls
//   Wren_StopOmnibox.
//
// If the same text asks for more than one pedal, one of them is suggested, and
// which is not defined.
//
// Returns WREN_ERROR_INVALID_ARGUMENT, and changes nothing, for a name that is
// not one of Chromium's above, an ID used twice, or a pedal without an ID, a
// label or a phrase.
WREN_API WrenResult Wren_SetPedals(const char* const* chromium,
                                   size_t chromium_count,
                                   const WrenPedal* app,
                                   size_t app_count);

// --- Queries ----------------------------------------------------------------

// Starts Chromium's autocomplete for `query`. It replaces any query running in
// the Browser.
//
// As in Chrome, Chromium may fetch the page of a search ahead of time, so that
// it opens at once, when the search engine says it is likely.
//
// The first suggestions come at once. More come as slower sources answer,
// such as a search engine. WREN_CHANGE_OMNIBOX reports each change.
WREN_API WrenResult Wren_QueryOmnibox(WrenBrowser* browser,
                                      const WrenOmniboxQuery* query);
// Stops the query and clears the suggestions, as Chrome does when its list
// closes, for example on Escape or when the field loses focus.
// WREN_CHANGE_OMNIBOX follows.
WREN_API WrenResult Wren_StopOmnibox(WrenBrowser* browser);

typedef enum WrenSuggestionKind {
  // A search, either what was typed or one the search engine suggests.
  WREN_SUGGESTION_SEARCH = 0,
  // A search made before.
  WREN_SUGGESTION_SEARCH_HISTORY = 1,
  // An address, either what was typed or one a search engine suggests.
  WREN_SUGGESTION_URL = 2,
  // A page visited before.
  WREN_SUGGESTION_HISTORY = 3,
  // A bookmark.
  WREN_SUGGESTION_BOOKMARK = 4,
  // A tab already open. Opening it switches to it.
  WREN_SUGGESTION_OPEN_TAB = 5,
  // The answer to a calculation.
  WREN_SUGGESTION_CALCULATOR = 6,
  // What the clipboard holds.
  WREN_SUGGESTION_CLIPBOARD = 7,
  // Anything else Chromium offers, such as an extension's keyword.
  WREN_SUGGESTION_OTHER = 8,
  // One of Chromium's pedals that the app allowed. See Wren_SetPedals.
  WREN_SUGGESTION_PEDAL = 9,
  // One of the app's own pedals. The app runs it.
  WREN_SUGGESTION_APP_PEDAL = 10,
} WrenSuggestionKind;

// Bits of WrenTextStyle.styles, for drawing a suggestion's text as Chrome does.
typedef enum WrenTextStyles {
  // An address.
  WREN_TEXT_URL = 1u << 0,
  // Text that matches what was typed. Chrome draws it bold.
  WREN_TEXT_MATCH = 1u << 1,
  // Helper text, drawn dimmed.
  WREN_TEXT_DIM = 1u << 2,
} WrenTextStyles;

// A style that runs from `start`, in UTF-16 code units, to the next style's
// start, or to the end of the text.
typedef struct WrenTextStyle {
  size_t start;
  uint32_t styles;
} WrenTextStyle;

typedef struct WrenSuggestion {
  WrenSuggestionKind kind;
  // True for the suggestion Enter opens. It is the first suggestion, when
  // Chromium allows it to be the default. Its inline completion goes after
  // the caret.
  bool is_default;
  // True if its page is bookmarked. Chrome draws a star.
  bool bookmarked;
  // True if Wren_DeleteSuggestion can remove it, from history or from a
  // search engine's record of past searches. Chrome shows an X.
  bool deletable;
  // True if its page is open in a tab. WREN_OPEN_SWITCH_TO_TAB then switches
  // to that tab, as Chrome's "Switch to this tab" button does.
  bool has_tab;
  // True if Chrome shows the description before the contents, as for an
  // answer to a search.
  bool swap_contents_and_description;
  // The main line, such as "youtube.com" or "weather paris".
  const char* contents;
  // The second part, such as "YouTube" or "Google Search".
  const char* description;
  // What the field shows while the user selects the suggestion with the arrow
  // keys.
  const char* fill;
  // For the default suggestion, the text to add after the caret, selected, as
  // Chrome completes inline. "" if there is none.
  const char* inline_completion;
  // The keyword that Tab enters keyword mode with, such as "youtube.com", and
  // the name for its chip, such as "YouTube". Chrome's chip then says "Search
  // YouTube". Each is "" if there is none.
  const char* keyword;
  const char* keyword_name;
  // The header of the group the suggestion starts or belongs to, such as
  // "Recent searches", if Chrome shows one. "" if there is none.
  const char* group;
  // The URL the suggestion goes to. "" for a pedal.
  const char* url;
  // Which pedal it is, a WREN_PEDAL_ name or the ID the app gave its own, by
  // `kind`. "" for any other suggestion.
  const char* pedal;
  // The styles of `contents`, in order.
  const WrenTextStyle* contents_styles;
  size_t contents_style_count;
  // The styles of `description`, in order.
  const WrenTextStyle* description_styles;
  size_t description_style_count;
} WrenSuggestion;

typedef struct WrenOmnibox {
  WrenOmniboxResult result;
  // True once Chromium expects no more suggestions for this query.
  bool done;
  const WrenSuggestion* suggestions;
  size_t suggestion_count;
} WrenOmnibox;

// Reads the Browser's current suggestions into an owned copy, freed with
// Wren_Free. There are none before a query, and none after Wren_StopOmnibox.
WREN_API WrenResult Wren_CopyOmnibox(WrenBrowser* browser,
                                     WrenOmnibox** omnibox);

// Copies a suggestion's picture or icon as a PNG. Returns the length needed,
// or 0 while there is none.
//
// - A search engine may send a picture with a suggestion, such as of a person
//   or a place. It is as large as the engine sent it. Chromium takes only
//   https pictures, and from an engine other than Google only its own site's.
// - A suggestion of a page, that is of kind URL, HISTORY, BOOKMARK or OPEN_TAB,
//   has the page's favicon. It is at the largest scale Chromium keeps, 2x on a
//   Mac, to draw at 16 points.
//
// Wren loads it when the suggestion arrives. WREN_CHANGE_OMNIBOX then reports
// it, with the same WrenOmniboxResult. For the others, the app draws its own
// icon by kind.
WREN_API size_t Wren_CopySuggestionIconPNG(WrenBrowser* browser,
                                           size_t index,
                                           uint8_t* buffer,
                                           size_t size);

// Opens a suggestion as Chrome does when the user chooses it. The app then
// clears its field and calls Wren_StopOmnibox, as Chrome resets its field.
//
// `tab_index` is where WREN_OPEN_NEW_TAB and WREN_OPEN_BACKGROUND_TAB put the
// tab in the Browser. It is clamped to the Browser's tabs, and kept after the
// pinned tabs. WREN_INDEX_END leaves the place to Chromium, which puts the tab
// where Chrome would. The other dispositions ignore it, and so does a popup,
// whose new tabs open in another Browser.
//
// If `tab` is not NULL, it receives the new tab's ID, or WREN_NO_TAB if no new
// tab opened. An extension's keyword opens none here, because the extension
// decides later what to open.
//
// Returns WREN_ERROR_INVALID_ARGUMENT for an index out of range, and for
// WREN_OPEN_SWITCH_TO_TAB on a suggestion without has_tab. Returns
// WREN_ERROR_NOT_ALLOWED for one of the app's own pedals.
WREN_API WrenResult Wren_OpenSuggestion(WrenBrowser* browser,
                                        WrenOmniboxResult result,
                                        size_t index,
                                        WrenOpenDisposition disposition,
                                        size_t tab_index,
                                        WrenTabID* tab);
// Removes a deletable suggestion from where Chromium keeps it, as Chrome's X
// does. The suggestions then change. Returns WREN_ERROR_NOT_ALLOWED if the
// suggestion is not deletable.
WREN_API WrenResult Wren_DeleteSuggestion(WrenBrowser* browser,
                                          WrenOmniboxResult result,
                                          size_t index);

// --- Paste and go -----------------------------------------------------------

// Where pasted or dropped text goes.
typedef struct WrenTextDestination {
  // True for a search with the default search engine, false for an address.
  // Chrome's menu says "Paste and search for" or "Paste and go to" by it.
  bool is_search;
  // The address, or the search's results page.
  const char* url;
} WrenTextDestination;

// Reads where Wren_OpenText would go with `text` into an owned copy, freed
// with Wren_Free. It opens nothing, and leaves the Browser's query and
// suggestions alone.
//
// `text` is cleaned up as Chrome cleans a paste. Spaces around it and line
// breaks in it go, and so does a leading "javascript:". Returns
// WREN_ERROR_INVALID_ARGUMENT for text that goes nowhere, such as "".
WREN_API WrenResult Wren_CopyTextDestination(WrenBrowser* browser,
                                             const char* text,
                                             WrenTextDestination** destination);

// Opens `text` as Chrome's Paste and Go does, as an address or a search. The
// Browser's query and suggestions stay as they are. The app resets its field
// if the page replaces the one the field was about.
//
// `tab_index` and `tab` are as for Wren_OpenSuggestion. Returns
// WREN_ERROR_INVALID_ARGUMENT for text that goes nowhere and for
// WREN_OPEN_SWITCH_TO_TAB.
WREN_API WrenResult Wren_OpenText(WrenBrowser* browser,
                                  const char* text,
                                  WrenOpenDisposition disposition,
                                  size_t tab_index,
                                  WrenTabID* tab);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_OMNIBOX_H_
