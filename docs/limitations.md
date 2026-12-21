# Limitations and platform support

Wren Runtime exposes most of Chromium's browser engine, but several areas are either not supported yet or differ by platform. Check this list before planning features around them.

## Platform support

- **macOS:** Releases run on **macOS 13 or later**, with a package for Apple silicon (`mac-arm64`) and one for Intel (`mac-x64`). An app is built for one or the other; `wren` makes no universal app holding both.
- **Windows:** Releases run on **Windows 10 or later on x64** (`windows-x64`), with the Rust SDK and the C API. Windows on Arm is not supported.
- **Linux:** Not supported.

### Intel Mac differences

The Intel package has every feature the Apple silicon one has, except what needs Apple silicon's hardware:

- **AV1 under FairPlay:** Needs hardware AV1 decoding, which no Intel Mac has.
- **FairPlay under Rosetta:** An Intel app that opts in to running under Rosetta (see [The `wren` CLI](wren-cli.md#shipping-notes)) offers no FairPlay there, because macOS makes no FairPlay license requests for translated apps. Ship the `mac-arm64` build for Apple silicon.

### Windows differences (API reference)

When building against the Windows C API or Rust SDK:

- **No Swift SDK:** The Swift SDK is AppKit-based and macOS-only.
- **DLL entry point:** Windows apps compile as a DLL exporting `WrenAppMain` (`wren::app_main!` in Rust), loaded by Wren Runtime's host executable, which `wren bundle` names and stamps for the app.
- **No installer:** `wren bundle` makes an app folder; installers are yours, with the sandbox's read access they must grant outside Program Files ([The `wren` CLI](wren-cli.md#installers-and-the-sandboxs-read-access)) and the registration they write ([Registering with Windows](wren-cli.md#registering-with-windows)).
- **Views and coordinates:** Native views are child `HWND`s (`SetParent` / `SetWindowPos`). Screen coordinates are physical pixels of the virtual screen; view-local coordinates are device-independent pixels.
- **No main menu bar:** Shortcuts still work, and `Wren_SetDockMenu` populates the taskbar Jump List.
- **No Liquid Glass:** `canDrawGlass` is always `false`; pages render their CSS fallback.
- **No Warn Before Quitting or Dock reopen:** `quitPrompt` and `reopen` never run, and `setQuitWarning` returns `.notAllowed`.
- **URL launch source:** `openURLs` always reports `.unknown` for `source`.
- **Keychain:** Both `.system` and `.mock` use Chromium's Windows-protected key; `keychainName` is ignored.
- **DRM:** PlayReady's software-secure level (SL2000) needs Windows 10 2004 or later on x64, and its hardware-secure level (SL3000) needs Windows 11 with a GPU that supports hardware-secure decryption. The software level has been checked on Windows 11 only.

## DRM

- **No Widevine:** Wren Runtime does not ship Widevine. Enabling `Startup.drm` (experimental) enables FairPlay Streaming on macOS 14.4+ and PlayReady on Windows x64.
- **PlayReady sessions and Dolby Vision:** PlayReady offers temporary license sessions only, not `persistent-license` ones, at either security level, and offers Dolby Vision only at the hardware-secure level (SL3000).
- **Protected video capture:** Protected DRM frames are blanked during screen sharing and in tab screenshots / `<wren-view>.capture()`.

## Google API keys and services

Wren Runtime releases ship without Google API keys, so features that depend on Google cloud services (such as Google Translate and online Safe Browsing download checks) do not function unless you configure your own `Startup.googleAPIKey` (for Safe Browsing).

## Re-opening a Profile immediately after releasing it

When you release the last reference to a Profile that has no open Browsers, Chromium begins closing its files asynchronously. Immediately calling `openProfile` for the same Profile can produce a Profile whose pages fail to load while the old files are still closing. Keep a strong reference to any Profile you expect to reuse soon, and release it only when you are done with it.

## Passkeys

Passkeys use iCloud Keychain only in an app signed with Apple's browser passkey entitlement ([Passkeys and Sign in with Apple](startup-and-configuration.md#passkeys-and-sign-in-with-apple-macos)). Chromium's own Touch ID passkeys, kept in the Chromium profile rather than iCloud Keychain, are not available, and neither is Touch ID for Secure Payment Confirmation or for confirming a saved card.

## Chrome UI surfaces not exposed

Most of Chrome's browser state is exposed as data and actions, but these specific Chrome features are not available:

- Address-bar icons for Cookie Controls, File System Access, and Memory Saver.
- Chrome-drawn side overlays for Google Lens results, About This Site, and Merchant Trust.
- Reading Mode's full-page overlay (its side panel works).
- Google Lens overlay and "Search This Tab" (image search opens Lens in a tab).
- In-product help tooltips.
- Moving focus between browser panes with F6.
- Touch Bar items for credit card autofill fields.
- Chrome menu items for Name Window, the People menu, and File > Share.

## Installed web apps (PWAs)

Installing and launching web apps is disabled in every Profile (matching Chrome's `WebAppInstallByUserEnabled = false` policy).

## Custom URL schemes

- Custom schemes do not yet support request bodies, streaming responses, HTTP redirects, or CORS headers.
- Starting in Chromium 159, pages on custom schemes do not receive HTML `<datalist>` or form autocomplete popups (Chromium restricts those to `http`, `https`, `data`, and `about`).

## Web views

- `WebView` does not yet expose the page's current URL or title (use `wren.invoke` from the page if your native code needs them).

## Extensions

- Internal app extensions (`AppExtensionKind.internal`) do not apply `declarativeNetRequest` static rule files (Chromium ignores them for component extensions). Use a `.bundled` `.crx` extension when you need `declarativeNetRequest`.

## Packaging (`wren` CLI)

- `wren bundle` produces a signed `.app` bundle on macOS and an app folder on Windows (signed when given an identity or a signing command), not a `.dmg` disk image or an installer.
- On macOS, launching a bundled app creates an empty `~/Library/Application Support/<name>` directory even when `Startup.userDataDirectory` points elsewhere.
