/*******************************************************************************
* djinterp [utility]                                              layout_build.h
*
* The cursor surface: a layout tree built in document order, by opening a
* construct, adding what goes in it, and closing it.
*   This is the C++ DLayoutCursor (cpp/util/document/layout/layout_build.hpp)
* in C. The cursor keeps a stack of open constructs, the root at its bottom;
* a leaf or a finished node goes into the innermost one, and closing a
* construct makes it a child of the one outside it. Building closes whatever
* is still open and gives the root.
*   A call that fails, for want of memory or for a bad argument, fails the
* cursor: it is left as it was, and every later call does nothing and fails,
* so a run of calls can be checked once, at d_layout_cursor_build.
*
* HOW TO USE
* ----------
*   Start a struct dj_layout_cursor with d_layout_cursor_init and its root's
* construct; call d_layout_cursor_open, d_layout_cursor_leaf,
* d_layout_cursor_child and d_layout_cursor_close in document order; take
* the tree with d_layout_cursor_build, and end with d_layout_cursor_free.
*
* OPTIONS
* -------
*   Each construct's parameters and each leaf's hints.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/layout/layout_build.h
* link(s):   ch-synthesis.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE CURSOR
    ----------
    1.  dj_layout_cursor
    2.  d_layout_cursor_init
    3.  d_layout_cursor_free
    4.  d_layout_cursor_open
    5.  d_layout_cursor_close
    6.  d_layout_cursor_leaf
    7.  d_layout_cursor_child
    8.  d_layout_cursor_build
    9.  d_layout_cursor_depth
    10. d_layout_cursor_failed
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_LAYOUT_BUILD_H
#define DJINTERP_C_UTIL_DOCUMENT_LAYOUT_BUILD_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../djinterp.h"       // framework root
#include "../document_attributes.h"  // dj_doc_attributes
#include "./layout.h"                // dj_layout_node
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE CURSOR
//==============================================================================

// 1.1    dj_layout_cursor
//------------------------------------------------------------------------------
// dj_layout_cursor
//   struct: the open constructs, outermost first, each a branch holding the
// children added so far; how many are open and how many there is room for;
// and whether a call has failed. A zeroed cursor holds nothing.
struct dj_layout_cursor
{
    struct dj_layout_node* frames;
    size_t                 depth;
    size_t                 capacity;
    int32_t                failed;
};

// 1.2    d_layout_cursor_init
//------------------------------------------------------------------------------
/**
 * @brief Starts a cursor with its root construct open.
 *
 * @param[out] _cursor  the cursor.
 * @param[in]  _op      the root's construct.
 * @param[in]  _bag     the root's parameters, or NULL for none.
 *
 * @return 1, or 0 when the cursor is null or memory could not be had, in
 *         which case the cursor has failed.
 */
int32_t
d_layout_cursor_init(
    struct dj_layout_cursor*        _cursor,
    int32_t                         _op,
    const struct dj_doc_attributes* _bag
);

// 1.3    d_layout_cursor_free
//------------------------------------------------------------------------------
/**
 * @brief Releases what the cursor holds, and zeroes it; it cannot fail.
 *
 * @param[in,out] _cursor  the cursor, or NULL.
 */
void
d_layout_cursor_free(
    struct dj_layout_cursor* _cursor
);

// 1.4    d_layout_cursor_open
//------------------------------------------------------------------------------
/**
 * @brief open: opens a construct inside the innermost one.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[in]     _op      the construct.
 * @param[in]     _bag     its parameters, or NULL for none.
 *
 * @return 1, or 0 when the cursor is null or has failed, or memory could
 *         not be had.
 */
int32_t
d_layout_cursor_open(
    struct dj_layout_cursor*        _cursor,
    int32_t                         _op,
    const struct dj_doc_attributes* _bag
);

// 1.5    d_layout_cursor_close
//------------------------------------------------------------------------------
/**
 * @brief close: closes the innermost construct, which becomes the last child
 *        of the one outside it; with only the root open, it does nothing.
 *
 * @param[in,out] _cursor  the cursor.
 *
 * @return 1, or 0 when the cursor is null or has failed, or memory could
 *         not be had.
 */
int32_t
d_layout_cursor_close(
    struct dj_layout_cursor* _cursor
);

// 1.6    d_layout_cursor_leaf
//------------------------------------------------------------------------------
/**
 * @brief leaf: adds a leaf to the innermost construct.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[in]     _kind    an enum dj_layout_atom_kind.
 * @param[in]     _text    the name or text, or NULL for an empty one.
 * @param[in]     _bag     its hints, or NULL for none.
 *
 * @return 1, or 0 when the cursor is null or has failed, the kind is out of
 *         range, or memory could not be had.
 */
int32_t
d_layout_cursor_leaf(
    struct dj_layout_cursor*        _cursor,
    int32_t                         _kind,
    const char*                     _text,
    const struct dj_doc_attributes* _bag
);

// 1.7    d_layout_cursor_child
//------------------------------------------------------------------------------
/**
 * @brief child: moves a node built elsewhere into the innermost construct;
 *        the node given is zeroed.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[in,out] _node    the node.
 *
 * @return 1, or 0 when a pointer is null, the cursor has failed or memory
 *         could not be had, in which case the node is as it was.
 */
int32_t
d_layout_cursor_child(
    struct dj_layout_cursor* _cursor,
    struct dj_layout_node*   _node
);

// 1.8    d_layout_cursor_build
//------------------------------------------------------------------------------
/**
 * @brief build: closes every construct still open and gives the root; the
 *        cursor then holds nothing.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[out]    _out     the tree.
 *
 * @return 1, or 0 when a pointer is null, the cursor has failed or holds
 *         nothing, or memory could not be had, in which case the tree is
 *         zeroed.
 */
int32_t
d_layout_cursor_build(
    struct dj_layout_cursor* _cursor,
    struct dj_layout_node*   _out
);

// 1.9    d_layout_cursor_depth
//------------------------------------------------------------------------------
/**
 * @brief depth: how many constructs are open, the root among them; it
 *        cannot fail.
 *
 * @param[in] _cursor  the cursor, or NULL.
 *
 * @return the count; 0 for NULL.
 */
size_t
d_layout_cursor_depth(
    const struct dj_layout_cursor* _cursor
);

// 1.10   d_layout_cursor_failed
//------------------------------------------------------------------------------
/**
 * @brief Tells whether a call on the cursor has failed; it cannot fail.
 *
 * @param[in] _cursor  the cursor, or NULL, which has.
 *
 * @return 1 or 0.
 */
int32_t
d_layout_cursor_failed(
    const struct dj_layout_cursor* _cursor
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_LAYOUT_BUILD_H
