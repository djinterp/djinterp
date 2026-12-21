/*******************************************************************************
* djinterp [test.sync]                              test_sync_tests_invariants.c
*
*   No test sleeps a fixed time and hopes: each waits for what it needs to
* see, with a deadline, so a slow machine is slower but never wrong.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/sync/test_sync_tests_invariants.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_sync_tests.h"  // corresponding header

// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/c/string_fn.h"         // d_strncpy_s
#include "../../../../../../inc/djinterp/c/sync/datomic.h"      // dj_atomic_int
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"       // d_thread_yield
#include "../../../../../../inc/djinterp/c/util/timer/timer.h"  // d_clock_ns


/*
d_internal_tests_sync_holds
  An invariant that always holds.
*/
static bool
d_internal_tests_sync_holds(
    void* _context
)
{
    (void)_context;

    return true;
}

/*
d_internal_tests_sync_flag_down
  An invariant that holds while the flag is down.
*/
static bool
d_internal_tests_sync_flag_down(
    void* _flag
)
{
    return (d_atomic_load_int((dj_atomic_int*)_flag) == 0);
}

/*
d_internal_tests_sync_why
  Says why the flag invariant failed.
*/
static size_t
d_internal_tests_sync_why(
    void*  _flag,
    char*  _out,
    size_t _capacity
)
{
    (void)_flag;

    if (_capacity == 0u)
    {
        return 0u;
    }

    (void)d_strncpy_s(_out,
                      _capacity,
                      "flag up",
                      _capacity - 1u);

    return strlen(_out);
}

// dj_tests_sync_counted
//   struct: a flag to hold an invariant to, and how often the detail was
// asked for.
struct dj_tests_sync_counted
{
    dj_atomic_int flag;     // up: the invariant fails
    size_t        details;  // the details asked for
};

/*
d_internal_tests_sync_counted_down
  The counted invariant: it holds while the flag is down.
*/
static bool
d_internal_tests_sync_counted_down(
    void* _counted
)
{
    struct dj_tests_sync_counted* c = (struct dj_tests_sync_counted*)_counted;

    return (d_atomic_load_int(&c->flag) == 0);
}

/*
d_internal_tests_sync_counted_why
  Counts the detail asked for, and says "up".
*/
static size_t
d_internal_tests_sync_counted_why(
    void*  _counted,
    char*  _out,
    size_t _capacity
)
{
    struct dj_tests_sync_counted* c = (struct dj_tests_sync_counted*)_counted;

    ++c->details;

    if (_capacity < 3u)
    {
        return 0u;
    }

    _out[0] = 'u';
    _out[1] = 'p';
    _out[2] = '\0';

    return 2u;
}

/*
d_internal_tests_sync_wait_checks
  Waits, yielding, until a monitor has made `_at_least` checks, or failed
`_at_least` of them when `_failures`; five seconds at most.
*/
static bool
d_internal_tests_sync_wait_checks(
    struct dj_test_invariant_monitor* _monitor,
    size_t                            _at_least,
    bool                              _failures
)
{
    uint64_t end = d_clock_ns() + 5000000000u;

    while (d_clock_ns() < end)
    {
        size_t seen = 0u;

        d_mutex_lock(&_monitor->mutex);
        seen = _failures ? _monitor->report.violation_count
                         : _monitor->report.checks_performed;
        d_mutex_unlock(&_monitor->mutex);

        if (seen >= _at_least)
        {
            return true;
        }

        d_thread_yield();
    }

    return false;
}

/*
d_internal_tests_sync_rise
  Reports its own rising values, 0 to 999 plus a thousand times its id, to
the shared guard.
*/
static bool
d_internal_tests_sync_rise(
    size_t _id,
    void*  _guard
)
{
    uint64_t i = 0u;

    for (i = 0u; i < 1000u; ++i)
    {
        (void)d_test_monotonic_guard_observe(
            (struct dj_test_monotonic_guard*)_guard,
            ((uint64_t)_id * 1000u) + i);
    }

    return true;
}

/*
d_tests_test_sync_invariant_monitor
  Tests the following:
  - a monitor made is not running and has made no checks
  - started, it runs and polls: at least five checks, none failed
  - stopped, it is not running, and its report stays
  - a scope begun on a holding invariant ends holding
*/
bool
d_tests_test_sync_invariant_monitor(void)
{
    struct dj_test_invariant_monitor m;
    size_t                           checks = 0u;

    D_TEST_REQUIRE(d_test_invariant_monitor_init(&m,
                                                 d_internal_tests_sync_holds,
                                                 NULL));
    D_TEST_EXPECT(!d_test_invariant_monitor_running(&m));
    D_TEST_EXPECT(d_test_invariant_monitor_report(&m)->checks_performed ==
                  0u);
    m.poll_interval_ns = 100000u;

    D_TEST_REQUIRE(d_test_invariant_monitor_start(&m));
    D_TEST_EXPECT(d_test_invariant_monitor_running(&m));
    D_TEST_EXPECT(!d_test_invariant_monitor_start(&m));
    D_TEST_EXPECT(d_internal_tests_sync_wait_checks(&m,
                                                    5u,
                                                    false));
    d_test_invariant_monitor_stop(&m);
    D_TEST_EXPECT(!d_test_invariant_monitor_running(&m));

    checks = d_test_invariant_monitor_report(&m)->checks_performed;
    D_TEST_EXPECT(checks >= 5u);
    D_TEST_EXPECT(d_test_invariant_monitor_success(&m));
    D_TEST_EXPECT(d_test_invariant_monitor_report(&m)->recorded == 0u);
    d_test_invariant_monitor_destroy(&m);

    // the scope
    D_TEST_REQUIRE(d_test_invariant_scope_begin(&m,
                                                d_internal_tests_sync_holds,
                                                NULL,
                                                100000u));
    D_TEST_EXPECT(d_internal_tests_sync_wait_checks(&m,
                                                    2u,
                                                    false));
    D_TEST_EXPECT(d_test_invariant_scope_end(&m));
    d_test_invariant_monitor_destroy(&m);

    return true;
}

/*
d_tests_test_sync_invariant_violations
  Tests the following:
  - a check now on a holding invariant holds, and counts
  - with the flag up, polls fail: three or more are counted, the first two
    kept (the most kept), each with its time and its note
  - a stopped monitor starts again, its report going on
*/
bool
d_tests_test_sync_invariant_violations(void)
{
    struct dj_test_invariant_monitor       m;
    const struct dj_test_invariant_report* r      = NULL;
    size_t                                 before = 0u;
    dj_atomic_int                          flag;

    d_atomic_init_int(&flag,
                      0);
    D_TEST_REQUIRE(d_test_invariant_monitor_init(
                       &m,
                       d_internal_tests_sync_flag_down,
                       (void*)&flag));
    m.detail           = d_internal_tests_sync_why;
    m.max_recorded     = 2u;
    m.poll_interval_ns = 100000u;

    D_TEST_EXPECT(d_test_invariant_monitor_check_now(&m));
    D_TEST_EXPECT(d_test_invariant_monitor_report(&m)->checks_performed ==
                  1u);

    // the flag up: failures
    d_atomic_store_int(&flag,
                       1);
    D_TEST_REQUIRE(d_test_invariant_monitor_start(&m));
    D_TEST_EXPECT(d_internal_tests_sync_wait_checks(&m,
                                                    3u,
                                                    true));
    d_test_invariant_monitor_stop(&m);

    r = d_test_invariant_monitor_report(&m);
    D_TEST_EXPECT(!d_test_invariant_monitor_success(&m));
    D_TEST_EXPECT(r->violation_count >= 3u);
    D_TEST_REQUIRE(r->recorded == 2u);
    D_TEST_EXPECT(strcmp(r->violations[0].detail,
                         "flag up") == 0);
    D_TEST_EXPECT(r->violations[0].observed_ns != 0u);
    D_TEST_EXPECT(r->violations[1].observed_ns >=
                  r->violations[0].observed_ns);

    // again, going on: the count read while it is stopped
    before = r->violation_count;
    D_TEST_REQUIRE(d_test_invariant_monitor_start(&m));
    D_TEST_EXPECT(d_internal_tests_sync_wait_checks(&m,
                                                    before + 1u,
                                                    true));
    d_test_invariant_monitor_stop(&m);
    D_TEST_EXPECT(r->recorded == 2u);

    d_test_invariant_monitor_destroy(&m);

    return true;
}

/*
d_tests_test_sync_invariant_snapshot
  Tests the following:
  - the detail is asked for only for a failure kept
  - the count of failures, and a copy of the report, may be read while it
    runs; the copy holds the counts and the failures kept, with their notes
  - reset empties a stopped monitor's report, and refuses a running one
*/
bool
d_tests_test_sync_invariant_snapshot(void)
{
    struct dj_test_invariant_monitor m;
    struct dj_test_invariant_report  copy  = { 0u, 0u, NULL, 0u };
    struct dj_tests_sync_counted     c;
    size_t                           i     = 0;

    d_atomic_init_int(&c.flag,
                      1);
    c.details = 0u;
    D_TEST_REQUIRE(d_test_invariant_monitor_init(
                       &m,
                       d_internal_tests_sync_counted_down,
                       &c));
    m.detail       = d_internal_tests_sync_counted_why;
    m.max_recorded = 2u;

    // five failures, two kept: two details
    for (i = 0; i < 5u; ++i)
    {
        D_TEST_EXPECT(!d_test_invariant_monitor_check_now(&m));
    }

    D_TEST_EXPECT(c.details == 2u);
    D_TEST_EXPECT(d_test_invariant_monitor_violation_count(&m) == 5u);

    // read while it runs
    m.poll_interval_ns = 100000u;
    D_TEST_REQUIRE(d_test_invariant_monitor_start(&m));
    D_TEST_EXPECT(d_internal_tests_sync_wait_checks(&m,
                                                    8u,
                                                    true));
    D_TEST_EXPECT(d_test_invariant_monitor_snapshot(&m,
                                                    &copy));
    D_TEST_EXPECT(copy.violation_count >= 8u);
    D_TEST_EXPECT(copy.checks_performed >= copy.violation_count);
    D_TEST_REQUIRE(copy.recorded == 2u);
    D_TEST_EXPECT(strcmp(copy.violations[1].detail,
                         "up") == 0);
    D_TEST_EXPECT(!d_test_invariant_monitor_reset(&m));
    d_test_invariant_monitor_stop(&m);
    D_TEST_EXPECT(c.details == 2u);
    d_test_invariant_report_free(&copy);
    D_TEST_EXPECT( (copy.violations == NULL) &&
                   (copy.recorded == 0u) );

    // reset, stopped: from nothing; a new failure kept is asked about
    D_TEST_EXPECT(d_test_invariant_monitor_reset(&m));
    D_TEST_EXPECT(d_test_invariant_monitor_report(&m)->checks_performed ==
                  0u);
    D_TEST_EXPECT(d_test_invariant_monitor_violation_count(&m) == 0u);
    D_TEST_EXPECT(!d_test_invariant_monitor_check_now(&m));
    D_TEST_EXPECT(d_test_invariant_monitor_report(&m)->recorded == 1u);
    D_TEST_EXPECT(c.details == 3u);

    D_TEST_EXPECT(!d_test_invariant_monitor_snapshot(NULL,
                                                     &copy));
    D_TEST_EXPECT(!d_test_invariant_monitor_snapshot(&m,
                                                     NULL));
    D_TEST_EXPECT(!d_test_invariant_monitor_reset(NULL));
    D_TEST_EXPECT(d_test_invariant_monitor_violation_count(NULL) == 0u);
    d_test_invariant_report_free(NULL);

    d_test_invariant_monitor_destroy(&m);

    return true;
}

/*
d_tests_test_sync_invariant_prompt_stop
  Tests the following:
  - a monitor polling every ten seconds stops within a second: the stop
    wakes it, not its next poll
*/
bool
d_tests_test_sync_invariant_prompt_stop(void)
{
    struct dj_test_invariant_monitor m;
    uint64_t                         began = 0u;

    D_TEST_REQUIRE(d_test_invariant_monitor_init(&m,
                                                 d_internal_tests_sync_holds,
                                                 NULL));
    m.poll_interval_ns = 10000000000u;

    D_TEST_REQUIRE(d_test_invariant_monitor_start(&m));
    D_TEST_EXPECT(d_internal_tests_sync_wait_checks(&m,
                                                    1u,
                                                    false));

    began = d_clock_ns();
    d_test_invariant_monitor_stop(&m);
    D_TEST_EXPECT((d_clock_ns() - began) < 1000000000u);
    D_TEST_EXPECT(d_test_invariant_monitor_report(&m)->checks_performed ==
                  1u);

    d_test_invariant_monitor_destroy(&m);

    return true;
}

/*
d_tests_test_sync_invariant_monotonic
  Tests the following:
  - 1, 2, 2, 5, 3: the 3 is the one fall; five seen; the highest is 5
  - four threads reporting their own rising values: every one is seen, and
    the highest any reported is the highest seen, however they interleave
*/
bool
d_tests_test_sync_invariant_monotonic(void)
{
    struct dj_test_monotonic_guard   g;
    struct dj_test_concurrent_report r = D_TEST_CONCURRENT_REPORT_INIT;

    d_test_monotonic_guard_init(&g,
                                0u);
    D_TEST_EXPECT(d_test_monotonic_guard_observe(&g,
                                                 1u));
    D_TEST_EXPECT(d_test_monotonic_guard_observe(&g,
                                                 2u));
    D_TEST_EXPECT(d_test_monotonic_guard_observe(&g,
                                                 2u));
    D_TEST_EXPECT(d_test_monotonic_guard_observe(&g,
                                                 5u));
    D_TEST_EXPECT(!d_test_monotonic_guard_observe(&g,
                                                  3u));
    D_TEST_EXPECT(d_test_monotonic_guard_violations(&g) == 1u);
    D_TEST_EXPECT(d_test_monotonic_guard_observations(&g) == 5u);
    D_TEST_EXPECT(d_test_monotonic_guard_max_seen(&g) == 5u);
    D_TEST_EXPECT(!d_test_monotonic_guard_success(&g));

    // four threads at once
    d_test_monotonic_guard_init(&g,
                                0u);
    D_TEST_REQUIRE(d_test_concurrent_run_simultaneous(
                       4u,
                       d_internal_tests_sync_rise,
                       &g,
                       10000000000u,
                       &r));
    D_TEST_EXPECT(d_test_concurrent_report_success(&r));
    d_test_concurrent_report_free(&r);
    D_TEST_EXPECT(d_test_monotonic_guard_observations(&g) == 4000u);
    D_TEST_EXPECT(d_test_monotonic_guard_max_seen(&g) == 3999u);

    return true;
}

/*
d_tests_test_sync_invariant_bounded
  Tests the following:
  - within [0, 3]: 1, 2 and 3 are in bounds; 4 and -1 are not
  - five seen, two out; the last, -1, is the value now
*/
bool
d_tests_test_sync_invariant_bounded(void)
{
    struct dj_test_bounded_guard g;

    d_test_bounded_guard_init(&g,
                              0,
                              0,
                              3);
    D_TEST_EXPECT(d_test_bounded_guard_current(&g) == 0);
    D_TEST_EXPECT(d_test_bounded_guard_observe(&g,
                                               1));
    D_TEST_EXPECT(d_test_bounded_guard_observe(&g,
                                               2));
    D_TEST_EXPECT(d_test_bounded_guard_observe(&g,
                                               3));
    D_TEST_EXPECT(d_test_bounded_guard_success(&g));
    D_TEST_EXPECT(!d_test_bounded_guard_observe(&g,
                                                4));
    D_TEST_EXPECT(!d_test_bounded_guard_observe(&g,
                                                -1));
    D_TEST_EXPECT(d_test_bounded_guard_observations(&g) == 5u);
    D_TEST_EXPECT(d_test_bounded_guard_violations(&g) == 2u);
    D_TEST_EXPECT(d_test_bounded_guard_current(&g) == -1);
    D_TEST_EXPECT(!d_test_bounded_guard_success(&g));

    return true;
}
