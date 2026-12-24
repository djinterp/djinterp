/*******************************************************************************
* djinterp [parse]                                           css_tests_sheet.cpp
*
*   The stylesheet block: whole stylesheets, their rules and at-rules, the
* recovery from rules that do not parse, and the end of the input.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/css/css_tests_sheet.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.29
*******************************************************************************/

// djinterp
#include "./css_tests.hpp"  // D_CS_CHECK, cs_sheet

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_DJINTERP
NS_TESTING

// cs_rule_name
//   function: the first simple selector's name of _rule's first selector.
static
std::string
cs_rule_name(
    const dc::ast::DCssStyleRule& _rule
)
{
    return _rule.m_selectors.m_selectors[0].m_head.m_simples[0].m_name;
}

/*
tests_css_sheet_rules
  Verifies a stylesheet of plain rules.
  Tests the following:
  - rules keep their order, with their declarations,
  - comments anywhere between tokens are skipped,
  - a leading byte-order mark is skipped,
  - an empty input is an empty sheet.
*/
bool
tests_css_sheet_rules()
{
    const dc::ast::DCssStylesheet sheet =
        cs_sheet("\xEF\xBB\xBF/* c */ a { /* d */ b : c /* e */ ; f: g }\n"
                 "h, i { j: k }");

    D_CS_CHECK(sheet.m_rules.size() == 2u);
    D_CS_CHECK(sheet.m_at_rules.empty());
    D_CS_CHECK(cs_rule_name(sheet.m_rules[0]) == "a");
    D_CS_CHECK(sheet.m_rules[0].m_declarations.size() == 2u);
    D_CS_CHECK(sheet.m_rules[0].m_declarations[0].m_property == "b");
    D_CS_CHECK(sheet.m_rules[0].m_declarations[1].m_property == "f");
    D_CS_CHECK(sheet.m_rules[1].m_selectors.m_selectors.size() == 2u);

    const dc::ast::DCssStylesheet empty = cs_sheet("");

    D_CS_CHECK(empty.m_rules.empty());
    D_CS_CHECK(empty.m_at_rules.empty());

    return true;
}

/*
tests_css_sheet_at_rules
  Verifies at-rules, whose preludes holding a condition in parentheses or
a colon lost the whole at-rule before.
  Tests the following:
  - @import and @charset are statements, with their preludes,
  - @media's prelude keeps its condition as a group, and its block its
    rules,
  - @supports, @page :first and @keyframes read too,
  - @font-face's block holds declarations, its unquoted url() among them.
*/
bool
tests_css_sheet_at_rules()
{
    const dc::ast::DCssStylesheet sheet =
        cs_sheet("@charset \"utf-8\";\n"
                 "@import \"x.css\";\n"
                 "@media screen and (min-width: 600px) { a { b: c } "
                 "d { e: f } }\n"
                 "@supports (display: grid) { g { h: i } }\n"
                 "@page :first { margin: 1in }\n"
                 "@keyframes k { from { a: b } to { a: c } }\n"
                 "@font-face { font-family: x; src: url(a.woff) }");

    D_CS_CHECK(sheet.m_rules.empty());
    D_CS_CHECK(sheet.m_at_rules.size() == 7u);

    const dc::ast::DCssAtRule& charset = sheet.m_at_rules[0];

    D_CS_CHECK(charset.m_name == "charset");
    D_CS_CHECK(!charset.m_has_block);
    D_CS_CHECK(charset.m_prelude[0].m_text == "utf-8");
    D_CS_CHECK(sheet.m_at_rules[1].m_name == "import");

    const dc::ast::DCssAtRule& media = sheet.m_at_rules[2];

    D_CS_CHECK(media.m_name == "media");
    D_CS_CHECK(media.m_has_block);
    D_CS_CHECK(media.m_prelude.size() == 3u);
    D_CS_CHECK(media.m_prelude[1].m_text == "and");

    const dc::ast::DCssValue& condition = media.m_prelude[2];

    D_CS_CHECK(condition.m_kind == dc::ast::DCssValueKindFunction);
    D_CS_CHECK(condition.m_text.empty());
    D_CS_CHECK(condition.m_args.size() == 3u);
    D_CS_CHECK(condition.m_args[0].m_text == "min-width");
    D_CS_CHECK(condition.m_args[1].m_text == ":");
    D_CS_CHECK(condition.m_args[2].m_unit == "px");
    D_CS_CHECK(media.m_rules.size() == 2u);
    D_CS_CHECK(cs_rule_name(media.m_rules[1]) == "d");

    D_CS_CHECK(sheet.m_at_rules[3].m_name == "supports");
    D_CS_CHECK(sheet.m_at_rules[3].m_rules.size() == 1u);

    const dc::ast::DCssAtRule& page = sheet.m_at_rules[4];

    D_CS_CHECK(page.m_prelude.size() == 2u);
    D_CS_CHECK(page.m_prelude[0].m_text == ":");
    D_CS_CHECK(page.m_prelude[1].m_text == "first");
    D_CS_CHECK(page.m_declarations.size() == 1u);
    D_CS_CHECK(sheet.m_at_rules[5].m_rules.size() == 2u);

    const dc::ast::DCssAtRule& font = sheet.m_at_rules[6];

    D_CS_CHECK(font.m_declarations.size() == 2u);
    D_CS_CHECK(font.m_declarations[1].m_property == "src");

    return true;
}

/*
tests_css_sheet_recovery
  Verifies that a rule which does not parse is dropped alone. Inside an
at-rule its neighbours left the at-rule's block before.
  Tests the following:
  - a malformed selector drops its rule, whose block holds several
    declarations, and the next rule stays,
  - a malformed rule inside @media is dropped, and the rules after it stay
    inside the @media,
  - a declaration that does not parse, one with no name and one with an
    empty value, is dropped from its rule alone,
  - a rule of nothing but a stray word inside @media ends nothing early.
*/
bool
tests_css_sheet_recovery()
{
    const dc::ast::DCssStylesheet top =
        cs_sheet("a[x=] { b: c; d: e } f { g: h; i: ; : j; k: l }");

    D_CS_CHECK(top.m_rules.size() == 1u);
    D_CS_CHECK(cs_rule_name(top.m_rules[0]) == "f");
    D_CS_CHECK(top.m_rules[0].m_declarations.size() == 2u);
    D_CS_CHECK(top.m_rules[0].m_declarations[1].m_property == "k");

    const dc::ast::DCssStylesheet nested =
        cs_sheet("@media print { a[x=] { b: c } d { e: f } "
                 "g:not( { h: i } j { k: l } } m { n: o }");

    D_CS_CHECK(nested.m_at_rules.size() == 1u);
    D_CS_CHECK(nested.m_at_rules[0].m_rules.size() == 2u);
    D_CS_CHECK(cs_rule_name(nested.m_at_rules[0].m_rules[0]) == "d");
    D_CS_CHECK(cs_rule_name(nested.m_at_rules[0].m_rules[1]) == "j");
    D_CS_CHECK(nested.m_rules.size() == 1u);
    D_CS_CHECK(cs_rule_name(nested.m_rules[0]) == "m");

    const dc::ast::DCssStylesheet stray =
        cs_sheet("@media print { garbage } p { q: r }");

    D_CS_CHECK(stray.m_at_rules.size() == 1u);
    D_CS_CHECK(stray.m_at_rules[0].m_rules.empty());
    D_CS_CHECK(stray.m_rules.size() == 1u);
    D_CS_CHECK(cs_rule_name(stray.m_rules[0]) == "p");

    return true;
}

/*
tests_css_sheet_end_of_input
  Verifies that a block the input ends inside is closed there, as CSS
closes it; such a rule was dropped before.
  Tests the following:
  - `a { b: c` is a rule with its declaration,
  - an @media the input ends inside keeps its rules.
*/
bool
tests_css_sheet_end_of_input()
{
    const dc::ast::DCssStylesheet rule = cs_sheet("a { b: c");

    D_CS_CHECK(rule.m_rules.size() == 1u);
    D_CS_CHECK(rule.m_rules[0].m_declarations.size() == 1u);
    D_CS_CHECK(rule.m_rules[0].m_declarations[0].m_value[0].m_text == "c");

    const dc::ast::DCssStylesheet media =
        cs_sheet("a { b: c } @media print { d { e: f } ");

    D_CS_CHECK(media.m_rules.size() == 1u);
    D_CS_CHECK(media.m_at_rules.size() == 1u);
    D_CS_CHECK(media.m_at_rules[0].m_rules.size() == 1u);
    D_CS_CHECK(cs_rule_name(media.m_at_rules[0].m_rules[0]) == "d");

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
