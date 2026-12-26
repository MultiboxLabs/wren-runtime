// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: a Profile's search engines (C API). Wren.h includes this header.
// Wren.h also explains threads, handles and strings.
//
// These are what chrome://settings/searchEngines shows and changes, by the
// same rules. The address field searches with the default engine. An active
// engine's keyword enters its keyword mode, as Tab on a suggestion does
// (WrenOmnibox.h).
//
// An off-the-record Profile uses its original's, and a change through either
// changes both.

#ifndef WREN_PUBLIC_WREN_SEARCH_ENGINES_H_
#define WREN_PUBLIC_WREN_SEARCH_ENGINES_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// Where Chrome's settings list an engine.
typedef enum WrenSearchEngineKind {
  // Under Search engine: Chromium's own for the user's country, one policy
  // sets, and whichever is the default.
  WREN_SEARCH_ENGINE_GENERAL = 0,
  // Under Site search: one the user or the app added, or one Chromium found on
  // a site the user searched. Those it found start inactive.
  WREN_SEARCH_ENGINE_SITE = 1,
  // An extension's, either its omnibox keyword or a search engine it sets.
  WREN_SEARCH_ENGINE_EXTENSION = 2,
  // A search of the browser's own data: "@bookmarks", "@history" and "@tabs".
  WREN_SEARCH_ENGINE_BROWSER_DATA = 3,
} WrenSearchEngineKind;

typedef struct WrenSearchEngine {
  // Stays the same while the Profile has the engine.
  int64_t id;
  WrenSearchEngineKind kind;
  bool is_default;
  // Its keyword works in the address field.
  bool is_active;
  // Policy set it.
  bool managed;
  // What the user may do with it. Each call below returns
  // WREN_ERROR_NOT_ALLOWED where its own is false.
  bool can_make_default;
  bool can_edit;
  bool can_remove;
  bool can_set_active;
  // Such as "YouTube".
  const char* name;
  // What the user types for its keyword mode, such as "youtube.com".
  const char* keyword;
  // The address of its results page, with "%s" where the search goes.
  const char* url;
  // Where it gives suggestions, with "%s" where the text goes. "" if it gives
  // none.
  const char* suggestions_url;
} WrenSearchEngine;

typedef struct WrenSearchEngines {
  // False until Chromium has loaded the engines, just after the Profile. There
  // are none before, and WREN_CHANGE_SEARCH_ENGINES follows.
  bool loaded;
  // True if the default engine gives suggestions as the user types, which
  // sends it what they type.
  bool suggestions_enabled;
  // Policy or an extension sets it, and Wren_SetSearchSuggestionsEnabled
  // refuses to change it.
  bool suggestions_managed;

  const WrenSearchEngine* engines;
  size_t engine_count;
} WrenSearchEngines;

// Reads the Profile's search engines into an owned copy, freed with Wren_Free.
// The order is Chromium's own, so sort them to show. From the first call for
// `profile`, the app hears WREN_CHANGE_SEARCH_ENGINES for it. Returns
// WREN_ERROR_CLOSED once the Profile has closed.
WREN_API WrenResult Wren_CopySearchEngines(WrenProfile* profile,
                                           WrenSearchEngines** engines);

// The calls below return:
//
// - WREN_ERROR_NOT_ALLOWED before the engines have loaded, inside a callback
//   that runs inside Chromium's call, and where the engine does not allow it.
// - WREN_ERROR_INVALID_ARGUMENT for an ID of no engine in the list, and for a
//   text Chrome's dialog would not take: a name or keyword that is empty, a
//   keyword with a space or that another engine has, and an address that is
//   not one.
// - WREN_ERROR_CLOSED once the Profile has closed.

// Adds an active engine, as Chrome's Add does. `url` needs "%s" for the engine
// to search or be the default. If `engine` is not NULL, it receives the ID.
//
// `suggestions_url` is where the engine gives suggestions, or NULL if it gives
// none. Chrome's settings do not ask for one. It must answer as OpenSearch
// says, with JSON such as ["cat", ["cats", "cat food"]].
WREN_API WrenResult Wren_AddSearchEngine(WrenProfile* profile,
                                         const char* name,
                                         const char* keyword,
                                         const char* url,
                                         const char* suggestions_url,
                                         int64_t* engine);
// Changes an engine, as Chrome's Edit does. It becomes active.
WREN_API WrenResult Wren_EditSearchEngine(WrenProfile* profile,
                                          int64_t engine,
                                          const char* name,
                                          const char* keyword,
                                          const char* url);
// Removes an engine. The default engine cannot be removed.
WREN_API WrenResult Wren_RemoveSearchEngine(WrenProfile* profile,
                                            int64_t engine);
// Makes an engine the default. WREN_CHANGE_LOCATION follows too, for the
// Browsers whose location the app has read, as the placeholder names it.
WREN_API WrenResult Wren_SetDefaultSearchEngine(WrenProfile* profile,
                                                int64_t engine);
// Turns an engine's keyword on or off, as Chrome's Activate and Deactivate do.
WREN_API WrenResult Wren_SetSearchEngineActive(WrenProfile* profile,
                                               int64_t engine,
                                               bool active);

// Turns the default engine's suggestions on or off. History, bookmarks and
// tabs are suggested either way. Returns WREN_ERROR_NOT_ALLOWED where policy
// or an extension sets it.
WREN_API WrenResult Wren_SetSearchSuggestionsEnabled(WrenProfile* profile,
                                                     bool enabled);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_SEARCH_ENGINES_H_
