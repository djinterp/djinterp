/*******************************************************************************
* djinterp [test.sync]                                     test_stress_options.h
*
* DTest's stress runs for the C face: their options.
*   What a stress run does: the operation its threads run, and struct
* dj_test_stress_options (a fixed number of iterations),
* dj_test_timed_stress_options (for a time) and dj_test_chaos_options (a
* weighted mix of operations, each a struct dj_test_stress_op), with the _INIT
* macros that give their defaults. test_stress.h includes this header, and
* test_race_options.h takes its operation.
*
* HOW TO USE
* ----------
*     struct dj_test_stress_options options = D_TEST_STRESS_OPTIONS_INIT;
*
*     options.thread_count = 4u;
*     options.operation    = increment;
*     d_test_stress_run(&options, &report);
*
*   d_test_stress_run is test_stress.h's.
*
* OPTIONS
* -------
*   struct dj_test_stress_options, dj_test_timed_stress_options and
* dj_test_chaos_options; their _INIT macros match the C++ face's defaults: one
* thread, 1000 iterations, one second, seed 0xC0FFEE, no timeout.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/sync/test_stress_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE OPERATION
    -------------
2.  THE RUNS
    --------
    1.  A fixed number of iterations
    2.  For a time
    3.  A weighted mix
*/

#ifndef DJINTERP_C_TEST_SYNC_TEST_STRESS_OPTIONS_H
#define DJINTERP_C_TEST_SYNC_TEST_STRESS_OPTIONS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"     // framework root
#include "./test_concurrent_options.h"  // dj_test_release_fn
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE OPERATION
//==============================================================================

// dj_test_stress_op_fn
//   type: one operation of a stress run. It takes the thread's id, the
// iteration's index and its context, and returns `false` to fail.
typedef bool (*dj_test_stress_op_fn)(size_t _id,
                                     size_t _iteration,
                                     void*  _context);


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

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_SYNC_TEST_STRESS_OPTIONS_H
