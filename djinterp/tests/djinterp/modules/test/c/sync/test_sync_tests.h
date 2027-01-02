/*******************************************************************************
* djinterp [test.sync]                                         test_sync_tests.h
*
* The suite of DTest's C sync helpers: the managed thread and the group,
* test_thread.h; the concurrent run, its patterns and the pipeline,
* test_concurrent.h; the stress runs, test_stress.h; the race probes,
* observers, log and check, test_race.h; the monitor and guards,
* test_invariant.h; the watchdog and lock-order tracker, test_deadlock.h.
*   Every test that leaves a worker waiting holds the worker's context until
* the worker has said it is done, so a timed-out join never leaves a thread
* reading a test's stack.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/sync/test_sync_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Threads
    2.  Runs
    3.  Stress
    4.  Races
    5.  Invariants
    6.  Deadlocks
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_TEST_SYNC_TESTS_H
#define DJINTERP_TESTS_C_TEST_SYNC_TESTS_H 1

// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../../inc/djinterp/modules/test/c/sync/test_threadsafe.h"  // every part


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Threads
//------------------------------------------------------------------------------

bool
d_tests_test_sync_thread_life(void);

bool
d_tests_test_sync_thread_failure(void);

bool
d_tests_test_sync_thread_timed_join(void);

bool
d_tests_test_sync_thread_outlives(void);

bool
d_tests_test_sync_group(void);

bool
d_tests_test_sync_group_timed_join(void);

// 1.2    Runs
//------------------------------------------------------------------------------

bool
d_tests_test_sync_run_counts(void);

bool
d_tests_test_sync_run_failure(void);

bool
d_tests_test_sync_run_timeout(void);

bool
d_tests_test_sync_run_refused(void);

bool
d_tests_test_sync_run_reader_writer(void);

bool
d_tests_test_sync_pipeline_lock_step(void);

bool
d_tests_test_sync_pipeline_failure(void);

bool
d_tests_test_sync_run_owned(void);

bool
d_tests_test_sync_pipeline_owned(void);

// 1.3    Stress
//------------------------------------------------------------------------------

bool
d_tests_test_sync_stress_fixed(void);

bool
d_tests_test_sync_stress_failure(void);

bool
d_tests_test_sync_stress_timed(void);

bool
d_tests_test_sync_stress_chaos(void);

bool
d_tests_test_sync_stress_refused(void);

bool
d_tests_test_sync_stress_owned(void);

// 1.4    Races
//------------------------------------------------------------------------------

bool
d_tests_test_sync_race_probe(void);

bool
d_tests_test_sync_race_observer(void);

bool
d_tests_test_sync_race_log(void);

bool
d_tests_test_sync_race_log_lengths(void);

bool
d_tests_test_sync_race_consistency(void);

// 1.5    Invariants
//------------------------------------------------------------------------------

bool
d_tests_test_sync_invariant_monitor(void);

bool
d_tests_test_sync_invariant_violations(void);

bool
d_tests_test_sync_invariant_snapshot(void);

bool
d_tests_test_sync_invariant_prompt_stop(void);

bool
d_tests_test_sync_invariant_monotonic(void);

bool
d_tests_test_sync_invariant_bounded(void);

// 1.6    Deadlocks
//------------------------------------------------------------------------------

bool
d_tests_test_sync_deadlock_disarmed(void);

bool
d_tests_test_sync_deadlock_fires(void);

bool
d_tests_test_sync_deadlock_abba(void);

bool
d_tests_test_sync_deadlock_long_cycle(void);

bool
d_tests_test_sync_deadlock_report(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------

#ifdef DTEST_SPEC_MODE

// dj_internal_tests_test_sync_thread_rows
//   constant: the threads block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_sync_thread_rows[] =
{
    { "d_tests_test_sync_thread_life",
      "idle, started, joined, completed; times recorded; no second start",
      d_tests_test_sync_thread_life, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_thread_failure",
      "a worker that returns false leaves the thread failed",
      d_tests_test_sync_thread_failure, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_thread_timed_join",
      "a timed join gives up on a waiting worker, and joins once it ends",
      d_tests_test_sync_thread_timed_join, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_thread_outlives",
      "a thread destroyed while it runs is detached and runs to its end",
      d_tests_test_sync_thread_outlives, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_group",
      "eight threads started and joined; failures counted and found",
      d_tests_test_sync_group, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_group_timed_join",
      "a group's timed join gives up on one waiting worker",
      d_tests_test_sync_group_timed_join, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_sync_run_rows
//   constant: the runs block's rows.
static const struct dj_test_case_spec dj_internal_tests_test_sync_run_rows[] =
{
    { "d_tests_test_sync_run_counts",
      "eight threads, one worker each; the counts and records agree",
      d_tests_test_sync_run_counts, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_run_failure",
      "one failing worker makes the run failed, and is the first failure",
      d_tests_test_sync_run_failure, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_run_timeout",
      "a worker past the timeout makes the run timed out, and survives",
      d_tests_test_sync_run_timeout, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_run_refused",
      "no worker, no thread or no report is a run not started",
      d_tests_test_sync_run_refused, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_run_reader_writer",
      "the readers take the first ids, the writers the ones after",
      d_tests_test_sync_run_reader_writer, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_pipeline_lock_step",
      "no thread begins a phase until every thread ended the last",
      d_tests_test_sync_pipeline_lock_step,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_pipeline_failure",
      "a thread whose phase fails leaves the barrier; the rest finish",
      d_tests_test_sync_pipeline_failure, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_run_owned",
      "a run gives an owned context back once, after its last thread",
      d_tests_test_sync_run_owned, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_pipeline_owned",
      "a pipeline gives an owned context back once, after its last thread",
      d_tests_test_sync_pipeline_owned, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_sync_stress_rows
//   constant: the stress block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_sync_stress_rows[] =
{
    { "d_tests_test_sync_stress_fixed",
      "four threads, a thousand each: every count agrees",
      d_tests_test_sync_stress_fixed, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_stress_failure",
      "an operation that fails ends its thread's loop where it failed",
      d_tests_test_sync_stress_failure, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_stress_timed",
      "threads run for the duration, and every operation is counted",
      d_tests_test_sync_stress_timed, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_stress_chaos",
      "a mix draws by weight, the same draws from the same seed",
      d_tests_test_sync_stress_chaos, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_stress_refused",
      "no operation, no thread or a kind with no action is refused",
      d_tests_test_sync_stress_refused, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_stress_owned",
      "each run gives an owned context back once, after its threads",
      d_tests_test_sync_stress_owned, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_sync_race_rows
//   constant: the races block's rows.
static const struct dj_test_case_spec dj_internal_tests_test_sync_race_rows[] =
{
    { "d_tests_test_sync_race_probe",
      "clean runs find nothing; a broken invariant or a failure is evidence",
      d_tests_test_sync_race_probe, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_race_observer",
      "every look is counted, allowed or forbidden",
      d_tests_test_sync_race_observer, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_race_log",
      "four threads log their operations; strings are the log's copies",
      d_tests_test_sync_race_log, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_race_log_lengths",
      "strings given with their lengths come back whole, a 0 among them",
      d_tests_test_sync_race_log_lengths, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_race_consistency",
      "a clean log is consistent; a bad interval or order is counted",
      d_tests_test_sync_race_consistency, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_sync_invariant_rows
//   constant: the invariants block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_sync_invariant_rows[] =
{
    { "d_tests_test_sync_invariant_monitor",
      "a monitor polls while running, and a scope holds throughout",
      d_tests_test_sync_invariant_monitor, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_invariant_violations",
      "failed checks are counted, the first kept with when and why",
      d_tests_test_sync_invariant_violations,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_invariant_snapshot",
      "a detail only for a failure kept; a copy while it runs; reset",
      d_tests_test_sync_invariant_snapshot,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_invariant_prompt_stop",
      "a monitor on a ten-second pace stops at once",
      d_tests_test_sync_invariant_prompt_stop,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_invariant_monotonic",
      "a fall is a violation; the highest reported stands",
      d_tests_test_sync_invariant_monotonic,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_invariant_bounded",
      "a value out of bounds is a violation, and still the current",
      d_tests_test_sync_invariant_bounded, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_sync_deadlock_rows
//   constant: the deadlocks block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_sync_deadlock_rows[] =
{
    { "d_tests_test_sync_deadlock_disarmed",
      "a watchdog disarmed in time is quiet, and disarms at once",
      d_tests_test_sync_deadlock_disarmed, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_deadlock_fires",
      "a watchdog not disarmed fires once: recorded, flagged, called back",
      d_tests_test_sync_deadlock_fires, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_deadlock_abba",
      "locks taken in both orders are an AB-BA cycle at once",
      d_tests_test_sync_deadlock_abba, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_deadlock_long_cycle",
      "a cycle of three locks is found by the analysis, not before",
      d_tests_test_sync_deadlock_long_cycle,
      0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_sync_deadlock_report",
      "an event the caller adds counts; a release and a reset forget",
      d_tests_test_sync_deadlock_report, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_sync_blocks
//   constant: the suite's blocks.
static const struct dj_test_block_spec dj_internal_tests_test_sync_blocks[] =
{
    { "threads",
      "the managed thread and the group",
      dj_internal_tests_test_sync_thread_rows,
      sizeof(dj_internal_tests_test_sync_thread_rows) /
          sizeof(dj_internal_tests_test_sync_thread_rows[0]) },
    { "runs",
      "the concurrent run, its patterns and the pipeline",
      dj_internal_tests_test_sync_run_rows,
      sizeof(dj_internal_tests_test_sync_run_rows) /
          sizeof(dj_internal_tests_test_sync_run_rows[0]) },
    { "stress",
      "fixed, timed and mixed stress runs",
      dj_internal_tests_test_sync_stress_rows,
      sizeof(dj_internal_tests_test_sync_stress_rows) /
          sizeof(dj_internal_tests_test_sync_stress_rows[0]) },
    { "races",
      "the probe, the observer, the log and the consistency check",
      dj_internal_tests_test_sync_race_rows,
      sizeof(dj_internal_tests_test_sync_race_rows) /
          sizeof(dj_internal_tests_test_sync_race_rows[0]) },
    { "invariants",
      "the monitor, its scope, and the two guards",
      dj_internal_tests_test_sync_invariant_rows,
      sizeof(dj_internal_tests_test_sync_invariant_rows) /
          sizeof(dj_internal_tests_test_sync_invariant_rows[0]) },
    { "deadlocks",
      "the watchdog, its scope, and the lock-order tracker",
      dj_internal_tests_test_sync_deadlock_rows,
      sizeof(dj_internal_tests_test_sync_deadlock_rows) /
          sizeof(dj_internal_tests_test_sync_deadlock_rows[0]) }
};

// dj_internal_tests_test_sync_module
//   constant: the suite.
static const struct dj_test_module_spec dj_internal_tests_test_sync_module =
{
    "test_sync",
    "modules/test/c/sync: DTest's C sync helpers",
    dj_internal_tests_test_sync_blocks,
    sizeof(dj_internal_tests_test_sync_blocks) /
        sizeof(dj_internal_tests_test_sync_blocks[0])
};

// d_tests_test_sync_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_test_sync_spec(void)
{
    return &dj_internal_tests_test_sync_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEST_SYNC_TESTS_H
