/*******************************************************************************
* djinterp [container]                                              graph_path.c
*
*   The shortest paths of graph_path.h. Each search fills a dj_graph_paths:
* for each slot the graph has made, whether the source reaches its vertex, the
* distance, the edge its path arrives by and the vertex before it on the path.
* A path is read back from its end, one parent at a time.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/graph/graph_path.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/graph/graph_path.h"  // corresponding header
// std
#include <math.h>     // isfinite, NAN
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // calloc, malloc, realloc, free
#include <string.h>   // memcpy
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/container/container_codes.h"  // codes
#include "../../../../../inc/djinterp/c/container/graph/graph.h"  // dj_graph
#include "../../../../../inc/djinterp/c/container/graph/graph_traverse.h"  // ways
#include "./graph_internal.h"  // the slots, the cursors
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, SIZE_MAX


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// dj_graph_paths
//   struct: for each slot the graph had made, what the search learned of its
// vertex.
struct dj_graph_paths
{
    struct dj_graph_vertex_id source;      // where the paths start
    size_t                    bound;       // the vertex bound when made
    unsigned char*            reached;     // each slot's: whether reached
    double*                   distance;    // each slot's distance
    uint32_t*                 edge;        // each slot's arriving edge, or NIL
    uint32_t*                 edge_gen;    // that edge's generation
    uint32_t*                 parent;      // each slot's previous vertex, or
                                           // NIL
    uint32_t*                 generation;  // each slot's vertex's generation
                                           // then; 0 where none
};

// dj_graph_heap_entry
//   struct: a vertex waiting in Dijkstra's queue, at the distance it was
// queued with.
struct dj_graph_heap_entry
{
    double   key;     // the distance it was queued at
    size_t   order;   // when it was queued, which breaks ties
    uint32_t vertex;  // its slot
};

// dj_graph_heap
//   struct: Dijkstra's queue: a binary min-heap of entries, a vertex queued
// again each time its distance falls, its stale entries skipped.
struct dj_graph_heap
{
    struct dj_graph_heap_entry* entries;
    size_t                      size;    // the entries in the heap
    size_t                      room;    // the entries allocated
    size_t                      pushed;  // the entries ever pushed
};

/**
 * @brief Makes paths for a graph and a source: no vertex reached but the
 *        source, at distance 0.
 *
 * @param[in]  _graph   the graph.
 * @param[in]  _source  the source's slot, which a vertex holds.
 * @param[out] _out     receives the paths.
 * @return D_CONTAINER_STATUS_OK; NO_MEMORY if an array cannot be had, with
 *         nothing left allocated.
 */
static
dj_container_status_t
d_graph_internal_paths_new(
    const struct dj_graph*  _graph,
    uint32_t                _source,
    struct dj_graph_paths** _out
)
{
    const size_t bound = (size_t)_graph->vertices.bound;
    struct dj_graph_paths* paths =
        (struct dj_graph_paths*)malloc(sizeof(struct dj_graph_paths));

    // the paths themselves first
    if (!paths)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    paths->source     = d_graph_internal_vertex_id(_graph,
                                                   _source);
    paths->bound      = bound;
    paths->reached    = (unsigned char*)calloc(bound,
                                               sizeof(unsigned char));
    paths->distance   = (double*)calloc(bound,
                                        sizeof(double));
    paths->edge       = (uint32_t*)malloc(bound * sizeof(uint32_t));
    paths->edge_gen   = (uint32_t*)calloc(bound,
                                          sizeof(uint32_t));
    paths->parent     = (uint32_t*)malloc(bound * sizeof(uint32_t));
    paths->generation = (uint32_t*)calloc(bound,
                                          sizeof(uint32_t));

    // every array, or none (a source means the bound is at least 1)
    if ( (!paths->reached)   ||
         (!paths->distance)  ||
         (!paths->edge)      ||
         (!paths->edge_gen)  ||
         (!paths->parent)    ||
         (!paths->generation) )
    {
        d_graph_paths_free(paths);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // no edge arrives anywhere yet; each live slot keeps its generation
    for (size_t slot = 0u; slot < bound; ++slot)
    {
        const struct dj_graph_slot* head =
            d_graph_internal_slot(&_graph->vertices,
                                  (uint32_t)slot);

        paths->edge[slot]   = D_INTERNAL_GRAPH_NIL;
        paths->parent[slot] = D_INTERNAL_GRAPH_NIL;

        if (head->state == D_INTERNAL_GRAPH_SLOT_LIVE)
        {
            paths->generation[slot] = head->generation;
        }
    }

    paths->reached[_source] = 1u;
    *_out                   = paths;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Records that a vertex is reached, or reached more cheaply, by an
 *        edge from another.
 *
 * @param[in]     _graph     the graph.
 * @param[in,out] _paths     the paths.
 * @param[in]     _vertex    the vertex's slot.
 * @param[in]     _distance  its new distance.
 * @param[in]     _edge      the edge it now arrives by.
 * @param[in]     _parent    the vertex the edge leaves.
 */
static
void
d_graph_internal_paths_set(
    const struct dj_graph* _graph,
    struct dj_graph_paths* _paths,
    uint32_t               _vertex,
    double                 _distance,
    uint32_t               _edge,
    uint32_t               _parent
)
{
    _paths->reached[_vertex]  = 1u;
    _paths->distance[_vertex] = _distance;
    _paths->edge[_vertex]     = _edge;
    _paths->edge_gen[_vertex] = d_graph_internal_slot(&_graph->edges,
                                                      _edge)->generation;
    _paths->parent[_vertex]   = _parent;

    return;
}

/**
 * @brief An edge's weight, checked.
 *
 * @param[in]  _graph    the graph.
 * @param[in]  _weight   the weight function.
 * @param[in]  _context  its context.
 * @param[in]  _edge     the edge's slot.
 * @param[out] _out      receives the weight.
 * @return D_CONTAINER_STATUS_OK; INVALID_ARGUMENT for a weight that is NaN or
 *         infinite.
 */
static
dj_container_status_t
d_graph_internal_weigh(
    const struct dj_graph* _graph,
    dj_graph_weight_fn     _weight,
    void*                  _context,
    uint32_t               _edge,
    double*                _out
)
{
    const void* payload = (_graph->edges.payload_size != 0u)
                              ? d_graph_internal_payload(&_graph->edges,
                                                         _edge)
                              : NULL;

    *_out = _weight(_graph,
                    d_graph_internal_edge_id(_graph,
                                             _edge),
                    payload,
                    _context);

    // a weight must be a finite number
    if (!isfinite(*_out))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief The checks every search makes before it allocates: the arguments,
 *        the source, and the walk the direction asks for.
 *
 * @param[in]  _graph      the graph.
 * @param[in]  _source     the source.
 * @param[in]  _direction  the way to follow edges.
 * @param[out] _walk       receives the walk, as the graph reads it.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _graph is NULL; INDEX_RANGE
 *         if _source names no vertex of the graph; INVALID_ARGUMENT for a
 *         direction dj_graph_direction does not name.
 */
static
dj_container_status_t
d_graph_internal_paths_args(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _source,
    enum dj_graph_direction   _direction,
    uint32_t*                 _walk
)
{
    uint32_t walk = D_INTERNAL_GRAPH_WALK_OUT;

    // a graph to search
    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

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

    // the paths start at a live vertex
    if (!d_graph_internal_live(&_graph->vertices,
                               _source.index,
                               _source.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    *_walk = d_graph_internal_walk_of(_graph,
                                      walk);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Queues a vertex at a distance in Dijkstra's heap.
 *
 * @param[in,out] _heap    the heap.
 * @param[in]     _key     the distance.
 * @param[in]     _vertex  the vertex's slot.
 * @return D_CONTAINER_STATUS_OK; OVERFLOW or NO_MEMORY if the heap cannot
 *         grow.
 *
 * The new entry is placed last and sifted up while it comes before its
 * parent: a smaller key, or an equal key queued earlier.
 */
static
dj_container_status_t
d_graph_internal_heap_push(
    struct dj_graph_heap* _heap,
    double                _key,
    uint32_t              _vertex
)
{
    // a full heap doubles its room
    if (_heap->size == _heap->room)
    {
        const size_t room = (_heap->room == 0u) ? 16u : (_heap->room * 2u);

        if ( (room < _heap->room) ||
             (room > (SIZE_MAX / sizeof(struct dj_graph_heap_entry))) )
        {
            return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
        }

        struct dj_graph_heap_entry* entries =
            (struct dj_graph_heap_entry*)realloc(
                _heap->entries,
                room * sizeof(struct dj_graph_heap_entry));

        if (!entries)
        {
            return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
        }

        _heap->entries = entries;
        _heap->room    = room;
    }

    struct dj_graph_heap_entry entry = { _key, _heap->pushed, _vertex };
    size_t                     at    = _heap->size;

    _heap->pushed += 1u;
    _heap->size   += 1u;

    // up past every parent it comes before
    while (at > 0u)
    {
        const size_t parent = (at - 1u) / 2u;
        const struct dj_graph_heap_entry* above = &_heap->entries[parent];

        if ( (above->key < entry.key) ||
             ( (above->key <= entry.key) &&
               (above->order < entry.order) ) )
        {
            break;
        }

        _heap->entries[at] = *above;
        at                 = parent;
    }

    _heap->entries[at] = entry;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Takes the first entry from Dijkstra's heap: the smallest distance,
 *        the earliest queued among equals.
 *
 * @param[in,out] _heap  the heap, not empty.
 * @return the entry.
 *
 * The last entry takes the root's place and is sifted down below every child
 * that comes before it.
 */
static
struct dj_graph_heap_entry
d_graph_internal_heap_pop(
    struct dj_graph_heap* _heap
)
{
    const struct dj_graph_heap_entry first = _heap->entries[0];

    _heap->size -= 1u;

    const struct dj_graph_heap_entry last = _heap->entries[_heap->size];
    size_t                           at   = 0u;

    // down past every child that comes before it
    while (true)
    {
        const size_t left  = (2u * at) + 1u;
        const size_t right = left + 1u;
        size_t       least = at;
        const struct dj_graph_heap_entry* best = &last;

        if ( (left < _heap->size) &&
             ( (_heap->entries[left].key < best->key) ||
               ( (_heap->entries[left].key <= best->key) &&
                 (_heap->entries[left].order < best->order) ) ) )
        {
            least = left;
            best  = &_heap->entries[left];
        }

        if ( (right < _heap->size) &&
             ( (_heap->entries[right].key < best->key) ||
               ( (_heap->entries[right].key <= best->key) &&
                 (_heap->entries[right].order < best->order) ) ) )
        {
            least = right;
            best  = &_heap->entries[right];
        }

        // no child comes before it: its place is found
        if (least == at)
        {
            break;
        }

        _heap->entries[at] = *best;
        at                 = least;
    }

    // the heap's last place is gone when it was the one emptied
    if (at < _heap->size)
    {
        _heap->entries[at] = last;
    }

    return first;
}

/**
 * @brief Searches depth-first from the source for the reverse of a
 *        topological order of what it reaches, refusing a cycle.
 *
 * @param[in]  _graph   the graph, directed.
 * @param[in]  _source  the source's slot.
 * @param[in]  _walk    the walk, out or in.
 * @param[out] _order   receives the reached vertices in finishing order.
 * @param[out] _count   receives how many.
 * @return D_CONTAINER_STATUS_OK; CYCLE if the search meets a back edge;
 *         NO_MEMORY if its arrays cannot be had.
 *
 * A vertex finishes after every vertex it reaches, so the finishing order
 * read backwards puts each vertex before all it leads to.
 */
static
dj_container_status_t
d_graph_internal_dag_order(
    const struct dj_graph* _graph,
    uint32_t               _source,
    uint32_t               _walk,
    uint32_t*              _order,
    uint32_t*              _count
)
{
    const size_t   bound  = (size_t)_graph->vertices.bound;
    unsigned char* colour = (unsigned char*)calloc(bound,
                                                   sizeof(unsigned char));
    uint32_t*      stack  = (uint32_t*)malloc(bound * sizeof(uint32_t));
    struct dj_graph_cursor* cursor =
        (struct dj_graph_cursor*)malloc(bound *
                                        sizeof(struct dj_graph_cursor));

    *_count = 0u;

    // every array the search needs
    if ( (!colour)  ||
         (!cursor)  ||
         (!stack) )
    {
        free(colour);
        free(cursor);
        free(stack);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    dj_container_status_t status = d_container_status_of(D_CONTAINER_STATUS_OK);
    uint32_t              top    = 1u;

    colour[_source] = 1u;
    cursor[_source] = d_graph_internal_cursor_begin(_graph,
                                                    _source,
                                                    _walk);
    stack[0]        = _source;

    // until the source finishes, or a cycle is met
    while ( (top > 0u) &&
            (d_container_ok(status)) )
    {
        const uint32_t vertex = stack[top - 1u];

        // a vertex with no edge left finishes
        if (cursor[vertex].edge == D_INTERNAL_GRAPH_NIL)
        {
            colour[vertex]  = 2u;
            _order[*_count] = vertex;
            *_count        += 1u;
            top            -= 1u;

            continue;
        }

        const uint32_t other = d_graph_internal_other(_graph,
                                                      cursor[vertex].edge,
                                                      vertex);

        d_graph_internal_cursor_next(_graph,
                                     vertex,
                                     _walk,
                                     &cursor[vertex]);

        // an edge back to a vertex on the path closes a cycle
        if (colour[other] == 1u)
        {
            status = d_container_status_of(D_CONTAINER_STATUS_CYCLE);
        }
        else if (colour[other] == 0u)
        {
            colour[other] = 1u;
            cursor[other] = d_graph_internal_cursor_begin(_graph,
                                                          other,
                                                          _walk);
            stack[top]    = other;
            top          += 1u;
        }
    }

    free(colour);
    free(cursor);
    free(stack);

    return status;
}


//==============================================================================
// 2.  WEIGHTS
//==============================================================================

/*
d_graph_weight_unit
  A constant, whatever the edge.
*/
double
d_graph_weight_unit(
    const struct dj_graph*  _graph,
    struct dj_graph_edge_id _edge,
    const void*             _payload,
    void*                   _context
)
{
    (void)_graph;
    (void)_edge;
    (void)_payload;
    (void)_context;

    return 1.0;
}

/*
d_graph_weight_double
  The double is copied out rather than read through a cast, so a payload that
begins at any address is read without a misaligned access.
*/
double
d_graph_weight_double(
    const struct dj_graph*  _graph,
    struct dj_graph_edge_id _edge,
    const void*             _payload,
    void*                   _context
)
{
    double weight = 0.0;

    (void)_graph;
    (void)_edge;
    (void)_context;

    // no payload, no weight: NaN, which every search refuses
    if (!_payload)
    {
        return NAN;
    }

    memcpy(&weight,
           _payload,
           sizeof(double));

    return weight;
}


//==============================================================================
// 3.  SEARCHES
//==============================================================================

/*
d_graph_paths_bfs
  A breadth-first search reaches each vertex first along a path of fewest
edges, so the edge that discovers a vertex is its path's last.
*/
dj_container_status_t
d_graph_paths_bfs(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _source,
    enum dj_graph_direction   _direction,
    struct dj_graph_paths**   _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    uint32_t              walk   = D_INTERNAL_GRAPH_WALK_OUT;
    dj_container_status_t status = d_graph_internal_paths_args(_graph,
                                                               _source,
                                                               _direction,
                                                               &walk);

    // the arguments every search checks
    if (d_container_failed(status))
    {
        return status;
    }

    struct dj_graph_paths* paths = NULL;

    status = d_graph_internal_paths_new(_graph,
                                        _source.index,
                                        &paths);

    // nothing searched without somewhere to keep it
    if (d_container_failed(status))
    {
        return status;
    }

    uint32_t* queue = (uint32_t*)malloc(paths->bound * sizeof(uint32_t));

    // the queue, as long as the vertices made
    if (!queue)
    {
        d_graph_paths_free(paths);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    uint32_t head = 0u;
    uint32_t tail = 1u;

    queue[0] = _source.index;

    // each vertex in the order it was reached
    while (head < tail)
    {
        const uint32_t vertex = queue[head];
        struct dj_graph_cursor cursor = d_graph_internal_cursor_begin(_graph,
                                                                      vertex,
                                                                      walk);

        head += 1u;

        // each edge to a vertex not yet reached is that vertex's path
        for (;
             cursor.edge != D_INTERNAL_GRAPH_NIL;
             d_graph_internal_cursor_next(_graph,
                                          vertex,
                                          walk,
                                          &cursor))
        {
            const uint32_t other = d_graph_internal_other(_graph,
                                                          cursor.edge,
                                                          vertex);

            if (paths->reached[other] != 0u)
            {
                continue;
            }

            d_graph_internal_paths_set(_graph,
                                       paths,
                                       other,
                                       paths->distance[vertex] + 1.0,
                                       cursor.edge,
                                       vertex);
            queue[tail] = other;
            tail       += 1u;
        }
    }

    free(queue);
    *_out = paths;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Relaxes one edge, one way: where the near end is reached and the far
 *        end is reached more cheaply through it, the far end takes the edge.
 *
 * @param[in]     _graph   the graph.
 * @param[in,out] _paths   the paths.
 * @param[in]     _edge    the edge's slot.
 * @param[in]     _near    the end it is taken from.
 * @param[in]     _far     the end it leads to.
 * @param[in]     _weight  its weight.
 * @return `true` if the far end's path changed.
 */
static
bool
d_graph_internal_relax(
    const struct dj_graph* _graph,
    struct dj_graph_paths* _paths,
    uint32_t               _edge,
    uint32_t               _near,
    uint32_t               _far,
    double                 _weight
)
{
    // only a reached vertex extends a path
    if (_paths->reached[_near] == 0u)
    {
        return false;
    }

    const double distance = _paths->distance[_near] + _weight;

    // a vertex not yet reached, or reached at a greater distance
    if ( (_paths->reached[_far] == 0u) ||
         (distance < _paths->distance[_far]) )
    {
        d_graph_internal_paths_set(_graph,
                                   _paths,
                                   _far,
                                   distance,
                                   _edge,
                                   _near);

        return true;
    }

    return false;
}

/**
 * @brief Dijkstra's search from a source, into paths made for it.
 *
 * @param[in]     _graph    the graph.
 * @param[in]     _source   the source's slot.
 * @param[in]     _walk     the walk, as the graph reads it.
 * @param[in]     _weight   the weight function.
 * @param[in]     _context  its context.
 * @param[in,out] _paths    the paths, which reach the source alone.
 * @return D_CONTAINER_STATUS_OK; INVALID_ARGUMENT for a weight that is NaN,
 *         infinite or below zero; NO_MEMORY where the marks or the queue
 *         cannot be had.
 *
 * The queue holds a vertex once for each time its distance fell; a vertex is
 * settled the first time it comes off the queue, at its least distance, and
 * its later entries are skipped.
 */
static
dj_container_status_t
d_graph_internal_dijkstra_run(
    const struct dj_graph* _graph,
    uint32_t               _source,
    uint32_t               _walk,
    dj_graph_weight_fn     _weight,
    void*                  _context,
    struct dj_graph_paths* _paths
)
{
    unsigned char*        settled =
        (unsigned char*)calloc(_paths->bound,
                               sizeof(unsigned char));
    struct dj_graph_heap  heap    = { NULL, 0u, 0u, 0u };
    dj_container_status_t status  =
        d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);

    // the source first, where the marks could be had
    if (settled)
    {
        status = d_graph_internal_heap_push(&heap,
                                            0.0,
                                            _source);
    }

    // the nearest unsettled vertex, each time, until none is queued
    while ( (d_container_ok(status)) &&
            (heap.size > 0u) )
    {
        const struct dj_graph_heap_entry entry =
            d_graph_internal_heap_pop(&heap);

        // an entry left behind by a shorter path found later
        if (settled[entry.vertex] != 0u)
        {
            continue;
        }

        settled[entry.vertex] = 1u;

        struct dj_graph_cursor cursor =
            d_graph_internal_cursor_begin(_graph,
                                          entry.vertex,
                                          _walk);

        // each edge from it, weighed, may shorten its other end's path
        for (;
             ( (cursor.edge != D_INTERNAL_GRAPH_NIL) &&
               (d_container_ok(status)) );
             d_graph_internal_cursor_next(_graph,
                                          entry.vertex,
                                          _walk,
                                          &cursor))
        {
            const uint32_t other  = d_graph_internal_other(_graph,
                                                           cursor.edge,
                                                           entry.vertex);
            double         weight = 0.0;

            status = d_graph_internal_weigh(_graph,
                                            _weight,
                                            _context,
                                            cursor.edge,
                                            &weight);

            // a weight below zero breaks the algorithm's promise
            if ( (d_container_ok(status)) &&
                 (weight < 0.0) )
            {
                status =
                    d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
            }

            // a settled vertex keeps its path; another may take this edge
            if ( (d_container_ok(status))  &&
                 (settled[other] == 0u)    &&
                 (d_graph_internal_relax(_graph,
                                         _paths,
                                         cursor.edge,
                                         entry.vertex,
                                         other,
                                         weight)) )
            {
                status = d_graph_internal_heap_push(&heap,
                                                    _paths->distance[other],
                                                    other);
            }
        }
    }

    free(settled);
    free(heap.entries);

    return status;
}

/*
d_graph_paths_dijkstra
  The search itself is d_graph_internal_dijkstra_run's. Every weight is checked
as it is read, and a refused one ends the search with nothing kept.
*/
dj_container_status_t
d_graph_paths_dijkstra(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _source,
    enum dj_graph_direction   _direction,
    dj_graph_weight_fn        _weight,
    void*                     _context,
    struct dj_graph_paths**   _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_weight)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    uint32_t              walk   = D_INTERNAL_GRAPH_WALK_OUT;
    dj_container_status_t status = d_graph_internal_paths_args(_graph,
                                                               _source,
                                                               _direction,
                                                               &walk);

    // the arguments every search checks
    if (d_container_failed(status))
    {
        return status;
    }

    struct dj_graph_paths* paths = NULL;

    status = d_graph_internal_paths_new(_graph,
                                        _source.index,
                                        &paths);

    // nothing searched without somewhere to keep it
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_graph_internal_dijkstra_run(_graph,
                                           _source.index,
                                           walk,
                                           _weight,
                                           _context,
                                           paths);

    // a refused weight, or no room, keeps nothing
    if (d_container_failed(status))
    {
        d_graph_paths_free(paths);

        return status;
    }

    *_out = paths;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief One Bellman-Ford round: every edge relaxed each way the walk takes
 *        it.
 *
 * @param[in]     _graph    the graph.
 * @param[in,out] _paths    the paths.
 * @param[in]     _walk     the walk, as the graph reads it.
 * @param[in]     _weight   the weight function.
 * @param[in]     _context  its context.
 * @param[out]    _changed  receives whether any path changed.
 * @return D_CONTAINER_STATUS_OK; INVALID_ARGUMENT for a weight that is NaN or
 *         infinite.
 */
static
dj_container_status_t
d_graph_internal_bellman_round(
    const struct dj_graph* _graph,
    struct dj_graph_paths* _paths,
    uint32_t               _walk,
    dj_graph_weight_fn     _weight,
    void*                  _context,
    bool*                  _changed
)
{
    uint32_t edge = _graph->edges.first;

    *_changed = false;

    // each edge in the graph, once
    while (edge != D_INTERNAL_GRAPH_NIL)
    {
        const struct dj_graph_edge_slot* slot = d_graph_internal_edge(_graph,
                                                                      edge);
        double                           weight = 0.0;
        const dj_container_status_t      status =
            d_graph_internal_weigh(_graph,
                                   _weight,
                                   _context,
                                   edge,
                                   &weight);

        if (d_container_failed(status))
        {
            return status;
        }

        // along it, unless the walk goes only against it
        if ( (_walk != D_INTERNAL_GRAPH_WALK_IN) &&
             (d_graph_internal_relax(_graph,
                                     _paths,
                                     edge,
                                     slot->source,
                                     slot->target,
                                     weight)) )
        {
            *_changed = true;
        }

        // against it, unless the walk goes only along it
        if ( (_walk != D_INTERNAL_GRAPH_WALK_OUT) &&
             (d_graph_internal_relax(_graph,
                                     _paths,
                                     edge,
                                     slot->target,
                                     slot->source,
                                     weight)) )
        {
            *_changed = true;
        }

        edge = slot->head.next;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_paths_bellman_ford
  A shortest path without a negative cycle has at most one edge fewer than
there are vertices, so that many rounds of relaxing every edge find them all;
the rounds stop early once one changes nothing. A round after them that still
changes a path proves a negative cycle the source reaches.
*/
dj_container_status_t
d_graph_paths_bellman_ford(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _source,
    enum dj_graph_direction   _direction,
    dj_graph_weight_fn        _weight,
    void*                     _context,
    struct dj_graph_paths**   _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_weight)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    uint32_t              walk   = D_INTERNAL_GRAPH_WALK_OUT;
    dj_container_status_t status = d_graph_internal_paths_args(_graph,
                                                               _source,
                                                               _direction,
                                                               &walk);

    // the arguments every search checks
    if (d_container_failed(status))
    {
        return status;
    }

    struct dj_graph_paths* paths = NULL;

    status = d_graph_internal_paths_new(_graph,
                                        _source.index,
                                        &paths);

    // nothing searched without somewhere to keep it
    if (d_container_failed(status))
    {
        return status;
    }

    bool     changed = true;
    uint32_t round   = 1u;

    // up to one round fewer than the vertices, while each changes something
    while ( (d_container_ok(status))  &&
            (changed)                 &&
            (round < _graph->vertices.count) )
    {
        status = d_graph_internal_bellman_round(_graph,
                                                paths,
                                                walk,
                                                _weight,
                                                _context,
                                                &changed);
        round += 1u;
    }

    // one more round, if the last still changed something, tests for a cycle
    if ( (d_container_ok(status)) &&
         (changed) )
    {
        status = d_graph_internal_bellman_round(_graph,
                                                paths,
                                                walk,
                                                _weight,
                                                _context,
                                                &changed);

        if ( (d_container_ok(status)) &&
             (changed) )
        {
            status = d_container_status_of(D_CONTAINER_STATUS_CYCLE);
        }
    }

    // a refused weight, or a negative cycle, keeps nothing
    if (d_container_failed(status))
    {
        d_graph_paths_free(paths);

        return status;
    }

    *_out = paths;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief The shortest paths a graph without a cycle gives from a source,
 *        into paths made for it.
 *
 * @param[in]     _graph    the graph, directed.
 * @param[in]     _source   the source's slot.
 * @param[in]     _walk     the walk, out or in.
 * @param[in]     _weight   the weight function.
 * @param[in]     _context  its context.
 * @param[in,out] _paths    the paths, which reach the source alone.
 * @return D_CONTAINER_STATUS_OK; CYCLE where the source reaches one;
 *         INVALID_ARGUMENT for a weight that is NaN or infinite; NO_MEMORY
 *         where the order cannot be had.
 *
 * Taken in topological order, every vertex is final before any edge leaving
 * it is relaxed, so one pass over the edges suffices, whatever their signs.
 */
static
dj_container_status_t
d_graph_internal_dag_run(
    const struct dj_graph* _graph,
    uint32_t               _source,
    uint32_t               _walk,
    dj_graph_weight_fn     _weight,
    void*                  _context,
    struct dj_graph_paths* _paths
)
{
    uint32_t*             order  = (uint32_t*)malloc(_paths->bound *
                                                     sizeof(uint32_t));
    uint32_t              count  = 0u;
    dj_container_status_t status =
        d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);

    // the order the source's reach finishes in, where there is room for it
    if (order)
    {
        status = d_graph_internal_dag_order(_graph,
                                            _source,
                                            _walk,
                                            order,
                                            &count);
    }

    // the finishing order backwards: each vertex before all it leads to
    while ( (d_container_ok(status)) &&
            (count > 0u) )
    {
        count -= 1u;

        const uint32_t         vertex = order[count];
        struct dj_graph_cursor cursor = d_graph_internal_cursor_begin(_graph,
                                                                      vertex,
                                                                      _walk);

        // each edge from it, weighed, may shorten its other end's path
        for (;
             ( (cursor.edge != D_INTERNAL_GRAPH_NIL) &&
               (d_container_ok(status)) );
             d_graph_internal_cursor_next(_graph,
                                          vertex,
                                          _walk,
                                          &cursor))
        {
            double weight = 0.0;

            status = d_graph_internal_weigh(_graph,
                                            _weight,
                                            _context,
                                            cursor.edge,
                                            &weight);

            if (d_container_ok(status))
            {
                (void)d_graph_internal_relax(_graph,
                                             _paths,
                                             cursor.edge,
                                             vertex,
                                             d_graph_internal_other(_graph,
                                                                    cursor.edge,
                                                                    vertex),
                                             weight);
            }
        }
    }

    free(order);

    return status;
}

/*
d_graph_paths_dag
  Only a direction can be ordered, so a walk both ways is refused before
anything is made; the pass itself is d_graph_internal_dag_run's.
*/
dj_container_status_t
d_graph_paths_dag(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _source,
    enum dj_graph_direction   _direction,
    dj_graph_weight_fn        _weight,
    void*                     _context,
    struct dj_graph_paths**   _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_weight)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    uint32_t              walk   = D_INTERNAL_GRAPH_WALK_OUT;
    dj_container_status_t status = d_graph_internal_paths_args(_graph,
                                                               _source,
                                                               _direction,
                                                               &walk);

    // the arguments every search checks
    if (d_container_failed(status))
    {
        return status;
    }

    // a topological order needs a direction to follow
    if (walk == D_INTERNAL_GRAPH_WALK_BOTH)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    struct dj_graph_paths* paths = NULL;

    status = d_graph_internal_paths_new(_graph,
                                        _source.index,
                                        &paths);

    // nothing searched without somewhere to keep it
    if (d_container_failed(status))
    {
        return status;
    }

    status = d_graph_internal_dag_run(_graph,
                                      _source.index,
                                      walk,
                                      _weight,
                                      _context,
                                      paths);

    // a cycle, a refused weight, or no room, keeps nothing
    if (d_container_failed(status))
    {
        d_graph_paths_free(paths);

        return status;
    }

    *_out = paths;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 4.  READING PATHS
//==============================================================================

/**
 * @brief Whether paths reached a vertex, by the handle it had then.
 *
 * @param[in] _paths   the paths.
 * @param[in] _vertex  the handle.
 * @return `true` if the slot held that vertex then, and it was reached.
 */
static
bool
d_graph_internal_paths_has(
    const struct dj_graph_paths* _paths,
    struct dj_graph_vertex_id    _vertex
)
{
    return ( ((size_t)_vertex.index < _paths->bound)                    &&
             (_vertex.generation != 0u)                                 &&
             (_paths->generation[_vertex.index] == _vertex.generation)  &&
             (_paths->reached[_vertex.index] != 0u) );
}

/**
 * @brief The edges on a reached vertex's path, counted back to the source.
 *
 * @param[in] _paths   the paths.
 * @param[in] _vertex  the vertex's slot, reached.
 * @return the count.
 */
static
size_t
d_graph_internal_paths_length(
    const struct dj_graph_paths* _paths,
    uint32_t                     _vertex
)
{
    size_t   length = 0u;
    uint32_t vertex = _vertex;

    // one parent at a time, back to the source, which has none
    while (_paths->parent[vertex] != D_INTERNAL_GRAPH_NIL)
    {
        vertex  = _paths->parent[vertex];
        length += 1u;
    }

    return length;
}

/*
d_graph_paths_source
  The handle kept when the paths were made.
*/
struct dj_graph_vertex_id
d_graph_paths_source(
    const struct dj_graph_paths* _paths
)
{
    return (_paths) ? _paths->source : d_graph_vertex_none();
}

/*
d_graph_paths_reached
  The handle is checked against the generation its slot had then, so a vertex
added later in a reused slot is not mistaken for the one reached.
*/
dj_container_status_t
d_graph_paths_reached(
    const struct dj_graph_paths* _paths,
    struct dj_graph_vertex_id    _vertex
)
{
    // paths to ask about
    if (!_paths)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_container_status_of(d_graph_internal_paths_has(_paths,
                                                            _vertex)
                                     ? D_CONTAINER_STATUS_OK
                                     : D_CONTAINER_STATUS_NO);
}

/*
d_graph_paths_distance
  The distance the search left.
*/
dj_container_status_t
d_graph_paths_distance(
    const struct dj_graph_paths* _paths,
    struct dj_graph_vertex_id    _vertex,
    double*                      _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0.0;

    if (!_paths)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // only a reached vertex has a distance
    if (!d_graph_internal_paths_has(_paths,
                                    _vertex))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    *_out = _paths->distance[_vertex.index];

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_paths_hops
  Counted along the parents, which is the path the other readers give.
*/
dj_container_status_t
d_graph_paths_hops(
    const struct dj_graph_paths* _paths,
    struct dj_graph_vertex_id    _vertex,
    size_t*                      _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0u;

    if (!_paths)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // only a reached vertex has a path
    if (!d_graph_internal_paths_has(_paths,
                                    _vertex))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    *_out = d_graph_internal_paths_length(_paths,
                                          _vertex.index);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_paths_edge_to
  The edge kept with its generation, so its handle is the one it had then.
*/
dj_container_status_t
d_graph_paths_edge_to(
    const struct dj_graph_paths* _paths,
    struct dj_graph_vertex_id    _vertex,
    struct dj_graph_edge_id*     _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_edge_none();

    if (!_paths)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a vertex not reached, or the source, which no edge arrives at
    if ( (!d_graph_internal_paths_has(_paths,
                                      _vertex)) ||
         (_paths->edge[_vertex.index] == D_INTERNAL_GRAPH_NIL) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    _out->index      = _paths->edge[_vertex.index];
    _out->generation = _paths->edge_gen[_vertex.index];

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_paths_path
  The path is counted first, so the capacity is checked before anything is
written; then its edges are written from the end back, one parent at a time.
*/
dj_container_status_t
d_graph_paths_path(
    const struct dj_graph_paths* _paths,
    struct dj_graph_vertex_id    _vertex,
    struct dj_graph_edge_id*     _out,
    size_t                       _capacity,
    size_t*                      _count
)
{
    // the count is cleared before anything can fail
    if (!_count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_count = 0u;

    if ( (!_paths) ||
         ( (!_out) &&
           (_capacity > 0u) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // only a reached vertex has a path
    if (!d_graph_internal_paths_has(_paths,
                                    _vertex))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    const size_t length = d_graph_internal_paths_length(_paths,
                                                        _vertex.index);

    // the path must fit the caller's buffer
    if (length > _capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    size_t   at     = length;
    uint32_t vertex = _vertex.index;

    // each edge, from the last back to the first
    while (at > 0u)
    {
        at                   -= 1u;
        _out[at].index        = _paths->edge[vertex];
        _out[at].generation   = _paths->edge_gen[vertex];
        vertex                = _paths->parent[vertex];
    }

    *_count = length;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_paths_vertices
  As d_graph_paths_path, with the vertices: one more than the edges.
*/
dj_container_status_t
d_graph_paths_vertices(
    const struct dj_graph_paths* _paths,
    struct dj_graph_vertex_id    _vertex,
    struct dj_graph_vertex_id*   _out,
    size_t                       _capacity,
    size_t*                      _count
)
{
    // the count is cleared before anything can fail
    if (!_count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_count = 0u;

    if ( (!_paths) ||
         ( (!_out) &&
           (_capacity > 0u) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // only a reached vertex has a path
    if (!d_graph_internal_paths_has(_paths,
                                    _vertex))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    const size_t length = d_graph_internal_paths_length(_paths,
                                                        _vertex.index) + 1u;

    // the path's vertices must fit the caller's buffer
    if (length > _capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    size_t   at     = length;
    uint32_t vertex = _vertex.index;

    // each vertex, from the last back to the source
    while (at > 0u)
    {
        at                 -= 1u;
        _out[at].index      = vertex;
        _out[at].generation = _paths->generation[vertex];
        vertex              = _paths->parent[vertex];
    }

    *_count = length;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_paths_free
  Every array, then the paths; paths made partway free as well, their missing
arrays NULL.
*/
void
d_graph_paths_free(
    struct dj_graph_paths* _paths
)
{
    // nothing to free
    if (!_paths)
    {
        return;
    }

    free(_paths->reached);
    free(_paths->distance);
    free(_paths->edge);
    free(_paths->edge_gen);
    free(_paths->parent);
    free(_paths->generation);
    free(_paths);

    return;
}
