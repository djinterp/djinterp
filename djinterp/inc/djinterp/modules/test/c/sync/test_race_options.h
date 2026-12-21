/*******************************************************************************
* djinterp [test.sync]                                       test_race_options.h
*
* DTest's race checks for the C face: their options.
*   What a race probe and an atomicity observer do: struct
* dj_test_race_probe_options and struct dj_test_observer_options, with the
* _INIT macros that give their defaults. test_race.h includes this header.
*
* HOW TO USE
* ----------
*     struct dj_test_race_probe_options options =
*         D_TEST_RACE_PROBE_OPTIONS_INIT;
*
*     options.operation = increment;
*     options.invariant = counted_right;
*     d_test_race_probe_run(&options, &report);
*
*   d_test_race_probe_run is test_race.h's.
*
* OPTIONS
* -------
*   struct dj_test_race_probe_options and dj_test_observer_options; their _INIT
* macros match the C++ face's defaults: two threads, 1000 iterations, ten runs;
* two observers, 10000 looks each; no timeout.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/sync/test_race_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RACE PROBE
    --------------
2.  THE ATOMICITY OBSERVER
    ----------------------
*/

#ifndef DJINTERP_C_TEST_SYNC_TEST_RACE_OPTIONS_H
#define DJINTERP_C_TEST_SYNC_TEST_RACE_OPTIONS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "./test_stress_options.h"   // dj_test_stress_op_fn
#include "./test_thread.h"           // dj_test_context_fn, dj_test_predicate_fn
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

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_SYNC_TEST_RACE_OPTIONS_H
