/*******************************************************************************
* djinterp [text]                                           css_tests_beside.cpp
*
*   The group for css/css_template.hpp beside the CSS parser's records
* (parse's css_ast.hpp), in one translation unit. Both once declared
* DCssDeclaration and DCssStylesheet in djinterp::css, so no unit could
* include both; the parser's records are in djinterp::css::ast now. That this
* unit compiles is half the test; the body checks that each name is its own
* header's, and that both work in it.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/text/css_tests_beside.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./css_tests.hpp"  // corresponding header
// std
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"                               // framework root
#include "../../../../inc/djinterp/cpp/text/css/css_template.hpp"                  // the facades
#include "../../../../inc/djinterp/modules/parse/cpp/parsers/css/css_ast.hpp"  // the parser's records

#if D_ENV_LANG_IS_CPP17_OR_HIGHER


/*
d_tests_css_beside_parser
  The template's facades and the parser's records in one unit, each name its
  own header's.
  Tests the following:
  - css::DCssStylesheet<B> is the template's, css::ast::DCssStylesheet the
    parser's: two types
  - css::DCssDeclaration<B> and css::ast::DCssDeclaration are two types too
  - a facade sheet builds and renders, and a parser's sheet and declaration
    are made, beside each other

*/
void
d_tests_css_beside_parser(void)
{
    typedef djinterp::css::DCssDefaultBackend           backend;
    typedef djinterp::css::DCssStylesheet<backend>      template_sheet;
    typedef djinterp::css::DCssDeclaration<backend>     template_declaration;
    typedef djinterp::css::DCssRule<backend>            template_rule;
    typedef djinterp::css::ast::DCssStylesheet          parsed_sheet;
    typedef djinterp::css::ast::DCssDeclaration         parsed_declaration;

    D_TESTS_TEXT_CHECK((!std::is_same<template_sheet,
                                      parsed_sheet>::value));
    D_TESTS_TEXT_CHECK((!std::is_same<template_declaration,
                                      parsed_declaration>::value));

    template_sheet     sheet;
    template_rule      rule = sheet.add_style_rule("p");
    parsed_sheet       parsed;
    parsed_declaration declaration;

    rule.add_declaration("color",
                         "red");
    declaration.m_property = "color";

    D_TESTS_TEXT_CHECK(sheet.render_to_minified_css() == "p{color:red;}");
    D_TESTS_TEXT_CHECK( (parsed.m_rules.empty())     &&
                        (parsed.m_at_rules.empty()) );
    D_TESTS_TEXT_CHECK( (declaration.m_property == "color")  &&
                        (declaration.m_value.empty())        &&
                        (!declaration.m_important) );

    return;
}


#endif  // C++17
