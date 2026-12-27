/*******************************************************************************
* djinterp [container]                                      graph_layout_order.c
*
*   The order of a layered layout's nodes within their layers
* (graph_layout_layered.h), sought so that few steps cross.
*   The first order is the one a walk from the first layer meets the nodes in,
* which already keeps each branch together. Then passes go down the layers and
* up again: each node is drawn to the mean of where its links end in the layer
* before, and neighbours that would cross less the other way round are turned
* round. The best order met is kept. Two steps that meet at one node cross or
* not by where on its side they attach, so a node's ports are ordered with the
* nodes.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/graph/graph_layout_order.c
* link(s):   https://www.graphviz.org/documentation/TSE93.pdf
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./graph_layout_layered.h"  // corresponding header
// std
#include <math.h>     // fabs
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <string.h>   // memcpy
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/memory/arena.h"  // dj_arena
#include "./graph_layout_internal.h"  // the part, the sort
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// PATIENCE, TURN_PASSES, TURN_PAIRS
//   constants: the passes in a row that may better nothing before the search
// ends; the times a layer's neighbours are gone through; and the most pairs of
// steps two neighbours are compared by.
static const uint32_t PATIENCE    = 6u;
static const uint32_t TURN_PASSES = 4u;
static const uint32_t TURN_PAIRS  = 16384u;

// dj_internal_layout_search
//   struct: a search for an order under way.
struct dj_internal_layout_search
{
    struct dj_graph_layout_flow* flow;
    uint32_t*                    items;  // room for the nodes, or the steps
    uint32_t*                    spare;  // and as much again
    double*                      pull;   // where each node's steps draw it
    uint32_t*                    best;   // the best order met
};

/**
 * @brief Where a step ends among its layer's places: its node's place, and
 *        within it where on the node's side it attaches.
 *
 * @param[in] _place    the node's place.
 * @param[in] _at       how far from the middle of its side the step is.
 * @param[in] _breadth  the side's length.
 * @return a key between the place and the next.
 */
static
double
d_internal_layout_key(
    uint32_t _place,
    double   _at,
    double   _breadth
)
{
    // never as much as half, and never the same for two places on one side
    return (double)_place + 0.5 + (_at / (_breadth + (2.0 * fabs(_at)) + 1.0));
}

/**
 * @brief Gives a node a place, and its steps their keys.
 *
 * @param[in,out] _flow   the flow.
 * @param[in]     _node   the node.
 * @param[in]     _place  its place in its layer.
 */
static
void
d_internal_layout_put(
    struct dj_graph_layout_flow* _flow,
    uint32_t                     _node,
    uint32_t                     _place
)
{
    _flow->place[_node]                                            = _place;
    _flow->order[_flow->layer_first[_flow->layer[_node]] + _place] = _node;

    for (uint32_t at = _flow->out.first[_node];
         at < _flow->out.first[_node + 1u];
         ++at)
    {
        const uint32_t step = _flow->out.link[at];

        _flow->tail_key[step] = d_internal_layout_key(_place,
                                                      _flow->step_tail_at[step],
                                                      _flow->breadth[_node]);
    }

    for (uint32_t at = _flow->in.first[_node];
         at < _flow->in.first[_node + 1u];
         ++at)
    {
        const uint32_t step = _flow->in.link[at];

        _flow->head_key[step] = d_internal_layout_key(_place,
                                                      _flow->step_head_at[step],
                                                      _flow->breadth[_node]);
    }

    return;
}

/**
 * @brief The first order: the nodes as a walk forward along the steps meets
 *        them, from the first layer's nodes on.
 *
 * @param[in,out] _search  the search; all of its room is used.
 *
 * The walk keeps its own stack, a node's steps put on it last first, so that
 * the first is walked first.
 */
static
void
d_internal_layout_first(
    struct dj_internal_layout_search* _search
)
{
    struct dj_graph_layout_flow* flow = _search->flow;
    // each node is put on it once a step
    uint32_t* stack  = _search->items;
    uint32_t* filled = _search->spare;
    // the part's nodes, layer by layer
    uint32_t* listed = _search->best;

    for (uint32_t layer = 0u; layer < flow->layer_count; ++layer)
    {
        filled[layer] = 0u;
    }

    for (uint32_t node = 0u; node < flow->node_count; ++node)
    {
        flow->place[node] = D_INTERNAL_GRAPH_LAYOUT_NIL;
        listed[node]      = D_INTERNAL_GRAPH_LAYOUT_NIL;
    }

    for (uint32_t node = 0u; node < flow->part->node_count; ++node)
    {
        const uint32_t layer = flow->layer[node];

        listed[flow->layer_first[layer] + filled[layer]++] = node;
    }

    for (uint32_t layer = 0u; layer < flow->layer_count; ++layer)
    {
        filled[layer] = 0u;
    }

    for (uint32_t each = 0u; each < flow->node_count; ++each)
    {
        uint32_t depth = 0u;

        // the places stand-ins will have are empty in the list
        if (listed[each] != D_INTERNAL_GRAPH_LAYOUT_NIL)
        {
            stack[depth++] = listed[each];
        }

        while (depth > 0u)
        {
            const uint32_t node = stack[--depth];

            if (flow->place[node] != D_INTERNAL_GRAPH_LAYOUT_NIL)
            {
                continue;
            }

            d_internal_layout_put(flow,
                                  node,
                                  filled[flow->layer[node]]++);

            for (uint32_t at = flow->out.first[node + 1u];
                 at > flow->out.first[node];
                 --at)
            {
                stack[depth++] = flow->step_head[flow->out.link[at - 1u]];
            }
        }
    }

    return;
}

/**
 * @brief Counts the steps that cross, over every layer.
 *
 * @param[in,out] _search  the search.
 * @return how many pairs cross.
 *
 * A layer's steps are put in the order they leave it, those that leave
 * together in the order they arrive; then sorting them by where they arrive
 * turns round exactly the pairs that cross.
 */
static
size_t
d_internal_layout_crossings(
    struct dj_internal_layout_search* _search
)
{
    const struct dj_graph_layout_flow* flow      = _search->flow;
    size_t                             crossings = 0u;

    for (uint32_t layer = 0u; (layer + 1u) < flow->layer_count; ++layer)
    {
        uint32_t count = 0u;

        for (uint32_t at = flow->layer_first[layer];
             at < flow->layer_first[layer + 1u];
             ++at)
        {
            const uint32_t node = flow->order[at];

            for (uint32_t step = flow->out.first[node];
                 step < flow->out.first[node + 1u];
                 ++step)
            {
                _search->items[count++] = flow->out.link[step];
            }
        }

        (void)d_graph_internal_layout_sort(_search->items,
                                           flow->head_key,
                                           count,
                                           _search->spare);
        (void)d_graph_internal_layout_sort(_search->items,
                                           flow->tail_key,
                                           count,
                                           _search->spare);
        crossings += d_graph_internal_layout_sort(_search->items,
                                                  flow->head_key,
                                                  count,
                                                  _search->spare);
    }

    return crossings;
}

/**
 * @brief Orders a layer's nodes by the mean of where their steps end in the
 *        layer beside it.
 *
 * @param[in,out] _search  the search.
 * @param[in]     _layer   the layer.
 * @param[in]     _down    true for the layer before it, false for the one
 *                         after.
 * @param[in]     _later   true to put nodes drawn to the same place in the
 *                         opposite of their order now, which another pass may
 *                         better.
 *
 * A node with no step that way keeps its place, and the rest are ordered round
 * it.
 */
static
void
d_internal_layout_arrange(
    struct dj_internal_layout_search* _search,
    uint32_t                          _layer,
    bool                              _down,
    bool                              _later
)
{
    struct dj_graph_layout_flow*       flow  = _search->flow;
    const struct dj_graph_layout_ends* ends  = (_down) ? &flow->in : &flow->out;
    const double*                      keys  =
        (_down) ? flow->tail_key : flow->head_key;
    const uint32_t                     first = flow->layer_first[_layer];
    const uint32_t                     size  =
        flow->layer_first[_layer + 1u] - first;
    uint32_t                           count = 0u;

    for (uint32_t each = 0u; each < size; ++each)
    {
        const uint32_t node  =
            flow->order[first + ((_later) ? (size - 1u - each) : each)];
        const uint32_t steps = ends->first[node + 1u] - ends->first[node];
        double         sum   = 0.0;

        for (uint32_t at = ends->first[node]; at < ends->first[node + 1u]; ++at)
        {
            sum += keys[ends->link[at]];
        }

        // a node nothing draws is not in the list
        if (steps > 0u)
        {
            _search->pull[node]     = sum / (double)steps;
            _search->items[count++] = node;
        }
    }

    (void)d_graph_internal_layout_sort(_search->items,
                                       _search->pull,
                                       count,
                                       _search->spare);

    // into the places that are not kept, in order
    uint32_t next = 0u;

    for (uint32_t place = 0u; place < size; ++place)
    {
        const uint32_t held = flow->order[first + place];
        const bool     kept = (ends->first[held] == ends->first[held + 1u]);

        _search->spare[place] = (kept) ? held : _search->items[next++];
    }

    for (uint32_t place = 0u; place < size; ++place)
    {
        d_internal_layout_put(flow,
                              _search->spare[place],
                              place);
    }

    return;
}

/**
 * @brief How many crossings turning two neighbours round would save, on one
 *        side of them.
 *
 * @param[in] _ends  the steps on that side.
 * @param[in] _keys  where they end.
 * @param[in] _a     the first neighbour.
 * @param[in] _b     the second.
 * @return the crossings with a first less those with b first.
 */
static
int64_t
d_internal_layout_saving(
    const struct dj_graph_layout_ends* _ends,
    const double*                      _keys,
    uint32_t                           _a,
    uint32_t                           _b
)
{
    const uint32_t of_a   = _ends->first[_a + 1u] - _ends->first[_a];
    const uint32_t of_b   = _ends->first[_b + 1u] - _ends->first[_b];
    int64_t        saving = 0;

    // two hubs are left to the means: comparing them costs more than it finds
    if ( (of_a == 0u)  ||
         (of_b == 0u)  ||
         (of_a > (TURN_PAIRS / of_b)) )
    {
        return 0;
    }

    for (uint32_t a = _ends->first[_a]; a < _ends->first[_a + 1u]; ++a)
    {
        const double key = _keys[_ends->link[a]];

        for (uint32_t b = _ends->first[_b]; b < _ends->first[_b + 1u]; ++b)
        {
            const double other = _keys[_ends->link[b]];

            saving += (key > other) ? 1 : (key < other) ? -1 : 0;
        }
    }

    return saving;
}

/**
 * @brief Turns round neighbours that cross less the other way, in every layer,
 *        until none does or the passes are spent.
 *
 * @param[in,out] _flow  the flow.
 */
static
void
d_internal_layout_turn_pairs(
    struct dj_graph_layout_flow* _flow
)
{
    bool turned = true;

    for (uint32_t pass = 0u; ( (turned) &&
                               (pass < TURN_PASSES) ); ++pass)
    {
        turned = false;

        for (uint32_t layer = 0u; layer < _flow->layer_count; ++layer)
        {
            for (uint32_t at = _flow->layer_first[layer];
                 (at + 1u) < _flow->layer_first[layer + 1u];
                 ++at)
            {
                const uint32_t a      = _flow->order[at];
                const uint32_t b      = _flow->order[at + 1u];
                const int64_t  saving = d_internal_layout_saving(
                                            &_flow->in,
                                            _flow->tail_key,
                                            a,
                                            b) + d_internal_layout_saving(
                                                     &_flow->out,
                                                     _flow->head_key,
                                                     a,
                                                     b);

                if (saving > 0)
                {
                    const uint32_t place = _flow->place[a];

                    d_internal_layout_put(_flow,
                                          b,
                                          place);
                    d_internal_layout_put(_flow,
                                          a,
                                          place + 1u);
                    turned = true;
                }
            }
        }
    }

    return;
}

/**
 * @brief Puts each node's steps in the order of their other ends.
 *
 * @param[in,out] _search  the search, its order settled.
 */
static
void
d_internal_layout_list(
    struct dj_internal_layout_search* _search
)
{
    struct dj_graph_layout_flow* flow = _search->flow;

    for (uint32_t node = 0u; node < flow->node_count; ++node)
    {
        (void)d_graph_internal_layout_sort(
                  flow->out.link + flow->out.first[node],
                  flow->head_key,
                  flow->out.first[node + 1u] - flow->out.first[node],
                  _search->spare);
        (void)d_graph_internal_layout_sort(
                  flow->in.link + flow->in.first[node],
                  flow->tail_key,
                  flow->in.first[node + 1u] - flow->in.first[node],
                  _search->spare);
    }

    return;
}


//==============================================================================
// 2.  THE ORDER
//==============================================================================

/*
d_graph_internal_layout_order
  Down and up by turns; of each four passes the last two break ties the other
way, so that a search that has settled has somewhere else to go.
*/
bool
d_graph_internal_layout_order(
    struct dj_graph_layout_flow* _flow
)
{
    struct dj_arena*                 arena  = _flow->part->arena;
    const size_t                     room   =
        (size_t)_flow->node_count + _flow->step_count + _flow->layer_count + 1u;
    const size_t                     bytes  =
        (size_t)_flow->node_count * sizeof(uint32_t);
    struct dj_internal_layout_search search = { 0 };

    search.flow  = _flow;
    search.items = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                 uint32_t,
                                                 room);
    search.spare = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                 uint32_t,
                                                 room);
    search.pull  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                 double,
                                                 _flow->node_count);
    search.best  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                 uint32_t,
                                                 _flow->node_count);

    if ( (!search.items)                                    ||
         (!search.spare)                                    ||
         (!search.pull)                                     ||
         (!search.best)                                     ||
         (!d_graph_internal_layout_ends_make(arena,
                                             _flow->node_count,
                                             _flow->step_tail,
                                             _flow->step_count,
                                             &_flow->out))  ||
         (!d_graph_internal_layout_ends_make(arena,
                                             _flow->node_count,
                                             _flow->step_head,
                                             _flow->step_count,
                                             &_flow->in)) )
    {
        return false;
    }

    d_internal_layout_first(&search);

    size_t   fewest = d_internal_layout_crossings(&search);
    uint32_t stale  = 0u;

    memcpy(search.best,
           _flow->order,
           bytes);

    for (uint32_t sweep = 0u; ( (fewest > 0u)       &&
                                (stale < PATIENCE)  &&
                                (sweep <
                                 _flow->part->options->sweeps) ); ++sweep)
    {
        const bool down  = ((sweep % 2u) == 0u);
        const bool later = ((sweep % 4u) >= 2u);

        // from the second layer on, or from the last but one back
        for (uint32_t each = 1u; each < _flow->layer_count; ++each)
        {
            d_internal_layout_arrange(
                &search,
                (down) ? each : (_flow->layer_count - 1u - each),
                down,
                later);
        }

        d_internal_layout_turn_pairs(_flow);

        const size_t crossings = d_internal_layout_crossings(&search);

        stale += 1u;

        if (crossings < fewest)
        {
            fewest = crossings;
            stale  = 0u;
            memcpy(search.best,
                   _flow->order,
                   bytes);
        }
    }

    // the best order met, whichever pass it was
    for (uint32_t layer = 0u; layer < _flow->layer_count; ++layer)
    {
        for (uint32_t at = _flow->layer_first[layer];
             at < _flow->layer_first[layer + 1u];
             ++at)
        {
            d_internal_layout_put(_flow,
                                  search.best[at],
                                  at - _flow->layer_first[layer]);
        }
    }

    d_internal_layout_list(&search);
    _flow->part->crossings = fewest;

    return true;
}
