/*******************************************************************************
* djinterp [test.sync]                                             test_thread.c
*
* The managed threads of test_thread.h.
*   A thread's counted block holds two references from the start: one for
* the struct dj_test_thread, one for the thread the start makes. The worker
* writes its end time, then its final state, then opens the block's gate, and
* lets go; a join waits on the gate before it joins, so a timed join is a
* timed wait on the gate and needs no polling. The start time is written by
* the thread that starts it, before the thread exists, so the struct's side
* reads it with no race; the end time is read only once the final state is
* seen, which the worker stores after it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/sync/test_thread.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.26
*******************************************************************************/

#include "../../../../../../inc/djinterp/modules/test/c/sync/test_thread.h"  // corresponding header

// std
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // malloc, realloc, free
#include <time.h>    // struct timespec, TIME_UTC
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"              // framework root
#include "../../../../../../inc/djinterp/c/dtime.h"                 // d_timespec_add
#include "../../../../../../inc/djinterp/c/sync/datomic.h"          // dj_atomic_int
#include "../../../../../../inc/djinterp/c/sync/dcoord.h"           // dj_gate
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"           // d_thread_create
#include "../../../../../../inc/djinterp/modules/test/c/test_clock.h"  // d_test_clock_real_ns
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t, SIZE_MAX


// dj_test_thread_shared
//   struct: the counted block. `state` and `refs` are the only fields both
// sides touch at once; `detached` is the struct's side's alone.
struct dj_test_thread_shared
{
    dj_atomic_int     refs;        // the holders: the struct, the thread
    dj_atomic_int     state;       // an enum dj_test_thread_state
    uint64_t          started_ns;  // written before the thread exists
    uint64_t          stopped_ns;  // written before the final state
    size_t            id;          // the logical id
    dj_test_worker_fn worker;      // the worker
    void*             context;     // its context
    bool              detached;    // the struct's side detached it
    struct dj_gate    done;        // opened when the worker ends
};

/**
 * @brief Lets go of one reference to a counted block, freeing it with the
 *        last.
 *
 * @param[in,out] _shared  the block; `NULL` does nothing.
 */
static void
d_internal_test_thread_release(
    struct dj_test_thread_shared* _shared
)
{
    // someone else still holds it
    if ( (_shared == NULL) ||
         (d_atomic_fetch_sub_int(&_shared->refs,
                                 1) != 1) )
    {
        return;
    }

    d_gate_destroy(&_shared->done);
    free(_shared);

    return;
}

/**
 * @brief The body of every managed thread: runs the worker, records how it
 *        ended, opens the gate, and lets go of the block.
 *
 * @param[in,out] _arg  the counted block.
 * @return D_THREAD_SUCCESS: what the worker did is in the block, not here.
 */
static dj_thread_result_t
d_internal_test_thread_entry(
    void* _arg
)
{
    struct dj_test_thread_shared* s  = (struct dj_test_thread_shared*)_arg;
    bool                          ok = s->worker(s->id,
                                                 s->context);

    s->stopped_ns = (uint64_t)d_test_clock_real_ns();
    d_atomic_store_int(&s->state,
                       ok ? (int)D_TEST_THREAD_COMPLETED
                          : (int)D_TEST_THREAD_FAILED);
    d_gate_open(&s->done);
    d_internal_test_thread_release(s);

    return D_THREAD_SUCCESS;
}

/**
 * @brief Makes the absolute realtime deadline `_timeout_ns` from now, as the
 *        meeting points take it.
 *
 * @param[in]  _timeout_ns  how long from now.
 * @param[out] _deadline    the deadline.
 */
static void
d_internal_test_thread_deadline(
    uint64_t         _timeout_ns,
    struct timespec* _deadline
)
{
    struct timespec now  = { 0, 0 };
    struct timespec span = { 0, 0 };
    int64_t         wall = 0;

    // the platform's calendar, past any test's clock
    wall        = d_test_clock_real_wall_ns();
    now.tv_sec  = (time_t)(wall / 1000000000);
    now.tv_nsec = (long)(wall % 1000000000);
    span.tv_sec  = (time_t)(_timeout_ns / 1000000000u);
    span.tv_nsec = (long)(_timeout_ns % 1000000000u);
    d_timespec_add(&now,
                   &span,
                   _deadline);

    return;
}

/**
 * @brief Joins a thread once its worker has ended, waiting until `_deadline`
 *        at most.
 *
 * @param[in,out] _thread    the thread.
 * @param[in]     _deadline  an absolute realtime deadline; `NULL` waits for
 *                           ever.
 * @return `true` when it joined, or there was nothing to join.
 */
static bool
d_internal_test_thread_join_until(
    struct dj_test_thread* _thread,
    const struct timespec* _deadline
)
{
    // nothing to join
    if ( (_thread == NULL) ||
         (!_thread->joinable) )
    {
        return true;
    }

    // the worker has not ended in time
    if ( (_deadline != NULL) &&
         (!d_gate_timedwait(&_thread->shared->done,
                            _deadline)) )
    {
        return false;
    }

    (void)d_thread_join(_thread->handle,
                        NULL);
    _thread->joinable = false;

    return true;
}


//==============================================================================
// 1.  THE THREAD
//==============================================================================

/*
d_test_thread_init
  Makes an idle thread over a fresh counted block.
*/
bool
d_test_thread_init(
    struct dj_test_thread* _thread,
    size_t                 _id,
    const char*            _name,
    dj_test_worker_fn      _worker,
    void*                  _context
)
{
    struct dj_test_thread_shared* s = NULL;

    // nothing to make
    if ( (_thread == NULL) ||
         (_worker == NULL) )
    {
        return false;
    }

    _thread->id       = _id;
    _thread->name     = _name;
    _thread->shared   = NULL;
    _thread->joinable = false;

    s = (struct dj_test_thread_shared*)malloc(sizeof(*s));

    // the memory was not there
    if (s == NULL)
    {
        return false;
    }

    // the gate could not be made
    if (!d_gate_init(&s->done))
    {
        free(s);

        return false;
    }

    d_atomic_init_int(&s->refs,
                      1);
    d_atomic_init_int(&s->state,
                      (int)D_TEST_THREAD_IDLE);
    s->started_ns = 0u;
    s->stopped_ns = 0u;
    s->id         = _id;
    s->worker     = _worker;
    s->context    = _context;
    s->detached   = false;

    _thread->shared = s;

    return true;
}

/*
d_test_thread_destroy
  Detaches a thread still joinable, and lets go of the block.
*/
void
d_test_thread_destroy(
    struct dj_test_thread* _thread
)
{
    // nothing to let go of
    if ( (_thread == NULL) ||
         (_thread->shared == NULL) )
    {
        return;
    }

    if (_thread->joinable)
    {
        (void)d_test_thread_detach(_thread);
    }

    d_internal_test_thread_release(_thread->shared);
    _thread->shared = NULL;

    return;
}

/*
d_test_thread_start
  Takes a second reference for the thread, records the start, and makes it.
*/
bool
d_test_thread_start(
    struct dj_test_thread* _thread
)
{
    struct dj_test_thread_shared* s = NULL;

    // not an idle thread
    if ( (_thread == NULL)              ||
         (_thread->shared == NULL)      ||
         (d_atomic_load_int(&_thread->shared->state) !=
              (int)D_TEST_THREAD_IDLE)  ||
         (_thread->shared->detached) )
    {
        return false;
    }

    s = _thread->shared;
    (void)d_atomic_fetch_add_int(&s->refs,
                                 1);
    s->started_ns = (uint64_t)d_test_clock_real_ns();
    d_atomic_store_int(&s->state,
                       (int)D_TEST_THREAD_RUNNING);

    // no thread could be made: back to idle, and the reference back
    if (d_thread_create(&_thread->handle,
                        d_internal_test_thread_entry,
                        s) != D_MUTEX_SUCCESS)
    {
        d_atomic_store_int(&s->state,
                           (int)D_TEST_THREAD_IDLE);
        s->started_ns = 0u;
        (void)d_atomic_fetch_sub_int(&s->refs,
                                     1);

        return false;
    }

    _thread->joinable = true;

    return true;
}

/*
d_test_thread_join
  Waits on the gate for ever, then joins.
*/
bool
d_test_thread_join(
    struct dj_test_thread* _thread
)
{
    return d_internal_test_thread_join_until(_thread,
                                             NULL);
}

/*
d_test_thread_try_join_for
  Waits on the gate until a deadline, then joins if the worker ended.
*/
bool
d_test_thread_try_join_for(
    struct dj_test_thread* _thread,
    uint64_t               _timeout_ns
)
{
    struct timespec deadline = { 0, 0 };

    // for ever
    if (_timeout_ns == 0u)
    {
        return d_test_thread_join(_thread);
    }

    d_internal_test_thread_deadline(_timeout_ns,
                                    &deadline);

    return d_internal_test_thread_join_until(_thread,
                                             &deadline);
}

/*
d_test_thread_detach
  Detaches a joinable thread; its reference stays the thread's to let go.
*/
bool
d_test_thread_detach(
    struct dj_test_thread* _thread
)
{
    // nothing to detach
    if ( (_thread == NULL) ||
         (!_thread->joinable) )
    {
        return false;
    }

    (void)d_thread_detach(_thread->handle);
    _thread->joinable         = false;
    _thread->shared->detached = true;

    return true;
}

/*
d_test_thread_state
  Detached first, then the block's state.
*/
enum dj_test_thread_state
d_test_thread_state(
    const struct dj_test_thread* _thread
)
{
    // no block
    if ( (_thread == NULL) ||
         (_thread->shared == NULL) )
    {
        return D_TEST_THREAD_IDLE;
    }

    if (_thread->shared->detached)
    {
        return D_TEST_THREAD_DETACHED;
    }

    return (enum dj_test_thread_state)d_atomic_load_int(
               &_thread->shared->state);
}

/*
d_test_thread_completed
  Whether the state is completed.
*/
bool
d_test_thread_completed(
    const struct dj_test_thread* _thread
)
{
    return (d_test_thread_state(_thread) == D_TEST_THREAD_COMPLETED);
}

/*
d_test_thread_failed
  Whether the state is failed.
*/
bool
d_test_thread_failed(
    const struct dj_test_thread* _thread
)
{
    return (d_test_thread_state(_thread) == D_TEST_THREAD_FAILED);
}

/*
d_test_thread_joinable
  Started, and neither joined nor detached.
*/
bool
d_test_thread_joinable(
    const struct dj_test_thread* _thread
)
{
    return ( (_thread != NULL) &&
             (_thread->joinable) );
}

/*
d_test_thread_started_at_ns
  The start time, written before the thread existed.
*/
uint64_t
d_test_thread_started_at_ns(
    const struct dj_test_thread* _thread
)
{
    // no block
    if ( (_thread == NULL) ||
         (_thread->shared == NULL) )
    {
        return 0u;
    }

    return _thread->shared->started_ns;
}

/*
d_test_thread_stopped_at_ns
  The end time, read only once a final state is seen.
*/
uint64_t
d_test_thread_stopped_at_ns(
    const struct dj_test_thread* _thread
)
{
    enum dj_test_thread_state state = d_test_thread_state(_thread);

    // not ended, or not ours to read
    if ( (state != D_TEST_THREAD_COMPLETED) &&
         (state != D_TEST_THREAD_FAILED) )
    {
        return 0u;
    }

    return _thread->shared->stopped_ns;
}

/*
d_test_thread_elapsed_ns
  To the end once it ended; to now while it runs.
*/
uint64_t
d_test_thread_elapsed_ns(
    const struct dj_test_thread* _thread
)
{
    uint64_t started = d_test_thread_started_at_ns(_thread);
    uint64_t stopped = d_test_thread_stopped_at_ns(_thread);

    // never started
    if (started == 0u)
    {
        return 0u;
    }

    // still running, or detached
    if (stopped == 0u)
    {
        stopped = (uint64_t)d_test_clock_real_ns();
    }

    return (stopped > started) ? (stopped - started)
                               : 0u;
}


//==============================================================================
// 2.  THE GROUP
//==============================================================================

/*
d_test_thread_group_init
  An empty group, with no array.
*/
void
d_test_thread_group_init(
    struct dj_test_thread_group* _group
)
{
    // nothing to make
    if (_group == NULL)
    {
        return;
    }

    _group->threads  = NULL;
    _group->count    = 0u;
    _group->capacity = 0u;

    return;
}

/*
d_test_thread_group_destroy
  Each thread let go of, then the array.
*/
void
d_test_thread_group_destroy(
    struct dj_test_thread_group* _group
)
{
    size_t i = 0;

    // nothing to let go of
    if (_group == NULL)
    {
        return;
    }

    for (i = 0; i < _group->count; ++i)
    {
        d_test_thread_destroy(&_group->threads[i]);
    }

    free(_group->threads);
    d_test_thread_group_init(_group);

    return;
}

/*
d_test_thread_group_add
  Grows the array to twice, or to four, then makes the thread at the end. A
running thread never reads its struct dj_test_thread, so moving the array
moves nothing a thread holds.
*/
struct dj_test_thread*
d_test_thread_group_add(
    struct dj_test_thread_group* _group,
    size_t                       _id,
    const char*                  _name,
    dj_test_worker_fn            _worker,
    void*                        _context
)
{
    struct dj_test_thread* slot = NULL;

    // no group
    if (_group == NULL)
    {
        return NULL;
    }

    // full: grow
    if (_group->count == _group->capacity)
    {
        size_t                 cap  = (_group->capacity == 0u)
                                          ? 4u
                                          : (_group->capacity * 2u);
        struct dj_test_thread* more = NULL;

        // too many to count
        if ( (cap < _group->capacity) ||
             (cap > (SIZE_MAX / sizeof(*more))) )
        {
            return NULL;
        }

        more = (struct dj_test_thread*)realloc(_group->threads,
                                               cap * sizeof(*more));

        // the memory was not there
        if (more == NULL)
        {
            return NULL;
        }

        _group->threads  = more;
        _group->capacity = cap;
    }

    slot = &_group->threads[_group->count];

    // the thread could not be made
    if (!d_test_thread_init(slot,
                            _id,
                            _name,
                            _worker,
                            _context))
    {
        return NULL;
    }

    ++_group->count;

    return slot;
}

/*
d_test_thread_group_start_all
  Every idle thread, in order; a failure to start does not stop the rest.
*/
bool
d_test_thread_group_start_all(
    struct dj_test_thread_group* _group
)
{
    size_t i   = 0;
    bool   all = true;

    // no group
    if (_group == NULL)
    {
        return false;
    }

    for (i = 0; i < _group->count; ++i)
    {
        // an idle one that would not start
        if ( (d_test_thread_state(&_group->threads[i]) ==
                  D_TEST_THREAD_IDLE)                       &&
             (!d_test_thread_start(&_group->threads[i])) )
        {
            all = false;
        }
    }

    return all;
}

/*
d_test_thread_group_join_all
  Every joinable thread, in order.
*/
void
d_test_thread_group_join_all(
    struct dj_test_thread_group* _group
)
{
    size_t i = 0;

    // no group
    if (_group == NULL)
    {
        return;
    }

    for (i = 0; i < _group->count; ++i)
    {
        (void)d_test_thread_join(&_group->threads[i]);
    }

    return;
}

/*
d_test_thread_group_try_join_all_for
  One deadline for the lot; every thread is tried, even after one misses.
*/
bool
d_test_thread_group_try_join_all_for(
    struct dj_test_thread_group* _group,
    uint64_t                     _timeout_ns
)
{
    struct timespec deadline = { 0, 0 };
    size_t          i        = 0;
    bool            all      = true;

    // no group
    if (_group == NULL)
    {
        return true;
    }

    // for ever
    if (_timeout_ns == 0u)
    {
        d_test_thread_group_join_all(_group);

        return true;
    }

    d_internal_test_thread_deadline(_timeout_ns,
                                    &deadline);

    for (i = 0; i < _group->count; ++i)
    {
        // this one is still running
        if (!d_internal_test_thread_join_until(&_group->threads[i],
                                               &deadline))
        {
            all = false;
        }
    }

    return all;
}

/*
d_test_thread_group_failure_count
  The threads whose state is failed.
*/
size_t
d_test_thread_group_failure_count(
    const struct dj_test_thread_group* _group
)
{
    size_t i     = 0;
    size_t count = 0u;

    // no group
    if (_group == NULL)
    {
        return 0u;
    }

    for (i = 0; i < _group->count; ++i)
    {
        if (d_test_thread_failed(&_group->threads[i]))
        {
            ++count;
        }
    }

    return count;
}

/*
d_test_thread_group_any_failed
  Whether the failures are more than none.
*/
bool
d_test_thread_group_any_failed(
    const struct dj_test_thread_group* _group
)
{
    return (d_test_thread_group_failure_count(_group) != 0u);
}

/*
d_test_thread_group_all_completed
  A group with threads, every one completed.
*/
bool
d_test_thread_group_all_completed(
    const struct dj_test_thread_group* _group
)
{
    size_t i = 0;

    // nothing to have completed
    if ( (_group == NULL) ||
         (_group->count == 0u) )
    {
        return false;
    }

    for (i = 0; i < _group->count; ++i)
    {
        if (!d_test_thread_completed(&_group->threads[i]))
        {
            return false;
        }
    }

    return true;
}

/*
d_test_thread_group_first_failure
  The first failed thread's index, or the count.
*/
size_t
d_test_thread_group_first_failure(
    const struct dj_test_thread_group* _group
)
{
    size_t i = 0;

    // no group
    if (_group == NULL)
    {
        return 0u;
    }

    for (i = 0; i < _group->count; ++i)
    {
        if (d_test_thread_failed(&_group->threads[i]))
        {
            return i;
        }
    }

    return _group->count;
}
