/*******************************************************************************
* djinterp [container]                                       graph_layout_rank.c
*
*   The layers of a layered layout (graph_layout_internal.h): links that close
* a cycle are turned round, and every node is given a layer after those of the
* nodes that link to it, so that the links are as short as can be in total.
*   The layers are found by network simplex, as Gansner, Koutsofios, North and
* Vo lay them out: a spanning tree of links one layer long is kept, and as
* long as cutting one of them and closing the tree elsewhere shortens the
* whole, it is done. The tree's order and its cut values are made again at
* each step, which costs a pass over the part and keeps the method short.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/graph/graph_layout_rank.c
* link(s):   https://www.graphviz.org/documentation/TSE93.pdf
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./graph_layout_layered.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/memory/arena.h"  // dj_arena
#include "./graph_layout_internal.h"  // the part, its ends
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, int32_t


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// dj_internal_layout_simplex
//   struct: a network simplex under way: links that each want to be one layer
// long or more, the layers so far, and the spanning tree of links that are
// exactly one.
struct dj_internal_layout_simplex
{
    uint32_t                    node_count;
    uint32_t                    link_count;
    const uint32_t*             tail;
    const uint32_t*             head;
    int32_t*                    rank;    // each node's layer
    struct dj_graph_layout_ends out;     // each node's links as their tail
    struct dj_graph_layout_ends in;      // and as their head
    bool*                       tree;    // whether each link is in the tree
    int32_t*                    cut;     // what cutting each tree link saves,
                                         // where it is below 0
    uint32_t*                   above;   // each node's link toward the root
    uint32_t*                   low;     // the least number in its subtree
    uint32_t*                   number;  // its number, after its subtree's
    uint32_t*                   order;   // the nodes by their numbers
    uint32_t*                   stack;
    uint32_t*                   cursor;  // how far each node's links are read
};

/**
 * @brief The links at a node, seen as one list: those it is the tail of, then
 *        those it is the head of.
 *
 * @param[in]  _simplex  the simplex.
 * @param[in]  _node     the node.
 * @param[in]  _at       the place in the list.
 * @param[out] _link     receives the link there.
 * @return true, or false past the list's end.
 */
static
bool
d_internal_layout_simplex_link(
    const struct dj_internal_layout_simplex* _simplex,
    uint32_t                                 _node,
    uint32_t                                 _at,
    uint32_t*                                _link
)
{
    const uint32_t outs =
        _simplex->out.first[_node + 1u] - _simplex->out.first[_node];
    const uint32_t ins  =
        _simplex->in.first[_node + 1u] - _simplex->in.first[_node];

    if (_at < outs)
    {
        *_link = _simplex->out.link[_simplex->out.first[_node] + _at];

        return true;
    }

    if (_at < (outs + ins))
    {
        *_link = _simplex->in.link[_simplex->in.first[_node] + (_at - outs)];

        return true;
    }

    return false;
}

/**
 * @brief How much longer than one layer a link is.
 *
 * @param[in] _simplex  the simplex.
 * @param[in] _link     the link.
 * @return the layers to spare, 0 or more.
 */
static
int32_t
d_internal_layout_simplex_slack(
    const struct dj_internal_layout_simplex* _simplex,
    uint32_t                                 _link
)
{
    return _simplex->rank[_simplex->head[_link]] -
           _simplex->rank[_simplex->tail[_link]] - 1;
}

/**
 * @brief Gives every node the least layer its links allow, and finds a
 *        spanning tree of links with no slack.
 *
 * @param[in,out] _simplex  the simplex.
 *
 * The tree grows from node 0 over links without slack; where it stops, the
 * whole of it moves by the least slack of a link that leaves it, which closes
 * that link and lets it go on.
 */
static
void
d_internal_layout_simplex_tree(
    struct dj_internal_layout_simplex* _simplex
)
{
    uint32_t* reached = _simplex->stack;
    // room for more than a bool each
    bool*    inside = (bool*)_simplex->cursor;
    uint32_t count  = 1u;
    uint32_t next   = 0u;

    for (uint32_t node = 0u; node < _simplex->node_count; ++node)
    {
        inside[node] = false;
    }

    reached[0] = 0u;
    inside[0]  = true;

    for (;;)
    {
        // grow over links without slack
        while (next < count)
        {
            const uint32_t node = reached[next++];
            uint32_t       link = 0u;

            for (uint32_t at = 0u; d_internal_layout_simplex_link(_simplex,
                                                                  node,
                                                                  at,
                                                                  &link); ++at)
            {
                const uint32_t other =
                    (_simplex->tail[link] == node)
                    ? _simplex->head[link]
                    : _simplex->tail[link];

                if ( (!inside[other]) &&
                     (d_internal_layout_simplex_slack(_simplex,
                                                      link) == 0) )
                {
                    inside[other]        = true;
                    _simplex->tree[link] = true;
                    reached[count++]     = other;
                }
            }
        }

        if (count == _simplex->node_count)
        {
            return;
        }

        uint32_t nearest = D_INTERNAL_GRAPH_LAYOUT_NIL;
        int32_t  least   = 0;

        // the link out of the tree with the least to spare
        for (uint32_t link = 0u; link < _simplex->link_count; ++link)
        {
            if (inside[_simplex->tail[link]] != inside[_simplex->head[link]])
            {
                const int32_t slack = d_internal_layout_simplex_slack(_simplex,
                                                                      link);

                if ( (nearest == D_INTERNAL_GRAPH_LAYOUT_NIL) ||
                     (slack < least) )
                {
                    nearest = link;
                    least   = slack;
                }
            }
        }

        // the tree moves up to it, and grows again from its own end
        const bool forward = inside[_simplex->tail[nearest]];

        for (uint32_t at = 0u; at < count; ++at)
        {
            _simplex->rank[reached[at]] += (forward) ? least : -least;
        }

        const uint32_t other =
            (forward) ? _simplex->head[nearest] : _simplex->tail[nearest];

        inside[other]           = true;
        _simplex->tree[nearest] = true;
        reached[count++]        = other;
    }
}

/**
 * @brief Numbers the tree's nodes, each after its subtree, and notes each
 *        node's link toward the root.
 *
 * @param[in,out] _simplex  the simplex.
 */
static
void
d_internal_layout_simplex_number(
    struct dj_internal_layout_simplex* _simplex
)
{
    uint32_t depth = 1u;
    uint32_t count = 0u;

    for (uint32_t node = 0u; node < _simplex->node_count; ++node)
    {
        _simplex->cursor[node] = 0u;
    }

    _simplex->stack[0] = 0u;
    _simplex->above[0] = D_INTERNAL_GRAPH_LAYOUT_NIL;
    _simplex->low[0]   = 0u;

    while (depth > 0u)
    {
        const uint32_t node = _simplex->stack[depth - 1u];
        uint32_t       link = 0u;

        // every link is read: the node's subtree is done
        if (!d_internal_layout_simplex_link(_simplex,
                                            node,
                                            _simplex->cursor[node],
                                            &link))
        {
            _simplex->number[node]   = count;
            _simplex->order[count++] = node;
            depth                   -= 1u;

            continue;
        }

        _simplex->cursor[node] += 1u;

        if ( (_simplex->tree[link]) &&
             (link != _simplex->above[node]) )
        {
            const uint32_t other =
                (_simplex->tail[link] == node)
                ? _simplex->head[link]
                : _simplex->tail[link];

            _simplex->above[other]   = link;
            _simplex->low[other]     = count;
            _simplex->stack[depth++] = other;
        }
    }

    return;
}

/**
 * @brief Works out what cutting each tree link would save.
 *
 * @param[in,out] _simplex  the simplex, its tree numbered.
 *
 * From the leaves up: a link's value is the links that cross the cut its way
 * less those that cross it the other way, and those of the subtree are already
 * counted in the values of the links below.
 */
static
void
d_internal_layout_simplex_cut(
    struct dj_internal_layout_simplex* _simplex
)
{
    for (uint32_t at = 0u; (at + 1u) < _simplex->node_count; ++at)
    {
        const uint32_t node    = _simplex->order[at];
        const uint32_t above   = _simplex->above[node];
        const bool     is_tail = (_simplex->tail[above] == node);
        int32_t        value   = 1;
        uint32_t       link    = 0u;

        for (uint32_t each = 0u; d_internal_layout_simplex_link(_simplex,
                                                                node,
                                                                each,
                                                                &link); ++each)
        {
            if (link == above)
            {
                continue;
            }

            const bool    same  = ((_simplex->tail[link] == node) == is_tail);
            const int32_t below =
                (_simplex->tree[link]) ? _simplex->cut[link] : 0;

            value += (same) ? (1 - below) : (below - 1);
        }

        _simplex->cut[above] = value;
    }

    return;
}

/**
 * @brief The tree link whose cutting saves the most.
 *
 * @param[in] _simplex  the simplex.
 * @return the link, or D_INTERNAL_GRAPH_LAYOUT_NIL where none saves anything:
 *         the layers are the best there are.
 */
static
uint32_t
d_internal_layout_simplex_leave(
    const struct dj_internal_layout_simplex* _simplex
)
{
    uint32_t best  = D_INTERNAL_GRAPH_LAYOUT_NIL;
    int32_t  least = 0;

    for (uint32_t link = 0u; link < _simplex->link_count; ++link)
    {
        if ( (_simplex->tree[link]) &&
             (_simplex->cut[link] < least) )
        {
            best  = link;
            least = _simplex->cut[link];
        }
    }

    return best;
}

/**
 * @brief The link that closes the tree again after one is cut: of those that
 *        cross the cut the other way, the one with the least slack.
 *
 * @param[in] _simplex  the simplex.
 * @param[in] _cut      the tree link cut.
 * @return the link, or D_INTERNAL_GRAPH_LAYOUT_NIL if none crosses.
 */
static
uint32_t
d_internal_layout_simplex_enter(
    const struct dj_internal_layout_simplex* _simplex,
    uint32_t                                 _cut
)
{
    const uint32_t tail       = _simplex->tail[_cut];
    const uint32_t head       = _simplex->head[_cut];
    const bool     tail_below = (_simplex->above[tail] == _cut);
    const uint32_t under      = (tail_below) ? tail : head;
    uint32_t       best       = D_INTERNAL_GRAPH_LAYOUT_NIL;
    int32_t        least      = 0;

    for (uint32_t link = 0u; link < _simplex->link_count; ++link)
    {
        const uint32_t from       = _simplex->number[_simplex->tail[link]];
        const uint32_t to         = _simplex->number[_simplex->head[link]];
        const bool     from_below = ( (from >= _simplex->low[under]) &&
                                      (from <= _simplex->number[under]) );
        const bool     to_below   = ( (to >= _simplex->low[under]) &&
                                      (to <= _simplex->number[under]) );

        // from the cut's head side back to its tail side
        if ( (from_below == to_below) ||
             (to_below != tail_below) )
        {
            continue;
        }

        const int32_t slack = d_internal_layout_simplex_slack(_simplex,
                                                              link);

        if ( (best == D_INTERNAL_GRAPH_LAYOUT_NIL) ||
             (slack < least) )
        {
            best  = link;
            least = slack;
        }
    }

    return best;
}

/**
 * @brief Gives each node the layer its tree link puts it in, from the root
 *        down.
 *
 * @param[in,out] _simplex  the simplex, its tree numbered.
 */
static
void
d_internal_layout_simplex_settle(
    struct dj_internal_layout_simplex* _simplex
)
{
    for (uint32_t at = _simplex->node_count - 1u; at > 0u; --at)
    {
        const uint32_t node    = _simplex->order[at - 1u];
        const uint32_t link    = _simplex->above[node];
        const bool     is_tail = (_simplex->tail[link] == node);

        _simplex->rank[node] =
            (is_tail)
            ? (_simplex->rank[_simplex->head[link]] - 1)
            : (_simplex->rank[_simplex->tail[link]] + 1);
    }

    return;
}

/**
 * @brief Gives every node the least layer its links allow.
 *
 * @param[in,out] _simplex  the simplex; its stack and cursors are used.
 *
 * Each node waits on its links from before; one that waits on none takes its
 * layer and lets go of the nodes after it.
 */
static
void
d_internal_layout_simplex_longest(
    struct dj_internal_layout_simplex* _simplex
)
{
    uint32_t* ready   = _simplex->stack;
    uint32_t* waiting = _simplex->cursor;
    uint32_t  count   = 0u;

    for (uint32_t node = 0u; node < _simplex->node_count; ++node)
    {
        waiting[node]        =
            _simplex->in.first[node + 1u] - _simplex->in.first[node];
        _simplex->rank[node] = 0;

        if (waiting[node] == 0u)
        {
            ready[count++] = node;
        }
    }

    for (uint32_t at = 0u; at < count; ++at)
    {
        const uint32_t node = ready[at];

        for (uint32_t each = _simplex->out.first[node];
             each < _simplex->out.first[node + 1u];
             ++each)
        {
            const uint32_t other = _simplex->head[_simplex->out.link[each]];
            const int32_t  after = _simplex->rank[node] + 1;

            _simplex->rank[other] =
                (after > _simplex->rank[other]) ? after : _simplex->rank[other];
            waiting[other]       -= 1u;

            if (waiting[other] == 0u)
            {
                ready[count++] = other;
            }
        }
    }

    return;
}

/**
 * @brief Allocates a simplex's arrays.
 *
 * @param[in]  _arena    where they go.
 * @param[out] _simplex  the simplex, its counts and links set.
 * @return true, or false without memory.
 */
static
bool
d_internal_layout_simplex_make(
    struct dj_arena*                   _arena,
    struct dj_internal_layout_simplex* _simplex
)
{
    const uint32_t nodes = _simplex->node_count;
    const uint32_t links = _simplex->link_count;

    _simplex->rank   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_arena,
                                                     int32_t,
                                                     nodes);
    _simplex->tree   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_arena,
                                                     bool,
                                                     links);
    _simplex->cut    = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_arena,
                                                     int32_t,
                                                     links);
    _simplex->above  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_arena,
                                                     uint32_t,
                                                     nodes);
    _simplex->low    = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_arena,
                                                     uint32_t,
                                                     nodes);
    _simplex->number = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_arena,
                                                     uint32_t,
                                                     nodes);
    _simplex->order  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_arena,
                                                     uint32_t,
                                                     nodes);
    _simplex->stack  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_arena,
                                                     uint32_t,
                                                     nodes);
    _simplex->cursor = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_arena,
                                                     uint32_t,
                                                     nodes);

    return ( (_simplex->rank != NULL)                             &&
             (_simplex->tree != NULL)                             &&
             (_simplex->cut != NULL)                              &&
             (_simplex->above != NULL)                            &&
             (_simplex->low != NULL)                              &&
             (_simplex->number != NULL)                           &&
             (_simplex->order != NULL)                            &&
             (_simplex->stack != NULL)                            &&
             (_simplex->cursor != NULL)                           &&
             (d_graph_internal_layout_ends_make(_arena,
                                                nodes,
                                                _simplex->tail,
                                                links,
                                                &_simplex->out))  &&
             (d_graph_internal_layout_ends_make(_arena,
                                                nodes,
                                                _simplex->head,
                                                links,
                                                &_simplex->in)) );
}

/**
 * @brief Moves each node whose links pull it no more one way than the other
 *        to the emptiest layer its links allow.
 *
 * @param[in]     _part     the part.
 * @param[in,out] _simplex  the simplex, its layers from 0.
 * @param[in,out] _filled   how many nodes each layer has.
 */
static
void
d_internal_layout_simplex_balance(
    const struct dj_graph_layout_part* _part,
    struct dj_internal_layout_simplex* _simplex,
    uint32_t*                          _filled
)
{
    for (uint32_t node = 0u; node < _part->node_count; ++node)
    {
        const uint32_t outs =
            _simplex->out.first[node + 1u] - _simplex->out.first[node];
        const uint32_t ins  =
            _simplex->in.first[node + 1u] - _simplex->in.first[node];
        int32_t        low  = 0;
        int32_t        high = (int32_t)_part->node_count;

        // a node with nothing on one side is drawn to the other
        if ( (outs != ins) ||
             (outs == 0u) )
        {
            continue;
        }

        for (uint32_t at = 0u; at < outs; ++at)
        {
            const uint32_t in     =
                _simplex->in.link[_simplex->in.first[node] + at];
            const uint32_t out    =
                _simplex->out.link[_simplex->out.first[node] + at];
            const int32_t  before = _simplex->rank[_simplex->tail[in]] + 1;
            const int32_t  after  = _simplex->rank[_simplex->head[out]] - 1;

            low  = (before > low) ? before : low;
            high = (after < high) ? after : high;
        }

        int32_t best = _simplex->rank[node];

        for (int32_t layer = low; layer <= high; ++layer)
        {
            best = ((_filled[layer] + 1u) < _filled[best]) ? layer : best;
        }

        _filled[_simplex->rank[node]] -= 1u;
        _filled[best]                 += 1u;
        _simplex->rank[node]           = best;
    }

    return;
}


//==============================================================================
// 2.  THE LAYERS
//==============================================================================

/**
 * @brief Walks a part depth first from a node, and turns round each link that
 *        leads back into the walk's own path.
 *
 * @param[in,out] _flow   the flow, its links as the part gives them.
 * @param[in]     _out    each node's links as their tail.
 * @param[in]     _start  where the walk starts.
 * @param[in,out] _state  each node's state: 0 not met, 1 on the path, 2 done.
 * @param[in,out] _stack  room for the path.
 * @param[in,out] _next   each node's next link to read.
 */
static
void
d_internal_layout_turn_from(
    struct dj_graph_layout_flow*       _flow,
    const struct dj_graph_layout_ends* _out,
    uint32_t                           _start,
    uint32_t*                          _state,
    uint32_t*                          _stack,
    uint32_t*                          _next
)
{
    uint32_t depth = 1u;

    _stack[0]      = _start;
    _state[_start] = 1u;

    while (depth > 0u)
    {
        const uint32_t node = _stack[depth - 1u];

        if (_next[node] == _out->first[node + 1u])
        {
            _state[node] = 2u;
            depth       -= 1u;

            continue;
        }

        const uint32_t link  = _out->link[_next[node]++];
        const uint32_t other = _flow->part->to[link];

        // back into the path: this link closes a cycle
        if (_state[other] == 1u)
        {
            _flow->turned[link] = true;
        }
        else if (_state[other] == 0u)
        {
            _state[other]   = 1u;
            _stack[depth++] = other;
        }
    }

    return;
}

/*
d_graph_internal_layout_turn
  The walk starts at the nodes no link leads to, those that ask to be first
before the rest, and then at any node not met yet.
*/
bool
d_graph_internal_layout_turn(
    struct dj_graph_layout_flow* _flow
)
{
    const struct dj_graph_layout_part* part  = _flow->part;
    struct dj_graph_layout_ends        out;  // filled before it is read
    struct dj_graph_layout_ends        in;   // filled before it is read
    uint32_t*                          state = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                                   part->arena,
                                                   uint32_t,
                                                   part->node_count);
    uint32_t*                          stack = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                                   part->arena,
                                                   uint32_t,
                                                   part->node_count);
    uint32_t*                          next  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                                   part->arena,
                                                   uint32_t,
                                                   part->node_count);

    if ( (!state)                                    ||
         (!stack)                                    ||
         (!next)                                     ||
         (!d_graph_internal_layout_ends_make(part->arena,
                                             part->node_count,
                                             part->from,
                                             part->link_count,
                                             &out))  ||
         (!d_graph_internal_layout_ends_make(part->arena,
                                             part->node_count,
                                             part->to,
                                             part->link_count,
                                             &in)) )
    {
        return false;
    }

    for (uint32_t node = 0u; node < part->node_count; ++node)
    {
        next[node] = out.first[node];
    }

    // those that ask to be first, those nothing leads to, and the rest
    for (uint32_t pass = 0u; pass < 3u; ++pass)
    {
        for (uint32_t node = 0u; node < part->node_count; ++node)
        {
            const bool asks     =
                ((part->flags[node] & D_GRAPH_LAYOUT_NODE_FIRST) != 0u);
            const bool free_end = (in.first[node] == in.first[node + 1u]);
            const bool now      = ( (pass == 2u)    ||
                                    ( (pass == 1u) &&
                                      (free_end) )  ||
                                    (asks) );

            if ( (now) &&
                 (state[node] == 0u) )
            {
                d_internal_layout_turn_from(_flow,
                                            &out,
                                            node,
                                            state,
                                            stack,
                                            next);
            }
        }
    }

    for (uint32_t link = 0u; link < part->link_count; ++link)
    {
        const bool turned = _flow->turned[link];

        _flow->tail[link]    = (turned) ? part->to[link] : part->from[link];
        _flow->head[link]    = (turned) ? part->from[link] : part->to[link];
        _flow->tail_at[link] =
            (turned) ? part->to_at[link] : part->from_at[link];
        _flow->head_at[link] =
            (turned) ? part->from_at[link] : part->to_at[link];
    }

    return true;
}

/*
d_graph_internal_layout_rank
  Every step of the simplex is a pass over the part. A step that shortens
nothing may be taken, and in theory round and round, so their number is held;
the layers are sound after any of them. The nodes that ask to be first or last
are moved once the rest are settled.
*/
bool
d_graph_internal_layout_rank(
    struct dj_graph_layout_flow* _flow
)
{
    const struct dj_graph_layout_part* part    = _flow->part;
    struct dj_internal_layout_simplex  simplex = { 0 };
    uint32_t*                          filled  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
        part->arena,
        uint32_t,
        (size_t)part->node_count + 1u);

    simplex.node_count = part->node_count;
    simplex.link_count = part->link_count;
    simplex.tail       = _flow->tail;
    simplex.head       = _flow->head;

    if ( (!filled) ||
         (!d_internal_layout_simplex_make(part->arena,
                                          &simplex)) )
    {
        return false;
    }

    d_internal_layout_simplex_longest(&simplex);
    d_internal_layout_simplex_tree(&simplex);
    d_internal_layout_simplex_number(&simplex);
    d_internal_layout_simplex_cut(&simplex);

    for (size_t step = (8u * (size_t)part->node_count) + 64u; step > 0u; --step)
    {
        const uint32_t leave = d_internal_layout_simplex_leave(&simplex);
        const uint32_t enter =
            (leave == D_INTERNAL_GRAPH_LAYOUT_NIL)
            ? leave
            : d_internal_layout_simplex_enter(
                                                                 &simplex,
                                                                 leave);

        if (enter == D_INTERNAL_GRAPH_LAYOUT_NIL)
        {
            break;
        }

        simplex.tree[leave] = false;
        simplex.tree[enter] = true;
        d_internal_layout_simplex_number(&simplex);
        d_internal_layout_simplex_settle(&simplex);
        d_internal_layout_simplex_cut(&simplex);
    }

    // from 0, then evened out
    int32_t first = simplex.rank[0];
    int32_t last  = simplex.rank[0];

    for (uint32_t node = 1u; node < part->node_count; ++node)
    {
        first = (simplex.rank[node] < first) ? simplex.rank[node] : first;
        last  = (simplex.rank[node] > last) ? simplex.rank[node] : last;
    }

    for (uint32_t node = 0u; node < part->node_count; ++node)
    {
        simplex.rank[node]         -= first;
        filled[simplex.rank[node]] += 1u;
    }

    d_internal_layout_simplex_balance(part,
                                      &simplex,
                                      filled);

    for (uint32_t node = 0u; node < part->node_count; ++node)
    {
        const bool to_first =
            ( ((part->flags[node] & D_GRAPH_LAYOUT_NODE_FIRST) != 0u) &&
              (simplex.in.first[node] == simplex.in.first[node + 1u]) );
        const bool to_last  =
            ( ((part->flags[node] & D_GRAPH_LAYOUT_NODE_LAST) != 0u) &&
              (simplex.out.first[node] == simplex.out.first[node + 1u]) );

        part->layer[node] =
            (to_first)
            ? 0u
            : (to_last)
            ? (uint32_t)(last - first)
            : (uint32_t)simplex.rank[node];
    }

    _flow->layer_count = (uint32_t)(last - first) + 1u;

    return true;
}
