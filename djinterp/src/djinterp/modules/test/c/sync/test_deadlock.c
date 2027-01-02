/*******************************************************************************
* djinterp [test.sync]                                           test_deadlock.c
*
* The report, watchdog and lock-order tracker of test_deadlock.h.
*   The watchdog's thread waits on the disarmer gate until the deadline; a
* disarm opens the gate and the thread leaves without firing. Firing writes
* the report under the mutex, then raises `fired` and `stop_requested`, so a
* thread that sees `fired` sees the whole report.
*   The tracker keeps a stack of held locks a thread, and the order's edges
* in a flat array; its analysis is a depth-first search from each node not
* yet visited, colouring nodes white, grey and black, a grey node met again
* closing a cycle.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/sync/test_deadlock.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.26
*******************************************************************************/

#include "../../../../../../inc/djinterp/modules/test/c/sync/test_deadlock.h"  // corresponding header

// std
#include <stdlib.h>  // NULL, malloc, calloc, realloc, free, abort
#include <string.h>  // memmove
#include <time.h>    // struct timespec, TIME_UTC
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"                       // framework root
#include "../../../../../../inc/djinterp/c/dtime.h"                          // d_timespec_add
#include "../../../../../../inc/djinterp/c/string_fn.h"                      // d_strncpy_s
#include "../../../../../../inc/djinterp/c/sync/datomic.h"                   // dj_atomic_int
#include "../../../../../../inc/djinterp/c/sync/dcoord.h"                    // dj_gate
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"                    // d_mutex_lock
#include "../../../../../../inc/djinterp/modules/test/c/test_clock.h"        // d_test_clock_real_ns
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_thread.h"  // dj_test_thread
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t, SIZE_MAX


/**
 * @brief Grows an array to hold one more, doubling it from a start of
 *        eight.
 *
 * @param[in,out] _array     the array's pointer.
 * @param[in,out] _capacity  how many it holds room for.
 * @param[in]     _count     how many it holds.
 * @param[in]     _size      the size of one.
 * @return `false` when memory could not be had; the array is as it was.
 */
static bool
d_internal_deadlock_room(
    void**  _array,
    size_t* _capacity,
    size_t  _count,
    size_t  _size
)
{
    size_t cap  = 0u;
    void*  more = NULL;

    // room already
    if (_count < *_capacity)
    {
        return true;
    }

    cap = (*_capacity == 0u) ? 8u
                             : (*_capacity * 2u);

    // too many to count
    if ( (cap < *_capacity) ||
         (cap > (SIZE_MAX / _size)) )
    {
        return false;
    }

    more = realloc(*_array,
                   cap * _size);

    // the memory was not there
    if (more == NULL)
    {
        return false;
    }

    *_array    = more;
    *_capacity = cap;

    return true;
}

/**
 * @brief Records an event in a report, counting it by its kind and raising
 *        `fired`; the event is kept when there is memory for it.
 *
 * @param[in,out] _report     the report.
 * @param[in]     _kind       the kind.
 * @param[in]     _note       what it says, cut to fit; `NULL` says nothing.
 * @param[in]     _thread_id  whose.
 * @param[in]     _lock_a     a lock.
 * @param[in]     _lock_b     another.
 * @return `false` when it could not be kept.
 */
static bool
d_internal_deadlock_record(
    struct dj_test_deadlock_report* _report,
    enum dj_test_deadlock_kind      _kind,
    const char*                     _note,
    size_t                          _thread_id,
    size_t                          _lock_a,
    size_t                          _lock_b
)
{
    struct dj_test_deadlock_event* e    = NULL;
    void*                          room = _report->events;

    _report->fired = true;

    if (_kind == D_TEST_DEADLOCK_TIMEOUT)
    {
        ++_report->timeout_count;
    }
    else if (_kind == D_TEST_DEADLOCK_CYCLE)
    {
        ++_report->cycle_count;
    }

    // no memory to keep it
    if (!d_internal_deadlock_room(&room,
                                  &_report->event_capacity,
                                  _report->event_count,
                                  sizeof(*e)))
    {
        return false;
    }

    _report->events = (struct dj_test_deadlock_event*)room;
    e               = &_report->events[_report->event_count++];
    e->kind         = _kind;
    e->when_ns      = (uint64_t)d_test_clock_real_ns();
    e->thread_id    = _thread_id;
    e->lock_a       = _lock_a;
    e->lock_b       = _lock_b;
    e->note[0]      = '\0';

    if (_note != NULL)
    {
        (void)d_strncpy_s(e->note,
                          sizeof(e->note),
                          _note,
                          sizeof(e->note) - 1u);
    }

    return true;
}

/**
 * @brief The watchdog's thread: waits on the disarmer until the deadline;
 *        unless disarmed, records the timeout, raises the flags, calls the
 *        callback and, when fatal, aborts.
 *
 * @param[in]     _id        unused.
 * @param[in,out] _watchdog  the struct dj_test_watchdog.
 * @return `true` either way: firing is recorded, not a failure.
 */
static bool
d_internal_watchdog_count(
    size_t _id,
    void*  _watchdog
)
{
    struct dj_test_watchdog* w    = (struct dj_test_watchdog*)_watchdog;
    struct timespec          now  = { 0, 0 };
    struct timespec          span = { 0, 0 };
    struct timespec          due  = { 0, 0 };
    int64_t                  wall = 0;

    (void)_id;

    // the platform's calendar, past any test's clock
    wall        = d_test_clock_real_wall_ns();
    now.tv_sec  = (time_t)(wall / 1000000000);
    now.tv_nsec = (long)(wall % 1000000000);
    span.tv_sec  = (time_t)(w->timeout_ns / 1000000000u);
    span.tv_nsec = (long)(w->timeout_ns % 1000000000u);
    d_timespec_add(&now,
                   &span,
                   &due);

    // disarmed in time
    if (d_gate_timedwait(&w->disarmer,
                         &due))
    {
        return true;
    }

    d_mutex_lock(&w->mutex);
    (void)d_internal_deadlock_record(&w->report,
                                     D_TEST_DEADLOCK_TIMEOUT,
                                     (w->description[0] == '\0')
                                         ? "watchdog timeout"
                                         : w->description,
                                     0u,
                                     0u,
                                     0u);
    d_mutex_unlock(&w->mutex);

    d_atomic_store_int(&w->fired,
                       1);
    d_atomic_store_int(&w->stop_requested,
                       1);

    if (w->on_fire != NULL)
    {
        w->on_fire(w->on_fire_context);
    }

    if (w->fatal_on_fire)
    {
        abort();
    }

    return true;
}

/**
 * @brief Finds a thread's stack; the tracker's mutex is held.
 *
 * @param[in] _tracker    the tracker.
 * @param[in] _thread_id  the thread.
 * @return its index; `stack_count` when it has none.
 */
static size_t
d_internal_tracker_find(
    const struct dj_test_lock_tracker* _tracker,
    size_t                             _thread_id
)
{
    size_t i = 0;

    for (i = 0; i < _tracker->stack_count; ++i)
    {
        if (_tracker->stacks[i].thread_id == _thread_id)
        {
            return i;
        }
    }

    return _tracker->stack_count;
}

/**
 * @brief Says whether the graph holds the edge `_from` to `_to`; the
 *        tracker's mutex is held.
 *
 * @param[in] _tracker  the tracker.
 * @param[in] _from     the lock held.
 * @param[in] _to       the lock taken.
 * @return `true` when it does.
 */
static bool
d_internal_tracker_has_edge(
    const struct dj_test_lock_tracker* _tracker,
    size_t                             _from,
    size_t                             _to
)
{
    size_t i = 0;

    for (i = 0; i < _tracker->edge_count; ++i)
    {
        if ( (_tracker->edges[i].from == _from) &&
             (_tracker->edges[i].to == _to) )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Gives a lock's index among the graph's nodes.
 *
 * @param[in] _nodes  the nodes.
 * @param[in] _count  how many.
 * @param[in] _lock   the lock.
 * @return its index; `_count` when it is not a node.
 */
static size_t
d_internal_tracker_index(
    const size_t* _nodes,
    size_t        _count,
    size_t        _lock
)
{
    size_t i = 0;

    for (i = 0; i < _count; ++i)
    {
        if (_nodes[i] == _lock)
        {
            return i;
        }
    }

    return _count;
}

/**
 * @brief Searches depth first from a node for an edge back to a grey node;
 *        the tracker's mutex is held.
 *
 * @param[in]     _tracker  the tracker.
 * @param[in]     _node     the node's index.
 * @param[in]     _nodes    the nodes.
 * @param[in]     _count    how many.
 * @param[in,out] _color    each node's colour: 0 white, 1 grey, 2 black.
 * @param[in,out] _path     the locks on the path from the search's start.
 * @param[in,out] _length   how many.
 * @return `true` when a cycle was closed; the path then ends with the lock
 *         that closed it.
 */
static bool
d_internal_tracker_dfs(
    const struct dj_test_lock_tracker* _tracker,
    size_t                             _node,
    const size_t*                      _nodes,
    size_t                             _count,
    int*                               _color,
    size_t*                            _path,
    size_t*                            _length
)
{
    size_t i = 0;

    _color[_node]       = 1;
    _path[(*_length)++] = _nodes[_node];

    for (i = 0; i < _tracker->edge_count; ++i)
    {
        size_t to = _count;

        // not from this node
        if (_tracker->edges[i].from != _nodes[_node])
        {
            continue;
        }

        to = d_internal_tracker_index(_nodes,
                                      _count,
                                      _tracker->edges[i].to);

        // back to a grey node: a cycle
        if ( (to < _count) &&
             (_color[to] == 1) )
        {
            _path[(*_length)++] = _nodes[to];

            return true;
        }

        // a white node, from which a cycle was closed
        if ( (to < _count)      &&
             (_color[to] == 0)  &&
             (d_internal_tracker_dfs(_tracker,
                                     to,
                                     _nodes,
                                     _count,
                                     _color,
                                     _path,
                                     _length)) )
        {
            return true;
        }
    }

    _color[_node] = 2;
    --(*_length);

    return false;
}

/**
 * @brief Finds a thread's stack of held locks, making an empty one for a
 *        thread new to the tracker; the tracker's mutex is held.
 *
 * @param[in,out] _tracker    the tracker.
 * @param[in]     _thread_id  the thread.
 * @return the stack, or NULL when there was no room for a new one.
 */
static struct dj_test_lock_stack*
d_internal_tracker_stack(
    struct dj_test_lock_tracker* _tracker,
    size_t                       _thread_id
)
{
    struct dj_test_lock_stack* stack = NULL;
    void*                      room  = _tracker->stacks;
    size_t                     at    = 0u;

    at = d_internal_tracker_find(_tracker,
                                 _thread_id);

    // a thread known to it
    if (at < _tracker->stack_count)
    {
        return &_tracker->stacks[at];
    }

    // a thread new to it: a stack made
    if (!d_internal_deadlock_room(&room,
                                  &_tracker->stack_capacity,
                                  _tracker->stack_count,
                                  sizeof(*stack)))
    {
        return NULL;
    }

    _tracker->stacks = (struct dj_test_lock_stack*)room;
    stack            = &_tracker->stacks[at];
    stack->thread_id = _thread_id;
    stack->held      = NULL;
    stack->count     = 0u;
    stack->capacity  = 0u;
    ++_tracker->stack_count;

    return stack;
}

/**
 * @brief Notes a lock taken while another is held: the edge from the held
 *        lock to it, when new, and a cycle where the graph already holds
 *        the edge the other way; the tracker's mutex is held.
 *
 * @param[in,out] _tracker    the tracker.
 * @param[in]     _held       the lock held.
 * @param[in]     _thread_id  the thread taking the lock.
 * @param[in]     _lock_id    the lock taken.
 * @return `true`, or `false` when a new edge found no room.
 */
static bool
d_internal_tracker_edge(
    struct dj_test_lock_tracker* _tracker,
    size_t                       _held,
    size_t                       _thread_id,
    size_t                       _lock_id
)
{
    void* room = _tracker->edges;
    bool  kept = true;

    // the edge, when new
    if (!d_internal_tracker_has_edge(_tracker,
                                     _held,
                                     _lock_id))
    {
        if (d_internal_deadlock_room(&room,
                                     &_tracker->edge_capacity,
                                     _tracker->edge_count,
                                     sizeof(*_tracker->edges)))
        {
            _tracker->edges = (struct dj_test_lock_edge*)room;
            _tracker->edges[_tracker->edge_count].from = _held;
            _tracker->edges[_tracker->edge_count].to   = _lock_id;
            ++_tracker->edge_count;
        }
        else
        {
            kept = false;
        }
    }

    // taken the other way before
    if (d_internal_tracker_has_edge(_tracker,
                                    _lock_id,
                                    _held))
    {
        (void)d_internal_deadlock_record(&_tracker->report,
                                         D_TEST_DEADLOCK_CYCLE,
                                         "AB-BA cycle: edge in both directions",
                                         _thread_id,
                                         _held,
                                         _lock_id);
    }

    return kept;
}


//==============================================================================
// 1.  THE REPORT
//==============================================================================

/*
d_test_deadlock_report_ok
  Nothing fired, and nothing counted.
*/
bool
d_test_deadlock_report_ok(
    const struct dj_test_deadlock_report* _report
)
{
    return ( (_report != NULL)               &&
             (!_report->fired)               &&
             (_report->timeout_count == 0u)  &&
             (_report->cycle_count == 0u) );
}

/*
d_test_deadlock_report_add
  Recorded as the watchdog and tracker record theirs.
*/
bool
d_test_deadlock_report_add(
    struct dj_test_deadlock_report* _report,
    enum dj_test_deadlock_kind      _kind,
    const char*                     _note,
    size_t                          _thread_id
)
{
    // no report
    if (_report == NULL)
    {
        return false;
    }

    return d_internal_deadlock_record(_report,
                                      _kind,
                                      _note,
                                      _thread_id,
                                      0u,
                                      0u);
}

/*
d_test_deadlock_report_clear
  The events given back and every count zeroed; the timeout kept.
*/
void
d_test_deadlock_report_clear(
    struct dj_test_deadlock_report* _report
)
{
    // nothing to clear
    if (_report == NULL)
    {
        return;
    }

    free(_report->events);
    _report->fired          = false;
    _report->timeout_count  = 0u;
    _report->cycle_count    = 0u;
    _report->events         = NULL;
    _report->event_count    = 0u;
    _report->event_capacity = 0u;

    return;
}


//==============================================================================
// 2.  THE WATCHDOG
//==============================================================================

/*
d_test_watchdog_init
  The defaults, an empty report, a closed disarmer and a mutex.
*/
bool
d_test_watchdog_init(
    struct dj_test_watchdog* _watchdog
)
{
    // nothing to make
    if (_watchdog == NULL)
    {
        return false;
    }

    _watchdog->timeout_ns         = 30000000000u;
    _watchdog->on_fire            = NULL;
    _watchdog->on_fire_context    = NULL;
    _watchdog->fatal_on_fire      = false;
    _watchdog->description[0]     = '\0';
    _watchdog->watcher.shared     = NULL;
    _watchdog->watcher.joinable   = false;
    _watchdog->report.events      = NULL;
    _watchdog->report.event_capacity = 0u;
    d_test_deadlock_report_clear(&_watchdog->report);
    _watchdog->report.configured_timeout = _watchdog->timeout_ns;
    d_atomic_init_int(&_watchdog->armed,
                      0);
    d_atomic_init_int(&_watchdog->fired,
                      0);
    d_atomic_init_int(&_watchdog->stop_requested,
                      0);

    // the mutex could not be made
    if (d_mutex_init(&_watchdog->mutex) != D_MUTEX_SUCCESS)
    {
        return false;
    }

    // the disarmer could not be made
    if (!d_gate_init(&_watchdog->disarmer))
    {
        d_mutex_destroy(&_watchdog->mutex);

        return false;
    }

    return true;
}

/*
d_test_watchdog_destroy
  Disarmed, then the events, the thread, the disarmer and the mutex given
back.
*/
void
d_test_watchdog_destroy(
    struct dj_test_watchdog* _watchdog
)
{
    // nothing to give back
    if (_watchdog == NULL)
    {
        return;
    }

    d_test_watchdog_disarm(_watchdog);
    d_test_thread_destroy(&_watchdog->watcher);
    d_test_deadlock_report_clear(&_watchdog->report);
    d_gate_destroy(&_watchdog->disarmer);
    d_mutex_destroy(&_watchdog->mutex);

    return;
}

/*
d_test_watchdog_set_description
  Copied, cut to fit.
*/
void
d_test_watchdog_set_description(
    struct dj_test_watchdog* _watchdog,
    const char*              _description
)
{
    // no watchdog
    if (_watchdog == NULL)
    {
        return;
    }

    _watchdog->description[0] = '\0';

    if (_description != NULL)
    {
        (void)d_strncpy_s(_watchdog->description,
                          sizeof(_watchdog->description),
                          _description,
                          sizeof(_watchdog->description) - 1u);
    }

    return;
}

/*
d_test_watchdog_arm
  The disarmer closed, the timeout noted, a fresh thread started.
*/
bool
d_test_watchdog_arm(
    struct dj_test_watchdog* _watchdog
)
{
    // no watchdog, or it counts already
    if ( (_watchdog == NULL) ||
         (d_atomic_load_int(&_watchdog->armed) != 0) )
    {
        return false;
    }

    d_test_thread_destroy(&_watchdog->watcher);
    d_gate_close(&_watchdog->disarmer);
    _watchdog->report.configured_timeout = _watchdog->timeout_ns;

    // the thread could not be had
    if ( (!d_test_thread_init(&_watchdog->watcher,
                              0u,
                              "deadlock watchdog",
                              d_internal_watchdog_count,
                              _watchdog)) ||
         (!d_test_thread_start(&_watchdog->watcher)) )
    {
        d_test_thread_destroy(&_watchdog->watcher);

        return false;
    }

    d_atomic_store_int(&_watchdog->armed,
                       1);

    return true;
}

/*
d_test_watchdog_disarm
  The disarmer opened, the thread joined.
*/
void
d_test_watchdog_disarm(
    struct dj_test_watchdog* _watchdog
)
{
    // not counting
    if ( (_watchdog == NULL) ||
         (d_atomic_load_int(&_watchdog->armed) == 0) )
    {
        return;
    }

    d_gate_open(&_watchdog->disarmer);
    (void)d_test_thread_join(&_watchdog->watcher);
    d_atomic_store_int(&_watchdog->armed,
                       0);

    return;
}

/*
d_test_watchdog_armed
  The armed flag.
*/
bool
d_test_watchdog_armed(
    const struct dj_test_watchdog* _watchdog
)
{
    return ( (_watchdog != NULL) &&
             (d_atomic_load_int(&_watchdog->armed) != 0) );
}

/*
d_test_watchdog_fired
  The fired flag.
*/
bool
d_test_watchdog_fired(
    const struct dj_test_watchdog* _watchdog
)
{
    return ( (_watchdog != NULL) &&
             (d_atomic_load_int(&_watchdog->fired) != 0) );
}

/*
d_test_watchdog_stop_requested
  The stop flag.
*/
bool
d_test_watchdog_stop_requested(
    const struct dj_test_watchdog* _watchdog
)
{
    return ( (_watchdog != NULL) &&
             (d_atomic_load_int(&_watchdog->stop_requested) != 0) );
}

/*
d_test_watchdog_report
  The watchdog's own report.
*/
const struct dj_test_deadlock_report*
d_test_watchdog_report(
    const struct dj_test_watchdog* _watchdog
)
{
    return (_watchdog != NULL) ? &_watchdog->report
                               : NULL;
}

/*
d_test_watchdog_reset
  Disarmed, the report cleared and the flags lowered.
*/
void
d_test_watchdog_reset(
    struct dj_test_watchdog* _watchdog
)
{
    // no watchdog
    if (_watchdog == NULL)
    {
        return;
    }

    d_test_watchdog_disarm(_watchdog);
    d_mutex_lock(&_watchdog->mutex);
    d_test_deadlock_report_clear(&_watchdog->report);
    d_mutex_unlock(&_watchdog->mutex);
    d_atomic_store_int(&_watchdog->fired,
                       0);
    d_atomic_store_int(&_watchdog->stop_requested,
                       0);

    return;
}

/*
d_test_watchdog_scope_begin
  Timed, described, armed.
*/
bool
d_test_watchdog_scope_begin(
    struct dj_test_watchdog* _watchdog,
    uint64_t                 _timeout_ns,
    const char*              _description
)
{
    // no watchdog
    if (_watchdog == NULL)
    {
        return false;
    }

    _watchdog->timeout_ns = _timeout_ns;

    if (_description != NULL)
    {
        d_test_watchdog_set_description(_watchdog,
                                        _description);
    }

    return d_test_watchdog_arm(_watchdog);
}

/*
d_test_watchdog_scope_end
  Disarmed; whether it did not fire.
*/
bool
d_test_watchdog_scope_end(
    struct dj_test_watchdog* _watchdog
)
{
    d_test_watchdog_disarm(_watchdog);

    return !d_test_watchdog_fired(_watchdog);
}


//==============================================================================
// 3.  THE LOCK-ORDER TRACKER
//==============================================================================

/*
d_test_lock_tracker_init
  No stacks, no edges, an empty report, and a mutex.
*/
bool
d_test_lock_tracker_init(
    struct dj_test_lock_tracker* _tracker
)
{
    // nothing to make
    if (_tracker == NULL)
    {
        return false;
    }

    _tracker->stacks                    = NULL;
    _tracker->stack_count               = 0u;
    _tracker->stack_capacity            = 0u;
    _tracker->edges                     = NULL;
    _tracker->edge_count                = 0u;
    _tracker->edge_capacity             = 0u;
    _tracker->report.events             = NULL;
    _tracker->report.event_capacity     = 0u;
    d_test_deadlock_report_clear(&_tracker->report);
    _tracker->report.configured_timeout = 0u;

    return (d_mutex_init(&_tracker->mutex) == D_MUTEX_SUCCESS);
}

/*
d_test_lock_tracker_destroy
  Reset, then the arrays and the mutex given back.
*/
void
d_test_lock_tracker_destroy(
    struct dj_test_lock_tracker* _tracker
)
{
    // nothing to give back
    if (_tracker == NULL)
    {
        return;
    }

    d_test_lock_tracker_reset(_tracker);
    free(_tracker->stacks);
    free(_tracker->edges);
    _tracker->stacks         = NULL;
    _tracker->stack_capacity = 0u;
    _tracker->edges          = NULL;
    _tracker->edge_capacity  = 0u;
    d_mutex_destroy(&_tracker->mutex);

    return;
}

/*
d_test_lock_tracker_on_acquire
  Under the mutex: the thread's stack found or made; an edge from each held
lock, a cycle recorded where the reverse exists; the lock pushed.
*/
bool
d_test_lock_tracker_on_acquire(
    struct dj_test_lock_tracker* _tracker,
    size_t                       _thread_id,
    size_t                       _lock_id
)
{
    struct dj_test_lock_stack* stack = NULL;
    void*                      room  = NULL;
    size_t                     i     = 0u;
    bool                       kept  = true;

    // no tracker
    if (_tracker == NULL)
    {
        return false;
    }

    d_mutex_lock(&_tracker->mutex);
    stack = d_internal_tracker_stack(_tracker,
                                     _thread_id);

    // no room for a new thread's stack
    if (stack == NULL)
    {
        d_mutex_unlock(&_tracker->mutex);

        return false;
    }

    for (i = 0u; i < stack->count; ++i)
    {
        if (!d_internal_tracker_edge(_tracker,
                                     stack->held[i],
                                     _thread_id,
                                     _lock_id))
        {
            kept = false;
        }
    }

    room = stack->held;

    // the lock pushed
    if (d_internal_deadlock_room(&room,
                                 &stack->capacity,
                                 stack->count,
                                 sizeof(size_t)))
    {
        stack->held                 = (size_t*)room;
        stack->held[stack->count++] = _lock_id;
    }
    else
    {
        kept = false;
    }

    d_mutex_unlock(&_tracker->mutex);

    return kept;
}

/*
d_test_lock_tracker_on_release
  Under the mutex: the latest hold of the lock taken off the thread's stack.
*/
void
d_test_lock_tracker_on_release(
    struct dj_test_lock_tracker* _tracker,
    size_t                       _thread_id,
    size_t                       _lock_id
)
{
    struct dj_test_lock_stack* stack = NULL;
    size_t                     at    = 0u;
    size_t                     i     = 0;

    // no tracker
    if (_tracker == NULL)
    {
        return;
    }

    d_mutex_lock(&_tracker->mutex);
    at = d_internal_tracker_find(_tracker,
                                 _thread_id);

    if (at < _tracker->stack_count)
    {
        stack = &_tracker->stacks[at];

        for (i = stack->count; i > 0u; --i)
        {
            // the latest hold
            if (stack->held[i - 1u] == _lock_id)
            {
                memmove(&stack->held[i - 1u],
                        &stack->held[i],
                        (stack->count - i) * sizeof(size_t));
                --stack->count;

                break;
            }
        }
    }

    d_mutex_unlock(&_tracker->mutex);

    return;
}

/*
d_test_lock_tracker_analyze
  Under the mutex: the nodes gathered from the edges, then a search from
each white node, a cycle recorded for each that closes one.
*/
const struct dj_test_deadlock_report*
d_test_lock_tracker_analyze(
    struct dj_test_lock_tracker* _tracker
)
{
    size_t* nodes  = NULL;
    size_t* path   = NULL;
    int*    color  = NULL;
    size_t  count  = 0u;
    size_t  i      = 0;

    // no tracker
    if (_tracker == NULL)
    {
        return NULL;
    }

    d_mutex_lock(&_tracker->mutex);

    // room for every endpoint, and a path one longer
    if (_tracker->edge_count < ((SIZE_MAX / sizeof(size_t)) / 2u) - 1u)
    {
        nodes = (size_t*)malloc(((2u * _tracker->edge_count) + 1u) *
                                sizeof(size_t));
        path  = (size_t*)malloc(((2u * _tracker->edge_count) + 1u) *
                                sizeof(size_t));
        color = (int*)calloc((2u * _tracker->edge_count) + 1u,
                             sizeof(int));
    }

    if ( (nodes != NULL)  &&
         (path != NULL)   &&
         (color != NULL) )
    {
        for (i = 0; i < _tracker->edge_count; ++i)
        {
            if (d_internal_tracker_index(nodes,
                                         count,
                                         _tracker->edges[i].from) == count)
            {
                nodes[count++] = _tracker->edges[i].from;
            }

            if (d_internal_tracker_index(nodes,
                                         count,
                                         _tracker->edges[i].to) == count)
            {
                nodes[count++] = _tracker->edges[i].to;
            }
        }

        for (i = 0; i < count; ++i)
        {
            size_t length = 0u;

            // visited, or no cycle from here
            if ( (color[i] != 0) ||
                 (!d_internal_tracker_dfs(_tracker,
                                          i,
                                          nodes,
                                          count,
                                          color,
                                          path,
                                          &length)) )
            {
                continue;
            }

            (void)d_internal_deadlock_record(
                &_tracker->report,
                D_TEST_DEADLOCK_CYCLE,
                "graph cycle detected during analysis",
                0u,
                path[0],
                path[length - 1u]);
        }
    }

    d_mutex_unlock(&_tracker->mutex);
    free(nodes);
    free(path);
    free(color);

    return &_tracker->report;
}

/*
d_test_lock_tracker_report
  The tracker's own report.
*/
const struct dj_test_deadlock_report*
d_test_lock_tracker_report(
    const struct dj_test_lock_tracker* _tracker
)
{
    return (_tracker != NULL) ? &_tracker->report
                              : NULL;
}

/*
d_test_lock_tracker_edge_count
  The edges, under the mutex.
*/
size_t
d_test_lock_tracker_edge_count(
    struct dj_test_lock_tracker* _tracker
)
{
    size_t count = 0u;

    // no tracker
    if (_tracker == NULL)
    {
        return 0u;
    }

    d_mutex_lock(&_tracker->mutex);
    count = _tracker->edge_count;
    d_mutex_unlock(&_tracker->mutex);

    return count;
}

/*
d_test_lock_tracker_reset
  Under the mutex: each stack's locks given back, and no stacks, edges or
events left; the arrays kept.
*/
void
d_test_lock_tracker_reset(
    struct dj_test_lock_tracker* _tracker
)
{
    size_t i = 0;

    // no tracker
    if (_tracker == NULL)
    {
        return;
    }

    d_mutex_lock(&_tracker->mutex);

    for (i = 0; i < _tracker->stack_count; ++i)
    {
        free(_tracker->stacks[i].held);
    }

    _tracker->stack_count = 0u;
    _tracker->edge_count  = 0u;
    d_test_deadlock_report_clear(&_tracker->report);
    d_mutex_unlock(&_tracker->mutex);

    return;
}
