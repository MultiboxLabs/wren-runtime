# DevTools Protocol

Chromium's DevTools UI controls pages through the [Chrome DevTools Protocol](https://chromedevtools.github.io/devtools-protocol/) (CDP), exchanging JSON commands, replies, and events. Wren Runtime lets your app open CDP sessions directly inside your own process, with no network debugging port exposed.

Use CDP for capabilities Wren Runtime does not expose directly, such as device emulation, network interception, or performance tracing. Prefer Wren Runtime's own APIs whenever they exist: CDP commands are defined by Chromium, sit outside Wren Runtime's compatibility guarantees, and can change between Chromium versions.

## Running commands in a tab

Start a session on a `BrowserTab` (or `WebView`) and keep the `DevToolsSession` alive while you need it. For example, to emulate dark color scheme on a page:

**Swift**

```swift
let session = try tab.startDevToolsSession()
try await session.command(
    "Emulation.setEmulatedMedia",
    #"{"features": [{"name": "prefers-color-scheme", "value": "dark"}]}"#
)
```

**Rust**

```rust
let session = tab.start_dev_tools_session(|_message| {}, || {})?;
session.command(
    "Emulation.setEmulatedMedia",
    r#"{"features": [{"name": "prefers-color-scheme", "value": "dark"}]}"#,
    None,
    |result| {
        if let Err(error) = result {
            eprintln!("command failed: {error}");
        }
    },
)?;
```

Command parameters and results are JSON strings. If Chromium rejects a command, Swift throws a `DevToolsCommandError` (and Rust passes `DevToolsCommandError::Refused`) with Chromium's error `code` and `message`.

Ending a session automatically reverts temporary page overrides made during that session (such as media emulation). In Swift, a session ends when you call `session.end()` or release the last reference to it; in Rust, it ends when dropped.

Multiple sessions (alongside an open DevTools window) can attach to the same tab or web view at the same time.

## Subscribing to events

Any incoming CDP message that is not a reply to `session.command(...)` is delivered to your session's message handler. Most CDP domains emit events only after you enable them:

**Swift**

```swift
let session = try tab.startDevToolsSession { message in
    if message.contains("Network.responseReceived") {
        print(message)
    }
}
try await session.command("Network.enable")
```

**Rust**

```rust
let session = tab.start_dev_tools_session(
    |message| {
        if message.contains("Network.responseReceived") {
            println!("{message}");
        }
    },
    || {},
)?;
session.command("Network.enable", "{}", None, |_| {})?;
```

Cross-origin iframes and workers are separate CDP targets. Call `Target.setAutoAttach` with `flatten: true` to attach to them over the same session. Events from child targets include a `sessionId` field, which you pass as `target` when sending commands back to that child target.

## Session lifetime

A tab session stays attached across navigations, reloads, renderer crashes, and moves between windows. Chromium ends the session automatically (calling `onEnded` / `on_ended`) when:

- the tab or web view closes,
- the tab is discarded to free memory, or
- an enterprise policy blocks DevTools on a page the tab navigates to.

You can attach a session to a tab before its page finishes loading; commands handled by the page wait until it loads.

## Scope and security

| Session type             | Access scope                                      |
| ------------------------ | ------------------------------------------------- |
| Tab or `WebView` session | That page plus its iframes and workers            |
| Browser session          | Every open tab, extension, and Profile in the app |

A tab session is **not** a security sandbox. Commands such as `Network.getAllCookies` can read cookies for every site in that tab's Profile, and file-chooser commands can read local files on disk. Keep that in mind before exposing a session to external callers such as an AI agent.

A browser session has the same level of control as your app itself. For example, `Browser.close` quits the entire application without triggering `beforeunload` checks.

## Connecting Puppeteer and external tools

Wren Runtime does not open a debugging socket or HTTP endpoint for outside tools, because only your app knows which callers to trust and how to authenticate them. To bridge an external tool, start a browser session and relay raw CDP JSON messages in both directions over your own transport:

**Swift**

```swift
let session = try DevToolsSession.browser { message in
    channel.write(message)
} onEnded: {
    channel.close()
}
channel.onMessage = { message in
    try? session.send(message)
}
```

**Rust**

```rust
let output = channel.clone();
let closing = channel.clone();
let session = wren::DevToolsSession::browser(
    mt,
    false,
    move |message| output.write(message),
    move || closing.close(),
)?;
channel.on_message(move |message| {
    let _ = session.send(message);
});
```

Here `channel` represents your own IPC or socket connection to the external tool. Lock down access to it: restrict connections to the current user (for example, a Unix domain socket in a user-private directory) or require a per-session secret generated by your app. Always invoke session methods on Chromium's main thread.

Puppeteer can connect over any custom `transport` object implementing `send(message)`, `close()`, `onmessage`, and `onclose`:

```js
const browser = await puppeteer.connect({ transport, defaultViewport: null });
```

Tools that accept only a debugging URL require your app to host a local WebSocket server that relays messages to `session`.

Additional browser-session notes:

- **Protecting your HTML UI:** By default, a browser session cannot attach to web views created with `kind: .browserUi` (`WebViewKind::BrowserUi`), preventing automation tools from accidentally driving your app's own toolbar or chrome. Pass `allowBrowserUI: true` (`allow_browser_ui = true`) when you intentionally want to automate your UI (such as in tests). This is a guardrail against mistakes, not a defense against a hostile caller.
- **Mapping tabs to CDP target IDs:** Read `tab.devToolsTargetID` (`tab.dev_tools_target_id()`) to get a tab's CDP target ID, and use `BrowserTab(devToolsTargetID:)` (`BrowserTab::from_dev_tools_target_id`) to look up the tab for a target ID.
- **Working with multiple Profiles:** `Target.createTarget` opens tabs in the most recently used Profile. To open a tab in a specific Profile, create it with Wren Runtime first and pass its `devToolsTargetID` to the tool.

### Chromium's remote debugging port

Do not ship a production app with `--remote-debugging-port` enabled. Any local process on the user's machine can connect to that port and read cookies and open pages without consent. Use it only during local development.

Users who want to allow remote debugging themselves can enable it at `chrome://inspect/#remote-debugging`, just like in Chrome, where Chromium prompts for approval on each incoming connection.

## Header reference

- [`WrenDevToolsProtocol.h`](../include/WrenDevToolsProtocol.h)
