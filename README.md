# Wren Runtime

Wren Runtime is a library for building desktop browsers on top of Chromium without forking or compiling Chromium yourself. Each release ships a prebuilt Chromium runtime alongside a Swift SDK (macOS), a Rust SDK, a C API, TypeScript types for HTML UIs, and the `wren` CLI, for macOS on Apple silicon and Windows on x64.

Your app owns every window and draws its own UI (tab strip, toolbar, address bar, sidebar, popovers) in AppKit, SwiftUI, Win32, or HTML/CSS/TypeScript. Chromium handles the full browser engine behind it: tabs, tab groups, splits, Profiles, cookies, history, bookmarks, restored sessions, Chrome Web Store extensions, saved passwords, autofill, downloads, permission prompts, DevTools, and opt-in native DRM playback.

## What is included in a release

| Asset | Purpose |
| --- | --- |
| `Wren` Swift package (`wren-swift`) | Idiomatic Swift SDK over AppKit (with `CWren` underneath); macOS only |
| `wren` Rust crate (`wren-rust`) | Idiomatic Rust SDK (with `wren::sys` bindgen bindings underneath) |
| `include/Wren.h` | Complete C API headers (usable from C, Objective-C, C++, or custom FFI) |
| `page/wren.d.ts` | TypeScript declarations for `wren`, `<wren-view>`, and scroll phases |
| `bin/wren` (`bin/wren.exe` on Windows) | CLI to install releases, bundle and sign apps, notarize them on macOS, and pack `.crx` extensions |
| `samples/` | Two complete sample browsers: native Swift/AppKit (`wren-sample`, macOS) and HTML/Rust (`wren-web-sample`, macOS and Windows) |

## What you can build

- **Native browsers:** Build your tab strip, toolbar, and windows in AppKit or SwiftUI on macOS, or Win32 on Windows, around Chromium tabs.
- **HTML/web-UI browsers:** Render your entire browser chrome in HTML, React, or any web stack inside a `WebView`, embedding live tabs directly in your CSS layout with `<wren-view>`.
- **Multi-workspace windows:** Attach multiple Browsers (even from different Profiles) to one window and switch between them instantly.
- **Browser-grade web views in existing apps:** Embed full tabs with extensions, Profiles, passwords, and DevTools alongside your app's own UI.

## How Wren Runtime compares

|  | Electron | CEF | Wren Runtime |
| --- | --- | --- | --- |
| Chromium layer | Content/page engine + Node.js | Content engine (optional Chrome style) | Full Chrome browser layer, without Chrome's windows |
| UI technology | HTML | Native C/C++ or bindings | Native (AppKit/SwiftUI, Win32) or HTML (`WebView` + `<wren-view>`) |
| App host code | JavaScript (Node.js) | C / C++ | Swift, Rust, or C in Chromium's main process |
| Extensions | Partial API subset | Via Chrome's own UI | Full Chrome extensions + in-process native messaging |
| Profiles, passwords, bookmarks, sessions, omnibox | Build yourself | Via Chrome's own UI | Built in, exposed as structured state and actions |
| App branding in Chrome UI/prompts | Minimal | Not built in | Built in (`productName`, `productIconPNG`, `appVersion`) |
| Supported platforms | macOS, Windows, Linux | macOS, Windows, Linux | macOS (Apple silicon), Windows x64 |

## Quick start

Install the `wren` CLI on macOS:

```sh
curl -fsSL https://wrenbrowser.com/runtime/cli/install.sh | sh
```

Or on Windows, in PowerShell:

```powershell
irm https://wrenbrowser.com/runtime/cli/install.ps1 | iex
```

Then follow [Getting started](docs/getting-started.md) to go from an empty folder to an app displaying a live Chromium tab: a signed `.app` in Swift or Rust on macOS, or an app folder in Rust on Windows.

## Supported platforms

Apps built with Wren Runtime run on:

- **macOS 13 or later on Apple silicon** (arm64), package `mac-arm64`
- **Windows 10 or later on x64**, package `windows-x64`

Not supported: Intel Macs, Linux, and Windows on Arm.

## Requirements

- **macOS:** An Apple silicon Mac with Xcode or the Xcode Command Line Tools, plus Rust 1.85 or later for Rust apps. Supports Swift, Rust, and C.
- **Windows:** Visual Studio's C++ build tools, plus Rust 1.85 or later (the MSVC toolchain) for Rust apps. Supports Rust and C (the Swift SDK is macOS only).

## Documentation

- [Getting started](docs/getting-started.md): Build and bundle your first browser in Swift or Rust.
- [Architecture and app model](docs/architecture.md): Lifecycle, threading, state updates, and ownership rules.
- [Documentation index](docs/README.md): Complete task-oriented guide list covering every API.
- [Compatibility](docs/compatibility.md): Stability tiers (Core, Unstable UI, Experimental) and breaking changes.
- [Limitations and platform support](docs/limitations.md): What is not supported yet, and how Windows differs.
- [This release](docs/this-release.md): Release notes, Chromium version, and known issues.
- [`Wren.h`](include/Wren.h): Authoritative C API headers.

## License

Wren Runtime is free to use for building and distributing both commercial and non-commercial apps. See `LICENSE` for full terms:

- You may freely bundle Wren Runtime in your end-user apps and ship them publicly, with no separate license or fees required.
- Distributed apps must credit **Wren Runtime** with a link to `https://github.com/MultiboxLabs/wren-runtime` in the app's About window or legal notices (alongside `LICENSES/Wren.txt`) and on the app's public website, download page, store listing, or README.
- You may not redistribute Wren Runtime standalone, repackage it as an SDK or runtime for third-party developers, or distribute builds of [Wren Browser](https://github.com/MultiboxLabs/wren-browser) containing Wren Runtime. For custom licensing terms (such as distributing without attribution), contact `licensing@wrenbrowser.com`.

Apps distributed with Wren Runtime must also include Chromium's open-source notices from the release's `LICENSES/` directory. The runtime includes H.264, AAC, and HEVC decoders; obtaining any applicable codec patent licenses is your responsibility.

## Support and security

Report bugs and feature requests through this repository's issues. Report security vulnerabilities privately as described in `SECURITY.md`.
