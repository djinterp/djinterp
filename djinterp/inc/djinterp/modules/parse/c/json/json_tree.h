/*******************************************************************************
* djinterp [parse.json]                                              json_tree.h
*
* A JSON text as a tree, built from the reader's events (json.h).
*   THE TREE IS A CONSUMER of the events and nothing more: d_parse_json_tree_
* add takes one event at a time, and d_parse_json_tree_read runs a reader to
* its end and adds each. A caller that wants both a stream and a tree takes
* the events and adds them itself.
*   NODES ARE INDICES into one array, as the diagnostic sink's records are
* offsets: a node names its parent, its next sibling and its first child by
* index, so the array copies, grows and serializes with no fix-up. A
* container's children are its members or elements in the order the text
* gives them, and `count` says how many.
*   TEXT IS COPIED into the tree's text arena, decoded and ended with a NUL,
* so the tree outlives its source: a string's value, a member's name, and a
* number's spelling, which d_parse_json_tree_integer reads exactly.
*   A NAME GIVEN TWICE in one object is reported where it is given again,
* with a note where it was first: a warning, or an error under I-JSON
* (D_PARSE_JSON_OPT_IJSON on the reader). Both members are kept, in order,
* the second flagged D_PARSE_JSON_FLAG_DUPLICATE, and d_parse_json_tree_member
* finds the first. A missing member and a member that is null differ: the
* one is D_PARSE_JSON_NO_NODE, the other a node of kind D_PARSE_JSON_NULL.
*   SPANS. A value's span runs from its first byte to its last, a container's
* from its opening bracket to its closing one; a member also keeps its
* name's span, quotes included.
*
* HOW TO USE
* ----------
*   Initialize a tree on caller storage (d_parse_json_tree_init) or on the
* heap (d_parse_json_tree_init_heap), run a reader into it
* (d_parse_json_tree_read), and walk it from d_parse_json_tree_root: a node
* by d_parse_json_tree_node, an object's member by name, an array's element
* by place, a value's text by d_parse_json_tree_text. Release a heap tree
* with d_parse_json_tree_release.
*
* OPTIONS
* -------
*   The reader's: D_PARSE_JSON_OPT_IJSON makes a name given twice an error.
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_JSON_HEAP compiles the heap tree, whose storage grows as it
* is read; 0 leaves only caller storage, and a tree that fills reports it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/json/json_tree.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  dj_parse_json_kind
    2.  Absent indices
    3.  Tree flags
2.  TYPES
    -----
    1.  dj_parse_json_node
    2.  dj_parse_json_tree
3.  OPERATIONS
    ----------
    1.  Lifetime
    2.  Building
    3.  Walking
*/

#ifndef DJINTERP_C_PARSE_JSON_TREE_H
#define DJINTERP_C_PARSE_JSON_TREE_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../c/djinterp.h"    // framework root
#include "../../config/c/cfg_parse.h"  // D_INTERNAL_PARSE_JSON_HEAP
#include "./json.h"                    // the reader, its events
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    dj_parse_json_kind
//------------------------------------------------------------------------------
// dj_parse_json_kind
//   enum: what a node is.
enum dj_parse_json_kind
{
    D_PARSE_JSON_OBJECT = 1,
    D_PARSE_JSON_ARRAY  = 2,
    D_PARSE_JSON_STRING = 3,
    D_PARSE_JSON_NUMBER = 4,
    D_PARSE_JSON_TRUE   = 5,
    D_PARSE_JSON_FALSE  = 6,
    D_PARSE_JSON_NULL   = 7
};

// 1.2    Absent indices
//------------------------------------------------------------------------------
// absent indices
//   constant: an index that names no node: the root's parent, the last
// sibling's next, an empty container's first child, and what a lookup finds
// for a member or an element that is not there; an offset that names no
// text: the name of a value that is no member.
// D_PARSE_JSON_NO_NODE
//   constant: an index that names no node.
#define D_PARSE_JSON_NO_NODE  0xFFFFFFFFu
// D_PARSE_JSON_NO_TEXT
//   constant: an offset that names no text.
#define D_PARSE_JSON_NO_TEXT  0xFFFFFFFFu

// 1.3    Tree flags
//------------------------------------------------------------------------------
// tree flags
//   constant: OWNS_NODES, OWNS_TEXT: the tree allocated that storage and
// frees it; COMPLETE: the reader's END was added; FAILED: the reader's ERROR
// was added, or the storage filled.
// D_PARSE_JSON_TREE_OWNS_NODES
//   constant: the tree allocated its nodes and frees them.
#define D_PARSE_JSON_TREE_OWNS_NODES  0x01u
// D_PARSE_JSON_TREE_OWNS_TEXT
//   constant: the tree allocated its text and frees it.
#define D_PARSE_JSON_TREE_OWNS_TEXT   0x02u
// D_PARSE_JSON_TREE_COMPLETE
//   constant: the reader's END was added.
#define D_PARSE_JSON_TREE_COMPLETE    0x04u
// D_PARSE_JSON_TREE_FAILED
//   constant: the reader's ERROR was added, or the storage filled.
#define D_PARSE_JSON_TREE_FAILED      0x08u


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    dj_parse_json_node
//------------------------------------------------------------------------------
// dj_parse_json_node
//   struct: one value. `flags` are the event's (json.h's D_PARSE_JSON_FLAG_*);
// `text` and `size`: a string's value or a number's spelling, as an offset
// into the tree's text and its bytes, NUL past them; `name` and `name_size`
// the same for a member's name, D_PARSE_JSON_NO_TEXT for a value that is no
// member.
struct dj_parse_json_node
{
    uint8_t              kind;       // enum dj_parse_json_kind
    uint8_t              flags;      // D_PARSE_JSON_FLAG_*
    uint16_t             reserved;   // 0
    uint32_t             parent;
    uint32_t             next;
    uint32_t             first;
    uint32_t             count;
    uint32_t             text;
    uint32_t             size;
    uint32_t             name;
    uint32_t             name_size;
    struct dj_parse_span span;
    struct dj_parse_span name_span;
};

// 2.2    dj_parse_json_tree
//------------------------------------------------------------------------------
// dj_parse_json_tree
//   struct: the nodes and the text arena, each caller-supplied or owned, and
// the building's state: `open`, the innermost container being read; a name
// read whose member is still to come.
struct dj_parse_json_tree
{
    struct dj_parse_json_node* nodes;
    uint32_t                   count;
    uint32_t                   capacity;
    char*                      text;
    uint32_t                   text_used;
    uint32_t                   text_capacity;
    uint32_t                   root;
    uint32_t                   open;
    uint32_t                   name;
    uint32_t                   name_size;
    struct dj_parse_span       name_span;
    uint8_t                    name_flags;
    uint8_t                    flags;
    uint8_t                    reserved[2];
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
d_parse_json_tree_init(
    struct dj_parse_json_tree* _tree,
    struct dj_parse_json_node* _nodes,
    uint32_t                   _node_capacity,
    char*                      _text,
    uint32_t                   _text_capacity
);

#if (D_INTERNAL_PARSE_JSON_HEAP == 1)
/**
 * @brief Readies a tree whose storage is allocated, and grows as it is read.
 *
 * @param[out] _tree  the tree.
 * @return true, or false where the first allocation failed.
 */
bool
d_parse_json_tree_init_heap(
    struct dj_parse_json_tree* _tree
);
#endif  // D_INTERNAL_PARSE_JSON_HEAP

/**
 * @brief Empties a tree, keeping its storage.
 *
 * @param[in,out] _tree  the tree.
 */
void
d_parse_json_tree_reset(
    struct dj_parse_json_tree* _tree
);

/**
 * @brief Frees what a tree allocated; a tree on caller storage has nothing.
 *
 * @param[in,out] _tree  the tree, empty after.
 */
void
d_parse_json_tree_release(
    struct dj_parse_json_tree* _tree
);

// 3.2    Building
//------------------------------------------------------------------------------
/**
 * @brief Adds one event, as the reader gave it.
 *
 * @param[in,out] _tree    the tree.
 * @param[in,out] _reader  the reader that gave it, whose sink and counts
 *                         take what the tree reports.
 * @param[in]     _event   the event.
 * @return true, or false where the event is an error or the storage is full.
 */
bool
d_parse_json_tree_add(
    struct dj_parse_json_tree*        _tree,
    struct dj_parse_json_reader*      _reader,
    const struct dj_parse_json_event* _event
);

/**
 * @brief Reads a reader's text into a tree, to its end.
 *
 * @param[in,out] _tree    the tree, empty or reset.
 * @param[in,out] _reader  a reader that has given no event yet.
 * @return true where the text is JSON, the tree holds it whole, and no error
 *         was reported reading it.
 */
bool
d_parse_json_tree_read(
    struct dj_parse_json_tree*   _tree,
    struct dj_parse_json_reader* _reader
);

// 3.3    Walking
//------------------------------------------------------------------------------
/**
 * @brief The root: the text's one value.
 *
 * @param[in] _tree  the tree.
 * @return the root's index, or D_PARSE_JSON_NO_NODE for a tree holding none.
 */
uint32_t
d_parse_json_tree_root(
    const struct dj_parse_json_tree* _tree
);

/**
 * @brief A node by its index.
 *
 * @param[in] _tree   the tree.
 * @param[in] _index  the node's index.
 * @return the node, or NULL for an index that names none.
 */
const struct dj_parse_json_node*
d_parse_json_tree_node(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index
);

/**
 * @brief An object's first member of a name.
 *
 * @param[in] _tree    the tree.
 * @param[in] _object  the object's index.
 * @param[in] _name    the name, decoded, as UTF-8.
 * @param[in] _size    its bytes.
 * @return the member's index, or D_PARSE_JSON_NO_NODE where the object has
 *         none of that name or `_object` is no object.
 */
uint32_t
d_parse_json_tree_member(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _object,
    const char*                      _name,
    uint32_t                         _size
);

/**
 * @brief An array's element at a place.
 *
 * @param[in] _tree   the tree.
 * @param[in] _array  the array's index.
 * @param[in] _place  the element's place, from 0.
 * @return the element's index, or D_PARSE_JSON_NO_NODE where the array is
 *         shorter or `_array` is no array.
 */
uint32_t
d_parse_json_tree_element(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _array,
    uint32_t                         _place
);

/**
 * @brief A string's value or a number's spelling, NUL-terminated.
 *
 * @param[in]  _tree   the tree.
 * @param[in]  _index  the node.
 * @param[out] _size   its bytes; may be NULL.
 * @return the text, or NULL for a node that has none.
 */
const char*
d_parse_json_tree_text(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index,
    uint32_t*                        _size
);

/**
 * @brief A member's name, NUL-terminated.
 *
 * @param[in]  _tree   the tree.
 * @param[in]  _index  the node.
 * @param[out] _size   its bytes; may be NULL.
 * @return the name, or NULL for a value that is no member.
 */
const char*
d_parse_json_tree_name(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index,
    uint32_t*                        _size
);

/**
 * @brief A number node's exact integer, as d_parse_json_integer gives it.
 *
 * @param[in]  _tree   the tree.
 * @param[in]  _index  the node.
 * @param[out] _out    receives the integer.
 * @return enum dj_parse_json_integer_status; MALFORMED for a node that is no
 *         number.
 */
int
d_parse_json_tree_integer(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index,
    struct dj_parse_json_integer*    _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_JSON_TREE_H
