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
*                                                            revised: 2027.01.01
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
tests_css_sheet_declarations
  Verifies that a declaration which does not read is dropped whole, up to
the `;` that ends it and no further, in a rule and in a style attribute
alike. A `}` in an attribute was never passed before, and the parser never
returned.
  Tests the following:
  - a `;` within brackets, a string, a comment or a URL is not the end: what
    follows it there is no declaration of its own,
  - a word after `!important` drops the declaration,
  - in an attribute a `}` closes nothing: it drops the declaration it stands
    in, alone or among others,
  - in a rule a `}` closes the rule though a bracket is left open, and an
    escaped one is a part of a name.
*/
bool
tests_css_sheet_declarations()
{
    const char* const dropped[] =
    {
        "a: (b; c: d); e: f",
        "a: b(c; d: e; [f; g: h]; i) !; e: f",
        "a: {b; c: d}; e: f",
        "*a: url(b; c: d'e); e: f",
        "a: \"b; c: d\" !; e: f",
        "a /* ; c: d; */ b; e: f",
        "a: b !important c; e: f",
        "}; e: f",
        "a: b} c: d; e: f",
        "}}} a: b; e: f; }"
    };

    // each leaves its last declaration, and that one alone
    for (const char* text : dropped)
    {
        dc::DCssDeclarationParser                   parser;
        const std::vector<dc::ast::DCssDeclaration> declarations =
            parser.parse(std::string(text)).value();

        D_CS_CHECK(declarations.size() == 1u);
        D_CS_CHECK(declarations[0].m_property == "e");
        D_CS_CHECK(declarations[0].m_value[0].m_text == "f");
    }

    dc::DCssDeclarationParser parser;

    D_CS_CHECK(parser.parse(std::string("}")).value().empty());
    D_CS_CHECK(parser.parse(std::string("a: b }")).value().empty());

    const dc::ast::DCssStylesheet sheet =
        cs_sheet("a { b: (c; d: e } f { g: \\}; h: i }");

    D_CS_CHECK(sheet.m_rules.size() == 2u);
    D_CS_CHECK(sheet.m_rules[0].m_declarations.empty());
    D_CS_CHECK(sheet.m_rules[1].m_declarations.size() == 2u);
    D_CS_CHECK(sheet.m_rules[1].m_declarations[0].m_value[0].m_text == "}");

    return true;
}

/*
tests_css_sheet_blocks
  Verifies that what does not parse at the top of a sheet is dropped to the
end of its own block. It ended at the first `}` before, in a string, a
comment or an inner block, and the rule after it went too.
  Tests the following:
  - an at-rule whose prelude does not read is dropped with the rules in its
    block, or to its `;`, and the next rule stays,
  - so does the rule after one whose string or comment holds a `}`,
  - an escape or a comment with a `{` in it does not make an at-rule's
    declarations rules.
*/
bool
tests_css_sheet_blocks()
{
    const char* const dropped[] =
    {
        "@media ! { a { b: c } d { e: f } } p { q: r }",
        "@import !; p { q: r }",
        "a[x=] { b: \"}\" } p { q: r }",
        "a[x=] { /* } */ b: c } p { q: r }"
    };

    // each leaves its last rule, and that one alone
    for (const char* text : dropped)
    {
        const dc::ast::DCssStylesheet sheet = cs_sheet(text);

        D_CS_CHECK(sheet.m_at_rules.empty());
        D_CS_CHECK(sheet.m_rules.size() == 1u);
        D_CS_CHECK(cs_rule_name(sheet.m_rules[0]) == "p");
    }

    const dc::ast::DCssStylesheet font =
        cs_sheet("@font-face { a: \\{; b: c } @page { /* { */ d: e }");

    D_CS_CHECK(font.m_at_rules.size() == 2u);
    D_CS_CHECK(font.m_at_rules[0].m_declarations.size() == 2u);
    D_CS_CHECK(font.m_at_rules[0].m_declarations[0].m_value[0].m_text == "{");
    D_CS_CHECK(font.m_at_rules[1].m_declarations.size() == 1u);

    return true;
}

/*
tests_css_sheet_end_of_input
  Verifies that a block the input ends inside is closed there, as CSS
closes it; such a rule was dropped before.
  Tests the following:
  - `a { b: c` is a rule with its declaration,
  - an @media the input ends inside keeps its rules,
  - so are a call, a URL and a string the input ends inside closed there, in
    a rule and in a style attribute.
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

    const dc::ast::DCssStylesheet call = cs_sheet("a { b: c(1, d(2");

    D_CS_CHECK(call.m_rules.size() == 1u);
    D_CS_CHECK(call.m_rules[0].m_declarations.size() == 1u);
    D_CS_CHECK(call.m_rules[0].m_declarations[0].m_value[0].m_args.size()
                   == 3u);

    dc::DCssDeclarationParser                   parser;
    const std::vector<dc::ast::DCssDeclaration> url    =
        parser.parse(std::string("a: url(b.png")).value();
    const std::vector<dc::ast::DCssDeclaration> string =
        parser.parse(std::string("a: 'b c")).value();

    D_CS_CHECK(url.size() == 1u);
    D_CS_CHECK(url[0].m_value[0].m_args[0].m_text == "b.png");
    D_CS_CHECK(string.size() == 1u);
    D_CS_CHECK(string[0].m_value[0].m_text == "b c");

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
