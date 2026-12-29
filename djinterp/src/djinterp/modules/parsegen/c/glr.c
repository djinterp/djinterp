/*******************************************************************************
* djinterp [parsegen]                                                      glr.c
*
*   RNGLR over a lattice, as Scott and Johnstone give
* it, with these extensions, each kept to the place it changes:
*   - POSITIONS ARE A LATTICE'S. A shift goes from position i to the edge's
*     end, which may be any later position, so each position keeps its own
*     pending reductions; positions are processed in order, and every edge
*     goes forward, so all shifts into a position are done before it is.
*   - LOOKAHEAD IS A SET. A position's lookahead is every terminal an edge
*     leaving it - or leaving where a skip from it lands - carries, and $end
*     where the last position is reachable. A reduction is scheduled once
*     for any of them.
*   - FOREST NODES ARE KEYED BY VALUE. The reduce hook runs before a family's
*     node is chosen, since the node depends on the value; a GSS edge whose
*     label differs is a different edge, and reductions through it are
*     scheduled as through any new edge.
*   - A PATH'S CHILDREN ARE DELIVERED ONCE. Paths of one reduction that pass
*     through different stack nodes at the same positions often carry the
*     same children. The first of them runs the hook and finds the nodes and
*     families; the rest only link those nodes, and a link made already is
*     not sought again. Nothing is made in a different order, so the forest
*     and the stacks are those the path-by-path walk makes. A walk's memo, a
*     trie of the labels read, starts at its second path.
*   - FAMILIES ARE SEALED LEVEL BY LEVEL. A node's families are sorted by
*     production and child count, then each child in turn, on packed keys:
*     each level sorts the stretches the one before left tied.
*   - EMPTY DERIVATIONS ARE PER SYMBOL AND VALUE. Each nullable nonterminal's
*     empty derivations are evaluated once per parse, through the hook, into
*     shared nodes; a right-nulled reduction's empty tail is each
*     combination of its symbols' empty nodes.
*   - A FAILURE KEEPS ITS STACKS. When nothing parses, the GSS nodes alive at
*     the furthest position, after the reductions the expected set runs, and
*     every node their edges lead back to, are copied for the forest with
*     their edges and labels: what was read before the parse stopped.
*   - LONG PRODUCTIONS MAY BE BINARIZED, as BRNGLR (Scott, Johnstone and
*     Economopoulos) walks them. Where the slider says, a reduction crosses
*     one edge at a time, and where it stands is a partial reduction: a stack
*     node, and the intermediate node for the symbols crossed - a production,
*     a dot and a span. A position keeps its partial reductions in a stamped
*     table; the first to reach one walks on from it, and any other only
*     gives its intermediate node a family. However many paths reach a stack
*     node, the walk below it for one production and dot is done once a
*     position, so the parse is cubic. An empty tail, the symbols a
*     right-nulled reduction leaves out, is a shared intermediate node too.
*   - AN EXTREME CAP IS WARNED OF, AND HONOURED. A cap the caller or a row
*     set far from its stock value, or a hooked parse's value size above its
*     threshold, is a warning in the sink as the parse starts
*     (glr_options.h 2); D_PARSEGEN_PARSE_QUIET, or the row glr_warnings
*     off, silences it.
*   - AN OPTION OF 0 READS ITS ROW. The slider and the caps a parse leaves 0
*     are the settings in force as it starts (d_parsegen_parse_settings):
*     the djin parsegen's rows where d_parsegen_register has installed its
*     reader (settings.h), and the knobs otherwise.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parsegen/c/glr.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/glr.h"  // corresponding header
// std
#include <string.h>  // memcmp, memcpy, memset
// djinterp
#include "./forest_internal.h"  // the walk that finds a cycle
#include "../../../../../inc/djinterp/c/memory/arena.h"  // d_arena_*
#include "../../../../../inc/djinterp/c/util/dhash.h"    // d_hash_combine64


// D_INTERNAL_GLR_NONE
//   macro: "no node", "no edge", "no entry".
#define D_INTERNAL_GLR_NONE     0xFFFFFFFFu

// dj_parsegen_internal_glr_vec
//   struct: a growing array drawn from the parse's arena.
struct dj_parsegen_internal_glr_vec
{
    void*    data;
    uint32_t count;
    uint32_t capacity;
    uint32_t stride;
    uint32_t reserved;
};

// dj_parsegen_internal_glr_map
//   struct: an open-addressed map from 64-bit digests to ids; ids that share
// a digest are told apart by the caller's comparison.
struct dj_parsegen_internal_glr_map
{
    uint64_t* keys;
    uint32_t* ids;
    uint32_t  capacity;
    uint32_t  count;
};

// dj_parsegen_internal_glr_slot
//   struct: a slot of a stamped table: an entry's parent and label, the
// entry, and the stamp the slot was filled under - one read tells whether it
// holds and what.
struct dj_parsegen_internal_glr_slot
{
    uint32_t parent;
    uint32_t label;
    uint32_t id;
    uint32_t stamp;
};

// dj_parsegen_internal_glr_table
//   struct: an open-addressed map from a parent and a label to an id, whose
// slots hold only while their stamp is the table's, so a new stamp empties it
// at once.
struct dj_parsegen_internal_glr_table
{
    struct dj_parsegen_internal_glr_slot* slots;
    uint32_t                              capacity;
    uint32_t                              count;
    uint32_t                              stamp;
    uint32_t                              reserved;
};

// dj_parsegen_internal_glr_node
//   struct: a GSS node: a state at a position, its edges, the next node of
// its position, and the label last linked to it - a link that is made
// already, made again, changes nothing.
struct dj_parsegen_internal_glr_node
{
    uint32_t state;
    uint32_t position;
    uint32_t edges;
    uint32_t next;
    uint32_t linked;
};

// dj_parsegen_internal_glr_edge
//   struct: a GSS edge, from a newer node to an older one, labelled with a
// forest node; `next` is the next edge from the same node.
struct dj_parsegen_internal_glr_edge
{
    uint32_t target;
    uint32_t label;
    uint32_t next;
    uint32_t source;
};

// dj_parsegen_internal_glr_family
//   struct: a family while the forest grows: its owner, and the next family
// of the same owner.
struct dj_parsegen_internal_glr_family
{
    struct dj_parsegen_forest_family family;
    uint32_t                         owner;
    uint32_t                         next;
};

// dj_parsegen_internal_glr_reduction
//   struct: a pending reduction (RNGLR's (v, X, m, f, y)): by `production`
// of `length` symbols, the first edge already taken - labelled `label` - to
// `node`; for a length of 0, `node` is where it starts.
struct dj_parsegen_internal_glr_reduction
{
    uint32_t node;
    uint32_t production;
    uint32_t length;
    uint32_t label;
    uint32_t next;
    uint32_t reserved;
};

// dj_parsegen_internal_glr_memo
//   struct: a node of the trie of the labels the reduction being walked has
// read, its parent's labels and then `label`. A whole path's entry keeps the
// `count` forest nodes its families went to, from `items` on, and `start`,
// where the path began; D_INTERNAL_GLR_NONE there for a path not delivered.
struct dj_parsegen_internal_glr_memo
{
    uint32_t start;
    uint32_t items;
    uint32_t count;
    uint32_t label;
};

// dj_parsegen_internal_glr_key
//   struct: a family as the seal sorts it, by one level of its order at a
// time: `value` is its production and child count, or one child's end and
// index.
struct dj_parsegen_internal_glr_key
{
    uint64_t value;
    uint32_t family;
    uint32_t reserved;
};

// dj_parsegen_internal_glr_skip
//   struct: a position a run of skip edges reaches, and the least it costs.
struct dj_parsegen_internal_glr_skip
{
    uint32_t position;
    uint32_t reserved;
    uint64_t cost;
};

// dj_parsegen_internal_glr_partial
//   struct: a partial reduction a binarized walk goes on from: the stack node
// it stands at, and the intermediate node for the symbols it has crossed,
// whose production and dot say what is left.
struct dj_parsegen_internal_glr_partial
{
    uint32_t node;
    uint32_t inter;
};

// dj_parsegen_internal_glr
//   struct: one parse's working state. `from` is the binarize slider in force,
// auto resolved; `tails` keeps each binarized production's list of empty
// tails, by dot, once the empty derivations are `settled`; `run` holds the
// values an intermediate node is keyed by; `inters` counts the intermediate
// nodes and their families made; `completed`, a hooked parse's completions at
// the position, refused or not.
struct dj_parsegen_internal_glr
{
    const struct dj_parsegen_tables*      t;
    const struct dj_parsegen_lattice*     lattice;
    struct dj_arena*                      arena;
    struct dj_parse_diag_sink*            diag;
    dj_parsegen_reduce_fn                 reduce;
    void*                                 reduce_ctx;
    uint32_t                              value_size;
    uint32_t                              max_nodes;
    uint32_t                              max_forest;
    uint32_t                              max_empty;
    uint32_t                              positions;
    int                                   limited;
    int                                   failed;
    uint32_t*                             edge_index;
    uint32_t*                             edge_order;
    uint32_t*                             skip_index;
    struct dj_parsegen_internal_glr_vec   skips;
    struct dj_parsegen_termset*           lookahead;
    uint32_t*                             head;
    uint32_t*                             pending;
    uint32_t*                             start_node;
    uint32_t*                             empty_index;
    struct dj_parsegen_internal_glr_vec   empty;
    struct dj_parsegen_internal_glr_vec   gnodes;
    struct dj_parsegen_internal_glr_vec   gedges;
    struct dj_parsegen_internal_glr_vec   fnodes;
    struct dj_parsegen_internal_glr_vec   families;
    struct dj_parsegen_internal_glr_vec   children;
    struct dj_parsegen_internal_glr_vec   values;
    struct dj_parsegen_internal_glr_vec   reductions;
    struct dj_parsegen_internal_glr_vec   scratch;
    struct dj_parsegen_internal_glr_vec   pointers;
    struct dj_parsegen_internal_glr_map   gnode_map;
    struct dj_parsegen_internal_glr_map   gedge_map;
    struct dj_parsegen_internal_glr_map   fnode_map;
    struct dj_parsegen_internal_glr_map   family_map;
    struct dj_parsegen_internal_glr_map   leaf_map;
    struct dj_parsegen_internal_glr_map   reduction_map;
    struct dj_parsegen_internal_glr_vec   memo;
    struct dj_parsegen_internal_glr_vec   memo_items;
    struct dj_parsegen_internal_glr_table memo_map;
    unsigned char*                        value;
    uint32_t                              top;
    uint32_t                              recording;
    uint64_t                              steps;
    uint32_t                              from;
    uint32_t                              max_partials;
    uint32_t*                             tails;
    int                                   settled;
    unsigned char*                        run;
    uint32_t                              inters;
    struct dj_parsegen_internal_glr_map   inter_map;
    struct dj_parsegen_internal_glr_table partial_map;
    struct dj_parsegen_internal_glr_table completed;
    struct dj_parsegen_internal_glr_vec   partials;
    struct dj_parsegen_internal_glr_vec   tail_items;
};

/**
 * @brief Zeroed storage from the parse's arena; a refusal is the byte cap
 *        reached.
 *
 * @param[in,out] _glr     the parse.
 * @param[in]     _count   the entries.
 * @param[in]     _stride  the size of one.
 * @return The storage, or NULL - the parse is then limited.
 */
static void*
d_internal_alloc(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _count,
    uint32_t                         _stride
)
{
    void* const data = d_arena_allocate_zeroed_array(_glr->arena,
                                                     _count,
                                                     _stride,
                                                     8u);

    // an arena that refused, or a cap reached, limits the parse
    if (!data)
    {
        _glr->limited = 1;
    }

    return data;
}

/**
 * @brief Appends a zeroed entry to a growing array.
 *
 * @param[in,out] _glr  the parse.
 * @param[in,out] _vec  the array.
 * @return The entry's index, or D_INTERNAL_GLR_NONE when the arena refused.
 */
static uint32_t
d_internal_push(
    struct dj_parsegen_internal_glr*     _glr,
    struct dj_parsegen_internal_glr_vec* _vec
)
{
    // a full vector doubles into the arena
    if (_vec->count >= _vec->capacity)
    {
        const uint32_t capacity = (_vec->capacity > 0u)
                                  ? _vec->capacity * 2u : 64u;
        void* const    grown    = d_arena_grow_array(_glr->arena,
                                                     _vec->data,
                                                     _vec->count,
                                                     _vec->capacity,
                                                     capacity,
                                                     _vec->stride,
                                                     8u);

        // the arena refused: the parse is limited
        if (!grown)
        {
            _glr->limited = 1;

            return D_INTERNAL_GLR_NONE;
        }

        _vec->data     = grown;
        _vec->capacity = capacity;
    }

    memset((char*)_vec->data + ((size_t)_vec->count * _vec->stride),
           0,
           _vec->stride);

    return _vec->count++;
}

/**
 * @brief Doubles a map, re-placing every entry.
 *
 * @param[in,out] _glr  the parse.
 * @param[in,out] _map  the map.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_map_grow(
    struct dj_parsegen_internal_glr*     _glr,
    struct dj_parsegen_internal_glr_map* _map
)
{
    const uint32_t  capacity = (_map->capacity > 0u) ? _map->capacity * 2u
                                                     : 256u;
    uint64_t* const keys     =
        (uint64_t*)d_internal_alloc(_glr,
                                    capacity,
                                    8u);
    uint32_t* const ids      =
        (uint32_t*)d_internal_alloc(_glr,
                                    capacity,
                                    4u);

    if ( (!keys) ||
         (!ids) )
    {
        return -1;
    }

    memset(ids,
           0xFF,
           (size_t)capacity * 4u);

    // every entry of the old table, rehashed into the new
    for (uint32_t at = 0u; at < _map->capacity; at++)
    {
        uint32_t slot = (uint32_t)(_map->keys[at] >> 32) & (capacity - 1u);

        // an empty slot carries nothing
        if (_map->ids[at] == D_INTERNAL_GLR_NONE)
        {
            continue;
        }

        // linear probing to the first free slot
        while (ids[slot] != D_INTERNAL_GLR_NONE)
        {
            slot = (slot + 1u) & (capacity - 1u);
        }

        keys[slot] = _map->keys[at];
        ids[slot]  = _map->ids[at];
    }

    _map->keys     = keys;
    _map->ids      = ids;
    _map->capacity = capacity;

    return 0;
}

/**
 * @brief Records an id under a digest.
 *
 * @param[in,out] _glr  the parse.
 * @param[in,out] _map  the map.
 * @param[in]     _key  the digest.
 * @param[in]     _id   the id.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_map_insert(
    struct dj_parsegen_internal_glr*     _glr,
    struct dj_parsegen_internal_glr_map* _map,
    uint64_t                             _key,
    uint32_t                             _id
)
{
    // the table is kept at most half full
    if ( ((_map->count + 1u) * 2u > _map->capacity)    &&
         (d_internal_map_grow(_glr,
                              _map) != 0) )
    {
        return -1;
    }

    uint32_t slot = (uint32_t)(_key >> 32) & (_map->capacity - 1u);

    // linear probing to the first free slot
    while (_map->ids[slot] != D_INTERNAL_GLR_NONE)
    {
        slot = (slot + 1u) & (_map->capacity - 1u);
    }

    _map->keys[slot] = _key;
    _map->ids[slot]  = _id;
    _map->count++;

    return 0;
}

/**
 * @brief Walks the ids recorded under a digest.
 *
 * @param[in]     _map     the map.
 * @param[in]     _key     the digest.
 * @param[in,out] _cursor  in, 0 to start or the last result's cursor; out, the
 *                         next.
 * @return The next id under the digest, or D_INTERNAL_GLR_NONE when there is
 *         none.
 */
static uint32_t
d_internal_map_next(
    const struct dj_parsegen_internal_glr_map* _map,
    uint64_t                                   _key,
    uint32_t*                                  _cursor
)
{
    // an empty table has nothing to find
    if (_map->capacity == 0u)
    {
        return D_INTERNAL_GLR_NONE;
    }

    uint32_t slot = (((uint32_t)(_key >> 32)) + *_cursor) &
                    (_map->capacity - 1u);

    // linear probing through the run the key may be in
    while (_map->ids[slot] != D_INTERNAL_GLR_NONE)
    {
        (*_cursor)++;

        // the next entry of the key
        if (_map->keys[slot] == _key)
        {
            return _map->ids[slot];
        }

        slot = (slot + 1u) & (_map->capacity - 1u);
    }

    return D_INTERNAL_GLR_NONE;
}

// D_INTERNAL_GLR_GNODE
//   macro: the GSS node at index `at` of the parse `glr`.
#define D_INTERNAL_GLR_GNODE(glr, at)                                          \
    (((struct dj_parsegen_internal_glr_node*)(glr)->gnodes.data)[(at)])

// D_INTERNAL_GLR_GEDGE
//   macro: the GSS edge at index `at`.
#define D_INTERNAL_GLR_GEDGE(glr, at)                                          \
    (((struct dj_parsegen_internal_glr_edge*)(glr)->gedges.data)[(at)])

// D_INTERNAL_GLR_FNODE
//   macro: the forest node at index `at`.
#define D_INTERNAL_GLR_FNODE(glr, at)                                          \
    (((struct dj_parsegen_forest_node*)(glr)->fnodes.data)[(at)])

// D_INTERNAL_GLR_FAMILY
//   macro: the forest family at index `at`, while the forest grows.
#define D_INTERNAL_GLR_FAMILY(glr, at)                                         \
    (((struct dj_parsegen_internal_glr_family*)(glr)->families.data)[(at)])

// D_INTERNAL_GLR_CHILD
//   macro: the entry at index `at` of the families' children.
#define D_INTERNAL_GLR_CHILD(glr, at)                                          \
    (((uint32_t*)(glr)->children.data)[(at)])

// D_INTERNAL_GLR_REDUCTION
//   macro: the pending reduction at index `at`.
#define D_INTERNAL_GLR_REDUCTION(glr, at)                                      \
    (((struct dj_parsegen_internal_glr_reduction*)                             \
      (glr)->reductions.data)[(at)])

// D_INTERNAL_GLR_MEMO
//   macro: the reduction memo's entry at index `at`.
#define D_INTERNAL_GLR_MEMO(glr, at)                                           \
    (((struct dj_parsegen_internal_glr_memo*)(glr)->memo.data)[(at)])

// D_INTERNAL_GLR_ITEM
//   macro: the entry at index `at` of the memo's children and nodes.
#define D_INTERNAL_GLR_ITEM(glr, at)                                           \
    (((uint32_t*)(glr)->memo_items.data)[(at)])

// D_INTERNAL_GLR_PARTIAL
//   macro: the partial reduction at index `at` of those still to walk on.
#define D_INTERNAL_GLR_PARTIAL(glr, at)                                        \
    (((struct dj_parsegen_internal_glr_partial*)(glr)->partials.data)[(at)])

/**
 * @brief A forest node's value, by its offset.
 *
 * @param[in] _glr     the parse.
 * @param[in] _offset  the offset.
 * @return The value's bytes.
 */
static const unsigned char*
d_internal_value(
    const struct dj_parsegen_internal_glr* _glr,
    uint32_t                               _offset
)
{
    return (const unsigned char*)_glr->values.data + _offset;
}

/**
 * @brief Stores a value, returning its offset; with no values, every value is
 *        the one at offset 0.
 *
 * @param[in,out] _glr    the parse.
 * @param[in]     _value  the bytes; NULL stores zeros.
 * @return The offset, or D_INTERNAL_GLR_NONE when the arena refused.
 */
static uint32_t
d_internal_store(
    struct dj_parsegen_internal_glr* _glr,
    const void*                      _value
)
{
    // a parse without values stores none
    if (_glr->value_size == 0u)
    {
        return 0u;
    }

    const uint32_t at = d_internal_push(_glr,
                                        &_glr->values);

    // a value the arena could not take limits the parse
    if (at == D_INTERNAL_GLR_NONE)
    {
        return D_INTERNAL_GLR_NONE;
    }

    // offsets are 32 bits; a forest past them is past every cap
    if ((uint64_t)at * _glr->value_size >= (uint64_t)D_INTERNAL_GLR_NONE)
    {
        _glr->limited = 1;

        return D_INTERNAL_GLR_NONE;
    }

    // a value given is copied; none leaves it zeroed
    if (_value != NULL)
    {
        memcpy((unsigned char*)_glr->values.data +
               ((size_t)at * _glr->value_size),
               _value,
               _glr->value_size);
    }

    return at * _glr->value_size;
}

/**
 * @brief A digest of value bytes.
 *
 * @param[in] _glr    the parse.
 * @param[in] _value  the bytes; may be NULL with no values.
 * @return The digest.
 */
static uint64_t
d_internal_value_digest(
    const struct dj_parsegen_internal_glr* _glr,
    const unsigned char*                   _value
)
{
    // FNV-1a over the value's bytes; no value digests as the basis alone
    return d_hash_fnv1a64_bytes(D_HASH_FNV1A64_BASIS,
                                _value,
                                (_value != NULL) ? _glr->value_size : 0u);
}

/**
 * @brief Whether a stored value equals given bytes.
 *
 * @param[in] _glr     the parse.
 * @param[in] _offset  the stored value's offset.
 * @param[in] _value   the bytes.
 * @return 1 if they are equal; 0 otherwise.
 */
static int
d_internal_same_value(
    const struct dj_parsegen_internal_glr* _glr,
    uint32_t                               _offset,
    const unsigned char*                   _value
)
{
    // without values, every node's value is the same
    if (_glr->value_size == 0u)
    {
        return 1;
    }

    return (memcmp(d_internal_value(_glr,
                                    _offset),
                   _value,
                   _glr->value_size) == 0) ? 1 : 0;
}

/**
 * @brief Whether the forest or the stack has reached its cap; reaching it
 *        limits the parse.
 *
 * @param[in,out] _glr  the parse.
 * @return 1 if a cap is reached; 0 otherwise.
 */
static int
d_internal_counted(
    struct dj_parsegen_internal_glr* _glr
)
{
    // a node or a forest node past its cap limits the parse
    if ( (_glr->gnodes.count >= _glr->max_nodes)                        ||
         (_glr->fnodes.count + _glr->families.count >= _glr->max_forest) )
    {
        _glr->limited = 1;
    }

    return _glr->limited;
}

/**
 * @brief The GSS node with a state at a position, made if there is none.
 *
 * @param[in,out] _glr       the parse.
 * @param[in]     _state     the state.
 * @param[in]     _position  the position.
 * @param[out]    _made      receives 1 when the node is new; may be NULL.
 * @return The node, or D_INTERNAL_GLR_NONE when the parse is limited.
 */
static uint32_t
d_internal_gnode(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _state,
    uint32_t                         _position,
    int*                             _made
)
{
    const uint64_t key    = d_hash_combine64(d_hash_combine64(1u,
                                                              _state),
                                             _position);
    uint32_t       cursor = 0u;
    uint32_t       found  = 0u;

    // the node of the state at the position, if there is one
    while ((found = d_internal_map_next(&_glr->gnode_map,
                                        key,
                                        &cursor)) !=
           D_INTERNAL_GLR_NONE)
    {
        // the same state at the same position is the same node
        if ( (D_INTERNAL_GLR_GNODE(_glr, found).state == _state)       &&
             (D_INTERNAL_GLR_GNODE(_glr, found).position == _position) )
        {
            // the caller may ask whether the node is new
            if (_made != NULL)
            {
                *_made = 0;
            }

            return found;
        }
    }

    // a new node past the cap limits the parse
    if (d_internal_counted(_glr))
    {
        return D_INTERNAL_GLR_NONE;
    }

    const uint32_t made = d_internal_push(_glr,
                                          &_glr->gnodes);

    // the new node, made and keyed
    if ( (made == D_INTERNAL_GLR_NONE)                                   ||
         (d_internal_map_insert(_glr,
                                &_glr->gnode_map,
                                key,
                                made) != 0)                 )
    {
        return D_INTERNAL_GLR_NONE;
    }

    D_INTERNAL_GLR_GNODE(_glr, made).state    = _state;
    D_INTERNAL_GLR_GNODE(_glr, made).position = _position;
    D_INTERNAL_GLR_GNODE(_glr, made).edges    = D_INTERNAL_GLR_NONE;
    D_INTERNAL_GLR_GNODE(_glr, made).next     = _glr->head[_position];
    D_INTERNAL_GLR_GNODE(_glr, made).linked   = D_INTERNAL_GLR_NONE;
    _glr->head[_position]                     = made;

    // the caller may ask whether the node is new
    if (_made != NULL)
    {
        *_made = 1;
    }

    return made;
}

/**
 * @brief Adds a labelled edge between two GSS nodes, unless it is there.
 *
 * @param[in,out] _glr    the parse.
 * @param[in]     _from   the newer node.
 * @param[in]     _to     the older node.
 * @param[in]     _label  the forest node it is labelled with.
 * @return 1 if the edge is new; 0 if it was there; -1 when the parse is
 *         limited.
 */
static int
d_internal_gedge(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _from,
    uint32_t                         _to,
    uint32_t                         _label
)
{
    const uint64_t key    = d_hash_combine64(
                                d_hash_combine64(d_hash_combine64(13u,
                                                                  _from),
                                                 _to),
                                _label);
    uint32_t       cursor = 0u;
    uint32_t       found  = 0u;

    // the edge from the node to the same node with the same label, if there
    // is one: looked up, not walked to, since an ambiguous grammar gives a
    // node many edges
    while ((found = d_internal_map_next(&_glr->gedge_map,
                                        key,
                                        &cursor)) !=
           D_INTERNAL_GLR_NONE)
    {
        // the same source, target and label is the same edge
        if ( (D_INTERNAL_GLR_GEDGE(_glr, found).source == _from)  &&
             (D_INTERNAL_GLR_GEDGE(_glr, found).target == _to)    &&
             (D_INTERNAL_GLR_GEDGE(_glr, found).label == _label)  )
        {
            return 0;
        }
    }

    const uint32_t edge = d_internal_push(_glr,
                                          &_glr->gedges);

    // none: the parse is limited
    if (edge == D_INTERNAL_GLR_NONE)
    {
        return -1;
    }

    // no room to key it: the edge taken back, and the parse limited
    if (d_internal_map_insert(_glr,
                              &_glr->gedge_map,
                              key,
                              edge) != 0)
    {
        _glr->gedges.count--;

        return -1;
    }

    // a new edge, at the head of the node's list
    D_INTERNAL_GLR_GEDGE(_glr, edge).target = _to;
    D_INTERNAL_GLR_GEDGE(_glr, edge).label  = _label;
    D_INTERNAL_GLR_GEDGE(_glr, edge).source = _from;
    D_INTERNAL_GLR_GEDGE(_glr, edge).next   =
        D_INTERNAL_GLR_GNODE(_glr, _from).edges;
    D_INTERNAL_GLR_GNODE(_glr, _from).edges = edge;
    _glr->steps++;

    return 1;
}

/**
 * @brief The forest node for a symbol over a span with a value, made if there
 *        is none.
 *
 * @param[in,out] _glr     the parse.
 * @param[in]     _symbol  the symbol.
 * @param[in]     _start   the span's start, or D_PARSEGEN_NO_POSITION.
 * @param[in]     _end     its end, or D_PARSEGEN_NO_POSITION.
 * @param[in]     _value   the value's bytes; may be NULL with no values.
 * @param[in]     _flags   the node's flags, when it is made.
 * @return The node, or D_INTERNAL_GLR_NONE when the parse is limited.
 */
static uint32_t
d_internal_fnode(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _symbol,
    uint32_t                         _start,
    uint32_t                         _end,
    const unsigned char*             _value,
    uint32_t                         _flags
)
{
    const uint64_t key    = d_hash_combine64(
                                d_hash_combine64(
                                    d_hash_combine64(
                                        d_internal_value_digest(_glr,
                                                                _value),
                                        _symbol),
                                    _start),
                                _end);
    uint32_t       cursor = 0u;
    uint32_t       found  = 0u;

    // the forest node of the symbol over the span with the value, if there is
    // one
    while ((found = d_internal_map_next(&_glr->fnode_map,
                                        key,
                                        &cursor)) !=
           D_INTERNAL_GLR_NONE)
    {
        const struct dj_parsegen_forest_node* const node =
            &D_INTERNAL_GLR_FNODE(_glr, found);

        // the same symbol, span and value is the same forest node
        if ( (node->symbol == _symbol)  &&
             (node->start == _start)    &&
             (node->end == _end)        &&
             (d_internal_same_value(_glr,
                                    node->value,
                                    _value)) )
        {
            return found;
        }
    }

    // a new forest node past its cap limits the parse
    if (d_internal_counted(_glr))
    {
        return D_INTERNAL_GLR_NONE;
    }

    const uint32_t value = d_internal_store(_glr,
                                            _value);
    const uint32_t made  = (value != D_INTERNAL_GLR_NONE)
                           ? d_internal_push(_glr,
                                             &_glr->fnodes)
                           : D_INTERNAL_GLR_NONE;

    // the new forest node, made and keyed
    if ( (made == D_INTERNAL_GLR_NONE)                                   ||
         (d_internal_map_insert(_glr,
                                &_glr->fnode_map,
                                key,
                                made) != 0)                 )
    {
        return D_INTERNAL_GLR_NONE;
    }

    struct dj_parsegen_forest_node* const node =
        &D_INTERNAL_GLR_FNODE(_glr, made);

    node->symbol       = _symbol;
    node->start        = _start;
    node->end          = _end;
    node->flags        = _flags;
    node->value        = value;
    node->edge         = D_INTERNAL_GLR_NONE;
    node->first_family = D_INTERNAL_GLR_NONE;

    return made;
}

/**
 * @brief Adds a family to a forest node, unless the node has it already.
 *
 * @param[in,out] _glr         the parse.
 * @param[in]     _owner       the node.
 * @param[in]     _production  the production, or the start's index for the top
 *                             node.
 * @param[in]     _children    the children, in order.
 * @param[in]     _count       how many.
 * @param[in]     _cost        the cost the reduction added.
 * @return 0 on success, added or not; -1 when the parse is limited.
 */
static int
d_internal_family(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _owner,
    uint32_t                         _production,
    const uint32_t*                  _children,
    uint32_t                         _count,
    uint64_t                         _cost
)
{
    uint64_t key    = d_hash_combine64(d_hash_combine64(7u,
                                                        _owner),
                                       _production);
    uint32_t cursor = 0u;
    uint32_t found  = 0u;

    // the family's key, from its production and children
    for (uint32_t at = 0u; at < _count; at++)
    {
        key = d_hash_combine64(key,
                               _children[at]);
    }

    // the node's families, for one with the same production and children
    while ((found = d_internal_map_next(&_glr->family_map,
                                        key,
                                        &cursor)) !=
           D_INTERNAL_GLR_NONE)
    {
        const struct dj_parsegen_internal_glr_family* const family =
            &D_INTERNAL_GLR_FAMILY(_glr, found);
        const uint32_t                                      first  =
            family->family.first_child;

        // the same production over the same children is the same family
        if ( (family->owner == _owner)                   &&
             (family->family.production == _production)  &&
             (family->family.child_count == _count)      &&
             ( (_count == 0u) ||
               (memcmp(&D_INTERNAL_GLR_CHILD(_glr, first),
                       _children,
                       (size_t)_count * 4u) == 0) )      )
        {
            return 0;
        }
    }

    // a new family past its cap limits the parse
    if (d_internal_counted(_glr))
    {
        return -1;
    }

    const uint32_t made  = d_internal_push(_glr,
                                           &_glr->families);
    const uint32_t first = _glr->children.count;

    // the children, stored
    for (uint32_t at = 0u;
         ( (made != D_INTERNAL_GLR_NONE) &&
           (at < _count) );
         at++)
    {
        const uint32_t slot = d_internal_push(_glr,
                                              &_glr->children);

        // children the arena could not take limit the parse
        if (slot == D_INTERNAL_GLR_NONE)
        {
            return -1;
        }

        D_INTERNAL_GLR_CHILD(_glr, slot) = _children[at];
    }

    // the new family, made, keyed and chained to its node
    if ( (made == D_INTERNAL_GLR_NONE)                                   ||
         (d_internal_map_insert(_glr,
                                &_glr->family_map,
                                key,
                                made) != 0)                 )
    {
        return -1;
    }

    struct dj_parsegen_internal_glr_family* const family =
        &D_INTERNAL_GLR_FAMILY(_glr, made);

    family->family.production  = _production;
    family->family.first_child = first;
    family->family.child_count = _count;
    family->family.cost        = _cost;
    family->owner              = _owner;
    family->next               =
        D_INTERNAL_GLR_FNODE(_glr, _owner).first_family;
    D_INTERNAL_GLR_FNODE(_glr, _owner).first_family = made;
    _glr->steps++;

    return 0;
}

/**
 * @brief The leaf for a lattice edge entered from a position - the edge's own
 *        start, or a position a run of skips before it began at.
 *
 * @param[in,out] _glr    the parse.
 * @param[in]     _edge   the edge's index.
 * @param[in]     _start  the position the leaf spans from.
 * @param[in]     _skip   what the skips before it cost.
 * @return The leaf, or D_INTERNAL_GLR_NONE when the parse is limited.
 */
static uint32_t
d_internal_leaf(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _edge,
    uint32_t                         _start,
    uint64_t                         _skip
)
{
    const struct dj_parsegen_edge* const edge   = &_glr->lattice->edges[_edge];
    const uint64_t                       key    =
        d_hash_combine64(d_hash_combine64(3u,
                                          _edge),
                         _start);
    uint32_t                             cursor = 0u;
    uint32_t                             found  =
        d_internal_map_next(&_glr->leaf_map,
                            key,
                            &cursor);

    // the edge's leaf at the position, if there is one
    while (found != D_INTERNAL_GLR_NONE)
    {
        // the same edge from the same position is the same leaf
        if ( (D_INTERNAL_GLR_FNODE(_glr, found).edge == _edge)    &&
             (D_INTERNAL_GLR_FNODE(_glr, found).start == _start)  )
        {
            return found;
        }

        found = d_internal_map_next(&_glr->leaf_map,
                                    key,
                                    &cursor);
    }

    // a new leaf past its cap limits the parse
    if (d_internal_counted(_glr))
    {
        return D_INTERNAL_GLR_NONE;
    }

    const uint32_t value = d_internal_store(_glr,
                                            edge->value);
    const uint32_t made  = (value != D_INTERNAL_GLR_NONE)
                           ? d_internal_push(_glr,
                                             &_glr->fnodes)
                           : D_INTERNAL_GLR_NONE;

    // the new leaf, made and keyed
    if ( (made == D_INTERNAL_GLR_NONE)                                    ||
         (d_internal_map_insert(_glr,
                                &_glr->leaf_map,
                                key,
                                made) != 0)                  )
    {
        return D_INTERNAL_GLR_NONE;
    }

    struct dj_parsegen_forest_node* const node =
        &D_INTERNAL_GLR_FNODE(_glr, made);

    node->symbol       = edge->terminal;
    node->start        = _start;
    node->end          = edge->to;
    node->flags        = D_PARSEGEN_FOREST_LEAF;
    node->value        = value;
    node->edge         = _edge;
    node->first_family = D_INTERNAL_GLR_NONE;
    node->cost         = edge->cost + _skip;

    return made;
}

/**
 * @brief Queues a reduction at a position, unless it is queued already.
 *
 * @param[in,out] _glr         the parse.
 * @param[in]     _position    the position.
 * @param[in]     _node        where it continues from (see the reduction
 *                             struct).
 * @param[in]     _production  the production.
 * @param[in]     _length      how many symbols it pops.
 * @param[in]     _label       the first edge's label, or D_INTERNAL_GLR_NONE.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_schedule(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _position,
    uint32_t                         _node,
    uint32_t                         _production,
    uint32_t                         _length,
    uint32_t                         _label
)
{
    const uint64_t key    = d_hash_combine64(
                                d_hash_combine64(
                                    d_hash_combine64(d_hash_combine64(11u,
                                                                      _node),
                                                     _production),
                                    _length),
                                _label);
    uint32_t       cursor = 0u;
    uint32_t       found  = 0u;

    // the reduction from the node, if it is pending already
    while ((found = d_internal_map_next(&_glr->reduction_map,
                                        key,
                                        &cursor)) !=
           D_INTERNAL_GLR_NONE)
    {
        const struct dj_parsegen_internal_glr_reduction* const r =
            &D_INTERNAL_GLR_REDUCTION(_glr, found);

        // the same node, production, length and label is the same reduction
        if ( (r->node == _node)              &&
             (r->production == _production)  &&
             (r->length == _length)          &&
             (r->label == _label) )
        {
            return 0;
        }
    }

    const uint32_t made = d_internal_push(_glr,
                                          &_glr->reductions);

    // the new reduction, made and queued at its position
    if ( (made == D_INTERNAL_GLR_NONE)                             ||
         (d_internal_map_insert(_glr,
                                &_glr->reduction_map,
                                key,
                                made) != 0)           )
    {
        return -1;
    }

    struct dj_parsegen_internal_glr_reduction* const r =
        &D_INTERNAL_GLR_REDUCTION(_glr, made);

    r->node                  = _node;
    r->production            = _production;
    r->length                = _length;
    r->label                 = _label;
    r->next                  = _glr->pending[_position];
    _glr->pending[_position] = made;

    return 0;
}

/**
 * @brief Queues the reductions a GSS node's state has on its position's
 *        lookahead: those of length 0 from the node itself, or those longer
 *        through one edge.
 *
 * @param[in,out] _glr      the parse.
 * @param[in]     _node     the node.
 * @param[in]     _empty    1 for the reductions of length 0; 0 for the longer
 *                          ones.
 * @param[in]     _through  for longer ones, the node the edge leads to.
 * @param[in]     _label    for longer ones, the edge's label.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_reductions_of(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _node,
    int                              _empty,
    uint32_t                         _through,
    uint32_t                         _label
)
{
    const uint32_t                          state    =
        D_INTERNAL_GLR_GNODE(_glr,
                             _node).state;
    const uint32_t                          position =
        D_INTERNAL_GLR_GNODE(_glr,
                             _node).position;
    const struct dj_parsegen_termset* const la       =
        &_glr->lookahead[position];

    // each terminal the position can see next
    for (uint32_t t = d_parsegen_termset_next(la,
                                              0u);
         t != D_PARSEGEN_TERMSET_NONE;
         t = d_parsegen_termset_next(la,
                                     t + 1u))
    {
        const struct dj_parsegen_action* action = NULL;
        const uint32_t count = d_parsegen_tables_actions(_glr->t,
                                                         state,
                                                         t,
                                                         &action);

        // each reduction the node's state has on it
        for (uint32_t at = 0u; at < count; at++)
        {
            // only reductions, the empty ones or the others as asked
            if ( (action[at].kind != (uint16_t)D_PARSEGEN_ACTION_REDUCE) ||
                 ((action[at].length == 0u) != (_empty != 0))            )
            {
                continue;
            }

            // each one scheduled
            if (d_internal_schedule(
                    _glr,
                    position,
                    _empty ? _node : _through,
                    action[at].value,
                    action[at].length,
                    _empty ? D_INTERNAL_GLR_NONE : _label) != 0)
            {
                return -1;
            }
        }
    }

    return 0;
}

// dj_parsegen_internal_glr_delivery
//   struct: what a reduction delivers its families to: the production and
// how many symbols the stack gave it, the GSS node it reduces to (none for
// an empty derivation being evaluated) and the position it ends at.
struct dj_parsegen_internal_glr_delivery
{
    uint32_t production;
    uint32_t length;
    uint32_t to;
    uint32_t position;
};

// dj_parsegen_internal_glr_empty
//   struct: one empty derivation of a nullable symbol, with a value.
struct dj_parsegen_internal_glr_empty
{
    uint32_t symbol;
    uint32_t node;
    uint32_t next;
    uint32_t reserved;
};

/**
 * @brief The first of a nullable symbol's empty derivations.
 *
 * @param[in] _glr     the parse.
 * @param[in] _symbol  the symbol.
 * @return Its entry in the parse's empty list, or D_INTERNAL_GLR_NONE.
 */
static uint32_t
d_internal_empty_head(
    const struct dj_parsegen_internal_glr* _glr,
    uint32_t                               _symbol
)
{
    return (_symbol < _glr->t->terminal_count)
           ? D_INTERNAL_GLR_NONE
           : _glr->empty_index[_symbol - _glr->t->terminal_count];
}

/**
 * @brief An entry of the parse's empty list.
 *
 * @param[in] _glr    the parse.
 * @param[in] _entry  the entry.
 * @return The entry.
 */
static struct dj_parsegen_internal_glr_empty
d_internal_empty_entry(
    const struct dj_parsegen_internal_glr* _glr,
    uint32_t                               _entry
)
{
    return ((const struct dj_parsegen_internal_glr_empty*)
            _glr->empty.data)[_entry];
}

/**
 * @brief Adds a forest node to its symbol's empty derivations, at the end,
 *        unless it is there or the symbol has as many as the cap allows.
 *
 * @param[in,out] _glr     the parse.
 * @param[in]     _symbol  the symbol.
 * @param[in]     _node    the empty node.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_note_empty(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _symbol,
    uint32_t                         _node
)
{
    uint32_t* link  = &_glr->empty_index[_symbol - _glr->t->terminal_count];
    uint32_t  count = 0u;

    // the symbol's empty values, for the node
    while (*link != D_INTERNAL_GLR_NONE)
    {
        struct dj_parsegen_internal_glr_empty* const entry =
            (struct dj_parsegen_internal_glr_empty*)_glr->empty.data + *link;

        // a node already noted is not noted again
        if (entry->node == _node)
        {
            return 0;
        }

        count++;
        link = &entry->next;
    }

    // a symbol with more empty values than the cap has, here, as many as
    // the parse can hold: the forest would miss some, so the parse is limited
    if (count >= _glr->max_empty)
    {
        _glr->limited = 1;

        return -1;
    }

    const uint32_t made = d_internal_push(_glr,
                                          &_glr->empty);

    // a push the arena refused limits the parse
    if (made == D_INTERNAL_GLR_NONE)
    {
        return -1;
    }

    // the push may have moved the list, so the link is found again
    link = &_glr->empty_index[_symbol - _glr->t->terminal_count];

    while (*link != D_INTERNAL_GLR_NONE)
    {
        struct dj_parsegen_internal_glr_empty* const entry =
            (struct dj_parsegen_internal_glr_empty*)_glr->empty.data + *link;

        link = &entry->next;
    }

    struct dj_parsegen_internal_glr_empty* const entry =
        (struct dj_parsegen_internal_glr_empty*)_glr->empty.data + made;

    entry->symbol = _symbol;
    entry->node   = _node;
    entry->next   = D_INTERNAL_GLR_NONE;
    *link         = made;

    return 0;
}

/**
 * @brief Empties a stamped table: a new stamp frees every slot the last one
 *        filled.
 *
 * @param[in,out] _map  the table.
 */
static void
d_internal_table_clear(
    struct dj_parsegen_internal_glr_table* _map
)
{
    _map->count = 0u;
    _map->stamp++;

    // a stamp that wrapped to 0 would match every slot never filled: the
    // stamps are cleared, and counting starts again at 1
    if (_map->stamp == 0u)
    {
        // a table not made yet has no stamps to clear
        if (_map->slots != NULL)
        {
            memset(_map->slots,
                   0,
                   (size_t)_map->capacity *
                   sizeof(struct dj_parsegen_internal_glr_slot));
        }

        _map->stamp = 1u;
    }

    return;
}

/**
 * @brief Empties the reduction memo for the next reduction: a new stamp frees
 *        every slot the last one filled.
 *
 * @param[in,out] _glr  the parse.
 */
static void
d_internal_memo_clear(
    struct dj_parsegen_internal_glr* _glr
)
{
    _glr->memo.count       = 0u;
    _glr->memo_items.count = 0u;
    d_internal_table_clear(&_glr->memo_map);

    return;
}

/**
 * @brief Doubles a stamped table, re-placing the slots of its current stamp:
 *        the memo's, of the reduction being walked, or the partial
 *        reductions', of the position being reduced at.
 *
 * @param[in,out] _glr  the parse.
 * @param[in,out] _map  the table.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_table_grow(
    struct dj_parsegen_internal_glr*       _glr,
    struct dj_parsegen_internal_glr_table* _map
)
{
    struct dj_parsegen_internal_glr_table* const map      = _map;
    const uint32_t                               capacity =
        (map->capacity > 0u) ? map->capacity * 2u : 256u;
    struct dj_parsegen_internal_glr_slot* const  slots    =
        (struct dj_parsegen_internal_glr_slot*)d_internal_alloc(
            _glr,
            capacity,
            (uint32_t)sizeof(struct dj_parsegen_internal_glr_slot));

    // a table the arena refused limits the parse
    if (!slots)
    {
        return -1;
    }

    // every slot of the current stamp, rehashed into the new table, whose
    // zeroed stamps are all free
    for (uint32_t at = 0u; at < map->capacity; at++)
    {
        // a slot of an earlier reduction is free
        if (map->slots[at].stamp != map->stamp)
        {
            continue;
        }

        uint32_t slot =
            (uint32_t)(d_hash_combine64(map->slots[at].parent,
                                        map->slots[at].label) >> 32) &
            (capacity - 1u);

        // linear probing to the first free slot
        while (slots[slot].stamp == map->stamp)
        {
            slot = (slot + 1u) & (capacity - 1u);
        }

        slots[slot] = map->slots[at];
    }

    map->slots    = slots;
    map->capacity = capacity;

    return 0;
}

/**
 * @brief The trie's entry for a label read after an entry - after the root
 *        when the parent is D_INTERNAL_GLR_NONE - made if the reduction being
 *        walked has not read it there yet.
 *
 * @param[in,out] _glr     the parse.
 * @param[in]     _parent  the entry the label follows.
 * @param[in]     _label   the label.
 * @return The entry, or D_INTERNAL_GLR_NONE when the arena refused.
 */
static uint32_t
d_internal_memo_child(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _parent,
    uint32_t                         _label
)
{
    struct dj_parsegen_internal_glr_table* const map = &_glr->memo_map;

    // the table is kept at most half full
    if ( ((map->count + 1u) * 2u > map->capacity)  &&
         (d_internal_table_grow(_glr,
                                map) != 0) )
    {
        return D_INTERNAL_GLR_NONE;
    }

    uint32_t slot = (uint32_t)(d_hash_combine64(_parent,
                                                _label) >> 32) &
                    (map->capacity - 1u);

    // linear probing through the slots this reduction filled
    while (map->slots[slot].stamp == map->stamp)
    {
        // the same label after the same entry is the same entry
        if ( (map->slots[slot].parent == _parent)  &&
             (map->slots[slot].label == _label)    )
        {
            return map->slots[slot].id;
        }

        slot = (slot + 1u) & (map->capacity - 1u);
    }

    const uint32_t made = d_internal_push(_glr,
                                          &_glr->memo);

    // an entry the arena could not take limits the parse
    if (made == D_INTERNAL_GLR_NONE)
    {
        return D_INTERNAL_GLR_NONE;
    }

    D_INTERNAL_GLR_MEMO(_glr, made).start = D_INTERNAL_GLR_NONE;
    D_INTERNAL_GLR_MEMO(_glr, made).label = _label;
    map->slots[slot].parent               = _parent;
    map->slots[slot].label                = _label;
    map->slots[slot].id                   = made;
    map->slots[slot].stamp                = map->stamp;
    map->count++;

    return made;
}

/**
 * @brief Keeps a forest node the path being recorded delivered a family to,
 *        after the path's children and the nodes before it.
 *
 * @param[in,out] _glr   the parse.
 * @param[in]     _node  the forest node.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_memo_note(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _node
)
{
    const uint32_t item = d_internal_push(_glr,
                                          &_glr->memo_items);

    // a node the arena could not take limits the parse
    if (item == D_INTERNAL_GLR_NONE)
    {
        return -1;
    }

    D_INTERNAL_GLR_ITEM(_glr, item) = _node;
    D_INTERNAL_GLR_MEMO(_glr, _glr->recording).count++;

    return 0;
}

/**
 * @brief Runs the reduce hook over a family's children, when there is one.
 *
 * @param[in,out] _glr         the parse.
 * @param[in]     _production  the production.
 * @param[in]     _children    the children.
 * @param[in]     _count       how many.
 * @param[in]     _start       the span's start.
 * @param[in]     _end         its end.
 * @param[out]    _cost        receives the reduction's cost.
 * @return 1 if the reduction stands, its value in the parse's value buffer; 0
 *         if the hook rejected it.
 */
static int
d_internal_hook(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _production,
    const uint32_t*                  _children,
    uint32_t                         _count,
    uint32_t                         _start,
    uint32_t                         _end,
    uint64_t*                        _cost
)
{
    const void** const pointers = (const void**)_glr->pointers.data;

    *_cost = 0u;

    // without a hook the reduction costs nothing more
    if (!_glr->reduce)
    {
        return 1;
    }

    // the children's values, for the hook
    for (uint32_t at = 0u; at < _count; at++)
    {
        pointers[at] = d_internal_value(
                           _glr,
                           D_INTERNAL_GLR_FNODE(_glr, _children[at]).value);
    }

    memset(_glr->value,
           0,
           _glr->value_size);
    _glr->steps++;

    return (_glr->reduce(_glr->reduce_ctx,
                         _production,
                         _glr->t->production_handle[_production],
                         pointers,
                         _count,
                         _start,
                         _end,
                         _glr->value,
                         _cost) != 0) ? 1 : 0;
}

/**
 * @brief RNGLR's step after a reduction finds its node z: the GSS node for the
 *        goto at the reduction's position gets an edge to `_to` labelled z, and
 *        every reduction that new edge makes possible is queued.
 *
 * @param[in,out] _glr       the parse.
 * @param[in]     _to        the GSS node the reduction reduced to.
 * @param[in]     _symbol    the reduced nonterminal.
 * @param[in]     _label     z.
 * @param[in]     _position  the reduction's position.
 * @param[in]     _length    how many symbols it popped.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_link(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _to,
    uint32_t                         _symbol,
    uint32_t                         _label,
    uint32_t                         _position,
    uint32_t                         _length
)
{
    // the label linked to the node last: the goto, the node and the edge are
    // all there, and so are the reductions they queued
    if (D_INTERNAL_GLR_GNODE(_glr, _to).linked == _label)
    {
        return 0;
    }

    D_INTERNAL_GLR_GNODE(_glr, _to).linked = _label;

    const uint32_t state =
        d_parsegen_tables_goto(_glr->t,
                               D_INTERNAL_GLR_GNODE(_glr, _to).state,
                               _symbol);
    int            made  = 0;

    // no goto on the symbol: the path ends here
    if (state == D_PARSEGEN_LR_NONE)
    {
        return 0;
    }

    const uint32_t from = d_internal_gnode(_glr,
                                           state,
                                           _position,
                                           &made);

    // the node the goto leads to, at the position
    if (from == D_INTERNAL_GLR_NONE)
    {
        return -1;
    }

    const int fresh = d_internal_gedge(_glr,
                                       from,
                                       _to,
                                       _label);

    // an edge the arena refused limits the parse
    if (fresh < 0)
    {
        return -1;
    }

    // a new node has its empty reductions; a new edge through a reduction
    // of some length, the longer ones that start through it
    if ( (made) &&
         (d_internal_reductions_of(_glr,
                                   from,
                                   1,
                                   D_INTERNAL_GLR_NONE,
                                   D_INTERNAL_GLR_NONE) != 0) )
    {
        return -1;
    }

    if ( (fresh == 1)     &&
         (_length != 0u)  &&
         (d_internal_reductions_of(_glr,
                                   from,
                                   0,
                                   _to,
                                   _label) != 0) )
    {
        return -1;
    }

    return 0;
}

/**
 * @brief Delivers one family: through the hook, to its node - an empty
 *        derivation's, or the forest node over the span that the reduction's
 *        goto edge is labelled with.
 *
 * @param[in,out] _glr       the parse.
 * @param[in]     _delivery  where the family goes.
 * @param[in]     _children  its children, the production's length of them.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_apply(
    struct dj_parsegen_internal_glr*                _glr,
    const struct dj_parsegen_internal_glr_delivery* _delivery,
    const uint32_t*                                 _children
)
{
    const uint32_t p     = _delivery->production;
    const uint32_t lhs   = _glr->t->production_lhs[p];
    const uint32_t count = d_parsegen_tables_rhs_length(_glr->t,
                                                        p);
    const uint32_t start = (_delivery->to != D_INTERNAL_GLR_NONE)
                           ? D_INTERNAL_GLR_GNODE(_glr, _delivery->to).position
                           : D_PARSEGEN_NO_POSITION;
    const uint32_t end   = (_delivery->to != D_INTERNAL_GLR_NONE)
                           ? _delivery->position : D_PARSEGEN_NO_POSITION;
    uint64_t       cost  = 0u;

    // the hook may refuse the reduction
    if (!d_internal_hook(_glr,
                         p,
                         _children,
                         count,
                         start,
                         end,
                         &cost))
    {
        return 0;
    }

    const uint32_t node =
        d_internal_fnode(_glr,
                         lhs,
                         start,
                         end,
                         _glr->value,
                         (_delivery->to == D_INTERNAL_GLR_NONE)
                         ? D_PARSEGEN_FOREST_EMPTY
                         : 0u);

    // the forest node and its family, made
    if ( (node == D_INTERNAL_GLR_NONE)                                    ||
         (d_internal_family(_glr,
                            node,
                            p,
                            _children,
                            count,
                            cost) != 0)                      )
    {
        return -1;
    }

    // a path met first in its reduction keeps the node, for its likes
    if ( (_glr->recording != D_INTERNAL_GLR_NONE)  &&
         (d_internal_memo_note(_glr,
                               node) != 0) )
    {
        return -1;
    }

    // an empty reduction is noted for its symbol, not linked
    if (_delivery->to == D_INTERNAL_GLR_NONE)
    {
        return d_internal_note_empty(_glr,
                                     lhs,
                                     node);
    }

    return d_internal_link(_glr,
                           _delivery->to,
                           lhs,
                           node,
                           _delivery->position,
                           _delivery->length);
}

/**
 * @brief Delivers a reduction once for every combination of empty derivations
 *        of the production's symbols after the stack's part.
 *
 * @param[in,out] _glr       the parse.
 * @param[in]     _delivery  where the families go.
 * @param[in,out] _children  the children buffer, its first `length` set.
 * @param[in,out] _cursors   scratch, one entry per symbol of the production.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_tails(
    struct dj_parsegen_internal_glr*                _glr,
    const struct dj_parsegen_internal_glr_delivery* _delivery,
    uint32_t*                                       _children,
    uint32_t*                                       _cursors
)
{
    const struct dj_parsegen_tables* const t     = _glr->t;
    const uint32_t                         p     = _delivery->production;
    const uint32_t                         count =
        d_parsegen_tables_rhs_length(t,
                                     p);

    // each symbol after the path's end is empty: its empty values, in turn
    for (uint32_t at = _delivery->length; at < count; at++)
    {
        _cursors[at] = d_internal_empty_head(
                           _glr,
                           t->rhs[t->production_rhs[p] + at]);

        // a symbol with no empty value ends the reduction
        if (_cursors[at] == D_INTERNAL_GLR_NONE)
        {
            return 0;
        }
    }

    // every combination of the empty values
    for (;;)
    {
        uint32_t at = count;

        // the children after the path's end, from the cursors
        for (uint32_t c = _delivery->length; c < count; c++)
        {
            _children[c] = d_internal_empty_entry(_glr,
                                                  _cursors[c]).node;
        }

        if (d_internal_apply(_glr,
                             _delivery,
                             _children) != 0)
        {
            return -1;
        }

        // the next combination, the last symbol turning fastest
        while (at > _delivery->length)
        {
            at--;
            _cursors[at] = d_internal_empty_entry(_glr,
                                                  _cursors[at]).next;

            // the cursor turned has another value
            if (_cursors[at] != D_INTERNAL_GLR_NONE)
            {
                break;
            }

            _cursors[at] = d_internal_empty_head(
                               _glr,
                               t->rhs[t->production_rhs[p] + at]);

            // every cursor wrapped: every combination is done
            if (at == _delivery->length)
            {
                return 0;
            }
        }

        if (at == count)
        {
            return 0;
        }
    }
}

/**
 * @brief Delivers a path new to its reduction through its empty tails, keeping
 *        the forest nodes its families go to in its memo entry.
 *
 * @param[in,out] _glr       the parse.
 * @param[in]     _delivery  where the path ends and what it reduces.
 * @param[in,out] _children  the children buffer, the path's `length` set.
 * @param[in,out] _cursors   scratch, one entry per symbol of the production.
 * @param[in]     _entry     the path's new entry; D_INTERNAL_GLR_NONE when the
 *                           arena refused it.
 * @param[in]     _start     the position the path began at.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_record(
    struct dj_parsegen_internal_glr*                _glr,
    const struct dj_parsegen_internal_glr_delivery* _delivery,
    uint32_t*                                       _children,
    uint32_t*                                       _cursors,
    uint32_t                                        _entry,
    uint32_t                                        _start
)
{
    // an entry the arena refused limits the parse
    if (_entry == D_INTERNAL_GLR_NONE)
    {
        return -1;
    }

    D_INTERNAL_GLR_MEMO(_glr, _entry).start = _start;
    D_INTERNAL_GLR_MEMO(_glr, _entry).items = _glr->memo_items.count;
    D_INTERNAL_GLR_MEMO(_glr, _entry).count = 0u;
    _glr->recording                         = _entry;

    const int result = d_internal_tails(_glr,
                                        _delivery,
                                        _children,
                                        _cursors);

    _glr->recording = D_INTERNAL_GLR_NONE;

    return result;
}

/**
 * @brief Delivers one path of a reduction through its memo. A path whose
 *        children a path the memo holds had - one through other stack nodes
 *        at the same positions - is linked to the forest nodes that path's
 *        families went to, with no hook run and no node or family sought
 *        again; a new one goes through its empty tails, its nodes kept.
 *
 * @param[in,out] _glr       the parse.
 * @param[in]     _delivery  where the path ends and what it reduces.
 * @param[in,out] _children  the children buffer, the path's `length` set.
 * @param[in,out] _cursors   scratch, one entry per symbol of the production.
 * @param[in]     _prefix    the trie's entry for every child but the first.
 * @param[in,out] _last      in, the entry of the path just before when its
 *                           prefix was this one's, or D_INTERNAL_GLR_NONE;
 *                           out, this path's entry.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_deliver(
    struct dj_parsegen_internal_glr*                _glr,
    const struct dj_parsegen_internal_glr_delivery* _delivery,
    uint32_t*                                       _children,
    uint32_t*                                       _cursors,
    uint32_t                                        _prefix,
    uint32_t*                                       _last
)
{
    const uint32_t start = D_INTERNAL_GLR_GNODE(_glr, _delivery->to).position;

    // the path before, with the same first child too, is the same path's
    // entry, found with no lookup
    if ( (*_last == D_INTERNAL_GLR_NONE)                          ||
         (D_INTERNAL_GLR_MEMO(_glr, *_last).label != _children[0]) )
    {
        *_last = d_internal_memo_child(_glr,
                                       _prefix,
                                       _children[0]);
    }

    // a new path, or an entry the arena refused
    if ( (*_last == D_INTERNAL_GLR_NONE)                                 ||
         (D_INTERNAL_GLR_MEMO(_glr, *_last).start == D_INTERNAL_GLR_NONE) )
    {
        return d_internal_record(_glr,
                                 _delivery,
                                 _children,
                                 _cursors,
                                 *_last,
                                 start);
    }

    const struct dj_parsegen_internal_glr_memo memo =
        D_INTERNAL_GLR_MEMO(_glr, *_last);
    const uint32_t                             lhs  =
        _glr->t->production_lhs[_delivery->production];

    // the same children from another start: delivered in full, not kept
    if (memo.start != start)
    {
        return d_internal_tails(_glr,
                                _delivery,
                                _children,
                                _cursors);
    }

    // a path met before: each of its nodes, linked from where this one ends
    for (uint32_t at = 0u; at < memo.count; at++)
    {
        if (d_internal_link(_glr,
                            _delivery->to,
                            lhs,
                            D_INTERNAL_GLR_ITEM(_glr, memo.items + at),
                            _delivery->position,
                            _delivery->length) != 0)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Delivers a path its reduction's walk found. The walk's first path
 *        goes through its empty tails as ever: most walks have one, and the
 *        memo cannot help it. The second starts the memo - a clear trie, with
 *        this path's labels up to its last edge in it - and every path from
 *        there on goes through d_internal_deliver.
 *
 * @param[in,out] _glr        the parse.
 * @param[in]     _delivery   where the path ends and what it reduces.
 * @param[in]     _level      the depth of the path's last edge.
 * @param[in,out] _delivered  the paths the walk has delivered.
 * @param[in,out] _last       as d_internal_deliver's.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_path(
    struct dj_parsegen_internal_glr*                _glr,
    const struct dj_parsegen_internal_glr_delivery* _delivery,
    uint32_t                                        _level,
    uint32_t*                                       _delivered,
    uint32_t*                                       _last
)
{
    uint32_t* const children = (uint32_t*)_glr->scratch.data;
    uint32_t* const cursors  = children + _glr->scratch.reserved;
    uint32_t* const prefix   = cursors + (2u * _glr->scratch.reserved);

    (*_delivered)++;

    // the walk's first path, as ever
    if (*_delivered == 1u)
    {
        return d_internal_tails(_glr,
                                _delivery,
                                children,
                                cursors);
    }

    // the second starts the memo
    if (*_delivered == 2u)
    {
        d_internal_memo_clear(_glr);
        prefix[0] = D_INTERNAL_GLR_NONE;

        // the trie's entry for each of this path's labels before its last
        for (uint32_t at = 0u; at < _level; at++)
        {
            prefix[at + 1u] =
                d_internal_memo_child(_glr,
                                      prefix[at],
                                      children[_delivery->length - 2u - at]);

            // an entry the arena refused limits the parse
            if (prefix[at + 1u] == D_INTERNAL_GLR_NONE)
            {
                return -1;
            }
        }
    }

    return d_internal_deliver(_glr,
                              _delivery,
                              children,
                              cursors,
                              prefix[_level],
                              _last);
}

/**
 * @brief RNGLR's walk for a reduction longer than one: every path of its
 *        length less one from where its first edge led, each delivered.
 *
 * @param[in,out] _glr       the parse.
 * @param[in,out] _delivery  the reduction; `to` is set for each path.
 * @param[in]     _node      the node the first edge led to.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_walk(
    struct dj_parsegen_internal_glr*          _glr,
    struct dj_parsegen_internal_glr_delivery* _delivery,
    uint32_t                                  _node
)
{
    const uint32_t  length    = _delivery->length;
    uint32_t* const children  = (uint32_t*)_glr->scratch.data;
    uint32_t* const path      = children + (2u * _glr->scratch.reserved);
    uint32_t* const prefix    = path + _glr->scratch.reserved;
    uint32_t        level     = 0u;
    uint32_t        last      = D_INTERNAL_GLR_NONE;
    uint32_t        delivered = 0u;
    uint32_t        e         = D_INTERNAL_GLR_GNODE(_glr, _node).edges;

    // depth first along the stack's edges; path[level] is the edge taken at
    // each depth, prefix[level] the trie's entry for the labels before it
    // once the memo has started, and the labels fill the children from the
    // right
    for (;;)
    {
        // a level whose edges are done goes back one
        if (e == D_INTERNAL_GLR_NONE)
        {
            // back at the top: every path is done
            if (level == 0u)
            {
                return 0;
            }

            level--;
            last = D_INTERNAL_GLR_NONE;
            e    = D_INTERNAL_GLR_GEDGE(_glr, path[level]).next;

            continue;
        }

        path[level]                   = e;
        children[length - 2u - level] = D_INTERNAL_GLR_GEDGE(_glr, e).label;

        // a path of the full length is delivered
        if (level + 2u == length)
        {
            _delivery->to = D_INTERNAL_GLR_GEDGE(_glr, e).target;

            if (d_internal_path(_glr,
                                _delivery,
                                level,
                                &delivered,
                                &last) != 0)
            {
                return -1;
            }

            e = D_INTERNAL_GLR_GEDGE(_glr, e).next;

            continue;
        }

        prefix[level + 1u] = (delivered >= 2u)
                             ? d_internal_memo_child(
                                   _glr,
                                   prefix[level],
                                   children[length - 2u - level])
                             : 0u;

        // a trie entry the arena refused limits the parse
        if (prefix[level + 1u] == D_INTERNAL_GLR_NONE)
        {
            return -1;
        }

        e = D_INTERNAL_GLR_GNODE(_glr,
                                 D_INTERNAL_GLR_GEDGE(_glr, e).target).edges;
        level++;
    }
}

/**
 * @brief Delivers a reduction of length 0: links its symbol's empty nodes.
 *
 * @param[in,out] _glr       the parse.
 * @param[in]     _position  the position.
 * @param[in]     _node      the stack node the reduction is from.
 * @param[in]     _lhs       its symbol.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_reduce_empty(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _position,
    uint32_t                         _node,
    uint32_t                         _lhs
)
{
    // each empty value of the symbol, linked
    for (uint32_t e = d_internal_empty_head(_glr,
                                            _lhs);
         e != D_INTERNAL_GLR_NONE;
         e = d_internal_empty_entry(_glr,
                                    e).next)
    {
        if (d_internal_link(
                _glr,
                _node,
                _lhs,
                d_internal_empty_entry(_glr,
                                       e).node,
                _position,
                0u) != 0)
        {
            return -1;
        }
    }

    return 0;
}

#if (D_INTERNAL_PARSEGEN_GLR_BINARIZED == 1)

/**
 * @brief Whether the slider binarizes a production: one of `from` symbols or
 *        more.
 *
 * @param[in] _glr         the parse.
 * @param[in] _production  the production.
 * @return 1 if it is walked an edge at a time; 0 if it is kept whole.
 */
static int
d_internal_binarized(
    const struct dj_parsegen_internal_glr* _glr,
    uint32_t                               _production
)
{
    return ( (_glr->from != D_PARSEGEN_BINARIZE_NEVER)               &&
             (d_parsegen_tables_rhs_length(_glr->t,
                                           _production) >= _glr->from) )
           ? 1 : 0;
}

/**
 * @brief An entry of the parse's list of empty tails.
 *
 * @param[in] _glr    the parse.
 * @param[in] _entry  the entry.
 * @return The entry: its node, and the next entry of its list.
 */
static struct dj_parsegen_internal_glr_empty
d_internal_tail_entry(
    const struct dj_parsegen_internal_glr* _glr,
    uint32_t                               _entry
)
{
    return ((const struct dj_parsegen_internal_glr_empty*)
            _glr->tail_items.data)[_entry];
}

/**
 * @brief How many values a node carries: an intermediate node, one for each
 *        symbol after its dot; any other node, its own.
 *
 * @param[in] _glr   the parse.
 * @param[in] _node  the node.
 * @return The count.
 */
static uint32_t
d_internal_values_of(
    const struct dj_parsegen_internal_glr* _glr,
    uint32_t                               _node
)
{
    const struct dj_parsegen_forest_node* const node =
        &D_INTERNAL_GLR_FNODE(_glr, _node);

    return ((node->flags & D_PARSEGEN_FOREST_INTERMEDIATE) != 0u)
           ? d_parsegen_tables_rhs_length(_glr->t,
                                          node->symbol) - node->edge
           : 1u;
}

/**
 * @brief Stores a run of values in the parse's values, one after another,
 *        returning the first's offset; with no values, nothing is stored.
 *
 * @param[in,out] _glr    the parse.
 * @param[in]     _run    the values' bytes; may be NULL with no values.
 * @param[in]     _count  how many values.
 * @return The offset, or D_INTERNAL_GLR_NONE when the arena refused.
 */
static uint32_t
d_internal_store_run(
    struct dj_parsegen_internal_glr* _glr,
    const unsigned char*             _run,
    uint32_t                         _count
)
{
    uint32_t first = 0u;

    // a parse without values stores none
    if (_glr->value_size == 0u)
    {
        return 0u;
    }

    // each value at the next offset, the first's kept
    for (uint32_t at = 0u; at < _count; at++)
    {
        const uint32_t offset = d_internal_store(_glr,
                                                 _run +
                                                 ((size_t)at *
                                                  _glr->value_size));

        // a value the arena refused limits the parse
        if (offset == D_INTERNAL_GLR_NONE)
        {
            return D_INTERNAL_GLR_NONE;
        }

        first = (at == 0u) ? offset : first;
    }

    return first;
}

/**
 * @brief The values of a node, then of the node after it, side by side in
 *        the parse's run buffer: the values an intermediate node for the two
 *        is keyed by.
 *
 * @param[in,out] _glr    the parse.
 * @param[in]     _left   the first node.
 * @param[in]     _right  the node after it, intermediate or not.
 * @return The buffer, or NULL with no values.
 */
static const unsigned char*
d_internal_join(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _left,
    uint32_t                         _right
)
{
    const size_t size = _glr->value_size;

    // a parse without values keys by none
    if (size == 0u)
    {
        return NULL;
    }

    memcpy(_glr->run,
           d_internal_value(_glr,
                            D_INTERNAL_GLR_FNODE(_glr, _left).value),
           size);
    memcpy(_glr->run + size,
           d_internal_value(_glr,
                            D_INTERNAL_GLR_FNODE(_glr, _right).value),
           (size_t)d_internal_values_of(_glr,
                                        _right) * size);

    return _glr->run;
}

/**
 * @brief The intermediate node for a production's symbols after a dot, over a
 *        span, with their values, made if there is none.
 *
 * @param[in,out] _glr         the parse.
 * @param[in]     _production  the production.
 * @param[in]     _dot         the dot: how many of its symbols come before.
 * @param[in]     _start       the span's start, or D_PARSEGEN_NO_POSITION
 *                             for an empty tail.
 * @param[in]     _end         its end, or D_PARSEGEN_NO_POSITION.
 * @param[in]     _run         the values of the symbols after the dot, in
 *                             order; NULL with no values.
 * @return The node, or D_INTERNAL_GLR_NONE when the parse is limited.
 */
static uint32_t
d_internal_inter(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _production,
    uint32_t                         _dot,
    uint32_t                         _start,
    uint32_t                         _end,
    const unsigned char*             _run
)
{
    const uint32_t count  = d_parsegen_tables_rhs_length(_glr->t,
                                                         _production) - _dot;
    const size_t   bytes  = (_run != NULL)
                            ? (size_t)count * _glr->value_size : 0u;
    const uint64_t key    =
        d_hash_combine64(
            d_hash_combine64(
                d_hash_combine64(
                    d_hash_combine64(
                        d_hash_fnv1a64_bytes(D_HASH_FNV1A64_BASIS,
                                             _run,
                                             bytes),
                        _production),
                    _dot),
                _start),
            _end);
    uint32_t       cursor = 0u;
    uint32_t       found  = 0u;

    // the intermediate node for the production and dot over the span with the
    // values, if there is one
    while ((found = d_internal_map_next(&_glr->inter_map,
                                        key,
                                        &cursor)) !=
           D_INTERNAL_GLR_NONE)
    {
        const struct dj_parsegen_forest_node* const node =
            &D_INTERNAL_GLR_FNODE(_glr, found);

        // the same production, dot, span and values is the same node
        if ( (node->symbol == _production)  &&
             (node->edge == _dot)           &&
             (node->start == _start)        &&
             (node->end == _end)            &&
             ( (bytes == 0u) ||
               (memcmp(d_internal_value(_glr,
                                        node->value),
                       _run,
                       bytes) == 0) )       )
        {
            return found;
        }
    }

    // a new node past its cap limits the parse
    if (d_internal_counted(_glr))
    {
        return D_INTERNAL_GLR_NONE;
    }

    const uint32_t value = d_internal_store_run(_glr,
                                                _run,
                                                count);
    const uint32_t made  = (value != D_INTERNAL_GLR_NONE)
                           ? d_internal_push(_glr,
                                             &_glr->fnodes)
                           : D_INTERNAL_GLR_NONE;

    // the new node, made and keyed
    if ( (made == D_INTERNAL_GLR_NONE)                                    ||
         (d_internal_map_insert(_glr,
                                &_glr->inter_map,
                                key,
                                made) != 0)                  )
    {
        return D_INTERNAL_GLR_NONE;
    }

    struct dj_parsegen_forest_node* const node =
        &D_INTERNAL_GLR_FNODE(_glr, made);

    node->symbol       = _production;
    node->start        = _start;
    node->end          = _end;
    node->flags        = (_start == D_PARSEGEN_NO_POSITION)
                         ? (D_PARSEGEN_FOREST_INTERMEDIATE |
                            D_PARSEGEN_FOREST_EMPTY)
                         : D_PARSEGEN_FOREST_INTERMEDIATE;
    node->value        = value;
    node->edge         = _dot;
    node->first_family = D_INTERNAL_GLR_NONE;
    _glr->inters++;

    return made;
}

/**
 * @brief Gives a node a family of two children, unless it has it; an
 *        intermediate node's families cost nothing, and are counted with
 *        the intermediate nodes.
 *
 * @param[in,out] _glr         the parse.
 * @param[in]     _owner       the node.
 * @param[in]     _production  the production.
 * @param[in]     _left        the first child.
 * @param[in]     _right       the second.
 * @param[in]     _cost        what the family costs.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_pair(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _owner,
    uint32_t                         _production,
    uint32_t                         _left,
    uint32_t                         _right,
    uint64_t                         _cost
)
{
    const uint32_t before = _glr->families.count;
    uint32_t       children[2];

    children[0] = _left;
    children[1] = _right;

    // the family, unless the node has it
    if (d_internal_family(_glr,
                          _owner,
                          _production,
                          children,
                          2u,
                          _cost) != 0)
    {
        return -1;
    }

    // one new on an intermediate node is counted with them
    if ( (_glr->families.count != before)                        &&
         ((D_INTERNAL_GLR_FNODE(_glr, _owner).flags &
           D_PARSEGEN_FOREST_INTERMEDIATE) != 0u)                )
    {
        _glr->inters++;
    }

    return 0;
}

/**
 * @brief The intermediate node for a node and the node after it, keyed by
 *        their values, with the family of the two.
 *
 * @param[in,out] _glr         the parse.
 * @param[in]     _production  the production.
 * @param[in]     _dot         the dot before `_left`'s symbol.
 * @param[in]     _start       the span's start, or D_PARSEGEN_NO_POSITION.
 * @param[in]     _end         its end, or D_PARSEGEN_NO_POSITION.
 * @param[in]     _left        the node of the symbol after the dot.
 * @param[in]     _right       the node for the symbols after that one.
 * @return The node, or D_INTERNAL_GLR_NONE when the parse is limited.
 */
static uint32_t
d_internal_suffix(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _production,
    uint32_t                         _dot,
    uint32_t                         _start,
    uint32_t                         _end,
    uint32_t                         _left,
    uint32_t                         _right
)
{
    const uint32_t inter = d_internal_inter(_glr,
                                            _production,
                                            _dot,
                                            _start,
                                            _end,
                                            d_internal_join(_glr,
                                                            _left,
                                                            _right));

    // the node, and its family of the two
    if ( (inter == D_INTERNAL_GLR_NONE)                       ||
         (d_internal_pair(_glr,
                          inter,
                          _production,
                          _left,
                          _right,
                          0u) != 0)                           )
    {
        return D_INTERNAL_GLR_NONE;
    }

    return inter;
}

/**
 * @brief Notes a node in a list of tails, unless it is there.
 *
 * @param[in,out] _glr   the parse.
 * @param[in,out] _head  the list's first entry.
 * @param[in]     _node  the node.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_tail_note(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t*                        _head,
    uint32_t                         _node
)
{
    // the list, for the node
    for (uint32_t at = *_head;
         at != D_INTERNAL_GLR_NONE;
         at = d_internal_tail_entry(_glr,
                                    at).next)
    {
        // a tail noted once is noted once
        if (d_internal_tail_entry(_glr,
                                  at).node == _node)
        {
            return 0;
        }
    }

    const uint32_t made = d_internal_push(_glr,
                                          &_glr->tail_items);

    // a push the arena refused limits the parse
    if (made == D_INTERNAL_GLR_NONE)
    {
        return -1;
    }

    struct dj_parsegen_internal_glr_empty* const entry =
        (struct dj_parsegen_internal_glr_empty*)_glr->tail_items.data + made;

    entry->node = _node;
    entry->next = *_head;
    *_head      = made;

    return 0;
}

/**
 * @brief One combination's empty tail: from the last two symbols back to the
 *        dot, each intermediate node its first symbol's empty value before
 *        the tail after it.
 *
 * @param[in,out] _glr         the parse.
 * @param[in]     _production  the production.
 * @param[in]     _dot         the dot.
 * @param[in]     _cursors     each symbol's empty value in the combination, by
 *                             its place in the production.
 * @return The tail's node, or D_INTERNAL_GLR_NONE when the parse is limited.
 */
static uint32_t
d_internal_tail_chain(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _production,
    uint32_t                         _dot,
    const uint32_t*                  _cursors
)
{
    const uint32_t count = d_parsegen_tables_rhs_length(_glr->t,
                                                        _production);
    uint32_t       right = d_internal_empty_entry(_glr,
                                                  _cursors[count - 1u]).node;

    // from the symbol before the last back to the dot
    for (uint32_t at = count - 1u; at > _dot; at--)
    {
        right = d_internal_suffix(
                    _glr,
                    _production,
                    at - 1u,
                    D_PARSEGEN_NO_POSITION,
                    D_PARSEGEN_NO_POSITION,
                    d_internal_empty_entry(_glr,
                                           _cursors[at - 1u]).node,
                    right);

        // a node the parse could not take ends the chain
        if (right == D_INTERNAL_GLR_NONE)
        {
            return D_INTERNAL_GLR_NONE;
        }
    }

    return right;
}

/**
 * @brief The empty tails of a binarized production after a dot: the shared
 *        intermediate nodes for its symbols after it, every one empty, one
 *        for each combination of their empty values that differs in value.
 *
 * @param[in,out] _glr         the parse.
 * @param[in]     _production  the production.
 * @param[in]     _dot         the dot; at most its length less two.
 * @param[out]    _head        receives the first of the tails' list, or
 *                             D_INTERNAL_GLR_NONE where a symbol after the dot
 *                             has no empty value.
 * @return 0 on success; -1 when the parse is limited.
 *
 * Without values every combination is the one node. While the empty
 * derivations are being found, each call makes the tails of the values
 * found so far; once they are settled, each list is kept.
 */
static int
d_internal_tail(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _production,
    uint32_t                         _dot,
    uint32_t*                        _head
)
{
    const struct dj_parsegen_tables* const t       = _glr->t;
    const uint32_t                         base    =
        t->production_rhs[_production];
    const uint32_t                         count   =
        d_parsegen_tables_rhs_length(t,
                                     _production);
    uint32_t* const                        cursors =
        (uint32_t*)_glr->scratch.data + _glr->scratch.reserved;

    *_head = D_INTERNAL_GLR_NONE;

    // a list made since the empty derivations settled is kept
    if ( (_glr->settled)                                     &&
         (_glr->tails[base + _dot] != D_INTERNAL_GLR_NONE) )
    {
        *_head = _glr->tails[base + _dot];

        return 0;
    }

    // each symbol from the dot on starts at its first empty value
    for (uint32_t at = _dot; at < count; at++)
    {
        cursors[at] = d_internal_empty_head(_glr,
                                            t->rhs[base + at]);

        // a symbol with no empty value: no tail
        if (cursors[at] == D_INTERNAL_GLR_NONE)
        {
            return 0;
        }
    }

    // every combination, the last symbol turning fastest
    for (uint32_t at = count; at > _dot; )
    {
        const uint32_t tail = d_internal_tail_chain(_glr,
                                                    _production,
                                                    _dot,
                                                    cursors);

        // the combination's tail, noted once
        if ( (tail == D_INTERNAL_GLR_NONE)                  ||
             (d_internal_tail_note(_glr,
                                   _head,
                                   tail) != 0)              )
        {
            return -1;
        }

        // the next combination: a cursor that wraps turns the one before it
        for (at = count; at > _dot; at--)
        {
            cursors[at - 1u] = d_internal_empty_entry(_glr,
                                                      cursors[at - 1u]).next;

            // the cursor turned has another value
            if (cursors[at - 1u] != D_INTERNAL_GLR_NONE)
            {
                break;
            }

            cursors[at - 1u] = d_internal_empty_head(_glr,
                                                     t->rhs[base + at - 1u]);
        }
    }

    // settled, the list is kept
    if (_glr->settled)
    {
        _glr->tails[base + _dot] = *_head;
    }

    return 0;
}

/**
 * @brief Offers the hook a binarized production's whole run: the first
 *        symbol's value, then the values of the intermediate node for the
 *        rest.
 *
 * @param[in,out] _glr         the parse, with a hook.
 * @param[in]     _production  the production.
 * @param[in]     _left        the first symbol's node.
 * @param[in]     _right       the intermediate node for the rest.
 * @param[in]     _start       the span's start.
 * @param[in]     _end         its end.
 * @param[out]    _cost        receives the reduction's cost.
 * @return 1 if the reduction stands, its value in the parse's value buffer; 0
 *         if the hook rejected it.
 */
static int
d_internal_offer(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _production,
    uint32_t                         _left,
    uint32_t                         _right,
    uint32_t                         _start,
    uint32_t                         _end,
    uint64_t*                        _cost
)
{
    const void** const   pointers = (const void**)_glr->pointers.data;
    const uint32_t       count    = d_internal_values_of(_glr,
                                                         _right);
    const unsigned char* run      =
        d_internal_value(_glr,
                         D_INTERNAL_GLR_FNODE(_glr, _right).value);

    *_cost      = 0u;
    pointers[0] = d_internal_value(_glr,
                                   D_INTERNAL_GLR_FNODE(_glr, _left).value);

    // the rest's values, one after another from the intermediate node's
    for (uint32_t at = 0u; at < count; at++)
    {
        pointers[at + 1u] = run + ((size_t)at * _glr->value_size);
    }

    memset(_glr->value,
           0,
           _glr->value_size);
    _glr->steps++;

    return (_glr->reduce(_glr->reduce_ctx,
                         _production,
                         _glr->t->production_handle[_production],
                         pointers,
                         count + 1u,
                         _start,
                         _end,
                         _glr->value,
                         _cost) != 0) ? 1 : 0;
}

/**
 * @brief The slot of a stamped table for a pair, the table grown first: 1 if
 *        the pair is there, 0 if the slot is free for it.
 *
 * @param[in,out] _glr     the parse.
 * @param[in,out] _map     the table.
 * @param[in]     _parent  the pair's first.
 * @param[in]     _label   its second.
 * @param[out]    _slot    receives the slot.
 * @return 1 found; 0 not; -1 when the arena refused.
 */
static int
d_internal_table_find(
    struct dj_parsegen_internal_glr*       _glr,
    struct dj_parsegen_internal_glr_table* _map,
    uint32_t                               _parent,
    uint32_t                               _label,
    uint32_t*                              _slot
)
{
    // the table is kept at most half full
    if ( ((_map->count + 1u) * 2u > _map->capacity)  &&
         (d_internal_table_grow(_glr,
                                _map) != 0) )
    {
        return -1;
    }

    uint32_t slot = (uint32_t)(d_hash_combine64(_parent,
                                                _label) >> 32) &
                    (_map->capacity - 1u);

    // linear probing through the slots this stamp filled
    while (_map->slots[slot].stamp == _map->stamp)
    {
        // the same pair
        if ( (_map->slots[slot].parent == _parent)  &&
             (_map->slots[slot].label == _label)    )
        {
            *_slot = slot;

            return 1;
        }

        slot = (slot + 1u) & (_map->capacity - 1u);
    }

    *_slot = slot;

    return 0;
}

/**
 * @brief Fills a stamped table's free slot with a pair and an id.
 *
 * @param[in,out] _map     the table.
 * @param[in]     _slot    the slot, as d_internal_table_find gave it.
 * @param[in]     _parent  the pair's first.
 * @param[in]     _label   its second.
 * @param[in]     _id      the id.
 */
static void
d_internal_table_fill(
    struct dj_parsegen_internal_glr_table* _map,
    uint32_t                               _slot,
    uint32_t                               _parent,
    uint32_t                               _label,
    uint32_t                               _id
)
{
    _map->slots[_slot].parent = _parent;
    _map->slots[_slot].label  = _label;
    _map->slots[_slot].id     = _id;
    _map->slots[_slot].stamp  = _map->stamp;
    _map->count++;

    return;
}

/**
 * @brief The node a binarized production's completion makes: its first
 *        symbol's node and the intermediate node for the rest, offered to the
 *        hook where there is one; a hooked completion met already at the
 *        position, or among the empty derivations, gives the node it made, or
 *        its refusal, unasked.
 *
 * @param[in,out] _glr         the parse.
 * @param[in]     _production  the production.
 * @param[in]     _start       the span's start, or D_PARSEGEN_NO_POSITION.
 * @param[in]     _end         its end, or D_PARSEGEN_NO_POSITION.
 * @param[in]     _left        the first symbol's node.
 * @param[in]     _right       the intermediate node for the rest.
 * @param[out]    _node        receives the node, or D_INTERNAL_GLR_NONE where
 *                             the hook refused.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_completed(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _production,
    uint32_t                         _start,
    uint32_t                         _end,
    uint32_t                         _left,
    uint32_t                         _right,
    uint32_t*                        _node
)
{
    const int cached = (_glr->reduce != NULL);
    uint32_t  slot   = 0u;
    uint64_t  cost   = 0u;

    *_node = D_INTERNAL_GLR_NONE;

    // a hooked completion met already at this position is not offered again
    if (cached)
    {
        const int found = d_internal_table_find(_glr,
                                                &_glr->completed,
                                                _left,
                                                _right,
                                                &slot);

        // met already: its node, or its refusal; or the arena refused
        if (found != 0)
        {
            *_node = (found > 0) ? _glr->completed.slots[slot].id
                                 : D_INTERNAL_GLR_NONE;

            return (found > 0) ? 0 : -1;
        }
    }

    // the hook, where there is one, may refuse the reduction
    if ( (!_glr->reduce)                         ||
         (d_internal_offer(_glr,
                           _production,
                           _left,
                           _right,
                           _start,
                           _end,
                           &cost))               )
    {
        *_node = d_internal_fnode(_glr,
                                  _glr->t->production_lhs[_production],
                                  _start,
                                  _end,
                                  _glr->value,
                                  (_start == D_PARSEGEN_NO_POSITION)
                                  ? D_PARSEGEN_FOREST_EMPTY
                                  : 0u);

        // the node and its family, which carries the reduction's cost
        if ( (*_node == D_INTERNAL_GLR_NONE)                ||
             (d_internal_pair(_glr,
                              *_node,
                              _production,
                              _left,
                              _right,
                              cost) != 0)                   )
        {
            return -1;
        }
    }

    // a hooked completion is kept for the position, refused or not
    if (cached)
    {
        d_internal_table_fill(&_glr->completed,
                              slot,
                              _left,
                              _right,
                              *_node);
    }

    return 0;
}

/**
 * @brief Completes a binarized production, linking the node it makes to the
 *        stack node it reduces to - or, for an empty derivation, noting it for
 *        its symbol.
 *
 * @param[in,out] _glr         the parse.
 * @param[in]     _production  the production.
 * @param[in]     _to          the stack node it reduces to, or
 *                             D_INTERNAL_GLR_NONE for an empty derivation.
 * @param[in]     _position    the position it ends at.
 * @param[in]     _left        the first symbol's node.
 * @param[in]     _right       the intermediate node for the rest.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_complete(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _production,
    uint32_t                         _to,
    uint32_t                         _position,
    uint32_t                         _left,
    uint32_t                         _right
)
{
    const uint32_t lhs  = _glr->t->production_lhs[_production];
    uint32_t       node = D_INTERNAL_GLR_NONE;

    // the node, unless the hook refused it
    if (d_internal_completed(_glr,
                             _production,
                             (_to != D_INTERNAL_GLR_NONE)
                             ? D_INTERNAL_GLR_GNODE(_glr, _to).position
                             : D_PARSEGEN_NO_POSITION,
                             (_to != D_INTERNAL_GLR_NONE)
                             ? _position : D_PARSEGEN_NO_POSITION,
                             _left,
                             _right,
                             &node) != 0)
    {
        return -1;
    }

    // a refused reduction leaves nothing to link
    if (node == D_INTERNAL_GLR_NONE)
    {
        return 0;
    }

    // an empty derivation is noted for its symbol, not linked
    if (_to == D_INTERNAL_GLR_NONE)
    {
        return d_internal_note_empty(_glr,
                                     lhs,
                                     node);
    }

    return d_internal_link(_glr,
                           _to,
                           lhs,
                           node,
                           _position,
                           1u);
}

/**
 * @brief Notes a partial reduction at the position being reduced at: the
 *        first to reach a stack node with an intermediate node is walked on
 *        from; any other has only given the node its family.
 *
 * @param[in,out] _glr    the parse.
 * @param[in]     _node   the stack node.
 * @param[in]     _inter  the intermediate node.
 * @return 0 on success, walked before or not; -1 when the parse is limited.
 */
static int
d_internal_partial(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _node,
    uint32_t                         _inter
)
{
    uint32_t  slot  = 0u;
    const int found = d_internal_table_find(_glr,
                                            &_glr->partial_map,
                                            _node,
                                            _inter,
                                            &slot);

    // reached already: walked on, or to be
    if (found != 0)
    {
        return (found > 0) ? 0 : -1;
    }

    // a position past its cap of partial reductions limits the parse
    if (_glr->partial_map.count >= _glr->max_partials)
    {
        _glr->limited = 1;

        return -1;
    }

    const uint32_t made = d_internal_push(_glr,
                                          &_glr->partials);

    // one the arena could not take limits the parse
    if (made == D_INTERNAL_GLR_NONE)
    {
        return -1;
    }

    D_INTERNAL_GLR_PARTIAL(_glr, made).node  = _node;
    D_INTERNAL_GLR_PARTIAL(_glr, made).inter = _inter;
    d_internal_table_fill(&_glr->partial_map,
                          slot,
                          _node,
                          _inter,
                          made);
    _glr->steps++;

    return 0;
}

/**
 * @brief Crosses each edge down from a stack node for a binarized production:
 *        where the edge's symbol is the first, the production is complete;
 *        otherwise the symbols crossed are an intermediate node with a new
 *        family, and a partial reduction at the node the edge leads to.
 *
 * @param[in,out] _glr         the parse.
 * @param[in]     _production  the production.
 * @param[in]     _left        how many of its symbols are still to cross.
 * @param[in]     _suffix      the node for the symbols after them.
 * @param[in]     _node        the stack node.
 * @param[in]     _position    the position being reduced at.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_cross(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _production,
    uint32_t                         _left,
    uint32_t                         _suffix,
    uint32_t                         _node,
    uint32_t                         _position
)
{
    // each edge down from the node: the symbol before the suffix
    for (uint32_t e = D_INTERNAL_GLR_GNODE(_glr, _node).edges;
         e != D_INTERNAL_GLR_NONE;
         e = D_INTERNAL_GLR_GEDGE(_glr, e).next)
    {
        const uint32_t label  = D_INTERNAL_GLR_GEDGE(_glr, e).label;
        const uint32_t target = D_INTERNAL_GLR_GEDGE(_glr, e).target;

        // the production's first symbol: the reduction is complete
        if (_left == 1u)
        {
            if (d_internal_complete(_glr,
                                    _production,
                                    target,
                                    _position,
                                    label,
                                    _suffix) != 0)
            {
                return -1;
            }

            continue;
        }

        const uint32_t inter =
            d_internal_suffix(_glr,
                              _production,
                              _left - 1u,
                              D_INTERNAL_GLR_GNODE(_glr, target).position,
                              _position,
                              label,
                              _suffix);

        // the symbols crossed, and the walk on from the node below
        if ( (inter == D_INTERNAL_GLR_NONE)                  ||
             (d_internal_partial(_glr,
                                 target,
                                 inter) != 0)                )
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Walks on from every partial reduction noted and not yet walked, the
 *        last first, until none is left.
 *
 * @param[in,out] _glr       the parse.
 * @param[in]     _position  the position being reduced at.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_walk_on(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _position
)
{
    // the partial reductions still to walk on
    while (_glr->partials.count > 0u)
    {
        const struct dj_parsegen_internal_glr_partial partial =
            D_INTERNAL_GLR_PARTIAL(_glr, _glr->partials.count - 1u);
        const uint32_t production =
            D_INTERNAL_GLR_FNODE(_glr, partial.inter).symbol;
        const uint32_t dot        =
            D_INTERNAL_GLR_FNODE(_glr, partial.inter).edge;

        _glr->partials.count--;

        // the dot is how many symbols are still to cross
        if (d_internal_cross(_glr,
                             production,
                             dot,
                             partial.inter,
                             partial.node,
                             _position) != 0)
        {
            _glr->partials.count = 0u;

            return -1;
        }
    }

    return 0;
}

/**
 * @brief Gives a right-nulled reduction's last symbol from the stack each
 *        empty tail it leaves out: the node for the symbols from it on, and
 *        a partial reduction there, or the completed production where the
 *        stack gave one symbol.
 *
 * @param[in,out] _glr       the parse.
 * @param[in]     _position  the position.
 * @param[in]     _r         the reduction; shorter than its production.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_nulled(
    struct dj_parsegen_internal_glr*                 _glr,
    uint32_t                                         _position,
    const struct dj_parsegen_internal_glr_reduction* _r
)
{
    const struct dj_parsegen_tables* const t      = _glr->t;
    const uint32_t                         count  =
        d_parsegen_tables_rhs_length(t,
                                     _r->production);
    const int                              single = (count - _r->length == 1u);
    uint32_t                               e      = D_INTERNAL_GLR_NONE;

    // one symbol left out: its empty values; more: their shared tails
    if (single)
    {
        e = d_internal_empty_head(
                _glr,
                t->rhs[t->production_rhs[_r->production] + count - 1u]);
    }
    else if (d_internal_tail(_glr,
                             _r->production,
                             _r->length,
                             &e) != 0)
    {
        return -1;
    }

    // each of them, after the stack's last symbol
    for (; e != D_INTERNAL_GLR_NONE;
         e = (single) ? d_internal_empty_entry(_glr,
                                               e).next
                      : d_internal_tail_entry(_glr,
                                              e).next)
    {
        const uint32_t right = (single)
                               ? d_internal_empty_entry(_glr,
                                                        e).node
                               : d_internal_tail_entry(_glr,
                                                       e).node;

        // the stack gave one symbol: the production is complete
        if (_r->length == 1u)
        {
            if (d_internal_complete(_glr,
                                    _r->production,
                                    _r->node,
                                    _position,
                                    _r->label,
                                    right) != 0)
            {
                return -1;
            }

            continue;
        }

        const uint32_t inter =
            d_internal_suffix(_glr,
                              _r->production,
                              _r->length - 1u,
                              D_INTERNAL_GLR_GNODE(_glr, _r->node).position,
                              _position,
                              _r->label,
                              right);

        // the node for the symbols from the stack's last on, and the walk on
        // from its node
        if ( (inter == D_INTERNAL_GLR_NONE)                  ||
             (d_internal_partial(_glr,
                                 _r->node,
                                 inter) != 0)                )
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief BRNGLR's reducer, for a pending reduction by a binarized production:
 *        from the node its first edge led to, it crosses one edge at a time,
 *        through partial reductions, until each reaches the production's first
 *        symbol.
 *
 * @param[in,out] _glr       the parse.
 * @param[in]     _position  the position.
 * @param[in]     _r         the reduction; of length 1 or more.
 * @return 0 on success; -1 when the parse is limited.
 *
 * A reduction of the whole production crosses on from its node, the first
 * edge's label the last symbol's node; a right-nulled one gives the stack's
 * last symbol each empty tail first, and then the partial reductions at its
 * node are walked on from, unless they were reached already at this position.
 */
static int
d_internal_reduce_binarized(
    struct dj_parsegen_internal_glr*                 _glr,
    uint32_t                                         _position,
    const struct dj_parsegen_internal_glr_reduction* _r
)
{
    const uint32_t count = d_parsegen_tables_rhs_length(_glr->t,
                                                        _r->production);

    // the whole production on the stack: the last symbol's node is the
    // suffix; a right-nulled one: its empty tails first
    if ( ( (_r->length == count) &&
           (d_internal_cross(_glr,
                             _r->production,
                             count - 1u,
                             _r->label,
                             _r->node,
                             _position) != 0) )                 ||
         ( (_r->length < count) &&
           (d_internal_nulled(_glr,
                              _position,
                              _r) != 0) )                       )
    {
        _glr->partials.count = 0u;

        return -1;
    }

    return d_internal_walk_on(_glr,
                              _position);
}

/**
 * @brief An empty derivation of a binarized production: each empty value of
 *        its first symbol, with each empty tail of the rest; again while it
 *        finds empty values, so a value it gives one of its own symbols is
 *        used in the same round, as the whole walk's cursors use one.
 *
 * @param[in,out] _glr         the parse.
 * @param[in]     _production  the production; every symbol a nullable
 *                             nonterminal.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_empty_binarized(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _production
)
{
    const struct dj_parsegen_tables* const t      = _glr->t;
    uint32_t                               head   = D_INTERNAL_GLR_NONE;
    uint32_t                               before = 0u;

    // until a pass finds no empty value
    do
    {
        before = _glr->empty.count;

        // the rest's empty tails; none where a symbol has no empty value yet
        if (d_internal_tail(_glr,
                            _production,
                            1u,
                            &head) != 0)
        {
            return -1;
        }

        // each empty value of the first symbol
        for (uint32_t e = d_internal_empty_head(
                              _glr,
                              t->rhs[t->production_rhs[_production]]);
             ( (head != D_INTERNAL_GLR_NONE) &&
               (e != D_INTERNAL_GLR_NONE) );
             e = d_internal_empty_entry(_glr,
                                        e).next)
        {
            // before each tail
            for (uint32_t tail = head;
                 tail != D_INTERNAL_GLR_NONE;
                 tail = d_internal_tail_entry(_glr,
                                              tail).next)
            {
                if (d_internal_complete(
                        _glr,
                        _production,
                        D_INTERNAL_GLR_NONE,
                        D_PARSEGEN_NO_POSITION,
                        d_internal_empty_entry(_glr,
                                               e).node,
                        d_internal_tail_entry(_glr,
                                              tail).node) != 0)
                {
                    return -1;
                }
            }
        }
    }
    while (_glr->empty.count != before);

    return 0;
}

#endif  // D_INTERNAL_PARSEGEN_GLR_BINARIZED

/**
 * @brief RNGLR's reducer, for one pending reduction at a position.
 *
 * @param[in,out] _glr       the parse.
 * @param[in]     _position  the position.
 * @param[in]     _entry     the reduction.
 * @return 0 on success; -1 when the parse is limited.
 *
 * A reduction of length 0 links its symbol's empty nodes; a longer one walks
 * every path of its length less one from where its first edge led, and delivers
 * a family for each - with each combination of empty nodes for what the stack
 * did not hold - unless the slider binarizes its production.
 */
static int
d_internal_reduce(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _position,
    uint32_t                         _entry
)
{
    const struct dj_parsegen_internal_glr_reduction r        =
        D_INTERNAL_GLR_REDUCTION(_glr, _entry);
    const uint32_t                                  lhs      =
        _glr->t->production_lhs[r.production];
    uint32_t* const                                 children =
        (uint32_t*)_glr->scratch.data;
    uint32_t* const                                 cursors  =
        children + _glr->scratch.reserved;
    struct dj_parsegen_internal_glr_delivery        delivery = {0};

    _glr->steps++;

    // $accept is never reduced: reaching it is the accept
    if (lhs == _glr->t->terminal_count)
    {
        return 0;
    }

    // a reduction of length 0 links the symbol's empty values
    if (r.length == 0u)
    {
        return d_internal_reduce_empty(_glr,
                                       _position,
                                       r.node,
                                       lhs);
    }

#if (D_INTERNAL_PARSEGEN_GLR_BINARIZED == 1)
    // a production the slider binarizes is walked an edge at a time
    if (d_internal_binarized(_glr,
                             r.production))
    {
        return d_internal_reduce_binarized(_glr,
                                           _position,
                                           &r);
    }
#endif  // D_INTERNAL_PARSEGEN_GLR_BINARIZED

    delivery.production     = r.production;
    delivery.length         = r.length;
    delivery.to             = r.node;
    delivery.position       = _position;
    children[r.length - 1u] = r.label;

    // a reduction of length 1 is its own edge
    if (r.length == 1u)
    {
        return d_internal_tails(_glr,
                                &delivery,
                                children,
                                cursors);
    }

    return d_internal_walk(_glr,
                           &delivery,
                           r.node);
}

/**
 * @brief Runs a position's pending reductions until there are none.
 *
 * @param[in,out] _glr       the parse.
 * @param[in]     _position  the position.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_reduce_all(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _position
)
{
    // a position's partial reductions are its own: a new stamp frees the last
    // position's
    if (_glr->from != D_PARSEGEN_BINARIZE_NEVER)
    {
        d_internal_table_clear(&_glr->partial_map);
        d_internal_table_clear(&_glr->completed);
    }

    // the position's pending reductions, until none is left
    while (_glr->pending[_position] != D_INTERNAL_GLR_NONE)
    {
        const uint32_t entry = _glr->pending[_position];

        _glr->pending[_position] = D_INTERNAL_GLR_REDUCTION(_glr, entry).next;

        // each one taken off and delivered
        if (d_internal_reduce(_glr,
                              _position,
                              entry) != 0)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Shifts one lattice edge from a GSS node, entered from the node's
 *        position after skips costing `_skip`.
 *
 * @param[in,out] _glr   the parse.
 * @param[in]     _node  the GSS node.
 * @param[in]     _edge  the lattice edge.
 * @param[in]     _skip  the skips' cost.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_shift_edge(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _node,
    uint32_t                         _edge,
    uint64_t                         _skip
)
{
    const struct dj_parsegen_edge* const edge   = &_glr->lattice->edges[_edge];
    const struct dj_parsegen_action*     action = NULL;
    const uint32_t                       count  =
        d_parsegen_tables_actions(_glr->t,
                                  D_INTERNAL_GLR_GNODE(_glr, _node).state,
                                  edge->terminal,
                                  &action);

    // each shift the node's state has on the edge's terminal
    for (uint32_t at = 0u; at < count; at++)
    {
        // only shifts
        if (action[at].kind != (uint16_t)D_PARSEGEN_ACTION_SHIFT)
        {
            continue;
        }

        const uint32_t position = D_INTERNAL_GLR_GNODE(_glr, _node).position;
        const uint32_t leaf     = d_internal_leaf(_glr,
                                                  _edge,
                                                  position,
                                                  _skip);
        int            made     = 0;
        const uint32_t to       =
            (leaf != D_INTERNAL_GLR_NONE)
            ? d_internal_gnode(_glr,
                               action[at].value,
                               edge->to,
                               &made)
            : D_INTERNAL_GLR_NONE;

        // a node the arena refused limits the parse
        if (to == D_INTERNAL_GLR_NONE)
        {
            return -1;
        }

        const int fresh = d_internal_gedge(_glr,
                                           to,
                                           _node,
                                           leaf);

        // a new node has its empty reductions; a new edge, the reductions
        // through it
        if ( (fresh < 0)                          ||
             ( (made) &&
               (d_internal_reductions_of(
                    _glr,
                    to,
                    1,
                    D_INTERNAL_GLR_NONE,
                    D_INTERNAL_GLR_NONE) != 0) )  ||
             ( (fresh == 1) &&
               (d_internal_reductions_of(_glr,
                                         to,
                                         0,
                                         _node,
                                         leaf) != 0) )  )
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief RNGLR's shifter, for a position: every node there shifts every edge
 *        that leaves the position, or leaves where a run of skips from it
 *        lands.
 *
 * @param[in,out] _glr       the parse.
 * @param[in]     _position  the position.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_shift(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _position
)
{
    const struct dj_parsegen_internal_glr_skip* const skips =
        (const struct dj_parsegen_internal_glr_skip*)_glr->skips.data;

    // each node at the position
    for (uint32_t node = _glr->head[_position];
         node != D_INTERNAL_GLR_NONE;
         node = D_INTERNAL_GLR_GNODE(_glr, node).next)
    {
        // each position the skips reach from here
        for (uint32_t s = _glr->skip_index[_position * 2u];
             s < _glr->skip_index[(_position * 2u) + 1u];
             s++)
        {
            const uint32_t from = skips[s].position;

            // each edge out of that position
            for (uint32_t x = _glr->edge_index[from];
                 x < _glr->edge_index[from + 1u];
                 x++)
            {
                const uint32_t e = _glr->edge_order[x];

                // a skip edge is followed by the closure, not shifted
                if ( (_glr->lattice->edges[e].terminal != D_PARSEGEN_SKIP) &&
                     (d_internal_shift_edge(
                          _glr,
                          node,
                          e,
                          skips[s].cost) != 0)                             )
                {
                    return -1;
                }
            }
        }
    }

    return 0;
}

/**
 * @brief Reports input the parse cannot read.
 *
 * @param[in,out] _glr      the parse.
 * @param[in]     _message  what is wrong.
 * @return -1.
 */
static int
d_internal_bad_input(
    struct dj_parsegen_internal_glr* _glr,
    const char*                      _message
)
{
    (void)d_parse_diag_emit(_glr->diag,
                            (int)D_PARSE_SEVERITY_ERROR,
                            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                            (uint16_t)D_PARSEGEN_DIAG_FAMILY_BAD_INPUT,
                            d_parse_span_unknown(),
                            _message);

    return -1;
}

/**
 * @brief Checks the lattice's edges and indexes them by the position they
 *        leave.
 *
 * @param[in,out] _glr  the parse.
 * @return 0 on success; -1 on a bad edge (reported) or when the arena refused.
 */
static int
d_internal_edges(
    struct dj_parsegen_internal_glr* _glr
)
{
    const struct dj_parsegen_lattice* const lattice = _glr->lattice;
    const uint32_t n = _glr->positions;

    _glr->edge_index = (uint32_t*)d_internal_alloc(_glr,
                                                   n + 1u,
                                                   4u);
    _glr->edge_order =
        (uint32_t*)d_internal_alloc(_glr,
                                    lattice->edge_count,
                                    4u);

    if ( (!_glr->edge_index) ||
         (!_glr->edge_order) )
    {
        return -1;
    }

    // each edge counted at its position
    for (uint32_t e = 0u; e < lattice->edge_count; e++)
    {
        const struct dj_parsegen_edge* const edge = &lattice->edges[e];

        // an edge must go forward within the lattice
        if ( (edge->from >= edge->to) ||
             (edge->to >= n) )
        {
            return d_internal_bad_input(
                       _glr,
                       "a lattice edge does not go forward within "
                       "the lattice");
        }

        // and carry a terminal of the tables, or be a skip
        if ( (edge->terminal != D_PARSEGEN_SKIP)                      &&
             ( (edge->terminal == D_PARSEGEN_LR_END)               ||
               (edge->terminal >= _glr->t->terminal_count) )          )
        {
            return d_internal_bad_input(
                       _glr,
                       "a lattice edge carries no terminal of the "
                       "tables");
        }

        _glr->edge_index[edge->from + 1u]++;
    }

    // the counts turned into each position's first edge
    for (uint32_t p = 0u; p < n; p++)
    {
        _glr->edge_index[p + 1u] += _glr->edge_index[p];
    }

    // placed in order, through a cursor per position kept in the head array
    for (uint32_t p = 0u; p < n; p++)
    {
        _glr->head[p] = _glr->edge_index[p];
    }

    // each edge into its position's slots
    for (uint32_t e = 0u; e < lattice->edge_count; e++)
    {
        _glr->edge_order[_glr->head[lattice->edges[e].from]++] = e;
    }

    memset(_glr->head,
           0xFF,
           (size_t)n * 4u);

    return 0;
}

/**
 * @brief The positions runs of skips reach from one position, with the least
 *        each costs, from the closures of the positions after it: its own
 *        first, at no cost.
 *
 * @param[in,out] _glr       the parse.
 * @param[in]     _position  the position; every later one's closure is made.
 * @param[in,out] _best      scratch, a cost per position, all UINT64_MAX on
 *                           entry and on return.
 * @param[in,out] _reached   scratch, a position per position.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_closure(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _position,
    uint64_t*                        _best,
    uint32_t*                        _reached
)
{
    // the skips are only read until the closure is stored, so they stay put
    const struct dj_parsegen_lattice* const           lattice = _glr->lattice;
    const struct dj_parsegen_internal_glr_skip* const skips   =
        (const struct dj_parsegen_internal_glr_skip*)_glr->skips.data;
    uint32_t                                          count   = 1u;

    _best[_position] = 0u;
    _reached[0]      = _position;

    // each skip edge out of the position
    for (uint32_t x = _glr->edge_index[_position];
         x < _glr->edge_index[_position + 1u];
         x++)
    {
        const struct dj_parsegen_edge* const edge =
            &lattice->edges[_glr->edge_order[x]];

        // only skip edges extend the closure
        if (edge->terminal != D_PARSEGEN_SKIP)
        {
            continue;
        }

        // and what each one's end already reaches
        for (uint32_t s = _glr->skip_index[edge->to * 2u];
             s < _glr->skip_index[(edge->to * 2u) + 1u];
             s++)
        {
            const struct dj_parsegen_internal_glr_skip skip = skips[s];
            const uint64_t cost = (skip.cost > UINT64_MAX - edge->cost)
                                  ? UINT64_MAX - 1u : skip.cost + edge->cost;

            // a position reached for the first time is listed
            if (_best[skip.position] == UINT64_MAX)
            {
                _reached[count++] = skip.position;
            }

            // the cheapest way there is kept
            if (cost < _best[skip.position])
            {
                _best[skip.position] = cost;
            }
        }
    }

    _glr->skip_index[_position * 2u] = _glr->skips.count;

    // the closure's positions, stored for the position
    for (uint32_t at = 0u; at < count; at++)
    {
        const uint32_t made = d_internal_push(_glr,
                                              &_glr->skips);

        // a push the arena refused limits the parse
        if (made == D_INTERNAL_GLR_NONE)
        {
            return -1;
        }

        struct dj_parsegen_internal_glr_skip* const entry =
            (struct dj_parsegen_internal_glr_skip*)_glr->skips.data + made;

        entry->position = _reached[at];
        entry->cost     = _best[_reached[at]];
        _best[_reached[at]] = UINT64_MAX;
    }

    _glr->skip_index[(_position * 2u) + 1u] = _glr->skips.count;

    return 0;
}

/**
 * @brief Every position's skip closure and lookahead: the terminals of the
 *        edges leaving any position its closure has, and $end where that is the
 *        last.
 *
 * @param[in,out] _glr  the parse.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_lookahead(
    struct dj_parsegen_internal_glr* _glr
)
{
    const uint32_t  n       = _glr->positions;
    const uint32_t  width   = _glr->t->terminal_count;
    const uint32_t  words   = (width + 63u) / 64u;
    uint64_t* const best    = (uint64_t*)d_internal_alloc(_glr,
                                                          n,
                                                          8u);
    uint32_t* const reached = (uint32_t*)d_internal_alloc(_glr,
                                                          n,
                                                          4u);
    uint64_t* const bits    =
        (uint64_t*)d_internal_alloc(_glr,
                                    n * words,
                                    8u);

    _glr->skip_index = (uint32_t*)d_internal_alloc(_glr,
                                                   n * 2u,
                                                   4u);
    _glr->lookahead  = (struct dj_parsegen_termset*)
                       d_internal_alloc(
                           _glr,
                           n,
                           (uint32_t)sizeof(struct dj_parsegen_termset));

    if ( (!best)              ||
         (!reached)           ||
         (!bits)              ||
         (!_glr->skip_index)  ||
         (!_glr->lookahead) )
    {
        return -1;
    }

    // no position reached yet
    for (uint32_t p = 0u; p < n; p++)
    {
        best[p] = UINT64_MAX;
    }

    // from the last position back, so a skip's end is done before its start
    for (uint32_t p = n; p-- > 0u; )
    {
        struct dj_parsegen_termset* const la = &_glr->lookahead[p];

        // the position's closure first
        if (d_internal_closure(_glr,
                               p,
                               best,
                               reached) != 0)
        {
            return -1;
        }

        // the closure may have moved the skips: they are found again
        const struct dj_parsegen_internal_glr_skip* const skips =
            (const struct dj_parsegen_internal_glr_skip*)_glr->skips.data;

        d_parsegen_termset_bind(la,
                                bits + ((size_t)p * words),
                                width);

        // each position the closure reaches
        for (uint32_t s = _glr->skip_index[p * 2u];
             s < _glr->skip_index[(p * 2u) + 1u];
             s++)
        {
            const uint32_t from = skips[s].position;

            // the last position sees the end of input
            if (from == n - 1u)
            {
                (void)d_parsegen_termset_add(la,
                                             D_PARSEGEN_LR_END);
            }

            // and every other position, its edges' terminals
            for (uint32_t x = _glr->edge_index[from];
                 x < _glr->edge_index[from + 1u];
                 x++)
            {
                const uint32_t terminal =
                    _glr->lattice->edges[_glr->edge_order[x]].terminal;

                // a skip is no terminal
                if (terminal != D_PARSEGEN_SKIP)
                {
                    (void)d_parsegen_termset_add(la,
                                                 terminal);
                }
            }
        }
    }

    return 0;
}

/**
 * @brief Evaluates every nullable nonterminal's empty derivations, once per
 *        parse: each production whose symbols are all nullable nonterminals is
 *        delivered with every combination of its symbols' empty nodes, until a
 *        round adds nothing.
 *
 * @param[in,out] _glr  the parse.
 * @return 0 on success; -1 when the parse is limited.
 *
 * A cycle of empty derivations becomes a cycle in the forest. A production the
 * slider binarizes is delivered with its first symbol's empty values and the
 * empty tails of the rest; a round that adds only intermediate nodes, or their
 * families, adds no derivation, so it ends the rounds as one that adds nothing.
 * Once they end, the empty derivations are settled, and the tails are kept.
 */
static int
d_internal_empties(
    struct dj_parsegen_internal_glr* _glr
)
{
    const struct dj_parsegen_tables* const t        = _glr->t;
    uint32_t* const                        children =
        (uint32_t*)_glr->scratch.data;
    uint32_t* const                        cursors  =
        children + _glr->scratch.reserved;
    uint32_t                               before   = 0u;

    // until a round makes no node and no family
    do
    {
        before = _glr->fnodes.count + _glr->families.count - _glr->inters;

        // every production but the starts'
        for (uint32_t p = t->start_count; p < t->production_count; p++)
        {
            const uint32_t count = d_parsegen_tables_rhs_length(t,
                                                                p);
            struct dj_parsegen_internal_glr_delivery delivery = {0};
            uint32_t at = 0u;

            // only nullable nonterminals have empty values
            if (!(t->symbol_flags[t->production_lhs[p]] &
                  D_PARSEGEN_SYMBOL_NULLABLE))
            {
                continue;
            }

            // the production's symbols, while each is a nullable nonterminal
            while ( (at < count)                  &&
                    (t->rhs[t->production_rhs[p] + at] >=
                     t->terminal_count)           &&
                    (t->symbol_flags[t->rhs[t->production_rhs[p] + at]] &
                     D_PARSEGEN_SYMBOL_NULLABLE)  )
            {
                at++;
            }

            // a symbol that cannot be empty: the production is not
            if (at < count)
            {
                continue;
            }

#if (D_INTERNAL_PARSEGEN_GLR_BINARIZED == 1)
            // a production the slider binarizes has families of two
            if (d_internal_binarized(_glr,
                                     p))
            {
                if (d_internal_empty_binarized(_glr,
                                               p) != 0)
                {
                    return -1;
                }

                continue;
            }
#endif  // D_INTERNAL_PARSEGEN_GLR_BINARIZED

            delivery.production = p;
            delivery.length     = 0u;
            delivery.to         = D_INTERNAL_GLR_NONE;
            delivery.position   = D_PARSEGEN_NO_POSITION;

            // each combination of the symbols' empty values
            if (d_internal_tails(_glr,
                                 &delivery,
                                 children,
                                 cursors) != 0)
            {
                return -1;
            }
        }
    }
    while (_glr->fnodes.count + _glr->families.count - _glr->inters != before);

    _glr->settled = 1;

    return 0;
}

/**
 * @brief The forest's top node, made the first time a start is accepted.
 *
 * @param[in,out] _glr  the parse.
 * @return The node, or D_INTERNAL_GLR_NONE when the parse is limited.
 */
static uint32_t
d_internal_top(
    struct dj_parsegen_internal_glr* _glr
)
{
    // the top is made once
    if (_glr->top == D_INTERNAL_GLR_NONE)
    {
        memset(_glr->value,
               0,
               (_glr->value_size > 0u) ? _glr->value_size
                                       : 1u);
        _glr->top = d_internal_fnode(_glr,
                                     _glr->t->terminal_count,
                                     0u,
                                     _glr->positions - 1u,
                                     _glr->value,
                                     D_PARSEGEN_FOREST_TOP);
    }

    return _glr->top;
}

/**
 * @brief At a position from which skips reach the end, every start's accepting
 *        node there gives the top node a family: the start's index, with the
 *        node's edge to the start's first node as its child, and the skips'
 *        cost.
 *
 * @param[in,out] _glr       the parse.
 * @param[in]     _position  the position.
 * @return 0 on success; -1 when the parse is limited.
 */
static int
d_internal_accept(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _position
)
{
    const struct dj_parsegen_internal_glr_skip* const skips =
        (const struct dj_parsegen_internal_glr_skip*)_glr->skips.data;
    uint32_t last = _glr->skip_index[_position * 2u];

    // the skip from the position to the end of the input
    while ( (last < _glr->skip_index[(_position * 2u) + 1u])  &&
            (skips[last].position != _glr->positions - 1u)    )
    {
        last++;
    }

    // no skip reaches the end: nothing accepts here
    if (last == _glr->skip_index[(_position * 2u) + 1u])
    {
        return 0;
    }

    // each start's accepting state
    for (uint32_t k = 0u; k < _glr->t->start_count; k++)
    {
        // each node at the position in that state
        for (uint32_t node = _glr->head[_position];
             node != D_INTERNAL_GLR_NONE;
             node = D_INTERNAL_GLR_GNODE(_glr, node).next)
        {
            if (D_INTERNAL_GLR_GNODE(_glr, node).state !=
                _glr->t->accept_state[k])
            {
                continue;
            }

            // each edge of the node, to its start's node
            for (uint32_t e = D_INTERNAL_GLR_GNODE(_glr, node).edges;
                 e != D_INTERNAL_GLR_NONE;
                 e = D_INTERNAL_GLR_GEDGE(_glr, e).next)
            {
                const uint32_t label = D_INTERNAL_GLR_GEDGE(_glr, e).label;

                // an edge to the start's node gives the top a family; at a
                // limit, the parse stops
                if ( ( (D_INTERNAL_GLR_GEDGE(_glr, e).target !=
                        _glr->start_node[k])  ||
                       (d_internal_top(_glr) ==
                        D_INTERNAL_GLR_NONE)  ||
                       (d_internal_family(
                            _glr,
                            _glr->top,
                            k,
                            &label,
                            1u,
                            skips[last].cost) != 0) )                      &&
                     (_glr->limited)                                       )
                {
                    return -1;
                }
            }
        }
    }

    return 0;
}

/**
 * @brief After a failure: the furthest position the parse was alive at, and
 *        what could have come there.
 *
 * @param[in,out] _glr       the parse.
 * @param[out]    _expected  receives the terminals.
 * @return The position, or D_INTERNAL_GLR_NONE when the parse is limited.
 *
 * The position's reductions are run again on every terminal, so a reduction the
 * real lookahead did not call for still shows what would have followed it; then
 * each terminal a node there shifts is expected, and $end where a start could
 * be accepted.
 */
static uint32_t
d_internal_expected(
    struct dj_parsegen_internal_glr* _glr,
    struct dj_parsegen_termset*      _expected
)
{
    const struct dj_parsegen_tables* const t = _glr->t;
    uint32_t furthest = _glr->positions;

    // the last position the parse reached
    while ( (furthest > 0u) &&
            (_glr->head[furthest - 1u] == D_INTERNAL_GLR_NONE) )
    {
        furthest--;
    }

    furthest = (furthest > 0u) ? furthest - 1u : 0u;

    // at that position every terminal is looked at
    for (uint32_t terminal = 0u; terminal < t->terminal_count; terminal++)
    {
        (void)d_parsegen_termset_add(&_glr->lookahead[furthest],
                                     terminal);
    }

    // each node's empty reductions, on every terminal
    for (uint32_t node = _glr->head[furthest];
         node != D_INTERNAL_GLR_NONE;
         node = D_INTERNAL_GLR_GNODE(_glr, node).next)
    {
        if (d_internal_reductions_of(_glr,
                                     node,
                                     1,
                                     D_INTERNAL_GLR_NONE,
                                     D_INTERNAL_GLR_NONE) != 0)
        {
            return D_INTERNAL_GLR_NONE;
        }

        // an edge an empty reduction made is covered by its node's
        // right-nulled reductions, as in RNGLR
        for (uint32_t e = D_INTERNAL_GLR_GNODE(_glr, node).edges;
             e != D_INTERNAL_GLR_NONE;
             e = D_INTERNAL_GLR_GEDGE(_glr, e).next)
        {
            const uint32_t label = D_INTERNAL_GLR_GEDGE(_glr, e).label;

            // an empty reduction's edge is covered by its node's right-nulled
            // ones
            if ( (!(D_INTERNAL_GLR_FNODE(_glr, label).flags &
                    D_PARSEGEN_FOREST_EMPTY))                            &&
                 (d_internal_reductions_of(
                      _glr,
                      node,
                      0,
                      D_INTERNAL_GLR_GEDGE(_glr, e).target,
                      label) != 0)                                       )
            {
                return D_INTERNAL_GLR_NONE;
            }
        }
    }

    // those reductions delivered
    if (d_internal_reduce_all(_glr,
                              furthest) != 0)
    {
        return D_INTERNAL_GLR_NONE;
    }

    // each node's actions: what it could take next
    for (uint32_t node = _glr->head[furthest];
         node != D_INTERNAL_GLR_NONE;
         node = D_INTERNAL_GLR_GNODE(_glr, node).next)
    {
        const uint32_t state = D_INTERNAL_GLR_GNODE(_glr, node).state;

        for (uint32_t at = t->action_index[state];
             at < t->action_index[state + 1u];
             at++)
        {
            // a reduction takes nothing; a shift or an accept names its
            // terminal
            if (t->actions[at].kind != (uint16_t)D_PARSEGEN_ACTION_REDUCE)
            {
                (void)d_parsegen_termset_add(_expected,
                                             t->actions[at].terminal);
            }
        }
    }

    return furthest;
}

/**
 * @brief After a failure: the order the stacks' nodes are given in - the
 *        nodes at the furthest position, by state, then each node their edges
 *        lead back to, as a walk back first meets it.
 *
 * @param[in,out] _glr       the parse, its expected set found.
 * @param[in]     _furthest  the furthest position.
 * @param[out]    _order     receives each given node's GSS node.
 * @param[out]    _index     receives each GSS node's place in the order, or
 *                           D_INTERNAL_GLR_NONE for one the stacks leave out.
 * @param[out]    _tops      receives how many are at the furthest position.
 * @param[out]    _edges     receives how many edges the given nodes have.
 * @return How many nodes are given, or D_INTERNAL_GLR_NONE when the arena
 *         refused.
 */
static uint32_t
d_internal_stack_order(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _furthest,
    uint32_t*                        _order,
    uint32_t*                        _index,
    uint32_t*                        _tops,
    uint32_t*                        _edges
)
{
    const uint32_t  states   = _glr->t->state_count;
    uint32_t* const by_state = (uint32_t*)d_internal_alloc(_glr,
                                                            states,
                                                            4u);

    // the arena refused the by-state table
    if (!by_state)
    {
        return D_INTERNAL_GLR_NONE;
    }

    // a position has at most one node of a state, so a node's state is its
    // place among the nodes there
    memset(by_state,
           0xFF,
           (size_t)( (states > 0u) ? states : 1u ) * 4u);
    memset(_index,
           0xFF,
           (size_t)_glr->gnodes.count * 4u);

    // each node at the furthest position, filed by its state
    for (uint32_t node = _glr->head[_furthest];
         node != D_INTERNAL_GLR_NONE;
         node = D_INTERNAL_GLR_GNODE(_glr, node).next)
    {
        by_state[D_INTERNAL_GLR_GNODE(_glr, node).state] = node;
    }

    uint32_t count = 0u;

    // the furthest position's nodes first, in order of state
    for (uint32_t state = 0u; state < states; state++)
    {
        // a state no node there has
        if (by_state[state] != D_INTERNAL_GLR_NONE)
        {
            _index[by_state[state]] = count;
            _order[count++]         = by_state[state];
        }
    }

    *_tops  = count;
    *_edges = 0u;

    // breadth first: the order grows as the walk meets nodes
    for (uint32_t at = 0u; at < count; at++)
    {
        // each edge back from the node, counted
        for (uint32_t e = D_INTERNAL_GLR_GNODE(_glr, _order[at]).edges;
             e != D_INTERNAL_GLR_NONE;
             e = D_INTERNAL_GLR_GEDGE(_glr, e).next)
        {
            const uint32_t target = D_INTERNAL_GLR_GEDGE(_glr, e).target;

            (*_edges)++;

            // a node the walk meets for the first time
            if (_index[target] == D_INTERNAL_GLR_NONE)
            {
                _index[target]  = count;
                _order[count++] = target;
            }
        }
    }

    return count;
}

/**
 * @brief After a failure: the stacks alive at the furthest position, copied
 *        for the forest, every node with its state, position and edges back,
 *        each edge with its label and the node it leads to.
 *
 * @param[in,out] _glr       the parse, its expected set found.
 * @param[in]     _furthest  the furthest position.
 * @param[out]    _stacks    receives the stacks.
 * @return 0 on success; -1 when the arena refused.
 *
 * A GSS node's edges are listed newest first; each is given in the order its
 * edges were made.
 */
static int
d_internal_stacks(
    struct dj_parsegen_internal_glr* _glr,
    uint32_t                         _furthest,
    struct dj_parsegen_stacks*       _stacks
)
{
    const uint32_t  all   = _glr->gnodes.count;
    uint32_t* const order = (uint32_t*)d_internal_alloc(_glr,
                                                         all,
                                                         4u);
    uint32_t* const index = (uint32_t*)d_internal_alloc(_glr,
                                                         all,
                                                         4u);
    uint32_t        tops  = 0u;
    uint32_t        edges = 0u;
    uint32_t        count = D_INTERNAL_GLR_NONE;

    memset(_stacks,
           0,
           sizeof(*_stacks));

    // the order, where the arena gave its two arrays
    if ( (order) &&
         (index) )
    {
        count = d_internal_stack_order(_glr,
                                       _furthest,
                                       order,
                                       index,
                                       &tops,
                                       &edges);
    }

    // the arena refused, here or in the order
    if (count == D_INTERNAL_GLR_NONE)
    {
        return -1;
    }

    struct dj_parsegen_stack_node* const nodes =
        (struct dj_parsegen_stack_node*)d_internal_alloc(
            _glr,
            count,
            (uint32_t)sizeof(struct dj_parsegen_stack_node));
    struct dj_parsegen_stack_edge* const links =
        (struct dj_parsegen_stack_edge*)d_internal_alloc(
            _glr,
            edges,
            (uint32_t)sizeof(struct dj_parsegen_stack_edge));

    // the arena refused the stacks themselves
    if ( (!nodes) ||
         (!links) )
    {
        return -1;
    }

    uint32_t next = 0u;

    // each given node, with its edges after those of the nodes before it
    for (uint32_t at = 0u; at < count; at++)
    {
        const struct dj_parsegen_internal_glr_node* const node =
            &D_INTERNAL_GLR_GNODE(_glr, order[at]);
        uint32_t made = 0u;

        // its edges, counted
        for (uint32_t e = node->edges;
             e != D_INTERNAL_GLR_NONE;
             e = D_INTERNAL_GLR_GEDGE(_glr, e).next)
        {
            made++;
        }

        nodes[at].state      = node->state;
        nodes[at].position   = node->position;
        nodes[at].first_edge = next;
        nodes[at].edge_count = made;

        // newest first in the list, so the last made is the first read
        for (uint32_t e = node->edges;
             e != D_INTERNAL_GLR_NONE;
             e = D_INTERNAL_GLR_GEDGE(_glr, e).next)
        {
            made--;
            links[next + made].label  = D_INTERNAL_GLR_GEDGE(_glr, e).label;
            links[next + made].target =
                index[D_INTERNAL_GLR_GEDGE(_glr, e).target];
        }

        next += nodes[at].edge_count;
    }

    _stacks->nodes      = nodes;
    _stacks->edges      = links;
    _stacks->node_count = count;
    _stacks->edge_count = edges;
    _stacks->top_count  = tops;

    return 0;
}

/**
 * @brief Sorts keys by value: a merge sort from the bottom up, stable and in
 *        O(n log n), so keys of equal value keep the order they came in.
 *
 * @param[in,out] _keys   the keys.
 * @param[in,out] _temp   scratch of the same size.
 * @param[in]     _count  how many.
 */
static void
d_internal_sort(
    struct dj_parsegen_internal_glr_key* _keys,
    struct dj_parsegen_internal_glr_key* _temp,
    uint32_t                             _count
)
{
    struct dj_parsegen_internal_glr_key* from = _keys;
    struct dj_parsegen_internal_glr_key* to   = _temp;

    // bottom-up: runs of one, two, four and so on, merged in pairs
    for (uint32_t width = 1u; width < _count; width *= 2u)
    {
        // each pair of neighbouring runs, merged
        for (uint32_t low = 0u; low < _count; low += 2u * width)
        {
            const uint32_t mid  = (low + width < _count) ? low + width
                                                         : _count;
            const uint32_t high = (mid + width < _count) ? mid + width
                                                         : _count;
            uint32_t       a    = low;
            uint32_t       b    = mid;

            // each slot of the merged run
            for (uint32_t out = low; out < high; out++)
            {
                // the left run's head, unless the right's is smaller
                if ( (a < mid)                                &&
                     ( (b >= high) ||
                       (from[b].value >= from[a].value) )     )
                {
                    to[out] = from[a++];
                }
                else
                {
                    to[out] = from[b++];
                }
            }
        }

        {
            struct dj_parsegen_internal_glr_key* const swap = from;

            from = to;
            to   = swap;
        }
    }

    // a result left in the spare array is copied back
    if (from != _keys)
    {
        memcpy(_keys,
               from,
               (size_t)_count * sizeof(struct dj_parsegen_internal_glr_key));
    }

    return;
}

/**
 * @brief Puts a run of one node's families in their order, from a level of it
 *        on. The order is by production, then child count, then each child in
 *        turn, by where it ends and then by its index, then by the family's
 *        own index - all of it fixed by the tables and the input, never by how
 *        the grammar was assembled. Level 0 is the production and child count,
 *        level k + 1 the child k; each level sorts the run by its value, and
 *        each stretch that still ties goes on to the next. A sort that keeps
 *        ties in place leaves the last ties in index order, as the run came.
 *
 * @param[in]     _glr    the parse.
 * @param[in,out] _keys   the run, its families set, equal at every level
 *                        before `_level`.
 * @param[in,out] _temp   scratch of the same size.
 * @param[in]     _count  how many.
 * @param[in]     _level  the level to order by.
 */
static void
d_internal_refine(
    const struct dj_parsegen_internal_glr* _glr,
    struct dj_parsegen_internal_glr_key*   _keys,
    struct dj_parsegen_internal_glr_key*   _temp,
    uint32_t                               _count,
    uint32_t                               _level
)
{
    // one family is in its place already
    if (_count < 2u)
    {
        return;
    }

    const uint32_t children =
        D_INTERNAL_GLR_FAMILY(_glr, _keys[0].family).family.child_count;

    // families with no child left to tell them apart are in order: level
    // k + 1 is child k
    if (_level > children)
    {
        return;
    }

    // each family's value at the level: its head, or one child's end and
    // index
    for (uint32_t at = 0u; at < _count; at++)
    {
        const struct dj_parsegen_forest_family* const family =
            &D_INTERNAL_GLR_FAMILY(_glr, _keys[at].family).family;
        const uint32_t                                child  =
            (_level > 0u)
            ? D_INTERNAL_GLR_CHILD(_glr, family->first_child + _level - 1u)
            : 0u;

        _keys[at].value = (_level > 0u)
                          ? ( ((uint64_t)D_INTERNAL_GLR_FNODE(_glr,
                                                              child).end <<
                               32) | child )
                          : ( ((uint64_t)family->production << 32) |
                              family->child_count );
    }

    d_internal_sort(_keys,
                    _temp,
                    _count);

    // each stretch that ties at this level, by the next
    for (uint32_t low = 0u; low < _count; )
    {
        uint32_t high = low + 1u;

        // the stretch's end
        while ( (high < _count)                         &&
                (_keys[high].value == _keys[low].value) )
        {
            high++;
        }

        d_internal_refine(_glr,
                          &_keys[low],
                          _temp,
                          high - low,
                          _level + 1u);
        low = high;
    }

    return;
}

/**
 * @brief Each family's index, in runs by its owner: the families of node k
 *        from `_ends[k - 1]` (0 for the first) to `_ends[k]`, each run in
 *        index order. A counting sort, in two passes over the families.
 *
 * @param[in]  _glr    the parse.
 * @param[out] _order  receives the families, one entry per family.
 * @param[out] _ends   receives where each node's run ends, one per node.
 * @return The most families any one node has.
 */
static uint32_t
d_internal_owners(
    const struct dj_parsegen_internal_glr* _glr,
    uint32_t*                              _order,
    uint32_t*                              _ends
)
{
    uint32_t widest = 0u;
    uint32_t sum    = 0u;

    memset(_ends,
           0,
           (size_t)_glr->fnodes.count * 4u);

    // each node's family count
    for (uint32_t f = 0u; f < _glr->families.count; f++)
    {
        _ends[D_INTERNAL_GLR_FAMILY(_glr, f).owner]++;
    }

    // each count, the widest kept, turned into where the node's run begins
    for (uint32_t node = 0u; node < _glr->fnodes.count; node++)
    {
        const uint32_t found = _ends[node];

        widest       = (found > widest) ? found : widest;
        _ends[node]  = sum;
        sum         += found;
    }

    // each family at its run's next slot; a run's start moves to its end
    for (uint32_t f = 0u; f < _glr->families.count; f++)
    {
        _order[_ends[D_INTERNAL_GLR_FAMILY(_glr, f).owner]++] = f;
    }

    return widest;
}

/**
 * @brief Lays every node's families out together and in order, and fills the
 *        forest from the parse.
 *
 * @param[in,out] _glr     the parse.
 * @param[in,out] _forest  the forest.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_seal(
    struct dj_parsegen_internal_glr* _glr,
    struct dj_parsegen_forest*       _forest
)
{
    const uint32_t                          count  = _glr->families.count;
    struct dj_parsegen_forest_family* const sealed =
        (struct dj_parsegen_forest_family*)d_internal_alloc(
            _glr,
            count,
            (uint32_t)sizeof(struct dj_parsegen_forest_family));
    uint32_t* const                         order  =
        (uint32_t*)d_internal_alloc(_glr,
                                    count,
                                    4u);
    uint32_t* const                         ends   =
        (uint32_t*)d_internal_alloc(_glr,
                                    _glr->fnodes.count + 1u,
                                    4u);

    if ( (!sealed)  ||
         (!order)   ||
         (!ends) )
    {
        return -1;
    }

    const uint32_t                             widest =
        d_internal_owners(_glr,
                          order,
                          ends);
    struct dj_parsegen_internal_glr_key* const keys   =
        (struct dj_parsegen_internal_glr_key*)d_internal_alloc(
            _glr,
            (widest > 0u) ? widest : 1u,
            (uint32_t)sizeof(struct dj_parsegen_internal_glr_key));
    struct dj_parsegen_internal_glr_key* const temp   =
        (struct dj_parsegen_internal_glr_key*)d_internal_alloc(
            _glr,
            (widest > 0u) ? widest : 1u,
            (uint32_t)sizeof(struct dj_parsegen_internal_glr_key));
    uint32_t                                   from   = 0u;

    // the keys and their scratch, for the node with the most families
    if ( (!keys) ||
         (!temp) )
    {
        return -1;
    }

    // each forest node's families, sorted and sealed
    for (uint32_t node = 0u; node < _glr->fnodes.count; node++)
    {
        struct dj_parsegen_forest_node* const n     =
            &D_INTERNAL_GLR_FNODE(_glr, node);
        const uint32_t                        found = ends[node] - from;

        // the node's families, in index order, then in theirs
        for (uint32_t at = 0u; at < found; at++)
        {
            keys[at].family = order[from + at];
        }

        // one family has no order to find
        if (found > 1u)
        {
            d_internal_refine(_glr,
                              keys,
                              temp,
                              found,
                              0u);
        }

        // the sorted families, in the sealed array
        for (uint32_t at = 0u; at < found; at++)
        {
            sealed[from + at] =
                D_INTERNAL_GLR_FAMILY(_glr, keys[at].family).family;
        }

        n->first_family = (found > 0u) ? from : D_INTERNAL_GLR_NONE;
        n->family_count = found;
        from            = ends[node];
    }

    _forest->nodes        = (const struct dj_parsegen_forest_node*)
                            _glr->fnodes.data;
    _forest->node_count   = _glr->fnodes.count;
    _forest->families     = sealed;
    _forest->family_count = count;
    _forest->children     = (const uint32_t*)_glr->children.data;
    _forest->values       = (const unsigned char*)_glr->values.data;
    _forest->value_size   = _glr->value_size;
    _forest->stack_nodes  = _glr->gnodes.count;
    _forest->stack_edges  = _glr->gedges.count;
    _forest->steps        = _glr->steps;

    return 0;
}

/**
 * @brief Sets the size of an element of each of a parse's vectors.
 *
 * @param[in,out] _glr  the parse, its value size set.
 */
static void
d_internal_strides(
    struct dj_parsegen_internal_glr* _glr
)
{
    _glr->gnodes.stride     =
        (uint32_t)sizeof(struct dj_parsegen_internal_glr_node);
    _glr->gedges.stride     =
        (uint32_t)sizeof(struct dj_parsegen_internal_glr_edge);
    _glr->fnodes.stride     = (uint32_t)sizeof(struct dj_parsegen_forest_node);
    _glr->families.stride   =
        (uint32_t)sizeof(struct dj_parsegen_internal_glr_family);
    _glr->children.stride   = 4u;
    _glr->values.stride     = (_glr->value_size > 0u) ? _glr->value_size : 1u;
    _glr->reductions.stride =
        (uint32_t)sizeof(struct dj_parsegen_internal_glr_reduction);
    _glr->empty.stride      =
        (uint32_t)sizeof(struct dj_parsegen_internal_glr_empty);
    _glr->skips.stride      =
        (uint32_t)sizeof(struct dj_parsegen_internal_glr_skip);
    _glr->memo.stride       =
        (uint32_t)sizeof(struct dj_parsegen_internal_glr_memo);
    _glr->memo_items.stride = 4u;
    _glr->partials.stride   =
        (uint32_t)sizeof(struct dj_parsegen_internal_glr_partial);
    _glr->tail_items.stride =
        (uint32_t)sizeof(struct dj_parsegen_internal_glr_empty);

    return;
}

/**
 * @brief The caps a parse is to measure against their bands: each the
 *        caller's, or else its row's where the row is not at the build's
 *        default, or else 0, as the default is said at build time.
 *
 * @param[in]  _options   the options; may be NULL.
 * @param[in]  _settings  the settings an option of 0 stands for.
 * @param[out] _caps      receives the stack nodes', the forest's, the empty
 *                        values' and the partial reductions' caps.
 */
static void
d_internal_extreme_caps(
    const struct dj_parsegen_parse_options*  _options,
    const struct dj_parsegen_parse_settings* _settings,
    uint32_t                                 _caps[4]
)
{
    static const uint32_t knob[4] =
    {
        D_PARSEGEN_PARSE_DEFAULT_NODES,
        D_PARSEGEN_PARSE_DEFAULT_FOREST,
        D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES,
        D_PARSEGEN_PARSE_DEFAULT_PARTIALS
    };
    const uint32_t        rows[4] =
    {
        _settings->max_stack_nodes,
        _settings->max_forest_nodes,
        _settings->max_empty_values,
        _settings->max_partials
    };
    const uint32_t        asked[4] =
    {
        (_options != NULL) ? _options->max_stack_nodes : 0u,
        (_options != NULL) ? _options->max_forest_nodes : 0u,
        (_options != NULL) ? _options->max_empty_values : 0u,
        (_options != NULL) ? _options->max_partials : 0u
    };

    // each cap the caller set, or a row moved from the build's default
    for (uint32_t i = 0u; i < 4u; i++)
    {
        _caps[i] = (asked[i] != 0u)
                   ? asked[i]
                   : ((rows[i] != knob[i]) ? rows[i] : 0u);
    }

    return;
}

/**
 * @brief Warns of each cap the caller or a row set far from its stock value,
 *        and of a hooked parse's value size above
 *        D_PARSEGEN_PARSE_VALUE_SIZE_EXTREME.
 *
 * @note The parse runs as asked: a cap under its stock value divided by
 *       D_PARSEGEN_PARSE_EXTREME_FACTOR may stop ordinary inputs, and one over
 *       that many times it may exhaust memory before it stops anything. A cap
 *       left at the build's default is said at build time instead
 *       (glr_options.h 2); D_PARSEGEN_PARSE_QUIET, or the row glr_warnings
 *       off, silences all of these.
 *
 * @param[in,out] _glr       the parse, its sink set.
 * @param[in]     _options   the options; may be NULL.
 * @param[in]     _settings  the settings an option of 0 stands for.
 */
static void
d_internal_extremes(
    struct dj_parsegen_internal_glr*         _glr,
    const struct dj_parsegen_parse_options*  _options,
    const struct dj_parsegen_parse_settings* _settings
)
{
    static const char* const below[4] =
    {
        "max_stack_nodes is far below its stock value: ordinary inputs may "
        "stop at the cap",
        "max_forest_nodes is far below its stock value: ordinary inputs may "
        "stop at the cap",
        "max_empty_values is far below its stock value: ordinary inputs may "
        "stop at the cap",
        "max_partials is far below its stock value: ordinary inputs may "
        "stop at the cap"
    };
    static const char* const above[4] =
    {
        "max_stack_nodes is far above its stock value: memory may run out "
        "before the cap stops the parse",
        "max_forest_nodes is far above its stock value: memory may run out "
        "before the cap stops the parse",
        "max_empty_values is far above its stock value: memory may run out "
        "before the cap stops the parse",
        "max_partials is far above its stock value: memory may run out "
        "before the cap stops the parse"
    };
    static const uint64_t stock[4] =
    {
        D_PARSEGEN_PARSE_STOCK_NODES,
        D_PARSEGEN_PARSE_STOCK_FOREST,
        D_PARSEGEN_PARSE_STOCK_EMPTY_VALUES,
        D_PARSEGEN_PARSE_STOCK_PARTIALS
    };

    // a quiet parse hears nothing, nor one whose row says not to warn
    if ( ( (_options != NULL)                                       &&
           ((_options->flags & D_PARSEGEN_PARSE_QUIET) != 0u) )     ||
         (_settings->warnings == 0u)                                )
    {
        return;
    }

    uint32_t       caps[4] = {0u, 0u, 0u, 0u};
    const uint16_t code    = (uint16_t)D_PARSEGEN_DIAG_FAMILY_EXTREME_OPTION;

    d_internal_extreme_caps(_options,
                            _settings,
                            caps);

    // each cap the caller or a row set, against its band
    for (uint32_t i = 0u; i < 4u; i++)
    {
        const uint64_t    cap     = caps[i];
        const uint64_t    low     = stock[i] /
                                    (uint64_t)D_PARSEGEN_PARSE_EXTREME_FACTOR;
        const uint64_t    high    = stock[i] *
                                    (uint64_t)D_PARSEGEN_PARSE_EXTREME_FACTOR;
        const char* const message = (cap < low) ? below[i]
                                    : ((cap > high) ? above[i] : NULL);

        // a cap at the build's default, or inside its band, is ordinary
        if ( (cap != 0u)         &&
             (message != NULL) )
        {
            (void)d_parse_diag_emit(_glr->diag,
                                    (int)D_PARSE_SEVERITY_WARNING,
                                    (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                                    code,
                                    d_parse_span_unknown(),
                                    message);
        }
    }

    // a hooked parse's value size, which every node takes
    if ( (_options != NULL)          &&
         (_options->reduce != NULL)  &&
         (_options->value_size > D_PARSEGEN_PARSE_VALUE_SIZE_EXTREME) )
    {
        (void)d_parse_diag_emit(_glr->diag,
                                (int)D_PARSE_SEVERITY_WARNING,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                                code,
                                d_parse_span_unknown(),
                                "value_size is far above its stock value: "
                                "every node's value takes that much memory");
    }

    return;
}

/**
 * @brief The binarize slider a parse runs with: its options', or the setting
 *        an option of 0 stands for; 1 and 2 read as all, and auto resolved by
 *        the tables.
 *
 * @param[in,out] _glr       the parse, its tables, hook and sink set.
 * @param[in]     _options   the options; may be NULL.
 * @param[in]     _settings  the settings an option of 0 stands for.
 * @param[in]     _longest   the tables' longest right side.
 * @return The slider: D_PARSEGEN_BINARIZE_NEVER, or the shortest production
 *         binarized.
 *
 * A build without the binarized walk keeps every production whole, and says
 * so in the sink where the options or a row asked for more than auto; the
 * derivations are the same.
 */
static uint32_t
d_internal_slider(
    struct dj_parsegen_internal_glr*         _glr,
    const struct dj_parsegen_parse_options*  _options,
    const struct dj_parsegen_parse_settings* _settings,
    uint32_t                                 _longest
)
{
    const uint32_t knob  = (uint32_t)D_INTERNAL_PARSEGEN_GLR_BINARIZE_FROM;
    const uint32_t asked = ( (_options != NULL)               &&
                             (_options->binarize_from != 0u) )
                           ? _options->binarize_from
                           : ((_settings->binarize_from != knob)
                              ? _settings->binarize_from : 0u);
    uint32_t       from  = (asked != 0u) ? asked : knob;

    // 1 and 2 read as all: a production that short has nothing to binarize
    if (from < D_PARSEGEN_BINARIZE_ALL)
    {
        from = D_PARSEGEN_BINARIZE_ALL;
    }

    // auto: all where the tables have a conflict and a production of three
    // symbols or more, where binarizing can save work; never otherwise
    if (from == D_PARSEGEN_BINARIZE_AUTO)
    {
        from = ( (_glr->t->conflict_count > 0u)         &&
                 (_longest >= D_PARSEGEN_BINARIZE_ALL)  )
               ? D_PARSEGEN_BINARIZE_ALL : D_PARSEGEN_BINARIZE_NEVER;
    }

#if (D_INTERNAL_PARSEGEN_GLR_BINARIZED == 0)
    // a build without the binarized walk keeps every production whole, and
    // says so where the options or a row asked for more than auto
    if ( (from != D_PARSEGEN_BINARIZE_NEVER)  &&
         (asked != 0u)                        &&
         (asked != D_PARSEGEN_BINARIZE_AUTO) )
    {
        (void)d_parse_diag_emit(_glr->diag,
                                (int)D_PARSE_SEVERITY_WARNING,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                                (uint16_t)D_PARSEGEN_DIAG_FAMILY_BAD_OPTION,
                                d_parse_span_unknown(),
                                "binarize_from is set aside in a build "
                                "without the binarized walk "
                                "(D_CFG_PARSEGEN_GLR_BINARIZED): every "
                                "production is kept whole");
    }

    from = D_PARSEGEN_BINARIZE_NEVER;
#endif  // D_INTERNAL_PARSEGEN_GLR_BINARIZED

    return from;
}

/**
 * @brief Sets up a binarized parse's own storage: each production's empty
 *        tails, by dot, none made yet, and with values, the run buffer.
 *
 * @param[in,out] _glr  the parse, its slider set.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_init_binarized(
    struct dj_parsegen_internal_glr* _glr
)
{
    const struct dj_parsegen_tables* const t     = _glr->t;
    const uint32_t                         slots =
        t->production_rhs[t->production_count];

    // a parse that keeps every production whole needs none
    if (_glr->from == D_PARSEGEN_BINARIZE_NEVER)
    {
        return 0;
    }

    _glr->tails = (uint32_t*)d_internal_alloc(_glr,
                                              (slots > 0u) ? slots : 1u,
                                              4u);
    _glr->run   = (_glr->value_size > 0u)
                  ? (unsigned char*)d_internal_alloc(
                        _glr,
                        _glr->scratch.reserved,
                        _glr->value_size)
                  : NULL;

    // the tails, none made, and the run an intermediate node is keyed by
    if ( (!_glr->tails)                                  ||
         ( (_glr->value_size > 0u) && (!_glr->run) )     )
    {
        return -1;
    }

    // the stamped tables start at 1, as a slot never filled is stamped 0; the
    // empty derivations' completions are kept under the first
    _glr->partial_map.stamp = 1u;
    _glr->completed.stamp   = 1u;

    memset(_glr->tails,
           0xFF,
           (size_t)((slots > 0u) ? slots : 1u) * 4u);

    return 0;
}

/**
 * @brief Gives each cap the caller left 0 the value it stands for: its row's,
 *        or the build's default.
 *
 * @param[in,out] _glr       the parse, the caller's caps set.
 * @param[in]     _settings  the settings an option of 0 stands for.
 */
static void
d_internal_caps(
    struct dj_parsegen_internal_glr*         _glr,
    const struct dj_parsegen_parse_settings* _settings
)
{
    _glr->max_nodes    = (_glr->max_nodes)
                         ? _glr->max_nodes
                         : _settings->max_stack_nodes;
    _glr->max_forest   = (_glr->max_forest)
                         ? _glr->max_forest
                         : _settings->max_forest_nodes;
    _glr->max_empty    = (_glr->max_empty)
                         ? _glr->max_empty
                         : _settings->max_empty_values;
    _glr->max_partials = (_glr->max_partials)
                         ? _glr->max_partials
                         : _settings->max_partials;

    return;
}

/**
 * @brief Takes a parse's hook, value size and caps from its options, where
 *        it has some.
 *
 * @param[in,out] _glr      the parse.
 * @param[in]     _options  the options; may be NULL.
 */
static void
d_internal_take_options(
    struct dj_parsegen_internal_glr*        _glr,
    const struct dj_parsegen_parse_options* _options
)
{
    // no options: no hook, and every cap left 0
    if (_options == NULL)
    {
        return;
    }

    _glr->reduce       = _options->reduce;
    _glr->reduce_ctx   = _options->reduce_ctx;
    _glr->value_size   = (_options->reduce) ? _options->value_size : 0u;
    _glr->max_nodes    = _options->max_stack_nodes;
    _glr->max_forest   = _options->max_forest_nodes;
    _glr->max_empty    = _options->max_empty_values;
    _glr->max_partials = _options->max_partials;

    return;
}

/**
 * @brief Sets up a parse: its caps, arrays and scratch.
 *
 * @param[in,out] _glr      the parse, zeroed, its tables, lattice, arena and
 *                          sink set.
 * @param[in]     _options  the options; may be NULL.
 * @return 0 on success; -1 on a bad option (reported) or when the arena
 *         refused.
 */
static int
d_internal_init(
    struct dj_parsegen_internal_glr*        _glr,
    const struct dj_parsegen_parse_options* _options
)
{
    const struct dj_parsegen_tables* const t       = _glr->t;
    const uint32_t                         n       = _glr->positions;
    const uint32_t                         inner   =
        t->symbol_count - t->terminal_count;
    uint32_t                               longest = 1u;

    // what an option of 0 stands for, read once as the parse starts
    struct dj_parsegen_parse_settings settings;  // filled before it is read
    d_parsegen_parse_settings(&settings);

    d_internal_take_options(_glr,
                            _options);

    // a hook needs a value of at least 8 bytes
    if ( (_glr->reduce) &&
         (_glr->value_size < 8u) )
    {
        return d_internal_bad_input(
                   _glr,
                   "a parse with a reduce hook needs values of at "
                   "least 64 bits");
    }

    d_internal_extremes(_glr,
                        _options,
                        &settings);
    d_internal_caps(_glr,
                    &settings);

    _glr->top       = D_INTERNAL_GLR_NONE;
    _glr->recording = D_INTERNAL_GLR_NONE;

    // the longest right side sizes the scratch
    for (uint32_t p = 0u; p < t->production_count; p++)
    {
        const uint32_t length = d_parsegen_tables_rhs_length(t,
                                                             p);

        longest = (length > longest) ? length : longest;
    }

    d_internal_strides(_glr);

    _glr->from              = d_internal_slider(_glr,
                                                _options,
                                                &settings,
                                                longest);
    _glr->scratch.reserved  = longest;
    _glr->scratch.data      = d_internal_alloc(_glr,
                                               longest * 4u,
                                               4u);
    _glr->pointers.data     = d_internal_alloc(_glr,
                                               longest,
                                               (uint32_t)sizeof(const void*));
    _glr->value             =
        (unsigned char*)d_internal_alloc(_glr,
                                         1u,
                                         (_glr->value_size > 8u)
                                         ? _glr->value_size : 8u);
    _glr->head              = (uint32_t*)d_internal_alloc(_glr,
                                                          n,
                                                          4u);
    _glr->pending           = (uint32_t*)d_internal_alloc(_glr,
                                                          n,
                                                          4u);
    _glr->start_node        =
        (uint32_t*)d_internal_alloc(_glr,
                                    t->start_count,
                                    4u);
    _glr->empty_index       = (uint32_t*)d_internal_alloc(_glr,
                                                          inner,
                                                          4u);

    if ( (!_glr->scratch.data)   ||
         (!_glr->pointers.data)  ||
         (!_glr->value)          ||
         (!_glr->head)           ||
         (!_glr->pending)        ||
         (!_glr->start_node)     ||
         (!_glr->empty_index) )
    {
        return -1;
    }

    memset(_glr->head,
           0xFF,
           (size_t)n * 4u);
    memset(_glr->pending,
           0xFF,
           (size_t)n * 4u);
    memset(_glr->empty_index,
           0xFF,
           (size_t)((inner > 0u) ? inner : 1u) * 4u);

    return d_internal_init_binarized(_glr);
}

/**
 * @brief The parse proper: the starts' first nodes, then each live position's
 *        reductions, accepts and shifts, in order.
 *
 * @param[in,out] _glr  the parse, set up.
 * @return 0 when it ran to the end; -1 when it is limited.
 */
static int
d_internal_run(
    struct dj_parsegen_internal_glr* _glr
)
{
    if (d_internal_empties(_glr) != 0)
    {
        return -1;
    }

    // each start's node at position 0, with its empty reductions
    for (uint32_t k = 0u; k < _glr->t->start_count; k++)
    {
        _glr->start_node[k] = d_internal_gnode(_glr,
                                               _glr->t->start_state[k],
                                               0u,
                                               NULL);

        if ( (_glr->start_node[k] == D_INTERNAL_GLR_NONE)              ||
             (d_internal_reductions_of(
                  _glr,
                  _glr->start_node[k],
                  1,
                  D_INTERNAL_GLR_NONE,
                  D_INTERNAL_GLR_NONE) != 0)                           )
        {
            return -1;
        }
    }

    // each position in turn: reductions, accepts, then shifts
    for (uint32_t position = 0u; position < _glr->positions; position++)
    {
        // a position no node reached is passed
        if (_glr->head[position] == D_INTERNAL_GLR_NONE)
        {
            continue;
        }

        if ( (d_internal_reduce_all(_glr,
                                    position) != 0)  ||
             (d_internal_accept(_glr,
                                position) != 0)      ||
             (d_internal_shift(_glr,
                               position) != 0)       )
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Marks a parsed forest cyclic when a derivation from its top reaches a
 *        node again, and says so: the input then has infinitely many parses.
 *
 * @param[in,out] _glr     the parse.
 * @param[in,out] _forest  the sealed forest.
 * @return 0; a cap reached on the way is the forest's status.
 */
static int
d_internal_cycles(
    struct dj_parsegen_internal_glr* _glr,
    struct dj_parsegen_forest*       _forest
)
{
    // only a forest that parsed is ordered
    if (_forest->status != (uint32_t)D_PARSEGEN_PARSE_OK)
    {
        return 0;
    }

    uint32_t* order  = NULL;
    uint32_t  count  = 0u;
    int       cyclic = 0;

    if (d_parsegen_forest_internal_order(_forest,
                                         _glr->arena,
                                         &order,
                                         &count,
                                         &cyclic) != 0)
    {
        _forest->status = (uint32_t)D_PARSEGEN_PARSE_LIMIT;
        _forest->top    = D_INTERNAL_GLR_NONE;

        return 0;
    }

    _forest->cyclic = (cyclic != 0) ? 1u : 0u;

    // a cycle is warned of: the input has infinitely many parses
    if (cyclic)
    {
        (void)d_parse_diag_emit(_glr->diag,
                                (int)D_PARSE_SEVERITY_WARNING,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                                (uint16_t)D_PARSEGEN_DIAG_FAMILY_CYCLIC,
                                d_parse_span_unknown(),
                                "the input has infinitely many parses: a "
                                "symbol derives itself");
    }

    return 0;
}

/**
 * @brief Fills the forest's status, failure and counts once the parse has run.
 *
 * @param[in,out] _glr     the parse.
 * @param[in,out] _forest  the forest.
 * @return 0 on success; -1 when the arena refused even the result.
 */
static int
d_internal_finish(
    struct dj_parsegen_internal_glr* _glr,
    struct dj_parsegen_forest*       _forest
)
{
    // the expected terminals, empty unless the parse fails
    if (d_parsegen_termset_alloc(&_forest->expected,
                                 _glr->arena,
                                 _glr->t->terminal_count) != 0)
    {
        return -1;
    }

    _forest->top           = D_INTERNAL_GLR_NONE;
    _forest->furthest      = _glr->positions - 1u;
    _forest->binarize_from = _glr->from;

    // a capped parse is limited, whatever it found
    if (_glr->limited)
    {
        _forest->status = (uint32_t)D_PARSEGEN_PARSE_LIMIT;
    }
    else if ( (_glr->top != D_INTERNAL_GLR_NONE)                      &&
              (D_INTERNAL_GLR_FNODE(_glr, _glr->top).first_family !=
               D_INTERNAL_GLR_NONE)                                   )
    {
        _forest->status = (uint32_t)D_PARSEGEN_PARSE_OK;
        _forest->top    = _glr->top;
    }
    else
    {
        _forest->status   = (uint32_t)D_PARSEGEN_PARSE_FAILED;
        _forest->furthest = d_internal_expected(_glr,
                                                &_forest->expected);

        // even the failure's report, its expected set or its stacks, reached
        // a cap
        if ( (_forest->furthest == D_INTERNAL_GLR_NONE) ||
             (d_internal_stacks(_glr,
                                _forest->furthest,
                                &_forest->stacks) != 0) )
        {
            _forest->status   = (uint32_t)D_PARSEGEN_PARSE_LIMIT;
            _forest->furthest = 0u;
            d_parsegen_termset_clear(&_forest->expected);
            memset(&_forest->stacks,
                   0,
                   sizeof(_forest->stacks));
        }
    }

    // a parse that did not succeed has no top
    if (_forest->status != (uint32_t)D_PARSEGEN_PARSE_OK)
    {
        (void)d_parse_diag_emit(
            _glr->diag,
            (int)D_PARSE_SEVERITY_ERROR,
            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
            (_forest->status == (uint32_t)D_PARSEGEN_PARSE_LIMIT)
                ? (uint16_t)D_PARSEGEN_DIAG_FAMILY_PARSE_LIMIT
                : (uint16_t)D_PARSEGEN_DIAG_FAMILY_PARSE_FAILED,
            d_parse_span_unknown(),
            (_forest->status == (uint32_t)D_PARSEGEN_PARSE_LIMIT)
                ? "the parse reached a cap"
                : "the input does not parse");
    }

    // a limited parse may not even seal; its forest is then empty
    if (d_internal_seal(_glr,
                        _forest) != 0)
    {
        _forest->status     = (uint32_t)D_PARSEGEN_PARSE_LIMIT;
        _forest->node_count = 0u;
        _forest->top        = D_INTERNAL_GLR_NONE;

        return 0;
    }

    return d_internal_cycles(_glr,
                             _forest);
}

/*
d_parsegen_parse
  RNGLR over the lattice's positions in order, as this file's banner gives it:
the state set up, the edges by position, each position's lookahead set, then the
run. A cap reached still finishes the forest, so what was found is there, with
the status saying why it stopped.
*/
int
d_parsegen_parse(
    const struct dj_parsegen_tables*        _tables,
    const struct dj_parsegen_lattice*       _lattice,
    const struct dj_parsegen_parse_options* _options,
    struct dj_arena*                        _arena,
    struct dj_parsegen_forest*              _forest,
    struct dj_parse_diag_sink*              _diag
)
{
    if ( (!_tables)   ||
         (!_lattice)  ||
         (!_arena)    ||
         (!_forest) )
    {
        return -1;
    }

    struct dj_parsegen_internal_glr glr = {0};

    memset(&glr,
           0,
           sizeof(glr));
    memset(_forest,
           0,
           sizeof(*_forest));
    glr.t            = _tables;
    glr.lattice      = _lattice;
    glr.arena        = _arena;
    glr.diag         = _diag;
    glr.positions    = _lattice->positions;
    _forest->tables  = _tables;
    _forest->lattice = _lattice;

    if ( (_lattice->positions == 0u)  ||
         ( (_lattice->edge_count > 0u) &&
           (!_lattice->edges) )       ||
         (_tables->start_count == 0u) )
    {
        return d_internal_bad_input(
                   &glr,
                   "the lattice has no positions, or the tables no "
                   "start");
    }

    if ( (d_internal_init(&glr,
                          _options) != 0)  ||
         (d_internal_edges(&glr) != 0)     ||
         (d_internal_lookahead(&glr) != 0) )
    {
        // a setup that failed short of a cap is an error; at a cap the
        // parse reports the limit
        if (!glr.limited)
        {
            return -1;
        }
    }
    else
    {
        (void)d_internal_run(&glr);
    }

    return d_internal_finish(&glr,
                             _forest);
}

/*
d_parsegen_parse_bytes
  Builds the lattice in the arena, one edge for each byte some class has; a byte
no class has gets no edge, so the parse stops at it. Then d_parsegen_parse.
*/
int
d_parsegen_parse_bytes(
    const struct dj_parsegen_tables*        _tables,
    const void*                             _bytes,
    size_t                                  _length,
    const struct dj_parsegen_parse_options* _options,
    struct dj_arena*                        _arena,
    struct dj_parsegen_forest*              _forest,
    struct dj_parse_diag_sink*              _diag
)
{
    if ( (!_tables)     ||
         (!_arena)      ||
         (!_forest)     ||
         ( (_length > 0u) &&
           (!_bytes) )  ||
         (_length >= (size_t)D_PARSEGEN_SKIP) )
    {
        return -1;
    }

    // tables over tokens cannot read bytes
    if (!_tables->bytemap)
    {
        (void)d_parse_diag_emit(_diag,
                                (int)D_PARSE_SEVERITY_ERROR,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                                (uint16_t)D_PARSEGEN_DIAG_FAMILY_BAD_INPUT,
                                d_parse_span_unknown(),
                                "the tables were not made from a byte "
                                "grammar");

        return -1;
    }

    struct dj_parsegen_lattice* const lattice =
        (struct dj_parsegen_lattice*)d_arena_allocate_array(
            _arena,
            1u,
            sizeof(struct dj_parsegen_lattice),
            8u);
    struct dj_parsegen_edge* const    edges   =
        (struct dj_parsegen_edge*)d_arena_allocate_array(
            _arena,
            (_length > 0u) ? _length : 1u,
            sizeof(struct dj_parsegen_edge),
            8u);

    if ( (!lattice) ||
         (!edges) )
    {
        return -1;
    }

    const unsigned char* const bytes = (const unsigned char*)_bytes;
    uint32_t                   count = 0u;

    // one edge a byte, its terminal from the byte map
    for (size_t at = 0u; at < _length; at++)
    {
        const uint16_t terminal = _tables->bytemap[bytes[at]];

        // a byte no terminal matches makes no edge
        if (terminal == 0xFFFFu)
        {
            continue;
        }

        memset(&edges[count],
               0,
               sizeof(edges[count]));
        edges[count].from     = (uint32_t)at;
        edges[count].to       = (uint32_t)at + 1u;
        edges[count].terminal = terminal;
        count++;
    }

    lattice->edges      = edges;
    lattice->edge_count = count;
    lattice->positions  = (uint32_t)_length + 1u;

    return d_parsegen_parse(_tables,
                            lattice,
                            _options,
                            _arena,
                            _forest,
                            _diag);
}

// dj_internal_glr_settings_reader
//   variable: the reader an option of 0 consults, installed by
// d_parsegen_parse_settings_from; NULL for the knobs.
static dj_parsegen_parse_settings_fn dj_internal_glr_settings_reader = NULL;

/*
d_parsegen_parse_settings
  The knobs' values, then the reader's, where one is installed; a value the
reader leaves 0 keeps the knob's, as an option of 0 would.
*/
void
d_parsegen_parse_settings(
    struct dj_parsegen_parse_settings* _settings
)
{
    // nowhere to put them
    if (!_settings)
    {
        return;
    }

    _settings->binarize_from    =
        (uint32_t)D_INTERNAL_PARSEGEN_GLR_BINARIZE_FROM;
    _settings->max_stack_nodes  = D_PARSEGEN_PARSE_DEFAULT_NODES;
    _settings->max_forest_nodes = D_PARSEGEN_PARSE_DEFAULT_FOREST;
    _settings->max_empty_values = D_PARSEGEN_PARSE_DEFAULT_EMPTY_VALUES;
    _settings->max_partials     = D_PARSEGEN_PARSE_DEFAULT_PARTIALS;
    _settings->warnings         = 1u;

    // no reader: the knobs stand
    if (dj_internal_glr_settings_reader == NULL)
    {
        return;
    }

    struct dj_parsegen_parse_settings read = *_settings;
    dj_internal_glr_settings_reader(&read);

    _settings->binarize_from    = (read.binarize_from != 0u)
                                  ? read.binarize_from
                                  : _settings->binarize_from;
    _settings->max_stack_nodes  = (read.max_stack_nodes != 0u)
                                  ? read.max_stack_nodes
                                  : _settings->max_stack_nodes;
    _settings->max_forest_nodes = (read.max_forest_nodes != 0u)
                                  ? read.max_forest_nodes
                                  : _settings->max_forest_nodes;
    _settings->max_empty_values = (read.max_empty_values != 0u)
                                  ? read.max_empty_values
                                  : _settings->max_empty_values;
    _settings->max_partials     = (read.max_partials != 0u)
                                  ? read.max_partials
                                  : _settings->max_partials;
    _settings->warnings         = (read.warnings != 0u) ? 1u : 0u;

    return;
}

/*
d_parsegen_parse_settings_from
  Installs the reader, or NULL to go back to the knobs.
*/
void
d_parsegen_parse_settings_from(
    dj_parsegen_parse_settings_fn _reader
)
{
    dj_internal_glr_settings_reader = _reader;

    return;
}

/*
d_parsegen_forest_value
  An offset into the forest's values.
*/
const void*
d_parsegen_forest_value(
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _node
)
{
    if ( (!_forest)                   ||
         (_forest->value_size == 0u)  ||
         (_node >= _forest->node_count) )
    {
        return NULL;
    }

    return _forest->values + _forest->nodes[_node].value;
}

/*
d_parsegen_forest_child
  An index into the forest's children, through the family's first child.
*/
uint32_t
d_parsegen_forest_child(
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _family,
    uint32_t                         _index
)
{
    if ( (!_forest)                          ||
         (_family >= _forest->family_count)  ||
         (_index >= _forest->families[_family].child_count) )
    {
        return D_PARSEGEN_LR_NONE;
    }

    return _forest->children[_forest->families[_family].first_child + _index];
}

/*
d_parsegen_forest_handle
  The handle of the family's production, read from the tables.
*/
uint32_t
d_parsegen_forest_handle(
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _family
)
{
    if ( (!_forest) ||
         (_family >= _forest->family_count) )
    {
        return D_PARSEGEN_NO_HANDLE;
    }

    // a top family's start index is also its production, $accept -> S,
    // which has no handle
    return _forest->tables->production_handle[
               _forest->families[_family].production];
}

/*
d_parsegen_forest_stack_edge
  An index into the stacks' edges, through the node's first edge.
*/
uint32_t
d_parsegen_forest_stack_edge(
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _node,
    uint32_t                         _index,
    uint32_t*                        _label
)
{
    if ( (!_forest)                             ||
         (_node >= _forest->stacks.node_count)  ||
         (_index >= _forest->stacks.nodes[_node].edge_count) )
    {
        return D_PARSEGEN_LR_NONE;
    }

    const struct dj_parsegen_stack_edge* const edge =
        &_forest->stacks.edges[_forest->stacks.nodes[_node].first_edge +
                               _index];

    // the label, where the caller asked for it
    if (_label != NULL)
    {
        *_label = edge->label;
    }

    return edge->target;
}
