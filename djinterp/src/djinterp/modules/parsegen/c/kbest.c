/*******************************************************************************
* djinterp [parsegen]                                                    kbest.c
*
*   Lazy k-best over an acyclic forest: Huang and Chiang's third
* algorithm. Each node's derivations are found in order only as far as they
* are asked for; each has a candidate heap, seeded with every family's best
* vector, and a derivation found puts its successors there - each raising
* one child's rank by one - once those children have that many.
*   Where the algorithm recurses for a child's next derivation, this keeps a
* stack of its own: a frame is a node and the rank it must reach. The forest
* is acyclic, so a frame only ever waits on nodes below it, and the stack is
* at most as deep as the forest.
*   The order of a node's derivations is the key forest.c's header gives:
* cost, then priority (higher first), then production, family and ranks.
*
*
* path:      /src/djinterp/modules/parsegen/c/kbest.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.11
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/glr.h"  // corresponding header
// std
#include <string.h>  // memcpy, memset
// djinterp
#include "./forest_internal.h"  // the walk that orders a forest
#include "../../../../../inc/djinterp/c/memory/arena.h"  // d_arena_allocate_array


// D_INTERNAL_KBEST_NONE
//   macro: "none".
#define D_INTERNAL_KBEST_NONE   0xFFFFFFFFu

// dj_parsegen_internal_kbest_entry
//   struct: a derivation, found or a candidate: a family and the offset of
// its children's ranks in the pool - both none for a leaf - and its cost.
struct dj_parsegen_internal_kbest_entry
{
    uint32_t family;
    uint32_t ranks;
    uint64_t cost;
};

// dj_parsegen_internal_kbest_node
//   struct: one node's derivations so far, its candidates, and whether the
// successors of its last derivation are still to be put among them, from
// which child on.
struct dj_parsegen_internal_kbest_node
{
    struct dj_parsegen_internal_kbest_entry* found;
    struct dj_parsegen_internal_kbest_entry* heap;
    uint32_t                                 found_count;
    uint32_t                                 found_capacity;
    uint32_t                                 heap_count;
    uint32_t                                 heap_capacity;
    uint32_t                                 exhausted;
    uint32_t                                 pending;
    uint32_t                                 scan;
    uint32_t                                 reserved;
};

// dj_parsegen_internal_kbest_frame
//   struct: a node that must reach a rank.
struct dj_parsegen_internal_kbest_frame
{
    uint32_t node;
    uint32_t rank;
};

// dj_parsegen_internal_kbest
//   struct: the state behind a dj_parsegen_kbest.
struct dj_parsegen_internal_kbest
{
    const struct dj_parsegen_forest*         forest;
    struct dj_arena*                         arena;
    struct dj_parsegen_internal_kbest_node*  nodes;
    uint32_t*                                pool;
    uint32_t                                 pool_count;
    uint32_t                                 pool_capacity;
    struct dj_parsegen_internal_kbest_frame* stack;
    uint32_t                                 stack_capacity;
    uint32_t                                 reserved;
};

/**
 * @brief Doubles an array drawn from the arena.
 *
 * @param[in,out] _arena     the arena.
 * @param[out]    _data      the array; updated.
 * @param[in]     _count     how many entries are in use.
 * @param[in,out] _capacity  the capacity; updated.
 * @param[in]     _stride    an entry's size.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_kbest_internal_grow(
    struct dj_arena* _arena,
    void**           _data,
    uint32_t         _count,
    uint32_t*        _capacity,
    size_t           _stride
)
{
    const uint32_t capacity = (*_capacity > 0u) ? *_capacity * 2u : 4u;
    void* const    grown    = d_arena_allocate_array(_arena,
                                                     capacity,
                                                     _stride,
                                                     8u);

    if ( (!grown) ||
         (capacity < *_capacity) )
    {
        return -1;
    }

    // what the old array held, carried over
    if (_count > 0u)
    {
        memcpy(grown,
               *_data,
               (size_t)_count * _stride);
    }

    *_data     = grown;
    *_capacity = capacity;

    return 0;
}

/**
 * @brief Whether one derivation of a node comes before another.
 *
 * @param[in] _kb  the k-best state.
 * @param[in] _a   a derivation.
 * @param[in] _b   another, of the same node.
 * @return 1 if `_a` comes first; 0 otherwise.
 */
static int
d_parsegen_kbest_internal_before(
    const struct dj_parsegen_internal_kbest*       _kb,
    const struct dj_parsegen_internal_kbest_entry* _a,
    const struct dj_parsegen_internal_kbest_entry* _b
)
{
    // the cheaper derivation first
    if (_a->cost != _b->cost)
    {
        return (_a->cost < _b->cost) ? 1 : 0;
    }

    const struct dj_parsegen_forest* const forest = _kb->forest;

    // at equal cost, the family of the higher priority, then the lower
    // production, then the earlier family
    if (_a->family != _b->family)
    {
        const uint32_t pa = forest->families[_a->family].production;
        const uint32_t pb = forest->families[_b->family].production;
        const int32_t  qa = forest->tables->production_priority[pa];
        const int32_t  qb = forest->tables->production_priority[pb];

        if (qa != qb)
        {
            return (qa > qb) ? 1 : 0;
        }

        if (pa != pb)
        {
            return (pa < pb) ? 1 : 0;
        }

        return (_a->family < _b->family) ? 1 : 0;
    }

    // within one family, the lower ranks first, child by child
    for (uint32_t at = 0u; at < forest->families[_a->family].child_count; at++)
    {
        const uint32_t ra = _kb->pool[_a->ranks + at];
        const uint32_t rb = _kb->pool[_b->ranks + at];

        if (ra != rb)
        {
            return (ra < rb) ? 1 : 0;
        }
    }

    return 0;
}

/**
 * @brief Puts a candidate on a node's heap.
 *
 * @param[in,out] _kb     the k-best state.
 * @param[in]     _node   the node.
 * @param[in]     _entry  the candidate.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_kbest_internal_push(
    struct dj_parsegen_internal_kbest*             _kb,
    uint32_t                                       _node,
    const struct dj_parsegen_internal_kbest_entry* _entry
)
{
    struct dj_parsegen_internal_kbest_node* const n = &_kb->nodes[_node];
    uint32_t at = n->heap_count;

    // room for one more on the heap
    if ( (n->heap_count == n->heap_capacity) &&
         (d_parsegen_kbest_internal_grow(
              _kb->arena,
              (void**)&n->heap,
              n->heap_count,
              &n->heap_capacity,
              sizeof(*_entry)) != 0)         )
    {
        return -1;
    }

    n->heap_count++;

    // sift up: the entry rises past every parent it comes before
    while ( (at > 0u)                                                &&
            (d_parsegen_kbest_internal_before(_kb,
                                              _entry,
                                              &n->heap[(at - 1u) / 2u])) )
    {
        n->heap[at] = n->heap[(at - 1u) / 2u];
        at          = (at - 1u) / 2u;
    }

    n->heap[at] = *_entry;

    return 0;
}

/**
 * @brief Takes a node's best candidate off its heap and appends it to what the
 *        node has found; its successors are then pending.
 *
 * @param[in,out] _kb    the k-best state.
 * @param[in]     _node  the node; its heap must not be empty.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_kbest_internal_pop(
    struct dj_parsegen_internal_kbest* _kb,
    uint32_t                           _node
)
{
    struct dj_parsegen_internal_kbest_node* const n    = &_kb->nodes[_node];
    const struct dj_parsegen_internal_kbest_entry best = n->heap[0];
    const struct dj_parsegen_internal_kbest_entry last =
        n->heap[--n->heap_count];
    uint32_t                                      at   = 0u;

    // sift down: the last entry sinks from the root until neither child comes
    // before it
    for (;;)
    {
        uint32_t child = (at * 2u) + 1u;

        if (child >= n->heap_count)
        {
            break;
        }

        // the better of the two children
        if ( (child + 1u < n->heap_count)                     &&
             (d_parsegen_kbest_internal_before(_kb,
                                               &n->heap[child + 1u],
                                               &n->heap[child])) )
        {
            child++;
        }

        // neither child comes before the last entry: it goes here
        if (!d_parsegen_kbest_internal_before(_kb,
                                              &n->heap[child],
                                              &last))
        {
            break;
        }

        n->heap[at] = n->heap[child];
        at          = child;
    }

    if (n->heap_count > 0u)
    {
        n->heap[at] = last;
    }

    // room for one more found derivation
    if ( (n->found_count == n->found_capacity)               &&
         (d_parsegen_kbest_internal_grow(_kb->arena,
                                         (void**)&n->found,
                                         n->found_count,
                                         &n->found_capacity,
                                         sizeof(best)) != 0) )
    {
        return -1;
    }

    n->found[n->found_count++] = best;
    n->pending                 = 1u;
    n->scan                    = 0u;

    // successors raise only from the last raised child on
    for (uint32_t c = 0u;
         c < _kb->forest->families[best.family].child_count;
         c++)
    {
        // successors raise only from the last raised child on
        if (_kb->pool[best.ranks + c] > 0u)
        {
            n->scan = c;
        }
    }

    return 0;
}

/**
 * @brief Makes a candidate of a family: its children at the ranks given, with
 *        one child raised by one if `_raise` names it.
 *
 * @param[in,out] _kb      the k-best state.
 * @param[in]     _node    the node the family is of.
 * @param[in]     _family  the family.
 * @param[in]     _ranks   the ranks' offset in the pool, or
 *                         D_INTERNAL_KBEST_NONE for all zero.
 * @param[in]     _raise   the child raised, or D_INTERNAL_KBEST_NONE.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_kbest_internal_candidate(
    struct dj_parsegen_internal_kbest* _kb,
    uint32_t                           _node,
    uint32_t                           _family,
    uint32_t                           _ranks,
    uint32_t                           _raise
)
{
    const struct dj_parsegen_forest* const        forest = _kb->forest;
    const struct dj_parsegen_forest_family* const family =
        &forest->families[_family];
    struct dj_parsegen_internal_kbest_entry       entry  = {0};

    // room in the rank pool for the family's children
    while (_kb->pool_count + family->child_count > _kb->pool_capacity)
    {
        if (d_parsegen_kbest_internal_grow(_kb->arena,
                                           (void**)&_kb->pool,
                                           _kb->pool_count,
                                           &_kb->pool_capacity,
                                           4u) != 0)
        {
            return -1;
        }
    }

    entry.family = _family;
    entry.ranks  = _kb->pool_count;
    entry.cost   = family->cost;

    // each child at the rank the base gives it, the raised one a rank lower
    for (uint32_t c = 0u; c < family->child_count; c++)
    {
        const uint32_t child = forest->children[family->first_child + c];
        const uint32_t base  = (_ranks != D_INTERNAL_KBEST_NONE)
                               ? _kb->pool[_ranks + c]
                               : 0u;
        const uint32_t rank  = base + ((c == _raise) ? 1u : 0u);
        const uint64_t cost  = _kb->nodes[child].found[rank].cost;

        _kb->pool[entry.ranks + c] = rank;
        entry.cost                 = (entry.cost > UINT64_MAX - cost)
                                     ? UINT64_MAX
                                     : entry.cost + cost;
    }

    _kb->pool_count += family->child_count;

    return d_parsegen_kbest_internal_push(_kb,
                                          _node,
                                          &entry);
}

/**
 * @brief Seeds a node: a leaf has its one derivation; an inner node a candidate
 *        per family at its children's best, of which the best is found.
 *
 * @param[in,out] _kb    the k-best state.
 * @param[in]     _node  the node.
 * @return 0 on success; -1 when the arena refused.
 *
 * Every child must have its best.
 */
static int
d_parsegen_kbest_internal_start(
    struct dj_parsegen_internal_kbest* _kb,
    uint32_t                           _node
)
{
    const struct dj_parsegen_forest_node* const   node =
        &_kb->forest->nodes[_node];
    struct dj_parsegen_internal_kbest_node* const n    = &_kb->nodes[_node];

    // a leaf has exactly one derivation, of its own cost
    if (node->family_count == 0u)
    {
        n->found = (struct dj_parsegen_internal_kbest_entry*)
                   d_arena_allocate_array(_kb->arena,
                                          1u,
                                          sizeof(*n->found),
                                          8u);

        if (!n->found)
        {
            return -1;
        }

        n->found[0].family = D_INTERNAL_KBEST_NONE;
        n->found[0].ranks  = D_INTERNAL_KBEST_NONE;
        n->found[0].cost   = node->cost;
        n->found_count     = 1u;
        n->found_capacity  = 1u;
        n->exhausted       = 1u;

        return 0;
    }

    // a candidate per family, each child at its best
    for (uint32_t f = 0u; f < node->family_count; f++)
    {
        if (d_parsegen_kbest_internal_candidate(_kb,
                                                _node,
                                                node->first_family + f,
                                                D_INTERNAL_KBEST_NONE,
                                                D_INTERNAL_KBEST_NONE) != 0)
        {
            return -1;
        }
    }

    return d_parsegen_kbest_internal_pop(_kb,
                                         _node);
}

/**
 * @brief Puts the successors of a node's last derivation among its candidates,
 *        or names a child that must first find one more.
 *
 * @param[in,out] _kb    the k-best state.
 * @param[in]     _node  the node; its successors must be pending.
 * @param[out]    _wait  receives a frame to run first, its node
 *                       D_INTERNAL_KBEST_NONE when there is none and the
 *                       successors are placed.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_kbest_internal_successors(
    struct dj_parsegen_internal_kbest*       _kb,
    uint32_t                                 _node,
    struct dj_parsegen_internal_kbest_frame* _wait
)
{
    struct dj_parsegen_internal_kbest_node* const n      = &_kb->nodes[_node];
    const struct dj_parsegen_internal_kbest_entry last   =
        n->found[n->found_count - 1u];
    const struct dj_parsegen_forest_family* const family =
        &_kb->forest->families[last.family];

    _wait->node = D_INTERNAL_KBEST_NONE;

    // a child whose next rank is not yet found is found first
    for (uint32_t c = n->scan; c < family->child_count; c++)
    {
        const uint32_t child = _kb->forest->children[family->first_child + c];
        const uint32_t rank  = _kb->pool[last.ranks + c] + 1u;

        if ( (_kb->nodes[child].found_count <= rank) &&
             (!_kb->nodes[child].exhausted)          )
        {
            n->scan     = c;
            _wait->node = child;
            _wait->rank = rank;

            return 0;
        }
    }

    // every child that can is ready: the successors, from the last raised
    uint32_t first = 0u;

    // the last child the derivation raised
    for (uint32_t c = 0u; c < family->child_count; c++)
    {
        first = (_kb->pool[last.ranks + c] > 0u) ? c : first;
    }

    // a successor raises each child from there on that has a next rank
    for (uint32_t c = first; c < family->child_count; c++)
    {
        const uint32_t child = _kb->forest->children[family->first_child + c];
        const uint32_t rank  = _kb->pool[last.ranks + c] + 1u;

        if ( (_kb->nodes[child].found_count > rank)            &&
             (d_parsegen_kbest_internal_candidate(_kb,
                                                  _node,
                                                  last.family,
                                                  last.ranks,
                                                  c) != 0)     )
        {
            return -1;
        }
    }

    n->pending = 0u;

    return 0;
}

/**
 * @brief Finds a node's derivations up to a rank, or all it has: the lazy
 *        algorithm's recursion, on the state's own stack.
 *
 * @param[in,out] _kb    the k-best state.
 * @param[in]     _node  the node.
 * @param[in]     _rank  the rank.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_kbest_internal_ensure(
    struct dj_parsegen_internal_kbest* _kb,
    uint32_t                           _node,
    uint32_t                           _rank
)
{
    uint32_t depth = 0u;

    _kb->stack[depth].node   = _node;
    _kb->stack[depth++].rank = _rank;

    // the lazy algorithm's recursion, on the state's own stack
    while (depth > 0u)
    {
        const struct dj_parsegen_internal_kbest_frame frame =
            _kb->stack[depth - 1u];
        struct dj_parsegen_internal_kbest_node* const n     =
            &_kb->nodes[frame.node];
        struct dj_parsegen_internal_kbest_frame       wait  = {0};

        // a node with the rank found, or with none left, is done
        if ( (n->found_count > frame.rank) ||
             (n->exhausted) )
        {
            depth--;

            continue;
        }

        // the successors of the last found derivation come first
        if (n->pending)
        {
            if (d_parsegen_kbest_internal_successors(_kb,
                                                     frame.node,
                                                     &wait) != 0)
            {
                return -1;
            }

            // a child must find its next rank before they can be placed
            if (wait.node != D_INTERNAL_KBEST_NONE)
            {
                if (depth >= _kb->stack_capacity)
                {
                    return -1;
                }

                _kb->stack[depth++] = wait;

                continue;
            }
        }

        // an empty heap: the node has no more derivations
        if (n->heap_count == 0u)
        {
            n->exhausted = 1u;

            continue;
        }

        if (d_parsegen_kbest_internal_pop(_kb,
                                          frame.node) != 0)
        {
            return -1;
        }
    }

    return 0;
}

/*
d_parsegen_kbest_init
  Allocates a record per node and a stack as deep as the forest, then, over the
nodes in an order with children first, finds each one's best derivation and
seeds its candidates.
*/
int
d_parsegen_kbest_init(
    struct dj_parsegen_kbest*        _kbest,
    const struct dj_parsegen_forest* _forest,
    struct dj_arena*                 _arena
)
{
    if ( (!_kbest)   ||
         (!_forest)  ||
         (!_arena) )
    {
        return -1;
    }

    struct dj_parsegen_internal_kbest* kb     = NULL;
    uint32_t*                          order  = NULL;
    uint32_t                           count  = 0u;
    int                                cyclic = 0;

    memset(_kbest,
           0,
           sizeof(*_kbest));
    _kbest->forest = _forest;
    _kbest->arena  = _arena;

    // a forest that did not parse, or has a cycle, has no ranking
    if ( (!d_parsegen_forest_recognized(_forest)) ||
         (_forest->cyclic) )
    {
        return -1;
    }

    _kbest->acyclic = 1u;
    kb = (struct dj_parsegen_internal_kbest*)d_arena_allocate_array(_arena,
                                                                    1u,
                                                                    sizeof(*kb),
                                                                    8u);

    if ( (!kb)                                                           ||
         (d_parsegen_forest_internal_order(_forest,
                                           _arena,
                                           &order,
                                           &count,
                                           &cyclic) != 0)                )
    {
        return -1;
    }

    memset(kb,
           0,
           sizeof(*kb));
    kb->forest         = _forest;
    kb->arena          = _arena;
    kb->stack_capacity = count + 1u;
    kb->nodes = (struct dj_parsegen_internal_kbest_node*)
                d_arena_allocate_array(_arena,
                                       _forest->node_count,
                                       sizeof(*kb->nodes),
                                       8u);
    kb->stack = (struct dj_parsegen_internal_kbest_frame*)
                d_arena_allocate_array(_arena,
                                       kb->stack_capacity,
                                       sizeof(*kb->stack),
                                       8u);

    if ( (!kb->nodes) ||
         (!kb->stack) )
    {
        return -1;
    }

    memset(kb->nodes,
           0,
           (size_t)_forest->node_count * sizeof(*kb->nodes));

    // children before parents: each node seeded once its children are
    for (uint32_t at = 0u; at < count; at++)
    {
        if (d_parsegen_kbest_internal_start(kb,
                                            order[at]) != 0)
        {
            return -1;
        }
    }

    _kbest->state = kb;

    return 0;
}

/*
d_parsegen_kbest_get
  Finds the node's derivations up to `_rank` through the stack this file's
banner gives, and no further; a node with none, or a rank past its last, gives
0.
*/
int
d_parsegen_kbest_get(
    struct dj_parsegen_kbest* _kbest,
    uint32_t                  _node,
    uint32_t                  _rank,
    uint64_t*                 _cost
)
{
    struct dj_parsegen_internal_kbest* const kb =
        (_kbest != NULL) ? (struct dj_parsegen_internal_kbest*)_kbest->state
                         : NULL;

    if ( (!kb) ||
         (_node >= kb->forest->node_count) )
    {
        return -1;
    }

    // the rank asked for, found on demand
    if ( (kb->nodes[_node].found_count == 0u)           ||
         (d_parsegen_kbest_internal_ensure(kb,
                                           _node,
                                           _rank) != 0) )
    {
        return (kb->nodes[_node].found_count == 0u) ? 0 : -1;
    }

    // a rank past the last derivation is not there
    if (_rank >= kb->nodes[_node].found_count)
    {
        return 0;
    }

    if (_cost != NULL)
    {
        *_cost = kb->nodes[_node].found[_rank].cost;
    }

    return 1;
}

/*
d_parsegen_kbest_family
  A lookup in the node's derivations found so far.
*/
uint32_t
d_parsegen_kbest_family(
    struct dj_parsegen_kbest* _kbest,
    uint32_t                  _node,
    uint32_t                  _rank
)
{
    const struct dj_parsegen_internal_kbest* const kb =
        (_kbest != NULL) ? (const struct dj_parsegen_internal_kbest*)
                           _kbest->state
                         : NULL;

    if ( (!kb)                              ||
         (_node >= kb->forest->node_count)  ||
         (_rank >= kb->nodes[_node].found_count) )
    {
        return D_PARSEGEN_LR_NONE;
    }

    return kb->nodes[_node].found[_rank].family;
}

/*
d_parsegen_kbest_child
  A lookup in the node's derivations found so far: the child's rank in the
derivation's vector.
*/
uint32_t
d_parsegen_kbest_child(
    struct dj_parsegen_kbest* _kbest,
    uint32_t                  _node,
    uint32_t                  _rank,
    uint32_t                  _index
)
{
    const uint32_t family = d_parsegen_kbest_family(_kbest,
                                                    _node,
                                                    _rank);
    const struct dj_parsegen_internal_kbest* const kb =
        (_kbest != NULL) ? (const struct dj_parsegen_internal_kbest*)
                           _kbest->state
                         : NULL;

    if ( (family == D_PARSEGEN_LR_NONE)                          ||
         (_index >= kb->forest->families[family].child_count)    )
    {
        return D_PARSEGEN_LR_NONE;
    }

    return kb->pool[kb->nodes[_node].found[_rank].ranks + _index];
}
