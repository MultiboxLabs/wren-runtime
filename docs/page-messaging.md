# Page and app messaging

Web views created with `messages: true` expose a global `wren` object in JavaScript before the page's first script runs. It provides a lightweight JSON request/response and event channel between your HTML UI and your native Swift, Rust, or C code, plus one built-in helper for dropped file paths.

## Trust boundary

`wren` is injected **only** into pages served from your custom URL schemes (declared in `Startup.schemes`) or from an origin listed in `trustedOrigins`. On any other page (including `http`/`https` websites or extensions), `typeof wren === "undefined"`.

Wren Runtime defines the transport only; every message name and payload schema belongs to your app. Always treat incoming payloads from pages as untrusted input and validate them in your native handlers.

## Calling from the page to the app (`wren.invoke`)

In JavaScript, call `wren.invoke(name, value?)` and `await` the returned `Promise`:

```ts
interface TabSummary {
  id: number;
  title: string;
  url: string;
  active: boolean;
}

const tabs = await wren.invoke<TabSummary[]>("listTabs", { browserId });
await wren.invoke("navigate", { tabId, url: "https://example.com" });
```

### Handling calls in Swift

Use `webView.handle(_:_:)` for typed `Codable` async handlers (runs on `@MainActor`; throwing rejects the page's promise), or `webView.setCallHandler(_:)` for a catch-all raw JSON handler:

```swift
struct NavigateArgs: Decodable {
    let tabId: Int32
    let url: String
}

try ui.handle("navigate") { (args: NavigateArgs) async throws in
    guard let tab = BrowserTab(args.tabId) else {
        throw WrenError.tabUnavailable
    }
    try tab.navigate(to: args.url)
}
```

### Handling calls in Rust

Register a call handler with `ui.set_call_handler(...)`. Read `call.name()`, and its argument with `call.json()` (the JSON text) or `call.value::<T>()` (decoded with serde). Answer immediately or later with `call.answer(...)`, `call.answer_json(...)` or `call.fail(...)`:

```rust
ui.set_call_handler(Some(Box::new(move |call| {
    match call.name().as_str() {
        "ping" => {
            let _ = call.answer_json(Some(r#"{"ok":true}"#));
        }
        other => {
            let _ = call.fail(&format!("Unknown call: {other}"));
        }
    }
})))?;
```

### Call lifetimes

- Every `PageCall` must be answered (`answer` or `fail`) once, either immediately or asynchronously later.
- If the page reloads, navigates away, or closes before you answer, the call ends automatically: the page's promise never settles, and calling `answer`/`fail` later returns `.closed` (safe to ignore).
- If no handler is registered for a name, `wren.invoke` rejects immediately with an `Error`.

## Pushing events from the app to the page (`wren.on`)

Subscribe in JavaScript (`wren.on` returns an unsubscribe function):

```ts
const stop = wren.on<{ browserId: number; tabs: TabSummary[] }>(
  "tabsChanged",
  (payload) => {
    renderTabStrip(payload.tabs);
  },
);
```

Send from native code whenever state changes:

**Swift**

```swift
try? ui.send("tabsChanged", TabsPayload(browserId: browser.id, tabs: summaries))
```

**Rust**

```rust
let _ = ui.send("tabsChanged", &payload);
```

- Messages are **not queued** before the page is ready: calling `send` while the web view is still loading, crashed, or on an untrusted origin returns `.closed`.
- A common pattern is for the page to call an initial `await wren.invoke("init")` on boot to pull the current snapshot; once that first call arrives, the app knows the page's `wren.on` listeners are active and can push subsequent deltas.

## Getting disk paths for dropped files (`wren.pathForFile`)

When a user drags files from Finder or File Explorer onto your web view, standard web `File` objects hide their absolute path on disk. `wren.pathForFile(file)` returns the native filesystem path for user-dropped files, with no native handler needed:

```ts
dropZone.addEventListener("drop", (event) => {
  event.preventDefault();
  for (const file of event.dataTransfer?.files ?? []) {
    const path = wren.pathForFile(file); // e.g. "/Users/alice/Downloads/photo.png"
    if (path) {
      wren.invoke("openLocalFile", { path });
    }
  }
});
```

`wren.pathForFile` returns `null` for any `File` or `Blob` that was created in JavaScript or fetched over the network rather than provided by the user.

## Comparing with extensions

`wren` is only for your app's own `WebView` UI. To communicate between Chrome extensions and your native app code, use [in-process native messaging](extensions-and-native-messaging.md#in-process-native-messaging) instead.

## Header reference

- [`WrenWebView.h`](../include/WrenWebView.h)
- `page/wren.d.ts` (included in every Wren Runtime release)
