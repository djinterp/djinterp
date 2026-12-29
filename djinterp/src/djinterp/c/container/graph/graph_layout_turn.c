/*******************************************************************************
* djinterp [container]                                       graph_layout_turn.c
*
*   Which links of a layered layout run back (graph_layout_layered.h): of every
* circle one is turned round, for the rest to follow a direction, and as few of
* them as may be, since each is drawn against the way of all the others.
*   To find the fewest there are takes longer the more there are, without end.
* Two ways that take no time are tried, and the better is taken: a walk along
* the links, which turns those that lead back into its own path; and an order of
* the nodes after Eades, Lin and Smyth, in which what leads to the most others
* beyond those that lead to it comes first.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/graph/graph_layout_turn.c
* link(s):   https://doi.org/10.1016/0020-0190(93)90079-O
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./graph_layout_layered.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/c/container/graph/graph_layout.h"  // what a node asks
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/memory/arena.h"  // dj_arena
#include "./graph_layout_internal.h"  // the part, its ends
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, int64_t


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// dj_internal_layout_turns
//   struct: a choice under way of the links of a part that are turned round.
struct dj_internal_layout_turns
{
    const struct dj_graph_layout_part* part;
    struct dj_graph_layout_ends        out;    // each node's links as their
                                               // tail
    struct dj_graph_layout_ends        in;     // and as their head
    // how many of a node's links lead to one with no place yet
    uint32_t*                          leads;
    uint32_t*                          led;    // and how many come from one
    uint32_t*                          place;  // each node's place in the order
    uint32_t*                          queue;  // room for every node twice
    uint32_t*                          state;  // where a walk is with each node
    uint32_t*                          next;   // each node's next link to read
};

/**
 * @brief Finds the links at every node, and room for the rest.
 *
 * @param[in]  _part   the part.
 * @param[out] _turns  the choice.
 * @return true, or false without memory.
 */
static
bool
d_internal_layout_turns_make(
    const struct dj_graph_layout_part* _part,
    struct dj_internal_layout_turns*   _turns
)
{
    const uint32_t nodes = _part->node_count;

    _turns->part  = _part;
    _turns->leads = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_part->arena,
                                                  uint32_t,
                                                  (size_t)nodes * 7u);

    if ( (!_turns->leads)                                    ||
         (!d_graph_internal_layout_ends_make(_part->arena,
                                             nodes,
                                             _part->from,
                                             _part->link_count,
                                             &_turns->out))  ||
         (!d_graph_internal_layout_ends_make(_part->arena,
                                             nodes,
                                             _part->to,
                                             _part->link_count,
                                             &_turns->in)) )
    {
        return false;
    }

    _turns->led   = _turns->leads + nodes;
    _turns->place = _turns->led + nodes;
    _turns->queue = _turns->place + nodes;
    _turns->state = _turns->queue + ((size_t)nodes * 2u);
    _turns->next  = _turns->state + nodes;

    return true;
}

/**
 * @brief How many links are turned round.
 *
 * @param[in] _turned  whether each is.
 * @param[in] _count   the links.
 * @return how many.
 */
static
uint32_t
d_internal_layout_turns_count(
    const bool* _turned,
    uint32_t    _count
)
{
    uint32_t turned = 0u;

    for (uint32_t link = 0u; link < _count; ++link)
    {
        turned += (_turned[link]) ? 1u : 0u;
    }

    return turned;
}


//==============================================================================
// 2.  BY A WALK
//==============================================================================

/**
 * @brief Walks a part depth first from a node, and turns round each link that
 *        leads back into the walk's own path.
 *
 * @param[in,out] _turns   the choice.
 * @param[in]     _start   where the walk starts.
 * @param[in,out] _turned  whether each link is turned round.
 */
static
void
d_internal_layout_turns_from(
    struct dj_internal_layout_turns* _turns,
    uint32_t                         _start,
    bool*                            _turned
)
{
    uint32_t* const stack = _turns->queue;
    uint32_t* const state = _turns->state;  // 0 not met, 1 on the path, 2 done
    uint32_t        depth = 1u;

    stack[0]      = _start;
    state[_start] = 1u;

    while (depth > 0u)
    {
        const uint32_t node = stack[depth - 1u];

        if (_turns->next[node] == _turns->out.first[node + 1u])
        {
            state[node] = 2u;
            depth      -= 1u;

            continue;
        }

        const uint32_t link  = _turns->out.link[_turns->next[node]++];
        const uint32_t other = _turns->part->to[link];

        // back into the path: this link closes a circle
        if (state[other] == 1u)
        {
            _turned[link] = true;
        }
        else if (state[other] == 0u)
        {
            state[other]   = 1u;
            stack[depth++] = other;
        }
    }

    return;
}

/**
 * @brief Turns round the links that lead back into the path of a walk, which
 *        starts at the nodes that ask to be first, then at those no link leads
 *        to, and then at any it has not met.
 *
 * @param[in,out] _turns   the choice.
 * @param[in,out] _turned  whether each link is turned round.
 */
static
void
d_internal_layout_turns_walk(
    struct dj_internal_layout_turns* _turns,
    bool*                            _turned
)
{
    const struct dj_graph_layout_part* part = _turns->part;

    for (uint32_t node = 0u; node < part->node_count; ++node)
    {
        _turns->next[node] = _turns->out.first[node];
    }

    for (uint32_t pass = 0u; pass < 3u; ++pass)
    {
        for (uint32_t node = 0u; node < part->node_count; ++node)
        {
            const bool asks     =
                ((part->flags[node] & D_GRAPH_LAYOUT_NODE_FIRST) != 0u);
            const bool free_end =
                (_turns->in.first[node] == _turns->in.first[node + 1u]);
            const bool now      = ( (pass == 2u)    ||
                                    ( (pass == 1u) &&
                                      (free_end) )  ||
                                    (asks) );

            if ( (now) &&
                 (_turns->state[node] == 0u) )
            {
                d_internal_layout_turns_from(_turns,
                                             node,
                                             _turned);
            }
        }
    }

    return;
}


//==============================================================================
// 3.  BY AN ORDER
//==============================================================================

// D_INTERNAL_LAYOUT_NOWHERE
//   constant: the place of a node that has none yet.
#define D_INTERNAL_LAYOUT_NOWHERE D_INTERNAL_GRAPH_LAYOUT_NIL

/**
 * @brief Counts a node's links for no longer, and queues the nodes that are
 *        then led to by nothing, or lead to nothing.
 *
 * @param[in,out] _turns   the choice.
 * @param[in]     _node    the node, which has a place now.
 * @param[in,out] _queued  how many are queued.
 */
static
void
d_internal_layout_turns_drop(
    struct dj_internal_layout_turns* _turns,
    uint32_t                         _node,
    uint32_t*                        _queued
)
{
    for (uint32_t at = _turns->out.first[_node];
         at < _turns->out.first[_node + 1u];
         ++at)
    {
        const uint32_t other = _turns->part->to[_turns->out.link[at]];

        _turns->led[other] -= 1u;

        if ( (_turns->led[other] == 0u) &&
             (_turns->place[other] == D_INTERNAL_LAYOUT_NOWHERE) )
        {
            _turns->queue[(*_queued)++] = other;
        }
    }

    for (uint32_t at = _turns->in.first[_node];
         at < _turns->in.first[_node + 1u];
         ++at)
    {
        const uint32_t other = _turns->part->from[_turns->in.link[at]];

        _turns->leads[other] -= 1u;

        if ( (_turns->leads[other] == 0u) &&
             (_turns->place[other] == D_INTERNAL_LAYOUT_NOWHERE) )
        {
            _turns->queue[(*_queued)++] = other;
        }
    }

    return;
}

/**
 * @brief Of the nodes with no place yet, all of them in circles or between two,
 *        the one to go first: one that asks to, or the one that leads to the
 *        most others beyond those that lead to it.
 *
 * @param[in] _turns  the choice, a node with no place in it.
 * @return the node.
 */
static
uint32_t
d_internal_layout_turns_open(
    const struct dj_internal_layout_turns* _turns
)
{
    const struct dj_graph_layout_part* part = _turns->part;
    uint32_t                           best = D_INTERNAL_LAYOUT_NOWHERE;
    int64_t                            most = 0;

    for (uint32_t node = 0u; node < part->node_count; ++node)
    {
        const bool    asks   =
            ((part->flags[node] & D_GRAPH_LAYOUT_NODE_FIRST) != 0u);
        const int64_t beyond =
            ((int64_t)_turns->leads[node] - (int64_t)_turns->led[node]) +
            ((asks) ? (int64_t)part->link_count * 2 : 0);

        if ( (_turns->place[node] == D_INTERNAL_LAYOUT_NOWHERE) &&
             ( (best == D_INTERNAL_LAYOUT_NOWHERE) ||
               (beyond > most) ) )
        {
            best = node;
            most = beyond;
        }
    }

    return best;
}

/**
 * @brief Turns round the links that run back in an order of the nodes: at its
 *        front what nothing leads to, at its end what leads to nothing, and
 *        where all that is left is in circles, the node that opens the most of
 *        them next at the front.
 *
 * @param[in,out] _turns   the choice.
 * @param[in,out] _turned  whether each link is turned round.
 */
static
void
d_internal_layout_turns_order(
    struct dj_internal_layout_turns* _turns,
    bool*                            _turned
)
{
    const struct dj_graph_layout_part* part   = _turns->part;
    uint32_t                           front  = 0u;
    uint32_t                           end    = part->node_count;
    uint32_t                           queued = 0u;
    uint32_t                           read   = 0u;

    for (uint32_t node = 0u; node < part->node_count; ++node)
    {
        _turns->place[node] = D_INTERNAL_LAYOUT_NOWHERE;
        _turns->leads[node] =
            _turns->out.first[node + 1u] - _turns->out.first[node];
        _turns->led[node]   =
            _turns->in.first[node + 1u] - _turns->in.first[node];

        if ( (_turns->leads[node] == 0u) ||
             (_turns->led[node] == 0u) )
        {
            _turns->queue[queued++] = node;
        }
    }

    while (front < end)
    {
        const uint32_t node =
            (read < queued)
            ? _turns->queue[read++]
            : d_internal_layout_turns_open(_turns);

        if (_turns->place[node] != D_INTERNAL_LAYOUT_NOWHERE)
        {
            continue;
        }

        // what leads to nothing, and is led to by something, is at the end
        if ( (_turns->leads[node] == 0u) &&
             (_turns->led[node] > 0u) )
        {
            _turns->place[node] = --end;
        }
        else
        {
            _turns->place[node] = front++;
        }

        d_internal_layout_turns_drop(_turns,
                                     node,
                                     &queued);
    }

    for (uint32_t link = 0u; link < part->link_count; ++link)
    {
        _turned[link] =
            (_turns->place[part->from[link]] > _turns->place[part->to[link]]);
    }

    return;
}

// D_INTERNAL_LAYOUT_STEPS_MOST
//   constant: how many links are followed at the most to turn others back.
#define D_INTERNAL_LAYOUT_STEPS_MOST ((size_t)1u << 25u)

/**
 * @brief Whether the links that are not turned round lead from one node to
 *        another.
 *
 * @param[in,out] _turns   the choice.
 * @param[in]     _turned  whether each link is turned round.
 * @param[in]     _link    the link whose ends they are: from where it leads to
 *                         back to where it is from.
 * @param[in]     _search  a number no search before had, above 0.
 * @param[in,out] _steps   how many links may be followed yet.
 * @return true if they do, or if it could not be found out.
 */
static
bool
d_internal_layout_turns_leads(
    struct dj_internal_layout_turns* _turns,
    const bool*                      _turned,
    uint32_t                         _link,
    uint32_t                         _search,
    size_t*                          _steps
)
{
    const uint32_t goal  = _turns->part->from[_link];
    uint32_t       depth = 1u;

    _turns->queue[0]                       = _turns->part->to[_link];
    _turns->state[_turns->part->to[_link]] = _search;

    while (depth > 0u)
    {
        const uint32_t node = _turns->queue[--depth];

        for (uint32_t at = _turns->out.first[node];
             at < _turns->out.first[node + 1u];
             ++at)
        {
            const uint32_t link  = _turns->out.link[at];
            const uint32_t other = _turns->part->to[link];

            if (*_steps == 0u)
            {
                return true;
            }

            *_steps -= 1u;

            if ( (_turned[link]) ||
                 (_turns->state[other] == _search) )
            {
                continue;
            }

            if (other == goal)
            {
                return true;
            }

            _turns->state[other]   = _search;
            _turns->queue[depth++] = other;
        }
    }

    return false;
}

/**
 * @brief Turns back each link that closes no circle with those that are not
 *        turned: an order sets some against it that are in none.
 *
 * @param[in,out] _turns   the choice.
 * @param[in,out] _turned  whether each link is turned round.
 */
static
void
d_internal_layout_turns_back(
    struct dj_internal_layout_turns* _turns,
    bool*                            _turned
)
{
    const struct dj_graph_layout_part* part   = _turns->part;
    size_t                             steps  = D_INTERNAL_LAYOUT_STEPS_MOST;
    uint32_t                           search = 0u;

    for (uint32_t node = 0u; node < part->node_count; ++node)
    {
        _turns->state[node] = 0u;
    }

    for (uint32_t link = 0u; link < part->link_count; ++link)
    {
        if (_turned[link])
        {
            search       += 1u;
            _turned[link] = d_internal_layout_turns_leads(_turns,
                                                          _turned,
                                                          link,
                                                          search,
                                                          &steps);
        }
    }

    return;
}


//==============================================================================
// 4.  THE CHOICE
//==============================================================================

/*
d_graph_internal_layout_turn
  A walk is enough where there is no circle, and it is quick. Where there are
some it may turn two links for one that is in both their circles, so an order is
tried as well, and is taken where it turns fewer.
*/
bool
d_graph_internal_layout_turn(
    struct dj_graph_layout_flow* _flow
)
{
    const struct dj_graph_layout_part* part  = _flow->part;
    struct dj_internal_layout_turns    turns;  // filled before it is read
    bool*                              other =
        D_INTERNAL_GRAPH_LAYOUT_ARRAY(part->arena,
                                      bool,
                                      (size_t)part->link_count + 1u);

    if ( (!other) ||
         (!d_internal_layout_turns_make(part,
                                        &turns)) )
    {
        return false;
    }

    d_internal_layout_turns_walk(&turns,
                                 _flow->turned);

    const uint32_t walked = d_internal_layout_turns_count(_flow->turned,
                                                          part->link_count);

    if (walked > 1u)
    {
        d_internal_layout_turns_order(&turns,
                                      other);
        d_internal_layout_turns_back(&turns,
                                     other);
    }

    const bool fewer =
        ( (walked > 1u) &&
          (d_internal_layout_turns_count(other,
                                         part->link_count) < walked) );

    for (uint32_t link = 0u; link < part->link_count; ++link)
    {
        const bool turned = (fewer) ? other[link] : _flow->turned[link];

        _flow->turned[link]  = turned;
        _flow->tail[link]    = (turned) ? part->to[link] : part->from[link];
        _flow->head[link]    = (turned) ? part->from[link] : part->to[link];
        _flow->tail_at[link] =
            (turned) ? part->to_at[link] : part->from_at[link];
        _flow->head_at[link] =
            (turned) ? part->from_at[link] : part->to_at[link];
    }

    return true;
}
