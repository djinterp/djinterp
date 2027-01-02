/*******************************************************************************
* djinterp [utility]                                         counter_tests_ref.c
*
* The counter suite, block "ref": counter.h's interface over any counter, on
* every type and kind.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/counter/counter_tests_ref.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.23
*******************************************************************************/

#include "./counter_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/util/counter/counter.h"  // dj_counter_ref
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE
#include "../../../../../inc/djinterp/c/util/counter/counter_mutex.h"  // dj_counter_mutex_ops
#include "../../../../../inc/djinterp/c/util/counter/counter_atomic.h"  // dj_counter_atomic_ops
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t,
                                                          // UINT64_MAX


// D_INTERNAL_TESTS_UMAX
//   macro: the unsigned type's maximum, the largest amount.
#define D_INTERNAL_TESTS_UMAX(U)  ((U)~(U)0)

// D_INTERNAL_TESTS_MAKE
//   macro: makes d_tests_counter_ref_make_<t>, the test of
// d_tests_counter_ref_make for one type.
#define D_INTERNAL_TESTS_MAKE(SFX, T, U, TYPE, CLASS, MIN, MAX)               \
static                                                                        \
bool                                                                          \
d_tests_counter_ref_make_##SFX(void)                                          \
{                                                                             \
    struct dj_counter_##SFX           plain = { 0 };                          \
    struct dj_counter_##SFX##_bounded held  = { 0 };                          \
                                                                              \
    struct dj_counter_mutex_##SFX guarded;  /* filled before it is read */    \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_init(&guarded,                     \
                                                (T)0));                       \
    /* filled before it is read */                                            \
    struct dj_counter_mutex_##SFX##_bounded guarded_held;                     \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_bounded_init(&guarded_held,        \
                                                        (T)0,                 \
                                                        (T)0,                 \
                                                        (T)9));               \
                                                                              \
    struct dj_counter_ref ref = d_counter_##SFX##_ref(&plain);                \
    D_TEST_REQUIRE( (ref.ops == &dj_counter_plain_ops)  &&                    \
                    (ref.counter == &plain)             &&                    \
                    (ref.type == (unsigned char)TYPE) );                      \
    ref = d_counter_##SFX##_bounded_ref(&held);                               \
    D_TEST_REQUIRE( (ref.ops == &dj_counter_bounded_ops)  &&                  \
                    (ref.counter == &held)                &&                  \
                    (ref.type == (unsigned char)TYPE) );                      \
    ref = d_counter_mutex_##SFX##_ref(&guarded);                              \
    D_TEST_REQUIRE( (ref.ops == &dj_counter_mutex_ops)  &&                    \
                    (ref.counter == &guarded)           &&                    \
                    (d_counter_ref_is_valid(ref)) );                          \
    ref = d_counter_mutex_##SFX##_bounded_ref(&guarded_held);                 \
    D_TEST_REQUIRE( (ref.ops == &dj_counter_mutex_bounded_ops) &&             \
                    (d_counter_ref_is_valid(ref)) );                          \
                                                                              \
    d_counter_mutex_##SFX##_destroy(&guarded);                                \
    d_counter_mutex_##SFX##_bounded_destroy(&guarded_held);                   \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_MAKE)

// D_INTERNAL_TESTS_MAKE_ATOMIC
//   macro: makes d_tests_counter_ref_make_atomic_<t>, the test of
// d_tests_counter_ref_make_atomic for one type.
#define D_INTERNAL_TESTS_MAKE_ATOMIC(SFX, T, U, TYPE, CLASS, MIN, MAX)        \
static                                                                        \
bool                                                                          \
d_tests_counter_ref_make_atomic_##SFX(void)                                   \
{                                                                             \
    struct dj_counter_atomic_##SFX shared;  /* filled before it is read */    \
    d_counter_atomic_##SFX##_init(&shared,                                    \
                                  (T)0);                                      \
    /* filled before it is read */                                            \
    struct dj_counter_atomic_##SFX##_bounded held;                            \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_bounded_init(&held,               \
                                                         (T)0,                \
                                                         (T)0,                \
                                                         (T)9));              \
                                                                              \
    struct dj_counter_ref ref = d_counter_atomic_##SFX##_ref(&shared);        \
    D_TEST_REQUIRE( (ref.ops == &dj_counter_atomic_ops)  &&                   \
                    (ref.counter == &shared)             &&                   \
                    (ref.type == (unsigned char)TYPE) );                      \
    ref = d_counter_atomic_##SFX##_bounded_ref(&held);                        \
    D_TEST_REQUIRE( (ref.ops == &dj_counter_atomic_bounded_ops) &&            \
                    (d_counter_ref_is_valid(ref)) );                          \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_ATOMIC_TYPES(D_INTERNAL_TESTS_MAKE_ATOMIC)

/*
d_tests_counter_ref_make
  The makers.
  Tests the following:
  - each kind's _ref, unbounded and bounded, carries its kind's table, the
    counter and the type
  - every reference made from a counter is valid
*/
bool
d_tests_counter_ref_make(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_ref_make_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_ref_make_atomic_##SFX());

    D_TESTS_COUNTER_ATOMIC_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

/**
 * @brief Runs one sequence through `_ref`, started at 10 with room to 100 or
 *        more, and checks each value.
 *
 * @param[in] _ref  the counter, of any kind, started at 10 with room to 100 or
 *                  more.
 * @return true if every value was as expected.
 */
static
bool
d_internal_tests_counter_ref_sequence(
    struct dj_counter_ref _ref
)
{
    D_TEST_REQUIRE(d_counter_ref_add(_ref,
                                     5u));
    D_TEST_REQUIRE(d_counter_ref_value_i64(_ref) == 15);
    D_TEST_REQUIRE(d_counter_ref_sub(_ref,
                                     7u));
    D_TEST_REQUIRE(d_counter_ref_value_i64(_ref) == 8);
    D_TEST_REQUIRE(d_counter_ref_step(_ref,
                                      12));
    D_TEST_REQUIRE(d_counter_ref_step(_ref,
                                      -2));
    D_TEST_REQUIRE(d_counter_ref_value_i64(_ref) == 18);
    D_TEST_REQUIRE(d_counter_ref_initial(_ref).magnitude == 10u);
    d_counter_ref_reset(_ref);
    D_TEST_REQUIRE(d_counter_ref_value_i64(_ref) == 10);

    return true;
}

/*
d_tests_counter_ref_operations
  One sequence, every kind.
  Tests the following:
  - add, sub, step either way and reset do through a reference what the
    kind's typed functions do, on six kinds of one type
  - a bounded kind stops at its bounds through a reference too
*/
bool
d_tests_counter_ref_operations(void)
{
    struct dj_counter_i16 plain;  // filled before it is read
    d_counter_i16_init(&plain,
                       10);
    struct dj_counter_i16_bounded held;  // filled before it is read
    D_TEST_REQUIRE(d_counter_i16_bounded_init(&held,
                                              10,
                                              0,
                                              100));
    struct dj_counter_atomic_i16 shared;  // filled before it is read
    d_counter_atomic_i16_init(&shared,
                              10);
    // filled before it is read
    struct dj_counter_atomic_i16_bounded shared_held;
    D_TEST_REQUIRE(d_counter_atomic_i16_bounded_init(&shared_held,
                                                     10,
                                                     0,
                                                     100));
    struct dj_counter_mutex_i16 guarded;  // filled before it is read
    D_TEST_REQUIRE(d_counter_mutex_i16_init(&guarded,
                                            10));
    // filled before it is read
    struct dj_counter_mutex_i16_bounded guarded_held;
    D_TEST_REQUIRE(d_counter_mutex_i16_bounded_init(&guarded_held,
                                                    10,
                                                    0,
                                                    100));

    D_TEST_REQUIRE(
        d_internal_tests_counter_ref_sequence(d_counter_i16_ref(&plain)));
    D_TEST_REQUIRE(d_internal_tests_counter_ref_sequence(
                       d_counter_i16_bounded_ref(&held)));
    D_TEST_REQUIRE(d_internal_tests_counter_ref_sequence(
                       d_counter_atomic_i16_ref(&shared)));
    D_TEST_REQUIRE(d_internal_tests_counter_ref_sequence(
                       d_counter_atomic_i16_bounded_ref(&shared_held)));
    D_TEST_REQUIRE(d_internal_tests_counter_ref_sequence(
                       d_counter_mutex_i16_ref(&guarded)));
    D_TEST_REQUIRE(d_internal_tests_counter_ref_sequence(
                       d_counter_mutex_i16_bounded_ref(&guarded_held)));

    // the bounds hold through a reference
    D_TEST_REQUIRE(!d_counter_ref_add(d_counter_i16_bounded_ref(&held),
                                      500u));
    D_TEST_REQUIRE(d_counter_i16_bounded_value(&held) == 100);
    D_TEST_REQUIRE(!d_counter_ref_step(
                        d_counter_atomic_i16_bounded_ref(&shared_held),
                        -50));
    D_TEST_REQUIRE(d_counter_atomic_i16_bounded_value(&shared_held) == 0);
    D_TEST_REQUIRE(!d_counter_ref_sub(
                        d_counter_mutex_i16_bounded_ref(&guarded_held),
                        11u));
    D_TEST_REQUIRE(d_counter_mutex_i16_bounded_value(&guarded_held) == 0);

    d_counter_mutex_i16_destroy(&guarded);
    d_counter_mutex_i16_bounded_destroy(&guarded_held);

    return true;
}

// D_INTERNAL_TESTS_AMOUNTS
//   macro: makes d_tests_counter_ref_amounts_<t>, the test of
// d_tests_counter_ref_amounts for one type.
#define D_INTERNAL_TESTS_AMOUNTS(SFX, T, U, TYPE, CLASS, MIN, MAX)            \
static                                                                        \
bool                                                                          \
d_tests_counter_ref_amounts_##SFX(void)                                       \
{                                                                             \
    const uint64_t                most = (uint64_t)D_INTERNAL_TESTS_UMAX(U);  \
                                                                              \
    struct dj_counter_##SFX plain;  /* filled before it is read */            \
    d_counter_##SFX##_init(&plain,                                            \
                           (T)(MIN));                                         \
    D_TEST_REQUIRE(d_counter_ref_add(d_counter_##SFX##_ref(&plain),           \
                                     most));                                  \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&plain) == (T)(MAX));              \
                                                                              \
    struct dj_counter_mutex_##SFX guarded;  /* filled before it is read */    \
    D_TEST_REQUIRE(d_counter_mutex_##SFX##_init(&guarded,                     \
                                                (T)0));                       \
                                                                              \
    if (most < UINT64_MAX)                                                    \
    {                                                                         \
        d_counter_##SFX##_init(&plain,                                        \
                               (T)0);                                         \
        D_TEST_REQUIRE(!d_counter_ref_add(d_counter_##SFX##_ref(&plain),      \
                                          most + 1u));                        \
        D_TEST_REQUIRE(d_counter_##SFX##_value(&plain) == (T)(MAX));          \
        D_TEST_REQUIRE(!d_counter_ref_sub(                                    \
                           d_counter_mutex_##SFX##_ref(&guarded),             \
                           UINT64_MAX));                                      \
        D_TEST_REQUIRE(d_counter_mutex_##SFX##_value(&guarded)                \
                       == (T)(MIN));                                          \
    }                                                                         \
                                                                              \
    d_counter_mutex_##SFX##_destroy(&guarded);                                \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_AMOUNTS)

// D_INTERNAL_TESTS_AMOUNTS_ATOMIC
//   macro: makes d_tests_counter_ref_amounts_atomic_<t>, the test of
// d_tests_counter_ref_amounts_atomic for one type.
#define D_INTERNAL_TESTS_AMOUNTS_ATOMIC(SFX, T, U, TYPE, CLASS, MIN, MAX)     \
static                                                                        \
bool                                                                          \
d_tests_counter_ref_amounts_atomic_##SFX(void)                                \
{                                                                             \
    const uint64_t most = (uint64_t)D_INTERNAL_TESTS_UMAX(U);                 \
                                                                              \
    struct dj_counter_atomic_##SFX shared;  /* filled before it is read */    \
    d_counter_atomic_##SFX##_init(&shared,                                    \
                                  (T)(MAX));                                  \
    D_TEST_REQUIRE(d_counter_ref_sub(d_counter_atomic_##SFX##_ref(&shared),   \
                                     most));                                  \
    D_TEST_REQUIRE(d_counter_atomic_##SFX##_value(&shared) == (T)(MIN));      \
                                                                              \
    if (most < UINT64_MAX)                                                    \
    {                                                                         \
        D_TEST_REQUIRE(!d_counter_ref_add(                                    \
                           d_counter_atomic_##SFX##_ref(&shared),             \
                           most + 1u));                                       \
        D_TEST_REQUIRE(d_counter_atomic_##SFX##_value(&shared)                \
                       == (T)(MAX));                                          \
    }                                                                         \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_ATOMIC_TYPES(D_INTERNAL_TESTS_AMOUNTS_ATOMIC)

/*
d_tests_counter_ref_amounts
  64-bit amounts on narrower types.
  Tests the following:
  - an amount past the type's unsigned maximum moves the counter to its
    limit and reports the cut, on every kind
  - the unsigned maximum itself applies whole across the range
*/
bool
d_tests_counter_ref_amounts(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_ref_amounts_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_ref_amounts_atomic_##SFX());

    D_TESTS_COUNTER_ATOMIC_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_COUNTS
//   macro: makes d_tests_counter_ref_counts_<t>, the test of
// d_tests_counter_ref_counts for one type.
#define D_INTERNAL_TESTS_COUNTS(SFX, T, U, TYPE, CLASS, MIN, MAX)             \
static                                                                        \
bool                                                                          \
d_tests_counter_ref_counts_##SFX(void)                                        \
{                                                                             \
    struct dj_counter_##SFX counter;  /* filled before it is read */          \
    d_counter_##SFX##_init(&counter,                                          \
                           (T)(MIN));                                         \
    struct dj_count count =                                                   \
        d_counter_ref_value(d_counter_##SFX##_ref(&counter));                 \
    D_TEST_REQUIRE(count.negative == ((MIN) < 0));                            \
    D_TEST_REQUIRE(count.magnitude                                            \
                   == ( ((MIN) < 0)                                           \
                        ? ((uint64_t)D_INTERNAL_TESTS_UMAX(U) / 2u) + 1u      \
                        : 0u ));                                              \
                                                                              \
    d_counter_##SFX##_init(&counter,                                          \
                           (T)(MAX));                                         \
    count = d_counter_ref_initial(d_counter_##SFX##_ref(&counter));           \
    D_TEST_REQUIRE(!count.negative);                                          \
    D_TEST_REQUIRE(count.magnitude == (uint64_t)(MAX));                       \
                                                                              \
    d_counter_##SFX##_init(&counter,                                          \
                           (T)0);                                             \
    count = d_counter_ref_value(d_counter_##SFX##_ref(&counter));             \
    D_TEST_REQUIRE( (!count.negative) &&                                      \
                    (count.magnitude == 0u) );                                \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_COUNTS)

/*
d_tests_counter_ref_counts
  Values as sign and magnitude.
  Tests the following:
  - value and initial are exact at every type's limits, INT64_MIN as
    { 2^63, negative } and UINT64_MAX as { UINT64_MAX, not negative }
  - zero is never negative
  - value_i64 saturates where int64_t cannot hold the value
  - d_count_of_i64 and d_count_compare agree with int64_t's own order
*/
bool
d_tests_counter_ref_counts(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_ref_counts_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    struct dj_counter_u64 high;  // filled before it is read
    d_counter_u64_init(&high,
                       UINT64_MAX);
    struct dj_counter_i64 low;  // filled before it is read
    d_counter_i64_init(&low,
                       INT64_MIN);
    D_TEST_REQUIRE(d_counter_ref_value_i64(d_counter_u64_ref(&high)) ==
                   INT64_MAX);
    D_TEST_REQUIRE(d_counter_ref_value_i64(d_counter_i64_ref(&low)) ==
                   INT64_MIN);

    struct dj_count count = d_count_of_i64(INT64_MIN);
    D_TEST_REQUIRE(count.negative);
    D_TEST_REQUIRE(count.magnitude == ((uint64_t)1 << 63));
    count = d_count_of_i64(0);
    D_TEST_REQUIRE( (!count.negative) &&
                    (count.magnitude == 0u) );

    D_TEST_REQUIRE(d_count_compare(d_count_of_i64(-5),
                                   d_count_of_i64(-3)) == -1);
    D_TEST_REQUIRE(d_count_compare(d_count_of_i64(-3),
                                   d_count_of_i64(2)) == -1);
    D_TEST_REQUIRE(d_count_compare(d_count_of_i64(7),
                                   d_count_of_i64(7)) == 0);
    D_TEST_REQUIRE(d_count_compare(d_count_of_i64(INT64_MAX),
                                   d_count_of_i64(INT64_MIN)) == 1);
    D_TEST_REQUIRE(d_count_compare(d_counter_ref_value(
                                       d_counter_u64_ref(&high)),
                                   d_count_of_i64(INT64_MAX)) == 1);

    return true;
}

/*
d_tests_counter_ref_merge
  Any counter into any other.
  Tests the following:
  - the movement since the start is exact across types: a u64 counter's
    whole range, an i8's down move, into wider and narrower counters
  - across kinds: atomic into guarded, guarded into bounded plain
  - a counter merged into itself adds its movement once
  - a movement past the destination's range or bounds is cut and reported
*/
bool
d_tests_counter_ref_merge(void)
{
    struct dj_counter_i64 total  = { 0 };
    struct dj_counter_u8  narrow = { 0 };

    struct dj_counter_u64 wide;  // filled before it is read
    d_counter_u64_init(&wide,
                       0);
    (void)d_counter_u64_add(&wide,
                            UINT64_MAX);
    struct dj_counter_i8 small;  // filled before it is read
    d_counter_i8_init(&small,
                      100);
    (void)d_counter_i8_sub(&small,
                           228);

    // -228 from 100 is -128: a move of 228 down
    D_TEST_REQUIRE(d_counter_ref_merge(d_counter_i64_ref(&total),
                                       d_counter_i8_ref(&small)));
    D_TEST_REQUIRE(d_counter_i64_value(&total) == -228);

    // UINT64_MAX up does not fit an i64 at -228
    D_TEST_REQUIRE(!d_counter_ref_merge(d_counter_i64_ref(&total),
                                        d_counter_u64_ref(&wide)));
    D_TEST_REQUIRE(d_counter_i64_value(&total) == INT64_MAX);

    D_TEST_REQUIRE(!d_counter_ref_merge(d_counter_u8_ref(&narrow),
                                        d_counter_u64_ref(&wide)));
    D_TEST_REQUIRE(d_counter_u8_value(&narrow) == UINT8_MAX);

    struct dj_counter_atomic_i32 shared;  // filled before it is read
    d_counter_atomic_i32_init(&shared,
                              -10);
    (void)d_counter_atomic_i32_add(&shared,
                                   25);
    struct dj_counter_mutex_u16 guarded;  // filled before it is read
    D_TEST_REQUIRE(d_counter_mutex_u16_init(&guarded,
                                            5));
    D_TEST_REQUIRE(d_counter_ref_merge(d_counter_mutex_u16_ref(&guarded),
                                       d_counter_atomic_i32_ref(&shared)));
    D_TEST_REQUIRE(d_counter_mutex_u16_value(&guarded) == 30);

    D_TEST_REQUIRE(d_counter_ref_merge(d_counter_mutex_u16_ref(&guarded),
                                       d_counter_mutex_u16_ref(&guarded)));
    D_TEST_REQUIRE(d_counter_mutex_u16_value(&guarded) == 55);

    struct dj_counter_i16_bounded held;  // filled before it is read
    D_TEST_REQUIRE(d_counter_i16_bounded_init(&held,
                                              0,
                                              -10,
                                              40));
    D_TEST_REQUIRE(!d_counter_ref_merge(d_counter_i16_bounded_ref(&held),
                                        d_counter_mutex_u16_ref(&guarded)));
    D_TEST_REQUIRE(d_counter_i16_bounded_value(&held) == 40);

    d_counter_mutex_u16_destroy(&guarded);

    return true;
}

/*
d_tests_counter_ref_none
  No counter.
  Tests the following:
  - D_COUNTER_REF_NONE, a reference to NULL, and one with a type outside the
    enum are not valid
  - on any of them every operation fails, reset does nothing, and value and
    initial are 0
  - a merge with no counter on either side fails and moves nothing
*/
bool
d_tests_counter_ref_none(void)
{
    struct dj_counter_ref none    = D_COUNTER_REF_NONE;
    struct dj_counter_u32 counter = { 0 };

    struct dj_counter_ref odd = d_counter_u32_ref(&counter);
    odd.type = 9;

    D_TEST_REQUIRE(!d_counter_ref_is_valid(none));
    D_TEST_REQUIRE(!d_counter_ref_is_valid(d_counter_u32_ref(NULL)));
    D_TEST_REQUIRE(!d_counter_ref_is_valid(odd));

    D_TEST_REQUIRE(!d_counter_ref_add(none,
                                      1u));
    D_TEST_REQUIRE(!d_counter_ref_sub(odd,
                                      1u));
    D_TEST_REQUIRE(!d_counter_ref_step(none,
                                       -1));
    d_counter_ref_reset(none);
    struct dj_count count = d_counter_ref_value(none);
    D_TEST_REQUIRE( (count.magnitude == 0u) &&
                    (!count.negative) );
    count = d_counter_ref_initial(odd);
    D_TEST_REQUIRE(count.magnitude == 0u);
    D_TEST_REQUIRE(d_counter_ref_value_i64(none) == 0);

    D_TEST_REQUIRE(!d_counter_ref_merge(d_counter_u32_ref(&counter),
                                        none));
    D_TEST_REQUIRE(!d_counter_ref_merge(none,
                                        d_counter_u32_ref(&counter)));
    D_TEST_REQUIRE(d_counter_u32_value(&counter) == 0u);

    return true;
}
