/*******************************************************************************
* djinterp [test.sync]                               test_sync_tests_deadlocks.c
*
*   The tracker's tests report acquires and releases by hand, in an order
* chosen, on one thread: the order is what is tested, and no lock is ever
* really taken, so no test can deadlock.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/sync/test_sync_tests_deadlocks.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_sync_tests.h"  // corresponding header

// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // strcmp
// djinterp
#include "../../../../../../inc/djinterp/c/sync/datomic.h"      // dj_atomic_int
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"       // d_thread_yield
#include "../../../../../../inc/djinterp/c/util/timer/timer.h"  // d_clock_ns


/*
d_internal_tests_sync_fired_count
  A watchdog's callback: counts its calls.
*/
static void
d_internal_tests_sync_fired_count(
    void* _count
)
{
    (void)d_atomic_fetch_add_int((dj_atomic_int*)_count,
                                 1);

    return;
}

/*
d_internal_tests_sync_wait_fired
  Waits, yielding, until the watchdog fired; five seconds at most.
*/
static bool
d_internal_tests_sync_wait_fired(
    struct dj_test_watchdog* _watchdog
)
{
    uint64_t end = d_clock_ns() + 5000000000u;

    while (d_clock_ns() < end)
    {
        if (d_test_watchdog_fired(_watchdog))
        {
            return true;
        }

        d_thread_yield();
    }

    return false;
}

/*
d_tests_test_sync_deadlock_disarmed
  Tests the following:
  - a watchdog made is disarmed, has not fired, and has the default timeout
  - armed on ten seconds and disarmed at once: quiet, in well under a
    second, its report ok and noting the timeout
  - a second arm while armed is refused; a scope ended in time holds
*/
bool
d_tests_test_sync_deadlock_disarmed(void)
{
    struct dj_test_watchdog wd;
    uint64_t                began = 0u;

    D_TEST_REQUIRE(d_test_watchdog_init(&wd));
    D_TEST_EXPECT(!d_test_watchdog_armed(&wd));
    D_TEST_EXPECT(wd.timeout_ns == 30000000000u);

    wd.timeout_ns = 10000000000u;
    D_TEST_REQUIRE(d_test_watchdog_arm(&wd));
    D_TEST_EXPECT(d_test_watchdog_armed(&wd));
    D_TEST_EXPECT(!d_test_watchdog_arm(&wd));

    began = d_clock_ns();
    d_test_watchdog_disarm(&wd);
    D_TEST_EXPECT((d_clock_ns() - began) < 1000000000u);
    D_TEST_EXPECT(!d_test_watchdog_armed(&wd));
    D_TEST_EXPECT(!d_test_watchdog_fired(&wd));
    D_TEST_EXPECT(d_test_deadlock_report_ok(d_test_watchdog_report(&wd)));
    D_TEST_EXPECT(d_test_watchdog_report(&wd)->configured_timeout ==
                  10000000000u);

    // the scope
    D_TEST_REQUIRE(d_test_watchdog_scope_begin(&wd,
                                               10000000000u,
                                               "the scope"));
    D_TEST_EXPECT(d_test_watchdog_scope_end(&wd));

    d_test_watchdog_destroy(&wd);

    return true;
}

/*
d_tests_test_sync_deadlock_fires
  Tests the following:
  - a watchdog of 20 ms left armed fires: fired, its stop requested, its
    callback called once
  - its report holds one timeout event, noted with its description
  - reset, it is quiet again; armed again with no description, it notes
    "watchdog timeout"
*/
bool
d_tests_test_sync_deadlock_fires(void)
{
    struct dj_test_watchdog               wd;
    const struct dj_test_deadlock_report* r     = NULL;
    dj_atomic_int                         calls;

    d_atomic_init_int(&calls,
                      0);
    D_TEST_REQUIRE(d_test_watchdog_init(&wd));
    wd.timeout_ns      = 20000000u;
    wd.on_fire         = d_internal_tests_sync_fired_count;
    wd.on_fire_context = (void*)&calls;
    d_test_watchdog_set_description(&wd,
                                    "waiting for the lock");

    D_TEST_REQUIRE(d_test_watchdog_arm(&wd));
    D_TEST_REQUIRE(d_internal_tests_sync_wait_fired(&wd));
    d_test_watchdog_disarm(&wd);

    r = d_test_watchdog_report(&wd);
    D_TEST_EXPECT(d_test_watchdog_stop_requested(&wd));
    D_TEST_EXPECT(d_atomic_load_int(&calls) == 1);
    D_TEST_EXPECT(!d_test_deadlock_report_ok(r));
    D_TEST_EXPECT(r->timeout_count == 1u);
    D_TEST_REQUIRE(r->event_count == 1u);
    D_TEST_EXPECT(r->events[0].kind == D_TEST_DEADLOCK_TIMEOUT);
    D_TEST_EXPECT(strcmp(r->events[0].note,
                         "waiting for the lock") == 0);

    // reset, and again without a description
    d_test_watchdog_reset(&wd);
    D_TEST_EXPECT(!d_test_watchdog_fired(&wd));
    D_TEST_EXPECT(d_test_deadlock_report_ok(r));

    d_test_watchdog_set_description(&wd,
                                    NULL);
    D_TEST_REQUIRE(d_test_watchdog_arm(&wd));
    D_TEST_REQUIRE(d_internal_tests_sync_wait_fired(&wd));
    d_test_watchdog_disarm(&wd);
    D_TEST_REQUIRE(r->event_count == 1u);
    D_TEST_EXPECT(strcmp(r->events[0].note,
                         "watchdog timeout") == 0);
    D_TEST_EXPECT(d_atomic_load_int(&calls) == 2);

    d_test_watchdog_destroy(&wd);

    return true;
}

/*
d_tests_test_sync_deadlock_abba
  Tests the following:
  - thread 1 takes lock 1 then lock 2: one edge, nothing found
  - thread 2 takes lock 2 then lock 1: an AB-BA cycle recorded at once,
    naming thread 2, the lock it held (2) and the lock it took (1)
*/
bool
d_tests_test_sync_deadlock_abba(void)
{
    struct dj_test_lock_tracker           t;
    const struct dj_test_deadlock_report* r = NULL;

    D_TEST_REQUIRE(d_test_lock_tracker_init(&t));

    D_TEST_REQUIRE(d_test_lock_tracker_on_acquire(&t,
                                                  1u,
                                                  1u));
    D_TEST_REQUIRE(d_test_lock_tracker_on_acquire(&t,
                                                  1u,
                                                  2u));
    d_test_lock_tracker_on_release(&t,
                                   1u,
                                   2u);
    d_test_lock_tracker_on_release(&t,
                                   1u,
                                   1u);
    D_TEST_EXPECT(d_test_lock_tracker_edge_count(&t) == 1u);
    D_TEST_EXPECT(d_test_deadlock_report_ok(d_test_lock_tracker_report(&t)));

    // the other order
    D_TEST_REQUIRE(d_test_lock_tracker_on_acquire(&t,
                                                  2u,
                                                  2u));
    D_TEST_REQUIRE(d_test_lock_tracker_on_acquire(&t,
                                                  2u,
                                                  1u));

    r = d_test_lock_tracker_report(&t);
    D_TEST_EXPECT(!d_test_deadlock_report_ok(r));
    D_TEST_EXPECT(r->cycle_count == 1u);
    D_TEST_REQUIRE(r->event_count == 1u);
    D_TEST_EXPECT(r->events[0].kind == D_TEST_DEADLOCK_CYCLE);
    D_TEST_EXPECT(r->events[0].thread_id == 2u);
    D_TEST_EXPECT(r->events[0].lock_a == 2u);
    D_TEST_EXPECT(r->events[0].lock_b == 1u);

    d_test_lock_tracker_destroy(&t);

    return true;
}

/*
d_tests_test_sync_deadlock_long_cycle
  Tests the following:
  - 10 then 20, 20 then 30, 30 then 10, each on its own thread: three edges,
    and no two-lock cycle, so nothing is found on acquiring
  - the analysis finds the one cycle, from 10 back to 10
  - a graph with no cycle analyses clean
*/
bool
d_tests_test_sync_deadlock_long_cycle(void)
{
    struct dj_test_lock_tracker           t;
    const struct dj_test_deadlock_report* r       = NULL;
    const size_t                          order[] = { 10u, 20u, 20u, 30u,
                                                      30u, 10u };
    size_t                                i       = 0;

    D_TEST_REQUIRE(d_test_lock_tracker_init(&t));

    for (i = 0; i < 3u; ++i)
    {
        D_TEST_REQUIRE(d_test_lock_tracker_on_acquire(&t,
                                                      i,
                                                      order[2u * i]));
        D_TEST_REQUIRE(d_test_lock_tracker_on_acquire(&t,
                                                      i,
                                                      order[(2u * i) + 1u]));
        d_test_lock_tracker_on_release(&t,
                                       i,
                                       order[(2u * i) + 1u]);
        d_test_lock_tracker_on_release(&t,
                                       i,
                                       order[2u * i]);
    }

    D_TEST_EXPECT(d_test_lock_tracker_edge_count(&t) == 3u);
    D_TEST_EXPECT(d_test_deadlock_report_ok(d_test_lock_tracker_report(&t)));

    r = d_test_lock_tracker_analyze(&t);
    D_TEST_EXPECT(r->cycle_count == 1u);
    D_TEST_REQUIRE(r->event_count == 1u);
    D_TEST_EXPECT(r->events[0].lock_a == 10u);
    D_TEST_EXPECT(r->events[0].lock_b == 10u);

    // no cycle
    d_test_lock_tracker_reset(&t);
    D_TEST_REQUIRE(d_test_lock_tracker_on_acquire(&t,
                                                  0u,
                                                  10u));
    D_TEST_REQUIRE(d_test_lock_tracker_on_acquire(&t,
                                                  0u,
                                                  20u));
    D_TEST_REQUIRE(d_test_lock_tracker_on_acquire(&t,
                                                  0u,
                                                  30u));
    D_TEST_EXPECT(d_test_lock_tracker_edge_count(&t) == 3u);
    D_TEST_EXPECT(d_test_deadlock_report_ok(d_test_lock_tracker_analyze(&t)));

    d_test_lock_tracker_destroy(&t);

    return true;
}

/*
d_tests_test_sync_deadlock_report
  Tests the following:
  - an event the caller adds to a report of its own is kept and makes it
    not ok; a cleared report is ok again
  - a release takes the latest hold off the stack, so a lock taken after
    it is ordered only after what is still held
  - a reset tracker holds no edges and no events
*/
bool
d_tests_test_sync_deadlock_report(void)
{
    struct dj_test_deadlock_report r = { false, 0u, 0u, NULL, 0u, 0u, 0u };
    struct dj_test_lock_tracker    t;

    D_TEST_REQUIRE(d_test_deadlock_report_add(&r,
                                              D_TEST_DEADLOCK_ABANDONED,
                                              "join gave up",
                                              4u));
    D_TEST_EXPECT(!d_test_deadlock_report_ok(&r));
    D_TEST_REQUIRE(r.event_count == 1u);
    D_TEST_EXPECT(r.events[0].kind == D_TEST_DEADLOCK_ABANDONED);
    D_TEST_EXPECT(r.events[0].thread_id == 4u);
    d_test_deadlock_report_clear(&r);
    D_TEST_EXPECT(d_test_deadlock_report_ok(&r));

    // a release forgets the hold
    D_TEST_REQUIRE(d_test_lock_tracker_init(&t));
    D_TEST_REQUIRE(d_test_lock_tracker_on_acquire(&t,
                                                  0u,
                                                  1u));
    d_test_lock_tracker_on_release(&t,
                                   0u,
                                   1u);
    D_TEST_REQUIRE(d_test_lock_tracker_on_acquire(&t,
                                                  0u,
                                                  2u));
    D_TEST_EXPECT(d_test_lock_tracker_edge_count(&t) == 0u);

    d_test_lock_tracker_reset(&t);
    D_TEST_EXPECT(d_test_lock_tracker_edge_count(&t) == 0u);
    D_TEST_EXPECT(d_test_deadlock_report_ok(d_test_lock_tracker_report(&t)));
    d_test_lock_tracker_destroy(&t);

    return true;
}
