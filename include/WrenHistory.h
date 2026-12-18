// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: a Profile's browsing history (C API). Wren.h includes this header.
// Wren.h also explains threads and handles.
//
// For an app that brings the user over from another browser. The app reads
// that browser's history itself.

#ifndef WREN_PUBLIC_WREN_HISTORY_H_
#define WREN_PUBLIC_WREN_HISTORY_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// A page of the user's history in another browser.
typedef struct WrenHistoryEntry {
  const char* url;
  // The page's title, or NULL.
  const char* title;
  // The last visit, in milliseconds since 1970, UTC.
  int64_t last_visit_ms;
  // How often the user visited the page, and how often they typed its
  // address. The address bar suggests a page typed once, visited 4 times, or
  // visited in the past 3 days.
  int32_t visit_count;
  int32_t typed_count;
} WrenHistoryEntry;

// Receives the result of Wren_AddHistory. With WREN_OK, `added` is the number
// of entries written.
typedef void (*WrenAddHistoryCallback)(void* context,
                                       WrenResult result,
                                       size_t added);

// Adds `entries` to the Profile's history, as Chromium's importer does. A page
// history already has keeps its title and counts, and gains a visit at
// `last_visit_ms`. Wren leaves out a URL history does not keep, such as
// chrome:// and about: pages, and a last visit older than 90 days, which
// Chromium would delete. `added` counts the rest. Chromium writes them to disk
// within seconds, and at quit. An off-the-record Profile adds to its
// original's. `callback` gets the result from the event loop.
//
// `callback` gets one of these errors without anything being added:
//
// - WREN_ERROR_INVALID_ARGUMENT for no Profile, NULL `entries` with a count,
//   or an entry with a NULL or invalid URL, or a count below 0.
// - WREN_ERROR_CLOSED once the Profile has closed.
// - WREN_ERROR_NOT_ALLOWED inside on_popover.
WREN_API void Wren_AddHistory(WrenProfile* profile,
                              const WrenHistoryEntry* entries,
                              size_t count,
                              WrenAddHistoryCallback callback,
                              void* context);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_HISTORY_H_
