/*******************************************************************************
* djinterp [utility]                                        counter_tests_type.c
*
* The counter suite, block "type": counter.h's types, the regular layout the
* reference layer relies on, and the zero-filled counter of every type and
* form.
*
*
* path:      /tests/djinterp/c/util/counter/counter_tests_type.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.11.24
*******************************************************************************/

#include "./counter_tests.h"  // corresponding header

// std
#include <stddef.h>  // offsetof
#include <string.h>  // memset
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE
#include "../../../../../inc/djinterp/c/util/counter/counter.h"     // d_internal_counter_bits
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // INT8_MIN


// D_INTERNAL_TESTS_ONE
//   macro: counts a row of an X-macro.
#define D_INTERNAL_TESTS_ONE(SFX, T, U, TYPE, CLASS)  + 1

// D_INTERNAL_TESTS_TYPE_ENUM
//   macro: makes d_tests_counter_type_enum_<t>, the test of
// d_tests_counter_type_enum for one type.
#define D_INTERNAL_TESTS_TYPE_ENUM(SFX, T, U, TYPE, CLASS, MIN, MAX)          \
static                                                                        \
bool                                                                          \
d_tests_counter_type_enum_##SFX(void)                                         \
{                                                                             \
    D_TEST_REQUIRE(d_internal_counter_bits(TYPE) == sizeof(T) * 8u);          \
    D_TEST_REQUIRE( (((unsigned)TYPE & 1u) != 0) == ((MIN) < 0) );            \
    D_TEST_REQUIRE(sizeof(U) == sizeof(T));                                   \
    D_TEST_REQUIRE((CLASS == 64) == (sizeof(T) == 8u));                       \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_TYPE_ENUM)

/*
d_tests_counter_type_enum
  The enum and the X-macro.
  Tests the following:
  - D_COUNTER_TYPES has all eight types
  - a type's width, from its bits, is its value type's
  - bit 0 is set exactly for the signed types
*/
bool
d_tests_counter_type_enum(void)
{
    D_TEST_REQUIRE((0 D_COUNTER_TYPES(D_INTERNAL_TESTS_ONE)) == 8);
    D_TEST_REQUIRE((unsigned)D_COUNTER_I64 == 7u);

// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_type_enum_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_TYPE_LAYOUT
//   macro: makes d_tests_counter_type_layout_<t>, the test of
// d_tests_counter_type_layout for one type.
#define D_INTERNAL_TESTS_TYPE_LAYOUT(SFX, T, U, TYPE, CLASS, MIN, MAX)        \
static                                                                        \
bool                                                                          \
d_tests_counter_type_layout_##SFX(void)                                       \
{                                                                             \
    D_TEST_REQUIRE(sizeof(struct dj_counter_##SFX) == 2u * sizeof(T));        \
    D_TEST_REQUIRE(offsetof(struct dj_counter_##SFX,                          \
                            value) == sizeof(T));                             \
    D_TEST_REQUIRE(sizeof(struct dj_counter_##SFX##_bounded)                  \
                   == 4u * sizeof(T));                                        \
    D_TEST_REQUIRE(offsetof(struct dj_counter_##SFX##_bounded,                \
                            value)                                            \
                   == sizeof(T));                                             \
    D_TEST_REQUIRE(offsetof(struct dj_counter_##SFX##_bounded,                \
                            lower_gap)                                        \
                   == 2u * sizeof(T));                                        \
    D_TEST_REQUIRE(offsetof(struct dj_counter_##SFX##_bounded,                \
                            upper_gap)                                        \
                   == 3u * sizeof(T));                                        \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_TYPE_LAYOUT)

/*
d_tests_counter_type_layout
  The layout.
  Tests the following:
  - an unbounded counter is two of its type, the value one width in
  - a bounded counter is four, its gaps two and three widths in
  - so a field's place follows from the type alone
*/
bool
d_tests_counter_type_layout(void)
{
// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_type_layout_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}

// D_INTERNAL_TESTS_TYPE_ZERO
//   macro: makes d_tests_counter_type_zero_<t>, the test of
// d_tests_counter_type_zero for one type.
#define D_INTERNAL_TESTS_TYPE_ZERO(SFX, T, U, TYPE, CLASS, MIN, MAX)          \
static                                                                        \
bool                                                                          \
d_tests_counter_type_zero_##SFX(void)                                         \
{                                                                             \
    struct dj_counter_##SFX         plain;                                    \
    struct dj_counter_##SFX##_bounded held;                                   \
                                                                              \
    memset(&plain,                                                            \
           0,                                                                 \
           sizeof(plain));                                                    \
    memset(&held,                                                             \
           0,                                                                 \
           sizeof(held));                                                     \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&plain) == (T)0);                  \
    D_TEST_REQUIRE(d_counter_##SFX##_delta(&plain) == 0);                     \
    D_TEST_REQUIRE(d_counter_##SFX##_add(&plain,                              \
                                         (U)1));                              \
    D_TEST_REQUIRE(d_counter_##SFX##_value(&plain) == (T)1);                  \
    D_TEST_REQUIRE(d_counter_##SFX##_delta(&plain) == 1);                     \
                                                                              \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_value(&held) == (T)0);           \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_lower(&held) == (T)(MIN));       \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_upper(&held) == (T)(MAX));       \
    D_TEST_REQUIRE(d_counter_##SFX##_bounded_sub(&held,                       \
                                                 (U)1)                        \
                   == ((MIN) < 0));                                           \
                                                                              \
    D_TEST_REQUIRE(d_counter_ref_is_valid(d_counter_##SFX##_ref(&plain)));    \
    D_TEST_REQUIRE(d_counter_ref_is_valid(                                    \
                       d_counter_##SFX##_bounded_ref(&held)));                \
                                                                              \
    return true;                                                              \
}

D_TESTS_COUNTER_TYPES(D_INTERNAL_TESTS_TYPE_ZERO)

/*
d_tests_counter_type_zero
  The zero-filled counter.
  Tests the following:
  - an unbounded one is at 0, started at 0, and moves
  - a bounded one is at 0 and spans its type's whole range
  - a reference to either is valid
*/
bool
d_tests_counter_type_zero(void)
{
    struct dj_counter_u16        brace = { 0 };
    struct dj_counter_i8_bounded range = { 0 };

    // the brace form the header shows, unbounded and bounded
    D_TEST_REQUIRE(d_counter_u16_add(&brace,
                                     1));
    D_TEST_REQUIRE(d_counter_i8_bounded_lower(&range) == INT8_MIN);

// D_INTERNAL_CALL
//   macro: runs the test made for one type, and requires it to pass.
#define D_INTERNAL_CALL(SFX, T, U, TYPE, CLASS, MIN, MAX)                     \
    D_TEST_REQUIRE(d_tests_counter_type_zero_##SFX());

    D_TESTS_COUNTER_TYPES(D_INTERNAL_CALL)

#undef D_INTERNAL_CALL

    return true;
}
