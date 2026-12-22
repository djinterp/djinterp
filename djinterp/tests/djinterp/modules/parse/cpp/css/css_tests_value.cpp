/*******************************************************************************
* djinterp [parse]                                           css_tests_value.cpp
*
*   The values block: declaration values, component by component.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/css/css_tests_value.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

// djinterp
#include "./css_tests.hpp"  // D_CS_CHECK, cs_sheet, cs_declarations

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_DJINTERP
NS_TESTING

/*
tests_css_value_kinds
  Verifies each kind of value component.
  Tests the following:
  - an identifier, and a number with and without its unit,
  - a negative number, one with a sign and no integer part, and one with
    an exponent,
  - a percentage, a string with an escaped quote, and a hash,
  - a function whose arguments hold delimiters,
  - `/` and `,` between components.
*/
bool
tests_css_value_kinds()
{
    const std::vector<dc::ast::DCssDeclaration> declarations =
        cs_declarations(cs_sheet("a { b: c 12px -3em +.5 1e3px 50% "
                                 "\"x\\\"y\" #fff rgb(1, 2, 3) 1/2 }"));

    D_CS_CHECK(declarations.size() == 1u);

    const dc::ast::DCssValueList& values = declarations[0].m_value;

    D_CS_CHECK(values.size() == 12u);
    D_CS_CHECK(values[0].m_kind == dc::ast::DCssValueKindIdent);
    D_CS_CHECK(values[0].m_text == "c");
    D_CS_CHECK(values[1].m_kind == dc::ast::DCssValueKindNumber);
    D_CS_CHECK(values[1].m_number == 12.0);
    D_CS_CHECK(values[1].m_unit == "px");
    D_CS_CHECK(values[2].m_number == -3.0);
    D_CS_CHECK(values[2].m_unit == "em");
    D_CS_CHECK(values[3].m_number == 0.5);
    D_CS_CHECK(values[3].m_unit.empty());
    D_CS_CHECK(values[4].m_number == 1000.0);
    D_CS_CHECK(values[4].m_unit == "px");
    D_CS_CHECK(values[5].m_kind == dc::ast::DCssValueKindPercentage);
    D_CS_CHECK(values[5].m_number == 50.0);
    D_CS_CHECK(values[6].m_kind == dc::ast::DCssValueKindString);
    D_CS_CHECK(values[6].m_text == "x\"y");
    D_CS_CHECK(values[7].m_kind == dc::ast::DCssValueKindHash);
    D_CS_CHECK(values[7].m_text == "fff");
    D_CS_CHECK(values[8].m_kind == dc::ast::DCssValueKindFunction);
    D_CS_CHECK(values[8].m_text == "rgb");
    D_CS_CHECK(values[8].m_args.size() == 5u);
    D_CS_CHECK(values[8].m_args[1].m_kind == dc::ast::DCssValueKindDelim);
    D_CS_CHECK(values[8].m_args[1].m_text == ",");
    D_CS_CHECK(values[9].m_number == 1.0);
    D_CS_CHECK(values[10].m_kind == dc::ast::DCssValueKindDelim);
    D_CS_CHECK(values[10].m_text == "/");
    D_CS_CHECK(values[11].m_number == 2.0);

    return true;
}

/*
tests_css_value_calc
  Verifies calc()'s operators and parenthesised groups, which lost their
whole declaration before.
  Tests the following:
  - `calc(100% - 10px)` is a function of three components, the middle
    one the delimiter `-`,
  - `+` and `*` are delimiters too,
  - a group in parentheses is a function with an empty name,
  - `-` before a digit is still a sign, and before a letter an
    identifier's.
*/
bool
tests_css_value_calc()
{
    std::vector<dc::ast::DCssDeclaration> declarations =
        cs_declarations(cs_sheet("a { b: calc(100% - 10px) }"));

    D_CS_CHECK(declarations.size() == 1u);

    const dc::ast::DCssValue& calc = declarations[0].m_value[0];

    D_CS_CHECK(calc.m_kind == dc::ast::DCssValueKindFunction);
    D_CS_CHECK(calc.m_text == "calc");
    D_CS_CHECK(calc.m_args.size() == 3u);
    D_CS_CHECK(calc.m_args[0].m_kind == dc::ast::DCssValueKindPercentage);
    D_CS_CHECK(calc.m_args[1].m_kind == dc::ast::DCssValueKindDelim);
    D_CS_CHECK(calc.m_args[1].m_text == "-");
    D_CS_CHECK(calc.m_args[2].m_number == 10.0);

    declarations = cs_declarations(
        cs_sheet("a { b: calc((1px + 2px) * -3) -x }"));

    D_CS_CHECK(declarations.size() == 1u);
    D_CS_CHECK(declarations[0].m_value.size() == 2u);

    const dc::ast::DCssValue& nested = declarations[0].m_value[0];

    D_CS_CHECK(nested.m_args.size() == 3u);
    D_CS_CHECK(nested.m_args[0].m_kind == dc::ast::DCssValueKindFunction);
    D_CS_CHECK(nested.m_args[0].m_text.empty());
    D_CS_CHECK(nested.m_args[0].m_args.size() == 3u);
    D_CS_CHECK(nested.m_args[0].m_args[1].m_text == "+");
    D_CS_CHECK(nested.m_args[1].m_text == "*");
    D_CS_CHECK(nested.m_args[2].m_number == -3.0);
    D_CS_CHECK(declarations[0].m_value[1].m_kind ==
               dc::ast::DCssValueKindIdent);
    D_CS_CHECK(declarations[0].m_value[1].m_text == "-x");

    return true;
}

/*
tests_css_value_url
  Verifies url(), whose unquoted form lost its declaration before.
  Tests the following:
  - `url(a.woff)` and `url("a.woff")` are the same: a url function with
    one string argument,
  - spaces around an unquoted URL are not part of it,
  - `URL(` is url( in any case,
  - an unquoted URL with a space or a quote inside fails its declaration
    alone.
*/
bool
tests_css_value_url()
{
    const char* const forms[] =
    {
        "a { src: url(a.woff) }",
        "a { src: url(\"a.woff\") }",
        "a { src: url(  a.woff  ) }",
        "a { src: URL(a.woff) }"
    };

    // each form gives the same shape
    for (const char* form : forms)
    {
        const std::vector<dc::ast::DCssDeclaration> declarations =
            cs_declarations(cs_sheet(form));

        D_CS_CHECK(declarations.size() == 1u);

        const dc::ast::DCssValue& url = declarations[0].m_value[0];

        D_CS_CHECK(url.m_kind == dc::ast::DCssValueKindFunction);
        D_CS_CHECK(url.m_args.size() == 1u);
        D_CS_CHECK(url.m_args[0].m_kind == dc::ast::DCssValueKindString);
        D_CS_CHECK(url.m_args[0].m_text == "a.woff");
    }

    const std::vector<dc::ast::DCssDeclaration> broken =
        cs_declarations(cs_sheet("a { src: url(a b); c: d }"));

    D_CS_CHECK(broken.size() == 1u);
    D_CS_CHECK(broken[0].m_property == "c");

    return true;
}

/*
tests_css_value_custom_properties
  Verifies custom properties, whose names begin with two hyphens, and
var(), which lost their declarations before.
  Tests the following:
  - `--x: 1px` is a declaration of the property `--x`,
  - `var(--x)` is a function whose argument is the identifier `--x`,
  - var()'s fallback follows a comma.
*/
bool
tests_css_value_custom_properties()
{
    const std::vector<dc::ast::DCssDeclaration> declarations =
        cs_declarations(cs_sheet("a { --x: 1px; b: var(--x, 2px) }"));

    D_CS_CHECK(declarations.size() == 2u);
    D_CS_CHECK(declarations[0].m_property == "--x");
    D_CS_CHECK(declarations[0].m_value[0].m_number == 1.0);
    D_CS_CHECK(declarations[1].m_value[0].m_text == "var");

    const dc::ast::DCssValueList& args = declarations[1].m_value[0].m_args;

    D_CS_CHECK(args.size() == 3u);
    D_CS_CHECK(args[0].m_kind == dc::ast::DCssValueKindIdent);
    D_CS_CHECK(args[0].m_text == "--x");
    D_CS_CHECK(args[1].m_text == ",");
    D_CS_CHECK(args[2].m_unit == "px");

    return true;
}

/*
tests_css_value_important
  Verifies !important.
  Tests the following:
  - `!important` and `! important` set the flag and leave the value,
  - its case does not matter, as in CSS,
  - any other word after `!` fails its declaration alone.
*/
bool
tests_css_value_important()
{
    const std::vector<dc::ast::DCssDeclaration> declarations =
        cs_declarations(cs_sheet("a { b: c !important; d: e ! important; "
                                 "f: g !IMPORTANT; h: i !foo; j: k }"));

    D_CS_CHECK(declarations.size() == 4u);
    D_CS_CHECK(declarations[0].m_important);
    D_CS_CHECK(declarations[0].m_value.size() == 1u);
    D_CS_CHECK(declarations[0].m_value[0].m_text == "c");
    D_CS_CHECK(declarations[1].m_important);
    D_CS_CHECK(declarations[2].m_important);
    D_CS_CHECK(declarations[3].m_property == "j");
    D_CS_CHECK(!declarations[3].m_important);

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
