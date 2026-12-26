// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: Chromium's commands, run by the app (C API). Wren.h includes this
// header. Wren.h also explains threads and handles.
//
// Chromium's commands are what Chrome's menus and toolbar run on a Browser,
// such as Back, New Tab and Find. The app runs one on a Browser it names,
// reads whether it is enabled, as Chrome greys its menu items and buttons, and
// hears when that changes. A main menu's CHROMIUM items run the same commands
// on the key window's Browser (WrenMenus.h).

#ifndef WREN_PUBLIC_WREN_COMMANDS_H_
#define WREN_PUBLIC_WREN_COMMANDS_H_

#ifdef __cplusplus
extern "C" {
#endif

// The enum comes before Wren.h, which includes WrenMenus.h, whose items name
// a command.

// One of Chromium's commands. These are the commands of Chrome's menus that
// act on one Browser. Commands that open a Browser, such as New Window, are
// left out, because the app makes its own Browsers.
typedef enum WrenChromiumCommand {
  WREN_CHROMIUM_COMMAND_NONE = 0,
  // Commands on tabs.
  WREN_CHROMIUM_COMMAND_NEW_TAB = 1,
  WREN_CHROMIUM_COMMAND_NEW_TAB_TO_RIGHT = 2,
  WREN_CHROMIUM_COMMAND_CLOSE_TAB = 3,
  WREN_CHROMIUM_COMMAND_REOPEN_CLOSED_TAB = 4,
  WREN_CHROMIUM_COMMAND_DUPLICATE_TAB = 5,
  // These pin, mute or group the active tab. Each is checked while the tab
  // is pinned, muted or grouped.
  WREN_CHROMIUM_COMMAND_PIN_TAB = 6,
  WREN_CHROMIUM_COMMAND_MUTE_SITE = 7,
  WREN_CHROMIUM_COMMAND_GROUP_TAB = 8,
  // More commands on tabs.
  WREN_CHROMIUM_COMMAND_SELECT_NEXT_TAB = 9,
  WREN_CHROMIUM_COMMAND_SELECT_PREVIOUS_TAB = 10,
  WREN_CHROMIUM_COMMAND_CLOSE_OTHER_TABS = 11,
  WREN_CHROMIUM_COMMAND_CLOSE_TABS_TO_RIGHT = 12,
  WREN_CHROMIUM_COMMAND_NEW_SPLIT_TAB = 13,
  // Commands on the active tab's page.
  WREN_CHROMIUM_COMMAND_BACK = 14,
  WREN_CHROMIUM_COMMAND_FORWARD = 15,
  WREN_CHROMIUM_COMMAND_RELOAD = 16,
  WREN_CHROMIUM_COMMAND_FORCE_RELOAD = 17,
  WREN_CHROMIUM_COMMAND_STOP = 18,
  WREN_CHROMIUM_COMMAND_HOME = 19,
  WREN_CHROMIUM_COMMAND_ACTUAL_SIZE = 20,
  WREN_CHROMIUM_COMMAND_ZOOM_IN = 21,
  WREN_CHROMIUM_COMMAND_ZOOM_OUT = 22,
  WREN_CHROMIUM_COMMAND_BOOKMARK_THIS_TAB = 23,
  WREN_CHROMIUM_COMMAND_VIEW_SOURCE = 24,
  // Opens DevTools, or closes it if it is open.
  WREN_CHROMIUM_COMMAND_DEVELOPER_TOOLS = 25,

  WREN_CHROMIUM_COMMAND_JAVASCRIPT_CONSOLE = 26,
  WREN_CHROMIUM_COMMAND_INSPECT_ELEMENTS = 27,
  // These open Chromium's own pages in a new tab.
  WREN_CHROMIUM_COMMAND_HISTORY = 28,
  WREN_CHROMIUM_COMMAND_DOWNLOADS = 29,
  WREN_CHROMIUM_COMMAND_BOOKMARK_MANAGER = 30,
  WREN_CHROMIUM_COMMAND_EXTENSIONS = 31,
  WREN_CHROMIUM_COMMAND_CLEAR_BROWSING_DATA = 32,
  WREN_CHROMIUM_COMMAND_TASK_MANAGER = 33,
  // Cast…, as in Chrome's View menu. Opens Cast's dialog for the active tab.
  // It is disabled where Chrome disables it, such as when policy turns Cast
  // off or a dialog is open over the page.
  WREN_CHROMIUM_COMMAND_CAST = 34,
  // Find…, Find Next and Find Previous, as in Chrome's Edit menu. Each opens
  // a find (WREN_POPOVER_FIND). Find Next and Find Previous also step it.
  WREN_CHROMIUM_COMMAND_FIND = 35,
  WREN_CHROMIUM_COMMAND_FIND_NEXT = 36,
  WREN_CHROMIUM_COMMAND_FIND_PREVIOUS = 37,
  // Print… opens print preview over the page. Print Using System Dialog…
  // opens the system's print panel.
  WREN_CHROMIUM_COMMAND_PRINT = 38,
  WREN_CHROMIUM_COMMAND_PRINT_USING_SYSTEM_DIALOG = 39,
  // Save Page As… and Open File… open the system's save and open panels.
  WREN_CHROMIUM_COMMAND_SAVE_PAGE = 40,
  WREN_CHROMIUM_COMMAND_OPEN_FILE = 41,
  // Copies the active tab's address, as Chrome's Copy Link does, and asks
  // on_popover for its toast (WREN_POPOVER_TOAST).
  WREN_CHROMIUM_COMMAND_COPY_URL = 42,
  // Translate…, Create QR Code and the page's passwords each ask on_popover
  // first, as WREN_POPOVER_TRANSLATE, WREN_POPOVER_QR_CODE and
  // WREN_POPOVER_PASSWORDS.
  WREN_CHROMIUM_COMMAND_TRANSLATE = 43,
  WREN_CHROMIUM_COMMAND_QR_CODE = 44,
  WREN_CHROMIUM_COMMAND_PAGE_PASSWORDS = 45,
  // Select the tab at that place, as Chrome's Command-1 to Command-8 do, or
  // the last tab.
  WREN_CHROMIUM_COMMAND_SELECT_TAB_1 = 46,
  WREN_CHROMIUM_COMMAND_SELECT_TAB_2 = 47,
  WREN_CHROMIUM_COMMAND_SELECT_TAB_3 = 48,
  WREN_CHROMIUM_COMMAND_SELECT_TAB_4 = 49,
  WREN_CHROMIUM_COMMAND_SELECT_TAB_5 = 50,
  WREN_CHROMIUM_COMMAND_SELECT_TAB_6 = 51,
  WREN_CHROMIUM_COMMAND_SELECT_TAB_7 = 52,
  WREN_CHROMIUM_COMMAND_SELECT_TAB_8 = 53,
  WREN_CHROMIUM_COMMAND_SELECT_LAST_TAB = 54,
  // Move the active tab one place to the right or the left.
  WREN_CHROMIUM_COMMAND_MOVE_TAB_NEXT = 55,
  WREN_CHROMIUM_COMMAND_MOVE_TAB_PREVIOUS = 56,
  // Bookmark All Tabs… opens Chromium's dialog to bookmark them in a folder.
  WREN_CHROMIUM_COMMAND_BOOKMARK_ALL_TABS = 57,
  // Opens a new tab in a new group. New Tab in Group opens one in the active
  // tab's group, and Close Group closes the active tab's group. Both do
  // nothing when the active tab is in no group.
  WREN_CHROMIUM_COMMAND_NEW_TAB_GROUP = 58,
  WREN_CHROMIUM_COMMAND_NEW_TAB_IN_GROUP = 59,
  WREN_CHROMIUM_COMMAND_CLOSE_TAB_GROUP = 60,
  // These open Chromium's pages: chrome://settings, the Password Manager and
  // chrome://inspect's devices. From an off-the-record Browser, Settings
  // opens in a Browser of the original Profile, which may be a new one that
  // reaches on_browser_opened.
  WREN_CHROMIUM_COMMAND_SETTINGS = 61,
  WREN_CHROMIUM_COMMAND_PASSWORD_MANAGER = 62,
  WREN_CHROMIUM_COMMAND_INSPECT_DEVICES = 63,
  // Ends the find, Chromium's bar or the app's (WREN_POPOVER_FIND). It is on
  // only while a find is open, and, unlike Chrome's Escape, never stops a
  // load.
  WREN_CHROMIUM_COMMAND_CLOSE_FIND = 64,
} WrenChromiumCommand;

#ifdef __cplusplus
}  // extern "C"
#endif

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// Runs `command` on `browser`, as Chrome's menu item or button runs it on its
// window's Browser. It runs at once, and may call back into the app before it
// returns: on_popover for a popover it opens, such as Find's, which asks as
// the app's (WREN_POPOVER_BY_APP), and on_browser_opened for a Browser it
// opens. What it changes comes in on_changed later, as any other change does.
//
// Returns WREN_ERROR_INVALID_ARGUMENT for NONE or an unknown value,
// WREN_ERROR_CLOSED for a closed Browser, and WREN_ERROR_NOT_ALLOWED for a
// command that is off (Wren_IsChromiumCommandEnabled) or a call inside
// on_popover or on_fullscreen.
WREN_API WrenResult Wren_RunChromiumCommand(WrenBrowser* browser,
                                            WrenChromiumCommand command);

// Whether `command` is enabled for `browser`, as Chrome's menu greys its items
// for its own windows. A command is off where Chromium turns it off for the
// Browser's state, such as Back on a new tab. While a browser-modal dialog is
// open over the Browser (Wren_HasModalDialog), every command but Task Manager
// is off. False for a closed Browser or an unknown value.
//
// An app-modal alert turns no command off here, though a main menu greys its
// items under one. No button of the app's can be clicked while one is up, and
// Wren reports no change when one opens.
//
// Once the app has read any command of `browser`, WREN_CHANGE_CHROMIUM_COMMANDS
// reports each change to any of them.
WREN_API bool Wren_IsChromiumCommandEnabled(WrenBrowser* browser,
                                            WrenChromiumCommand command);

// Copies Chrome's label for `command` into `buffer`, in the user's language and
// as UTF-8, and returns the size it needs, its NUL included. An app shows it in
// a menu it draws, a command palette or a list of shortcuts. A main menu's
// CHROMIUM item without a label shows the same one (WrenMenus.h).
//
// It has no "&" for a mnemonic. Wren promises a label, never its words, which
// differ between macOS and Windows and may change in any release.
//
// The label is the command's, whatever the Browser's state: PIN_TAB's does not
// become Unpin while the tab is pinned. NEW_TAB_TO_RIGHT's and
// CLOSE_TABS_TO_RIGHT's name the side for horizontal tabs, the left in a
// right-to-left language. An app with vertical tabs gives its own.
//
// Copies an empty string for NONE, an unknown value, and a command Chrome has
// no label for: SELECT_TAB_1 to SELECT_LAST_TAB, MOVE_TAB_NEXT,
// MOVE_TAB_PREVIOUS and PAGE_PASSWORDS, and on Windows also SELECT_NEXT_TAB,
// SELECT_PREVIOUS_TAB, FIND_NEXT and FIND_PREVIOUS.
WREN_API size_t Wren_CopyChromiumCommandLabel(WrenChromiumCommand command,
                                              char* buffer,
                                              size_t size);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_COMMANDS_H_
