/*******************************************************************************
* djinterp [container]                                            graph_layout.c
*
*   The front of graph_layout.h: it checks the input, finds the parts that
* links hold together, has each laid out by the kind asked for
* (graph_layout_internal.h), packs the parts in rows, puts corners on the
* grid, and turns along and across into x and y.
*   A grid needs no links and no parts, and is laid out here.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/graph/graph_layout.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/graph/graph_layout.h"  // corresponding header
// std
#include <math.h>     // ceil, isfinite, round, sqrt
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // calloc, malloc, realloc, free
#include <string.h>   // memcpy
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_mul
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/memory/arena.h"  // dj_arena
#include "../../../../../inc/djinterp/c/container/container_codes.h"  // codes
#include "../../../../../inc/djinterp/c/container/graph/graph.h"  // dj_graph
#include "./graph_layout_internal.h"  // the parts, the layouts
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// dj_graph_layout
//   struct: the answer, by the caller's numbers: each node's place and layer,
// and each link's bends, as a run of the points.
struct dj_graph_layout
{
    size_t                        node_count;
    size_t                        link_count;
    struct dj_graph_layout_point* at;           // each node's middle
    uint32_t*                     layer;
    uint32_t*                     route_first;  // each link's first point
    uint32_t*                     route_count;  // and how many
    struct dj_graph_layout_point* points;
    size_t                        point_count;
    size_t                        point_capacity;
    uint32_t                      layer_count;
    size_t                        crossings;
    struct dj_graph_layout_point  extent;
};

// dj_graph_layout_fn
//   type: lays out one part; false without memory.
typedef bool (*dj_graph_layout_fn)(struct dj_graph_layout_part* _part);

// dj_graph_layout_work
//   struct: what a layout is made with: the input, the arena its work comes
// from, and which part each node and link is in.
struct dj_graph_layout_work
{
    const struct dj_graph_layout_node*    nodes;
    const struct dj_graph_layout_link*    links;
    uint32_t                              node_count;
    uint32_t                              link_count;
    const struct dj_graph_layout_options* options;
    struct dj_arena*                      arena;
    struct dj_graph_layout*               layout;
    uint32_t                              part_count;
    uint32_t*                             part_of;     // each node's part
    uint32_t*                             node_first;  // each part's nodes,
    uint32_t*                             node_order;  // listed part by part
    uint32_t*                             link_first;  // and its links, loops
    uint32_t*                             link_order;  // left out
    uint32_t*                             local;       // each node's number in
                                                       // its part
    struct dj_graph_layout_point*         size;        // each part's box
};

/**
 * @brief Whether a length can be laid out with: finite, and not negative.
 *
 * @param[in] _length  the length.
 * @return true if it can.
 */
static
bool
d_internal_graph_layout_is_length(
    double _length
)
{
    return ( (isfinite(_length)) &&
             (_length >= 0.0) );
}

/**
 * @brief A node's size along or across, as a layout takes it.
 *
 * @param[in] _size  the size given.
 * @return the size; 0 for one that is negative or not a finite number.
 */
static
double
d_internal_graph_layout_size(
    double _size
)
{
    return (d_internal_graph_layout_is_length(_size)) ? _size : 0.0;
}

/**
 * @brief Whether a node is there: a number may be no node's.
 *
 * @param[in] _node  the node.
 * @return true if it is.
 */
static
bool
d_internal_graph_layout_is_there(
    const struct dj_graph_layout_node* _node
)
{
    return ((_node->flags & D_GRAPH_LAYOUT_NODE_ABSENT) == 0u);
}

/**
 * @brief Whether a layout runs across the page, so that along is x.
 *
 * @param[in] _options  the options.
 * @return true for the right and the left, and for the kinds that have no
 *         direction.
 */
static
bool
d_internal_graph_layout_is_level(
    const struct dj_graph_layout_options* _options
)
{
    const bool directed = ( (_options->kind == D_GRAPH_LAYOUT_LAYERED) ||
                            (_options->kind == D_GRAPH_LAYOUT_TREE) );

    return ( (!directed)                                    ||
             (_options->direction == D_GRAPH_LAYOUT_RIGHT)  ||
             (_options->direction == D_GRAPH_LAYOUT_LEFT) );
}

/**
 * @brief Whether a layout runs backward along its axis: to the left, or up.
 *
 * @param[in] _options  the options.
 * @return true if it does.
 */
static
bool
d_internal_graph_layout_is_backward(
    const struct dj_graph_layout_options* _options
)
{
    return ( ( (_options->kind == D_GRAPH_LAYOUT_LAYERED) ||
               (_options->kind == D_GRAPH_LAYOUT_TREE) ) &&
             ( (_options->direction == D_GRAPH_LAYOUT_LEFT) ||
               (_options->direction == D_GRAPH_LAYOUT_UP) ) );
}

/**
 * @brief Checks options.
 *
 * @param[in] _options  the options.
 * @return true if every field is one the layouts take.
 */
static
bool
d_internal_graph_layout_options_check(
    const struct dj_graph_layout_options* _options
)
{
    // the enumerations, then every length
    if ( ((int)_options->kind < 0)                                     ||
         ((int)_options->kind >= D_GRAPH_LAYOUT_KIND_COUNT)            ||
         ((int)_options->direction < 0)                                ||
         ((int)_options->direction >= D_GRAPH_LAYOUT_DIRECTION_COUNT)  ||
         ((_options->flags & ~D_GRAPH_LAYOUT_FLAG_MASK) != 0u) )
    {
        return false;
    }

    return ( (d_internal_graph_layout_is_length(_options->gap))        &&
             (d_internal_graph_layout_is_length(_options->layer_gap))  &&
             (d_internal_graph_layout_is_length(_options->link_gap))   &&
             (d_internal_graph_layout_is_length(_options->part_gap))   &&
             (d_internal_graph_layout_is_length(_options->grid))       &&
             (d_internal_graph_layout_is_length(_options->aspect))     &&
             (_options->align >= 0.0)                                  &&
             (_options->align <= 1.0) );
}

/**
 * @brief The first node of the part a node is in, as far as is known: a
 *        union-find's root, its paths halved on the way.
 *
 * @param[in,out] _above  each node's nearer one, itself for a root.
 * @param[in]     _node   the node.
 * @return the root.
 */
static
uint32_t
d_internal_graph_layout_root(
    uint32_t* _above,
    uint32_t  _node
)
{
    while (_above[_node] != _node)
    {
        _above[_node] = _above[_above[_node]];
        _node         = _above[_node];
    }

    return _node;
}

/**
 * @brief Finds the parts links hold together, and numbers them.
 *
 * @param[in,out] _work  the work; receives each node's part, and their count.
 * @return true, or false without memory.
 *
 * A part's number is its first node's place among the parts' first nodes: the
 * union always keeps the lower root.
 */
static
bool
d_internal_graph_layout_parts(
    struct dj_graph_layout_work* _work
)
{
    uint32_t* above = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_work->arena,
                                                    uint32_t,
                                                    _work->node_count);

    _work->part_of = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_work->arena,
                                                   uint32_t,
                                                   _work->node_count);

    if ( (!above) ||
         (!_work->part_of) )
    {
        return false;
    }

    // every node its own part, until a link joins two
    for (uint32_t node = 0u; node < _work->node_count; ++node)
    {
        above[node] = node;
    }

    for (uint32_t link = 0u; link < _work->link_count; ++link)
    {
        if (_work->links[link].from == D_GRAPH_LAYOUT_NO_LINK)
        {
            continue;
        }

        const uint32_t a =
            d_internal_graph_layout_root(above,
                                         _work->links[link].from);
        const uint32_t b = d_internal_graph_layout_root(above,
                                                        _work->links[link].to);

        above[(a > b) ? a : b] = (a > b) ? b : a;
    }

    // a root comes before every other node of its part, so is numbered first
    for (uint32_t node = 0u; node < _work->node_count; ++node)
    {
        // a number no node has is in no part
        if (!d_internal_graph_layout_is_there(&_work->nodes[node]))
        {
            _work->part_of[node] = D_INTERNAL_GRAPH_LAYOUT_NIL;

            continue;
        }

        const uint32_t root = d_internal_graph_layout_root(above,
                                                           node);

        _work->part_of[node] =
            (root == node) ? _work->part_count++ : _work->part_of[root];
    }

    return true;
}

/**
 * @brief Lists things by the part each is in.
 *
 * @param[in]     _part_of  each thing's part; D_INTERNAL_GRAPH_LAYOUT_NIL for
 *                          one that is in none.
 * @param[in]     _count    the things.
 * @param[in]     _parts    the parts.
 * @param[in,out] _first    room for two more than the parts, zeroed; receives
 *                          where each part's list starts, and one past the
 *                          last's.
 * @param[out]    _order    receives the things, listed part by part, in order.
 *
 * Counted two places on, summed, then filled one place on: each list's start
 * is where the filling of the one before it ends.
 */
static
void
d_internal_graph_layout_list(
    const uint32_t* _part_of,
    uint32_t        _count,
    uint32_t        _parts,
    uint32_t*       _first,
    uint32_t*       _order
)
{
    for (uint32_t at = 0u; at < _count; ++at)
    {
        if (_part_of[at] != D_INTERNAL_GRAPH_LAYOUT_NIL)
        {
            _first[_part_of[at] + 2u] += 1u;
        }
    }

    for (uint32_t part = 2u; part < (_parts + 2u); ++part)
    {
        _first[part] += _first[part - 1u];
    }

    for (uint32_t at = 0u; at < _count; ++at)
    {
        if (_part_of[at] != D_INTERNAL_GRAPH_LAYOUT_NIL)
        {
            _order[_first[_part_of[at] + 1u]++] = at;
        }
    }

    return;
}

/**
 * @brief Finds the parts, and lists nodes and links part by part, in the order
 *        the caller gave them.
 *
 * @param[in,out] _work  the work; receives the lists.
 * @return true, or false without memory.
 */
static
bool
d_internal_graph_layout_split(
    struct dj_graph_layout_work* _work
)
{
    if (!d_internal_graph_layout_parts(_work))
    {
        return false;
    }

    const size_t firsts    = (size_t)_work->part_count + 2u;
    uint32_t*    link_part = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_work->arena,
                                                           uint32_t,
                                                           _work->link_count);

    _work->local      = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_work->arena,
                                                      uint32_t,
                                                      _work->node_count);
    _work->node_order = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_work->arena,
                                                      uint32_t,
                                                      _work->node_count);
    _work->link_order = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_work->arena,
                                                      uint32_t,
                                                      _work->link_count);
    _work->node_first = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_work->arena,
                                                      uint32_t,
                                                      firsts);
    _work->link_first = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_work->arena,
                                                      uint32_t,
                                                      firsts);
    _work->size       = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                            _work->arena,
                            struct dj_graph_layout_point,
                            _work->part_count);

    if ( (!link_part)          ||
         (!_work->local)       ||
         (!_work->node_order)  ||
         (!_work->link_order)  ||
         (!_work->node_first)  ||
         (!_work->link_first)  ||
         (!_work->size) )
    {
        return false;
    }

    // a loop holds nothing together, and is in no part's list, nor is a
    // number no link has
    for (uint32_t link = 0u; link < _work->link_count; ++link)
    {
        const uint32_t from  = _work->links[link].from;
        const bool     holds = ( (from != D_GRAPH_LAYOUT_NO_LINK) &&
                                 (from != _work->links[link].to) );

        link_part[link] =
            (holds) ? _work->part_of[from] : D_INTERNAL_GRAPH_LAYOUT_NIL;
    }

    d_internal_graph_layout_list(_work->part_of,
                                 _work->node_count,
                                 _work->part_count,
                                 _work->node_first,
                                 _work->node_order);
    d_internal_graph_layout_list(link_part,
                                 _work->link_count,
                                 _work->part_count,
                                 _work->link_first,
                                 _work->link_order);

    // a node's number in its part is its place in its part's list
    for (uint32_t at = 0u; at < _work->node_first[_work->part_count]; ++at)
    {
        const uint32_t node = _work->node_order[at];

        _work->local[node] = at - _work->node_first[_work->part_of[node]];
    }

    return true;
}

/**
 * @brief Makes a part's input arrays, and its answers, zeroed.
 *
 * @param[in]  _work  the work.
 * @param[in]  _at    the part's number.
 * @param[out] _part  receives the part.
 * @return true, or false without memory.
 */
static
bool
d_internal_graph_layout_part_make(
    const struct dj_graph_layout_work* _work,
    uint32_t                           _at,
    struct dj_graph_layout_part*       _part
)
{
    const uint32_t* order   = _work->node_order + _work->node_first[_at];
    const uint32_t* links   = _work->link_order + _work->link_first[_at];
    const uint32_t  nodes   =
        _work->node_first[_at + 1u] - _work->node_first[_at];
    const uint32_t  count   =
        _work->link_first[_at + 1u] - _work->link_first[_at];
    const bool      level   = d_internal_graph_layout_is_level(_work->options);
    double*         depth   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_work->arena,
                                                            double,
                                                            nodes);
    double*         breadth = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_work->arena,
                                                            double,
                                                            nodes);
    unsigned int*   flags   = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_work->arena,
                                                            unsigned int,
                                                            nodes);
    uint32_t*       ends    = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_work->arena,
                                                            uint32_t,
                                                            2u * (size_t)count);
    double*         ats     = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_work->arena,
                                                            double,
                                                            2u * (size_t)count);

    _part->arena      = _work->arena;
    _part->options    = _work->options;
    _part->node_count = nodes;
    _part->link_count = count;
    _part->crossings  = 0u;
    _part->bend_first = NULL;
    _part->bends      = NULL;
    _part->along      = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_work->arena,
                                                      double,
                                                      nodes);
    _part->across     = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_work->arena,
                                                      double,
                                                      nodes);
    _part->layer      = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_work->arena,
                                                      uint32_t,
                                                      nodes);

    if ( (!depth)          ||
         (!breadth)        ||
         (!flags)          ||
         (!ends)           ||
         (!ats)            ||
         (!_part->along)   ||
         (!_part->across)  ||
         (!_part->layer) )
    {
        return false;
    }

    for (uint32_t node = 0u; node < nodes; ++node)
    {
        const struct dj_graph_layout_node* given  = &_work->nodes[order[node]];
        const double                       width  =
            d_internal_graph_layout_size(given->width);
        const double                       height =
            d_internal_graph_layout_size(given->height);

        depth[node]   = (level) ? width : height;
        breadth[node] = (level) ? height : width;
        flags[node]   = given->flags;
    }

    for (uint32_t link = 0u; link < count; ++link)
    {
        const struct dj_graph_layout_link* given = &_work->links[links[link]];

        ends[link]         = _work->local[given->from];
        ends[count + link] = _work->local[given->to];
        ats[link]          = (isfinite(given->from_at)) ? given->from_at : 0.0;
        ats[count + link]  = (isfinite(given->to_at)) ? given->to_at : 0.0;
    }

    _part->depth   = depth;
    _part->breadth = breadth;
    _part->flags   = flags;
    _part->from    = ends;
    _part->to      = ends + count;
    _part->from_at = ats;
    _part->to_at   = ats + count;

    return true;
}

/**
 * @brief Room for more points in a layout.
 *
 * @param[in,out] _layout  the layout.
 * @param[in]     _more    how many more.
 * @return true, or false without memory, or where a point's number would pass
 *         32 bits.
 */
static
bool
d_internal_graph_layout_room(
    struct dj_graph_layout* _layout,
    size_t                  _more
)
{
    const size_t wanted   = _layout->point_count + _more;
    size_t       capacity =
        (_layout->point_capacity > 0u) ? _layout->point_capacity : 64u;
    size_t       bytes;  // filled before it is read

    if (wanted <= _layout->point_capacity)
    {
        return true;
    }

    while (capacity < wanted)
    {
        capacity *= 2u;
    }

    if ( (capacity >= (size_t)D_INTERNAL_GRAPH_LAYOUT_NIL) ||
         (d_ckd_mul(&bytes,
                    capacity,
                    sizeof(*_layout->points))) )
    {
        return false;
    }

    struct dj_graph_layout_point* points =
        (struct dj_graph_layout_point*)realloc(_layout->points,
                                               bytes);

    if (!points)
    {
        return false;
    }

    _layout->points         = points;
    _layout->point_capacity = capacity;

    return true;
}

/**
 * @brief Keeps a part's answer in the layout, its box's corner at (0, 0).
 *
 * @param[in,out] _work  the work.
 * @param[in]     _at    the part's number; its box's size is kept.
 * @param[in]     _part  the part, laid out.
 * @return true, or false without memory.
 *
 * Places stay along and across until d_internal_graph_layout_finish. A bend is
 * inside the box, so a link that runs round its nodes is given room.
 */
static
bool
d_internal_graph_layout_keep(
    struct dj_graph_layout_work*       _work,
    uint32_t                           _at,
    const struct dj_graph_layout_part* _part
)
{
    struct dj_graph_layout*      layout = _work->layout;
    const uint32_t*              order  =
        _work->node_order + _work->node_first[_at];
    const uint32_t*              links  =
        _work->link_order + _work->link_first[_at];
    const uint32_t               bends  =
        (_part->bend_first) ? _part->bend_first[_part->link_count] : 0u;
    struct dj_graph_layout_point low    = { HUGE_VAL, HUGE_VAL };
    struct dj_graph_layout_point high   = { -HUGE_VAL, -HUGE_VAL };

    if (!d_internal_graph_layout_room(layout,
                                      bends))
    {
        return false;
    }

    // the box round every node and every bend
    for (uint32_t node = 0u; node < _part->node_count; ++node)
    {
        const double depth   = _part->depth[node] / 2.0;
        const double breadth = _part->breadth[node] / 2.0;

        low.x  = fmin(low.x,
                      _part->along[node] - depth);
        low.y  = fmin(low.y,
                      _part->across[node] - breadth);
        high.x = fmax(high.x,
                      _part->along[node] + depth);
        high.y = fmax(high.y,
                      _part->across[node] + breadth);
    }

    for (uint32_t bend = 0u; bend < bends; ++bend)
    {
        low.y  = fmin(low.y,
                      _part->bends[bend].y);
        high.y = fmax(high.y,
                      _part->bends[bend].y);
    }

    for (uint32_t node = 0u; node < _part->node_count; ++node)
    {
        layout->at[order[node]].x  = _part->along[node] - low.x;
        layout->at[order[node]].y  = _part->across[node] - low.y;
        layout->layer[order[node]] = _part->layer[node];

        if (_part->layer[node] >= layout->layer_count)
        {
            layout->layer_count = _part->layer[node] + 1u;
        }
    }

    for (uint32_t link = 0u; ( (bends > 0u) &&
                               (link < _part->link_count) ); ++link)
    {
        layout->route_first[links[link]] =
            (uint32_t)layout->point_count + _part->bend_first[link];
        layout->route_count[links[link]] =
            _part->bend_first[link + 1u] - _part->bend_first[link];
    }

    for (uint32_t bend = 0u; bend < bends; ++bend)
    {
        struct dj_graph_layout_point* point =
            &layout->points[layout->point_count + bend];

        point->x = _part->bends[bend].x - low.x;
        point->y = _part->bends[bend].y - low.y;
    }

    layout->point_count += bends;
    layout->crossings   += _part->crossings;
    _work->size[_at].x   = high.x - low.x;
    _work->size[_at].y   = high.y - low.y;

    return true;
}

/**
 * @brief Packs the parts in rows, in order, and moves each to its place.
 *
 * @param[in,out] _work  the work, every part's box known.
 *
 * A row runs along; it ends where the next part would make it longer than
 * both the widest part and the length that gives the whole the shape asked
 * for.
 */
static
void
d_internal_graph_layout_pack(
    struct dj_graph_layout_work* _work
)
{
    struct dj_graph_layout*      layout  = _work->layout;
    const double                 gap     = _work->options->part_gap;
    const bool                   level   =
        d_internal_graph_layout_is_level(_work->options);
    const double                 aspect  =
        (_work->options->aspect > 0.0) ? _work->options->aspect : 1.0;
    double                       area    = 0.0;
    double                       widest  = 0.0;
    struct dj_graph_layout_point pen     = { 0.0, 0.0 };
    double                       deepest = 0.0;

    // the area with its gaps says how long a row should be
    for (uint32_t part = 0u; part < _work->part_count; ++part)
    {
        area  += (_work->size[part].x + gap) * (_work->size[part].y + gap);
        widest = fmax(widest,
                      _work->size[part].x);
    }

    widest = fmax(widest,
                  sqrt(area * ((level) ? aspect : (1.0 / aspect))) - gap);

    for (uint32_t part = 0u; part < _work->part_count; ++part)
    {
        const struct dj_graph_layout_point size = _work->size[part];

        // the next row
        if ( (pen.x > 0.0) &&
             ((pen.x + size.x) > (widest * (1.0 + 1e-9))) )
        {
            pen.x   = 0.0;
            pen.y  += deepest + gap;
            deepest = 0.0;
        }

        // the box itself moves its nodes and, through its links, their bends
        for (uint32_t at = _work->node_first[part];
             at < _work->node_first[part + 1u];
             ++at)
        {
            layout->at[_work->node_order[at]].x += pen.x;
            layout->at[_work->node_order[at]].y += pen.y;
        }

        for (uint32_t at = _work->link_first[part];
             at < _work->link_first[part + 1u];
             ++at)
        {
            const uint32_t link = _work->link_order[at];

            for (uint32_t bend = 0u; bend < layout->route_count[link]; ++bend)
            {
                layout->points[layout->route_first[link] + bend].x += pen.x;
                layout->points[layout->route_first[link] + bend].y += pen.y;
            }
        }

        pen.x  += size.x + gap;
        deepest = fmax(deepest,
                       size.y);
    }

    return;
}

/**
 * @brief How many columns bring a grid nearest the shape asked for.
 *
 * @param[in]  _work   the work.
 * @param[out] _count  receives how many nodes there are.
 * @return the columns, at least 1.
 *
 * Every cell is taken as large as the mean node with its gap; points with no
 * gap make a square.
 */
static
uint32_t
d_internal_graph_layout_columns(
    const struct dj_graph_layout_work* _work,
    uint32_t*                          _count
)
{
    const double gap    = _work->options->gap;
    const double aspect =
        (_work->options->aspect > 0.0) ? _work->options->aspect : 1.0;
    double       width  = 0.0;
    double       height = 0.0;

    *_count = 0u;

    for (uint32_t node = 0u; node < _work->node_count; ++node)
    {
        if (d_internal_graph_layout_is_there(&_work->nodes[node]))
        {
            width   +=
                d_internal_graph_layout_size(_work->nodes[node].width) + gap;
            height  +=
                d_internal_graph_layout_size(_work->nodes[node].height) + gap;
            *_count += 1u;
        }
    }

    const double shape = ( (width > 0.0) &&
                           (height > 0.0) ) ? (height / width) : 1.0;
    const double ideal = fmin((double)*_count,
                              round(sqrt((double)*_count * aspect * shape)));

    return (ideal < 1.0) ? 1u : (uint32_t)ideal;
}

/**
 * @brief Lays nodes out in rows, in the caller's order.
 *
 * @param[in,out] _work  the work.
 * @return true, or false without memory.
 *
 * Every column is as wide as its widest node, and every row as high as its
 * highest.
 */
static
bool
d_internal_graph_layout_grid(
    struct dj_graph_layout_work* _work
)
{
    struct dj_graph_layout* layout  = _work->layout;
    const double            gap     = _work->options->gap;
    uint32_t                count   = 0u;
    const uint32_t          columns = d_internal_graph_layout_columns(_work,
                                                                      &count);
    const uint32_t          rows    = (count + columns - 1u) / columns;
    double*                 across  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                          _work->arena,
                                          double,
                                          (size_t)columns + 1u);
    double*                 down    = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                          _work->arena,
                                          double,
                                          (size_t)rows + 1u);
    uint32_t*               cell    = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                          _work->arena,
                                          uint32_t,
                                          _work->node_count);

    if ( (!across)  ||
         (!down)    ||
         (!cell) )
    {
        return false;
    }

    // each column's and row's size, kept one place on, then summed
    count = 0u;

    for (uint32_t node = 0u; node < _work->node_count; ++node)
    {
        if (d_internal_graph_layout_is_there(&_work->nodes[node]))
        {
            double* column = &across[(count % columns) + 1u];
            double* row    = &down[(count / columns) + 1u];

            cell[node] = count++;
            *column    = fmax(
                *column,
                d_internal_graph_layout_size(_work->nodes[node].width));
            *row       = fmax(
                *row,
                d_internal_graph_layout_size(_work->nodes[node].height));
        }
    }

    for (uint32_t column = 1u; column <= columns; ++column)
    {
        across[column] += across[column - 1u] + gap;
    }

    for (uint32_t row = 1u; row <= rows; ++row)
    {
        down[row] += down[row - 1u] + gap;
    }

    for (uint32_t node = 0u; node < _work->node_count; ++node)
    {
        const uint32_t column = cell[node] % columns;
        const uint32_t row    = cell[node] / columns;

        if (d_internal_graph_layout_is_there(&_work->nodes[node]))
        {
            layout->at[node].x  =
                (across[column] + across[column + 1u] - gap) / 2.0;
            layout->at[node].y  = (down[row] + down[row + 1u] - gap) / 2.0;
            layout->layer[node] = row;
        }
    }

    layout->layer_count = rows;

    return true;
}

/**
 * @brief Turns along and across into x and y, puts corners on the grid, and
 *        moves the whole so that its corner is at (0, 0).
 *
 * @param[in,out] _work  the work, every node placed.
 */
static
void
d_internal_graph_layout_finish(
    struct dj_graph_layout_work* _work
)
{
    struct dj_graph_layout*      layout = _work->layout;
    const bool                   level  =
        d_internal_graph_layout_is_level(_work->options);
    const double                 sign   =
        (d_internal_graph_layout_is_backward(_work->options)) ? -1.0 : 1.0;
    const double                 grid   = _work->options->grid;
    struct dj_graph_layout_point low    = { HUGE_VAL, HUGE_VAL };
    struct dj_graph_layout_point high   = { -HUGE_VAL, -HUGE_VAL };

    for (uint32_t node = 0u; node < _work->node_count; ++node)
    {
        const double                       width  =
            d_internal_graph_layout_size(_work->nodes[node].width) / 2.0;
        const double                       height =
            d_internal_graph_layout_size(_work->nodes[node].height) / 2.0;
        const struct dj_graph_layout_point was    = layout->at[node];
        struct dj_graph_layout_point*      at     = &layout->at[node];

        if (!d_internal_graph_layout_is_there(&_work->nodes[node]))
        {
            continue;
        }

        at->x = (level) ? (sign * was.x) : was.y;
        at->y = (level) ? was.y : (sign * was.x);

        // the corner goes on the grid, and the middle with it
        if (grid > 0.0)
        {
            at->x = (round((at->x - width) / grid) * grid) + width;
            at->y = (round((at->y - height) / grid) * grid) + height;
        }

        low.x  = fmin(low.x,
                      at->x - width);
        low.y  = fmin(low.y,
                      at->y - height);
        high.x = fmax(high.x,
                      at->x + width);
        high.y = fmax(high.y,
                      at->y + height);
    }

    for (size_t point = 0u; point < layout->point_count; ++point)
    {
        const struct dj_graph_layout_point was = layout->points[point];
        struct dj_graph_layout_point*      at  = &layout->points[point];

        at->x  = (level) ? (sign * was.x) : was.y;
        at->y  = (level) ? was.y : (sign * was.x);
        low.x  = fmin(low.x,
                      at->x);
        low.y  = fmin(low.y,
                      at->y);
        high.x = fmax(high.x,
                      at->x);
        high.y = fmax(high.y,
                      at->y);
    }

    // a corner on the grid stays on it: the whole moves by its multiples
    if (grid > 0.0)
    {
        low.x = floor(low.x / grid) * grid;
        low.y = floor(low.y / grid) * grid;
    }

    // every number absent: there is no box at all
    if (low.x == HUGE_VAL)
    {
        return;
    }

    for (uint32_t node = 0u; node < _work->node_count; ++node)
    {
        if (d_internal_graph_layout_is_there(&_work->nodes[node]))
        {
            layout->at[node].x -= low.x;
            layout->at[node].y -= low.y;
        }
    }

    for (size_t point = 0u; point < layout->point_count; ++point)
    {
        layout->points[point].x -= low.x;
        layout->points[point].y -= low.y;
    }

    layout->extent.x = high.x - low.x;
    layout->extent.y = high.y - low.y;

    return;
}

/**
 * @brief Makes an empty layout: every node at (0, 0), no link bent.
 *
 * @param[in] _nodes  how many nodes.
 * @param[in] _links  how many links.
 * @return the layout, or NULL without memory.
 */
static
struct dj_graph_layout*
d_internal_graph_layout_make(
    size_t _nodes,
    size_t _links
)
{
    struct dj_graph_layout* layout = (struct dj_graph_layout*)calloc(
        1u,
        sizeof(struct dj_graph_layout));

    if (!layout)
    {
        return NULL;
    }

    layout->node_count  = _nodes;
    layout->link_count  = _links;
    layout->at          = (struct dj_graph_layout_point*)calloc(
        (_nodes > 0u) ? _nodes : 1u,
        sizeof(*layout->at));
    layout->layer       = (uint32_t*)calloc((_nodes > 0u) ? _nodes : 1u,
                                            sizeof(uint32_t));
    layout->route_first = (uint32_t*)calloc((_links > 0u) ? _links : 1u,
                                            sizeof(uint32_t));
    layout->route_count = (uint32_t*)calloc((_links > 0u) ? _links : 1u,
                                            sizeof(uint32_t));

    if ( (!layout->at)           ||
         (!layout->layer)        ||
         (!layout->route_first)  ||
         (!layout->route_count) )
    {
        d_graph_layout_free(layout);

        return NULL;
    }

    return layout;
}

/**
 * @brief Lays out checked input.
 *
 * @param[in,out] _work  the work: the input, the options, the arena and an
 *                       empty layout.
 * @return true, or false without memory.
 */
static
bool
d_internal_graph_layout_run(
    struct dj_graph_layout_work* _work
)
{
    static const dj_graph_layout_fn LAYOUTS[D_GRAPH_LAYOUT_KIND_COUNT] =
    {
        d_graph_internal_layout_layered,
        d_graph_internal_layout_tree,
        d_graph_internal_layout_radial,
        d_graph_internal_layout_circle,
        d_graph_internal_layout_spring,
        NULL
    };
    const dj_graph_layout_fn layout = LAYOUTS[_work->options->kind];

    // nothing to place
    if (_work->node_count == 0u)
    {
        return true;
    }

    if (!layout)
    {
        if (!d_internal_graph_layout_grid(_work))
        {
            return false;
        }

        d_internal_graph_layout_finish(_work);

        return true;
    }

    if (!d_internal_graph_layout_split(_work))
    {
        return false;
    }

    // one part at a time, each part's work given back after it
    for (uint32_t at = 0u; at < _work->part_count; ++at)
    {
        const struct dj_arena_mark  mark = d_arena_mark_get(_work->arena);
        struct dj_graph_layout_part part;  // filled before it is read

        if ( (!d_internal_graph_layout_part_make(_work,
                                                 at,
                                                 &part))  ||
             (!layout(&part))                             ||
             (!d_internal_graph_layout_keep(_work,
                                            at,
                                            &part)) )
        {
            return false;
        }

        d_arena_rewind(_work->arena,
                       mark);
    }

    d_internal_graph_layout_pack(_work);
    d_internal_graph_layout_finish(_work);

    return true;
}

/*
d_graph_layout_options_init
  The defaults, each as its field names it.
*/
void
d_graph_layout_options_init(
    struct dj_graph_layout_options* _options
)
{
    if (!_options)
    {
        return;
    }

    _options->kind      = D_GRAPH_LAYOUT_LAYERED;
    _options->direction = D_GRAPH_LAYOUT_RIGHT;
    _options->flags     = D_GRAPH_LAYOUT_FLAG_NONE;
    _options->gap       = 24.0;
    _options->layer_gap = 64.0;
    _options->link_gap  = 12.0;
    _options->part_gap  = 48.0;
    _options->align     = 0.5;
    _options->grid      = 0.0;
    _options->aspect    = 1.6;
    _options->sweeps    = 24u;
    _options->rounds    = 40u;
    _options->seed      = 1u;

    return;
}


//==============================================================================
// 2.  SHARED WORK
//==============================================================================

/*
d_graph_internal_layout_ends_make
  A counting sort: each node's links counted two places on, summed, then
written one place on, which leaves each list's start in its own place.
*/
bool
d_graph_internal_layout_ends_make(
    struct dj_arena*             _arena,
    uint32_t                     _node_count,
    const uint32_t*              _ends,
    uint32_t                     _link_count,
    struct dj_graph_layout_ends* _out
)
{
    _out->first = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_arena,
                                                uint32_t,
                                                (size_t)_node_count + 2u);
    _out->link  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(_arena,
                                                uint32_t,
                                                _link_count);

    if ( (!_out->first) ||
         (!_out->link) )
    {
        return false;
    }

    for (uint32_t link = 0u; link < _link_count; ++link)
    {
        _out->first[_ends[link] + 2u] += 1u;
    }

    for (uint32_t node = 2u; node < (_node_count + 2u); ++node)
    {
        _out->first[node] += _out->first[node - 1u];
    }

    for (uint32_t link = 0u; link < _link_count; ++link)
    {
        _out->link[_out->first[_ends[link] + 1u]++] = link;
    }

    return true;
}

/*
d_graph_internal_layout_sort
  A merge sort from runs of one up. Where a merge takes from the later run
first, every item left in the earlier run stood before it with a greater key:
those are the pairs counted.
*/
size_t
d_graph_internal_layout_sort(
    uint32_t*     _items,
    const double* _keys,
    uint32_t      _count,
    uint32_t*     _spare
)
{
    size_t turned = 0u;

    for (size_t run = 1u; run < (size_t)_count; run *= 2u)
    {
        for (size_t start = 0u; start < (size_t)_count; start += 2u * run)
        {
            const size_t middle =
                ((start + run) < (size_t)_count)
                ? (start + run)
                : (size_t)_count;
            const size_t end    =
                ((middle + run) < (size_t)_count)
                ? (middle + run)
                : (size_t)_count;
            size_t       a      = start;
            size_t       b      = middle;

            for (size_t at = start; at < end; ++at)
            {
                const bool later =
                    ( (b < end) &&
                      ( (a >= middle) ||
                        (_keys[_items[b]] < _keys[_items[a]]) ) );

                turned    += (later) ? (middle - a) : 0u;
                _spare[at] = (later) ? _items[b++] : _items[a++];
            }
        }

        memcpy(_items,
               _spare,
               (size_t)_count * sizeof(uint32_t));
    }

    return turned;
}


//==============================================================================
// 3.  MAKING A LAYOUT
//==============================================================================

/*
d_graph_layout_new
  Checks everything first, so that a layout under way fails only for want of
memory.
*/
dj_container_status_t
d_graph_layout_new(
    const struct dj_graph_layout_node*    _nodes,
    size_t                                _node_count,
    const struct dj_graph_layout_link*    _links,
    size_t                                _link_count,
    const struct dj_graph_layout_options* _options,
    struct dj_graph_layout**              _out
)
{
    struct dj_graph_layout_options options;  // filled before it is read

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if ( ( (!_nodes) &&
           (_node_count > 0u) ) ||
         ( (!_links) &&
           (_link_count > 0u) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // room above for the counts' own arithmetic
    if ( (_node_count >= (size_t)(D_INTERNAL_GRAPH_LAYOUT_NIL / 4u)) ||
         (_link_count >= (size_t)(D_INTERNAL_GRAPH_LAYOUT_NIL / 4u)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    d_graph_layout_options_init(&options);

    if (_options)
    {
        options = *_options;
    }

    if (!d_internal_graph_layout_options_check(&options))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    for (size_t link = 0u; link < _link_count; ++link)
    {
        const uint32_t from = _links[link].from;
        const uint32_t to   = _links[link].to;

        if (from == D_GRAPH_LAYOUT_NO_LINK)
        {
            continue;
        }

        if ( ((size_t)from >= _node_count)                       ||
             ((size_t)to >= _node_count)                         ||
             (!d_internal_graph_layout_is_there(&_nodes[from]))  ||
             (!d_internal_graph_layout_is_there(&_nodes[to])) )
        {
            return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
        }
    }

    struct dj_graph_layout*     layout = d_internal_graph_layout_make(
                                             _node_count,
                                             _link_count);
    struct dj_arena             arena;  // filled before it is read
    struct dj_graph_layout_work work   = { 0 };

    if (!layout)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    (void)d_arena_init(&arena,
                       NULL);
    work.nodes      = _nodes;
    work.links      = _links;
    work.node_count = (uint32_t)_node_count;
    work.link_count = (uint32_t)_link_count;
    work.options    = &options;
    work.arena      = &arena;
    work.layout     = layout;

    const bool done = d_internal_graph_layout_run(&work);

    d_arena_release(&arena);

    if (!done)
    {
        d_graph_layout_free(layout);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    *_out = layout;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief A graph's vertices and edges as a layout takes them, by their
 *        handles' indices.
 *
 * @param[in]     _graph  the graph.
 * @param[in]     _given  each vertex's size, by its index, or NULL.
 * @param[in,out] _nodes  the nodes, every one absent; room for the bound.
 * @param[in,out] _links  the links, none there; room for the bound.
 */
static
void
d_internal_graph_layout_read(
    const struct dj_graph*             _graph,
    const struct dj_graph_layout_node* _given,
    struct dj_graph_layout_node*       _nodes,
    struct dj_graph_layout_link*       _links
)
{
    struct dj_graph_vertex_id vertex = d_graph_vertex_none();
    struct dj_graph_edge_id   edge   = d_graph_edge_none();

    (void)d_graph_vertex_first(_graph,
                               &vertex);

    while (!d_graph_vertex_is_none(vertex))
    {
        struct dj_graph_layout_node* node = &_nodes[vertex.index];

        // a vertex with no size given is a point; one there is not absent
        node->flags = D_GRAPH_LAYOUT_NODE_PLAIN;

        if (_given)
        {
            *node        = _given[vertex.index];
            node->flags &= ~(unsigned int)D_GRAPH_LAYOUT_NODE_ABSENT;
        }

        (void)d_graph_vertex_next(_graph,
                                  vertex,
                                  &vertex);
    }

    (void)d_graph_edge_first(_graph,
                             &edge);

    while (!d_graph_edge_is_none(edge))
    {
        struct dj_graph_vertex_id from = d_graph_vertex_none();
        struct dj_graph_vertex_id to   = d_graph_vertex_none();

        (void)d_graph_edge_endpoints(_graph,
                                     edge,
                                     &from,
                                     &to);
        _links[edge.index].from = from.index;
        _links[edge.index].to   = to.index;
        (void)d_graph_edge_next(_graph,
                                edge,
                                &edge);
    }

    return;
}

/*
d_graph_layout_of
  The graph's vertices and edges as arrays by their indices, laid out as
d_graph_layout_new lays them out.
*/
dj_container_status_t
d_graph_layout_of(
    const struct dj_graph*                _graph,
    const struct dj_graph_layout_node*    _nodes,
    const struct dj_graph_layout_options* _options,
    struct dj_graph_layout**              _out
)
{
    struct dj_graph_layout_options options;  // filled before it is read

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_graph_layout_options_init(&options);

    if (_options)
    {
        options = *_options;
    }

    if ((d_graph_flags(_graph) & D_GRAPH_FLAG_UNDIRECTED) != 0u)
    {
        options.flags |= D_GRAPH_LAYOUT_FLAG_UNDIRECTED;
    }

    const size_t    vertices = d_graph_vertex_bound(_graph);
    const size_t    edges    = d_graph_edge_bound(_graph);
    struct dj_arena arena;  // filled before it is read

    (void)d_arena_init(&arena,
                       NULL);

    struct dj_graph_layout_node* nodes  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                              &arena,
                                              struct dj_graph_layout_node,
                                              vertices);
    struct dj_graph_layout_link* links  = D_INTERNAL_GRAPH_LAYOUT_ARRAY(
                                              &arena,
                                              struct dj_graph_layout_link,
                                              edges);
    dj_container_status_t        status =
        d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);

    if ( (nodes != NULL) &&
         (links != NULL) )
    {
        for (size_t node = 0u; node < vertices; ++node)
        {
            nodes[node].flags = D_GRAPH_LAYOUT_NODE_ABSENT;
        }

        for (size_t link = 0u; link < edges; ++link)
        {
            links[link].from = D_GRAPH_LAYOUT_NO_LINK;
        }

        d_internal_graph_layout_read(_graph,
                                     _nodes,
                                     nodes,
                                     links);
        status = d_graph_layout_new(nodes,
                                    vertices,
                                    links,
                                    edges,
                                    &options,
                                    _out);
    }

    d_arena_release(&arena);

    return status;
}

/*
d_graph_layout_new_copy
  An empty layout of the same size, its arrays filled from the first's.
*/
dj_container_status_t
d_graph_layout_new_copy(
    const struct dj_graph_layout* _layout,
    struct dj_graph_layout**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_layout)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    struct dj_graph_layout* copy = d_internal_graph_layout_make(
                                       _layout->node_count,
                                       _layout->link_count);

    if ( (!copy) ||
         (!d_internal_graph_layout_room(copy,
                                        _layout->point_count)) )
    {
        d_graph_layout_free(copy);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    copy->point_count = _layout->point_count;
    copy->layer_count = _layout->layer_count;
    copy->crossings   = _layout->crossings;
    copy->extent      = _layout->extent;
    memcpy(copy->at,
           _layout->at,
           _layout->node_count * sizeof(*copy->at));
    memcpy(copy->layer,
           _layout->layer,
           _layout->node_count * sizeof(*copy->layer));
    memcpy(copy->route_first,
           _layout->route_first,
           _layout->link_count * sizeof(*copy->route_first));
    memcpy(copy->route_count,
           _layout->route_count,
           _layout->link_count * sizeof(*copy->route_count));

    // no bends, and there is no array to copy from
    if (_layout->point_count > 0u)
    {
        memcpy(copy->points,
               _layout->points,
               _layout->point_count * sizeof(*copy->points));
    }

    *_out = copy;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_layout_free
  Accepts NULL, as free does, and a layout made only in part.
*/
void
d_graph_layout_free(
    struct dj_graph_layout* _layout
)
{
    if (!_layout)
    {
        return;
    }

    free(_layout->at);
    free(_layout->layer);
    free(_layout->route_first);
    free(_layout->route_count);
    free(_layout->points);
    free(_layout);

    return;
}


//==============================================================================
// 4.  READING A LAYOUT
//==============================================================================

/*
d_graph_layout_node_count
  As the layout was made.
*/
size_t
d_graph_layout_node_count(
    const struct dj_graph_layout* _layout
)
{
    return (_layout) ? _layout->node_count : 0u;
}

/*
d_graph_layout_position
  The corner for a number the layout does not have, so that a caller drawing
never has to guard.
*/
struct dj_graph_layout_point
d_graph_layout_position(
    const struct dj_graph_layout* _layout,
    size_t                        _node
)
{
    const struct dj_graph_layout_point none = { 0.0, 0.0 };

    return ( (_layout != NULL) &&
             (_node < _layout->node_count) ) ? _layout->at[_node] : none;
}

/*
d_graph_layout_layer
  0 for a number the layout does not have, as its place is the corner.
*/
uint32_t
d_graph_layout_layer(
    const struct dj_graph_layout* _layout,
    size_t                        _node
)
{
    return ( (_layout != NULL) &&
             (_node < _layout->node_count) ) ? _layout->layer[_node] : 0u;
}

/*
d_graph_layout_layer_count
  Counted as the parts were kept.
*/
uint32_t
d_graph_layout_layer_count(
    const struct dj_graph_layout* _layout
)
{
    return (_layout) ? _layout->layer_count : 0u;
}

/*
d_graph_layout_link_count
  As the layout was made.
*/
size_t
d_graph_layout_link_count(
    const struct dj_graph_layout* _layout
)
{
    return (_layout) ? _layout->link_count : 0u;
}

/*
d_graph_layout_route
  A run of the layout's points, which are made once and never move.
*/
const struct dj_graph_layout_point*
d_graph_layout_route(
    const struct dj_graph_layout* _layout,
    size_t                        _link,
    size_t*                       _count
)
{
    *_count =
        ( (_layout != NULL) &&
          (_link < _layout->link_count) )
        ? (size_t)_layout->route_count[_link]
        : 0u;

    return (*_count > 0u)
           ? (_layout->points + _layout->route_first[_link])
           : NULL;
}

/*
d_graph_layout_crossings
  Summed over the parts.
*/
size_t
d_graph_layout_crossings(
    const struct dj_graph_layout* _layout
)
{
    return (_layout) ? _layout->crossings : 0u;
}

/*
d_graph_layout_extent
  Known once the layout is finished.
*/
struct dj_graph_layout_point
d_graph_layout_extent(
    const struct dj_graph_layout* _layout
)
{
    const struct dj_graph_layout_point none = { 0.0, 0.0 };

    return (_layout) ? _layout->extent : none;
}
