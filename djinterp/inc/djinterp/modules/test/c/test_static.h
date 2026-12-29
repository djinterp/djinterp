/*******************************************************************************
* djinterp [test]                                                  test_static.h
*
* Static checks a run reports.
*   D_TEST_STATIC_REQUIRE(sizeof(long) >= 4) checks a constant expression,
* and records the check at run time as D_TEST_REQUIRE records one, so a
* static fact counts and reports like any other. D_CFG_TEST_STATIC_DEFER
* chooses when a false one fails: at 0, the default, the build stops there,
* as static_assert stops it; at 1 the build goes on and the check fails when
* the test runs, so one false fact in a kit of them fails one test, not the
* build, and the rest still run.
*
*   The expression must be an integer constant expression in either mode: a
* run-time value is refused at compile time. Its text is "static:" and the
* expression as written. D_TEST_STATIC_EXPECT goes on after a failure, and
* D_TEST_STATIC_CHECK(suite, expr) records in the suite given; where the
* preprocessor has variadic macros (everywhere but ISO C++98) a comma in
* template arguments needs no parentheses.
*
* HOW TO USE
* ----------
*     static bool
*     tests_layout(void)
*     {
*         D_TEST_STATIC_REQUIRE(sizeof(struct header) == 16);
*         D_TEST_STATIC_REQUIRE(offsetof(struct header, length) == 4);
*
*         return true;
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_STATIC_DEFER, in modules/test/config/c/cfg_test_suite.h: 0,
* the default, stops the build at a false fact; 1 reports it when the test
* runs.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_static.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CHECK MACROS
    ------------
    1.  D_TEST_STATIC_REQUIRE
    2.  D_TEST_STATIC_EXPECT
    3.  D_TEST_STATIC_CHECK
*/

#ifndef DJINTERP_C_TEST_STATIC_H
#define DJINTERP_C_TEST_STATIC_H 1

// djinterp
#include "../../../c/djinterp.h"         // framework root
#include "../../../env/env.h"            // D_ENV_LANG_*, D_ENV_PP_*
#include "../config/c/cfg_test_suite.h"  // D_CFG_TEST_STATIC_DEFER


//==============================================================================
// 1.  CHECK MACROS
//==============================================================================

// D_INTERNAL_TEST_STATIC_HOLDS
//   macro: refuses a false `_expr`, in parentheses, at compile time, unless
// the knob defers it, naming it by `_text`; the expression is a constant
// either way. Inside a block, as a
// statement: an enumeration whose one value needs it, after a static
// assertion that names the expression where the language has one.
// D_INTERNAL_TEST_STATIC_ASSERT
//   macro: the language's static assertion, C11's or C++11's.
#if D_INTERNAL_TEST_SUITE_STATIC_DEFER
    #define D_INTERNAL_TEST_STATIC_HOLDS(_expr, _text)                         \
        enum                                                                   \
        {                                                                      \
            d_internal_test_static = ((_expr) ? 1 : 0)                         \
        }
#elif ( ( defined(__cplusplus) && D_ENV_LANG_IS_CPP11_OR_HIGHER ) ||           \
        ( !defined(__cplusplus) && D_ENV_LANG_IS_C11_OR_HIGHER ) )
    #if defined(__cplusplus)
        #define D_INTERNAL_TEST_STATIC_ASSERT  static_assert
    #else
        #define D_INTERNAL_TEST_STATIC_ASSERT  _Static_assert
    #endif  // __cplusplus

    #define D_INTERNAL_TEST_STATIC_HOLDS(_expr, _text)                         \
        D_INTERNAL_TEST_STATIC_ASSERT((_expr),                                 \
                                      "static check failed: " _text);          \
        enum                                                                   \
        {                                                                      \
            d_internal_test_static = 1                                         \
        }
#else
    #define D_INTERNAL_TEST_STATIC_HOLDS(_expr, _text)                         \
        enum                                                                   \
        {                                                                      \
            d_internal_test_static = 1 / ((_expr) ? 1 : 0)                     \
        }
#endif  // D_INTERNAL_TEST_SUITE_STATIC_DEFER

// D_INTERNAL_TEST_STATIC
//   macro: records the static check of _text, whose constant value the
// enumeration holds, in _suite; _then runs after a failure.
#define D_INTERNAL_TEST_STATIC(_suite, _text, _then)                           \
    if (!d_test_suite_check_values((_suite),                                   \
                                   (d_internal_test_static != 0),              \
                                   "static: " _text,                           \
                                   NULL,                                       \
                                   __FILE__,                                   \
                                   __LINE__))                                  \
    {                                                                          \
        _then;                                                                 \
    }

#if D_ENV_PP_HAS_VARIADIC_MACROS
    D_ENV_PP_VARIADIC_QUIET_BEGIN

    // 1.1    D_TEST_STATIC_REQUIRE
    //--------------------------------------------------------------------------
    // D_TEST_STATIC_REQUIRE
    //   macro: inside a spec test, checks a constant expression, refused at
    // compile time when false unless D_CFG_TEST_STATIC_DEFER defers it, and
    // records the check, returning false from the test when it fails.
    #define D_TEST_STATIC_REQUIRE(...)                                         \
        do                                                                     \
        {                                                                      \
            D_INTERNAL_TEST_STATIC_HOLDS((__VA_ARGS__),                        \
                                         #__VA_ARGS__);                        \
            D_INTERNAL_TEST_STATIC(NULL, #__VA_ARGS__, return false)           \
        } while (0)

    // 1.2    D_TEST_STATIC_EXPECT
    //--------------------------------------------------------------------------
    // D_TEST_STATIC_EXPECT
    //   macro: D_TEST_STATIC_REQUIRE that goes on after a failure.
    #define D_TEST_STATIC_EXPECT(...)                                          \
        do                                                                     \
        {                                                                      \
            D_INTERNAL_TEST_STATIC_HOLDS((__VA_ARGS__),                        \
                                         #__VA_ARGS__);                        \
            D_INTERNAL_TEST_STATIC(NULL, #__VA_ARGS__, (void)0)                \
        } while (0)

    // 1.3    D_TEST_STATIC_CHECK
    //--------------------------------------------------------------------------
    // D_TEST_STATIC_CHECK
    //   macro: D_TEST_STATIC_EXPECT that records in _suite, or, given NULL,
    // as D_TEST_STATIC_EXPECT does.
    #define D_TEST_STATIC_CHECK(_suite, ...)                                   \
        do                                                                     \
        {                                                                      \
            D_INTERNAL_TEST_STATIC_HOLDS((__VA_ARGS__),                        \
                                         #__VA_ARGS__);                        \
            D_INTERNAL_TEST_STATIC((_suite), #__VA_ARGS__, (void)0)            \
        } while (0)

    D_ENV_PP_VARIADIC_QUIET_END
#else
    // the same three, each expression one argument: the preprocessor has no
    // variadic macros

    // D_TEST_STATIC_REQUIRE
    //   macro: as above.
    #define D_TEST_STATIC_REQUIRE(_expr)                                       \
        do                                                                     \
        {                                                                      \
            D_INTERNAL_TEST_STATIC_HOLDS((_expr),                              \
                                         #_expr);                              \
            D_INTERNAL_TEST_STATIC(NULL, #_expr, return false)                 \
        } while (0)

    // D_TEST_STATIC_EXPECT
    //   macro: as above.
    #define D_TEST_STATIC_EXPECT(_expr)                                        \
        do                                                                     \
        {                                                                      \
            D_INTERNAL_TEST_STATIC_HOLDS((_expr),                              \
                                         #_expr);                              \
            D_INTERNAL_TEST_STATIC(NULL, #_expr, (void)0)                      \
        } while (0)

    // D_TEST_STATIC_CHECK
    //   macro: as above.
    #define D_TEST_STATIC_CHECK(_suite, _expr)                                 \
        do                                                                     \
        {                                                                      \
            D_INTERNAL_TEST_STATIC_HOLDS((_expr),                              \
                                         #_expr);                              \
            D_INTERNAL_TEST_STATIC((_suite), #_expr, (void)0)                  \
        } while (0)
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS


#endif  // DJINTERP_C_TEST_STATIC_H
