// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: HTTP requests sent as a Profile (C API). Wren.h includes this header.
// Wren.h also explains threads and handles.
//
// A request goes through Chromium's network stack with the Profile's cookies,
// proxy and cache, and needs no tab. A site answers it as it answers the
// signed-in user, so an app can read, say, a feed of the user's unread mail.
//
// - A request acts as the user. Choose its URL in the app, and never let a page
//   choose it: no CORS check stands between the page and the answer, and the
//   Profile's extensions do not see the request.
// - A site's own API often takes a token instead of the site's cookies. Send
//   one in an Authorization header.
// - No request shows UI. A site or a proxy that asks for a password gets none,
//   and a bad certificate is an error.

#ifndef WREN_PUBLIC_WREN_FETCH_H_
#define WREN_PUBLIC_WREN_FETCH_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct WrenFetchHeader {
  const char* name;
  const char* value;
} WrenFetchHeader;

// What to send. Strings and bytes are read during the call.
typedef struct WrenFetchRequest {
  // http or https.
  const char* url;
  // Such as "POST". NULL is "GET". CONNECT, TRACE and TRACK are refused.
  const char* method;
  // Chromium writes some itself, such as Host, Content-Length and Cookie, and
  // refuses them here. Set cookies with Wren_SetCookies.
  const WrenFetchHeader* headers;
  size_t header_count;
  // The body, for a method other than GET and HEAD. Give its type in a
  // Content-Type header.
  const void* body;
  size_t body_size;
  // How long the whole request may take, in milliseconds. 0 is a minute.
  int timeout_ms;
  // Sends none of the Profile's cookies and stores none the site sets.
  bool omit_cookies;
} WrenFetchRequest;

// What came back.
typedef struct WrenFetchResponse {
  // The HTTP status, such as 200 or 404.
  int status;
  // Where the answer came from, after redirects. A site often sends a user who
  // is not signed in to another page, and this tells.
  const char* url;
  // In the order they came, without Set-Cookie. A name may come more than once.
  const WrenFetchHeader* headers;
  size_t header_count;
  // The body, decompressed, at most WREN_FETCH_MAX_BODY_SIZE bytes. It may hold
  // NULs, and does not end with one.
  const void* body;
  size_t body_size;
} WrenFetchResponse;

// 5 MB. For more, start a download.
#define WREN_FETCH_MAX_BODY_SIZE 5242880

// A request on its way. Unique for the life of the process, and never reused.
// WREN_NO_FETCH means none.
typedef uint64_t WrenFetchID;
#define WREN_NO_FETCH 0

// Receives how a request ended, once, from the event loop. `response` is valid
// during the call, and NULL unless `result` is WREN_OK. `net_error` is
// Chromium's network error for WREN_ERROR_NETWORK, a negative number, and else
// 0.
//
// - WREN_OK: the site answered, with any status. A 404 is an answer too.
// - WREN_ERROR_NETWORK: no whole answer came, such as -7 for the timeout, -106
//   for no network, -105 for a name not found, or an error from -200 to -299
//   for the certificate.
// - WREN_ERROR_TOO_LARGE: the body is over WREN_FETCH_MAX_BODY_SIZE.
// - WREN_ERROR_NOT_ALLOWED: it was redirected to a URL the administrator's
//   policy blocks.
// - WREN_ERROR_CLOSED: the Profile closed first.
typedef void (*WrenFetchCallback)(void* context,
                                  WrenResult result,
                                  const WrenFetchResponse* response,
                                  int net_error);

// Sends `request` as `profile`, and writes the request's ID in `*fetch`, which
// may be NULL. An off-the-record Profile sends its own cookies. The request
// does not keep the Profile open. It may be sent inside any callback.
// `callback` is not called if this fails, or once the app quits.
//
// Redirects are followed. Cookies are sent as for a page of the URL's own site.
// Another site a redirect leads to gets only its SameSite=None cookies, and no
// Authorization header.
//
// - WREN_ERROR_INVALID_ARGUMENT for NULL `profile`, `request` or `callback`, a
//   URL that is not http or https, a method or header that is not valid or not
//   allowed, a body with GET or HEAD, or a negative timeout.
// - WREN_ERROR_NOT_ALLOWED for a URL the administrator's policy blocks
//   (URLBlocklist).
// - WREN_ERROR_CLOSED once the Profile has closed.
WREN_API WrenResult Wren_Fetch(WrenProfile* profile,
                               const WrenFetchRequest* request,
                               WrenFetchCallback callback,
                               void* context,
                               WrenFetchID* fetch);
// Stops a request. Its callback is not called. The site may have acted on it
// already. One that has ended, or WREN_NO_FETCH, is ignored.
WREN_API void Wren_CancelFetch(WrenFetchID fetch);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_FETCH_H_
