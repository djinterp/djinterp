/*******************************************************************************
* djinterp [test.sync]                                   test_sync_tests_races.c
*
*   Every race here is planted, never left to chance: a test that relied on a
* real race would pass or fail by luck, and would trip TSan on purpose.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/sync/test_sync_tests_races.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_sync_tests.h"  // corresponding header

// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // free
#include <string.h>  // strcmp
// djinterp
#include "../../../../../../inc/djinterp/c/string_fn.h"     // d_strcpy_s
#include "../../../../../../inc/djinterp/c/sync/datomic.h"  // dj_atomic_int


// dj_internal_tests_sync_probe
//   struct: a probe's context: the count the threads add to, the runs
// begun, and which runs' invariant is made to fail.
struct dj_internal_tests_sync_probe
{
    dj_atomic_int count;     // added to by every operation
    int           runs;      // runs begun
    int           break_a;   // a run whose invariant fails
    int           break_b;   // another
    bool          fail_op;   // whether every operation fails
};

/*
d_internal_tests_sync_probe_setup
  A run begins: the count back to 0.
*/
static void
d_internal_tests_sync_probe_setup(
    void* _probe
)
{
    struct dj_internal_tests_sync_probe*
    p = (struct dj_internal_tests_sync_probe*)_probe;

    d_atomic_store_int(&p->count,
                       0);
    ++p->runs;

    return;
}

/*
d_internal_tests_sync_probe_op
  Adds one; fails when the probe says every operation fails.
*/
static bool
d_internal_tests_sync_probe_op(
    size_t _id,
    size_t _iteration,
    void*  _probe
)
{
    struct dj_internal_tests_sync_probe*
    p = (struct dj_internal_tests_sync_probe*)_probe;

    (void)_id;
    (void)_iteration;
    (void)d_atomic_fetch_add_int(&p->count,
                                 1);

    return !p->fail_op;
}

/*
d_internal_tests_sync_probe_invariant
  The count is exact (two threads, 500 each), except in the planted runs.
*/
static bool
d_internal_tests_sync_probe_invariant(
    void* _probe
)
{
    struct dj_internal_tests_sync_probe*
    p = (struct dj_internal_tests_sync_probe*)_probe;

    // a planted break
    if ( (p->runs == p->break_a) ||
         (p->runs == p->break_b) )
    {
        return false;
    }

    return (d_atomic_load_int(&p->count) == 1000);
}

/*
d_internal_tests_sync_every_third
  A look that sees a forbidden state every third time, counted across every
observer.
*/
static bool
d_internal_tests_sync_every_third(
    void* _looks
)
{
    int n = d_atomic_fetch_add_int((dj_atomic_int*)_looks,
                                   1);

    return ((n % 3) != 2);
}

/*
d_internal_tests_sync_logger
  Fifty operations, each begun and ended in the log, its arguments in a
buffer overwritten after.
*/
static bool
d_internal_tests_sync_logger(
    size_t _id,
    void*  _log
)
{
    struct dj_test_lin_log* log = (struct dj_test_lin_log*)_log;
    char                    args[8];
    size_t                  h   = 0u;
    int                     i   = 0;

    for (i = 0; i < 50; ++i)
    {
        (void)d_strcpy_s(args,
                         sizeof(args),
                         "42");
        h = d_test_lin_log_begin(log,
                                 _id,
                                 "push",
                                 args);
        (void)d_strcpy_s(args,
                         sizeof(args),
                         "xx");

        // not recorded
        if ( (h == D_TEST_LIN_NO_EVENT) ||
             (!d_test_lin_log_end(log,
                                  h,
                                  "ok")) )
        {
            return false;
        }
    }

    return true;
}

/*
d_tests_test_sync_race_probe
  Tests the following:
  - ten clean runs find no evidence; every run is counted, with its
    operations, and the setup ran before each
  - runs 3 and 7 with a broken invariant are evidence: two in ten
  - operations that fail are evidence in every run
  - a probe with no invariant is refused
*/
bool
d_tests_test_sync_race_probe(void)
{
    struct dj_test_race_probe_options   o = D_TEST_RACE_PROBE_OPTIONS_INIT;
    struct dj_test_race_probe_report    r = D_TEST_RACE_PROBE_REPORT_INIT;
    struct dj_internal_tests_sync_probe p;

    d_atomic_init_int(&p.count,
                      0);
    p.runs    = 0;
    p.break_a = -1;
    p.break_b = -1;
    p.fail_op = false;

    o.iterations      = 500u;
    o.setup           = d_internal_tests_sync_probe_setup;
    o.operation       = d_internal_tests_sync_probe_op;
    o.invariant       = d_internal_tests_sync_probe_invariant;
    o.context         = &p;
    o.join_timeout_ns = 10000000000u;

    // clean
    D_TEST_REQUIRE(d_test_race_probe_run(&o,
                                         &r));
    D_TEST_EXPECT(d_test_race_probe_success(&r));
    D_TEST_EXPECT(r.runs_performed == 10u);
    D_TEST_EXPECT(r.runs_with_race_evidence == 0u);
    D_TEST_EXPECT(r.total_thread_iterations == 10000u);
    D_TEST_EXPECT(p.runs == 10);
    D_TEST_EXPECT(d_test_race_probe_probability(&r) == 0.0);

    // two planted breaks
    p.runs    = 0;
    p.break_a = 3;
    p.break_b = 7;
    D_TEST_REQUIRE(d_test_race_probe_run(&o,
                                         &r));
    D_TEST_EXPECT(!d_test_race_probe_success(&r));
    D_TEST_EXPECT(r.runs_with_race_evidence == 2u);
    D_TEST_EXPECT(d_test_race_probe_probability(&r) > 0.19);
    D_TEST_EXPECT(d_test_race_probe_probability(&r) < 0.21);

    // failing operations
    p.runs    = 0;
    p.break_a = -1;
    p.break_b = -1;
    p.fail_op = true;
    o.runs    = 3u;
    D_TEST_REQUIRE(d_test_race_probe_run(&o,
                                         &r));
    D_TEST_EXPECT(r.runs_with_race_evidence == 3u);

    // refused
    o.invariant = NULL;
    D_TEST_EXPECT(!d_test_race_probe_run(&o,
                                         &r));
    D_TEST_EXPECT(r.runs_performed == 0u);

    return true;
}

/*
d_tests_test_sync_race_observer
  Tests the following:
  - two observers of 300 looks each take 600 looks in all
  - a third of them, planted, are forbidden; the rest allowed
  - with any forbidden, the observation is not a success
  - an observer with no look is refused
*/
bool
d_tests_test_sync_race_observer(void)
{
    struct dj_test_observer_options o     = D_TEST_OBSERVER_OPTIONS_INIT;
    struct dj_test_observer_report  r     = D_TEST_OBSERVER_REPORT_INIT;
    dj_atomic_int                   looks;

    d_atomic_init_int(&looks,
                      0);
    o.observations    = 300u;
    o.look            = d_internal_tests_sync_every_third;
    o.context         = (void*)&looks;
    o.join_timeout_ns = 10000000000u;

    D_TEST_REQUIRE(d_test_observer_run(&o,
                                       &r));
    D_TEST_EXPECT(r.total_observations == 600u);
    D_TEST_EXPECT(r.forbidden_state_observations == 200u);
    D_TEST_EXPECT(r.allowed_state_observations == 400u);
    D_TEST_EXPECT(!d_test_observer_success(&r));

    o.look = NULL;
    D_TEST_EXPECT(!d_test_observer_run(&o,
                                       &r));
    D_TEST_EXPECT(r.total_observations == 0u);

    return true;
}

/*
d_tests_test_sync_race_log
  Tests the following:
  - four threads of fifty operations each leave two hundred events
  - each event keeps its own copies: the arguments as they were at the
    begin, the name and the result
  - each event ended no earlier than it began
  - a snapshot holds them all; a cleared log holds none
*/
bool
d_tests_test_sync_race_log(void)
{
    struct dj_test_concurrent_report r      = D_TEST_CONCURRENT_REPORT_INIT;
    struct dj_test_lin_log           log;
    struct dj_test_lin_event*        events = NULL;
    size_t                           n      = 0u;
    size_t                           i      = 0;

    D_TEST_REQUIRE(d_test_lin_log_init(&log));
    D_TEST_REQUIRE(d_test_concurrent_run_simultaneous(
                       4u,
                       d_internal_tests_sync_logger,
                       &log,
                       10000000000u,
                       &r));
    D_TEST_EXPECT(d_test_concurrent_report_success(&r));
    d_test_concurrent_report_free(&r);
    D_TEST_EXPECT(d_test_lin_log_size(&log) == 200u);

    events = d_test_lin_log_snapshot(&log,
                                     &n);
    D_TEST_REQUIRE(events != NULL);
    D_TEST_EXPECT(n == 200u);

    for (i = 0; i < n; ++i)
    {
        D_TEST_EXPECT(strcmp(events[i].args,
                             "42") == 0);
        D_TEST_EXPECT(strcmp(events[i].op_name,
                             "push") == 0);
        D_TEST_EXPECT(strcmp(events[i].result,
                             "ok") == 0);
        D_TEST_EXPECT(events[i].completed_ns >= events[i].invoked_ns);
        D_TEST_EXPECT(events[i].thread_id < 4u);
    }

    free(events);

    d_test_lin_log_clear(&log);
    D_TEST_EXPECT(d_test_lin_log_size(&log) == 0u);
    D_TEST_EXPECT(d_test_lin_log_snapshot(&log,
                                          &n) == NULL);
    D_TEST_EXPECT(n == 0u);
    d_test_lin_log_destroy(&log);

    return true;
}

/*
d_tests_test_sync_race_log_lengths
  Tests the following:
  - strings given with their lengths come back whole, a 0 among them, with
    their lengths, each ended with a 0
  - strings given as C strings have their own lengths; `NULL` has none
*/
bool
d_tests_test_sync_race_log_lengths(void)
{
    struct dj_test_lin_log    log;
    struct dj_test_lin_event* events = NULL;
    size_t                    n      = 0u;
    size_t                    h      = D_TEST_LIN_NO_EVENT;

    D_TEST_REQUIRE(d_test_lin_log_init(&log));

    h = d_test_lin_log_begin_n(&log,
                               0u,
                               "op\0x",
                               4u,
                               "a\0b",
                               3u);
    D_TEST_REQUIRE(h != D_TEST_LIN_NO_EVENT);
    D_TEST_EXPECT(d_test_lin_log_end_n(&log,
                                       h,
                                       "r\0",
                                       2u));
    D_TEST_EXPECT(d_test_lin_log_record_n(&log,
                                          1u,
                                          "m",
                                          1u,
                                          NULL,
                                          0u,
                                          "",
                                          0u,
                                          5u,
                                          6u));
    D_TEST_EXPECT(d_test_lin_log_record(&log,
                                        2u,
                                        "push",
                                        NULL,
                                        "ok",
                                        7u,
                                        8u));

    events = d_test_lin_log_snapshot(&log,
                                     &n);
    D_TEST_REQUIRE( (events != NULL) &&
                    (n == 3u) );

    D_TEST_EXPECT(events[0].op_name_length == 4u);
    D_TEST_EXPECT(memcmp(events[0].op_name,
                         "op\0x",
                         5u) == 0);
    D_TEST_EXPECT(events[0].args_length == 3u);
    D_TEST_EXPECT(memcmp(events[0].args,
                         "a\0b",
                         4u) == 0);
    D_TEST_EXPECT(events[0].result_length == 2u);
    D_TEST_EXPECT(memcmp(events[0].result,
                         "r\0",
                         3u) == 0);
    D_TEST_EXPECT(events[1].args == NULL);
    D_TEST_EXPECT(events[1].args_length == 0u);
    D_TEST_EXPECT( (events[1].result != NULL)     &&
                   (events[1].result[0] == '\0')  &&
                   (events[1].result_length == 0u) );
    D_TEST_EXPECT(events[2].op_name_length == 4u);
    D_TEST_EXPECT(events[2].result_length == 2u);
    D_TEST_EXPECT(events[2].args_length == 0u);

    free(events);
    d_test_lin_log_destroy(&log);

    return true;
}

/*
d_tests_test_sync_race_consistency
  Tests the following:
  - a log of four threads' clean operations is consistent
  - an event that ended before it began is an interval violation
  - an event begun before its thread's last ended is an ordering
    violation, though events of other threads may overlap freely
  - an event never ended is an interval violation
*/
bool
d_tests_test_sync_race_consistency(void)
{
    struct dj_test_concurrent_report  r = D_TEST_CONCURRENT_REPORT_INIT;
    struct dj_test_consistency_report c = D_TEST_CONSISTENCY_REPORT_INIT;
    struct dj_test_lin_log            log;

    D_TEST_REQUIRE(d_test_lin_log_init(&log));
    D_TEST_REQUIRE(d_test_concurrent_run_simultaneous(
                       4u,
                       d_internal_tests_sync_logger,
                       &log,
                       10000000000u,
                       &r));
    d_test_concurrent_report_free(&r);
    D_TEST_REQUIRE(d_test_consistency_check(&log,
                                            &c));
    D_TEST_EXPECT(c.consistent);
    D_TEST_EXPECT(c.events_examined == 200u);

    // planted: by hand, on a fresh log
    d_test_lin_log_clear(&log);
    D_TEST_REQUIRE(d_test_lin_log_record(&log,
                                         0u,
                                         "a",
                                         NULL,
                                         NULL,
                                         100u,
                                         200u));
    D_TEST_REQUIRE(d_test_lin_log_record(&log,
                                         1u,
                                         "b",
                                         NULL,
                                         NULL,
                                         150u,
                                         250u));
    D_TEST_REQUIRE(d_test_lin_log_record(&log,
                                         0u,
                                         "c",
                                         NULL,
                                         NULL,
                                         180u,
                                         300u));
    D_TEST_REQUIRE(d_test_lin_log_record(&log,
                                         1u,
                                         "d",
                                         NULL,
                                         NULL,
                                         400u,
                                         350u));
    D_TEST_REQUIRE(d_test_lin_log_begin(&log,
                                        2u,
                                        "e",
                                        NULL) != D_TEST_LIN_NO_EVENT);
    D_TEST_REQUIRE(d_test_consistency_check(&log,
                                            &c));
    D_TEST_EXPECT(!c.consistent);
    D_TEST_EXPECT(c.events_examined == 5u);
    D_TEST_EXPECT(c.ordering_violations == 1u);
    D_TEST_EXPECT(c.interval_violations == 2u);

    d_test_lin_log_destroy(&log);

    return true;
}
