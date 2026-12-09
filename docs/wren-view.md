# Handling a `<wren-view>`

Once your page shows tabs in `<wren-view>` elements ([Views in a web view](views-in-web-views.md)), your UI changes around them: tabs switch, sidebars dock, peeks expand, splits close and lists reorder. This page shows how to keep each tab's page looking right through all of it, with no blank frames, no stretched or misplaced pages, and no flicker.

The rule underneath everything here: a tab's page is laid out at its element's size. Each new size means the page lays itself out and draws again, which takes it a frame or more. A new place, a clip, or a change of what covers the element costs the page nothing.

## Switching tabs

Keep an element for every tab of the window, and give the background ones the `hidden` attribute. A hidden element keeps its tab's page, so a switch only changes which elements are hidden, and the tab you switch to shows at once, as it last drew. Chromium treats a tab in a hidden element as Chrome treats a background tab: its timers slow, it may be frozen or discarded, its media plays on, and it doesn't take clicks.

`hidden` doesn't take the element out of your layout or change its size, so place and size every element yourself, hidden or not, as a native app sets a tab view's frame. The tab you switch to then never has to lay itself out again. Stack the elements in one place, such as in one grid cell, and keep each at the size its tab has when shown:

```css
.pages {
  display: grid;
}
.pages > wren-view {
  grid-area: 1 / 1;
}
```

A split needs no element of its own. Show both tabs' elements side by side, with a divider of your own between them, and keep them at their halves while the split is hidden. A click or a key in the side that isn't active makes it the active tab, as in a native window, and you hear about it as a change.

`tab.focus()` gives the keyboard to the tab inside the web view. Give the newly active tab the keyboard when it becomes active, as Chrome does. A tab that's already in its element has `state().inElement` true, and `focus()` reaches it at once. A tab whose element is new gets its page a moment after your page asks for it. Its `state().inElement` then turns true, and `changed` reports `.inElement`, so give it the keyboard at that change.

`webView.focus()` takes the keyboard back from a tab in one of its elements and gives it to your page, with no element of your page focused, as when your page needs a key itself, such as for ⌘L or a prompt. Don't call it just because your window became key: the window keeps what had its keyboard, so the tab that had it still does. A Browser you put in the background gives up the keyboard the same way, so its tab doesn't take the keys while another workspace is in front.

You can also change one element's `data-id` to show another tab. That moves the tab's page out of the element and the other tab's in, which costs more. The page you show stays empty until it has drawn, and its canvases stay blank until the page draws to them again, which some pages do only on input. A side panel's element works this way, and keeps the old panel showing until the new one has drawn.

## Resizing at once

When an element changes size once, such as when a sidebar docks or a split closes, set `waitForPage` on it. The web view then holds its next frame until the tab's page has drawn at the new size, as Chrome waits for an iframe, so the first frame at the new size shows the page laid out for it:

```ts
const view = document.querySelector<HTMLWrenViewElement>("wren-view")!;
view.waitForPage = true;
```

Without it, the web view doesn't wait. For a frame or two it shows the page's last frame, laid out for the old size, at the element's new top left, with a strip of the element's background where the page doesn't reach. That's right for a size that changes on every frame, such as while the user drags a divider, because waiting at every frame would make the drag lag. Turn it off for the drag, and on again after:

```ts
divider.addEventListener("pointerdown", () => (view.waitForPage = false));
divider.addEventListener("pointerup", () => (view.waitForPage = true));
```

The wait is up to four frames, as an iframe's is. A page slower than that shows its last frame once the time runs out, so a cover over the page, as in the next section, still helps for a slow page.

A move or a clip never waits, with or without `waitForPage`, because neither asks anything of the page.

## Animating a size

Don't animate the element's `width` or `height`. Each frame would be a new size, and the page would lay itself out and draw again every frame, a frame or more behind your animation.

Lay the page out once, at the size it ends at, and animate a clip instead. A tab's page draws all of itself inside the web view's window, however your page clips its element, so the part you uncover is already drawn. Chrome animates its side panel this way. Put the element at its final size inside a box with `overflow: hidden`, and animate the box:

```css
.panel {
  overflow: hidden;
  transition: width 350ms cubic-bezier(0.8, 0, 0.2, 1);
}
.panel > wren-view {
  width: 360px;
  height: 100%;
}
```

```ts
panel.style.width = "0px";
await view.whenDrawn(); // the page is laid out at 360 wide
panel.style.width = "360px";
```

A `clip-path` works the same way. Change the element's own size only where the layout settles, and set `waitForPage` for that one change.

## Knowing when a page has drawn

`whenDrawn()` resolves `true` once the element's page has drawn at the element's size, as your page laid it out when you called it, and that frame is on screen. Use it to time anything that covers a page while it resizes, in place of a guessed delay:

```ts
cover.hidden = false; // a picture of the page, over the element
Object.assign(view.style, { left: "0px", width: "100%" });
if (await view.whenDrawn()) {
  cover.hidden = true;
}
```

It resolves `false` for an element that shows nothing, a page that's hidden, discarded or crashed, or no such frame within a second, so a hung page never holds your UI. Take the cover away then too.

## Moving an element in your page

You can move an element anywhere in your page, and it keeps its tab, as long as it's back in the page before the task that moved it ends. `insertBefore`, `append` and `moveBefore` all keep the page, with no new layout and no blank frame. That's what a framework does when it reorders a keyed list.

An element you take out and put back later is a new element to Chromium. The tab's page leaves it, shows nowhere until the element is back, and then draws again, its canvases blank until the page draws to them. To hide a tab for a while, use `hidden` instead.

## Pictures of a page

`capture()` gives your page a picture of the page an element shows, as an `ImageBitmap`. Viz copies the last frame on the GPU, with no readback, so a picture takes a few milliseconds, and your page can draw it in a canvas or upload it to WebGL, for an animation of your own:

```ts
const picture = await view.capture({ maxWidth: 800 });
if (picture) {
  gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, picture);
  picture.close();
}
```

The picture is the tab's page alone, with no DevTools, or the side panel's page. It's `null` for an element that shows nothing, a hidden or discarded page, or no frame within a second. A picture lasts until you call its `close()` or drop it, even after its tab has closed, and holds GPU memory until then, so close each one when you're done with it.

Where the DisableScreenshots policy is set, `capture()` rejects with a `NotAllowedError`. Pass `ignorePolicy: true` only for a picture that stays in your UI, such as an animation.

### A picture of every close

Set `closePicture` and every close of the element's tab gives you a picture of its last frame, however the close started: your page, a menu, a keyboard shortcut, `window.close()` or an extension. Until the picture comes, the element keeps showing that frame, as long as it stays in your page. Then it fires `wrenviewclose`:

```ts
view.closePicture = { maxWidth: 800 };
view.addEventListener("wrenviewclose", (event) => {
  animateAway(event.picture); // null if there's no picture
  view.remove();
});
```

Keep the element in your page until the event comes, and take it out in the event's handler, as you start to draw the picture. Both then change in the same frame. If you take the element out earlier, whatever is behind it shows until the picture comes.

The tab has closed by then, and the tab behind it takes clicks. A close the page cancels with "Leave site?", and a tab that moves to another window, fire nothing.

## With React and other frameworks

A framework keeps your elements for you, which mostly does the right thing. These are the cases to get right:

- **Key each element by its tab,** such as `key={tab.id}`, and keep one element for each tab while the tab exists. Reordering the list then moves the elements, which keeps their pages.
- **Don't swap `data-id` to switch tabs.** Rendering one element whose `data-id` follows the active tab moves pages in and out on every switch. Render an element per tab, and set `hidden` on the ones in the background.
- **Mind what unmounts.** An element the framework unmounts leaves the page, and its tab's page goes back to its own view. A conditional wrapper around the element, or a key that changes, unmounts it. Move the condition into `hidden`.
- **Set properties after mounting.** `waitForPage` and `closePicture` are properties of the element, so set them from a ref, or use the `wait-for-page` attribute in your markup.
- **Re-renders cost nothing.** A render that leaves the element's attributes and place as they were doesn't touch its page.

## The names in Swift, Rust and C

| Swift | Rust | C |
| --- | --- | --- |
| `tab.focus()` | `BrowserTab::focus` | `Wren_FocusTab` |
| `tab.state().inElement` | `TabState::in_element` | `WrenTabState.in_element` |
| `.inElement` in `changed` | `TabFields::IN_ELEMENT` | `WREN_TAB_FIELD_IN_ELEMENT` |
| `webView.focus()` | `WebView::focus` | `Wren_FocusWebView` |
