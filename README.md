# Wren Runtime

Wren Runtime is a library for building desktop browsers on top of Chromium without forking or compiling Chromium yourself. Each release ships a prebuilt Chromium runtime alongside a Swift SDK (macOS), a Rust SDK, a C API, TypeScript types for HTML UIs, and the `wren` CLI, for macOS on Apple silicon and Intel, and for Windows on x64.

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
- **Browser-grade web views in existing apps:** Embed full tabs with extensions, profiles, passwords, and DevTools alongside your app's own UI.

## How Wren Runtime compares

|  | Electron | CEF | Wren Runtime |
| --- | --- | --- | --- |
| Chromium layer | Content/page engine + Node.js | Content engine (optional Chrome style) | Full Chrome browser layer, without Chrome's windows |
| UI technology | HTML | Native C/C++ or bindings | Native (AppKit/SwiftUI, Win32) or HTML (`WebView` + `<wren-view>`) |
| App host code | JavaScript (Node.js) | C / C++ | Swift, Rust, or C in Chromium's main process |
| Extensions | Partial API subset | Via Chrome's own UI | Full Chrome extensions + in-process native messaging |
| Profiles, passwords, bookmarks, sessions, omnibox | Build yourself | Via Chrome's own UI | Built in, exposed as structured state & actions |
| App branding in Chrome UI/prompts | Minimal | Not built in | Built in (`productName`, `productIconPNG`, `appVersion`) |
| Current release platform | macOS, Windows, Linux | macOS, Windows, Linux | macOS (Apple silicon and Intel), Windows x64 |

## Quick start

Install the `wren` CLI on a Mac:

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
- **macOS 13 or later on Intel** (x86_64), package `mac-x64` (experimental)
- **Windows 10 or later on x64**, package `windows-x64`

Not supported: Linux, and Windows on Arm.

## Requirements

- **macOS:** build apps on a Mac with Xcode or the Command Line Tools (and Rust 1.85 or later for Rust apps), in Swift, Rust, or C. An Apple silicon Mac builds for Intel too.
- **Windows:** build apps on Windows with Rust 1.85 or later (the MSVC toolchain), in Rust or C. The Swift SDK is macOS only.

## Documentation

- [Getting started](docs/getting-started.md): Build and bundle your first browser in Swift or Rust.
- [Architecture and app model](docs/architecture.md): Lifecycle, threading, state updates, and ownership rules.
- [Documentation index](docs/README.md): Complete task-oriented guide list covering every API.
- [Compatibility](docs/compatibility.md): Stability tiers (Core, Unstable UI, Experimental) and breaking changes.
- [Limitations and platform support](docs/limitations.md): What is not supported yet, and how Windows and Intel Macs differ.
- [This release](docs/this-release.md): Release notes, Chromium version, and known issues.
- [`Wren.h`](include/Wren.h): Authoritative C API headers.

## License

Wren Runtime is proprietary software of Avocado and Bear Limited, trading as Multibox Labs. See `LICENSE` for full terms:

- You may use Wren Runtime to develop and test apps internally within your organization.
- You may use it to build, run, modify, and contribute to [Wren Browser](https://github.com/MultiboxLabs/wren-browser), but not to distribute builds of it.
- Shipping an app built with Wren Runtime outside your organization requires a written license from Multibox Labs (`licensing@wrenbrowser.com`).

Apps distributed with Wren Runtime must also include Chromium's open-source notices from the release's `LICENSES/` directory. The framework includes H.264, AAC, and HEVC decoders; obtaining any applicable codec patent licenses is your responsibility.

## Support and security

Report bugs and feature requests through this repository's issues. Report security vulnerabilities privately as described in `SECURITY.md`.
