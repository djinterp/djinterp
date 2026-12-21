/*******************************************************************************
* djinterp [test.sync]                                  test_sync_tests_stress.c
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/sync/test_sync_tests_stress.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_sync_tests.h"  // corresponding header

// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // strcmp
// djinterp
#include "../../../../../../inc/djinterp/c/sync/datomic.h"  // dj_atomic_int


// dj_internal_tests_sync_stop
//   struct: an operation's context that fails one thread at one iteration.
struct dj_internal_tests_sync_stop
{
    dj_atomic_int count;      // operations that succeeded
    size_t        thread;     // the thread that fails
    size_t        iteration;  // where
};

/*
d_internal_tests_sync_stress_bump
  Adds one to the shared count.
*/
static bool
d_internal_tests_sync_stress_bump(
    size_t _id,
    size_t _iteration,
    void*  _count
)
{
    (void)_id;
    (void)_iteration;
    (void)d_atomic_fetch_add_int((dj_atomic_int*)_count,
                                 1);

    return true;
}

/*
d_internal_tests_sync_stress_stop
  Adds one, except on the failing thread at the failing iteration.
*/
static bool
d_internal_tests_sync_stress_stop(
    size_t _id,
    size_t _iteration,
    void*  _stop
)
{
    struct dj_internal_tests_sync_stop*
    s = (struct dj_internal_tests_sync_stop*)_stop;

    // the failure
    if ( (_id == s->thread) &&
         (_iteration == s->iteration) )
    {
        return false;
    }

    (void)d_atomic_fetch_add_int(&s->count,
                                 1);

    return true;
}

/*
d_internal_tests_sync_stress_nothing
  Does nothing, and succeeds.
*/
static bool
d_internal_tests_sync_stress_nothing(
    size_t _id,
    size_t _iteration,
    void*  _context
)
{
    (void)_id;
    (void)_iteration;
    (void)_context;

    return true;
}

/*
d_tests_test_sync_stress_fixed
  Tests the following:
  - four threads of a thousand iterations: a success
  - the total, each thread's count and the shared count are all as many as
    were asked for
  - a run that is not a mix has no kinds
  - the throughput is above 0
*/
bool
d_tests_test_sync_stress_fixed(void)
{
    struct dj_test_stress_options o     = D_TEST_STRESS_OPTIONS_INIT;
    struct dj_test_stress_report  r     = D_TEST_STRESS_REPORT_INIT;
    dj_atomic_int                 count;
    size_t                        i     = 0;

    d_atomic_init_int(&count,
                      0);
    o.thread_count    = 4u;
    o.iterations      = 1000u;
    o.operation       = d_internal_tests_sync_stress_bump;
    o.context         = (void*)&count;
    o.join_timeout_ns = 10000000000u;

    D_TEST_REQUIRE(d_test_stress_run(&o,
                                     &r));
    D_TEST_EXPECT(d_test_stress_report_success(&r));
    D_TEST_EXPECT(r.total_ops == 4000u);
    D_TEST_EXPECT(d_atomic_load_int(&count) == 4000);
    D_TEST_REQUIRE(r.ops_per_thread != NULL);

    for (i = 0; i < 4u; ++i)
    {
        D_TEST_EXPECT(r.ops_per_thread[i] == 1000u);
    }

    D_TEST_EXPECT(r.kind_count == 0u);
    D_TEST_EXPECT(r.ops_per_kind == NULL);
    D_TEST_EXPECT(d_test_stress_ops_per_second(&r) > 0.0);

    d_test_stress_report_free(&r);
    D_TEST_EXPECT(r.ops_per_thread == NULL);

    return true;
}

/*
d_tests_test_sync_stress_failure
  Tests the following:
  - an operation failing on thread 1 at iteration 10 fails the run
  - that thread counted the ten before it; the others counted all theirs
*/
bool
d_tests_test_sync_stress_failure(void)
{
    struct dj_test_stress_options      o = D_TEST_STRESS_OPTIONS_INIT;
    struct dj_test_stress_report       r = D_TEST_STRESS_REPORT_INIT;
    struct dj_internal_tests_sync_stop stop;

    d_atomic_init_int(&stop.count,
                      0);
    stop.thread    = 1u;
    stop.iteration = 10u;

    o.thread_count    = 3u;
    o.iterations      = 100u;
    o.operation       = d_internal_tests_sync_stress_stop;
    o.context         = &stop;
    o.join_timeout_ns = 10000000000u;

    D_TEST_REQUIRE(d_test_stress_run(&o,
                                     &r));
    D_TEST_EXPECT(!d_test_stress_report_success(&r));
    D_TEST_EXPECT(r.run.outcome == D_TEST_CONCURRENT_FAILED);
    D_TEST_EXPECT(r.run.first_failure == 1u);
    D_TEST_EXPECT(r.ops_per_thread[1] == 10u);
    D_TEST_EXPECT(r.ops_per_thread[0] == 100u);
    D_TEST_EXPECT(r.total_ops == 210u);
    D_TEST_EXPECT(d_atomic_load_int(&stop.count) == 210);

    d_test_stress_report_free(&r);

    return true;
}

/*
d_tests_test_sync_stress_timed
  Tests the following:
  - two threads for 30 ms: a success, taking at least the 30 ms
  - every operation done was counted, and some were done on each thread
*/
bool
d_tests_test_sync_stress_timed(void)
{
    struct dj_test_timed_stress_options o     =
        D_TEST_TIMED_STRESS_OPTIONS_INIT;
    struct dj_test_stress_report        r     = D_TEST_STRESS_REPORT_INIT;
    dj_atomic_int                       count;

    d_atomic_init_int(&count,
                      0);
    o.thread_count  = 2u;
    o.duration_ns   = 30000000u;
    o.operation     = d_internal_tests_sync_stress_bump;
    o.context       = (void*)&count;
    o.join_grace_ns = 10000000000u;

    D_TEST_REQUIRE(d_test_stress_run_timed(&o,
                                           &r));
    D_TEST_EXPECT(d_test_stress_report_success(&r));
    D_TEST_EXPECT(r.wall_ns >= 30000000u);
    D_TEST_EXPECT(r.total_ops == (size_t)d_atomic_load_int(&count));
    D_TEST_EXPECT(r.ops_per_thread[0] > 0u);
    D_TEST_EXPECT(r.ops_per_thread[1] > 0u);

    d_test_stress_report_free(&r);

    return true;
}

/*
d_tests_test_sync_stress_chaos
  Tests the following:
  - a mix of weights 3, 1 and 0 (counted as 1) over 8000 draws: every draw
    is counted once, by thread and by kind
  - each kind was drawn, the heaviest about three fifths of the time
  - the kinds keep their names, in order
  - the same seed draws the same counts again; another seed does not
*/
bool
d_tests_test_sync_stress_chaos(void)
{
    struct dj_test_chaos_options o       = D_TEST_CHAOS_OPTIONS_INIT;
    struct dj_test_stress_report r       = D_TEST_STRESS_REPORT_INIT;
    struct dj_test_stress_report again   = D_TEST_STRESS_REPORT_INIT;
    struct dj_test_stress_op     ops[3]  =
        { { "heavy", 3u, d_internal_tests_sync_stress_nothing, NULL },
          { "light", 1u, d_internal_tests_sync_stress_nothing, NULL },
          { "zero",  0u, d_internal_tests_sync_stress_nothing, NULL } };
    size_t                       sum     = 0u;
    size_t                       i       = 0;
    bool                         same    = true;

    o.thread_count    = 4u;
    o.iterations      = 2000u;
    o.ops             = ops;
    o.op_count        = 3u;
    o.join_timeout_ns = 10000000000u;

    D_TEST_REQUIRE(d_test_stress_run_chaos(&o,
                                           &r));
    D_TEST_EXPECT(d_test_stress_report_success(&r));
    D_TEST_EXPECT(r.total_ops == 8000u);
    D_TEST_REQUIRE(r.kind_count == 3u);

    for (i = 0; i < 3u; ++i)
    {
        D_TEST_EXPECT(r.ops_per_kind[i] > 0u);
        sum += r.ops_per_kind[i];
    }

    D_TEST_EXPECT(sum == 8000u);
    D_TEST_EXPECT(r.ops_per_kind[0] > 4400u);
    D_TEST_EXPECT(r.ops_per_kind[0] < 5200u);
    D_TEST_EXPECT(strcmp(r.op_names[0],
                         "heavy") == 0);
    D_TEST_EXPECT(strcmp(r.op_names[2],
                         "zero") == 0);

    // the same seed, the same draws
    D_TEST_REQUIRE(d_test_stress_run_chaos(&o,
                                           &again));

    for (i = 0; i < 3u; ++i)
    {
        D_TEST_EXPECT(again.ops_per_kind[i] == r.ops_per_kind[i]);
    }

    d_test_stress_report_free(&again);

    // another seed, other draws
    o.seed = 12345u;
    D_TEST_REQUIRE(d_test_stress_run_chaos(&o,
                                           &again));

    for (i = 0; i < 3u; ++i)
    {
        same = same && (again.ops_per_kind[i] == r.ops_per_kind[i]);
    }

    D_TEST_EXPECT(!same);

    d_test_stress_report_free(&again);
    d_test_stress_report_free(&r);

    return true;
}

/*
d_internal_tests_sync_stress_release
  Counts a release of an owned context: a dj_atomic_int.
*/
static void
d_internal_tests_sync_stress_release(
    void* _releases
)
{
    (void)d_atomic_fetch_add_int((dj_atomic_int*)_releases,
                                 1);

    return;
}

/*
d_tests_test_sync_stress_refused
  Tests the following:
  - no operation, no thread or no iteration is refused, the report cleared
  - a mix with no kinds, or a kind with no action, is refused
  - no report is refused
*/
bool
d_tests_test_sync_stress_refused(void)
{
    struct dj_test_stress_options o      = D_TEST_STRESS_OPTIONS_INIT;
    struct dj_test_chaos_options  c      = D_TEST_CHAOS_OPTIONS_INIT;
    struct dj_test_stress_report  r      = D_TEST_STRESS_REPORT_INIT;
    struct dj_test_stress_op      ops[2] =
        { { "fine", 1u, d_internal_tests_sync_stress_nothing, NULL },
          { "none", 1u, NULL, NULL } };

    D_TEST_EXPECT(!d_test_stress_run(&o,
                                     &r));
    D_TEST_EXPECT(r.ops_per_thread == NULL);
    D_TEST_EXPECT(r.run.outcome == D_TEST_CONCURRENT_NOT_STARTED);

    o.operation    = d_internal_tests_sync_stress_nothing;
    o.thread_count = 0u;
    D_TEST_EXPECT(!d_test_stress_run(&o,
                                     &r));

    o.thread_count = 1u;
    o.iterations   = 0u;
    D_TEST_EXPECT(!d_test_stress_run(&o,
                                     &r));
    D_TEST_EXPECT(!d_test_stress_run(&o,
                                     NULL));

    // the mixes
    D_TEST_EXPECT(!d_test_stress_run_chaos(&c,
                                           &r));
    c.ops      = ops;
    c.op_count = 2u;
    D_TEST_EXPECT(!d_test_stress_run_chaos(&c,
                                           &r));
    D_TEST_EXPECT(r.ops_per_kind == NULL);

    return true;
}

/*
d_tests_test_sync_stress_owned
  Tests the following:
  - a fixed run, a timed run and a mix each give an owned context back
    once: at once when refused, and once their threads are done when they
    ran, by the time the run returns
*/
bool
d_tests_test_sync_stress_owned(void)
{
    struct dj_test_stress_options       o      = D_TEST_STRESS_OPTIONS_INIT;
    struct dj_test_timed_stress_options t      =
        D_TEST_TIMED_STRESS_OPTIONS_INIT;
    struct dj_test_chaos_options        c      = D_TEST_CHAOS_OPTIONS_INIT;
    struct dj_test_stress_report        r      = D_TEST_STRESS_REPORT_INIT;
    struct dj_test_stress_op            ops[2] =
        { { "fine", 1u, d_internal_tests_sync_stress_nothing, NULL },
          { "none", 1u, NULL, NULL } };
    dj_atomic_int                       releases;

    d_atomic_init_int(&releases,
                      0);

    // the fixed run: refused, then run
    o.thread_count = 0u;
    o.operation    = d_internal_tests_sync_stress_nothing;
    o.context      = (void*)&releases;
    o.release      = d_internal_tests_sync_stress_release;
    D_TEST_EXPECT(!d_test_stress_run(&o,
                                     &r));
    D_TEST_EXPECT(d_atomic_load_int(&releases) == 1);

    o.thread_count = 2u;
    o.iterations   = 10u;
    D_TEST_REQUIRE(d_test_stress_run(&o,
                                     &r));
    D_TEST_EXPECT(d_atomic_load_int(&releases) == 2);
    d_test_stress_report_free(&r);

    // the timed run: refused, then run
    t.thread_count = 2u;
    t.duration_ns  = 1000000u;
    t.context      = (void*)&releases;
    t.release      = d_internal_tests_sync_stress_release;
    D_TEST_EXPECT(!d_test_stress_run_timed(&t,
                                           &r));
    D_TEST_EXPECT(d_atomic_load_int(&releases) == 3);

    t.operation = d_internal_tests_sync_stress_nothing;
    D_TEST_REQUIRE(d_test_stress_run_timed(&t,
                                           &r));
    D_TEST_EXPECT(d_atomic_load_int(&releases) == 4);
    d_test_stress_report_free(&r);

    // the mix: a kind with no action, then a whole one
    c.ops      = ops;
    c.op_count = 2u;
    c.owned    = (void*)&releases;
    c.release  = d_internal_tests_sync_stress_release;
    D_TEST_EXPECT(!d_test_stress_run_chaos(&c,
                                           &r));
    D_TEST_EXPECT(d_atomic_load_int(&releases) == 5);

    c.op_count   = 1u;
    c.iterations = 10u;
    D_TEST_REQUIRE(d_test_stress_run_chaos(&c,
                                           &r));
    D_TEST_EXPECT(d_atomic_load_int(&releases) == 6);
    d_test_stress_report_free(&r);

    // no report: given back at once
    D_TEST_EXPECT(!d_test_stress_run(&o,
                                     NULL));
    D_TEST_EXPECT(d_atomic_load_int(&releases) == 7);

    return true;
}
