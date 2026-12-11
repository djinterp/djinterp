/*******************************************************************************
* djinterp [test.sync]                                               test_race.h
*
* Race detection for C suites: probes that run an operation hard and check an
* invariant after, observers that look for torn states, and a log of timed
* operations with a check of their order.
*   The C face of test_race.hpp. None of these proves a race absent; each
* raises the odds of seeing one that is there:
*
*     probe        runs `operation` on many threads, `runs` times, checking
*                  `invariant` after each run; a failed run or a broken
*                  invariant is evidence;
*     observer     runs observers that each look at shared state again and
*                  again, counting the looks that saw a state not allowed;
*     log          records each operation's thread, name, arguments, result
*                  and times, for a checker of linearizability;
*     consistency  checks a log for an operation that ended before it began,
*                  or began before its thread's last one ended.
*
*   C has no templates, so the observer's look takes the snapshot and judges
* it in one call, where the C++ face splits a reader from a predicate. The
* log copies its strings, as the C++ face's does.
*
* HOW TO USE
* ----------
*     struct dj_test_race_probe_options o = D_TEST_RACE_PROBE_OPTIONS_INIT;
*     struct dj_test_race_probe_report  r = D_TEST_RACE_PROBE_REPORT_INIT;
*
*     o.setup     = reset_counter;
*     o.operation = increment_without_lock;
*     o.invariant = counter_is_exact;
*     o.context   = &counter;
*
*     d_test_race_probe_run(&o, &r);
*     racy = r.any_evidence;
*
* OPTIONS
* -------
*   struct dj_test_race_probe_options and dj_test_observer_options; their
* _INIT macros match the C++ face's defaults: two threads, 1000 iterations,
* ten runs; two observers, 10000 looks each; no timeout.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/c/sync/test_race.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RACE PROBE
    --------------
2.  THE ATOMICITY OBSERVER
    ----------------------
3.  THE LINEARIZATION LOG
    ---------------------
4.  THE CONSISTENCY CHECK
    ---------------------
*/

#ifndef DJINTERP_C_TEST_SYNC_TEST_RACE_H
#define DJINTERP_C_TEST_SYNC_TEST_RACE_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"     // framework root
#include "../../../../c/sync/dmutex.h"  // dj_mutex_t
#include "./test_stress.h"              // dj_test_stress_op_fn
#include "./test_thread.h"              // dj_test_predicate_fn
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE RACE PROBE
//==============================================================================

// dj_test_race_probe_options
//   struct: a probe. Each of `runs` runs calls `setup` (when set), runs
// `operation` `iterations` times on each of `thread_count` threads, then asks
// `invariant`. Every step takes `context`.
struct dj_test_race_probe_options
{
    size_t               thread_count;     // how many threads
    size_t               iterations;       // how many times on each
    size_t               runs;             // how many runs
    dj_test_context_fn   setup;            // before each run; NULL for none
    dj_test_stress_op_fn operation;        // what each thread runs
    dj_test_predicate_fn invariant;        // after each run
    void*                context;          // every step's context
    uint64_t             join_timeout_ns;  // each run's; 0: for ever
};

// D_TEST_RACE_PROBE_OPTIONS_INIT
//   constant: two threads, 1000 iterations, ten runs, nothing to run.
#define D_TEST_RACE_PROBE_OPTIONS_INIT                                        \
    { 2u, 1000u, 10u, NULL, NULL, NULL, NULL, 0u }

// dj_test_race_probe_report
//   struct: what a probe found.
struct dj_test_race_probe_report
{
    size_t runs_performed;           // the runs made
    size_t runs_with_race_evidence;  // those that failed or broke it
    size_t total_thread_iterations;  // operations asked for, in all
    bool   any_evidence;             // whether any run had evidence
};

// D_TEST_RACE_PROBE_REPORT_INIT
//   constant: an initializer for the report of no runs.
#define D_TEST_RACE_PROBE_REPORT_INIT  { 0u, 0u, 0u, false }

/**
 * @brief Runs a probe.
 *
 * @param[in]  _options  the probe.
 * @param[out] _report   what it found.
 * @return `false` when it could not run: no operation or invariant, no
 *         thread, iteration or run, or no report. A run that could not get
 *         going counts as evidence.
 */
bool
d_test_race_probe_run(
    const struct dj_test_race_probe_options* _options,
    struct dj_test_race_probe_report*        _report
);

/**
 * @brief Says whether a probe saw no evidence.
 *
 * @param[in] _report  the report.
 * @return `true` when no run had evidence.
 */
bool
d_test_race_probe_success(
    const struct dj_test_race_probe_report* _report
);

/**
 * @brief Gives the share of runs that had evidence.
 *
 * @param[in] _report  the report.
 * @return between 0 and 1; 0 for no runs.
 */
double
d_test_race_probe_probability(
    const struct dj_test_race_probe_report* _report
);


//==============================================================================
// 2.  THE ATOMICITY OBSERVER
//==============================================================================

// dj_test_observer_options
//   struct: `observer_count` threads each call `look` `observations` times;
// `look` takes a snapshot of the shared state and returns whether it is a
// state allowed. The writers are the caller's, running alongside.
struct dj_test_observer_options
{
    size_t               observer_count;   // how many observers
    size_t               observations;     // the looks each
    dj_test_predicate_fn look;             // takes and judges a snapshot
    void*                context;          // its context
    uint64_t             join_timeout_ns;  // 0 waits for ever
};

// D_TEST_OBSERVER_OPTIONS_INIT
//   constant: two observers, 10000 looks each, nothing to look at.
#define D_TEST_OBSERVER_OPTIONS_INIT  { 2u, 10000u, NULL, NULL, 0u }

// dj_test_observer_report
//   struct: what the observers saw.
struct dj_test_observer_report
{
    size_t total_observations;            // the looks taken
    size_t allowed_state_observations;    // of allowed states
    size_t forbidden_state_observations;  // of others
};

// D_TEST_OBSERVER_REPORT_INIT
//   constant: an initializer for no looks.
#define D_TEST_OBSERVER_REPORT_INIT  { 0u, 0u, 0u }

/**
 * @brief Runs the observers, and counts what they saw.
 *
 * @param[in]  _options  the observers.
 * @param[out] _report   what they saw; the counts of observers that live on
 *                       past the timeout are those at the time.
 * @return as d_test_concurrent_run; `false` too for no look, no observer or
 *         no observation.
 */
bool
d_test_observer_run(
    const struct dj_test_observer_options* _options,
    struct dj_test_observer_report*        _report
);

/**
 * @brief Says whether every look saw an allowed state.
 *
 * @param[in] _report  the report.
 * @return `true` when none was forbidden.
 */
bool
d_test_observer_success(
    const struct dj_test_observer_report* _report
);


//==============================================================================
// 3.  THE LINEARIZATION LOG
//==============================================================================

// dj_test_lin_event
//   struct: one operation recorded in a log. Its strings are the log's
// copies, each ended with a 0 and with its length beside it, so a string
// given with a length may hold a 0 of its own; its times are d_clock_ns's,
// and `completed_ns` is 0 until it ends.
struct dj_test_lin_event
{
    size_t      thread_id;       // the thread that ran it
    char*       op_name;         // the operation's name
    char*       args;            // its arguments, in a form the caller picks
    char*       result;          // its result, likewise; `NULL` until it ends
    uint64_t    invoked_ns;      // when it began
    uint64_t    completed_ns;    // when it ended
    size_t      op_name_length;  // the name's bytes, the ending 0 not counted
    size_t      args_length;     // the arguments' bytes, likewise
    size_t      result_length;   // the result's bytes, likewise
};

// dj_test_lin_log
//   struct: a log of operations, only added to, safe to add to from many
// threads. Events keep the order they began in.
struct dj_test_lin_log
{
    struct dj_test_lin_event* events;    // the events, in order
    size_t                    count;     // how many
    size_t                    capacity;  // how many fit
    dj_mutex_t                mutex;     // guards them
};

// D_TEST_LIN_NO_EVENT
//   constant: the handle of an event that could not be recorded.
#define D_TEST_LIN_NO_EVENT  ((size_t)-1)

/**
 * @brief Makes an empty log.
 *
 * @param[out] _log  the log.
 * @return `false` when its mutex could not be made, or `_log` is `NULL`.
 */
bool
d_test_lin_log_init(
    struct dj_test_lin_log* _log
);

/**
 * @brief Gives back a log's events, strings and mutex; no thread may be
 *        adding to it.
 *
 * @param[in,out] _log  the log; `NULL` does nothing.
 */
void
d_test_lin_log_destroy(
    struct dj_test_lin_log* _log
);

/**
 * @brief Records that an operation began now.
 *
 * @param[in,out] _log        the log.
 * @param[in]     _thread_id  the thread running it.
 * @param[in]     _op_name    its name, copied; `NULL` for none.
 * @param[in]     _args       its arguments, copied; `NULL` for none.
 * @return the handle for d_test_lin_log_end; D_TEST_LIN_NO_EVENT when
 *         memory could not be had.
 */
size_t
d_test_lin_log_begin(
    struct dj_test_lin_log* _log,
    size_t                  _thread_id,
    const char*             _op_name,
    const char*             _args
);

/**
 * @brief Records that the operation `_handle` ended now, with `_result`.
 *
 * @param[in,out] _log     the log.
 * @param[in]     _handle  what d_test_lin_log_begin gave; a handle of
 *                         D_TEST_LIN_NO_EVENT, or past the end, does
 *                         nothing.
 * @param[in]     _result  the result, copied; `NULL` for none.
 * @return `false` when the result could not be copied; the end time is
 *         recorded anyway.
 */
bool
d_test_lin_log_end(
    struct dj_test_lin_log* _log,
    size_t                  _handle,
    const char*             _result
);

/**
 * @brief Records a whole operation, timed by the caller.
 *
 * @param[in,out] _log           the log.
 * @param[in]     _thread_id     the thread that ran it.
 * @param[in]     _op_name       its name, copied.
 * @param[in]     _args          its arguments, copied.
 * @param[in]     _result        its result, copied.
 * @param[in]     _invoked_ns    when it began.
 * @param[in]     _completed_ns  when it ended.
 * @return `false` when memory could not be had.
 */
bool
d_test_lin_log_record(
    struct dj_test_lin_log* _log,
    size_t                  _thread_id,
    const char*             _op_name,
    const char*             _args,
    const char*             _result,
    uint64_t                _invoked_ns,
    uint64_t                _completed_ns
);

/**
 * @brief d_test_lin_log_begin, for strings given with their lengths, which
 *        may hold a 0.
 *
 * @param[in,out] _log             the log.
 * @param[in]     _thread_id       the thread running it.
 * @param[in]     _op_name         its name, copied; `NULL` for none.
 * @param[in]     _op_name_length  its bytes.
 * @param[in]     _args            its arguments, copied; `NULL` for none.
 * @param[in]     _args_length     their bytes.
 * @return as d_test_lin_log_begin.
 */
size_t
d_test_lin_log_begin_n(
    struct dj_test_lin_log* _log,
    size_t                  _thread_id,
    const char*             _op_name,
    size_t                  _op_name_length,
    const char*             _args,
    size_t                  _args_length
);

/**
 * @brief d_test_lin_log_end, for a result given with its length, which may
 *        hold a 0.
 *
 * @param[in,out] _log            the log.
 * @param[in]     _handle         as d_test_lin_log_end's.
 * @param[in]     _result         the result, copied; `NULL` for none.
 * @param[in]     _result_length  its bytes.
 * @return as d_test_lin_log_end.
 */
bool
d_test_lin_log_end_n(
    struct dj_test_lin_log* _log,
    size_t                  _handle,
    const char*             _result,
    size_t                  _result_length
);

/**
 * @brief d_test_lin_log_record, for strings given with their lengths, which
 *        may hold a 0.
 *
 * @param[in,out] _log             the log.
 * @param[in]     _thread_id       the thread that ran it.
 * @param[in]     _op_name         its name, copied; `NULL` for none.
 * @param[in]     _op_name_length  its bytes.
 * @param[in]     _args            its arguments, copied; `NULL` for none.
 * @param[in]     _args_length     their bytes.
 * @param[in]     _result          its result, copied; `NULL` for none.
 * @param[in]     _result_length   its bytes.
 * @param[in]     _invoked_ns      when it began.
 * @param[in]     _completed_ns    when it ended.
 * @return as d_test_lin_log_record.
 */
bool
d_test_lin_log_record_n(
    struct dj_test_lin_log* _log,
    size_t                  _thread_id,
    const char*             _op_name,
    size_t                  _op_name_length,
    const char*             _args,
    size_t                  _args_length,
    const char*             _result,
    size_t                  _result_length,
    uint64_t                _invoked_ns,
    uint64_t                _completed_ns
);

/**
 * @brief Gives how many events the log holds.
 *
 * @param[in,out] _log  the log (its mutex is taken).
 * @return the count.
 */
size_t
d_test_lin_log_size(
    struct dj_test_lin_log* _log
);

/**
 * @brief Copies the log's events, as they stand, into an array of the
 *        caller's.
 *
 * @warning Allocates the array; the caller frees it with free(). Its
 *          strings are the log's, valid until it is cleared or destroyed.
 *
 * @param[in,out] _log        the log (its mutex is taken).
 * @param[out]    _out_count  how many were copied.
 * @return the array; `NULL` for an empty log, or memory not had.
 */
struct dj_test_lin_event*
d_test_lin_log_snapshot(
    struct dj_test_lin_log* _log,
    size_t*                 _out_count
);

/**
 * @brief Drops every event and its strings, keeping the log.
 *
 * @param[in,out] _log  the log.
 */
void
d_test_lin_log_clear(
    struct dj_test_lin_log* _log
);


//==============================================================================
// 4.  THE CONSISTENCY CHECK
//==============================================================================

// dj_test_consistency_report
//   struct: what a check of a log found.
struct dj_test_consistency_report
{
    size_t events_examined;      // the events looked at
    size_t ordering_violations;  // began before their thread's last ended
    size_t interval_violations;  // ended before they began, or never
    bool   consistent;           // whether there were none of either
};

// D_TEST_CONSISTENCY_REPORT_INIT
//   constant: an initializer for a check of nothing.
#define D_TEST_CONSISTENCY_REPORT_INIT  { 0u, 0u, 0u, true }

/**
 * @brief Checks a log for events that ended before they began, and for
 *        events that began before their thread's last one ended.
 *
 * @param[in,out] _log     the log (its mutex is taken).
 * @param[out]    _report  what the check found.
 * @return `false` when there was no log or no report, or the events could
 *         not be copied out.
 */
bool
d_test_consistency_check(
    struct dj_test_lin_log*            _log,
    struct dj_test_consistency_report* _report
);

D_EXTERN_C_END

#endif  // DJINTERP_C_TEST_SYNC_TEST_RACE_H
