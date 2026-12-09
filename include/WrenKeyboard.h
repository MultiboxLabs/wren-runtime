// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: the keyboard (C API). Wren.h includes this header. Wren.h also
// explains threads and handles.
//
// The app binds its shortcuts in one list (Wren_SetShortcuts). Each entry is
// a key, the action it runs, and the moment it runs at. The action is the
// app's own, by an ID, or one of Chromium's commands. The moment is before
// the page sees the key, so no page can take it, or after the page, if the
// page left the key. on_shortcut reports each entry a key runs, and the app
// answers whether it handled the key (WrenAppDelegate.h). An action may have
// any number of entries, each with a key of its own.
//
// An app that never sets a list has the default list
// (Wren_GetDefaultShortcuts): Chrome's keys for Chromium's commands, such as
// Command-T for a new tab and Command-1 for the first tab.
//
// Entries run for a key in the page of a tab, DevTools' included, and of a web
// view. In a side panel's or an extension popup's page, only the entries after
// the page run.
//
// Entries also run for a key in the app's own views and windows, and in
// Chromium's windows that hold no page, such as a bubble. There the entries
// before and after the page run, in that order, and AFTER_TEXT_EDITING
// entries never run. On macOS they run through the main menu, which AppKit
// offers every key. On Windows Wren watches the main thread's keys.
//
// The main menu binds no keys of its own (WrenMenus.h). An item shows the key
// of the first entry for its ID or command. On macOS Wren makes the action's
// other entries, and the entries no item shows, into hidden items of the main
// menu. A key the list runs in a page highlights the item's menu in the menu
// bar, as a key AppKit runs does.
//
// On macOS the user may give a menu item a key of their own in System
// Settings. That key then replaces the item's entry, in pages too.
//
// on_key hears every key of every tab's and web view's page, with no setting
// (WrenAppDelegate.h). It hears a key before the page, after the entries
// before the page, and may take it there. It hears the key again after the
// page, with whether the page used it, and may take a key the page left,
// before the entries after the page.

#ifndef WREN_PUBLIC_WREN_KEYBOARD_H_
#define WREN_PUBLIC_WREN_KEYBOARD_H_

#include "Wren.h"
#include "WrenCommands.h"

#ifdef __cplusplus
extern "C" {
#endif

// Bits of WrenShortcut.modifiers.
typedef enum WrenShortcutModifier {
  // Command on macOS, Control elsewhere.
  WREN_SHORTCUT_MODIFIER_PRIMARY = 1u << 0,

  WREN_SHORTCUT_MODIFIER_SHIFT = 1u << 1,
  // Option on macOS.
  WREN_SHORTCUT_MODIFIER_ALT = 1u << 2,
  // Control on macOS, as well as WREN_SHORTCUT_MODIFIER_PRIMARY.
  WREN_SHORTCUT_MODIFIER_CONTROL = 1u << 3,
} WrenShortcutModifier;

// When an entry runs, for a key in a page.
typedef enum WrenShortcutMoment {
  // As Chrome decides. Before the page for the commands Chrome keeps from
  // pages: NEW_TAB, CLOSE_TAB, REOPEN_CLOSED_TAB, SELECT_NEXT_TAB and
  // SELECT_PREVIOUS_TAB. After the page for every other command, and for
  // every action of the app's. While the tab's page is in full screen
  // (Wren_GetFullscreenTab), and in a WREN_BROWSER_APP or
  // WREN_BROWSER_APP_POPUP Browser, after the page for all of them, as in
  // Chrome.
  WREN_SHORTCUT_DEFAULT = 0,
  // Before the page sees the key, so no page can take it, in full screen and
  // in an app's Browser too. To let a full-screen page have the key, check
  // Wren_GetFullscreenTab in on_shortcut and answer WREN_SHORTCUT_PASS.
  WREN_SHORTCUT_BEFORE_PAGE = 1,
  // After the page, for a key the page left: it did not call
  // preventDefault(), and none of its text fields used the key.
  WREN_SHORTCUT_AFTER_PAGE = 2,
  // After the AFTER_PAGE entries, for a key a page left. It never runs for a
  // key in one of the app's own views, whose text fields use such keys, as
  // Chrome's Command-Left goes Back from a page but not from its address
  // field.
  WREN_SHORTCUT_AFTER_TEXT_EDITING = 3,
} WrenShortcutMoment;

// One entry of the list. Strings are UTF-8.
typedef struct WrenShortcut {
  // A key, named as a page's KeyboardEvent.key names it, together with
  // `modifiers`.
  //
  // - A key is one character, such as "t", "[" or "+", or a key's name, such
  //   as "Enter", "ArrowLeft", "Escape" or "F5".
  // - An upper-case letter, or a character typed with Shift on a US layout,
  //   such as "+", means that key with Shift.
  // - On macOS a key matches what the keyboard's layout types, as a menu
  //   item's key equivalent does. Elsewhere it matches the key in the place
  //   of a US layout's.
  const char* key;
  // WrenShortcutModifier bits.
  uint32_t modifiers;
  // The app's action, 1 to 256 bytes, which on_shortcut reports as given.
  // NULL for a command. It may be a main menu item's ID, so that the item
  // shows the key and the two share one action.
  const char* id;
  // One of Chromium's commands, which Wren runs on the Browser when
  // on_shortcut answers WREN_SHORTCUT_HANDLED. NONE for an action of the
  // app's.
  WrenChromiumCommand command;
  WrenShortcutMoment moment;
} WrenShortcut;

// Makes `shortcuts` the app's list. It replaces the default list, or the list
// set last, from the next key. Wren copies the list.
//
// Returns WREN_ERROR_INVALID_ARGUMENT, and the list stays as it was, for any
// of these:
//
// - a key or a modifier bit WrenShortcut does not name
// - an entry with no action, with both an ID and a command, or with a
//   command WrenCommands.h does not name
// - an ID of more than 256 bytes
// - one key on two actions at the same moment, where DEFAULT counts as the
//   moment it gives outside full screen
// - Quit's key, Command-Q on macOS, which the main menu's Quit item keeps
//
// Returns WREN_ERROR_NOT_ALLOWED inside a callback that runs inside
// Chromium's call (WrenAppDelegate.h).
WREN_API WrenResult Wren_SetShortcuts(const WrenShortcut* shortcuts,
                                      size_t count);

// Copies the default list into `shortcuts`, up to `count` entries, and
// returns how many entries it has. A count of 0 copies nothing.
//
// It has Chrome's keys on this platform for each command WrenCommands.h names
// that Chrome gives a key, from Chromium's own tables. Each command's first
// entry is the key Chrome's menu shows. It also has Command-Left and
// Command-Right, Alt+Left and Alt+Right on Windows, for BACK and FORWARD
// after the text editing, and Escape for CLOSE_FIND after the page. An app
// adds its own entries to it, or leaves some out, and sets the result. The
// entries may change in any release, with Chromium's keys.
//
// The strings are Wren's, valid for the life of the process.
WREN_API size_t Wren_GetDefaultShortcuts(WrenShortcut* shortcuts, size_t count);

// A key that ran an entry, as on_shortcut gets it (WrenAppDelegate.h).
// Strings are valid only during the call.
struct WrenShortcutEvent {
  // The entry's place in the list.
  size_t index;
  // The entry's ID, or NULL for a command.
  const char* id;
  // The entry's command, or NONE.
  WrenChromiumCommand command;
  // The Browser of the tab whose page had focus. For a key anywhere else,
  // such as a web view, a side panel or one of the app's own views, the key
  // window's Browser, as a main menu's command acts on. NULL if there is
  // none. A command entry runs on it.
  WrenBrowser* browser;
  // The tab whose page had focus, or WREN_NO_TAB, as for a key in one of the
  // app's own views.
  WrenTabID tab;
  // The web view whose page had focus, or NULL.
  WrenWebView* web_view;
  // The moment the entry ran at: BEFORE_PAGE, AFTER_PAGE or
  // AFTER_TEXT_EDITING, never DEFAULT. Outside a page, the moment the entry
  // would have run at in a page.
  WrenShortcutMoment moment;
  // The key repeats, held down. A command Chrome does not repeat, such as
  // NEW_TAB, never runs on a repeat, and is not reported then.
  bool repeat;
};

// A key in the page of a tab or a web view, as on_key gets it
// (WrenAppDelegate.h). Strings are valid only during the call.
//
// Only key downs and key ups are reported, not the characters they type. A
// key an input method takes, as while composing Japanese text, is not
// reported. A key a page in full screen kept with navigator.keyboard.lock()
// is reported only after the page.
struct WrenKeyEvent {
  // The tab whose page had the key, or WREN_NO_TAB for a web view's page. A
  // key in a frame of the page counts as the page's.
  WrenTabID tab;
  // The web view whose page had the key, or NULL for a tab's page.
  WrenWebView* web_view;
  // The page has not seen the key yet. False after the page.
  bool before_page;
  // A key down. False for a key up.
  bool down;
  // The key repeats, held down.
  bool repeat;
  // The key and the physical key, as a page's KeyboardEvent.key and
  // KeyboardEvent.code name them, such as "a" and "KeyA", or "Enter" and
  // "Enter".
  const char* key;
  const char* code;

  // The modifiers held. `control` is Control on every platform, and `meta`
  // is Command on macOS and the Windows key on Windows.
  bool shift;
  bool control;
  bool alt;
  bool meta;

  // After the page: the page used the key. It called preventDefault(), or
  // one of its text fields used the key, as to move the caret. A key the
  // page used goes no further, whatever on_key answers. Always false before
  // the page.
  bool used_by_page;
};

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_KEYBOARD_H_
