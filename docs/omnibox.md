# Omnibox and autocomplete

Wren Runtime exposes Chromium's entire address bar engine as data: formatted URLs, security state, search engine suggestions, history, bookmarks, open-tab switching, keyword search, and suggestion favicons. You draw the text field and dropdown list however you want.

## Reading the location bar state

Call `try browser.location()` / `browser.location()?` to read the active tab's address bar state in one snapshot. After your first call for a Browser, Wren Runtime emits `.location` changes whenever the active tab's address, the active tab, or the default search engine changes.

What `Location` contains:

- `url`: The full URL the address is about.
- `display`: The address as Chrome shows it while the field is not being edited, without `https://` or `www.`.
- `edit`: The address to put in the field when editing starts.
- `showURL`: Whether to show the address (`false` on the New Tab page, where the field is empty and shows `placeholder`).
- `placeholder`: The empty field's text, naming the default search engine, such as "Search Google or type a URL".
- `searchKeyword` and `searchKeywordName`: The default search engine's keyword and the name for its chip.

The connection's security (secure, not secure, dangerous) is part of the page info state: read `browser.site()`, which `.site` changes report.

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

- `kind` (`SuggestionKind`): Suggestion category (search, search history, URL, history, bookmark, open tab, calculator, clipboard, or other).
- `contents` and `description`: Primary and secondary display text, with `contentsStyles` and `descriptionStyles` arrays of `TextStyle` (`start` in UTF-16 code units, and `styles` bitmask: `url`, `match`, `dim`) so you can bold matched substrings and tint URLs just like Chrome.
- `isDefault` and `inlineCompletion`: `isDefault` marks the suggestion Return opens; `inlineCompletion` holds the suffix text to show selected after the caret.
- `fill`: Text to place in the input field as the user arrows through suggestions with Up/Down.
- `url`: Destination URL (empty for non-navigating entries).
- `keyword` and `keywordName`: Present when pressing Tab enters keyword search mode (for example `"youtube.com"` and `"YouTube"`).
- `group`: Optional section heading such as `"Recent searches"`.
- `bookmarked`, `hasTab`, `deletable`, `swapContentsAndDescription`: Flags for showing a bookmark star, a "Switch to this tab" action, a delete button, or swapped primary/secondary lines.
- `favicon`: For page suggestions (`url`, `history`, `bookmark`, `openTab`), call `browser.suggestionIconPNG(at: index)`. If Chromium has not loaded the favicon yet, it returns `nil`/`None` and emits another `.omnibox` change with the same `omnibox.result` token once the icon is ready.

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
browser.open_suggestion(omnibox.result, selected_index, wren::OpenDisposition::CurrentTab)?;
browser.stop_omnibox()?;

// Or switch to an existing open tab when suggestion.has_tab is true:
browser.open_suggestion(omnibox.result, selected_index, wren::OpenDisposition::SwitchToTab)?;

// Or remove a deletable suggestion:
browser.delete_suggestion(omnibox.result, selected_index)?;
```

- Supported `OpenDisposition` values: `.currentTab`, `.newTab`, `.backgroundTab`, `.newWindow`, `.switchToTab`.
- Call `stopOmnibox()` when the address bar loses focus, the user presses Escape, or after opening a suggestion.
- If `openSuggestion` or `deleteSuggestion` returns `.staleResult`, newer suggestions arrived in the meantime; re-read `browser.omnibox()`.

## Header reference

- [`WrenOmnibox.h`](../include/WrenOmnibox.h)
