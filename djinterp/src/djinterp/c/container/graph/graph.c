/*******************************************************************************
* djinterp [container]                                                   graph.c
*
*   The graph of graph.h: its two pools of slots, the edge lists each vertex
* keeps, and the checks a simple or acyclic graph makes before it takes an
* edge. graph_internal.h describes the layout.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/graph/graph.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/graph/graph.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // malloc, realloc, free
#include <string.h>   // memcpy, memset
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/container/container_codes.h"  // codes
#include "./graph_internal.h"  // dj_graph, the slots and the cursors
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, SIZE_MAX


D_STATIC_ASSERT(D_GRAPH_VERTEX_LIMIT == D_GRAPH_EDGE_LIMIT,
                "graph.c: both pools share one cap on the slots they make");
D_STATIC_ASSERT(D_GRAPH_VERTEX_LIMIT < D_INTERNAL_GRAPH_NIL,
                "graph.c: the cap must leave the NIL index unused");


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

/**
 * @brief Readies an empty pool.
 *
 * @param[out] _pool          the pool.
 * @param[in]  _slot_size     sizeof one of its slots.
 * @param[in]  _payload_size  one payload's bytes; 0 for none.
 */
static
void
d_internal_graph_pool_init(
    struct dj_graph_pool* _pool,
    size_t                _slot_size,
    size_t                _payload_size
)
{
    _pool->slots        = NULL;
    _pool->chunks       = NULL;
    _pool->slot_size    = _slot_size;
    _pool->payload_size = _payload_size;
    _pool->chunk_count  = 0u;
    _pool->chunk_room   = 0u;
    _pool->capacity     = 0u;
    _pool->bound        = 0u;
    _pool->count        = 0u;
    _pool->first        = D_INTERNAL_GRAPH_NIL;
    _pool->last         = D_INTERNAL_GRAPH_NIL;
    _pool->free_head    = D_INTERNAL_GRAPH_NIL;

    return;
}

/**
 * @brief Frees a pool's slots and blocks, without dropping a payload.
 *
 * @param[in,out] _pool  the pool; empty and unusable after.
 */
static
void
d_internal_graph_pool_destroy(
    struct dj_graph_pool* _pool
)
{
    // each block allocated, then the table of them
    for (size_t block = 0u; block < _pool->chunk_count; ++block)
    {
        free(_pool->chunks[block]);
    }

    free(_pool->chunks);
    free(_pool->slots);
    _pool->chunks      = NULL;
    _pool->slots       = NULL;
    _pool->chunk_count = 0u;
    _pool->chunk_room  = 0u;
    _pool->capacity    = 0u;

    return;
}

/**
 * @brief Makes room in a pool for a number of slots.
 *
 * @param[in,out] _pool      the pool.
 * @param[in]     _capacity  the slots it must have room for.
 * @return D_CONTAINER_STATUS_OK; OVERFLOW if their bytes do not fit a size_t;
 *         NO_MEMORY if the allocation fails, the pool unchanged.
 */
static
dj_container_status_t
d_internal_graph_pool_room(
    struct dj_graph_pool* _pool,
    uint32_t              _capacity
)
{
    // the room is there already
    if (_capacity <= _pool->capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // the slots' bytes must fit a size_t
    if ((size_t)_capacity > (SIZE_MAX / _pool->slot_size))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    unsigned char* slots = (unsigned char*)realloc(_pool->slots,
                                                   (size_t)_capacity *
                                                       _pool->slot_size);

    // the old slots stay as they were where the new ones cannot be had
    if (!slots)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    _pool->slots    = slots;
    _pool->capacity = _capacity;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Allocates the payload blocks a pool needs for every index below a
 *        bound.
 *
 * @param[in,out] _pool   the pool.
 * @param[in]     _bound  one past the greatest index to cover.
 * @return D_CONTAINER_STATUS_OK; OVERFLOW if the table of blocks does not fit a
 *         size_t; NO_MEMORY if an allocation fails, the blocks already made
 *         kept.
 *
 * Blocks are never moved or freed before the pool is: that is what keeps a
 * payload's address stable. Only the table that points to them grows.
 */
static
dj_container_status_t
d_internal_graph_pool_blocks(
    struct dj_graph_pool* _pool,
    uint32_t              _bound
)
{
    const size_t needed =
        (size_t)(_bound >> D_INTERNAL_GRAPH_CHUNK_SHIFT) +
        (((_bound & (D_INTERNAL_GRAPH_CHUNK_SLOTS - 1u)) != 0u) ? 1u : 0u);

    // a pool without payloads keeps no blocks
    if (_pool->payload_size == 0u)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // the table must have an entry for every block
    if (needed > _pool->chunk_room)
    {
        size_t room = (_pool->chunk_room == 0u) ? 4u : _pool->chunk_room;

        // doubled until it holds them, and still a size_t's worth of bytes
        while (room < needed)
        {
            room *= 2u;
        }

        if (room > (SIZE_MAX / sizeof(unsigned char*)))
        {
            return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
        }

        unsigned char** chunks =
            (unsigned char**)realloc((void*)_pool->chunks,
                                     room * sizeof(unsigned char*));

        // the table stays as it was where a larger one cannot be had
        if (!chunks)
        {
            return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
        }

        _pool->chunks     = chunks;
        _pool->chunk_room = room;
    }

    // each block still missing
    while (_pool->chunk_count < needed)
    {
        unsigned char* block =
            (unsigned char*)malloc((size_t)D_INTERNAL_GRAPH_CHUNK_SLOTS *
                                   _pool->payload_size);

        // the blocks made so far stay; the caller fails
        if (!block)
        {
            return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
        }

        _pool->chunks[_pool->chunk_count] = block;
        _pool->chunk_count               += 1u;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Takes a slot for a new element: a free one if there is one, else a
 *        new one, and puts it last in the live list.
 *
 * @param[in,out] _pool   the pool.
 * @param[out]    _index  receives the slot.
 * @return D_CONTAINER_STATUS_OK; FULL if the pool has made D_GRAPH_VERTEX_LIMIT
 *         slots and has none free; OVERFLOW or NO_MEMORY if it cannot grow.
 *         On a failure the pool is unchanged, but for room it gained.
 *
 * A reused slot's generation goes up by one, so the handles of its past
 * occupants no longer match; a new slot starts at generation 1, so no handle
 * of generation 0 ever matches.
 */
static
dj_container_status_t
d_internal_graph_pool_acquire(
    struct dj_graph_pool* _pool,
    uint32_t*             _index
)
{
    uint32_t index = _pool->free_head;

    // a free slot is reused before a new one is made
    if (index != D_INTERNAL_GRAPH_NIL)
    {
        struct dj_graph_slot* slot = d_internal_graph_slot(_pool,
                                                           index);

        _pool->free_head  = slot->next;
        slot->generation += 1u;
    }
    else
    {
        // the slots made are capped, so an index never reaches NIL
        if (_pool->bound >= D_GRAPH_VERTEX_LIMIT)
        {
            return d_container_status_of(D_CONTAINER_STATUS_FULL);
        }

        // a full pool doubles its room, up to the cap
        if (_pool->bound == _pool->capacity)
        {
            const uint32_t grown =
                (_pool->capacity == 0u)
                    ? D_INTERNAL_GRAPH_FIRST_CAPACITY
                    : ((_pool->capacity > (D_GRAPH_VERTEX_LIMIT / 2u))
                           ? D_GRAPH_VERTEX_LIMIT
                           : (_pool->capacity * 2u));
            const dj_container_status_t status =
                d_internal_graph_pool_room(_pool,
                                           grown);

            if (d_container_failed(status))
            {
                return status;
            }
        }

        const dj_container_status_t blocks =
            d_internal_graph_pool_blocks(_pool,
                                         _pool->bound + 1u);

        if (d_container_failed(blocks))
        {
            return blocks;
        }

        index = _pool->bound;
        d_internal_graph_slot(_pool,
                              index)->generation = 1u;
        _pool->bound += 1u;
    }

    struct dj_graph_slot* slot = d_internal_graph_slot(_pool,
                                                       index);

    slot->state = D_INTERNAL_GRAPH_SLOT_LIVE;
    slot->prev  = _pool->last;
    slot->next  = D_INTERNAL_GRAPH_NIL;

    // last in the live list
    if (_pool->last != D_INTERNAL_GRAPH_NIL)
    {
        d_internal_graph_slot(_pool,
                              _pool->last)->next = index;
    }
    else
    {
        _pool->first = index;
    }

    _pool->last   = index;
    _pool->count += 1u;
    *_index       = index;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Gives a live slot back: out of the live list, onto the free list, or
 *        retired where its generation is spent.
 *
 * @param[in,out] _pool   the pool.
 * @param[in]     _index  the slot, which a live element holds.
 */
static
void
d_internal_graph_pool_release(
    struct dj_graph_pool* _pool,
    uint32_t              _index
)
{
    struct dj_graph_slot* slot = d_internal_graph_slot(_pool,
                                                       _index);

    // its neighbours in the live list close the gap
    if (slot->prev != D_INTERNAL_GRAPH_NIL)
    {
        d_internal_graph_slot(_pool,
                              slot->prev)->next = slot->next;
    }
    else
    {
        _pool->first = slot->next;
    }

    if (slot->next != D_INTERNAL_GRAPH_NIL)
    {
        d_internal_graph_slot(_pool,
                              slot->next)->prev = slot->prev;
    }
    else
    {
        _pool->last = slot->prev;
    }

    _pool->count -= 1u;
    slot->prev    = D_INTERNAL_GRAPH_NIL;

    // a spent generation is never reused, so no old handle can match again
    if (slot->generation == UINT32_MAX)
    {
        slot->state = D_INTERNAL_GRAPH_SLOT_RETIRED;
        slot->next  = D_INTERNAL_GRAPH_NIL;

        return;
    }

    slot->state      = D_INTERNAL_GRAPH_SLOT_FREE;
    slot->next       = _pool->free_head;
    _pool->free_head = _index;

    return;
}

/**
 * @brief Copies a pool's slots and lists into an empty one with the same slot
 *        and payload sizes, and allocates its blocks; the payloads themselves
 *        are left to d_internal_graph_copy_payloads.
 *
 * @param[in,out] _destination  the empty pool.
 * @param[in]     _source       the pool to copy.
 * @return D_CONTAINER_STATUS_OK; OVERFLOW or NO_MEMORY if the room cannot be
 *         had, the destination still empty but for what it allocated.
 */
static
dj_container_status_t
d_internal_graph_pool_copy(
    struct dj_graph_pool*       _destination,
    const struct dj_graph_pool* _source
)
{
    // nothing made, nothing to copy
    if (_source->bound == 0u)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    dj_container_status_t status = d_internal_graph_pool_room(_destination,
                                                              _source->bound);

    if (d_container_failed(status))
    {
        return status;
    }

    status = d_internal_graph_pool_blocks(_destination,
                                          _source->bound);

    if (d_container_failed(status))
    {
        return status;
    }

    memcpy(_destination->slots,
           _source->slots,
           (size_t)_source->bound * _source->slot_size);
    _destination->bound     = _source->bound;
    _destination->count     = _source->count;
    _destination->first     = _source->first;
    _destination->last      = _source->last;
    _destination->free_head = _source->free_head;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Copies each live element's payload from one pool to its copy, by the
 *        copy hook or byte for byte.
 *
 * @param[in,out] _destination  the copied pool, its blocks allocated.
 * @param[in]     _source       the pool copied.
 * @param[in]     _copy         the copy hook; NULL copies bytes.
 * @param[in]     _drop         the drop hook, for the payloads copied before a
 *                              copy fails; may be NULL.
 * @param[in]     _context      the hooks' context.
 * @return D_CONTAINER_STATUS_OK; NO_MEMORY if the copy hook fails, after the
 *         payloads it copied before are dropped.
 */
static
dj_container_status_t
d_internal_graph_copy_payloads(
    struct dj_graph_pool*       _destination,
    const struct dj_graph_pool* _source,
    fn_copy                     _copy,
    dj_graph_drop_fn            _drop,
    void*                       _context
)
{
    uint32_t index = _source->first;

    // without payloads there is nothing to copy
    if (_source->payload_size == 0u)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // each live element, in the order they were added
    while (index != D_INTERNAL_GRAPH_NIL)
    {
        void*       to   = d_internal_graph_payload(_destination,
                                                    index);
        const void* from = d_internal_graph_payload(_source,
                                                    index);

        // bytes, where no hook copies
        if (!_copy)
        {
            memcpy(to,
                   from,
                   _source->payload_size);
        }
        else if (!_copy(to,
                        from,
                        _context))
        {
            uint32_t done = _source->first;

            // the payloads copied before this one are the copy's to drop
            while ( (_drop) &&
                    (done != index) )
            {
                _drop(d_internal_graph_payload(_destination,
                                               done),
                      _context);
                done = d_internal_graph_slot(_source,
                                             done)->next;
            }

            return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
        }

        index = d_internal_graph_slot(_source,
                                      index)->next;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Fills a slot's payload from a source, or with zero bytes.
 *
 * @param[in,out] _pool    the pool.
 * @param[in]     _index   the slot.
 * @param[in]     _source  the payload's bytes; NULL for zero bytes.
 */
static
void
d_internal_graph_fill(
    struct dj_graph_pool* _pool,
    uint32_t              _index,
    const void*           _source
)
{
    // a pool without payloads has nothing to fill
    if (_pool->payload_size == 0u)
    {
        return;
    }

    void* payload = d_internal_graph_payload(_pool,
                                             _index);

    // the caller's bytes, or zeros where it gave none
    if (_source)
    {
        memcpy(payload,
               _source,
               _pool->payload_size);
    }
    else
    {
        memset(payload,
               0,
               _pool->payload_size);
    }

    return;
}

/**
 * @brief Calls a drop hook on a slot's payload, where there is a hook and a
 *        payload.
 *
 * @param[in] _pool     the pool.
 * @param[in] _index    the slot.
 * @param[in] _drop     the hook; may be NULL.
 * @param[in] _context  its context.
 */
static
void
d_internal_graph_drop(
    const struct dj_graph_pool* _pool,
    uint32_t                    _index,
    dj_graph_drop_fn            _drop,
    void*                       _context
)
{
    // only a payload, and a hook for it, has something to drop
    if ( (_drop) &&
         (_pool->payload_size != 0u) )
    {
        _drop(d_internal_graph_payload(_pool,
                                       _index),
              _context);
    }

    return;
}

/**
 * @brief Drops every payload of a graph: the edges' first, then the
 *        vertices'.
 *
 * @param[in,out] _graph  the graph.
 *
 * Edges go first because an edge's payload may refer to its endpoints', as a
 * connector to the shapes it joins.
 */
static
void
d_internal_graph_drop_all(
    struct dj_graph* _graph
)
{
    uint32_t index = _graph->edges.first;

    // each live edge, then each live vertex
    while (index != D_INTERNAL_GRAPH_NIL)
    {
        d_internal_graph_drop(&_graph->edges,
                              index,
                              _graph->options.edge_drop,
                              _graph->options.context);
        index = d_internal_graph_slot(&_graph->edges,
                                      index)->next;
    }

    index = _graph->vertices.first;

    while (index != D_INTERNAL_GRAPH_NIL)
    {
        d_internal_graph_drop(&_graph->vertices,
                              index,
                              _graph->options.vertex_drop,
                              _graph->options.context);
        index = d_internal_graph_slot(&_graph->vertices,
                                      index)->next;
    }

    return;
}

/**
 * @brief Frees a graph's storage, without dropping a payload.
 *
 * @param[in] _graph  the graph; invalid after.
 */
static
void
d_internal_graph_destroy(
    struct dj_graph* _graph
)
{
    d_internal_graph_pool_destroy(&_graph->vertices);
    d_internal_graph_pool_destroy(&_graph->edges);
    free(_graph->stack);
    free(_graph);

    return;
}

/**
 * @brief Readies a vertex slot just taken: no edges, no mark.
 *
 * @param[in,out] _graph  the graph.
 * @param[in]     _index  the slot.
 */
static
void
d_internal_graph_vertex_init(
    struct dj_graph* _graph,
    uint32_t         _index
)
{
    struct dj_graph_vertex_slot* slot = d_internal_graph_vertex(_graph,
                                                                _index);

    slot->out_first = D_INTERNAL_GRAPH_NIL;
    slot->out_last  = D_INTERNAL_GRAPH_NIL;
    slot->in_first  = D_INTERNAL_GRAPH_NIL;
    slot->in_last   = D_INTERNAL_GRAPH_NIL;
    slot->out_count = 0u;
    slot->in_count  = 0u;
    slot->mark      = 0u;

    return;
}

/**
 * @brief Puts an edge last in its source's out-list and its target's in-list.
 *
 * @param[in,out] _graph  the graph.
 * @param[in]     _edge   the edge's slot, its endpoints set and its links not.
 */
static
void
d_internal_graph_link_edge(
    struct dj_graph* _graph,
    uint32_t         _edge
)
{
    struct dj_graph_edge_slot*   edge   = d_internal_graph_edge(_graph,
                                                                _edge);
    struct dj_graph_vertex_slot* source = d_internal_graph_vertex(_graph,
                                                                  edge->source);
    struct dj_graph_vertex_slot* target = d_internal_graph_vertex(_graph,
                                                                  edge->target);

    edge->out_prev = source->out_last;
    edge->out_next = D_INTERNAL_GRAPH_NIL;

    // after the source's last out-edge, or as its first
    if (source->out_last != D_INTERNAL_GRAPH_NIL)
    {
        d_internal_graph_edge(_graph,
                              source->out_last)->out_next = _edge;
    }
    else
    {
        source->out_first = _edge;
    }

    source->out_last   = _edge;
    source->out_count += 1u;
    edge->in_prev      = target->in_last;
    edge->in_next      = D_INTERNAL_GRAPH_NIL;

    // after the target's last in-edge, or as its first
    if (target->in_last != D_INTERNAL_GRAPH_NIL)
    {
        d_internal_graph_edge(_graph,
                              target->in_last)->in_next = _edge;
    }
    else
    {
        target->in_first = _edge;
    }

    target->in_last   = _edge;
    target->in_count += 1u;

    return;
}

/**
 * @brief Takes an edge out of its source's out-list and its target's in-list.
 *
 * @param[in,out] _graph  the graph.
 * @param[in]     _edge   the edge's slot, which is linked.
 */
static
void
d_internal_graph_unlink_edge(
    struct dj_graph* _graph,
    uint32_t         _edge
)
{
    struct dj_graph_edge_slot*   edge   = d_internal_graph_edge(_graph,
                                                                _edge);
    struct dj_graph_vertex_slot* source = d_internal_graph_vertex(_graph,
                                                                  edge->source);
    struct dj_graph_vertex_slot* target = d_internal_graph_vertex(_graph,
                                                                  edge->target);

    // its neighbours in the out-list close the gap
    if (edge->out_prev != D_INTERNAL_GRAPH_NIL)
    {
        d_internal_graph_edge(_graph,
                              edge->out_prev)->out_next = edge->out_next;
    }
    else
    {
        source->out_first = edge->out_next;
    }

    if (edge->out_next != D_INTERNAL_GRAPH_NIL)
    {
        d_internal_graph_edge(_graph,
                              edge->out_next)->out_prev = edge->out_prev;
    }
    else
    {
        source->out_last = edge->out_prev;
    }

    source->out_count -= 1u;

    // its neighbours in the in-list close the gap
    if (edge->in_prev != D_INTERNAL_GRAPH_NIL)
    {
        d_internal_graph_edge(_graph,
                              edge->in_prev)->in_next = edge->in_next;
    }
    else
    {
        target->in_first = edge->in_next;
    }

    if (edge->in_next != D_INTERNAL_GRAPH_NIL)
    {
        d_internal_graph_edge(_graph,
                              edge->in_next)->in_prev = edge->in_prev;
    }
    else
    {
        target->in_last = edge->in_prev;
    }

    target->in_count -= 1u;

    return;
}

/**
 * @brief Removes an edge: drops its payload, unlinks it, gives its slot back.
 *
 * @param[in,out] _graph  the graph.
 * @param[in]     _edge   the edge's slot, which a live edge holds.
 */
static
void
d_internal_graph_destroy_edge(
    struct dj_graph* _graph,
    uint32_t         _edge
)
{
    d_internal_graph_drop(&_graph->edges,
                          _edge,
                          _graph->options.edge_drop,
                          _graph->options.context);
    d_internal_graph_unlink_edge(_graph,
                                 _edge);
    d_internal_graph_pool_release(&_graph->edges,
                                  _edge);

    return;
}

/**
 * @brief Starts a search: the next epoch, whose mark no vertex carries yet.
 *
 * @param[in,out] _graph  the graph.
 * @return the epoch, never 0.
 *
 * Marks are compared, never cleared, so a search costs nothing for the
 * vertices it does not reach. Only when the epoch wraps are the marks reset,
 * once in four billion searches.
 */
static
uint32_t
d_internal_graph_next_epoch(
    struct dj_graph* _graph
)
{
    _graph->epoch += 1u;

    // a wrapped epoch would meet old marks: they are cleared first
    if (_graph->epoch == 0u)
    {
        for (uint32_t index = 0u; index < _graph->vertices.bound; ++index)
        {
            d_internal_graph_vertex(_graph,
                                    index)->mark = 0u;
        }

        _graph->epoch = 1u;
    }

    return _graph->epoch;
}

/**
 * @brief Whether one vertex reaches another along the edges a new edge would
 *        join to them, one edge left out.
 *
 * @param[in,out] _graph    the graph.
 * @param[in]     _from     the vertex the search starts at.
 * @param[in]     _to       the vertex it looks for.
 * @param[in]     _ignored  an edge the search does not follow, or
 *                          D_INTERNAL_GRAPH_NIL.
 * @return D_CONTAINER_STATUS_OK if _from reaches _to (a vertex reaches
 *         itself); NO if it does not; NO_MEMORY if the search's stack cannot
 *         grow.
 *
 * A directed graph is searched along its edges' directions, an undirected
 * one both ways. The stack is the graph's own and each vertex goes on it
 * once, so it is never deeper than the vertices made.
 */
static
dj_container_status_t
d_internal_graph_reaches(
    struct dj_graph* _graph,
    uint32_t         _from,
    uint32_t         _to,
    uint32_t         _ignored
)
{
    // a vertex reaches itself
    if (_from == _to)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // the stack holds every vertex once at most
    if (_graph->stack_room < _graph->vertices.bound)
    {
        uint32_t* stack =
            (uint32_t*)realloc(_graph->stack,
                               (size_t)_graph->vertices.bound *
                                   sizeof(uint32_t));

        if (!stack)
        {
            return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
        }

        _graph->stack      = stack;
        _graph->stack_room = _graph->vertices.bound;
    }

    const uint32_t epoch = d_internal_graph_next_epoch(_graph);
    const uint32_t walk  = d_internal_graph_walk_of(_graph,
                                                    D_INTERNAL_GRAPH_WALK_OUT);
    uint32_t       depth = 1u;

    d_internal_graph_vertex(_graph,
                            _from)->mark = epoch;
    _graph->stack[0] = _from;

    // each vertex reached, until the stack is empty or the target is met
    while (depth > 0u)
    {
        depth -= 1u;

        const uint32_t vertex = _graph->stack[depth];
        struct dj_graph_cursor cursor = d_internal_graph_cursor_begin(_graph,
                                                                      vertex,
                                                                      walk);

        // each edge it has, but the one left out
        for (;
             cursor.edge != D_INTERNAL_GRAPH_NIL;
             d_internal_graph_cursor_next(_graph,
                                          vertex,
                                          walk,
                                          &cursor))
        {
            if (cursor.edge == _ignored)
            {
                continue;
            }

            const uint32_t other = d_internal_graph_other(_graph,
                                                          cursor.edge,
                                                          vertex);

            // the target met: the search is done
            if (other == _to)
            {
                return d_container_status_of(D_CONTAINER_STATUS_OK);
            }

            struct dj_graph_vertex_slot* slot = d_internal_graph_vertex(_graph,
                                                                        other);

            // a vertex not yet reached goes on the stack, once
            if (slot->mark != epoch)
            {
                slot->mark           = epoch;
                _graph->stack[depth] = other;
                depth               += 1u;
            }
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}

/**
 * @brief The edges that join one vertex to another, one left out: their count,
 *        and the first a walk of the shorter list meets.
 *
 * @param[in]  _graph       the graph.
 * @param[in]  _from        the source's slot.
 * @param[in]  _to          the target's slot.
 * @param[in]  _ignored     an edge not counted, or D_INTERNAL_GRAPH_NIL.
 * @param[in]  _first_only  whether to stop at the first edge found.
 * @param[out] _first       receives the first edge found, or
 *                          D_INTERNAL_GRAPH_NIL.
 * @return the edges found: at most 1 where _first_only is set.
 *
 * A directed graph's edges from one to the other are in both the source's
 * out-list and the target's in-list, in the same order, so the shorter list
 * is walked. An undirected graph's are in either list of either vertex; the
 * vertex with fewer edges is walked, its out-list for the edges it was given
 * first and its in-list for the rest, self-loops there skipped as the out-list
 * gave them.
 */
static
uint32_t
d_internal_graph_between(
    const struct dj_graph* _graph,
    uint32_t               _from,
    uint32_t               _to,
    uint32_t               _ignored,
    bool                   _first_only,
    uint32_t*              _first
)
{
    const struct dj_graph_vertex_slot* from = d_internal_graph_vertex(_graph,
                                                                      _from);
    const struct dj_graph_vertex_slot* to   = d_internal_graph_vertex(_graph,
                                                                      _to);
    const bool directed = ((_graph->options.flags &
                            D_GRAPH_FLAG_UNDIRECTED) == 0u);
    uint32_t   walked   = _from;
    uint32_t   sought   = _to;
    uint32_t   walk     = D_INTERNAL_GRAPH_WALK_BOTH;
    uint32_t   found    = 0u;

    *_first = D_INTERNAL_GRAPH_NIL;

    // directed: the shorter of the source's out-list and the target's in-list
    if (directed)
    {
        walk = (from->out_count <= to->in_count) ? D_INTERNAL_GRAPH_WALK_OUT
                                                 : D_INTERNAL_GRAPH_WALK_IN;
        walked = (walk == D_INTERNAL_GRAPH_WALK_OUT) ? _from : _to;
        sought = (walk == D_INTERNAL_GRAPH_WALK_OUT) ? _to : _from;
    }
    else if ((to->out_count + to->in_count) <
             (from->out_count + from->in_count))
    {
        walked = _to;
        sought = _from;
    }

    struct dj_graph_cursor cursor = d_internal_graph_cursor_begin(_graph,
                                                                  walked,
                                                                  walk);

    // each edge of the list walked that leads to the vertex sought
    for (;
         cursor.edge != D_INTERNAL_GRAPH_NIL;
         d_internal_graph_cursor_next(_graph,
                                      walked,
                                      walk,
                                      &cursor))
    {
        if ( (cursor.edge == _ignored) ||
             (d_internal_graph_other(_graph,
                                     cursor.edge,
                                     walked) != sought) )
        {
            continue;
        }

        // the first one found is the one a find gives
        if (found == 0u)
        {
            *_first = cursor.edge;
        }

        found += 1u;

        if (_first_only)
        {
            break;
        }
    }

    return found;
}

/**
 * @brief Whether a graph takes an edge from one vertex to another, one edge
 *        left out: the checks d_graph_add_edge and d_graph_reconnect_edge
 *        share.
 *
 * @param[in,out] _graph    the graph.
 * @param[in]     _from     the edge's source's slot.
 * @param[in]     _to       its target's slot.
 * @param[in]     _ignored  the edge being reconnected, or D_INTERNAL_GRAPH_NIL.
 * @return D_CONTAINER_STATUS_OK if it does; INVALID_ARGUMENT for a self-loop
 *         in a graph without loops; DUPLICATE for a second edge in a simple
 *         graph; CYCLE for an edge an acyclic graph refuses; NO_MEMORY if the
 *         acyclic check's stack cannot grow.
 */
static
dj_container_status_t
d_internal_graph_check_edge(
    struct dj_graph* _graph,
    uint32_t         _from,
    uint32_t         _to,
    uint32_t         _ignored
)
{
    const unsigned int flags = _graph->options.flags;

    // a self-loop is a cycle in an acyclic graph, and needs the loops flag
    if (_from == _to)
    {
        if ((flags & D_GRAPH_FLAG_ACYCLIC) != 0u)
        {
            return d_container_status_of(D_CONTAINER_STATUS_CYCLE);
        }

        if ((flags & D_GRAPH_FLAG_LOOPS) == 0u)
        {
            return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
        }
    }

    uint32_t first = D_INTERNAL_GRAPH_NIL;

    // a simple graph has one edge between two vertices, each way if directed
    if ( ((flags & D_GRAPH_FLAG_PARALLEL) == 0u) &&
         (d_internal_graph_between(_graph,
                                   _from,
                                   _to,
                                   _ignored,
                                   true,
                                   &first) > 0u) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_DUPLICATE);
    }

    // an acyclic graph refuses an edge whose ends already reach each other
    if ((flags & D_GRAPH_FLAG_ACYCLIC) != 0u)
    {
        const bool directed = ((flags & D_GRAPH_FLAG_UNDIRECTED) == 0u);
        const dj_container_status_t reached =
            d_internal_graph_reaches(_graph,
                                     directed ? _to : _from,
                                     directed ? _from : _to,
                                     _ignored);

        if (d_container_failed(reached))
        {
            return reached;
        }

        if (d_container_yes(reached))
        {
            return d_container_status_of(D_CONTAINER_STATUS_CYCLE);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Whether an edge is one a walk of a vertex's edges gives.
 *
 * @param[in] _graph   the graph.
 * @param[in] _vertex  the vertex's slot.
 * @param[in] _edge    the edge's slot, which a live edge holds.
 * @param[in] _walk    the walk, as d_internal_graph_walk_of gives it.
 * @return `true` if the edge leaves the vertex (a walk out), enters it (a
 *         walk in), or either (a walk of both).
 */
static
bool
d_internal_graph_in_walk(
    const struct dj_graph* _graph,
    uint32_t               _vertex,
    uint32_t               _edge,
    uint32_t               _walk
)
{
    const struct dj_graph_edge_slot* edge = d_internal_graph_edge(_graph,
                                                                  _edge);

    // a walk out gives what leaves the vertex, a walk in what enters it
    if (_walk == D_INTERNAL_GRAPH_WALK_OUT)
    {
        return (edge->source == _vertex);
    }

    if (_walk == D_INTERNAL_GRAPH_WALK_IN)
    {
        return (edge->target == _vertex);
    }

    return ( (edge->source == _vertex) ||
             (edge->target == _vertex) );
}

/**
 * @brief The edge after another in a walk of a vertex's edges.
 *
 * @param[in] _graph   the graph.
 * @param[in] _vertex  the vertex's slot.
 * @param[in] _edge    the current edge's slot, one the walk gives.
 * @param[in] _walk    the walk, as d_internal_graph_walk_of gives it.
 * @return the next edge's slot, or D_INTERNAL_GRAPH_NIL at the walk's end.
 */
static
uint32_t
d_internal_graph_step(
    const struct dj_graph* _graph,
    uint32_t               _vertex,
    uint32_t               _edge,
    uint32_t               _walk
)
{
    const struct dj_graph_edge_slot* edge   = d_internal_graph_edge(_graph,
                                                                    _edge);
    struct dj_graph_cursor           cursor = { _edge,
                                                D_INTERNAL_GRAPH_WALK_OUT };

    // the list the edge is in, from the vertex's side
    if ( (_walk == D_INTERNAL_GRAPH_WALK_IN) ||
         ( (_walk == D_INTERNAL_GRAPH_WALK_BOTH) &&
           (edge->source != _vertex) ) )
    {
        cursor.list = D_INTERNAL_GRAPH_WALK_IN;
    }

    d_internal_graph_cursor_next(_graph,
                                 _vertex,
                                 _walk,
                                 &cursor);

    return cursor.edge;
}

/**
 * @brief The first edge of a walk of a vertex's edges, for the iteration
 *        functions.
 *
 * @param[in]  _graph   the graph.
 * @param[in]  _vertex  the vertex.
 * @param[in]  _walk    D_INTERNAL_GRAPH_WALK_OUT or _IN, as the graph reads it.
 * @param[out] _out     receives the edge's handle.
 * @return D_CONTAINER_STATUS_OK; EMPTY if the walk gives no edge; INDEX_RANGE
 *         if _vertex names no vertex of the graph; NULL_ARGUMENT if _graph or
 *         _out is NULL.
 */
static
dj_container_status_t
d_internal_graph_walk_first(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    uint32_t                  _walk,
    struct dj_graph_edge_id*  _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_edge_none();

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a walk starts at a live vertex
    if (!d_internal_graph_live(&_graph->vertices,
                               _vertex.index,
                               _vertex.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    const struct dj_graph_cursor cursor =
        d_internal_graph_cursor_begin(_graph,
                                      _vertex.index,
                                      d_internal_graph_walk_of(_graph,
                                                               _walk));

    // a vertex with no such edge
    if (cursor.edge == D_INTERNAL_GRAPH_NIL)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    *_out = d_internal_graph_edge_id(_graph,
                                     cursor.edge);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief The edge after another in a walk of a vertex's edges, for the
 *        iteration functions.
 *
 * @param[in]  _graph   the graph.
 * @param[in]  _vertex  the vertex.
 * @param[in]  _edge    the current edge.
 * @param[in]  _walk    D_INTERNAL_GRAPH_WALK_OUT or _IN, as the graph reads it.
 * @param[out] _out     receives the next edge's handle.
 * @return D_CONTAINER_STATUS_OK; EMPTY at the walk's end; INDEX_RANGE if
 *         _vertex or _edge names nothing of the graph; INVALID_ARGUMENT if
 *         the walk does not give _edge; NULL_ARGUMENT if _graph or _out is
 *         NULL.
 */
static
dj_container_status_t
d_internal_graph_walk_next(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    struct dj_graph_edge_id   _edge,
    uint32_t                  _walk,
    struct dj_graph_edge_id*  _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_edge_none();

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // the cursor is a live vertex and a live edge
    if ( (!d_internal_graph_live(&_graph->vertices,
                                 _vertex.index,
                                 _vertex.generation)) ||
         (!d_internal_graph_live(&_graph->edges,
                                 _edge.index,
                                 _edge.generation)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    const uint32_t walk = d_internal_graph_walk_of(_graph,
                                                   _walk);

    // the edge must be one the walk gives
    if (!d_internal_graph_in_walk(_graph,
                                  _vertex.index,
                                  _edge.index,
                                  walk))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    const uint32_t next = d_internal_graph_step(_graph,
                                                _vertex.index,
                                                _edge.index,
                                                walk);

    // the walk's last edge
    if (next == D_INTERNAL_GRAPH_NIL)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    *_out = d_internal_graph_edge_id(_graph,
                                     next);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 2.  CREATION AND DESTRUCTION
//==============================================================================

/*
d_graph_options_init
  The defaults are all zeros: a directed simple graph, which is the most
constrained kind, so a caller widens it on purpose.
*/
void
d_graph_options_init(
    struct dj_graph_options* _options
)
{
    // nothing to fill
    if (!_options)
    {
        return;
    }

    _options->flags       = (unsigned int)D_GRAPH_FLAG_DIRECTED;
    _options->vertex_size = 0u;
    _options->edge_size   = 0u;
    _options->vertex_drop = NULL;
    _options->edge_drop   = NULL;
    _options->vertex_copy = NULL;
    _options->edge_copy   = NULL;
    _options->context     = NULL;

    return;
}

/*
d_graph_new
  Nothing is allocated but the graph itself: the pools take their room when
the first vertex and edge arrive.
*/
dj_container_status_t
d_graph_new(
    const struct dj_graph_options* _options,
    struct dj_graph**              _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_options)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    const unsigned int flags = _options->flags;

    // a flag outside the mask, or a pair of flags that contradict each other
    if ( ((flags & ~D_GRAPH_FLAG_MASK) != 0u)      ||
         ( ((flags & D_GRAPH_FLAG_ACYCLIC) != 0u) &&
           ((flags & D_GRAPH_FLAG_LOOPS) != 0u) )  ||
         ( ((flags & D_GRAPH_FLAG_ACYCLIC) != 0u)     &&
           ((flags & D_GRAPH_FLAG_UNDIRECTED) != 0u)  &&
           ((flags & D_GRAPH_FLAG_PARALLEL) != 0u) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // a block of payloads must fit a size_t
    if ( (_options->vertex_size > (SIZE_MAX / D_INTERNAL_GRAPH_CHUNK_SLOTS)) ||
         (_options->edge_size > (SIZE_MAX / D_INTERNAL_GRAPH_CHUNK_SLOTS)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    struct dj_graph* graph = (struct dj_graph*)malloc(sizeof(struct dj_graph));

    // the graph itself is all this allocates
    if (!graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    graph->options    = *_options;
    graph->stack      = NULL;
    graph->stack_room = 0u;
    graph->epoch      = 0u;
    d_internal_graph_pool_init(&graph->vertices,
                               sizeof(struct dj_graph_vertex_slot),
                               _options->vertex_size);
    d_internal_graph_pool_init(&graph->edges,
                               sizeof(struct dj_graph_edge_slot),
                               _options->edge_size);
    *_out = graph;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_new_copy
  The slots are copied whole, free and retired ones too, so every index and
generation is the source's: a handle of the source names the same element of
the copy, and a stale one stays stale. Only the marks are reset, since the
copy's searches count their epochs from the start.
*/
dj_container_status_t
d_graph_new_copy(
    const struct dj_graph* _source,
    struct dj_graph**      _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_graph*      graph  = NULL;
    dj_container_status_t status = d_graph_new(&_source->options,
                                               &graph);

    if (d_container_failed(status))
    {
        return status;
    }

    status = d_internal_graph_pool_copy(&graph->vertices,
                                        &_source->vertices);

    // the edges' slots, once the vertices' are there
    if (d_container_ok(status))
    {
        status = d_internal_graph_pool_copy(&graph->edges,
                                            &_source->edges);
    }

    // the vertices' payloads, once both pools have room
    if (d_container_ok(status))
    {
        status = d_internal_graph_copy_payloads(&graph->vertices,
                                                &_source->vertices,
                                                _source->options.vertex_copy,
                                                _source->options.vertex_drop,
                                                _source->options.context);
    }

    // no payload copied yet, or the hook dropped the ones it had
    if (d_container_failed(status))
    {
        d_internal_graph_destroy(graph);

        return status;
    }

    status = d_internal_graph_copy_payloads(&graph->edges,
                                            &_source->edges,
                                            _source->options.edge_copy,
                                            _source->options.edge_drop,
                                            _source->options.context);

    // the vertices' payloads were copied, and are the copy's to drop
    if (d_container_failed(status))
    {
        uint32_t index = graph->vertices.first;

        while (index != D_INTERNAL_GRAPH_NIL)
        {
            d_internal_graph_drop(&graph->vertices,
                                  index,
                                  graph->options.vertex_drop,
                                  graph->options.context);
            index = d_internal_graph_slot(&graph->vertices,
                                          index)->next;
        }

        d_internal_graph_destroy(graph);

        return status;
    }

    // the copy's searches count their epochs from the start
    for (uint32_t index = 0u; index < graph->vertices.bound; ++index)
    {
        d_internal_graph_vertex(graph,
                                index)->mark = 0u;
    }

    *_out = graph;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_reserve
  Room only grows, so a failure partway leaves more room than before and
never less; the blocks for the vertices to come are made now, so adding them
allocates nothing.
*/
dj_container_status_t
d_graph_reserve(
    struct dj_graph* _graph,
    size_t           _vertices,
    size_t           _edges
)
{
    // a graph to grow
    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // neither pool can make more slots than its cap
    if ( (_vertices > D_GRAPH_VERTEX_LIMIT) ||
         (_edges > D_GRAPH_EDGE_LIMIT) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_FULL);
    }

    dj_container_status_t status =
        d_internal_graph_pool_room(&_graph->vertices,
                                   (uint32_t)_vertices);

    // each step only once the one before has its room
    if (d_container_ok(status))
    {
        status = d_internal_graph_pool_blocks(&_graph->vertices,
                                              (uint32_t)_vertices);
    }

    if (d_container_ok(status))
    {
        status = d_internal_graph_pool_room(&_graph->edges,
                                            (uint32_t)_edges);
    }

    if (d_container_ok(status))
    {
        status = d_internal_graph_pool_blocks(&_graph->edges,
                                              (uint32_t)_edges);
    }

    return status;
}

/*
d_graph_clear
  Every live slot goes back to its pool, which keeps its generation, so the
handles given before the clear stay stale for good: the slots are reused
under new generations.
*/
dj_container_status_t
d_graph_clear(
    struct dj_graph* _graph
)
{
    // a graph to clear
    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    d_internal_graph_drop_all(_graph);

    // each edge's slot, then each vertex's, from the front of its list
    while (_graph->edges.first != D_INTERNAL_GRAPH_NIL)
    {
        d_internal_graph_pool_release(&_graph->edges,
                                      _graph->edges.first);
    }

    while (_graph->vertices.first != D_INTERNAL_GRAPH_NIL)
    {
        d_internal_graph_pool_release(&_graph->vertices,
                                      _graph->vertices.first);
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_free
  The payloads are dropped while the slots that find them are still there,
then the storage goes.
*/
void
d_graph_free(
    struct dj_graph* _graph
)
{
    // nothing to free
    if (!_graph)
    {
        return;
    }

    d_internal_graph_drop_all(_graph);
    d_internal_graph_destroy(_graph);

    return;
}


//==============================================================================
// 3.  PROPERTIES
//==============================================================================

/*
d_graph_flags
  The flags as given, every one of them in D_GRAPH_FLAG_MASK.
*/
unsigned int
d_graph_flags(
    const struct dj_graph* _graph
)
{
    return (_graph) ? _graph->options.flags : 0u;
}

/*
d_graph_is_directed
  Directed is the absence of D_GRAPH_FLAG_UNDIRECTED.
*/
dj_container_status_t
d_graph_is_directed(
    const struct dj_graph* _graph
)
{
    // a graph to ask about
    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_container_status_of(
               ((_graph->options.flags & D_GRAPH_FLAG_UNDIRECTED) == 0u)
                   ? D_CONTAINER_STATUS_OK
                   : D_CONTAINER_STATUS_NO);
}

/*
d_graph_is_empty
  A graph without vertices has no edges either, since an edge needs two.
*/
dj_container_status_t
d_graph_is_empty(
    const struct dj_graph* _graph
)
{
    // a graph to ask about
    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_container_status_of((_graph->vertices.count == 0u)
                                     ? D_CONTAINER_STATUS_OK
                                     : D_CONTAINER_STATUS_NO);
}

/*
d_graph_vertex_count
  The vertex pool's live count.
*/
size_t
d_graph_vertex_count(
    const struct dj_graph* _graph
)
{
    return (_graph) ? (size_t)_graph->vertices.count : 0u;
}

/*
d_graph_edge_count
  The edge pool's live count.
*/
size_t
d_graph_edge_count(
    const struct dj_graph* _graph
)
{
    return (_graph) ? (size_t)_graph->edges.count : 0u;
}

/*
d_graph_vertex_bound
  The vertex pool's bound: the slots it has made, free and retired ones
among them.
*/
size_t
d_graph_vertex_bound(
    const struct dj_graph* _graph
)
{
    return (_graph) ? (size_t)_graph->vertices.bound : 0u;
}

/*
d_graph_edge_bound
  The edge pool's bound.
*/
size_t
d_graph_edge_bound(
    const struct dj_graph* _graph
)
{
    return (_graph) ? (size_t)_graph->edges.bound : 0u;
}

/*
d_graph_vertex_size
  The size the options gave.
*/
size_t
d_graph_vertex_size(
    const struct dj_graph* _graph
)
{
    return (_graph) ? _graph->options.vertex_size : 0u;
}

/*
d_graph_edge_size
  The size the options gave.
*/
size_t
d_graph_edge_size(
    const struct dj_graph* _graph
)
{
    return (_graph) ? _graph->options.edge_size : 0u;
}


//==============================================================================
// 4.  VERTICES
//==============================================================================

/*
d_graph_add_vertex
  The slot is taken first, since only that can fail; the payload is filled
once the vertex is sure to be added.
*/
dj_container_status_t
d_graph_add_vertex(
    struct dj_graph*           _graph,
    const void*                _payload,
    struct dj_graph_vertex_id* _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_vertex_none();

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    uint32_t                    index  = D_INTERNAL_GRAPH_NIL;
    const dj_container_status_t status =
        d_internal_graph_pool_acquire(&_graph->vertices,
                                      &index);

    // no slot, no vertex
    if (d_container_failed(status))
    {
        return status;
    }

    d_internal_graph_vertex_init(_graph,
                                 index);
    d_internal_graph_fill(&_graph->vertices,
                          index,
                          _payload);
    *_out = d_internal_graph_vertex_id(_graph,
                                       index);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_remove_vertex
  Removing an edge takes it off the front of the vertex's list, so each list
is emptied from its head; a self-loop is in both, and the out-list's pass
takes it from the in-list too.
*/
dj_container_status_t
d_graph_remove_vertex(
    struct dj_graph*          _graph,
    struct dj_graph_vertex_id _vertex
)
{
    // a graph to remove from
    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // removing what is not there changes nothing
    if (!d_internal_graph_live(&_graph->vertices,
                               _vertex.index,
                               _vertex.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    const struct dj_graph_vertex_slot* slot =
        d_internal_graph_vertex(_graph,
                                _vertex.index);

    // each edge leaving it, then each edge entering it
    while (slot->out_first != D_INTERNAL_GRAPH_NIL)
    {
        d_internal_graph_destroy_edge(_graph,
                                      slot->out_first);
    }

    while (slot->in_first != D_INTERNAL_GRAPH_NIL)
    {
        d_internal_graph_destroy_edge(_graph,
                                      slot->in_first);
    }

    d_internal_graph_drop(&_graph->vertices,
                          _vertex.index,
                          _graph->options.vertex_drop,
                          _graph->options.context);
    d_internal_graph_pool_release(&_graph->vertices,
                                  _vertex.index);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_contains_vertex
  The slot must exist, be live, and carry the handle's generation.
*/
dj_container_status_t
d_graph_contains_vertex(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex
)
{
    // a graph to ask about
    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_container_status_of(d_internal_graph_live(&_graph->vertices,
                                                       _vertex.index,
                                                       _vertex.generation)
                                     ? D_CONTAINER_STATUS_OK
                                     : D_CONTAINER_STATUS_NO);
}

/*
d_graph_vertex_of_index
  A slot below the bound is free, retired or live; only a live one names a
vertex.
*/
dj_container_status_t
d_graph_vertex_of_index(
    const struct dj_graph*     _graph,
    size_t                     _index,
    struct dj_graph_vertex_id* _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_vertex_none();

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // past the slots made
    if (_index >= (size_t)_graph->vertices.bound)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    const uint32_t index = (uint32_t)_index;

    // a slot no vertex holds now
    if (d_internal_graph_slot(&_graph->vertices,
                              index)->state != D_INTERNAL_GRAPH_SLOT_LIVE)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    *_out = d_internal_graph_vertex_id(_graph,
                                       index);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_vertex_data
  The address is in a block that never moves while the graph lives.
*/
dj_container_status_t
d_graph_vertex_data(
    struct dj_graph*          _graph,
    struct dj_graph_vertex_id _vertex,
    void**                    _out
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

    // only a live vertex has a payload
    if (!d_internal_graph_live(&_graph->vertices,
                               _vertex.index,
                               _vertex.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    // a vertex without a payload gives NULL
    if (_graph->vertices.payload_size != 0u)
    {
        *_out = d_internal_graph_payload(&_graph->vertices,
                                         _vertex.index);
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_vertex_data_const
  As d_graph_vertex_data, for a graph that is only read.
*/
dj_container_status_t
d_graph_vertex_data_const(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    const void**              _out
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

    // only a live vertex has a payload
    if (!d_internal_graph_live(&_graph->vertices,
                               _vertex.index,
                               _vertex.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    // a vertex without a payload gives NULL
    if (_graph->vertices.payload_size != 0u)
    {
        *_out = d_internal_graph_payload(&_graph->vertices,
                                         _vertex.index);
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_vertex_get
  A shallow copy: the bytes, not what they point to.
*/
dj_container_status_t
d_graph_vertex_get(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    void*                     _destination
)
{
    // a graph, and somewhere to copy a payload to
    if ( (!_graph) ||
         ( (!_destination) &&
           (_graph->vertices.payload_size != 0u) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // only a live vertex has a payload
    if (!d_internal_graph_live(&_graph->vertices,
                               _vertex.index,
                               _vertex.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    // nothing to copy where vertices carry no payload
    if (_graph->vertices.payload_size != 0u)
    {
        memcpy(_destination,
               d_internal_graph_payload(&_graph->vertices,
                                        _vertex.index),
               _graph->vertices.payload_size);
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_vertex_set
  The old payload is dropped before the new one is copied over it, so a
payload that owns memory does not leak it.
*/
dj_container_status_t
d_graph_vertex_set(
    struct dj_graph*          _graph,
    struct dj_graph_vertex_id _vertex,
    const void*               _source
)
{
    // a graph to change
    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // only a live vertex has a payload to replace
    if (!d_internal_graph_live(&_graph->vertices,
                               _vertex.index,
                               _vertex.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    d_internal_graph_drop(&_graph->vertices,
                          _vertex.index,
                          _graph->options.vertex_drop,
                          _graph->options.context);
    d_internal_graph_fill(&_graph->vertices,
                          _vertex.index,
                          _source);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_out_degree
  A directed vertex's out-list count; an undirected vertex's ends of edges,
which are its two lists' counts summed.
*/
dj_container_status_t
d_graph_out_degree(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    size_t*                   _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0u;

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // only a live vertex has a degree
    if (!d_internal_graph_live(&_graph->vertices,
                               _vertex.index,
                               _vertex.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    const struct dj_graph_vertex_slot* slot =
        d_internal_graph_vertex(_graph,
                                _vertex.index);

    *_out = ((_graph->options.flags & D_GRAPH_FLAG_UNDIRECTED) != 0u)
                ? ((size_t)slot->out_count + (size_t)slot->in_count)
                : (size_t)slot->out_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_in_degree
  A directed vertex's in-list count; an undirected vertex's ends of edges.
*/
dj_container_status_t
d_graph_in_degree(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    size_t*                   _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0u;

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // only a live vertex has a degree
    if (!d_internal_graph_live(&_graph->vertices,
                               _vertex.index,
                               _vertex.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    const struct dj_graph_vertex_slot* slot =
        d_internal_graph_vertex(_graph,
                                _vertex.index);

    *_out = ((_graph->options.flags & D_GRAPH_FLAG_UNDIRECTED) != 0u)
                ? ((size_t)slot->out_count + (size_t)slot->in_count)
                : (size_t)slot->in_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_degree
  Each edge is in its source's out-list and its target's in-list, so the two
counts summed count each end once, and a self-loop's two ends twice.
*/
dj_container_status_t
d_graph_degree(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    size_t*                   _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0u;

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // only a live vertex has a degree
    if (!d_internal_graph_live(&_graph->vertices,
                               _vertex.index,
                               _vertex.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    const struct dj_graph_vertex_slot* slot =
        d_internal_graph_vertex(_graph,
                                _vertex.index);

    *_out = (size_t)slot->out_count + (size_t)slot->in_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_find_vertex
  A walk of the live list, in the order the vertices were added.
*/
dj_container_status_t
d_graph_find_vertex(
    const struct dj_graph*     _graph,
    dj_graph_vertex_pred_fn    _predicate,
    void*                      _context,
    struct dj_graph_vertex_id* _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_vertex_none();

    if ( (!_graph) ||
         (!_predicate) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    uint32_t index = _graph->vertices.first;

    // each vertex in turn, until the test accepts one
    while (index != D_INTERNAL_GRAPH_NIL)
    {
        const struct dj_graph_vertex_id id = d_internal_graph_vertex_id(_graph,
                                                                        index);
        const void* payload = (_graph->vertices.payload_size != 0u)
                                  ? d_internal_graph_payload(&_graph->vertices,
                                                             index)
                                  : NULL;

        if (_predicate(_graph,
                       id,
                       payload,
                       _context))
        {
            *_out = id;

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }

        index = d_internal_graph_slot(&_graph->vertices,
                                      index)->next;
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}


//==============================================================================
// 5.  EDGES
//==============================================================================

/*
d_graph_add_edge
  Every check runs before the slot is taken, and taking the slot is the last
thing that can fail, so a refused edge leaves no trace. The edge goes last in
both endpoints' lists, which keeps each list in the order the edges came.
*/
dj_container_status_t
d_graph_add_edge(
    struct dj_graph*          _graph,
    struct dj_graph_vertex_id _from,
    struct dj_graph_vertex_id _to,
    const void*               _payload,
    struct dj_graph_edge_id*  _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_edge_none();

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // both endpoints must be live vertices of this graph
    if ( (!d_internal_graph_live(&_graph->vertices,
                                 _from.index,
                                 _from.generation)) ||
         (!d_internal_graph_live(&_graph->vertices,
                                 _to.index,
                                 _to.generation)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    dj_container_status_t status =
        d_internal_graph_check_edge(_graph,
                                    _from.index,
                                    _to.index,
                                    D_INTERNAL_GRAPH_NIL);

    // an edge the graph's kind refuses
    if (d_container_failed(status))
    {
        return status;
    }

    uint32_t index = D_INTERNAL_GRAPH_NIL;

    status = d_internal_graph_pool_acquire(&_graph->edges,
                                           &index);

    // no slot, no edge
    if (d_container_failed(status))
    {
        return status;
    }

    struct dj_graph_edge_slot* edge = d_internal_graph_edge(_graph,
                                                            index);

    edge->source = _from.index;
    edge->target = _to.index;
    d_internal_graph_link_edge(_graph,
                               index);
    d_internal_graph_fill(&_graph->edges,
                          index,
                          _payload);
    *_out = d_internal_graph_edge_id(_graph,
                                     index);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_remove_edge
  Its payload is dropped while its slot is still live.
*/
dj_container_status_t
d_graph_remove_edge(
    struct dj_graph*        _graph,
    struct dj_graph_edge_id _edge
)
{
    // a graph to remove from
    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // removing what is not there changes nothing
    if (!d_internal_graph_live(&_graph->edges,
                               _edge.index,
                               _edge.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    d_internal_graph_destroy_edge(_graph,
                                  _edge.index);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_contains_edge
  The slot must exist, be live, and carry the handle's generation.
*/
dj_container_status_t
d_graph_contains_edge(
    const struct dj_graph*  _graph,
    struct dj_graph_edge_id _edge
)
{
    // a graph to ask about
    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_container_status_of(d_internal_graph_live(&_graph->edges,
                                                       _edge.index,
                                                       _edge.generation)
                                     ? D_CONTAINER_STATUS_OK
                                     : D_CONTAINER_STATUS_NO);
}

/*
d_graph_edge_of_index
  As d_graph_vertex_of_index, over the edge pool.
*/
dj_container_status_t
d_graph_edge_of_index(
    const struct dj_graph*   _graph,
    size_t                   _index,
    struct dj_graph_edge_id* _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_edge_none();

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // past the slots made
    if (_index >= (size_t)_graph->edges.bound)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    const uint32_t index = (uint32_t)_index;

    // a slot no edge holds now
    if (d_internal_graph_slot(&_graph->edges,
                              index)->state != D_INTERNAL_GRAPH_SLOT_LIVE)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    *_out = d_internal_graph_edge_id(_graph,
                                     index);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_edge_endpoints
  An edge's endpoints are live for as long as it is: removing a vertex removes
its edges first.
*/
dj_container_status_t
d_graph_edge_endpoints(
    const struct dj_graph*     _graph,
    struct dj_graph_edge_id    _edge,
    struct dj_graph_vertex_id* _from,
    struct dj_graph_vertex_id* _to
)
{
    // the out-parameters given are cleared before anything can fail
    if (_from)
    {
        *_from = d_graph_vertex_none();
    }

    if (_to)
    {
        *_to = d_graph_vertex_none();
    }

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // only a live edge has endpoints
    if (!d_internal_graph_live(&_graph->edges,
                               _edge.index,
                               _edge.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    const struct dj_graph_edge_slot* edge = d_internal_graph_edge(_graph,
                                                                  _edge.index);

    // each endpoint asked for
    if (_from)
    {
        *_from = d_internal_graph_vertex_id(_graph,
                                            edge->source);
    }

    if (_to)
    {
        *_to = d_internal_graph_vertex_id(_graph,
                                          edge->target);
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_edge_opposite
  The vertex given must be the endpoint by handle, generation and all, not
merely by slot.
*/
dj_container_status_t
d_graph_edge_opposite(
    const struct dj_graph*     _graph,
    struct dj_graph_edge_id    _edge,
    struct dj_graph_vertex_id  _vertex,
    struct dj_graph_vertex_id* _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_vertex_none();

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // only a live edge has endpoints
    if (!d_internal_graph_live(&_graph->edges,
                               _edge.index,
                               _edge.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    const struct dj_graph_edge_slot* edge = d_internal_graph_edge(_graph,
                                                                  _edge.index);

    // the vertex given must be one of its live endpoints
    if ( (!d_internal_graph_live(&_graph->vertices,
                                 _vertex.index,
                                 _vertex.generation)) ||
         ( (edge->source != _vertex.index) &&
           (edge->target != _vertex.index) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    *_out = d_internal_graph_vertex_id(_graph,
                                       d_internal_graph_other(_graph,
                                                              _edge.index,
                                                              _vertex.index));

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_edge_data
  The address is in a block that never moves while the graph lives.
*/
dj_container_status_t
d_graph_edge_data(
    struct dj_graph*        _graph,
    struct dj_graph_edge_id _edge,
    void**                  _out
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

    // only a live edge has a payload
    if (!d_internal_graph_live(&_graph->edges,
                               _edge.index,
                               _edge.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    // an edge without a payload gives NULL
    if (_graph->edges.payload_size != 0u)
    {
        *_out = d_internal_graph_payload(&_graph->edges,
                                         _edge.index);
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_edge_data_const
  As d_graph_edge_data, for a graph that is only read.
*/
dj_container_status_t
d_graph_edge_data_const(
    const struct dj_graph*  _graph,
    struct dj_graph_edge_id _edge,
    const void**            _out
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

    // only a live edge has a payload
    if (!d_internal_graph_live(&_graph->edges,
                               _edge.index,
                               _edge.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    // an edge without a payload gives NULL
    if (_graph->edges.payload_size != 0u)
    {
        *_out = d_internal_graph_payload(&_graph->edges,
                                         _edge.index);
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_edge_get
  A shallow copy: the bytes, not what they point to.
*/
dj_container_status_t
d_graph_edge_get(
    const struct dj_graph*  _graph,
    struct dj_graph_edge_id _edge,
    void*                   _destination
)
{
    // a graph, and somewhere to copy a payload to
    if ( (!_graph) ||
         ( (!_destination) &&
           (_graph->edges.payload_size != 0u) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // only a live edge has a payload
    if (!d_internal_graph_live(&_graph->edges,
                               _edge.index,
                               _edge.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    // nothing to copy where edges carry no payload
    if (_graph->edges.payload_size != 0u)
    {
        memcpy(_destination,
               d_internal_graph_payload(&_graph->edges,
                                        _edge.index),
               _graph->edges.payload_size);
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_edge_set
  The old payload is dropped before the new one is copied over it.
*/
dj_container_status_t
d_graph_edge_set(
    struct dj_graph*        _graph,
    struct dj_graph_edge_id _edge,
    const void*             _source
)
{
    // a graph to change
    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // only a live edge has a payload to replace
    if (!d_internal_graph_live(&_graph->edges,
                               _edge.index,
                               _edge.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    d_internal_graph_drop(&_graph->edges,
                          _edge.index,
                          _graph->options.edge_drop,
                          _graph->options.context);
    d_internal_graph_fill(&_graph->edges,
                          _edge.index,
                          _source);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_find_edge
  d_internal_graph_between, stopped at the first edge it meets.
*/
dj_container_status_t
d_graph_find_edge(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _from,
    struct dj_graph_vertex_id _to,
    struct dj_graph_edge_id*  _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_edge_none();

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no edge joins what is not there
    if ( (!d_internal_graph_live(&_graph->vertices,
                                 _from.index,
                                 _from.generation)) ||
         (!d_internal_graph_live(&_graph->vertices,
                                 _to.index,
                                 _to.generation)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    uint32_t first = D_INTERNAL_GRAPH_NIL;

    // none joins them that way
    if (d_internal_graph_between(_graph,
                                 _from.index,
                                 _to.index,
                                 D_INTERNAL_GRAPH_NIL,
                                 true,
                                 &first) == 0u)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    *_out = d_internal_graph_edge_id(_graph,
                                     first);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_has_edge
  d_graph_find_edge without the handle.
*/
dj_container_status_t
d_graph_has_edge(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _from,
    struct dj_graph_vertex_id _to
)
{
    struct dj_graph_edge_id found = d_graph_edge_none();

    return d_graph_find_edge(_graph,
                             _from,
                             _to,
                             &found);
}

/*
d_graph_count_edges
  d_internal_graph_between, walked to the end of its list.
*/
dj_container_status_t
d_graph_count_edges(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _from,
    struct dj_graph_vertex_id _to,
    size_t*                   _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0u;

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // no edge joins what is not there
    if ( (!d_internal_graph_live(&_graph->vertices,
                                 _from.index,
                                 _from.generation)) ||
         (!d_internal_graph_live(&_graph->vertices,
                                 _to.index,
                                 _to.generation)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    uint32_t first = D_INTERNAL_GRAPH_NIL;

    *_out = (size_t)d_internal_graph_between(_graph,
                                             _from.index,
                                             _to.index,
                                             D_INTERNAL_GRAPH_NIL,
                                             false,
                                             &first);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_find_out_edge
  The walk d_graph_out_first and d_graph_out_next make, with a test at each
edge.
*/
dj_container_status_t
d_graph_find_out_edge(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _from,
    dj_graph_edge_pred_fn     _predicate,
    void*                     _context,
    struct dj_graph_edge_id*  _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_edge_none();

    if ( (!_graph) ||
         (!_predicate) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a vertex that is not there has no edges
    if (!d_internal_graph_live(&_graph->vertices,
                               _from.index,
                               _from.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    const uint32_t walk = d_internal_graph_walk_of(_graph,
                                                   D_INTERNAL_GRAPH_WALK_OUT);
    struct dj_graph_cursor cursor = d_internal_graph_cursor_begin(_graph,
                                                                  _from.index,
                                                                  walk);

    // each edge leaving it, until the test accepts one
    for (;
         cursor.edge != D_INTERNAL_GRAPH_NIL;
         d_internal_graph_cursor_next(_graph,
                                      _from.index,
                                      walk,
                                      &cursor))
    {
        const struct dj_graph_edge_id id =
            d_internal_graph_edge_id(_graph,
                                     cursor.edge);
        const void* payload = (_graph->edges.payload_size != 0u)
                                  ? d_internal_graph_payload(&_graph->edges,
                                                             cursor.edge)
                                  : NULL;

        if (_predicate(_graph,
                       id,
                       payload,
                       _context))
        {
            *_out = id;

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}

/*
d_graph_reconnect_edge
  The checks see the graph as if the edge were gone, so it never refuses
itself: a simple graph's duplicate check and an acyclic graph's search both
leave it out. Only once they pass is it unlinked and linked again.
*/
dj_container_status_t
d_graph_reconnect_edge(
    struct dj_graph*          _graph,
    struct dj_graph_edge_id   _edge,
    struct dj_graph_vertex_id _from,
    struct dj_graph_vertex_id _to
)
{
    // a graph to change
    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a live edge, and live vertices to move it to
    if ( (!d_internal_graph_live(&_graph->edges,
                                 _edge.index,
                                 _edge.generation))  ||
         (!d_internal_graph_live(&_graph->vertices,
                                 _from.index,
                                 _from.generation))  ||
         (!d_internal_graph_live(&_graph->vertices,
                                 _to.index,
                                 _to.generation)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    struct dj_graph_edge_slot* edge = d_internal_graph_edge(_graph,
                                                            _edge.index);

    // given its own endpoints, in its own order, it stays as it is
    if ( (edge->source == _from.index) &&
         (edge->target == _to.index) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    const dj_container_status_t status =
        d_internal_graph_check_edge(_graph,
                                    _from.index,
                                    _to.index,
                                    _edge.index);

    // an edge the graph's kind refuses
    if (d_container_failed(status))
    {
        return status;
    }

    d_internal_graph_unlink_edge(_graph,
                                 _edge.index);
    edge->source = _from.index;
    edge->target = _to.index;
    d_internal_graph_link_edge(_graph,
                               _edge.index);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_reverse_edge
  A reconnection to the same endpoints the other way; a self-loop turned
around is itself.
*/
dj_container_status_t
d_graph_reverse_edge(
    struct dj_graph*        _graph,
    struct dj_graph_edge_id _edge
)
{
    // a graph to change
    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a live edge to turn
    if (!d_internal_graph_live(&_graph->edges,
                               _edge.index,
                               _edge.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // an undirected edge has no direction to turn
    if ((_graph->options.flags & D_GRAPH_FLAG_UNDIRECTED) != 0u)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    const struct dj_graph_edge_slot* edge = d_internal_graph_edge(_graph,
                                                                  _edge.index);

    return d_graph_reconnect_edge(_graph,
                                  _edge,
                                  d_internal_graph_vertex_id(_graph,
                                                             edge->target),
                                  d_internal_graph_vertex_id(_graph,
                                                             edge->source));
}


//==============================================================================
// 6.  ITERATION
//==============================================================================

/*
d_graph_vertex_first
  The head of the vertex pool's live list.
*/
dj_container_status_t
d_graph_vertex_first(
    const struct dj_graph*     _graph,
    struct dj_graph_vertex_id* _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_vertex_none();

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a graph without vertices
    if (_graph->vertices.first == D_INTERNAL_GRAPH_NIL)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    *_out = d_internal_graph_vertex_id(_graph,
                                       _graph->vertices.first);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_vertex_last
  The tail of the vertex pool's live list.
*/
dj_container_status_t
d_graph_vertex_last(
    const struct dj_graph*     _graph,
    struct dj_graph_vertex_id* _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_vertex_none();

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a graph without vertices
    if (_graph->vertices.last == D_INTERNAL_GRAPH_NIL)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    *_out = d_internal_graph_vertex_id(_graph,
                                       _graph->vertices.last);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_vertex_next
  The live list's next link, from a live vertex only: a removed vertex's links
lead into the free list.
*/
dj_container_status_t
d_graph_vertex_next(
    const struct dj_graph*     _graph,
    struct dj_graph_vertex_id  _vertex,
    struct dj_graph_vertex_id* _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_vertex_none();

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // the cursor must be a live vertex
    if (!d_internal_graph_live(&_graph->vertices,
                               _vertex.index,
                               _vertex.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    const uint32_t next = d_internal_graph_slot(&_graph->vertices,
                                                _vertex.index)->next;

    // the last vertex
    if (next == D_INTERNAL_GRAPH_NIL)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    *_out = d_internal_graph_vertex_id(_graph,
                                       next);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_vertex_prev
  The live list's previous link, from a live vertex only.
*/
dj_container_status_t
d_graph_vertex_prev(
    const struct dj_graph*     _graph,
    struct dj_graph_vertex_id  _vertex,
    struct dj_graph_vertex_id* _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_vertex_none();

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // the cursor must be a live vertex
    if (!d_internal_graph_live(&_graph->vertices,
                               _vertex.index,
                               _vertex.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    const uint32_t prev = d_internal_graph_slot(&_graph->vertices,
                                                _vertex.index)->prev;

    // the first vertex
    if (prev == D_INTERNAL_GRAPH_NIL)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    *_out = d_internal_graph_vertex_id(_graph,
                                       prev);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_edge_first
  The head of the edge pool's live list.
*/
dj_container_status_t
d_graph_edge_first(
    const struct dj_graph*   _graph,
    struct dj_graph_edge_id* _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_edge_none();

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a graph without edges
    if (_graph->edges.first == D_INTERNAL_GRAPH_NIL)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    *_out = d_internal_graph_edge_id(_graph,
                                     _graph->edges.first);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_edge_last
  The tail of the edge pool's live list.
*/
dj_container_status_t
d_graph_edge_last(
    const struct dj_graph*   _graph,
    struct dj_graph_edge_id* _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_edge_none();

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // a graph without edges
    if (_graph->edges.last == D_INTERNAL_GRAPH_NIL)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    *_out = d_internal_graph_edge_id(_graph,
                                     _graph->edges.last);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_edge_next
  The live list's next link, from a live edge only.
*/
dj_container_status_t
d_graph_edge_next(
    const struct dj_graph*   _graph,
    struct dj_graph_edge_id  _edge,
    struct dj_graph_edge_id* _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_edge_none();

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // the cursor must be a live edge
    if (!d_internal_graph_live(&_graph->edges,
                               _edge.index,
                               _edge.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    const uint32_t next = d_internal_graph_slot(&_graph->edges,
                                                _edge.index)->next;

    // the last edge
    if (next == D_INTERNAL_GRAPH_NIL)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    *_out = d_internal_graph_edge_id(_graph,
                                     next);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_edge_prev
  The live list's previous link, from a live edge only.
*/
dj_container_status_t
d_graph_edge_prev(
    const struct dj_graph*   _graph,
    struct dj_graph_edge_id  _edge,
    struct dj_graph_edge_id* _out
)
{
    // the out-parameter is cleared before anything can fail
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = d_graph_edge_none();

    if (!_graph)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // the cursor must be a live edge
    if (!d_internal_graph_live(&_graph->edges,
                               _edge.index,
                               _edge.generation))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    const uint32_t prev = d_internal_graph_slot(&_graph->edges,
                                                _edge.index)->prev;

    // the first edge
    if (prev == D_INTERNAL_GRAPH_NIL)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    *_out = d_internal_graph_edge_id(_graph,
                                     prev);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_graph_out_first
  A walk out: the out-list in a directed graph, both lists in an undirected
one.
*/
dj_container_status_t
d_graph_out_first(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    struct dj_graph_edge_id*  _out
)
{
    return d_internal_graph_walk_first(_graph,
                                       _vertex,
                                       D_INTERNAL_GRAPH_WALK_OUT,
                                       _out);
}

/*
d_graph_out_next
  The edge's place in the walk is found from the edge itself: in the out-list
where the vertex is its source, else in the in-list.
*/
dj_container_status_t
d_graph_out_next(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    struct dj_graph_edge_id   _edge,
    struct dj_graph_edge_id*  _out
)
{
    return d_internal_graph_walk_next(_graph,
                                      _vertex,
                                      _edge,
                                      D_INTERNAL_GRAPH_WALK_OUT,
                                      _out);
}

/*
d_graph_in_first
  A walk in: the in-list in a directed graph, both lists in an undirected
one.
*/
dj_container_status_t
d_graph_in_first(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    struct dj_graph_edge_id*  _out
)
{
    return d_internal_graph_walk_first(_graph,
                                       _vertex,
                                       D_INTERNAL_GRAPH_WALK_IN,
                                       _out);
}

/*
d_graph_in_next
  As d_graph_out_next, for a walk in.
*/
dj_container_status_t
d_graph_in_next(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    struct dj_graph_edge_id   _edge,
    struct dj_graph_edge_id*  _out
)
{
    return d_internal_graph_walk_next(_graph,
                                      _vertex,
                                      _edge,
                                      D_INTERNAL_GRAPH_WALK_IN,
                                      _out);
}
