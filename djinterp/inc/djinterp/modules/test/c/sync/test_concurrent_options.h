/*******************************************************************************
* djinterp [test.sync]                                 test_concurrent_options.h
*
* DTest's concurrent runs for the C face: their options.
*   What a concurrent run and a pipeline do: struct dj_test_concurrent_options,
* with the worker a thread may be given of its own, and struct
* dj_test_pipeline_options, with the phase its threads run in lock step; the
* release a run that owns its context calls; and the _INIT macros that give
* their defaults. test_concurrent.h includes this header, and
* test_stress_options.h takes its release.
*
* HOW TO USE
* ----------
*     struct dj_test_concurrent_options options =
*         D_TEST_CONCURRENT_OPTIONS_INIT;
*
*     options.thread_count = 8u;
*     options.worker       = worker;
*     d_test_concurrent_run(&options, &report);
*
*   d_test_concurrent_run is test_concurrent.h's.
*
* OPTIONS
* -------
*   struct dj_test_concurrent_options and struct dj_test_pipeline_options;
* their _INIT macros give one thread, no worker, no timeout, and a simultaneous
* start.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/sync/test_concurrent_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RUN
    -------
2.  THE PIPELINE
    ------------
*/

#ifndef DJINTERP_C_TEST_SYNC_TEST_CONCURRENT_OPTIONS_H
#define DJINTERP_C_TEST_SYNC_TEST_CONCURRENT_OPTIONS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "./test_thread.h"           // dj_test_worker_fn
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE RUN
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


//==============================================================================
// 2.  THE PIPELINE
//==============================================================================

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

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_SYNC_TEST_CONCURRENT_OPTIONS_H
