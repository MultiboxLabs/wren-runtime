// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: Wren_Main, which starts Chromium, and the settings it reads (C API).
// Wren.h includes this header. Wren.h also explains threads and handles.
//
// Some of WrenStartup's fields have types from the headers of their subjects:
//
// - WrenScheme, the app's URL schemes, in WrenSchemes.h
// - WrenAppExtension and WrenNativeHost, the extensions the app ships and the
//   native messaging hosts it answers, in WrenExtensions.h
// - WrenUserAgent, the app's default user agent, in WrenUserAgent.h

#ifndef WREN_PUBLIC_WREN_STARTUP_H_
#define WREN_PUBLIC_WREN_STARTUP_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// Where Chromium keeps its encryption key for cookies and passwords. On
// Windows both values mean Chromium's own key, which Windows' DPAPI protects,
// in the user data directory's Local State. Wren then uses no keychain_name,
// though WREN_KEYCHAIN_SYSTEM still requires one.
typedef enum WrenKeychain {
  // The login Keychain, as the item "<keychain_name> Safe Storage". It needs
  // an app signed with a stable identity. An ad hoc build asks the user for
  // access after every rebuild.
  WREN_KEYCHAIN_SYSTEM = 1,
  // A fixed in-memory key. For development and tests only.
  WREN_KEYCHAIN_MOCK = 2,
} WrenKeychain;

// The main menu Wren installs before on_ready. After that, the app may set its
// own from data (Wren_SetMainMenu, WrenMenus.h), or edit or replace
// NSApp.mainMenu itself. Windows has no menu bar. There Wren installs no
// menu.
typedef enum WrenDefaultMenu {
  // App, File, Edit, View and Window menus, like Electron's default. The View
  // menu's Reload, Force Reload, Toggle Developer Tools and zoom items act on
  // the key window's Browser, the one attached to a view in it. Its Quit item
  // is WREN_MENU_ROLE_QUIT (WrenMenus.h).
  WREN_MENU_DEFAULT = 0,
  // Chrome's main menu, without the lists Chrome fills in as it runs. Those
  // are profiles, bookmarks, history, open tabs and saved groups.
  //
  // Its commands act on the key window's Browser. With none, they act as in
  // Chrome with no window open. Find opens Chromium's find bar. Commands whose
  // UI Wren lacks, such as Name Window, are disabled. Edit it like any NSMenu.
  // An item copied from it keeps its target.
  WREN_MENU_CHROMIUM = 1,
} WrenDefaultMenu;

// The release channel Chromium reports, as Chrome reports its own. Chromium
// opens some extension APIs, such as the processes permission, only on the
// dev or canary channel, and some behaviour differs between channels.
typedef enum WrenChannel {
  // Chromium's own, which a build of Chromium reports. Chromium treats it as
  // a developer's build, below canary, so every extension gets the APIs
  // Chrome keeps to its dev and canary channels.
  WREN_CHANNEL_UNKNOWN = 0,
  // Chrome's channels.
  WREN_CHANNEL_STABLE = 1,
  WREN_CHANNEL_BETA = 2,
  WREN_CHANNEL_DEV = 3,
  WREN_CHANNEL_CANARY = 4,
} WrenChannel;

// Which Manifest V2 extensions may run. Chromium refuses to install any other,
// and turns off one that is installed. The Chrome Web Store refuses them all,
// whatever this says. Component extensions are not affected.
typedef enum WrenManifestV2 {
  // None, as in Chrome.
  WREN_MANIFEST_V2_NONE = 0,
  // The extensions WrenStartup.manifest_v2_ids names, the app's or the
  // user's.
  WREN_MANIFEST_V2_LISTED = 1,
  // All of them, an unpacked one the user loads among them.
  WREN_MANIFEST_V2_ALL = 2,
} WrenManifestV2;

// The look of the dialogs and popovers Chromium draws itself, such as a page's
// alerts, permission prompts, page info and the certificate viewer, and of
// the bubble that says how to leave full screen. It doesn't change Chromium's
// pages, such as Settings, or the popovers the app draws itself from their
// state.
typedef enum WrenDialogLook {
  // Chromium's own, as in Chrome.
  WREN_DIALOG_LOOK_CHROMIUM = 0,
  // The platform's, in light and dark: the system's dialog background, the
  // user's accent colour for the default button, and a neutral fill for the
  // others; rounded corners on every dialog, including the certificate
  // viewer (a macOS alert's or Windows 11's); and a compact, rounded
  // full-screen bubble.
  WREN_DIALOG_LOOK_PLATFORM = 1,
} WrenDialogLook;

// The look of the window a page's video plays in when it goes Picture in
// Picture. A Document Picture-in-Picture window is a Browser
// (WREN_BROWSER_PICTURE_IN_PICTURE) and keeps the app's look.
typedef enum WrenPictureInPictureLook {
  // Chromium's own, as in Chrome.
  WREN_PICTURE_IN_PICTURE_LOOK_CHROMIUM = 0,
  // The platform's: rounded corners, and controls that fade in over the
  // video while the pointer is on it, laid out as the system's own player
  // lays them out. On macOS the controls are Liquid Glass, and two fingers
  // on the trackpad move the window, which springs into the nearest corner
  // of the screen (or the corner a flick throws it towards). On Windows
  // they're plain glyphs with a circle under the pointer. The page's origin
  // doesn't show, and a double-click on the video goes back to its tab.
  WREN_PICTURE_IN_PICTURE_LOOK_PLATFORM = 1,
} WrenPictureInPictureLook;

// How Chromium starts. Wren reads every field before Wren_Main hands control
// to Chromium. It copies the strings and the icons.
typedef struct WrenStartup {
  // Required: WREN_API_VERSION.
  uint32_t api_version;
  // Required: WREN_UNSTABLE_UI_VERSION (WrenUnstableUI.h).
  uint32_t unstable_ui_version;
  // Required. An absolute path, in UTF-8. Only one process at a time can run
  // with a directory.
  const char* user_data_dir;
  // Optional. The startup Profile's name, in UTF-8, if Chromium creates the
  // Profile in this launch, as it does at the first launch in a new
  // user_data_dir. It never renames a Profile that exists. Wren trims
  // whitespace at either end. NULL lets Chromium choose the name, as
  // Wren_CreateProfile does without one. A name that is empty after trimming
  // ends Wren_Main with WREN_EXIT_INVALID_STARTUP.
  const char* startup_profile_name;
  // Required.
  WrenKeychain keychain;
  // Required for WREN_KEYCHAIN_SYSTEM, such as "Wren Sample". Keep it the same
  // across versions of the app. A new name means a new key, and Chromium can
  // no longer decrypt the cookies and passwords it already has.
  const char* keychain_name;
  // Optional. Extra Chromium command-line switches, each starting with "--".
  // Wren rejects switches that would override the settings in this struct.
  // Chromium's switches are not part of Wren's API. Any of them may change or
  // go with a Chromium release.
  const char* const* chromium_switches;
  size_t chromium_switch_count;

  WrenDefaultMenu menu;
  // Optional. The app's name in Chromium's own UI, in place of "Chromium",
  // "Chrome" and "Google Chrome". Chromium's own UI is its WebUI pages, such as
  // Settings and the New Tab page, and its dialogs, prompts and toasts.
  // Without it, they say "Chromium", so a shipped app sets it.
  //
  // Google's products, such as the Chrome Web Store, keep their names, and so
  // do strings about the Chromium project, such as copyright and credits.
  // NULL keeps Chromium's name. 1 to 64 characters, with no whitespace at
  // either end, no control characters, and none of $ { } # < > & ".
  const char* product_name;
  // Optional. A square PNG, 256 to 4096 pixels wide, shown as Chromium's
  // product logo in Settings > About, chrome://version and dialogs. NULL keeps
  // Chromium's logo. On its own, it serves every variant below.
  const void* product_icon_png;
  size_t product_icon_png_size;
  // Optional variants, each shown where Chromium shows that variant of its
  // logo. They need product_icon_png. Where each one appears, and what a NULL
  // one falls back to:
  //
  // - product_icon_png: Settings > About, the WebUI toolbars of Settings,
  //   Extensions and History in light mode, chrome://version in light mode,
  //   and dialogs. Wren renders exact sizes from it, so they stay sharp.
  // - product_icon_dark_png: chrome://version in dark mode. Falls back to
  //   product_icon_png.
  // - product_icon_svg: the profile picker, the first-run and search engine
  //   choice pages, and the default-browser dialog. Falls back to
  //   product_icon_png.
  // - product_icon_dark_svg: WebUI toolbars in dark mode. Falls back to the
  //   dark PNG, then the SVG, then product_icon_png.
  //
  // Chromium's light toolbars always use a PNG, never an SVG. The dark PNG
  // follows product_icon_png's rules. An SVG is UTF-8 text that starts with
  // <svg or <?xml, up to 1 MiB.
  const void* product_icon_dark_png;
  size_t product_icon_dark_png_size;
  const void* product_icon_svg;
  size_t product_icon_svg_size;
  const void* product_icon_dark_svg;
  size_t product_icon_dark_svg_size;
  // Optional. Shown as given, in every language, in place of Chromium's
  // copyright line and company name, in Settings > About and chrome://version.
  // NULL keeps Chromium's, "The Chromium Authors". The same rules as
  // product_name apply, but the copyright line may have up to 128
  // characters.
  const char*
      copyright;  // e.g. "Copyright 2026 Wren Authors. All rights reserved."
  const char* company_name;  // e.g. "Wren Authors"
  // Optional. An https URL that "Get help" in Settings > About opens in a new
  // tab. NULL hides the row, because Chromium's own help is Google's.
  const char* help_url;
  // Optional. The app's version, such as "1.2.0", shown in Settings > About as
  // "Version 1.2.0 (Official Build, Chromium 156.0.8078.48)". NULL shows
  // Chromium's version alone. The same rules as product_name apply.
  const char* app_version;
  // Optional. The app's own URL schemes. Chromium fixes its list of schemes
  // as it starts, so the app cannot add one later. The handlers the app sets
  // after on_ready answer their requests (Wren_SetSchemeHandler).
  const WrenScheme* schemes;
  size_t scheme_count;
  // Optional. The extensions the app ships, for this launch only. Wren reads
  // each one's ID and version before Chromium starts. These end Wren_Main with
  // WREN_EXIT_INVALID_STARTUP:
  //
  // - a missing file or folder
  // - a bundled extension's file that is not a CRX3 file
  // - an internal extension's manifest.json without a key
  // - a manifest without a valid version
  // - two extensions with one ID
  //
  // Chromium checks a .crx file's signature later, when it installs the file.
  // "App extensions" in WrenExtensions.h says what Wren does with them.
  const WrenAppExtension* extensions;
  size_t extension_count;
  // Optional. Which Manifest V2 extensions may run. 0 is
  // WREN_MANIFEST_V2_NONE. manifest_v2_ids are extension IDs, each 32 letters
  // from a to p, and are only for WREN_MANIFEST_V2_LISTED.
  WrenManifestV2 manifest_v2;
  const char* const* manifest_v2_ids;
  size_t manifest_v2_id_count;
  // Optional. The native messaging hosts the app answers. A bad name, a bad
  // or missing ID, or two hosts with one name end Wren_Main with
  // WREN_EXIT_INVALID_STARTUP. The handlers the app sets after on_ready
  // answer their ports (Wren_SetNativeHostHandler).
  const WrenNativeHost* native_hosts;
  size_t native_host_count;
  // Optional. The channel Chromium reports, in every process. 0 is
  // WREN_CHANNEL_UNKNOWN. A value outside WrenChannel ends Wren_Main with
  // WREN_EXIT_INVALID_STARTUP.
  WrenChannel channel;
  // Optional. The app's own Google API key, which Chromium sends to Google's
  // services in place of Chrome's. Safe Browsing's lists download only with a
  // key. Get one from Google for the Safe Browsing API, under Google's terms.
  // Chromium sends the key to its other Google services too. NULL sets none.
  // A key is 1 to 256 letters, digits, "-" and "_". Any other ends Wren_Main
  // with WREN_EXIT_INVALID_STARTUP.
  const char* google_api_key;
  // Optional. The app's default user agent, which every page, worker and
  // request sends unless a site rule or a tab's setting chooses another
  // (WrenUserAgent.h). Chromium's processes read it as they start, so it is
  // set here and nowhere else. NULL keeps Chromium's. With
  // WREN_CLIENT_HINTS_DEFAULT, it sends Chromium's client hints. A value that
  // breaks WrenUserAgent's rules ends Wren_Main with
  // WREN_EXIT_INVALID_STARTUP.
  const WrenUserAgent* user_agent;
  // Experimental. Enables DRM, as far as the platform supports it.
  // On Windows it is PlayReady on x64, at both of its security levels:
  // software-secure (SL2000) on Windows 10 2004 or later, and hardware-secure
  // (SL3000) on Windows 11 with a GPU that has it.
  bool drm;
  // Experimental. macOS only; ignored on Windows. When a tab's page starts Sign
  // in with Apple, macOS's own Sign in with Apple sheet opens over the app's
  // window, as in Safari, in place of Apple's sign-in page. The page gets
  // Apple's answer as it would from that page. WrenTabState.sign_in_with_apple
  // tells the app while the sheet is open.
  //
  // It uses an undocumented macOS service (AppSSO), the one Safari uses,
  // because macOS has no documented API for it. Apple may change or remove
  // the service in any macOS release; if it does, pages use Apple's sign-in
  // page as before.
  //
  // macOS answers only an app signed with the
  // com.apple.developer.web-browser.public-key-credential entitlement, which
  // Apple grants on request and which needs a provisioning profile. Without
  // it, or in an ad hoc signed build, pages use Apple's sign-in page.
  bool sign_in_with_apple;
  // Optional. The look of Chromium's dialogs and popovers. 0 is
  // WREN_DIALOG_LOOK_CHROMIUM. A value outside WrenDialogLook ends Wren_Main
  // with WREN_EXIT_INVALID_STARTUP.
  WrenDialogLook dialog_look;
  // Optional. The look of a page's video in Picture in Picture. 0 is
  // WREN_PICTURE_IN_PICTURE_LOOK_CHROMIUM. A value outside
  // WrenPictureInPictureLook ends Wren_Main with WREN_EXIT_INVALID_STARTUP.
  WrenPictureInPictureLook picture_in_picture_look;
} WrenStartup;

typedef enum WrenExitStatus {
  WREN_EXIT_NORMAL = 0,
  // The startup settings or the delegate were invalid, and Chromium never
  // started. Wren prints the reason to stderr.
  WREN_EXIT_INVALID_STARTUP = 1,
  // Another process holds user_data_dir. Wren told that process about this
  // launch, and this one opens nothing.
  WREN_EXIT_ALREADY_RUNNING = 2,
  // Chromium exited with an error.
  WREN_EXIT_CHROMIUM_ERROR = 3,
  // WrenStartup.api_version is not this framework's WREN_API_VERSION, or
  // unstable_ui_version is not its WREN_UNSTABLE_UI_VERSION.
  WREN_EXIT_API_MISMATCH = 4,
} WrenExitStatus;

// Runs Chromium's browser process in this process. It creates NSApplication
// and runs its event loop, in place of NSApplicationMain. On Windows it runs
// Chromium's own event loop, and the app calls it from WrenAppMain. It returns
// after quit, once every Profile and Browser handle reports closed.
//
// Handles the app still holds stay valid after it returns. They report
// closed. The app may release them then, as an object that owns one does when
// it is destroyed, or not at all.
WREN_API WrenExitStatus Wren_Main(const WrenStartup* startup,
                                  const WrenAppDelegate* delegate);

#if defined(_WIN32)
// The app's entry on Windows. The app is a DLL, and its executable is Wren's,
// renamed. The DLL exports a function of this type named WrenAppMain, with C
// linkage:
//
//   __declspec(dllexport) WrenExitStatus WrenAppMain(void) { ... }
//
// Wren calls it once, in the browser process only, on the main thread, before
// Chromium starts. It calls Wren_Main once, on that thread, and returns what
// Wren_Main returns, which becomes the process's exit code.
typedef WrenExitStatus (*WrenAppMainFunction)(void);
#endif

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_STARTUP_H_
