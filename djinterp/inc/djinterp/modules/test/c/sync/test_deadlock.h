/*******************************************************************************
* djinterp [test.sync]                                           test_deadlock.h
*
* Deadlock detection for C suites: a watchdog that fires unless disarmed in
* time, and a tracker of the order threads take their locks in, which finds
* the cycles that make a deadlock possible.
*   The C face of test_deadlock.hpp. Both record what they find in the same
* report: whether anything fired, the timeouts and cycles counted, and each
* event with its kind, its note, its time, its thread and its locks.
*   The watchdog waits on a gate of its own, so a disarm ends the wait at
* once. When it fires it records the timeout, raises its stop request (which
* the guarded code may poll to give up), calls its callback and, when told
* to be fatal, aborts.
*   The tracker adds an edge from each lock a thread holds to each lock it
* then takes. Taking a lock whose reverse edge exists is recorded at once as
* an AB-BA cycle; d_test_lock_tracker_analyze searches the whole graph for
* longer cycles, recording one for each it finds, as the C++ face does.
*   C has no destructors, so the C++ face's scoped watchdog is a pair of
* calls: d_test_watchdog_scope_begin and d_test_watchdog_scope_end.
*
* HOW TO USE
* ----------
*     struct dj_test_watchdog wd;
*
*     d_test_watchdog_init(&wd);
*     wd.timeout_ns = 5000000000u;
*     d_test_watchdog_set_description(&wd, "waiting for the lock");
*     d_test_watchdog_arm(&wd);
*     // ... what must finish within five seconds ...
*     d_test_watchdog_disarm(&wd);
*     ok = d_test_deadlock_report_ok(d_test_watchdog_report(&wd));
*     d_test_watchdog_destroy(&wd);
*
* OPTIONS
* -------
*   A watchdog's `timeout_ns`, `on_fire`, `on_fire_context` and
* `fatal_on_fire`, set while it is disarmed; d_test_watchdog_init gives the
* C++ face's defaults: thirty seconds, no callback, not fatal.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/sync/test_deadlock.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE REPORT
    ----------
2.  THE WATCHDOG
    ------------
    1.  The watchdog
    2.  The scope
3.  THE LOCK-ORDER TRACKER
    ----------------------
*/

#ifndef DJINTERP_C_TEST_SYNC_TEST_DEADLOCK_H
#define DJINTERP_C_TEST_SYNC_TEST_DEADLOCK_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"      // framework root
#include "../../../../c/sync/datomic.h"  // dj_atomic_int
#include "../../../../c/sync/dcoord.h"   // dj_gate
#include "../../../../c/sync/dmutex.h"   // dj_mutex_t
#include "./test_thread.h"               // dj_test_thread
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE REPORT
//==============================================================================

// dj_test_deadlock_kind
//   enum: what kind of event was recorded.
enum dj_test_deadlock_kind
{
    D_TEST_DEADLOCK_TIMEOUT       = 0,  // a watchdog fired
    D_TEST_DEADLOCK_CYCLE         = 1,  // a cycle in the order of locks
    D_TEST_DEADLOCK_ABANDONED     = 2,  // a join timed out
    D_TEST_DEADLOCK_USER_REPORTED = 3   // the caller reported it
};

// D_TEST_DEADLOCK_NOTE_MAX
//   constant: the room for an event's note, and a watchdog's description,
// the ending 0 included; longer text is cut.
#define D_TEST_DEADLOCK_NOTE_MAX  128u

// dj_test_deadlock_event
//   struct: one event, recorded.
struct dj_test_deadlock_event
{
    enum dj_test_deadlock_kind kind;                            // what
    char                       note[D_TEST_DEADLOCK_NOTE_MAX];  // said
    uint64_t                   when_ns;                         // when, on
                                                                // d_clock_ns
    size_t                     thread_id;                       // whose
    size_t                     lock_a;                          // a lock
    size_t                     lock_b;                          // another
};

// dj_test_deadlock_report
//   struct: what a watchdog or a tracker found. Its events are allocated as
// they come; an event that finds no memory is counted, not kept.
struct dj_test_deadlock_report
{
    bool                           fired;               // anything found
    size_t                         timeout_count;       // the timeouts
    size_t                         cycle_count;         // the cycles
    struct dj_test_deadlock_event* events;              // each kept
    size_t                         event_count;         // how many kept
    size_t                         event_capacity;      // how many fit
    uint64_t                       configured_timeout;  // a watchdog's
};

/**
 * @brief Says whether a report found nothing.
 *
 * @param[in] _report  the report.
 * @return `true` when nothing fired and nothing was counted.
 */
bool
d_test_deadlock_report_ok(
    const struct dj_test_deadlock_report* _report
);

/**
 * @brief Records an event in a report of the caller's own, as the caller
 *        sees fit: a join abandoned, or anything the caller reports.
 *
 * @param[in,out] _report     the report; it must not be a running
 *                            watchdog's or a tracker's in use.
 * @param[in]     _kind       the kind.
 * @param[in]     _note       what to say, copied (and cut to fit).
 * @param[in]     _thread_id  whose.
 * @return `false` when the event could not be kept; it is counted anyway.
 */
bool
d_test_deadlock_report_add(
    struct dj_test_deadlock_report* _report,
    enum dj_test_deadlock_kind      _kind,
    const char*                     _note,
    size_t                          _thread_id
);

/**
 * @brief Gives back a report's events, leaving it empty; its configured
 *        timeout stays.
 *
 * @param[in,out] _report  the report; `NULL` does nothing.
 */
void
d_test_deadlock_report_clear(
    struct dj_test_deadlock_report* _report
);


//==============================================================================
// 2.  THE WATCHDOG
//==============================================================================

// 2.1    The watchdog
//------------------------------------------------------------------------------

// dj_test_watchdog
//   struct: a timer of one shot. Set `timeout_ns`, `on_fire`,
// `on_fire_context` and `fatal_on_fire` while it is disarmed; read the rest
// through the functions below. It may be armed again after a disarm.
struct dj_test_watchdog
{
    uint64_t                       timeout_ns;       // the deadline
    dj_test_context_fn             on_fire;          // runs when it fires
    void*                          on_fire_context;  // its context
    bool                           fatal_on_fire;    // abort when it fires
    char                           description[D_TEST_DEADLOCK_NOTE_MAX];
    struct dj_test_thread          watcher;          // the counting thread
    struct dj_gate                 disarmer;         // opened to disarm
    dj_atomic_int                  armed;            // whether it counts
    dj_atomic_int                  fired;            // once it fired
    dj_atomic_int                  stop_requested;   // raised on firing
    dj_mutex_t                     mutex;            // guards `report`
    struct dj_test_deadlock_report report;           // what it found
};

/**
 * @brief Makes a disarmed watchdog, with the defaults.
 *
 * @param[out] _watchdog  the watchdog.
 * @return `false` when its mutex or gate could not be made, or it is `NULL`.
 */
bool
d_test_watchdog_init(
    struct dj_test_watchdog* _watchdog
);

/**
 * @brief Disarms a watchdog if it counts, and gives back its events, gate
 *        and mutex.
 *
 * @param[in,out] _watchdog  the watchdog; `NULL` does nothing.
 */
void
d_test_watchdog_destroy(
    struct dj_test_watchdog* _watchdog
);

/**
 * @brief Sets the description its events give; empty says "watchdog
 *        timeout".
 *
 * @param[in,out] _watchdog     the watchdog, disarmed.
 * @param[in]     _description  the description, copied (and cut to fit);
 *                              `NULL` empties it.
 */
void
d_test_watchdog_set_description(
    struct dj_test_watchdog* _watchdog,
    const char*              _description
);

/**
 * @brief Starts the count: unless disarmed within `timeout_ns`, it fires.
 *
 * @param[in,out] _watchdog  the watchdog, disarmed.
 * @return `false` when it counts already, or its thread could not be had.
 */
bool
d_test_watchdog_arm(
    struct dj_test_watchdog* _watchdog
);

/**
 * @brief Ends the count at once, and joins the counting thread (after its
 *        callback, if it fired).
 *
 * @param[in,out] _watchdog  the watchdog; a disarmed one is left as it is.
 */
void
d_test_watchdog_disarm(
    struct dj_test_watchdog* _watchdog
);

/**
 * @brief Says whether the watchdog counts.
 *
 * @param[in] _watchdog  the watchdog.
 * @return `true` between arm and disarm.
 */
bool
d_test_watchdog_armed(
    const struct dj_test_watchdog* _watchdog
);

/**
 * @brief Says whether it fired; once `true`, its report is complete.
 *
 * @param[in] _watchdog  the watchdog.
 * @return `true` once it fired, until a reset.
 */
bool
d_test_watchdog_fired(
    const struct dj_test_watchdog* _watchdog
);

/**
 * @brief Says whether the guarded code should give up: the watchdog fired.
 *
 * @param[in] _watchdog  the watchdog.
 * @return `true` once it fired, until a reset.
 */
bool
d_test_watchdog_stop_requested(
    const struct dj_test_watchdog* _watchdog
);

/**
 * @brief Gives what the watchdog found.
 *
 * @param[in] _watchdog  the watchdog: disarmed, or fired.
 * @return the report, the watchdog's own.
 */
const struct dj_test_deadlock_report*
d_test_watchdog_report(
    const struct dj_test_watchdog* _watchdog
);

/**
 * @brief Disarms the watchdog and clears what it found, its timeout kept.
 *
 * @param[in,out] _watchdog  the watchdog.
 */
void
d_test_watchdog_reset(
    struct dj_test_watchdog* _watchdog
);

// 2.2    The scope
//------------------------------------------------------------------------------

/**
 * @brief Sets the watchdog's timeout and description, and arms it.
 *
 * @param[in,out] _watchdog     the watchdog, disarmed.
 * @param[in]     _timeout_ns   the deadline.
 * @param[in]     _description  the description; `NULL` keeps it.
 * @return as d_test_watchdog_arm.
 */
bool
d_test_watchdog_scope_begin(
    struct dj_test_watchdog* _watchdog,
    uint64_t                 _timeout_ns,
    const char*              _description
);

/**
 * @brief Disarms the watchdog a scope armed.
 *
 * @param[in,out] _watchdog  the watchdog.
 * @return `true` when it did not fire.
 */
bool
d_test_watchdog_scope_end(
    struct dj_test_watchdog* _watchdog
);


//==============================================================================
// 3.  THE LOCK-ORDER TRACKER
//==============================================================================

// dj_test_lock_stack
//   struct: the locks one thread holds, in the order taken.
struct dj_test_lock_stack
{
    size_t  thread_id;  // the thread
    size_t* held;       // its locks
    size_t  count;      // how many
    size_t  capacity;   // how many fit
};

// dj_test_lock_edge
//   struct: one edge of the order: `to` was taken while `from` was held.
struct dj_test_lock_edge
{
    size_t from;  // the lock held
    size_t to;    // the lock taken
};

// dj_test_lock_tracker
//   struct: a tracker, safe to report to from many threads. Read it through
// the functions below.
struct dj_test_lock_tracker
{
    dj_mutex_t                     mutex;           // guards the rest
    struct dj_test_lock_stack*     stacks;          // a stack a thread
    size_t                         stack_count;     // how many
    size_t                         stack_capacity;  // how many fit
    struct dj_test_lock_edge*      edges;           // the graph of order
    size_t                         edge_count;      // how many
    size_t                         edge_capacity;   // how many fit
    struct dj_test_deadlock_report report;          // what was found
};

/**
 * @brief Makes an empty tracker.
 *
 * @param[out] _tracker  the tracker.
 * @return `false` when its mutex could not be made, or it is `NULL`.
 */
bool
d_test_lock_tracker_init(
    struct dj_test_lock_tracker* _tracker
);

/**
 * @brief Gives back a tracker's stacks, edges, events and mutex; no thread
 *        may be reporting to it.
 *
 * @param[in,out] _tracker  the tracker; `NULL` does nothing.
 */
void
d_test_lock_tracker_destroy(
    struct dj_test_lock_tracker* _tracker
);

/**
 * @brief Reports that `_thread_id` took `_lock_id`: an edge to it from each
 *        lock the thread holds, and an AB-BA cycle recorded for each whose
 *        reverse edge exists.
 *
 * @param[in,out] _tracker    the tracker.
 * @param[in]     _thread_id  the thread.
 * @param[in]     _lock_id    the lock.
 * @return `false` when memory could not be had; the tracker then misses
 *         this lock.
 */
bool
d_test_lock_tracker_on_acquire(
    struct dj_test_lock_tracker* _tracker,
    size_t                       _thread_id,
    size_t                       _lock_id
);

/**
 * @brief Reports that `_thread_id` let go of `_lock_id`: the latest hold of
 *        it leaves the thread's stack.
 *
 * @param[in,out] _tracker    the tracker.
 * @param[in]     _thread_id  the thread.
 * @param[in]     _lock_id    the lock.
 */
void
d_test_lock_tracker_on_release(
    struct dj_test_lock_tracker* _tracker,
    size_t                       _thread_id,
    size_t                       _lock_id
);

/**
 * @brief Searches the whole graph for cycles, recording one event for each
 *        search that finds one; its locks are where the search began and
 *        the lock that closed the cycle.
 *
 * @param[in,out] _tracker  the tracker.
 * @return the report, the tracker's own; read it with no thread reporting.
 */
const struct dj_test_deadlock_report*
d_test_lock_tracker_analyze(
    struct dj_test_lock_tracker* _tracker
);

/**
 * @brief Gives what the tracker found so far, without searching.
 *
 * @param[in] _tracker  the tracker.
 * @return the report, the tracker's own; read it with no thread reporting.
 */
const struct dj_test_deadlock_report*
d_test_lock_tracker_report(
    const struct dj_test_lock_tracker* _tracker
);

/**
 * @brief Gives how many edges the graph holds.
 *
 * @param[in,out] _tracker  the tracker (its mutex is taken).
 * @return the count.
 */
size_t
d_test_lock_tracker_edge_count(
    struct dj_test_lock_tracker* _tracker
);

/**
 * @brief Forgets every stack, edge and event, keeping the tracker.
 *
 * @param[in,out] _tracker  the tracker.
 */
void
d_test_lock_tracker_reset(
    struct dj_test_lock_tracker* _tracker
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_SYNC_TEST_DEADLOCK_H
