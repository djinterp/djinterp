/*******************************************************************************
* djinterp [test.sync]                                         test_concurrent.h
*
* Concurrent runs for C suites: many workers at once, released on one mark,
* joined within a time, and reported on as a whole.
*   The C face of test_concurrent.hpp. A run takes either one worker for
* every thread or a worker per thread, starts them, by default holding them
* all at a starting line until the last is ready so they truly overlap, joins
* them within a timeout, and fills a report: how the run ended, how many
* completed, failed or live on, how long it took, and each thread's own
* record. A pipeline runs phases in lock step, a barrier between each; the
* reader and writer pattern runs two kinds of worker together.
*
*   A RUN THAT TIMES OUT LEAVES NOTHING DANGLING. The threads that live on
* hold the run's own block, its starting line and barrier included, until
* they end; only the workers' contexts are the caller's, and they must
* outlive the workers. A pipeline thread whose phase fails leaves the
* barrier, so the others go on rather than wait for it for ever.
*
* HOW TO USE
* ----------
*     struct dj_test_concurrent_options o = D_TEST_CONCURRENT_OPTIONS_INIT;
*     struct dj_test_concurrent_report  r = D_TEST_CONCURRENT_REPORT_INIT;
*
*     o.thread_count    = 8u;
*     o.worker          = bump_counter;
*     o.context         = &counter;
*     o.join_timeout_ns = 5000000000u;
*
*     d_test_concurrent_run(&o, &r);
*     ok = d_test_concurrent_report_success(&r);
*     d_test_concurrent_report_free(&r);
*
* OPTIONS
* -------
*   struct dj_test_concurrent_options and struct dj_test_pipeline_options;
* their _INIT macros give one thread, no worker, no timeout, and a
* simultaneous start.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/c/sync/test_concurrent.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.14
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE REPORT
    ----------
2.  THE RUN
    -------
3.  THE PATTERNS
    ------------
    1.  All at once
    2.  Readers and writers
    3.  The pipeline
*/

#ifndef DJINTERP_C_TEST_SYNC_TEST_CONCURRENT_H
#define DJINTERP_C_TEST_SYNC_TEST_CONCURRENT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "./test_thread.h"           // dj_test_worker_fn
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE REPORT
//==============================================================================

// dj_test_concurrent_outcome
//   enum: how a run ended, as a whole. A run that both timed out and had a
// failure says it timed out: the failures among the survivors are unknown.
enum dj_test_concurrent_outcome
{
    D_TEST_CONCURRENT_SUCCESS     = 0,  // every worker completed
    D_TEST_CONCURRENT_FAILED      = 1,  // at least one worker failed
    D_TEST_CONCURRENT_TIMED_OUT   = 2,  // the join ran out; some live on
    D_TEST_CONCURRENT_NOT_STARTED = 3,  // the run did not get going
    D_TEST_CONCURRENT_UNKNOWN     = 4   // none of the above
};

// dj_test_thread_report
//   struct: what a run records of one thread.
struct dj_test_thread_report
{
    size_t                    id;           // the logical id
    const char*               name;         // borrowed; `NULL` for none
    enum dj_test_thread_state final_state;  // where it was when collected
    bool                      failed;       // whether its worker failed
    uint64_t                  elapsed_ns;   // how long it ran
};

// dj_test_concurrent_report
//   struct: what a run records as a whole. `threads` holds `thread_count`
// records, allocated by the run; d_test_concurrent_report_free gives them
// back.
struct dj_test_concurrent_report
{
    enum dj_test_concurrent_outcome outcome;          // how it ended
    size_t                          thread_count;     // threads run
    size_t                          completed_count;  // completed
    size_t                          failed_count;     // failed
    size_t                          surviving_count;  // living on
    size_t                          first_failure;    // index, or
                                                      // thread_count
    uint64_t                        wall_ns;          // start to collect
    struct dj_test_thread_report*   threads;          // each thread
};

// D_TEST_CONCURRENT_REPORT_INIT
//   constant: an initializer for the report of a run that did not start.
#define D_TEST_CONCURRENT_REPORT_INIT                                         \
    { D_TEST_CONCURRENT_NOT_STARTED, 0u, 0u, 0u, 0u, 0u, 0u, NULL }

/**
 * @brief Says whether a run ended with every worker completed.
 *
 * @param[in] _report  the report.
 * @return `true` when its outcome is D_TEST_CONCURRENT_SUCCESS.
 */
bool
d_test_concurrent_report_success(
    const struct dj_test_concurrent_report* _report
);

/**
 * @brief Gives back a report's thread records, leaving it as
 *        D_TEST_CONCURRENT_REPORT_INIT.
 *
 * @param[in,out] _report  the report; `NULL` does nothing.
 */
void
d_test_concurrent_report_free(
    struct dj_test_concurrent_report* _report
);


//==============================================================================
// 2.  THE RUN
//==============================================================================

// dj_test_concurrent_worker
//   struct: one thread's own worker, for a run of a worker per thread.
struct dj_test_concurrent_worker
{
    dj_test_worker_fn worker;   // the worker
    void*             context;  // its context
    const char*       name;     // borrowed; `NULL` for none
};

// dj_test_release_fn
//   type: gives back a context a run was handed to own.
typedef void (*dj_test_release_fn)(void* _context);

// dj_test_concurrent_options
//   struct: what a run does. With `workers` set, thread i runs workers[i],
// and `thread_count` is `worker_count`; otherwise every one of
// `thread_count` threads runs `worker` with `context`. Thread i's id is i.
//   With `release` set, the run owns `context`: it calls `release` on it
// once, when the run and every thread it started are done with it, even a
// thread that outlived the join. A context on the heap is then safe however
// the run ends; without `release` the context must outlive every worker.
struct dj_test_concurrent_options
{
    size_t                                  thread_count;     // the one
                                                              // worker's
    dj_test_worker_fn                       worker;           // the one
    void*                                   context;          // its context
    const struct dj_test_concurrent_worker* workers;          // or, a
                                                              // thread each
    size_t                                  worker_count;     // how many
    uint64_t                                join_timeout_ns;  // 0: for ever
    bool                                    simultaneous;     // start on one
                                                              // mark
    dj_test_release_fn                      release;          // owns
                                                              // `context`
};

// D_TEST_CONCURRENT_OPTIONS_INIT
//   constant: one thread, no worker, no timeout, a simultaneous start, no
// context owned.
#define D_TEST_CONCURRENT_OPTIONS_INIT                                        \
    { 1u, NULL, NULL, NULL, 0u, 0u, true, NULL }

/**
 * @brief Runs the workers concurrently and reports on them.
 *
 * @warning Allocates the report's thread records.
 *
 * @param[in]  _options  the run.
 * @param[out] _report   the report, which the caller frees with
 *                       d_test_concurrent_report_free.
 * @return `true` when the run got going, whatever its workers did; `false`
 *         when the options name no worker or no thread, or memory or a
 *         thread could not be had (the outcome is then
 *         D_TEST_CONCURRENT_NOT_STARTED). An owned context is released
 *         either way, at once when no thread started.
 *
 * With a simultaneous start, no worker runs until every thread has started
 * and reached the line; if a thread cannot be made, the line fires with the
 * run called off, and the threads already waiting end without running their
 * workers.
 */
bool
d_test_concurrent_run(
    const struct dj_test_concurrent_options* _options,
    struct dj_test_concurrent_report*        _report
);


//==============================================================================
// 3.  THE PATTERNS
//==============================================================================

// 3.1    All at once
//------------------------------------------------------------------------------

/**
 * @brief Runs one worker on `_thread_count` threads, released on one mark.
 *
 * @param[in]  _thread_count  how many threads.
 * @param[in]  _worker        the worker.
 * @param[in]  _context       its context.
 * @param[in]  _timeout_ns    the join's timeout; 0 waits for ever.
 * @param[out] _report        the report.
 * @return as d_test_concurrent_run.
 */
bool
d_test_concurrent_run_simultaneous(
    size_t                            _thread_count,
    dj_test_worker_fn                 _worker,
    void*                             _context,
    uint64_t                          _timeout_ns,
    struct dj_test_concurrent_report* _report
);

// 3.2    Readers and writers
//------------------------------------------------------------------------------

/**
 * @brief Runs `_readers` readers and `_writers` writers, released on one
 *        mark: the readers take ids 0 to `_readers` - 1, the writers the ids
 *        after.
 *
 * @warning Allocates.
 *
 * @param[in]  _readers     how many readers.
 * @param[in]  _writers     how many writers.
 * @param[in]  _reader      the reader.
 * @param[in]  _writer      the writer.
 * @param[in]  _context     both workers' context.
 * @param[in]  _timeout_ns  the join's timeout; 0 waits for ever.
 * @param[out] _report      the report.
 * @return as d_test_concurrent_run.
 */
bool
d_test_concurrent_run_reader_writer(
    size_t                            _readers,
    size_t                            _writers,
    dj_test_worker_fn                 _reader,
    dj_test_worker_fn                 _writer,
    void*                             _context,
    uint64_t                          _timeout_ns,
    struct dj_test_concurrent_report* _report
);

// 3.3    The pipeline
//------------------------------------------------------------------------------

// dj_test_phase_fn
//   type: one phase of a pipeline, run by every thread. It takes the
// thread's id, the phase's index and the context, and returns `false` to
// fail.
typedef bool (*dj_test_phase_fn)(size_t _id,
                                 size_t _phase,
                                 void*  _context);

// dj_test_pipeline_options
//   struct: a pipeline. Every thread runs phases[0], then waits at a barrier
// for the rest, then phases[1], and so on. A thread whose phase fails leaves
// the barrier for good and runs no more phases.
//   With `release` set, the pipeline owns `context` as a run owns its own:
// it calls `release` on it once, when the pipeline and every thread it
// started are done with it, even a thread that outlived the join.
struct dj_test_pipeline_options
{
    size_t                  thread_count;     // how many threads
    const dj_test_phase_fn* phases;           // the phases, in order
    size_t                  phase_count;      // how many
    void*                   context;          // every phase's context
    uint64_t                join_timeout_ns;  // 0 waits for ever
    dj_test_release_fn      release;          // owns `context`
};

// D_TEST_PIPELINE_OPTIONS_INIT
//   constant: one thread, no phases, no timeout, no context owned.
#define D_TEST_PIPELINE_OPTIONS_INIT  { 1u, NULL, 0u, NULL, 0u, NULL }

/**
 * @brief Runs a pipeline's phases in lock step on every thread.
 *
 * @warning Allocates.
 *
 * @param[in]  _options  the pipeline.
 * @param[out] _report   the report.
 * @return as d_test_concurrent_run; `false` too for no thread. No phases is
 *         a run whose every worker completes at once. An owned context is
 *         released either way, at once when no thread started.
 */
bool
d_test_pipeline_run(
    const struct dj_test_pipeline_options* _options,
    struct dj_test_concurrent_report*      _report
);

D_EXTERN_C_END

#endif  // DJINTERP_C_TEST_SYNC_TEST_CONCURRENT_H
