# Extensions and native messaging

Chrome extensions work in Wren Runtime much as they do in Chrome: users can install extensions from the Chrome Web Store, your app can ship its own bundled or hidden internal extensions, and extensions can communicate directly with your app process over in-process native messaging.

## Installed extensions and toolbar actions

### Listing and managing installed extensions

Read a Profile's installed extensions with `try profile.extensions()` (enables `.extensions` notifications). It returns an `ExtensionList`: the `extensions` and the IDs of the pinned ones (`pinnedIds`), in toolbar order. Each `ExtensionInfo` has its `id`, `name`, and `state`: whether it is enabled and allowed in incognito, whether the user may change those, and whether its site access requests show (see `WrenExtensions.h`).

- Render an extension's icon with `profile.extensionIconPNG(id, points:scale:)`.
- Toggle or organize extensions:
  - `profile.setExtensionEnabled(id, enabled)`
  - `profile.setExtensionAllowedInIncognito(id, allowed)`
  - `profile.setExtensionShowsRequests(id, show)`
  - `profile.setExtensionPinned(id, pinned)`
  - `profile.moveExtension(id, to: index)`

### Toolbar action buttons and popups

Each normal Browser exposes the active tab's extension action buttons via `try browser.extensionActions()` (reported by `.extensionActions`):

- Each `ExtensionActionInfo` has the action's `id`, `name`, `tooltip`, `badge`, and `state`: whether it is enabled, pinned (or pinned by policy), its badge colors, and whether its popup is open or popped out.
- Render the action's current icon (which updates per tab) with `browser.extensionActionIconPNG(id, points:scale:)`.
- Handle user clicks:
  - Left click: `try browser.clickExtensionAction(id)` (runs the action or opens the extension's popup anchored at `extension:<id>`).
  - Right click: `try browser.showExtensionActionMenu(id)` (shows Chromium's extension context menu).
  - Extensions puzzle button: `try browser.showExtensionsMenu()` (asks `on_popover` with `.extensionsMenu` first).

Always register a bubble anchor named `extension:<id>` (or `BubbleAnchor.extensionAction(id)`) for every extension action, even unpinned ones (point unpinned actions to your extensions puzzle button), so extension popups and permission dialogs open in the right place. See [Toolbar, popovers, and prompts](toolbar-and-popovers.md#bubble-anchors).

## Shipping extensions with your app

You can bundle extensions inside your app and load them via `Startup.extensions`:

- **Bundled:** `.bundled` / `AppExtensionKind::Bundled`. A signed `.crx` package packed with `wren pack-extension` (see [The `wren` CLI](wren-cli.md#wren-pack-extension)). Users see it in `chrome://extensions` and can enable, disable, or configure incognito access after initial install. `enabledOnInstall` and `allowedInIncognitoOnInstall` control its initial state only when first installed in a Profile.
- **Internal:** `.internal` / `AppExtensionKind::Internal`. An unpacked extension directory shipped in your app resources. It is hidden from `chrome://extensions`, always enabled, and always allowed in incognito. Note: Chromium does not apply `declarativeNetRequest` static rule files for internal component extensions; use a `.bundled` `.crx` extension if you need `declarativeNetRequest`.

**Swift**

```swift
var startup = Startup(userDataDirectory: dataDir, keychain: .mock)
startup.extensions = [
    AppExtension(kind: .bundled, path: crxPath, enabledOnInstall: true, allowedInIncognitoOnInstall: false),
    AppExtension(kind: .internal, path: internalDirPath),
]
```

**Rust**

```rust
let mut startup = wren::Startup::new(data_dir, wren::Keychain::Mock);
startup.extensions = vec![
    wren::AppExtension::bundled(crx_path, true),
    wren::AppExtension::internal(internal_dir_path),
];
```

### Choosing which Profiles get each app extension

By default, every persistent and ephemeral Profile receives all `Startup.extensions`. To decide per Profile, implement `profileExtensions`:

**Swift**

```swift
delegate.profileExtensions = { request in
    // Skip an extension in ephemeral Profiles.
    if request.kind == .ephemeral {
        for i in request.extensions.indices {
            request.extensions[i].gets = false
        }
    }
}
```

**Rust**

```rust
// Inside `impl wren::App`:
fn profile_extensions(&self, request: &mut wren::ProfileExtensionsRequest) {
    if request.kind == wren::ProfileKind::Ephemeral {
        for ext in &mut request.extensions {
            ext.gets = false;
        }
    }
}
```

Remember: `profileExtensions` runs synchronously while the Profile is still loading (and may fire before `ready`). Modify `request.extensions` in place and make **no** Wren Runtime calls inside it.

## Manifest V2 policy

By default, Chromium enforces Manifest V3 (`Startup.manifestV2 = .none`). If your app needs Manifest V2 extensions to run:

- `.all` (`ManifestV2::All`): Allow all Manifest V2 extensions.
- `.listed` (`ManifestV2::Listed`): Allow only the 32-character extension IDs listed in `Startup.manifestV2IDs` (`Startup::manifest_v2_ids`). Find an extension's ID with `wren extension-id <path>`.

## In-process native messaging

Chrome extensions talk to native software via `chrome.runtime.connectNative(hostName)` and `chrome.runtime.sendNativeMessage(hostName, msg)`. Normally Chromium spawns an external executable from a manifest on disk. In Wren Runtime, you can handle named native messaging hosts **directly inside your app process**, with no child process and no manifest files on disk.

### 1. Declare hosts in `Startup`

Each `NativeHost` lists the host name (lowercase letters, digits, `.`, `_`; no leading/trailing or adjacent `.`) and the allowlist of 32-character extension IDs permitted to connect to it. The extension must also declare the `"nativeMessaging"` permission in its manifest.

**Swift**

```swift
startup.nativeHosts = [
    NativeHost(name: "com.example.mybrowser.helper", extensionIDs: ["abcdefghijklmnopqrstuvwxyzabcdef"])
]
```

**Rust**

```rust
startup.native_hosts = vec![
    wren::NativeHost::new(
        "com.example.mybrowser.helper",
        vec!["abcdefghijklmnopqrstuvwxyzabcdef".into()],
    )
];
```

### 2. Register the handler after `ready`

**Swift**

```swift
try WrenApp.setNativeHostHandler("com.example.mybrowser.helper") { port, event in
    switch event {
    case .opened:
        print("Connected from extension \(port.extensionID)")
    case .message(let json):
        try? port.send(#"{"ok":true,"echo":\#(json)}"#)
    case .closed:
        print("Port closed")
    }
}
```

**Rust**

```rust
mt.set_native_host_handler("com.example.mybrowser.helper", Some(Box::new(|port, event| {
    match event {
        wren::NativePortEvent::Opened => {
            println!("Connected from extension {}", port.extension_id());
        }
        wren::NativePortEvent::Message(json) => {
            let reply = format!(r#"{{"ok":true,"echo":{json}}}"#);
            let _ = port.send(&reply);
        }
        wren::NativePortEvent::Closed => {
            println!("Port closed");
        }
    }
})))?;
```

Important details:

- `sendNativeMessage` opens a port, delivers one `.message` event, and closes the port automatically after your first `port.send(...)`.
- `port.profile` returns the extension's persistent or ephemeral Profile (an extension running in incognito reports its original Profile).
- Size limits match Chrome: up to 64 MiB from extension to app, and up to 1 MiB of valid JSON from app to extension.
- Handlers run on the main thread from the event loop, so you can call any Wren Runtime API inside them.
- Treat incoming JSON as untrusted input.
- Any host name _not_ listed in `Startup.nativeHosts` falls back to Chromium's normal on-disk native messaging host lookup.

### Mapping extension tab IDs to Wren Runtime tabs

Chrome extensions identify tabs using `chrome.tabs.Tab.id`, which is a different number from Wren Runtime's `BrowserTab` ID. Include the extension's `tabId` in the native message and look up the matching `BrowserTab` when the message arrives.

Because content scripts cannot open native ports directly, forward the message through the extension's service worker, which receives the source tab as `sender.tab`:

```js
chrome.runtime.onMessage.addListener((message, sender) => {
  chrome.runtime.sendNativeMessage("com.example.mybrowser.helper", {
    tabId: sender.tab?.id,
  });
});
```

**Swift**

```swift
func tab(fromExtension tabID: Int, on port: NativePort) -> BrowserTab? {
    guard let tab = BrowserTab(extensionTabID: tabID),
        let profile = tab.browser?.profile, profile == port.profile
    else { return nil }
    return tab
}
```

**Rust**

```rust
fn tab_from_extension(
    mt: wren::MainThread,
    tab_id: i32,
    port: &wren::NativePort,
) -> Option<wren::BrowserTab> {
    let tab = wren::BrowserTab::from_extension_tab_id(mt, tab_id)?;
    (tab.browser()?.profile() == port.profile()).then_some(tab)
}
```

- **Verify the Profile:** The lookup searches across all open Profiles, so always check that the resolved tab belongs to `port.profile`. Because `port.profile` is never an off-the-record Profile, checking `profile == port.profile` also rejects incognito tabs; if your extension supports incognito mode, compare `profile.original ?? profile` instead.
- **Reverse lookup:** Read `tab.extensionTabID` (`tab.extension_tab_id()` in Rust) when sending a tab ID from your app back to an extension.
- **Do not cache the mapping:** Discarding a tab can change its extension tab ID, and moving a popup tab into a normal Browser assigns a new `BrowserTab` ID.
- **Window IDs:** `browser.id` already matches the `windowId` reported to extensions.

## Header reference

- [`WrenExtensions.h`](../include/WrenExtensions.h)
