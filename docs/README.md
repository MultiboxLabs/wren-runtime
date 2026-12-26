# Wren Runtime Documentation

Wren Runtime embeds Chromium's full browser layer in your app behind a C API, a Swift SDK, and a Rust SDK. You build and own the windows, tab strip, toolbar, and menus; Chromium handles tabs, Profiles, history, sessions, extensions, passwords, downloads, permissions, and DevTools.

Examples throughout these guides are shown in Swift and Rust. Both SDKs wrap the same C API, and each public symbol's doc comment names the C symbol it wraps.

## Start here

| Guide | What you will learn |
| --- | --- |
| [Getting started](getting-started.md) | Build, bundle, and run your first Wren Runtime app in Swift or Rust |
| [How a Wren Runtime app works](architecture.md) | Process model, Profiles, Browsers, tabs, change notifications, and callback rules |
| [Startup and configuration](startup-and-configuration.md) | Data directory, keychain, product branding, experimental DRM, passkeys and Sign in with Apple, default browser, quitting, and app updates |

## Core browser features

| Guide | What you will learn |
| --- | --- |
| [Profiles and data](profiles-and-data.md) | Persistent, ephemeral, and incognito Profiles, avatars, cookies, privacy settings, password manager, autofill, and importing from another browser |
| [Windows and tabs](windows-and-tabs.md) | Creating and attaching Browsers, popups, DevTools, tab lifecycle, groups, splits, side panels, media controls, screenshots, fullscreen, and user agents |
| [Navigation and sessions](navigation-and-sessions.md) | Tab navigation, intercepting navigations, routing new tabs and popups, session restore, persistent tab IDs, and recently closed tabs |
| [Omnibox and autocomplete](omnibox.md) | Reading the address bar state, querying Chromium's autocomplete suggestions, match styles, favicons, and opening or deleting suggestions |
| [Bookmarks and downloads](bookmarks-and-downloads.md) | Reading, searching, and editing bookmarks; tracking active downloads and history; running download actions and handling close/quit prompts |
| [Extensions and native messaging](extensions-and-native-messaging.md) | Managing installed extensions, toolbar actions, shipping bundled and internal app extensions, Manifest V2 policy, and in-process native messaging |
| [Page styles and scripts](page-styles-and-scripts.md) | Injecting CSS and JavaScript into matching pages before first paint, updating open tabs live, and running one-off scripts for their return values |
| [HTTP requests as a Profile](fetching.md) | Sending HTTP/HTTPS requests with a Profile's cookies, proxy, and cache without opening a tab |
| [DevTools Protocol](devtools-protocol.md) | Running Chrome DevTools Protocol commands in a tab or web view, receiving events, and bridging tools like Puppeteer |
| [Custom URL schemes](custom-schemes.md) | Serving pages and assets from your app's code at addresses such as `app://settings` |

## Building your UI

| Guide | What you will learn |
| --- | --- |
| [Toolbar, popovers, and prompts](toolbar-and-popovers.md) | Bubble anchors, page actions, content-setting icons, reusing or drawing Chromium's 14 popovers and toasts, and the unstable UI text header |
| [Menus, commands, keyboard, and clipboard](menus-and-keyboard.md) | Main menu, Dock menu / Jump List, page and custom context menus, Chromium's 64 commands, shortcut list, low-level key interception, and clipboard |
| [HTML UI and web views](html-ui-and-web-views.md) | Embedding non-tab web views, dev-server trusted origins, window dragging, transparency, scroll phases, experimental Liquid Glass, and web-view anchors |
| [Page and app messaging](page-messaging.md) | Calling native code with `wren.invoke`, pushing events with `wren.on`, and reading dropped file paths with `wren.pathForFile` |
| [Embedding tabs with `<wren-view>`](wren-view.md) | Placing live tabs and side panels inside HTML UI, switching tabs, flicker-free resizing, GPU snapshots, close animations, and keyboard focus |

## Shipping and reference

| Guide | What you will learn |
| --- | --- |
| [The `wren` CLI](wren-cli.md) | `wren install`, `wren bundle`, `wren-app.json`, signing, provisioning profiles, notarization, and packing extensions |
| [The C API](c-api.md) | Using Wren Runtime from C, Objective-C, or C++, snapshot memory ownership, handles, error codes, and platform notes |
| [Compatibility](compatibility.md) | Stability guarantees (core, unstable UI, experimental features), API versioning, and release migration steps |
| [What Wren Runtime does not support yet](limitations.md) | Current platform limits and unsupported Chromium features |
| [This release](this-release.md) | Release notes, Chromium version, fixes, and known issues |

## C header reference

The C headers in `include/` document every function, struct, default, error return, and threading contract in full. Including `Wren.h` pulls in all of them.

| Header | Contents |
| --- | --- |
| [`Wren.h`](../include/Wren.h) | Shared types, error codes, `Wren_Free`, API version, and main-thread posting |
| [`WrenStartup.h`](../include/WrenStartup.h) | `Wren_Main`, `WrenStartup`, branding, keychain, channel, and DRM |
| [`WrenApp.h`](../include/WrenApp.h) | Quitting, relaunching, updates on About, Warn Before Quitting, and default browser |
| [`WrenAppDelegate.h`](../include/WrenAppDelegate.h) | Application delegate callbacks and re-entrancy rules |
| [`WrenChanges.h`](../include/WrenChanges.h) | Change notification kinds and records |
| [`WrenProfile.h`](../include/WrenProfile.h) | Profiles, profile list, avatars, colors, clearing data, passwords, and autofill |
| [`WrenHistory.h`](../include/WrenHistory.h) | Importing browsing history into a Profile |
| [`WrenCookies.h`](../include/WrenCookies.h) | Reading, setting, deleting, and watching cookies; cookie settings |
| [`WrenFetch.h`](../include/WrenFetch.h) | HTTP requests sent as a Profile |
| [`WrenBrowser.h`](../include/WrenBrowser.h) | Browsers, window attachment, backgrounding, window requests, fullscreen, and side panels |
| [`WrenTabs.h`](../include/WrenTabs.h) | Tabs, tab groups, tab media controls, tab views, and DevTools |
| [`WrenSplitTabs.h`](../include/WrenSplitTabs.h) | Side-by-side split tabs |
| [`WrenInfoBars.h`](../include/WrenInfoBars.h) | Per-tab infobars: messages, icons, buttons, links, and actions |
| [`WrenCapture.h`](../include/WrenCapture.h) | PNG/JPEG tab screenshots and reading or watching page pixel colors |
| [`WrenNavigation.h`](../include/WrenNavigation.h) | Tab navigation, `on_navigation`, and `on_open_tab` |
| [`WrenSession.h`](../include/WrenSession.h) | Session restore, session exclusion, and recently closed tabs |
| [`WrenUserAgent.h`](../include/WrenUserAgent.h) | Default user agent, per-site rules, per-tab overrides, and client hints |
| [`WrenPageScripts.h`](../include/WrenPageScripts.h) | Injecting CSS and JavaScript by match pattern, plus one-off script execution |
| [`WrenDevToolsProtocol.h`](../include/WrenDevToolsProtocol.h) | In-process DevTools Protocol sessions for tabs, web views, and the browser |
| [`WrenOmnibox.h`](../include/WrenOmnibox.h) | Location bar state, omnibox autocomplete, pedals, and paste and go |
| [`WrenSearchEngines.h`](../include/WrenSearchEngines.h) | Profile search engines, default search engine, site search, and search suggestions |
| [`WrenBookmarks.h`](../include/WrenBookmarks.h) | Profile bookmark tree, search, and editing |
| [`WrenDownloads.h`](../include/WrenDownloads.h) | Active downloads, download history, download button, and cancel prompts |
| [`WrenExtensions.h`](../include/WrenExtensions.h) | Installed extensions, toolbar actions, bundled/internal extensions, and native messaging |
| [`WrenToolbar.h`](../include/WrenToolbar.h) | Bubble anchors, page actions, and content-setting icons |
| [`WrenUI.h`](../include/WrenUI.h) | Popover requests, stable popover state/actions, zoom, find, and QR code rendering |
| [`WrenPrompts.h`](../include/WrenPrompts.h) | Passwords, save address, save card, translate, permission prompts, and toasts |
| [`WrenUnstableUI.h`](../include/WrenUnstableUI.h) | Unstable Chrome localized UI strings and Chrome-specific bubble layouts |
| [`WrenCommands.h`](../include/WrenCommands.h) | Running and observing Chromium's 64 browser commands |
| [`WrenMenus.h`](../include/WrenMenus.h) | Main menu and Dock menu / Jump List |
| [`WrenContextMenus.h`](../include/WrenContextMenus.h) | Custom context menus and Chromium's page context menus |
| [`WrenKeyboard.h`](../include/WrenKeyboard.h) | Shortcut list, default shortcuts, and page key interception |
| [`WrenClipboard.h`](../include/WrenClipboard.h) | Reading and writing text and URLs on the system clipboard |
| [`WrenSchemes.h`](../include/WrenSchemes.h) | App-owned URL schemes and request handlers |
| [`WrenWebView.h`](../include/WrenWebView.h) | Web views, `<wren-view>`, messaging, dragging, scroll phases, and experimental Liquid Glass |

## Pre-1.0 note

Wren Runtime is pre-1.0. Your app links against a specific release and runs only with that release's framework. Check [Compatibility](compatibility.md) before upgrading to a newer version.
