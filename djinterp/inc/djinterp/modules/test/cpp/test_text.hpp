/*******************************************************************************
* djinterp [cpp][test]                                             test_text.hpp
*
*   DTest's text checks for C++: check_text compares what a test produced with
* what it should be, line by line, and when they differ, notes where. It is the
* C face's comparison (test_suite.h, 3.6) under a C++ face, so a text check
* gives the same verdict and the same note from C and from C++, which the
* parity tests hold (test_suite_tests_text.cpp).
*   The C face's macros (D_TEST_REQUIRE_TEXT, D_TEST_EXPECT_TEXT and
* D_TEST_CHECK_TEXT) work unchanged in a C++ suite; check_text is for a C++
* test that holds its text in a std::string or a std::string_view.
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
* WHERE A CHECK GOES
* ------------------
*   check_text(name, actual, expected) records its check in the suite being
* run, as the C face's macros do, and outside a spec run answers by its return
* alone, writing a failure to stderr. check_text(suite, name, actual,
* expected) records it in the suite given.
*
* OPTIONS
* -------
*   None.
*
* CONFIGURATION
* -------------
*   None. It needs C++11, and below it is empty; it takes a std::string_view
* from C++17.
*
*
* path:      /inc/djinterp/modules/test/cpp/test_text.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*                                                            revised: 2026.11.22
*******************************************************************************/

#ifndef DJINTERP_TEST_TEXT_HPP
#define DJINTERP_TEST_TEXT_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../../cpp/djinterp.hpp"             // framework root
#include "../c/test_suite.h"                     // dj_test_text, the check

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // std
    #include <string_view>  // std::string_view
#endif

// C++11 and later: below it, a C++ suite uses the C face's macros
#if D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_DJINTERP
NS_TEST

// DTextArg
//   class: one side of a text check, as the C face's dj_test_text. It is made
// implicitly from what a test holds its text in, so check_text takes any of
// them on either side; it owns nothing.
class DTextArg
{
public:
    // a dj_test_text, as test_suite.h's d_test_text_* make it
    DTextArg(const struct dj_test_text& _text) noexcept
        : m_text(_text)
    {}

    // a C string, to its NUL; nullptr is no text, which fails
    DTextArg(const char* _text) noexcept
        : m_text(d_test_text_cstr(_text))
    {}

    // _length bytes from _text; a NUL among them is a byte like any other
    DTextArg(const char*  _text,
             std::size_t  _length) noexcept
        : m_text(d_test_text_buffer(_text, _length))
    {}

    // a std::string's bytes
    DTextArg(const std::string& _text) noexcept
        : m_text(d_test_text_buffer(_text.data(), _text.size()))
    {}

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // a std::string_view's bytes
    DTextArg(std::string_view _text) noexcept
        : m_text(d_test_text_buffer(_text.data(), _text.size()))
    {}
#endif

    // text
    //   the side, as the C face takes it.
    const struct dj_test_text& text() const noexcept
    {
        return m_text;
    }

private:
    struct dj_test_text m_text;
};

// text_file
//   function: a text in a file, read whole, in binary, when it is compared, as
// d_test_text_file; the path must outlive the check.
inline struct dj_test_text
text_file(
    const char* _path
) noexcept
{
    return d_test_text_file(_path);
}

// check_text
//   function: records a check named _name that _actual is _expected, in the
// suite being run (or, outside a spec run, answers alone and writes a failure
// to stderr). Returns whether they are the same.
inline bool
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

inline bool
check_text(
    const std::string& _name,
    DTextArg           _actual,
    DTextArg           _expected
)
{
    return check_text(_name.c_str(), _actual, _expected);
}

// check_text
//   function: as above, in _suite.
inline bool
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
