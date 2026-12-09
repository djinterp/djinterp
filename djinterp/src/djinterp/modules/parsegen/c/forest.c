/*******************************************************************************
* djinterp [c][parsegen]                                                forest.c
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
*
*
* path:      /src/djinterp/modules/parsegen/c/forest.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.07
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/glr.h"  // corresponding header
// std
#include <string.h>  // memcpy, memset
// djinterp
#include "./forest_internal.h"  // the walk that orders a forest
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
d_parsegen_forest_internal_frame(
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

    if ( (!color) ||
         (!order) ||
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
    d_parsegen_forest_internal_frame(_forest,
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
            d_parsegen_forest_internal_frame(_forest,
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
    return ( (_forest != NULL)                                        &&
             (_forest->status == (uint32_t)D_PARSEGEN_PARSE_OK)       &&
             (_forest->top < _forest->node_count)                     )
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

/**
 * @brief Saturating addition.
 *
 * @param[in] _a  a value.
 * @param[in] _b  another.
 * @return Their sum, or UINT64_MAX past it.
 */
static uint64_t
d_parsegen_forest_internal_add(
    uint64_t _a,
    uint64_t _b
)
{
    return (_a > UINT64_MAX - _b) ? UINT64_MAX : _a + _b;
}

/**
 * @brief Saturating multiplication.
 *
 * @param[in] _a  a value.
 * @param[in] _b  another.
 * @return Their product, or UINT64_MAX past it.
 */
static uint64_t
d_parsegen_forest_internal_multiply(
    uint64_t _a,
    uint64_t _b
)
{
    // zero absorbs, and a product past the range saturates
    if ( (_a == 0u) ||
         (_b == 0u) )
    {
        return 0u;
    }

    return (_a > UINT64_MAX / _b) ? UINT64_MAX : _a * _b;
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
    if ( (!_forest) ||
         (!_arena)  ||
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
                product = d_parsegen_forest_internal_multiply(
                              product,
                              ways[_forest->children[family->first_child +
                                                     c]]);
            }

            total = d_parsegen_forest_internal_add(total,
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
d_parsegen_forest_internal_node_value(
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

        // a family's weight from the hook, or the semiring's one
        if (_semiring->family != NULL)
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
    if ( (!_forest)                               ||
         (!_semiring)                             ||
         (!_arena)                                ||
         (!_out)                                  ||
         (_semiring->size == 0u)                  ||
         (!_semiring->zero)                       ||
         (!_semiring->one)                        ||
         (!_semiring->sum)                        ||
         (!_semiring->product)                    ||
         (!d_parsegen_forest_recognized(_forest)) ||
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
        d_parsegen_forest_internal_node_value(_forest,
                                              _semiring,
                                              values,
                                              order[at]);
    }

    memcpy(_out,
           values + ((size_t)_forest->top * size),
           size);

    return 0;
}
