// Copyright 2026 Wren Authors
// Use of this source code requires permission from Multibox Labs; see the
// LICENSE file.

// Wren: split tabs (C API). Wren.h includes this header. Wren.h also
// explains threads, handles and strings.
//
// A split shows two tabs of one Browser side by side, as one. It is Chromium's
// split view.
//
// - Each side is an ordinary tab, with its own ID, page, history and
//   DevTools. One of the two is the active tab.
// - While either side is active, show both tabs' views, divided by the
//   ratio. The app draws its own divider, and calls Wren_SetSplitRatio as the
//   user drags it.
// - Focusing a side's page makes that side the active tab.
// - Chromium keeps a split's tabs together. Closing one side ends the split.
//   So does moving, grouping or pinning one side alone. Wren_AddTabsToGroup
//   and Wren_UngroupTabs given both sides keep the split, with its ID, layout
//   and ratio.

#ifndef WREN_PUBLIC_WREN_SPLIT_TABS_H_
#define WREN_PUBLIC_WREN_SPLIT_TABS_H_

#include "Wren.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum WrenSplitLayout {
  // The first tab on the left, the second on the right.
  WREN_SPLIT_SIDE_BY_SIDE = 0,
  // The first tab above the second.
  WREN_SPLIT_STACKED = 1,
} WrenSplitLayout;

typedef struct WrenSplitState {
  // The first tab, on the left or at the top, then the second.
  WrenTabID tabs[2];

  WrenSplitLayout layout;
  // The first tab's share of the width, or of the height, between 0 and 1.
  double ratio;
} WrenSplitState;

// Puts two tabs of one Browser in a new split, `first` first, and moves them
// next to each other. `first`'s group and pinning then apply to both. If
// `split` is not NULL, it receives the split's ID.
//
// Returns WREN_ERROR_NOT_ALLOWED if the Browser is not a normal one, or if
// either tab is already in a split.
WREN_API WrenResult Wren_SplitTabs(WrenTabID first,
                                   WrenTabID second,
                                   WrenSplitLayout layout,
                                   WrenSplitID* split);
// Runs Chromium's New Split Tab command. It adds a new tab next to the active
// one, in a split with it, and shows Chromium's tab picker on the new side.
//
// Returns WREN_ERROR_NOT_ALLOWED if the Browser is not a normal one, or if the
// active tab is already in a split.
WREN_API WrenResult Wren_NewSplitTab(WrenBrowser* browser);
// Ends the split. Both tabs stay open, where they are.
WREN_API WrenResult Wren_Unsplit(WrenSplitID split);
WREN_API WrenResult Wren_GetSplitState(WrenSplitID split,
                                       WrenSplitState* state);
// Sets the first tab's share. `ratio` must be strictly between 0 and 1. Pass
// `dragging` as true while the user is still dragging the divider. Chromium
// saves the ratio once a call passes false.
WREN_API WrenResult Wren_SetSplitRatio(WrenSplitID split,
                                       double ratio,
                                       bool dragging);
WREN_API WrenResult Wren_SetSplitLayout(WrenSplitID split,
                                        WrenSplitLayout layout);
// Swaps the two tabs' places.
WREN_API WrenResult Wren_SwapSplitTabs(WrenSplitID split);

// Moves both tabs of the split together within its Browser, as dragging a
// split in Chrome's tab strip does. The split keeps its ID, layout, ratio and
// pinning.
//
// `index` is where the split's first tab goes, counted among the tabs that do
// not move. Wren makes it valid: among the pinned tabs for a pinned split and
// after them for another, and never between another split's two tabs but at
// its nearer end. The split's group follows Chromium's rule for a tab: it
// joins a group it lands inside, keeps its own while a tab beside it is in
// that group, and otherwise leaves it. A split that is its group's only tabs
// keeps the group and moves it. Wren_GetTabIndex gives where its tabs end up.
//
// To choose the split's group at a group's edge, follow the move with
// Wren_AddTabsToGroup or Wren_UngroupTabs, given both of its tabs. A split
// just outside a group stays where it is when it joins that group, and a split
// at either end of its group stays where it is when it leaves.
WREN_API WrenResult Wren_MoveTabSplit(WrenSplitID split, int index);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // WREN_PUBLIC_WREN_SPLIT_TABS_H_
