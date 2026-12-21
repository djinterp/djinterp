/*******************************************************************************
* djinterp [test]                                       test_timer_tests_timer.c
*
* The test_timer suite, block "timer": the test timer, timer.h's timer as
* DTest's.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/util/timer/test_timer_tests_timer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.11
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./test_timer_tests.h"  // corresponding header

// std
#include <string.h>  // memset


/*
d_tests_test_timer_init
  Setting up a test timer.
  Tests the following:
  - init gives a stopped timer at zero, whatever was there before
  - D_TEST_TIMER_INIT gives the same, and so does zero-filling
*/
bool
d_tests_test_timer_init(void)
{
    struct dj_test_timer macro = D_TEST_TIMER_INIT;
    struct dj_test_timer timer = D_TEST_TIMER_INIT;

    memset(&timer,
           0x5a,
           sizeof(timer));
    d_test_timer_init(&timer);
    D_TEST_REQUIRE(!d_test_timer_running(&timer));
    D_TEST_REQUIRE(d_test_timer_elapsed(&timer) == 0);
    D_TEST_REQUIRE(timer.timer.elapsed == macro.timer.elapsed);
    D_TEST_REQUIRE(timer.timer.running == macro.timer.running);

    memset(&timer,
           0,
           sizeof(timer));
    D_TEST_REQUIRE(!d_test_timer_running(&timer));
    D_TEST_REQUIRE(d_test_timer_start_at(&timer,
                                         5u));

    return true;
}

/*
d_tests_test_timer_start_stop
  Intervals, at readings the test gives.
  Tests the following:
  - start_at opens an interval; elapsed_at includes it
  - stop_at closes it into the elapsed time
  - a second start, or a stop while stopped, is refused
  - intervals accumulate
  - the plain forms read the monotonic clock
*/
bool
d_tests_test_timer_start_stop(void)
{
    struct dj_test_timer timer = D_TEST_TIMER_INIT;

    D_TEST_REQUIRE(!d_test_timer_stop_at(&timer,
                                         50u));
    D_TEST_REQUIRE(d_test_timer_start_at(&timer,
                                         100u));
    D_TEST_REQUIRE(!d_test_timer_start_at(&timer,
                                          110u));
    D_TEST_REQUIRE(d_test_timer_running(&timer));
    D_TEST_REQUIRE(d_test_timer_elapsed_at(&timer,
                                           160u) == 60);
    D_TEST_REQUIRE(d_test_timer_stop_at(&timer,
                                        160u));
    D_TEST_REQUIRE(!d_test_timer_running(&timer));

    D_TEST_REQUIRE(d_test_timer_start_at(&timer,
                                         500u));
    D_TEST_REQUIRE(d_test_timer_stop_at(&timer,
                                        540u));
    D_TEST_REQUIRE(d_test_timer_elapsed(&timer) == 100);

    d_test_timer_reset(&timer);
    D_TEST_REQUIRE(d_test_timer_start(&timer));
    D_TEST_REQUIRE(!d_test_timer_start(&timer));
    D_TEST_REQUIRE(d_test_timer_stop(&timer));
    D_TEST_REQUIRE(d_test_timer_elapsed(&timer) >= 0);

    return true;
}

/*
d_tests_test_timer_operations
  The five operations and as_timer.
  Tests the following:
  - increment and decrement add and remove nanoseconds, held at zero, either
    sign, INT64_MIN included; elapsed reports past INT64_MAX as INT64_MAX
  - compare orders by elapsed time
  - merge adds the source's elapsed time
  - reset stops and zeroes
  - as_timer is the timer the struct wraps, for timer.h
*/
bool
d_tests_test_timer_operations(void)
{
    struct dj_test_timer a = D_TEST_TIMER_INIT;
    struct dj_test_timer b = D_TEST_TIMER_INIT;

    D_TEST_REQUIRE(d_test_timer_increment(&a,
                                          30));
    D_TEST_REQUIRE(d_test_timer_decrement(&a,
                                          10));
    D_TEST_REQUIRE(d_test_timer_elapsed(&a) == 20);
    D_TEST_REQUIRE(!d_test_timer_decrement(&a,
                                           50));
    D_TEST_REQUIRE(d_test_timer_elapsed(&a) == 0);
    D_TEST_REQUIRE(d_test_timer_decrement(&a,
                                          -20));
    D_TEST_REQUIRE(d_test_timer_increment(&b,
                                          45));

    D_TEST_REQUIRE(d_test_timer_compare(&a,
                                        &b) == -1);
    D_TEST_REQUIRE(d_test_timer_compare(&b,
                                        &a) == 1);
    D_TEST_REQUIRE(d_test_timer_compare(&a,
                                        &a) == 0);

    D_TEST_REQUIRE(d_test_timer_merge(&a,
                                      &b));
    D_TEST_REQUIRE(d_test_timer_elapsed(&a) == 65);
    D_TEST_REQUIRE(d_test_timer_elapsed(&b) == 45);

    // INT64_MIN either way: 2^63 added, reported held at INT64_MAX, and 2^63
    // taken away, back to 45, then cut at zero
    D_TEST_REQUIRE(d_test_timer_decrement(&b,
                                          INT64_MIN));
    D_TEST_REQUIRE(d_test_timer_elapsed(&b) == INT64_MAX);
    D_TEST_REQUIRE(d_test_timer_increment(&b,
                                          INT64_MIN));
    D_TEST_REQUIRE(d_test_timer_elapsed(&b) == 45);
    D_TEST_REQUIRE(!d_test_timer_increment(&b,
                                           INT64_MIN));
    D_TEST_REQUIRE(d_test_timer_elapsed(&b) == 0);

    D_TEST_REQUIRE(d_test_timer_start_at(&a,
                                         1u));
    d_test_timer_reset(&a);
    D_TEST_REQUIRE(!d_test_timer_running(&a));
    D_TEST_REQUIRE(d_test_timer_elapsed(&a) == 0);

    D_TEST_REQUIRE(d_test_timer_as_timer(&a) == &a.timer);
    D_TEST_REQUIRE(d_timer_ns64_add(d_test_timer_as_timer(&a),
                                    9u));
    D_TEST_REQUIRE(d_test_timer_elapsed(&a) == 9);

    return true;
}

/*
d_tests_test_timer_elapsed_ms
  The report's unit.
  Tests the following:
  - elapsed_ms is the elapsed nanoseconds divided by one million
  - a closed interval counts toward it
*/
bool
d_tests_test_timer_elapsed_ms(void)
{
    struct dj_test_timer timer = D_TEST_TIMER_INIT;

    D_TEST_REQUIRE(d_test_timer_elapsed_ms(&timer) == 0.0);
    D_TEST_REQUIRE(d_test_timer_increment(&timer,
                                          2500000));
    D_TEST_REQUIRE(d_test_timer_elapsed_ms(&timer) == 2.5);

    D_TEST_REQUIRE(d_test_timer_start_at(&timer,
                                         0u));
    D_TEST_REQUIRE(d_test_timer_stop_at(&timer,
                                        1000000u));
    D_TEST_REQUIRE(d_test_timer_elapsed_ms(&timer) == 3.5);

    return true;
}

/*
d_tests_test_timer_null
  Every function, given NULL.
  Tests the following:
  - the operations return false, and init and reset do nothing
  - the queries answer as a stopped timer at zero, compare takes NULL as a
    timer at zero, and as_timer answers NULL
*/
bool
d_tests_test_timer_null(void)
{
    struct dj_test_timer timer = D_TEST_TIMER_INIT;

    d_test_timer_init(NULL);
    d_test_timer_reset(NULL);
    D_TEST_REQUIRE(!d_test_timer_start(NULL));
    D_TEST_REQUIRE(!d_test_timer_start_at(NULL,
                                          1u));
    D_TEST_REQUIRE(!d_test_timer_stop(NULL));
    D_TEST_REQUIRE(!d_test_timer_stop_at(NULL,
                                         1u));
    D_TEST_REQUIRE(!d_test_timer_increment(NULL,
                                           1));
    D_TEST_REQUIRE(!d_test_timer_decrement(NULL,
                                           1));
    D_TEST_REQUIRE(!d_test_timer_merge(NULL,
                                       &timer));
    D_TEST_REQUIRE(!d_test_timer_merge(&timer,
                                       NULL));

    D_TEST_REQUIRE(d_test_timer_elapsed(NULL) == 0);
    D_TEST_REQUIRE(d_test_timer_elapsed_at(NULL,
                                           9u) == 0);
    D_TEST_REQUIRE(d_test_timer_elapsed_ms(NULL) == 0.0);
    D_TEST_REQUIRE(!d_test_timer_running(NULL));
    D_TEST_REQUIRE(d_test_timer_compare(NULL,
                                        NULL) == 0);
    D_TEST_REQUIRE(d_test_timer_compare(NULL,
                                        &timer) == 0);
    D_TEST_REQUIRE(d_test_timer_increment(&timer,
                                          1));
    D_TEST_REQUIRE(d_test_timer_compare(NULL,
                                        &timer) == -1);
    D_TEST_REQUIRE(d_test_timer_as_timer(NULL) == NULL);

    return true;
}
