# HTML UI and web views

A `WebView` is a Chromium-rendered page that your app places directly in a window without creating a tab or a Browser. You can use web views to build:

- An entire browser chrome in HTML, CSS, and TypeScript (tabs, address bar, sidebar, split panes, custom popovers), embedding live tabs inside it with `<wren-view>`.
- Hybrid native + web windows (for example, an AppKit or Win32 window with an HTML sidebar, command palette, or onboarding panel).

## Creating a web view

Create a `WebView` in a Profile with a starting URL and the capabilities it needs, then place `webView.view` (`NSView` on macOS, child `HWND` on Windows) in your window. Keep a strong reference to the `WebView` for as long as it is shown; destroying it removes its view from the window.

**Swift**

```swift
let ui = WebView(
    profile: profile,
    url: "app://ui/index.html",
    kind: .browserUi,
    disallowUserDevToolsActivation: true,
    embedsViews: true,
    messages: true,
    anchors: true,
    dragsWindow: true,
    wheelPhases: true
)!
window.contentView = ui.view
```

**Rust**

```rust
let mut options = wren::WebViewOptions::default();
options.kind = wren::WebViewKind::BrowserUi;
options.disallow_user_devtools_activation = true;
options.embeds_views = true;
options.messages = true;
options.anchors = true;
options.drags_window = true;
options.wheel_phases = true;

let ui = wren::WebView::new(&profile, "app://ui/index.html", &options)
    .expect("a valid URL, options and open Profile");
```

### Capabilities (`WebView(...)` / `WebViewOptions`)

| Option | Purpose |
| --- | --- |
| `kind` | `.page` (ordinary page visible to remote debugging tools) or `.browserUi` (your app's own chrome, hidden from browser-level DevTools automation by default) |
| `disallowUserDevToolsActivation` | Removes "Inspect" from the web view's context menu so only your app can open its DevTools via `webView.openDevTools()` |
| `embedsViews` | Enables `<wren-view>` elements inside the page so it can host live tabs and side panels (see [Embedding tabs with `<wren-view>`](wren-view.md)) |
| `messages` | Exposes `window.wren` (`invoke`, `on`, `pathForFile`) to trusted pages (see [Page and app messaging](page-messaging.md)) |
| `pageScripts` | Applies the Profile's page styles and scripts to this web view, matching tab behavior (see [Page styles and scripts](page-styles-and-scripts.md)) |
| `anchors` | Allows `<embed type="application/x-wren-anchor" name="...">` marks for Chromium bubbles |
| `dragsWindow` | Regions with CSS `app-region: drag` drag the host window like a native title bar (`app-region: no-drag` punches out interactive buttons) |
| `dragAreaClicks` | Requires `dragsWindow`. Delivers clicks inside `app-region: drag` regions to the page and only starts a window drag once the pointer moves |
| `transparent` | Makes unpainted page background transparent so whatever is behind the view in your window shows through |
| `wrenGlass` | **Experimental.** Enables CSS `-wren-glass` / `-wren-glass-tint` Liquid Glass surfaces on macOS (see below). Includes `wrenBackdropBlur` |
| `wrenBackdropBlur` | Makes `backdrop-filter` blurs look right over a see-through page (see below) |
| `wheelPhases` | Adds `wrenPhase` and `wrenMomentumPhase` to DOM `wheel` events for macOS trackpad gesture detection (see below) |
| `trustedOrigins` | Extra origins (for example `["http://localhost:5173"]`) granted the same privileges as your custom schemes during local development. Keep empty in shipped builds. |

### Trust boundary

Every privileged capability (`embedsViews`, `messages`, `anchors`, `dragsWindow`, `wheelPhases`) is active **only** while the web view is on one of your custom URL schemes (declared in `Startup.schemes`) or on an origin listed in `trustedOrigins`. If the web view ever navigates to an ordinary website, Wren Runtime automatically strips `wren`, `<wren-view>`, anchors, drag regions, and scroll phases. (`transparent`, `wrenGlass`, and `wrenBackdropBlur` remain visual properties of the view itself.)

## Avoiding a blank flash on window open

Watch `webView.changed` (or `.webView` in `AppDelegate.changed`) and wait until `state.drawn == true` before showing your new window, with `webView.view` already inserted and sized inside the window. `state` also tracks `loading`, `loadError`, `crash`, and `devtools`. Read `webView.url` and `webView.title` for the current URL and page title (updates emit `.webView` changes).

To reload after a crash or file change, call `try webView.reload()` or `try webView.load(url)`. To move keyboard focus into the web view, call `try webView.focus()`; in a window that is not yet shown or active, focus moves once it becomes active. To inspect your HTML UI during development, call `try webView.openDevTools()` (opens an undocked `.devtools` Browser via `browserOpened`).

## Anchoring bubbles to HTML elements

When your toolbar lives inside a `WebView`, Chromium still needs to know where to attach native popovers (page info, extension popups, permissions, bookmarks, downloads).

1. Create the web view with `anchors: true`.
2. Place an `<embed type="application/x-wren-anchor" name="location">` inside your HTML button (styled `position: absolute; inset: 0; pointer-events: none;`). The `name` attribute is read when the element is created; to rename it, replace the element.
3. Bind the Browser's anchor to that element:

```swift
try browser.setAnchor(.location, in: ui, element: "location")
try browser.setAnchor(.extensionAction(extID), in: ui, element: "ext-\(extID)")
```

Chromium tracks the element's live position and size in the compositor, so bubbles stay aligned as the layout animates or resizes.

## Window drag regions

With `dragsWindow: true`, any element styled with `app-region: drag` lets the user drag your window (and double-click to zoom/maximize on macOS, unless `dragAreaClicks: true` is also set). Mark buttons, inputs, and tab items inside a drag bar with `app-region: no-drag`.

## Trackpad scroll phases (`wheelPhases`)

With `wheelPhases: true`, trusted pages receive two extra read-only properties on `WheelEvent` (typed in `wren.d.ts`):

- `event.wrenPhase`: `"none" | "may-begin" | "began" | "changed" | "ended" | "cancelled"` (fingers on the trackpad)
- `event.wrenMomentumPhase`: same values (inertial glide after fingers lift)

Events with zero delta and `cancelable === false` signal finger touch-down (`"may-begin"`), lift (`"ended"`/`"cancelled"`), or end of momentum. Use this for swipe-to-go-back gestures, elastic tab-strip overscroll, or snapping drawers.

## Liquid Glass (experimental)

On macOS 26 and later, web views created with `wrenGlass: true` (`wren_glass` in Rust) can paint translucent Apple Liquid Glass surfaces directly in CSS.

1. Check `WebView.canDrawGlass` / `wren::WebView::can_draw_glass()` at startup before enabling `wrenGlass` (on macOS 25 and earlier, or Windows, it returns `false` and CSS falls back to your normal `background`).
2. Style elements with `-wren-glass` (`regular` or `clear`) and optional `-wren-glass-tint: <color>`.

```css
.floating-toolbar {
  background: rgba(255, 255, 255, 0.8); /* fallback when glass is unavailable */
  -wren-glass: regular;
  -wren-glass-tint: rgba(255, 255, 255, 0.15);
  border-radius: 16px;
}
```

Liquid Glass is **experimental** and may change before v1.0. Note that during screen capture or when Reduce Transparency is enabled, macOS automatically falls back from live glass rendering.

## Backdrop blurs

CSS draws a `backdrop-filter` on top of the content it filters. If your page is see-through (for example, over Mica on Windows or a visual effect view on macOS), the blurred copy is see-through too, so the original content shows through it, still sharp.

Create the web view with `wrenBackdropBlur: true` (`wren_backdrop_blur` in Rust) so that only the blurred copy shows. No CSS changes are needed:

- **macOS:** Core Animation draws the blur. In a `transparent` web view, it also blurs the window content behind the view.
- **Windows:** Chromium draws the blur from the page's own content. Whatever is behind the view, such as Mica, shows through but is not blurred.

`wrenGlass` turns this on as well. Elements that are rotated or skewed, or that have their own `filter` or `mix-blend-mode`, keep the standard CSS behavior. Tabs always draw blurs as Chrome does.

## TypeScript types (`wren.d.ts`)

Every release ships `page/wren.d.ts` (see [Getting started](getting-started.md)) declaring `wren`, `<wren-view>` (`HTMLWrenViewElement`), `WrenViewCaptureOptions`, `WrenViewCloseEvent`, `<embed>` `name`, and `WheelEvent.wrenPhase` / `wrenMomentumPhase`. Include it in your UI's `tsconfig.json` `types` or `files` array.

## Header reference

- [`WrenWebView.h`](../include/WrenWebView.h)
