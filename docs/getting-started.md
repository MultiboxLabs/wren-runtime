# Getting started

This guide walks you through creating an app that opens a window displaying `https://example.com` in a real Chromium tab, with working links, text input, context menus, and permission prompts. You do not need to compile Chromium; each Wren Runtime release includes a prebuilt one.

The main walkthrough builds a macOS app in Swift. The equivalent Rust app is [below](#the-same-app-in-rust), and the same Rust app for Windows [after it](#the-rust-app-on-windows).

## Prerequisites

On macOS:

- An Apple silicon Mac running macOS 13 or later.
- Xcode or the Xcode Command Line Tools.
- Rust 1.85 or later if you are using the Rust SDK.
- The `wren` CLI. Install it once:

  ```sh
  curl -fsSL https://wrenbrowser.com/runtime/cli/install.sh | sh
  ```

On Windows:

- Windows 10 or later on x64.
- Rust 1.85 or later with the MSVC toolchain (rustup's default on Windows), which needs Visual Studio's C++ build tools.
- The `wren` CLI. Install it once, in PowerShell:

  ```powershell
  irm https://wrenbrowser.com/runtime/cli/install.ps1 | iex
  ```

See [The `wren` CLI](wren-cli.md#installing-wren) for version pinning and custom install directories.

## 1. Create `wren-app.json` and install the runtime

Create a new project directory and add `wren-app.json`. This manifest defines your app's name, bundle identifier, and Wren Runtime version:

```json
{
  "name": "MyBrowser",
  "displayName": "My Browser",
  "bundleId": "com.example.mybrowser",
  "wren": "0.9.0"
}
```

Download and link the runtime into the project:

```sh
wren install
```

`wren install` downloads this machine's package of the release once into a shared local cache, verifies its checksum, and links `.wren/runtime` in your project to it (with `.wren/.gitignore` so git ignores it).

## 2. Add the Swift SDK (`Package.swift`)

Create `Package.swift` pointing to the Swift package inside `.wren/runtime`:

```swift
// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "MyBrowser",
    platforms: [.macOS(.v13)],
    dependencies: [.package(path: ".wren/runtime/wren-swift")],
    targets: [
        .executableTarget(
            name: "MyBrowser",
            dependencies: [.product(name: "Wren", package: "wren-swift")])
    ],
    swiftLanguageVersions: [.v5]
)
```

## 3. Write the app (`Sources/MyBrowser/main.swift`)

```swift
import AppKit
import Wren

var profile: Profile?
var browser: Browser?
var window: NSWindow?

// Closing the window asks the Browser to close; the app quits once it finishes.
final class WindowDelegate: NSObject, NSWindowDelegate {
    func windowShouldClose(_ sender: NSWindow) -> Bool {
        browser?.close { _ in }
        return false
    }
}
let windowDelegate = WindowDelegate()

// Displays the active tab's view inside the window.
func showActiveTab() {
    guard let content = window?.contentView, let view = browser?.activeTab?.view else { return }
    if view.superview === content { return }
    content.subviews.forEach { $0.removeFromSuperview() }
    content.addSubview(view)
    view.frame = content.bounds
    view.autoresizingMask = [.width, .height]
    try? browser?.activeTab?.focus()
}

func show(_ created: Browser) {
    let made = NSWindow(
        contentRect: NSRect(x: 0, y: 0, width: 1100, height: 760),
        styleMask: [.titled, .closable, .resizable, .miniaturizable],
        backing: .buffered, defer: false)
    made.isReleasedWhenClosed = false
    made.title = "My Browser"
    made.delegate = windowDelegate
    made.center()
    browser = created
    window = made
    // Attach the Browser so Chromium's dialogs and prompts appear over this window.
    created.attach(to: made.contentView)
    showActiveTab()
    made.makeKeyAndOrderFront(nil)
    NSApp.activate(ignoringOtherApps: true)
}

// Required: Chromium can open its own Browsers (popups, undocked DevTools).
// This single-window app closes them.
var delegate = AppDelegate(browserOpened: { opened, _, _ in opened.close { _ in } })

delegate.ready = {
    WrenApp.openProfile { result in
        guard case .success(let opened) = result else { return WrenApp.quit() }
        profile = opened
        opened.createBrowser(url: "https://example.com") { result in
            guard case .success(let created) = result else { return WrenApp.quit() }
            show(created)
        }
    }
}

delegate.changed = { changes in
    for change in changes where change.browser == browser {
        switch change.kind {
        case .tabs:
            showActiveTab()
        case .tab where change.tabFields.contains(.title):
            if change.tab == browser?.activeTab {
                window?.title = change.tab?.title ?? ""
            }
        default:
            break
        }
    }
}

delegate.browserClosed = { closed in
    if closed == browser { WrenApp.quit() }
}

let data = FileManager.default.urls(for: .applicationSupportDirectory, in: .userDomainMask)[0]
    .appendingPathComponent("MyBrowser").path
let status = WrenApp.run(Startup(userDataDirectory: data, keychain: .mock), delegate)
browser = nil
profile = nil
exit(status == .normal ? 0 : Int32(status.rawValue))
```

### How it works

1. `WrenApp.run` starts Chromium inside your process and runs the `NSApplication` event loop until quit. It replaces `NSApplicationMain` and SwiftUI's `@main App`.
2. `Startup` configures the data directory and keychain. `.mock` keeps encryption keys in memory during development; a shipped app uses `.system` (see [Startup and configuration](startup-and-configuration.md)).
3. `ready` runs once Chromium is initialized. The app opens the default Profile (history, cookies, extensions) and creates a Browser (a collection of tabs).
4. `attach(to:)` tells Chromium which view hosts the Browser so native prompts, sheets, and bubbles appear in the right place. Each tab exposes an `NSView` that renders while attached to a visible window.
5. `changed` notifies your app when tabs change or a title updates. You read the latest state from the Browser or tab.
6. `browserOpened` handles Browsers that Chromium opens itself (such as `window.open` popups or undocked DevTools). This minimal app closes them; [Windows and tabs](windows-and-tabs.md#browsers-chromium-opens) shows how to give them windows.

## 4. Build, bundle, and run

```sh
swift build -c release
wren bundle --incremental --executable .build/release/MyBrowser \
  --manifest wren-app.json --output MyBrowser.app
open MyBrowser.app
```

A compiled executable cannot run on its own because it loads `Wren Framework.framework` and Chromium's helper apps from inside a `.app` bundle. `wren bundle` assembles and signs that bundle. With `--incremental`, subsequent builds only copy your updated executable and re-sign the outer app (taking under half a second).

Your app opens a window on `https://example.com`. Press ⌘Q (held briefly, because Chrome's Warn Before Quitting is enabled by default) to quit.

## The same app in Rust

The Rust SDK is the `wren` crate in `.wren/runtime/wren-rust`. Its API mirrors the Swift SDK using Rust snake_case naming.

Use the same `wren-app.json` and create `Cargo.toml`:

```toml
[package]
name = "my-browser"
version = "0.1.0"
edition = "2024"

[dependencies]
wren = { path = ".wren/runtime/wren-rust" }
objc2 = "0.6"
objc2-app-kit = "0.3"
objc2-foundation = "0.3"
```

Create `src/main.rs`:

```rust
use std::cell::RefCell;
use std::rc::Rc;

use objc2::rc::Retained;
use objc2::{MainThreadMarker, MainThreadOnly};
use objc2_app_kit::{
    NSApplication, NSAutoresizingMaskOptions, NSBackingStoreType, NSView, NSWindow,
    NSWindowStyleMask,
};
use objc2_foundation::{NSPoint, NSRect, NSSize, NSString};
use wren::{
    App, Browser, BrowserType, Change, ChangeKind, ExitStatus, Keychain, MainThread, NativeView,
    Profile, Startup, TabFields,
};

#[derive(Default)]
struct State {
    profile: RefCell<Option<Profile>>,
    browser: RefCell<Option<Browser>>,
    window: RefCell<Option<Retained<NSWindow>>>,
}

fn show_active_tab(window: &NSWindow, browser: &Browser) {
    let (Some(content), Some(tab)) = (window.contentView(), browser.active_tab()) else {
        return;
    };
    let Some(view) = tab.view() else { return };
    let view: Retained<NSView> = unsafe { Retained::retain(view.as_ptr().cast()) }.unwrap();
    if unsafe { view.superview() }.as_deref() == Some(&*content) {
        return;
    }
    for old in content.subviews() {
        old.removeFromSuperview();
    }
    view.setFrame(content.bounds());
    view.setAutoresizingMask(
        NSAutoresizingMaskOptions::ViewWidthSizable | NSAutoresizingMaskOptions::ViewHeightSizable,
    );
    content.addSubview(&view);
    let _ = tab.focus();
}

impl State {
    fn show(&self, browser: Browser) {
        let mtm = MainThreadMarker::new().unwrap();
        let window = unsafe {
            NSWindow::initWithContentRect_styleMask_backing_defer(
                NSWindow::alloc(mtm),
                NSRect::new(NSPoint::new(0.0, 0.0), NSSize::new(1100.0, 760.0)),
                NSWindowStyleMask::Titled
                    | NSWindowStyleMask::Closable
                    | NSWindowStyleMask::Resizable
                    | NSWindowStyleMask::Miniaturizable,
                NSBackingStoreType::Buffered,
                false,
            )
        };
        unsafe { window.setReleasedWhenClosed(false) };
        window.setTitle(&NSString::from_str("My Browser"));
        window.center();
        let content = window.contentView().unwrap();
        browser.attach_to_view(unsafe {
            NativeView::from_raw(Retained::as_ptr(&content).cast_mut().cast())
        });
        show_active_tab(&window, &browser);
        window.makeKeyAndOrderFront(None);
        NSApplication::sharedApplication(mtm).activate();
        *self.browser.borrow_mut() = Some(browser);
        *self.window.borrow_mut() = Some(window);
    }
}

struct MyBrowser(Rc<State>);

impl App for MyBrowser {
    fn ready(&self, mt: MainThread) {
        let state = self.0.clone();
        mt.open_profile(None, move |result| {
            let Ok(profile) = result else {
                return mt.quit();
            };
            *state.profile.borrow_mut() = Some(profile.clone());
            profile.create_browser("https://example.com", move |result| match result {
                Ok(browser) => state.show(browser),
                Err(_) => mt.quit(),
            });
        });
    }

    fn browser_opened(&self, _: MainThread, opened: Browser, _: BrowserType, _: Option<Browser>) {
        opened.close(|_| {});
    }

    fn changed(&self, _: MainThread, changes: &[Change]) {
        let browser = self.0.browser.borrow().clone();
        let window = self.0.window.borrow().clone();
        let (Some(browser), Some(window)) = (browser, window) else {
            return;
        };
        for change in changes
            .iter()
            .filter(|change| change.browser.as_ref() == Some(&browser))
        {
            match (change.kind, change.tab) {
                (ChangeKind::Tabs, _) => show_active_tab(&window, &browser),
                (ChangeKind::Tab, Some(tab))
                    if change.tab_fields.contains(TabFields::TITLE)
                        && Some(tab) == browser.active_tab() =>
                {
                    window.setTitle(&NSString::from_str(&tab.title()));
                }
                _ => {}
            }
        }
    }

    fn browser_closed(&self, mt: MainThread, closed: Browser) {
        if self.0.browser.borrow().as_ref() == Some(&closed) {
            mt.quit();
        }
    }
}

fn main() {
    let data = format!(
        "{}/Library/Application Support/MyBrowser",
        std::env::var("HOME").unwrap()
    );
    let state = Rc::new(State::default());
    let status = wren::run(Startup::new(data, Keychain::Mock), MyBrowser(state.clone()));
    drop(state);
    std::process::exit(if status == ExitStatus::Normal {
        0
    } else {
        status as i32
    });
}
```

Key differences in Rust:

- Callbacks are methods on a type implementing `wren::App`, taking `&self`. Because some callbacks can fire re-entrantly, store mutable state in `RefCell` and keep borrows brief.
- Every callback receives a `MainThread` token proving execution on Chromium's main thread. App-wide calls like `open_profile` and `quit` live on `MainThread`.
- `tab.view()` returns a `NativeView`, which converts into an `NSView` via `objc2` (or an `HWND` on Windows).
- In this minimal Rust example, clicking the window's close button hides the window without closing the Browser; press ⌘Q to quit, or attach an `NSWindowDelegate` using `objc2::define_class!` to call `browser.close(...)`.

Build, bundle, and run:

```sh
wren install
cargo build --release
wren bundle --incremental --executable target/release/my-browser \
  --manifest wren-app.json --output MyBrowser.app
open MyBrowser.app
```

By default the `wren` crate locates the runtime at `.wren/runtime`. Set `WREN_RELEASE_DIR` to override that path.

## The Rust app on Windows

On Windows, your app compiles as a DLL rather than a standalone executable. Wren Runtime's host executable (renamed and stamped with your app metadata by `wren bundle`) loads your DLL and invokes its exported `WrenAppMain` entry point, generated by `wren::app_main!`. Your `wren::App` implementation is identical to macOS; only window management changes. Each tab's view is a native `HWND`, which you attach to your window with `SetParent` and size with `SetWindowPos`.

Use the same `wren-app.json`, and create `Cargo.toml`:

```toml
[package]
name = "my-browser"
version = "0.1.0"
edition = "2024"

# Wren Runtime's executable loads the app as a DLL.
[lib]
crate-type = ["cdylib"]

[dependencies]
wren = { path = ".wren/runtime/wren-rust" }

[dependencies.windows]
version = "0.62"
features = [
  "Win32_Foundation",
  "Win32_Graphics_Gdi",
  "Win32_System_LibraryLoader",
  "Win32_UI_HiDpi",
  "Win32_UI_WindowsAndMessaging",
]
```

By default, a Rust DLL dynamically links against Microsoft's Visual C++ runtime (`vcruntime140.dll`), which is not installed on every Windows PC. Link the C runtime statically instead using `.cargo/config.toml`:

```toml
[target.x86_64-pc-windows-msvc]
rustflags = ["-C", "target-feature=+crt-static"]
```

Create `src/lib.rs`:

```rust
use std::cell::RefCell;
use std::rc::Rc;

use windows::Win32::Foundation::{HWND, LPARAM, LRESULT, RECT, WPARAM};
use windows::Win32::System::LibraryLoader::GetModuleHandleW;
use windows::Win32::UI::HiDpi::GetDpiForSystem;
use windows::Win32::UI::WindowsAndMessaging::{
    CW_USEDEFAULT, CreateWindowExW, DefWindowProcW, DestroyWindow, GetClientRect, HWND_MESSAGE,
    IsWindow, IsWindowVisible, RegisterClassW, SW_SHOW, SWP_NOACTIVATE, SWP_NOZORDER, SetParent,
    SetWindowPos, SetWindowTextW, ShowWindow, WINDOW_EX_STYLE, WM_CLOSE, WM_SIZE, WNDCLASSW,
    WS_CLIPCHILDREN, WS_OVERLAPPEDWINDOW,
};
use windows::core::{HSTRING, w};
use wren::{
    App, Browser, BrowserType, Change, ChangeKind, ExitStatus, Keychain, MainThread, NativeView,
    Profile, Startup, TabFields,
};

#[derive(Default)]
struct State {
    profile: RefCell<Option<Profile>>,
    browser: RefCell<Option<Browser>>,
    window: RefCell<Option<HWND>>,
    // The active tab's view, a child window of `window`.
    shown: RefCell<Option<HWND>>,
}

thread_local! {
    // For the window procedure, which Windows calls on the main thread.
    static STATE: Rc<State> = Rc::new(State::default());
}

fn fill_client(window: HWND, view: HWND) {
    let mut client = RECT::default();
    unsafe {
        let _ = GetClientRect(window, &mut client);
        let _ = SetWindowPos(
            view,
            None,
            0,
            0,
            client.right,
            client.bottom,
            SWP_NOZORDER | SWP_NOACTIVATE,
        );
    }
}

impl State {
    fn show_active_tab(&self) {
        let (Some(window), Some(browser)) = (*self.window.borrow(), self.browser.borrow().clone())
        else {
            return;
        };
        let active = browser
            .active_tab()
            .and_then(|tab| tab.view().map(|view| (tab, HWND(view.as_ptr()))));
        let old = self.shown.replace(active.map(|(_, view)| view));
        if old == active.map(|(_, view)| view) {
            return;
        }
        if let Some(old) = old {
            // Out of sight: the tab is still the Browser's, unless it closed
            // and took its view with it.
            if unsafe { IsWindow(Some(old)) }.as_bool() {
                let _ = unsafe { SetParent(old, Some(HWND_MESSAGE)) };
            }
        }
        let Some((tab, view)) = active else { return };
        unsafe {
            let _ = SetParent(view, Some(window));
            let _ = ShowWindow(view, SW_SHOW);
        }
        fill_client(window, view);
        let _ = tab.focus();
    }

    fn show(&self, browser: Browser) {
        let instance = unsafe { GetModuleHandleW(None) }.unwrap().into();
        let class = WNDCLASSW {
            lpfnWndProc: Some(procedure),
            hInstance: instance,
            lpszClassName: w!("MyBrowserWindow"),
            ..Default::default()
        };
        unsafe { RegisterClassW(&class) };
        // 1100 by 760 points, as on macOS: pixels at the display's scale.
        let scale = |points: i32| points * unsafe { GetDpiForSystem() } as i32 / 96;
        let window = unsafe {
            CreateWindowExW(
                WINDOW_EX_STYLE(0),
                w!("MyBrowserWindow"),
                w!("My Browser"),
                WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                CW_USEDEFAULT,
                CW_USEDEFAULT,
                scale(1100),
                scale(760),
                None,
                None,
                Some(instance),
                None,
            )
        }
        .unwrap();
        browser.attach_to_view(unsafe { NativeView::from_raw(window.0) });
        *self.browser.borrow_mut() = Some(browser);
        *self.window.borrow_mut() = Some(window);
        self.show_active_tab();
        unsafe {
            let _ = ShowWindow(window, SW_SHOW);
            // Windows applies the launcher's show state to an app's first
            // call, so one started hidden, as by an installer, asks again.
            if !IsWindowVisible(window).as_bool() {
                let _ = ShowWindow(window, SW_SHOW);
            }
        }
    }
}

unsafe extern "system" fn procedure(
    window: HWND,
    message: u32,
    wparam: WPARAM,
    lparam: LPARAM,
) -> LRESULT {
    match message {
        WM_SIZE => {
            if let Some(view) = STATE.with(|state| *state.shown.borrow()) {
                if unsafe { IsWindow(Some(view)) }.as_bool() {
                    fill_client(window, view);
                }
            }
            LRESULT(0)
        }
        WM_CLOSE => {
            // Closing the Browser quits the app (browser_closed).
            if let Some(browser) = STATE.with(|state| state.browser.borrow().clone()) {
                browser.close(|_| {});
            }
            LRESULT(0)
        }
        _ => unsafe { DefWindowProcW(window, message, wparam, lparam) },
    }
}

struct MyBrowser(Rc<State>);

impl App for MyBrowser {
    fn ready(&self, mt: MainThread) {
        let state = self.0.clone();
        mt.open_profile(None, move |result| {
            let Ok(profile) = result else {
                return mt.quit();
            };
            *state.profile.borrow_mut() = Some(profile.clone());
            profile.create_browser("https://example.com", move |result| match result {
                Ok(browser) => state.show(browser),
                Err(_) => mt.quit(),
            });
        });
    }

    fn browser_opened(&self, _: MainThread, opened: Browser, _: BrowserType, _: Option<Browser>) {
        opened.close(|_| {});
    }

    fn changed(&self, _: MainThread, changes: &[Change]) {
        let browser = self.0.browser.borrow().clone();
        let window = *self.0.window.borrow();
        let (Some(browser), Some(window)) = (browser, window) else {
            return;
        };
        for change in changes
            .iter()
            .filter(|change| change.browser.as_ref() == Some(&browser))
        {
            match (change.kind, change.tab) {
                (ChangeKind::Tabs, _) => self.0.show_active_tab(),
                (ChangeKind::Tab, Some(tab))
                    if change.tab_fields.contains(TabFields::TITLE)
                        && Some(tab) == browser.active_tab() =>
                {
                    let _ = unsafe { SetWindowTextW(window, &HSTRING::from(tab.title())) };
                }
                _ => {}
            }
        }
    }

    fn browser_closed(&self, mt: MainThread, closed: Browser) {
        if self.0.browser.borrow().as_ref() == Some(&closed) {
            mt.quit();
        }
    }
}

fn app() -> ExitStatus {
    let data = format!("{}\\MyBrowser", std::env::var("LOCALAPPDATA").unwrap());
    let state = STATE.with(Rc::clone);
    let status = wren::run(Startup::new(data, Keychain::Mock), MyBrowser(state.clone()));
    // Wren Runtime's objects go before it ends, as on macOS, and the window
    // with them.
    state.browser.take();
    state.profile.take();
    state.shown.take();
    if let Some(window) = state.window.take() {
        let _ = unsafe { DestroyWindow(window) };
    }
    status
}

wren::app_main!(app);
```

Build, bundle, and run, in PowerShell:

```powershell
wren install
cargo build --release
wren bundle --dll target\release\my_browser.dll --manifest wren-app.json --output MyBrowser
.\MyBrowser\MyBrowser.exe
```

`wren bundle` creates the `MyBrowser` folder containing `MyBrowser.exe`, your DLL, and Wren Runtime's files. Distribute the entire folder; see [The `wren` CLI](wren-cli.md#bundling-on-windows) for icons, version metadata, code signing, and Windows installers.

## Troubleshooting

- **The app exits immediately:** Run the binary directly from a terminal (`MyBrowser.app/Contents/MacOS/MyBrowser`, or `MyBrowser\MyBrowser.exe` on Windows) to read stderr. Invalid `Startup` fields print the exact cause.
- `run` returns `.apiMismatch` / `ExitStatus::ApiMismatch`: The executable (or DLL) was compiled against a different release than the one bundled with it. Run `wren install`, rebuild, and re-bundle.
- `run` returns `.alreadyRunning` / `ExitStatus::AlreadyRunning`: Another instance of your app is already using the same `userDataDirectory`. Only one process can hold a data directory at a time.
- **The window is blank:** Check that the active tab's view was added to the window's content view, is not hidden, and has a non-zero frame.
- **Popups or DevTools flash and close:** Every popup and undocked DevTools window arrives in `browserOpened`, which the starter app closes immediately.

## Setting up a coding agent

Each release ships an `AGENTS.md` tailored for coding agents. Because `.wren/` is gitignored, most search tools skip it by default. Add this short pointer to your project's own `AGENTS.md` or `CLAUDE.md`:

```markdown
## Wren Runtime

This app uses Wren Runtime, linked at `.wren/runtime`. Before editing Wren Runtime code, read `.wren/runtime/AGENTS.md`. The C headers in `.wren/runtime/include/` are the API reference. Search `.wren/runtime` explicitly by path because `.wren` is gitignored.
```

## Installing a release manually

If you prefer not to use `wren install`, download and verify the archive directly. Each release has a package per target: `mac-arm64` and `windows-x64`. On macOS, use `curl` or `gh`, not a web browser, so macOS does not quarantine `bin/wren`:

```sh
curl -fLO https://github.com/MultiboxLabs/wren-runtime/releases/download/v0.9.0/wren-runtime-0.9.0-mac-arm64.zip
curl -fLO https://github.com/MultiboxLabs/wren-runtime/releases/download/v0.9.0/SHA256SUMS
shasum -a 256 --ignore-missing -c SHA256SUMS
ditto -x -k wren-runtime-0.9.0-mac-arm64.zip ~/wren-runtimes
mkdir -p .wren && ln -s ~/wren-runtimes/wren-runtime-0.9.0-mac-arm64 .wren/runtime
echo '*' > .wren/.gitignore
```

On Windows, extract the `windows-x64` archive and link `.wren\runtime` to it using a directory junction (`New-Item -ItemType Junction`), which works without Developer Mode.

## Before you ship

The starter app leaves branding and security settings at their development defaults. Before shipping to users, configure:

- **Product identity:** Set `productName`, `productIconPNG` (plus dark/SVG variants if available), `copyright`, `companyName`, `helpURL`, and `appVersion` in `Startup` so Settings, About, and dialogs show your app instead of "Chromium".
- **System keychain:** Switch from `.mock` to `.system` with a permanent `keychainName`. Cookies and passwords encrypted with `.mock` cannot be decrypted later with `.system`. (On Windows both use Chromium's Windows-protected key, and `keychainName` is ignored.)
- **Bundle metadata and signing:** Set `icon`, `version`, and `copyright` in `wren-app.json` (and `urlSchemes` on macOS). On macOS, sign with a Developer ID using `wren bundle --identity` and notarize with `wren notarize`; on Windows, sign with Authenticode using `wren bundle --identity` or `--sign-command`, and set `company` too. See [The `wren` CLI](wren-cli.md).

## Next steps

- [How a Wren Runtime app works](architecture.md) covers the object model, change notifications, and callback rules.
- [Startup and configuration](startup-and-configuration.md) covers branding, keychain, DRM, and app updates.
- [Windows and tabs](windows-and-tabs.md) shows how to build a real tab strip, popups, splits, and DevTools.
- [HTML UI and web views](html-ui-and-web-views.md) shows how to draw your entire browser UI in HTML and TypeScript.
