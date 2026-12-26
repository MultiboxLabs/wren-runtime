# Omnibox and autocomplete

Wren Runtime exposes Chrome's address bar and autocomplete engine as structured data: formatted URLs, suggestions from search engines, history, bookmarks, and open tabs, keyword search, pedals, and suggestion icons. You draw the text field and dropdown list however you like. Suggestions that rely on Chrome-only UI (such as Google Lens and AI Mode) are omitted.

## Reading the location bar state

Call `try browser.location()` / `browser.location()?` to read the active tab's address bar state in one snapshot. After your first call for a Browser, Wren Runtime emits `.location` changes whenever the active tab's address, the active tab, or the default search engine changes.

What `Location` contains:

- `url`: The full URL of the active page.
- `display`: The formatted address shown when the field is not focused (with `https://` and `www.` stripped, matching Chrome).
- `edit`: The full address to populate when the user begins editing.
- `showURL`: Whether to show the address (`false` on the New Tab page, where the field stays empty and displays `placeholder`).
- `placeholder`: Placeholder text naming the default search engine, such as `"Search Google or type a URL"`.
- `searchKeyword` and `searchKeywordName`: The default search engine's keyword and display name for a search chip.

Connection security state (secure, not secure, dangerous) lives in page info rather than `Location`: call `browser.site()` and watch `.site` changes.

### Focusing the address bar

When Chromium wants the address bar focused (for example when opening a New Tab or running the Focus Location Bar command), it calls `focusLocationBar(browser)`. Read `browser.locationFocus` inside that callback to see why:

- `.address`: Focus the field and select its text.
- `.search`: Focus the field and start a search query (Chrome's "Search the Web" / ⌥⌘F behavior).

## Querying autocomplete suggestions

Whenever the user focuses the address bar or edits its text, call `browser.queryOmnibox(...)`. Chromium returns synchronous local matches (history, bookmarks, open tabs) immediately and streams asynchronous matches (default search engine suggestions, favicons) as `.omnibox` changes arrive.

**Swift**

```swift
// Start or update a query as the user types.
try browser.queryOmnibox(text, cursor: cursorUTF16Offset)

// When ChangeKind.omnibox arrives, read the full snapshot.
let omnibox = try browser.omnibox()
for (index, suggestion) in omnibox.suggestions.enumerated() {
    let icon = browser.suggestionIconPNG(at: index)
    // Render suggestion.contents, suggestion.description, suggestion.kind,
    // suggestion.hasTab (Switch to Tab), and suggestion.deletable.
}
```

**Rust**

```rust
// Start or update a query as the user types.
browser.query_omnibox(text, cursor_utf16_offset, None, wren::OmniboxFlags::empty())?;

// When ChangeKind::Omnibox arrives, read the full snapshot.
let omnibox = browser.omnibox()?;
for (index, suggestion) in omnibox.suggestions.iter().enumerate() {
    let _icon = browser.suggestion_icon_png(index);
    // Render suggestion.contents, suggestion.description, suggestion.kind,
    // suggestion.has_tab, and suggestion.deletable.
}
```

### Query flags and keyword search

- `cursor`: Cursor position in UTF-16 code units into `text` (pass `Int.max` / `usize::MAX` for the end).
- `keyword`: Optional site-search or extension keyword (from a suggestion's `keyword` field after the user presses Tab to enter keyword mode).
- `flags` (`OmniboxFlags`):
  - `.noInline`: Disable inline autocomplete (pass this after a deletion or paste so inline autocomplete does not immediately re-fill what the user deleted).
  - `.addCom`: Control-Enter behavior (`example` becomes `www.example.com`).
  - `.onFocus`: Pass this when the user first focuses the field before typing to fetch zero-prefix suggestions (recent or most-visited pages).

## Rendering suggestions and match highlights

Each `Suggestion` in `omnibox.suggestions` provides:

- `kind` (`SuggestionKind`): Suggestion category (search, search history, URL, history, bookmark, open tab, calculator, clipboard, one of Chromium's pedals, one of your own, or other).
- `contents` and `description`: Primary and secondary display text, with `contentsStyles` and `descriptionStyles` arrays of `TextStyle` (`start` in UTF-16 code units, and `styles` bitmask: `url`, `match`, `dim`) so you can bold matched substrings and tint URLs just like Chrome.
- `isDefault` and `inlineCompletion`: `isDefault` marks the suggestion Return opens; `inlineCompletion` holds the suffix text to show selected after the caret.
- `fill`: Text to place in the input field as the user arrows through suggestions with Up/Down.
- `url`: Destination URL (empty for a pedal).
- `pedal`: A pedal's name (see [Pedals](#pedals)).
- `keyword` and `keywordName`: Present when pressing Tab enters keyword search mode (for example `"youtube.com"` and `"YouTube"`).
- `group`: Optional section heading such as `"Recent searches"`.
- `bookmarked`, `hasTab`, `deletable`, `swapContentsAndDescription`: Flags for showing a bookmark star, a "Switch to this tab" action, a delete button, or swapped primary/secondary lines.
- Icons: Call `browser.suggestionIconPNG(at: index)` to get a page favicon or an entity image returned by a search engine (such as a photo of a person or place). If Chromium is still fetching the image, this returns `nil`/`None` and emits another `.omnibox` change with the same `omnibox.result` token once ready. Search-engine entity images may be larger than standard favicons.

## Opening, deleting, and stopping

Every `Omnibox` snapshot carries a `result` token (`OmniboxResult`). Pass that token back when acting on a suggestion so a stale click never opens the wrong item:

**Swift**

```swift
// Open the selected suggestion (e.g. on Return or click).
try browser.openSuggestion(result: omnibox.result, at: selectedIndex, .currentTab)
try browser.stopOmnibox()

// Or switch to an existing open tab when suggestion.hasTab is true:
try browser.openSuggestion(result: omnibox.result, at: selectedIndex, .switchToTab)

// Or remove a deletable suggestion (e.g. Shift+Delete or clicking X):
try browser.deleteSuggestion(result: omnibox.result, at: selectedIndex)
```

**Rust**

```rust
// Open the selected suggestion (e.g. on Return or click).
browser.open_suggestion(omnibox.result, selected_index, wren::OpenDisposition::CurrentTab, None)?;
browser.stop_omnibox()?;

// Or switch to an existing open tab when suggestion.has_tab is true:
browser.open_suggestion(omnibox.result, selected_index, wren::OpenDisposition::SwitchToTab, None)?;

// Or remove a deletable suggestion:
browser.delete_suggestion(omnibox.result, selected_index)?;
```

- By default, a new tab opens at Chrome's standard insertion position. To place a `.newTab` or `.backgroundTab` at a specific position instead, pass `tabIndex:` (Swift) or the `tab_index` argument (Rust). Both `openSuggestion` and `openText` return the newly opened `BrowserTab`, or `nil`/`None` if no new tab was created.
- Matching Chrome, Chromium automatically prefetches high-confidence search suggestions in the background so opening them feels instant. No extra API call is needed.
- Supported `OpenDisposition` values: `.currentTab`, `.newTab`, `.backgroundTab`, `.newWindow`, `.switchToTab`, `.replacePage`.
- `.replacePage` loads the destination in the current tab while replacing its current history entry, so Back does not return to the previous page (useful when navigating away from a custom New Tab page). `openText` and `openBookmark` accept `.replacePage` as well.
- Call `stopOmnibox()` when the address bar loses focus, the user presses Escape, or after opening a suggestion.
- If `openSuggestion` or `deleteSuggestion` returns `.staleResult`, newer suggestions arrived in the meantime; re-read `browser.omnibox()`.

## Pedals

A pedal is an actionable omnibox suggestion that triggers a browser action instead of opening a URL (such as "Clear browsing data"). Pedals are disabled by default because many of Chromium's built-in pedals navigate to `chrome://` pages. Opt into the Chromium pedals you want by name, and register your own app pedals with the trigger phrases that should match them (in the user's language):

**Swift**

```swift
try WrenApp.setPedals(
    chromium: [PedalName.clearBrowsingData, PedalName.viewHistory],
    app: [Pedal(id: "new-space", label: "New Space", phrases: ["new space", "create a space"])])
```

**Rust**

```rust
main_thread.set_pedals(
    &[wren::pedal_name::CLEAR_BROWSING_DATA, wren::pedal_name::VIEW_HISTORY],
    &[wren::Pedal {
        id: "new-space".into(),
        label: "New Space".into(),
        phrases: vec!["new space".into(), "create a space".into()],
    }],
)?;
```

When the user activates a pedal suggestion, branch on `suggestion.kind`:

- `pedal`: A Chromium pedal. Pass it to `openSuggestion` to let Chromium run its built-in action, or handle `suggestion.pedal` in your own UI and call `stopOmnibox()`.
- `appPedal`: One of your own pedals. Handle `suggestion.pedal` yourself and call `stopOmnibox()` (passing an `appPedal` to `openSuggestion` returns `.notAllowed`).

Matching Chrome, a pedal replaces the last suggestion in the list. If two pedals match the same input text, which one appears is unspecified.

## Paste and go

Use `openText` to navigate to pasted or dropped text as either a URL or a search query (matching Chrome's Paste and Go), without disturbing an active omnibox query. Call `textDestination` first if you need to label a menu item:

**Swift**

```swift
let destination = try browser.textDestination(text)
let label = destination.isSearch ? "Paste and Search" : "Paste and Go"
try browser.openText(text, .newTab)
```

**Rust**

```rust
let destination = browser.text_destination(text)?;
let label = if destination.is_search { "Paste and Search" } else { "Paste and Go" };
browser.open_text(text, wren::OpenDisposition::NewTab, None)?;
```

Both methods fail with `.invalidArgument` if the text cannot be navigated to (for example, an empty or whitespace-only string).

## Search engines

Read and edit a Profile's search engines using the same rules as `chrome://settings/searchEngines`. Each engine reports which operations are allowed (`canMakeDefault`, `canEdit`, `canRemove`, `canSetActive`). Your first call to `profile.searchEngines()` enables `.searchEngines` change notifications. An off-the-record Profile shares its original Profile's search engines.

**Swift**

```swift
let state = try profile.searchEngines()
let choices = state.engines.filter { $0.isDefault || $0.canMakeDefault }

let engine = try profile.addSearchEngine(
    name: "Wikipedia", keyword: "wiki",
    url: "https://en.wikipedia.org/w/index.php?search=%s",
    suggestionsURL: "https://en.wikipedia.org/w/api.php?action=opensearch&search=%s")
try profile.setDefaultSearchEngine(engine)
try profile.setSearchSuggestionsEnabled(false)
```

**Rust**

```rust
let state = profile.search_engines()?;
let choices = state.engines.iter().filter(|engine| engine.is_default || engine.can_make_default);

let engine = profile.add_search_engine(
    "Wikipedia",
    "wiki",
    "https://en.wikipedia.org/w/index.php?search=%s",
    Some("https://en.wikipedia.org/w/api.php?action=opensearch&search=%s"),
)?;
profile.set_default_search_engine(engine)?;
profile.set_search_suggestions_enabled(false)?;
```

`state.loaded` stays `false` briefly while Chromium loads search engines right after opening a Profile. Until `loaded` becomes `true`, `state.engines` is empty and mutating calls return `.notAllowed`.

## Header reference

- [`WrenSearchEngines.h`](../include/WrenSearchEngines.h)
- [`WrenOmnibox.h`](../include/WrenOmnibox.h)
