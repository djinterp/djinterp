/*******************************************************************************
* djinterp [test.sync]                                          test_invariant.h
*
* Invariants held over time for C suites: a monitor that polls a predicate on
* a thread of its own while a workload runs, and two guards that threads
* report values to, one holding a value never to fall, one holding it within
* bounds.
*   The C face of test_invariant.hpp. The monitor records how many checks it
* made and how many failed, and keeps the first failures with when they were
* seen and, when the caller gives a way to say why, a note of why. It sleeps
* on a gate between polls, so stopping it is immediate.
*   C has no templates, so each guard is fixed to its C++ default's type:
* the monotonic guard to uint64_t, the bounded guard to int64_t. C has no
* destructors either, so the C++ face's scope is a pair of calls:
* d_test_invariant_scope_begin and d_test_invariant_scope_end.
*
* HOW TO USE
* ----------
*     struct dj_test_invariant_monitor m;
*
*     d_test_invariant_monitor_init(&m, size_within_capacity, &queue);
*     m.poll_interval_ns = 100000u;
*     d_test_invariant_monitor_start(&m);
*     // ... run the workload ...
*     d_test_invariant_monitor_stop(&m);
*     ok = d_test_invariant_monitor_success(&m);
*     d_test_invariant_monitor_destroy(&m);
*
* OPTIONS
* -------
*   A monitor's `poll_interval_ns`, `max_recorded` and `detail`, set between
* init and start; d_test_invariant_monitor_init gives the C++ face's
* defaults: a poll every millisecond, 64 failures kept, no detail.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The guards need long long
* (D_ENV_HAS_LONG_LONG), as dj_atomic_uint64 and dj_atomic_llong do, and are
* absent without it; the monitor is always here.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/sync/test_invariant.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE MONITOR
    -----------
    1.  The report
    2.  The monitor
    3.  The scope
2.  THE GUARDS
    ----------
    1.  The monotonic guard
    2.  The bounded guard
*/

#ifndef DJINTERP_C_TEST_SYNC_TEST_INVARIANT_H
#define DJINTERP_C_TEST_SYNC_TEST_INVARIANT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"           // framework root
#include "../../../../c/sync/datomic.h"       // dj_atomic_int
#include "../../../../c/sync/dcoord.h"        // dj_gate
#include "../../../../c/sync/dmutex.h"        // dj_mutex_t
#include "../../../../env/c/env_long_long.h"  // D_ENV_HAS_LONG_LONG
#include "./test_thread.h"                    // dj_test_thread
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint64_t, int64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE MONITOR
//==============================================================================

// 1.1    The report
//------------------------------------------------------------------------------

// dj_test_detail_fn
//   type: says why a predicate failed, into `_out` (at most `_capacity`
// bytes, ended with a 0), and returns how long it is. A monitor asks it only
// for a failure it has room to keep, holding its mutex: it must not call
// back into the monitor.
typedef size_t (*dj_test_detail_fn)(void*  _context,
                                    char*  _out,
                                    size_t _capacity);

// D_TEST_INVARIANT_DETAIL_MAX
//   constant: the room for one failure's note, its ending 0 included.
#define D_TEST_INVARIANT_DETAIL_MAX  128u

// dj_test_invariant_violation
//   struct: one failure the monitor kept.
struct dj_test_invariant_violation
{
    uint64_t observed_ns;                          // when, on d_clock_ns's
                                                   // clock
    char     detail[D_TEST_INVARIANT_DETAIL_MAX];  // why; empty for no
                                                   // detail
};

// dj_test_invariant_report
//   struct: what a monitor gathered. `violations` holds the first
// `recorded` failures, at most the monitor's `max_recorded`.
struct dj_test_invariant_report
{
    size_t                              checks_performed;  // checks made
    size_t                              violation_count;   // checks failed
    struct dj_test_invariant_violation* violations;        // the first kept
    size_t                              recorded;          // how many kept
};

// 1.2    The monitor
//------------------------------------------------------------------------------

// dj_test_invariant_monitor
//   struct: a monitor. Set `poll_interval_ns`, `max_recorded` and `detail`
// between init and start; read the rest through the functions below.
struct dj_test_invariant_monitor
{
    dj_test_predicate_fn            predicate;         // what is polled
    dj_test_detail_fn               detail;            // why it failed;
                                                       // NULL for none
    void*                           context;           // both's context
    uint64_t                        poll_interval_ns;  // the pace
    size_t                          max_recorded;      // failures kept
    struct dj_test_thread           thread;            // the poller
    struct dj_gate                  stopper;           // opened to stop
    dj_atomic_int                   running;           // whether it polls
    dj_mutex_t                      mutex;             // guards `report`
    struct dj_test_invariant_report report;            // what it gathered
};

/**
 * @brief Makes a stopped monitor of `_predicate`, with the defaults.
 *
 * @param[out] _monitor    the monitor.
 * @param[in]  _predicate  what to poll; `true` while the invariant holds.
 * @param[in]  _context    its context, which must outlive the monitoring.
 * @return `false` when `_monitor` or `_predicate` is `NULL`, or its mutex or
 *         gate could not be made.
 */
bool
d_test_invariant_monitor_init(
    struct dj_test_invariant_monitor* _monitor,
    dj_test_predicate_fn              _predicate,
    void*                             _context
);

/**
 * @brief Stops a monitor if it runs, and gives back its records, gate and
 *        mutex.
 *
 * @param[in,out] _monitor  the monitor; `NULL` does nothing.
 */
void
d_test_invariant_monitor_destroy(
    struct dj_test_invariant_monitor* _monitor
);

/**
 * @brief Starts polling on a thread of the monitor's own: a check at once,
 *        then one each `poll_interval_ns`. A monitor stopped may start
 *        again; its report goes on from where it was.
 *
 * @param[in,out] _monitor  the monitor, stopped.
 * @return `false` when it runs already, or the thread could not be had.
 */
bool
d_test_invariant_monitor_start(
    struct dj_test_invariant_monitor* _monitor
);

/**
 * @brief Stops polling at once and joins the thread; the report stays.
 *
 * @param[in,out] _monitor  the monitor; a stopped one is left as it is.
 */
void
d_test_invariant_monitor_stop(
    struct dj_test_invariant_monitor* _monitor
);

/**
 * @brief Says whether the monitor is polling.
 *
 * @param[in] _monitor  the monitor.
 * @return `true` between start and stop.
 */
bool
d_test_invariant_monitor_running(
    const struct dj_test_invariant_monitor* _monitor
);

/**
 * @brief Checks the predicate now, on the calling thread, and records the
 *        check as a poll would; a failure kept gets its detail, asked for
 *        under the mutex.
 *
 * @warning The first failure allocates room for `max_recorded` failures; a
 *          failure that finds no room is counted, not kept, and its detail
 *          is not asked for.
 *
 * @param[in,out] _monitor  the monitor, running or not.
 * @return what the predicate said.
 */
bool
d_test_invariant_monitor_check_now(
    struct dj_test_invariant_monitor* _monitor
);

/**
 * @brief Gives what the monitor gathered.
 *
 * @param[in] _monitor  the monitor, stopped: a running monitor's report
 *                      changes under the reader.
 * @return the report, the monitor's own.
 */
const struct dj_test_invariant_report*
d_test_invariant_monitor_report(
    const struct dj_test_invariant_monitor* _monitor
);

/**
 * @brief Says whether no check failed.
 *
 * @param[in,out] _monitor  the monitor (its mutex is taken).
 * @return `true` when none did.
 */
bool
d_test_invariant_monitor_success(
    struct dj_test_invariant_monitor* _monitor
);

/**
 * @brief Gives how many checks failed; safe while it runs.
 *
 * @param[in,out] _monitor  the monitor (its mutex is taken).
 * @return the count; 0 for `NULL`.
 */
size_t
d_test_invariant_monitor_violation_count(
    struct dj_test_invariant_monitor* _monitor
);

/**
 * @brief Copies what the monitor gathered so far; safe while it runs.
 *
 * @warning Allocates the copy's failures kept; give them back with
 *          d_test_invariant_report_free.
 *
 * @param[in,out] _monitor  the monitor (its mutex is taken).
 * @param[out]    _out      the copy.
 * @return `false` when an argument is `NULL`, or the failures kept could
 *         not be copied; the copy then holds the counts and none kept.
 */
bool
d_test_invariant_monitor_snapshot(
    struct dj_test_invariant_monitor* _monitor,
    struct dj_test_invariant_report*  _out
);

/**
 * @brief Forgets every check and failure, so a stopped monitor starts again
 *        from nothing; the room for failures kept is given back.
 *
 * @param[in,out] _monitor  the monitor, stopped; a running one is left as
 *                          it is.
 * @return `false` when it runs, or is `NULL`.
 */
bool
d_test_invariant_monitor_reset(
    struct dj_test_invariant_monitor* _monitor
);

/**
 * @brief Gives back the failures kept in a copy that
 *        d_test_invariant_monitor_snapshot made, and empties it.
 *
 * @param[in,out] _report  the copy; `NULL` does nothing.
 */
void
d_test_invariant_report_free(
    struct dj_test_invariant_report* _report
);

// 1.3    The scope
//------------------------------------------------------------------------------

/**
 * @brief Makes a monitor and starts it, polling every `_poll_interval_ns`.
 *
 * @param[out] _monitor           the monitor.
 * @param[in]  _predicate         what to poll.
 * @param[in]  _context           its context.
 * @param[in]  _poll_interval_ns  the pace; 0 keeps the default.
 * @return `false` when it could not be made or started; it is then
 *         destroyed.
 */
bool
d_test_invariant_scope_begin(
    struct dj_test_invariant_monitor* _monitor,
    dj_test_predicate_fn              _predicate,
    void*                             _context,
    uint64_t                          _poll_interval_ns
);

/**
 * @brief Stops a scope's monitor; its report stays until it is destroyed.
 *
 * @param[in,out] _monitor  the monitor.
 * @return whether no check failed.
 */
bool
d_test_invariant_scope_end(
    struct dj_test_invariant_monitor* _monitor
);


//==============================================================================
// 2.  THE GUARDS
//==============================================================================

// 2.1    The monotonic guard
//------------------------------------------------------------------------------
#if D_ENV_HAS_LONG_LONG

// dj_test_monotonic_guard
//   struct: holds a value never to fall. Threads report values to it; a
// value below the highest seen is a violation.
struct dj_test_monotonic_guard
{
    dj_atomic_uint64 max_seen;      // the highest seen
    dj_atomic_size_t violations;    // the falls seen
    dj_atomic_size_t observations;  // the values seen
};

/**
 * @brief Makes a guard whose highest seen is `_initial`.
 *
 * @param[out] _guard    the guard.
 * @param[in]  _initial  the starting value.
 */
void
d_test_monotonic_guard_init(
    struct dj_test_monotonic_guard* _guard,
    uint64_t                        _initial
);

/**
 * @brief Reports a value: below the highest seen is a fall; otherwise it
 *        may become the highest.
 *
 * @param[in,out] _guard  the guard.
 * @param[in]     _value  the value.
 * @return `false` for a fall.
 */
bool
d_test_monotonic_guard_observe(
    struct dj_test_monotonic_guard* _guard,
    uint64_t                        _value
);

/**
 * @brief Gives the highest value seen.
 *
 * @param[in,out] _guard  the guard.
 * @return the value.
 */
uint64_t
d_test_monotonic_guard_max_seen(
    struct dj_test_monotonic_guard* _guard
);

/**
 * @brief Gives how many falls were seen.
 *
 * @param[in,out] _guard  the guard.
 * @return the count.
 */
size_t
d_test_monotonic_guard_violations(
    struct dj_test_monotonic_guard* _guard
);

/**
 * @brief Gives how many values were seen.
 *
 * @param[in,out] _guard  the guard.
 * @return the count.
 */
size_t
d_test_monotonic_guard_observations(
    struct dj_test_monotonic_guard* _guard
);

/**
 * @brief Says whether no value fell.
 *
 * @param[in,out] _guard  the guard.
 * @return `true` when none did.
 */
bool
d_test_monotonic_guard_success(
    struct dj_test_monotonic_guard* _guard
);

#endif  // D_ENV_HAS_LONG_LONG

// 2.2    The bounded guard
//------------------------------------------------------------------------------
#if D_ENV_HAS_LONG_LONG

// dj_test_bounded_guard
//   struct: holds a value within [low, high]. Threads report each new value
// to it; it keeps the last as the current one, and a value outside is a
// violation.
struct dj_test_bounded_guard
{
    dj_atomic_llong  value;         // the value now
    int64_t          low;           // the lowest it may be
    int64_t          high;          // the highest it may be
    dj_atomic_size_t violations;    // the values out of bounds
    dj_atomic_size_t observations;  // the values seen
};

/**
 * @brief Makes a guard holding `_initial` within [`_low`, `_high`].
 *
 * @param[out] _guard    the guard.
 * @param[in]  _initial  the value now; not itself an observation.
 * @param[in]  _low      the lowest it may be.
 * @param[in]  _high     the highest it may be.
 */
void
d_test_bounded_guard_init(
    struct dj_test_bounded_guard* _guard,
    int64_t                       _initial,
    int64_t                       _low,
    int64_t                       _high
);

/**
 * @brief Reports a value, which becomes the current one.
 *
 * @param[in,out] _guard  the guard.
 * @param[in]     _value  the value.
 * @return `false` when it is out of bounds.
 */
bool
d_test_bounded_guard_observe(
    struct dj_test_bounded_guard* _guard,
    int64_t                       _value
);

/**
 * @brief Gives the value now.
 *
 * @param[in,out] _guard  the guard.
 * @return the value.
 */
int64_t
d_test_bounded_guard_current(
    struct dj_test_bounded_guard* _guard
);

/**
 * @brief Gives how many values were out of bounds.
 *
 * @param[in,out] _guard  the guard.
 * @return the count.
 */
size_t
d_test_bounded_guard_violations(
    struct dj_test_bounded_guard* _guard
);

/**
 * @brief Gives how many values were seen.
 *
 * @param[in,out] _guard  the guard.
 * @return the count.
 */
size_t
d_test_bounded_guard_observations(
    struct dj_test_bounded_guard* _guard
);

/**
 * @brief Says whether every value was within bounds.
 *
 * @param[in,out] _guard  the guard.
 * @return `true` when all were.
 */
bool
d_test_bounded_guard_success(
    struct dj_test_bounded_guard* _guard
);

#endif  // D_ENV_HAS_LONG_LONG

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_SYNC_TEST_INVARIANT_H
