/*******************************************************************************
* djinterp [utility]                                         timer_tests_timer.c
*
* The timer suite, block "timer": timer.h's two timers, each test once per
* width, with the tests' own readings; and the default clocks.
*
*
* path:      /tests/djinterp/c/util/timer/timer_tests_timer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.11.24
*******************************************************************************/

#include "./timer_tests.h"  // corresponding header

// std
#include <string.h>  // memset
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE
#include "../../../../../inc/djinterp/c/util/timer/timer.h"  // dj_timer_ns64
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t


// D_INTERNAL_TESTS_ZERO
//   macro: makes d_tests_timer_zero_<t>, the test of d_tests_timer_zero for one
// type.
#define D_INTERNAL_TESTS_ZERO(SFX, U, TYPE, CLASS, CLOCK, MAX)                \
static                                                                        \
bool                                                                          \
d_tests_timer_zero_##SFX(void)                                                \
{                                                                             \
    struct dj_timer_##SFX timer;                                              \
                                                                              \
    memset(&timer,                                                            \
           0,                                                                 \
           sizeof(timer));                                                    \
    D_TEST_REQUIRE(!d_timer_##SFX##_running(&timer));                         \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed(&timer) == 0u);                    \
    D_TEST_REQUIRE(d_timer_##SFX##_start_at(&timer,                           \
                                            (U)7));                           \
    D_TEST_REQUIRE(d_timer_##SFX##_stop_at(&timer,                            \
                                           (U)19));                           \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed(&timer) == 12u);                   \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_TYPES(D_INTERNAL_TESTS_ZERO)

/*
d_tests_timer_zero
  The zero-filled timer.
  Tests the following:
  - it is stopped, at zero
  - it starts, and measures, as an initialized one does
*/
bool
d_tests_timer_zero(void)
{
    struct dj_timer_ns64 brace = { 0 };

    // the brace form the header shows
    D_TEST_REQUIRE(!d_timer_ns64_running(&brace));

// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MAX)                      \
    D_TEST_REQUIRE(d_tests_timer_zero_##SFX());

    D_TESTS_TIMER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_START_STOP
//   macro: makes d_tests_timer_start_stop_<t>, the test of
// d_tests_timer_start_stop for one type.
#define D_INTERNAL_TESTS_START_STOP(SFX, U, TYPE, CLASS, CLOCK, MAX)          \
static                                                                        \
bool                                                                          \
d_tests_timer_start_stop_##SFX(void)                                          \
{                                                                             \
    struct dj_timer_##SFX timer = { 0 };                                      \
                                                                              \
    D_TEST_REQUIRE(d_timer_##SFX##_start_at(&timer,                           \
                                            (U)100));                         \
    D_TEST_REQUIRE(d_timer_##SFX##_running(&timer));                          \
    D_TEST_REQUIRE(!d_timer_##SFX##_start_at(&timer,                          \
                                             (U)120));                        \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed_at(&timer,                         \
                                              (U)150) == 50u);                \
    D_TEST_REQUIRE(d_timer_##SFX##_stop_at(&timer,                            \
                                           (U)350));                          \
    D_TEST_REQUIRE(!d_timer_##SFX##_running(&timer));                         \
    D_TEST_REQUIRE(!d_timer_##SFX##_stop_at(&timer,                           \
                                            (U)400));                         \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed_at(&timer,                         \
                                              (U)999) == 250u);               \
                                                                              \
    D_TEST_REQUIRE(d_timer_##SFX##_start_at(&timer,                           \
                                            (U)1000));                        \
    D_TEST_REQUIRE(d_timer_##SFX##_stop_at(&timer,                            \
                                           (U)1010));                         \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed(&timer) == 260u);                  \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_TYPES(D_INTERNAL_TESTS_START_STOP)

/*
d_tests_timer_start_stop
  Intervals.
  Tests the following:
  - start opens an interval and stop closes it; their difference is added
  - the time while running counts the open interval
  - a second start, or a stop when stopped, is refused and changes nothing
  - intervals accumulate
*/
bool
d_tests_timer_start_stop(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MAX)                      \
    D_TEST_REQUIRE(d_tests_timer_start_stop_##SFX());

    D_TESTS_TIMER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

/*
d_tests_timer_readings
  The two widths' readings.
  Tests the following:
  - a us32 timer measures an interval modulo 2^32, so a reading that wrapped
    still gives the interval exactly
  - an ns64 timer counts a reading earlier than its start as no time
  - a stop still closes the interval in both cases
*/
bool
d_tests_timer_readings(void)
{
    struct dj_timer_us32 small = { 0 };
    struct dj_timer_ns64 large = { 0 };

    D_TEST_REQUIRE(d_timer_us32_start_at(&small,
                                         0xFFFFFF00u));
    D_TEST_REQUIRE(d_timer_us32_elapsed_at(&small,
                                           0x00000100u) == 0x200u);
    D_TEST_REQUIRE(d_timer_us32_stop_at(&small,
                                        0x00000100u));
    D_TEST_REQUIRE(d_timer_us32_elapsed(&small) == 0x200u);

    D_TEST_REQUIRE(d_timer_ns64_start_at(&large,
                                         5000u));
    D_TEST_REQUIRE(d_timer_ns64_elapsed_at(&large,
                                           4000u) == 0u);
    D_TEST_REQUIRE(d_timer_ns64_stop_at(&large,
                                        4000u));
    D_TEST_REQUIRE(!d_timer_ns64_running(&large));
    D_TEST_REQUIRE(d_timer_ns64_elapsed(&large) == 0u);

    return true;
}

// D_INTERNAL_TESTS_STEPS
//   macro: makes d_tests_timer_steps_<t>, the test of d_tests_timer_steps for
// one type.
#define D_INTERNAL_TESTS_STEPS(SFX, U, TYPE, CLASS, CLOCK, MAX)               \
static                                                                        \
bool                                                                          \
d_tests_timer_steps_##SFX(void)                                               \
{                                                                             \
    struct dj_timer_##SFX timer = { 0 };                                      \
                                                                              \
    D_TEST_REQUIRE(d_timer_##SFX##_add(&timer,                                \
                                       (U)40));                               \
    D_TEST_REQUIRE(d_timer_##SFX##_sub(&timer,                                \
                                       (U)15));                               \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed(&timer) == 25u);                   \
    D_TEST_REQUIRE(!d_timer_##SFX##_sub(&timer,                               \
                                        (U)30));                              \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed(&timer) == 0u);                    \
                                                                              \
    D_TEST_REQUIRE(d_timer_##SFX##_add(&timer,                                \
                                       (U)((MAX) - 5u)));                     \
    D_TEST_REQUIRE(!d_timer_##SFX##_add(&timer,                               \
                                        (U)10));                              \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed(&timer) == (U)(MAX));              \
                                                                              \
    d_timer_##SFX##_reset(&timer);                                            \
    D_TEST_REQUIRE(d_timer_##SFX##_add(&timer,                                \
                                       (U)10));                               \
    D_TEST_REQUIRE(d_timer_##SFX##_start_at(&timer,                           \
                                            (U)100));                         \
    D_TEST_REQUIRE(d_timer_##SFX##_add(&timer,                                \
                                       (U)5));                                \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed_at(&timer,                         \
                                              (U)120) == 35u);                \
    D_TEST_REQUIRE(!d_timer_##SFX##_sub(&timer,                               \
                                        (U)20));                              \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed_at(&timer,                         \
                                              (U)120) == 20u);                \
                                                                              \
    d_timer_##SFX##_reset(&timer);                                            \
    D_TEST_REQUIRE(d_timer_##SFX##_add(&timer,                                \
                                       (U)((MAX) - 5u)));                     \
    D_TEST_REQUIRE(d_timer_##SFX##_start_at(&timer,                           \
                                            (U)0));                           \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed_at(&timer,                         \
                                              (U)50) == (U)(MAX));            \
    D_TEST_REQUIRE(d_timer_##SFX##_stop_at(&timer,                            \
                                           (U)50));                           \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed(&timer) == (U)(MAX));              \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_TYPES(D_INTERNAL_TESTS_STEPS)

/*
d_tests_timer_steps
  add and sub.
  Tests the following:
  - add and sub move the time and apply whole within range
  - add stops at the width's maximum, sub at zero, and both report the cut
  - while running, add and sub move the closed time; the open interval is
    counted on top
  - a stop past the maximum saturates too
*/
bool
d_tests_timer_steps(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MAX)                      \
    D_TEST_REQUIRE(d_tests_timer_steps_##SFX());

    D_TESTS_TIMER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_MERGE
//   macro: makes d_tests_timer_merge_<t>, the test of d_tests_timer_merge for
// one type.
#define D_INTERNAL_TESTS_MERGE(SFX, U, TYPE, CLASS, CLOCK, MAX)               \
static                                                                        \
bool                                                                          \
d_tests_timer_merge_##SFX(void)                                               \
{                                                                             \
    struct dj_timer_##SFX total = { 0 };                                      \
    struct dj_timer_##SFX part  = { 0 };                                      \
                                                                              \
    D_TEST_REQUIRE(d_timer_##SFX##_add(&total,                                \
                                       (U)3));                                \
    D_TEST_REQUIRE(d_timer_##SFX##_start_at(&part,                            \
                                            (U)10));                          \
    D_TEST_REQUIRE(d_timer_##SFX##_stop_at(&part,                             \
                                           (U)17));                           \
    D_TEST_REQUIRE(d_timer_##SFX##_merge(&total,                              \
                                         &part));                             \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed(&total) == 10u);                   \
    D_TEST_REQUIRE(d_timer_##SFX##_merge(&total,                              \
                                         &total));                            \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed(&total) == 20u);                   \
                                                                              \
    D_TEST_REQUIRE(d_timer_##SFX##_compare(&total,                            \
                                           &part) == 1);                      \
    D_TEST_REQUIRE(d_timer_##SFX##_compare(&part,                             \
                                           &total) == -1);                    \
    D_TEST_REQUIRE(d_timer_##SFX##_compare(&part,                             \
                                           &part) == 0);                      \
    D_TEST_REQUIRE(d_timer_##SFX##_compare(NULL,                              \
                                           &part) == -1);                     \
                                                                              \
    D_TEST_REQUIRE(d_timer_##SFX##_add(&total,                                \
                                       (U)((MAX) - 25u)));                    \
    D_TEST_REQUIRE(!d_timer_##SFX##_merge(&total,                             \
                                          &part));                            \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed(&total) == (U)(MAX));              \
                                                                              \
    d_timer_##SFX##_reset(&total);                                            \
    D_TEST_REQUIRE(d_timer_##SFX##_start_at(&part,                            \
                                            (U)100));                         \
    D_TEST_REQUIRE(d_timer_##SFX##_merge_at(&total,                           \
                                            &part,                            \
                                            (U)115));                         \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed(&total) == 22u);                   \
    D_TEST_REQUIRE(d_timer_##SFX##_compare_at(&total,                         \
                                              &part,                          \
                                              (U)114) == 1);                  \
    D_TEST_REQUIRE(d_timer_##SFX##_compare_at(&total,                         \
                                              &part,                          \
                                              (U)115) == 0);                  \
    D_TEST_REQUIRE(d_timer_##SFX##_compare_at(&total,                         \
                                              &part,                          \
                                              (U)116) == -1);                 \
                                                                              \
    D_TEST_REQUIRE(d_timer_##SFX##_start_at(&total,                           \
                                            (U)1));                           \
    d_timer_##SFX##_reset(&total);                                            \
    D_TEST_REQUIRE(!d_timer_##SFX##_running(&total));                         \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed(&total) == 0u);                    \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_TYPES(D_INTERNAL_TESTS_MERGE)

/*
d_tests_timer_merge
  merge, compare and reset.
  Tests the following:
  - merge adds the source's time so far
  - a timer merged into itself doubles, and a merge past the maximum stops
    on it and fails
  - merge_at and compare_at count a running source's open interval to the
    reading given
  - compare orders by time so far, NULL as zero
  - reset stops the timer at zero
*/
bool
d_tests_timer_merge(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MAX)                      \
    D_TEST_REQUIRE(d_tests_timer_merge_##SFX());

    D_TESTS_TIMER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

/*
d_tests_timer_clock
  The default clocks.
  Tests the following:
  - d_clock_ns never runs backward over many readings
  - d_clock_us is d_clock_ns in microseconds, read either side of it
  - the plain forms read them: a start and a stop a moment apart measure a
    small time, and a running timer's time does not fall
*/
bool
d_tests_timer_clock(void)
{
    struct dj_timer_ns64 fine   = { 0 };
    struct dj_timer_us32 coarse = { 0 };
    uint64_t             before;
    uint64_t             now;
    uint64_t             micro;
    uint64_t             first;
    int                  i;

    before = d_clock_ns();

    for (i = 0; i < 1000; ++i)
    {
        now = d_clock_ns();
        D_TEST_REQUIRE(now >= before);
        before = now;
    }

    before = d_clock_ns();
    micro  = d_clock_us();
    now    = d_clock_ns();
    D_TEST_REQUIRE( (micro >= before / 1000u) &&
                    (micro <= now / 1000u) );

    D_TEST_REQUIRE(d_timer_ns64_start(&fine));
    D_TEST_REQUIRE(d_timer_us32_start(&coarse));
    first = d_timer_ns64_elapsed(&fine);
    D_TEST_REQUIRE(d_timer_ns64_elapsed(&fine) >= first);
    D_TEST_REQUIRE(d_timer_ns64_stop(&fine));
    D_TEST_REQUIRE(d_timer_us32_stop(&coarse));
    D_TEST_REQUIRE(!d_timer_ns64_stop(&fine));

    // a moment, generously: under a minute
    D_TEST_REQUIRE(d_timer_ns64_elapsed(&fine) < 60000000000ull);
    D_TEST_REQUIRE(d_timer_us32_elapsed(&coarse) < 60000000u);

    return true;
}

// D_INTERNAL_TESTS_NULL
//   macro: makes d_tests_timer_null_<t>, the test of d_tests_timer_null for one
// type.
#define D_INTERNAL_TESTS_NULL(SFX, U, TYPE, CLASS, CLOCK, MAX)                \
static                                                                        \
bool                                                                          \
d_tests_timer_null_##SFX(void)                                                \
{                                                                             \
    struct dj_timer_##SFX timer = { 0 };                                      \
                                                                              \
    D_TEST_REQUIRE(!d_timer_##SFX##_start(NULL));                             \
    D_TEST_REQUIRE(!d_timer_##SFX##_start_at(NULL,                            \
                                             (U)1));                          \
    D_TEST_REQUIRE(!d_timer_##SFX##_stop(NULL));                              \
    D_TEST_REQUIRE(!d_timer_##SFX##_stop_at(NULL,                             \
                                            (U)1));                           \
    D_TEST_REQUIRE(!d_timer_##SFX##_add(NULL,                                 \
                                        (U)1));                               \
    D_TEST_REQUIRE(!d_timer_##SFX##_sub(NULL,                                 \
                                        (U)1));                               \
    D_TEST_REQUIRE(!d_timer_##SFX##_merge(NULL,                               \
                                          &timer));                           \
    D_TEST_REQUIRE(!d_timer_##SFX##_merge(&timer,                             \
                                          NULL));                             \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed(NULL) == 0u);                      \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed_at(NULL,                           \
                                              (U)9) == 0u);                   \
    D_TEST_REQUIRE(!d_timer_##SFX##_running(NULL));                           \
    D_TEST_REQUIRE(d_timer_##SFX##_compare(NULL,                              \
                                           NULL) == 0);                       \
    d_timer_##SFX##_reset(NULL);                                              \
    D_TEST_REQUIRE(!d_timer_ref_is_valid(d_timer_##SFX##_ref(NULL)));         \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_TYPES(D_INTERNAL_TESTS_NULL)

/*
d_tests_timer_null
  NULL everywhere.
  Tests the following:
  - start, stop, add, sub and merge fail, with NULL on either side
  - elapsed answers 0 and running false; reset ignores NULL
  - _ref of NULL is no timer
*/
bool
d_tests_timer_null(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MAX)                      \
    D_TEST_REQUIRE(d_tests_timer_null_##SFX());

    D_TESTS_TIMER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}
