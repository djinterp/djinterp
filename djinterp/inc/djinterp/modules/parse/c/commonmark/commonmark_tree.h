/*******************************************************************************
* djinterp [parse.commonmark]                                  commonmark_tree.h
*
* A CommonMark document as a tree, built from the reader's events and from
* nothing else.
*   EVENTS IN, NODES OUT. Each ENTER opens a node under the one open, each
* EXIT closes it, and each LEAF is a node with no children; the tree is a
* consumer of commonmark.h's events, and holds what they hold: each node's
* kind, flags, level, marker, first number, text, info and span. Its suite
* checks that the tree, walked, gives the events back.
*   STORAGE. Nodes in one array, by index, each with its parent, its first
* and last child and the next sibling; texts copied into one arena, each with
* a NUL after it. Caller storage is never grown; the heap form's grows as the
* document is read. A tree whose storage fills reports it, as the reader's
* storage diagnostic, and fails.
*
* HOW TO USE
* ----------
*   Ready a tree (d_parse_commonmark_tree_init or _init_heap), then read a
* reader into it (d_parse_commonmark_tree_read), or add each event as it comes
* (d_parse_commonmark_tree_add). Walk it from d_parse_commonmark_tree_root
* with d_parse_commonmark_tree_node; release the reader and the tree when
* done, in either order.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_COMMONMARK_HEAP compiles the heap form, whose first sizes are
* D_PARSE_COMMONMARK_TREE_DEFAULT_NODES and _TEXT.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/commonmark/commonmark_tree.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  D_PARSE_COMMONMARK_NO_NODE
    2.  Tree flags
2.  TYPES
    -----
    1.  dj_parse_commonmark_tree_node
    2.  dj_parse_commonmark_tree
3.  OPERATIONS
    ----------
    1.  Lifetime
    2.  Building
    3.  Walking
*/

#ifndef DJINTERP_C_PARSE_COMMONMARK_TREE_H
#define DJINTERP_C_PARSE_COMMONMARK_TREE_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../c/djinterp.h"    // framework root
#include "../../config/c/cfg_parse.h"  // D_INTERNAL_PARSE_COMMONMARK_HEAP
#include "./commonmark.h"              // the reader and its events
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint16_t,
                                                      // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    D_PARSE_COMMONMARK_NO_NODE
//------------------------------------------------------------------------------
// D_PARSE_COMMONMARK_NO_NODE
//   constant: the index of no node: a root's parent, a last sibling's next.
#define D_PARSE_COMMONMARK_NO_NODE    0xFFFFFFFFu

// 1.2    Tree flags
//------------------------------------------------------------------------------
// D_PARSE_COMMONMARK_TREE_OWNED
//   constant: the tree's storage is its own, from the heap.
#define D_PARSE_COMMONMARK_TREE_OWNED   0x01u
// D_PARSE_COMMONMARK_TREE_FAILED
//   constant: the tree's storage filled, or an event came out of order.
#define D_PARSE_COMMONMARK_TREE_FAILED  0x02u
// D_PARSE_COMMONMARK_TREE_DONE
//   constant: the document's last node is closed.
#define D_PARSE_COMMONMARK_TREE_DONE    0x04u


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    dj_parse_commonmark_tree_node
//------------------------------------------------------------------------------
// dj_parse_commonmark_tree_node
//   struct: one node, holding what its event held. `text` and `info` are
// offsets into the tree's text, each with `size` and `info_size` bytes and a
// NUL after them; a node with neither has both 0 with sizes 0. `count` is
// how many children it has.
struct dj_parse_commonmark_tree_node
{
    uint8_t              type;       // enum dj_parse_commonmark_node
    uint8_t              level;
    uint8_t              marker;
    uint8_t              reserved;   // 0
    uint16_t             flags;      // D_PARSE_COMMONMARK_FLAG_*
    uint16_t             reserved2;  // 0
    uint32_t             parent;
    uint32_t             first;
    uint32_t             last;
    uint32_t             next;
    uint32_t             count;
    uint32_t             start;
    uint32_t             text;
    uint32_t             size;
    uint32_t             info;
    uint32_t             info_size;
    struct dj_parse_span span;
};

// 2.2    dj_parse_commonmark_tree
//------------------------------------------------------------------------------
// dj_parse_commonmark_tree
//   struct: the nodes and the text arena, each caller-supplied or owned, and
// the building's state: `open`, the node the next event goes under.
struct dj_parse_commonmark_tree
{
    struct dj_parse_commonmark_tree_node* nodes;
    uint32_t                              count;
    uint32_t                              capacity;
    char*                                 text;
    uint32_t                              text_used;
    uint32_t                              text_capacity;
    uint32_t                              root;
    uint32_t                              open;
    uint8_t                               flags;
    uint8_t                               reserved[3];
};


//==============================================================================
// 3.  OPERATIONS
//==============================================================================

// 3.1    Lifetime
//------------------------------------------------------------------------------
/**
 * @brief Readies a tree on caller storage, which it never grows.
 *
 * @param[out] _tree           the tree.
 * @param[in]  _nodes          room for its nodes; may be NULL with 0.
 * @param[in]  _node_capacity  how many.
 * @param[in]  _text           room for its text; may be NULL with 0.
 * @param[in]  _text_capacity  its bytes.
 */
void
d_parse_commonmark_tree_init(
    struct dj_parse_commonmark_tree*      _tree,
    struct dj_parse_commonmark_tree_node* _nodes,
    uint32_t                              _node_capacity,
    char*                                 _text,
    uint32_t                              _text_capacity
);

#if (D_INTERNAL_PARSE_COMMONMARK_HEAP == 1)
/**
 * @brief Readies a tree whose storage is allocated, and grows as it is read.
 *
 * @param[out] _tree  the tree.
 * @return true, or false where the first allocation failed.
 */
bool
d_parse_commonmark_tree_init_heap(
    struct dj_parse_commonmark_tree* _tree
);
#endif  // D_INTERNAL_PARSE_COMMONMARK_HEAP

/**
 * @brief Empties a tree, keeping its storage.
 *
 * @param[in,out] _tree  the tree.
 */
void
d_parse_commonmark_tree_reset(
    struct dj_parse_commonmark_tree* _tree
);

/**
 * @brief Frees what a tree allocated; a tree on caller storage has nothing.
 *
 * @param[in,out] _tree  the tree, empty after.
 */
void
d_parse_commonmark_tree_release(
    struct dj_parse_commonmark_tree* _tree
);

// 3.2    Building
//------------------------------------------------------------------------------
/**
 * @brief Adds one event, as the reader gave it.
 *
 * @param[in,out] _tree    the tree.
 * @param[in,out] _reader  the reader that gave it, whose sink and counts take
 *                         what the tree reports.
 * @param[in]     _event   the event.
 * @return true, or false where the event is an error, comes out of order, or
 *         the storage is full.
 */
bool
d_parse_commonmark_tree_add(
    struct dj_parse_commonmark_tree*        _tree,
    struct dj_parse_commonmark_reader*      _reader,
    const struct dj_parse_commonmark_event* _event
);

/**
 * @brief Reads a reader's document into a tree, to its end.
 *
 * @param[in,out] _tree    the tree, empty or reset.
 * @param[in,out] _reader  a reader that has given no event yet.
 * @return true where the tree holds the document whole and no error was
 *         reported reading it.
 */
bool
d_parse_commonmark_tree_read(
    struct dj_parse_commonmark_tree*   _tree,
    struct dj_parse_commonmark_reader* _reader
);

// 3.3    Walking
//------------------------------------------------------------------------------
/**
 * @brief The root: the document.
 *
 * @param[in] _tree  the tree.
 * @return the root's index, or D_PARSE_COMMONMARK_NO_NODE for an empty tree.
 */
uint32_t
d_parse_commonmark_tree_root(
    const struct dj_parse_commonmark_tree* _tree
);

/**
 * @brief A node by its index.
 *
 * @param[in] _tree   the tree.
 * @param[in] _index  the node's index.
 * @return the node, or NULL for an index that names none.
 */
const struct dj_parse_commonmark_tree_node*
d_parse_commonmark_tree_node(
    const struct dj_parse_commonmark_tree* _tree,
    uint32_t                               _index
);

/**
 * @brief A node's text, NUL-terminated: a TEXT's, a CODE's, raw HTML's, a
 *        code block's literal, a link's or an image's destination.
 *
 * @param[in]  _tree   the tree.
 * @param[in]  _index  the node.
 * @param[out] _size   its bytes; may be NULL.
 * @return the text; "" for a node with none, NULL for no such node.
 */
const char*
d_parse_commonmark_tree_text(
    const struct dj_parse_commonmark_tree* _tree,
    uint32_t                               _index,
    uint32_t*                              _size
);

/**
 * @brief A node's info, NUL-terminated: a code block's info string, a link's
 *        or an image's title.
 *
 * @param[in]  _tree   the tree.
 * @param[in]  _index  the node.
 * @param[out] _size   its bytes; may be NULL.
 * @return the info; "" for a node with none, NULL for no such node.
 */
const char*
d_parse_commonmark_tree_info(
    const struct dj_parse_commonmark_tree* _tree,
    uint32_t                               _index,
    uint32_t*                              _size
);

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_COMMONMARK_TREE_H
