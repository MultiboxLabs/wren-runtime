// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: pictures of a tab's page (C API). Wren.h includes this header.
// Wren.h also explains threads, handles and strings.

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
                                     WrenTabID tab,
                                     const WrenTabImage* image,
                                     WrenResult result);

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

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_CAPTURE_H_
