/*******************************************************************************
* djinterp [render]                                               nodes2d_tidy.c
*
*   Columns by the longest way from a source, links that run back in a circle
* left out of it, and each column ordered by where its sources are in the ones
* before it; or a graph's layouts (nodes2d_tidy.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/nodes2d_tidy.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/nodes2d_tidy.h"  // its header
// std
#include <math.h>    // fmax, round
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // calloc, free, qsort
#include <string.h>  // memset
// djinterp
#include "../../../../../inc/djinterp/c/container/container_codes.h"  // d_container_code
#include "../../../../../inc/djinterp/c/container/graph/graph_layout.h"  // d_graph_layout_new
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  PLACES
//==============================================================================

// dj_internal_nodes2d_place
//   struct: a node being placed: its column, where in it, the mean place of its
// sources, by which the column is ordered, and where somebody put it.
struct dj_internal_nodes2d_place
{
    double            centre;
    uint32_t          node;
    uint32_t          column;
    uint32_t          rank;
    struct dj_point2d kept;
};

// dj_internal_nodes2d_tidy
//   struct: nodes being placed: by number, the same by column and place, where
// each column begins, and the links each node ends and begins.
struct dj_internal_nodes2d_tidy
{
    struct dj_nodes2d*                nodes;
    struct dj_internal_nodes2d_place* places;
    struct dj_internal_nodes2d_place* order;
    uint32_t*                         begins;
    uint32_t                          columns;
    uint32_t*                         in;       // each node's first link in
    uint32_t*                         in_next;  // and the next, by link
    uint32_t*                         out;      // likewise, out
    uint32_t*                         out_next;
    uint32_t*                         way;      // the nodes, each before all it
                                                // leads to, but in circles
    uint32_t*                         rank;     // where in that each is
    uint32_t*                         feeds;    // how many links end at it,
    uint32_t*                         reads;    // and begin, that still count
    uint32_t*                         marks;    // which it leads to, and which
                                                // lead to it
    uint32_t*                         stack;    // room for a walk
    uint32_t*                         room;     // where all of these are
};

/**
 * @brief Whether every node has a place, so that there is nothing to do.
 *
 * @param[in] _nodes  the nodes.
 * @return true if so.
 */
static
bool
d_internal_nodes2d_is_placed(
    const struct dj_nodes2d* _nodes
)
{
    bool done = !_nodes->how.afresh;

    for (uint32_t at = 0u; ( (done) &&
                             (at < _nodes->node_count) ); ++at)
    {
        done = _nodes->nodes[at].placed;
    }

    return ( (done) ||
             (_nodes->node_count == 0u) );
}

/**
 * @brief Makes room to place nodes in, and the chains of links that end and
 *        begin at each, in their order.
 *
 * @param[in]  _nodes  the nodes.
 * @param[out] _tidy   receives the room.
 * @return true, or false without memory.
 */
static
bool
d_internal_nodes2d_begin(
    struct dj_nodes2d*               _nodes,
    struct dj_internal_nodes2d_tidy* _tidy
)
{
    const size_t nodes = (size_t)_nodes->node_count + 1u;
    const size_t links = (size_t)_nodes->link_count + 1u;

    _tidy->nodes   = _nodes;
    _tidy->columns = 0u;
    _tidy->places  = (struct dj_internal_nodes2d_place*)calloc(
        nodes * 2u,
        sizeof(struct dj_internal_nodes2d_place));
    _tidy->room    = (uint32_t*)calloc((nodes * 9u) + (links * 2u) + 2u,
                                       sizeof(uint32_t));

    // where they are now is known before anything can go wrong
    for (uint32_t at = 0u; ( (_tidy->places) &&
                             (at < _nodes->node_count) ); ++at)
    {
        _tidy->places[at].node = at;
        _tidy->places[at].kept = _nodes->nodes[at].at;
    }

    if ( (!_tidy->places) ||
         (!_tidy->room) )
    {
        return false;
    }

    _tidy->order    = _tidy->places + nodes;
    _tidy->in       = _tidy->room;
    _tidy->out      = _tidy->in + nodes;
    _tidy->begins   = _tidy->out + nodes;
    _tidy->in_next  = _tidy->begins + nodes + 2u;
    _tidy->out_next = _tidy->in_next + links;
    _tidy->way      = _tidy->out_next + links;
    _tidy->rank     = _tidy->way + nodes;
    _tidy->feeds    = _tidy->rank + nodes;
    _tidy->reads    = _tidy->feeds + nodes;
    _tidy->marks    = _tidy->reads + nodes;
    _tidy->stack    = _tidy->marks + nodes;

    for (uint32_t at = 0u; at < _nodes->node_count; ++at)
    {
        _tidy->in[at]   = D_NODES2D_NONE;
        _tidy->out[at]  = D_NODES2D_NONE;
        _tidy->rank[at] = D_NODES2D_NONE;
    }

    for (uint32_t at = _nodes->link_count; at > 0u; --at)
    {
        const struct dj_nodes2d_link* link = &_nodes->links[at - 1u];

        _tidy->in_next[at - 1u]  = _tidy->in[link->to];
        _tidy->in[link->to]      = at - 1u;
        _tidy->out_next[at - 1u] = _tidy->out[link->from];
        _tidy->out[link->from]   = at - 1u;
    }

    return true;
}

/**
 * @brief Whether a node has sockets, and none that a link could leave.
 *
 * @param[in] _node  the node.
 * @return true if so.
 */
static
bool
d_internal_nodes2d_ends(
    const struct dj_nodes2d_node* _node
)
{
    bool ends = (_node->socket_count > 0u);

    for (uint32_t at = 0u; at < _node->socket_count; ++at)
    {
        ends = ( (ends) &&
                 (!_node->sockets[at].output) );
    }

    return ends;
}

/**
 * @brief Puts a node at its place in the order, and counts its links no longer.
 *
 * @param[in,out] _tidy  the nodes being placed.
 * @param[in]     _node  the node.
 * @param[in]     _rank  its place.
 */
static
void
d_internal_nodes2d_take(
    struct dj_internal_nodes2d_tidy* _tidy,
    uint32_t                         _node,
    uint32_t                         _rank
)
{
    const struct dj_nodes2d_link* links = _tidy->nodes->links;

    _tidy->way[_rank]  = _node;
    _tidy->rank[_node] = _rank;

    for (uint32_t link = _tidy->out[_node];
         link != D_NODES2D_NONE;
         link = _tidy->out_next[link])
    {
        _tidy->feeds[links[link].to] -= (links[link].to != _node) ? 1u : 0u;
    }

    for (uint32_t link = _tidy->in[_node];
         link != D_NODES2D_NONE;
         link = _tidy->in_next[link])
    {
        _tidy->reads[links[link].from] -= (links[link].from != _node) ? 1u : 0u;
    }

    return;
}

/**
 * @brief Marks the nodes with no place yet that a node leads to, or that lead
 *        to it, by however many links.
 *
 * @param[in,out] _tidy  the nodes being placed.
 * @param[in]     _node  the node.
 * @param[in]     _up    whether it is those that lead to it.
 * @param[in]     _mark  the bit that is added to the mark of each.
 */
static
void
d_internal_nodes2d_reach(
    struct dj_internal_nodes2d_tidy* _tidy,
    uint32_t                         _node,
    bool                             _up,
    uint32_t                         _mark
)
{
    const struct dj_nodes2d_link* links = _tidy->nodes->links;
    const uint32_t*               first = (_up) ? _tidy->in : _tidy->out;
    const uint32_t*               next  =
        (_up) ? _tidy->in_next : _tidy->out_next;
    uint32_t                      count = 1u;

    _tidy->stack[0] = _node;

    while (count > 0u)
    {
        const uint32_t here = _tidy->stack[--count];

        for (uint32_t link = first[here];
             link != D_NODES2D_NONE;
             link = next[link])
        {
            const uint32_t other = (_up) ? links[link].from : links[link].to;

            if ( (_tidy->rank[other] == D_NODES2D_NONE) &&
                 ((_tidy->marks[other] & _mark) == 0u) )
            {
                _tidy->marks[other]  |= _mark;
                _tidy->stack[count++] = other;
            }
        }
    }

    return;
}

/**
 * @brief Which node goes next where each that is left is in a circle, or after
 *        one: of a circle that nothing else feeds, the one that feeds the most
 *        beyond what feeds it.
 *
 * @param[in,out] _tidy  the nodes being placed.
 * @return the node.
 */
static
uint32_t
d_internal_nodes2d_open(
    struct dj_internal_nodes2d_tidy* _tidy
)
{
    const uint32_t count = _tidy->nodes->node_count;
    uint32_t       best  = D_NODES2D_NONE;
    uint32_t       next  = D_NODES2D_NONE;

    // from any circle to one before it, as long as there is one: 1 is after
    // the node, 2 before it, and both is in a circle with it
    do
    {
        best = next;
        next = D_NODES2D_NONE;

        if (best != D_NODES2D_NONE)
        {
            memset(_tidy->marks,
                   0,
                   (size_t)count * sizeof(uint32_t));
            d_internal_nodes2d_reach(_tidy,
                                     best,
                                     false,
                                     1u);
            d_internal_nodes2d_reach(_tidy,
                                     best,
                                     true,
                                     2u);
        }

        for (uint32_t at = 0u; at < count; ++at)
        {
            if ( (_tidy->rank[at] == D_NODES2D_NONE)  &&
                 ( (best == D_NODES2D_NONE) ||
                   (_tidy->marks[at] == 2u) )         &&
                 ( (next == D_NODES2D_NONE) ||
                   ((_tidy->reads[at] + _tidy->feeds[next]) >
                    (_tidy->reads[next] + _tidy->feeds[at])) ) )
            {
                next = at;
            }
        }
    }
    while (next != D_NODES2D_NONE);

    return best;
}

/**
 * @brief Puts the nodes in an order in which as few links as may be run back:
 *        what nothing feeds first, what feeds nothing last, and a circle
 *        opened where it feeds the most beyond what feeds it.
 *
 * @param[in,out] _tidy  the nodes being placed.
 */
static
void
d_internal_nodes2d_forward(
    struct dj_internal_nodes2d_tidy* _tidy
)
{
    const uint32_t count = _tidy->nodes->node_count;
    uint32_t       front = 0u;
    uint32_t       end   = count;

    for (uint32_t at = 0u; at < _tidy->nodes->link_count; ++at)
    {
        const struct dj_nodes2d_link* link = &_tidy->nodes->links[at];

        _tidy->feeds[link->to]   += (link->to != link->from) ? 1u : 0u;
        _tidy->reads[link->from] += (link->to != link->from) ? 1u : 0u;
    }

    while (front < end)
    {
        const uint32_t before = end - front;

        for (uint32_t at = 0u; at < count; ++at)
        {
            if (_tidy->rank[at] != D_NODES2D_NONE)
            {
                continue;
            }

            if (_tidy->feeds[at] == 0u)
            {
                d_internal_nodes2d_take(_tidy,
                                        at,
                                        front);
                front += 1u;
            }
            else if (_tidy->reads[at] == 0u)
            {
                end -= 1u;
                d_internal_nodes2d_take(_tidy,
                                        at,
                                        end);
            }
        }

        // nothing but circles is left
        if ((end - front) == before)
        {
            d_internal_nodes2d_take(_tidy,
                                    d_internal_nodes2d_open(_tidy),
                                    front);
            front += 1u;
        }
    }

    return;
}

/**
 * @brief Puts each node in the column after the last of its sources, those that
 *        feed nothing in the last, and those nothing feeds just before the
 *        first that reads them.
 *
 * @param[in,out] _tidy  the nodes being placed.
 */
static
void
d_internal_nodes2d_columns(
    struct dj_internal_nodes2d_tidy* _tidy
)
{
    const struct dj_nodes2d* nodes = _tidy->nodes;
    uint32_t                 last  = 0u;

    d_internal_nodes2d_forward(_tidy);

    for (uint32_t at = 0u; at < nodes->node_count; ++at)
    {
        const uint32_t wanted = _tidy->places[_tidy->way[at]].column + 1u;

        for (uint32_t link = _tidy->out[_tidy->way[at]];
             link != D_NODES2D_NONE;
             link = _tidy->out_next[link])
        {
            const uint32_t to = nodes->links[link].to;

            // one that runs back moves nothing
            if ( (_tidy->rank[to] > at) &&
                 (wanted > _tidy->places[to].column) )
            {
                _tidy->places[to].column = wanted;
            }
        }
    }

    for (uint32_t at = 0u; at < nodes->node_count; ++at)
    {
        last =
            (_tidy->places[at].column > last) ? _tidy->places[at].column : last;
    }

    for (uint32_t at = 0u; at < nodes->node_count; ++at)
    {
        _tidy->places[at].column =
            (d_internal_nodes2d_ends(&nodes->nodes[at]))
            ? last
            : _tidy->places[at].column;
    }

    // a source in the first column would run its link behind every node between
    for (uint32_t at = 0u; at < nodes->node_count; ++at)
    {
        uint32_t first = last + 1u;

        for (uint32_t link = _tidy->out[at];
             link != D_NODES2D_NONE;
             link = _tidy->out_next[link])
        {
            const uint32_t reader = _tidy->places[nodes->links[link].to].column;

            first = (reader < first) ? reader : first;
        }

        if ( (_tidy->in[at] == D_NODES2D_NONE)  &&
             (first <= last)                    &&
             (first > 0u) )
        {
            _tidy->places[at].column = first - 1u;
        }
    }

    _tidy->columns = last + 1u;

    return;
}

/**
 * @brief Which of two nodes of a column is above the other.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return below 0 for the first, above 0 for the second.
 */
static
int
d_internal_nodes2d_compare(
    const void* _a,
    const void* _b
)
{
    const struct dj_internal_nodes2d_place* a =
        (const struct dj_internal_nodes2d_place*)_a;
    const struct dj_internal_nodes2d_place* b =
        (const struct dj_internal_nodes2d_place*)_b;

    if (a->centre != b->centre)
    {
        return (a->centre < b->centre) ? -1 : 1;
    }

    // in the order they came, where nothing says
    return (a->rank < b->rank) ? -1 : (a->rank > b->rank) ? 1 : 0;
}

/**
 * @brief Sorts the nodes by column, each in the order they were given.
 *
 * @param[in,out] _tidy  the nodes being placed.
 */
static
void
d_internal_nodes2d_sort(
    struct dj_internal_nodes2d_tidy* _tidy
)
{
    const uint32_t count = _tidy->nodes->node_count;

    for (uint32_t at = 0u; at < count; ++at)
    {
        _tidy->begins[_tidy->places[at].column + 1u] += 1u;
    }

    for (uint32_t at = 0u; at < _tidy->columns; ++at)
    {
        _tidy->begins[at + 1u] += _tidy->begins[at];
    }

    for (uint32_t at = 0u; at < count; ++at)
    {
        struct dj_internal_nodes2d_place* place = &_tidy->places[at];

        // each column's beginning goes along as its nodes are placed
        place->rank                   = _tidy->begins[place->column];
        _tidy->begins[place->column] += 1u;
        _tidy->order[place->rank]     = *place;
    }

    for (uint32_t at = _tidy->columns; at > 0u; --at)
    {
        _tidy->begins[at] = _tidy->begins[at - 1u];
    }

    _tidy->begins[0] = 0u;

    return;
}

/**
 * @brief Orders each column after the first by the mean place of its sources in
 *        those before it, so that links cross as little as they can.
 *
 * @param[in,out] _tidy  the nodes being placed.
 */
static
void
d_internal_nodes2d_order(
    struct dj_internal_nodes2d_tidy* _tidy
)
{
    for (uint32_t column = 0u; column < _tidy->columns; ++column)
    {
        const uint32_t first = _tidy->begins[column];
        const uint32_t end   = _tidy->begins[column + 1u];

        for (uint32_t at = first; ( (column > 0u) &&
                                    (at < end) ); ++at)
        {
            struct dj_internal_nodes2d_place* place = &_tidy->order[at];
            double                            sum   = 0.0;
            uint32_t                          count = 0u;

            for (uint32_t link = _tidy->in[place->node];
                 link != D_NODES2D_NONE;
                 link = _tidy->in_next[link])
            {
                const struct dj_internal_nodes2d_place* source =
                    &_tidy->places[_tidy->nodes->links[link].from];

                if (source->column < column)
                {
                    sum   += (double)source->rank;
                    count += 1u;
                }
            }

            place->centre = (count > 0u) ? (sum / (double)count) : 1e9;
        }

        if (column > 0u)
        {
            qsort(&_tidy->order[first],
                  end - first,
                  sizeof(struct dj_internal_nodes2d_place),
                  &d_internal_nodes2d_compare);
        }

        for (uint32_t at = first; at < end; ++at)
        {
            _tidy->places[_tidy->order[at].node].rank = at - first;
        }
    }

    return;
}

/**
 * @brief Moves each node of a column level with the link into it from the
 *        nearest column, where that keeps their order and the room between
 *        them.
 *
 * @param[in,out] _tidy    the nodes being placed.
 * @param[in]     _column  the column, after the first.
 */
static
void
d_internal_nodes2d_straighten(
    struct dj_internal_nodes2d_tidy* _tidy,
    uint32_t                         _column
)
{
    struct dj_nodes2d* nodes = _tidy->nodes;
    double             least = -1e9;

    for (uint32_t at = _tidy->begins[_column];
         at < _tidy->begins[_column + 1u];
         ++at)
    {
        const uint32_t          which   = _tidy->order[at].node;
        struct dj_nodes2d_node* node    = &nodes->nodes[which];
        double                  wanted  = node->at.y;
        uint32_t                nearest = 0u;  // a column, and one

        for (uint32_t each = _tidy->in[which];
             each != D_NODES2D_NONE;
             each = _tidy->in_next[each])
        {
            const struct dj_nodes2d_link* link   = &nodes->links[each];
            const uint32_t                column =
                _tidy->places[link->from].column;

            if ( ((column + 1u) > nearest) &&
                 (column < _column) )
            {
                const struct dj_point2d from = d_nodes2d_point(
                                                   nodes,
                                                   link->from,
                                                   link->from_socket);
                const struct dj_point2d to   = d_nodes2d_point(nodes,
                                                               which,
                                                               link->to_socket);

                wanted  = node->at.y + (from.y - to.y);
                nearest = column + 1u;
            }
        }

        node->at.y = fmax(wanted,
                          least);
        least      = node->at.y + node->size.y + nodes->how.node_gap;
    }

    return;
}

/**
 * @brief Rounds a place to a grid.
 *
 * @param[in] _place  the place.
 * @param[in] _grid   how far apart its lines are; 0 for none.
 * @return it.
 */
static
double
d_internal_nodes2d_round(
    double _place,
    double _grid
)
{
    return (_grid > 0.0) ? (round(_place / _grid) * _grid) : _place;
}

/**
 * @brief Gives each node its place: columns side by side, each stacked about
 *        the middle and then straightened.
 *
 * @param[in,out] _tidy  the nodes being placed.
 */
static
void
d_internal_nodes2d_stack(
    struct dj_internal_nodes2d_tidy* _tidy
)
{
    const struct dj_nodes2d_options* how = &_tidy->nodes->how;
    double                           x   = 0.0;

    for (uint32_t column = 0u; column < _tidy->columns; ++column)
    {
        const uint32_t end    = _tidy->begins[column + 1u];
        double         widest = 0.0;
        double         total  = 0.0;

        for (uint32_t at = _tidy->begins[column]; at < end; ++at)
        {
            struct dj_nodes2d_node* node =
                &_tidy->nodes->nodes[_tidy->order[at].node];

            node->at.x = d_internal_nodes2d_round(x,
                                                  how->grid);
            widest     = fmax(widest,
                              node->size.x);
            total     += node->size.y + how->node_gap;
        }

        x += widest + how->column_gap;

        double y = -total / 2.0;

        for (uint32_t at = _tidy->begins[column]; at < end; ++at)
        {
            struct dj_nodes2d_node* node =
                &_tidy->nodes->nodes[_tidy->order[at].node];

            node->at.y = y;
            y         += node->size.y + how->node_gap;
        }

        if (column > 0u)
        {
            d_internal_nodes2d_straighten(_tidy,
                                          column);
        }
    }

    return;
}

/**
 * @brief Puts back the nodes that had a place, rounds the places of the rest,
 *        and frees the room.
 *
 * @param[in,out] _tidy   the nodes being placed.
 * @param[in]     _grid   what places are rounded to.
 * @param[in]     _whole  whether they have places; where they were, if not.
 */
static
void
d_internal_nodes2d_settle(
    struct dj_internal_nodes2d_tidy* _tidy,
    double                           _grid,
    bool                             _whole
)
{
    struct dj_nodes2d* nodes = _tidy->nodes;

    for (uint32_t at = 0u; ( (_tidy->places) &&
                             (at < nodes->node_count) ); ++at)
    {
        struct dj_nodes2d_node* node = &nodes->nodes[at];

        if ( ( (node->placed) &&
               (!nodes->how.afresh) ) ||
             (!_whole) )
        {
            node->at = _tidy->places[at].kept;
        }
        else
        {
            node->at.y = d_internal_nodes2d_round(node->at.y,
                                                  _grid);
        }
    }

    free(_tidy->places);
    free(_tidy->room);

    return;
}

/*
d_nodes2d_tidy
  Links, columns, their order and places, and then what was placed is put
back.
*/
bool
d_nodes2d_tidy(
    struct dj_nodes2d* _nodes
)
{
    struct dj_internal_nodes2d_tidy tidy;  // filled before it is read

    if (d_internal_nodes2d_is_placed(_nodes))
    {
        return true;
    }

    const bool whole = d_internal_nodes2d_begin(_nodes,
                                                &tidy);

    if (whole)
    {
        d_internal_nodes2d_columns(&tidy);
        d_internal_nodes2d_sort(&tidy);
        d_internal_nodes2d_order(&tidy);
        d_internal_nodes2d_stack(&tidy);
    }

    d_internal_nodes2d_settle(&tidy,
                              _nodes->how.grid,
                              whole);

    return whole;
}

/**
 * @brief Fills what a layout is given: how large each node is, and where on its
 *        side each link is.
 *
 * @param[in]  _nodes  the nodes.
 * @param[out] _boxes  a box for each node.
 * @param[out] _links  a link for each.
 */
static
void
d_internal_nodes2d_fill(
    const struct dj_nodes2d*     _nodes,
    struct dj_graph_layout_node* _boxes,
    struct dj_graph_layout_link* _links
)
{
    for (uint32_t at = 0u; at < _nodes->node_count; ++at)
    {
        _boxes[at].width  = _nodes->nodes[at].size.x;
        _boxes[at].height = _nodes->nodes[at].size.y;
    }

    // from the middle of the side
    for (uint32_t at = 0u; at < _nodes->link_count; ++at)
    {
        const struct dj_nodes2d_link* link = &_nodes->links[at];
        const struct dj_nodes2d_node* from = &_nodes->nodes[link->from];
        const struct dj_nodes2d_node* to   = &_nodes->nodes[link->to];

        _links[at].from    = link->from;
        _links[at].to      = link->to;
        _links[at].from_at =
            d_nodes2d_point(_nodes,
                            link->from,
                            link->from_socket).y -
            (from->at.y + (from->size.y / 2.0));
        _links[at].to_at   =
            d_nodes2d_point(_nodes,
                            link->to,
                            link->to_socket).y -
            (to->at.y + (to->size.y / 2.0));
    }

    return;
}

/*
d_nodes2d_arrange
  The nodes and their sockets given to the layout, and its places taken.
*/
bool
d_nodes2d_arrange(
    struct dj_nodes2d*                    _nodes,
    const struct dj_graph_layout_options* _options
)
{
    struct dj_internal_nodes2d_tidy tidy;  // filled before it is read
    struct dj_graph_layout*         layout = NULL;

    if (d_internal_nodes2d_is_placed(_nodes))
    {
        return true;
    }

    struct dj_graph_layout_node* boxes = (struct dj_graph_layout_node*)calloc(
        (size_t)_nodes->node_count + 1u,
        sizeof(struct dj_graph_layout_node));
    struct dj_graph_layout_link* links = (struct dj_graph_layout_link*)calloc(
        (size_t)_nodes->link_count + 1u,
        sizeof(struct dj_graph_layout_link));
    bool                         whole = ( (d_internal_nodes2d_begin(_nodes,
                                                                     &tidy))  &&
                                           (boxes != NULL)                    &&
                                           (links != NULL) );

    if (whole)
    {
        d_internal_nodes2d_fill(_nodes,
                                boxes,
                                links);
        whole = (d_container_code(
                     d_graph_layout_new(boxes,
                                        _nodes->node_count,
                                        links,
                                        _nodes->link_count,
                                        _options,
                                        &layout)) == D_CONTAINER_STATUS_OK);
    }

    for (uint32_t at = 0u; ( (whole) &&
                             (at < _nodes->node_count) ); ++at)
    {
        const struct dj_graph_layout_point middle = d_graph_layout_position(
                                                        layout,
                                                        at);
        struct dj_nodes2d_node*            node   = &_nodes->nodes[at];

        node->at.x = middle.x - (node->size.x / 2.0);
        node->at.y = middle.y - (node->size.y / 2.0);
    }

    d_internal_nodes2d_settle(&tidy,
                              1.0,
                              whole);
    d_graph_layout_free(layout);
    free(boxes);
    free(links);

    return whole;
}
