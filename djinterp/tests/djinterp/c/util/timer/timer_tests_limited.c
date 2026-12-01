/*******************************************************************************
* djinterp [c][utility]                                    timer_tests_limited.c
*
* The timer suite, block "limited": timer.h's limited timers, each test once
* per width, with the tests' own readings.
*
*
* path:      /tests/djinterp/c/util/timer/timer_tests_limited.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.11.24
*******************************************************************************/

#include "./timer_tests.h"  // corresponding header

// std
#include <string.h>  // memset


/*
d_tests_timer_limited_zero
  The zero-filled limited timer.
  Tests the following:
  - its limit is the width's maximum, so it is not expired at zero
  - a limit of zero, given to init, is met at once
*/

#define D_INTERNAL_TESTS_ZERO(SFX, U, TYPE, CLASS, CLOCK, MAX)                \
static bool                                                                   \
d_tests_timer_limited_zero_##SFX(void)                                        \
{                                                                             \
    struct dj_timer_##SFX##_limited timer;                                    \
                                                                              \
    memset(&timer, 0, sizeof(timer));                                         \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_limit(&timer) == (U)(MAX));        \
    D_TEST_REQUIRE(!d_timer_##SFX##_limited_expired(&timer));                 \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_remaining(&timer) == (U)(MAX));    \
                                                                              \
    d_timer_##SFX##_limited_init(&timer, (U)0);                               \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_expired(&timer));                  \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_remaining(&timer) == 0u);          \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_TYPES(D_INTERNAL_TESTS_ZERO)

bool
d_tests_timer_limited_zero(void)
{
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MAX)                      \
    D_TEST_REQUIRE(d_tests_timer_limited_zero_##SFX());

    D_TESTS_TIMER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

/*
d_tests_timer_limited_expiry
  The limit.
  Tests the following:
  - init stops the timer at zero with the limit given
  - remaining falls as time passes, open interval included, and expired
    turns true when the time reaches the limit, not before
  - time goes on past the limit: it is not a bound
*/

#define D_INTERNAL_TESTS_EXPIRY(SFX, U, TYPE, CLASS, CLOCK, MAX)              \
static bool                                                                   \
d_tests_timer_limited_expiry_##SFX(void)                                      \
{                                                                             \
    struct dj_timer_##SFX##_limited timer;                                    \
                                                                              \
    d_timer_##SFX##_limited_init(&timer, (U)100);                             \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_limit(&timer) == 100u);            \
    D_TEST_REQUIRE(!d_timer_##SFX##_running(&timer.base));                    \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed(&timer.base) == 0u);               \
                                                                              \
    D_TEST_REQUIRE(d_timer_##SFX##_start_at(&timer.base, (U)1000));           \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_remaining_at(&timer, (U)1030)      \
                   == 70u);                                                   \
    D_TEST_REQUIRE(!d_timer_##SFX##_limited_expired_at(&timer, (U)1099));     \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_expired_at(&timer, (U)1100));      \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_remaining_at(&timer, (U)1100)      \
                   == 0u);                                                    \
                                                                              \
    D_TEST_REQUIRE(d_timer_##SFX##_stop_at(&timer.base, (U)1250));            \
    D_TEST_REQUIRE(d_timer_##SFX##_elapsed(&timer.base) == 250u);             \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_expired(&timer));                  \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_remaining(&timer) == 0u);          \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_TYPES(D_INTERNAL_TESTS_EXPIRY)

bool
d_tests_timer_limited_expiry(void)
{
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MAX)                      \
    D_TEST_REQUIRE(d_tests_timer_limited_expiry_##SFX());

    D_TESTS_TIMER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

/*
d_tests_timer_limited_base
  The base.
  Tests the following:
  - add, sub and reset on the base count toward and away from the limit
  - the limited timer's reference is its base's, on the plain table
*/

#define D_INTERNAL_TESTS_BASE(SFX, U, TYPE, CLASS, CLOCK, MAX)                \
static bool                                                                   \
d_tests_timer_limited_base_##SFX(void)                                        \
{                                                                             \
    struct dj_timer_##SFX##_limited timer;                                    \
    struct dj_timer_ref             ref;                                      \
                                                                              \
    d_timer_##SFX##_limited_init(&timer, (U)10);                              \
    D_TEST_REQUIRE(d_timer_##SFX##_add(&timer.base, (U)10));                  \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_expired(&timer));                  \
    D_TEST_REQUIRE(d_timer_##SFX##_sub(&timer.base, (U)4));                   \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_remaining(&timer) == 4u);          \
    d_timer_##SFX##_reset(&timer.base);                                       \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_remaining(&timer) == 10u);         \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_limit(&timer) == 10u);             \
                                                                              \
    ref = d_timer_##SFX##_limited_ref(&timer);                                \
    D_TEST_REQUIRE( (ref.ops == &d_timer_plain_ops) &&                        \
                    (ref.timer == &timer.base) &&                             \
                    (ref.type == (unsigned char)TYPE) );                      \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_TYPES(D_INTERNAL_TESTS_BASE)

bool
d_tests_timer_limited_base(void)
{
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MAX)                      \
    D_TEST_REQUIRE(d_tests_timer_limited_base_##SFX());

    D_TESTS_TIMER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

/*
d_tests_timer_limited_null
  NULL.
  Tests the following:
  - init ignores NULL
  - the limit of NULL is the width's maximum; it is never expired and has
    nothing remaining beyond that maximum
  - its reference is no timer
*/

#define D_INTERNAL_TESTS_NULL(SFX, U, TYPE, CLASS, CLOCK, MAX)                \
static bool                                                                   \
d_tests_timer_limited_null_##SFX(void)                                        \
{                                                                             \
    d_timer_##SFX##_limited_init(NULL, (U)5);                                 \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_limit(NULL) == (U)(MAX));          \
    D_TEST_REQUIRE(!d_timer_##SFX##_limited_expired(NULL));                   \
    D_TEST_REQUIRE(!d_timer_##SFX##_limited_expired_at(NULL, (U)9));          \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_remaining(NULL) == (U)(MAX));      \
    D_TEST_REQUIRE(d_timer_##SFX##_limited_remaining_at(NULL, (U)9)           \
                   == (U)(MAX));                                              \
    D_TEST_REQUIRE(!d_timer_ref_is_valid(d_timer_##SFX##_limited_ref(NULL))); \
                                                                              \
    return true;                                                              \
}

D_TESTS_TIMER_TYPES(D_INTERNAL_TESTS_NULL)

bool
d_tests_timer_limited_null(void)
{
#define D_INTERNAL_CALL(SFX, U, TYPE, CLASS, CLOCK, MAX)                      \
    D_TEST_REQUIRE(d_tests_timer_limited_null_##SFX());

    D_TESTS_TIMER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}
