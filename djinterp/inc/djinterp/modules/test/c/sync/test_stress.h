/*******************************************************************************
* djinterp [test.sync]                                             test_stress.h
*
* Stress runs for C suites: an operation run over and over on many threads,
* a fixed number of times or for a time, or a weighted mix of operations
* drawn at random from a seed.
*   The C face of test_stress.hpp. Each run is a concurrent run
* (test_concurrent.h) underneath, released on one mark, and its report adds
* what stress asks: the operations done in all, on each thread and, for a
* mix, of each kind, and the throughput. An operation takes the thread's id,
* the iteration's index and a context, and returns `false` to fail, which
* ends that thread's loop.
*   The counts live in a block the run owns, so a thread that outlives the
* join counts into memory that is still there; the report copies them out.
* A mix is drawn per thread from the seed and the thread's id, so a run is
* the same run every time; the C++ face draws through it, so a seed picks
* the same operations on both.
*   With `release` set, a run owns its context, as a concurrent run does
* (test_concurrent.h): it gives it back once every thread it started is done
* with it, so a context on the heap is safe however the run ends.
*
* HOW TO USE
* ----------
*     struct dj_test_stress_options o = D_TEST_STRESS_OPTIONS_INIT;
*     struct dj_test_stress_report  r = D_TEST_STRESS_REPORT_INIT;
*
*     o.thread_count = 8u;
*     o.iterations   = 10000u;
*     o.operation    = push_then_pop;
*     o.context      = &queue;
*
*     d_test_stress_run(&o, &r);
*     ok = d_test_stress_report_success(&r) && (r.total_ops == 80000u);
*     d_test_stress_report_free(&r);
*
* OPTIONS
* -------
*   struct dj_test_stress_options, dj_test_timed_stress_options and
* dj_test_chaos_options; their _INIT macros match the C++ face's defaults:
* one thread, 1000 iterations, one second, seed 0xC0FFEE, no timeout.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/c/sync/test_stress.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.14
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE REPORT
    ----------
2.  THE RUNS
    --------
    1.  A fixed number of iterations
    2.  For a time
    3.  A weighted mix
*/

#ifndef DJINTERP_C_TEST_SYNC_TEST_STRESS_H
#define DJINTERP_C_TEST_SYNC_TEST_STRESS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "./test_concurrent.h"       // dj_test_concurrent_report
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE REPORT
//==============================================================================

// dj_test_stress_op_fn
//   type: one operation of a stress run. It takes the thread's id, the
// iteration's index and its context, and returns `false` to fail.
typedef bool (*dj_test_stress_op_fn)(size_t _id,
                                     size_t _iteration,
                                     void*  _context);

// dj_test_stress_report
//   struct: what a stress run records. `ops_per_thread` holds one count a
// thread; `ops_per_kind` and `op_names` one a kind, for a mix only (NULL
// otherwise). The run allocates them; d_test_stress_report_free gives them
// back. A name is borrowed from the mix's options.
struct dj_test_stress_report
{
    struct dj_test_concurrent_report run;             // the run beneath
    size_t                           total_ops;       // in all
    size_t*                          ops_per_thread;  // on each thread
    size_t*                          ops_per_kind;    // of each kind
    const char**                     op_names;        // each kind's name
    size_t                           kind_count;      // how many kinds
    uint64_t                         wall_ns;         // the run's time
};

// D_TEST_STRESS_REPORT_INIT
//   constant: an initializer for the report of a run that did not start.
#define D_TEST_STRESS_REPORT_INIT                                             \
    { D_TEST_CONCURRENT_REPORT_INIT, 0u, NULL, NULL, NULL, 0u, 0u }

/**
 * @brief Says whether a stress run ended with every thread completed.
 *
 * @param[in] _report  the report.
 * @return `true` when its run was a success.
 */
bool
d_test_stress_report_success(
    const struct dj_test_stress_report* _report
);

/**
 * @brief Gives a stress run's throughput.
 *
 * @param[in] _report  the report.
 * @return operations a second; 0 when the run took no time.
 */
double
d_test_stress_ops_per_second(
    const struct dj_test_stress_report* _report
);

/**
 * @brief Gives back a report's counts and records, leaving it as
 *        D_TEST_STRESS_REPORT_INIT.
 *
 * @param[in,out] _report  the report; `NULL` does nothing.
 */
void
d_test_stress_report_free(
    struct dj_test_stress_report* _report
);


//==============================================================================
// 2.  THE RUNS
//==============================================================================

// 2.1    A fixed number of iterations
//------------------------------------------------------------------------------

// dj_test_stress_options
//   struct: every one of `thread_count` threads runs `operation`
// `iterations` times, or until it fails.
struct dj_test_stress_options
{
    size_t               thread_count;     // how many threads
    size_t               iterations;       // how many times on each
    dj_test_stress_op_fn operation;        // what each runs
    void*                context;          // its context
    uint64_t             join_timeout_ns;  // 0 waits for ever
    dj_test_release_fn   release;          // owns `context`
};

// D_TEST_STRESS_OPTIONS_INIT
//   constant: one thread, 1000 iterations, no operation, no timeout, no
// context owned.
#define D_TEST_STRESS_OPTIONS_INIT  { 1u, 1000u, NULL, NULL, 0u, NULL }

/**
 * @brief Runs an operation a fixed number of times on every thread.
 *
 * @warning Allocates the report's counts.
 *
 * @param[in]  _options  the run.
 * @param[out] _report   the report, which the caller frees with
 *                       d_test_stress_report_free.
 * @return as d_test_concurrent_run; `false` too for no operation, no thread
 *         or no iteration. An owned context is given back either way, at
 *         once when no thread started.
 */
bool
d_test_stress_run(
    const struct dj_test_stress_options* _options,
    struct dj_test_stress_report*        _report
);

// 2.2    For a time
//------------------------------------------------------------------------------

// dj_test_timed_stress_options
//   struct: every one of `thread_count` threads runs `operation` over and
// over for `duration_ns` from its release, or until it fails. The join waits
// the duration and `join_grace_ns`; a grace of 0 waits for ever.
struct dj_test_timed_stress_options
{
    size_t               thread_count;   // how many threads
    uint64_t             duration_ns;    // how long each runs
    dj_test_stress_op_fn operation;      // what each runs
    void*                context;        // its context
    uint64_t             join_grace_ns;  // the wait past the duration
    dj_test_release_fn   release;        // owns `context`
};

// D_TEST_TIMED_STRESS_OPTIONS_INIT
//   constant: one thread, one second, no operation, no grace, no context
// owned.
#define D_TEST_TIMED_STRESS_OPTIONS_INIT                                      \
    { 1u, 1000000000u, NULL, NULL, 0u, NULL }

/**
 * @brief Runs an operation for a time on every thread.
 *
 * @warning Allocates the report's counts.
 *
 * @param[in]  _options  the run.
 * @param[out] _report   the report.
 * @return as d_test_stress_run.
 */
bool
d_test_stress_run_timed(
    const struct dj_test_timed_stress_options* _options,
    struct dj_test_stress_report*              _report
);

// 2.3    A weighted mix
//------------------------------------------------------------------------------

// dj_test_stress_op
//   struct: one kind of operation in a mix.
struct dj_test_stress_op
{
    const char*          name;     // the label the report shows; borrowed
    unsigned             weight;   // its weight of selection; 0 counts as 1
    dj_test_stress_op_fn action;   // what it runs
    void*                context;  // its context
};

// dj_test_chaos_options
//   struct: every one of `thread_count` threads draws `iterations`
// operations from `ops` by weight, from a generator seeded with `seed` and
// the thread's id. With `release` set, the run owns `owned`, which the
// kinds' contexts may point into, and gives it back as a run gives back its
// context.
struct dj_test_chaos_options
{
    size_t                          thread_count;     // how many threads
    size_t                          iterations;       // draws on each
    uint64_t                        seed;             // the draws' seed
    const struct dj_test_stress_op* ops;              // the kinds
    size_t                          op_count;         // how many
    uint64_t                        join_timeout_ns;  // 0 waits for ever
    void*                           owned;            // the kinds' home
    dj_test_release_fn              release;          // owns `owned`
};

// D_TEST_CHAOS_OPTIONS_INIT
//   constant: one thread, 1000 draws, seed 0xC0FFEE, no kinds, no timeout,
// nothing owned.
#define D_TEST_CHAOS_OPTIONS_INIT                                             \
    { 1u, 1000u, 0xC0FFEEu, NULL, 0u, 0u, NULL, NULL }

/**
 * @brief Runs a weighted mix of operations on every thread.
 *
 * @warning Allocates the report's counts.
 *
 * @param[in]  _options  the run.
 * @param[out] _report   the report; its kinds are the mix's, in order.
 * @return as d_test_stress_run; `false` too for no kinds, a kind without an
 *         action, or weights whose total passes UINT_MAX.
 */
bool
d_test_stress_run_chaos(
    const struct dj_test_chaos_options* _options,
    struct dj_test_stress_report*       _report
);

D_EXTERN_C_END

#endif  // DJINTERP_C_TEST_SYNC_TEST_STRESS_H
