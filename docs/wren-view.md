# Embedding tabs with `<wren-view>`

When you build your browser's UI in a `WebView` created with `embedsViews: true`, you place live browser tabs and side panels directly inside your HTML layout using the `<wren-view>` element:

```html
<wren-view data-id="tab-5"></wren-view>
<wren-view data-id="sidepanel-2"></wren-view>
```

- `data-id="tab-<tab.id>"` hosts that tab's page (including docked DevTools when open).
- `data-id="sidepanel-<browser.id>"` hosts that Browser's active side panel.
- Style `<wren-view>` like any block element (`display: block` and explicit dimensions).

This guide explains how to switch tabs, handle focus, resize without flicker, animate layouts, and capture GPU frames cleanly.

## Switching tabs without blank frames

Keep one `<wren-view>` element mounted for every tab in the window, and add the `hidden` attribute to background tabs.

- A `hidden` `<wren-view>` keeps its tab attached at its laid-out size, stops painting it, and marks the tab as a background tab in Chromium (throttling timers, allowing freezing/discarding, keeping audio playing, and ignoring pointer input).
- Switching tabs only flips `hidden` attributes, so the newly active tab appears immediately at its last drawn frame with no re-layout.
- Because `hidden` on `<wren-view>` uses `visibility: hidden` rather than removing the element from layout, stack all tab views in the same grid cell so every tab stays sized to the viewport:

```css
.pages {
  display: grid;
}
.pages > wren-view {
  grid-area: 1 / 1;
}
```

- **Avoid swapping one element's tab.** Reassigning `data-id` on a single `<wren-view>` detaches one tab and attaches another, leaving the element blank until the new page repaints (and clearing WebGL/2D canvases until the page redraws them).
- **Split tabs:** Render both tabs' `<wren-view>` elements side by side with your own divider between them. Clicking or typing in the inactive pane activates that tab automatically and notifies your app via `.tabs`.

## Before the page draws (`:state(drawn)`)

A `<wren-view>` paints nothing until its page presents its first frame on screen, so whatever sits behind the element shows through while a new tab loads. Once that first frame appears, the element matches the CSS custom state `:state(drawn)`. It drops that state if the element switches to another page or becomes empty (for example, when a side panel swaps panels or `data-id` changes).

Apply a placeholder background only while the element does not match `:state(drawn)`:

```css
wren-view {
  border-radius: 12px;
}
wren-view:not(:state(drawn)) {
  background: black;
}
```

Avoid leaving a solid background behind a rounded `<wren-view>` once it has drawn (either on the `<wren-view>` itself or on a container behind it). Because the embedded page's rounded corners are anti-aliased independently from your HTML, a background of the same shape bleeds through as a faint halo around each corner.

## Showing your UI through a page (`transparent`)

Add the `transparent` attribute (or set `view.transparent = true`) to let your UI show through wherever the embedded page does not paint a background:

```html
<wren-view data-id="tab-5" transparent></wren-view>
```

- Works on both tabs and side panels, can be toggled at any time, and persists across navigations. If a tab leaves the `<wren-view>`, it returns to opaque rendering.
- **Opaque page backgrounds still cover your UI.** Most websites explicitly paint a background color. To make those transparent as well, override their background with [Page styles and scripts](page-styles-and-scripts.md).
- **Watch out for contrast issues.** Pages with no explicit background assume a white canvas, so dark text can become unreadable over a dark app background. Wren Runtime does not detect this automatically, so enable `transparent` only on tabs where you control or expect transparency.
- Pointer events on transparent areas still go to the embedded tab, not to HTML behind it.
- When DevTools is docked inside the tab, transparency applies only to the page area while DevTools stays opaque.
- `capture()` preserves alpha transparency.
- Do not leave a persistent background color on a transparent `<wren-view>` after it draws, or it will show through the page.

To fade an entire tab in or out, animate CSS `opacity` on the `<wren-view>` element instead.

## Keyboard focus

- Call `tab.focus()` from native code, or `element.focus()` from JavaScript, to move keyboard focus into the embedded tab.
- A newly created `<wren-view>` attaches its tab asynchronously a moment after mounting. Watch `.tab` with `tabFields.contains(.inElement)` (reading `tab.state().inElement`) and call `tab.focus()` once `inElement` becomes `true`.
- Call `webView.focus()` from native code when your HTML chrome needs keyboard focus back (for example after Command-L to focus your address bar). Do **not** call `webView.focus()` simply because the window became key; the window remembers whichever tab or input last had focus, including while it is minimized.

## Resizing cleanly (`waitForPage` and `whenDrawn`)

Every time a `<wren-view>` changes size, the embedded page has to lay out and paint a new frame. Moving or clipping the element costs the page nothing.

- **One-off resizes (sidebar toggle, split open/close):** Set `view.waitForPage = true` (or the `wait-for-page` HTML attribute). The web view holds its next frame until the tab has drawn at the new size (up to a 4-frame deadline), eliminating white strips or stretched frames.
- **Continuous resizes (dragging a divider):** Turn `waitForPage` off during the drag so the divider stays 60/120 fps, then turn it back on when the pointer releases. Call `setPointerCapture` so the divider keeps receiving pointer moves and the release even if the cursor passes over a tab:

```ts
divider.addEventListener("pointerdown", (event) => {
  divider.setPointerCapture(event.pointerId);
  view.waitForPage = false;
});
divider.addEventListener("lostpointercapture", () => {
  view.waitForPage = true;
});
```

- **Animating a resize:** Never animate `width` or `height` on `<wren-view>` directly. Instead, size the `<wren-view>` to its final width inside a wrapper with `overflow: hidden` (or `clip-path`), wait for `await view.whenDrawn()`, and animate the wrapper's clip.
- **Synchronizing covers:** `await view.whenDrawn()` resolves to `true` once the tab's frame at the element's current laid-out size is on screen (or `false` if hidden, crashed, discarded, or timed out after 1 second). Use it to hide a snapshot overlay once a resize finishes. It also works while the element is at `opacity: 0` or under an opaque cover, where it means the tab is ready to show.

## Reordering elements in React and other frameworks

Moving an existing `<wren-view>` within the DOM inside the same JavaScript task (`insertBefore`, `append`, `moveBefore`, or reordering a keyed React list) keeps the tab attached with no re-layout or blank frame.

Unmounting and remounting the element across ticks detaches the tab. In React, Vue, or Solid:

1. Key every `<wren-view>` by `tab.id` (`key={tab.id}`).
2. Toggle `hidden` instead of conditionally unmounting `<wren-view>`.
3. Set `.waitForPage` and `.closePicture` via a `ref` (or `wait-for-page` attribute).

## Capturing snapshots and close animations

### On-demand GPU capture (`capture()`)

`await view.capture({ maxWidth, maxHeight, ignorePolicy })` copies the tab's latest composited frame on the GPU without CPU readback and returns an `ImageBitmap` (or `null` if hidden, crashed, or unavailable). Draw it to a `<canvas>` or upload it to WebGL, and always call `bitmap.close()` when finished to release GPU memory.

```ts
const picture = await view.capture({ maxWidth: 800 });
if (picture) {
  ctx.drawImage(picture, 0, 0, canvas.width, canvas.height);
  picture.close();
}
```

- Protected DRM frames are blanked in captures.
- If the enterprise `DisableScreenshots` policy is active, `capture()` rejects with `NotAllowedError` unless `ignorePolicy: true` is passed (use `ignorePolicy: true` only for transient in-app UI animations, never for saving or sharing).

### Close animations (`closePicture` and `wrenviewclose`)

Set `view.closePicture` to automatically capture a tab's final frame whenever it closes (whether triggered by your UI, a shortcut, a menu, `window.close()`, or an extension). The element freezes on that final frame until the `wrenviewclose` event fires with `event.picture`:

```ts
view.closePicture = { maxWidth: 800 };
view.addEventListener("wrenviewclose", (event) => {
  animateTabClosing(event.picture); // ImageBitmap or null
  view.remove();
});
```

Keep the `<wren-view>` in the DOM until `wrenviewclose` fires, then remove it in the same frame you start your animation. Closes cancelled by `beforeunload`, and tabs moved to another Browser, do not fire `wrenviewclose`.

## Related native APIs

| Swift | Rust | C |
| --- | --- | --- |
| `tab.focus()` | `BrowserTab::focus` | `Wren_FocusTab` |
| `tab.state().inElement` | `TabState::in_element` | `WrenTabState.in_element` |
| `.inElement` in `changed` | `TabFields::IN_ELEMENT` | `WREN_TAB_FIELD_IN_ELEMENT` |
| `webView.focus()` | `WebView::focus` | `Wren_FocusWebView` |

## Header and type reference

- [`WrenWebView.h`](../include/WrenWebView.h)
- `page/wren.d.ts` (included in every Wren Runtime release)
