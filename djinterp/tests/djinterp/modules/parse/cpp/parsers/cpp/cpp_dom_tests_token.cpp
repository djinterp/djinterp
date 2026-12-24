/*******************************************************************************
* djinterp [parse]                                       cpp_dom_tests_token.cpp
*
*   The generic token: two are equal when their kinds and their values are.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/parse/cpp/parsers/cpp/cpp_dom_tests_token.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

// std
#include <string>  // std::string
// djinterp
#include "cpp_dom_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

/*
tests_token_equality
  Tests the following:
  - tokens of one kind and value are equal, and of another kind or another value
    are not
  - a default token has the kind and the value a default gives
*/
bool
tests_token_equality()
{
    using token_type = ::djinterp::parse::DToken<int, std::string>;

    const token_type word(1, "word");
    const token_type same(1, "word");
    const token_type kind(2, "word");
    const token_type value(1, "other");
    const token_type none;

    return ( (word == same)      &&
             (!(word != same))   &&
             (word != kind)      &&
             (word != value)     &&
             (!(word == value))  &&
             (none == token_type(0, "")) );
}

NS_END  // testing
NS_END  // djinterp
