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

- **macOS:** FairPlay Streaming on macOS 14.4 or later (H.264, HEVC Main and Main 10 with HDR metadata, Dolby Vision profiles 5 and 8, hardware-decoded AV1 on Macs that support it, AAC, AC-3, E-AC-3 / Dolby Atmos, and HLS `SAMPLE-AES` MPEG-TS and packed AAC). An Intel app that opts in to running under Rosetta on Apple silicon offers no FairPlay there, because macOS makes no FairPlay license requests for translated apps.
- **Windows:** PlayReady on x64, at both of its security levels: software-secure (SL2000) on Windows 10 2004 or later, and hardware-secure (SL3000) on Windows 11 with a GPU that supports hardware-secure decryption, including platform AC-3 and E-AC-3 audio decoding. Dolby Vision is offered only at the hardware-secure level, and licenses are temporary at both (no `persistent-license` sessions).

On older OS versions or hardware that does not support these capabilities, pages are not offered DRM and fall back to unprotected playback if the site provides it.

### Things to know

- **Experimental:** This option may change or behave differently in future releases before v1.0.
- **No Widevine:** Wren Runtime does not ship Widevine. On macOS, some streaming sites check the browser's user agent before offering FairPlay and expect Safari; see [User agent rules](windows-and-tabs.md#user-agent) if you need to configure per-site user agents, and note that some sites also check for Safari-specific behavior beyond the user agent string.
- **Screen capture:** Protected video frames are blanked during screen sharing and cannot be captured with tab screenshots or `<wren-view>.capture()`.

## Passkeys and Sign in with Apple (macOS)

Both need the `com.apple.developer.web-browser.public-key-credential` entitlement, which Apple grants to web browsers on request ([Apple's request form](https://developer.apple.com/contact/request/macos-browsers-passkeys/), for organization accounts). It is a restricted entitlement, so your app needs a provisioning profile that grants it and a real signing identity; see [Provisioning profiles](wren-cli.md#provisioning-profiles). An ad hoc build leaves the entitlement out, and macOS kills an ad hoc app that carries it.

### Passkeys in iCloud Keychain

With the entitlement, pages' passkeys are saved to and read from iCloud Keychain (the Passwords app) through macOS's own sheets, which open over your app's window, as in Safari and Chrome. There is nothing to turn on: without the entitlement, Chromium offers only its own passkey options, such as a phone or a security key.

### Sign in with Apple (experimental)

When a page starts Sign in with Apple, macOS's own Sign in with Apple sheet can open over your app's window, as in Safari, in place of Apple's sign-in page. The user approves with Touch ID or their password, and the page gets Apple's answer as it would from Apple's page. It is off by default:

**Swift**

```swift
startup.signInWithApple = true
```

**Rust**

```rust
startup.sign_in_with_apple = true;
```

It is experimental: a macOS release may change how the sheet works. If it stops working, or your app lacks the entitlement, pages use Apple's sign-in page as before.

While the sheet is open, the tab's state reports it, so your app can show its own effect over the tab, such as dimming the page. A `.signInWithApple` (`TabFields::SIGN_IN_WITH_APPLE`) change comes when the sheet opens and again when it ends:

**Swift**

```swift
if change.tabFields.contains(.signInWithApple), let state = try? change.tab?.state() {
    let signingIn = state.signInWithApple == .signingIn
    // When the sheet has ended, state.signInWithAppleResult says how:
    // .approved, .cancelled or .failed.
}
```

**Rust**

```rust
if change.tab_fields.contains(TabFields::SIGN_IN_WITH_APPLE) {
    if let Some(Ok(state)) = change.tab.map(|tab| tab.state()) {
        let signing_in = state.sign_in_with_apple == SignInWithApple::SigningIn;
        // When the sheet has ended, state.sign_in_with_apple_result says how:
        // Approved, Cancelled or Failed.
    }
}
```

- **Approved** means Apple approved and its answer went to the page. Whether the site then signs the user in is up to the site.
- **Cancelled** leaves the page where it was, as in Safari. In Apple's sign-in frame (see below), the frame shows Apple's sign-in form instead. Closing the tab while the sheet is open also cancels it.
- **Failed** sends the page on to Apple's sign-in page.

The sheet opens when a tab's page goes to Apple's sign-in page, or, as in Safari, when a page on one of Apple's own sites (such as iCloud.com) shows Apple's sign-in in an iframe. An iframe on any other site always gets Apple's sign-in page. A site that opens Apple's sign-in in a popup reports it on the popup's tab. A page in a background tab waits, and the sheet opens when its tab is shown. If a script or an extension stops the page or sends it elsewhere while the sheet is open, the sheet stays, as in Safari, and approving still signs the page in.

## Channel, Google API key, and Chromium switches

- `channel`: Sets the Chrome release channel reported to extensions and WebUI (`.unknown`, `.canary`, `.dev`, `.beta`, `.stable`). Defaults to `.unknown`, which enables dev/canary extension APIs just like unbranded Chromium builds. Ship production browsers with `.stable` unless you intentionally want unstable extension APIs exposed.
- `googleAPIKey`: Optional Google API key used for Safe Browsing list lookups under your own Google terms. Wren Runtime releases ship without embedded Google API keys.
- `chromiumSwitches`: Extra Chromium command-line flags, each starting with `--` (for example `--remote-debugging-port=9222`). Wren Runtime rejects switches that conflict with explicit `Startup` fields (including `--user-agent`, `--user-data-dir`, and keychain switches). Chromium switches are not part of Wren Runtime's API contract and can change between Chromium versions.

Other startup fields are covered in their dedicated guides:

- `menu`: [Menus, commands, keyboard, and clipboard](menus-and-keyboard.md)
- `schemes`: [Custom URL schemes](custom-schemes.md)
- `extensions`, `manifestV2`, `manifestV2IDs`, `nativeHosts`: [Extensions and native messaging](extensions-and-native-messaging.md)
- `userAgent`: [Windows and tabs](windows-and-tabs.md#user-agent)

## Receiving URLs and Dock clicks

- `openURLs`: Called when the OS asks your app to open one or more URLs or files (Apple Events, Handoff, file double-clicks on macOS; on Windows, the URLs and files the app is launched with, whether it was running or not, after `ready`). On macOS, `request.source` indicates where the request came from (`app`, `handoff`, `file`, `unknown`), and `appID`, `appName`, and `appPath` identify the calling app when available. Make sure you also declare `urlSchemes` and `documentTypes` in `wren-app.json` (see [The `wren` CLI](wren-cli.md#url-schemes-and-file-types)).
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
