/*******************************************************************************
* djinterp [container]                                          graph_traverse.c
*
*   The searches of graph_traverse.h. Each keeps its own queue or stack, sized
* to the vertices the graph has made, and a colour for each vertex: white not
* yet reached, gray reached and not finished, black finished. Searching both
* ways (an undirected graph, or a directed one with direction ignored), an
* edge would be met from each end; the colours let the search meet it once.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/graph/graph_traverse.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/graph/graph_traverse.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // calloc, free
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/container/container_codes.h"  // codes
#include "../../../../../inc/djinterp/c/container/graph/graph.h"  // dj_graph
#include "./graph_internal.h"  // the slots, the cursors
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// D_INTERNAL_GRAPH_WHITE
//   constant: a vertex the search has not reached.
#define D_INTERNAL_GRAPH_WHITE 0u

// D_INTERNAL_GRAPH_GRAY
//   constant: a vertex reached and not yet finished.
#define D_INTERNAL_GRAPH_GRAY 1u

// D_INTERNAL_GRAPH_BLACK
//   constant: a vertex finished: every edge it has was met.
#define D_INTERNAL_GRAPH_BLACK 2u

// dj_graph_frame
//   struct: one level of a depth-first search's stack.
struct dj_graph_frame
{
    uint32_t               vertex;   // the vertex searched at this level
    uint32_t               arrival;  // the tree edge that reached it, or NIL
    uint32_t               depth;    // its depth in its tree
    struct dj_graph_cursor cursor;   // its next edge to meet
};

// dj_graph_search
//   struct: a search's state: the graph, the visitor, the walk, and the
// arrays the kind of search needs.
struct dj_graph_search
{
    const struct dj_graph*         graph;
    const struct dj_graph_visitor* visitor;
    uint32_t                       walk;     // as d_internal_graph_walk_of
                                             // gives it
    unsigned char*                 colour;   // each vertex's: white, gray,
                                             // black
    uint32_t*                      depth;    // breadth-first: each vertex's
    uint32_t*                      order;    // depth-first: each vertex's
                                             // discovery time
    uint32_t*                      queue;    // breadth-first: the queue
    struct dj_graph_frame*         frames;   // depth-first: the stack
    uint32_t                       clock;    // depth-first: the next
                                             // discovery time
    bool                           stopped;  // a callback ended the search
};

/**
 * @brief The walk a direction asks for, as the graph reads it.
 *
 * @param[in]  _graph      the graph.
 * @param[in]  _direction  the direction.
 * @param[out] _walk       receives the walk.
 * @return D_CONTAINER_STATUS_OK; INVALID_ARGUMENT for a direction
 *         dj_graph_direction does not name.
 */
static
dj_container_status_t
d_internal_graph_walk_for(
    const struct dj_graph*  _graph,
    enum dj_graph_direction _direction,
    uint32_t*               _walk
)
{
    uint32_t walk = D_INTERNAL_GRAPH_WALK_OUT;

    // each direction is one walk; anything else is refused
    switch (_direction)
    {
        case D_GRAPH_DIRECTION_OUT:
            walk = D_INTERNAL_GRAPH_WALK_OUT;
            break;

        case D_GRAPH_DIRECTION_IN:
            walk = D_INTERNAL_GRAPH_WALK_IN;
            break;

        case D_GRAPH_DIRECTION_BOTH:
            walk = D_INTERNAL_GRAPH_WALK_BOTH;
            break;

        default:
            return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    *_walk = d_internal_graph_walk_of(_graph,
                                      walk);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Readies a search: its walk, its colours, and the queue or stack its
 *        kind needs.
 *
 * @param[out] _search     the search.
 * @param[in]  _graph      the graph.
 * @param[in]  _visitor    the callbacks; NULL for a search that only reaches.
 * @param[in]  _direction  the way to follow edges.
 * @param[in]  _breadth    true for a breadth-first search, false for
 *                         depth-first.
 * @return D_CONTAINER_STATUS_OK; INVALID_ARGUMENT for a direction
 *         dj_graph_direction does not name; NO_MEMORY if an array cannot be
 *         had, with nothing left allocated.
 */
static
dj_container_status_t
d_internal_graph_search_open(
    struct dj_graph_search*        _search,
    const struct dj_graph*         _graph,
    const struct dj_graph_visitor* _visitor,
    enum dj_graph_direction        _direction,
    bool                           _breadth
)
{
    // an array of at least one entry, so an empty graph allocates too
    const size_t bound = (d_graph_vertex_bound(_graph) > 0u)
                             ? d_graph_vertex_bound(_graph)
                             : 1u;

    _search->graph   = _graph;
    _search->visitor = _visitor;
    _search->colour  = NULL;
    _search->depth   = NULL;
    _search->order   = NULL;
    _search->queue   = NULL;
    _search->frames  = NULL;
    _search->clock   = 0u;
    _search->stopped = false;

    const dj_container_status_t status =
        d_internal_graph_walk_for(_graph,
                                  _direction,
                                  &_search->walk);

    if (d_container_failed(status))
    {
        return status;
    }

    _search->colour = (unsigned char*)calloc(bound,
                                             sizeof(unsigned char));

    // breadth-first needs depths and a queue, depth-first times and a stack
    if (_breadth)
    {
        _search->depth = (uint32_t*)calloc(bound,
                                           sizeof(uint32_t));
        _search->queue = (uint32_t*)calloc(bound,
                                           sizeof(uint32_t));
    }
    else
    {
        _search->order  = (uint32_t*)calloc(bound,
                                            sizeof(uint32_t));
        _search->frames =
            (struct dj_graph_frame*)calloc(bound,
                                           sizeof(struct dj_graph_frame));
    }

    // every array the kind needs, or none at all
    if ( (!_search->colour)         ||
         ( (_breadth) &&
           ( (!_search->depth) ||
             (!_search->queue) ) )  ||
         ( (!_breadth) &&
           ( (!_search->order) ||
             (!_search->frames) ) ) )
    {
        free(_search->colour);
        free(_search->depth);
        free(_search->queue);
        free(_search->order);
        free(_search->frames);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Frees what a search allocated.
 *
 * @param[in,out] _search  the search, opened.
 */
static
void
d_internal_graph_search_close(
    struct dj_graph_search* _search
)
{
    free(_search->colour);
    free(_search->depth);
    free(_search->queue);
    free(_search->order);
    free(_search->frames);

    return;
}

/**
 * @brief Tells the visitor a vertex is discovered.
 *
 * @param[in,out] _search  the search.
 * @param[in]     _vertex  the vertex's slot.
 * @param[in]     _depth   its depth.
 * @return `true` to go on; false where the callback ended the search, which is
 *         then marked stopped.
 */
static
bool
d_internal_graph_discover(
    struct dj_graph_search* _search,
    uint32_t                _vertex,
    uint32_t                _depth
)
{
    // a visitor without the callback lets the search go on
    if ( (!_search->visitor) ||
         (!_search->visitor->discover) )
    {
        return true;
    }

    _search->stopped =
        !_search->visitor->discover(_search->graph,
                                    d_internal_graph_vertex_id(_search->graph,
                                                               _vertex),
                                    (size_t)_depth,
                                    _search->visitor->context);

    return !_search->stopped;
}

/**
 * @brief Tells the visitor a vertex is finished.
 *
 * @param[in,out] _search  the search.
 * @param[in]     _vertex  the vertex's slot.
 * @param[in]     _depth   its depth.
 * @return `true` to go on; false where the callback ended the search, which is
 *         then marked stopped.
 */
static
bool
d_internal_graph_finish(
    struct dj_graph_search* _search,
    uint32_t                _vertex,
    uint32_t                _depth
)
{
    // a visitor without the callback lets the search go on
    if ( (!_search->visitor) ||
         (!_search->visitor->finish) )
    {
        return true;
    }

    _search->stopped =
        !_search->visitor->finish(_search->graph,
                                  d_internal_graph_vertex_id(_search->graph,
                                                             _vertex),
                                  (size_t)_depth,
                                  _search->visitor->context);

    return !_search->stopped;
}

/**
 * @brief Tells the visitor an edge is met.
 *
 * @param[in,out] _search  the search.
 * @param[in]     _edge    the edge's slot.
 * @param[in]     _from    the slot of the vertex it was met from.
 * @param[in]     _to      the slot of the vertex it leads to.
 * @param[in]     _kind    what it is to the search.
 * @return `true` to go on; false where the callback ended the search, which is
 *         then marked stopped.
 */
static
bool
d_internal_graph_meet(
    struct dj_graph_search* _search,
    uint32_t                _edge,
    uint32_t                _from,
    uint32_t                _to,
    enum dj_graph_edge_kind _kind
)
{
    // a visitor without the callback lets the search go on
    if ( (!_search->visitor) ||
         (!_search->visitor->edge) )
    {
        return true;
    }

    _search->stopped =
        !_search->visitor->edge(_search->graph,
                                d_internal_graph_edge_id(_search->graph,
                                                         _edge),
                                d_internal_graph_vertex_id(_search->graph,
                                                           _from),
                                d_internal_graph_vertex_id(_search->graph,
                                                           _to),
                                _kind,
                                _search->visitor->context);

    return !_search->stopped;
}

/**
 * @brief Searches breadth-first from one white vertex, telling the visitor.
 *
 * @param[in,out] _search  the search, breadth-first.
 * @param[in]     _root    the vertex's slot.
 *
 * Searching both ways, an edge to a black vertex was met when that vertex was
 * searched, so it is skipped; an edge to a gray one is met now, and skipped
 * from the other end later, when this vertex is black. A self-loop is met
 * once, the walk giving it once.
 */
static
void
d_internal_graph_bfs_from(
    struct dj_graph_search* _search,
    uint32_t                _root
)
{
    const bool both = (_search->walk == D_INTERNAL_GRAPH_WALK_BOTH);
    uint32_t   head = 0u;
    uint32_t   tail = 1u;

    _search->colour[_root] = D_INTERNAL_GRAPH_GRAY;
    _search->depth[_root]  = 0u;
    _search->queue[0]      = _root;

    // the root is discovered before anything else is met
    if (!d_internal_graph_discover(_search,
                                   _root,
                                   0u))
    {
        return;
    }

    // each vertex in the order it was discovered
    while (head < tail)
    {
        const uint32_t vertex = _search->queue[head];
        struct dj_graph_cursor cursor =
            d_internal_graph_cursor_begin(_search->graph,
                                          vertex,
                                          _search->walk);

        head += 1u;

        // each edge it has
        for (;
             cursor.edge != D_INTERNAL_GRAPH_NIL;
             d_internal_graph_cursor_next(_search->graph,
                                          vertex,
                                          _search->walk,
                                          &cursor))
        {
            const uint32_t other = d_internal_graph_other(_search->graph,
                                                          cursor.edge,
                                                          vertex);

            // met from its other end already
            if ( (both) &&
                 (_search->colour[other] == D_INTERNAL_GRAPH_BLACK) )
            {
                continue;
            }

            // a vertex reached before: a non-tree edge
            if (_search->colour[other] != D_INTERNAL_GRAPH_WHITE)
            {
                if (!d_internal_graph_meet(_search,
                                           cursor.edge,
                                           vertex,
                                           other,
                                           D_GRAPH_EDGE_NON_TREE))
                {
                    return;
                }

                continue;
            }

            _search->colour[other] = D_INTERNAL_GRAPH_GRAY;
            _search->depth[other]  = _search->depth[vertex] + 1u;
            _search->queue[tail]   = other;
            tail                  += 1u;

            // a new vertex: its tree edge, then its discovery
            if ( (!d_internal_graph_meet(_search,
                                         cursor.edge,
                                         vertex,
                                         other,
                                         D_GRAPH_EDGE_TREE)) ||
                 (!d_internal_graph_discover(_search,
                                             other,
                                             _search->depth[other])) )
            {
                return;
            }
        }

        _search->colour[vertex] = D_INTERNAL_GRAPH_BLACK;

        // every edge it has was met
        if (!d_internal_graph_finish(_search,
                                     vertex,
                                     _search->depth[vertex]))
        {
            return;
        }
    }

    return;
}

/**
 * @brief Pushes a newly discovered vertex onto a depth-first search's stack.
 *
 * @param[in,out] _search   the search, depth-first.
 * @param[in,out] _top      the stack's height, raised by one.
 * @param[in]     _vertex   the vertex's slot.
 * @param[in]     _arrival  the tree edge that reached it, or NIL for a root.
 * @param[in]     _depth    its depth.
 * @return `true` to go on; false where its discovery's callback ended the
 *         search.
 */
static
bool
d_internal_graph_dfs_push(
    struct dj_graph_search* _search,
    uint32_t*               _top,
    uint32_t                _vertex,
    uint32_t                _arrival,
    uint32_t                _depth
)
{
    struct dj_graph_frame* frame = &_search->frames[*_top];

    _search->colour[_vertex] = D_INTERNAL_GRAPH_GRAY;
    _search->order[_vertex]  = _search->clock;
    _search->clock          += 1u;
    frame->vertex            = _vertex;
    frame->arrival           = _arrival;
    frame->depth             = _depth;
    frame->cursor            = d_internal_graph_cursor_begin(_search->graph,
                                                             _vertex,
                                                             _search->walk);
    *_top                   += 1u;

    return d_internal_graph_discover(_search,
                                     _vertex,
                                     _depth);
}

/**
 * @brief Searches depth-first from one white vertex, telling the visitor.
 *
 * @param[in,out] _search  the search, depth-first.
 * @param[in]     _root    the vertex's slot.
 *
 * The stack holds a frame per vertex on the current path, each with a cursor
 * at its next edge, moved on before the search descends, so returning to a
 * frame takes up its walk where it left off. Searching both ways, the tree
 * edge to a frame's parent is skipped by handle, not by vertex, so a parallel
 * edge back to the parent is a back edge, the cycle it is; and an edge to a
 * black vertex was met from there, as a back edge, and is skipped.
 */
static
void
d_internal_graph_dfs_from(
    struct dj_graph_search* _search,
    uint32_t                _root
)
{
    const bool both = (_search->walk == D_INTERNAL_GRAPH_WALK_BOTH);
    uint32_t   top  = 0u;

    // the root is discovered before anything else is met
    if (!d_internal_graph_dfs_push(_search,
                                   &top,
                                   _root,
                                   D_INTERNAL_GRAPH_NIL,
                                   0u))
    {
        return;
    }

    // until the root itself is finished
    while (top > 0u)
    {
        struct dj_graph_frame* frame = &_search->frames[top - 1u];

        // a vertex whose edges are all met is finished
        if (frame->cursor.edge == D_INTERNAL_GRAPH_NIL)
        {
            _search->colour[frame->vertex] = D_INTERNAL_GRAPH_BLACK;
            top                           -= 1u;

            if (!d_internal_graph_finish(_search,
                                         frame->vertex,
                                         frame->depth))
            {
                return;
            }

            continue;
        }

        const uint32_t edge   = frame->cursor.edge;
        const uint32_t vertex = frame->vertex;

        d_internal_graph_cursor_next(_search->graph,
                                     vertex,
                                     _search->walk,
                                     &frame->cursor);

        // the edge that reached this vertex, met already from its parent
        if ( (both) &&
             (edge == frame->arrival) )
        {
            continue;
        }

        const uint32_t      other  = d_internal_graph_other(_search->graph,
                                                            edge,
                                                            vertex);
        const unsigned char colour = _search->colour[other];

        // a new vertex: its tree edge, then its descent
        if (colour == D_INTERNAL_GRAPH_WHITE)
        {
            if ( (!d_internal_graph_meet(_search,
                                         edge,
                                         vertex,
                                         other,
                                         D_GRAPH_EDGE_TREE)) ||
                 (!d_internal_graph_dfs_push(_search,
                                             &top,
                                             other,
                                             edge,
                                             frame->depth + 1u)) )
            {
                return;
            }

            continue;
        }

        // met from its other end already
        if ( (both) &&
             (colour == D_INTERNAL_GRAPH_BLACK) )
        {
            continue;
        }

        const enum dj_graph_edge_kind kind =
            (colour == D_INTERNAL_GRAPH_GRAY)
                ? D_GRAPH_EDGE_BACK
                : ((_search->order[other] > _search->order[vertex])
                       ? D_GRAPH_EDGE_FORWARD
                       : D_GRAPH_EDGE_CROSS);

        // an ancestor, a finished descendant, or another branch
        if (!d_internal_graph_meet(_search,
                                   edge,
                                   vertex,
                                   other,
                                   kind))
        {
            return;
        }
    }

    return;
}

/**
 * @brief Searches breadth-first from a vertex without a visitor, until it
 *        meets a sought vertex or reaches all it can: the queue it leaves is
 *        the vertices reached, in the order they were discovered.
 *
 * @param[in,out] _search  the search, breadth-first.
 * @param[in]     _from    the slot to start at.
 * @param[in]     _sought  the slot sought, or D_INTERNAL_GRAPH_NIL to reach
 *                         everything.
 * @param[out]    _found   receives whether the sought vertex was reached.
 * @return the vertices in the queue.
 */
static
uint32_t
d_internal_graph_reach(
    struct dj_graph_search* _search,
    uint32_t                _from,
    uint32_t                _sought,
    bool*                   _found
)
{
    uint32_t head = 0u;
    uint32_t tail = 1u;

    *_found                = (_from == _sought);
    _search->colour[_from] = D_INTERNAL_GRAPH_GRAY;
    _search->queue[0]      = _from;

    // each vertex reached, until the sought one is met
    while ( (head < tail) &&
            (!*_found) )
    {
        const uint32_t vertex = _search->queue[head];
        struct dj_graph_cursor cursor =
            d_internal_graph_cursor_begin(_search->graph,
                                          vertex,
                                          _search->walk);

        head += 1u;

        // each edge it has
        for (;
             cursor.edge != D_INTERNAL_GRAPH_NIL;
             d_internal_graph_cursor_next(_search->graph,
                                          vertex,
                                          _search->walk,
                                          &cursor))
        {
            const uint32_t other = d_internal_graph_other(_search->graph,
                                                          cursor.edge,
                                                          vertex);

            // a vertex reached for the first time goes on the queue
            if (_search->colour[other] == D_INTERNAL_GRAPH_WHITE)
            {
                _search->colour[other] = D_INTERNAL_GRAPH_GRAY;
                _search->queue[tail]   = other;
                tail                  += 1u;
            }

            // the sought vertex met: the search is done
            if (other == _sought)
            {
                *_found = true;

                break;
            }
        }
    }

    return tail;
}

/**
 * @brief The checks every search makes of its arguments.
 *
 * @param[in] _graph      the graph.
 * @param[in] _visitor    the callbacks.
 * @param[in] _direction  the way to follow edges.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _graph or _visitor is NULL;
 *         INVALID_ARGUMENT for a direction dj_graph_direction does not name.
 */
static
dj_container_status_t
d_internal_graph_search_args(
    const struct dj_graph*         _graph,
    const struct dj_graph_visitor* _visitor,
    enum dj_graph_direction        _direction
)
{
    uint32_t walk = D_INTERNAL_GRAPH_WALK_OUT;

    // a graph to search, and someone to tell
    if ( (!_graph) ||
         (!_visitor) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_internal_graph_walk_for(_graph,
                                     _direction,
                                     &walk);
}


//==============================================================================
// 2.  SEARCHES
//==============================================================================

/*
d_graph_bfs
  One breadth-first search from the source, over the arrays opened for it.
*/
dj_container_status_t
d_graph_bfs(
    const struct dj_graph*         _graph,
    struct dj_graph_vertex_id      _source,
    enum dj_graph_direction        _direction,
    const struct dj_graph_visitor* _visitor
)
{
    dj_container_status_t status = d_internal_graph_search_args(_graph,
                                                                _visitor,
                                                                _direction);

    // the arguments every search checks
    if (d_container_failed(status))
    {
        return status;
    }

    // a search starts at a live vertex
    if (!d_internal_graph_live(&_graph->vertices,
                               _source.index,
                               _source.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    struct dj_graph_search search = { 0 };

    status = d_internal_graph_search_open(&search,
                                          _graph,
                                          _visitor,
                                          _direction,
                                          true);

    // nothing visited where the arrays cannot be had
    if (d_container_failed(status))
    {
        return status;
    }

    d_internal_graph_bfs_from(&search,
                              _source.index);
    d_internal_graph_search_close(&search);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_bfs_all
  A breadth-first search from each vertex still white, in the order the
vertices were added; the colours carry over, so each vertex is searched once.
*/
dj_container_status_t
d_graph_bfs_all(
    const struct dj_graph*         _graph,
    enum dj_graph_direction        _direction,
    const struct dj_graph_visitor* _visitor
)
{
    dj_container_status_t status = d_internal_graph_search_args(_graph,
                                                                _visitor,
                                                                _direction);

    // the arguments every search checks
    if (d_container_failed(status))
    {
        return status;
    }

    struct dj_graph_search search = { 0 };

    status = d_internal_graph_search_open(&search,
                                          _graph,
                                          _visitor,
                                          _direction,
                                          true);

    // nothing visited where the arrays cannot be had
    if (d_container_failed(status))
    {
        return status;
    }

    uint32_t index = _graph->vertices.first;

    // each vertex not yet reached starts a search of its own
    while ( (index != D_INTERNAL_GRAPH_NIL) &&
            (!search.stopped) )
    {
        if (search.colour[index] == D_INTERNAL_GRAPH_WHITE)
        {
            d_internal_graph_bfs_from(&search,
                                      index);
        }

        index = d_internal_graph_slot(&_graph->vertices,
                                      index)->next;
    }

    d_internal_graph_search_close(&search);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_dfs
  One depth-first search from the source, over the arrays opened for it.
*/
dj_container_status_t
d_graph_dfs(
    const struct dj_graph*         _graph,
    struct dj_graph_vertex_id      _source,
    enum dj_graph_direction        _direction,
    const struct dj_graph_visitor* _visitor
)
{
    dj_container_status_t status = d_internal_graph_search_args(_graph,
                                                                _visitor,
                                                                _direction);

    // the arguments every search checks
    if (d_container_failed(status))
    {
        return status;
    }

    // a search starts at a live vertex
    if (!d_internal_graph_live(&_graph->vertices,
                               _source.index,
                               _source.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    struct dj_graph_search search = { 0 };

    status = d_internal_graph_search_open(&search,
                                          _graph,
                                          _visitor,
                                          _direction,
                                          false);

    // nothing visited where the arrays cannot be had
    if (d_container_failed(status))
    {
        return status;
    }

    d_internal_graph_dfs_from(&search,
                              _source.index);
    d_internal_graph_search_close(&search);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_dfs_all
  A depth-first tree from each vertex still white; the discovery times run on
across trees, which is what makes an edge into an earlier tree a cross edge.
*/
dj_container_status_t
d_graph_dfs_all(
    const struct dj_graph*         _graph,
    enum dj_graph_direction        _direction,
    const struct dj_graph_visitor* _visitor
)
{
    dj_container_status_t status = d_internal_graph_search_args(_graph,
                                                                _visitor,
                                                                _direction);

    // the arguments every search checks
    if (d_container_failed(status))
    {
        return status;
    }

    struct dj_graph_search search = { 0 };

    status = d_internal_graph_search_open(&search,
                                          _graph,
                                          _visitor,
                                          _direction,
                                          false);

    // nothing visited where the arrays cannot be had
    if (d_container_failed(status))
    {
        return status;
    }

    uint32_t index = _graph->vertices.first;

    // each vertex not yet reached roots a tree of its own
    while ( (index != D_INTERNAL_GRAPH_NIL) &&
            (!search.stopped) )
    {
        if (search.colour[index] == D_INTERNAL_GRAPH_WHITE)
        {
            d_internal_graph_dfs_from(&search,
                                      index);
        }

        index = d_internal_graph_slot(&_graph->vertices,
                                      index)->next;
    }

    d_internal_graph_search_close(&search);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 3.  REACHABILITY
//==============================================================================

/*
d_graph_is_reachable
  A breadth-first search that stops at the vertex sought.
*/
dj_container_status_t
d_graph_is_reachable(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _from,
    struct dj_graph_vertex_id _to,
    enum dj_graph_direction   _direction
)
{
    // a graph to search
    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // both ends must be live vertices
    if ( (!d_internal_graph_live(&_graph->vertices,
                                 _from.index,
                                 _from.generation)) ||
         (!d_internal_graph_live(&_graph->vertices,
                                 _to.index,
                                 _to.generation)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    struct dj_graph_search      search = { 0 };
    const dj_container_status_t status =
        d_internal_graph_search_open(&search,
                                     _graph,
                                     NULL,
                                     _direction,
                                     true);

    // a direction it does not name, or no room to search
    if (d_container_failed(status))
    {
        return status;
    }

    bool found = false;

    (void)d_internal_graph_reach(&search,
                                 _from.index,
                                 _to.index,
                                 &found);
    d_internal_graph_search_close(&search);

    return d_container_status_of(found ? D_CONTAINER_STATUS_OK
                                       : D_CONTAINER_STATUS_NO);
}

/*
d_graph_reachable
  The search's queue, once it has reached everything, is the answer in
discovery order; it is checked against the capacity before anything is
written.
*/
dj_container_status_t
d_graph_reachable(
    const struct dj_graph*     _graph,
    struct dj_graph_vertex_id  _from,
    enum dj_graph_direction    _direction,
    struct dj_graph_vertex_id* _out,
    size_t                     _capacity,
    size_t*                    _count
)
{
    // the count is cleared before anything can fail
    if (!_count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_count = 0u;

    if ( (!_graph) ||
         ( (!_out) &&
           (_capacity > 0u) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // the search starts at a live vertex
    if (!d_internal_graph_live(&_graph->vertices,
                               _from.index,
                               _from.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    struct dj_graph_search search = { 0 };
    dj_container_status_t  status = d_internal_graph_search_open(&search,
                                                                 _graph,
                                                                 NULL,
                                                                 _direction,
                                                                 true);

    // a direction it does not name, or no room to search
    if (d_container_failed(status))
    {
        return status;
    }

    bool           found   = false;
    const uint32_t reached = d_internal_graph_reach(&search,
                                                    _from.index,
                                                    D_INTERNAL_GRAPH_NIL,
                                                    &found);

    // more reached than the caller has room for
    if ((size_t)reached > _capacity)
    {
        status = d_container_status_of(D_CONTAINER_STATUS_FULL);
    }
    else
    {
        for (uint32_t index = 0u; index < reached; ++index)
        {
            _out[index] = d_internal_graph_vertex_id(_graph,
                                                     search.queue[index]);
        }

        *_count = (size_t)reached;
    }

    d_internal_graph_search_close(&search);

    return status;
}
