/*******************************************************************************
* djinterp [c][utility]                                  counter_tests_bounded.c
*
* The counter suite, block "bounded": counter.h's bounded counters, each test
* once per type.
*
*
* path:      /tests/djinterp/c/util/counter/counter_tests_bounded.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.11.24
*******************************************************************************/

#include "./counter_tests.h"  // corresponding header

// std
#include <string.h>  // memset
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE
#include "../../../../../inc/djinterp/c/util/counter/counter.h"     // d_counter_ref_is_valid


// D_INTERNAL_TESTS_UMAX
//   macro: the unsigned type's maximum, the largest amount.
#define D_INTERNAL_TESTS_UMAX(U)  ((U)~(U)0)

// D_INTERNAL_TESTS_ZERO
//   macro: makes d_tests_counter_bounded_zero_<t>, the test of
// d_tests_counter_bounded_zero for one type.
#define D_INTERNAL_TESTS_ZERO(SFX, T, U, TYPE, CLASS, MIN, MAX)               \
static                                                                        \
bool                                                                          \
d_tests_counter_bounded_zero_##SFX(void)                                      \
{                                                                             \
    struct dj_counter_##SFX##_bounded counter;                                \
                                                                              \
    memset(&counter,                                                          \
           0,                                                                 \
           sizeof(counter));                                                  \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_lower(&counter) == (T)(MIN));    \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_upper(&counter) == (T)(MAX));    \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&counter) == (T)0);        \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_add(&counter,                    \
                                                 D_INTERNAL_TESTS_UMAX(U))    \
                   == ((MIN) == 0));                                          \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&counter) == (T)(MAX));    \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_at_max(&counter));               \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_sub(&counter,                    \
                                                 D_INTERNAL_TESTS_UMAX(U)));  \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&counter) == (T)(MIN));    \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_at_min(&counter));               \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_ZERO)

/*
d_tests_counter_bounded_zero
  The zero-filled bounded counter.
  Tests the following:
  - its bounds are the type's limits, and it is at 0
  - it moves to either limit and stops there
*/
bool
d_tests_counter_bounded_zero(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_bounded_zero_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_INIT
//   macro: makes d_tests_counter_bounded_init_<t>, the test of
// d_tests_counter_bounded_init for one type.
#define D_INTERNAL_TESTS_INIT(SFX, T, U, TYPE, CLASS, MIN, MAX)               \
static                                                                        \
bool                                                                          \
d_tests_counter_bounded_init_##SFX(void)                                      \
{                                                                             \
    struct dj_counter_##SFX##_bounded counter;                                \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_init(&counter,                   \
                                                  (T)5,                       \
                                                  (T)2,                       \
                                                  (T)9));                     \
    D_TEST_REQUIRE(counter.initial == (T)5);                                  \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&counter) == (T)5);        \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_lower(&counter) == (T)2);        \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_upper(&counter) == (T)9);        \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_init(&counter,                   \
                                                  (T)4,                       \
                                                  (T)4,                       \
                                                  (T)4));                     \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_at_min(&counter));               \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_at_max(&counter));               \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_init(&counter,                   \
                                                  (T)(MAX),                   \
                                                  (T)(MIN),                   \
                                                  (T)(MAX)));                 \
    D_TEST_REQUIRE(counter.lower_gap == 0);                                   \
    D_TEST_REQUIRE(counter.upper_gap == 0);                                   \
                                                                              \
    D_TEST_REQUIRE(!d_counter_##SFX##_bounded_init(&counter,                  \
                                                   (T)5,                      \
                                                   (T)9,                      \
                                                   (T)2));                    \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&counter) == (T)0);        \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_lower(&counter) == (T)(MIN));    \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_upper(&counter) == (T)(MAX));    \
                                                                              \
    D_TEST_REQUIRE(!d_counter_##SFX##_bounded_init(&counter,                  \
                                                   (T)1,                      \
                                                   (T)2,                      \
                                                   (T)9));                    \
    D_TEST_REQUIRE(!d_counter_##SFX##_bounded_init(&counter,                  \
                                                   (T)10,                     \
                                                   (T)2,                      \
                                                   (T)9));                    \
    D_TEST_REQUIRE(counter.initial == (T)0);                                  \
    D_TEST_REQUIRE(!d_counter_##SFX##_bounded_init(NULL,                      \
                                                   (T)5,                      \
                                                   (T)2,                      \
                                                   (T)9));                    \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_INIT)

/*
d_tests_counter_bounded_init
  init.
  Tests the following:
  - init keeps the start and the range, and gives them back
  - a range of one value, and the type's whole range, are kept
  - an empty range, or a start outside the range, is refused, and leaves
    the counter zero-filled: at 0 over the type's whole range
  - NULL is refused
*/
bool
d_tests_counter_bounded_init(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_bounded_init_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_STEPS
//   macro: makes d_tests_counter_bounded_steps_<t>, the test of
// d_tests_counter_bounded_steps for one type.
#define D_INTERNAL_TESTS_STEPS(SFX, T, U, TYPE, CLASS, MIN, MAX)              \
static                                                                        \
bool                                                                          \
d_tests_counter_bounded_steps_##SFX(void)                                     \
{                                                                             \
    struct dj_counter_##SFX##_bounded counter;                                \
    struct dj_counter_##SFX##_bounded other;                                  \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_init(&counter,                   \
                                                  (T)5,                       \
                                                  (T)2,                       \
                                                  (T)9));                     \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_add(&counter,                    \
                                                 (U)3));                      \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&counter) == (T)8);        \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_delta(&counter) == 3);           \
                                                                              \
    D_TEST_REQUIRE(!d_counter_##SFX##_bounded_add(&counter,                   \
                                                  (U)2));                     \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&counter) == (T)9);        \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_at_max(&counter));               \
    D_TEST_REQUIRE(!d_counter_##SFX##_bounded_at_min(&counter));              \
                                                                              \
    D_TEST_REQUIRE(!d_counter_##SFX##_bounded_sub(&counter,                   \
                                                  D_INTERNAL_TESTS_UMAX(U))); \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&counter) == (T)2);        \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_at_min(&counter));               \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_delta(&counter) == -3);          \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_init(&other,                     \
                                                  (T)2,                       \
                                                  (T)0,                       \
                                                  (T)50));                    \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_compare(&counter,                \
                                                     &other)                  \
                   == 0);                                                     \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_add(&other,                      \
                                                 (U)40));                     \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_compare(&counter,                \
                                                     &other)                  \
                   == -1);                                                    \
                                                                              \
    d_counter_##SFX##_bounded_reset(&counter);                                \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&counter) == (T)5);        \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_upper(&counter) == (T)9);        \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_STEPS)

/*
d_tests_counter_bounded_steps
  Steps within the range.
  Tests the following:
  - add and sub within the range apply whole
  - past either bound they stop on it, report the cut, and at_max or at_min
    turns true
  - delta and compare are the value's; reset returns to the start
*/
bool
d_tests_counter_bounded_steps(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_bounded_steps_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_OUTSIDE
//   macro: makes d_tests_counter_bounded_outside_<t>, the test of
// d_tests_counter_bounded_outside for one type.
#define D_INTERNAL_TESTS_OUTSIDE(SFX, T, U, TYPE, CLASS, MIN, MAX)            \
static                                                                        \
bool                                                                          \
d_tests_counter_bounded_outside_##SFX(void)                                   \
{                                                                             \
    struct dj_counter_##SFX##_bounded counter;                                \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_init(&counter,                   \
                                                  (T)5,                       \
                                                  (T)2,                       \
                                                  (T)9));                     \
                                                                              \
    counter.value = (T)1;                                                     \
    D_TEST_REQUIRE(!d_counter_##SFX##_bounded_add(&counter,                   \
                                                  (U)1));                     \
    D_TEST_REQUIRE(!d_counter_##SFX##_bounded_sub(&counter,                   \
                                                  (U)1));                     \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&counter) == (T)1);        \
                                                                              \
    counter.value = (T)10;                                                    \
    D_TEST_REQUIRE(!d_counter_##SFX##_bounded_sub(&counter,                   \
                                                  (U)1));                     \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&counter) == (T)10);       \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_OUTSIDE)

/*
d_tests_counter_bounded_outside
  A value outside the range.
  Tests the following:
  - a value written by hand below the lower bound or above the upper one
    does not move on add or sub, and the step fails
*/
bool
d_tests_counter_bounded_outside(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_bounded_outside_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_MERGE
//   macro: makes d_tests_counter_bounded_merge_<t>, the test of
// d_tests_counter_bounded_merge for one type.
#define D_INTERNAL_TESTS_MERGE(SFX, T, U, TYPE, CLASS, MIN, MAX)              \
static                                                                        \
bool                                                                          \
d_tests_counter_bounded_merge_##SFX(void)                                     \
{                                                                             \
    struct dj_counter_##SFX##_bounded total;                                  \
    struct dj_counter_##SFX##_bounded part;                                   \
    struct dj_counter_##SFX           loose;                                  \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_init(&total,                     \
                                                  (T)5,                       \
                                                  (T)0,                       \
                                                  (T)20));                    \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_init(&part,                      \
                                                  (T)50,                      \
                                                  (T)40,                      \
                                                  (T)60));                    \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_add(&part,                       \
                                                 (U)4));                      \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_merge(&total,                    \
                                                   &part));                   \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&total) == (T)9);          \
                                                                              \
    d_counter_##SFX##_init(&loose,                                            \
                           (T)3);                                             \
    D_TEST_REQUIRE(d_counter_##SFX##_sub(&loose,                              \
                                         (U)3));                              \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_merge_unbounded(&total,          \
                                                             &loose));        \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&total) == (T)6);          \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_add(&loose,                              \
                                         (U)30));                             \
    D_TEST_REQUIRE(!d_counter_##SFX##_bounded_merge_unbounded(&total,         \
                                                              &loose));       \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&total) == (T)20);         \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_init(&total,                     \
                                                  (T)5,                       \
                                                  (T)0,                       \
                                                  (T)20));                    \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_add(&total,                      \
                                                 (U)3));                      \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_merge(&total,                    \
                                                   &total));                  \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&total) == (T)11);         \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_MERGE)

/*
d_tests_counter_bounded_merge
  Merging into a bounded counter.
  Tests the following:
  - merge adds a bounded source's movement; merge_unbounded an unbounded one's
  - a movement that would leave the range stops on the bound and fails
  - a counter merged into itself adds its movement once
*/
bool
d_tests_counter_bounded_merge(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_bounded_merge_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_NULL
//   macro: makes d_tests_counter_bounded_null_<t>, the test of
// d_tests_counter_bounded_null for one type.
#define D_INTERNAL_TESTS_NULL(SFX, T, U, TYPE, CLASS, MIN, MAX)               \
static                                                                        \
bool                                                                          \
d_tests_counter_bounded_null_##SFX(void)                                      \
{                                                                             \
    struct dj_counter_##SFX##_bounded counter;                                \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_init(&counter,                   \
                                                  (T)5,                       \
                                                  (T)2,                       \
                                                  (T)9));                     \
    d_counter_##SFX##_bounded_reset(NULL);                                    \
                                                                              \
    D_TEST_REQUIRE(!d_counter_##SFX##_bounded_add(NULL,                       \
                                                  (U)1));                     \
    D_TEST_REQUIRE(!d_counter_##SFX##_bounded_sub(NULL,                       \
                                                  (U)1));                     \
    D_TEST_REQUIRE(!d_counter_##SFX##_bounded_merge(NULL,                     \
                                                    &counter));               \
    D_TEST_REQUIRE(!d_counter_##SFX##_bounded_merge(&counter,                 \
                                                    NULL));                   \
    D_TEST_REQUIRE(!d_counter_##SFX##_bounded_merge_unbounded(&counter,       \
                                                              NULL));         \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(NULL) == (T)0);            \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_delta(NULL) == 0);               \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_lower(NULL) == (T)(MIN));        \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_upper(NULL) == (T)(MAX));        \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_compare(NULL,                    \
                                                     NULL) == 0);             \
    D_TEST_REQUIRE(!d_counter_ref_is_valid(                                   \
                       d_counter_##SFX##_bounded_ref(NULL)));                 \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_NULL)

/*
d_tests_counter_bounded_null
  NULL everywhere.
  Tests the following:
  - init refuses NULL; reset ignores it
  - add, sub and both merges fail, with NULL on either side
  - queries answer as a zero-filled counter: 0, bounded by the type's limits
*/
bool
d_tests_counter_bounded_null(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_bounded_null_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}
