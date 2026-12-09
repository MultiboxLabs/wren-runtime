# The keyboard

Your app's shortcuts live in one list. Each entry is a key, what it runs, and when it runs: before the page sees the key, so no page can take it, or after the page, if the page leaves it. You decide each key as it comes, and your app gets Chrome's keys for Chromium's commands without listing them. Your menus show the list's keys and bind none of their own.

## The default list

An app that never sets a list has Chrome's keys for every command Wren Runtime names, read from Chromium's own tables: ⌘T for a new tab, ⌘W to close it, ⌘1 to ⌘9 for the tabs, ⌘[ and ⌘← to go back, Escape to end a find, and the rest. On Windows they are Chrome's Windows keys, such as Ctrl+T, Ctrl+Tab and Alt+←.

They run when Chrome runs them. New Tab, Close Tab, Reopen Closed Tab and Select Next and Previous Tab run before the page, so a page that calls `preventDefault()` on ⌘W still closes, as in Chrome. Every other key runs after the page, so a web app that uses ⌘B for bold keeps it.

## Your own list

Start from the default list, add your own entries, and set it. An action can have as many keys as you like, one entry each.

```swift
var shortcuts = WrenApp.defaultShortcuts
shortcuts.append(Shortcut("l", action: .app("focus-address")))
shortcuts.append(Shortcut("k", action: .app("command-palette"), moment: .beforePage))
try WrenApp.setShortcuts(shortcuts)
```

```rust
let mut shortcuts = mt.default_shortcuts();
shortcuts.push(Shortcut::new(
    "l",
    ShortcutModifiers::PRIMARY,
    ShortcutAction::App("focus-address".into()),
));
let mut palette = Shortcut::new(
    "k",
    ShortcutModifiers::PRIMARY,
    ShortcutAction::App("command-palette".into()),
);
palette.moment = ShortcutMoment::BeforePage;
shortcuts.push(palette);
mt.set_shortcuts(&shortcuts)?;
```

A key is written the way a page's `KeyboardEvent.key` names it: one character, such as `"t"`, `"["` or `"+"`, or a key's name, such as `"Enter"`, `"ArrowLeft"` or `"Escape"`. The modifier `.primary` is ⌘ on a Mac and Control elsewhere. On a Mac a key matches what the keyboard's layout types, as a menu's key does.

The list is refused, and the old one kept, for a key Wren Runtime can't name, one key on two actions at the same moment, or ⌘Q, which Quit keeps.

## When a key runs

| Moment | Runs | Use it for |
| --- | --- | --- |
| `.default` | As Chrome decides: before the page for the five commands above, after it for everything else | Most keys |
| `.beforePage` | Before the page sees the key | Keys a page must never take, such as a command palette |
| `.afterPage` | After the page, if it left the key | Keys a web app may want for itself |
| `.afterTextEditing` | After the page, and never while your own text field has focus | Keys a text field uses, such as ⌘← |

While a tab's page is in full screen, or in an app's Browser, `.default` keys all run after the page, as Chrome lets a full-screen game or remote desktop have ⌘W. An entry you mark `.beforePage` still runs first. To let a full-screen page have it, check `Browser.fullscreenTab` in `shortcut` and answer `.pass`.

## Hearing a key

Your app delegate's `shortcut` hears each entry a key runs, with the tab or web view that had focus. Answer `.handled` to take the key: for a Chromium command, Wren Runtime then runs it. Answer `.pass` to let the key go on as if no entry matched.

`shortcut` runs while Chromium waits on the key, so answer at once, and do your own action afterwards.

```swift
delegate.shortcut = { event in
    if case .app(let id) = event.action {
        DispatchQueue.main.async { runCommand(id, in: event.browser) }
    }
    return .handled
}
```

```rust
fn shortcut(&self, mt: MainThread, event: &ShortcutEvent) -> ShortcutAnswer {
    if let ShortcutAction::App(id) = &event.action {
        let id = id.clone();
        let browser = event.browser.clone();
        mt.later(move |mt| run_command(mt, &id, browser.as_ref()));
    }
    ShortcutAnswer::Handled
}
```

A command entry is heard only while its command is enabled, so a disabled Back leaves ⌘← to the page. A held key repeats only the commands Chrome repeats, so a held ⌘T opens one tab.

## Where keys run

Entries run for a key in a tab's page, DevTools included, and in a web view's page. In a side panel's or an extension popup's page, only the entries after the page run.

They also run in your own views and windows, and in Chromium's windows that hold no page, such as a bubble. There `.beforePage` and `.afterPage` entries run, in that order, and `.afterTextEditing` entries never do, so ⌘← still moves the caret in your address field. `shortcut` then names no tab or web view, and its Browser is the one in the key window. On a Mac they run through the main menu, which AppKit offers every key, so an entry there needs ⌘ or Control in its key, or an item that shows it. On Windows Wren Runtime watches your app's keys, and a key an entry handles never reaches your window.

## Every key in a page

Your app delegate's `key` hears every key in every tab's page and web view's page, with no setting to turn on. Use it for keys that aren't shortcuts, such as closing your own popover on Escape, or for a page you treat specially, by its tab or web view.

It hears each key down and key up twice:

1. **Before the page,** after the entries before the page, unless one of them ran. Answer `.take` to keep the key from the page.
2. **After the page,** with `usedByPage`, which says whether the page used the key, by calling `preventDefault()` or moving the caret in a text field. Answer `.take` to keep a key the page left from the entries after the page. A key the page used goes no further, whatever you answer.

A key you take before the page isn't heard after it. A key in a frame of the page, even one from another site, counts as the page's. Your app doesn't hear the keys an input method takes, such as those composing Japanese text. A key a full-screen page locked with `navigator.keyboard.lock()` is heard only after the page, so the page always gets it.

`key` runs while the key waits, and a slow answer delays typing in every page. Answer at once, and do your own work afterwards. Here an Escape the page left closes the app's popover:

```swift
delegate.key = { event in
    if !event.beforePage && event.down && event.key == "Escape"
        && !event.usedByPage && popoverIsOpen
    {
        DispatchQueue.main.async { closePopover() }
        return .take
    }
    return .pass
}
```

```rust
fn key(&self, mt: MainThread, event: &KeyEvent) -> KeyAnswer {
    if !event.before_page
        && event.down
        && event.key == "Escape"
        && !event.used_by_page
        && self.popover_is_open()
    {
        mt.later(|mt| close_popover(mt));
        return KeyAnswer::Take;
    }
    KeyAnswer::Pass
}
```

## Keys in the menus

Your menus bind no keys of their own. A main menu item shows the key of the first entry for its ID or command, so an entry with the action `.app("new-window")` gives your item `new-window` its key:

```swift
var shortcuts = WrenApp.defaultShortcuts
shortcuts.append(Shortcut("n", action: .app("new-window")))
try WrenApp.setShortcuts(shortcuts)
try WrenApp.setMainMenu([
    .submenu(label: "File", items: [.item(id: "new-window", label: "New Window")]),
])
```

```rust
let mut shortcuts = mt.default_shortcuts();
shortcuts.push(Shortcut::new(
    "n",
    ShortcutModifiers::PRIMARY,
    ShortcutAction::App("new-window".into()),
));
mt.set_shortcuts(&shortcuts)?;
mt.set_main_menu(&[MenuItem::submenu(
    "File",
    vec![MenuItem::item("new-window", "New Window")],
)])?;
```

- **Pressing an item's key runs its entry,** and `shortcut` hears it. Clicking the item reaches `menuCommand`, as before.
- **An action's other entries work too.** On a Mac Wren Runtime gives them hidden items of its own, so AppKit runs every key, and so do the entries no item shows.
- **A key the list runs in a page highlights the item's menu** in the menu bar, as a key AppKit runs does, and VoiceOver says the command.
- **The system's items keep their keys,** such as Copy's ⌘C, unless an entry has the key. Then the item shows none, and gets the key back when no entry runs it, as when its command is off.
- **A key the person sets in System Settings** for one of your items replaces the item's entry, in pages too, as in every Mac app.
- **A context menu shows the list's key** beside your item, and doesn't listen for it.

## The names in Swift, Rust and C

| Swift | Rust | C |
| --- | --- | --- |
| `WrenApp.setShortcuts` | `MainThread::set_shortcuts` | `Wren_SetShortcuts` |
| `WrenApp.defaultShortcuts` | `MainThread::default_shortcuts` | `Wren_GetDefaultShortcuts` |
| `Shortcut` | `Shortcut` | `WrenShortcut` |
| `ShortcutAction` | `ShortcutAction` | `WrenShortcut.id` and `command` |
| `ShortcutModifiers` | `ShortcutModifiers` | `WrenShortcutModifier` |
| `ShortcutMoment` | `ShortcutMoment` | `WrenShortcutMoment` |
| `AppDelegate.shortcut` | `App::shortcut` | `WrenAppDelegate.on_shortcut` |
| `ShortcutEvent` | `ShortcutEvent` | `WrenShortcutEvent` |
| `ShortcutAnswer` | `ShortcutAnswer` | `WrenShortcutAnswer` |
| `AppDelegate.key` | `App::key` | `WrenAppDelegate.on_key` |
| `KeyEvent` | `KeyEvent` | `WrenKeyEvent` |
| `KeyAnswer` | `KeyAnswer` | `WrenKeyAnswer` |
| `AppDelegate.menuCommand` | `App::menu_command` | `on_menu_command` |
