// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: downloads (C API). Wren.h includes this header. Wren.h also explains
// threads, handles and strings.
//
// Chromium downloads files as Chrome does. It saves them where its download
// settings say. When the settings say to ask, it asks with its save panel. An
// off-the-record Profile always asks. It warns about dangerous files.
//
// Chrome shows downloads from a button in its toolbar and a bubble below it.
// A Wren app reads them as state and draws them as it likes. It may also
// leave the bubble to Chromium, through WREN_POPOVER_DOWNLOADS (WrenUI.h).
//
// - A Profile's downloads are the ones Chrome's bubble lists. That is those
//   of the last 24 hours, at most 30. Downloads in progress come first, then
//   paused ones, then the rest, newest first. The whole history, as
//   chrome://downloads lists it, is below.
// - An off-the-record Profile's list also has its original Profile's
//   downloads, as Chrome's incognito windows do.
// - Each Browser has Chrome's download button: whether Chrome would show it,
//   its icon and its progress ring. Chromium decides all of these, as it does
//   for Chrome.
// - Before a Browser closes, or the app quits, with downloads in progress
//   that would be cancelled, Wren asks on_downloads_prompt (WrenAppDelegate.h).
//   A closing Browser asks only if it is the last Browser of an off-the-record
//   Profile. A normal Profile's downloads go on for as long as the app runs.

#ifndef WREN_PUBLIC_WREN_DOWNLOADS_H_
#define WREN_PUBLIC_WREN_DOWNLOADS_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

// --- Downloads --------------------------------------------------------------

typedef enum WrenDownloadStatus {
  // Downloading, or paused. WrenDownloadState.paused says which.
  WREN_DOWNLOAD_STATUS_IN_PROGRESS = 0,

  WREN_DOWNLOAD_STATUS_DONE = 1,
  WREN_DOWNLOAD_STATUS_CANCELLED = 2,
  // Stopped with an error, given by WrenDownloadState.failure. The download
  // may be resumed or retried.
  WREN_DOWNLOAD_STATUS_FAILED = 3,
} WrenDownloadStatus;

// How Chrome warns about a download, named by the colour of its warning.
typedef enum WrenDownloadWarning {
  WREN_DOWNLOAD_WARNING_NONE = 0,
  // Red. The file, the site or the content is dangerous. Chrome does not keep
  // the file unless the user chooses to, with WREN_DOWNLOAD_ACTION_KEEP.
  WREN_DOWNLOAD_WARNING_DANGEROUS = 1,
  // Grey. The file is uncommon or unverified, or came over insecure http.
  WREN_DOWNLOAD_WARNING_SUSPICIOUS = 2,
} WrenDownloadWarning;

// Why a WREN_DOWNLOAD_STATUS_FAILED download stopped.
typedef enum WrenDownloadFailure {
  WREN_DOWNLOAD_FAILURE_NONE = 0,
  // The file could not be written. The disk may be full, the folder not
  // writable, or the name too long.
  WREN_DOWNLOAD_FAILURE_FILE = 1,

  WREN_DOWNLOAD_FAILURE_NETWORK = 2,
  // The server refused the download or ended it.
  WREN_DOWNLOAD_FAILURE_SERVER = 3,
  // Something blocked it: a virus, the administrator's policy, or a failed
  // security check.
  WREN_DOWNLOAD_FAILURE_BLOCKED = 4,
  // The browser went away during the download.
  WREN_DOWNLOAD_FAILURE_CRASH = 5,
} WrenDownloadFailure;

// What the user may do to a download now, as Chrome's bubble offers it, and
// chrome://downloads's Remove. WrenDownloadState.actions holds these as bits.
// Wren_RunDownloadAction takes one.
typedef enum WrenDownloadActions {
  WREN_DOWNLOAD_ACTION_PAUSE = 1u << 0,
  WREN_DOWNLOAD_ACTION_RESUME = 1u << 1,
  WREN_DOWNLOAD_ACTION_CANCEL = 1u << 2,
  // Opens the finished file with its app.
  WREN_DOWNLOAD_ACTION_OPEN = 1u << 3,
  // Shows the file in the Finder.
  WREN_DOWNLOAD_ACTION_SHOW_IN_FINDER = 1u << 4,
  // Turns opening the file when it is done on, or off again. See
  // open_when_done.
  WREN_DOWNLOAD_ACTION_OPEN_WHEN_DONE = 1u << 5,
  // Keeps a file Chrome warns about.
  WREN_DOWNLOAD_ACTION_KEEP = 1u << 6,
  // Discards a file Chrome warns about. The file is deleted and the download
  // leaves the list.
  WREN_DOWNLOAD_ACTION_DISCARD = 1u << 7,
  // Downloads a failed file again from the start.
  WREN_DOWNLOAD_ACTION_RETRY = 1u << 8,
  // Takes the download off the Profile's lists and its history, as Remove
  // from List on chrome://downloads, with no Undo. The file stays. Offered
  // once the download is not in progress or paused, with no warning
  // unanswered, where policy allows deleting history.
  WREN_DOWNLOAD_ACTION_REMOVE = 1u << 9,
} WrenDownloadActions;

typedef struct WrenDownloadState {
  WrenDownloadStatus status;
  bool paused;
  // The bytes received so far, and the total. Each is 0 when not known.
  int64_t received_bytes;
  int64_t total_bytes;
  // Chromium's estimate of the time left, in whole seconds. -1 when it has
  // none: paused, done, not started, or of unknown size.
  int64_t seconds_left;

  WrenDownloadWarning warning;
  WrenDownloadFailure failure;
  // True if the file opens when the download is done. See
  // WREN_DOWNLOAD_ACTION_OPEN_WHEN_DONE.
  bool open_when_done;
  // True if the download is done and Chromium has found its file moved or
  // deleted. Chromium does not watch the file: it looks when the download is
  // opened or shown in the Finder, when chrome://downloads opens or closes,
  // and on Wren_CheckDownloadFiles. Once true it stays true until the app
  // quits, even if the file is put back.
  bool file_removed;
  // Bits of WrenDownloadActions.
  uint32_t actions;
  // The tab that started the download. WREN_NO_TAB if a web view's page
  // started it, if the tab has closed, or if it is from a past session.
  WrenTabID tab;
  // When the download started and, once done, when it finished, in
  // milliseconds since 1970, UTC. end_ms is 0 for a download not done: in
  // progress, cancelled or failed.
  int64_t start_ms;
  int64_t end_ms;
  // True if an off-the-record Profile made the download. Only that Profile's
  // lists have it, beside its original's downloads; chrome://downloads marks
  // it "In Incognito".
  bool off_the_record;
} WrenDownloadState;

// A download's ID, state and strings, as Wren_CopyDownload, Wren_CopyDownloads
// and Wren_CopyDownloadHistory return it.
typedef struct WrenDownloadInfo {
  WrenDownloadID id;
  WrenDownloadState state;
  // The file's name, as Chrome shows it.
  const char* file_name;
  // The file's path, where it is or where it will be once done. "" until
  // Chromium has chosen it.
  const char* path;
  // The URL the file came from, after redirects.
  const char* url;
} WrenDownloadInfo;

typedef struct WrenDownloadList {
  const WrenDownloadInfo* downloads;
  size_t download_count;
} WrenDownloadList;

// Reads the Profile's recent downloads (as Chrome's download bubble lists
// them, in order) into an owned copy, freed with Wren_Free. Once the app has
// read them, WREN_CHANGE_DOWNLOADS reports changes to the list and
// WREN_CHANGE_DOWNLOAD reports a download's progress or state.
WREN_API WrenResult Wren_CopyDownloads(WrenProfile* profile,
                                       WrenDownloadList** downloads);

// Reads one download's state and strings into an owned copy, freed with
// Wren_Free. Returns WREN_ERROR_DOWNLOAD_UNAVAILABLE for a download Chromium
// no longer has, because it was discarded or removed, or its Profile closed.
WREN_API WrenResult Wren_CopyDownload(WrenDownloadID download,
                                      WrenDownloadInfo** info);

// Does what Chrome's bubble does for `action`. Returns WREN_ERROR_NOT_ALLOWED
// when `action` is not among the download's actions, and inside on_popover.
WREN_API WrenResult Wren_RunDownloadAction(WrenDownloadID download,
                                           WrenDownloadActions action);

// Receives the download Wren_StartDownload started, once, from the event loop.
// A site that cannot be reached, or answers with an error such as a 404, gives
// a download too, which soon reads WREN_DOWNLOAD_STATUS_FAILED and says why,
// after the save panel if Chromium asks where to save.
// `download` is WREN_NO_DOWNLOAD unless `result` is WREN_OK, and
// WREN_ERROR_DOWNLOAD_UNAVAILABLE means Chromium made none.
typedef void (*WrenStartDownloadCallback)(void* context,
                                          WrenResult result,
                                          WrenDownloadID download);

// Downloads `url`, http or https, whatever its type, as chrome.downloads does
// for an extension. It is sent with the Profile's cookies, as if the user had
// typed the URL, and then goes as any other download: Chromium saves it where
// its settings say, asks first if they or an off-the-record Profile say so, and
// warns about a dangerous file.
//
// `tab` is a tab of the Profile, which WrenDownloadState.tab then names and
// whose window the save panel is over, or WREN_NO_TAB for none. The download
// does not end with the tab. A site that asks for a password gets none.
//
// `callback` may be NULL. It is not called if this fails, or once the app
// quits. As the answer to it, a download the save panel waits for has started.
//
// - WREN_ERROR_INVALID_ARGUMENT for NULL `profile`, or a URL that is not http
//   or https.
// - WREN_ERROR_TAB_UNAVAILABLE if `tab` is no open tab of this Profile.
// - WREN_ERROR_NOT_ALLOWED for a URL the administrator's policy blocks
//   (URLBlocklist), and inside on_popover.
// - WREN_ERROR_CLOSED once the Profile has closed.
WREN_API WrenResult Wren_StartDownload(WrenProfile* profile,
                                       const char* url,
                                       WrenTabID tab,
                                       WrenStartDownloadCallback callback,
                                       void* context);

// --- The whole history ------------------------------------------------------

typedef struct WrenDownloadHistoryState {
  // True once Chromium has loaded the Profile's history, and for an
  // off-the-record Profile its original's. Until then the history has what
  // Chromium has so far. WREN_CHANGE_DOWNLOADS reports the load.
  bool loaded;
  // True if the administrator's policy lets the user delete history. This is
  // Chromium's AllowDeletingBrowserHistory. When it is false, removing and
  // clearing return WREN_ERROR_NOT_ALLOWED. Read when asked; not reported.
  bool removable;
} WrenDownloadHistoryState;

// Reads the state of the Profile's download history.
WREN_API WrenResult
Wren_GetDownloadHistoryState(WrenProfile* profile,
                             WrenDownloadHistoryState* state);

// Reads the Profile's whole download history, as chrome://downloads lists it,
// newest start first, into an owned copy freed with Wren_Free. An
// off-the-record Profile's history has its original's too.
//
// Once the app has read it, WREN_CHANGE_DOWNLOADS reports each change to the
// list, and WREN_CHANGE_DOWNLOAD each download's progress or state.
WREN_API WrenResult Wren_CopyDownloadHistory(WrenProfile* profile,
                                             WrenDownloadList** downloads);

// Checks whether the files of the Profile's finished downloads are still
// there, as chrome://downloads does when it opens. An off-the-record Profile's
// check includes its original's downloads. Call it when the app shows its
// downloads, and when the user comes back to them from another app.
//
// Returns at once: the files are checked in the background, and those of a
// history still loading once it has loaded. WREN_CHANGE_DOWNLOAD reports each
// download whose file_removed becomes true. Nothing reports a check that finds
// every file in place.
//
// Returns WREN_ERROR_CLOSED once the Profile has closed.
WREN_API WrenResult Wren_CheckDownloadFiles(WrenProfile* profile);

// As Clear All on chrome://downloads, with no Undo: removes every download
// of the history but those in progress or paused. One with a warning
// unanswered is removed and its unfinished file deleted. An off-the-record
// Profile's clear removes its original's downloads too. Returns
// WREN_ERROR_NOT_ALLOWED where policy forbids deleting history, and inside
// on_popover.
//
// Wren_ClearBrowsingData's WREN_BROWSING_DATA_DOWNLOADS differs: it clears
// a time period of one Profile, downloads chrome://downloads does not list
// included.
WREN_API WrenResult Wren_ClearDownloadHistory(WrenProfile* profile);

// --- The download button ----------------------------------------------------

typedef enum WrenDownloadIcon {
  // Downloads are in progress. Chrome shows its arrow with the ring.
  WREN_DOWNLOAD_ICON_PROGRESS = 0,
  // None is in progress. Chrome shows its plain download icon.
  WREN_DOWNLOAD_ICON_DONE = 1,
  // A file is being scanned. The ring spins.
  WREN_DOWNLOAD_ICON_SCANNING = 2,
} WrenDownloadIcon;

typedef struct WrenDownloadButtonState {
  // True while Chrome would show its button. That is from the start of a
  // download until an hour after the last one ended.
  bool visible;
  // True while Chrome draws the button in the accent colour. That is while a
  // download runs unpaused, and for a minute after a download ends, unless
  // the button is clicked first.
  bool active;

  WrenDownloadIcon icon;
  // The number of downloads in progress, and their progress together, from 0
  // to 100.
  int in_progress;
  int percent;
  // True if the sizes of all of them are known. If not, the ring spins.
  bool percent_known;
} WrenDownloadButtonState;

// Reads the Browser's download button, as Chrome's toolbar would show it.
// Once the app has read it, WREN_CHANGE_DOWNLOAD_BUTTON reports each change.
WREN_API WrenResult Wren_GetDownloadButtonState(WrenBrowser* browser,
                                                WrenDownloadButtonState* state);
// Does what a click on Chrome's button does.
//
// It opens the bubble of the Browser's downloads, and WREN_POPOVER_DOWNLOADS
// asks whether the bubble is Chromium's or the app's. If Chromium's bubble is
// open, it closes it. With no downloads to list, it opens chrome://downloads
// in a tab. After the click the button is no longer active.
//
// Returns WREN_ERROR_NOT_ALLOWED inside on_popover.
WREN_API WrenResult Wren_ClickDownloadButton(WrenBrowser* browser);

// --- Closing and quitting with downloads in progress ------------------------

typedef enum WrenDownloadsPromptKind {
  // The app is quitting, through Wren_Quit, Cmd-Q or logging out.
  WREN_DOWNLOADS_PROMPT_QUIT = 0,
  // `browser` is closing, and it is the last Browser of the off-the-record
  // `profile`.
  WREN_DOWNLOADS_PROMPT_CLOSE = 1,
} WrenDownloadsPromptKind;

// What Chromium is about to ask. Valid only during on_downloads_prompt.
struct WrenDownloadsPrompt {
  WrenDownloadsPromptID prompt;
  WrenDownloadsPromptKind kind;
  // For WREN_DOWNLOADS_PROMPT_CLOSE, the Browser and its Profile. Borrowed.
  WrenBrowser* browser;
  WrenProfile* profile;
  // The number of downloads that would be cancelled.
  int count;
};

// Answers a prompt for which the app answered WREN_POPOVER_APP.
//
// With `cancel_downloads`, Chromium cancels the downloads and goes on closing
// or quitting. Without it, the downloads go on, and so does the Browser or the
// app. Keeping the downloads at a close shows chrome://downloads in the
// Browser, as Chrome does.
//
// Returns WREN_ERROR_POPOVER_CLOSED for a prompt already answered, or whose
// Browser has closed.
WREN_API WrenResult Wren_AnswerDownloadsPrompt(WrenDownloadsPromptID prompt,
                                               bool cancel_downloads);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_DOWNLOADS_H_
