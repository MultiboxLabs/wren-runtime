# Navigation and sessions

Wren Runtime gives you direct control over tab navigation, lets you intercept navigations and route new tabs before Chromium creates a window, and puts session restore and recently closed tabs under your app's control.

## Basic tab navigation

| Action | Swift | Rust |
| --- | --- | --- |
| Navigate to URL | `tab.navigate(to: url)` | `tab.navigate(url)` |
| Navigate in place of the current page | `tab.replacePage(with: url)` | `tab.replace_page(url)` |
| Back / Forward | `tab.goBack()`, `tab.goForward()` | `tab.go_back()`, `tab.go_forward()` |
| Reload | `tab.reload()` | `tab.reload()` |
| Reload bypassing cache | `browser.runChromiumCommand(.forceReload)` | `browser.run_chromium_command(ChromiumCommand::ForceReload)` |
| Stop loading | `tab.stop()` | `tab.stop()` |

- `replacePage` behaves like `location.replace` in JavaScript: the new URL replaces the current entry in the tab's history, so clicking Back skips the previous page. If the target URL starts a download instead of loading a page, the tab stays unchanged.
- Read `TabState.canGoBack`, `canGoForward`, `loading`, `showsLoading`, `loadProgress` (0 to 100), and `crash` (`none`, `crashed`, `killed`, `outOfMemory`).
- Use `showsLoading` rather than `loading` to decide whether to show a spinner; like Chrome, it hides brief loading flashes on instant navigations and internal pages.

## A tab's navigation history

Call `tab.navigationHistory()` / `tab.navigation_history()` to read the tab's back/forward stack (oldest entry first) along with the index of the current page. This is the per-tab history Chrome displays when you press and hold the Back or Forward button, not the Profile's browsing history. Refresh it whenever a `.tab` change includes `TabFields.navigationHistory` or `.title`.

**Swift**

```swift
let history = try tab.navigationHistory()
let current = history.current ?? 0
for entry in history.entries.prefix(current).reversed() {
    print(entry.title, entry.url)
}
if let previous = history.entries.prefix(current).last {
    try tab.goToNavigationEntry(previous.id)
}
```

**Rust**

```rust
let history = tab.navigation_history()?;
let current = history.current.unwrap_or(0);
for entry in history.entries[..current].iter().rev() {
    println!("{} {}", entry.title, entry.url);
}
if let Some(previous) = history.entries[..current].last() {
    tab.go_to_navigation_entry(previous.id)?;
}
```

- `openNavigationEntry(id, at:activate:)` duplicates the tab's full navigation stack into a new tab navigated to that entry, matching a Command-click in Chrome's Back/Forward menu (normal Browsers only).
- `readNavigationEntryFavicon(id) { result in ... }` fetches an entry's favicon as PNG bytes (draw it at 16 points).
- Entry IDs stay valid until the tab is discarded, restored, or evicts that entry; calling a stale ID returns `.navigationUnavailable`, so re-read `navigationHistory()` each time you open a Back/Forward menu.
- Back and Forward skip entries added by scripts without a user gesture, matching Chrome. Those entries still appear in `navigationHistory()`, so `canGoBack` can be `false` even when earlier entries exist.

## Intercepting navigations (`on_navigation`)

For tabs that need custom link routing (such as pinned app tabs where external links should open in a new tab instead of navigating away), enable navigation watching per tab:

**Swift**

```swift
try tab.setWatchesNavigations(true)

delegate.navigation = { request in
    // Keep same-origin navigations inside this pinned tab; open external clicks in a new tab.
    if request.userGesture,
       let targetHost = URL(string: request.url)?.host,
       targetHost != "mail.example.com" {
        return .openInNewTab
    }
    return .allow
}
```

**Rust**

```rust
tab.set_watches_navigations(true)?;

// Inside `impl wren::App`:
fn navigation(&self, _mt: wren::MainThread, request: &wren::NavigationRequest) -> wren::NavigationAnswer {
    if request.user_gesture && !request.url.starts_with("https://mail.example.com") {
        return wren::NavigationAnswer::OpenInNewTab;
    }
    wren::NavigationAnswer::Allow
}
```

What `NavigationRequest` gives you:

- `id` (`NavigationID`): Unique ID for the request. If you return `.openInNewTab`, the newly created tab reports this ID in `TabState.openedForRequest`.
- `tab`, `url`, `initiatorOrigin`, `redirect`, `userGesture`, `byPage`, and `post`.

Possible answers:

- `.allow`: Let the navigation proceed in `request.tab`.
- `.cancel`: Stop the navigation cleanly.
- `.openInNewTab`: Cancel in `request.tab` and open the URL (including POST data once) in a new tab.

Because `navigation` runs synchronously inside Chromium's call, decide and return immediately without mutating Browsers or tabs.

## Routing new tabs and popups (`on_open_tab`)

Whenever a page in any tab tries to open a new tab or window (such as `target="_blank"`, `window.open`, Cmd-click, Shift-click, or "Open Link in New Tab"), Chromium asks `openTab` **before** creating a Browser or tab:

**Swift**

```swift
delegate.openTab = { request in
    // Open Shift-clicked links as a foreground tab in the current Browser instead of a new window.
    if request.openedAs == .window, !request.fromContextMenu, let browser = request.tab.browser {
        return .inBrowser(browser, index: nil, active: true)
    }
    return .asChromium
}
```

**Rust**

```rust
// Inside `impl wren::App`:
fn open_tab(&self, _mt: wren::MainThread, request: &wren::OpenTabRequest) -> wren::OpenTabAnswer {
    if request.opened_as == wren::TabOpenedAs::Window && !request.from_context_menu {
        if let Some(browser) = request.tab.browser() {
            return wren::OpenTabAnswer::InBrowser {
                browser,
                index: None,
                active: true,
            };
        }
    }
    wren::OpenTabAnswer::AsChromium
}
```

Possible answers:

- `.asChromium`: Open normally as `request.openedAs` (`foregroundTab`, `backgroundTab`, `window`, or `popup`).
- `.inBrowser(browser, index:active:)`: Open as a tab inside an existing normal Browser of the same Profile (never brings its window forward; do that on the next event-loop turn if desired).
- `.inNewBrowser(active:)` / `.inNewPopup(active:)`: Open a new normal or popup Browser (delivered to `browserOpened`).
- `.nowhere`: Block the open completely.

Just like `navigation`, the opened tab carries `request.id` in `TabState.openedForRequest`, and `openTab` runs synchronously so follow-up window activation should be posted to the next turn of the event loop.

## Session restore

Chromium automatically records open Browsers, tabs, groups, splits, and navigation history for persistent Profiles, but Wren Runtime never restores a session on its own at launch. You control when and whether to restore:

### Inspecting and restoring the last session

**Swift**

```swift
profile.lastSession { result in
    guard case .success(let session) = result, session.tabCount > 0 else {
        // Nothing to restore; create a fresh Browser instead.
        profile.createBrowser(url: nil) { _ in }
        return
    }
    profile.restoreLastSession { restoreResult in
        // Restored Browsers arrive in AppDelegate.browserOpened before this completion runs.
    }
}
```

**Rust**

```rust
let p = profile.clone();
profile.last_session(move |result| {
    let has_tabs = matches!(result, Ok(state) if state.tab_count > 0);
    if !has_tabs {
        p.create_browser("", |_| {});
        return;
    }
    p.restore_last_session(|_restored| {
        // Restored Browsers arrive in App::browser_opened before this completion runs.
    });
});
```

- A Profile's last session can be restored at most once per launch; calling `restoreLastSession` a second time fails with `.notAllowed`.
- **Keep session cookies and storage on relaunch:** Toggle `profile.setKeepsSessionData(true)` (equivalent to Chrome's "Continue where you left off" startup setting) if your app restores sessions and wants session-only cookies to survive relaunch.

### Tagging Browsers and identifying tabs across launches

If your app attaches its own metadata to windows or tabs (for example workspace IDs, pinned sidebar folders, or custom colors):

- **Browser session tags:** Call `try browser.setSessionTag("workspace-work")` (up to 128 bytes of UTF-8). Chromium persists the tag with the Browser across session restore and Reopen Closed Tab; read it back via `browser.sessionTag` when the restored Browser arrives in `browserOpened`.
- **Persistent tab IDs:** Read `tab.persistentID` (a stable string assigned by Chromium). It stays the same across session restore, Reopen Closed Tab, and `movePopupTab`, letting you match restored tabs back to your app's own metadata.

### Keeping app-managed tabs out of the session

If your app recreates certain tabs from its own database on every launch (such as pinned sidebar apps), call `try tab.setSessionExcluded(true)` right after `addTab` so Chromium omits them from session restore and does not duplicate them on the next launch. Note: keep session-excluded tabs out of tab groups, because Chrome's saved tab groups restore their member tabs separately.

## Recently closed tabs and windows

- Check `browser.canReopenClosedTab` (enables `.closedTabs` notifications after the first read).
- Reopen the most recently closed tab, group, or window with `try browser.reopenClosedTab()`. Reopened windows arrive in `browserOpened`. Do not call `reopenClosedTab()` again from inside `browserOpened`; schedule any repeat call on the next turn of the event loop.

## Header reference

- [`WrenNavigation.h`](../include/WrenNavigation.h)
- [`WrenSession.h`](../include/WrenSession.h)
