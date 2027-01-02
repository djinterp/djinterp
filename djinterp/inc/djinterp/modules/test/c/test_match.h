/*******************************************************************************
* djinterp [test]                                                   test_match.h
*
* Checks that hold within a tolerance or match a shape: a floating value
* near another, a value in a range, a string that holds, starts with, ends
* with or matches another. Each shows both of its values beneath a failure,
* as test_compare.h's checks do, and says the condition in its text.
*   NEAR_DBL holds when |a - b| <= tolerance; NEAR_REL_DBL when it is at most
* the tolerance times the larger of |a| and |b|; NEAR_ULP_DBL and _FLT when a
* and b are at most that many representable values apart, +0 and -0 none
* apart. A NaN is near nothing. IN_RANGE holds from the low bound to the
* high one, both included; a failure shows the bound it crossed.
* STR_GLOB matches the whole string: * any run of characters, ? any one,
* and a backslash makes the next character itself. A NULL string matches
* nothing.
*   C++11 and later have matcher objects too (cpp/test_match.hpp):
* D_TEST_EXPECT_MATCH(value, matcher), with near_abs, near_rel, near_ulps,
* in_range, contains, starts_with, ends_with, matches_glob, the comparisons,
* size_is, is_empty, each, elements_are, all_of, any_of and not_.
*
* HOW TO USE
* ----------
*     D_TEST_EXPECT_NEAR_DBL(area(&circle), 3.14159265, 1e-8);
*     D_TEST_EXPECT_NEAR_ULP_DBL(sqrt(2.0) * sqrt(2.0), 2.0, 4);
*     D_TEST_EXPECT_IN_RANGE_INT(rank, 1, 10);
*     D_TEST_EXPECT_STR_CONTAINS(message, "timeout");
*     D_TEST_EXPECT_STR_GLOB(name, "page-?.snap*");
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A value shown is cut
* to the options' value_width (test_compare.h).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_match.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  D_TEST_NEAR_*
    2.  D_TEST_STR_*
2.  FUNCTIONS
    ---------
    1.  Checks
    2.  Tests without a check
3.  MACROS
    ------
    1.  D_TEST_*_NEAR_DBL
    2.  D_TEST_*_NEAR_REL_DBL
    3.  D_TEST_*_NEAR_ULP_DBL
    4.  D_TEST_*_NEAR_ULP_FLT
    5.  D_TEST_*_IN_RANGE_INT
    6.  D_TEST_*_IN_RANGE_UINT
    7.  D_TEST_*_IN_RANGE_SIZE
    8.  D_TEST_*_IN_RANGE_DBL
    9.  D_TEST_*_STR_CONTAINS
    10. D_TEST_*_STR_STARTS
    11. D_TEST_*_STR_ENDS
    12. D_TEST_*_STR_GLOB
*/

#ifndef DJINTERP_C_TEST_MATCH_H
#define DJINTERP_C_TEST_MATCH_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "../../../env/env.h"     // D_ENV_LANG_*
#include "./test_common.h"        // dj_test_int, dj_test_uint
#include "./test_compare.h"       // D_INTERNAL_TEST_REQUIRED


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    D_TEST_NEAR_*
//------------------------------------------------------------------------------
// D_TEST_NEAR_ABS
//   constant: near within an absolute tolerance.
#define D_TEST_NEAR_ABS      0

// D_TEST_NEAR_REL
//   constant: near within a tolerance relative to the larger magnitude.
#define D_TEST_NEAR_REL      1

// D_TEST_NEAR_ULP
//   constant: near within a count of representable values.
#define D_TEST_NEAR_ULP      2

// 1.2    D_TEST_STR_*
//------------------------------------------------------------------------------
// D_TEST_STR_CONTAINS
//   constant: a string holding the pattern anywhere.
#define D_TEST_STR_CONTAINS  0

// D_TEST_STR_STARTS
//   constant: a string starting with the pattern.
#define D_TEST_STR_STARTS    1

// D_TEST_STR_ENDS
//   constant: a string ending with the pattern.
#define D_TEST_STR_ENDS      2

// D_TEST_STR_GLOB
//   constant: a string the pattern, a glob, matches whole.
#define D_TEST_STR_GLOB      3

// dj_test_suite
//   struct: test_suite.h's suite, opaque here.
struct dj_test_suite;

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

// 2.1    Checks
//------------------------------------------------------------------------------
/**
 * @brief Records a check that two doubles are near, as `_how` says.
 *
 * @param[in,out] _suite      the suite; `NULL` is the suite a spec run is in,
 *                            or the check sink installed.
 * @param[in]     _how        D_TEST_NEAR_*.
 * @param[in]     _a          one value.
 * @param[in]     _b          the other.
 * @param[in]     _tolerance  the tolerance: absolute, relative, or a count.
 * @param[in]     _a_text     `_a` as written.
 * @param[in]     _b_text     `_b` as written.
 * @param[in]     _file       the source file.
 * @param[in]     _line       the source line.
 * @return whether they are near.
 */
bool
d_test_near_dbl(
    struct dj_test_suite* _suite,
    int                   _how,
    double                _a,
    double                _b,
    double                _tolerance,
    const char*           _a_text,
    const char*           _b_text,
    const char*           _file,
    int                   _line
);

/**
 * @brief d_test_near_dbl for floats: D_TEST_NEAR_ULP counts floats.
 *
 * @param[in,out] _suite      the suite, as for d_test_near_dbl.
 * @param[in]     _how        D_TEST_NEAR_*.
 * @param[in]     _a          one value.
 * @param[in]     _b          the other.
 * @param[in]     _tolerance  the tolerance: absolute, relative, or a count.
 * @param[in]     _a_text     `_a` as written.
 * @param[in]     _b_text     `_b` as written.
 * @param[in]     _file       the source file.
 * @param[in]     _line       the source line.
 * @return whether they are near.
 */
bool
d_test_near_flt(
    struct dj_test_suite* _suite,
    int                   _how,
    float                 _a,
    float                 _b,
    double                _tolerance,
    const char*           _a_text,
    const char*           _b_text,
    const char*           _file,
    int                   _line
);

/**
 * @brief Records a check that a signed integer is from `_low` to `_high`,
 *        both included.
 *
 * @param[in,out] _suite       the suite, as for d_test_near_dbl.
 * @param[in]     _value       the value.
 * @param[in]     _low         the low bound.
 * @param[in]     _high        the high bound.
 * @param[in]     _value_text  `_value` as written.
 * @param[in]     _low_text    `_low` as written.
 * @param[in]     _high_text   `_high` as written.
 * @param[in]     _file        the source file.
 * @param[in]     _line        the source line.
 * @return whether it is in the range.
 */
bool
d_test_in_range_int(
    struct dj_test_suite* _suite,
    dj_test_int           _value,
    dj_test_int           _low,
    dj_test_int           _high,
    const char*           _value_text,
    const char*           _low_text,
    const char*           _high_text,
    const char*           _file,
    int                   _line
);

/**
 * @brief d_test_in_range_int for unsigned integers and sizes.
 *
 * @param[in,out] _suite       the suite, as for d_test_near_dbl.
 * @param[in]     _value       the value.
 * @param[in]     _low         the low bound.
 * @param[in]     _high        the high bound.
 * @param[in]     _value_text  `_value` as written.
 * @param[in]     _low_text    `_low` as written.
 * @param[in]     _high_text   `_high` as written.
 * @param[in]     _file        the source file.
 * @param[in]     _line        the source line.
 * @return whether it is in the range.
 */
bool
d_test_in_range_uint(
    struct dj_test_suite* _suite,
    dj_test_uint          _value,
    dj_test_uint          _low,
    dj_test_uint          _high,
    const char*           _value_text,
    const char*           _low_text,
    const char*           _high_text,
    const char*           _file,
    int                   _line
);

/**
 * @brief d_test_in_range_int for doubles; a NaN is in no range.
 *
 * @param[in,out] _suite       the suite, as for d_test_near_dbl.
 * @param[in]     _value       the value.
 * @param[in]     _low         the low bound.
 * @param[in]     _high        the high bound.
 * @param[in]     _value_text  `_value` as written.
 * @param[in]     _low_text    `_low` as written.
 * @param[in]     _high_text   `_high` as written.
 * @param[in]     _file        the source file.
 * @param[in]     _line        the source line.
 * @return whether it is in the range.
 */
bool
d_test_in_range_dbl(
    struct dj_test_suite* _suite,
    double                _value,
    double                _low,
    double                _high,
    const char*           _value_text,
    const char*           _low_text,
    const char*           _high_text,
    const char*           _file,
    int                   _line
);

/**
 * @brief Records a check that a string matches a pattern, as `_how` says.
 *
 * @param[in,out] _suite         the suite, as for d_test_near_dbl.
 * @param[in]     _how           D_TEST_STR_*.
 * @param[in]     _text          the string; `NULL` matches nothing.
 * @param[in]     _pattern       the pattern; `NULL` matches nothing.
 * @param[in]     _text_text     `_text` as written.
 * @param[in]     _pattern_text  `_pattern` as written.
 * @param[in]     _file          the source file.
 * @param[in]     _line          the source line.
 * @return whether it matches.
 */
bool
d_test_str_match(
    struct dj_test_suite* _suite,
    int                   _how,
    const char*           _text,
    const char*           _pattern,
    const char*           _text_text,
    const char*           _pattern_text,
    const char*           _file,
    int                   _line
);

// 2.2    Tests without a check
//------------------------------------------------------------------------------
/**
 * @brief Whether two doubles are near, as `_how` says; records nothing.
 *
 * @param[in] _how        D_TEST_NEAR_*.
 * @param[in] _a          one value.
 * @param[in] _b          the other.
 * @param[in] _tolerance  the tolerance.
 * @return whether they are near; never for a NaN.
 */
bool
d_test_is_near(
    int    _how,
    double _a,
    double _b,
    double _tolerance
);

/**
 * @brief How many doubles lie from one to the other, as their ordered bit
 *        patterns count them: 0 for equal values, +0 and -0 included.
 *
 * @param[in] _a  one value.
 * @param[in] _b  the other.
 * @return the count, or the largest dj_test_uint for a NaN.
 */
dj_test_uint
d_test_ulps_dbl(
    double _a,
    double _b
);

/**
 * @brief d_test_ulps_dbl for floats.
 *
 * @param[in] _a  one value.
 * @param[in] _b  the other.
 * @return the count, or the largest dj_test_uint for a NaN.
 */
dj_test_uint
d_test_ulps_flt(
    float _a,
    float _b
);

/**
 * @brief Whether a glob matches a whole string: * any run of characters,
 *        ? any one, a backslash the next character itself.
 *
 * @param[in] _text     the string; `NULL` matches nothing.
 * @param[in] _pattern  the glob; `NULL` matches nothing.
 * @return whether it matches.
 */
bool
d_test_glob(
    const char* _text,
    const char* _pattern
);

/**
 * @brief Whether a string matches a pattern, as `_how` says; records
 *        nothing.
 *
 * @param[in] _how      D_TEST_STR_*.
 * @param[in] _text     the string; `NULL` matches nothing.
 * @param[in] _pattern  the pattern; `NULL` matches nothing.
 * @return whether it matches.
 */
bool
d_test_str_is(
    int         _how,
    const char* _text,
    const char* _pattern
);

D_EXTERN_C_END


//==============================================================================
// 3.  MACROS
//==============================================================================

// 3.1    D_TEST_*_NEAR_DBL
//------------------------------------------------------------------------------
// D_TEST_CHECK_NEAR_DBL
//   macro: a check against _suite of a double within an absolute tolerance of
// another; its value is whether it held.
#define D_TEST_CHECK_NEAR_DBL(_suite, _a, _b, _tolerance)                      \
    d_test_near_dbl((_suite),                                                  \
                    D_TEST_NEAR_ABS,                                           \
                    (_a),                                                      \
                    (_b),                                                      \
                    (_tolerance),                                              \
                    #_a,                                                       \
                    #_b,                                                       \
                    __FILE__,                                                  \
                    __LINE__)

// D_TEST_EXPECT_NEAR_DBL
//   macro: D_TEST_CHECK_NEAR_DBL in a spec test, going on after a failure.
#define D_TEST_EXPECT_NEAR_DBL(_a, _b, _tolerance)                             \
    d_test_near_dbl((NULL),                                                    \
                    D_TEST_NEAR_ABS,                                           \
                    (_a),                                                      \
                    (_b),                                                      \
                    (_tolerance),                                              \
                    #_a,                                                       \
                    #_b,                                                       \
                    __FILE__,                                                  \
                    __LINE__)

// D_TEST_REQUIRE_NEAR_DBL
//   macro: D_TEST_EXPECT_NEAR_DBL, returning false when it fails.
#define D_TEST_REQUIRE_NEAR_DBL(_a, _b, _tolerance)                            \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_NEAR_DBL(_a, _b, _tolerance))

// 3.2    D_TEST_*_NEAR_REL_DBL
//------------------------------------------------------------------------------
// D_TEST_CHECK_NEAR_REL_DBL
//   macro: a check against _suite of a double within a tolerance relative to
// the larger magnitude; its value is whether it held.
#define D_TEST_CHECK_NEAR_REL_DBL(_suite, _a, _b, _tolerance)                  \
    d_test_near_dbl((_suite),                                                  \
                    D_TEST_NEAR_REL,                                           \
                    (_a),                                                      \
                    (_b),                                                      \
                    (_tolerance),                                              \
                    #_a,                                                       \
                    #_b,                                                       \
                    __FILE__,                                                  \
                    __LINE__)

// D_TEST_EXPECT_NEAR_REL_DBL
//   macro: D_TEST_CHECK_NEAR_REL_DBL in a spec test, going on after a failure.
#define D_TEST_EXPECT_NEAR_REL_DBL(_a, _b, _tolerance)                         \
    d_test_near_dbl((NULL),                                                    \
                    D_TEST_NEAR_REL,                                           \
                    (_a),                                                      \
                    (_b),                                                      \
                    (_tolerance),                                              \
                    #_a,                                                       \
                    #_b,                                                       \
                    __FILE__,                                                  \
                    __LINE__)

// D_TEST_REQUIRE_NEAR_REL_DBL
//   macro: D_TEST_EXPECT_NEAR_REL_DBL, returning false when it fails.
#define D_TEST_REQUIRE_NEAR_REL_DBL(_a, _b, _tolerance)                        \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_NEAR_REL_DBL(_a, _b, _tolerance))

// 3.3    D_TEST_*_NEAR_ULP_DBL
//------------------------------------------------------------------------------
// D_TEST_CHECK_NEAR_ULP_DBL
//   macro: a check against _suite of a double within a count of doubles of
// another; its value is whether it held.
#define D_TEST_CHECK_NEAR_ULP_DBL(_suite, _a, _b, _tolerance)                  \
    d_test_near_dbl((_suite),                                                  \
                    D_TEST_NEAR_ULP,                                           \
                    (_a),                                                      \
                    (_b),                                                      \
                    (_tolerance),                                              \
                    #_a,                                                       \
                    #_b,                                                       \
                    __FILE__,                                                  \
                    __LINE__)

// D_TEST_EXPECT_NEAR_ULP_DBL
//   macro: D_TEST_CHECK_NEAR_ULP_DBL in a spec test, going on after a failure.
#define D_TEST_EXPECT_NEAR_ULP_DBL(_a, _b, _tolerance)                         \
    d_test_near_dbl((NULL),                                                    \
                    D_TEST_NEAR_ULP,                                           \
                    (_a),                                                      \
                    (_b),                                                      \
                    (_tolerance),                                              \
                    #_a,                                                       \
                    #_b,                                                       \
                    __FILE__,                                                  \
                    __LINE__)

// D_TEST_REQUIRE_NEAR_ULP_DBL
//   macro: D_TEST_EXPECT_NEAR_ULP_DBL, returning false when it fails.
#define D_TEST_REQUIRE_NEAR_ULP_DBL(_a, _b, _tolerance)                        \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_NEAR_ULP_DBL(_a, _b, _tolerance))

// 3.4    D_TEST_*_NEAR_ULP_FLT
//------------------------------------------------------------------------------
// D_TEST_CHECK_NEAR_ULP_FLT
//   macro: a check against _suite of a float within a count of floats of
// another; its value is whether it held.
#define D_TEST_CHECK_NEAR_ULP_FLT(_suite, _a, _b, _tolerance)                  \
    d_test_near_flt((_suite),                                                  \
                    D_TEST_NEAR_ULP,                                           \
                    (_a),                                                      \
                    (_b),                                                      \
                    (_tolerance),                                              \
                    #_a,                                                       \
                    #_b,                                                       \
                    __FILE__,                                                  \
                    __LINE__)

// D_TEST_EXPECT_NEAR_ULP_FLT
//   macro: D_TEST_CHECK_NEAR_ULP_FLT in a spec test, going on after a failure.
#define D_TEST_EXPECT_NEAR_ULP_FLT(_a, _b, _tolerance)                         \
    d_test_near_flt((NULL),                                                    \
                    D_TEST_NEAR_ULP,                                           \
                    (_a),                                                      \
                    (_b),                                                      \
                    (_tolerance),                                              \
                    #_a,                                                       \
                    #_b,                                                       \
                    __FILE__,                                                  \
                    __LINE__)

// D_TEST_REQUIRE_NEAR_ULP_FLT
//   macro: D_TEST_EXPECT_NEAR_ULP_FLT, returning false when it fails.
#define D_TEST_REQUIRE_NEAR_ULP_FLT(_a, _b, _tolerance)                        \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_NEAR_ULP_FLT(_a, _b, _tolerance))

// 3.5    D_TEST_*_IN_RANGE_INT
//------------------------------------------------------------------------------
// D_TEST_CHECK_IN_RANGE_INT
//   macro: a check against _suite of a signed integer from a low bound to a
// high one, both included; its value is whether it held.
#define D_TEST_CHECK_IN_RANGE_INT(_suite, _value, _low, _high)                 \
    d_test_in_range_int((_suite),                                              \
                        (_value),                                              \
                        (_low),                                                \
                        (_high),                                               \
                        #_value,                                               \
                        #_low,                                                 \
                        #_high,                                                \
                        __FILE__,                                              \
                        __LINE__)

// D_TEST_EXPECT_IN_RANGE_INT
//   macro: D_TEST_CHECK_IN_RANGE_INT in a spec test, going on after a failure.
#define D_TEST_EXPECT_IN_RANGE_INT(_value, _low, _high)                        \
    d_test_in_range_int((NULL),                                                \
                        (_value),                                              \
                        (_low),                                                \
                        (_high),                                               \
                        #_value,                                               \
                        #_low,                                                 \
                        #_high,                                                \
                        __FILE__,                                              \
                        __LINE__)

// D_TEST_REQUIRE_IN_RANGE_INT
//   macro: D_TEST_EXPECT_IN_RANGE_INT, returning false when it fails.
#define D_TEST_REQUIRE_IN_RANGE_INT(_value, _low, _high)                       \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_IN_RANGE_INT(_value, _low, _high))

// 3.6    D_TEST_*_IN_RANGE_UINT
//------------------------------------------------------------------------------
// D_TEST_CHECK_IN_RANGE_UINT
//   macro: a check against _suite of an unsigned integer in a range; its value
// is whether it held.
#define D_TEST_CHECK_IN_RANGE_UINT(_suite, _value, _low, _high)                \
    d_test_in_range_uint((_suite),                                             \
                         (_value),                                             \
                         (_low),                                               \
                         (_high),                                              \
                         #_value,                                              \
                         #_low,                                                \
                         #_high,                                               \
                         __FILE__,                                             \
                         __LINE__)

// D_TEST_EXPECT_IN_RANGE_UINT
//   macro: D_TEST_CHECK_IN_RANGE_UINT in a spec test.
#define D_TEST_EXPECT_IN_RANGE_UINT(_value, _low, _high)                       \
    d_test_in_range_uint((NULL),                                               \
                         (_value),                                             \
                         (_low),                                               \
                         (_high),                                              \
                         #_value,                                              \
                         #_low,                                                \
                         #_high,                                               \
                         __FILE__,                                             \
                         __LINE__)

// D_TEST_REQUIRE_IN_RANGE_UINT
//   macro: D_TEST_EXPECT_IN_RANGE_UINT, returning false when it fails.
#define D_TEST_REQUIRE_IN_RANGE_UINT(_value, _low, _high)                      \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_IN_RANGE_UINT(_value, _low, _high))

// 3.7    D_TEST_*_IN_RANGE_SIZE
//------------------------------------------------------------------------------
// D_TEST_CHECK_IN_RANGE_SIZE
//   macro: a check against _suite of a size in a range; its value is whether
// it held.
#define D_TEST_CHECK_IN_RANGE_SIZE(_suite, _value, _low, _high)                \
    d_test_in_range_uint((_suite),                                             \
                         (_value),                                             \
                         (_low),                                               \
                         (_high),                                              \
                         #_value,                                              \
                         #_low,                                                \
                         #_high,                                               \
                         __FILE__,                                             \
                         __LINE__)

// D_TEST_EXPECT_IN_RANGE_SIZE
//   macro: D_TEST_CHECK_IN_RANGE_SIZE in a spec test.
#define D_TEST_EXPECT_IN_RANGE_SIZE(_value, _low, _high)                       \
    d_test_in_range_uint((NULL),                                               \
                         (_value),                                             \
                         (_low),                                               \
                         (_high),                                              \
                         #_value,                                              \
                         #_low,                                                \
                         #_high,                                               \
                         __FILE__,                                             \
                         __LINE__)

// D_TEST_REQUIRE_IN_RANGE_SIZE
//   macro: D_TEST_EXPECT_IN_RANGE_SIZE, returning false when it fails.
#define D_TEST_REQUIRE_IN_RANGE_SIZE(_value, _low, _high)                      \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_IN_RANGE_SIZE(_value, _low, _high))

// 3.8    D_TEST_*_IN_RANGE_DBL
//------------------------------------------------------------------------------
// D_TEST_CHECK_IN_RANGE_DBL
//   macro: a check against _suite of a double in a range; its value is whether
// it held.
#define D_TEST_CHECK_IN_RANGE_DBL(_suite, _value, _low, _high)                 \
    d_test_in_range_dbl((_suite),                                              \
                        (_value),                                              \
                        (_low),                                                \
                        (_high),                                               \
                        #_value,                                               \
                        #_low,                                                 \
                        #_high,                                                \
                        __FILE__,                                              \
                        __LINE__)

// D_TEST_EXPECT_IN_RANGE_DBL
//   macro: D_TEST_CHECK_IN_RANGE_DBL in a spec test, going on after a failure.
#define D_TEST_EXPECT_IN_RANGE_DBL(_value, _low, _high)                        \
    d_test_in_range_dbl((NULL),                                                \
                        (_value),                                              \
                        (_low),                                                \
                        (_high),                                               \
                        #_value,                                               \
                        #_low,                                                 \
                        #_high,                                                \
                        __FILE__,                                              \
                        __LINE__)

// D_TEST_REQUIRE_IN_RANGE_DBL
//   macro: D_TEST_EXPECT_IN_RANGE_DBL, returning false when it fails.
#define D_TEST_REQUIRE_IN_RANGE_DBL(_value, _low, _high)                       \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_IN_RANGE_DBL(_value, _low, _high))

// 3.9    D_TEST_*_STR_CONTAINS
//------------------------------------------------------------------------------
// D_TEST_CHECK_STR_CONTAINS
//   macro: a check against _suite of a string holding another; its value is
// whether it held.
#define D_TEST_CHECK_STR_CONTAINS(_suite, _text, _pattern)                     \
    d_test_str_match((_suite),                                                 \
                     D_TEST_STR_CONTAINS,                                      \
                     (_text),                                                  \
                     (_pattern),                                               \
                     #_text,                                                   \
                     #_pattern,                                                \
                     __FILE__,                                                 \
                     __LINE__)

// D_TEST_EXPECT_STR_CONTAINS
//   macro: D_TEST_CHECK_STR_CONTAINS in a spec test, going on after a failure.
#define D_TEST_EXPECT_STR_CONTAINS(_text, _pattern)                            \
    d_test_str_match((NULL),                                                   \
                     D_TEST_STR_CONTAINS,                                      \
                     (_text),                                                  \
                     (_pattern),                                               \
                     #_text,                                                   \
                     #_pattern,                                                \
                     __FILE__,                                                 \
                     __LINE__)

// D_TEST_REQUIRE_STR_CONTAINS
//   macro: D_TEST_EXPECT_STR_CONTAINS, returning false when it fails.
#define D_TEST_REQUIRE_STR_CONTAINS(_text, _pattern)                           \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_STR_CONTAINS(_text, _pattern))

// 3.10   D_TEST_*_STR_STARTS
//------------------------------------------------------------------------------
// D_TEST_CHECK_STR_STARTS
//   macro: a check against _suite of a string starting with another; its value
// is whether it held.
#define D_TEST_CHECK_STR_STARTS(_suite, _text, _pattern)                       \
    d_test_str_match((_suite),                                                 \
                     D_TEST_STR_STARTS,                                        \
                     (_text),                                                  \
                     (_pattern),                                               \
                     #_text,                                                   \
                     #_pattern,                                                \
                     __FILE__,                                                 \
                     __LINE__)

// D_TEST_EXPECT_STR_STARTS
//   macro: D_TEST_CHECK_STR_STARTS in a spec test, going on after a failure.
#define D_TEST_EXPECT_STR_STARTS(_text, _pattern)                              \
    d_test_str_match((NULL),                                                   \
                     D_TEST_STR_STARTS,                                        \
                     (_text),                                                  \
                     (_pattern),                                               \
                     #_text,                                                   \
                     #_pattern,                                                \
                     __FILE__,                                                 \
                     __LINE__)

// D_TEST_REQUIRE_STR_STARTS
//   macro: D_TEST_EXPECT_STR_STARTS, returning false when it fails.
#define D_TEST_REQUIRE_STR_STARTS(_text, _pattern)                             \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_STR_STARTS(_text, _pattern))

// 3.11   D_TEST_*_STR_ENDS
//------------------------------------------------------------------------------
// D_TEST_CHECK_STR_ENDS
//   macro: a check against _suite of a string ending with another; its value
// is whether it held.
#define D_TEST_CHECK_STR_ENDS(_suite, _text, _pattern)                         \
    d_test_str_match((_suite),                                                 \
                     D_TEST_STR_ENDS,                                          \
                     (_text),                                                  \
                     (_pattern),                                               \
                     #_text,                                                   \
                     #_pattern,                                                \
                     __FILE__,                                                 \
                     __LINE__)

// D_TEST_EXPECT_STR_ENDS
//   macro: D_TEST_CHECK_STR_ENDS in a spec test, going on after a failure.
#define D_TEST_EXPECT_STR_ENDS(_text, _pattern)                                \
    d_test_str_match((NULL),                                                   \
                     D_TEST_STR_ENDS,                                          \
                     (_text),                                                  \
                     (_pattern),                                               \
                     #_text,                                                   \
                     #_pattern,                                                \
                     __FILE__,                                                 \
                     __LINE__)

// D_TEST_REQUIRE_STR_ENDS
//   macro: D_TEST_EXPECT_STR_ENDS, returning false when it fails.
#define D_TEST_REQUIRE_STR_ENDS(_text, _pattern)                               \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_STR_ENDS(_text, _pattern))

// 3.12   D_TEST_*_STR_GLOB
//------------------------------------------------------------------------------
// D_TEST_CHECK_STR_GLOB
//   macro: a check against _suite of a string a glob matches whole: * any run,
// ? one character, a backslash the next character itself; its value is whether
// it held.
#define D_TEST_CHECK_STR_GLOB(_suite, _text, _pattern)                         \
    d_test_str_match((_suite),                                                 \
                     D_TEST_STR_GLOB,                                          \
                     (_text),                                                  \
                     (_pattern),                                               \
                     #_text,                                                   \
                     #_pattern,                                                \
                     __FILE__,                                                 \
                     __LINE__)

// D_TEST_EXPECT_STR_GLOB
//   macro: D_TEST_CHECK_STR_GLOB in a spec test, going on after a failure.
#define D_TEST_EXPECT_STR_GLOB(_text, _pattern)                                \
    d_test_str_match((NULL),                                                   \
                     D_TEST_STR_GLOB,                                          \
                     (_text),                                                  \
                     (_pattern),                                               \
                     #_text,                                                   \
                     #_pattern,                                                \
                     __FILE__,                                                 \
                     __LINE__)

// D_TEST_REQUIRE_STR_GLOB
//   macro: D_TEST_EXPECT_STR_GLOB, returning false when it fails.
#define D_TEST_REQUIRE_STR_GLOB(_text, _pattern)                               \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_STR_GLOB(_text, _pattern))

// C++11: matcher objects, D_TEST_EXPECT_MATCH(value, matcher)
#if ( defined(__cplusplus) &&                                                 \
      D_ENV_LANG_IS_CPP11_OR_HIGHER )
    #include "../cpp/test_match.hpp"  // the matchers
#endif  // C++11


#endif  // DJINTERP_C_TEST_MATCH_H
