/*******************************************************************************
* djinterp [container]                                     graph_layout_spring.c
*
*   The layouts without a direction (graph_layout_internal.h): springs, and a
* circle.
*   A spring stands between every two nodes, as long as the shortest path
* between them, and pulls the harder the shorter it is. The stress that leaves
* is lessened as Zheng, Pawar and Goodman do it: the pairs are taken one at a
* time, in an order that is never the same twice, and each is moved toward its
* length by a step that shrinks from round to round. A part of more nodes than
* PAIRS_MOST has springs only along its links and to a few nodes spread through
* it, each standing for those nearest it, as Ortmann, Klimenta and Brandes have
* it. Then the part is turned so that it is longest across the page, and boxes
* that overlap are pushed apart.
*   On the circle, each node in turn is tried in every place and kept where
* the links cross least: Baur and Brandes's sifting.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/graph/graph_layout_spring.c
* link(s):   https://arxiv.org/abs/1710.04626
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./graph_layout_internal.h"  // corresponding header
// std
#include <math.h>     // atan2, cos, exp, fabs, fmax, fmin, log, sin, sqrt
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/memory/arena.h"  // dj_arena
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// FULL_TURN
//   constant: a whole turn, in radians.
static const double FULL_TURN = 6.28318530717958647692;

// PAIRS_MOST, PIVOTS
//   constants: the most nodes every pair of which has a spring, and the nodes
// the others' springs go to in a larger part.
static const uint32_t PAIRS_MOST = 900u;
static const uint32_t PIVOTS     = 48u;

// APART_PASSES
//   constant: the most times the boxes are gone through to push apart those
// that overlap.
static const uint32_t APART_PASSES = 200u;

// SIFT_MOST
//   constant: the most links whose square is worth sifting a circle for.
static const uint32_t SIFT_MOST = 2000u;

// dj_internal_layout_term
//   struct: a spring: its two nodes, its length, and how hard it pulls each.
struct dj_internal_layout_term
{
    uint32_t a;
    uint32_t b;
    double   length;
    double   pull_a;
    double   pull_b;
};

// dj_internal_layout_reach
//   struct: what a search for the shortest paths from a node keeps: a heap of
// the nodes met, the nearest first.
struct dj_internal_layout_reach
{
    const struct dj_graph_layout_part* part;
    struct dj_graph_layout_ends        out;
    struct dj_graph_layout_ends        in;
    const double*                      length;    // each link's
    double*                            distance;  // each node's distance
    uint32_t*                          heap;
    uint32_t*                          spot;      // each node's place in it
    uint32_t                           count;
};

/**
 * @brief The next of a run of numbers.
 *
 * @param[in,out] _state  the run's state; not 0.
 * @return the number.
 *
 * Marsaglia's xorshift, its last step a product: enough for an order, and the
 * same everywhere.
 */
static
uint64_t
d_internal_layout_next(
    uint64_t* _state
)
{
    *_state ^= *_state >> 12;
    *_state ^= *_state << 25;
    *_state ^= *_state >> 27;

    return *_state * 0x2545F4914F6CDD1Dull;
}

/**
 * @brief Moves a node up or down a reach's heap to where its distance puts it.
 *
 * @param[in,out] _reach  the reach.
 * @param[in]     _node   the node, in the heap.
 */
static
void
d_internal_layout_reach_move(
    struct dj_internal_layout_reach* _reach,
    uint32_t                         _node
)
{
    uint32_t at = _reach->spot[_node];

    // up while it is nearer than the one above
    while ( (at > 0u) &&
            (_reach->distance[_node] <
             _reach->distance[_reach->heap[(at - 1u) / 2u]]) )
    {
        _reach->heap[at]               = _reach->heap[(at - 1u) / 2u];
        _reach->spot[_reach->heap[at]] = at;
        at                             = (at - 1u) / 2u;
    }

    // down while one below is nearer
    while (((2u * at) + 1u) < _reach->count)
    {
        uint32_t below = (2u * at) + 1u;

        if ( ((below + 1u) < _reach->count) &&
             (_reach->distance[_reach->heap[below + 1u]] <
              _reach->distance[_reach->heap[below]]) )
        {
            below += 1u;
        }

        if (_reach->distance[_reach->heap[below]] >= _reach->distance[_node])
        {
            break;
        }

        _reach->heap[at]               = _reach->heap[below];
        _reach->spot[_reach->heap[at]] = at;
        at                             = below;
    }

    _reach->heap[at]    = _node;
    _reach->spot[_node] = at;

    return;
}

/**
 * @brief Finds how far every node is from one, along the links either way.
 *
 * @param[in,out] _reach  the reach; its distances are the answer.
 * @param[in]     _from   the node.
 */
static
void
d_internal_layout_reach_from(
    struct dj_internal_layout_reach* _reach,
    uint32_t                         _from
)
{
    const struct dj_graph_layout_part* part = _reach->part;

    for (uint32_t node = 0u; node < part->node_count; ++node)
    {
        _reach->distance[node] = HUGE_VAL;
        _reach->spot[node]     = D_INTERNAL_GRAPH_LAYOUT_NIL;
    }

    _reach->distance[_from] = 0.0;
    _reach->heap[0]         = _from;
    _reach->spot[_from]     = 0u;
    _reach->count           = 1u;

    while (_reach->count > 0u)
    {
        const uint32_t node = _reach->heap[0];
        const uint32_t last = _reach->heap[--_reach->count];
        const uint32_t outs =
            _reach->out.first[node + 1u] - _reach->out.first[node];
        const uint32_t ins  =
            _reach->in.first[node + 1u] - _reach->in.first[node];

        if (_reach->count > 0u)
        {
            _reach->spot[last] = 0u;
            d_internal_layout_reach_move(_reach,
                                         last);
        }

        for (uint32_t each = 0u; each < (outs + ins); ++each)
        {
            const uint32_t link     =
                (each < outs)
                ? _reach->out.link[_reach->out.first[node] + each]
                : _reach->in.link[_reach->in.first[node] + (each - outs)];
            const uint32_t other    =
                (each < outs) ? part->to[link] : part->from[link];
            const double   distance =
                _reach->distance[node] + _reach->length[link];

            // nearer than any way met so far
            if (distance < _reach->distance[other])
            {
                if (_reach->spot[other] == D_INTERNAL_GRAPH_LAYOUT_NIL)
                {
                    _reach->spot[other]           = _reach->count;
                    _reach->heap[_reach->count++] = other;
                }

                _reach->distance[other] = distance;
                d_internal_layout_reach_move(_reach,
                                             other);
            }
        }
    }

    return;
}

/**
 * @brief Makes a reach over a part, each link as long as its nodes and the gap
 *        between layers ask.
 *
 * @param[in]  _part   the part.
 * @param[out] _reach  receives the reach.
 * @return true, or false without memory.
 */
static
bool
d_internal_layout_reach_make(
    const struct dj_graph_layout_part* _part,
    struct dj_internal_layout_reach*   _reach
)
{
    double* length = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_part->arena,
                                                   double,
                                                   _part->link_count);

    _reach->part     = _part;
    _reach->length   = length;
    _reach->count    = 0u;
    _reach->distance = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_part->arena,
                                                     double,
                                                     _part->node_count);
    _reach->heap     = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_part->arena,
                                                     uint32_t,
                                                     _part->node_count);
    _reach->spot     = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_part->arena,
                                                     uint32_t,
                                                     _part->node_count);

    if ( (!length)                                           ||
         (!_reach->distance)                                 ||
         (!_reach->heap)                                     ||
         (!_reach->spot)                                     ||
         (!d_graph_internal_layout_ends_make(_part->arena,
                                             _part->node_count,
                                             _part->from,
                                             _part->link_count,
                                             &_reach->out))  ||
         (!d_graph_internal_layout_ends_make(_part->arena,
                                             _part->node_count,
                                             _part->to,
                                             _part->link_count,
                                             &_reach->in)) )
    {
        return false;
    }

    // a quarter of a box's way round is half its mean side
    for (uint32_t link = 0u; link < _part->link_count; ++link)
    {
        const uint32_t from  = _part->from[link];
        const uint32_t to    = _part->to[link];
        const double   boxes =
            (_part->depth[from] + _part->breadth[from] + _part->depth[to] +
             _part->breadth[to]) / 4.0;

        length[link] = fmax(1e-3,
                            boxes + _part->options->layer_gap);
    }

    return true;
}

/**
 * @brief Gives every pair of nodes its spring.
 *
 * @param[in,out] _reach  the reach.
 * @param[out]    _terms  receives the springs; room for every pair.
 * @return how many.
 */
static
uint32_t
d_internal_layout_every_pair(
    struct dj_internal_layout_reach* _reach,
    struct dj_internal_layout_term*  _terms
)
{
    uint32_t count = 0u;

    for (uint32_t a = 1u; a < _reach->part->node_count; ++a)
    {
        d_internal_layout_reach_from(_reach,
                                     a);

        for (uint32_t b = 0u; b < a; ++b)
        {
            struct dj_internal_layout_term* term = &_terms[count++];

            term->a      = a;
            term->b      = b;
            term->length = _reach->distance[b];
            term->pull_a = 1.0 / (term->length * term->length);
            term->pull_b = term->pull_a;
        }
    }

    return count;
}

/**
 * @brief Gives each link a spring, and each node one to every pivot.
 *
 * @param[in,out] _reach   the reach.
 * @param[in,out] _nearest  room for two numbers a node.
 * @param[out]    _terms   receives the springs; room for the links and PIVOTS
 *                         a node.
 * @return how many.
 *
 * Each pivot is the node farthest from those before it. A pivot's spring pulls
 * a node as hard as those nearer the pivot than half way would together, of
 * those the pivot is the nearest one to: it stands for them.
 */
static
uint32_t
d_internal_layout_few_pairs(
    struct dj_internal_layout_reach* _reach,
    double*                          _nearest,
    struct dj_internal_layout_term*  _terms
)
{
    const struct dj_graph_layout_part* part  = _reach->part;
    const uint32_t                     nodes = part->node_count;
    uint32_t                           count = 0u;
    uint32_t                           pivot = 0u;

    for (uint32_t link = 0u; link < part->link_count; ++link)
    {
        struct dj_internal_layout_term* term = &_terms[count++];

        term->a      = part->from[link];
        term->b      = part->to[link];
        term->length = _reach->length[link];
        term->pull_a = 1.0 / (term->length * term->length);
        term->pull_b = term->pull_a;
    }

    for (uint32_t node = 0u; node < nodes; ++node)
    {
        _nearest[node] = HUGE_VAL;
    }

    for (uint32_t each = 0u; ( (each < PIVOTS) &&
                               (each < nodes) ); ++each)
    {
        uint32_t farthest = pivot;

        d_internal_layout_reach_from(_reach,
                                     pivot);

        for (uint32_t node = 0u; node < nodes; ++node)
        {
            if (node != pivot)
            {
                struct dj_internal_layout_term* term = &_terms[count++];

                // the share it stands for: a pivot's part of all the nodes
                term->a      = node;
                term->b      = pivot;
                term->length = _reach->distance[node];
                term->pull_a =
                    ((double)nodes / (double)PIVOTS) /
                    (term->length * term->length);
                term->pull_b = 0.0;
            }

            _nearest[node] = fmin(_nearest[node],
                                  _reach->distance[node]);
        }

        for (uint32_t node = 0u; node < nodes; ++node)
        {
            farthest = (_nearest[node] > _nearest[farthest]) ? node : farthest;
        }

        pivot = farthest;
    }

    return count;
}

/**
 * @brief Moves the nodes until the springs have settled.
 *
 * @param[in,out] _part   the part; receives the places.
 * @param[in,out] _terms  the springs; left in another order.
 * @param[in]     _count  how many.
 *
 * In a round's step a spring is moved the whole way to its length where its
 * pull times the round's rate passes one, so the first rounds put the far
 * apart right and the last ones only the near.
 */
static
void
d_internal_layout_relax(
    struct dj_graph_layout_part*    _part,
    struct dj_internal_layout_term* _terms,
    uint32_t                        _count
)
{
    const uint32_t rounds   = _part->options->rounds;
    uint64_t       state    =
        (_part->options->seed * 0x9E3779B97F4A7C15ull) ^ 0xD1B54A32D192ED03ull;
    double         shortest = HUGE_VAL;
    double         longest  = 0.0;

    state = (state != 0u) ? state : 1u;

    for (uint32_t at = 0u; at < _count; ++at)
    {
        shortest = fmin(shortest,
                        _terms[at].length);
        longest  = fmax(longest,
                        _terms[at].length);
    }

    // anywhere to begin with, but nowhere the same
    for (uint32_t node = 0u; node < _part->node_count; ++node)
    {
        const double x =
            (double)(d_internal_layout_next(&state) >> 11) / 9007199254740992.0;
        const double y =
            (double)(d_internal_layout_next(&state) >> 11) / 9007199254740992.0;

        _part->along[node]  = x * longest;
        _part->across[node] = y * longest;
    }

    const double first_rate = longest * longest;
    const double last_rate  = 0.1 * shortest * shortest;
    const double fall       =
        (rounds > 1u)
        ? exp(log(last_rate / first_rate) / (double)(rounds - 1u))
        : 1.0;
    double       rate       = first_rate;

    for (uint32_t round = 0u; round < rounds; ++round)
    {
        for (uint32_t left = _count; left > 0u; --left)
        {
            // one of those not taken yet, put behind them
            const uint32_t                       pick =
                (uint32_t)(d_internal_layout_next(&state) % left);
            const struct dj_internal_layout_term term = _terms[pick];

            _terms[pick]      = _terms[left - 1u];
            _terms[left - 1u] = term;

            const double dx       = _part->along[term.a] - _part->along[term.b];
            const double dy       =
                _part->across[term.a] - _part->across[term.b];
            const double distance = fmax(1e-9,
                                         sqrt((dx * dx) + (dy * dy)));
            const double push     = (term.length - distance) / (2.0 * distance);
            const double step_a   = fmin(1.0,
                                         rate * term.pull_a) * push;
            const double step_b   = fmin(1.0,
                                         rate * term.pull_b) * push;

            _part->along[term.a]  += step_a * dx;
            _part->across[term.a] += step_a * dy;
            _part->along[term.b]  -= step_b * dx;
            _part->across[term.b] -= step_b * dy;
        }

        rate *= fall;
    }

    return;
}

/**
 * @brief Turns a part about its middle so that it is longest the way the page
 *        is wanted longest.
 *
 * @param[in,out] _part  the part, placed.
 */
static
void
d_internal_layout_level(
    struct dj_graph_layout_part* _part
)
{
    const double count = (double)_part->node_count;
    double       x     = 0.0;
    double       y     = 0.0;
    double       xx    = 0.0;
    double       xy    = 0.0;
    double       yy    = 0.0;

    for (uint32_t node = 0u; node < _part->node_count; ++node)
    {
        x += _part->along[node] / count;
        y += _part->across[node] / count;
    }

    for (uint32_t node = 0u; node < _part->node_count; ++node)
    {
        const double dx = _part->along[node] - x;
        const double dy = _part->across[node] - y;

        xx += dx * dx;
        xy += dx * dy;
        yy += dy * dy;
    }

    const double quarter =
        (_part->options->aspect < 1.0) ? (FULL_TURN / 4.0) : 0.0;
    const double angle   = quarter - (atan2(2.0 * xy,
                                            xx - yy) / 2.0);
    const double c       = cos(angle);
    const double s       = sin(angle);

    for (uint32_t node = 0u; node < _part->node_count; ++node)
    {
        const double dx = _part->along[node] - x;
        const double dy = _part->across[node] - y;

        _part->along[node]  = (c * dx) - (s * dy);
        _part->across[node] = (s * dx) + (c * dy);
    }

    return;
}

/**
 * @brief Pushes one pair of boxes apart, the way that is shorter.
 *
 * @param[in,out] _part  the part.
 * @param[in]     _a     one node.
 * @param[in]     _b     the other.
 * @return true if they overlapped, or were nearer than the gap.
 */
static
bool
d_internal_layout_push(
    struct dj_graph_layout_part* _part,
    uint32_t                     _a,
    uint32_t                     _b
)
{
    const double gap = _part->options->gap;
    const double dx  = _part->along[_b] - _part->along[_a];
    const double dy  = _part->across[_b] - _part->across[_a];
    const double x   =
        ((_part->depth[_a] + _part->depth[_b]) / 2.0) + gap - fabs(dx);
    const double y   =
        ((_part->breadth[_a] + _part->breadth[_b]) / 2.0) + gap - fabs(dy);

    if ( (x <= 1e-6) ||
         (y <= 1e-6) )
    {
        return false;
    }

    // half each, and a hair more, so that a pair pushed once stays apart
    if (x < y)
    {
        const double half = ((x / 2.0) + 1e-6) * ((dx < 0.0) ? -1.0 : 1.0);

        _part->along[_a] -= half;
        _part->along[_b] += half;
    }
    else
    {
        const double half = ((y / 2.0) + 1e-6) * ((dy < 0.0) ? -1.0 : 1.0);

        _part->across[_a] -= half;
        _part->across[_b] += half;
    }

    return true;
}

/**
 * @brief Pushes boxes apart until none overlap, or the passes are spent.
 *
 * @param[in,out] _part  the part, placed.
 * @return true, or false without memory.
 *
 * The nodes are gone through from left to right, and each is compared with
 * those that begin before it can end.
 */
static
bool
d_internal_layout_apart_all(
    struct dj_graph_layout_part* _part
)
{
    uint32_t* order  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_part->arena,
                                                     uint32_t,
                                                     _part->node_count);
    uint32_t* spare  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_part->arena,
                                                     uint32_t,
                                                     _part->node_count);
    double    widest = 0.0;
    bool      pushed = true;

    if ( (!order) ||
         (!spare) )
    {
        return false;
    }

    for (uint32_t node = 0u; node < _part->node_count; ++node)
    {
        order[node] = node;
        widest      = fmax(widest,
                           _part->depth[node]);
    }

    for (uint32_t pass = 0u; ( (pushed) &&
                               (pass < APART_PASSES) ); ++pass)
    {
        pushed = false;
        (void)d_graph_internal_layout_sort(order,
                                           _part->along,
                                           _part->node_count,
                                           spare);

        for (uint32_t at = 0u; at < _part->node_count; ++at)
        {
            const uint32_t node  = order[at];
            const double   reach =
                ((_part->depth[node] + widest) / 2.0) + _part->options->gap;

            for (uint32_t next = at + 1u; ( (next < _part->node_count) &&
                                            ((_part->along[order[next]] -
                                              _part->along[node]) <
                                             reach) ); ++next)
            {
                pushed = ( (d_internal_layout_push(_part,
                                                   node,
                                                   order[next])) ||
                           (pushed) );
            }
        }
    }

    return true;
}


//==============================================================================
// 2.  SPRINGS
//==============================================================================

/*
d_graph_internal_layout_spring
  The springs, the rounds, the turn and the boxes, in that order.
*/
bool
d_graph_internal_layout_spring(
    struct dj_graph_layout_part* _part
)
{
    const uint32_t                  nodes   = _part->node_count;
    const bool                      every   = (nodes <= PAIRS_MOST);
    const size_t                    room    =
        (every)
        ? (((size_t)nodes * (nodes - 1u)) / 2u)
        : (_part->link_count + ((size_t)nodes * PIVOTS));
    struct dj_internal_layout_reach reach;  // filled before it is read
    struct dj_internal_layout_term* terms   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
        _part->arena,
        struct dj_internal_layout_term,
        room);
    double*                         nearest = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                                  _part->arena,
                                                  double,
                                                  nodes);

    // one node is where it is
    if (nodes == 1u)
    {
        return true;
    }

    if ( (!terms)    ||
         (!nearest)  ||
         (!d_internal_layout_reach_make(_part,
                                        &reach)) )
    {
        return false;
    }

    uint32_t count = 0u;

    if (every)
    {
        count = d_internal_layout_every_pair(&reach,
                                             terms);
    }
    else
    {
        count = d_internal_layout_few_pairs(&reach,
                                            nearest,
                                            terms);
    }

    d_internal_layout_relax(_part,
                            terms,
                            count);
    d_internal_layout_level(_part);

    return d_internal_layout_apart_all(_part);
}


//==============================================================================
// 3.  THE CIRCLE
//==============================================================================

// dj_internal_layout_ring
//   struct: a circle's order under way.
struct dj_internal_layout_ring
{
    const struct dj_graph_layout_part* part;
    struct dj_graph_layout_ends        out;
    struct dj_graph_layout_ends        in;
    uint32_t*                          order;
    uint32_t*                          place;
    uint32_t*                          spare;
};

/**
 * @brief The node at the other end of one of a node's links.
 *
 * @param[in] _ring  the ring.
 * @param[in] _node  the node.
 * @param[in] _at    the link's place among the node's, those it begins first.
 * @return the other node; D_INTERNAL_GRAPH_LAYOUT_NIL past the last.
 */
static
uint32_t
d_internal_layout_ring_other(
    const struct dj_internal_layout_ring* _ring,
    uint32_t                              _node,
    uint32_t                              _at
)
{
    const uint32_t outs =
        _ring->out.first[_node + 1u] - _ring->out.first[_node];
    const uint32_t ins  = _ring->in.first[_node + 1u] - _ring->in.first[_node];

    if (_at < outs)
    {
        return _ring->part->to[_ring->out.link[_ring->out.first[_node] + _at]];
    }

    return (_at < (outs + ins))
           ? _ring->part->from[_ring->in.link[_ring->in.first[_node] +
                                              (_at - outs)]]
           : D_INTERNAL_GRAPH_LAYOUT_NIL;
}

/**
 * @brief How many crossings a node adds by going past its neighbour on the
 *        circle.
 *
 * @param[in] _ring  the ring.
 * @param[in] _node  the node that moves.
 * @param[in] _past  the one it passes.
 * @return the crossings after less those before.
 *
 * Seen from the two, side by side, a link of each crosses or not by whose far
 * end comes first round the circle; passing turns every such pair over.
 */
static
int64_t
d_internal_layout_ring_cost(
    const struct dj_internal_layout_ring* _ring,
    uint32_t                              _node,
    uint32_t                              _past
)
{
    const uint32_t count = _ring->part->node_count;
    const uint32_t from  = _ring->place[_past];
    int64_t        cost  = 0;

    for (uint32_t a = 0u; d_internal_layout_ring_other(_ring,
                                                       _node,
                                                       a) !=
         D_INTERNAL_GRAPH_LAYOUT_NIL; ++a)
    {
        const uint32_t x    = d_internal_layout_ring_other(_ring,
                                                           _node,
                                                           a);
        const uint32_t x_at = (_ring->place[x] + count - from) % count;

        for (uint32_t b = 0u; ( (x != _past) &&
                                (d_internal_layout_ring_other(_ring,
                                                              _past,
                                                              b) !=
                                 D_INTERNAL_GRAPH_LAYOUT_NIL) ); ++b)
        {
            const uint32_t y    = d_internal_layout_ring_other(_ring,
                                                               _past,
                                                               b);
            const uint32_t y_at = (_ring->place[y] + count - from) % count;

            // the node before the other: crossing where its link ends first
            if (y != _node)
            {
                cost += (x_at > y_at) ? 1 : (x_at < y_at) ? -1 : 0;
            }
        }
    }

    return cost;
}

/**
 * @brief Tries a node in every place on the circle, and leaves it in the
 *        best.
 *
 * @param[in,out] _ring  the ring.
 * @param[in]     _node  the node.
 * @return true if it moved to where fewer links cross.
 */
static
bool
d_internal_layout_ring_sift(
    struct dj_internal_layout_ring* _ring,
    uint32_t                        _node
)
{
    const uint32_t count = _ring->part->node_count;
    const uint32_t start = _ring->place[_node];
    int64_t        cost  = 0;
    int64_t        least = 0;
    uint32_t       best  = 0u;

    // past each of the others in turn
    for (uint32_t passed = 1u; passed < count; ++passed)
    {
        cost += d_internal_layout_ring_cost(
                    _ring,
                    _node,
                    _ring->order[(start + passed) % count]);

        if (cost < least)
        {
            least = cost;
            best  = passed;
        }
    }

    if (best == 0u)
    {
        return false;
    }

    // those it passed move back one
    for (uint32_t passed = 0u; passed < best; ++passed)
    {
        const uint32_t at = (start + passed) % count;

        _ring->order[at]               = _ring->order[(at + 1u) % count];
        _ring->place[_ring->order[at]] = at;
    }

    _ring->order[(start + best) % count] = _node;
    _ring->place[_node]                  = (start + best) % count;

    return true;
}

/**
 * @brief The first order on the circle: the nodes as a walk depth first meets
 *        them.
 *
 * @param[in,out] _ring   the ring.
 * @param[in,out] _stack  room for a node a link and a node.
 */
static
void
d_internal_layout_ring_first(
    struct dj_internal_layout_ring* _ring,
    uint32_t*                       _stack
)
{
    const uint32_t count  = _ring->part->node_count;
    uint32_t       depth  = 1u;
    uint32_t       filled = 0u;

    for (uint32_t node = 0u; node < count; ++node)
    {
        _ring->place[node] = D_INTERNAL_GRAPH_LAYOUT_NIL;
    }

    _stack[0] = 0u;

    while (depth > 0u)
    {
        const uint32_t node = _stack[--depth];

        if (_ring->place[node] != D_INTERNAL_GRAPH_LAYOUT_NIL)
        {
            continue;
        }

        _ring->place[node]     = filled;
        _ring->order[filled++] = node;

        for (uint32_t at = 0u; d_internal_layout_ring_other(_ring,
                                                            node,
                                                            at) !=
             D_INTERNAL_GRAPH_LAYOUT_NIL; ++at)
        {
            _stack[depth] = d_internal_layout_ring_other(_ring,
                                                         node,
                                                         at);
            depth        +=
                (_ring->place[_stack[depth]] == D_INTERNAL_GRAPH_LAYOUT_NIL)
                ? 1u
                : 0u;
        }
    }

    return;
}

/**
 * @brief Counts the links that cross on a circle.
 *
 * @param[in]     _ring   the ring.
 * @param[in,out] _items  room for the links.
 * @param[in,out] _keys   room for two numbers a link.
 * @return how many pairs cross.
 *
 * Two links cross where each has one end between the other's. Going round
 * once, a link that ends crosses those begun after it began and not ended:
 * those are kept as counts in a tree of sums over the places.
 */
static
size_t
d_internal_layout_ring_crossings(
    const struct dj_internal_layout_ring* _ring,
    uint32_t*                             _items,
    double*                               _keys
)
{
    const struct dj_graph_layout_part* part      = _ring->part;
    const uint32_t                     count     = part->node_count;
    uint32_t*                          sums      = _ring->spare;
    size_t                             crossings = 0u;
    uint32_t                           next      = 0u;

    for (uint32_t link = 0u; link < part->link_count; ++link)
    {
        const uint32_t a = _ring->place[part->from[link]];
        const uint32_t b = _ring->place[part->to[link]];

        _items[link]                   = link;
        _keys[link]                    = (double)((a > b) ? a : b);
        _keys[part->link_count + link] = (double)((a > b) ? b : a);
    }

    for (uint32_t at = 0u; at <= count; ++at)
    {
        sums[at] = 0u;
    }

    // by where they end; all are begun, and an end takes its link away
    for (uint32_t link = 0u; link < part->link_count; ++link)
    {
        for (uint32_t at = (uint32_t)_keys[part->link_count + link] + 1u;
             at <= count;
             at += at & (0u - at))
        {
            sums[at] += 1u;
        }
    }

    (void)d_graph_internal_layout_sort(_items,
                                       _keys,
                                       part->link_count,
                                       _items + part->link_count);

    while (next < part->link_count)
    {
        const double end  = _keys[_items[next]];
        uint32_t     last = next;

        // every link that ends here first, so that none counts another
        while ( (last < part->link_count) &&
                (_keys[_items[last]] <= end) )
        {
            for (uint32_t at = (uint32_t)_keys[part->link_count +
                                               _items[last]] + 1u;
                 at <= count;
                 at += at & (0u - at))
            {
                sums[at] -= 1u;
            }

            last += 1u;
        }

        // then those begun strictly between each one's ends
        for (; next < last; ++next)
        {
            const uint32_t begin =
                (uint32_t)_keys[part->link_count + _items[next]] + 1u;

            for (uint32_t at = (uint32_t)end; at > 0u; at -= at & (0u - at))
            {
                crossings += sums[at];
            }

            for (uint32_t at = begin; at > 0u; at -= at & (0u - at))
            {
                crossings -= sums[at];
            }
        }
    }

    return crossings;
}

/**
 * @brief Orders a part's nodes round its circle, and counts what crosses.
 *
 * @param[in,out] _part  the part; receives the crossings.
 * @param[in,out] _ring  the ring; receives the order.
 * @return true, or false without memory.
 */
static
bool
d_internal_layout_ring_order(
    struct dj_graph_layout_part*    _part,
    struct dj_internal_layout_ring* _ring
)
{
    struct dj_arena* arena = _part->arena;
    const uint32_t   count = _part->node_count;
    const size_t     links = _part->link_count;
    uint32_t*        items = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                 arena,
                                 uint32_t,
                                 (2u * links) + count + 1u);
    double*          keys  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                           double,
                                                           2u * links);

    _ring->part  = _part;
    _ring->order = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                 uint32_t,
                                                 count);
    _ring->place = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                 uint32_t,
                                                 count);
    _ring->spare = D_INTERNAL_GRAPH_LAYOUT_ARRAY(arena,
                                                 uint32_t,
                                                 (size_t)count + 1u);

    if ( (!items)                                           ||
         (!keys)                                            ||
         (!_ring->order)                                    ||
         (!_ring->place)                                    ||
         (!_ring->spare)                                    ||
         (!d_graph_internal_layout_ends_make(arena,
                                             count,
                                             _part->from,
                                             _part->link_count,
                                             &_ring->out))  ||
         (!d_graph_internal_layout_ends_make(arena,
                                             count,
                                             _part->to,
                                             _part->link_count,
                                             &_ring->in)) )
    {
        return false;
    }

    d_internal_layout_ring_first(_ring,
                                 items);

    // each node sifted, until a round moves none
    bool moved = ( (links <= SIFT_MOST) &&
                   (count > 3u) );

    for (uint32_t round = 0u; ( (moved) &&
                                (round < _part->options->sweeps) ); ++round)
    {
        moved = false;

        for (uint32_t node = 0u; node < count; ++node)
        {
            moved = ( (d_internal_layout_ring_sift(_ring,
                                                   node)) ||
                      (moved) );
        }
    }

    _part->crossings = d_internal_layout_ring_crossings(_ring,
                                                        items,
                                                        keys);

    return true;
}

/*
d_graph_internal_layout_circle
  The order, then the circle: each node has as much of its line as its box and
the gap ask, and the circle is as large as sets every two neighbours that far
apart in a straight line. The first node is at the top.
*/
bool
d_graph_internal_layout_circle(
    struct dj_graph_layout_part* _part
)
{
    const uint32_t                 count  = _part->node_count;
    struct dj_internal_layout_ring ring   = { 0 };
    double*                        half   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                                _part->arena,
                                                double,
                                                count);
    double                         around = 0.0;
    double                         radius = 0.0;

    if ( (!half) ||
         (!d_internal_layout_ring_order(_part,
                                        &ring)) )
    {
        return false;
    }

    // half of each node's share of the line, and the line's length
    for (uint32_t node = 0u; node < count; ++node)
    {
        const double depth   = _part->depth[node];
        const double breadth = _part->breadth[node];
        const double corner  = sqrt((depth * depth) + (breadth * breadth));

        half[node] = (corner + _part->options->gap) / 2.0;
        around    += 2.0 * half[node];
    }

    // points with no gap are all in one place
    if ( (count == 1u) ||
         (around <= 0.0) )
    {
        return true;
    }

    for (uint32_t at = 0u; at < count; ++at)
    {
        const uint32_t next  = ring.order[(at + 1u) % count];
        const double   chord = half[ring.order[at]] + half[next];
        const double   turn  = fmin(0.5,
                                    chord / around) * FULL_TURN;

        radius = fmax(radius,
                      chord / (2.0 * sin(turn / 2.0)));
    }

    const double top   = (half[ring.order[0]] / around) * FULL_TURN;
    double       angle = -(FULL_TURN / 4.0) - top;

    for (uint32_t at = 0u; at < count; ++at)
    {
        const uint32_t node = ring.order[at];
        const double   turn = (half[node] / around) * FULL_TURN;

        angle              += turn;
        _part->along[node]  = radius * cos(angle);
        _part->across[node] = radius * sin(angle);
        angle              += turn;
    }

    return true;
}
