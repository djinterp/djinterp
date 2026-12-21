/*******************************************************************************
* djinterp [sync]                                                 dcoord_tests.h
*
* The suite of dcoord.h's meeting points: the latch, the barrier, the gate,
* the rendezvous and the starting line, alone and under threads.
*
*
* requires:  C17
* path:      /tests/djinterp/c/sync/dcoord_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_SYNC_DCOORD_TESTS_H
#define DJINTERP_TESTS_C_SYNC_DCOORD_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../inc/djinterp/c/sync/dcoord.h"  // the points
#include "../../../../inc/djinterp/c/sync/dmutex.h"  // threads
#include "../../../../inc/djinterp/c/dtime.h"        // deadlines


D_EXTERN_C_BEGIN

bool d_tests_dcoord_latch_counts(void);
bool d_tests_dcoord_latch_threads(void);
bool d_tests_dcoord_barrier_phases(void);
bool d_tests_dcoord_barrier_drop(void);
bool d_tests_dcoord_gate(void);
bool d_tests_dcoord_rendezvous(void);
bool d_tests_dcoord_start_line(void);
bool d_tests_dcoord_destroy_after_wait(void);

#ifdef DTEST_SPEC_MODE

// dj_internal_tests_dcoord_rows
//   constant: the suite's rows.
static const struct dj_test_case_spec dj_internal_tests_dcoord_rows[] =
{
    { "d_tests_dcoord_latch_counts",
      "counts down no further than 0; open at 0; a timed wait gives up",
      d_tests_dcoord_latch_counts },
    { "d_tests_dcoord_latch_threads",
      "four threads arrive and wait; all pass once the last arrives",
      d_tests_dcoord_latch_threads },
    { "d_tests_dcoord_barrier_phases",
      "three threads, five phases; the completion runs once a phase",
      d_tests_dcoord_barrier_phases },
    { "d_tests_dcoord_barrier_drop",
      "a thread that drops out completes a phase the others wait in",
      d_tests_dcoord_barrier_drop },
    { "d_tests_dcoord_gate",
      "closed, waits give up; open, every waiter passes and is counted",
      d_tests_dcoord_gate },
    { "d_tests_dcoord_rendezvous",
      "each value sent is received once, in order; none, none taken",
      d_tests_dcoord_rendezvous },
    { "d_tests_dcoord_start_line",
      "no worker goes before the signal; all go after it",
      d_tests_dcoord_start_line },
    { "d_tests_dcoord_destroy_after_wait",
      "a waiter destroys a latch or a gate the moment its wait returns",
      d_tests_dcoord_destroy_after_wait }
};

// dj_internal_tests_dcoord_blocks
//   constant: the suite's one block.
static const struct dj_test_block_spec dj_internal_tests_dcoord_blocks[] =
{
    { "dcoord",
      "latches, barriers, gates, a rendezvous and a starting line",
      dj_internal_tests_dcoord_rows,
      sizeof(dj_internal_tests_dcoord_rows) /
      sizeof(dj_internal_tests_dcoord_rows[0]) }
};

// dj_internal_tests_dcoord_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_dcoord_module =
{
    "dcoord",
    "c/sync: the meeting points",
    dj_internal_tests_dcoord_blocks,
    sizeof(dj_internal_tests_dcoord_blocks) /
    sizeof(dj_internal_tests_dcoord_blocks[0])
};

// d_tests_dcoord_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_dcoord_spec(void)
{
    return &dj_internal_tests_dcoord_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_SYNC_DCOORD_TESTS_H
