/*******************************************************************************
* djinterp [container]                                    graph_layout_layered.c
*
*   The layered layout (graph_layout_internal.h): the layers and their order,
* which its sister sources give, turned into places.
*   Across the flow, nodes are placed as Brandes and Koepf place them. Nodes
* joined by a link that may run straight are made one block, each drawn to the
* middle one of its links; the blocks are then set side by side as close as
* the gaps allow. Doing it from the first layer or the last, and from the left
* or the right, gives four answers, and the mean of the middle two of each
* node's four places is a fifth that leans no way. Whichever of the five runs
* the links straightest is kept, the fifth wherever it is nearly as good. A
* block is a line through the places where its links attach, not through its
* nodes' middles, so links run level between the ports of nodes of any size.
*   A step between two stand-ins is part of a long link, and no other step may
* bend it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/graph/graph_layout_layered.c
* link(s):   https://link.springer.com/chapter/10.1007/3-540-45848-4_3
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./graph_layout_layered.h"  // corresponding header
// std
#include <math.h>     // fabs, fmax, fmin, HUGE_VAL
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/memory/arena.h"  // dj_arena
#include "./graph_layout_internal.h"  // the part
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// LEANING
//   constant: how much straighter than the mean an answer that leans one way
// must run its links to be kept in its stead.
static const double LEANING = 0.8;

// dj_internal_layout_blocks
//   struct: one of the four placings under way. Seen mirrored, places run from
// the last to the first and every length across is negated, so that one method
// serves both sides.
struct dj_internal_layout_blocks
{
    const struct dj_graph_layout_flow* flow;
    const bool*                        barred;   // steps that may not run
                                                 // straight
    bool                               down;     // blocks begin in the earlier
                                                 // layers
    bool                               mirrored;
    uint32_t*                          root;     // each node's block, by its
                                                 // first node
    uint32_t*                          next;     // the next node of its block,
                                                 // round to the first
    double*                            shift;    // from its block's line to its
                                                 // middle
    double*                            line;     // each block's line, at its
                                                 // first node
    uint32_t*                          waiting;  // how many nodes of a block
                                                 // have a neighbour before them
                                                 // that is not placed
    uint32_t*                          queue;    // the blocks as placed
};

/**
 * @brief Whether a node stands in for a link.
 *
 * @param[in] _flow  the flow.
 * @param[in] _node  the node.
 * @return true if it does.
 */
static
bool
d_internal_layout_is_stand_in(
    const struct dj_graph_layout_flow* _flow,
    uint32_t                           _node
)
{
    return (_node >= _flow->part->node_count);
}

/**
 * @brief Allocates a flow's arrays for its links.
 *
 * @param[in,out] _flow  the flow, its part set.
 * @return true, or false without memory.
 */
static
bool
d_internal_layout_flow_make(
    struct dj_graph_layout_flow* _flow
)
{
    struct dj_arena* arena = _flow->part->arena;
    const uint32_t   links = _flow->part->link_count;

    _flow->turned     = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                      bool,
                                                      links);
    _flow->tail       = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                      uint32_t,
                                                      links);
    _flow->head       = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                      uint32_t,
                                                      links);
    _flow->tail_at    = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                      double,
                                                      links);
    _flow->head_at    = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                      double,
                                                      links);
    _flow->step_first = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                      uint32_t,
                                                      (size_t)links + 1u);

    return ( (_flow->turned != NULL)   &&
             (_flow->tail != NULL)     &&
             (_flow->head != NULL)     &&
             (_flow->tail_at != NULL)  &&
             (_flow->head_at != NULL)  &&
             (_flow->step_first != NULL) );
}

/**
 * @brief Counts each link's steps, and makes room for them and their
 *        stand-ins.
 *
 * @param[in,out] _flow  the flow, its layers given.
 * @return true, or false without memory, or where the steps' number would
 *         pass 32 bits.
 */
static
bool
d_internal_layout_steps_make(
    struct dj_graph_layout_flow* _flow
)
{
    const struct dj_graph_layout_part* part  = _flow->part;
    struct dj_arena*                   arena = part->arena;
    size_t                             steps = 0u;

    for (uint32_t link = 0u; link < part->link_count; ++link)
    {
        _flow->step_first[link] = (uint32_t)steps;
        steps                  +=
            part->layer[_flow->head[link]] - part->layer[_flow->tail[link]];

        if (steps >= (size_t)(D_INTERNAL_GRAPH_LAYOUT_NIL / 2u))
        {
            return false;
        }
    }

    const size_t nodes = ((size_t)part->node_count + steps) - part->link_count;

    _flow->step_first[part->link_count] = (uint32_t)steps;
    _flow->step_count                   = (uint32_t)steps;
    _flow->node_count                   = (uint32_t)nodes;
    _flow->layer                        = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                              arena,
                                              uint32_t,
                                              nodes);
    _flow->breadth                      = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                                        double,
                                                                        nodes);
    _flow->order                        = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                              arena,
                                              uint32_t,
                                              nodes);
    _flow->place                        = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                              arena,
                                              uint32_t,
                                              nodes);
    _flow->layer_first                  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                              arena,
                                              uint32_t,
                                              (size_t)_flow->layer_count + 1u);
    _flow->step_tail                    = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                              arena,
                                              uint32_t,
                                              steps);
    _flow->step_head                    = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                              arena,
                                              uint32_t,
                                              steps);
    _flow->step_tail_at                 = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                                        double,
                                                                        steps);
    _flow->step_head_at                 = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                                        double,
                                                                        steps);
    _flow->tail_key                     = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                                        double,
                                                                        steps);
    _flow->head_key                     = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                                        double,
                                                                        steps);

    return ( (_flow->layer != NULL)         &&
             (_flow->breadth != NULL)       &&
             (_flow->order != NULL)         &&
             (_flow->place != NULL)         &&
             (_flow->layer_first != NULL)   &&
             (_flow->step_tail != NULL)     &&
             (_flow->step_head != NULL)     &&
             (_flow->step_tail_at != NULL)  &&
             (_flow->step_head_at != NULL)  &&
             (_flow->tail_key != NULL)      &&
             (_flow->head_key != NULL) );
}

/**
 * @brief Breaks each link into steps, with a stand-in in every layer it
 *        passes, and counts each layer's nodes.
 *
 * @param[in,out] _flow  the flow, its layers given.
 * @return true, or false without memory, or where the steps' number would
 *         pass 32 bits.
 */
static
bool
d_internal_layout_steps(
    struct dj_graph_layout_flow* _flow
)
{
    const struct dj_graph_layout_part* part     = _flow->part;
    uint32_t                           stand_in = part->node_count;

    if (!d_internal_layout_steps_make(_flow))
    {
        return false;
    }

    for (uint32_t node = 0u; node < part->node_count; ++node)
    {
        _flow->layer[node]   = part->layer[node];
        _flow->breadth[node] = part->breadth[node];
    }

    for (uint32_t link = 0u; link < part->link_count; ++link)
    {
        const uint32_t end     = _flow->step_first[link + 1u];
        uint32_t       tail    = _flow->tail[link];
        double         tail_at = _flow->tail_at[link];

        for (uint32_t step = _flow->step_first[link]; step < end; ++step)
        {
            const bool     last = ((step + 1u) == end);
            const uint32_t head = (last) ? _flow->head[link] : stand_in++;

            // a stand-in's layer follows the one before it
            if (!last)
            {
                _flow->layer[head] = _flow->layer[tail] + 1u;
            }

            _flow->step_tail[step]    = tail;
            _flow->step_head[step]    = head;
            _flow->step_tail_at[step] = tail_at;
            _flow->step_head_at[step] = (last) ? _flow->head_at[link] : 0.0;
            tail                      = head;
            tail_at                   = 0.0;
        }
    }

    for (uint32_t node = 0u; node < _flow->node_count; ++node)
    {
        _flow->layer_first[_flow->layer[node] + 1u] += 1u;
    }

    for (uint32_t layer = 1u; layer <= _flow->layer_count; ++layer)
    {
        _flow->layer_first[layer] += _flow->layer_first[layer - 1u];
    }

    return true;
}

/**
 * @brief The step of a long link into a stand-in from another.
 *
 * @param[in] _flow  the flow.
 * @param[in] _node  the node.
 * @return the step; D_INTERNAL_GRAPH_LAYOUT_NIL where there is none.
 */
static
uint32_t
d_internal_layout_inner(
    const struct dj_graph_layout_flow* _flow,
    uint32_t                           _node
)
{
    if (!d_internal_layout_is_stand_in(_flow,
                                       _node))
    {
        return D_INTERNAL_GRAPH_LAYOUT_NIL;
    }

    const uint32_t step = _flow->in.link[_flow->in.first[_node]];

    return (d_internal_layout_is_stand_in(_flow,
                                          _flow->step_tail[step]))
           ? step
           : D_INTERNAL_GRAPH_LAYOUT_NIL;
}

/**
 * @brief Bars the steps that cross a long link between two of its stand-ins
 *        from running straight.
 *
 * @param[in]     _flow    the flow.
 * @param[in,out] _barred  receives true for each step barred.
 *
 * Between one long link and the next, a layer's nodes may only be drawn to
 * those of the layer before that lie between the same two.
 */
static
void
d_internal_layout_bar(
    const struct dj_graph_layout_flow* _flow,
    bool*                              _barred
)
{
    for (uint32_t layer = 1u; layer < _flow->layer_count; ++layer)
    {
        const uint32_t end     = _flow->layer_first[layer + 1u];
        uint32_t       scanned = _flow->layer_first[layer];
        uint32_t       low     = 0u;

        for (uint32_t at = scanned; at < end; ++at)
        {
            const uint32_t inner = d_internal_layout_inner(_flow,
                                                           _flow->order[at]);

            // up to a long link, or the layer's end
            if ( (inner == D_INTERNAL_GRAPH_LAYOUT_NIL) &&
                 ((at + 1u) < end) )
            {
                continue;
            }

            const uint32_t high =
                (inner == D_INTERNAL_GRAPH_LAYOUT_NIL)
                ? D_INTERNAL_GRAPH_LAYOUT_NIL
                : _flow->place[_flow->step_tail[inner]];

            for (; scanned <= at; ++scanned)
            {
                const uint32_t node = _flow->order[scanned];

                for (uint32_t each = _flow->in.first[node];
                     each < _flow->in.first[node + 1u];
                     ++each)
                {
                    const uint32_t step     = _flow->in.link[each];
                    const uint32_t place    =
                        _flow->place[_flow->step_tail[step]];
                    const bool     is_inner =
                        (d_internal_layout_inner(_flow,
                                                 node) == step);

                    _barred[step] = ( (_barred[step]) ||
                                      ( (!is_inner) &&
                                        ( (place < low) ||
                                          (place > high) ) ) );
                }
            }

            low = high;
        }
    }

    return;
}

/**
 * @brief Allocates a placing's arrays.
 *
 * @param[in]  _flow    the flow.
 * @param[out] _blocks  the placing.
 * @return true, or false without memory.
 */
static
bool
d_internal_layout_blocks_make(
    const struct dj_graph_layout_flow* _flow,
    struct dj_internal_layout_blocks*  _blocks
)
{
    struct dj_arena* arena = _flow->part->arena;
    const uint32_t   nodes = _flow->node_count;

    _blocks->flow    = _flow;
    _blocks->root    = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                     uint32_t,
                                                     nodes);
    _blocks->next    = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                     uint32_t,
                                                     nodes);
    _blocks->shift   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                     double,
                                                     nodes);
    _blocks->line    = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                     double,
                                                     nodes);
    _blocks->waiting = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                     uint32_t,
                                                     nodes);
    _blocks->queue   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                     uint32_t,
                                                     nodes);

    return ( (_blocks->root != NULL)     &&
             (_blocks->next != NULL)     &&
             (_blocks->shift != NULL)    &&
             (_blocks->line != NULL)     &&
             (_blocks->waiting != NULL)  &&
             (_blocks->queue != NULL) );
}

/**
 * @brief The neighbour before or after a node in its layer, as the placing
 *        sees it.
 *
 * @param[in] _blocks  the placing.
 * @param[in] _node    the node.
 * @param[in] _after   true for the one after, false for the one before.
 * @return the neighbour; D_INTERNAL_GRAPH_LAYOUT_NIL at the layer's end.
 */
static
uint32_t
d_internal_layout_beside(
    const struct dj_internal_layout_blocks* _blocks,
    uint32_t                                _node,
    bool                                    _after
)
{
    const struct dj_graph_layout_flow* flow   = _blocks->flow;
    const uint32_t                     layer  = flow->layer[_node];
    const uint32_t                     size   =
        flow->layer_first[layer + 1u] - flow->layer_first[layer];
    const uint32_t                     place  = flow->place[_node];
    const bool                         upward = (_after != _blocks->mirrored);

    if ( ( (upward) &&
           ((place + 1u) == size) ) ||
         ( (!upward) &&
           (place == 0u) ) )
    {
        return D_INTERNAL_GRAPH_LAYOUT_NIL;
    }

    return flow->order[flow->layer_first[layer] + ((upward)
                                                   ? (place + 1u)
                                                   : (place - 1u))];
}

/**
 * @brief How far apart two neighbours' blocks' lines must be.
 *
 * @param[in] _blocks  the placing.
 * @param[in] _a       the node before.
 * @param[in] _b       the node after.
 * @return the least distance from a's line to b's.
 */
static
double
d_internal_layout_apart(
    const struct dj_internal_layout_blocks* _blocks,
    uint32_t                                _a,
    uint32_t                                _b
)
{
    const struct dj_graph_layout_flow* flow  = _blocks->flow;
    const bool                         links = ( (d_internal_layout_is_stand_in(
                                                      flow,
                                                      _a)) ||
                                                 (d_internal_layout_is_stand_in(
                                                      flow,
                                                      _b)) );
    const double                       gap   =
        (links) ? flow->part->options->link_gap : flow->part->options->gap;

    return (_blocks->shift[_a] + (flow->breadth[_a] / 2.0) + gap +
            (flow->breadth[_b] / 2.0)) - _blocks->shift[_b];
}

/**
 * @brief Joins a layer's nodes to the blocks of the layer they are drawn to.
 *
 * @param[in,out] _blocks  the placing.
 * @param[in]     _layer   the layer.
 *
 * A node takes the middle one of its steps, or the first of the middle two
 * that is free: not barred, and past the last one taken, so that no two blocks
 * cross.
 */
static
void
d_internal_layout_join(
    struct dj_internal_layout_blocks* _blocks,
    uint32_t                          _layer
)
{
    const struct dj_graph_layout_flow* flow  = _blocks->flow;
    const struct dj_graph_layout_ends* ends  =
        (_blocks->down) ? &flow->in : &flow->out;
    const uint32_t                     first = flow->layer_first[_layer];
    const uint32_t                     size  =
        flow->layer_first[_layer + 1u] - first;
    const double                       sign  = (_blocks->mirrored) ? -1.0 : 1.0;
    // the first place still free, as seen
    uint32_t free_from = 0u;

    for (uint32_t each = 0u; each < size; ++each)
    {
        const uint32_t node  =
            flow->order[first + ((_blocks->mirrored)
                                 ? (size - 1u - each)
                                 : each)];
        const uint32_t steps = ends->first[node + 1u] - ends->first[node];

        for (uint32_t middle = 0u; ( (steps > 0u)   &&
                                     (middle < 2u)  &&
                                     (_blocks->root[node] == node) ); ++middle)
        {
            const uint32_t seen   = (steps - 1u + middle) / 2u;
            const uint32_t at     =
                (_blocks->mirrored) ? (steps - 1u - seen) : seen;
            const uint32_t step   = ends->link[ends->first[node] + at];
            const uint32_t other  =
                (_blocks->down) ? flow->step_tail[step] : flow->step_head[step];
            const uint32_t layer  = flow->layer[other];
            const uint32_t others =
                flow->layer_first[layer + 1u] - flow->layer_first[layer];
            const uint32_t place  =
                (_blocks->mirrored)
                ? (others - 1u - flow->place[other])
                : flow->place[other];

            if ( (_blocks->barred[step]) ||
                 (place < free_from) )
            {
                continue;
            }

            const double node_at  =
                (_blocks->down)
                ? flow->step_head_at[step]
                : flow->step_tail_at[step];
            const double other_at =
                (_blocks->down)
                ? flow->step_tail_at[step]
                : flow->step_head_at[step];

            // the two attach on one line
            _blocks->next[node]  = _blocks->root[other];
            _blocks->next[other] = node;
            _blocks->root[node]  = _blocks->root[other];
            _blocks->shift[node] =
                _blocks->shift[other] + (sign * (other_at - node_at));
            free_from            = place + 1u;
        }
    }

    return;
}

/**
 * @brief Stands each layer's first node against the wall at 0, and counts for
 *        each block the nodes of it that have a neighbour before them.
 *
 * @param[in,out] _blocks  the placing, its blocks joined.
 */
static
void
d_internal_layout_wall(
    struct dj_internal_layout_blocks* _blocks
)
{
    const struct dj_graph_layout_flow* flow = _blocks->flow;

    for (uint32_t node = 0u; node < flow->node_count; ++node)
    {
        _blocks->line[node]    = -HUGE_VAL;
        _blocks->waiting[node] = 0u;
    }

    for (uint32_t node = 0u; node < flow->node_count; ++node)
    {
        const uint32_t root   = _blocks->root[node];
        const uint32_t before = d_internal_layout_beside(_blocks,
                                                         node,
                                                         false);

        if (before == D_INTERNAL_GRAPH_LAYOUT_NIL)
        {
            _blocks->line[root] = fmax(
                _blocks->line[root],
                (flow->breadth[node] / 2.0) - _blocks->shift[node]);
        }
        else
        {
            _blocks->waiting[root] += 1u;
        }
    }

    return;
}

/**
 * @brief Places every block as near the wall as those before it allow.
 *
 * @param[in,out] _blocks  the placing, its blocks against the wall.
 * @return how many blocks were placed: every one, in the queue in order.
 *
 * A block is placed once every block before it is.
 */
static
uint32_t
d_internal_layout_settle(
    struct dj_internal_layout_blocks* _blocks
)
{
    const struct dj_graph_layout_flow* flow  = _blocks->flow;
    uint32_t                           count = 0u;

    for (uint32_t node = 0u; node < flow->node_count; ++node)
    {
        if ( (_blocks->root[node] == node) &&
             (_blocks->waiting[node] == 0u) )
        {
            _blocks->queue[count++] = node;
        }
    }

    for (uint32_t at = 0u; at < count; ++at)
    {
        const uint32_t root = _blocks->queue[at];
        uint32_t       node = root;

        do
        {
            const uint32_t after = d_internal_layout_beside(_blocks,
                                                            node,
                                                            true);

            if (after != D_INTERNAL_GRAPH_LAYOUT_NIL)
            {
                const uint32_t other = _blocks->root[after];
                const double   line  =
                    _blocks->line[root] + d_internal_layout_apart(_blocks,
                                                                  node,
                                                                  after);

                _blocks->line[other]     = fmax(_blocks->line[other],
                                                line);
                _blocks->waiting[other] -= 1u;

                if (_blocks->waiting[other] == 0u)
                {
                    _blocks->queue[count++] = other;
                }
            }

            node = _blocks->next[node];
        }
        while (node != root);
    }

    return count;
}

/**
 * @brief Moves every block as near those after it as it can go, from the last
 *        placed back.
 *
 * @param[in,out] _blocks  the placing, its blocks placed.
 * @param[in]     _count   the blocks in the queue.
 *
 * A block with nothing after it stays where it is.
 */
static
void
d_internal_layout_draw(
    struct dj_internal_layout_blocks* _blocks,
    uint32_t                          _count
)
{
    for (uint32_t at = _count; at > 0u; --at)
    {
        const uint32_t root = _blocks->queue[at - 1u];
        double         most = HUGE_VAL;
        uint32_t       node = root;

        do
        {
            const uint32_t after = d_internal_layout_beside(_blocks,
                                                            node,
                                                            true);

            if (after != D_INTERNAL_GRAPH_LAYOUT_NIL)
            {
                most = fmin(
                    most,
                    _blocks->line[_blocks->root[after]] -
                            d_internal_layout_apart(
                                                              _blocks,
                                                              node,
                                                              after));
            }

            node = _blocks->next[node];
        }
        while (node != root);

        if (most < HUGE_VAL)
        {
            _blocks->line[root] = fmax(_blocks->line[root],
                                       most);
        }
    }

    return;
}

/**
 * @brief Gives one of the four placings.
 *
 * @param[in,out] _blocks  the placing, its way set.
 * @param[out]    _across  receives each node's middle.
 */
static
void
d_internal_layout_lay(
    struct dj_internal_layout_blocks* _blocks,
    double*                           _across
)
{
    const struct dj_graph_layout_flow* flow = _blocks->flow;
    const double                       sign = (_blocks->mirrored) ? -1.0 : 1.0;

    for (uint32_t node = 0u; node < flow->node_count; ++node)
    {
        _blocks->root[node]  = node;
        _blocks->next[node]  = node;
        _blocks->shift[node] = 0.0;
    }

    for (uint32_t each = 1u; each < flow->layer_count; ++each)
    {
        d_internal_layout_join(
            _blocks,
            (_blocks->down) ? each : (flow->layer_count - 1u - each));
    }

    d_internal_layout_wall(_blocks);
    d_internal_layout_draw(_blocks,
                           d_internal_layout_settle(_blocks));

    for (uint32_t node = 0u; node < flow->node_count; ++node)
    {
        _across[node] =
            sign * (_blocks->line[_blocks->root[node]] + _blocks->shift[node]);
    }

    return;
}

/**
 * @brief How far a placing's links are from straight, a long link's inner
 *        steps counting eight times and its ends twice.
 *
 * @param[in] _flow    the flow.
 * @param[in] _across  the placing.
 * @return the sum of how far across each step runs.
 */
static
double
d_internal_layout_bent(
    const struct dj_graph_layout_flow* _flow,
    const double*                      _across
)
{
    double sum = 0.0;

    for (uint32_t step = 0u; step < _flow->step_count; ++step)
    {
        const uint32_t tail      = _flow->step_tail[step];
        const uint32_t head      = _flow->step_head[step];
        const bool     from_link = d_internal_layout_is_stand_in(_flow,
                                                                 tail);
        const bool     to_link   = d_internal_layout_is_stand_in(_flow,
                                                                 head);
        const double   weight    =
            ( (from_link) &&
              (to_link) ) ? 8.0 : ( (from_link) ||
                                    (to_link) ) ? 2.0 : 1.0;

        sum +=
            weight *
            fabs((_across[tail] + _flow->step_tail_at[step]) -
                 (_across[head] + _flow->step_head_at[step]));
    }

    return sum;
}

/**
 * @brief Moves each of the four placings so that they share a side with the
 *        narrowest, and gives the mean of the middle two places of each node.
 *
 * @param[in]     _flow  the flow.
 * @param[in,out] _four  the placings: down and up seen plain, then down and up
 *                       seen mirrored.
 * @param[out]    _mean  receives the fifth.
 */
static
void
d_internal_layout_mean(
    const struct dj_graph_layout_flow* _flow,
    double*                            _four[4],
    double*                            _mean
)
{
    double   low[4]  = { HUGE_VAL, HUGE_VAL, HUGE_VAL, HUGE_VAL };
    double   high[4] = { -HUGE_VAL, -HUGE_VAL, -HUGE_VAL, -HUGE_VAL };
    uint32_t narrow  = 0u;

    for (uint32_t each = 0u; each < 4u; ++each)
    {
        for (uint32_t node = 0u; node < _flow->node_count; ++node)
        {
            low[each]  = fmin(low[each],
                              _four[each][node] - (_flow->breadth[node] / 2.0));
            high[each] = fmax(high[each],
                              _four[each][node] + (_flow->breadth[node] / 2.0));
        }

        narrow =
            ((high[each] - low[each]) < (high[narrow] - low[narrow]))
            ? each
            : narrow;
    }

    for (uint32_t node = 0u; node < _flow->node_count; ++node)
    {
        double least = HUGE_VAL;
        double most  = -HUGE_VAL;
        double sum   = 0.0;

        for (uint32_t each = 0u; each < 4u; ++each)
        {
            const double move =
                (each < 2u)
                ? (low[narrow] - low[each])
                : (high[narrow] - high[each]);
            const double at   = _four[each][node] + move;

            least = fmin(least,
                         at);
            most  = fmax(most,
                         at);
            sum  += at;
        }

        // all four less the outer two
        _mean[node] = (sum - least - most) / 2.0;
    }

    return;
}

/**
 * @brief Places every node across the flow.
 *
 * @param[in]  _flow    the flow, ordered.
 * @param[out] _across  receives the nodes' middles, stand-ins' too.
 * @return true, or false without memory.
 */
static
bool
d_internal_layout_across(
    const struct dj_graph_layout_flow* _flow,
    double**                           _across
)
{
    struct dj_arena*                 arena  = _flow->part->arena;
    struct dj_internal_layout_blocks blocks = { 0 };
    bool*                            barred = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                                  arena,
                                                  bool,
                                                  _flow->step_count);
    double*                          rooms  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
        arena,
        double,
        5u * (size_t)_flow->node_count);

    if ( (!barred)  ||
         (!rooms)   ||
         (!d_internal_layout_blocks_make(_flow,
                                         &blocks)) )
    {
        return false;
    }

    double* four[4] = { NULL, NULL, NULL, NULL };
    double* mean    = rooms + (4u * (size_t)_flow->node_count);

    d_internal_layout_bar(_flow,
                          barred);
    blocks.barred = barred;

    for (uint32_t each = 0u; each < 4u; ++each)
    {
        four[each]      = rooms + ((size_t)each * _flow->node_count);
        blocks.down     = ((each % 2u) == 0u);
        blocks.mirrored = (each >= 2u);
        d_internal_layout_lay(&blocks,
                              four[each]);
    }

    d_internal_layout_mean(_flow,
                           four,
                           mean);

    double least = LEANING * d_internal_layout_bent(_flow,
                                                    mean);

    *_across = mean;

    for (uint32_t each = 0u; each < 4u; ++each)
    {
        const double bent = d_internal_layout_bent(_flow,
                                                   four[each]);

        if (bent < least)
        {
            least    = bent;
            *_across = four[each];
        }
    }

    return true;
}

/**
 * @brief Places every node along the flow, and gives each link its bends.
 *
 * @param[in] _flow    the flow.
 * @param[in] _across  each node's place across, stand-ins' too.
 * @return true, or false without memory.
 *
 * A link runs level through the depth of a layer it passes, and bends in the
 * gaps between layers.
 */
static
bool
d_internal_layout_along(
    const struct dj_graph_layout_flow* _flow,
    const double*                      _across
)
{
    struct dj_graph_layout_part*          part      = _flow->part;
    const struct dj_graph_layout_options* options   = part->options;
    const uint32_t                        stand_ins =
        _flow->node_count - part->node_count;
    double*                               start     =
        D_INTERNAL_GRAPH_LAYOUT_ARRAY(part->arena,
                                      double,
                                      (size_t)_flow->layer_count + 1u);
    double*                               depth     =
        D_INTERNAL_GRAPH_LAYOUT_ARRAY(part->arena,
                                      double,
                                      _flow->layer_count);

    part->bend_first = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                           part->arena,
                           uint32_t,
                           (size_t)part->link_count + 1u);
    part->bends      = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                           part->arena,
                           struct dj_graph_layout_point,
                           2u * (size_t)stand_ins);

    if ( (!start)             ||
         (!depth)             ||
         (!part->bend_first)  ||
         (!part->bends) )
    {
        return false;
    }

    for (uint32_t node = 0u; node < part->node_count; ++node)
    {
        depth[part->layer[node]] = fmax(depth[part->layer[node]],
                                        part->depth[node]);
    }

    for (uint32_t layer = 0u; layer < _flow->layer_count; ++layer)
    {
        start[layer + 1u] = start[layer] + depth[layer] + options->layer_gap;
    }

    for (uint32_t node = 0u; node < part->node_count; ++node)
    {
        const uint32_t layer = part->layer[node];

        part->along[node]  =
            start[layer] +
            (options->align * (depth[layer] - part->depth[node])) +
            (part->depth[node] / 2.0);
        part->across[node] = _across[node];
    }

    uint32_t count = 0u;

    for (uint32_t link = 0u; link < part->link_count; ++link)
    {
        const uint32_t first  = _flow->step_first[link];
        const uint32_t passed = (_flow->step_first[link + 1u] - first) - 1u;

        part->bend_first[link] = count;

        // the layers passed, in the link's own direction
        for (uint32_t each = 0u; each < passed; ++each)
        {
            const bool     turned    = _flow->turned[link];
            const uint32_t node      =
                _flow->step_head[first + ((turned)
                                          ? (passed - 1u - each)
                                          : each)];
            const uint32_t layer     = _flow->layer[node];
            const double   near_side =
                start[layer] + ((turned) ? depth[layer] : 0.0);
            const double   far_side  =
                start[layer] + ((turned) ? 0.0 : depth[layer]);

            part->bends[count].x   = near_side;
            part->bends[count++].y = _across[node];

            if (depth[layer] > 0.0)
            {
                part->bends[count].x   = far_side;
                part->bends[count++].y = _across[node];
            }
        }
    }

    part->bend_first[part->link_count] = count;

    return true;
}


//==============================================================================
// 2.  THE LAYOUT
//==============================================================================

/*
d_graph_internal_layout_layered
  Cycles turned, layers given, links broken into steps, layers ordered, and
every node placed across and along.
*/
bool
d_graph_internal_layout_layered(
    struct dj_graph_layout_part* _part
)
{
    struct dj_graph_layout_flow flow   = { 0 };
    double*                     across = NULL;

    flow.part = _part;

    return ( (d_internal_layout_flow_make(&flow))    &&
             (d_graph_internal_layout_turn(&flow))   &&
             (d_graph_internal_layout_rank(&flow))   &&
             (d_internal_layout_steps(&flow))        &&
             (d_graph_internal_layout_order(&flow))  &&
             (d_internal_layout_across(&flow,
                                       &across))     &&
             (d_internal_layout_along(&flow,
                                      across)) );
}
