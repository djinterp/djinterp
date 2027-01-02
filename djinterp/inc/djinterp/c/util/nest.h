/*******************************************************************************
* djinterp [utility]                                                      nest.h
*
* Describing the shape of an n-ary node (where its payload sits, where its links
* sit, and what a link means) so that one walker serves every node type. Tier 0
* is compiled by both faces.
*
*   What this is, by analogy. kv.h describes where a datum sits inside a record
* and how to touch it without an alignment, aliasing or endian fault. This
* header does the same job one level up: it describes where a node's neighbours
* sit and how to turn the bytes at those offsets back into a node. The payload
* field is a `dj_kv_field`; a link is that field plus a kind.
*
*   A tree's shape is data. `dj_file_tree_node` keeps a parent pointer, a
* `struct dj_file_tree_node** children` and a `size_t count`. A classic n-ary
* node keeps first-child and next-sibling. An arena-backed node keeps two
* uint32_t indices. A memory-mapped node keeps two self-relative offsets, so a
* subtree may be written to disk and read back at a different address. Written
* by hand these are four walkers; here they are one walker and four descriptors.
*
*   The first axis is the payload, inline or indirect. An inline payload is the
* bytes at the field; an indirect one is the bytes the pointer at the field
* leads to. A node may also have no payload at all, which is a pure-topology
* node and is spelled with a zero-width field.
*
*   The second is how a link is kept: five kinds, in D_NEST_KIND_*. A pointer
* link is a node address. An index link is a subscript into an arena. An offset
* link is a byte displacement from the arena's base; a self-offset link is a
* displacement from the node itself, the one form that survives being relocated
* without the arena. A resolver link is computed by a function.
*
*   The third is where a link sits. Every link carries its own offset, so the
* payload and the links may sit anywhere in the node and in any order. Nothing
* here assumes that a member leads.
*
*   Sentinels are the part that bites. A pointer link is absent when NULL. An
* offset or self-offset link is absent when zero, because a node cannot be its
* own neighbour and zero is therefore free; without that convention a zeroed
* node points at itself and the first walk never terminates. An index link is
* absent when zero by default, matching D_TEST_NO_CALLABLE and D_TEST_NO_KEY, or
* when all-ones if the descriptor sets D_NEST_FLAG_INDEX_SENTINEL_MAX: the two
* conventions both exist in the wild and neither can be inferred from a width.
*
*   What is not checked is that the graph is a tree. Nothing here detects a
* cycle. A sibling chain that loops walks forever, exactly as a hand-written
* walker would, so the view carries `walk_limit` and every chain walk honours
* it. Zero means unbounded, and is the right setting only for a structure whose
* acyclicity is an invariant maintained elsewhere.
*
*   A known duplication, named rather than hidden. D_NEST_FLAG_PAYLOAD_INDIRECT
* and lookup.h's D_LOOKUP_FLAG_KEY_IS_POINTER are the same bit of information:
* whether a field holds the datum, or a pointer to it. That is a property of the
* field, not of the search or of the walk, so it belongs in kv.h, with both
* consumers deferring to it.
*
* HOW TO USE
* ----------
*   Describe the node once, as a static const; bind the description to the
* nodes; walk. For a node that keeps an array of pointers to its children:
*
*     struct node
*     {
*         void*         data;
*         struct node*  parent;
*         struct node** children;
*         size_t        count;
*     };
*
*     static const struct dj_nest_desc shape =
*         D_NEST_DESC_CHILD_ARRAY(struct node, data, 0, parent, children, count,
*                                 struct node*, D_NEST_KIND_POINTER,
*                                 D_NEST_FLAG_ARRAY_INDIRECT);
*
*     struct dj_nest_view view = d_nest_view_make(&shape, NULL, 0, 0, 0);
*
*     D_NEST_FOR_EACH_CHILD(&view, root, i, child)
*     {
*         ...
*     }
*
*   `i` is a `size_t` and `child` a `const void*`, both declared before the
* loop. D_NEST_DESC_CHILD_SIBLING describes the first-child, next-sibling shape,
* and the same loop walks it.
*
* OPTIONS
* -------
*   A view's `walk_limit` bounds every chain walk; zero leaves it to the arena's
* count, or unbounded where the view knows none. A descriptor's flags,
* D_NEST_FLAG_*, say how its payload, its indices and its child array are kept.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/nest.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.05
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LINK KINDS, SLOTS AND FLAGS
    ---------------------------
    1.  Link kinds
         1.  D_NEST_KIND_NONE
         2.  D_NEST_KIND_POINTER
         3.  D_NEST_KIND_INDEX
         4.  D_NEST_KIND_OFFSET
         5.  D_NEST_KIND_SELF_OFFSET
         6.  D_NEST_KIND_RESOLVER
         7.  D_NEST_KIND_COUNT
    2.  Slots
         1.  D_NEST_SLOT_PARENT
         2.  D_NEST_SLOT_FIRST_CHILD
         3.  D_NEST_SLOT_LAST_CHILD
         4.  D_NEST_SLOT_NEXT_SIBLING
         5.  D_NEST_SLOT_PREV_SIBLING
         6.  D_NEST_SLOT_COUNT
    3.  Flags
         1.  D_NEST_FLAG_NONE
         2.  D_NEST_FLAG_PAYLOAD_INDIRECT
         3.  D_NEST_FLAG_INDEX_SENTINEL_MAX
         4.  D_NEST_FLAG_ARRAY_INDIRECT
         5.  D_NEST_FLAG_MASK
    4.  The resolver
         1.  fn_nest_resolve
2.  THE LINK DESCRIPTOR
    -------------------
    1.  The link and its initializers
         1.  dj_nest_link
         2.  D_NEST_LINK_INIT
         3.  D_NEST_LINK_OF
         4.  D_NEST_LINK_OF_SIGNED
    2.  Making and asking
         1.  d_nest_link_make
         2.  d_nest_link_is_present
3.  THE NODE DESCRIPTOR
    -------------------
    1.  The child array
         1.  dj_nest_children
         2.  D_NEST_CHILDREN_INIT
    2.  The descriptor and its initializers
         1.  dj_nest_desc
         2.  D_NEST_DESC_INIT
         3.  D_NEST_DESC_CHILD_SIBLING
         4.  D_NEST_DESC_CHILD_ARRAY
    3.  Asking a descriptor
         1.  d_nest_desc_link
         2.  d_nest_desc_has_children_array
4.  THE BOUND VIEW
    --------------
    1.  The view and its initializer
         1.  dj_nest_view
         2.  D_NEST_VIEW_INIT
    2.  Making and asking
         1.  d_nest_view_make
         2.  d_nest_view_is_valid
         3.  d_nest_walk_limit
5.  LINK RESOLUTION
    ---------------
    1.  From the bytes to a node
         1.  d_nest_arena_at
         2.  d_internal_nest_index_sentinel
         3.  d_internal_nest_resolve_kind
         4.  d_nest_resolve
    2.  Neighbours
         1.  d_nest_parent
         2.  d_nest_first_child
         3.  d_nest_next_sibling
         4.  d_nest_prev_sibling
         5.  d_nest_is_root
6.  PAYLOAD ACCESS
    --------------
    1.  Where it is, and its bytes
         1.  d_nest_payload
         2.  d_nest_payload_size
         3.  d_nest_payload_read
7.  CHILDREN
    --------
    1.  Counting and reaching
         1.  d_nest_child_count
         2.  d_nest_child_at
         3.  d_nest_is_leaf
    2.  Walking
         1.  D_NEST_FOR_EACH_CHILD
         2.  D_NEST_FOR_EACH_SIBLING_CHILD
         3.  D_NEST_FOR_EACH_ANCESTOR
8.  LAYOUT ASSERTIONS
    -----------------
*/

#ifndef DJINTERP_C_UTIL_NEST_H
#define DJINTERP_C_UTIL_NEST_H 1

// std
#include <stddef.h>  // offsetof, size_t, NULL
#include <string.h>  // memcpy
// djinterp
#include "../djinterp.h"  // framework root
#include "../meta/kv.h"   // dj_kv_field, d_kv_load_unsigned, d_kv_at_const
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // int64_t, uint16_t, uint32_t,
                                                // uint64_t, UINT32_MAX


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  LINK KINDS, SLOTS AND FLAGS
//==============================================================================

// 1.1    Link kinds
//------------------------------------------------------------------------------
// 1.1.1
// D_NEST_KIND_NONE
//   constant: the slot does not exist on this node type. Resolving it always
// yields NULL, which is how a node without a parent pointer is described rather
// than special-cased.
#define D_NEST_KIND_NONE                ((uint16_t)0u)

// 1.1.2
// D_NEST_KIND_POINTER
//   constant: the field holds the neighbour's address. Absent when NULL.
#define D_NEST_KIND_POINTER             ((uint16_t)1u)

// 1.1.3
// D_NEST_KIND_INDEX
//   constant: the field holds an unsigned subscript into the view's arena.
// Absent at the sentinel: zero, or all-ones under
// D_NEST_FLAG_INDEX_SENTINEL_MAX.
#define D_NEST_KIND_INDEX               ((uint16_t)2u)

// 1.1.4
// D_NEST_KIND_OFFSET
//   constant: the field holds a signed byte displacement from the arena's base.
// Absent at zero, and where it leads out of an arena whose count the view
// knows. Survives the arena being relocated; does not survive one node being
// copied out of it.
#define D_NEST_KIND_OFFSET              ((uint16_t)3u)

// 1.1.5
// D_NEST_KIND_SELF_OFFSET
//   constant: the field holds a signed byte displacement from the node itself.
// Absent at zero. The only kind that survives a subtree being written to disk
// and read back at a different address, which is why a mapped tree uses it and
// pays the extra add on every step.
#define D_NEST_KIND_SELF_OFFSET         ((uint16_t)4u)

// 1.1.6
// D_NEST_KIND_RESOLVER
//   constant: the neighbour is computed. The function comes from the node's own
// field when the link has a non-zero width, and from the view otherwise: one
// kind, two sources, told apart by whether there is a field to read.
#define D_NEST_KIND_RESOLVER            ((uint16_t)5u)

// 1.1.7
// D_NEST_KIND_COUNT
//   constant: one past the last defined kind. A descriptor carrying anything at
// or above this is malformed and resolves to NULL.
#define D_NEST_KIND_COUNT               ((uint16_t)6u)

// 1.2    Slots
//------------------------------------------------------------------------------
// 1.2.1
// D_NEST_SLOT_PARENT
//   constant: the upward link. Absent on a root and on any node type that does
// not keep one.
#define D_NEST_SLOT_PARENT              ((uint32_t)0u)

// 1.2.2
// D_NEST_SLOT_FIRST_CHILD
//   constant: the first child, in the child/sibling shape.
#define D_NEST_SLOT_FIRST_CHILD         ((uint32_t)1u)

// 1.2.3
// D_NEST_SLOT_LAST_CHILD
//   constant: the last child, kept by node types that append in constant time.
// Optional; absent means "walk from first".
#define D_NEST_SLOT_LAST_CHILD          ((uint32_t)2u)

// 1.2.4
// D_NEST_SLOT_NEXT_SIBLING
//   constant: the next sibling, in the child/sibling shape.
#define D_NEST_SLOT_NEXT_SIBLING        ((uint32_t)3u)

// 1.2.5
// D_NEST_SLOT_PREV_SIBLING
//   constant: the previous sibling. Optional; its presence is what makes a
// sibling chain doubly linked.
#define D_NEST_SLOT_PREV_SIBLING        ((uint32_t)4u)

// 1.2.6
// D_NEST_SLOT_COUNT
//   constant: the number of slots a descriptor carries.
#define D_NEST_SLOT_COUNT               ((uint32_t)5u)

// 1.3    Flags
//------------------------------------------------------------------------------
// 1.3.1
// D_NEST_FLAG_NONE
//   constant: no flags.
#define D_NEST_FLAG_NONE                ((uint16_t)0u)

// 1.3.2
// D_NEST_FLAG_PAYLOAD_INDIRECT
//   constant: the payload field holds a pointer to the payload rather than the
// payload itself: `void* user_data`, not `char data[32]`.
#define D_NEST_FLAG_PAYLOAD_INDIRECT    ((uint16_t)(1u << 0))

// 1.3.3
// D_NEST_FLAG_INDEX_SENTINEL_MAX
//   constant: an index link is absent at the all-ones value for its width
// rather than at zero. Set this for a zero-based arena; leave it clear for a
// one-based arena with index zero reserved.
#define D_NEST_FLAG_INDEX_SENTINEL_MAX  ((uint16_t)(1u << 1))

// 1.3.4
// D_NEST_FLAG_ARRAY_INDIRECT
//   constant: the child array field holds a pointer to the array rather than
// the array itself: `struct node** children`, not `struct node* kids[8]`.
#define D_NEST_FLAG_ARRAY_INDIRECT      ((uint16_t)(1u << 2))

// 1.3.5
// D_NEST_FLAG_MASK
//   constant: every flag this version defines. Bits outside are reserved and
// written zero.
#define D_NEST_FLAG_MASK                ((uint16_t)0x0007u)

// 1.4    The resolver
//------------------------------------------------------------------------------
// 1.4.1
// fn_nest_resolve
//   type: a computed link. Returns the neighbour at `_slot` of `_node`, or NULL
// when there is none.
//   A function pointer cannot portably be carried in a void*, because
// conversion between object and function pointer types is not guaranteed by
// either standard, so a resolver stored in a node is read into this type and
// never through kv.h's pointer load.
typedef const void* (*fn_nest_resolve)(
    const void* _node,
    uint32_t    _slot,
    void*       _context
);


//==============================================================================
// 2.  THE LINK DESCRIPTOR
//==============================================================================

// 2.1    The link and its initializers
//------------------------------------------------------------------------------
// 2.1.1
// dj_nest_link
//   struct: one neighbour slot: where it sits, how wide it is, and what the
// bytes mean.
struct dj_nest_link
{
    struct dj_kv_field field;  // where the link sits within the node
    uint16_t           kind;   // D_NEST_KIND_*
    uint16_t           pad;    // reserved; written zero
};

// 2.1.2
// D_NEST_LINK_INIT
//   macro: the absent slot. A descriptor built from this and never touched
// describes a node with no neighbours, which resolves cleanly rather than
// faulting.
#define D_NEST_LINK_INIT    { D_KV_FIELD_INIT, D_NEST_KIND_NONE, 0u }

// 2.1.3
// D_NEST_LINK_OF
//   macro: a link from a member of a standard-layout node. The offset comes
// from offsetof and the width from sizeof, so a node whose links sit after a
// padded payload is walked correctly without the caller computing anything.
#define D_NEST_LINK_OF(record, member, kind)                                   \
{                                                                              \
    D_KV_FIELD_OF(record, member, uint32_t, 0), (uint16_t)(kind), 0u           \
}

// 2.1.4
// D_NEST_LINK_OF_SIGNED
//   macro: the same for an offset link, whose field is a signed displacement
// and must be sign-extended on the way out of a narrow slot.
#define D_NEST_LINK_OF_SIGNED(record, member, kind)                            \
{                                                                              \
    D_KV_FIELD_OF_SIGNED(record, member, uint32_t, 0), (uint16_t)(kind), 0u    \
}

// 2.2    Making and asking
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Makes a link from loose parts, for a node layout discovered at run
 * time rather than declared in a struct.
 *
 * @param[in] _offset     the field's offset within the node, in bytes.
 * @param[in] _size       the field's width, in bytes; 0 for a resolver the view
 *                        supplies.
 * @param[in] _kind       D_NEST_KIND_*.
 * @param[in] _is_signed  whether the field holds a signed displacement.
 * @return the link, or an absent one when `_kind` is none this version defines.
 */
D_NODISCARD D_INLINE
struct dj_nest_link
d_nest_link_make(
    uint32_t _offset,
    uint32_t _size,
    uint16_t _kind,
    bool     _is_signed
)
{
    struct dj_nest_link link = D_NEST_LINK_INIT;

    // a kind this version does not define describes nothing
    if (_kind >= D_NEST_KIND_COUNT)
    {
        return link;
    }

    link.field = d_kv_field_make(_offset,
                                 _size,
                                 (dj_type_info16)0,
                                 _is_signed ? D_KV_FLAG_SIGNED
                                            : D_KV_FLAG_NONE);
    link.kind  = _kind;

    return link;
}

// 2.2.2
/**
 * @brief Whether the slot exists on this node type at all.
 *
 * @note A resolver link with no field is still present, because the view
 *       supplies the function.
 *
 * @param[in] _link  the link, or NULL.
 * @return `true` if the slot exists.
 */
D_NODISCARD D_INLINE
bool
d_nest_link_is_present(
    const struct dj_nest_link* _link
)
{
    // an absent kind is absent whatever its field says
    if ( (!_link)                           ||
         (_link->kind == D_NEST_KIND_NONE)  ||
         (_link->kind >= D_NEST_KIND_COUNT) )
    {
        return false;
    }

    // a resolver needs no field of its own
    if (_link->kind == D_NEST_KIND_RESOLVER)
    {
        return true;
    }

    return !d_kv_field_is_empty(&_link->field);
}


//==============================================================================
// 3.  THE NODE DESCRIPTOR
//==============================================================================

// 3.1    The child array
//------------------------------------------------------------------------------
// 3.1.1
// dj_nest_children
//   struct: the child-array shape, an array of links and a count beside it:
// `dj_file_tree_node`'s { children, count } pair, described rather than walked
// by hand.
//   A zero-width `array` means the node has no child array, which is how the
// child/sibling shape is spelled: it reaches its children through
// D_NEST_SLOT_FIRST_CHILD instead.
struct dj_nest_children
{
    struct dj_kv_field array;   // the array member, or the pointer to it
    struct dj_kv_field count;   // where the child count sits
    uint32_t           stride;  // bytes between consecutive array slots
    uint16_t           kind;    // D_NEST_KIND_* for one array slot
    uint16_t           flags;   // D_NEST_FLAG_ARRAY_INDIRECT
};

// 3.1.2
// D_NEST_CHILDREN_INIT
//   macro: no child array.
#define D_NEST_CHILDREN_INIT                                                   \
{                                                                              \
    D_KV_FIELD_INIT, D_KV_FIELD_INIT, 0u, D_NEST_KIND_NONE, D_NEST_FLAG_NONE   \
}

// 3.2    The descriptor and its initializers
//------------------------------------------------------------------------------
// 3.2.1
// dj_nest_desc
//   struct: the complete shape of one node type. It is pure layout, with no
// pointer, no arena and no runtime state, so it is a static const per node type
// and the compiler folds every walk through it.
//   `node_size` is the node's sizeof and doubles as the per-node capacity
// handed to kv.h, so a link field that would read past the end of a node is
// refused by the same bounds check that guards every other read.
struct dj_nest_desc
{
    uint32_t                node_size;                 // sizeof(node)
    uint16_t                flags;                     // D_NEST_FLAG_*
    uint16_t                pad;                       // reserved; written zero
    struct dj_kv_field      payload;                   // where the payload sits
    struct dj_nest_link     links[D_NEST_SLOT_COUNT];
    struct dj_nest_children children;
};

// 3.2.2
// D_NEST_DESC_INIT
//   macro: a node with a size and nothing else: no payload, no links, no
// children. Every accessor against it answers cleanly.
#define D_NEST_DESC_INIT(record)                                               \
{                                                                              \
    (uint32_t)sizeof(record), D_NEST_FLAG_NONE, 0u, D_KV_FIELD_INIT,           \
    { D_NEST_LINK_INIT, D_NEST_LINK_INIT, D_NEST_LINK_INIT,                    \
      D_NEST_LINK_INIT, D_NEST_LINK_INIT },                                    \
    D_NEST_CHILDREN_INIT                                                       \
}

// 3.2.3
// D_NEST_DESC_CHILD_SIBLING
//   macro: the classic n-ary shape, one first-child link and one next-sibling
// link: arbitrary arity at two links a node.
#define D_NEST_DESC_CHILD_SIBLING(record, payload_member, payload_info,        \
                                  parent_member, first_child_member,           \
                                  next_sibling_member, kind, node_flags)       \
{                                                                              \
    (uint32_t)sizeof(record),                                                  \
    (uint16_t)((node_flags) & D_NEST_FLAG_MASK), 0u,                           \
    D_KV_FIELD_OF(record, payload_member, uint32_t, payload_info),             \
    { D_NEST_LINK_OF(record, parent_member, kind),                             \
      D_NEST_LINK_OF(record, first_child_member, kind),                        \
      D_NEST_LINK_INIT,                                                        \
      D_NEST_LINK_OF(record, next_sibling_member, kind),                       \
      D_NEST_LINK_INIT },                                                      \
    D_NEST_CHILDREN_INIT                                                       \
}

// 3.2.4
// D_NEST_DESC_CHILD_ARRAY
//   macro: the array shape, a contiguous run of child links and a count. This
// is `dj_file_tree_node`; `array_member` is the `struct node** children` and
// `count_member` is the `size_t count` beside it, so `node_flags` will normally
// carry D_NEST_FLAG_ARRAY_INDIRECT.
#define D_NEST_DESC_CHILD_ARRAY(record, payload_member, payload_info,          \
                                parent_member, array_member, count_member,     \
                                slot_type, kind, node_flags)                   \
{                                                                              \
    (uint32_t)sizeof(record),                                                  \
    (uint16_t)((node_flags) & D_NEST_FLAG_MASK), 0u,                           \
    D_KV_FIELD_OF(record, payload_member, uint32_t, payload_info),             \
    { D_NEST_LINK_OF(record, parent_member, kind),                             \
      D_NEST_LINK_INIT, D_NEST_LINK_INIT,                                      \
      D_NEST_LINK_INIT, D_NEST_LINK_INIT },                                    \
    { D_KV_FIELD_OF(record, array_member, uint32_t, 0),                        \
      D_KV_FIELD_OF(record, count_member, uint32_t, 0),                        \
      (uint32_t)sizeof(slot_type), (uint16_t)(kind),                           \
      (uint16_t)((node_flags) & D_NEST_FLAG_ARRAY_INDIRECT) }                  \
}

// 3.3    Asking a descriptor
//------------------------------------------------------------------------------
// 3.3.1
/**
 * @brief The link that describes one slot.
 *
 * @param[in] _desc  the descriptor, or NULL.
 * @param[in] _slot  D_NEST_SLOT_*.
 * @return the link, or NULL when `_desc` is NULL or the slot is out of range.
 */
D_NODISCARD D_INLINE
const struct dj_nest_link*
d_nest_desc_link(
    const struct dj_nest_desc* _desc,
    uint32_t                   _slot
)
{
    // a slot this version does not define describes nothing
    if ( (!_desc) ||
         (_slot >= D_NEST_SLOT_COUNT) )
    {
        return NULL;
    }

    return &_desc->links[_slot];
}

// 3.3.2
/**
 * @brief Whether the node reaches its children through an array rather than
 * through a sibling chain.
 *
 * @param[in] _desc  the descriptor, or NULL.
 * @return `true` if the node keeps a child array.
 */
D_NODISCARD D_INLINE
bool
d_nest_desc_has_children_array(
    const struct dj_nest_desc* _desc
)
{
    return ( (_desc != NULL)                                 &&
             (!d_kv_field_is_empty(&_desc->children.array))  &&
             (_desc->children.stride != 0u) );
}


//==============================================================================
// 4.  THE BOUND VIEW
//==============================================================================
//   The descriptor says what a node looks like. The view says where the nodes
// are. They are separate because the first is a compile-time constant per node
// type and the second is runtime state, and merging them would make every
// descriptor un-const.

// 4.1    The view and its initializer
//------------------------------------------------------------------------------
// 4.1.1
// dj_nest_view
//   struct: a descriptor bound to an arena and a resolver context. The arena is
// borrowed and is only consulted by index and offset links; a pointer-linked
// tree leaves it NULL.
struct dj_nest_view
{
    const struct dj_nest_desc* desc;          // borrowed layout
    const void*                arena;         // base for INDEX / OFFSET links
    void*                      context;       // handed to a resolver
    fn_nest_resolve            resolve;       // view-level resolver, or NULL
    size_t                     arena_count;   // nodes in the arena; 0 unknown
    size_t                     walk_limit;    // max chain steps; 0 unbounded
    uint32_t                   arena_stride;  // bytes per arena node
    uint16_t                   flags;         // reserved; written zero
    uint16_t                   pad;           // reserved; written zero
};

// 4.1.2
// D_NEST_VIEW_INIT
//   macro: an unbound view. Every accessor against it answers NULL or zero.
#define D_NEST_VIEW_INIT                                                       \
{                                                                              \
    NULL, NULL, NULL, NULL, 0u, 0u, 0u, 0u, 0u                                 \
}

// 4.2    Making and asking
//------------------------------------------------------------------------------
// 4.2.1
/**
 * @brief Binds a descriptor to an arena.
 *
 * @note The arena's stride defaults to the node's size, and differs only when
 *       the nodes are embedded in something larger.
 *
 * @param[in] _desc          the descriptor, which the view borrows.
 * @param[in] _arena         the base that index and offset links are measured
 *                           from, borrowed; NULL for a pointer-linked
 *                           structure.
 * @param[in] _arena_count   how many nodes the arena holds; 0 when unknown.
 * @param[in] _arena_stride  bytes per arena node; 0 for the node's size.
 * @param[in] _walk_limit    the most steps a chain walk takes; 0 for the
 *                           arena's count.
 * @return the view, or an unbound one when `_desc` is NULL or has no node size.
 */
D_NODISCARD D_INLINE
struct dj_nest_view
d_nest_view_make(
    const struct dj_nest_desc* _desc,
    const void*                _arena,
    size_t                     _arena_count,
    uint32_t                   _arena_stride,
    size_t                     _walk_limit
)
{
    struct dj_nest_view view = D_NEST_VIEW_INIT;

    // a view without a layout describes nothing
    if ( (!_desc) ||
         (_desc->node_size == 0u) )
    {
        return view;
    }

    view.desc         = _desc;
    view.arena        = _arena;
    view.arena_count  = _arena_count;
    view.arena_stride = (_arena_stride != 0u) ? _arena_stride
                                              : _desc->node_size;
    view.walk_limit   = _walk_limit;

    return view;
}

// 4.2.2
/**
 * @brief Whether the view carries a layout it can walk.
 *
 * @param[in] _view  the view, or NULL.
 * @return `true` if the view is bound to a descriptor with a node size.
 */
D_NODISCARD D_INLINE
bool
d_nest_view_is_valid(
    const struct dj_nest_view* _view
)
{
    return ( (_view != NULL)        &&
             (_view->desc != NULL)  &&
             (_view->desc->node_size != 0u) );
}

// 4.2.3
/**
 * @brief The step budget for a chain walk: the view's own limit if it set one,
 * else the arena's count if it knows one.
 *
 * @note A chain that loops is not detected, only bounded. Acyclicity is the
 *       structure's invariant, and a walker that verified it would cost a
 *       visited set on every traversal.
 *
 * @param[in] _view  the view.
 * @return the budget in steps; 0 for unbounded, and for an unbound view.
 */
D_NODISCARD D_INLINE
size_t
d_nest_walk_limit(
    const struct dj_nest_view* _view
)
{
    // an unbound view walks nothing, so any budget serves
    if (!d_nest_view_is_valid(_view))
    {
        return 0u;
    }

    // an explicit budget wins over an inferred one
    if (_view->walk_limit != 0u)
    {
        return _view->walk_limit;
    }

    return _view->arena_count;
}


//==============================================================================
// 5.  LINK RESOLUTION
//==============================================================================

// 5.1    From the bytes to a node
//------------------------------------------------------------------------------
// 5.1.1
/**
 * @brief The arena node at an index, bounded by `arena_count` when the view
 * knows one.
 *
 * @param[in] _view   the view.
 * @param[in] _index  the subscript, from 0.
 * @return the node, or NULL when the index is out of range or the view has no
 *         arena, which is what a pointer-linked structure gets if it is handed
 *         an index link by mistake.
 */
D_NODISCARD D_INLINE
const void*
d_nest_arena_at(
    const struct dj_nest_view* _view,
    uint64_t                   _index
)
{
    // an index means nothing without an arena to subscript
    if ( (!d_nest_view_is_valid(_view))  ||
         (!_view->arena)                 ||
         (_view->arena_stride == 0u) )
    {
        return NULL;
    }

    // refuse an index past the end when the extent is known
    if ( (_view->arena_count != 0u) &&
         (_index >= (uint64_t)_view->arena_count) )
    {
        return NULL;
    }

    return (const void*)(((const unsigned char*)_view->arena) +
                         (size_t)(_index * (uint64_t)_view->arena_stride));
}

// 5.1.2
/**
 * @brief The index value that means "no neighbour" for a slot of this width,
 * under the descriptor's convention.
 *
 * @note The all-ones sentinel is computed from the field's width, not from the
 *       carrier's: a uint16_t slot is absent at 0xFFFF, and comparing it
 *       against UINT64_MAX would never match. The eight-byte case is separate
 *       because shifting by the full width of the carrier is undefined.
 *
 * @param[in] _size   the slot's width, in bytes.
 * @param[in] _flags  the descriptor's flags.
 * @return the sentinel.
 */
D_NODISCARD D_INLINE
uint64_t
d_internal_nest_index_sentinel(
    uint32_t _size,
    uint16_t _flags
)
{
    // the zero convention does not depend on the width
    if ((_flags & D_NEST_FLAG_INDEX_SENTINEL_MAX) == 0u)
    {
        return 0u;
    }

    // a full-width slot's all-ones value cannot be reached by shifting
    if (_size >= 8u)
    {
        return ~(uint64_t)0;
    }

    return ((((uint64_t)1) << (_size * 8u)) - 1u);
}

// 5.1.3
/**
 * @brief Turns the bytes of one link field into a neighbour's address.
 *
 * @note The switch on the kind is the whole module; everything else is
 *       bookkeeping around it.
 * @note `_base` and `_node` are one for an ordinary slot, and for a child array
 *       the node holds. For an array the node points to, the link's bytes are
 *       read from the array, and what they mean is still the node's: a self
 *       offset is measured from it, and a resolver is asked about it.
 * @note `_capacity` bounds the block the link sits in, which is the node for an
 *       ordinary slot and the child array for an array slot. Passing the node's
 *       size for an array that lives elsewhere would refuse every child past
 *       the node's own width.
 *
 * @param[in] _view      the view.
 * @param[in] _node      the node whose link it is.
 * @param[in] _base      the block the link sits in.
 * @param[in] _capacity  the block's size, in bytes.
 * @param[in] _link      the link.
 * @param[in] _slot      D_NEST_SLOT_*, handed to a resolver.
 * @return the neighbour, or NULL when there is none.
 */
D_NODISCARD D_INLINE
const void*
d_internal_nest_resolve_kind(
    const struct dj_nest_view* _view,
    const void*                _node,
    const void*                _base,
    uint32_t                   _capacity,
    const struct dj_nest_link* _link,
    uint32_t                   _slot
)
{
    // a resolver reads its function from the node, or from the view when the
    // node keeps none
    if (_link->kind == D_NEST_KIND_RESOLVER)
    {
        fn_nest_resolve resolver = _view->resolve;

        if (!d_kv_field_is_empty(&_link->field))
        {
            // a function pointer is not an object pointer: kv.h's pointer load
            // returns void*, and converting that to a function type is not
            // guaranteed by either standard, so the bytes are copied straight
            // into the function pointer type instead
            if (!d_kv_fits(_link->field.offset,
                           (uint32_t)sizeof(fn_nest_resolve),
                           _capacity))
            {
                return NULL;
            }

            memcpy(&resolver,
                   ((const unsigned char*)_base) + _link->field.offset,
                   sizeof(fn_nest_resolve));
        }

        if (!resolver)
        {
            return NULL;
        }

        return resolver(_node, _slot, _view->context);
    }

    // a pointer link is the neighbour's address outright
    if (_link->kind == D_NEST_KIND_POINTER)
    {
        return d_kv_load_pointer(_base, _link->field.offset, _capacity);
    }

    // an index link subscripts the arena, absent at its sentinel
    if (_link->kind == D_NEST_KIND_INDEX)
    {
        uint64_t index = d_kv_load_unsigned(_base,
                                            _link->field.offset,
                                            _link->field.size,
                                            _capacity);

        if (index == d_internal_nest_index_sentinel(_link->field.size,
                                                    _view->desc->flags))
        {
            return NULL;
        }

        return d_nest_arena_at(_view, index);
    }

    // what is left is a displacement, whose width may be narrower than its
    // carrier's
    int64_t displacement = d_kv_load_signed(_base,
                                            _link->field.offset,
                                            _link->field.size,
                                            _capacity);

    // zero is the absent displacement, because no node is its own neighbour
    if (displacement == 0)
    {
        return NULL;
    }

    // a self-relative displacement is measured from the node
    if (_link->kind == D_NEST_KIND_SELF_OFFSET)
    {
        return (const void*)(((const unsigned char*)_node) + displacement);
    }

    // an arena-relative displacement needs an arena to measure from
    if (!_view->arena)
    {
        return NULL;
    }

    // refuse a displacement out of the arena when the extent is known
    if ( (_view->arena_count != 0u) &&
         ( (displacement < 0) ||
           ((uint64_t)displacement >=
                ((uint64_t)_view->arena_count *
                 (uint64_t)_view->arena_stride)) ) )
    {
        return NULL;
    }

    return (const void*)(((const unsigned char*)_view->arena) +
                         displacement);
}

// 5.1.4
/**
 * @brief The neighbour at one slot of a node. Every accessor below is written
 * in terms of it.
 *
 * @param[in] _view  the view.
 * @param[in] _node  the node, or NULL.
 * @param[in] _slot  D_NEST_SLOT_*.
 * @return the neighbour, or NULL when there is none.
 */
D_NODISCARD D_INLINE
const void*
d_nest_resolve(
    const struct dj_nest_view* _view,
    const void*                _node,
    uint32_t                   _slot
)
{
    // an unbound view or an absent node has no neighbours
    if ( (!d_nest_view_is_valid(_view)) ||
         (!_node) )
    {
        return NULL;
    }

    const struct dj_nest_link* link = d_nest_desc_link(_view->desc,
                                                       _slot);

    // a slot this node type does not keep resolves cleanly to nothing
    if (!d_nest_link_is_present(link))
    {
        return NULL;
    }

    return d_internal_nest_resolve_kind(_view,
                                        _node,
                                        _node,
                                        _view->desc->node_size,
                                        link,
                                        _slot);
}

// 5.2    Neighbours
//------------------------------------------------------------------------------
// 5.2.1
/**
 * @brief The node's parent.
 *
 * @param[in] _view  the view.
 * @param[in] _node  the node, or NULL.
 * @return the parent, or NULL for a root or a node type that keeps no upward
 *         link.
 */
D_NODISCARD D_INLINE
const void*
d_nest_parent(
    const struct dj_nest_view* _view,
    const void*                _node
)
{
    return d_nest_resolve(_view, _node, D_NEST_SLOT_PARENT);
}

// 5.2.2
/**
 * @brief The node's first child, in the sibling shape.
 *
 * @param[in] _view  the view.
 * @param[in] _node  the node, or NULL.
 * @return the first child, or NULL when there is none.
 */
D_NODISCARD D_INLINE
const void*
d_nest_first_child(
    const struct dj_nest_view* _view,
    const void*                _node
)
{
    return d_nest_resolve(_view, _node, D_NEST_SLOT_FIRST_CHILD);
}

// 5.2.3
/**
 * @brief The next node in the sibling chain.
 *
 * @param[in] _view  the view.
 * @param[in] _node  the node, or NULL.
 * @return the next sibling, or NULL at the end of the chain.
 */
D_NODISCARD D_INLINE
const void*
d_nest_next_sibling(
    const struct dj_nest_view* _view,
    const void*                _node
)
{
    return d_nest_resolve(_view, _node, D_NEST_SLOT_NEXT_SIBLING);
}

// 5.2.4
/**
 * @brief The previous node in the sibling chain, on a doubly linked one.
 *
 * @param[in] _view  the view.
 * @param[in] _node  the node, or NULL.
 * @return the previous sibling, or NULL at the start of the chain and on a
 *         chain that is singly linked.
 */
D_NODISCARD D_INLINE
const void*
d_nest_prev_sibling(
    const struct dj_nest_view* _view,
    const void*                _node
)
{
    return d_nest_resolve(_view, _node, D_NEST_SLOT_PREV_SIBLING);
}

// 5.2.5
/**
 * @brief Whether the node has no parent.
 *
 * @note A node type that keeps no parent link reports every node as a root,
 *       which is accurate: it cannot tell.
 *
 * @param[in] _view  the view.
 * @param[in] _node  the node, or NULL.
 * @return `true` if no parent is found.
 */
D_NODISCARD D_INLINE
bool
d_nest_is_root(
    const struct dj_nest_view* _view,
    const void*                _node
)
{
    return (d_nest_parent(_view, _node) == NULL);
}


//==============================================================================
// 6.  PAYLOAD ACCESS
//==============================================================================

// 6.1    Where it is, and its bytes
//------------------------------------------------------------------------------
// 6.1.1
/**
 * @brief The address of the node's payload, honouring
 * D_NEST_FLAG_PAYLOAD_INDIRECT.
 *
 * @note An inline payload is the bytes at the field; an indirect one is what
 *       the pointer at the field leads to.
 *
 * @param[in] _view  the view.
 * @param[in] _node  the node, or NULL.
 * @return the payload, or NULL when the node type has none.
 */
D_NODISCARD D_INLINE
const void*
d_nest_payload(
    const struct dj_nest_view* _view,
    const void*                _node
)
{
    // a node with no payload field is pure topology
    if ( (!d_nest_view_is_valid(_view))  ||
         (!_node)                        ||
         (d_kv_field_is_empty(&_view->desc->payload)) )
    {
        return NULL;
    }

    // an indirect payload is a pointer stored in the node; load it, do not
    // cast the node
    if ((_view->desc->flags & D_NEST_FLAG_PAYLOAD_INDIRECT) != 0u)
    {
        return d_kv_load_pointer(_node,
                                 _view->desc->payload.offset,
                                 _view->desc->node_size);
    }

    return d_kv_at_const(_node, _view->desc->payload.offset);
}

// 6.1.2
/**
 * @brief The payload's declared width.
 *
 * @note For an indirect payload this is the width the descriptor declares,
 *       which it cannot verify and the caller must have got right.
 *
 * @param[in] _view  the view.
 * @return the width in bytes; 0 for an unbound view or a node type with no
 *         payload.
 */
D_NODISCARD D_INLINE
uint32_t
d_nest_payload_size(
    const struct dj_nest_view* _view
)
{
    // an unbound view carries no payload width
    if (!d_nest_view_is_valid(_view))
    {
        return 0u;
    }

    return _view->desc->payload.size;
}

// 6.1.3
/**
 * @brief Copies an inline payload out.
 *
 * @note An indirect payload is refused, because the node's capacity does not
 *       bound bytes that live somewhere else, and copying them under it would
 *       be a bounds check that checks nothing.
 *
 * @param[in]  _view      the view.
 * @param[in]  _node      the node, or NULL.
 * @param[out] _out       receives the payload.
 * @param[in]  _out_size  `_out`'s size, in bytes.
 * @return `true` if the payload was copied.
 */
D_NODISCARD D_INLINE
bool
d_nest_payload_read(
    const struct dj_nest_view* _view,
    const void*                _node,
    void*                      _out,
    size_t                     _out_size
)
{
    // refuse an unbound view, an absent node, or a payload with no width
    if ( (!d_nest_view_is_valid(_view))  ||
         (!_node)                        ||
         (d_kv_field_is_empty(&_view->desc->payload)) )
    {
        return false;
    }

    // an indirect payload is not bounded by the node and is not copied here
    if ((_view->desc->flags & D_NEST_FLAG_PAYLOAD_INDIRECT) != 0u)
    {
        return false;
    }

    return d_kv_field_read(&_view->desc->payload,
                           _node,
                           _view->desc->node_size,
                           _out,
                           _out_size);
}


//==============================================================================
// 7.  CHILDREN
//==============================================================================
//   Both shapes answer the same questions, so a caller walking a tree need not
// know which shape it has.

// 7.1    Counting and reaching
//------------------------------------------------------------------------------
// 7.1.1
/**
 * @brief How many children the node has.
 *
 * @note Read from the count member in the array shape; walked in the sibling
 *       shape, bounded by the view's step budget.
 *
 * @param[in] _view  the view.
 * @param[in] _node  the node, or NULL.
 * @return the number of children.
 */
D_NODISCARD D_INLINE
size_t
d_nest_child_count(
    const struct dj_nest_view* _view,
    const void*                _node
)
{
    // an unbound view or an absent node has no children
    if ( (!d_nest_view_is_valid(_view)) ||
         (!_node) )
    {
        return 0u;
    }

    // the array shape keeps the count beside the array
    if (d_nest_desc_has_children_array(_view->desc))
    {
        return (size_t)d_kv_load_unsigned(_node,
                                          _view->desc->children.count.offset,
                                          _view->desc->children.count.size,
                                          _view->desc->node_size);
    }

    size_t      count = 0u;
    size_t      limit = d_nest_walk_limit(_view);
    const void* child = d_nest_first_child(_view, _node);

    // walk the sibling chain, stopping at the budget if there is one
    while (child)
    {
        ++count;

        if ( (limit != 0u) &&
             (count >= limit) )
        {
            break;
        }

        child = d_nest_next_sibling(_view, child);
    }

    return count;
}

// 7.1.2
/**
 * @brief The child at an index.
 *
 * @note Constant time in the array shape and linear in the sibling shape, which
 *       is the cost of the shape rather than of this function: a caller
 *       iterating every child of a chain uses D_NEST_FOR_EACH_SIBLING_CHILD and
 *       pays it once.
 *
 * @param[in] _view   the view.
 * @param[in] _node   the node, or NULL.
 * @param[in] _index  which child, from 0.
 * @return the child, or NULL when there is none at the index.
 */
D_NODISCARD D_INLINE
const void*
d_nest_child_at(
    const struct dj_nest_view* _view,
    const void*                _node,
    size_t                     _index
)
{
    // an unbound view or an absent node has no children
    if ( (!d_nest_view_is_valid(_view)) ||
         (!_node) )
    {
        return NULL;
    }

    // the array shape subscripts directly
    if (d_nest_desc_has_children_array(_view->desc))
    {
        size_t count = d_nest_child_count(_view, _node);

        if (_index >= count)
        {
            return NULL;
        }

        // a direct array is the slots themselves, so it lies inside the node
        // and keeps the node's bound
        const void* array       = _node;
        uint64_t    slot_offset = (uint64_t)_view->desc->children.array.offset;
        uint64_t    capacity    = (uint64_t)_view->desc->node_size;

        // an indirect one is a pointer in the node, and the bound changes with
        // the base: bounding its reads by the node's size would refuse every
        // child past the node's own width, so its extent is the count member
        // times the slot's stride
        if ((_view->desc->children.flags & D_NEST_FLAG_ARRAY_INDIRECT) != 0u)
        {
            array = d_kv_load_pointer(_node,
                                      _view->desc->children.array.offset,
                                      _view->desc->node_size);
            slot_offset = 0u;
            capacity    = (uint64_t)count *
                              (uint64_t)_view->desc->children.stride;
        }

        if (!array)
        {
            return NULL;
        }

        slot_offset += (uint64_t)_index *
                           (uint64_t)_view->desc->children.stride;

        // an array too large to address with a 32-bit offset is refused
        // rather than wrapped
        if ( (slot_offset > (uint64_t)UINT32_MAX) ||
             (capacity > (uint64_t)UINT32_MAX) )
        {
            return NULL;
        }

        struct dj_nest_link slot_link = d_nest_link_make(
            (uint32_t)slot_offset,
            _view->desc->children.stride,
            _view->desc->children.kind,
            ( (_view->desc->children.kind == D_NEST_KIND_OFFSET) ||
              (_view->desc->children.kind == D_NEST_KIND_SELF_OFFSET) ));

        return d_internal_nest_resolve_kind(_view,
                                            _node,
                                            array,
                                            (uint32_t)capacity,
                                            &slot_link,
                                            D_NEST_SLOT_FIRST_CHILD);
    }

    size_t      step  = 0u;
    size_t      limit = d_nest_walk_limit(_view);
    const void* child = d_nest_first_child(_view, _node);

    // walk the sibling chain to the index, stopping at the budget
    while (child)
    {
        if (step == _index)
        {
            return child;
        }

        ++step;

        if ( (limit != 0u) &&
             (step >= limit) )
        {
            break;
        }

        child = d_nest_next_sibling(_view, child);
    }

    return NULL;
}

// 7.1.3
/**
 * @brief Whether the node has no children, in either shape.
 *
 * @param[in] _view  the view.
 * @param[in] _node  the node, or NULL.
 * @return `true` if the node has no children.
 */
D_NODISCARD D_INLINE
bool
d_nest_is_leaf(
    const struct dj_nest_view* _view,
    const void*                _node
)
{
    return (d_nest_child_at(_view, _node, 0u) == NULL);
}

// 7.2    Walking
//------------------------------------------------------------------------------
// 7.2.1
// D_NEST_FOR_EACH_CHILD
//   macro: walk every child of a node. `index_var` must be a `size_t` and `var`
// a `const void*`, both already declared.
//   The array shape pays a subscript a step and the sibling shape pays a walk,
// so this is quadratic on a sibling chain. Use D_NEST_FOR_EACH_SIBLING_CHILD
// when the shape is known to be a chain and the child count is large.
#define D_NEST_FOR_EACH_CHILD(view, node, index_var, var)                      \
    for ((index_var) = 0u,                                                     \
             (var) = d_nest_child_at((view), (node), 0u);                      \
         (var) != NULL;                                                        \
         ++(index_var),                                                        \
             (var) = d_nest_child_at((view), (node), (index_var)))

// 7.2.2
// D_NEST_FOR_EACH_SIBLING_CHILD
//   macro: walk the sibling chain in linear total time. Valid only on the
// sibling shape: on an array node the first-child link is absent and the loop
// body never runs, which is a silent no-op rather than a diagnostic, and is why
// the general form above is the default.
#define D_NEST_FOR_EACH_SIBLING_CHILD(view, node, var)                         \
    for ((var) = d_nest_first_child((view), (node));                           \
         (var) != NULL;                                                        \
         (var) = d_nest_next_sibling((view), (var)))

// 7.2.3
// D_NEST_FOR_EACH_ANCESTOR
//   macro: walk from a node's parent to its root.
#define D_NEST_FOR_EACH_ANCESTOR(view, node, var)                              \
    for ((var) = d_nest_parent((view), (node));                                \
         (var) != NULL;                                                        \
         (var) = d_nest_parent((view), (var)))


//==============================================================================
// 8.  LAYOUT ASSERTIONS
//==============================================================================
//   dj_nest_desc is pure layout and holds no pointer or size_t, so its exact
// size and offsets are the same on every target and are asserted literally.
// dj_nest_view holds four pointers and two size_t, so its offsets are not, and
// what is asserted there is member ordering and the absence of interior
// padding: a literal there would assert the host rather than the layout.

D_STATIC_ASSERT(sizeof(struct dj_nest_link) == 16,
                "dj_nest_link layout drift: expected 16 bytes");
D_STATIC_ASSERT(offsetof(struct dj_nest_link, field) == 0,
                "dj_nest_link layout drift: field must lead");
D_STATIC_ASSERT(offsetof(struct dj_nest_link, kind) == 12,
                "dj_nest_link layout drift: kind");

D_STATIC_ASSERT(sizeof(struct dj_nest_children) == 32,
                "dj_nest_children layout drift: expected 32 bytes");
D_STATIC_ASSERT(offsetof(struct dj_nest_children, array) == 0,
                "dj_nest_children layout drift: array must lead");
D_STATIC_ASSERT(offsetof(struct dj_nest_children, stride) == 24,
                "dj_nest_children layout drift: stride");

D_STATIC_ASSERT(offsetof(struct dj_nest_desc, node_size) == 0,
                "dj_nest_desc layout drift: node_size must lead");
D_STATIC_ASSERT(sizeof(struct dj_nest_desc) ==
                    ( sizeof(uint32_t) + sizeof(uint16_t) + sizeof(uint16_t) +
                      sizeof(struct dj_kv_field) +
                      (D_NEST_SLOT_COUNT * sizeof(struct dj_nest_link)) +
                      sizeof(struct dj_nest_children) ),
                "dj_nest_desc: a member width has introduced padding");

D_STATIC_ASSERT(offsetof(struct dj_nest_view, desc) == 0,
                "dj_nest_view layout drift: desc must lead");
D_STATIC_ASSERT(offsetof(struct dj_nest_view, arena) <
                    offsetof(struct dj_nest_view, context),
                "dj_nest_view layout drift: arena must precede context");
D_STATIC_ASSERT(sizeof(struct dj_nest_view) ==
                    ( sizeof(const struct dj_nest_desc*) + sizeof(const void*) +
                      sizeof(void*) + sizeof(fn_nest_resolve) +
                      sizeof(size_t) + sizeof(size_t) + sizeof(uint32_t) +
                      sizeof(uint16_t) + sizeof(uint16_t) ),
                "dj_nest_view: a member width has introduced padding");

// the node size must serve as a capacity of kv.h's: every link read is bounded
// by it, so a narrower type here would turn those bounds checks into decoration
D_STATIC_ASSERT(sizeof(((struct dj_nest_desc*)0)->node_size) >=
                    sizeof(uint32_t),
                "dj_nest_desc: node_size cannot bound a node");

// the slot numbers index the array: d_nest_desc_link trusts the relation, so it
// is stated rather than assumed
D_STATIC_ASSERT(D_NEST_SLOT_PREV_SIBLING < D_NEST_SLOT_COUNT,
                "dj_nest_desc: a slot number is outside the link array");

// the flag set is closed: the mask is only meaningful while every defined flag
// sits inside it
D_STATIC_ASSERT(( D_NEST_FLAG_PAYLOAD_INDIRECT   |
                  D_NEST_FLAG_INDEX_SENTINEL_MAX |
                  D_NEST_FLAG_ARRAY_INDIRECT ) == D_NEST_FLAG_MASK,
                "dj_nest_desc: a flag has escaped D_NEST_FLAG_MASK");

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_UTIL_NEST_H
