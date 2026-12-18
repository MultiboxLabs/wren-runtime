// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: pictures and pixels of a tab's page (C API). Wren.h includes this
// header. Wren.h also explains threads, handles and strings.

#ifndef WREN_PUBLIC_WREN_CAPTURE_H_
#define WREN_PUBLIC_WREN_CAPTURE_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// How Wren_CaptureTab encodes its picture.
typedef enum WrenImageFormat {
  WREN_IMAGE_PNG = 0,
  WREN_IMAGE_JPEG = 1,
} WrenImageFormat;

typedef struct WrenCaptureOptions {
  // The largest the picture may be, in pixels. 0 sets no limit that way. The
  // picture keeps the page's aspect ratio, fits inside both limits, and is
  // never larger than the page's own pixels: its view's size at its screen's
  // scale.
  int max_width;
  int max_height;

  WrenImageFormat format;
  // For JPEG, 1 to 100. 0 means 80. PNG ignores it.
  int quality;
  // Captures even where the DisableScreenshots policy is set, as Chrome's
  // own hover-card pictures do. Set it only for a picture that stays in the
  // app's own UI, such as a tab switcher, never for one the app shares or
  // saves.
  bool ignore_policy;
} WrenCaptureOptions;

// A picture of a tab's page.
typedef struct WrenTabImage {
  // The encoded picture, borrowed until the callback returns.
  const uint8_t* data;
  size_t size;
  // In pixels.
  int width;
  int height;
} WrenTabImage;

// Receives the result of Wren_CaptureTab, from the event loop. `image` is
// NULL unless `result` is WREN_OK.
typedef void (*WrenTabImageCallback)(void* context,
                                     WrenResult result,
                                     WrenTabID tab,
                                     const WrenTabImage* image);

// Takes a picture of the tab's page, as it draws it after the call, and
// gives it to `callback` from the event loop. The call returns at once, and
// may be made anywhere, inside any callback. `callback` is required. It is
// not called before on_ready, or once the app quits. NULL `options` means a
// PNG at the page's own size.
//
// The tab may be shown or in the background, in any Browser, off the record
// too. A background page draws for the picture but stays hidden: it is not
// told it is shown, and no visibilitychange fires. A tab still loading gives
// what is drawn so far. An unloaded tab (WrenTabState.unloaded), such as one a
// restore left in the background, starts loading, as Chrome's tab previews
// do, and may give WREN_ERROR_NO_IMAGE: ask again once it has loaded. To leave
// a tab unloaded, read its state first and do not capture it. Chromium loads
// some restored tabs itself (WrenTabState.unloaded). The picture is
// the page alone: no docked DevTools, no app UI and none of Chromium's windows
// over it.
//
// `callback` gets one of these errors without a picture:
//
// - WREN_ERROR_INVALID_ARGUMENT for a negative size, an unknown format or a
//   quality past 100.
// - WREN_ERROR_TAB_UNAVAILABLE if no open tab has the ID, or it closes first.
// - WREN_ERROR_NOT_ALLOWED where the DisableScreenshots policy is set for the
//   tab's Profile, unless `options->ignore_policy` is true.
// - WREN_ERROR_NO_IMAGE for a tab that is discarded, crashed or of no size,
//   or that draws nothing within 5 seconds. WrenTabState tells which.
WREN_API void Wren_CaptureTab(WrenTabID tab,
                              const WrenCaptureOptions* options,
                              WrenTabImageCallback callback,
                              void* context);

// --- Pixels -----------------------------------------------------------------
//
// Raw pixels of a region of a tab's page, for an app that decides what they
// mean, such as a toolbar tinted to match the top of the page. Wren Runtime
// decides nothing about colour.
//
// - The region is in points of the tab's view, from its top left, so it stays
//   on the same part of the screen however far the page scrolls. Wren widens
//   it to whole points and clamps it to the view. A width or height past the
//   view, such as 1e6, follows the view's own.
// - The output size gives evenly spaced samples, each the average of the
//   region's pixels it covers: 16 by 1 of a top strip is 16 colours along the
//   page's top edge. 0 in either gives the region's own pixels that way, at
//   the screen's scale. The output is never larger than the region's own
//   pixels.
// - Pixels are sRGB, as Chromium drew them for the window's display, which can
//   differ from the page's own CSS colours by a few levels, such as sRGB blue
//   reading with a little green on a Display P3 screen.
// - Viz copies the page's last frame and halves it on the GPU, and Wren
//   averages it the rest of the way. The page's renderer does no work for
//   it.
//
// Wren_ReadTabPixels reads once. Wren_WatchTabPixels watches, and gives new
// pixels only when the page draws inside the region and they differ: an idle
// page, or one that changes only outside the region, costs nothing. For
// anything read more than once, watch.

// Pixels of a region of a tab's page.
typedef struct WrenPixels {
  // sRGB, in R, G, B, A order, 4 bytes a pixel, with straight alpha: each
  // pixel's bytes are its colour, and an opaque page reads alpha 255.
  // Borrowed until the callback returns.
  const uint8_t* data;
  size_t size;

  // In pixels: one row is `width` pixels, `row_bytes` apart.
  int width;
  int height;
  size_t row_bytes;
} WrenPixels;

// What Wren_ReadTabPixels does with a hidden tab: one in the background, in a
// minimized window, or whose window is covered (see "Tab views" in
// WrenTabs.h).
typedef enum WrenHiddenTab {
  // The page draws what it shows now, once, then that is read. It stays
  // hidden: it is not told it is shown, and no visibilitychange fires.
  WREN_HIDDEN_TAB_DRAW = 0,
  // WREN_ERROR_NO_IMAGE at once.
  WREN_HIDDEN_TAB_FAIL = 1,
} WrenHiddenTab;

typedef struct WrenPixelReadOptions {
  // The region, in points of the tab's view.
  double x;
  double y;
  double width;
  double height;

  // The samples, or 0 for the region's own pixels that way.
  int output_width;
  int output_height;

  WrenHiddenTab hidden_tab;
  // Reads even where the DisableScreenshots policy is set. Set it only for
  // pixels that stay in the app's own UI, such as a tint, never for pixels the
  // app shares or saves.
  bool ignore_policy;
} WrenPixelReadOptions;

// Receives the result of Wren_ReadTabPixels, from the event loop. `pixels` is
// NULL unless `result` is WREN_OK.
typedef void (*WrenTabPixelsCallback)(void* context,
                                      WrenResult result,
                                      WrenTabID tab,
                                      const WrenPixels* pixels);

// Reads a region of the tab's page once, and gives it to `callback` from the
// event loop. The call returns at once, and may be made anywhere, inside any
// callback. `callback` is required. It is not called before on_ready, or once
// the app quits. A shown page's last frame is read as it is, a frame or two
// later. A hidden page draws first, unless `options->hidden_tab` says not to,
// as Wren_CaptureTab draws it.
//
// `callback` gets one of these errors without pixels:
//
// - WREN_ERROR_INVALID_ARGUMENT for NULL `options`, a region with no area or
//   that isn't finite, a negative output size, or an unknown WrenHiddenTab.
// - WREN_ERROR_TAB_UNAVAILABLE if no open tab has the ID, or it closes first.
// - WREN_ERROR_NOT_ALLOWED where the DisableScreenshots policy is set for the
//   tab's Profile, unless `options->ignore_policy` is true.
// - WREN_ERROR_NO_IMAGE for a region wholly outside the view, a hidden tab
//   with WREN_HIDDEN_TAB_FAIL, or a tab that is discarded, crashed or of no
//   size, or that gives nothing within 5 seconds.
WREN_API void Wren_ReadTabPixels(WrenTabID tab,
                                 const WrenPixelReadOptions* options,
                                 WrenTabPixelsCallback callback,
                                 void* context);

typedef struct WrenPixelWatchOptions {
  // The region, in points of the tab's view.
  double x;
  double y;
  double width;
  double height;

  // The samples, or 0 for the region's own pixels that way.
  int output_width;
  int output_height;

  // At most this many callbacks a second. 0 allows one for every frame the
  // page draws.
  int max_per_second;
  // As WrenPixelReadOptions.ignore_policy.
  bool ignore_policy;
} WrenPixelWatchOptions;

// A watch (Wren_WatchTabPixels). Unique for the life of the process, and never
// reused. WREN_NO_PIXEL_WATCH means none.
typedef uint64_t WrenPixelWatchID;
#define WREN_NO_PIXEL_WATCH 0

// Receives a watch's pixels, from the event loop.
typedef void (*WrenPixelWatchCallback)(void* context,
                                       WrenPixelWatchID watch,
                                       const WrenPixels* pixels);

// Watches a region of the tab's page, until Wren_StopWatchingTabPixels or
// until the tab closes, writing the watch ID into `*watch`. `callback` gets
// the region's pixels as they are soon after the call, never inside it, and
// then again each time the page draws something inside the region that
// changes them, about a frame after it draws. It may call any function.
//
// - A watch never makes a page draw. While its tab is hidden it is quiet.
//   Once the tab shows, its first pixels can be the frame the page drew
//   before it was hidden, and its next frame follows.
// - It goes on through navigations, crashes, reloads and discards, and when
//   the tab moves to another Browser.
// - A region the view no longer reaches, such as after the view shrinks,
//   gives nothing until it does again.
//
// Returns WREN_ERROR_INVALID_ARGUMENT for NULL `options`, `callback` or
// `watch`, a region with no area or that isn't finite, or a negative output
// size or rate; WREN_ERROR_TAB_UNAVAILABLE if no open
// tab has the ID; WREN_ERROR_NOT_ALLOWED where the DisableScreenshots policy
// is set for the tab's Profile, unless `options->ignore_policy` is true, and
// inside on_popover.
WREN_API WrenResult Wren_WatchTabPixels(WrenTabID tab,
                                        const WrenPixelWatchOptions* options,
                                        WrenPixelWatchCallback callback,
                                        void* context,
                                        WrenPixelWatchID* watch);
// Ends a watch. Its callback is not called again. A watch that has ended,
// such as by its tab closing, or WREN_NO_PIXEL_WATCH, is ignored.
WREN_API void Wren_StopWatchingTabPixels(WrenPixelWatchID watch);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_CAPTURE_H_
