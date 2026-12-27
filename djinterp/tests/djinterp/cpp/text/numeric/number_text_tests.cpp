/*******************************************************************************
* djinterp [text]                                          number_text_tests.cpp
*
* The tests of number_text's C++ suite, one after another.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/cpp/text/numeric/number_text_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./number_text_tests.hpp"  // corresponding header

// djinterp
#include "../../../../../inc/djinterp/cpp/text/numeric/number_text.hpp"  // tested
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_TESTING

/*
tests_number_text_texts
  Tests the following:
  - a number in full, by its decimals and its unit
  - a whole number, with the marks that are asked for
  - a large one in a few letters, in the program's words
*/
bool
tests_number_text_texts()
{
    ::djinterp::DNumberText how(1,
                                "km");
    ::dj_number_large words = ::d_number_large_plain();

    D_TEST_EXPECT(sizeof(how) == sizeof(::dj_number_text));
    D_TEST_EXPECT( (how(1234.56) == "1234.6 km") &&
                   (how(-0.01) == "0.0 km") );
    how.group = ",";
    how.unit  = "";
    D_TEST_EXPECT( (how(1234.56) == "1,234.6") &&
                   (how.whole(re_std::int64_t(1234567)) == "1,234,567") );
    D_TEST_EXPECT( (how.brief(12900.0) == "12.9K") &&
                   (how.brief(999.0) == "999.0") );
    words.thousand = " Tsd.";
    D_TEST_EXPECT(how.brief(12000.0,
                            words) == "12 Tsd.");

    const ::dj_number_text& pod = how;

    D_TEST_EXPECT(::djinterp::DNumberText(pod)(2.0) == "2.0");

    return true;
}

NS_END  // testing
NS_END  // djinterp
