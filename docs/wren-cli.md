# The `wren` CLI

`wren` is a standalone command-line tool that installs Wren Runtime releases, packages your compiled app (a signed `.app` bundle on macOS, a signed app folder on Windows), notarizes builds with Apple, and packs Chrome `.crx` extensions. Every release ships it at `bin/wren` (`bin/wren.exe` on Windows), and any version of `wren` can install and bundle other releases.

```text
wren --version
wren install [--manifest PATH] [--arch arm64|x64]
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

The installer downloads the latest release's `wren` for this machine (Apple silicon, Intel, or Windows x64) from `MultiboxLabs/wren-runtime`, verifies its checksum against `SHA256SUMS`, and places it in `~/.local/bin` on macOS or `%LOCALAPPDATA%\Programs\Wren` on Windows. Intel Macs and Windows have releases from 0.8.0.

| Environment variable | Effect |
| --- | --- |
| `WREN_VERSION` | Install a specific release version (for example 0.8.0) instead of the latest |
| `WREN_INSTALL_DIR` | Install into a custom directory instead of the default |
| `WREN_RELEASES_URL` | Download releases from a custom mirror URL instead of GitHub |

## Release layout

Each release has a package per target, `wren-runtime-<version>-<target>`: `mac-arm64` for Apple silicon Macs, `mac-x64` for Intel Macs, and `windows-x64`. Every package contains:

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

1. Reads the `"wren"` version from `wren-app.json` (for example `"0.8.0"`).
2. Downloads this machine's package of that release and verifies it against `SHA256SUMS`, if it is not cached locally yet.
3. Extracts it into `~/.wren/runtimes/<version>/<target>` (or `$WREN_RUNTIMES/<version>/<target>` if set, useful for CI caches; `%USERPROFILE%\.wren\runtimes` on Windows).
4. Links `.wren/runtime` in your project to that package (a symlink on macOS, a junction on Windows, which needs no Developer Mode) and ensures `.wren` is gitignored.

On a Mac, `wren install --arch x64` (or `--arch arm64`) also installs the other Mac's package and links it as `.wren/runtime-mac-x64` (or `.wren/runtime-mac-arm64`), so a project can build its app for both. `wren bundle` takes the framework matching the executable's architecture.

No GitHub login is required. If `GH_TOKEN`, `GITHUB_TOKEN`, or `gh` CLI authentication is available, `wren install` uses it to avoid GitHub's 60 requests/hour unauthenticated rate limit.

Point your build files at `.wren/runtime/wren-swift` (`Package.swift`), `.wren/runtime/wren-rust` (`Cargo.toml`), or `-I .wren/runtime/include -F .wren/runtime` (C/Objective-C; on Windows, `-I .wren/runtime/include` and `.wren/runtime/lib/chrome.dll.lib`). To switch releases, update `"wren"` in `wren-app.json` and run `wren install` again.

To build an Intel Mac app on an Apple silicon Mac, run `wren install --arch x64`, then build for `x86_64`: `rustup target add x86_64-apple-darwin` and `cargo build --target x86_64-apple-darwin` for Rust (the `wren` crate links the package at `.wren/runtime-mac-x64` when it builds for `x86_64`), or `swift build --triple x86_64-apple-macosx13.0` for Swift. `wren bundle` then takes the Intel framework for the Intel executable. An Intel Mac app runs under Rosetta on Apple silicon.

## `wren bundle`

On macOS, `wren bundle` makes a `.app` from your executable; on Windows, an app folder from your DLL ([Bundling on Windows](#bundling-on-windows)).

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
| `--framework PATH` | Custom `Wren Framework.framework` path (defaults to the linked release's for the executable's architecture, `.wren/runtime` or `.wren/runtime-mac-x64`/`-mac-arm64`, when the manifest names a release, else the one in the release `wren` came from) |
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
  "wren": "0.8.0"
}
```

| Field | Required | Description |
| --- | --- | --- |
| `name` | Yes | Executable name and `CFBundleName` (cannot end in `" Helper"` or `")"`) |
| `bundleId` | Yes | Reverse-DNS bundle ID (Chromium helper IDs derive from this). On Windows, it names the app's registry key and crash reports' folder, and is its AppUserModelID unless `appUserModelId` is given |
| `displayName` | No | User-visible app name (defaults to `name`) |
| `version` | No | `CFBundleShortVersionString`, and the product version on Windows (defaults to `"1.0"`) |
| `build` | No | `CFBundleVersion`, and the file version on Windows (defaults to `version`) |
| `icon` | No | The app's icon: one path for every platform, or `{ "mac": ..., "windows": ... }` (see [App icons](#app-icons)) |
| `copyright` | No | `NSHumanReadableCopyright`, and the copyright on Windows |
| `company` | No | Windows only: the company name in the executable's version information, and the folder the app's registry key, crash reports and policies go under |
| `description` | No | What the app is, in a sentence, which Windows shows in Default Apps |
| `appUserModelId` | No | Windows only: the app's AppUserModelID, for an installer whose shortcuts already carry another (defaults to `bundleId`; at most 128 characters, no spaces) |
| `urlSchemes` | No | URL schemes the system can route to your app (see below) |
| `documentTypes` | No | File types your app can open (see below) |
| `importedTypes`, `exportedTypes` | No | Custom Uniform Type Identifier declarations (see below) |
| `usageDescriptions` | No | Custom macOS permission prompt strings (keys must end in `UsageDescription`) |
| `entitlements` | No | Override Chrome's default app entitlements (array of keys or key-value object) |
| `provisioningProfile` | No | `.provisionprofile` path for restricted Apple entitlements |
| `resources` | No | Files or folders copied into `Contents/Resources`, or beside the executable on Windows |
| `frameworks` | No | Extra frameworks (such as `Sparkle.framework`) copied into `Contents/Frameworks` and signed |
| `infoPlist` | No | Additional `Info.plist` keys (cannot override keys managed by other manifest fields) |
| `wren` | No | Wren Runtime release version used by `wren install` and `wren bundle` |

On Windows, `wren bundle` uses `name`, `displayName`, `bundleId`, `version`, `build`, `copyright`, `company`, `description`, `appUserModelId`, `icon`, `urlSchemes`, `documentTypes`, `importedTypes`, `exportedTypes`, `resources`, and `wren`; the other fields are macOS's.

On Windows, the app's names stay put when its display name changes:

- Its registry key is `HKEY_CURRENT_USER\Software\<company>\<bundleId>`, and its crash reports go in `%LOCALAPPDATA%\<company>\<bundleId>\User Data` (without `company`, `Software\<bundleId>` and `%LOCALAPPDATA%\<bundleId>`). A variant of your app that keeps its own data, such as a development channel, needs its own `bundleId`, as on macOS.
- Administrators set its policies under `SOFTWARE\Policies\<company>\<name>` in `HKEY_LOCAL_MACHINE` or `HKEY_CURRENT_USER`: a name they can type, which every channel of the app reads, as Chrome's channels read one key.
- Every window of the app has its AppUserModelID, `appUserModelId` or `bundleId`, which your installer's shortcuts should carry so the taskbar shows them as one app.

### URL schemes and file types

- `urlSchemes`: Strings are grouped into a single URL type named `<bundleId>.url`. Objects (`{ "name", "schemes" }`) create named URL types (browsers need `["http", "https"]` to be selectable as the default browser). Each scheme may appear once.
- `documentTypes`: Strings register a UTI as `"Viewer"`. Objects accept `{ "types", "name"?, "role"? }` where `role` is `"Viewer"` (default), `"Editor"`, `"Shell"`, or `"None"`. On Windows, a type's file extensions come from its `importedTypes` or `exportedTypes` declaration, or for common types (`public.html`, `public.xhtml`, `com.adobe.pdf`, `public.svg-image`, `org.webmproject.webp`, `public.plain-text`, images, audio and video) from `wren bundle`'s own list. `wren bundle` warns of a type with neither, which Windows won't offer your app for, and leaves out types whose role is `"None"`.
- `importedTypes` / `exportedTypes`: Declare UTIs macOS does not know built-in (`{ "identifier", "conformsTo", "description"?, "extensions"?, "mimeTypes"? }`). A UTI cannot be both imported and exported.

### App icons

`icon` is one path for every platform, or an object naming each platform's: `{ "mac": "AppIcon.icon", "windows": "AppIcon.png" }`. A platform the object leaves out keeps Chromium's icon. An Icon Composer `.icon` is macOS's alone, so a single `.icon` leaves Windows with Chromium's icon, and `wren bundle` says so.

On macOS:

- **Icon Composer icons (macOS 26+):** An `.icon` file is compiled via Xcode's `actool` into an asset catalog supporting light, dark, clear, and tinted icon styles plus an `.icns` fallback for older macOS versions. Requires full Xcode 26+.
- **1024x1024 PNG:** Scaled into an `.icns` using built-in macOS tools (no Xcode app required).

In both cases, the icon is also applied to Chromium's Alerts helper so alert-style notifications show your app's icon. Compiled icons are cached (up to 16 entries) in `~/Library/Caches/dev.multibox.wren-runtime.cli/icons`.

On Windows, the icon is a `.ico`, used as it is, or a square PNG, which `wren bundle` scales to Windows' icon sizes from 8 to 256 pixels. It goes into the app's executable, where Explorer, the taskbar, jump lists, and the windows Chromium opens (such as Picture in Picture) find it. Your own windows show it by loading the executable's `IDR_MAINFRAME` icon (`LoadImageW` with the executable's module).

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

On Windows, your app is a DLL exporting `WrenAppMain` (`wren::app_main!` in Rust). `wren bundle --dll` makes the folder your users run:

```powershell
wren bundle --dll target\release\my_browser.dll --manifest wren-app.json --output MyBrowser
```

| Flag | Description |
| --- | --- |
| `--dll PATH` | Your app's DLL (required) |
| `--manifest PATH` | Path to `wren-app.json` (required) |
| `--output PATH` | The folder to make; replaced if it already exists (required) |
| `--library PATH` | Another DLL your DLL loads, put beside it; repeatable |
| `--runtime PATH` | Wren Runtime's `runtime/` folder (defaults to `.wren/runtime`'s when the manifest names a release, else that of the release `wren` came from) |
| `--icon-out PATH` | Also write the app's icon to this path as a `.ico`, for your installer |
| `--identity CERT` | Sign with this certificate from your certificate store, by SHA-1 thumbprint or subject name, using `signtool` |
| `--sign-command COMMAND` | Or sign with your own command, run by `cmd.exe`: `{files}` is every file to sign, quoted, and `{file}` runs it once for each |
| `--timestamp-url URL` | The RFC 3161 timestamp server for `signtool` (DigiCert's unless given) |

The folder holds `<name>.exe`, your DLL, Wren Runtime's files, and your manifest's `resources`. The executable is Wren Runtime's, renamed for your app, with your `displayName`, `company`, `version`, `build`, `copyright`, and icon written into it, which Explorer's file properties and Task Manager show. `notification_helper.exe`, which Windows starts when someone clicks one of your app's notifications, is stamped the same way, and `<name>.png` is your icon as an image, which Windows shows on your notifications. A `resources` entry can't be named `<name>.png`.

Without `--identity` or `--sign-command`, the folder is unsigned, as an ad hoc macOS bundle is for local use. Signing signs every executable and DLL in the folder that has no valid signature yet, after everything is in place (Microsoft's own signed DLLs keep their signature). `--identity` needs `signtool` from the Windows SDK. A cloud or hardware signing service fits `--sign-command`, for example `--sign-command "my-signer sign {files}"`.

### Installers and the sandbox's read access

`wren bundle` makes a folder, not an installer. Ship the folder as a zip, or wrap it in the installer of your choice (Velopack, Inno Setup, WiX, MSIX), which also registers the app with Windows ([Registering with Windows](#registering-with-windows)).

An installer that takes its icon as a `.ico`, such as Velopack's `vpk pack --icon`, can have the app's own: `wren bundle --icon-out build\MyBrowser.ico` writes the icon it puts in the executable, made from your manifest's PNG, or your manifest's `.ico` unchanged. Put it outside the `--output` folder, unless you want to ship it with the app.

Chromium runs some of its processes, such as the network service and the one that plays protected media, in AppContainer sandboxes, which can read the app's folder only if the folder grants two capabilities, `chromeInstallFiles` and `lpacChromeInstallFiles`, read and execute. Chrome's installer grants them, and `wren bundle` grants them on the folder it makes. Files copied, unzipped, or installed elsewhere take their new folder's access instead:

- **Program Files:** grants every AppContainer read and execute already, so an installer that puts the app there needs to do nothing.
- **A folder of the user's own** (an app unzipped into Downloads, or installed under `%LOCALAPPDATA%\Programs`): at startup, the app checks whether the sandbox can read its folder, and grants the two capabilities on it if not. It does so only on a folder that is the app's own, never on a drive's root or a folder shared with other files (Downloads, Desktop, Documents, the temp folder), nor on a network or read-only drive.
- **Anywhere else, or in an installer:** grant both yourself, for example `icacls "<folder>" /grant "*S-1-15-3-1024-3424233489-972189580-2057154623-747635277-1604371224-316187997-3786583170-1043257646:(OI)(CI)(RX)" "*S-1-15-3-1024-2302894289-466761758-1166120688-1039016420-2430351297-4240214049-4028510897-3317428798:(OI)(CI)(RX)"`.

If the sandbox can't read the folder, Chromium runs the network service unsandboxed and protected media fails to play, and the app logs why.

### Registering with Windows

Windows offers an app for links and files only once the app is registered: Default Apps, Open With, and Windows' list of browsers read the registration, not the app's folder. Your installer registers the app on install and on each update, and removes the registration on uninstall. Wren Runtime writes it from your manifest, and nothing of Chromium's own schemes and file types:

- Your app's name, description and icon, as Default Apps shows them.
- Each scheme in `urlSchemes`, and each extension of your `documentTypes` (see [URL schemes and file types](#url-schemes-and-file-types)). A scheme no other program opens becomes your app's; one another program opens stays theirs until the user chooses your app in Settings.
- For a browser, an app whose `urlSchemes` has `http` and `https`, an entry in Windows' list of browsers, which `setDefaultBrowser` then opens Windows' Settings at. Any other app can't be made the default browser, and `setDefaultBrowser` answers not allowed.
- Your app's notifications: the name and icon Windows shows them with, and `notification_helper.exe` as what Windows starts when one is clicked. No shortcut is needed for them, so your installer's shortcuts are its own.
  - A click reaches the page while the app runs, and after it quits, from Windows' notification center. Windows starts your executable with no arguments of yours, so the app that gets the click uses the data folder it picks when started with none.
  - Until the app is registered, as when it runs straight from its folder, its notifications are Chromium's own popups, which go when the app quits.
  - Windows reads the name and icon the first time your app shows a notification and keeps them, so register before the app first runs. A changed icon may not show at once.

An app installed under Program Files is registered for every user, which needs an administrator's rights; an app installed anywhere else is registered for the user who runs the installer.

There are two ways to register:

- **From your app's code,** for an installer that runs the app's own hooks, such as Velopack: call `Wren_WindowsRegisterApp` or `Wren_WindowsUnregisterApp` (Rust: `wren::windows::register_app` and `unregister_app`) from `WrenAppMain` before `Wren_Main`, and return without starting the app. Both return at once, with no window, and are refused once `Wren_Main` has started.
- **From a command,** for an installer that runs programs, such as Inno Setup or WiX: run the app's executable with `--wren-register-app`, or `--wren-unregister-app` (`--wren-unregister-app=state` also deletes the app's registry key, for an uninstall that deletes its data too). The executable does it without loading your DLL, opens no window, and exits with 0 on success, or the `WrenResult` that says why not.

A Velopack hook, in C, where `RunApp` is your app's own call to `Wren_Main`:

```c
// Whether this launch is one of Velopack's hooks, which it then handles.
// Velopack goes on whatever a hook returns, so the results are only worth
// logging.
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

The same with Inno Setup:

```ini
[Icons]
Name: "{autoprograms}\My Browser"; Filename: "{app}\MyBrowser.exe"; AppUserModelID: "com.example.mybrowser"

[Run]
Filename: "{app}\MyBrowser.exe"; Parameters: "--wren-register-app"; Flags: runhidden waituntilterminated

[UninstallRun]
Filename: "{app}\MyBrowser.exe"; Parameters: "--wren-unregister-app=state"; Flags: runhidden waituntilterminated; RunOnceId: "UnregisterMyBrowser"
```

Give your shortcuts the app's AppUserModelID, so the taskbar shows the shortcut and the app's windows as one app with one Jump List: Velopack's `vpk pack --aumid`, or Inno Setup's `AppUserModelID`, as above.

### The C runtime

Wren Runtime's own files need nothing beyond Windows. A Rust DLL built with the defaults, or a C or C++ DLL built with `/MD`, needs Microsoft's Visual C++ runtime (`vcruntime140.dll`), which not every Windows PC has. Either link it into your DLL (Rust: `-C target-feature=+crt-static`, as in [Getting started](getting-started.md#the-rust-app-on-windows); C or C++: `/MT`), or put Microsoft's redistributable DLLs beside it with `--library`, or have your installer install the Visual C++ Redistributable.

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

- **Intel apps (Experimental):** The `mac-x64` package is experimental, and macOS opens a `mac-x64` app only on an Intel Mac. Ship the `mac-arm64` build for Apple silicon. To let an Intel app run under Rosetta too, add `"LSRequiresNativeExecution": false` to `infoPlist`; Chromium doesn't support Rosetta, so the app may behave unexpectedly there, and it offers no FairPlay.
- **Bundle size:** Each app carries its own copy of Wren Runtime: about 360 MB on macOS and 430 MB on Windows.
- **Terminal vs. Finder launch (macOS):** Running the binary directly from a terminal attributes macOS permission prompts and notifications to your terminal app; launch with `open MyBrowser.app` or Finder to test prompts under your app's name.
- **Open-source notices:** Ship the four open-source notice files from the release's `LICENSES/` directory (`Chromium.txt`, `third-party.txt`, `credits.html`, and `Source.txt`) with your app (for example in `Contents/Resources` on macOS, or a folder beside the executable on Windows) and link them from your About dialog.
- **Not yet supported by the CLI:** Creating `.dmg` disk images or Windows installers, universal (Apple silicon and Intel) Mac apps, and Linux.
