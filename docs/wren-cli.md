# The `wren` CLI

`wren` is a standalone command-line tool that installs Wren Runtime releases, packages your compiled app (a signed `.app` bundle on macOS, a signed app folder on Windows), notarizes builds with Apple, and packs Chrome `.crx` extensions. Every release ships it at `bin/wren` (`bin/wren.exe` on Windows), and any version of `wren` can install and bundle other releases.

```text
wren --version
wren install [--manifest PATH]
wren bundle --executable PATH --manifest PATH --output PATH [--framework PATH] [--identity NAME] [--template PATH] [--incremental]
wren bundle --dll PATH --manifest PATH --output PATH [--library PATH...] [--runtime PATH] [--identity CERT | --sign-command COMMAND] [--timestamp-url URL]
wren notarize PATH --keychain-profile NAME
wren notarize PATH --key FILE --key-id ID [--issuer UUID]
wren pack-extension FOLDER --key FILE [--new-key] --output PATH
wren extension-id PATH
wren help
```

For a step-by-step walkthrough using these commands, see [Getting started](getting-started.md).

## Installing `wren`

On macOS:

```sh
curl -fsSL https://wrenbrowser.com/runtime/cli/install.sh | sh
```

On Windows, in PowerShell:

```powershell
irm https://wrenbrowser.com/runtime/cli/install.ps1 | iex
```

The installer downloads the latest release's `wren` for this machine (Apple silicon or Windows x64) from `MultiboxLabs/wren-runtime`, verifies its checksum against `SHA256SUMS`, and places it in `~/.local/bin` on macOS or `%LOCALAPPDATA%\Programs\Wren` on Windows. Windows has releases from 0.8.0.

| Environment variable | Effect |
| --- | --- |
| `WREN_VERSION` | Install a specific release version (for example 0.9.0) instead of the latest |
| `WREN_INSTALL_DIR` | Install into a custom directory instead of the default |
| `WREN_RELEASES_URL` | Download releases from a custom mirror URL instead of GitHub |

## Release layout

Each release has a package per target, `wren-runtime-<version>-<target>`: `mac-arm64` for Apple silicon Macs and `windows-x64` for Windows on x64. Every package contains:

| Path | Contents |
| --- | --- |
| `wren-rust/` | Rust SDK (`wren` crate and `wren::sys` bindgen bindings) |
| `include/` | C API headers (`Wren.h` and subheaders) with Clang module map |
| `page/wren.d.ts` | TypeScript declarations for `wren`, `<wren-view>`, and scroll phases |
| `bin/wren` | The `wren` CLI binary (`bin/wren.exe` on Windows) |
| `docs/`, `README.md`, `AGENTS.md` | Guides and coding-agent reference |
| `samples/` | Native Swift (`wren-sample`) and HTML/Rust (`wren-web-sample`) sample browsers |
| `LICENSES/` | Open-source notices to ship with your app |
| `release.json` | Release version, Chromium version, API versions (matches `Wren_GetVersionInfo`), and the package's target |

A macOS package also holds:

| Path | Contents |
| --- | --- |
| `Wren Framework.framework` | Prebuilt Chromium framework with Wren Runtime (`wren bundle` embeds it in your app) |
| `wren-swift/` | Swift SDK (`Wren` package and `CWren` C module) |
| `app-template/` | Base `Info.plist` and Chromium localized strings used by `wren bundle` |

The Windows package holds instead:

| Path | Contents |
| --- | --- |
| `runtime/` | Chromium's executable, `chrome.dll`, and the files they load (`wren bundle` copies them into your app) |
| `lib/chrome.dll.lib` | The import library a Rust or C app's DLL links against |
| `bin/wren_stamp_app.exe` | Writes your app's name, version information, and icon into its executable (`wren bundle` runs it) |

## `wren install`

Run `wren install` in your project directory beside `wren-app.json`:

1. Reads the `"wren"` version from `wren-app.json` (for example `"0.9.0"`).
2. Downloads this machine's package of that release and verifies it against `SHA256SUMS`, if it is not cached locally yet.
3. Extracts it into `~/.wren/runtimes/<version>/<target>` (or `$WREN_RUNTIMES/<version>/<target>` if set, useful for CI caches; `%USERPROFILE%\.wren\runtimes` on Windows).
4. Links `.wren/runtime` in your project to that package (a symlink on macOS, a junction on Windows, which needs no Developer Mode) and ensures `.wren` is gitignored.

No GitHub login is required. If `GH_TOKEN`, `GITHUB_TOKEN`, or `gh` CLI authentication is available, `wren install` uses it to avoid GitHub's 60 requests/hour unauthenticated rate limit.

Point your build files at `.wren/runtime/wren-swift` (`Package.swift`), `.wren/runtime/wren-rust` (`Cargo.toml`), or `-I .wren/runtime/include -F .wren/runtime` (C/Objective-C; on Windows, `-I .wren/runtime/include` and `.wren/runtime/lib/chrome.dll.lib`). To switch releases, update `"wren"` in `wren-app.json` and run `wren install` again.

## `wren bundle`

On macOS, `wren bundle` builds a `.app` bundle from your executable. On Windows, it builds an app folder from your DLL (see [Bundling on Windows](#bundling-on-windows)).

Compiling with `swift build` or `cargo build` produces a bare executable, which cannot launch standalone because it loads `Wren Framework.framework` from `../Frameworks` and requires Chromium's helper apps and valid macOS code signatures. `wren bundle` assembles and signs the complete `.app`:

```sh
wren bundle \
  --executable .build/release/MyBrowser \
  --manifest wren-app.json \
  --output MyBrowser.app
```

| Flag | Description |
| --- | --- |
| `--executable PATH` | Compiled app binary (required) |
| `--manifest PATH` | Path to `wren-app.json` (required) |
| `--output PATH` | Destination `.app` path; replaced if it already exists (required) |
| `--framework PATH` | Custom `Wren Framework.framework` path (by default, resolved from `.wren/runtime` when `"wren"` is set in the manifest, or from the release containing `wren`) |
| `--identity NAME` | `codesign` signing identity (defaults to `-` for ad hoc signing) |
| `--template PATH` | Custom Chromium app template folder (defaults to the release's `app-template/`) |
| `--incremental` | Fast dev rebuild: reuses the existing bundle when only the executable or resources changed (ad hoc only) |

On success, `wren bundle` verifies the bundle with `codesign --verify --deep --strict` and prints `Bundled <path>`.

### Fast incremental bundles during development

Pass `--incremental` during local development to update the executable/resources and re-sign only the top-level app in under half a second (avoiding both a 2 to 3 second full copy and macOS's first-launch scan of brand-new bundles):

```sh
swift build && wren bundle --incremental \
  --executable .build/debug/MyBrowser \
  --manifest wren-app.json --output MyBrowser.app
```

`wren bundle --incremental` falls back to a full bundle automatically whenever the framework, template, manifest, icon, embedded frameworks, or `wren` binary changes. It caches lightweight bundle metadata in `~/Library/Caches/dev.multibox.wren-runtime.cli/bundles`. Using `--incremental` with a real `--identity` exits with status 2 so distribution builds are always created clean.

### The manifest (`wren-app.json`)

Relative paths in `wren-app.json` resolve from the manifest's directory:

```json
{
  "name": "MyBrowser",
  "displayName": "My Browser",
  "bundleId": "com.example.mybrowser",
  "version": "1.2.0",
  "build": "42",
  "icon": { "mac": "AppIcon.icon", "windows": "AppIcon.png" },
  "copyright": "Copyright 2026 Example Ltd.",
  "company": "Example Ltd.",
  "description": "A fast, private web browser.",
  "urlSchemes": [
    "mybrowser",
    { "name": "Web site URL", "schemes": ["http", "https"] }
  ],
  "documentTypes": [
    { "name": "HTML document", "types": ["public.html"] },
    { "name": "WebM video", "types": ["org.webmproject.webm"] }
  ],
  "importedTypes": [
    {
      "identifier": "org.webmproject.webm",
      "conformsTo": ["public.movie"],
      "description": "WebM video",
      "extensions": ["webm"],
      "mimeTypes": ["video/webm"]
    }
  ],
  "usageDescriptions": {
    "NSCameraUsageDescription": "My Browser lets sites you allow use the camera."
  },
  "resources": ["Extras"],
  "frameworks": ["Sparkle.framework"],
  "infoPlist": {
    "SUFeedURL": "https://example.com/appcast.xml"
  },
  "wren": "0.9.0"
}
```

| Field | Required | Description |
| --- | --- | --- |
| `name` | Yes | Executable name and `CFBundleName` (cannot end in `" Helper"` or `")"`) |
| `bundleId` | Yes | Reverse-DNS bundle ID (Chromium helper IDs derive from this). On Windows, it names the app's registry key and crash reports folder, and acts as the default AppUserModelID unless `appUserModelId` is set |
| `displayName` | No | User-visible app name (defaults to `name`) |
| `version` | No | `CFBundleShortVersionString` on macOS, product version on Windows (defaults to `"1.0"`) |
| `build` | No | `CFBundleVersion` on macOS, file version on Windows (defaults to `version`) |
| `icon` | No | App icon: a single path for all platforms, or `{ "mac": ..., "windows": ... }` (see [App icons](#app-icons)) |
| `copyright` | No | `NSHumanReadableCopyright` on macOS, copyright string on Windows |
| `company` | No | Windows only: company name in the executable's version info, and the parent folder for the app's registry key, crash reports, and policies |
| `description` | No | One-sentence app description shown in Windows Default Apps |
| `appUserModelId` | No | Windows only: custom AppUserModelID for installers whose shortcuts already use a specific ID (defaults to `bundleId`; up to 128 characters, no spaces) |
| `urlSchemes` | No | URL schemes the system can route to your app (see below) |
| `documentTypes` | No | File types your app can open (see below) |
| `importedTypes`, `exportedTypes` | No | Custom Uniform Type Identifier declarations (see below) |
| `usageDescriptions` | No | Custom macOS permission prompt strings (keys must end in `UsageDescription`) |
| `entitlements` | No | Override Chrome's default app entitlements (array of keys or key-value object) |
| `provisioningProfile` | No | `.provisionprofile` path for restricted Apple entitlements |
| `resources` | No | Files or folders copied into `Contents/Resources` on macOS, or beside the executable on Windows |
| `frameworks` | No | Extra frameworks (such as `Sparkle.framework`) copied into `Contents/Frameworks` and signed |
| `infoPlist` | No | Additional `Info.plist` keys (cannot override keys managed by other manifest fields) |
| `wren` | No | Wren Runtime release version used by `wren install` and `wren bundle` |

On Windows, `wren bundle` reads `name`, `displayName`, `bundleId`, `version`, `build`, `copyright`, `company`, `description`, `appUserModelId`, `icon`, `urlSchemes`, `documentTypes`, `importedTypes`, `exportedTypes`, `resources`, and `wren`; all other fields are macOS-only.

Windows registry and storage paths are keyed by `bundleId` and `name` so they stay stable if `displayName` changes:

- **Registry and crash reports:** Stored at `HKEY_CURRENT_USER\Software\<company>\<bundleId>` and `%LOCALAPPDATA%\<company>\<bundleId>\User Data` (omitting `<company>\` if `company` is unset). Separate release channels or side-by-side variants need distinct `bundleId` values, just like on macOS.
- **Enterprise policies:** Read from `SOFTWARE\Policies\<company>\<name>` in `HKEY_LOCAL_MACHINE` or `HKEY_CURRENT_USER`, giving administrators a stable policy path shared across channels (matching Chrome).
- **Taskbar grouping:** Every app window receives the app's AppUserModelID (`appUserModelId`, or `bundleId` by default). Set the same AppUserModelID on your installer's Start Menu and desktop shortcuts so Windows groups them under one taskbar icon and Jump List.

### URL schemes and file types

- `urlSchemes`: Strings are grouped into a single URL type named `<bundleId>.url`. Objects (`{ "name", "schemes" }`) create named URL types (browsers need `["http", "https"]` to be selectable as the default browser). Each scheme may appear once.
- `documentTypes`: Strings register a UTI as `"Viewer"`. Objects accept `{ "types", "name"?, "role"? }` where `role` is `"Viewer"` (default), `"Editor"`, `"Shell"`, or `"None"`. On Windows, file extensions come from matching `importedTypes`/`exportedTypes` entries or from `wren bundle`'s built-in table for common UTIs (`public.html`, `public.xhtml`, `com.adobe.pdf`, `public.svg-image`, `org.webmproject.webp`, `public.plain-text`, and common image, audio, and video types). `wren bundle` warns on unrecognized UTIs (which Windows will not associate with your app) and skips entries with role `"None"`.
- `importedTypes` / `exportedTypes`: Declare UTIs macOS does not know built-in (`{ "identifier", "conformsTo", "description"?, "extensions"?, "mimeTypes"? }`). A UTI cannot be both imported and exported.

### App icons

Set `icon` to a single path for all platforms, or to a per-platform object such as `{ "mac": "AppIcon.icon", "windows": "AppIcon.png" }`. Any platform omitted from the object keeps Chromium's default icon. Because Icon Composer `.icon` bundles are macOS-only, specifying a single `.icon` path leaves Windows with Chromium's icon (`wren bundle` prints a warning when that happens).

On macOS:

- **Icon Composer icons (macOS 26+):** An `.icon` file is compiled via Xcode's `actool` into an asset catalog supporting light, dark, clear, and tinted icon styles plus an `.icns` fallback for older macOS versions. Requires full Xcode 26+.
- **1024x1024 PNG:** Scaled into an `.icns` using built-in macOS tools (no Xcode app required).

In both cases, the icon is also applied to Chromium's Alerts helper so alert-style notifications show your app's icon. Compiled icons are cached (up to 16 entries) in `~/Library/Caches/dev.multibox.wren-runtime.cli/icons`.

On Windows, provide either a `.ico` file (embedded as-is) or a square PNG (scaled by `wren bundle` into standard Windows icon sizes from 8 to 256 pixels). The icon is stamped into your app's executable for File Explorer, the taskbar, Jump Lists, and Chromium-owned windows like Picture-in-Picture. Your own Win32 windows can reuse it by loading the executable's `IDR_MAINFRAME` icon via `LoadImageW`.

### Inside the bundle

`wren bundle` embeds `Wren Framework.framework` in `Contents/Frameworks/`, renames Chromium's child helper apps (`<name> Helper`, Renderer, GPU, Alerts, and their Aperitif variants) with your `bundleId`, strips Chromium's default URL/document claims from `Info.plist`, replaces `"Chromium"` with your `displayName` across Chromium's localized permission strings, and preserves `WrenHelperName` (do not remove that key).

### Signing and restricted entitlements

`wren bundle` signs nested binaries, helpers, frameworks, and the app from the inside out with Hardened Runtime enabled:

| Property | Ad hoc (`-`, default) | Developer ID |
| --- | --- | --- |
| Hardened Runtime | On | On |
| Library Validation | Off (adds `disable-library-validation` and `get-task-allow`) | On (except Renderer/GPU helpers) |
| Renderer & GPU helpers | `allow-jit` | `allow-jit` |
| Apple timestamp | None | Required (needs network) |
| Runs on | Local Mac only | Any Mac once notarized |

By default, the app receives Chrome's standard device entitlements (camera, microphone, Bluetooth, printing, USB, location, photo library) so macOS can prompt the user when sites ask. Setting `entitlements` in `wren-app.json` replaces those on the main app (helpers keep theirs).

Because ad hoc signatures change on every build, use `keychain: .mock` during development and `keychain: .system` with a fixed `keychainName` for Developer ID builds (see [Data directory and keychain](startup-and-configuration.md#data-directory-and-keychain)).

#### Provisioning profiles

Entitlements outside `com.apple.security.*` (such as keychain access groups, or `com.apple.developer.web-browser.public-key-credential`, which passkeys in iCloud Keychain and Sign in with Apple's sheet need) require a macOS provisioning profile from Apple Developer. Add `"provisioningProfile": "MyBrowser.provisionprofile"` to `wren-app.json`:

- **Developer ID builds:** Embeds `Contents/embedded.provisionprofile`, adds `com.apple.application-identifier` and `com.apple.developer.team-identifier`, and validates before writing that the profile matches your bundle ID, certificate, expiry, and every restricted entitlement.
- **Ad hoc builds:** Strips the profile and restricted entitlements (printing what was omitted) so one manifest works for both local dev and release.

## Bundling on Windows

On Windows, your app compiles as a DLL exporting `WrenAppMain` (`wren::app_main!` in Rust). `wren bundle --dll` assembles the runnable application folder:

```powershell
wren bundle --dll target\release\my_browser.dll --manifest wren-app.json --output MyBrowser
```

| Flag | Description |
| --- | --- |
| `--dll PATH` | Your app's compiled DLL (required) |
| `--manifest PATH` | Path to `wren-app.json` (required) |
| `--output PATH` | Destination app folder; replaced if it already exists (required) |
| `--library PATH` | Extra DLL loaded by your app, copied beside it (repeatable) |
| `--runtime PATH` | Custom Wren Runtime `runtime/` folder (defaults to `.wren/runtime/runtime` when `"wren"` is set in the manifest, or the release containing `wren`) |
| `--icon-out PATH` | Also export the app's `.ico` file to this path (for installers) |
| `--identity CERT` | Sign with a certificate from the Windows certificate store (SHA-1 thumbprint or subject name) via `signtool` |
| `--sign-command COMMAND` | Sign with a custom command run via `cmd.exe`: `{files}` expands to all quoted files at once; `{file}` invokes the command once per file |
| `--timestamp-url URL` | RFC 3161 timestamp server URL for `signtool` (defaults to DigiCert) |

The output folder contains `<name>.exe`, your DLL, Wren Runtime's runtime files, and any manifest `resources`. `<name>.exe` is Wren Runtime's host executable stamped with your `displayName`, `company`, `version`, `build`, `copyright`, and icon (visible in File Explorer properties and Task Manager). `notification_helper.exe` (launched by Windows when a user clicks a notification) is stamped the same way, and `<name>.png` stores your icon for Windows notifications. Do not name any `resources` entry `<name>.png`.

Omitting both `--identity` and `--sign-command` leaves the folder unsigned for local development. When signing is enabled, `wren bundle` signs every unsigned `.exe` and `.dll` in the output folder after assembly (leaving Microsoft-signed DLLs untouched). `--identity` requires `signtool` from the Windows SDK; use `--sign-command` for cloud or hardware signing services (for example, `--sign-command "my-signer sign {files}"`).

### Installers and the sandbox's read access

`wren bundle` produces an app folder rather than an installer. Distribute it as a zip archive or wrap it in an installer (such as Velopack, Inno Setup, WiX, or MSIX), which should also register the app with Windows (see [Registering with Windows](#registering-with-windows)).

If your installer requires a standalone `.ico` file (such as Velopack's `vpk pack --icon`), pass `--icon-out build\MyBrowser.ico` to `wren bundle` to export the same icon embedded in the executable (generated from your PNG or copied from your `.ico`). Write it outside `--output` unless you want to ship the `.ico` file inside the app folder.

Chromium runs some child processes (including the network service and protected-media playback) inside Windows AppContainer sandboxes. Those sandboxes require read-and-execute permissions on the app folder for two capability SIDs: `chromeInstallFiles` and `lpacChromeInstallFiles`. `wren bundle` sets these permissions on its output folder, but copying, unzipping, or installing the files to another directory inherits the destination folder's ACLs instead:

- **Program Files:** Already grants read-and-execute access to AppContainers, so installers targeting Program Files need no extra ACL steps.
- **Dedicated user-owned folders** (such as an unzipped folder in Downloads or `%LOCALAPPDATA%\Programs\<App>`): At startup, the app detects missing sandbox access and automatically grants both capabilities on its own folder. It skips drive roots, shared folders (Downloads, Desktop, Documents, Temp), network drives, and read-only volumes.
- **Custom locations or explicit installer ACLs:** Grant both capability SIDs directly with `icacls`: `icacls "<folder>" /grant "*S-1-15-3-1024-3424233489-972189580-2057154623-747635277-1604371224-316187997-3786583170-1043257646:(OI)(CI)(RX)" "*S-1-15-3-1024-2302894289-466761758-1166120688-1039016420-2430351297-4240214049-4028510897-3317428798:(OI)(CI)(RX)"`

Without sandbox read access, Chromium falls back to an unsandboxed network service, protected media playback fails, and the app logs the missing permissions.

### Registering with Windows

Windows exposes an app in Default Apps, Open With, and the browser picker only after it is registered in the Windows Registry. Run registration during install and updates, and unregister during uninstall. Wren Runtime writes registration entries strictly from your `wren-app.json` (never Chromium's defaults):

- **App identity:** Your app's display name, description, and icon as shown in Default Apps.
- **URL schemes and file associations:** Every scheme in `urlSchemes` and every file extension mapped from `documentTypes` (see [URL schemes and file types](#url-schemes-and-file-types)). Unclaimed schemes default to your app immediately; schemes already owned by another app stay with that app until the user switches in Settings.
- **Default browser eligibility:** Apps declaring both `http` and `https` in `urlSchemes` register in Windows' list of web browsers so `setDefaultBrowser` opens Windows Default Apps directly to your app. Apps without both schemes cannot be set as the default browser (`setDefaultBrowser` returns `.notAllowed`).
- **Native Windows notifications:** Registers your app's name, icon, and `notification_helper.exe` as the COM activator for notification clicks without needing a Start Menu shortcut.
  - Clicking a notification delivers the event to the page both while your app is running and after it has quit (Windows launches your executable with no custom arguments, so it uses your default data directory).
  - Unregistered apps (such as running straight from an unzipped folder) fall back to Chromium's own popup notifications, which disappear when the app quits.
  - Windows caches notification name and icon metadata on the first notification, so register before first launch. Icon changes may take time to refresh.

Apps installed under Program Files register machine-wide (requiring administrator privileges); apps installed elsewhere register for the current user only.

You can invoke registration in two ways:

- **From native code** (for installers that invoke hooks inside your app binary, such as Velopack): Call `Wren_WindowsRegisterApp` or `Wren_WindowsUnregisterApp` (Rust: `wren::windows::register_app` and `unregister_app`) inside `WrenAppMain` before calling `Wren_Main`, then return immediately without starting the app. Both fail if called after `Wren_Main` starts.
- **From the command line** (for installers like Inno Setup or WiX): Run `<name>.exe --wren-register-app` or `<name>.exe --wren-unregister-app` (pass `--wren-unregister-app=state` on uninstall to also delete the app's registry key). The host executable handles these flags without loading your DLL or opening a window, exiting 0 on success or with the corresponding `WrenResult` code on failure.

Example Velopack hook in C (where `RunApp` calls `Wren_Main`):

```c
// Handle Velopack install/update/uninstall hooks before starting the browser.
// Velopack ignores hook return values, so log errors if you need diagnostics.
static bool HandleVelopackHook(void) {
  int count = 0;
  wchar_t** arguments = CommandLineToArgvW(GetCommandLineW(), &count);
  bool hook = false;
  for (int i = 1; i < count && !hook; ++i) {
    if (wcscmp(arguments[i], L"--veloapp-install") == 0 ||
        wcscmp(arguments[i], L"--veloapp-updated") == 0) {
      Wren_WindowsRegisterApp();
      hook = true;
    } else if (wcscmp(arguments[i], L"--veloapp-uninstall") == 0) {
      Wren_WindowsUnregisterApp(WREN_WINDOWS_UNREGISTER_APP_STATE);
      hook = true;
    }
  }
  LocalFree(arguments);
  return hook;
}

__declspec(dllexport) WrenExitStatus WrenAppMain(void) {
  return HandleVelopackHook() ? WREN_EXIT_NORMAL : RunApp();
}
```

Equivalent Inno Setup configuration:

```ini
[Icons]
Name: "{autoprograms}\My Browser"; Filename: "{app}\MyBrowser.exe"; AppUserModelID: "com.example.mybrowser"

[Run]
Filename: "{app}\MyBrowser.exe"; Parameters: "--wren-register-app"; Flags: runhidden waituntilterminated

[UninstallRun]
Filename: "{app}\MyBrowser.exe"; Parameters: "--wren-unregister-app=state"; Flags: runhidden waituntilterminated; RunOnceId: "UnregisterMyBrowser"
```

Always assign your app's AppUserModelID to shortcuts (Velopack `vpk pack --aumid`, or Inno Setup `AppUserModelID` as shown above) so Windows merges pinned shortcuts, running windows, and Jump Lists under a single taskbar entry.

### The C runtime

Wren Runtime's own binaries require no extra runtime downloads beyond standard Windows components. However, a Rust DLL built with default flags (or a C/C++ DLL built with `/MD`) dynamically links against Microsoft's Visual C++ runtime (`vcruntime140.dll`), which is not preinstalled on every Windows PC. Choose one of three options:

- **Link statically (recommended):** Add `-C target-feature=+crt-static` in `.cargo/config.toml` for Rust (see [Getting started](getting-started.md#the-rust-app-on-windows)), or compile with `/MT` in C/C++.
- **Bundle the runtime DLLs:** Pass Microsoft's redistributable DLLs via `--library`.
- **Use an installer prerequisite:** Install the Microsoft Visual C++ Redistributable during setup.

## `wren notarize`

Submits a Developer ID signed `.app` or `.zip` to Apple's notarization service via `xcrun notarytool`:

```sh
# Store credentials once in Keychain:
xcrun notarytool store-credentials my-notary

# Bundle with Developer ID, then notarize:
wren bundle --executable .build/release/MyBrowser --manifest wren-app.json \
  --output MyBrowser.app --identity "Developer ID Application: Example Ltd (TEAMID)"
wren notarize MyBrowser.app --keychain-profile my-notary
```

For CI machines, pass an App Store Connect API key instead of a keychain profile:

```sh
wren notarize MyBrowser.app --key AuthKey_ABC123DEFG.p8 \
  --key-id ABC123DEFG --issuer 69a6de70-0000-0000-0000-5bf3fb4eb1fc
```

For `.app` bundles, `wren notarize` verifies the Developer ID signature up front, uploads a zip, staples the ticket on approval, verifies with `spctl --assess`, and prints `Stapled; Gatekeeper accepts <path>`. On rejection, it prints Apple's error log and exits 1.

## `wren pack-extension`

Packages an unpacked extension directory into a signed CRX3 `.crx` file for `Startup.extensions` (see [Shipping extensions with your app](extensions-and-native-messaging.md#shipping-extensions-with-your-app)):

```sh
# First build (generates a new RSA private key PEM):
wren pack-extension Blocker --key ~/keys/blocker.pem --new-key --output Blocker.crx

# Subsequent versions (reuses the same key so the extension ID stays identical):
wren pack-extension Blocker --key ~/keys/blocker.pem --output Blocker.crx
```

`wren pack-extension` excludes dotfiles (`.DS_Store`, `.git`), `__MACOSX`, `desktop.ini`, `Thumbs.db`, Emacs backups, and `_metadata`, and refuses keys or outputs placed inside the extension folder.

## `wren extension-id`

Prints the 32-character Chromium extension ID for a `.crx` package (verifying CRX3 signatures) or an unpacked folder containing a `"key"` in `manifest.json`:

```sh
wren extension-id Blocker.crx
```

## Exit codes

| Code | Meaning |
| --- | --- |
| 0 | Success |
| 1 | Operation failed (missing file, invalid manifest, `codesign` or notarization error) |
| 2 | Invalid CLI arguments (prints usage) |

## Shipping notes

- **Bundle size:** Each app carries its own copy of Wren Runtime: about 360 MB on macOS and 430 MB on Windows.
- **Terminal vs. Finder launch (macOS):** Running the binary directly from a terminal attributes macOS permission prompts and notifications to your terminal app; launch with `open MyBrowser.app` or Finder to test prompts under your app's name.
- **Attribution and notices:** Distributed apps must credit **Wren Runtime** with a link to `https://github.com/MultiboxLabs/wren-runtime` in both the app's About dialog or legal notices and its public website, download page, store listing, or README, and ship the five notice files from the release's `LICENSES/` directory (`Wren.txt`, `Chromium.txt`, `third-party.txt`, `credits.html`, and `Source.txt`) with the app (for example in `Contents/Resources` on macOS, or a folder beside the executable on Windows) linked from the About dialog.
- **Not yet supported by the CLI:** Creating `.dmg` disk images or Windows installers, Intel Macs, and Linux.
