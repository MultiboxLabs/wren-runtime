# Custom URL schemes

Custom URL schemes let your app serve HTML, JavaScript, CSS, images, and API data directly from your native code or app bundle at URLs like `app://ui/index.html` or `myapp://newtab`, with no local HTTP server or open TCP port.

Custom schemes work in both regular tabs (such as a custom New Tab or Settings page) and web views (such as an HTML browser UI).

## 1. Declare schemes at startup

Chromium fixes its set of registered URL schemes during startup, so declare every scheme you need in `Startup.schemes`. Scheme names must start with a lowercase ASCII letter, contain only lowercase letters, digits, `+`, `-`, and `.` (up to 64 characters), and must not collide with built-in schemes (`http`, `https`, `chrome`, `file`, `data`, etc.).

**Swift**

```swift
var startup = Startup(userDataDirectory: dataDir, keychain: .mock)
startup.schemes = [
    Scheme("app", privileges: [.standard, .secure, .fetch])
]
```

**Rust**

```rust
let mut startup = wren::Startup::new(data_dir, wren::Keychain::Mock);
startup.schemes = vec![
    wren::Scheme::new(
        "app",
        wren::SchemePrivileges::STANDARD
            | wren::SchemePrivileges::SECURE
            | wren::SchemePrivileges::FETCH,
    )
];
```

### Scheme privileges (`SchemePrivileges`)

| Privilege | What it enables |
| --- | --- |
| `.standard` / `STANDARD` | Host-based URLs (`app://host/path`), origins, relative links, ES module imports, cookies, and `localStorage` |
| `.secure` / `SECURE` | Treated as a secure context (`isSecureContext === true`, `crypto.subtle`, etc.) and shown in Page Info as an internal secure app page |
| `.fetch` / `FETCH` | Pages on this scheme can use `fetch()` and `XMLHttpRequest` to request URLs on this scheme |
| `.webAccessible` / `WEB_ACCESSIBLE` | Allows ordinary `http`/`https` web pages to load subresources from this scheme. Leave this off unless you specifically intend public websites to reach your scheme. |

## 2. Register a scheme handler after `ready`

Call `WrenApp.setSchemeHandler` (or `WrenApp.handleScheme` for `async` Swift handlers) / `mt.set_scheme_handler` once `ready` runs. Requests arrive on the main thread from the event loop. You must answer every request exactly once (either immediately or asynchronously later), even if `request.isCancelled` becomes `true`.

**Swift**

```swift
try WrenApp.setSchemeHandler("app") { request in
    guard let url = URL(string: request.url), url.host == "ui" else {
        try? request.respond(.failure(.notFound))
        return
    }
    let relativePath = url.path == "/" || url.path.isEmpty ? "index.html" : String(url.path.dropFirst())
    let filePath = uiRoot.appendingPathComponent(relativePath).standardizedFileURL.path

    // Guard against path traversal ("..") outside uiRoot.
    guard filePath.hasPrefix(uiRoot.path + "/") else {
        try? request.respond(.failure(.accessDenied))
        return
    }
    try? request.respond(.file(filePath))
}
```

**Rust**

```rust
let root = ui_root.clone();
mt.set_scheme_handler("app", Some(Box::new(move |request| {
    let url = request.url();
    let Some(rest) = url.strip_prefix("app://ui/") else {
        let _ = request.respond(wren::SchemeResponse::Failure(wren::SchemeFailure::NotFound));
        return;
    };
    let rel = if rest.is_empty() { "index.html" } else { rest };
    let path = root.join(rel);
    if !path.starts_with(&root) || rel.contains("..") {
        let _ = request.respond(wren::SchemeResponse::Failure(wren::SchemeFailure::AccessDenied));
        return;
    }
    let _ = request.respond(wren::SchemeResponse::File {
        path: path.to_string_lossy().into_owned(),
        headers: Vec::new(),
    });
})))?;
```

## Response types

- `.data(bytes, status:headers:)`: Return an in-memory buffer with an HTTP status code (such as 200 or 404) and optional headers. Set `Content-Type` (defaults to `text/plain` if omitted).
- `.file(absolutePath, headers:)`: Serve a file from disk. Wren Runtime reads the file off the main thread and infers `Content-Type` from the file extension unless you supply a `Content-Type` header.
- `.failure(reason)`: Fail the load with a Chromium network error (`notFound`, `accessDenied`, or `failed`).

## Request metadata and security notes

- `request` exposes `url`, `method`, `profile`, `tab` (if requested by a tab), `webView` (if requested by a web view), `isDocument`, `isCancelled`, and `header(_ name:)` (case-insensitive request header lookup).
- Always validate paths and query parameters from `request.url` before reading files from disk; never pass raw URL path segments straight to the filesystem without normalizing and checking the root prefix.
- **Current limitations:** Custom scheme requests do not currently support request bodies, streaming responses, HTTP redirects, or CORS headers. Also, starting in Chromium 159, pages on non-`http`/`https`/`data`/`about` schemes do not receive HTML `<datalist>` or form autocomplete popups.

## Header reference

- [`WrenSchemes.h`](../include/WrenSchemes.h)
