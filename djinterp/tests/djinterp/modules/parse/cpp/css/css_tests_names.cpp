/*******************************************************************************
* djinterp [parse]                                           css_tests_names.cpp
*
*   The names block: escapes in identifiers, hashes, strings and URLs, the
* names CSS compares without case, and declarations whose value is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/css/css_tests_names.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/

// djinterp
#include "./css_tests.hpp"  // D_CS_CHECK, cs_sheet, cs_selectors, cs_winner

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_DJINTERP
NS_TESTING

// D_INTERNAL_CS_FFFD
//   constant: U+FFFD, the replacement character, in UTF-8.
#define D_INTERNAL_CS_FFFD "\xEF\xBF\xBD"

// cs_value_text
//   function: the text of the first value component of _text's one
// declaration, or "" when it has another number of declarations or no
// value.
static
std::string
cs_value_text(
    const char* _text
)
{
    const std::vector<dc::ast::DCssDeclaration> declarations =
        cs_declarations(cs_sheet(_text));

    // one declaration, with a value
    if ( (declarations.size() != 1u)          ||
         (declarations[0].m_value.empty()) )
    {
        return std::string();
    }

    return declarations[0].m_value[0].m_text;
}

/*
tests_css_names_escapes
  Verifies that escapes in identifiers and hashes are read as CSS reads
them. They were kept as written before, so `.a\:b` was no selector and
`\41` was not `A`.
  Tests the following:
  - a hex escape, and the one space after it, stand for its code point,
  - six hex digits end an escape with no space after them,
  - a character that is not a hex digit stands for itself,
  - an escape may begin an identifier, and may follow its leading hyphen,
  - a number's unit and a hash read their escapes,
  - a class, an id and a type name read theirs.
*/
bool
tests_css_names_escapes()
{
    D_CS_CHECK(cs_value_text("a { b: \\41 x }") == "Ax");
    D_CS_CHECK(cs_value_text("a { b: \\000041x }") == "Ax");
    D_CS_CHECK(cs_value_text("a { b: x\\:y }") == "x:y");
    D_CS_CHECK(cs_value_text("a { b: \\31 0px }") == "10px");
    D_CS_CHECK(cs_value_text("a { b: -\\61 b }") == "-ab");
    D_CS_CHECK(cs_value_text("a { b: #\\66 ff }") == "fff");

    const std::vector<dc::ast::DCssDeclaration> unit =
        cs_declarations(cs_sheet("a { b: 2\\70 x }"));

    D_CS_CHECK(unit.size() == 1u);
    D_CS_CHECK(unit[0].m_value.size() == 1u);
    D_CS_CHECK(unit[0].m_value[0].m_kind == dc::ast::DCssValueKindNumber);
    D_CS_CHECK(unit[0].m_value[0].m_unit == "px");

    dc::ast::DCssSelectorList list;

    D_CS_CHECK(cs_selectors("\\64 iv.a\\:b#\\31 23", list));

    const std::vector<dc::ast::DCssSimpleSelector>& simples =
        list.m_selectors[0].m_head.m_simples;

    D_CS_CHECK(simples.size() == 3u);
    D_CS_CHECK(simples[0].m_kind == dc::ast::DCssSimpleKindType);
    D_CS_CHECK(simples[0].m_name == "div");
    D_CS_CHECK(simples[1].m_kind == dc::ast::DCssSimpleKindClass);
    D_CS_CHECK(simples[1].m_name == "a:b");
    D_CS_CHECK(simples[2].m_kind == dc::ast::DCssSimpleKindId);
    D_CS_CHECK(simples[2].m_name == "123");

    return true;
}

/*
tests_css_names_code_points
  Verifies the code points escapes stand for, written in UTF-8.
  Tests the following:
  - escapes below U+80, U+800 and U+10000, and above, give one, two,
    three and four bytes,
  - zero, a surrogate and a number past U+10FFFF give U+FFFD,
  - a backslash the input ends after gives U+FFFD.
*/
bool
tests_css_names_code_points()
{
    D_CS_CHECK(cs_value_text("a { b: \\7a }") == "z");
    D_CS_CHECK(cs_value_text("a { b: \\e9 }") == "\xC3\xA9");
    D_CS_CHECK(cs_value_text("a { b: \\20AC }") == "\xE2\x82\xAC");
    D_CS_CHECK(cs_value_text("a { b: \\1F600 }") == "\xF0\x9F\x98\x80");
    D_CS_CHECK(cs_value_text("a { b: \\0 }") == D_INTERNAL_CS_FFFD);
    D_CS_CHECK(cs_value_text("a { b: \\D800 }") == D_INTERNAL_CS_FFFD);
    D_CS_CHECK(cs_value_text("a { b: \\110000 }") == D_INTERNAL_CS_FFFD);
    D_CS_CHECK(cs_value_text("a { b: c\\") == ("c" D_INTERNAL_CS_FFFD));

    return true;
}

/*
tests_css_names_strings
  Verifies escapes in strings. A backslash took the character after it as
itself before, so `\41` was `41` and a backslash before a line's end kept
the line feed.
  Tests the following:
  - a hex escape, and the space after it, stand for its code point,
  - a backslash before a line feed, before a carriage return and line
    feed, and before a form feed joins the two lines,
  - an escaped quote stands for itself,
  - a carriage return with no backslash before it fails the string.
*/
bool
tests_css_names_strings()
{
    D_CS_CHECK(cs_value_text("a { b: \"x\\41 y\" }") == "xAy");
    D_CS_CHECK(cs_value_text("a { b: \"x\\\ny\" }") == "xy");
    D_CS_CHECK(cs_value_text("a { b: \"x\\\r\ny\" }") == "xy");
    D_CS_CHECK(cs_value_text("a { b: \"x\\\fy\" }") == "xy");
    D_CS_CHECK(cs_value_text("a { b: 'it\\'s' }") == "it's");

    const dc::ast::DCssStylesheet broken = cs_sheet("a { b: \"x\ry\" }");

    D_CS_CHECK(broken.m_rules.size() == 1u);
    D_CS_CHECK(broken.m_rules[0].m_declarations.empty());

    return true;
}

/*
tests_css_names_urls
  Verifies escapes in unquoted URLs, which failed the URL before.
  Tests the following:
  - an escaped `)`, space and quote stand for themselves,
  - a hex escape stands for its code point,
  - a backslash before a line's end fails the URL, and its declaration.
*/
bool
tests_css_names_urls()
{
    const std::vector<dc::ast::DCssDeclaration> declarations =
        cs_declarations(cs_sheet("a { b: url(x\\)y) url(p\\ q) "
                                 "url(m\\\"n) url(\\66 oo) }"));

    D_CS_CHECK(declarations.size() == 1u);

    const dc::ast::DCssValueList& values = declarations[0].m_value;

    D_CS_CHECK(values.size() == 4u);
    D_CS_CHECK(values[0].m_kind == dc::ast::DCssValueKindFunction);
    D_CS_CHECK(values[0].m_text == "url");
    D_CS_CHECK(values[0].m_args.size() == 1u);
    D_CS_CHECK(values[0].m_args[0].m_text == "x)y");
    D_CS_CHECK(values[1].m_args[0].m_text == "p q");
    D_CS_CHECK(values[2].m_args[0].m_text == "m\"n");
    D_CS_CHECK(values[3].m_args[0].m_text == "foo");

    const dc::ast::DCssStylesheet broken =
        cs_sheet("a { b: url(x\\\ny); c: d }");

    D_CS_CHECK(broken.m_rules.size() == 1u);
    D_CS_CHECK(broken.m_rules[0].m_declarations.size() == 1u);
    D_CS_CHECK(broken.m_rules[0].m_declarations[0].m_property == "c");

    return true;
}

/*
tests_css_names_case
  Verifies the names CSS compares without case. They were kept as written
before, so `:HOVER` matched nothing and `:NOT(` negated nothing.
  Tests the following:
  - a property's name is lowered, and a custom property's kept,
  - a function's name is lowered, url( too, and a custom function's kept,
  - an identifier in a value keeps its case,
  - an at-rule's name is lowered,
  - a pseudo-class's and a pseudo-element's names are lowered, and `:NOT(`
    negates,
  - type, class and attribute names keep their case.
*/
bool
tests_css_names_case()
{
    const std::vector<dc::ast::DCssDeclaration> declarations =
        cs_declarations(cs_sheet("a { COLOR: Red; --Main: Blue; "
                                 "B: RGB(1) URL(x) --Mix(y) }"));

    D_CS_CHECK(declarations.size() == 3u);
    D_CS_CHECK(declarations[0].m_property == "color");
    D_CS_CHECK(declarations[0].m_value[0].m_text == "Red");
    D_CS_CHECK(declarations[1].m_property == "--Main");
    D_CS_CHECK(declarations[2].m_property == "b");

    const dc::ast::DCssValueList& values = declarations[2].m_value;

    D_CS_CHECK(values.size() == 3u);
    D_CS_CHECK(values[0].m_text == "rgb");
    D_CS_CHECK(values[1].m_text == "url");
    D_CS_CHECK(values[1].m_args[0].m_text == "x");
    D_CS_CHECK(values[2].m_text == "--Mix");

    const dc::ast::DCssStylesheet media =
        cs_sheet("@MEDIA print { p { q: r } }");

    D_CS_CHECK(media.m_at_rules.size() == 1u);
    D_CS_CHECK(media.m_at_rules[0].m_name == "media");

    dc::ast::DCssSelectorList list;

    D_CS_CHECK(cs_selectors("P.Q[DATA-X]:HOVER:NOT(.R)::BEFORE", list));

    const std::vector<dc::ast::DCssSimpleSelector>& simples =
        list.m_selectors[0].m_head.m_simples;

    D_CS_CHECK(simples.size() == 6u);
    D_CS_CHECK(simples[0].m_name == "P");
    D_CS_CHECK(simples[1].m_name == "Q");
    D_CS_CHECK(simples[2].m_name == "DATA-X");
    D_CS_CHECK(simples[3].m_name == "hover");
    D_CS_CHECK(simples[4].m_name == "not");
    D_CS_CHECK(simples[4].m_negated != nullptr);
    D_CS_CHECK(simples[4].m_negated->m_simples[0].m_name == "R");
    D_CS_CHECK(simples[5].m_kind == dc::ast::DCssSimpleKindPseudoElement);
    D_CS_CHECK(simples[5].m_name == "before");

    return true;
}

/*
tests_css_names_cascade
  Verifies that the cascade sees one property however its name is cased.
`COLOR` and `color` were two properties before, and both were resolved.
  Tests the following:
  - a later `color` beats an earlier `COLOR` of the same specificity,
  - an !important `Color` beats a later `color`,
  - a custom property's case still tells two apart.
*/
bool
tests_css_names_cascade()
{
    dc::DCssEngine       engine;
    dc::DStyleTargetView target;

    target.m_type_name = "p";
    engine.compile(cs_sheet("p { COLOR: red } "
                            "p { color: blue; --X: one; --x: two }"));

    D_CS_CHECK(cs_winner(engine, target, "color") == "blue");
    D_CS_CHECK(cs_winner(engine, target, "COLOR").empty());
    D_CS_CHECK(cs_winner(engine, target, "--X") == "one");
    D_CS_CHECK(cs_winner(engine, target, "--x") == "two");

    engine.compile(cs_sheet("p { Color: red !important } "
                            "p { color: blue }"));

    D_CS_CHECK(cs_winner(engine, target, "color") == "red");

    return true;
}

/*
tests_css_names_empty_values
  Verifies that a declaration whose value is empty is dropped, as no
property's grammar takes one, and that a custom property's is kept, as its
value may be empty. Both were kept before.
  Tests the following:
  - a value of nothing, of a comment and of spaces is dropped, before `;`
    and before `}`,
  - `!important` with no value before it is dropped,
  - `--x:` and `--y: !important` are kept, with no value,
  - the declarations around them stay, in order.
*/
bool
tests_css_names_empty_values()
{
    const std::vector<dc::ast::DCssDeclaration> declarations =
        cs_declarations(cs_sheet("a { b:; c: /* note */ ; d: e; "
                                 "f: !important; --x:; --y: !important; "
                                 "g:   }"));

    D_CS_CHECK(declarations.size() == 3u);
    D_CS_CHECK(declarations[0].m_property == "d");
    D_CS_CHECK(declarations[1].m_property == "--x");
    D_CS_CHECK(declarations[1].m_value.empty());
    D_CS_CHECK(!declarations[1].m_important);
    D_CS_CHECK(declarations[2].m_property == "--y");
    D_CS_CHECK(declarations[2].m_value.empty());
    D_CS_CHECK(declarations[2].m_important);

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
