// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: Profiles, avatars, colours, clearing browsing data, password manager
// and autofill (C API). Wren.h includes this header. Wren.h also explains
// threads, handles and strings.

#ifndef WREN_PUBLIC_WREN_PROFILE_H_
#define WREN_PUBLIC_WREN_PROFILE_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// --- Profiles ---------------------------------------------------------------

// Receives one reference to the Profile on success. On failure `profile` is
// NULL and `result` says why.
typedef void (*WrenProfileCallback)(void* context,
                                    WrenResult result,
                                    WrenProfile* profile);

// Opens a Profile by its ID. That may be a persistent Profile, which Chromium
// loads if needed, or an off-the-record or ephemeral Profile that is open.
// NULL opens the startup Profile: the one Chromium started this launch on.
// As in Chrome, that is the persistent Profile whose Browser was active last,
// and "Default" in a new user_data_dir. It stays the same until the app quits,
// unless it is deleted (see Wren_DeleteProfile).
WREN_API void Wren_OpenProfile(const char* id,
                               WrenProfileCallback callback,
                               void* context);

// Creates a persistent Profile. With an empty or NULL name, Chromium chooses
// one.
WREN_API void Wren_CreateProfile(const char* display_name,
                                 WrenProfileCallback callback,
                                 void* context);

// Creates an ephemeral Profile.
WREN_API void Wren_CreateEphemeralProfile(WrenProfileCallback callback,
                                          void* context);

// Gets the off-the-record Profile of a persistent or ephemeral Profile.
// `*result` receives one reference.
WREN_API WrenResult Wren_GetOffTheRecordProfile(WrenProfile* original,
                                                WrenProfile** result);

// While the app holds a reference to a persistent or ephemeral Profile,
// Chromium keeps the Profile loaded. A Profile that Wren_OpenProfile,
// Wren_CreateProfile or Wren_CreateEphemeralProfile handed over closes once
// the app has released every reference, unless one of its Browsers is open.
// Any other Profile Chromium loads, such as the startup Profile before the app
// opens it, stays loaded until its first Browser opens, as in Chrome.
WREN_API void Wren_RetainProfile(WrenProfile* profile);
WREN_API void Wren_ReleaseProfile(WrenProfile* profile);

WREN_API bool Wren_IsProfileOpen(WrenProfile* profile);
WREN_API WrenProfileKind Wren_GetProfileKind(WrenProfile* profile);
// Returns the Profile an off-the-record Profile belongs to. For any other
// Profile, returns `profile` itself. Borrowed.
WREN_API WrenProfile* Wren_GetOriginalProfile(WrenProfile* profile);

// Copies the Profile's ID, in UTF-8, and returns the length needed, including
// the NUL. A persistent or ephemeral Profile's ID is its directory name. An
// off-the-record Profile's ID is its original Profile's ID followed by
// ":off-the-record".
WREN_API size_t Wren_CopyProfileID(WrenProfile* profile,
                                   char* buffer,
                                   size_t size);

// Renames a persistent Profile, as Chrome's settings page does. `name` is
// UTF-8, and Wren trims whitespace at either end. The list has the new name
// when the call returns, and WREN_CHANGE_PROFILES reports it. Returns
// WREN_ERROR_INVALID_ARGUMENT for a name that is empty after trimming, or for
// an off-the-record or ephemeral Profile, and WREN_ERROR_CLOSED once the
// Profile has closed.
WREN_API WrenResult Wren_RenameProfile(WrenProfile* profile, const char* name);

// Deletes a persistent Profile, as Chrome's profile picker does. `callback`
// gets the result.
//
// First Wren closes the Profile's Browsers and those of its off-the-record
// Profiles, as quitting closes them. Each page's beforeunload may ask. If one
// cancels, nothing is deleted, and `callback` gets WREN_ERROR_CANCELLED. Then
// Chromium cancels the Profile's downloads in progress without asking, and
// removes its data. Its directory goes when the app quits.
//
// When `callback` gets WREN_OK, the Profile's handle and those of its
// off-the-record Profiles have closed, and so have their web views' pages.
// WREN_CHANGE_PROFILE_CLOSED reports each handle the app has. The list no
// longer has the Profile, and Wren_OpenProfile refuses its ID. The startup
// Profile can be deleted too. Wren_OpenProfile(NULL) then opens the persistent
// Profile that Chromium moves to, as Chrome does: the one whose Browser was
// active last, or another listed Profile. Unless an ephemeral Profile's
// Browser was active last, the next launch starts on that Profile too. It
// stays the startup Profile until the app quits, unless it is deleted too.
//
// A delete from Chromium's own pages, such as chrome://profile-picker in a
// tab, closes the handles and pages the same way.
//
// `callback` gets one of these errors without anything being done:
//
// - WREN_ERROR_INVALID_ARGUMENT for an off-the-record or ephemeral Profile.
// - WREN_ERROR_CLOSED once the Profile has closed.
// - WREN_ERROR_NOT_ALLOWED for the last persistent Profile, which Chrome
//   would replace with a new one, one being deleted already, one with a
//   Browser in a Wren_CloseBrowsers request, or while a quit is under way.
WREN_API void Wren_DeleteProfile(WrenProfile* profile,
                                 WrenResultCallback callback,
                                 void* context);

// Chromium's ID for one of its built-in Profile avatars. WREN_NO_AVATAR means
// none.
typedef size_t WrenAvatarID;
#define WREN_NO_AVATAR SIZE_MAX

// One persistent Profile in user_data_dir, loaded or not.
typedef struct WrenProfileListEntry {
  // The Profile's ID, its directory name, as Wren_CopyProfileID gives it.
  const char* id;
  // The Profile's name, as Chrome's Profile menu shows it.
  const char* name;
  // The Profile's avatar ID.
  WrenAvatarID avatar;
} WrenProfileListEntry;

typedef struct WrenProfileList {
  const WrenProfileListEntry* entries;
  size_t entry_count;
} WrenProfileList;

// Reads the persistent Profiles in user_data_dir into an owned copy, freed
// with Wren_Free.
WREN_API WrenResult Wren_CopyProfileList(WrenProfileList** list);
// Copies a listed Profile's avatar as a PNG, as Chromium draws it, loaded or
// not: the placeholder in the Profile's colours, or Chromium's picture.
// `id` is the Profile's ID. `points` is 1 to 1024 and `scale` is at most 4.
//
// Chromium downloads a picture's large image from www.gstatic.com once, as
// Chrome does, and draws the small one built into it until then.
// WREN_CHANGE_PROFILES reports the large one.
//
// Returns the PNG's size, and copies it only if `size` is large enough.
// Returns 0 if no listed Profile has the ID.
WREN_API size_t Wren_CopyProfileAvatarPNG(const char* id,
                                          int points,
                                          double scale,
                                          uint8_t* buffer,
                                          size_t size);

// --- Avatars and colours ----------------------------------------------------

// One avatar Chrome's settings page offers.
typedef struct WrenAvatar {
  WrenAvatarID id;
  // The avatar's label in UTF-8, such as "Avatar cat".
  const char* label;
} WrenAvatar;

typedef struct WrenAvatarList {
  const WrenAvatar* avatars;
  size_t avatar_count;
} WrenAvatarList;

// Reads the avatars Chrome's settings page offers, in its order, into an owned
// copy freed with Wren_Free. The first is the placeholder, a silhouette in the
// Profile's colours. The rest are Chromium's pictures. An avatar ID is
// Chromium's own, the same from one version to the next.
WREN_API WrenResult Wren_CopyAvatars(WrenAvatarList** avatars);
// Copies the avatar as a PNG, `points` square at `scale`, as the settings
// page shows it: the placeholder in Chromium's default colours, and a
// picture's small image. `points` is 1 to 1024 and `scale` is at most 4.
//
// Returns the PNG's size, and copies it only if `size` is large enough.
// Returns 0 for an ID Chromium does not know.
WREN_API size_t Wren_CopyAvatarPNG(WrenAvatarID avatar,
                                   int points,
                                   double scale,
                                   uint8_t* buffer,
                                   size_t size);

// Sets a persistent Profile's avatar, as Chrome's settings page does. Any ID
// Chromium knows is accepted, including older ones it no longer offers. The
// list has the new avatar when the call returns, and WREN_CHANGE_PROFILES
// reports it. Returns WREN_ERROR_INVALID_ARGUMENT for an unknown ID, or for
// an off-the-record or ephemeral Profile, and WREN_ERROR_CLOSED once the
// Profile has closed.
WREN_API WrenResult Wren_SetProfileAvatar(WrenProfile* profile,
                                          WrenAvatarID avatar);

// A persistent Profile's colour is its theme's, as in Chrome, where
// chrome://settings/appearance sets it. Chromium makes its colours from it,
// in light and dark. It keeps colours made from it with the Profile's list
// entry, for its profile picker and the placeholder avatar. Wren keeps them
// following the theme, even for a Profile with no Browser. WREN_CHANGE_PROFILES
// reports a new colour, from the app or from Chromium's pages.
//
// Sets the colour, an opaque 0xFFRRGGBB, as Chrome's colour picker does.
// Returns WREN_ERROR_INVALID_ARGUMENT for a colour that is not opaque, or for
// an off-the-record or ephemeral Profile, and WREN_ERROR_CLOSED once the
// Profile has closed.
WREN_API WrenResult Wren_SetProfileColor(WrenProfile* profile, uint32_t color);
// Goes back to Chromium's default colours, as the picker's default does.
// Returns the errors Wren_SetProfileColor returns.
WREN_API WrenResult Wren_ResetProfileColor(WrenProfile* profile);
// Reads a persistent Profile's colour: sets `*has_color` to whether a custom
// colour is set, and `*color` to that colour (0 when none). Returns
// WREN_ERROR_INVALID_ARGUMENT for a NULL argument or a non-persistent Profile,
// and WREN_ERROR_CLOSED once the Profile has closed.
WREN_API WrenResult Wren_GetProfileColor(WrenProfile* profile,
                                         uint32_t* color,
                                         bool* has_color);

// --- Clearing browsing data -------------------------------------------------

// The kinds of data Chrome's Clear browsing data dialog clears.
typedef enum WrenBrowsingData {
  WREN_BROWSING_DATA_HISTORY = 1u << 0,
  WREN_BROWSING_DATA_DOWNLOADS = 1u << 1,
  // Cached images and files.
  WREN_BROWSING_DATA_CACHE = 1u << 2,
  // Cookies and the storage of websites.
  WREN_BROWSING_DATA_SITE_DATA = 1u << 3,
  // Autofill's form data.
  WREN_BROWSING_DATA_FORM_DATA = 1u << 4,
  // Permissions and other settings the user gave sites.
  WREN_BROWSING_DATA_SITE_SETTINGS = 1u << 5,
  // The storage of installed web apps' sites.
  WREN_BROWSING_DATA_HOSTED_APPS_DATA = 1u << 6,
} WrenBrowsingData;

// The periods the dialog offers. Each but the last ends now.
typedef enum WrenTimePeriod {
  WREN_TIME_PERIOD_LAST_15_MINUTES = 0,
  WREN_TIME_PERIOD_LAST_HOUR = 1,
  WREN_TIME_PERIOD_LAST_DAY = 2,
  WREN_TIME_PERIOD_LAST_WEEK = 3,
  WREN_TIME_PERIOD_FOUR_WEEKS = 4,
  WREN_TIME_PERIOD_ALL_TIME = 5,
  // Everything older than 30 days.
  WREN_TIME_PERIOD_OLDER_THAN_30_DAYS = 6,
} WrenTimePeriod;

// Receives the result of Wren_ClearBrowsingData. With WREN_OK, `failed` has
// the WrenBrowsingData bits of the kinds Chromium could not clear, or 0.
typedef void (*WrenClearBrowsingDataCallback)(void* context,
                                              WrenResult result,
                                              uint32_t failed);

// Clears the Profile's data of the kinds in `kinds`, WrenBrowsingData bits,
// for `period`, as Chrome's Clear browsing data dialog does. Any kind of
// Profile may be cleared. Site data is cleared for websites only: the app's
// own scheme pages keep their storage, as Chromium's chrome:// pages do.
// `callback` gets the result once Chromium has finished, from the event loop.
// It is not called if the app quits first.
//
// `callback` gets one of these errors without anything being cleared:
//
// - WREN_ERROR_INVALID_ARGUMENT for no kinds, an unknown bit or an unknown
//   period.
// - WREN_ERROR_CLOSED once the Profile has closed.
// - WREN_ERROR_NOT_ALLOWED for history or downloads where policy forbids
//   deleting history (AllowDeletingBrowserHistory). Chrome's dialog skips
//   them without saying.
WREN_API void Wren_ClearBrowsingData(WrenProfile* profile,
                                     uint32_t kinds,
                                     WrenTimePeriod period,
                                     WrenClearBrowsingDataCallback callback,
                                     void* context);

// --- The password manager ---------------------------------------------------

// Chromium's password manager in a Profile: saving and filling passwords, its
// key in the address bar (WREN_PAGE_ACTION_PASSWORDS) and its prompts
// (WREN_POPOVER_PASSWORDS). It is on unless the app turns it off. An app with
// a password manager of its own, or an extension's, turns it off. Addresses,
// payment methods and the values typed before in a field are autofill's
// (Wren_SetAutofill).
typedef struct WrenPasswordManagerState {
  // On, as in Chrome. Off, Chromium offers to save no password, fills none,
  // suggests none, signs in to no site, and shows no key or prompt. What is
  // saved stays saved, and chrome://password-manager still lists it.
  bool on;
  // Policy sets the sites it is off for (PasswordManagerBlocklist), and
  // Wren_SetPasswordManager refuses to change it.
  bool managed;
} WrenPasswordManagerState;

// Fills `state`. An off-the-record Profile has its original's. Returns
// WREN_ERROR_CLOSED once the Profile has closed.
WREN_API WrenResult
Wren_GetPasswordManagerState(WrenProfile* profile,
                             WrenPasswordManagerState* state);

// Turns the password manager on or off for `profile` and its off-the-record
// Profile, and for later launches. Pages loaded from a moment after the call
// follow it; a page already filled keeps its values. Off also turns Chrome's
// "Offer to save passwords" and "Sign in automatically" off in Settings,
// unless the user turned them on. On an off-the-record Profile, it sets its
// original's.
//
// Returns WREN_ERROR_NOT_ALLOWED where policy sets it, or inside a callback
// that runs inside Chromium's call, and WREN_ERROR_CLOSED once the Profile
// has closed.
WREN_API WrenResult Wren_SetPasswordManager(WrenProfile* profile, bool on);

// --- Autofill ---------------------------------------------------------------

// Chromium's autofill in a Profile: saving and filling addresses and payment
// methods, offering again the values typed before in a field of the same name
// (autocomplete), and its prompts to save an address or a card
// (WREN_POPOVER_SAVE_ADDRESS and WREN_POPOVER_SAVE_CARD). It is on unless the
// app or the user turns it off. Passwords are the password manager's: an app
// that wants Chromium to fill nothing turns both off.
typedef struct WrenAutofillState {
  // On, as in Chrome, while either of Chrome's switches in Settings is on:
  // "Save and fill addresses" (chrome://settings/addresses) and "Save and
  // fill payment methods" (chrome://settings/payments). Off, Chromium saves,
  // fills and suggests no address, no typed value, no card and no IBAN, and
  // asks to save none. What is saved stays saved, and Settings still lists
  // it. A page's own <datalist> suggestions still show.
  bool on;
  // Policy sets either switch (AutofillAddressEnabled or
  // AutofillCreditCardEnabled), and Wren_SetAutofill refuses to change it.
  bool managed;
} WrenAutofillState;

// Fills `state`. An off-the-record Profile has its original's. From the
// first call for `profile`, the app hears WREN_CHANGE_AUTOFILL for it.
// Returns WREN_ERROR_CLOSED once the Profile has closed.
WREN_API WrenResult Wren_GetAutofillState(WrenProfile* profile,
                                          WrenAutofillState* state);

// Turns autofill on or off for `profile` and its off-the-record Profile, and
// for later launches, by turning both of Settings' switches on or off. The
// user may turn either back on in Settings, and the app hears it as
// WREN_CHANGE_AUTOFILL. A page follows it from the next time a field asks
// for suggestions; a page already filled keeps its values. On an
// off-the-record Profile, it sets its original's. It may be called inside
// on_popover.
//
// Returns WREN_ERROR_NOT_ALLOWED where policy sets either switch, and then
// changes neither. Returns WREN_ERROR_CLOSED once the Profile has closed.
WREN_API WrenResult Wren_SetAutofill(WrenProfile* profile, bool on);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_PROFILE_H_
