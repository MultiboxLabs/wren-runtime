// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: the app's own CSS and JavaScript in pages (C API). Wren.h includes this
// header. Wren.h also explains threads and handles.
//
// The app gives a Profile a list of styles and a list of scripts, each with the
// pages it is for. Every matching page gets them as it loads, in the list's
// order. A list lasts until the app replaces it or the Profile closes. Wren
// does not store it, so the app sets it at each launch, before it opens the
// Profile's first Browser if restored pages should have it.
//
// - A style is there before the page first draws. A change to the list shows
//   at once in the pages that are open, without a reload.
// - A script runs once in each document. A change to the list applies from the
//   next load: what a script has done stays done until then.
//
// Which pages:
//
// - Those of the Profile's tabs and popups, and of its web views made with
//   WrenWebViewOptions.page_scripts. Chromium's error pages, view-source and
//   the few pages it keeps every extension out of have none.
// - A pattern is one of Chrome's match patterns, such as
//   "https://*.example.com/*". "<all_urls>" and patterns whose scheme is "*"
//   mean http and https, and never the Chrome Web Store. Other pages must be
//   named: "chrome://settings/*", "file:///*", "chrome-extension://<id>/*",
//   "https://chromewebstore.google.com/*" or one of the app's own schemes.
// - A document is matched by the URL it loaded from. A page that changes its
//   address without loading (history.pushState) keeps what it has.
//
// The page's Content Security Policy does not stop a style or a script. It
// still holds for what the page's own world does next: a script with
// WREN_PAGE_SCRIPT_PAGE may be refused eval() or a <script> it adds. It also
// holds for the images and fonts a style loads.
//
// A script can do whatever the page can: read it, change it, and send requests
// with the user's cookies for that site. On a chrome:// page, one with
// WREN_PAGE_SCRIPT_PAGE also has that page's access to the browser.

#ifndef WREN_PUBLIC_WREN_PAGE_SCRIPTS_H_
#define WREN_PUBLIC_WREN_PAGE_SCRIPTS_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// The pages a style or script is for. Strings are read during the call.
typedef struct WrenPageMatch {
  // At least one pattern. A page needs to match one of them.
  const char* const* matches;
  size_t match_count;
  // A page that matches one of these is left out. May be NULL with a count
  // of 0. Here "<all_urls>" and "*" cover every page.
  const char* const* excludes;
  size_t exclude_count;
  // If true, frames inside a page get it too, each matched by its own URL. If
  // false, only the top frame does.
  bool all_frames;
  // If true, the pages of the Profile's off-the-record Profile get it too.
  bool off_the_record;
} WrenPageMatch;

// How a style ranks against the page's own.
typedef enum WrenPageStyleOrigin {
  // As a style sheet ahead of all the page's own: between rules of equal
  // specificity, the page's wins.
  WREN_PAGE_STYLE_AUTHOR = 0,
  // As the user's own style sheet. A declaration with !important beats every
  // one of the page's. One without loses to any of the page's.
  WREN_PAGE_STYLE_USER = 1,
} WrenPageStyleOrigin;

// CSS for some pages.
typedef struct WrenPageStyle {
  WrenPageMatch pages;
  // UTF-8. @import does nothing.
  const char* css;
  WrenPageStyleOrigin origin;
} WrenPageStyle;

// When a script runs.
typedef enum WrenPageScriptTime {
  // Before any script of the page's, with only the <html> element there.
  WREN_PAGE_SCRIPT_DOCUMENT_START = 0,
  // Once the document is parsed. Its images and frames may still be loading.
  WREN_PAGE_SCRIPT_DOCUMENT_END = 1,
  // Once the page has loaded, or 200 ms after it is parsed if that is sooner.
  WREN_PAGE_SCRIPT_DOCUMENT_IDLE = 2,
} WrenPageScriptTime;

// Where a script runs.
typedef enum WrenPageScriptWorld {
  // With the page's document, and JavaScript globals of its own. Neither the
  // page nor an extension sees them, nor it theirs.
  WREN_PAGE_SCRIPT_ISOLATED = 0,
  // Among the page's own scripts, which can see and change what it does.
  WREN_PAGE_SCRIPT_PAGE = 1,
} WrenPageScriptWorld;

// JavaScript for some pages.
typedef struct WrenPageScript {
  WrenPageMatch pages;
  // UTF-8. A classic script, not a module.
  const char* source;
  WrenPageScriptTime run_at;
  WrenPageScriptWorld world;
  // For WREN_PAGE_SCRIPT_ISOLATED, which isolated world. Scripts with the same
  // name share one, and NULL or "" is one they share by default. DevTools
  // lists it by this name. A list has at most 16, the default included.
  const char* world_name;
  // What DevTools and errors call the script, such as "dark-mode.js". Up to
  // 256 bytes, with no spaces or quotes. May be NULL.
  const char* name;
} WrenPageScript;

// Replaces the Profile's styles with `styles`. Wren copies them. A count of 0
// removes them all. Open pages follow before they next draw.
//
// Returns one of these errors, and then keeps the list it had:
//
// - WREN_ERROR_INVALID_ARGUMENT for an off-the-record Profile, which has its
//   original's list, no pattern or an invalid one, NULL or invalid UTF-8 text,
//   or an unknown enum value.
// - WREN_ERROR_CLOSED once the Profile has closed.
// - WREN_ERROR_NOT_ALLOWED inside a callback that must answer at once
//   (WrenAppDelegate.h).
WREN_API WrenResult Wren_SetPageStyles(WrenProfile* profile,
                                       const WrenPageStyle* styles,
                                       size_t count);

// Replaces the Profile's scripts with `scripts`, for pages that load from now
// on. Wren copies them. A count of 0 removes them all.
//
// Returns the errors Wren_SetPageStyles returns, and
// WREN_ERROR_INVALID_ARGUMENT also for an invalid name or too many worlds.
WREN_API WrenResult Wren_SetPageScripts(WrenProfile* profile,
                                        const WrenPageScript* scripts,
                                        size_t count);

// --- Running a script once --------------------------------------------------
//
// Runs JavaScript in the page a tab or a web view shows now, and gives the app
// its value or its error. It needs no list and no pattern. The app can read a
// page this way, such as its text, or act in it, such as playing its video.
//
// - It runs in the page's top frame, at once, whether or not the page has
//   finished loading. A tab whose page is not loaded is not loaded for it.
// - It is a classic script, as in the lists above, so a top-level "await" is a
//   syntax error. Its value is that of its last statement.
// - If the value is a promise, the answer comes once it settles.
// - A page that never lets go, such as one in an endless loop, never answers
//   until it closes or loads another page. So does a promise that never
//   settles.

typedef struct WrenScriptOptions {
  // WREN_PAGE_SCRIPT_ISOLATED by default.
  WrenPageScriptWorld world;
  // As WrenPageScript.world_name: a script of the lists with the same name
  // shares the world. A document has at most 16 names, the default included.
  const char* world_name;
  // As WrenPageScript.name. May be NULL.
  const char* name;
  // Runs it as if the user had just clicked in the page, so it may do what a
  // page may only do then, such as play sound, open a popup or enter full
  // screen. The page's own scripts may too, for the next few seconds, so set
  // it only when the user did act, such as with a button of the app's.
  bool user_gesture;
} WrenScriptOptions;

// What a script threw.
typedef struct WrenScriptError {
  // The error as text, such as "TypeError: x is not a function".
  const char* message;
  // The line of the script it was thrown at, from 1. 0 if that is not known,
  // as for a rejected promise or an error in the page's own code.
  int line;
} WrenScriptError;

// Receives how a script ended, once, from the event loop. The strings are valid
// during the call.
//
// - WREN_OK: `json` is the script's value as JSON.stringify gives it, or NULL
//   for undefined. A page's element, for one, is just "{}", so give its text
//   or attributes instead.
// - WREN_ERROR_SCRIPT: it did not compile, it threw, its promise was rejected,
//   or its value has no JSON, as a function or a cycle has none. `error` says
//   what. It is NULL for every other result.
// - WREN_ERROR_PAGE_UNAVAILABLE: the page is not loaded, or is Chromium's error
//   page or view-source. Or it crashed or gave way to another page before the
//   script ended, which may have run in part.
// - WREN_ERROR_TAB_UNAVAILABLE if no open tab has the ID, or it closed first.
// - WREN_ERROR_CLOSED if the web view's page has ended, or did first.
// - WREN_ERROR_NOT_ALLOWED for the few pages Chromium keeps every extension
//   out of.
// - WREN_ERROR_INVALID_ARGUMENT for NULL or invalid UTF-8 text, an invalid
//   name, an unknown enum value or too many worlds.
typedef void (*WrenScriptCallback)(void* context,
                                   WrenResult result,
                                   const char* json,
                                   const WrenScriptError* error);

// Runs `source`, UTF-8, in the tab's page. `options` may be NULL. `callback` is
// required, and is not called once the app quits. The call may be made
// anywhere, inside any callback.
WREN_API void Wren_RunScript(WrenTabID tab,
                             const char* source,
                             const WrenScriptOptions* options,
                             WrenScriptCallback callback,
                             void* context);

// As Wren_RunScript, in a web view's page, with or without
// WrenWebViewOptions.page_scripts.
WREN_API void Wren_RunWebViewScript(WrenWebView* view,
                                    const char* source,
                                    const WrenScriptOptions* options,
                                    WrenScriptCallback callback,
                                    void* context);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_PAGE_SCRIPTS_H_
