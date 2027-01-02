/*******************************************************************************
* djinterp [tools]                                                       dnode.h
*
* Node tree:
*   The tree a selector matches against.  A node carries an interned type, a
* run of interned attribute pairs, tree links, and the source geometry a
* layout property needs - line, start column, end column, width.
*   Links are uint32_t indices rather than pointers, so the tree survives the
* array being reallocated and a node's identity is stable across stages.  The
* origin field is that identity: assigned once at build, never reassigned, so
* a defect found after a rewrite still names a place in the original file.
*   The tree is host-agnostic.  Nothing here knows what a banner is.
*
* HOW TO USE
* ----------
*   One tree is made, filled for a file, read, and cleared for the next:
*     struct dj_node_tree* t = d_node_tree_new_shared(symbols);
*     uint32_t n = d_node_add(t, parent, "include");
*     d_node_set_attribute(t, n, "path", "stdio.h");
*     d_node_tree_clear(t);   // keeps its storage for the next file
*     d_node_tree_free(t);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/dnode.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Records
         1.  dj_node_attribute
         2.  dj_node
         3.  dj_node_tree
2.  OPERATIONS
    ----------
    1.  Lifecycle
    2.  Construction
    3.  Inspection
*/

#ifndef DJINTERP_TOOLS_DAWK_DNODE_H
#define DJINTERP_TOOLS_DAWK_DNODE_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "./dss.h"                     // D_DSS_NO_INDEX
#include "../../c/text/text_intern.h"  // dj_text_intern
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Records
//------------------------------------------------------------------------------
// 1.1.1
// dj_node_attribute
//   struct: one interned name/value pair attached to a node.
struct dj_node_attribute
{
    uint32_t  name;
    uint32_t  value;
    double    number;
    bool      numeric;
};

// 1.1.2
// dj_node
//   struct: one node.  `text` is the node's own source text; `width`,
// `start_column` and `end_column` are the geometry facts a layout property
// compares against, counted in characters rather than bytes.
struct dj_node
{
    uint32_t  type;
    uint32_t  text;

    uint32_t  parent;
    uint32_t  first_child;
    uint32_t  last_child;        // so an append is O(1), not a sibling walk
    uint32_t  next_sibling;
    uint32_t  previous_sibling;  // so a look back is a step, not a walk
    uint32_t  index_in_parent;

    uint32_t  first_attribute;
    uint32_t  attribute_count;

    uint32_t  origin;
    uint32_t  line;
    uint32_t  start_column;
    uint32_t  end_column;
    uint32_t  width;

    bool      present;
};

// 1.1.3
// dj_node_tree
//   struct: the nodes, their attributes, and the intern table they name.
struct dj_node_tree;


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Lifecycle
//------------------------------------------------------------------------------
/**
 * @brief Allocates an empty tree, with a symbol table of its own.
 *
 * @return the tree; NULL when it cannot be allocated.
 */
struct dj_node_tree*
d_node_tree_new(void);

// a tree naming its types and attributes in a table it does not own, so
// a sheet bound to the same table compares names as integers
/**
 * @brief Allocates an empty tree that names its types and attributes in a table
 *        it does not own, so a sheet bound to the same table compares names as
 *        integers.
 *
 * @param[in,out] _symbols  the table; it must outlive the tree.
 * @return the tree; NULL when it cannot be allocated.
 */
struct dj_node_tree*
d_node_tree_new_shared(
    struct dj_text_intern* _symbols
);

/**
 * @brief Releases a tree and everything it owns.
 *
 * @param[in,out] _tree  the tree; NULL is accepted.
 */
void
d_node_tree_free(
    struct dj_node_tree* _tree
);

/**
 * @brief Empties a tree and keeps its allocations, so a walk over many files
 *        reuses one set of buffers.
 *
 * @note The origin counter is not reset: identity stays unique across every
 *       file in a run.
 *
 * @param[in,out] _tree  the node tree.
 */
void
d_node_tree_clear(
    struct dj_node_tree* _tree
);

// 2.2    Construction
//------------------------------------------------------------------------------
/**
 * @brief The identifier of a counted string, added when new.
 *
 * @param[in,out] _tree    the node tree.
 * @param[in]     _text    the text.
 * @param[in]     _length  the length of `_text`, in bytes.
 * @return the identifier; D_DSS_NO_INDEX when it cannot be stored.
 */
uint32_t
d_node_intern(
    struct dj_node_tree* _tree,
    const char*          _text,
    size_t               _length
);

/**
 * @brief Appends a node beneath a parent, as the parent's last child.
 *
 * @param[in,out] _tree    the node tree.
 * @param[in]     _parent  the parent's index; D_DSS_NO_INDEX makes the node a
 *                         root.
 * @param[in]     _type    the node's type.
 * @return the node's index; D_DSS_NO_INDEX when it cannot be stored.
 */
uint32_t
d_node_add(
    struct dj_node_tree* _tree,
    uint32_t             _parent,
    const char*          _type
);

/**
 * @brief Attaches a name and value to a node; a value that parses wholly as a
 *        number is kept as one too.
 *
 * @param[in,out] _tree   the node tree.
 * @param[in]     _node   the node's index.
 * @param[in]     _name   the attribute's name.
 * @param[in]     _value  its value, as written.
 * @return true when attached; false when it cannot be stored, or for a missing
 *         tree or node.
 */
bool
d_node_set_attribute(
    struct dj_node_tree* _tree,
    uint32_t             _node,
    const char*          _name,
    const char*          _value
);

/**
 * @brief Interns a node's own source text.
 *
 * @param[in,out] _tree    the node tree.
 * @param[in]     _node    the node's index.
 * @param[in]     _text    the text.
 * @param[in]     _length  the length of `_text`, in bytes.
 * @return true when stored; false otherwise.
 */
bool
d_node_set_text(
    struct dj_node_tree* _tree,
    uint32_t             _node,
    const char*          _text,
    size_t               _length
);

// 2.3    Inspection
//------------------------------------------------------------------------------
/**
 * @brief How many nodes a tree holds.
 *
 * @param[in] _tree  the tree; NULL holds none.
 * @return the count.
 */
size_t
d_node_count(
    const struct dj_node_tree* _tree
);

/**
 * @brief A node, by index.
 *
 * @param[in] _tree  the node tree.
 * @param[in] _at    the node's index.
 * @return the node; NULL past the end, or for a missing tree.
 */
struct dj_node*
d_node_at(
    struct dj_node_tree* _tree,
    uint32_t             _at
);

/**
 * @brief An attribute, by index.
 *
 * @param[in] _tree  the node tree.
 * @param[in] _at    the attribute's index.
 * @return the attribute; NULL past the end, or for a missing tree.
 */
const struct dj_node_attribute*
d_node_attribute_at(
    const struct dj_node_tree* _tree,
    uint32_t                   _at
);

/**
 * @brief A text's characters, by its id: node->text, attribute->value.
 *
 * @param[in] _tree  the node tree.
 * @param[in] _id    the text's id.
 * @return the text; "" for an id the tree does not hold.
 */
const char*
d_node_text(
    const struct dj_node_tree* _tree,
    uint32_t                   _id
);

// a type's or attribute name's symbol; D_DSS_NO_INDEX when never seen
/**
 * @brief A type's or attribute name's symbol.
 *
 * @param[in] _tree  the node tree.
 * @param[in] _text  the name.
 * @return the symbol; D_DSS_NO_INDEX when the name was never seen.
 */
uint32_t
d_node_find_id(
    const struct dj_node_tree* _tree,
    const char*                _text
);

// a text's or attribute value's id, as node->text and attribute->value hold
/**
 * @brief A text's or attribute value's id, as node->text and attribute->value
 *        hold it.
 *
 * @param[in] _tree  the node tree.
 * @param[in] _text  the text.
 * @return the id; D_DSS_NO_INDEX when the text was never seen.
 */
uint32_t
d_node_find_text(
    const struct dj_node_tree* _tree,
    const char*                _text
);

// a type's or attribute name's text: node->type, attribute->name
/**
 * @brief A type's or attribute name's text: node->type, attribute->name.
 *
 * @param[in] _tree    the node tree.
 * @param[in] _symbol  the symbol.
 * @return the text; "" for a missing tree.
 */
const char*
d_node_name(
    const struct dj_node_tree* _tree,
    uint32_t                   _symbol
);

/**
 * @brief The table a tree names its types and attributes in.
 *
 * @param[in] _tree  the node tree.
 * @return the table; NULL for a missing tree.
 */
struct dj_text_intern*
d_node_tree_symbols(
    const struct dj_node_tree* _tree
);


#endif  // DJINTERP_TOOLS_DAWK_DNODE_H
