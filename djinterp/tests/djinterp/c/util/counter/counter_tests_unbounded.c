/*******************************************************************************
* djinterp [utility]                                   counter_tests_unbounded.c
*
* The counter suite, block "unbounded": counter.h's unbounded counters, each
* test once per type.
*
*
* path:      /tests/djinterp/c/util/counter/counter_tests_unbounded.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.11.24
*******************************************************************************/

#include "./counter_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE
#include "../../../../../inc/djinterp/c/util/counter/counter.h"     // d_counter_ref_is_valid
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t, INT64_MAX


// D_INTERNAL_TESTS_UMAX
//   macro: the unsigned type's maximum, the largest amount.
#define D_INTERNAL_TESTS_UMAX(U)  ((U)~(U)0)

// D_INTERNAL_TESTS_INIT
//   macro: makes d_tests_counter_unbounded_init_<t>, the test of
// d_tests_counter_unbounded_init for one type.
#define D_INTERNAL_TESTS_INIT(SFX, T, U, TYPE, CLASS, MIN, MAX)               \
static                                                                        \
bool                                                                          \
d_tests_counter_unbounded_init_##SFX(void)                                    \
{                                                                             \
    struct dj_counter_##SFX counter;                                          \
                                                                              \
    d_counter_##SFX##_init(&counter,                                          \
                           (T)5);                                             \
    D_TEST_REQUIRE(counter.initial == (T)5);                                  \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&counter) == (T)5);                \
                                                                              \
    d_counter_##SFX##_init(&counter,                                          \
                           (T)(MIN));                                         \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&counter) == (T)(MIN));            \
    d_counter_##SFX##_init(&counter,                                          \
                           (T)(MAX));                                         \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&counter) == (T)(MAX));            \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_sub(&counter,                            \
                                         D_INTERNAL_TESTS_UMAX(U)));          \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&counter) == (T)(MIN));            \
    d_counter_##SFX##_reset(&counter);                                        \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&counter) == (T)(MAX));            \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_INIT)

/*
d_tests_counter_unbounded_init
  init and reset.
  Tests the following:
  - init sets the start and the value, at either extreme too
  - reset returns the value to the start, whatever moved it
*/
bool
d_tests_counter_unbounded_init(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_unbounded_init_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_LIMITS
//   macro: makes d_tests_counter_unbounded_limits_<t>, the test of
// d_tests_counter_unbounded_limits for one type.
#define D_INTERNAL_TESTS_LIMITS(SFX, T, U, TYPE, CLASS, MIN, MAX)             \
static                                                                        \
bool                                                                          \
d_tests_counter_unbounded_limits_##SFX(void)                                  \
{                                                                             \
    struct dj_counter_##SFX counter;                                          \
                                                                              \
    d_counter_##SFX##_init(&counter,                                          \
                           (T)1);                                             \
    D_TEST_REQUIRE(d_counter_##SFX##_add(&counter,                            \
                                         (U)2));                              \
    D_TEST_REQUIRE(d_counter_##SFX##_add(&counter,                            \
                                         (U)0));                              \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&counter) == (T)3);                \
    D_TEST_REQUIRE(d_counter_##SFX##_sub(&counter,                            \
                                         (U)1));                              \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&counter) == (T)2);                \
                                                                              \
    d_counter_##SFX##_init(&counter,                                          \
                           (T)((MAX) - 2));                                   \
    D_TEST_REQUIRE(!d_counter_##SFX##_at_max(&counter));                      \
    D_TEST_REQUIRE(!d_counter_##SFX##_add(&counter,                           \
                                          (U)3));                             \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&counter) == (T)(MAX));            \
    D_TEST_REQUIRE(d_counter_##SFX##_at_max(&counter));                       \
    D_TEST_REQUIRE(!d_counter_##SFX##_add(&counter,                           \
                                          (U)1));                             \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&counter) == (T)(MAX));            \
                                                                              \
    d_counter_##SFX##_init(&counter,                                          \
                           (T)((MIN) + 2));                                   \
    D_TEST_REQUIRE(!d_counter_##SFX##_at_min(&counter));                      \
    D_TEST_REQUIRE(!d_counter_##SFX##_sub(&counter,                           \
                                          (U)3));                             \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&counter) == (T)(MIN));            \
    D_TEST_REQUIRE(d_counter_##SFX##_at_min(&counter));                       \
    D_TEST_REQUIRE(!d_counter_##SFX##_sub(&counter,                           \
                                          (U)1));                             \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_add(&counter,                            \
                                         D_INTERNAL_TESTS_UMAX(U)));          \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&counter) == (T)(MAX));            \
    D_TEST_REQUIRE(d_counter_##SFX##_sub(&counter,                            \
                                         D_INTERNAL_TESTS_UMAX(U)));          \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&counter) == (T)(MIN));            \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_LIMITS)

/*
d_tests_counter_unbounded_limits
  Saturation.
  Tests the following:
  - an add that fits applies whole, a zero add too
  - an add past the maximum stops on it, reports the cut, and at_max is true
  - a sub past the minimum stops on it, reports the cut, and at_min is true
  - the whole range, MIN to MAX, is one add of the unsigned maximum, and back
  - a step from a limit toward it moves nothing and fails
*/
bool
d_tests_counter_unbounded_limits(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_unbounded_limits_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_DELTA
//   macro: makes d_tests_counter_unbounded_delta_<t>, the test of
// d_tests_counter_unbounded_delta for one type.
#define D_INTERNAL_TESTS_DELTA(SFX, T, U, TYPE, CLASS, MIN, MAX)              \
static                                                                        \
bool                                                                          \
d_tests_counter_unbounded_delta_##SFX(void)                                   \
{                                                                             \
    struct dj_counter_##SFX counter;                                          \
    const uint64_t          span = (uint64_t)D_INTERNAL_TESTS_UMAX(U);        \
                                                                              \
    d_counter_##SFX##_init(&counter,                                          \
                           (T)10);                                            \
    D_TEST_REQUIRE(d_counter_##SFX##_add(&counter,                            \
                                         (U)7));                              \
    D_TEST_REQUIRE(d_counter_##SFX##_delta(&counter) == 7);                   \
    D_TEST_REQUIRE(d_counter_##SFX##_sub(&counter,                            \
                                         (U)9));                              \
    D_TEST_REQUIRE(d_counter_##SFX##_delta(&counter) == -2);                  \
                                                                              \
    d_counter_##SFX##_init(&counter,                                          \
                           (T)(MIN));                                         \
    (void)d_counter_##SFX##_add(&counter,                                     \
                                D_INTERNAL_TESTS_UMAX(U));                    \
    D_TEST_REQUIRE(d_counter_##SFX##_delta(&counter)                          \
                   == ( (span > (uint64_t)INT64_MAX) ? INT64_MAX              \
                                                     : (int64_t)span ));      \
                                                                              \
    d_counter_##SFX##_init(&counter,                                          \
                           (T)(MAX));                                         \
    (void)d_counter_##SFX##_sub(&counter,                                     \
                                D_INTERNAL_TESTS_UMAX(U));                    \
    D_TEST_REQUIRE(d_counter_##SFX##_delta(&counter)                          \
                   == ( (span > (uint64_t)INT64_MAX) ? INT64_MIN              \
                                                     : -(int64_t)span ));     \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_DELTA)

/*
d_tests_counter_unbounded_delta
  The movement since the start.
  Tests the following:
  - delta is value - initial, either sign
  - across the whole range it is the unsigned maximum where int64_t holds
    that, and INT64_MAX (or INT64_MIN, going down) where it does not
*/
bool
d_tests_counter_unbounded_delta(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_unbounded_delta_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_COMPARE
//   macro: makes d_tests_counter_unbounded_compare_<t>, the test of
// d_tests_counter_unbounded_compare for one type.
#define D_INTERNAL_TESTS_COMPARE(SFX, T, U, TYPE, CLASS, MIN, MAX)            \
static                                                                        \
bool                                                                          \
d_tests_counter_unbounded_compare_##SFX(void)                                 \
{                                                                             \
    struct dj_counter_##SFX low;                                              \
    struct dj_counter_##SFX high;                                             \
                                                                              \
    d_counter_##SFX##_init(&low,                                              \
                           (T)(MIN));                                         \
    d_counter_##SFX##_init(&high,                                             \
                           (T)(MAX));                                         \
    D_TEST_REQUIRE(d_counter_##SFX##_compare(&low,                            \
                                             &high) == -1);                   \
    D_TEST_REQUIRE(d_counter_##SFX##_compare(&high,                           \
                                             &low) == 1);                     \
    D_TEST_REQUIRE(d_counter_##SFX##_compare(&high,                           \
                                             &high) == 0);                    \
                                                                              \
    d_counter_##SFX##_init(&low,                                              \
                           (T)3);                                             \
    d_counter_##SFX##_init(&high,                                             \
                           (T)1);                                             \
    D_TEST_REQUIRE(d_counter_##SFX##_add(&high,                               \
                                         (U)2));                              \
    D_TEST_REQUIRE(d_counter_##SFX##_compare(&low,                            \
                                             &high) == 0);                    \
                                                                              \
    d_counter_##SFX##_init(&low,                                              \
                           (T)0);                                             \
    D_TEST_REQUIRE(d_counter_##SFX##_compare(&low,                            \
                                             NULL) == 0);                     \
    D_TEST_REQUIRE(d_counter_##SFX##_compare(NULL,                            \
                                             &high) == -1);                   \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_COMPARE)

/*
d_tests_counter_unbounded_compare
  Ordering.
  Tests the following:
  - MIN before MAX, equal values equal, by value and not by start
  - NULL compares as a counter at 0
*/
bool
d_tests_counter_unbounded_compare(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_unbounded_compare_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_MERGE
//   macro: makes d_tests_counter_unbounded_merge_<t>, the test of
// d_tests_counter_unbounded_merge for one type.
#define D_INTERNAL_TESTS_MERGE(SFX, T, U, TYPE, CLASS, MIN, MAX)              \
static                                                                        \
bool                                                                          \
d_tests_counter_unbounded_merge_##SFX(void)                                   \
{                                                                             \
    struct dj_counter_##SFX           total;                                  \
    struct dj_counter_##SFX           part;                                   \
    struct dj_counter_##SFX##_bounded held;                                   \
                                                                              \
    d_counter_##SFX##_init(&total,                                            \
                           (T)1);                                             \
    d_counter_##SFX##_init(&part,                                             \
                           (T)3);                                             \
    D_TEST_REQUIRE(d_counter_##SFX##_add(&part,                               \
                                         (U)4));                              \
    D_TEST_REQUIRE(d_counter_##SFX##_merge(&total,                            \
                                           &part));                           \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&total) == (T)5);                  \
                                                                              \
    d_counter_##SFX##_init(&part,                                             \
                           (T)7);                                             \
    D_TEST_REQUIRE(d_counter_##SFX##_sub(&part,                               \
                                         (U)2));                              \
    D_TEST_REQUIRE(d_counter_##SFX##_merge(&total,                            \
                                           &part));                           \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&total) == (T)3);                  \
                                                                              \
    d_counter_##SFX##_init(&part,                                             \
                           (T)2);                                             \
    D_TEST_REQUIRE(d_counter_##SFX##_add(&part,                               \
                                         (U)3));                              \
    D_TEST_REQUIRE(d_counter_##SFX##_merge(&part,                             \
                                           &part));                           \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&part) == (T)8);                   \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_init(&held,                      \
                                                  (T)5,                       \
                                                  (T)0,                       \
                                                  (T)9));                     \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_add(&held,                       \
                                                 (U)2));                      \
    D_TEST_REQUIRE(d_counter_##SFX##_merge_bounded(&total,                    \
                                                   &held));                   \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&total) == (T)5);                  \
                                                                              \
    d_counter_##SFX##_init(&total,                                            \
                           (T)((MAX) - 1));                                   \
    D_TEST_REQUIRE(!d_counter_##SFX##_merge(&total,                           \
                                            &part));                          \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&total) == (T)(MAX));              \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_MERGE)

/*
d_tests_counter_unbounded_merge
  Merging.
  Tests the following:
  - a merge adds the source's movement since its start, either sign, and
    not its value
  - a counter merged into itself adds its movement once
  - merge_bounded does the same from a bounded source
  - a merge past a limit stops on it and reports the cut
*/
bool
d_tests_counter_unbounded_merge(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_unbounded_merge_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_NULL
//   macro: makes d_tests_counter_unbounded_null_<t>, the test of
// d_tests_counter_unbounded_null for one type.
#define D_INTERNAL_TESTS_NULL(SFX, T, U, TYPE, CLASS, MIN, MAX)               \
static                                                                        \
bool                                                                          \
d_tests_counter_unbounded_null_##SFX(void)                                    \
{                                                                             \
    struct dj_counter_##SFX counter;                                          \
                                                                              \
    d_counter_##SFX##_init(&counter,                                          \
                           (T)1);                                             \
    d_counter_##SFX##_init(NULL,                                              \
                           (T)1);                                             \
    d_counter_##SFX##_reset(NULL);                                            \
                                                                              \
    D_TEST_REQUIRE(!d_counter_##SFX##_add(NULL,                               \
                                          (U)1));                             \
    D_TEST_REQUIRE(!d_counter_##SFX##_sub(NULL,                               \
                                          (U)1));                             \
    D_TEST_REQUIRE(!d_counter_##SFX##_merge(NULL,                             \
                                            &counter));                       \
    D_TEST_REQUIRE(!d_counter_##SFX##_merge(&counter,                         \
                                            NULL));                           \
    D_TEST_REQUIRE(!d_counter_##SFX##_merge_bounded(&counter,                 \
                                                    NULL));                   \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&counter) == (T)1);                \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_value(NULL) == (T)0);                    \
    D_TEST_REQUIRE(d_counter_##SFX##_delta(NULL) == 0);                       \
    D_TEST_REQUIRE(d_counter_##SFX##_at_min(NULL) == ((MIN) == 0));           \
    D_TEST_REQUIRE(!d_counter_##SFX##_at_max(NULL));                          \
    D_TEST_REQUIRE(!d_counter_ref_is_valid(d_counter_##SFX##_ref(NULL)));     \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_NULL)

/*
d_tests_counter_unbounded_null
  NULL everywhere.
  Tests the following:
  - init and reset ignore NULL
  - add, sub and both merges fail, with NULL on either side
  - value and delta answer 0; at_min and at_max answer as a counter at 0
  - _ref of NULL is no counter
*/
bool
d_tests_counter_unbounded_null(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_unbounded_null_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}
