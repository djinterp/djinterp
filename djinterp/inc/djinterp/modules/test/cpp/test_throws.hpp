/*******************************************************************************
* djinterp [test]                                                test_throws.hpp
*
* DTest's exception checks, for the C++ face.
*   A check that an expression throws, throws a given type, throws with a
* given what(), or throws nothing. Each runs its expression once, catches what
* it throws, and records one check as the C face's checks do, with what it
* caught beside a failure: "no exception was thrown", or the other
* exception's what().
*
*   Three forms of each, as the C face has them: D_TEST_EXPECT_* gives the
* check's result and goes on; D_TEST_REQUIRE_* returns false from the test
* when it fails; D_TEST_CHECK_*(suite, ...) records in the suite given. The
* first two reach the suite being run, or the check sink installed, so they
* count under both faces' runners.
*
*   An expression whose own commas are not inside brackets is put in
* parentheses: D_TEST_EXPECT_THROWS((std::map<int, int>().at(1))). The type
* of D_TEST_*_THROWS_AS is the macro's last argument and may hold commas.
*
*   C++11 or later: below it this header is empty. In a build without
* exceptions a check cannot run its expression, so it does not: it notes that
* it was not checked, or fails, as D_CFG_TEST_THROWS_UNCHECKED says.
*
* HOW TO USE
* ----------
*     static bool
*     tests_vector_at(void)
*     {
*         std::vector<int> v(3);
*
*         D_TEST_REQUIRE_THROWS_AS(v.at(3), std::out_of_range);
*         D_TEST_REQUIRE_NOTHROW(v.at(2));
*         D_TEST_REQUIRE_THROWS_WITH(parse("x"), "not a number: x");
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
*   D_CFG_TEST_THROWS_UNCHECKED (modules/test/config/c/cfg_test_suite.h):
* what a check does in a build without exceptions; 0, the default, notes that
* it was not checked and counts nothing; 1 fails.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_throws.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT A CHECK CAUGHT
    -------------------
    1.  DTestThrowsKind
    2.  DTestCaught
    3.  DTestThrown
2.  RECORDING
    ---------
    1.  throws_text
    2.  throws_record
    3.  throws_unchecked
3.  CHECK MACROS
    ------------
    1.  D_TEST_EXPECT_THROWS
    2.  D_TEST_EXPECT_THROWS_AS
    3.  D_TEST_EXPECT_THROWS_WITH
    4.  D_TEST_EXPECT_NOTHROW
    5.  D_TEST_REQUIRE_THROWS
    6.  D_TEST_REQUIRE_THROWS_AS
    7.  D_TEST_REQUIRE_THROWS_WITH
    8.  D_TEST_REQUIRE_NOTHROW
    9.  D_TEST_CHECK_THROWS
    10. D_TEST_CHECK_THROWS_AS
    11. D_TEST_CHECK_THROWS_WITH
    12. D_TEST_CHECK_NOTHROW
*/

#ifndef DJINTERP_TEST_THROWS_HPP
#define DJINTERP_TEST_THROWS_HPP 1

// std
#include <string>  // std::string
// djinterp
#include "../../../cpp/djinterp.hpp"     // framework root
#include "../../../env/cpp/env_cpp98.h"  // D_ENV_CPP98_HAS_EXCEPTION
#include "../../../env/env.h"            // D_ENV_LANG_*, D_ENV_PP_VARIADIC_*
#include "../c/test_suite.h"             // the checks
#include "../config/c/cfg_test_suite.h"  // D_CFG_TEST_THROWS_UNCHECKED

#if ( D_ENV_LANG_IS_CPP11_OR_HIGHER && D_ENV_CPP98_HAS_EXCEPTION )
    // std
    #include <exception>  // std::exception
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER && D_ENV_CPP98_HAS_EXCEPTION

// C++11 and later: below it, a C++ suite checks exceptions by hand
#if D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  WHAT A CHECK CAUGHT
//==============================================================================

// 1.1    DTestThrowsKind
//------------------------------------------------------------------------------
// DTestThrowsKind
//   enum: what a check asks of its expression: that it throws anything, a
// given type, a std::exception with a given what(), or nothing.
enum class DTestThrowsKind
{
    any     = 0,
    as      = 1,
    with    = 2,
    nothing = 3
};

// 1.2    DTestCaught
//------------------------------------------------------------------------------
// DTestCaught
//   enum: what the expression threw: nothing, the type a check asked for, a
// std::exception (its what() kept), or something else.
enum class DTestCaught
{
    nothing  = 0,
    asked    = 1,
    standard = 2,
    other    = 3
};

// 1.3    DTestThrown
//------------------------------------------------------------------------------
// DTestThrown
//   struct: what a check caught, and its what() when it had one.
struct DTestThrown
{
    DTestCaught caught = DTestCaught::nothing;  // what was thrown
    std::string what;                           // its what(), or empty
};


//==============================================================================
// 2.  RECORDING
//==============================================================================

// 2.1    throws_text
//------------------------------------------------------------------------------
/**
 * @brief A check's text: the expression, and what it asks of it.
 *
 * @warning Allocates.
 *
 * @param[in] _kind     what the check asks.
 * @param[in] _expr     the expression, as written.
 * @param[in] _spelled  the type or the text, as written; may be `nullptr`.
 * @return "EXPR throws", "EXPR throws TYPE", "EXPR throws with TEXT" or
 *         "EXPR does not throw".
 */
inline
std::string
throws_text(
    DTestThrowsKind _kind,
    const char*     _expr,
    const char*     _spelled
)
{
    std::string text = (_expr != nullptr) ? _expr : "";

    switch (_kind)
    {
        case DTestThrowsKind::any:
            text += " throws";
            break;
        case DTestThrowsKind::as:
            text += " throws ";
            text += (_spelled != nullptr) ? _spelled : "";
            break;
        case DTestThrowsKind::with:
            text += " throws with ";
            text += (_spelled != nullptr) ? _spelled : "";
            break;
        case DTestThrowsKind::nothing:
            text += " does not throw";
            break;
    }

    return text;
}

// 2.2    throws_record
//------------------------------------------------------------------------------
/**
 * @brief Records one exception check: whether what was caught is what the
 *        check asked for, with what was found beside a failure.
 *
 * @warning Allocates.
 *
 * @param[in]     _thrown   what the expression threw.
 * @param[in]     _kind     what the check asks.
 * @param[in]     _in_run   `true` for the suite being run or the sink (the
 *                          EXPECT and REQUIRE forms); `false` for `_suite`.
 * @param[in,out] _suite    the suite, when `_in_run` is `false`.
 * @param[in]     _expr     the expression, as written.
 * @param[in]     _spelled  the type or the text, as written; may be
 *                          `nullptr`.
 * @param[in]     _with     the what() a THROWS_WITH check asks for.
 * @param[in]     _file     the check's file.
 * @param[in]     _line     its line.
 * @return `true` when the check held.
 */
inline
bool
throws_record(
    const DTestThrown&    _thrown,
    DTestThrowsKind       _kind,
    bool                  _in_run,
    struct dj_test_suite* _suite,
    const char*           _expr,
    const char*           _spelled,
    const std::string&    _with,
    const char*           _file,
    int                   _line
)
{
    const std::string text = throws_text(_kind,
                                         _expr,
                                         _spelled);
    std::string       message;
    bool              held = false;

    switch (_kind)
    {
        case DTestThrowsKind::any:
            held = (_thrown.caught != DTestCaught::nothing);
            break;
        case DTestThrowsKind::as:
            held = (_thrown.caught == DTestCaught::asked);
            break;
        case DTestThrowsKind::with:
            held = ( (_thrown.caught == DTestCaught::standard) &&
                     (_thrown.what == _with) );
            break;
        case DTestThrowsKind::nothing:
            held = (_thrown.caught == DTestCaught::nothing);
            break;
    }

    // what was found, beside a failure
    if (!held)
    {
        switch (_thrown.caught)
        {
            case DTestCaught::nothing:
                message = "no exception was thrown";
                break;
            case DTestCaught::standard:
                message = (_kind == DTestThrowsKind::with)
                              ? "its what() is \"" + _thrown.what +
                                    "\", not \"" + _with + "\""
                              : "it threw a std::exception whose what() is "
                                "\"" + _thrown.what + "\"";
                break;
            case DTestCaught::asked:
            case DTestCaught::other:
                message = "it threw something that is not a std::exception";
                break;
        }
    }

    const char* const said = (held) ? nullptr : message.c_str();

    return (_in_run) ? d_test_suite_require_msg(held,
                                                text.c_str(),
                                                said,
                                                _file,
                                                _line)
                     : d_test_suite_check_msg(_suite,
                                              held,
                                              text.c_str(),
                                              said,
                                              _file,
                                              _line);
}

// 2.3    throws_unchecked
//------------------------------------------------------------------------------
/**
 * @brief Records an exception check a build without exceptions cannot run:
 *        a note that it was not checked, counting nothing, or, with
 *        D_CFG_TEST_THROWS_UNCHECKED 1, a failed check.
 *
 * @warning Allocates.
 *
 * @param[in]     _kind     what the check asks.
 * @param[in]     _in_run   as for throws_record.
 * @param[in,out] _suite    as for throws_record.
 * @param[in]     _expr     the expression, as written.
 * @param[in]     _spelled  the type or the text, as written; may be
 *                          `nullptr`.
 * @param[in]     _file     the check's file.
 * @param[in]     _line     its line.
 * @return `true` for a note; `false` for a failure.
 */
inline
bool
throws_unchecked(
    DTestThrowsKind       _kind,
    bool                  _in_run,
    struct dj_test_suite* _suite,
    const char*           _expr,
    const char*           _spelled,
    const char*           _file,
    int                   _line
)
{
    const std::string text = throws_text(_kind,
                                         _expr,
                                         _spelled);

#if (D_INTERNAL_TEST_SUITE_THROWS_UNCHECKED == 0)
    (void)_file;
    (void)_line;

    // a note, counting nothing
    if (_in_run)
    {
        (void)d_test_suite_note_current("not checked: %s (this build has no "
                                        "exceptions)",
                                        text.c_str());
    }
    else
    {
        (void)d_test_suite_note(_suite,
                                "not checked: %s (this build has no "
                                "exceptions)",
                                text.c_str());
    }

    return true;
#else
    const char* const said = "not checked: this build has no exceptions";

    return (_in_run) ? d_test_suite_require_msg(false,
                                                text.c_str(),
                                                said,
                                                _file,
                                                _line)
                     : d_test_suite_check_msg(_suite,
                                              false,
                                              text.c_str(),
                                              said,
                                              _file,
                                              _line);
#endif  // D_INTERNAL_TEST_SUITE_THROWS_UNCHECKED == 0
}

NS_END  // test
NS_END  // djinterp


//==============================================================================
// 3.  CHECK MACROS
//==============================================================================

// the macros take an expression, or a type, whole: commas and all
D_ENV_PP_VARIADIC_QUIET_BEGIN

#if D_ENV_CPP98_HAS_EXCEPTION
    // D_INTERNAL_TEST_THROWN
    //   macro: runs `_expr` once and gives what it threw, a std::exception's
    // what() kept.
    #define D_INTERNAL_TEST_THROWN(_expr)                                     \
        ([&]() -> ::djinterp::test::DTestThrown                               \
        {                                                                     \
            ::djinterp::test::DTestThrown d_internal_thrown;                  \
                                                                              \
            try                                                               \
            {                                                                 \
                static_cast<void>(_expr);                                     \
            }                                                                 \
            catch (const std::exception& d_internal_error)                    \
            {                                                                 \
                d_internal_thrown.caught =                                    \
                    ::djinterp::test::DTestCaught::standard;                  \
                d_internal_thrown.what   = d_internal_error.what();           \
            }                                                                 \
            catch (...)                                                       \
            {                                                                 \
                d_internal_thrown.caught =                                    \
                    ::djinterp::test::DTestCaught::other;                     \
            }                                                                 \
                                                                              \
            return d_internal_thrown;                                         \
        }())

    // D_INTERNAL_TEST_THROWN_AS
    //   macro: as D_INTERNAL_TEST_THROWN, with `__VA_ARGS__`, a type, caught
    // first. The type's handler is a try of its own, so a type that is
    // std::exception, or a base of it, is no earlier handler of the same.
    #define D_INTERNAL_TEST_THROWN_AS(_expr, ...)                             \
        ([&]() -> ::djinterp::test::DTestThrown                               \
        {                                                                     \
            ::djinterp::test::DTestThrown d_internal_thrown;                  \
                                                                              \
            try                                                               \
            {                                                                 \
                try                                                           \
                {                                                             \
                    static_cast<void>(_expr);                                 \
                }                                                             \
                catch (const __VA_ARGS__&)                                    \
                {                                                             \
                    d_internal_thrown.caught =                                \
                        ::djinterp::test::DTestCaught::asked;                 \
                }                                                             \
            }                                                                 \
            catch (const std::exception& d_internal_error)                    \
            {                                                                 \
                d_internal_thrown.caught =                                    \
                    ::djinterp::test::DTestCaught::standard;                  \
                d_internal_thrown.what   = d_internal_error.what();           \
            }                                                                 \
            catch (...)                                                       \
            {                                                                 \
                d_internal_thrown.caught =                                    \
                    ::djinterp::test::DTestCaught::other;                     \
            }                                                                 \
                                                                              \
            return d_internal_thrown;                                         \
        }())

    // D_INTERNAL_TEST_THROWS_CHECK
    //   macro: records a check of what `_thrown` caught.
    #define D_INTERNAL_TEST_THROWS_CHECK(_thrown,                             \
                                         _kind,                               \
                                         _in_run,                             \
                                         _suite,                              \
                                         _expr_text,                          \
                                         _spelled,                            \
                                         _with)                               \
        ::djinterp::test::throws_record(                                      \
            (_thrown),                                                        \
            ::djinterp::test::DTestThrowsKind::_kind,                         \
            (_in_run),                                                        \
            (_suite),                                                         \
            (_expr_text),                                                     \
            (_spelled),                                                       \
            std::string(_with),                                               \
            __FILE__,                                                         \
            __LINE__)

    // 3.1
    // D_TEST_EXPECT_THROWS
    //   macro: checks that the expression throws anything; gives the check's
    // result.
    #define D_TEST_EXPECT_THROWS(...)                                         \
        D_INTERNAL_TEST_THROWS_CHECK(D_INTERNAL_TEST_THROWN(__VA_ARGS__),     \
                                     any,                                     \
                                     true,                                    \
                                     nullptr,                                 \
                                     #__VA_ARGS__,                            \
                                     nullptr,                                 \
                                     "")

    // 3.2
    // D_TEST_EXPECT_THROWS_AS
    //   macro: checks that the expression throws the type, the last argument;
    // gives the check's result.
    #define D_TEST_EXPECT_THROWS_AS(_expr, ...)                               \
        D_INTERNAL_TEST_THROWS_CHECK(                                         \
            D_INTERNAL_TEST_THROWN_AS(_expr,                                  \
                                      __VA_ARGS__),                           \
            as,                                                               \
            true,                                                             \
            nullptr,                                                          \
            #_expr,                                                           \
            #__VA_ARGS__,                                                     \
            "")

    // 3.3
    // D_TEST_EXPECT_THROWS_WITH
    //   macro: checks that the expression throws a std::exception whose what()
    // is the text; gives the check's result.
    #define D_TEST_EXPECT_THROWS_WITH(_expr, _text)                           \
        D_INTERNAL_TEST_THROWS_CHECK(D_INTERNAL_TEST_THROWN(_expr),           \
                                     with,                                    \
                                     true,                                    \
                                     nullptr,                                 \
                                     #_expr,                                  \
                                     #_text,                                  \
                                     _text)

    // 3.4
    // D_TEST_EXPECT_NOTHROW
    //   macro: checks that the expression throws nothing; gives the check's
    // result.
    #define D_TEST_EXPECT_NOTHROW(...)                                        \
        D_INTERNAL_TEST_THROWS_CHECK(D_INTERNAL_TEST_THROWN(__VA_ARGS__),     \
                                     nothing,                                 \
                                     true,                                    \
                                     nullptr,                                 \
                                     #__VA_ARGS__,                            \
                                     nullptr,                                 \
                                     "")

    // 3.9
    // D_TEST_CHECK_THROWS
    //   macro: D_TEST_EXPECT_THROWS, recorded in the suite given.
    #define D_TEST_CHECK_THROWS(_suite, ...)                                  \
        D_INTERNAL_TEST_THROWS_CHECK(D_INTERNAL_TEST_THROWN(__VA_ARGS__),     \
                                     any,                                     \
                                     false,                                   \
                                     (_suite),                                \
                                     #__VA_ARGS__,                            \
                                     nullptr,                                 \
                                     "")

    // 3.10
    // D_TEST_CHECK_THROWS_AS
    //   macro: D_TEST_EXPECT_THROWS_AS, recorded in the suite given.
    #define D_TEST_CHECK_THROWS_AS(_suite, _expr, ...)                        \
        D_INTERNAL_TEST_THROWS_CHECK(                                         \
            D_INTERNAL_TEST_THROWN_AS(_expr,                                  \
                                      __VA_ARGS__),                           \
            as,                                                               \
            false,                                                            \
            (_suite),                                                         \
            #_expr,                                                           \
            #__VA_ARGS__,                                                     \
            "")

    // 3.11
    // D_TEST_CHECK_THROWS_WITH
    //   macro: D_TEST_EXPECT_THROWS_WITH, recorded in the suite given.
    #define D_TEST_CHECK_THROWS_WITH(_suite, _expr, _text)                    \
        D_INTERNAL_TEST_THROWS_CHECK(D_INTERNAL_TEST_THROWN(_expr),           \
                                     with,                                    \
                                     false,                                   \
                                     (_suite),                                \
                                     #_expr,                                  \
                                     #_text,                                  \
                                     _text)

    // 3.12
    // D_TEST_CHECK_NOTHROW
    //   macro: D_TEST_EXPECT_NOTHROW, recorded in the suite given.
    #define D_TEST_CHECK_NOTHROW(_suite, ...)                                 \
        D_INTERNAL_TEST_THROWS_CHECK(D_INTERNAL_TEST_THROWN(__VA_ARGS__),     \
                                     nothing,                                 \
                                     false,                                   \
                                     (_suite),                                \
                                     #__VA_ARGS__,                            \
                                     nullptr,                                 \
                                     "")
#else
    // D_INTERNAL_TEST_THROWS_UNCHECKED
    //   macro: an exception check a build without exceptions cannot run: its
    // expression named in an unevaluated operand, so what it uses is used,
    // and the check recorded as throws_unchecked says.
    #define D_INTERNAL_TEST_THROWS_UNCHECKED(_kind,                           \
                                             _in_run,                         \
                                             _suite,                          \
                                             _expr,                           \
                                             _expr_text,                      \
                                             _spelled)                        \
        ( static_cast<void>(sizeof((static_cast<void>(_expr), 0))),           \
          ::djinterp::test::throws_unchecked(                                 \
              ::djinterp::test::DTestThrowsKind::_kind,                       \
              (_in_run),                                                      \
              (_suite),                                                       \
              (_expr_text),                                                   \
              (_spelled),                                                     \
              __FILE__,                                                       \
              __LINE__) )

    #define D_TEST_EXPECT_THROWS(...)                                         \
        D_INTERNAL_TEST_THROWS_UNCHECKED(any,                                 \
                                         true,                                \
                                         nullptr,                             \
                                         (__VA_ARGS__),                       \
                                         #__VA_ARGS__,                        \
                                         nullptr)

    #define D_TEST_EXPECT_THROWS_AS(_expr, ...)                               \
        D_INTERNAL_TEST_THROWS_UNCHECKED(as,                                  \
                                         true,                                \
                                         nullptr,                             \
                                         _expr,                               \
                                         #_expr,                              \
                                         #__VA_ARGS__)

    #define D_TEST_EXPECT_THROWS_WITH(_expr, _text)                           \
        D_INTERNAL_TEST_THROWS_UNCHECKED(with,                                \
                                         true,                                \
                                         nullptr,                             \
                                         _expr,                               \
                                         #_expr,                              \
                                         #_text)

    #define D_TEST_EXPECT_NOTHROW(...)                                        \
        D_INTERNAL_TEST_THROWS_UNCHECKED(nothing,                             \
                                         true,                                \
                                         nullptr,                             \
                                         (__VA_ARGS__),                       \
                                         #__VA_ARGS__,                        \
                                         nullptr)

    #define D_TEST_CHECK_THROWS(_suite, ...)                                  \
        D_INTERNAL_TEST_THROWS_UNCHECKED(any,                                 \
                                         false,                               \
                                         (_suite),                            \
                                         (__VA_ARGS__),                       \
                                         #__VA_ARGS__,                        \
                                         nullptr)

    #define D_TEST_CHECK_THROWS_AS(_suite, _expr, ...)                        \
        D_INTERNAL_TEST_THROWS_UNCHECKED(as,                                  \
                                         false,                               \
                                         (_suite),                            \
                                         _expr,                               \
                                         #_expr,                              \
                                         #__VA_ARGS__)

    #define D_TEST_CHECK_THROWS_WITH(_suite, _expr, _text)                    \
        D_INTERNAL_TEST_THROWS_UNCHECKED(with,                                \
                                         false,                               \
                                         (_suite),                            \
                                         _expr,                               \
                                         #_expr,                              \
                                         #_text)

    #define D_TEST_CHECK_NOTHROW(_suite, ...)                                 \
        D_INTERNAL_TEST_THROWS_UNCHECKED(nothing,                             \
                                         false,                               \
                                         (_suite),                            \
                                         (__VA_ARGS__),                       \
                                         #__VA_ARGS__,                        \
                                         nullptr)
#endif  // D_ENV_CPP98_HAS_EXCEPTION

// 3.5
// D_TEST_REQUIRE_THROWS
//   macro: D_TEST_EXPECT_THROWS, returning false from the test when it fails.
#define D_TEST_REQUIRE_THROWS(...)                                            \
    do                                                                        \
    {                                                                         \
        if (!D_TEST_EXPECT_THROWS(__VA_ARGS__))                               \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    } while (0)

// 3.6
// D_TEST_REQUIRE_THROWS_AS
//   macro: D_TEST_EXPECT_THROWS_AS, returning false from the test when it
// fails.
#define D_TEST_REQUIRE_THROWS_AS(_expr, ...)                                  \
    do                                                                        \
    {                                                                         \
        if (!D_TEST_EXPECT_THROWS_AS(_expr,                                   \
                                     __VA_ARGS__))                            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    } while (0)

// 3.7
// D_TEST_REQUIRE_THROWS_WITH
//   macro: D_TEST_EXPECT_THROWS_WITH, returning false from the test when it
// fails.
#define D_TEST_REQUIRE_THROWS_WITH(_expr, _text)                              \
    do                                                                        \
    {                                                                         \
        if (!D_TEST_EXPECT_THROWS_WITH(_expr,                                 \
                                       _text))                                \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    } while (0)

// 3.8
// D_TEST_REQUIRE_NOTHROW
//   macro: D_TEST_EXPECT_NOTHROW, returning false from the test when it
// fails.
#define D_TEST_REQUIRE_NOTHROW(...)                                           \
    do                                                                        \
    {                                                                         \
        if (!D_TEST_EXPECT_NOTHROW(__VA_ARGS__))                              \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    } while (0)

D_ENV_PP_VARIADIC_QUIET_END

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_THROWS_HPP
