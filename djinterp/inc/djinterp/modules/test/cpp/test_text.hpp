/*******************************************************************************
* djinterp [test]                                                  test_text.hpp
*
* DTest's text checks, for the C++ face.
*   check_text compares what a test produced with what it should be, line by
* line, and when they differ, notes where. It is the C face's comparison
* (test_suite.h, 3.6) under a C++ face, so a text check gives the same verdict
* and the same note from C and from C++, which the parity tests hold
* (test_suite_tests_text.cpp).
*
*   The C face's macros (D_TEST_REQUIRE_TEXT, D_TEST_EXPECT_TEXT and
* D_TEST_CHECK_TEXT) work unchanged in a C++ suite; check_text is for a C++
* test that holds its text in a std::string or a std::string_view.
*
*   Where a check goes. check_text(name, actual, expected) records its check in
* the suite being run, as the C face's macros do, and outside a spec run
* answers by its return alone, writing a failure to stderr. check_text(suite,
* name, actual, expected) records it in the suite given.
*
*   C++11 or later; below it this header is empty, and a C++ suite uses the C
* face's macros. It takes a std::string_view from C++17.
*
* HOW TO USE
* ----------
*     std::string written = render(frame);
*
*     djinterp::test::check_text("the frame", written, "frame  2  shell\n");
*     djinterp::test::check_text("the report",
*                                written,
*                                djinterp::test::text_file("report.txt"));
*
*   Either side is a std::string_view (from C++17), a std::string, a C
* string, a pointer and a length (DTextArg(data, size)), or a dj_test_text. A
* side's bytes must outlive the call. The check's name is copied, as the C
* face copies it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A check takes what it
* compares, and nothing else.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_text.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ONE SIDE OF A CHECK
    -------------------
    1.  DTextArg
    2.  text_file
2.  THE CHECK
    ---------
    1.  check_text
*/

#ifndef DJINTERP_TEST_TEXT_HPP
#define DJINTERP_TEST_TEXT_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../../../env/env.h"         // D_ENV_LANG_*
#include "../c/test_suite.h"          // dj_test_text, the check

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // std
    #include <string_view>  // std::string_view
#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

// C++11 and later: below it, a C++ suite uses the C face's macros
#if D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  ONE SIDE OF A CHECK
//==============================================================================

// 1.1    DTextArg
//------------------------------------------------------------------------------
// DTextArg
//   class: one side of a text check, as the C face's dj_test_text. It is made
// implicitly from what a test holds its text in, so check_text takes any of
// them on either side; it owns nothing.
class DTextArg
{
public:
    /**
     * @brief Takes a dj_test_text, as test_suite.h's d_test_text_* make it.
     *
     * @param[in] _text  the side.
     */
    DTextArg(
        const struct dj_test_text& _text
    ) noexcept
        : m_text(_text)
    {}

    /**
     * @brief Takes a C string, to its NUL.
     *
     * @param[in] _text  the string; nullptr is no text, which fails.
     */
    DTextArg(
        const char* _text
    ) noexcept
        : m_text(d_test_text_cstr(_text))
    {}

    /**
     * @brief Takes `_length` bytes from `_text`.
     *
     * @param[in] _text    the bytes; a NUL among them is a byte like any
     *                     other.
     * @param[in] _length  how many.
     */
    DTextArg(
        const char* _text,
        std::size_t _length
    ) noexcept
        : m_text(d_test_text_buffer(_text,
                                    _length))
    {}

    /**
     * @brief Takes a std::string's bytes.
     *
     * @param[in] _text  the string; it must outlive the check.
     */
    DTextArg(
        const std::string& _text
    ) noexcept
        : m_text(d_test_text_buffer(_text.data(),
                                    _text.size()))
    {}

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

    /**
     * @brief Takes a std::string_view's bytes.
     *
     * @param[in] _text  the view; its bytes must outlive the check.
     */
    DTextArg(
        std::string_view _text
    ) noexcept
        : m_text(d_test_text_buffer(_text.data(),
                                    _text.size()))
    {}

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

    /**
     * @brief Gives the side, as the C face takes it.
     *
     * @return the side.
     */
    const struct dj_test_text& text() const noexcept
    {
        return m_text;
    }

private:
    struct dj_test_text m_text;
};

// 1.2    text_file
//------------------------------------------------------------------------------

/**
 * @brief Names a text in a file, read whole, in binary, when it is compared,
 *        as d_test_text_file.
 *
 * @param[in] _path  the file's path; it must outlive the check.
 * @return the side.
 */
inline
struct dj_test_text
text_file(
    const char* _path
) noexcept
{
    return d_test_text_file(_path);
}


//==============================================================================
// 2.  THE CHECK
//==============================================================================

// 2.1    check_text
//------------------------------------------------------------------------------

/**
 * @brief Records a check named `_name` that `_actual` is `_expected`, in the
 *        suite being run.
 *
 * @note Outside a spec run it answers alone, and writes a failure to stderr.
 *
 * @param[in] _name      the check's name; copied.
 * @param[in] _actual    what the test produced.
 * @param[in] _expected  what it should be.
 * @return `true` when they are the same.
 */
inline
bool
check_text(
    const char* _name,
    DTextArg    _actual,
    DTextArg    _expected
)
{
    return d_test_suite_check_text(NULL,
                                   _name,
                                   _actual.text(),
                                   _expected.text());
}

/**
 * @brief check_text, for a name held in a std::string.
 *
 * @param[in] _name      the check's name; copied.
 * @param[in] _actual    what the test produced.
 * @param[in] _expected  what it should be.
 * @return `true` when they are the same.
 */
inline
bool
check_text(
    const std::string& _name,
    DTextArg           _actual,
    DTextArg           _expected
)
{
    return check_text(_name.c_str(),
                      _actual,
                      _expected);
}

/**
 * @brief Records a check named `_name` that `_actual` is `_expected`, in
 *        `_suite`.
 *
 * @param[in,out] _suite     the suite the check is recorded in.
 * @param[in]     _name      the check's name; copied.
 * @param[in]     _actual    what the test produced.
 * @param[in]     _expected  what it should be.
 * @return `true` when they are the same.
 */
inline
bool
check_text(
    struct dj_test_suite* _suite,
    const char*           _name,
    DTextArg              _actual,
    DTextArg              _expected
)
{
    return d_test_suite_check_text(_suite,
                                   _name,
                                   _actual.text(),
                                   _expected.text());
}

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_TEXT_HPP
