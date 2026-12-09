# Wren Runtime 0.7.0

Wren Runtime 0.7.0 moves to Chromium `159.0.8154.59`. Your app can now bind every key in one shortcut list, run Chromium's commands from code, decide where a page's new tabs and windows open, and take pictures of the page in a `<wren-view>`. This release also includes the fixes from the 0.6.1, 0.6.2 and 0.6.3 prereleases.

## Updating from 0.6.0

1. Set `"wren"` in `wren-app.json` to `"0.7.0"`, and run `wren install`.
2. Make the changes `docs/compatibility.md` lists under v0.7.0.
3. Build and bundle your app again.

## Highlights

**One list for every shortcut.** Your app now binds its keys in one list, with `Wren_SetShortcuts`, and each entry runs before the page, after it, or after the page's text editing, as Chrome decides. `Wren_GetDefaultShortcuts` gives Chrome's keys for every command Wren Runtime names, and `on_shortcut` tells you when an entry runs. See `WrenKeyboard.h` and `docs/keyboard.md`.

**Every key in a page.** With `on_key`, your app hears each key going down and up in its tabs' and web views' pages. It hears a key before the page does, and can keep it from the page, and again after, with whether the page used it.

**Chromium's commands from code.** You can now run Chromium's commands on a Browser you name, with `Wren_RunChromiumCommand`, read whether each is on with `Wren_IsChromiumCommandEnabled`, and hear when that changes from `WREN_CHANGE_CHROMIUM_COMMANDS`. There are 27 more commands, such as Print, Save Page As, Translate, Copy URL, Select Tab 1 to 8 and Settings. See `WrenCommands.h`.

**Where a page's new tabs and windows open.** Before Chromium makes a Browser for a page's new tab or window, `on_open_tab` now asks your app where it goes: a tab in one of your Browsers, a new Browser, a new popup, or nowhere. A Shift-click can then open as a tab, with no window made and thrown away. See `WrenNavigation.h`.

**Pictures of the page in a `<wren-view>`.** A page can now take a picture of the page in one of its `<wren-view>` elements, on the GPU, with `capture()`. With `closePicture` set, it gets a picture of the tab's last frame whenever the tab closes, in a `wrenviewclose` event, so your UI can animate the close. See `docs/wren-view.md`.

**A `<wren-view>` that resizes without flicker.** With `waitForPage` set, a resized `<wren-view>` holds its last frame until its page has drawn at the new size, up to four frames, as an iframe does. `whenDrawn()` tells your page when the page in the element has drawn, so it can take away a cover at the right moment.

## Other new features

- `focus()` on a `<wren-view>` gives the page in it the keyboard.
- Chromium's QR code bubble now asks `on_popover` first, as `WREN_POPOVER_QR_CODE`, and `Wren_CopyQRCodePNG` gives you Chrome's picture of a QR code for any text.
- `<wren-view>` now works on a page whose `Content-Security-Policy` forbids inline scripts.
- The C API and the Rust SDK also run on Windows on x64, and the headers and the guides say where Windows differs. There's no Windows release yet.

## Breaking changes

`docs/compatibility.md` explains how to update for each of these, in C, Swift and Rust.

- Menu items no longer have keys of their own. `WrenMenuItem`'s `key`, `modifiers` and `hidden` are gone, and so is `WrenMenuModifier`. An item shows the key of its entry in your shortcut list.
- Chrome's keys now run as in Chrome, before or after the page, whether or not your menu has the command. A page can no longer keep ⌘W from closing its tab.
- `WrenTabState.opened_for_navigation` is now `opened_for_request`, and also names the `on_open_tab` request that opened a tab.
- `WrenStartup.development_switches` is now `chromium_switches`.
- A `<wren-view>` that its page moves with `insertBefore` now keeps the tab's page, and the tab reports no change.
- `Wren_FocusWebView` now takes the keyboard from a tab in one of the web view's elements. So does `Wren_SetBrowserBackgrounded(true)`, for the Browser's tabs in elements.
- `Wren_SetExtensionPinned` and `Wren_MoveExtension` now take internal extensions, and the pinned list now includes them.
- A Profile that Chromium loads by itself, such as the startup Profile, now stays loaded until its first Browser opens.
- Several enums and structs have new members, including a new change kind, a new popover kind and new commands. A `switch` or `match` without a default case, or a Rust struct literal, may need updating.

## Other changes

- Chromium is now `159.0.8154.59`, up from `158.0.8127.37`.
- Chromium 159 removes the `top-level-storage-access` permission, so your app no longer sees it in a permission request or a site's permissions. It also removes the Protected Audience APIs.
- Chromium 159 shows no Autocomplete or datalist suggestions on a page whose scheme isn't http, https, data or about, as Chrome 159 does. A page on your app's own scheme gets none.
- `Wren.h` is split into headers by subject, such as `WrenStartup.h`, `WrenKeyboard.h` and `WrenCommands.h`. `Wren.h` still includes them all, and no name changed.
- Quitting your app while every core is busy no longer takes up to 10 seconds longer.
- Both samples use the new APIs.

## Fixes

- A native context menu over a tab in a `<wren-view>` now opens at the click. In 0.6.0 it sometimes opened above and to the left of it, by the element's offset.
- Your app no longer aborts at startup with `Detected dangling raw_ptr in unretained` when a Profile closes while Chromium loads its text-to-speech engine.
- A tab's page in a `<wren-view>` no longer goes black during a card payment's 3-D Secure check, and your app no longer crashes when the payment ends.

## Known issues

- If your app is opened twice at almost the same moment, the second copy can sometimes start instead of handing over to the first.
- If your app lets go of a Profile it opened, with no Browser of it open, and opens it again straight away, the Profile's pages may never load. Keep your reference to a Profile you'll want again soon.
- A few places still show Chromium's name or artwork: three error messages, some icons, and some translations.
- Chromium's crash handler keeps running for over a minute after your app quits.
- Signing with a real identity and provisioning profile hasn't been tested yet, and neither has a Sparkle update of an app signed with a Developer ID.
- A tab kept out of the session still comes back if it was in a tab group.
- Swiping back over a tab in a `<wren-view>` sometimes fails while the page has a non-passive `wheel` listener.
- A bundled app creates an empty `~/Library/Application Support/<name>` folder.
- A page's `<geolocation>` and `<usermedia>` elements show Chromium's own prompt instead of asking your app.

`docs/limitations.md` lists what Wren Runtime can't do yet.

## Versions

| Part                       | Version                               |
| -------------------------- | ------------------------------------- |
| Chromium                   | `159.0.8154.59`, patch revision `117` |
| `WREN_API_VERSION`         | `102`                                 |
| `WREN_UNSTABLE_UI_VERSION` | `5`                                   |
| macOS                      | 13 or later, Apple silicon            |
| Rust SDK                   | Rust `1.85` or later                  |

Newer Chrome releases include security fixes that this one doesn't. If your app shows pages from the open web, update to the next Wren Runtime release when it's available.
