# Profiles and data

A Profile holds one person's browsing state: cookies, history, bookmarks, saved passwords, autofill data, downloads, extensions, and site permissions. Every Browser and WebView belongs to a Profile.

## Profile kinds

Wren Runtime supports three kinds of Profiles:

- **Persistent:** `.persistent` / `ProfileKind::Persistent`. Saved on disk inside `userDataDirectory` and listed in the Profile list. The startup Profile is persistent.
- **Ephemeral:** `.ephemeral` / `ProfileKind::Ephemeral`. Stored temporarily on disk while open, hidden from the Profile list, and deleted once nothing holds a reference to it. Useful for isolated workspaces or temporary sessions that still need disk-backed storage while running.
- **Off-the-record:** `.offTheRecord` / `ProfileKind::OffTheRecord`. Incognito mode, always attached to an existing persistent or ephemeral Profile (`profile.original`). Its cookies, cache, and history stay in memory and vanish when its last Browser closes and no handle remains.

## Opening, creating, and deleting Profiles

All Profile creation and opening calls are asynchronous and deliver their result from the event loop:

**Swift**

```swift
// Open the startup Profile (pass id: nil), or a specific persistent Profile by ID.
WrenApp.openProfile { result in
    guard case .success(let profile) = result else { return }
    // Open its off-the-record (incognito) Profile when needed:
    let incognito = try? profile.offTheRecord()
}

// Create a new persistent Profile.
WrenApp.createProfile(displayName: "Work") { result in
    // Use the new Profile...
}

// Create a temporary ephemeral Profile.
WrenApp.createEphemeralProfile { result in
    // Deleted automatically once closed and unreferenced.
}
```

**Rust**

```rust
// Open the startup Profile (pass None), or a specific persistent Profile by ID.
mt.open_profile(None, |result| {
    let Ok(profile) = result else { return };
    let _incognito = profile.off_the_record().ok();
});

// Create a new persistent Profile.
mt.create_profile(Some("Work"), |result| {
    // Use the new Profile...
});

// Create a temporary ephemeral Profile.
mt.create_ephemeral_profile(|result| {
    // Deleted automatically once closed and unreferenced.
});
```

- **Lifetime rule:** Keep a reference to any Profile you plan to reuse. If you drop your last handle while no Browsers are open for that Profile, Chromium starts closing it; opening the same Profile again immediately while its files are still closing can leave pages unable to load.
- **Deleting a persistent Profile:** Call `profile.delete { result in ... }` / `profile.delete(|result| ...)`. Wren Runtime closes all of its Browsers (including off-the-record Browsers) first; if a page's `beforeunload` cancels the close, deletion fails with `.cancelled`. Deleting the last remaining persistent Profile fails with `.notAllowed`.
- **Change notifications:** Watch `.profiles` (list, names, avatars, or colors changed), `.profileOpened`, and `.profileClosed`.

## Profile list, names, avatars, and theme colors

Read the list of all persistent Profiles (whether currently loaded or not) with `WrenApp.profileList` / `mt.profile_list()`. Each entry includes `id`, `name`, and `avatar`. An open Profile's theme color is `profile.color` (below).

- **Rename:** `try profile.rename("Personal")` / `profile.rename("Personal")?` (persistent Profiles only).
- **Avatars:** List Chrome's built-in avatars with `WrenApp.avatars` / `mt.avatars()`, render an avatar icon PNG with `WrenApp.avatarPNG(id, points:scale:)` / `mt.avatar_png(...)`, render a listed Profile's current avatar PNG with `WrenApp.profileAvatarPNG(id:points:scale:)`, and assign an avatar with `profile.setAvatar(avatarID)`.
- **Theme colors:** Read `profile.color` (opaque `0xFFRRGGBB`, or `nil`/`None` for default), change it with `profile.setColor(0xFF3A7AFE)`, or restore defaults with `profile.resetColor()`.

## Cookies

Every Profile has its own cookie store (off-the-record Profiles have separate in-memory stores). All cookie reads, writes, and deletes are asynchronous and flush to disk before invoking your completion closure.

### Reading, setting, and deleting cookies

**Swift**

```swift
// Read cookies matching a filter (or nil for all cookies).
profile.cookies(matching: CookieFilter(domain: ".example.com")) { result in
    if case .success(let cookies) = result {
        print("Found \(cookies.count) cookies")
    }
}

// Set or replace cookies (matched by name, domain, path, and partition).
let cookie = Cookie(
    name: "session",
    value: "abc123",
    domain: "example.com",
    path: "/",
    secure: true,
    httpOnly: true,
    sameSite: .lax
)
profile.setCookies([cookie]) { result in
    // Each entry reports .ok or why Chromium rejected the cookie.
}

// Delete cookies matching a filter (pass nil to delete all cookies).
profile.deleteCookies(matching: CookieFilter(url: "https://example.com")) { result in
    // Completion receives the number of deleted cookies.
}
```

**Rust**

```rust
let filter = wren::CookieFilter {
    domain: Some(".example.com".into()),
    ..Default::default()
};
profile.cookies(Some(&filter), |result| {
    if let Ok(cookies) = result {
        println!("Found {} cookies", cookies.len());
    }
});

let cookie = wren::Cookie {
    name: "session".into(),
    value: "abc123".into(),
    domain: "example.com".into(),
    path: "/".into(),
    created_ms: 0,
    expires_ms: 0,
    last_access_ms: 0,
    secure: true,
    http_only: true,
    same_site: wren::CookieSameSite::Lax,
    priority: wren::CookiePriority::Medium,
    partition_site: None,
    partition_cross_site_ancestor: false,
};
profile.set_cookies(&[cookie], |_result| {});

let delete_filter = wren::CookieFilter {
    url: Some("https://example.com".into()),
    ..Default::default()
};
profile.delete_cookies(Some(&delete_filter), |_result| {});
```

### Watching cookie changes

Call `profile.watchCookies { changes in ... }` / `profile.watch_cookies(|changes| ...)` to receive batched `CookieChange` events (`cookie` and `cause`: `.set`, `.deleted`, `.replaced`, `.expired`, `.evicted`, `.setExpired`). Keep the returned `CookieWatch` alive while you want updates; call `stop()` or drop it to unsubscribe.

### Cookie and site-data settings

Manage Chrome's privacy defaults for a Profile (off-the-record Profiles read and write their original Profile's settings):

- Read current settings with `profile.cookieSettings()` (enables `.cookieSettings` change notifications).
- Block or allow third-party cookies with `profile.setThirdPartyCookiesBlocked(_:)`.
- Set the default site-data policy with `profile.setSiteDataDefault(_:)` (`.allow`, `.deleteOnClose`, `.block`).

Both setters return `.notAllowed` if enterprise policy or an extension controls the setting.

## Clearing browsing data

Clear history, downloads, cache, cookies and other site data, autofill form data, site settings, or hosted app data for a time range (`last15Minutes`, `lastHour`, `lastDay`, `lastWeek`, `fourWeeks`, `allTime`, `olderThan30Days`), matching Chrome's Clear Browsing Data dialog:

**Swift**

```swift
profile.clearBrowsingData([.history, .siteData, .cache], period: .lastDay) { result in
    // On success, the value is the bitmask of any kinds Chromium could not clear (empty if all succeeded).
}
```

**Rust**

```rust
profile.clear_browsing_data(
    wren::BrowsingData::HISTORY | wren::BrowsingData::SITE_DATA | wren::BrowsingData::CACHE,
    wren::TimePeriod::LastDay,
    |_result| {},
);
```

## Password manager and autofill

You can toggle Chrome's built-in password manager and address/payment autofill per Profile (for example, if your app bundles or recommends a third-party password manager):

- **Password manager:** Read `profile.passwordManagerState()` and toggle with `profile.setPasswordManager(_:)`.
- **Autofill (addresses and cards):** Read `profile.autofillState()` (enables `.autofill` notifications) and toggle with `profile.setAutofill(_:)`.

Both affect the Profile and its off-the-record Profile across future launches, and return `.notAllowed` when locked by enterprise policy.

## Importing data from another browser

Wren Runtime does not read other browsers' files on disk for you; your app reads the source data (with user consent) and hands it to Chromium's stores:

- **History:** Call `profile.addHistory(entries) { result in ... }` with `HistoryEntry` values (`url`, `title`, `lastVisitMs`, `visitCount`, `typedCount`). Entries older than 90 days or non-history URLs are skipped, and completion returns the count added.
- **Cookies:** Call `profile.setCookies(cookies)` as shown above.
- **Bookmarks:** Add folders and bookmarks with `profile.addBookmark(...)` (see [Bookmarks and downloads](bookmarks-and-downloads.md)).
- **Chrome Web Store extensions:** After asking the user, call `profile.installFromWebStore(extensionIDs) { result in ... }` to install a list of Chrome Web Store extension IDs silently without individual install dialogs. Completion receives a `WebStoreInstallResult` for each ID.

## Header reference

- [`WrenProfile.h`](../include/WrenProfile.h)
- [`WrenCookies.h`](../include/WrenCookies.h)
- [`WrenHistory.h`](../include/WrenHistory.h)
- [`WrenExtensions.h`](../include/WrenExtensions.h) (`Wren_InstallFromWebStore`)
