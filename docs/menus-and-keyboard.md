# Menus, commands, keyboard, and clipboard

Wren Runtime gives you data-driven APIs for the application menu bar, Dock / taskbar Jump List menu, page and app context menus, Chromium's 64 built-in commands, keyboard shortcuts, raw page key events, and the system clipboard.

## Main menu and Dock / Jump List menu

By default (`Startup.menu = .default`), Wren Runtime installs a standard browser menu bar on macOS so Copy, Paste, Quit, Hide, and common browser commands work out of the box. You can replace it with your own structure at any time using `WrenApp.setMainMenu(_:)` / `mt.set_main_menu(&items)`. (On Windows there is no menu bar; Wren Runtime keeps the definitions for shortcut labels, and your shortcuts run regardless.)

Every item in a menu is one of:

- `.item(id:label:enabled:checked:)`: Your own command. Clicking it invokes `menuCommand(id)`. Update individual items later without rebuilding the menu via `WrenApp.updateMainMenuItem(...)`.
- `.chromium(_:label:enabled:)`: Runs any of Chromium's built-in commands on the key window's Browser, automatically enabled/disabled using Chrome's own rules. Pass `label: nil` to use Chrome's localized label.
- `.role(_:label:enabled:)`: Standard OS menu actions such as `about`, `quit`, `undo`, `cut`, `copy`, `paste`, `selectAll`, `minimize`, and `toggleFullScreen` (full list in `WrenMenus.h`).
- `.submenu(label:role:items:)`: Nested menu; top-level submenus may specify `.services`, `.window`, or `.help` so macOS populates them automatically.
- `.separator`: Divider line (leading, trailing, and duplicate separators are stripped automatically).

Menus do not bind keyboard shortcuts themselves; instead, each menu item automatically displays the key of the first matching entry in your shortcut list.

Set the macOS Dock menu / Windows taskbar Jump List with `WrenApp.setDockMenu(_:)` / `mt.set_dock_menu(&items)` (accepts `.item`, `.submenu`, and `.separator` items).

## Context menus

One context menu can be open at a time across the app. There are two kinds:

### 1. Page context menus (`on_context_menu`)

Before Chromium opens a right-click menu on a tab or web view, it calls `contextMenu(request)`. `request` includes where the menu opens (`point` in the page, `containerPoint` / `container_point` in the view that shows it), what was clicked (`linkURL`, `srcURL`, `pageURL`, `selectedText`, `media`, `editable`), and every item Chromium built (`items`).

Return:

- `.chromium`: Show Chromium's built-in context menu.
- `.app`: Take ownership. You can then either:
  - **Customize and show natively:** Build a `[MenuItem]` mixing `.page(name:label:enabled:)` (referencing Chromium's items by name, or start from `request.pageItems`), `.item(...)`, `.submenu(...)`, and `.separator`, then call `try request.menu.show(items) { choice in ... }`. Chromium runs its own `.page` items automatically and reports your `.item` IDs in `choice`.
  - **Draw your own UI (native or HTML):** Read items and icons via `request.menu.read()` and `request.menu.iconPNG(name)`, run the chosen Chromium item with `try request.menu.run(name)`, and dismiss with `try request.menu.close()`. Watch `.contextMenu` changes in case Chromium updates an item or closes the menu. Position your menu at `containerPoint` (`container_point`), which works consistently for mouse, touch, and keyboard triggers and accounts for docked DevTools. It is relative to the hosting web view when the tab is inside `<wren-view>` (in CSS pixels, unless that web view is zoomed), or relative to the tab's native view otherwise.
- `.none`: Suppress the context menu.

### 2. App context menus

Show a native context menu anywhere in your own UI (such as a tab strip or sidebar) with `try ContextMenu(view: view, at: point)` / `mt.create_context_menu(view, (x, y))` followed by `menu.show(items) { choice in ... }`.

## Chromium commands

Chromium exposes 64 built-in browser commands in `ChromiumCommand` (`WrenCommands.h`), covering navigation (back, forward, reload, stop), tabs and windows (new/close/reopen/duplicate/pin/mute tab, tab selection, groups), find and zoom, DevTools, printing and saving, and Chrome pages such as History, Downloads, Bookmarks, Extensions, Settings, and Passwords.

- Run any command on a Browser with `try browser.runChromiumCommand(.forceReload)` / `browser.run_chromium_command(ChromiumCommand::ForceReload)?`.
- Check whether it is currently enabled with `browser.isChromiumCommandEnabled(cmd)` / `browser.is_chromium_command_enabled(cmd)` (also tracked automatically for `.chromium` menu items).
- Look up Chrome's localized label for a command with `WrenApp.chromiumCommandLabel(cmd)` / `mt.chromium_command_label(cmd)`, and for a standard menu action with `WrenApp.menuRoleLabel(role)` / `mt.menu_role_label(role)`. These return the same localized strings that unlabeled main menu items display, which is especially useful for command palettes, shortcut sheets, and custom menus on Windows (where there is no native menu bar).
  - Localized strings can change between releases and differ between macOS and Windows, so never compare or match against them in code.
  - Some commands have no built-in Chrome label and return an empty string (selecting a tab by index or the last tab, moving a tab, and opening page passwords; on Windows, Find Next, Find Previous, Select Next Tab, and Select Previous Tab as well). Provide your own labels for these.
  - Platform-specific roles that do not exist on Windows (such as `hide`) also return an empty string; see `WrenMenus.h`.
  - Labels are static (for example, `"Pin Tab"` does not change to `"Unpin Tab"` when pinned, and `"Close Tabs to the Right"` assumes a horizontal tab strip). Supply your own text when your UI differs.

## Keyboard shortcuts

All keyboard shortcuts live in a single app-wide list set via `WrenApp.setShortcuts(_:)` / `mt.set_shortcuts(&shortcuts)`. If you never call it, Wren Runtime uses Chrome's default shortcuts (`WrenApp.defaultShortcuts` / `mt.default_shortcuts()`).

Each `Shortcut` combines:

- `key`: A character (`"t"`, `"["`, `"+"`) or `KeyboardEvent.key` name (`"Enter"`, `"ArrowLeft"`, `"Escape"`, `"F5"`).
- `modifiers`: `.primary` (Command on macOS, Control on Windows), `.shift`, `.alt` (Option on macOS), `.control`.
- `action`: Either `.app(id)` or `.chromium(command)`.
- `moment` (`ShortcutMoment`):
  - `.default`: Matches Chrome (before the page for `newTab`, `closeTab`, `reopenClosedTab`, `selectNextTab`, `selectPreviousTab`; after the page for everything else and while in fullscreen).
  - `.beforePage`: Intercepts the key before the page sees it, so websites cannot hijack it.
  - `.afterPage`: Runs only if the page did not call `preventDefault()` and no text field consumed the key.
  - `.afterTextEditing`: Runs only after a page leaves the key, never when focus is in one of your native text fields (ideal for Back/Forward shortcuts like Command-Left).

**Swift**

```swift
var shortcuts = WrenApp.defaultShortcuts
shortcuts.append(Shortcut("k", .primary, action: .app("command-palette"), moment: .beforePage))
try WrenApp.setShortcuts(shortcuts)

delegate.shortcut = { event in
    if case .app("command-palette") = event.action {
        DispatchQueue.main.async { openCommandPalette(event.browser) }
        return .handled
    }
    // Return .handled so Wren Runtime runs Chromium commands (or .pass to let the key continue).
    return .handled
}
```

**Rust**

```rust
let mut shortcuts = mt.default_shortcuts();
shortcuts.push(wren::Shortcut {
    key: "k".into(),
    modifiers: wren::ShortcutModifiers::PRIMARY,
    action: wren::ShortcutAction::App("command-palette".into()),
    moment: wren::ShortcutMoment::BeforePage,
});
mt.set_shortcuts(&shortcuts)?;
```

- On macOS, shortcuts automatically respect user overrides configured in System Settings.
- Command-Q on macOS is reserved by the main menu's Quit role item (and respects Warn Before Quitting when enabled).

### Raw page key events (`on_key`)

For key handling that a static shortcut list cannot express (such as key chords or modifier-hold gestures), implement `key(event)`:

- Fires twice for each key event in a tab or web view: first with `event.beforePage == true` (after `.beforePage` shortcuts), and if not consumed, a second time with `event.beforePage == false` (carrying `event.usedByPage`, just before `.afterPage` shortcuts).
- Return `.take` to consume the key event, or `.pass` to let it continue.

## Clipboard

Read and write the system clipboard without writing platform-specific AppKit or Win32 code:

**Swift**

```swift
try WrenApp.writeClipboard(ClipboardData(
    text: "https://example.com",
    url: "https://example.com",
    urlTitle: "Example",
    offTheRecord: browser.profile?.kind == .offTheRecord
))

WrenApp.readClipboard([.text, .url]) { result in
    if case .success(let data) = result {
        print(data.url ?? data.text ?? "")
    }
}
```

**Rust**

```rust
mt.write_clipboard(&wren::ClipboardData {
    text: Some("https://example.com".into()),
    url: Some("https://example.com".into()),
    url_title: Some("Example".into()),
    concealed: false,
    off_the_record: browser.profile().is_some_and(|profile| profile.kind() == wren::ProfileKind::OffTheRecord),
})?;

mt.read_clipboard(wren::ClipboardKinds::TEXT | wren::ClipboardKinds::URL, |res| {
    if let Ok(data) = res {
        println!("{:?}", data.url.or(data.text));
    }
});
```

- Set `offTheRecord: true` when copying from an incognito Browser (macOS automatically clears it after 5 minutes; Windows excludes it from clipboard history and cloud sync).
- Set `concealed: true` for sensitive data like copied passwords so clipboard history viewers ignore it.
- Only call `readClipboard` in response to an explicit user action (such as Paste and Go); on macOS, reading the clipboard may trigger the OS paste-permission prompt.

## Header reference

- [`WrenMenus.h`](../include/WrenMenus.h)
- [`WrenContextMenus.h`](../include/WrenContextMenus.h)
- [`WrenCommands.h`](../include/WrenCommands.h)
- [`WrenKeyboard.h`](../include/WrenKeyboard.h)
- [`WrenClipboard.h`](../include/WrenClipboard.h)
