# Page styles and scripts

Your app can inject its own CSS and JavaScript into web pages, for features such as dark mode, reader view, or user-defined site tweaks. You register a list of styles and a list of scripts on a Profile, and each entry specifies which pages it matches.

- **Styles** apply before the page's first paint, avoiding a flash of unstyled content. When you update the style list, already-open pages update immediately without reloading.
- **Scripts** run once per matching document at the lifecycle point you choose. Updating the script list takes effect on future document loads.

To run JavaScript once in an already-open tab or web view and get its return value, see [Running a script once](#running-a-script-once).

Both injected styles and injected scripts bypass a site's Content Security Policy.

## Setting styles and scripts

Each call replaces the Profile's entire list. Matching items apply in list order, and passing an empty list removes all previously registered items.

**Swift**

```swift
let pages = PageMatch(["https://*.example.com/*"], allFrames: true)
try profile.setPageStyles([
    PageStyle(pages, css: "body { background: #111 !important }", origin: .user)
])
try profile.setPageScripts([
    PageScript(
        pages,
        source: "document.documentElement.dataset.theme = 'dark'",
        runAt: .start,
        name: "dark-mode.js"
    )
])
```

**Rust**

```rust
let pages = wren::PageMatch {
    all_frames: true,
    ..wren::PageMatch::new(["https://*.example.com/*"])
};
profile.set_page_styles(&[wren::PageStyle {
    pages: pages.clone(),
    css: "body { background: #111 !important }".into(),
    origin: wren::PageStyleOrigin::User,
}])?;
profile.set_page_scripts(&[wren::PageScript {
    pages,
    source: "document.documentElement.dataset.theme = 'dark'".into(),
    run_at: wren::PageScriptTime::Start,
    world: wren::PageScriptWorld::Isolated,
    world_name: None,
    name: Some("dark-mode.js".into()),
}])?;
```

Wren Runtime does not persist these lists to disk. Register them on every launch, before opening the Profile's first Browser if restored tabs should receive them.

## Matching pages

Each `PageMatch` uses Chrome match patterns (such as `https://*.example.com/*`). A document matches when its URL matches at least one pattern in `matches` and none in `excludes`.

- `<all_urls>` and `*://` patterns match `http` and `https` pages, excluding the Chrome Web Store.
- Other schemes must be matched explicitly: `chrome://settings/*`, `file:///*`, extension pages (`chrome-extension://<id>/*`), the Chrome Web Store (`https://chromewebstore.google.com/*`), or custom app schemes such as `app://ui/*`.
- Subframes are skipped unless `allFrames` (`all_frames`) is `true`, in which case each frame is matched against its own URL.
- Incognito (off-the-record) pages are skipped unless `offTheRecord` (`off_the_record`) is `true`. You cannot call `setPageStyles` or `setPageScripts` directly on an off-the-record Profile; it inherits its original Profile's lists.
- Matching runs against the URL the document loaded from. Single-page apps that change their URL with `history.pushState` keep whatever styles and scripts matched on load.

Tabs and popups automatically use their Profile's lists. A `WebView` uses them only if created with `pageScripts: true` (`page_scripts: true`). Chromium error pages and `view-source:` pages never receive injected styles or scripts.

## Style cascade origin

`PageStyle.origin` controls how your CSS ranks against the page's own stylesheets:

- **Author origin (`.author` / `PageStyleOrigin::Author`):** Treated as an author stylesheet placed before the page's own stylesheets, so the page's rules win ties of equal specificity.
- **User origin (`.user` / `PageStyleOrigin::User`):** Treated as a user stylesheet. Declarations with `!important` override everything on the page, while declarations without `!important` lose to the page's rules. For user themes or custom CSS, `.user` with `!important` is usually what users expect.

Note that `@import` rules inside injected CSS are ignored.

## Script timing and execution worlds

Choose when a script runs with `runAt` (`run_at`):

| Value | When the script runs |
| --- | --- |
| `.start` / `Start` | Before any of the page's own scripts, when only the `<html>` element exists |
| `.end` / `End` | Immediately after the HTML document is parsed (images and subframes may still be loading) |
| `.idle` / `Idle` | After the page finishes loading, or 200 ms after parsing finishes if that comes first |

Choose which JavaScript environment a script runs in with `world`:

- **Isolated world (`.isolated` / `Isolated`, default):** Shares the page's DOM, but has its own separate JavaScript globals so neither your scripts nor the page's scripts can interfere with each other. All isolated scripts share one default world unless you set `worldName` (`world_name`) to separate groups (for example, keeping your app's built-in features separate from user scripts). A Profile's script list can use up to 16 distinct worlds, including the default world.
- **Page world (`.page` / `Page`):** Runs directly alongside the page's own scripts, sharing the same `window` globals. Your script can inspect or modify page globals, and page scripts can see or alter what your script defines.

Injected scripts execute as classic scripts, not ES modules. Set `name` (such as `"dark-mode.js"`) so stack traces and DevTools identify the script cleanly.

## Running a script once

Call `runScript` (`run_script`) on a `BrowserTab` or `WebView` to execute JavaScript immediately in the top frame and receive its result, without registering a match list:

**Swift**

```swift
let title = try await tab.runScript("document.title") // JSON: "\"Example\""
if let title {
    print(title)
}
try await tab.runScript("document.querySelector('video')?.play()", userGesture: true)
```

**Rust**

```rust
tab.run_script("document.title", &wren::ScriptOptions::default(), |result| match result {
    Ok(Some(json)) => println!("{json}"),
    Ok(None) => println!("undefined"),
    Err(error) => eprintln!("script failed: {error}"),
})?;

let mut gesture = wren::ScriptOptions::default();
gesture.user_gesture = true;
tab.run_script("document.querySelector('video')?.play()", &gesture, |result| {
    if let Err(error) = result {
        eprintln!("play failed: {error}");
    }
})?;
```

What to expect:

- **Return value:** Returns the value of the last evaluated statement serialized as JSON, or `nil`/`None` if it evaluates to `undefined`. If the script returns a `Promise`, Wren Runtime waits for it to settle and returns the resolved value. DOM elements serialize to `"{}"`, so return specific strings, numbers, or plain objects instead.
- **Using `await`:** `runScript` executes a classic script, so wrap `await` inside an async IIFE: `(async () => { ... })()`.
- **Errors:** Syntax errors, thrown exceptions, rejected promises, and non-JSON-serializable values (such as functions or circular objects) report a `ScriptError` containing the message and 1-based line number when known. If the page is unloaded, crashes, or navigates away before the script finishes, the call fails with `.pageUnavailable` (`ScriptError::Failed(Error::PageUnavailable)`).
- **World:** Defaults to the default isolated world. Pass a `worldName` (`world_name`) to share globals with page scripts registered under that same world name, or pass `.page` (`PageScriptWorld::Page`) to run in the page's world.
- **User gesture:** Browsers block actions like playing unmuted audio, opening popups, or entering fullscreen unless triggered by a user gesture. Passing `userGesture: true` (`user_gesture: true`) grants transient user activation to the script. Because the page's own scripts also inherit that activation for a few seconds, set it only in direct response to a real user action in your app (such as clicking a toolbar button).

`runScript` runs in the top frame immediately, even while the page is still loading. It works on any `WebView`, whether or not `pageScripts` was enabled when creating the web view.

## Security and limitations

- **Full page access:** An injected script can read and modify anything on the page and send authenticated requests using the user's cookies for that site. In the page world of a `chrome://` page, it also inherits that page's privileged browser bindings.
- **Content Security Policy limits:** Although the page's CSP does not block your CSS or scripts from being injected, it still applies to external images or fonts loaded by your CSS and to dynamic code (such as `eval()`) executed by a script running in the page world.
- **No direct messaging to native code:** Injected page scripts cannot call your app directly. Pull results from your app with `runScript`. The `wren.invoke` bridge is available only on your app's trusted web-view origins ([Page and app messaging](page-messaging.md)).

## Header reference

- [`WrenPageScripts.h`](../include/WrenPageScripts.h)
