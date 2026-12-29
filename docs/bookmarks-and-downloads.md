# Bookmarks and downloads

Wren Runtime exposes Chromium's bookmark tree and download manager as read/write state so you can build your own bookmarks bar, bookmark manager, download button, download popover, and download history page, or let Chromium show its own dialogs where you prefer.

## Bookmarks

A Profile's bookmarks live under four top-level folders (an off-the-record Profile shares its original Profile's bookmarks):

| Constant (Swift / Rust) | Meaning |
| --- | --- |
| `Bookmarks.bar` / `wren::BOOKMARKS_BAR` | The bookmarks bar |
| `Bookmarks.other` / `wren::OTHER_BOOKMARKS` | Other bookmarks |
| `Bookmarks.mobile` / `wren::MOBILE_BOOKMARKS` | Mobile bookmarks (shown only when non-empty) |
| `Bookmarks.managed` / `wren::MANAGED_BOOKMARKS` | Enterprise-managed bookmarks (read-only) |

### Reading and observing bookmarks

Call `profile.bookmarksState()` first to check whether the bookmark database has finished loading (`loaded`) and whether the user is allowed to edit bookmarks (`editable`). That first read also enables `.bookmarks` change notifications whenever any bookmark is added, edited, moved, removed, or finishes loading its favicon.

**Swift**

```swift
let state = try profile.bookmarksState()
if state.loaded {
    let barItems = try profile.bookmarkChildren(of: Bookmarks.bar)
    for item in barItems {
        let icon = profile.bookmarkIconPNG(item.id)
        // Render item.title, item.url, item.folder, item.childCount, icon
    }
}
```

**Rust**

```rust
let state = profile.bookmarks_state()?;
if state.loaded {
    let bar_items = profile.bookmark_children(wren::BOOKMARKS_BAR)?;
    for item in &bar_items {
        let _icon = profile.bookmark_icon_png(item.id);
        // Render item.title, item.url, item.folder, item.child_count
    }
}
```

- **Lookups and search:** Read a single node with `profile.bookmarkItem(id)`, find exact URL matches with `profile.bookmarks(forURL: url)`, or search titles and URLs with `profile.searchBookmarks(query)`.
- **Favicons:** `profile.bookmarkIconPNG(id)` returns `nil`/`None` on the first call if the icon is not cached yet, triggers an async load, and emits `.bookmarks` once ready.

### Editing and opening bookmarks

| Action | Swift | Rust |
| --- | --- | --- |
| Add bookmark or folder (`url: nil` / `None` for folder) | `profile.addBookmark(to:at:title:url:)` | `profile.add_bookmark(folder, index, title, url)` |
| Rename | `profile.setBookmarkTitle(id, title)` | `profile.set_bookmark_title(id, title)` |
| Change URL | `profile.setBookmarkURL(id, url)` | `profile.set_bookmark_url(id, url)` |
| Move | `profile.moveBookmark(id, to: folder, at: index)` | `profile.move_bookmark(id, folder, index)` |
| Remove (recursive for folders) | `profile.removeBookmark(id)` | `profile.remove_bookmark(id)` |
| Open Chromium's Edit dialog | `browser.editBookmarkItem(id)` | `browser.edit_bookmark_item(id)` |
| Open Chromium's Add dialog | `browser.showAddBookmarkDialog(in:at:newFolder:)` | `browser.show_add_bookmark_dialog(folder, index, new_folder)` |
| Open bookmark in Browser | `browser.openBookmark(id, .currentTab)` | `browser.open_bookmark(id, OpenDisposition::CurrentTab)` |

`browser.openBookmark` records the navigation as user-chosen (matching Chrome's bookmarks bar) and accepts `.currentTab`, `.newTab`, `.backgroundTab`, `.newWindow`, or `.replacePage`.

To edit the bookmark of the active tab specifically (the star bubble), see [Toolbar, popovers, and prompts](toolbar-and-popovers.md#all-14-popover-kinds-and-their-stable-data-apis).

## Downloads

A Profile tracks both recent downloads (shown in Chrome's toolbar download bubble) and full download history (`chrome://downloads`). Off-the-record Profiles see their own downloads plus their original Profile's download history.

### Starting a download

Call `profile.startDownload(url, from: tab)` (Swift) or `profile.start_download(url, tab, callback)` (Rust) to download any `http` or `https` URL using the Profile's cookies, regardless of its MIME type:

**Swift**

```swift
let download = try await profile.startDownload("https://example.com/report.pdf", from: tab)
```

**Rust**

```rust
profile.start_download("https://example.com/report.pdf", Some(tab), |result| match result {
    Ok(download) => println!("started {download:?}"),
    Err(error) => eprintln!("{error}"),
})?;
```

Passing a tab is optional. When provided, `DownloadState.tab` references it and any Save panel attaches to its window, though closing the tab does not cancel the download. From there, Chromium handles the download normally: it saves to the configured folder (or prompts when configured to ask, and always in incognito) and runs Safe Browsing danger checks. If the server is unreachable or returns an HTTP error, Chromium still creates a `Download` whose `status` becomes `.failed`. Only pass app-controlled URLs, never untrusted URLs from web pages, since the request uses the signed-in user's cookies.

### Reading downloads and progress

Call `profile.downloads()` (recent bubble list) or `profile.downloadHistory()` (full history) to read a `[DownloadInfo]` snapshot. That first read enables:

- `.downloads` (Profile-level): items added, removed, or reordered.
- `.download` (per-download, carrying `change.download`): progress, speed, status, or warning changed. Call `download.info()` to refresh that single download.

**Swift**

```swift
let downloads = try profile.downloads()
for item in downloads {
    // item.fileName, item.path, item.url, item.state.status,
    // item.state.receivedBytes, item.state.totalBytes, item.state.warning
    if item.state.actions.contains(.pause) {
        try item.id.perform(.pause)
    }
}
```

**Rust**

```rust
let downloads = profile.downloads()?;
for item in &downloads {
    if item.state.actions.contains(wren::DownloadActions::PAUSE) {
        item.id.perform(wren::DownloadActions::PAUSE)?;
    }
}
```

Each `DownloadInfo` has the download (`id`), `fileName`, `path`, `url`, and its `state` (`DownloadState`), which includes:

- `status` (`DownloadStatus`): In progress, done, cancelled, or failed. `paused` says whether an in-progress download is paused.
- `receivedBytes` / `totalBytes`: Bytes downloaded and total size (0 when unknown). `secondsLeft` is Chromium's estimated remaining time in whole seconds, or -1 when unavailable.
- `warning` (`DownloadWarning`) and `failure` (`DownloadFailure`): Chrome's danger warning for a risky or suspicious file, and the reason a failed download stopped (full enums in `WrenDownloads.h`).
- `actions` (`DownloadActions`): Bitmask of actions currently valid for this download (such as open, show in folder, pause, resume, cancel, retry, keep, or discard). Enable UI buttons only for actions present in this bitmask before calling `download.perform(_:)`.

### Noticing moved or deleted files

`fileRemoved` in `DownloadState` says that a finished download's file is gone, but Chromium does not watch the disk, so the value can be out of date. Call `profile.checkDownloadFiles()` when you show your downloads, and again when your window regains focus with them showing, since the user may have deleted a file in the meantime.

**Swift**

```swift
try profile.checkDownloadFiles()
```

**Rust**

```rust
profile.check_download_files()?;
```

The call returns immediately and checks files in the background. Each download whose file is gone sends a `.download` change; its `fileRemoved` is then `true` and its `actions` no longer include open. If the history is still loading, the check runs once it has loaded. Chromium does not look again for a file it has found missing, so `fileRemoved` stays `true` until the app quits, even if the user puts the file back.

### Clearing history

To clear finished downloads from history (like Clear All on `chrome://downloads`), call `profile.clearDownloadHistory()`. Check `profile.downloadHistoryState()` to see whether history is loaded and whether policy allows deleting it.

### Toolbar download button

To draw a toolbar download button with progress ring and completion badge just like Chrome:

1. Read `browser.downloadButtonState()` (enables `.downloadButton` changes) for whether to show the button (`visible`), whether it looks active (`active`), how many downloads are in progress (`inProgress`), their progress (`percent`, when `percentKnown`), and its icon (`progress`, `done`, or `scanning`).
2. When the user clicks your button, call `try browser.clickDownloadButton()`. Chromium opens the download bubble (asking `on_popover` with `.downloads` first), toggles it closed if already open, or opens `chrome://downloads` if there are no recent downloads.
3. Make sure you set the `downloads` bubble anchor (see [Toolbar, popovers, and prompts](toolbar-and-popovers.md#bubble-anchors)) if you let Chromium draw the bubble.

### Prompts before cancelling active downloads

When the app quits or the last Browser of an incognito Profile closes while downloads are still in progress, Chromium asks `downloadsPrompt(prompt)` before cancelling them:

- Return `.chromium` to show Chromium's native confirmation dialog.
- Return `.app` to draw your own sheet/dialog, then call `try prompt.answer(cancelDownloads: true/false)` when the user chooses.
- Return `.none` to cancel the downloads without prompting.

`prompt` provides `kind` (`.quit` or `.close`), `browser`, `profile`, and `count` (number of in-progress downloads).

## Header reference

- [`WrenBookmarks.h`](../include/WrenBookmarks.h)
- [`WrenDownloads.h`](../include/WrenDownloads.h)
