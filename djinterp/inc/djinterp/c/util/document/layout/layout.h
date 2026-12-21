/*******************************************************************************
* djinterp [utility]                                                    layout.h
*
* A document's structure as a tree: constructs such as sections and covers at
* the branches, references to content at the leaves, and a hint bag on every
* node.
*   This is the C++ DLayoutDoc, DLayoutAtom and their builders (cpp/util/
* document/layout/layout.hpp, and layout_spec.hpp's DSpecNode) in their
* runtime form: where the C++ makes a term generic in its construct type and
* annotates it through cofree, here a construct is a number its dialect
* names, and the tree is always annotated, a bare term being one whose bags
* are empty. A suite holds the two to one rendering for the same structure.
*   A LEAF holds an atom: a body reference, which the renderer's resolver
* answers with content; a metadata reference, answered by the document's
* metadata bag; or literal text. Its bag holds hints for the paragraph it
* becomes.
*   A BRANCH holds a construct, its parameters in its bag (a section's
* `title`, say), and its children in order. What a construct does is its
* dialect's signature's to say (see layout_interpret.h); the tree only holds
* it.
*   THE SURFACES. The C++ builds the same term four ways: by functions
* (report_dialect.hpp's section(...) and the like), by a cursor (layout_build
* .hpp), by a spec tree (layout_spec.hpp) and by parsing (layout_parse.hpp).
* In C the spec tree and the term are one: the add functions here build it
* node by node; layout_build.h's cursor and layout_parse.h's parser build it
* too.
*
* HOW TO USE
* ----------
*   Make a root with d_layout_node_init_branch, add to it with
* d_layout_add_branch, d_layout_add_leaf and d_layout_add_node, and release
* it with d_layout_node_free. Fields are read directly.
*
* OPTIONS
* -------
*   Each node's construct or atom, and its hints.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/layout/layout.h
* link(s):   ch-synthesis.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE TREE
    --------
    1.  dj_layout_atom_kind
    2.  dj_layout_atom
    3.  dj_layout_nodes
    4.  dj_layout_node
2.  BUILDING
    --------
    1.  d_layout_node_init_leaf
    2.  d_layout_node_init_branch
    3.  d_layout_node_free
    4.  d_layout_node_copy
    5.  d_layout_add_leaf
    6.  d_layout_add_branch
    7.  d_layout_add_node
3.  ANNOTATIONS
    -----------
    1.  dj_layout_tag_fn
    2.  d_layout_annotate
    3.  d_layout_forget
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_LAYOUT_H
#define DJINTERP_C_UTIL_DOCUMENT_LAYOUT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../djinterp.h"       // framework root
#include "../document_attributes.h"  // dj_doc_attributes
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE TREE
//==============================================================================

// 1.1    dj_layout_atom_kind
//------------------------------------------------------------------------------
// dj_layout_atom_kind
//   enum: DLayoutAtom::kind_t: what a leaf's text is.
enum dj_layout_atom_kind
{
    D_LAYOUT_ATOM_BODY_REF   = 0,  // a name the resolver answers
    D_LAYOUT_ATOM_META_REF   = 1,  // a key the metadata bag answers
    D_LAYOUT_ATOM_LITERAL    = 2,  // text written as it stands
    D_LAYOUT_ATOM_KIND_COUNT = 3
};

// 1.2    dj_layout_atom
//------------------------------------------------------------------------------
// dj_layout_atom
//   struct: DLayoutAtom: its kind, and its text: a reference's name or a
// literal's text, where the C++ keeps the two in `key` and `value`. The text
// is owned by its node, and never NULL in a node that was made.
struct dj_layout_atom
{
    int32_t kind;
    char*   text;
};

// 1.3    dj_layout_nodes
//------------------------------------------------------------------------------
// dj_layout_nodes
//   struct: a branch's children: each one allocated on its own and owned by
// the branch, how many there are, and how many there is room for.
struct dj_layout_nodes
{
    struct dj_layout_node** items;
    size_t                  count;
    size_t                  capacity;
};

// 1.4    dj_layout_node
//------------------------------------------------------------------------------
// dj_layout_node
//   struct: one node of DLayoutDoc: whether it is a leaf; a branch's
// construct and children; a leaf's atom; and either one's hints. A zeroed
// node holds nothing, and d_layout_node_free is safe on it.
struct dj_layout_node
{
    int32_t                  is_leaf;
    int32_t                  op;
    struct dj_layout_atom    atom;
    struct dj_doc_attributes bag;
    struct dj_layout_nodes   children;
};


//==============================================================================
// 2.  BUILDING
//==============================================================================

// 2.1    d_layout_node_init_leaf
//------------------------------------------------------------------------------
/**
 * @brief make_leaf_node: makes a leaf of an atom and a copy of a bag.
 *
 * @param[out] _node  the node.
 * @param[in]  _kind  an enum dj_layout_atom_kind.
 * @param[in]  _text  the name or text, or NULL for an empty one.
 * @param[in]  _bag   the hints, or NULL for none.
 *
 * @return 1, or 0 when the node is null, the kind is out of range or memory
 *         could not be had, in which case the node is zeroed.
 */
int32_t
d_layout_node_init_leaf(
    struct dj_layout_node*          _node,
    int32_t                         _kind,
    const char*                     _text,
    const struct dj_doc_attributes* _bag
);

// 2.2    d_layout_node_init_branch
//------------------------------------------------------------------------------
/**
 * @brief Makes a branch of a construct and a copy of a bag, with no
 *        children yet.
 *
 * @param[out] _node  the node.
 * @param[in]  _op    the construct, as its dialect numbers it.
 * @param[in]  _bag   the parameters, or NULL for none.
 *
 * @return 1, or 0 when the node is null or memory could not be had, in
 *         which case the node is zeroed.
 */
int32_t
d_layout_node_init_branch(
    struct dj_layout_node*          _node,
    int32_t                         _op,
    const struct dj_doc_attributes* _bag
);

// 2.3    d_layout_node_free
//------------------------------------------------------------------------------
/**
 * @brief Releases a node's text, hints and children at every depth, and
 *        zeroes it; it cannot fail.
 *
 * @param[in,out] _node  the node, or NULL.
 */
void
d_layout_node_free(
    struct dj_layout_node* _node
);

// 2.4    d_layout_node_copy
//------------------------------------------------------------------------------
/**
 * @brief Copies a node and everything under it.
 *
 * @param[in]  _node  the node.
 * @param[out] _copy  the copy.
 *
 * @return 1, or 0 when a pointer is null or memory could not be had, in
 *         which case the copy is zeroed.
 */
int32_t
d_layout_node_copy(
    const struct dj_layout_node* _node,
    struct dj_layout_node*       _copy
);

// 2.5    d_layout_add_leaf
//------------------------------------------------------------------------------
/**
 * @brief Adds a leaf after a branch's last child, as
 *        d_layout_node_init_leaf makes it.
 *
 * @param[in,out] _parent  the branch.
 * @param[in]     _kind    an enum dj_layout_atom_kind.
 * @param[in]     _text    the name or text, or NULL for an empty one.
 * @param[in]     _bag     the hints, or NULL for none.
 *
 * @return the leaf, owned by the branch, or NULL when the parent is null
 *         or a leaf, the kind is out of range or memory could not be had,
 *         in which case the branch is as it was.
 */
struct dj_layout_node*
d_layout_add_leaf(
    struct dj_layout_node*          _parent,
    int32_t                         _kind,
    const char*                     _text,
    const struct dj_doc_attributes* _bag
);

// 2.6    d_layout_add_branch
//------------------------------------------------------------------------------
/**
 * @brief Adds a branch after a branch's last child, as
 *        d_layout_node_init_branch makes it.
 *
 * @param[in,out] _parent  the branch.
 * @param[in]     _op      the construct.
 * @param[in]     _bag     the parameters, or NULL for none.
 *
 * @return the new branch, owned by the parent, or NULL when the parent is
 *         null or a leaf or memory could not be had, in which case the
 *         parent is as it was.
 */
struct dj_layout_node*
d_layout_add_branch(
    struct dj_layout_node*          _parent,
    int32_t                         _op,
    const struct dj_doc_attributes* _bag
);

// 2.7    d_layout_add_node
//------------------------------------------------------------------------------
/**
 * @brief Moves a node, and everything under it, to after a branch's last
 *        child, as apply_node takes its children; the node given is
 *        zeroed.
 *
 * @param[in,out] _parent  the branch.
 * @param[in,out] _node    the node moved; not the parent or under it.
 *
 * @return the child, owned by the parent, or NULL when a pointer is null,
 *         the parent is a leaf or memory could not be had, in which case
 *         both are as they were.
 */
struct dj_layout_node*
d_layout_add_node(
    struct dj_layout_node* _parent,
    struct dj_layout_node* _node
);


//==============================================================================
// 3.  ANNOTATIONS
//==============================================================================

// 3.1    dj_layout_tag_fn
//------------------------------------------------------------------------------
// dj_layout_tag_fn
//   type: annotate's tagger: fills an empty bag with the hints for a node,
// reading its construct or atom; 1, or 0 when it failed.
typedef int32_t (*dj_layout_tag_fn)(void*                        _context,
                                    const struct dj_layout_node* _node,
                                    struct dj_doc_attributes*    _bag);

// 3.2    d_layout_annotate
//------------------------------------------------------------------------------
/**
 * @brief annotate: replaces every node's hints with the tagger's, children
 *        before their parent and in order, as the C++'s fold calls it.
 *
 * @param[in,out] _node     the tree.
 * @param[in]     _tag      the tagger.
 * @param[in]     _context  what the tagger is given.
 *
 * @return 1, or 0 when a pointer is null, the tagger failed or memory could
 *         not be had, in which case the nodes tagged before the failure
 *         keep their new hints.
 */
int32_t
d_layout_annotate(
    struct dj_layout_node* _node,
    dj_layout_tag_fn       _tag,
    void*                  _context
);

// 3.3    d_layout_forget
//------------------------------------------------------------------------------
/**
 * @brief forget: empties every node's hints, leaving the bare term; it
 *        cannot fail.
 *
 * @param[in,out] _node  the tree, or NULL.
 */
void
d_layout_forget(
    struct dj_layout_node* _node
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_LAYOUT_H
