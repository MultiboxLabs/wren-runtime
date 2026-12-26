// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: menus the app describes as data (C API). Wren.h includes this header.
// Wren.h also explains threads and handles.
//
// The app describes a menu as an array of WrenMenuItem, and each submenu as an
// array of its own. Wren copies the arrays and shows the menu natively. When
// the user chooses one of the app's items, Wren reports the ID the app gave
// it. A main menu may also hold the system's items (ROLE) and Chromium's
// commands (CHROMIUM). This header has the main menu and the Dock menu, which
// is the taskbar's Jump List on Windows.
// Context menus, which take the same items, are in WrenContextMenus.h.

#ifndef WREN_PUBLIC_WREN_MENUS_H_
#define WREN_PUBLIC_WREN_MENUS_H_

#include "Wren.h"
#include "WrenCommands.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum WrenMenuItemKind {
  // The app's own item. Wren reports its ID when the user chooses it.
  WREN_MENU_ITEM_APP = 0,

  WREN_MENU_ITEM_SEPARATOR = 1,
  WREN_MENU_ITEM_SUBMENU = 2,
  // Main menu only. Does what the system does for `role`, such as Copy or
  // Quit.
  WREN_MENU_ITEM_ROLE = 3,
  // Main menu only. Runs the Chromium command `command` for the Browser in
  // the key window. Wren enables it when Chrome would enable its own. With no
  // Browser in the key window, it is disabled.
  WREN_MENU_ITEM_CHROMIUM = 4,
  // Wren_ShowContextMenu for a request of Chromium's only. One of the
  // request's items, named in `id`, with Chromium's command, state, icon and
  // submenu (WrenContextMenus.h).
  WREN_MENU_ITEM_PAGE = 5,
} WrenMenuItemKind;

// What a ROLE item does, or which of the system's menus a SUBMENU is.
typedef enum WrenMenuRole {
  WREN_MENU_ROLE_NONE = 0,
  // Shows the standard About panel.
  WREN_MENU_ROLE_ABOUT = 1,

  WREN_MENU_ROLE_HIDE = 2,
  WREN_MENU_ROLE_HIDE_OTHERS = 3,
  WREN_MENU_ROLE_SHOW_ALL = 4,
  // Quits the app as Chrome's Quit item does. It sends NSApp terminate:,
  // which Chromium handles. As with Wren_Quit, a page's beforeunload or
  // downloads in progress can stop the quit.
  //
  // While Warn Before Quitting is on (Wren_GetQuitWarningState), its key
  // warns first, as Chrome's does, and the app may show the warning itself
  // (on_quit_prompt). A click on it never warns.
  WREN_MENU_ROLE_QUIT = 5,
  // The roles from UNDO to SELECT_ALL act on the focused text. That is a
  // field in a page, or one of the app's own.
  WREN_MENU_ROLE_UNDO = 6,
  WREN_MENU_ROLE_REDO = 7,
  WREN_MENU_ROLE_CUT = 8,
  WREN_MENU_ROLE_COPY = 9,
  WREN_MENU_ROLE_PASTE = 10,
  WREN_MENU_ROLE_PASTE_AND_MATCH_STYLE = 11,
  WREN_MENU_ROLE_DELETE = 12,
  WREN_MENU_ROLE_SELECT_ALL = 13,
  // The roles from CLOSE_WINDOW to STOP_SPEAKING act on the key window.
  WREN_MENU_ROLE_CLOSE_WINDOW = 14,
  WREN_MENU_ROLE_MINIMIZE = 15,
  WREN_MENU_ROLE_ZOOM = 16,
  WREN_MENU_ROLE_TOGGLE_FULL_SCREEN = 17,
  WREN_MENU_ROLE_BRING_ALL_TO_FRONT = 18,
  WREN_MENU_ROLE_START_SPEAKING = 19,
  WREN_MENU_ROLE_STOP_SPEAKING = 20,
  // SUBMENU only. These are the menus the system fills or searches.
  //
  // - SERVICES takes no items of the app's.
  // - WINDOW lists the app's windows after the app's own items.
  // - HELP gets the system's search field.
  WREN_MENU_ROLE_SERVICES = 21,
  WREN_MENU_ROLE_WINDOW = 22,
  WREN_MENU_ROLE_HELP = 23,
} WrenMenuRole;

// One menu item. A zero-filled field means the default: enabled and
// unchecked. Strings are UTF-8. Wren ignores the fields an item's kind does
// not use.
//
// An item has no key of its own. It shows the key of the first entry in the
// app's list of shortcuts for its ID or command (WrenKeyboard.h), outside
// AFTER_TEXT_EDITING. A ROLE item shows the key the system's or Chrome's own
// menu gives it, unless an entry of the list has that key.
typedef struct WrenMenuItem {
  WrenMenuItemKind kind;
  // Required for APP. 1 to 256 bytes, and unique in the menu. Wren reports it
  // back, as given, when the user chooses the item. For PAGE, the name of
  // Chromium's item (WrenContextMenus.h).
  const char* id;
  // Required for APP and SUBMENU, and shown as given. For ROLE, CHROMIUM,
  // PAGE and a SUBMENU with a role, NULL gives the label the system's,
  // Chrome's own or Chromium's menu uses, in the user's language
  // (Wren_CopyMenuRoleLabel, Wren_CopyChromiumCommandLabel). A CHROMIUM
  // command Chrome has no label for needs one: SELECT_TAB_1 to
  // SELECT_LAST_TAB, MOVE_TAB_NEXT, MOVE_TAB_PREVIOUS and PAGE_PASSWORDS.
  const char* label;

  bool disabled;
  // APP only. Shows a check mark.
  bool checked;
  // SUBMENU only. Its items. NULL with a count of 0 makes an empty submenu.
  const struct WrenMenuItem* submenu;
  size_t submenu_count;
  // For ROLE, what the item does, from ABOUT to STOP_SPEAKING. For SUBMENU,
  // NONE, or one of SERVICES, WINDOW and HELP.
  WrenMenuRole role;
  // CHROMIUM only.
  WrenChromiumCommand command;
} WrenMenuItem;

// --- The main menu ----------------------------------------------------------

// Makes `items` the app's main menu, the menu bar on macOS. It replaces the
// menu Wren installed (WrenStartup.menu), or the one set last.
//
// Every item at the top is a SUBMENU. The first is the app's own menu, and the
// system shows the app's name as its title. Wren copies the items. If a menu
// is open, the change waits until it closes. When the user clicks an APP
// item, on_menu_command runs. When the user presses the key it shows, the
// list's entry runs, and on_shortcut runs for it (WrenKeyboard.h).
//
// Once the app has called this, it should not edit NSApp.mainMenu itself.
//
// Windows has no menu bar. There Wren keeps the menu and its items, and shows
// nothing. The list's keys run without it.
//
// Returns WREN_ERROR_INVALID_ARGUMENT for an item at the top that is not a
// SUBMENU, or an item that breaks a rule of WrenMenuItem or
// Wren_ShowContextMenu (WrenContextMenus.h), or a PAGE item. The menu then
// stays as it was. Returns
// WREN_ERROR_NOT_ALLOWED inside on_popover or on_fullscreen.
WREN_API WrenResult Wren_SetMainMenu(const WrenMenuItem* items, size_t count);

// Updates the main menu's APP item `id` in place. Its label, disabled and
// checked become those of `item`, which is an APP item with the same rules.
// Its key follows the list of shortcuts (Wren_SetShortcuts). A menu that is
// open shows the change the next time it opens.
//
// An app whose items follow its state calls this as the state changes, for
// example to enable an item only while a window allows it.
//
// Returns WREN_ERROR_INVALID_ARGUMENT if no APP item of the menu
// Wren_SetMainMenu set has this ID, or if `item` breaks a rule.
WREN_API WrenResult Wren_UpdateMainMenuItem(const char* id,
                                            const WrenMenuItem* item);

// Copies the label a main menu's item or submenu with `role` has when the app
// gives none into `buffer`, in the user's language and as UTF-8, and returns
// the size it needs, its NUL included. An app that draws its own menu, as on
// Windows, which has no menu bar, shows it there.
//
// It has no "&" for a mnemonic. Wren promises a label, never its words, which
// differ between macOS and Windows: QUIT's is Exit on Windows, and ZOOM's
// Maximize.
//
// Copies an empty string for NONE, an unknown value, and on Windows a role it
// does not have: HIDE, HIDE_OTHERS, SHOW_ALL, BRING_ALL_TO_FRONT,
// START_SPEAKING, STOP_SPEAKING, SERVICES and WINDOW.
WREN_API size_t Wren_CopyMenuRoleLabel(WrenMenuRole role,
                                       char* buffer,
                                       size_t size);

// --- The Dock menu ----------------------------------------------------------

// Makes `items` the menu of the app's icon: the Dock's menu on macOS, above
// the system's own items. It replaces the menu set last, and a count of 0
// clears it, which is the default. Wren copies the items, and shows the change
// the next time the menu opens.
//
// It takes APP items with an ID and a label, and SEPARATOR items. When the
// user chooses an item, on_menu_command runs with its ID, which may be a main
// menu item's ID to share its command. Wren does not activate the app: an
// item that shows a window activates the app itself.
//
// On Windows the menu is the Jump List of the app's taskbar button. Each APP
// item is a task, and each SEPARATOR a separator, with none of Chrome's
// lists. A task launches the app's executable again, naming the item, and
// that launch hands the item to the running app as a second launch hands its
// URLs. Windows keeps the list after the app quits. A task chosen while the
// app is not running starts the app, and on_menu_command runs with its ID
// after on_ready. A count of 0 deletes the list.
//
// Returns WREN_ERROR_INVALID_ARGUMENT, and the menu stays as it was, for a
// SUBMENU, ROLE, CHROMIUM or PAGE item, an APP item that is disabled or
// checked, or an item that breaks a rule of WrenMenuItem. Returns
// WREN_ERROR_NOT_ALLOWED inside on_popover or on_fullscreen.
WREN_API WrenResult Wren_SetDockMenu(const WrenMenuItem* items, size_t count);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_MENUS_H_
