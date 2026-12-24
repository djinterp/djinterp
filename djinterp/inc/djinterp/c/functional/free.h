/*******************************************************************************
* djinterp [functional]                                                   free.h
*
* `DFree<F,A>` and `cofree<F,A>`: the two recursive carriers of Table 7.2.
*   `DFree<F,A> = mu X. (A + F X)` is a tree whose leaves are either a HOLE
* carrying an `A` or a NODE carrying a label and its children. The parity
* assessment calls it "the single most valuable C type in this whole plan -
* templates, open documents, and the parser all reduce to it", and the reason is
* the hole: a free tree is a structure with typed gaps in it, and `bind` is
* substitution into those gaps.
*   `cofree<F,A>` is the dual: every node carries an annotation, there are no
* holes, and there is always at least one node. Where free is "a shape with gaps
* to fill", cofree is "a shape with a value attached everywhere" - which is what
* an annotated syntax tree is.
*
*   F IS A POLYNOMIAL FUNCTOR, SPELLED AS A LABEL PLUS CHILDREN. C cannot take a
* functor as a parameter, so `F X` is lowered to the shape every F in the corpus
* actually has: a node carries an opaque `label` (the F's own data, borrowed)
* and an array of children. A unary F gives one child, a binary F two, a rose
* tree n. Anything expressible as "a tag and a list of sub-terms" fits, which
* covers the parser and document shapes the assessment names.
*
*   Nothing allocates. Nodes come from a caller-owned `dj_free_arena`, bumped
* and never freed individually, so building a tree costs one array the caller
* already had to size. Folding uses a caller-supplied scratch region under stack
* discipline, so a catamorphism over an n-ary tree needs no heap either.
*
*   Recursion is bounded by tree depth. The traversals here recurse, and the
* depth of the recursion is the depth of the tree. That is bounded in every
* corpus use (a document, a parse) but is not bounded in general; `d_free_depth`
* exists so a caller handling untrusted input can check before descending.
*
*   Traverse is the narrow slice, and only that. The assessment asks for exactly
* this: "C needs `traverse` for one `T` (the document/parse shape) against two
* applicatives. That is two instances, not a matrix." `d_free_traverse` is that
* - `T` is `free`, and the applicative arrives as a `dj_applicative` dictionary,
* so `maybe` and `result` both work with no further instances. The general
* `Traversable` protocol is NOT here, and the .tex has still not scoped the
* narrow slice, so this implements what the assessment describes rather than
* what the chapter currently states.
*
* HOW TO USE
* ----------
*   Include free.h to build free and cofree trees in an arena:
* d_value_arena_init and the free and cofree arenas hold the nodes, d_free_hole
* and the other makers build a tree, d_free_fold and d_free_bind interpret or
* extend it, and d_cofree_extract and d_cofree_drive read a cofree.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The header needs a 64-bit integer type
* and compiles to nothing where the build has none (RE_STD_HAS_INT64).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/functional/free.h
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.30
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FREE
    ----
    1.  Types
         1.  dj_free
         2.  dj_free_arena
         3.  fn_free_on_node
         4.  fn_free_graft
         5.  dj_cofree
         6.  dj_cofree_arena
         7.  dj_value_arena
    2.  Arenas
         1.  d_value_arena_init
         2.  d_value_arena_take
         3.  d_free_arena_init
         4.  d_free_arena_rewind
         5.  d_cofree_arena_init
         6.  d_cofree_arena_rewind
    3.  Free: construction
         1.  d_free_hole
         2.  d_free_node
         3.  d_free_is_hole
    4.  Free: shape
         1.  d_free_size
         2.  d_free_depth
         3.  d_free_hole_count
    5.  Free: the catamorphism, and what is built on it
         1.  d_free_fold
         2.  d_free_drive_holes
    6.  Free: Functor and Monad over the hole type
         1.  d_free_map
         2.  d_free_bind
    7.  Free: traverse, the narrow tier 4 slice
         1.  d_free_traverse
    8.  Cofree
         1.  d_cofree_node
         2.  d_cofree_extract
         3.  d_cofree_size
         4.  d_cofree_depth
         5.  d_cofree_drive
    9.  Layout assertions (Layout law: one declaration, asserted in both)
*/

#ifndef DJINTERP_C_FUNCTIONAL_FREE_H
#define DJINTERP_C_FUNCTIONAL_FREE_H 1

// std
#include <stddef.h>  // size_t, offsetof
#include <string.h>  // memcpy, memmove
// djinterp
#include "../djinterp.h"          // framework root
#include "./functional_common.h"  // bool, size_t, fn_transformer
#include "./reducer.h"            // bool, dj_reducer, dj_reducing_state
#include "./functor.h"            // bool, D_STATIC_ASSERT
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64: its floor


D_EXTERN_C_BEGIN

// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64


//==============================================================================
// 1.  FREE
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_free
//   struct: one node of a free tree - a hole carrying a value, or a node
// carrying a label and its children. `value`, `label` and `children` are all
// borrowed; the arena owns the nodes and the caller owns everything they point
// at.
struct dj_free
{
    bool            is_hole;      // which of the two arms is live
    const void*     value;        // when a hole: the `A`
    const void*     label;        // when a node: the F's own data
    struct dj_free* children;     // when a node: the sub-terms
    size_t          child_count;  // when a node: how many
};

// 1.1.2
// dj_free_arena
//   struct: caller-owned node storage, bumped and never individually freed.
// Rewinding the whole arena is the only deallocation, which is what makes tree
// building allocation-free.
struct dj_free_arena
{
    struct dj_free* nodes;     // caller-owned array
    size_t          capacity;  // nodes available
    size_t          used;      // nodes taken
};

// 1.1.3
// fn_free_on_node
//   function pointer: the node arm of a catamorphism.
// `_child_results` is the array of already-folded child results, `_count` of
// them, each `_result_size` bytes wide. Writing into `_out` completes the node.
typedef bool (*fn_free_on_node)(const void* _label,
                                const void* _child_results,
                                size_t      _count,
                                size_t      _result_size,
                                void*       _out,
                                void*       _context);

// 1.1.4
// fn_free_graft
//   function pointer: the Kleisli arrow of the free monad, `A -> DFree<F,B>`.
// Returns the subtree a hole is replaced by, allocated from `_arena`, or NULL
// to leave the hole standing with `_value` carried across.
typedef struct dj_free* (*fn_free_graft)(const void*           _value,
                                         struct dj_free_arena* _arena,
                                         void*                 _context);

// 1.1.5
// dj_cofree
//   struct: one node of a cofree tree - an annotation and its children.
// There is no hole arm: a cofree tree always has at least this node, which is
// what makes `extract` total.
struct dj_cofree
{
    const void*       annotation;   // the value attached at this node
    const void*       label;        // the F's own data
    struct dj_cofree* children;     // the sub-terms
    size_t            child_count;  // how many
};

// 1.1.6
// dj_cofree_arena
//   struct: caller-owned node storage for cofree trees.
struct dj_cofree_arena
{
    struct dj_cofree* nodes;     // caller-owned array
    size_t            capacity;  // nodes available
    size_t            used;      // nodes taken
};

// 1.1.7
// dj_value_arena
//   struct: caller-owned bump storage for the values a map or traverse
// produces. A mapped tree needs somewhere to put the new `B`s, and C has no
// place to return them by value.
struct dj_value_arena
{
    unsigned char* bytes;       // caller-owned storage
    size_t         value_size;  // width of one value
    size_t         capacity;    // values that fit
    size_t         used;        // values taken
};

// 1.2    Arenas
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Initialises a bump arena for the values a map or traverse produces.
 *
 * @param[in,out] _arena       the arena to initialise.
 * @param[in,out] _bytes       caller-owned storage of `_capacity * _value_size`
 *                             bytes.
 * @param[in]     _value_size  the width of one value; must be non-zero.
 * @param[in]     _capacity    how many values fit.
 * @return A boolean value corresponding to whether the arena was initialised.
 */
bool
d_value_arena_init(
    struct dj_value_arena* _arena,
    void*                  _bytes,
    size_t                 _value_size,
    size_t                 _capacity
);

// 1.2.2
/**
 * @brief Bumps one value slot off the arena.
 *
 * @param[in,out] _arena  the arena to take from.
 * @return A pointer to the slot, or NULL when the arena is exhausted.
 */
void*
d_value_arena_take(
    struct dj_value_arena* _arena
);

// 1.2.3
/**
 * @brief Initialises a node arena over caller-owned storage.
 *
 * @param[in,out] _arena     the arena to initialise.
 * @param[in,out] _nodes     caller-owned array of `_capacity` nodes.
 * @param[in]     _capacity  how many nodes fit.
 * @return A boolean value corresponding to whether the arena was initialised.
 */
bool
d_free_arena_init(
    struct dj_free_arena* _arena,
    struct dj_free*       _nodes,
    size_t                _capacity
);

// 1.2.4
/**
 * @brief Releases every node at once. Individual nodes are never freed, so this
 *        is the only deallocation the arena has.
 *
 * @param[in,out] _arena  the arena to rewind; ignored if NULL.
 */
void
d_free_arena_rewind(
    struct dj_free_arena* _arena
);

// 1.2.5
/**
 * @brief Initialises a cofree node arena over caller-owned storage.
 *
 * @param[in,out] _arena     the arena to initialise.
 * @param[in,out] _nodes     caller-owned array of `_capacity` nodes.
 * @param[in]     _capacity  how many nodes fit.
 * @return A boolean value corresponding to whether the arena was initialised.
 */
bool
d_cofree_arena_init(
    struct dj_cofree_arena* _arena,
    struct dj_cofree*       _nodes,
    size_t                  _capacity
);

// 1.2.6
/**
 * @brief Releases every cofree node at once.
 *
 * @param[in,out] _arena  the arena to rewind; ignored if NULL.
 */
void
d_cofree_arena_rewind(
    struct dj_cofree_arena* _arena
);

// 1.3    Free: construction
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Builds a hole carrying a borrowed value. This is `pure` for the free
 *        monad.
 *
 * @param[in,out] _arena  the arena to allocate from.
 * @param[in]     _value  the borrowed value; must outlive the tree.
 * @return The new node, or NULL when the arena is exhausted.
 */
struct dj_free*
d_free_hole(
    struct dj_free_arena* _arena,
    const void*           _value
);

// 1.3.2
/**
 * @brief Builds a node carrying a borrowed label and a borrowed array of
 *        children. Both must outlive the tree; the arena owns only the node
 *        itself.
 *
 * @param[in,out] _arena        the arena to allocate from.
 * @param[in]     _label        the F's own data at this node; may be NULL.
 * @param[in,out] _children     the sub-terms; may be NULL only if
 *                              `_child_count` is 0.
 * @param[in]     _child_count  how many sub-terms.
 * @return The new node, or NULL when the arena is exhausted.
 */
struct dj_free*
d_free_node(
    struct dj_free_arena* _arena,
    const void*           _label,
    struct dj_free*       _children,
    size_t                _child_count
);

// 1.3.3
/**
 * @brief Reports whether a node is a hole.
 *
 * @param[in] _tree  the node to inspect; may be NULL.
 * @return `true` if the node is a hole; `false` if it is a node or the pointer
 *         was NULL.
 */
bool
d_free_is_hole(
    const struct dj_free* _tree
);

// 1.4    Free: shape
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Counts every node in the tree, holes included.
 *
 * @param[in] _tree  the tree to measure; may be NULL.
 * @return The number of nodes, or 0 for a NULL tree.
 */
size_t
d_free_size(
    const struct dj_free* _tree
);

// 1.4.2
/**
 * @brief Measures the longest root-to-leaf path, so a caller handling untrusted
 *        input can bound the recursion the other traversals will perform.
 *
 * @param[in] _tree  the tree to measure; may be NULL.
 * @return The depth, counting the root as 1, or 0 for a NULL tree.
 */
size_t
d_free_depth(
    const struct dj_free* _tree
);

// 1.4.3
/**
 * @brief Counts the holes, which is how many gaps a substitution would fill.
 *
 * @param[in] _tree  the tree to measure; may be NULL.
 * @return The number of holes.
 */
size_t
d_free_hole_count(
    const struct dj_free* _tree
);

// 1.5    Free: the catamorphism, and what is built on it
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Folds a free tree to a single value: the catamorphism, and the
 *        operation the carrier exists for. Every other summary here is this
 *        with different arms.
 *
 * @param[in]     _tree          the tree to fold.
 * @param[in]     _on_hole       the hole arm.
 * @param[in]     _on_node       the node arm.
 * @param[in,out] _context       context forwarded to both arms; may be NULL.
 * @param[out]    _out           destination for the result.
 * @param[in]     _result_size   the width of a result; must be non-zero.
 * @param[in,out] _scratch       caller-owned region for intermediate child
 *                               results.
 * @param[in]     _scratch_size  the region's size in bytes.
 * @return `true` if the tree folded; `false` if an arm declined or the scratch
 *         was too small.
 */
bool
d_free_fold(
    const struct dj_free* _tree,
    fn_transformer        _on_hole,
    fn_free_on_node       _on_node,
    void*                 _context,
    void*                 _out,
    size_t                _result_size,
    void*                 _scratch,
    size_t                _scratch_size
);

// 1.5.2
/**
 * @brief The Foldable instance: pushes every hole's value at a reducer, left to
 *        right, stopping when the reducing state latches.
 *
 * @param[in]     _tree        the tree to drain.
 * @param[in]     _reducer     the reducer to fold into.
 * @param[in,out] _state       the reducing state.
 * @param[in]     _value_size  the width of a hole's value.
 * @return The number of hole values delivered.
 */
size_t
d_free_drive_holes(
    const struct dj_free*     _tree,
    const struct dj_reducer*  _reducer,
    struct dj_reducing_state* _state,
    size_t                    _value_size
);

// 1.6    Free: Functor and Monad over the hole type
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief The Functor instance over the hole type: rebuilds the tree with every
 *        hole's value transformed, leaving the shape and the labels alone.
 *
 * @param[in]     _tree       the tree to map.
 * @param[in,out] _arena      the node arena for the new tree.
 * @param[in]     _transform  the mapping applied to hole values.
 * @param[in,out] _context    context forwarded to `_transform`; may be NULL.
 * @param[in,out] _values     the arena the new values are written into.
 * @return The root of the new tree, or NULL if an arena ran out or the mapping
 *         declined.
 */
struct dj_free*
d_free_map(
    const struct dj_free*  _tree,
    struct dj_free_arena*  _arena,
    fn_transformer         _transform,
    void*                  _context,
    struct dj_value_arena* _values
);

// 1.6.2
/**
 * @brief The Monad instance: replaces every hole with a subtree. This is
 *        substitution, and it is why templates and open documents reduce to
 *        this carrier - a template is a tree with holes, and filling it is
 *        exactly `bind`.
 *
 * @param[in]     _tree     the tree to substitute into.
 * @param[in,out] _arena    the node arena for the new tree.
 * @param[in]     _graft    the arrow producing a replacement subtree; returning
 *                          NULL leaves the hole standing.
 * @param[in,out] _context  context forwarded to `_graft`; may be NULL.
 * @return The root of the new tree, or NULL if the arena ran out.
 */
struct dj_free*
d_free_bind(
    const struct dj_free* _tree,
    struct dj_free_arena* _arena,
    fn_free_graft         _graft,
    void*                 _context
);

// 1.7    Free: traverse, the narrow tier 4 slice
//------------------------------------------------------------------------------
//   the applicative is fixed to the failure-shaped ones - `maybe` and `result`,
// the two the assessment scopes - because for those, collecting the effects is
// exactly "every visit must succeed". A general applicative would need the
// rebuilt tree to live inside the carrier, which is the (T, F) matrix the
// assessment says C should avoid.

// 1.7.1
/**
 * @brief The narrow slice of Traversable the parity assessment scopes: `T` is
 *        `free`, and the applicative is a failure-shaped one - `maybe` or
 *        `result`. Visits every hole in order, rebuilding the tree, and reports
 *        failure if any visit declines. This is deliberately NOT the general
 *        `traverse`. A general applicative would have to hold the rebuilt tree
 *        inside the carrier, which is the (T, F) matrix the assessment says C
 *        should avoid; the two applicatives the corpus needs collapse to "all
 *        visits must succeed", which is what this implements.
 *
 * @param[in]     _tree      the tree to traverse.
 * @param[in]     _visit     the effectful visit applied to each hole value; a
 *                           false result is the failure effect.
 * @param[in,out] _context   context forwarded to `_visit`; may be NULL.
 * @param[in,out] _arena     the node arena for the rebuilt tree.
 * @param[in,out] _values    the arena the visited values are written into.
 * @param[out]    _out_tree  receives the rebuilt tree on success; may be NULL.
 * @return `true` if every hole was visited successfully; `false` if any visit
 *         declined or an arena ran out.
 */
bool
d_free_traverse(
    const struct dj_free*  _tree,
    fn_transformer         _visit,
    void*                  _context,
    struct dj_free_arena*  _arena,
    struct dj_value_arena* _values,
    struct dj_free**       _out_tree
);

// 1.8    Cofree
//------------------------------------------------------------------------------
// 1.8.1
/**
 * @brief Builds a cofree node carrying a borrowed annotation, label and
 *        children.
 *
 * @param[in,out] _arena        the arena to allocate from.
 * @param[in]     _annotation   the value attached at this node; must outlive
 *                              the tree.
 * @param[in]     _label        the F's own data; may be NULL.
 * @param[in,out] _children     the sub-terms; may be NULL only if
 *                              `_child_count` is 0.
 * @param[in]     _child_count  how many sub-terms.
 * @return The new node, or NULL when the arena is exhausted.
 */
struct dj_cofree*
d_cofree_node(
    struct dj_cofree_arena* _arena,
    const void*             _annotation,
    const void*             _label,
    struct dj_cofree*       _children,
    size_t                  _child_count
);

// 1.8.2
/**
 * @brief The comonad counit: the annotation at the root. Total, because a
 *        cofree tree always has at least one node - which is the structural
 *        difference from `maybe`, where extraction can fail.
 *
 * @param[in] _tree  the tree to extract from; may be NULL.
 * @return The root's annotation, or NULL for a NULL tree.
 */
const void*
d_cofree_extract(
    const struct dj_cofree* _tree
);

// 1.8.3
/**
 * @brief Counts every node in a cofree tree.
 *
 * @param[in] _tree  the tree to measure; may be NULL.
 * @return The number of nodes.
 */
size_t
d_cofree_size(
    const struct dj_cofree* _tree
);

// 1.8.4
/**
 * @brief Measures a cofree tree's longest root-to-leaf path.
 *
 * @param[in] _tree  the tree to measure; may be NULL.
 * @return The depth, counting the root as 1.
 */
size_t
d_cofree_depth(
    const struct dj_cofree* _tree
);

// 1.8.5
/**
 * @brief The Foldable instance: pushes every node's annotation at a reducer in
 *        pre-order.
 *
 * @param[in]     _tree             the tree to drain.
 * @param[in]     _reducer          the reducer to fold into.
 * @param[in,out] _state            the reducing state.
 * @param[in]     _annotation_size  the width of an annotation.
 * @return The number of annotations delivered.
 */
size_t
d_cofree_drive(
    const struct dj_cofree*   _tree,
    const struct dj_reducer*  _reducer,
    struct dj_reducing_state* _state,
    size_t                    _annotation_size
);

// 1.9    Layout assertions (Layout law: one declaration, asserted in both)
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_free_arena,
                         capacity) == sizeof(void*),
                "dj_free_arena layout drift");
D_STATIC_ASSERT(offsetof(struct dj_cofree,
                         label) == sizeof(void*),
                "dj_cofree layout drift");

#endif  // RE_STD_HAS_INT64

D_EXTERN_C_END


#endif  // DJINTERP_C_FUNCTIONAL_FREE_H
