/*******************************************************************************
* djinterp [test.sync]                                 test_sync_tests_threads.c
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/sync/test_sync_tests_threads.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_sync_tests.h"  // corresponding header

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../../../../inc/djinterp/c/sync/datomic.h"  // dj_atomic_int
#include "../../../../../../inc/djinterp/c/sync/dcoord.h"   // dj_gate, dj_latch


// dj_internal_tests_sync_hold
//   struct: what a held worker waits at, and what it says when it is done.
struct dj_internal_tests_sync_hold
{
    struct dj_gate  gate;  // opened to let the worker go
    struct dj_latch done;  // counted down as the worker ends
};

/*
d_internal_tests_sync_hold_init
  A closed gate, and a latch of one.
*/
static bool
d_internal_tests_sync_hold_init(
    struct dj_internal_tests_sync_hold* _hold
)
{
    // the gate could not be made
    if (!d_gate_init(&_hold->gate))
    {
        return false;
    }

    // the latch could not be made
    if (!d_latch_init(&_hold->done,
                      1u))
    {
        d_gate_destroy(&_hold->gate);

        return false;
    }

    return true;
}

/*
d_internal_tests_sync_hold_release
  Opens the gate, waits for the worker to be done, and gives both back.
*/
static void
d_internal_tests_sync_hold_release(
    struct dj_internal_tests_sync_hold* _hold
)
{
    d_gate_open(&_hold->gate);
    d_latch_wait(&_hold->done);
    d_latch_destroy(&_hold->done);
    d_gate_destroy(&_hold->gate);

    return;
}

/*
d_internal_tests_sync_held
  A worker that waits at the hold's gate, then says it is done.
*/
static bool
d_internal_tests_sync_held(
    size_t _id,
    void*  _hold
)
{
    struct dj_internal_tests_sync_hold*
    hold = (struct dj_internal_tests_sync_hold*)_hold;

    (void)_id;
    d_gate_wait(&hold->gate);
    d_latch_count_down(&hold->done,
                       1u);

    return true;
}

/*
d_internal_tests_sync_bump
  A worker that adds one to the shared count.
*/
static bool
d_internal_tests_sync_bump(
    size_t _id,
    void*  _count
)
{
    (void)_id;
    (void)d_atomic_fetch_add_int((dj_atomic_int*)_count,
                                 1);

    return true;
}

/*
d_internal_tests_sync_fail_three
  A worker that fails for id 3, and completes for every other.
*/
static bool
d_internal_tests_sync_fail_three(
    size_t _id,
    void*  _context
)
{
    (void)_context;

    return (_id != 3u);
}

/*
d_tests_test_sync_thread_life
  Tests the following:
  - a thread made is idle, not joinable, and has no times
  - started, it is joinable; joined, it completed, and is not joinable
  - its start and end times are set, the end no earlier than the start
  - the worker ran once, with the id given
  - a second start is refused; a second join has nothing to do
*/
bool
d_tests_test_sync_thread_life(void)
{
    struct dj_test_thread t = { 0 };
    dj_atomic_int         count;

    d_atomic_init_int(&count,
                      0);

    D_TEST_REQUIRE(d_test_thread_init(&t,
                                      7u,
                                      "life",
                                      d_internal_tests_sync_bump,
                                      (void*)&count));
    D_TEST_EXPECT(d_test_thread_state(&t) == D_TEST_THREAD_IDLE);
    D_TEST_EXPECT(!d_test_thread_joinable(&t));
    D_TEST_EXPECT(d_test_thread_started_at_ns(&t) == 0u);
    D_TEST_EXPECT(d_test_thread_elapsed_ns(&t) == 0u);

    // started, then joined
    D_TEST_REQUIRE(d_test_thread_start(&t));
    D_TEST_EXPECT(d_test_thread_joinable(&t));
    D_TEST_REQUIRE(d_test_thread_join(&t));
    D_TEST_EXPECT(d_test_thread_completed(&t));
    D_TEST_EXPECT(!d_test_thread_failed(&t));
    D_TEST_EXPECT(!d_test_thread_joinable(&t));
    D_TEST_EXPECT(d_atomic_load_int(&count) == 1);
    D_TEST_EXPECT(t.id == 7u);

    // the times
    D_TEST_EXPECT(d_test_thread_started_at_ns(&t) != 0u);
    D_TEST_EXPECT(d_test_thread_stopped_at_ns(&t) >=
                 d_test_thread_started_at_ns(&t));

    // no second start; nothing more to join
    D_TEST_EXPECT(!d_test_thread_start(&t));
    D_TEST_EXPECT(d_test_thread_join(&t));
    D_TEST_EXPECT(d_atomic_load_int(&count) == 1);

    d_test_thread_destroy(&t);

    // no worker, no thread
    D_TEST_EXPECT(!d_test_thread_init(&t,
                                     0u,
                                     NULL,
                                     NULL,
                                     NULL));
    D_TEST_EXPECT(!d_test_thread_init(NULL,
                                     0u,
                                     NULL,
                                     d_internal_tests_sync_bump,
                                     NULL));

    return true;
}

/*
d_tests_test_sync_thread_failure
  Tests the following:
  - a worker returning false leaves its thread failed, not completed
  - the failed thread still joins, and its end time is set
*/
bool
d_tests_test_sync_thread_failure(void)
{
    struct dj_test_thread t = { 0 };

    D_TEST_REQUIRE(d_test_thread_init(&t,
                                      3u,
                                      NULL,
                                      d_internal_tests_sync_fail_three,
                                      NULL));
    D_TEST_REQUIRE(d_test_thread_start(&t));
    D_TEST_REQUIRE(d_test_thread_join(&t));
    D_TEST_EXPECT(d_test_thread_failed(&t));
    D_TEST_EXPECT(!d_test_thread_completed(&t));
    D_TEST_EXPECT(d_test_thread_state(&t) == D_TEST_THREAD_FAILED);
    D_TEST_EXPECT(d_test_thread_stopped_at_ns(&t) != 0u);

    d_test_thread_destroy(&t);

    return true;
}

/*
d_tests_test_sync_thread_timed_join
  Tests the following:
  - a timed join on a worker still waiting gives up, the thread still
    running and joinable
  - once the worker is let go, a timed join joins, and it completed
*/
bool
d_tests_test_sync_thread_timed_join(void)
{
    struct dj_test_thread              t    = { 0 };
    struct dj_internal_tests_sync_hold hold;

    D_TEST_REQUIRE(d_internal_tests_sync_hold_init(&hold));
    D_TEST_REQUIRE(d_test_thread_init(&t,
                                      0u,
                                      NULL,
                                      d_internal_tests_sync_held,
                                      &hold));
    D_TEST_REQUIRE(d_test_thread_start(&t));

    // it waits: the join gives up
    D_TEST_EXPECT(!d_test_thread_try_join_for(&t,
                                             20000000u));
    D_TEST_EXPECT(d_test_thread_joinable(&t));
    D_TEST_EXPECT(d_test_thread_state(&t) == D_TEST_THREAD_RUNNING);
    D_TEST_EXPECT(d_test_thread_stopped_at_ns(&t) == 0u);

    // let go: the join joins
    d_gate_open(&hold.gate);
    D_TEST_EXPECT(d_test_thread_try_join_for(&t,
                                            5000000000u));
    D_TEST_EXPECT(d_test_thread_completed(&t));

    d_test_thread_destroy(&t);
    d_internal_tests_sync_hold_release(&hold);

    return true;
}

/*
d_tests_test_sync_thread_outlives
  Tests the following:
  - a thread destroyed while its worker waits is detached, not joined
  - the worker, let go afterwards, runs to its end with the struct gone
    (ASan holds this: the thread writes only its counted block)
*/
bool
d_tests_test_sync_thread_outlives(void)
{
    struct dj_test_thread              t    = { 0 };
    struct dj_internal_tests_sync_hold hold;

    D_TEST_REQUIRE(d_internal_tests_sync_hold_init(&hold));
    D_TEST_REQUIRE(d_test_thread_init(&t,
                                      0u,
                                      NULL,
                                      d_internal_tests_sync_held,
                                      &hold));
    D_TEST_REQUIRE(d_test_thread_start(&t));

    // detached, then destroyed, while it waits
    D_TEST_EXPECT(d_test_thread_detach(&t));
    D_TEST_EXPECT(d_test_thread_state(&t) == D_TEST_THREAD_DETACHED);
    D_TEST_EXPECT(!d_test_thread_detach(&t));
    d_test_thread_destroy(&t);
    D_TEST_EXPECT(t.shared == NULL);

    // let go: it ends on its own
    d_internal_tests_sync_hold_release(&hold);

    return true;
}

/*
d_tests_test_sync_group
  Tests the following:
  - eight threads added keep their ids and order
  - started and joined, all completed and the count is eight
  - a group with a failing worker counts one failure, at index 3
  - an empty group has not all completed
*/
bool
d_tests_test_sync_group(void)
{
    struct dj_test_thread_group group = D_TEST_THREAD_GROUP_INIT;
    dj_atomic_int               count;
    size_t                      i     = 0;

    d_atomic_init_int(&count,
                      0);
    D_TEST_EXPECT(!d_test_thread_group_all_completed(&group));

    for (i = 0; i < 8u; ++i)
    {
        D_TEST_REQUIRE(d_test_thread_group_add(&group,
                                               i,
                                               NULL,
                                               d_internal_tests_sync_bump,
                                               (void*)&count) != NULL);
    }

    D_TEST_EXPECT(group.count == 8u);
    D_TEST_EXPECT(group.threads[5].id == 5u);

    D_TEST_REQUIRE(d_test_thread_group_start_all(&group));
    d_test_thread_group_join_all(&group);
    D_TEST_EXPECT(d_test_thread_group_all_completed(&group));
    D_TEST_EXPECT(!d_test_thread_group_any_failed(&group));
    D_TEST_EXPECT(d_test_thread_group_first_failure(&group) == 8u);
    D_TEST_EXPECT(d_atomic_load_int(&count) == 8);

    d_test_thread_group_destroy(&group);
    D_TEST_EXPECT(group.count == 0u);

    // one failure, found
    for (i = 0; i < 6u; ++i)
    {
        D_TEST_REQUIRE(d_test_thread_group_add(&group,
                                               i,
                                               NULL,
                                               d_internal_tests_sync_fail_three,
                                               NULL) != NULL);
    }

    D_TEST_REQUIRE(d_test_thread_group_start_all(&group));
    d_test_thread_group_join_all(&group);
    D_TEST_EXPECT(d_test_thread_group_any_failed(&group));
    D_TEST_EXPECT(d_test_thread_group_failure_count(&group) == 1u);
    D_TEST_EXPECT(d_test_thread_group_first_failure(&group) == 3u);
    D_TEST_EXPECT(!d_test_thread_group_all_completed(&group));

    d_test_thread_group_destroy(&group);

    return true;
}

/*
d_tests_test_sync_group_timed_join
  Tests the following:
  - a group whose one worker waits does not all join in time; the rest do
  - destroyed with that worker still waiting, the group detaches it, and
    the worker ends on its own once let go
*/
bool
d_tests_test_sync_group_timed_join(void)
{
    struct dj_test_thread_group        group = D_TEST_THREAD_GROUP_INIT;
    struct dj_internal_tests_sync_hold hold;
    dj_atomic_int                      count;

    d_atomic_init_int(&count,
                      0);
    D_TEST_REQUIRE(d_internal_tests_sync_hold_init(&hold));
    D_TEST_REQUIRE(d_test_thread_group_add(&group,
                                           0u,
                                           NULL,
                                           d_internal_tests_sync_bump,
                                           (void*)&count) != NULL);
    D_TEST_REQUIRE(d_test_thread_group_add(&group,
                                           1u,
                                           NULL,
                                           d_internal_tests_sync_held,
                                           &hold) != NULL);
    D_TEST_REQUIRE(d_test_thread_group_start_all(&group));

    D_TEST_EXPECT(!d_test_thread_group_try_join_all_for(&group,
                                                      20000000u));
    D_TEST_EXPECT(!d_test_thread_joinable(&group.threads[0]));
    D_TEST_EXPECT(d_test_thread_joinable(&group.threads[1]));
    D_TEST_EXPECT(d_atomic_load_int(&count) == 1);

    d_test_thread_group_destroy(&group);
    d_internal_tests_sync_hold_release(&hold);

    return true;
}
