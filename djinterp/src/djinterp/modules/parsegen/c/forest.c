/*******************************************************************************
* djinterp [parsegen]                                                   forest.c
*
*   Evaluation of a parse forest: whether it parsed, how many
* parses, a caller's semiring, and lazy k-best - Huang and Chiang's third
* algorithm, with the dependencies it would recurse on kept on a stack of
* its own, so a deep forest from untrusted input cannot exhaust the C stack.
*   A derivation of a node is a family and a rank for each child. Each node's
* derivations are found in order of the key (cost, the production's priority
* highest first, the production, the family, the children's ranks), which
* grows along every successor - so the lazy algorithm finds them in that
* order, and two parses of equal cost are ordered the same way every time.
* A successor raises one child's rank; to find each vector once, a vector's
* successors raise only the children from its last raised one on.
*   A binarized forest is evaluated as it is: an intermediate node is valued
* as any node, from its families of two, and its families weigh one, so a
* production's weight is counted once, on the family that completes it. A
* family's whole runs of children are read by unpacking its intermediate
* nodes, with a stack of the walk's own.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parsegen/c/forest.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/glr.h"  // corresponding header
// std
#include <string.h>  // memcpy, memset
// djinterp
#include "./forest_internal.h"  // the walk that orders a forest
#include "../../../../../inc/djinterp/c/dckdint.h"       // d_sat_add_u64
#include "../../../../../inc/djinterp/c/memory/arena.h"  // d_arena_allocate_array


// D_INTERNAL_FOREST_NONE
//   macro: "none".
#define D_INTERNAL_FOREST_NONE  0xFFFFFFFFu

// dj_parsegen_internal_forest_frame
//   struct: one node on the walk from the top: the family and child it is
// at, and where its families end.
struct dj_parsegen_internal_forest_frame
{
    uint32_t node;
    uint32_t family;
    uint32_t end;
    uint32_t child;
};

/**
 * @brief Starts a node's frame on the walk.
 *
 * @param[in]     _forest  the forest.
 * @param[in,out] _frame   the frame.
 * @param[in]     _node    the node.
 */
static void
d_internal_frame(
    const struct dj_parsegen_forest*          _forest,
    struct dj_parsegen_internal_forest_frame* _frame,
    uint32_t                                  _node
)
{
    const struct dj_parsegen_forest_node* const n = &_forest->nodes[_node];

    _frame->node   = _node;
    _frame->family = (n->family_count > 0u) ? n->first_family : 0u;
    _frame->end    = (n->family_count > 0u) ? n->first_family +
                                              n->family_count : 0u;
    _frame->child  = 0u;

    return;
}

/*
d_parsegen_forest_internal_order
  A depth-first walk from the top with a stack of its own, a frame per node
holding its family and child; a node is white, grey on the stack, or black when
done, and placed in the order when it turns black. Reaching a grey node is a
cycle; that edge is left out.
*/
int
d_parsegen_forest_internal_order(
    const struct dj_parsegen_forest* _forest,
    struct dj_arena*                 _arena,
    uint32_t**                       _order,
    uint32_t*                        _count,
    int*                             _cyclic
)
{
    const uint32_t n = _forest->node_count;
    unsigned char* const color =
        (unsigned char*)d_arena_allocate_array(_arena,
                                               (n > 0u) ? n : 1u,
                                               1u,
                                               1u);
    uint32_t* const order = (uint32_t*)d_arena_allocate_array(_arena,
                                                              (n > 0u) ? n : 1u,
                                                              4u,
                                                              4u);
    struct dj_parsegen_internal_forest_frame* const stack =
        (struct dj_parsegen_internal_forest_frame*)d_arena_allocate_array(
            _arena,
            (n > 0u) ? n : 1u,
            sizeof(struct dj_parsegen_internal_forest_frame),
            4u);
    uint32_t depth = 0u;

    *_count  = 0u;
    *_cyclic = 0;
    *_order  = order;

    if ( (!color)  ||
         (!order)  ||
         (!stack) )
    {
        return -1;
    }

    // a forest with no top orders nothing
    if (_forest->top >= n)
    {
        return 0;
    }

    memset(color,
           0,
           (size_t)n);
    d_internal_frame(_forest,
                     &stack[depth++],
                     _forest->top);
    color[_forest->top] = 1u;

    // depth first from the top: a node is placed once every child is
    while (depth > 0u)
    {
        struct dj_parsegen_internal_forest_frame* const frame =
            &stack[depth - 1u];
        uint32_t next = D_INTERNAL_FOREST_NONE;

        // the node's next child not yet entered, family by family
        while ( (frame->family < frame->end) &&
                (next == D_INTERNAL_FOREST_NONE) )
        {
            const struct dj_parsegen_forest_family* const family =
                &_forest->families[frame->family];

            // a family's children all entered: on to the next family
            if (frame->child >= family->child_count)
            {
                frame->family++;
                frame->child = 0u;

                continue;
            }

            next = _forest->children[family->first_child + frame->child];
            frame->child++;

            // a child on the stack closes a cycle; one already placed is done
            if (color[next] != 0u)
            {
                *_cyclic = (color[next] == 1u) ? 1 : *_cyclic;
                next     = D_INTERNAL_FOREST_NONE;
            }
        }

        // enter the child, or place the node once it has none left
        if (next != D_INTERNAL_FOREST_NONE)
        {
            color[next] = 1u;
            d_internal_frame(_forest,
                             &stack[depth++],
                             next);

            continue;
        }

        color[frame->node] = 2u;
        order[(*_count)++] = frame->node;
        depth--;
    }

    return 0;
}

/*
d_parsegen_forest_recognized
  The parse's status and a top node within the forest.
*/
int
d_parsegen_forest_recognized(
    const struct dj_parsegen_forest* _forest
)
{
    return ( (_forest != NULL)                                   &&
             (_forest->status == (uint32_t)D_PARSEGEN_PARSE_OK)  &&
             (_forest->top < _forest->node_count)                )
           ? 1 : 0;
}

/*
d_parsegen_forest_cyclic
  The flag the parse set when the forest's order found a node reaching itself.
*/
int
d_parsegen_forest_cyclic(
    const struct dj_parsegen_forest* _forest
)
{
    return ( (_forest != NULL) &&
             (_forest->cyclic != 0u) ) ? 1 : 0;
}

/*
d_parsegen_forest_count
  Over the nodes in an order with children first, a node's ways are the sum over
its families of the product of its children's, each sum and product saturating
at UINT64_MAX. A cyclic forest is not walked: its count is infinite.
*/
int
d_parsegen_forest_count(
    const struct dj_parsegen_forest* _forest,
    struct dj_arena*                 _arena,
    uint64_t*                        _count,
    int*                             _infinite
)
{
    if ( (!_forest)  ||
         (!_arena)   ||
         (!_count) )
    {
        return -1;
    }

    uint32_t* order  = NULL;
    uint32_t  count  = 0u;
    int       cyclic = 0;

    *_count = 0u;

    // finite until a cycle says otherwise
    if (_infinite != NULL)
    {
        *_infinite = 0;
    }

    // a forest that did not parse has no derivations
    if (!d_parsegen_forest_recognized(_forest))
    {
        return 0;
    }

    // a cycle gives a forest infinitely many
    if (_forest->cyclic)
    {
        *_count = UINT64_MAX;

        if (_infinite != NULL)
        {
            *_infinite = 1;
        }

        return 0;
    }

    uint64_t* const ways =
        (uint64_t*)d_arena_allocate_array(_arena,
                                          _forest->node_count,
                                          8u,
                                          8u);

    if ( (!ways)                                                         ||
         (d_parsegen_forest_internal_order(_forest,
                                           _arena,
                                           &order,
                                           &count,
                                           &cyclic) != 0)                )
    {
        return -1;
    }

    // children before parents: each node's count sums its families' products
    for (uint32_t at = 0u; at < count; at++)
    {
        const struct dj_parsegen_forest_node* const node =
            &_forest->nodes[order[at]];
        uint64_t total = (node->family_count == 0u) ? 1u : 0u;

        // a family's count is the product of its children's
        for (uint32_t f = 0u; f < node->family_count; f++)
        {
            const struct dj_parsegen_forest_family* const family =
                &_forest->families[node->first_family + f];
            uint64_t product = 1u;

            // each child's count
            for (uint32_t c = 0u; c < family->child_count; c++)
            {
                product = d_sat_mul_u64(
                              product,
                              ways[_forest->children[family->first_child +
                                                     c]]);
            }

            total = d_sat_add_u64(total,
                                  product);
        }

        ways[order[at]] = total;
    }

    *_count = ways[_forest->top];

    return 0;
}

/**
 * @brief Gives one node its value: a leaf's weight, or the sum over its
 *        families of each family's weight times its children's values.
 *
 * @param[in]     _forest    the forest.
 * @param[in]     _semiring  the semiring.
 * @param[in,out] _values    every node's value, then the two scratch values;
 *                           the node's children already valued.
 * @param[in]     _node_id   the node.
 */
static void
d_internal_node_value(
    const struct dj_parsegen_forest*   _forest,
    const struct dj_parsegen_semiring* _semiring,
    unsigned char*                     _values,
    uint32_t                           _node_id
)
{
    // the node's value; past every node's, a family's weight and a product
    const size_t                                size    = _semiring->size;
    const struct dj_parsegen_forest_node* const node    =
        &_forest->nodes[_node_id];
    unsigned char* const                        value   =
        _values + ((size_t)_node_id * size);
    unsigned char* const                        weight  =
        _values + ((size_t)_forest->node_count * size);
    unsigned char* const                        product = weight + size;

    // a leaf takes its weight from the hook, or the semiring's one
    if (node->family_count == 0u)
    {
        if (_semiring->leaf != NULL)
        {
            _semiring->leaf(_semiring->ctx,
                            _forest,
                            _node_id,
                            value);
        }
        else
        {
            memcpy(value,
                   _semiring->one,
                   size);
        }

        return;
    }

    memcpy(value,
           _semiring->zero,
           size);

    // the sum over families of the family's weight times its children's values
    for (uint32_t f = 0u; f < node->family_count; f++)
    {
        const uint32_t family_id = node->first_family + f;
        const struct dj_parsegen_forest_family* const family =
            &_forest->families[family_id];

        // a family's weight from the hook, or the semiring's one; an
        // intermediate node's weighs one, as its production's is on the
        // family that completes it
        if ( (_semiring->family != NULL)                              &&
             ((node->flags & D_PARSEGEN_FOREST_INTERMEDIATE) == 0u) )
        {
            _semiring->family(_semiring->ctx,
                              _forest,
                              family_id,
                              weight);
        }
        else
        {
            memcpy(weight,
                   _semiring->one,
                   size);
        }

        // times each child's value
        for (uint32_t c = 0u; c < family->child_count; c++)
        {
            const size_t child =
                (size_t)_forest->children[family->first_child + c];

            _semiring->product(_semiring->ctx,
                               weight,
                               _values + (child * size),
                               product);
            memcpy(weight,
                   product,
                   size);
        }

        _semiring->sum(_semiring->ctx,
                       value,
                       weight,
                       product);
        memcpy(value,
               product,
               size);
    }

    return;
}

/*
d_parsegen_forest_evaluate
  Over the nodes in an order with children first: a leaf's weight, a family's
weight times its children's values, and a node's value the sum over its
families. Values are the semiring's size each, in one array, with two scratch
values past the nodes': a family's, and a product's.
*/
int
d_parsegen_forest_evaluate(
    const struct dj_parsegen_forest*   _forest,
    const struct dj_parsegen_semiring* _semiring,
    struct dj_arena*                   _arena,
    void*                              _out
)
{
    if ( (!_forest)                                ||
         (!_semiring)                              ||
         (!_arena)                                 ||
         (!_out)                                   ||
         (_semiring->size == 0u)                   ||
         (!_semiring->zero)                        ||
         (!_semiring->one)                         ||
         (!_semiring->sum)                         ||
         (!_semiring->product)                     ||
         (!d_parsegen_forest_recognized(_forest))  ||
         (_forest->cyclic) )
    {
        return -1;
    }

    const size_t         size   = _semiring->size;
    unsigned char* const values =
        (unsigned char*)d_arena_allocate_array(_arena,
                                               (size_t)_forest->node_count + 2u,
                                               size,
                                               8u);
    uint32_t*            order  = NULL;
    uint32_t             count  = 0u;
    int                  cyclic = 0;

    if ( (!values)                                                       ||
         (d_parsegen_forest_internal_order(_forest,
                                           _arena,
                                           &order,
                                           &count,
                                           &cyclic) != 0)                )
    {
        return -1;
    }

    // children before parents, so each node's children are valued first
    for (uint32_t at = 0u; at < count; at++)
    {
        d_internal_node_value(_forest,
                              _semiring,
                              values,
                              order[at]);
    }

    memcpy(_out,
           values + ((size_t)_forest->top * size),
           size);

    return 0;
}

// dj_parsegen_internal_forest_run
//   struct: one intermediate node on the walk d_parsegen_forest_runs makes:
// the family it is at, where its families end, and the place in the run its
// first child takes.
struct dj_parsegen_internal_forest_run
{
    uint32_t family;
    uint32_t end;
    uint32_t depth;
    uint32_t reserved;
};

/**
 * @brief Whether a family is a binarized production's: two children, the
 *        second an intermediate node.
 *
 * @param[in] _forest  the forest.
 * @param[in] _family  the family.
 * @return 1 if it is; 0 if its children are its whole run.
 */
static int
d_internal_binarized(
    const struct dj_parsegen_forest*        _forest,
    const struct dj_parsegen_forest_family* _family
)
{
    return ( (_family->child_count == 2u)                                &&
             ((_forest->nodes[_forest->children[_family->first_child +
                                                1u]].flags &
               D_PARSEGEN_FOREST_INTERMEDIATE) != 0u) ) ? 1 : 0;
}

/**
 * @brief Starts an intermediate node's place on the walk.
 *
 * @param[in]  _forest  the forest.
 * @param[out] _run     the place.
 * @param[in]  _node    the intermediate node.
 * @param[in]  _depth   where its first child goes in the run.
 */
static void
d_internal_run_start(
    const struct dj_parsegen_forest*        _forest,
    struct dj_parsegen_internal_forest_run* _run,
    uint32_t                                _node,
    uint32_t                                _depth
)
{
    const struct dj_parsegen_forest_node* const n = &_forest->nodes[_node];

    _run->family = n->first_family;
    _run->end    = n->first_family + n->family_count;
    _run->depth  = _depth;

    return;
}

/**
 * @brief The walk d_parsegen_forest_runs makes over a binarized family: each
 *        intermediate node on its stack at one of its families, whose first
 *        child takes the node's place in the run and whose second is the next
 *        intermediate node, or the run's last child, when the run is given.
 *
 * @param[in]     _forest   the forest.
 * @param[in]     _family   the family.
 * @param[in,out] _run      the run, its first child set; `_longest` places.
 * @param[in,out] _stack    the walk's stack, its first place set; as many.
 * @param[in]     _longest  the production's length.
 * @param[in]     _visit    the visitor.
 * @param[in]     _ctx      its context.
 * @return As d_parsegen_forest_runs.
 */
static int
d_internal_runs_walk(
    const struct dj_parsegen_forest*        _forest,
    uint32_t                                _family,
    uint32_t*                               _run,
    struct dj_parsegen_internal_forest_run* _stack,
    uint32_t                                _longest,
    dj_parsegen_run_fn                      _visit,
    void*                                   _ctx
)
{
    uint32_t top = 1u;

    // until every intermediate node on the walk has given every family
    while (top > 0u)
    {
        struct dj_parsegen_internal_forest_run* const at = &_stack[top - 1u];

        // a node whose families are done goes back to the one before
        if (at->family == at->end)
        {
            top--;

            continue;
        }

        const struct dj_parsegen_forest_family* const f =
            &_forest->families[at->family++];
        const uint32_t                                right =
            _forest->children[f->first_child + 1u];

        // a family of an intermediate node has two children, and the run
        // has room for them
        if ( (f->child_count != 2u)          ||
             (at->depth + 2u > _longest) )
        {
            return -1;
        }

        _run[at->depth] = _forest->children[f->first_child];

        // another intermediate node: its families next
        if ((_forest->nodes[right].flags &
             D_PARSEGEN_FOREST_INTERMEDIATE) != 0u)
        {
            d_internal_run_start(_forest,
                                 &_stack[top],
                                 right,
                                 at->depth + 1u);
            top++;

            continue;
        }

        _run[at->depth + 1u] = right;

        const int result = _visit(_ctx,
                                  _family,
                                  _run,
                                  at->depth + 2u);

        // the visitor may stop the walk
        if (result != 0)
        {
            return result;
        }
    }

    return 0;
}

/*
d_parsegen_forest_runs
  A family whose second child is not an intermediate node is its own run. For
one that is, a depth-first walk with a stack of its own, as deep as the
production is long: an intermediate node's dot rises along every family, so
the walk ends.
*/
int
d_parsegen_forest_runs(
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _family,
    struct dj_arena*                 _arena,
    dj_parsegen_run_fn               _visit,
    void*                            _ctx
)
{
    if ( (!_forest)  ||
         (!_arena)   ||
         (!_visit)   ||
         (_family >= _forest->family_count) )
    {
        return -1;
    }

    const struct dj_parsegen_forest_family* const family =
        &_forest->families[_family];

    // a family kept whole is its own one run
    if (!d_internal_binarized(_forest,
                              family))
    {
        return _visit(_ctx,
                      _family,
                      &_forest->children[family->first_child],
                      family->child_count);
    }

    const uint32_t                                longest =
        d_parsegen_tables_rhs_length(_forest->tables,
                                     family->production);
    uint32_t* const                               run     =
        (uint32_t*)d_arena_allocate_array(_arena,
                                          (longest > 2u) ? longest : 2u,
                                          4u,
                                          4u);
    struct dj_parsegen_internal_forest_run* const stack   =
        (struct dj_parsegen_internal_forest_run*)d_arena_allocate_array(
            _arena,
            (longest > 2u) ? longest : 2u,
            sizeof(struct dj_parsegen_internal_forest_run),
            4u);

    // the run and the walk's stack, a place for each child
    if ( (!run) ||
         (!stack) )
    {
        return -1;
    }

    run[0] = _forest->children[family->first_child];
    d_internal_run_start(_forest,
                         &stack[0],
                         _forest->children[family->first_child + 1u],
                         1u);

    return d_internal_runs_walk(_forest,
                                _family,
                                run,
                                stack,
                                longest,
                                _visit,
                                _ctx);
}
