// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: Chromium's DevTools Protocol, inside the app's own process (C API).
// Wren.h includes this header. Wren.h also explains threads and handles.
//
// A session is a connection to a tab, a web view or the whole browser. The app
// sends it commands and receives replies and events, as the DevTools window
// does with the page it inspects. No network port is open. Several sessions,
// and DevTools itself, can be connected to one page at once.
//
// Use it for what has no Wren call, such as emulating a device, intercepting
// requests or recording a trace. The messages are Chromium's. They are not part
// of Wren's API contract, and can change with each Chromium version.
//
// A message is one JSON object, in UTF-8:
//
//   sent      {"id":1,"method":"Page.navigate","params":{"url":"..."}}
//   a reply   {"id":1,"result":{...}} or {"id":1,"error":{...}}
//   an event  {"method":"Page.loadEventFired","params":{...}}
//
// The app chooses each command's "id", and its reply has the same one. Most
// events come only once their domain is on, such as with "Page.enable". An
// iframe from another site and a worker are targets of their own. After
// "Target.setAutoAttach" with "flatten", their messages come through the same
// session, marked with a "sessionId", and a command with that "sessionId" goes
// to them.
//
// What a session reaches:
//
// - A tab's or web view's session controls its own page, with the page's
//   iframes and workers, and no other target. The page's data is its Profile's,
//   though: "Network.getAllCookies" gives every site's cookies in the Profile.
//   Commands can also read the user's files, such as to upload one.
// - The browser's session reaches every tab, extension and Profile that is
//   open. It is as powerful as the app itself. Give it only to a tool the user
//   trusts as much as the app.
//
// Chromium's policies for DevTools hold for every session.

#ifndef WREN_PUBLIC_WREN_DEVTOOLS_PROTOCOL_H_
#define WREN_PUBLIC_WREN_DEVTOOLS_PROTOCOL_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// A session. Unique for the life of the process, and never reused.
// WREN_NO_DEVTOOLS_SESSION means none.
typedef uint64_t WrenDevToolsSessionID;
#define WREN_NO_DEVTOOLS_SESSION 0

// Receives one message, a reply or an event. `json` is `length` bytes and ends
// with a NUL that `length` does not count. It is valid during the call.
//
// Messages come from the event loop, in Chromium's order, and never inside a
// call to Wren. The callback may call any function.
typedef void (*WrenDevToolsMessageCallback)(void* context,
                                            WrenDevToolsSessionID session,
                                            const char* json,
                                            size_t length);

// Hears that a session ended by itself, after its last message. The session's
// callbacks are not called again.
//
// It ends when its tab or web view closes, when the tab is discarded, which
// replaces its page, and when Chromium's policy forbids DevTools for a page it
// goes to. It stays through navigations and crashes, and when the tab moves to
// another Browser. As the app quits, a session may end with its tab or without
// this call.
typedef void (*WrenDevToolsEndedCallback)(void* context,
                                          WrenDevToolsSessionID session);

typedef struct WrenDevToolsSessionCallbacks {
  // Passed to both callbacks.
  void* context;
  // Required.
  WrenDevToolsMessageCallback on_message;
  // May be NULL.
  WrenDevToolsEndedCallback on_ended;
} WrenDevToolsSessionCallbacks;

// Connects a session to the tab's page, and writes its ID into `*session`. A
// tab whose page is not loaded, such as a discarded one, has a session too.
// Commands its page answers wait until the tab loads. Send "Page.enable" first
// and act on "Page.loadEventFired", as an empty page comes before the tab's.
//
// - WREN_ERROR_INVALID_ARGUMENT for NULL `callbacks`, `on_message` or
//   `session`.
// - WREN_ERROR_TAB_UNAVAILABLE if no open tab has the ID.
// - WREN_ERROR_NOT_ALLOWED if Chromium's policy forbids DevTools for the page,
//   and inside on_popover.
WREN_API WrenResult
Wren_StartTabDevToolsSession(WrenTabID tab,
                             const WrenDevToolsSessionCallbacks* callbacks,
                             WrenDevToolsSessionID* session);

// As Wren_StartTabDevToolsSession, for a web view's page, of either kind.
// Returns WREN_ERROR_CLOSED once the page has ended.
WREN_API WrenResult
Wren_StartWebViewDevToolsSession(WrenWebView* view,
                                 const WrenDevToolsSessionCallbacks* callbacks,
                                 WrenDevToolsSessionID* session);

typedef struct WrenBrowserDevToolsOptions {
  // If true, the session may also attach to web views made as the browser's own
  // UI (WREN_WEB_VIEW_BROWSER_UI), such as to test the app's UI. Their pages
  // can have the app's `wren` object.
  //
  // If false, attaching to one is refused, so that a tool that drives tabs does
  // not drive the app's UI by mistake. Their targets are still listed, as
  // "browser_ui". It is no protection from a tool that means harm.
  bool allow_browser_ui;
} WrenBrowserDevToolsOptions;

// Connects a session to the whole browser, as a remote debugging tool such as
// Puppeteer does. It takes the protocol's browser commands, such as those of
// "Target" to list, open, attach to and close targets. `options` may be NULL,
// for all false.
//
// - "Target.createTarget" opens a tab in the Profile used last, as a tool has
//   it in Chrome. To open one in another Profile, open it with Wren and use
//   Wren_CopyTabDevToolsTargetID.
// - "Browser.close" quits the app, and no page is asked first.
//
// Returns the errors of Wren_StartTabDevToolsSession that are not about a tab.
WREN_API WrenResult
Wren_StartBrowserDevToolsSession(const WrenBrowserDevToolsOptions* options,
                                 const WrenDevToolsSessionCallbacks* callbacks,
                                 WrenDevToolsSessionID* session);

// Sends the session one message of `length` bytes. A message that is not valid
// is answered with an error message, as Chromium does.
//
// - WREN_ERROR_INVALID_ARGUMENT for NULL or empty `json`.
// - WREN_ERROR_CLOSED if the session has ended.
// - WREN_ERROR_NOT_ALLOWED inside on_popover.
WREN_API WrenResult Wren_SendDevToolsMessage(WrenDevToolsSessionID session,
                                             const char* json,
                                             size_t length);

// Ends a session. Neither of its callbacks is called again. Chromium undoes
// what the session had changed in its page, such as emulation. A session that
// has ended, or WREN_NO_DEVTOOLS_SESSION, is ignored.
WREN_API void Wren_EndDevToolsSession(WrenDevToolsSessionID session);

// Copies the protocol's target ID of the tab's page, as "Target.getTargets"
// gives it, and returns the size it needs, its NUL included. Copies an empty
// string if no open tab has the ID. It stays the same until the tab closes or
// is discarded.
WREN_API size_t Wren_CopyTabDevToolsTargetID(WrenTabID tab,
                                             char* buffer,
                                             size_t size);
// Returns the tab a target belongs to: the tab's page, an iframe in it or the
// tab itself. Returns WREN_NO_TAB for any other target, such as a worker or a
// web view.
WREN_API WrenTabID Wren_FindTabByDevToolsTargetID(const char* target_id);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_DEVTOOLS_PROTOCOL_H_
