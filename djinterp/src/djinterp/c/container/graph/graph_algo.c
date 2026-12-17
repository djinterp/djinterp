/*******************************************************************************
* djinterp [container]                                              graph_algo.c
*
*   The orders, cycles and components of graph_algo.h. The topological order
* is Kahn's algorithm over the graph's own in-edge counts; the strong
* components are Tarjan's algorithm with an explicit stack; the cycle checks
* and the connected components are searches of graph_traverse.h with
* visitors of their own.
*
*
* path:      /src/djinterp/c/container/graph/graph_algo.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.09
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/graph/graph_algo.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // calloc, malloc, free
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/container/container_codes.h"  // codes
#include "../../../../../inc/djinterp/c/container/graph/graph.h"  // dj_graph
#include "../../../../../inc/djinterp/c/container/graph/graph_traverse.h"  // dfs
#include "./graph_internal.h"  // the slots, the cursors
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// dj_graph_partition
//   struct: the vertices the graph had, in the order they were added, and the
// component each is in.
struct dj_graph_partition
{
    size_t    bound;       // the vertex bound when it was made
    size_t    vertices;    // the vertices it holds
    size_t    count;       // its components
    uint32_t* component;   // each slot's component, or NIL where no vertex was
    uint32_t* generation;  // each slot's vertex's generation then
    uint32_t* order;       // the vertices' slots, in the order they were added
    size_t*   sizes;       // each component's vertices
};

// dj_graph_cycle_search
//   struct: what a search for a cycle keeps: each vertex's tree edge, and the
// back edge that closes the first cycle.
struct dj_graph_cycle_search
{
    uint32_t* parent;   // each slot's tree edge, or NIL for a root
    bool      found;    // whether a back edge was met
    uint32_t  back;     // the back edge
    uint32_t  from;     // the vertex it was met from
    uint32_t  to;       // the ancestor it leads to
};

// dj_graph_tarjan_frame
//   struct: one level of Tarjan's search: a vertex and its next edge.
struct dj_graph_tarjan_frame
{
    uint32_t               vertex;
    struct dj_graph_cursor cursor;
};

/**
 * @brief Makes an empty partition for a graph: its vertices recorded, each
 *        slot's component NIL, no components yet.
 *
 * @param[in]  _graph  the graph.
 * @param[out] _out    receives the partition.
 * @return D_CONTAINER_STATUS_OK; NO_MEMORY if an array cannot be had, with
 *         nothing left allocated.
 */
static
dj_container_status_t
d_graph_internal_partition_new(
    const struct dj_graph*      _graph,
    struct dj_graph_partition** _out
)
{
    const size_t bound = (_graph->vertices.bound > 0u)
                             ? (size_t)_graph->vertices.bound
                             : 1u;
    struct dj_graph_partition* partition =
        (struct dj_graph_partition*)malloc(sizeof(struct dj_graph_partition));

    // the partition itself first
    if (!partition)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    partition->bound      = (size_t)_graph->vertices.bound;
    partition->vertices   = (size_t)_graph->vertices.count;
    partition->count      = 0u;
    partition->component  = (uint32_t*)malloc(bound * sizeof(uint32_t));
    partition->generation = (uint32_t*)malloc(bound * sizeof(uint32_t));
    partition->order      = (uint32_t*)malloc(bound * sizeof(uint32_t));
    partition->sizes      = NULL;

    // every array, or none
    if ( (!partition->component)   ||
         (!partition->generation)  ||
         (!partition->order) )
    {
        d_graph_partition_free(partition);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    size_t   at    = 0u;
    uint32_t index = _graph->vertices.first;

    // each slot without a vertex, then each vertex in order
    for (size_t slot = 0u; slot < partition->bound; ++slot)
    {
        partition->component[slot]  = D_INTERNAL_GRAPH_NIL;
        partition->generation[slot] = 0u;
    }

    while (index != D_INTERNAL_GRAPH_NIL)
    {
        partition->generation[index] = d_graph_internal_slot(
                                           &_graph->vertices,
                                           index)->generation;
        partition->order[at]         = index;
        at                          += 1u;
        index                        = d_graph_internal_slot(
                                           &_graph->vertices,
                                           index)->next;
    }

    *_out = partition;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Counts each component's vertices, once every vertex has its
 *        component.
 *
 * @param[in,out] _partition  the partition, its count set.
 * @return D_CONTAINER_STATUS_OK; NO_MEMORY if the sizes cannot be had.
 */
static
dj_container_status_t
d_graph_internal_partition_sizes(
    struct dj_graph_partition* _partition
)
{
    _partition->sizes = (size_t*)calloc((_partition->count > 0u)
                                            ? _partition->count
                                            : 1u,
                                        sizeof(size_t));

    // the sizes, one per component
    if (!_partition->sizes)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // each vertex counts toward its component
    for (size_t at = 0u; at < _partition->vertices; ++at)
    {
        _partition->sizes[_partition->component[_partition->order[at]]] += 1u;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief A cycle search's edge callback: keeps each tree edge, and stops at
 *        the first back edge.
 *
 * @param[in] _graph    the graph.
 * @param[in] _edge     the edge met.
 * @param[in] _from     the vertex it was met from.
 * @param[in] _to       the vertex it leads to.
 * @param[in] _kind     what it is to the search.
 * @param[in] _context  the dj_graph_cycle_search.
 * @return false at a back edge, to end the search; else `true`.
 */
static
bool
d_graph_internal_cycle_edge(
    const struct dj_graph*    _graph,
    struct dj_graph_edge_id   _edge,
    struct dj_graph_vertex_id _from,
    struct dj_graph_vertex_id _to,
    enum dj_graph_edge_kind   _kind,
    void*                     _context
)
{
    struct dj_graph_cycle_search* search =
        (struct dj_graph_cycle_search*)_context;

    (void)_graph;

    // a tree edge is how its vertex was reached
    if (_kind == D_GRAPH_EDGE_TREE)
    {
        search->parent[_to.index] = _edge.index;

        return true;
    }

    // a back edge closes a cycle: the search is done
    if (_kind == D_GRAPH_EDGE_BACK)
    {
        search->found = true;
        search->back  = _edge.index;
        search->from  = _from.index;
        search->to    = _to.index;

        return false;
    }

    return true;
}

/**
 * @brief Searches the whole graph depth-first for a cycle.
 *
 * @param[in]  _graph   the graph.
 * @param[out] _search  receives what the search found; its parent array is
 *                      the caller's to free, even on a failure.
 * @return D_CONTAINER_STATUS_OK, the search done; NO_MEMORY if an array cannot
 *         be had.
 */
static
dj_container_status_t
d_graph_internal_cycle_search(
    const struct dj_graph*        _graph,
    struct dj_graph_cycle_search* _search
)
{
    const size_t bound = (_graph->vertices.bound > 0u)
                             ? (size_t)_graph->vertices.bound
                             : 1u;

    _search->found  = false;
    _search->back   = D_INTERNAL_GRAPH_NIL;
    _search->from   = D_INTERNAL_GRAPH_NIL;
    _search->to     = D_INTERNAL_GRAPH_NIL;
    _search->parent = (uint32_t*)malloc(bound * sizeof(uint32_t));

    // a tree edge for each vertex
    if (!_search->parent)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // no vertex has been reached by a tree edge yet
    for (size_t slot = 0u; slot < bound; ++slot)
    {
        _search->parent[slot] = D_INTERNAL_GRAPH_NIL;
    }

    const struct dj_graph_visitor visitor = { NULL,
                                              NULL,
                                              d_graph_internal_cycle_edge,
                                              _search };

    return d_graph_dfs_all(_graph,
                           D_GRAPH_DIRECTION_OUT,
                           &visitor);
}


//==============================================================================
// 2.  ORDER AND CYCLES
//==============================================================================

/**
 * @brief Places a directed graph's vertices in Kahn's order, as far as they
 *        go.
 *
 * @param[in]  _graph    the graph, directed.
 * @param[out] _waiting  room for a count for each slot below the bound.
 * @param[out] _placed   room for a slot for each slot below the bound;
 *                       receives the vertices placed, in order.
 * @return how many were placed: fewer than the graph's vertices where the
 *         rest wait on each other.
 *
 * Each vertex's in-edges are counted down as the vertices before it are
 * placed, and a vertex is placed when its count reaches zero. The placed
 * array is itself the queue: vertices are appended as they become free and
 * read in the same order.
 */
static
uint32_t
d_graph_internal_kahn(
    const struct dj_graph* _graph,
    uint32_t*              _waiting,
    uint32_t*              _placed
)
{
    uint32_t tail  = 0u;
    uint32_t index = _graph->vertices.first;

    // each vertex waits on its in-edges; one with none is free at once
    while (index != D_INTERNAL_GRAPH_NIL)
    {
        _waiting[index] = d_graph_internal_vertex(_graph,
                                                  index)->in_count;

        if (_waiting[index] == 0u)
        {
            _placed[tail] = index;
            tail         += 1u;
        }

        index = d_graph_internal_slot(&_graph->vertices,
                                      index)->next;
    }

    // each vertex placed frees the ones its edges lead to
    for (uint32_t head = 0u; head < tail; ++head)
    {
        const uint32_t vertex = _placed[head];
        uint32_t       edge   = d_graph_internal_vertex(_graph,
                                                        vertex)->out_first;

        while (edge != D_INTERNAL_GRAPH_NIL)
        {
            const struct dj_graph_edge_slot* slot =
                d_graph_internal_edge(_graph,
                                      edge);

            _waiting[slot->target] -= 1u;

            // its last in-edge accounted for, the target is free
            if (_waiting[slot->target] == 0u)
            {
                _placed[tail] = slot->target;
                tail         += 1u;
            }

            edge = slot->out_next;
        }
    }

    return tail;
}

/*
d_graph_topological_sort
  Kahn's algorithm, in d_graph_internal_kahn, places the vertices into a
scratch order; fewer placed than there are vertices means the rest wait on
each other, a cycle. Only a complete order is copied out, so a refused sort
writes nothing.
*/
dj_container_status_t
d_graph_topological_sort(
    const struct dj_graph*     _graph,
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

    // only a directed graph's edges order its vertices
    if ((_graph->options.flags & D_GRAPH_FLAG_UNDIRECTED) != 0u)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // every vertex is written, so the buffer must hold them all
    if (_capacity < (size_t)_graph->vertices.count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    const size_t bound   = (_graph->vertices.bound > 0u)
                               ? (size_t)_graph->vertices.bound
                               : 1u;
    uint32_t*    waiting = (uint32_t*)malloc(bound * sizeof(uint32_t));
    uint32_t*    placed  = (uint32_t*)malloc(bound * sizeof(uint32_t));

    // each vertex's count of in-edges still to account for, and the order
    if ( (!waiting) ||
         (!placed) )
    {
        free(waiting);
        free(placed);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    const uint32_t tail     = d_graph_internal_kahn(_graph,
                                                    waiting,
                                                    placed);
    const bool     complete = (tail == _graph->vertices.count);

    // every vertex placed: the order is the output
    if (complete)
    {
        for (uint32_t at = 0u; at < tail; ++at)
        {
            _out[at] = d_graph_internal_vertex_id(_graph,
                                                  placed[at]);
        }

        *_count = (size_t)tail;
    }

    free(waiting);
    free(placed);

    return d_container_status_of(complete ? D_CONTAINER_STATUS_OK
                                          : D_CONTAINER_STATUS_CYCLE);
}

/*
d_graph_is_acyclic
  A depth-first search meets a back edge exactly where there is a cycle: in a
directed graph a directed one; searching an undirected graph both ways, an
edge that leads back to an ancestor by any edge but the tree edge, which a
self-loop and a parallel edge do.
*/
dj_container_status_t
d_graph_is_acyclic(
    const struct dj_graph* _graph
)
{
    // a graph to search
    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_graph_cycle_search search = { NULL,
                                            false,
                                            D_INTERNAL_GRAPH_NIL,
                                            D_INTERNAL_GRAPH_NIL,
                                            D_INTERNAL_GRAPH_NIL };
    const dj_container_status_t  status = d_graph_internal_cycle_search(
                                              _graph,
                                              &search);

    free(search.parent);

    // a search that could not run says nothing either way
    if (d_container_failed(status))
    {
        return status;
    }

    return d_container_status_of(search.found ? D_CONTAINER_STATUS_NO
                                              : D_CONTAINER_STATUS_OK);
}

/*
d_graph_find_cycle
  The back edge leads from a vertex to one of its ancestors; the tree edges
from the ancestor down to the vertex, then the back edge, are the cycle. They
are found from the vertex up, by its parent edges, so they are counted first,
then written from the end of their span back to its start.
*/
dj_container_status_t
d_graph_find_cycle(
    const struct dj_graph*   _graph,
    struct dj_graph_edge_id* _out,
    size_t                   _capacity,
    size_t*                  _count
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

    struct dj_graph_cycle_search search = { NULL,
                                            false,
                                            D_INTERNAL_GRAPH_NIL,
                                            D_INTERNAL_GRAPH_NIL,
                                            D_INTERNAL_GRAPH_NIL };
    dj_container_status_t        status = d_graph_internal_cycle_search(
                                              _graph,
                                              &search);

    // a search that could not run, or one that found no cycle
    if ( (d_container_failed(status)) ||
         (!search.found) )
    {
        free(search.parent);

        return d_container_failed(status)
                   ? status
                   : d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    size_t   length = 1u;
    uint32_t vertex = search.from;

    // the tree edges from the vertex up to the ancestor, counted
    while (vertex != search.to)
    {
        vertex  = d_graph_internal_other(_graph,
                                         search.parent[vertex],
                                         vertex);
        length += 1u;
    }

    // the cycle must fit the caller's buffer
    if (length > _capacity)
    {
        free(search.parent);

        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    size_t at = length - 1u;

    _out[at] = d_graph_internal_edge_id(_graph,
                                        search.back);
    vertex   = search.from;

    // each tree edge, written from the end of the span toward its start
    while (vertex != search.to)
    {
        at       -= 1u;
        _out[at]  = d_graph_internal_edge_id(_graph,
                                             search.parent[vertex]);
        vertex    = d_graph_internal_other(_graph,
                                           search.parent[vertex],
                                           vertex);
    }

    *_count = length;
    status  = d_container_status_of(D_CONTAINER_STATUS_OK);
    free(search.parent);

    return status;
}


//==============================================================================
// 3.  COMPONENTS
//==============================================================================

/**
 * @brief A component search's discovery callback: a vertex at depth 0 starts
 *        a new component, and every vertex joins the latest.
 *
 * @param[in] _graph    the graph.
 * @param[in] _vertex   the vertex discovered.
 * @param[in] _depth    its depth.
 * @param[in] _context  the dj_graph_partition being filled.
 * @return `true`, always: every vertex is to be reached.
 */
static
bool
d_graph_internal_component_discover(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    size_t                    _depth,
    void*                     _context
)
{
    struct dj_graph_partition* partition =
        (struct dj_graph_partition*)_context;

    (void)_graph;

    // a new search's start is a new component
    if (_depth == 0u)
    {
        partition->count += 1u;
    }

    partition->component[_vertex.index] = (uint32_t)(partition->count - 1u);

    return true;
}

/*
d_graph_connected_components
  A breadth-first search over the whole graph, both ways: each search starts
at a vertex no earlier one reached, in the order the vertices were added, and
reaches exactly its component.
*/
dj_container_status_t
d_graph_connected_components(
    const struct dj_graph*      _graph,
    struct dj_graph_partition** _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_graph_partition* partition = NULL;
    dj_container_status_t      status    = d_graph_internal_partition_new(
                                               _graph,
                                               &partition);

    // nothing to fill without a partition
    if (d_container_failed(status))
    {
        return status;
    }

    const struct dj_graph_visitor visitor =
    {
        d_graph_internal_component_discover,
        NULL,
        NULL,
        partition
    };

    status = d_graph_bfs_all(_graph,
                             D_GRAPH_DIRECTION_BOTH,
                             &visitor);

    // the sizes, once every vertex has its component
    if (d_container_ok(status))
    {
        status = d_graph_internal_partition_sizes(partition);
    }

    if (d_container_failed(status))
    {
        d_graph_partition_free(partition);

        return status;
    }

    *_out = partition;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Runs Tarjan's algorithm from one vertex not yet indexed, numbering
 *        each strong component it closes in the order it closes them.
 *
 * @param[in]     _graph      the graph.
 * @param[in]     _root       the vertex's slot.
 * @param[in,out] _partition  the partition: components numbered in closing
 *                            order, count raised.
 * @param[in,out] _number     each slot's index in the search's order, or NIL.
 * @param[in,out] _low        each slot's lowest index it reaches on the stack.
 * @param[in,out] _stack      Tarjan's stack of vertices, and its height.
 * @param[in,out] _height     the stack's height.
 * @param[in,out] _frames     the search's own stack, one frame a level.
 * @param[in,out] _clock      the next index to give.
 *
 * A vertex is on Tarjan's stack where its component is NIL and its index is
 * set, so no separate flag is kept. A vertex whose low index is its own index
 * closes a component: it and everything above it on the stack.
 */
static
void
d_graph_internal_tarjan_from(
    const struct dj_graph*        _graph,
    uint32_t                      _root,
    struct dj_graph_partition*    _partition,
    uint32_t*                     _number,
    uint32_t*                     _low,
    uint32_t*                     _stack,
    uint32_t*                     _height,
    struct dj_graph_tarjan_frame* _frames,
    uint32_t*                     _clock
)
{
    const uint32_t walk = d_graph_internal_walk_of(_graph,
                                                   D_INTERNAL_GRAPH_WALK_OUT);
    uint32_t       top  = 1u;

    _number[_root]       = *_clock;
    _low[_root]          = *_clock;
    *_clock             += 1u;
    _stack[*_height]     = _root;
    *_height            += 1u;
    _frames[0].vertex    = _root;
    _frames[0].cursor    = d_graph_internal_cursor_begin(_graph,
                                                         _root,
                                                         walk);

    // until the root's level is done
    while (top > 0u)
    {
        struct dj_graph_tarjan_frame* frame  = &_frames[top - 1u];
        const uint32_t                vertex = frame->vertex;

        // an edge still to follow from this level
        if (frame->cursor.edge != D_INTERNAL_GRAPH_NIL)
        {
            const uint32_t other = d_graph_internal_other(_graph,
                                                          frame->cursor.edge,
                                                          vertex);

            d_graph_internal_cursor_next(_graph,
                                         vertex,
                                         walk,
                                         &frame->cursor);

            // a vertex not yet indexed: a level below
            if (_number[other] == D_INTERNAL_GRAPH_NIL)
            {
                _number[other]      = *_clock;
                _low[other]         = *_clock;
                *_clock            += 1u;
                _stack[*_height]    = other;
                *_height           += 1u;
                _frames[top].vertex = other;
                _frames[top].cursor = d_graph_internal_cursor_begin(_graph,
                                                                    other,
                                                                    walk);
                top                += 1u;

                continue;
            }

            // a vertex still on the stack lowers this one's low index
            if ( (_partition->component[other] == D_INTERNAL_GRAPH_NIL) &&
                 (_number[other] < _low[vertex]) )
            {
                _low[vertex] = _number[other];
            }

            continue;
        }

        // a vertex that reaches nothing lower closes a component
        if (_low[vertex] == _number[vertex])
        {
            uint32_t member = D_INTERNAL_GRAPH_NIL;

            do
            {
                *_height                     -= 1u;
                member                        = _stack[*_height];
                _partition->component[member] = (uint32_t)_partition->count;
            } while (member != vertex);

            _partition->count += 1u;
        }

        top -= 1u;

        // the level above takes this one's low index
        if ( (top > 0u) &&
             (_low[vertex] < _low[_frames[top - 1u].vertex]) )
        {
            _low[_frames[top - 1u].vertex] = _low[vertex];
        }
    }

    return;
}

/*
d_graph_strong_components
  Tarjan's algorithm closes a component only after every component it reaches
is closed, so closing order is a reverse topological order; numbering the
components count - 1 down to 0 in that order makes every edge between
components go from a lower number to a higher.
*/
dj_container_status_t
d_graph_strong_components(
    const struct dj_graph*      _graph,
    struct dj_graph_partition** _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_graph_partition* partition = NULL;
    dj_container_status_t      status    = d_graph_internal_partition_new(
                                               _graph,
                                               &partition);

    // nothing to fill without a partition
    if (d_container_failed(status))
    {
        return status;
    }

    const size_t bound = (_graph->vertices.bound > 0u)
                             ? (size_t)_graph->vertices.bound
                             : 1u;
    uint32_t*    number = (uint32_t*)malloc(bound * sizeof(uint32_t));
    uint32_t*    low    = (uint32_t*)malloc(bound * sizeof(uint32_t));
    uint32_t*    stack  = (uint32_t*)malloc(bound * sizeof(uint32_t));
    struct dj_graph_tarjan_frame* frames =
        (struct dj_graph_tarjan_frame*)malloc(
            bound * sizeof(struct dj_graph_tarjan_frame));

    // every array the search needs, or the partition goes too
    if ( (!number)  ||
         (!low)     ||
         (!stack)   ||
         (!frames) )
    {
        status = d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }
    else
    {
        uint32_t height = 0u;
        uint32_t clock  = 0u;

        // no vertex indexed yet
        for (size_t slot = 0u; slot < bound; ++slot)
        {
            number[slot] = D_INTERNAL_GRAPH_NIL;
        }

        // a search from each vertex not yet indexed, in the order they came
        for (size_t at = 0u; at < partition->vertices; ++at)
        {
            if (number[partition->order[at]] == D_INTERNAL_GRAPH_NIL)
            {
                d_graph_internal_tarjan_from(_graph,
                                             partition->order[at],
                                             partition,
                                             number,
                                             low,
                                             stack,
                                             &height,
                                             frames,
                                             &clock);
            }
        }

        // closing order reversed is a topological order
        for (size_t at = 0u; at < partition->vertices; ++at)
        {
            const uint32_t slot = partition->order[at];

            partition->component[slot] =
                (uint32_t)(partition->count - 1u) - partition->component[slot];
        }

        status = d_graph_internal_partition_sizes(partition);
    }

    free(number);
    free(low);
    free(stack);
    free(frames);

    // a failure frees the partition with the work
    if (d_container_failed(status))
    {
        d_graph_partition_free(partition);

        return status;
    }

    *_out = partition;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_partition_count
  The components numbered.
*/
size_t
d_graph_partition_count(
    const struct dj_graph_partition* _partition
)
{
    return (_partition) ? _partition->count : 0u;
}

/*
d_graph_partition_of
  The handle must match the vertex the slot held when the partition was made,
generation and all.
*/
dj_container_status_t
d_graph_partition_of(
    const struct dj_graph_partition* _partition,
    struct dj_graph_vertex_id        _vertex,
    size_t*                          _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0u;

    if (!_partition)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // only a vertex the graph had then has a component
    if ( ((size_t)_vertex.index >= _partition->bound)                    ||
         (_partition->component[_vertex.index] == D_INTERNAL_GRAPH_NIL)  ||
         (_partition->generation[_vertex.index] != _vertex.generation)   ||
         (_vertex.generation == 0u) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    *_out = (size_t)_partition->component[_vertex.index];

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_partition_size
  The sizes were counted when the partition was made.
*/
dj_container_status_t
d_graph_partition_size(
    const struct dj_graph_partition* _partition,
    size_t                           _component,
    size_t*                          _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0u;

    if (!_partition)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a component that is not there
    if (_component >= _partition->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    *_out = _partition->sizes[_component];

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_partition_members
  The vertices in the order they were added, filtered to the component; the
size is known, so the capacity is checked before anything is written.
*/
dj_container_status_t
d_graph_partition_members(
    const struct dj_graph_partition* _partition,
    size_t                           _component,
    struct dj_graph_vertex_id*       _out,
    size_t                           _capacity,
    size_t*                          _count
)
{
    // the count is cleared before anything can fail
    if (!_count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_count = 0u;

    if ( (!_partition) ||
         ( (!_out) &&
           (_capacity > 0u) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a component that is not there
    if (_component >= _partition->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // its members must fit the caller's buffer
    if (_partition->sizes[_component] > _capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    size_t written = 0u;

    // each vertex of the component, in the order they came
    for (size_t at = 0u; at < _partition->vertices; ++at)
    {
        const uint32_t slot = _partition->order[at];

        if ((size_t)_partition->component[slot] == _component)
        {
            _out[written].index      = slot;
            _out[written].generation = _partition->generation[slot];
            written                 += 1u;
        }
    }

    *_count = written;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_partition_free
  Every array, then the partition; a partition made partway frees as well,
its missing arrays NULL.
*/
void
d_graph_partition_free(
    struct dj_graph_partition* _partition
)
{
    // nothing to free
    if (!_partition)
    {
        return;
    }

    free(_partition->component);
    free(_partition->generation);
    free(_partition->order);
    free(_partition->sizes);
    free(_partition);

    return;
}
