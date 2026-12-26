# HTTP requests as a Profile

Your app can send HTTP and HTTPS requests through Chromium's network stack using a Profile's cookies, proxy settings, and cache, without opening a tab. Because the request carries the Profile's cookies for that site, the server responds as it would to the signed-in user.

Use this for small background reads that need the user's session, such as fetching an unread mail count, an RSS or Atom feed, or a lightweight status endpoint.

## Making a GET request

Pass a URL to `profile.fetch` (Swift) or build a `FetchRequest` and pass it to `profile.fetch` (Rust):

**Swift**

```swift
let response = try await profile.fetch("https://mail.google.com/mail/u/0/feed/atom")
if response.status == 200, response.url.hasPrefix("https://mail.google.com/") {
    print(response.text)
} else {
    print("unexpected response: \(response.status) \(response.url)")
}
```

**Rust**

```rust
let request = wren::FetchRequest::new("https://mail.google.com/mail/u/0/feed/atom");
let fetch = profile.fetch(&request, |result| match result {
    Ok(response)
        if response.status == 200
            && response.url.starts_with("https://mail.google.com/") =>
    {
        println!("{}", String::from_utf8_lossy(&response.body));
    }
    Ok(response) => eprintln!("unexpected response: {} {}", response.status, response.url),
    Err(error) => eprintln!("request failed: {error}"),
})?;
```

## Customizing a request

Use `FetchRequest` to change the HTTP method, add headers, send a request body, adjust the timeout, or opt out of cookies:

**Swift**

```swift
let request = FetchRequest(
    "https://api.example.com/v1/items",
    method: "POST",
    headers: [
        FetchHeader("Authorization", "Bearer \(token)"),
        FetchHeader("Content-Type", "application/json"),
    ],
    body: Data(#"{"name":"inbox"}"#.utf8),
    timeout: 15,
    usesCookies: false
)
let response = try await profile.fetch(request)
print("\(response.status) \(response.text)")
```

**Rust**

```rust
let mut request = wren::FetchRequest::new("https://api.example.com/v1/items");
request.method = "POST".into();
request.headers = vec![
    ("Authorization".into(), format!("Bearer {token}")),
    ("Content-Type".into(), "application/json".into()),
];
request.body = br#"{"name":"inbox"}"#.to_vec();
request.timeout = std::time::Duration::from_secs(15);
request.uses_cookies = false;

let fetch = profile.fetch(&request, |result| match result {
    Ok(response) => println!("{} {}", response.status, String::from_utf8_lossy(&response.body)),
    Err(error) => eprintln!("request failed: {error}"),
})?;
```

Request rules:

- `url`: Must be an `http` or `https` URL.
- `method`: Defaults to `"GET"`. Chromium rejects `CONNECT`, `TRACE`, and `TRACK`.
- `headers`: Chromium sets certain headers itself (including `Host`, `Content-Length`, and `Cookie`) and rejects requests that include them. To change a Profile's cookies, use `profile.setCookies` / `profile.set_cookies`.
- `body`: Allowed only on methods other than `GET` and `HEAD`. Include a `Content-Type` header describing the body.
- `timeout`: Total time allowed for the request, including redirects and reading the response body. Defaults to 60 seconds (in C, `timeout_ms: 0` selects the 60-second default). Zero and negative timeouts are rejected in Swift and Rust.
- `usesCookies` (`uses_cookies` in Rust, `omit_cookies` in C): Defaults to `true`. Set it to `false` to neither send the Profile's cookies nor store `Set-Cookie` headers from the response.

## Cancelling and request lifetime

- **Swift:** `profile.fetch` supports structured concurrency. Cancelling the enclosing `Task` cancels the request and throws `CancellationError`.
- **Rust:** `profile.fetch` returns a `Fetch` handle. Dropping `Fetch` cancels the request and suppresses the completion callback. Keep the handle alive until the callback runs, or call `fetch.detach()` to let the request finish on its own.
- **C:** `Wren_Fetch` writes a `WrenFetchID` that you can pass to `Wren_CancelFetch`.

Cancelling stops your callback from running, but the server may have already received and acted on the request.

Off-the-record (incognito) Profiles use their own separate cookie store and cache. In-flight requests do not keep a Profile open: if the Profile closes before the request finishes, it fails with `.closed` (`Error::Closed`).

## Handling responses and errors

### Reading the response

- **HTTP error codes do not throw.** A 404, 401, or 500 still succeeds and produces a `FetchResponse`. Always check `response.status`.
- **Always check `response.url`.** Redirects are followed automatically, and `response.url` holds the final URL. Many sites redirect signed-out users to a login page with status 200, so checking `response.url` prevents your app from treating a login page as authenticated content.
- **Body size limit (5 MB).** `response.body` is already decompressed (in Swift, `response.text` decodes it as UTF-8) and is capped at 5 MB (`WREN_FETCH_MAX_BODY_SIZE`). For larger files, [start a download](bookmarks-and-downloads.md#starting-a-download) instead.
- **Headers.** `response.headers` lists response headers in the order received (a name may appear more than once) with `Set-Cookie` omitted. Call `response.header("Content-Type")` for a case-insensitive lookup of the first matching header.

### Error cases

- **Network errors:** Reported as `FetchError` (Swift) or `FetchError::Network(code)` (Rust) with Chromium's negative network error code, such as -7 (timeout), -105 (DNS name not found), -106 (no network), or -200 to -299 (TLS certificate errors).
- **Body over 5 MB:** Fails with `WrenError.tooLarge` / `FetchError::Failed(Error::TooLarge)`.
- **Blocked by policy:** Fails with `WrenError.notAllowed` / `Error::NotAllowed` (or `FetchError::Failed(Error::NotAllowed)` if a redirect targets a blocked URL) when an administrator's `URLBlocklist` policy blocks the URL.
- **Closed Profile:** Fails with `WrenError.closed` / `Error::Closed` (or `FetchError::Failed(Error::Closed)` if the Profile closes while the request is in flight).
- **Invalid request:** Fails with `WrenError.invalidArgument` / `Error::InvalidArgument` for a non-`http`/`https` URL, a forbidden method or header, a body on `GET` or `HEAD`, or a zero/negative timeout. In Rust, these errors return immediately from `profile.fetch(...)` before starting the request.

## Cookies vs. API tokens

A Profile's cookies authenticate requests to the same web pages and feeds that a tab uses. Official APIs (such as `api.github.com` or the Gmail API) usually ignore browser cookies and expect an OAuth token instead.

To call an official API, register your app with the service, sign the user in with OAuth, send the token in an `Authorization` header, and set `usesCookies` (`uses_cookies`) to `false`. Official APIs are also less fragile over time because websites can change or remove their web feeds without notice.

## Security and policy rules

- **Only fetch URLs chosen by your app.** Requests run with the user's cookies and bypass CORS checks. Never let a web page, or untrusted data read from one, pick the URL to fetch.
- **Cross-origin redirects:** If a request redirects to a different origin, Chromium strips your `Authorization` header and sends only `SameSite=None` cookies for the new origin.
- **No prompts:** Requests never display UI. HTTP or proxy authentication challenges are rejected automatically, and invalid TLS certificates fail as network errors.
- **Extensions and enterprise policies:** Installed extensions do not see or intercept these requests. Enterprise `URLBlocklist` policies still apply to both the initial URL and any redirect target.

## Header reference

- [`WrenFetch.h`](../include/WrenFetch.h)
