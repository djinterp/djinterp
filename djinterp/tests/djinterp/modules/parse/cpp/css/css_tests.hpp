/*******************************************************************************
* djinterp [parse]                                                 css_tests.hpp
*
*   The two-faced suite header for parse's CSS parser, matcher and engine
* (css_parser.hpp, css_match.hpp, css_engine.hpp), in DTest's
* DTEST_SPEC_MODE idiom:
*     - normal mode (the section units): the CSS headers, the suite's
*       fixtures and the D_CS_CHECK macro the bodies need;
*     - spec mode (the runner): DTest's C++ face and css_spec(), the
*       module -> block -> test tree.
*   The tests_css_*() declarations are seen by both faces: the section
* units define them, and the spec provider takes their addresses.
*   Every include is a path relative to this file, so a section unit
* compiles with no include directory beyond the one the ladder gives every
* unit. Below C++11, where the CSS headers are empty, this file is empty
* too.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/css/css_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_TESTS_PARSE_CSS_TESTS_HPP
#define DJINTERP_TESTS_PARSE_CSS_TESTS_HPP 1

// the floor the CSS headers have
#include "../../../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::printf
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#ifndef DTEST_SPEC_MODE
#include "../../../../../../inc/djinterp/modules/parse/cpp/parsers/css/css_engine.hpp"  // the parser, matcher and engine
#endif
#ifdef DTEST_SPEC_MODE
#include "../../../../../../inc/djinterp/modules/test/cpp/test_defaults.hpp"  // DModuleSpec, run_module
#endif


NS_DJINTERP
NS_TESTING

#ifdef DTEST_SPEC_MODE
// dt
//   namespace alias: DTest's C++ face, which the spec provider describes the
// suite to.
namespace dt = ::djinterp::test;
#endif

// cs_check_report
//   function: prints a failing check and returns the condition unchanged.
inline
bool
cs_check_report(
    bool        _condition,
    const char* _expression,
    const char* _file,
    int         _line
)
{
    // a check that did not hold says where
    if (!_condition)
    {
        std::printf("    [FAIL] %s:%d\n           %s\n",
                    _file,
                    _line,
                    _expression);
    }

    return _condition;
}

// D_CS_CHECK
//   macro: evaluates a condition once; on failure reports it and returns
// false from the enclosing test. The letters CS are this suite's alone, so
// suites compiled together never collide.
#define D_CS_CHECK(...)                                                       \
    do                                                                        \
    {                                                                         \
        if (!::djinterp::testing::cs_check_report(                            \
                (__VA_ARGS__), #__VA_ARGS__, __FILE__, __LINE__))             \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    }                                                                         \
    while (0)

#ifndef DTEST_SPEC_MODE

// dc
//   namespace alias: the module under test (djinterp::css).
namespace dc = ::djinterp::css;

// cs_selectors
//   function: parses _text whole as a selector list into _out; whether it
// parsed, and to its end.
inline
bool
cs_selectors(
    const char*                _text,
    dc::ast::DCssSelectorList& _out
)
{
    dc::DCssSelectorParser parser;
    parse::DTextParseState state(_text,
                                 std::string(_text).size());
    auto                   result = parser.parse(state);

    // a list that parses, with nothing left after it
    if ( (!result.ok())       ||
         (!state.at_end()) )
    {
        return false;
    }

    _out = result.value();

    return true;
}

// cs_sheet
//   function: parses _text as a stylesheet, which always yields one.
inline
dc::ast::DCssStylesheet
cs_sheet(
    const char* _text
)
{
    return dc::parse_stylesheet(std::string(_text)).value();
}

// cs_declarations
//   function: the declarations of _sheet's one rule, or none when it has
// another number of rules.
inline
std::vector<dc::ast::DCssDeclaration>
cs_declarations(
    const dc::ast::DCssStylesheet& _sheet
)
{
    // a sheet of exactly one rule
    if (_sheet.m_rules.size() != 1u)
    {
        return std::vector<dc::ast::DCssDeclaration>();
    }

    return _sheet.m_rules[0].m_declarations;
}

// cs_matches
//   function: whether the selector list _selector matches _target under
// _options; false for a selector that does not parse.
inline
bool
cs_matches(
    const char*                   _selector,
    const dc::DStyleTargetView&   _target,
    const dc::DStyleMatchOptions& _options
)
{
    dc::ast::DCssSelectorList list;

    // a selector that does not parse matches nothing
    if (!cs_selectors(_selector,
                      list))
    {
        return false;
    }

    return dc::match_selector_list(list,
                                   _target,
                                   _options,
                                   nullptr);
}

// cs_winner
//   function: the text of the first value component the cascade gives
// _property for _target, or "" when nothing gives it one.
inline
std::string
cs_winner(
    const dc::DCssEngine&       _engine,
    const dc::DStyleTargetView& _target,
    const char*                 _property
)
{
    dc::DResolvedPropertyMap resolved;

    _engine.resolve(_target,
                    dc::DStyleMatchOptions(),
                    resolved);

    const auto found = resolved.find(_property);

    // a property nothing sets
    if ( (found == resolved.end())   ||
         (found->second.empty()) )
    {
        return std::string();
    }

    return found->second[0].m_text;
}

#endif  // DTEST_SPEC_MODE

// the tests, which both faces see
bool tests_css_selector_simple_kinds();
bool tests_css_selector_attributes();
bool tests_css_selector_combinators();
bool tests_css_selector_specificity();
bool tests_css_selector_lists();
bool tests_css_selector_malformed();
bool tests_css_selector_comments();
bool tests_css_selector_one_colon();
bool tests_css_value_kinds();
bool tests_css_value_calc();
bool tests_css_value_url();
bool tests_css_value_custom_properties();
bool tests_css_value_important();
bool tests_css_names_escapes();
bool tests_css_names_code_points();
bool tests_css_names_strings();
bool tests_css_names_urls();
bool tests_css_names_case();
bool tests_css_names_cascade();
bool tests_css_names_empty_values();
bool tests_css_sheet_rules();
bool tests_css_sheet_at_rules();
bool tests_css_sheet_recovery();
bool tests_css_sheet_declarations();
bool tests_css_sheet_blocks();
bool tests_css_sheet_end_of_input();
bool tests_css_match_simple();
bool tests_css_match_attributes();
bool tests_css_match_structural();
bool tests_css_match_combinators();
bool tests_css_match_states();
bool tests_css_match_list_specificity();
bool tests_css_engine_cascade();
bool tests_css_engine_declaration_order();
bool tests_css_engine_buckets();
bool tests_css_engine_recompile();

#ifdef DTEST_SPEC_MODE

// css_spec
//   provider: the suite's description: a block per section unit, every test
// named and described. run_module walks it and runs each test once.
inline
dt::DModuleSpec
css_spec()
{
    return dt::DModuleSpec{
        "parse.css",
        "Parse's CSS: the selector, declaration and stylesheet parsers, the "
        "matcher over a host's target views, and the engine's cascade.",
        {
            dt::DBlockSpec{
                "selectors",
                "Selector lists as the selector parser reads them.",
                {
                    { "tests_css_selector_simple_kinds",
                      "Each kind of simple selector parses as its kind, with "
                      "its name.",
                      &tests_css_selector_simple_kinds },
                    { "tests_css_selector_attributes",
                      "The seven attribute operators, quoted and bare values, "
                      "and the i flag.",
                      &tests_css_selector_attributes },
                    { "tests_css_selector_combinators",
                      "A chain keeps its compounds and their combinators in "
                      "order.",
                      &tests_css_selector_combinators },
                    { "tests_css_selector_specificity",
                      "Specificity packs ids, classes and types as 0x00aabbcc.",
                      &tests_css_selector_specificity },
                    { "tests_css_selector_lists",
                      "Comma lists parse each selector; empty members fail.",
                      &tests_css_selector_lists },
                    { "tests_css_selector_malformed",
                      "A simple selector that starts and does not finish "
                      "fails the selector rather than ending it early.",
                      &tests_css_selector_malformed },
                    { "tests_css_selector_comments",
                      "A comment in a selector is nothing.",
                      &tests_css_selector_comments },
                    { "tests_css_selector_one_colon",
                      "CSS 2's four pseudo-elements, with one colon.",
                      &tests_css_selector_one_colon },
                }
            },
            dt::DBlockSpec{
                "values",
                "Declaration values, component by component.",
                {
                    { "tests_css_value_kinds",
                      "Identifiers, numbers with units, percentages, "
                      "strings, hashes, functions and delimiters.",
                      &tests_css_value_kinds },
                    { "tests_css_value_calc",
                      "calc()'s operators and parenthesised groups.",
                      &tests_css_value_calc },
                    { "tests_css_value_url",
                      "url() quoted and unquoted give the same shape.",
                      &tests_css_value_url },
                    { "tests_css_value_custom_properties",
                      "Custom properties and var() read as identifiers "
                      "beginning with two hyphens.",
                      &tests_css_value_custom_properties },
                    { "tests_css_value_important",
                      "!important, spaced or not, in any case.",
                      &tests_css_value_important },
                }
            },
            dt::DBlockSpec{
                "names",
                "Escapes, the names CSS compares without case, and empty "
                "values.",
                {
                    { "tests_css_names_escapes",
                      "Escapes in identifiers, units, hashes and selector "
                      "names read as CSS reads them.",
                      &tests_css_names_escapes },
                    { "tests_css_names_code_points",
                      "Escapes give their code points in UTF-8, and U+FFFD "
                      "for none.",
                      &tests_css_names_code_points },
                    { "tests_css_names_strings",
                      "A string's escapes, and a backslash before a line's "
                      "end joining the lines.",
                      &tests_css_names_strings },
                    { "tests_css_names_urls",
                      "An unquoted URL's escapes; one before a line's end "
                      "fails it.",
                      &tests_css_names_urls },
                    { "tests_css_names_case",
                      "Property, function, at-rule and pseudo names lowered; "
                      "custom, type, class and attribute names kept.",
                      &tests_css_names_case },
                    { "tests_css_names_cascade",
                      "The cascade sees one property however its name is "
                      "cased.",
                      &tests_css_names_cascade },
                    { "tests_css_names_empty_values",
                      "An empty value drops its declaration, but a custom "
                      "property's.",
                      &tests_css_names_empty_values },
                }
            },
            dt::DBlockSpec{
                "stylesheet",
                "Whole stylesheets: rules, at-rules, recovery and the end of "
                "the input.",
                {
                    { "tests_css_sheet_rules",
                      "Rules in order, comments, a BOM and an empty sheet.",
                      &tests_css_sheet_rules },
                    { "tests_css_sheet_at_rules",
                      "Statement and block at-rules, conditions in their "
                      "preludes, nested rules and declarations.",
                      &tests_css_sheet_at_rules },
                    { "tests_css_sheet_recovery",
                      "A rule that does not parse is dropped and the rules "
                      "around it, inside an at-rule too, stay where they are.",
                      &tests_css_sheet_recovery },
                    { "tests_css_sheet_declarations",
                      "A declaration that does not read is dropped whole, in "
                      "a rule and in a style attribute.",
                      &tests_css_sheet_declarations },
                    { "tests_css_sheet_blocks",
                      "What does not parse is dropped to the end of its own "
                      "block.",
                      &tests_css_sheet_blocks },
                    { "tests_css_sheet_end_of_input",
                      "A block the input ends inside is closed there.",
                      &tests_css_sheet_end_of_input },
                }
            },
            dt::DBlockSpec{
                "matching",
                "Selectors against target views a host fills in.",
                {
                    { "tests_css_match_simple",
                      "Types, ids and classes, case-sensitive, and the "
                      "universal selector.",
                      &tests_css_match_simple },
                    { "tests_css_match_attributes",
                      "Each attribute operator's meaning, empty values and "
                      "the i flag.",
                      &tests_css_match_attributes },
                    { "tests_css_match_structural",
                      "The tree-position pseudo-classes the view answers; "
                      ":empty and :nth-child go to the host.",
                      &tests_css_match_structural },
                    { "tests_css_match_combinators",
                      "Child, descendant and sibling combinators, a farther "
                      "ancestor tried when a nearer one fails.",
                      &tests_css_match_combinators },
                    { "tests_css_match_states",
                      "Registered state bits, :not, and the host's callback "
                      "for the rest and for pseudo-elements.",
                      &tests_css_match_states },
                    { "tests_css_match_list_specificity",
                      "A list matches when any member does, giving the "
                      "highest matching specificity.",
                      &tests_css_match_list_specificity },
                }
            },
            dt::DBlockSpec{
                "engine",
                "The compiled stylesheet and its cascade.",
                {
                    { "tests_css_engine_cascade",
                      "!important, then specificity, then order decide.",
                      &tests_css_engine_cascade },
                    { "tests_css_engine_declaration_order",
                      "Every declaration has a rank of its own, so the last "
                      "of a rule's repeated properties wins.",
                      &tests_css_engine_declaration_order },
                    { "tests_css_engine_buckets",
                      "Rules filed by id, class, type and the rest are all "
                      "found for a target.",
                      &tests_css_engine_buckets },
                    { "tests_css_engine_recompile",
                      "compile replaces what the engine held.",
                      &tests_css_engine_recompile },
                }
            },
        }
    };
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TESTS_PARSE_CSS_TESTS_HPP
