# Startup and configuration

Everything Wren Runtime needs before Chromium initializes is passed in `Startup` to `WrenApp.run` (Swift), `wren::run` (Rust), or `Wren_Main` (C). If any field is invalid, `run` prints the reason to stderr and returns `.invalidStartup` (`ExitStatus::InvalidStartup`).

## Data directory and keychain

Every app must provide `userDataDirectory` (an absolute path) and `keychain`:

**Swift**

```swift
var startup = Startup(
    userDataDirectory: dataDir,
    keychain: .system
)
startup.keychainName = "My Browser"
startup.startupProfileName = "Personal"
```

**Rust**

```rust
let mut startup = wren::Startup::new(data_dir, wren::Keychain::System);
startup.keychain_name = Some("My Browser".into());
startup.startup_profile_name = Some("Personal".into());
```

- `userDataDirectory`: Absolute path where Chromium stores Profiles, cache, preferences, and Local State. Only one running process may use a given directory at a time.
- `startupProfileName`: Optional display name for the initial Profile if Chromium creates it during this launch (such as first run). It never renames an existing Profile.
- `keychain` and `keychainName`: Controls how Chromium encrypts cookies, saved passwords, and payment data on macOS:
  - `.mock` (`Keychain::Mock`): Keeps an ephemeral encryption key in memory. Use this during local development and automated tests with ad hoc code signing so macOS does not prompt for Keychain access after every rebuild.
  - `.system` (`Keychain::System`): Stores the encryption key in the macOS Keychain under `"<keychainName> Safe Storage"`. Required for shipped apps. Choose a `keychainName` you will never change; data encrypted under `.mock` or a different `keychainName` cannot be decrypted later.
  - On Windows, Chromium always uses its OS-protected encryption key and `keychainName` is unused.

## Branding Chromium's built-in UI

Without branding fields, Chromium's Settings, About page (`chrome://settings/help`), `chrome://version`, permission prompts, and built-in dialogs display "Chromium" and Chromium's logo. Set these fields before shipping:

**Swift**

```swift
startup.productName = "My Browser"
startup.appVersion = "1.2.0"
startup.companyName = "Example Ltd."
startup.copyright = "Copyright 2026 Example Ltd."
startup.helpURL = "https://example.com/help"
startup.productIconPNG = try Data(contentsOf: iconURL)
startup.productIconDarkPNG = try Data(contentsOf: iconDarkURL)
startup.productIconSVG = try Data(contentsOf: iconSVGURL)
startup.productIconDarkSVG = try Data(contentsOf: iconDarkSVGURL)
```

**Rust**

```rust
startup.product_name = Some("My Browser".into());
startup.app_version = Some("1.2.0".into());
startup.company_name = Some("Example Ltd.".into());
startup.copyright = Some("Copyright 2026 Example Ltd.".into());
startup.help_url = Some("https://example.com/help".into());
startup.product_icon_png = Some(std::fs::read(&icon_path)?);
startup.product_icon_dark_png = Some(std::fs::read(&icon_dark_path)?);
startup.product_icon_svg = Some(std::fs::read(&icon_svg_path)?);
startup.product_icon_dark_svg = Some(std::fs::read(&icon_dark_path_svg)?);
```

- `productIconPNG`: Square PNG, 256 to 4096 pixels wide. Used in Settings, About, `chrome://version`, and dialogs. Also serves as the fallback for any optional variant left `nil`/`None`.
- `productIconDarkPNG`, `productIconSVG`, `productIconDarkSVG`: Optional variants for dark mode and vector surfaces (profile picker, first-run pages, WebUI toolbars). All require `productIconPNG` to be set.
- `appVersion`: Displayed in Settings > About as `Version 1.2.0 (Official Build, Chromium <version>)`.
- `helpURL`: Must be an `https://` URL. When set, Settings > About shows a "Get help" link pointing to it; when omitted, the row is hidden.

To give Chromium's own dialogs and popovers the platform's look rather than Chromium's, set `dialogLook` (`dialog_look`); see [Toolbar, popovers, and prompts](toolbar-and-popovers.md#the-look-of-chromiums-dialogs-and-popovers). To do the same for a video's Picture-in-Picture window, set `pictureInPictureLook` (`picture_in_picture_look`); see [Windows and tabs](windows-and-tabs.md#the-look-of-a-videos-picture-in-picture-window).

## DRM playback (experimental)

DRM (Digital Rights Management) is how streaming services such as Netflix, Apple TV+, Disney+, and Spotify protect licensed audio and video. Without DRM enabled, those sites either refuse to play protected media or fall back to lower-quality unprotected streams.

DRM is off by default. Set `drm` to `true` in your startup configuration to enable playback using the operating system's native DRM:

**Swift**

```swift
var startup = Startup(userDataDirectory: dataDir, keychain: .mock)
startup.drm = true
```

**Rust**

```rust
let mut startup = wren::Startup::new(data_dir, wren::Keychain::Mock);
startup.drm = true;
```

What `drm` enables depends on the platform:

- **macOS:** FairPlay Streaming on macOS 14.4 or later (H.264, HEVC Main and Main 10 with HDR metadata, Dolby Vision profiles 5 and 8, hardware-decoded AV1 on Macs that support it, AAC, AC-3, E-AC-3 / Dolby Atmos, and HLS `SAMPLE-AES` MPEG-TS and packed AAC).
- **Windows:** PlayReady on x64 at both security levels: software-secure (SL2000) on Windows 10 2004 or later, and hardware-secure (SL3000) on Windows 11 with a GPU that supports hardware-secure decryption, including platform AC-3 and E-AC-3 audio decoding. Dolby Vision is offered only at the hardware-secure level, and both levels support temporary license sessions only (no `persistent-license` sessions).

On older OS versions or hardware that does not support these capabilities, pages are not offered DRM and fall back to unprotected playback if the site provides it.

### Things to know

- **Experimental:** This option may change or behave differently in future releases before v1.0.
- **No Widevine:** Wren Runtime does not ship Widevine. On macOS, some streaming sites check the browser's user agent before offering FairPlay and expect Safari; see [User agent rules](windows-and-tabs.md#user-agent) if you need to configure per-site user agents, and note that some sites also check for Safari-specific behavior beyond the user agent string.
- **Screen capture:** Protected video frames are blanked during screen sharing and cannot be captured with tab screenshots or `<wren-view>.capture()`.

## Passkeys and Sign in with Apple (macOS)

Both features require Apple's restricted `com.apple.developer.web-browser.public-key-credential` entitlement, which Apple grants to browser developers upon request ([Apple's request form](https://developer.apple.com/contact/request/macos-browsers-passkeys/), available to organization accounts). Because it is a restricted entitlement, your app must be signed with a Developer ID certificate and a matching provisioning profile; see [Provisioning profiles](wren-cli.md#provisioning-profiles). Ad hoc builds strip this entitlement automatically because macOS terminates ad hoc apps that claim it.

### Passkeys in iCloud Keychain

No `Startup` flag is required. When your app carries the entitlement, websites save and read passkeys through iCloud Keychain (the Passwords app) using native macOS sheets over your window, matching Safari and Chrome. Without the entitlement, Chromium falls back to its built-in passkey options such as a phone or hardware security key.

### Sign in with Apple (experimental)

When a website initiates Sign in with Apple, Wren Runtime can present macOS's native Sign in with Apple sheet over your window instead of loading Apple's web login page, just like Safari. The user authenticates with Touch ID or their password, and the site receives Apple's response directly. This feature is off by default:

**Swift**

```swift
startup.signInWithApple = true
```

**Rust**

```rust
startup.sign_in_with_apple = true;
```

This option is experimental, as future macOS releases may change how the native sheet behaves. If the sheet is unavailable or your app lacks the entitlement, pages fall back to Apple's standard web sign-in page.

While the sheet is open, tab state tracks its lifecycle so your app can dim or decorate the tab. Wren Runtime emits a `.tab` change with `.signInWithApple` (`TabFields::SIGN_IN_WITH_APPLE`) when the sheet opens and again when it closes:

**Swift**

```swift
if change.tabFields.contains(.signInWithApple), let state = try? change.tab?.state() {
    let signingIn = state.signInWithApple == .signingIn
    // After the sheet closes, state.signInWithAppleResult reports .approved, .cancelled, or .failed.
}
```

**Rust**

```rust
if change.tab_fields.contains(TabFields::SIGN_IN_WITH_APPLE) {
    if let Some(Ok(state)) = change.tab.map(|tab| tab.state()) {
        let signing_in = state.sign_in_with_apple == SignInWithApple::SigningIn;
        // After the sheet closes, state.sign_in_with_apple_result reports Approved, Cancelled, or Failed.
    }
}
```

- **Approved:** Apple authorized the sign-in and delivered the response to the page. Completing the sign-in from there is up to the website.
- **Cancelled:** The page remains where it was, matching Safari (inside Apple's sign-in iframe on Apple-owned sites, the frame falls back to Apple's web form). Closing the tab while the sheet is open also cancels it.
- **Failed:** The tab proceeds to Apple's web sign-in page instead.

The native sheet triggers on top-level navigations to Apple's sign-in page, and on Apple-owned sites (such as iCloud.com) that embed Apple sign-in in an iframe. Third-party iframes always use Apple's web sign-in page. If a site launches Sign in with Apple inside a popup window, the state reports on the popup's tab. If a background tab triggers Sign in with Apple, the sheet waits until that tab becomes visible. If a script or extension stops or redirects the page while the sheet is already open, the sheet remains open (matching Safari) and approving still completes the sign-in.

## Channel, Google API key, and Chromium switches

- `channel`: Sets the Chrome release channel reported to extensions and WebUI (`.unknown`, `.canary`, `.dev`, `.beta`, `.stable`). Defaults to `.unknown`, which enables dev/canary extension APIs just like unbranded Chromium builds. Ship production browsers with `.stable` unless you intentionally want unstable extension APIs exposed.
- `googleAPIKey`: Optional Google API key used for Safe Browsing list lookups under your own Google terms. Wren Runtime releases ship without embedded Google API keys.
- `chromiumSwitches`: Extra Chromium command-line flags, each starting with `--` (for example `--remote-debugging-port=9222`). Wren Runtime rejects switches that conflict with explicit `Startup` fields (including `--user-agent`, `--user-data-dir`, and keychain switches). Chromium switches are not part of Wren Runtime's API contract and can change between Chromium versions. Don't ship `--remote-debugging-port`: any program on the computer can use the port ([DevTools Protocol](devtools-protocol.md#chromiums-remote-debugging-port)).

Other startup fields are covered in their dedicated guides:

- `menu`: [Menus, commands, keyboard, and clipboard](menus-and-keyboard.md)
- `schemes`: [Custom URL schemes](custom-schemes.md)
- `extensions`, `manifestV2`, `manifestV2IDs`, `nativeHosts`: [Extensions and native messaging](extensions-and-native-messaging.md)
- `userAgent`: [Windows and tabs](windows-and-tabs.md#user-agent)

## Receiving URLs and Dock clicks

- `openURLs`: Called when the OS asks your app to open one or more URLs or files. On macOS, these arrive via Apple Events, Handoff, or file double-clicks, with `request.source` (`app`, `handoff`, `file`, `unknown`) and `appID`, `appName`, and `appPath` populated when available. On Windows, any URLs or file paths passed on launch (for both the initial launch after `ready` and secondary launches forwarded to the running instance) arrive here. Declare the URL schemes and file types your app accepts in `wren-app.json` (`urlSchemes` and `documentTypes`; see [The `wren` CLI](wren-cli.md#url-schemes-and-file-types)).
- `reopen`: macOS only. Called when the user clicks the Dock icon while the app is running, passing `hasVisibleWindows`. If `false`, bring a window forward or create a new one.

## Default browser

Check or request default-browser status asynchronously:

**Swift**

```swift
WrenApp.defaultBrowserState { result in
    if case .success(let info) = result, info.state != .yes, info.canSet {
        WrenApp.setDefaultBrowser { _ in }
    }
}
```

**Rust**

```rust
mt.default_browser_state(move |result| {
    if let Ok(info) = result {
        if info.state != wren::DefaultBrowser::Yes && info.can_set {
            mt.set_default_browser(|_| {});
        }
    }
});
```

After your first `defaultBrowserState` call, Wren Runtime re-checks whenever the app becomes active and emits `.defaultBrowser` (`ChangeKind::DefaultBrowser`) if the status changed. On macOS, `setDefaultBrowser` shows the system confirmation dialog; on Windows, it opens Windows Default Apps settings.

## Quitting, Warn Before Quitting, and relaunching

- `WrenApp.quit()` / `mt.quit()`: Requests an orderly shutdown. Pages with `beforeunload` handlers or active downloads can cancel the quit. Calling `quit()` directly never triggers Warn Before Quitting.
- **Warn Before Quitting (macOS):** When enabled (Chrome's default), pressing ⌘Q on the Quit menu item shows "Hold ⌘Q to Quit". Read or toggle the setting with `WrenApp.quitWarning` / `WrenApp.setQuitWarning(_:)` (Rust: `mt.quit_warning()` / `mt.set_quit_warning(on)`), and observe `.quitWarning` changes. To draw your own quit confirmation UI, handle `quitPrompt` (`PopoverAnswer.app`) and call `prompt.answer(quit: true/false)`.
- `quitCommitted`: Runs once the quit can no longer be cancelled (after all `beforeunload` checks and download prompts succeed), immediately before the first `browserClosed`. Also runs on `SIGTERM`. If a window hosts multiple Browsers, hide the window here so the user does not see it empty one Browser at a time.
- `willQuit`: Runs once after `quitCommitted` and all `browserClosed` callbacks, right before `run` returns.
- `WrenApp.relaunch()` / `mt.relaunch()`: Quits and restarts the app, preserving session state (unless cancelled by `beforeunload` or downloads).

## App updates on Chromium's About page

Wren Runtime does not bundle an auto-updater. Instead, you pair your own updater (such as [Sparkle](https://sparkle-project.org) on macOS) with Chromium's built-in About page (`chrome://settings/help`) so update status and the "Relaunch" button appear right inside Settings:

1. Call `WrenApp.setUpdateState(...)` / `mt.set_update_state(...)` whenever your updater's status changes:
   - `.none` (hides the update section on About)
   - `.checking`
   - `.downloading` (with `progress` 0 to 100, or -1 if indeterminate)
   - `.ready` (with `version`, showing a Relaunch button on About)
   - `.upToDate`
   - `.failed` (with plain-text `message`)
2. Handle `updateCheckRequested` / `App::update_check`, which fires whenever the user opens About or clicks Check again (unless status is `.none`), and kick off your updater check.
3. When the user clicks Relaunch (or your app calls `relaunch()`), check `WrenApp.isRelaunching` / `mt.is_relaunching()` inside `quitCommitted`. If an update is ready to install, call `WrenApp.leaveRelaunchToApp()` / `mt.leave_relaunch_to_app()` so Chromium skips relaunching the old binary and lets your updater install and launch the new version.

## Runtime version information

Call `WrenApp.versionInfo` / `wren::version_info()` at any time (even before `run`) to inspect `wrenVersion`, `chromiumVersion`, `chromiumCommit`, and `patchRevision`. Use `WrenApp.apiVersion` and `WrenApp.frameworkAPIVersion` (Rust: `wren::API_VERSION` and `wren::framework_api_version()`) to check header vs. loaded framework versions.
