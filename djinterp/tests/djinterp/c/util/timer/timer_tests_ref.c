/*******************************************************************************
* djinterp [utility]                                           timer_tests_ref.c
*
* The timer suite, block "ref": timer.h's interface over any timer, on both
* widths and every kind.
*
*
* path:      /tests/djinterp/c/util/timer/timer_tests_ref.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.17
*******************************************************************************/

#include "./timer_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/util/timer/timer.h"  // dj_timer_ref
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE
#include "../../../../../inc/djinterp/c/util/timer/timer_mutex.h"  // dj_timer_mutex_ops
#include "../../../../../inc/djinterp/c/util/timer/timer_atomic.h"  // dj_timer_atomic_ops
#include "../../../../../inc/djinterp/env/c/env_long_long.h"  // D_ENV_HAS_LONG_LONG
#include "../../../../../inc/djinterp/c/util/counter/counter.h"  // D_COUNTER_U16
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t, UINT32_MAX


// D_INTERNAL_TESTS_MAKE
//   macro: makes d_tests_timer_ref_make_<t>, the test of d_tests_timer_ref_make
// for one type.
#define D_INTERNAL_TESTS_MAKE(SFX, U, TYPE, CLASS, CLOCK, MAX)                \
static                                                                        \
bool                                                                          \
d_tests_timer_ref_make_##SFX(void)                                            \
{                                                                             \
    struct dj_timer_##SFX         plain = { 0 };                              \
    struct dj_timer_mutex_##SFX   guarded;                                    \
    struct dj_timer_ref           ref;                                        \
                                                                              \
    D_TEST_REQUIRE(d_timer_mutex_##SFX##_init(&guarded));                     \
                                                                              \
    ref = d_timer_##SFX##_ref(&plain);                                        \
    D_TEST_REQUIRE( (ref.ops == &dj_timer_plain_ops)   &&                      \
                    (ref.timer == &plain)              &&                     \
                    (ref.type == (unsigned char)TYPE)  &&                     \
                    (d_timer_ref_is_valid(ref)) );                            \
    ref = d_timer_mutex_##SFX##_ref(&guarded);                                \
    D_TEST_REQUIRE( (ref.ops == &dj_timer_mutex_ops)   &&                      \
                    (ref.timer == &guarded)            &&                     \
                    (ref.type == (unsigned char)TYPE)  &&                     \
                    (d_timer_ref_is_valid(ref)) );                            \
                                                                              \
    d_timer_mutex_##SFX##_destroy(&guarded);                                  \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_TYPES(D_INTERNAL_TESTS_MAKE)

// D_INTERNAL_TESTS_MAKE_ATOMIC
//   macro: makes d_tests_timer_ref_make_atomic_<t>, the test of
// d_tests_timer_ref_make_atomic for one type.
#define D_INTERNAL_TESTS_MAKE_ATOMIC(SFX, U, TYPE, CLASS, CLOCK, MOST)        \
static                                                                        \
bool                                                                          \
d_tests_timer_ref_make_atomic_##SFX(void)                                     \
{                                                                             \
    struct dj_timer_atomic_##SFX shared;                                      \
    struct dj_timer_ref          ref;                                         \
                                                                              \
    d_timer_atomic_##SFX##_init(&shared);                                     \
    ref = d_timer_atomic_##SFX##_ref(&shared);                                \
    D_TEST_REQUIRE( (ref.ops == &dj_timer_atomic_ops)  &&                      \
                    (ref.timer == &shared)             &&                     \
                    (ref.type == (unsigned char)TYPE)  &&                     \
                    (d_timer_ref_is_valid(ref)) );                            \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_ATOMIC_TYPES(D_INTERNAL_TESTS_MAKE_ATOMIC)

/*
d_tests_timer_ref_make
  The makers.
  Tests the following:
  - each kind's _ref, and each limited form's, carries its kind's table, the
    timer and the width
  - every reference made from a timer is valid
*/
bool
d_tests_timer_ref_make(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MAX)                      \
    D_TEST_REQUIRE(d_tests_timer_ref_make_##SFX());

    D_TESTS_TIMER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MOST)                     \
    D_TEST_REQUIRE(d_tests_timer_ref_make_atomic_##SFX());

    D_TESTS_TIMER_ATOMIC_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

/**
 * @brief Runs one sequence through `_ref` on a timer stopped at zero.
 *
 * @param[in] _ref  the timer, of any kind, stopped at zero.
 * @return true if every reading was as expected.
 */
static
bool
d_internal_tests_timer_ref_sequence(
    struct dj_timer_ref _ref
)
{
    D_TEST_REQUIRE(!d_timer_ref_running(_ref));
    D_TEST_REQUIRE(d_timer_ref_start_at(_ref,
                                        100u));
    D_TEST_REQUIRE(!d_timer_ref_start_at(_ref,
                                         101u));
    D_TEST_REQUIRE(d_timer_ref_running(_ref));
    D_TEST_REQUIRE(d_timer_ref_elapsed_at(_ref,
                                          130u) == 30u);
    D_TEST_REQUIRE(d_timer_ref_stop_at(_ref,
                                       160u));
    D_TEST_REQUIRE(!d_timer_ref_stop_at(_ref,
                                        170u));
    D_TEST_REQUIRE(d_timer_ref_elapsed(_ref) == 60u);
    D_TEST_REQUIRE(d_timer_ref_add(_ref,
                                   15u));
    D_TEST_REQUIRE(d_timer_ref_sub(_ref,
                                   5u));
    D_TEST_REQUIRE(d_timer_ref_elapsed(_ref) == 70u);
    D_TEST_REQUIRE(!d_timer_ref_sub(_ref,
                                    100u));
    D_TEST_REQUIRE(d_timer_ref_elapsed(_ref) == 0u);
    D_TEST_REQUIRE(d_timer_ref_add(_ref,
                                   9u));
    d_timer_ref_reset(_ref);
    D_TEST_REQUIRE(d_timer_ref_elapsed(_ref) == 0u);

    return true;
}

/*
d_tests_timer_ref_operations
  One sequence, every kind.
  Tests the following:
  - start_at, stop_at, elapsed_at, running, add, sub and reset do through a
    reference what the kind's typed functions do, on a stopped timer, so
    every kind agrees: plain, atomic and guarded, both widths
*/
bool
d_tests_timer_ref_operations(void)
{
    struct dj_timer_us32        plain_small = { 0 };
    struct dj_timer_ns64        plain_large = { 0 };
    struct dj_timer_atomic_us32 shared;
    struct dj_timer_mutex_us32  guarded_small;
    struct dj_timer_mutex_ns64  guarded_large;

    d_timer_atomic_us32_init(&shared);
    D_TEST_REQUIRE(d_timer_mutex_us32_init(&guarded_small));
    D_TEST_REQUIRE(d_timer_mutex_ns64_init(&guarded_large));

    D_TEST_REQUIRE(d_internal_tests_timer_ref_sequence(
                       d_timer_us32_ref(&plain_small)));
    D_TEST_REQUIRE(d_internal_tests_timer_ref_sequence(
                       d_timer_ns64_ref(&plain_large)));
    D_TEST_REQUIRE(d_internal_tests_timer_ref_sequence(
                       d_timer_atomic_us32_ref(&shared)));
    D_TEST_REQUIRE(d_internal_tests_timer_ref_sequence(
                       d_timer_mutex_us32_ref(&guarded_small)));
    D_TEST_REQUIRE(d_internal_tests_timer_ref_sequence(
                       d_timer_mutex_ns64_ref(&guarded_large)));

#if D_ENV_HAS_LONG_LONG
    {
        struct dj_timer_atomic_ns64 shared_large;

        d_timer_atomic_ns64_init(&shared_large);
        D_TEST_REQUIRE(d_internal_tests_timer_ref_sequence(
                           d_timer_atomic_ns64_ref(&shared_large)));
    }
#endif

    d_timer_mutex_us32_destroy(&guarded_small);
    d_timer_mutex_ns64_destroy(&guarded_large);

    return true;
}

/*
d_tests_timer_ref_amounts
  64-bit amounts and readings on a 32-bit timer.
  Tests the following:
  - an amount past a us32 timer's range moves it to its maximum and reports
    the cut, on the plain and guarded kinds, and to its half range on the
    atomic one
  - a 64-bit reading is taken modulo 2^32 by a us32 timer
*/
bool
d_tests_timer_ref_amounts(void)
{
    struct dj_timer_us32        plain = { 0 };
    struct dj_timer_atomic_us32 shared;
    struct dj_timer_mutex_us32  guarded;
    const uint64_t              big   = (uint64_t)1 << 40;

    d_timer_atomic_us32_init(&shared);
    D_TEST_REQUIRE(d_timer_mutex_us32_init(&guarded));

    D_TEST_REQUIRE(!d_timer_ref_add(d_timer_us32_ref(&plain),
                                    big));
    D_TEST_REQUIRE(d_timer_us32_elapsed(&plain) == UINT32_MAX);
    D_TEST_REQUIRE(!d_timer_ref_add(d_timer_mutex_us32_ref(&guarded),
                                    big));
    D_TEST_REQUIRE(d_timer_mutex_us32_elapsed(&guarded) == UINT32_MAX);
    D_TEST_REQUIRE(!d_timer_ref_add(d_timer_atomic_us32_ref(&shared),
                                    big));
    D_TEST_REQUIRE(d_timer_atomic_us32_elapsed(&shared) ==
                   D_TIMER_ATOMIC_US32_MAX);
    D_TEST_REQUIRE(!d_timer_ref_sub(d_timer_us32_ref(&plain),
                                    big));
    D_TEST_REQUIRE(d_timer_us32_elapsed(&plain) == 0u);

    D_TEST_REQUIRE(d_timer_ref_start_at(d_timer_us32_ref(&plain),
                                        big + 10u));
    D_TEST_REQUIRE(d_timer_ref_elapsed_at(d_timer_us32_ref(&plain),
                                          25u) == 15u);

    d_timer_mutex_us32_destroy(&guarded);

    return true;
}

/*
d_tests_timer_ref_clock
  The clock and the tick.
  Tests the following:
  - a us32 reference reads d_clock_us and an ns64 one d_clock_ns, each read
    either side of it
  - the tick is 1000 ns for us32 and 1 ns for ns64
  - start and stop through a reference read that clock
*/
bool
d_tests_timer_ref_clock(void)
{
    struct dj_timer_us32 small = { 0 };
    struct dj_timer_ns64 large = { 0 };
    uint64_t             before;
    uint64_t             reading;
    uint64_t             after;

    before  = d_clock_us();
    reading = d_timer_ref_clock(d_timer_us32_ref(&small));
    after   = d_clock_us();
    D_TEST_REQUIRE( (reading >= before) &&
                    (reading <= after) );

    before  = d_clock_ns();
    reading = d_timer_ref_clock(d_timer_ns64_ref(&large));
    after   = d_clock_ns();
    D_TEST_REQUIRE( (reading >= before) &&
                    (reading <= after) );

    D_TEST_REQUIRE(d_timer_ref_tick_ns(d_timer_us32_ref(&small)) == 1000u);
    D_TEST_REQUIRE(d_timer_ref_tick_ns(d_timer_ns64_ref(&large)) == 1u);

    D_TEST_REQUIRE(d_timer_ref_start(d_timer_ns64_ref(&large)));
    D_TEST_REQUIRE(d_timer_ref_running(d_timer_ns64_ref(&large)));
    D_TEST_REQUIRE(d_timer_ref_stop(d_timer_ns64_ref(&large)));
    D_TEST_REQUIRE(d_timer_ref_elapsed(d_timer_ns64_ref(&large)) <
                   60000000000ull);

    return true;
}

/*
d_tests_timer_ref_none
  No timer.
  Tests the following:
  - D_TIMER_REF_NONE, a reference to NULL, and one whose width is neither
    us32's nor ns64's are not valid
  - on any of them every operation fails, reset does nothing, the times are
    0 and the tick is 0
*/
bool
d_tests_timer_ref_none(void)
{
    struct dj_timer_ref  none  = D_TIMER_REF_NONE;
    struct dj_timer_ref  odd;
    struct dj_timer_us32 timer = { 0 };

    odd      = d_timer_us32_ref(&timer);
    odd.type = (unsigned char)D_COUNTER_U16;

    D_TEST_REQUIRE(!d_timer_ref_is_valid(none));
    D_TEST_REQUIRE(!d_timer_ref_is_valid(d_timer_us32_ref(NULL)));
    D_TEST_REQUIRE(!d_timer_ref_is_valid(odd));

    D_TEST_REQUIRE(!d_timer_ref_start(none));
    D_TEST_REQUIRE(!d_timer_ref_start_at(odd,
                                         1u));
    D_TEST_REQUIRE(!d_timer_ref_stop(none));
    D_TEST_REQUIRE(!d_timer_ref_add(odd,
                                    1u));
    D_TEST_REQUIRE(!d_timer_ref_sub(none,
                                    1u));
    D_TEST_REQUIRE(!d_timer_ref_running(odd));
    d_timer_ref_reset(none);
    D_TEST_REQUIRE(d_timer_ref_elapsed(none) == 0u);
    D_TEST_REQUIRE(d_timer_ref_elapsed_at(odd,
                                          9u) == 0u);
    D_TEST_REQUIRE(d_timer_ref_tick_ns(none) == 0u);
    D_TEST_REQUIRE(!d_timer_us32_running(&timer));

    return true;
}
