/*******************************************************************************
* djinterp [tools]                                          win32_window_style.c
*
* The window-style example against winuser.h: every style, its second
* names and its combinations, compared with the platform's own at
* compile time. Built where the build targets Windows.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/bitwisedom/platform/win32_window_style.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.10
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stdint.h>  // uint32_t
// windows
#include <windows.h>  // winuser.h
// bitwisedom
#include "win32_window_style.h"  // the example, as bitwisedom-gen wrote it


// D_INTERNAL_SAME
//   macro: ours is theirs, compared as the 32 unsigned bits both are.
#define D_INTERNAL_SAME(_ours, _theirs)                                        \
    _Static_assert((uint32_t)(_ours) == (uint32_t)(_theirs),                   \
                   #_ours " is " #_theirs)

// every window style
D_INTERNAL_SAME(WIN_WS_OVERLAPPED, WS_OVERLAPPED);
D_INTERNAL_SAME(WIN_WS_POPUP, WS_POPUP);
D_INTERNAL_SAME(WIN_WS_CHILD, WS_CHILD);
D_INTERNAL_SAME(WIN_WS_MINIMIZE, WS_MINIMIZE);
D_INTERNAL_SAME(WIN_WS_VISIBLE, WS_VISIBLE);
D_INTERNAL_SAME(WIN_WS_DISABLED, WS_DISABLED);
D_INTERNAL_SAME(WIN_WS_CLIPSIBLINGS, WS_CLIPSIBLINGS);
D_INTERNAL_SAME(WIN_WS_CLIPCHILDREN, WS_CLIPCHILDREN);
D_INTERNAL_SAME(WIN_WS_MAXIMIZE, WS_MAXIMIZE);
D_INTERNAL_SAME(WIN_WS_BORDER, WS_BORDER);
D_INTERNAL_SAME(WIN_WS_DLGFRAME, WS_DLGFRAME);
D_INTERNAL_SAME(WIN_WS_VSCROLL, WS_VSCROLL);
D_INTERNAL_SAME(WIN_WS_HSCROLL, WS_HSCROLL);
D_INTERNAL_SAME(WIN_WS_SYSMENU, WS_SYSMENU);
D_INTERNAL_SAME(WIN_WS_THICKFRAME, WS_THICKFRAME);
D_INTERNAL_SAME(WIN_WS_GROUP, WS_GROUP);
D_INTERNAL_SAME(WIN_WS_TABSTOP, WS_TABSTOP);

// the title bar's second names
D_INTERNAL_SAME(WIN_WS_MINIMIZEBOX, WS_MINIMIZEBOX);
D_INTERNAL_SAME(WIN_WS_MAXIMIZEBOX, WS_MAXIMIZEBOX);

// the combinations, and the older names
D_INTERNAL_SAME(WIN_WS_CAPTION, WS_CAPTION);
D_INTERNAL_SAME(WIN_WS_OVERLAPPEDWINDOW, WS_OVERLAPPEDWINDOW);
D_INTERNAL_SAME(WIN_WS_POPUPWINDOW, WS_POPUPWINDOW);
D_INTERNAL_SAME(WIN_WS_TILED, WS_TILED);
D_INTERNAL_SAME(WIN_WS_ICONIC, WS_ICONIC);
D_INTERNAL_SAME(WIN_WS_SIZEBOX, WS_SIZEBOX);
D_INTERNAL_SAME(WIN_WS_TILEDWINDOW, WS_TILEDWINDOW);
D_INTERNAL_SAME(WIN_WS_CHILDWINDOW, WS_CHILDWINDOW);
