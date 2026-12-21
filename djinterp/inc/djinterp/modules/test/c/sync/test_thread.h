/*******************************************************************************
* djinterp [test.sync]                                             test_thread.h
*
* Managed threads for C suites: a thread that records its own life, and a
* group started and joined together.
*   The C face of test_thread.hpp. A struct dj_test_thread runs one worker on
* its own thread and records what became of it: idle, running, completed,
* failed or detached, when it started and when it stopped. A worker is a
* function of the thread's logical id and a context; it returns `false` to
* fail, which is C's form of the C++ face's exception. A group holds any
* number of them, starts them in order and joins them together.
*
*   A JOIN THAT GIVES UP LEAVES NOTHING DANGLING. What the running thread
* writes lives in a small block of its own, counted between the thread and its
* struct dj_test_thread; whichever lets go last frees it. So a timed join that
* gives up, or a detach, lets the caller destroy the struct while the worker
* runs on, as the C++ face's shared state does. The worker's context is the
* caller's, and must outlive the worker.
*
* HOW TO USE
* ----------
*     struct dj_test_thread_group group;
*     size_t                      i = 0;
*
*     d_test_thread_group_init(&group);
*
*     for (i = 0; i < 4u; ++i)
*     {
*         d_test_thread_group_add(&group, i, NULL, my_worker, &shared);
*     }
*
*     d_test_thread_group_start_all(&group);
*     d_test_thread_group_join_all(&group);
*     ok = !d_test_thread_group_any_failed(&group);
*     d_test_thread_group_destroy(&group);
*
* OPTIONS
* -------
*   A timeout is a count of nanoseconds; 0 waits for ever.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/sync/test_thread.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE THREAD
    ----------
    1.  The state, the worker and the callbacks
    2.  The struct
    3.  Its life
    4.  What became of it
2.  THE GROUP
    ---------
    1.  The struct
    2.  Filling it
    3.  Starting and joining
    4.  What became of them
*/

#ifndef DJINTERP_C_TEST_SYNC_TEST_THREAD_H
#define DJINTERP_C_TEST_SYNC_TEST_THREAD_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"        // framework root
#include "../../../../c/sync/dmutex.h"     // dj_thread_t
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE THREAD
//==============================================================================

// 1.1    The state, the worker and the callbacks
//------------------------------------------------------------------------------

// dj_test_thread_state
//   enum: where a struct dj_test_thread is in its life.
enum dj_test_thread_state
{
    D_TEST_THREAD_IDLE      = 0,  // made, not yet started
    D_TEST_THREAD_RUNNING   = 1,  // the worker is running
    D_TEST_THREAD_COMPLETED = 2,  // the worker returned `true`
    D_TEST_THREAD_FAILED    = 3,  // the worker returned `false`
    D_TEST_THREAD_DETACHED  = 4   // detached; no join is possible
};

// dj_test_worker_fn
//   type: a worker. It takes the thread's logical id and the context it was
// given, and returns `false` to fail.
typedef bool (*dj_test_worker_fn)(size_t _id,
                                  void*  _context);

// dj_test_context_fn
//   type: a step taking only a context: a probe's setup.
typedef void (*dj_test_context_fn)(void* _context);

// dj_test_predicate_fn
//   type: a question of a context: an invariant, an observer's look.
typedef bool (*dj_test_predicate_fn)(void* _context);

// 1.2    The struct
//------------------------------------------------------------------------------

// dj_test_thread
//   struct: one managed thread. Read it through the functions below; its
// fields are the functions' business. `shared` points at the counted block
// the running thread writes, a struct dj_test_thread_shared that only
// test_thread.c defines.
struct dj_test_thread
{
    size_t                        id;        // the logical id
    const char*                   name;      // borrowed; `NULL` for none
    struct dj_test_thread_shared* shared;    // the counted block
    dj_thread_t                   handle;    // the thread beneath
    bool                          joinable;  // started, not joined or
                                             // detached
};

// 1.3    Its life
//------------------------------------------------------------------------------

/**
 * @brief Makes an idle thread that will run `_worker(_id, _context)`.
 *
 * @param[out] _thread   the thread.
 * @param[in]  _id       its logical id, which the worker is given.
 * @param[in]  _name     a name, borrowed; `NULL` for none.
 * @param[in]  _worker   the worker.
 * @param[in]  _context  the worker's context, which must outlive it.
 * @return `false` when the counted block could not be had, or `_thread` or
 *         `_worker` is `NULL`.
 */
bool
d_test_thread_init(
    struct dj_test_thread* _thread,
    size_t                 _id,
    const char*            _name,
    dj_test_worker_fn      _worker,
    void*                  _context
);

/**
 * @brief Lets go of a thread: a running one that was neither joined nor
 *        detached is detached first, and runs on to its end.
 *
 * @param[in,out] _thread  the thread; `NULL` does nothing.
 */
void
d_test_thread_destroy(
    struct dj_test_thread* _thread
);

/**
 * @brief Starts an idle thread.
 *
 * @param[in,out] _thread  the thread.
 * @return `false` when it was not idle, or no thread could be made; it stays
 *         idle then.
 */
bool
d_test_thread_start(
    struct dj_test_thread* _thread
);

/**
 * @brief Waits until the worker ends, and joins the thread.
 *
 * @param[in,out] _thread  the thread.
 * @return `true` when it joined, or there was nothing to join.
 */
bool
d_test_thread_join(
    struct dj_test_thread* _thread
);

/**
 * @brief Waits until the worker ends, `_timeout_ns` at most, and joins the
 *        thread if it did.
 *
 * @param[in,out] _thread      the thread.
 * @param[in]     _timeout_ns  how long; 0 waits for ever.
 * @return `true` when it joined, or there was nothing to join; `false` when
 *         the time ran out, the thread still joinable.
 */
bool
d_test_thread_try_join_for(
    struct dj_test_thread* _thread,
    uint64_t               _timeout_ns
);

/**
 * @brief Detaches a started thread, which runs on to its end.
 *
 * @param[in,out] _thread  the thread.
 * @return `false` when it was not joinable.
 */
bool
d_test_thread_detach(
    struct dj_test_thread* _thread
);

// 1.4    What became of it
//------------------------------------------------------------------------------

/**
 * @brief Gives where the thread is in its life.
 *
 * @param[in] _thread  the thread.
 * @return the state; D_TEST_THREAD_DETACHED once detached, whatever the
 *         worker did, and D_TEST_THREAD_IDLE for `NULL`.
 */
enum dj_test_thread_state
d_test_thread_state(
    const struct dj_test_thread* _thread
);

/**
 * @brief Says whether the worker ended by returning `true`.
 *
 * @param[in] _thread  the thread.
 * @return `true` when it completed.
 */
bool
d_test_thread_completed(
    const struct dj_test_thread* _thread
);

/**
 * @brief Says whether the worker ended by returning `false`.
 *
 * @param[in] _thread  the thread.
 * @return `true` when it failed.
 */
bool
d_test_thread_failed(
    const struct dj_test_thread* _thread
);

/**
 * @brief Says whether the thread was started and is not yet joined or
 *        detached.
 *
 * @param[in] _thread  the thread.
 * @return `true` when a join is possible.
 */
bool
d_test_thread_joinable(
    const struct dj_test_thread* _thread
);

/**
 * @brief Gives when the thread was started, on d_clock_ns's clock.
 *
 * @param[in] _thread  the thread.
 * @return the time; 0 before it starts.
 */
uint64_t
d_test_thread_started_at_ns(
    const struct dj_test_thread* _thread
);

/**
 * @brief Gives when the worker ended, on d_clock_ns's clock.
 *
 * @param[in] _thread  the thread.
 * @return the time; 0 while it has not ended, or once it is detached.
 */
uint64_t
d_test_thread_stopped_at_ns(
    const struct dj_test_thread* _thread
);

/**
 * @brief Gives how long the worker ran: to its end, or so far while it runs.
 *
 * @param[in] _thread  the thread.
 * @return the nanoseconds; 0 before it starts.
 */
uint64_t
d_test_thread_elapsed_ns(
    const struct dj_test_thread* _thread
);


//==============================================================================
// 2.  THE GROUP
//==============================================================================

// 2.1    The struct
//------------------------------------------------------------------------------

// dj_test_thread_group
//   struct: threads started and joined together, held in an array the group
// grows. A struct dj_test_thread a group gives out stays valid until the next
// d_test_thread_group_add.
struct dj_test_thread_group
{
    struct dj_test_thread* threads;   // the threads, in order
    size_t                 count;     // how many
    size_t                 capacity;  // how many fit
};

// D_TEST_THREAD_GROUP_INIT
//   constant: an initializer for an empty group.
#define D_TEST_THREAD_GROUP_INIT  { NULL, 0u, 0u }

// 2.2    Filling it
//------------------------------------------------------------------------------

/**
 * @brief Makes an empty group.
 *
 * @param[out] _group  the group; `NULL` does nothing.
 */
void
d_test_thread_group_init(
    struct dj_test_thread_group* _group
);

/**
 * @brief Lets go of every thread (each as d_test_thread_destroy does) and of
 *        the array, leaving the group empty.
 *
 * @param[in,out] _group  the group; `NULL` does nothing.
 */
void
d_test_thread_group_destroy(
    struct dj_test_thread_group* _group
);

/**
 * @brief Adds an idle thread at the end.
 *
 * @param[in,out] _group    the group.
 * @param[in]     _id       its logical id.
 * @param[in]     _name     a name, borrowed; `NULL` for none.
 * @param[in]     _worker   the worker.
 * @param[in]     _context  the worker's context.
 * @return the thread; `NULL` when memory could not be had.
 */
struct dj_test_thread*
d_test_thread_group_add(
    struct dj_test_thread_group* _group,
    size_t                       _id,
    const char*                  _name,
    dj_test_worker_fn            _worker,
    void*                        _context
);

// 2.3    Starting and joining
//------------------------------------------------------------------------------

/**
 * @brief Starts every idle thread, in order.
 *
 * @param[in,out] _group  the group.
 * @return `true` when every idle thread started.
 */
bool
d_test_thread_group_start_all(
    struct dj_test_thread_group* _group
);

/**
 * @brief Joins every joinable thread, in order.
 *
 * @param[in,out] _group  the group.
 */
void
d_test_thread_group_join_all(
    struct dj_test_thread_group* _group
);

/**
 * @brief Joins every joinable thread, all of them within `_timeout_ns` of
 *        the call.
 *
 * @param[in,out] _group       the group.
 * @param[in]     _timeout_ns  how long, for the lot; 0 waits for ever.
 * @return `true` when every thread joined; those that did not stay joinable.
 */
bool
d_test_thread_group_try_join_all_for(
    struct dj_test_thread_group* _group,
    uint64_t                     _timeout_ns
);

// 2.4    What became of them
//------------------------------------------------------------------------------

/**
 * @brief Counts the threads whose worker failed.
 *
 * @param[in] _group  the group.
 * @return the count.
 */
size_t
d_test_thread_group_failure_count(
    const struct dj_test_thread_group* _group
);

/**
 * @brief Says whether any worker failed.
 *
 * @param[in] _group  the group.
 * @return `true` when one did.
 */
bool
d_test_thread_group_any_failed(
    const struct dj_test_thread_group* _group
);

/**
 * @brief Says whether every worker completed.
 *
 * @param[in] _group  the group.
 * @return `true` when all did; `false` for an empty group.
 */
bool
d_test_thread_group_all_completed(
    const struct dj_test_thread_group* _group
);

/**
 * @brief Gives the index of the first thread, in order, whose worker failed.
 *
 * @param[in] _group  the group.
 * @return the index; the group's count when none failed.
 */
size_t
d_test_thread_group_first_failure(
    const struct dj_test_thread_group* _group
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_SYNC_TEST_THREAD_H
