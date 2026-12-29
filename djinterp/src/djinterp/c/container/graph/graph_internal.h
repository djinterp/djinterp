/*******************************************************************************
* djinterp [container]                                          graph_internal.h
*
*   The graph's insides, for its own sources alone: graph.c, which builds and
* changes a dj_graph, and graph_traverse.c, graph_algo.c and graph_path.c,
* which walk one. Nothing installs it, and nothing outside this folder
* includes it.
*   A graph holds two pools, one of vertex slots and one of edge slots. A slot
* begins with the same head in both: its generation, its state, and its links
* in the pool's list of live elements (in the order they were added) or in its
* list of free slots. A vertex slot adds the heads and tails of its two edge
* lists, the edges leaving it and the edges entering it; an edge slot adds its
* endpoints and its links in each of those lists. Payloads live apart from the
* slots, in blocks of D_INTERNAL_GRAPH_CHUNK_SLOTS that never move, which is
* what keeps a payload's address stable while its element lives.
*
* HOW TO USE
* ----------
*   Include it from a graph source, after the public header it serves:
* d_graph_internal_vertex and d_graph_internal_edge reach a slot by index, and
* a dj_graph_cursor walks a vertex's edges one way, the other, or both.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/graph/graph_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Indices and blocks
         1.  D_INTERNAL_GRAPH_NIL
         2.  D_INTERNAL_GRAPH_CHUNK_SHIFT
         3.  D_INTERNAL_GRAPH_CHUNK_SLOTS
         4.  D_INTERNAL_GRAPH_FIRST_CAPACITY
    2.  Slot states
         1.  D_INTERNAL_GRAPH_SLOT_FREE
         2.  D_INTERNAL_GRAPH_SLOT_LIVE
         3.  D_INTERNAL_GRAPH_SLOT_RETIRED
    3.  Walks
         1.  D_INTERNAL_GRAPH_WALK_OUT
         2.  D_INTERNAL_GRAPH_WALK_IN
         3.  D_INTERNAL_GRAPH_WALK_BOTH
2.  TYPES
    -----
    1.  Slots
         1.  dj_graph_slot
         2.  dj_graph_vertex_slot
         3.  dj_graph_edge_slot
    2.  The pools and the graph
         1.  dj_graph_pool
         2.  dj_graph
    3.  Cursors
         1.  dj_graph_cursor
3.  ACCESS
    ------
    1.  Slots and handles
         1.  d_graph_internal_slot
         2.  d_graph_internal_vertex
         3.  d_graph_internal_edge
         4.  d_graph_internal_live
         5.  d_graph_internal_vertex_id
         6.  d_graph_internal_edge_id
         7.  d_graph_internal_payload
    2.  Walking a vertex's edges
         1.  d_graph_internal_walk_of
         2.  d_graph_internal_skip_loops
         3.  d_graph_internal_cursor_begin
         4.  d_graph_internal_cursor_next
         5.  d_graph_internal_other
*/

#ifndef DJINTERP_C_CONTAINER_GRAPH_INTERNAL_H
#define DJINTERP_C_CONTAINER_GRAPH_INTERNAL_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/container/graph/graph.h"  // dj_graph
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    Indices and blocks
//------------------------------------------------------------------------------
// 1.1.1
// D_INTERNAL_GRAPH_NIL
//   constant: the index that names no slot, ending every list.
#define D_INTERNAL_GRAPH_NIL 0xFFFFFFFFu

// 1.1.2
// D_INTERNAL_GRAPH_CHUNK_SHIFT
//   constant: log2 of D_INTERNAL_GRAPH_CHUNK_SLOTS: an index shifted right by
// it is its payload's block.
#define D_INTERNAL_GRAPH_CHUNK_SHIFT 6u

// 1.1.3
// D_INTERNAL_GRAPH_CHUNK_SLOTS
//   constant: the payloads one block holds.
#define D_INTERNAL_GRAPH_CHUNK_SLOTS (1u << D_INTERNAL_GRAPH_CHUNK_SHIFT)

// 1.1.4
// D_INTERNAL_GRAPH_FIRST_CAPACITY
//   constant: the slots a pool first allocates; it doubles from there.
#define D_INTERNAL_GRAPH_FIRST_CAPACITY 8u

// 1.2    Slot states
//------------------------------------------------------------------------------
// 1.2.1
// D_INTERNAL_GRAPH_SLOT_FREE
//   constant: a slot on its pool's free list, its generation its last
// occupant's.
#define D_INTERNAL_GRAPH_SLOT_FREE 0u

// 1.2.2
// D_INTERNAL_GRAPH_SLOT_LIVE
//   constant: a slot a vertex or an edge holds.
#define D_INTERNAL_GRAPH_SLOT_LIVE 1u

// 1.2.3
// D_INTERNAL_GRAPH_SLOT_RETIRED
//   constant: a slot whose generation is spent: it is never reused, so no
// handle of its past occupants can name a later one.
#define D_INTERNAL_GRAPH_SLOT_RETIRED 2u

// 1.3    Walks
//------------------------------------------------------------------------------
// 1.3.1
// D_INTERNAL_GRAPH_WALK_OUT
//   constant: a walk of the edges that leave a vertex: its out-list.
#define D_INTERNAL_GRAPH_WALK_OUT 0u

// 1.3.2
// D_INTERNAL_GRAPH_WALK_IN
//   constant: a walk of the edges that enter a vertex: its in-list.
#define D_INTERNAL_GRAPH_WALK_IN 1u

// 1.3.3
// D_INTERNAL_GRAPH_WALK_BOTH
//   constant: a walk of every edge at a vertex once: its out-list, then its
// in-list without the self-loops the out-list gave.
#define D_INTERNAL_GRAPH_WALK_BOTH 2u


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    Slots
//------------------------------------------------------------------------------
// 2.1.1
// dj_graph_slot
//   struct: the head every vertex slot and edge slot begins with.
struct dj_graph_slot
{
    uint32_t generation;  // the occupant's, or the last one's
    uint32_t state;       // D_INTERNAL_GRAPH_SLOT_*
    uint32_t prev;        // live: the element added before it
    uint32_t next;        // live: the element added after it; free: the next
                          // free slot
};

// 2.1.2
// dj_graph_vertex_slot
//   struct: a vertex: its head, its two edge lists, and the mark a search
// leaves on it.
struct dj_graph_vertex_slot
{
    struct dj_graph_slot head;
    uint32_t             out_first;  // the first edge leaving it
    uint32_t             out_last;   // the last edge leaving it
    uint32_t             in_first;   // the first edge entering it
    uint32_t             in_last;    // the last edge entering it
    uint32_t             out_count;  // the edges leaving it
    uint32_t             in_count;   // the edges entering it
    uint32_t             mark;       // the epoch of the search that last
                                     // reached it
};

// 2.1.3
// dj_graph_edge_slot
//   struct: an edge: its head, its endpoints, and its links in its source's
// out-list and its target's in-list.
struct dj_graph_edge_slot
{
    struct dj_graph_slot head;
    uint32_t             source;    // the endpoint given first
    uint32_t             target;    // the endpoint given second
    uint32_t             out_prev;  // in the source's out-list
    uint32_t             out_next;
    uint32_t             in_prev;   // in the target's in-list
    uint32_t             in_next;
};

// 2.2    The pools and the graph
//------------------------------------------------------------------------------
// 2.2.1
// dj_graph_pool
//   struct: the slots of one kind of element, and their payloads' blocks.
struct dj_graph_pool
{
    unsigned char*  slots;         // capacity slots of slot_size bytes
    unsigned char** chunks;        // the payloads' blocks
    size_t          slot_size;     // sizeof one slot
    size_t          payload_size;  // one payload's bytes; 0: no blocks
    size_t          chunk_count;   // the blocks allocated
    size_t          chunk_room;    // the entries chunks has room for
    uint32_t        capacity;      // the slots allocated
    uint32_t        bound;         // the slots made: every index below it
    uint32_t        count;         // the live elements
    uint32_t        first;         // the live element added first
    uint32_t        last;          // the live element added last
    uint32_t        free_head;     // the free slot reused next
};

// 2.2.2
// dj_graph
//   struct: the graph: its pools, the options it was made with, and the
// stack and epoch its own searches use.
struct dj_graph
{
    struct dj_graph_pool    vertices;
    struct dj_graph_pool    edges;
    struct dj_graph_options options;
    uint32_t*               stack;       // the acyclic check's search stack
    uint32_t                stack_room;  // its entries
    uint32_t                epoch;       // the mark the next search leaves
};

// 2.3    Cursors
//------------------------------------------------------------------------------
// 2.3.1
// dj_graph_cursor
//   struct: a place in a walk of a vertex's edges.
struct dj_graph_cursor
{
    uint32_t edge;  // the current edge; D_INTERNAL_GRAPH_NIL at the end
    uint32_t list;  // the list it is in: D_INTERNAL_GRAPH_WALK_OUT or _IN
};


//==============================================================================
// 3.  ACCESS
//==============================================================================

// 3.1    Slots and handles
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief The head of a pool's slot.
 *
 * @param[in] _pool   the pool.
 * @param[in] _index  the slot, below the pool's bound.
 * @return the slot's head.
 */
D_STATIC_INLINE
struct dj_graph_slot*
d_graph_internal_slot(
    const struct dj_graph_pool* _pool,
    uint32_t                    _index
)
{
    return (struct dj_graph_slot*)(void*)(_pool->slots +
                                          ((size_t)_index * _pool->slot_size));
}

// 3.1.2
/**
 * @brief A vertex slot.
 *
 * @param[in] _graph  the graph.
 * @param[in] _index  the slot, below the vertices' bound.
 * @return the slot.
 */
D_STATIC_INLINE
struct dj_graph_vertex_slot*
d_graph_internal_vertex(
    const struct dj_graph* _graph,
    uint32_t               _index
)
{
    return (struct dj_graph_vertex_slot*)(void*)d_graph_internal_slot(
                                                    &_graph->vertices,
                                                    _index);
}

// 3.1.3
/**
 * @brief An edge slot.
 *
 * @param[in] _graph  the graph.
 * @param[in] _index  the slot, below the edges' bound.
 * @return the slot.
 */
D_STATIC_INLINE
struct dj_graph_edge_slot*
d_graph_internal_edge(
    const struct dj_graph* _graph,
    uint32_t               _index
)
{
    return (struct dj_graph_edge_slot*)(void*)d_graph_internal_slot(
                                                  &_graph->edges,
                                                  _index);
}

// 3.1.4
/**
 * @brief Whether an index and a generation name a live element of a pool.
 *
 * @param[in] _pool        the pool.
 * @param[in] _index       the slot.
 * @param[in] _generation  the generation the handle carries.
 * @return `true` if the slot exists, is live, and has that generation.
 */
D_STATIC_INLINE
bool
d_graph_internal_live(
    const struct dj_graph_pool* _pool,
    uint32_t                    _index,
    uint32_t                    _generation
)
{
    // past the slots made, nothing lives
    if (_index >= _pool->bound)
    {
        return false;
    }

    const struct dj_graph_slot* slot = d_graph_internal_slot(_pool,
                                                             _index);

    return ( (slot->state == D_INTERNAL_GRAPH_SLOT_LIVE) &&
             (slot->generation == _generation) );
}

// 3.1.5
/**
 * @brief The handle of the vertex in a slot.
 *
 * @param[in] _graph  the graph.
 * @param[in] _index  the slot, which a vertex holds.
 * @return the vertex's handle.
 */
D_STATIC_INLINE
struct dj_graph_vertex_id
d_graph_internal_vertex_id(
    const struct dj_graph* _graph,
    uint32_t               _index
)
{
    struct dj_graph_vertex_id id = { _index, 0u };

    id.generation = d_graph_internal_slot(&_graph->vertices,
                                          _index)->generation;

    return id;
}

// 3.1.6
/**
 * @brief The handle of the edge in a slot.
 *
 * @param[in] _graph  the graph.
 * @param[in] _index  the slot, which an edge holds.
 * @return the edge's handle.
 */
D_STATIC_INLINE
struct dj_graph_edge_id
d_graph_internal_edge_id(
    const struct dj_graph* _graph,
    uint32_t               _index
)
{
    struct dj_graph_edge_id id = { _index, 0u };

    id.generation = d_graph_internal_slot(&_graph->edges,
                                          _index)->generation;

    return id;
}

// 3.1.7
/**
 * @brief The address of a slot's payload.
 *
 * @param[in] _pool   the pool, whose payloads have a size.
 * @param[in] _index  the slot, below the pool's bound.
 * @return the payload's address, which moves only when its block is freed.
 */
D_STATIC_INLINE
void*
d_graph_internal_payload(
    const struct dj_graph_pool* _pool,
    uint32_t                    _index
)
{
    const size_t block  = (size_t)(_index >> D_INTERNAL_GRAPH_CHUNK_SHIFT);
    const size_t offset = (size_t)(_index &
                                   (D_INTERNAL_GRAPH_CHUNK_SLOTS - 1u));

    return (void*)(_pool->chunks[block] + (offset * _pool->payload_size));
}

// 3.2    Walking a vertex's edges
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief The walk a direction asks of a graph: a directed graph walks the list
 *        it names, an undirected one every edge at the vertex.
 *
 * @param[in] _graph  the graph.
 * @param[in] _walk   D_INTERNAL_GRAPH_WALK_OUT, _IN or _BOTH.
 * @return the walk to take.
 */
D_STATIC_INLINE
uint32_t
d_graph_internal_walk_of(
    const struct dj_graph* _graph,
    uint32_t               _walk
)
{
    // an undirected edge leaves and enters both its endpoints
    if ((_graph->options.flags & D_GRAPH_FLAG_UNDIRECTED) != 0u)
    {
        return D_INTERNAL_GRAPH_WALK_BOTH;
    }

    return _walk;
}

// 3.2.2
/**
 * @brief The first edge of a vertex's in-list, from a given one on, that a
 *        walk of both lists gives: the first that is not a self-loop.
 *
 * @param[in] _graph  the graph.
 * @param[in] _edge   the in-list edge to start at, or D_INTERNAL_GRAPH_NIL.
 * @return the edge, or D_INTERNAL_GRAPH_NIL if none is left.
 */
D_STATIC_INLINE
uint32_t
d_graph_internal_skip_loops(
    const struct dj_graph* _graph,
    uint32_t               _edge
)
{
    uint32_t edge = _edge;

    // a self-loop is in the out-list too, which gave it already
    while (edge != D_INTERNAL_GRAPH_NIL)
    {
        const struct dj_graph_edge_slot* slot = d_graph_internal_edge(_graph,
                                                                      edge);

        if (slot->source != slot->target)
        {
            break;
        }

        edge = slot->in_next;
    }

    return edge;
}

// 3.2.3
/**
 * @brief Starts a walk of a vertex's edges.
 *
 * @param[in] _graph   the graph.
 * @param[in] _vertex  the vertex's slot, which a vertex holds.
 * @param[in] _walk    the walk, as d_graph_internal_walk_of gives it.
 * @return a cursor at the walk's first edge, or at its end.
 */
D_STATIC_INLINE
struct dj_graph_cursor
d_graph_internal_cursor_begin(
    const struct dj_graph* _graph,
    uint32_t               _vertex,
    uint32_t               _walk
)
{
    const struct dj_graph_vertex_slot* slot = d_graph_internal_vertex(_graph,
                                                                      _vertex);
    struct dj_graph_cursor cursor = { D_INTERNAL_GRAPH_NIL,
                                      D_INTERNAL_GRAPH_WALK_OUT };

    // a walk of the in-list alone starts there
    if (_walk == D_INTERNAL_GRAPH_WALK_IN)
    {
        cursor.edge = slot->in_first;
        cursor.list = D_INTERNAL_GRAPH_WALK_IN;

        return cursor;
    }

    cursor.edge = slot->out_first;

    // a walk of both lists goes on to the in-list once the out-list is done
    if ( (cursor.edge == D_INTERNAL_GRAPH_NIL) &&
         (_walk == D_INTERNAL_GRAPH_WALK_BOTH) )
    {
        cursor.edge = d_graph_internal_skip_loops(_graph,
                                                  slot->in_first);
        cursor.list = D_INTERNAL_GRAPH_WALK_IN;
    }

    return cursor;
}

// 3.2.4
/**
 * @brief Moves a walk of a vertex's edges on by one.
 *
 * @param[in]     _graph   the graph.
 * @param[in]     _vertex  the vertex's slot.
 * @param[in]     _walk    the walk the cursor began.
 * @param[in,out] _cursor  the cursor, not at its end.
 */
D_STATIC_INLINE
void
d_graph_internal_cursor_next(
    const struct dj_graph*  _graph,
    uint32_t                _vertex,
    uint32_t                _walk,
    struct dj_graph_cursor* _cursor
)
{
    const struct dj_graph_edge_slot* slot =
        d_graph_internal_edge(_graph,
                              _cursor->edge);

    // in the in-list, the next edge there (skipping loops in a walk of both)
    if (_cursor->list == D_INTERNAL_GRAPH_WALK_IN)
    {
        _cursor->edge = (_walk == D_INTERNAL_GRAPH_WALK_BOTH)
                            ? d_graph_internal_skip_loops(_graph,
                                                          slot->in_next)
                            : slot->in_next;

        return;
    }

    _cursor->edge = slot->out_next;

    // the out-list done, a walk of both lists turns to the in-list
    if ( (_cursor->edge == D_INTERNAL_GRAPH_NIL) &&
         (_walk == D_INTERNAL_GRAPH_WALK_BOTH) )
    {
        _cursor->edge = d_graph_internal_skip_loops(
                            _graph,
                            d_graph_internal_vertex(_graph,
                                                    _vertex)->in_first);
        _cursor->list = D_INTERNAL_GRAPH_WALK_IN;
    }

    return;
}

// 3.2.5
/**
 * @brief Where an edge met from a vertex leads: its other endpoint, or the
 *        vertex itself for a self-loop.
 *
 * @param[in] _graph   the graph.
 * @param[in] _edge    the edge's slot.
 * @param[in] _vertex  one of its endpoints' slots.
 * @return the other endpoint's slot.
 */
D_STATIC_INLINE
uint32_t
d_graph_internal_other(
    const struct dj_graph* _graph,
    uint32_t               _edge,
    uint32_t               _vertex
)
{
    const struct dj_graph_edge_slot* slot = d_graph_internal_edge(_graph,
                                                                  _edge);

    return (slot->source == _vertex) ? slot->target : slot->source;
}

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_GRAPH_INTERNAL_H
