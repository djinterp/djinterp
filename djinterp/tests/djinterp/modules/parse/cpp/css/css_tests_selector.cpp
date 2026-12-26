/*******************************************************************************
* djinterp [parse]                                        css_tests_selector.cpp
*
*   The selectors block: selector lists as DCssSelectorParser reads them.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/css/css_tests_selector.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/

// djinterp
#include "./css_tests.hpp"  // D_CS_CHECK, cs_selectors

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_DJINTERP
NS_TESTING

/*
tests_css_selector_simple_kinds
  Verifies that each kind of simple selector parses as its kind.
  Tests the following:
  - `*` is the universal selector, with no name,
  - a type, an id and a class keep their names, cases as written,
  - `[c]` is an attribute presence test,
  - `:hover` is a pseudo-class and `::before` a pseudo-element,
  - `:nth-child(2n+1)` keeps its argument's text,
  - `:not(.x)` holds the compound it negates.
*/
bool
tests_css_selector_simple_kinds()
{
    dc::ast::DCssSelectorList list;

    D_CS_CHECK(cs_selectors("*", list));
    D_CS_CHECK(list.m_selectors.size() == 1u);
    D_CS_CHECK(list.m_selectors[0].m_head.m_simples.size() == 1u);
    D_CS_CHECK(list.m_selectors[0].m_head.m_simples[0].m_kind ==
               dc::ast::DCssSimpleKindUniversal);

    D_CS_CHECK(cs_selectors("DIV#Go.b[c]:hover::before", list));

    const std::vector<dc::ast::DCssSimpleSelector>& simples =
        list.m_selectors[0].m_head.m_simples;

    D_CS_CHECK(simples.size() == 6u);
    D_CS_CHECK(simples[0].m_kind == dc::ast::DCssSimpleKindType);
    D_CS_CHECK(simples[0].m_name == "DIV");
    D_CS_CHECK(simples[1].m_kind == dc::ast::DCssSimpleKindId);
    D_CS_CHECK(simples[1].m_name == "Go");
    D_CS_CHECK(simples[2].m_kind == dc::ast::DCssSimpleKindClass);
    D_CS_CHECK(simples[2].m_name == "b");
    D_CS_CHECK(simples[3].m_kind == dc::ast::DCssSimpleKindAttribute);
    D_CS_CHECK(simples[3].m_attribute_op == dc::ast::DCssAttributeOpPresence);
    D_CS_CHECK(simples[4].m_kind == dc::ast::DCssSimpleKindPseudoClass);
    D_CS_CHECK(simples[4].m_name == "hover");
    D_CS_CHECK(simples[5].m_kind == dc::ast::DCssSimpleKindPseudoElement);
    D_CS_CHECK(simples[5].m_name == "before");

    D_CS_CHECK(cs_selectors("li:nth-child(2n+1)", list));
    D_CS_CHECK(list.m_selectors[0].m_head.m_simples[1].m_pseudo_arg ==
               "2n+1");

    D_CS_CHECK(cs_selectors(":not(.x)", list));

    const dc::ast::DCssSimpleSelector& negation =
        list.m_selectors[0].m_head.m_simples[0];

    D_CS_CHECK(negation.m_kind == dc::ast::DCssSimpleKindNegation);
    D_CS_CHECK(negation.m_negated != nullptr);
    D_CS_CHECK(negation.m_negated->m_simples.size() == 1u);
    D_CS_CHECK(negation.m_negated->m_simples[0].m_name == "x");

    return true;
}

/*
tests_css_selector_attributes
  Verifies the attribute selectors' operators and values.
  Tests the following:
  - each of =, ~=, |=, ^=, $= and *= gives its operator,
  - a quoted value loses its quotes, and a bare one is an identifier,
  - an `i` before the `]` sets the case-insensitive flag,
  - a value is required after an operator.
*/
bool
tests_css_selector_attributes()
{
    struct
    {
        const char*              m_text;
        dc::ast::DCssAttributeOp m_op;
        const char*              m_value;
    } const rows[] =
    {
        { "[x=\"1 2\"]", dc::ast::DCssAttributeOpExact,     "1 2" },
        { "[x~=y]",      dc::ast::DCssAttributeOpWord,      "y"   },
        { "[x|=en]",     dc::ast::DCssAttributeOpLang,      "en"  },
        { "[x^='p']",    dc::ast::DCssAttributeOpPrefix,    "p"   },
        { "[x$=q]",      dc::ast::DCssAttributeOpSuffix,    "q"   },
        { "[x*=r]",      dc::ast::DCssAttributeOpSubstring, "r"   }
    };
    dc::ast::DCssSelectorList list;

    // each operator
    for (const auto& row : rows)
    {
        D_CS_CHECK(cs_selectors(row.m_text, list));

        const dc::ast::DCssSimpleSelector& attribute =
            list.m_selectors[0].m_head.m_simples[0];

        D_CS_CHECK(attribute.m_name == "x");
        D_CS_CHECK(attribute.m_attribute_op == row.m_op);
        D_CS_CHECK(attribute.m_attribute_value == row.m_value);
        D_CS_CHECK(!attribute.m_attribute_case_insensitive);
    }

    D_CS_CHECK(cs_selectors("[x^=p i]", list));
    D_CS_CHECK(list.m_selectors[0].m_head.m_simples[0]
                   .m_attribute_case_insensitive);

    D_CS_CHECK(!cs_selectors("[x=]", list));
    D_CS_CHECK(!cs_selectors("[x", list));
    D_CS_CHECK(!cs_selectors("[x%=y]", list));

    return true;
}

/*
tests_css_selector_combinators
  Verifies that a chain keeps its compounds and combinators in order.
  Tests the following:
  - `a > b + c ~ d e` has `a` at its head and four steps after it,
  - each step carries the combinator written before it,
  - spaces around a combinator change nothing.
*/
bool
tests_css_selector_combinators()
{
    dc::ast::DCssSelectorList list;

    D_CS_CHECK(cs_selectors("a > b + c ~ d e", list));

    const dc::ast::DCssComplexSelector& chain = list.m_selectors[0];

    D_CS_CHECK(chain.m_head.m_simples[0].m_name == "a");
    D_CS_CHECK(chain.m_tail.size() == 4u);
    D_CS_CHECK(chain.m_tail[0].m_combinator == dc::ast::DCssCombinatorChild);
    D_CS_CHECK(chain.m_tail[0].m_compound.m_simples[0].m_name == "b");
    D_CS_CHECK(chain.m_tail[1].m_combinator ==
               dc::ast::DCssCombinatorAdjacentSibling);
    D_CS_CHECK(chain.m_tail[2].m_combinator ==
               dc::ast::DCssCombinatorGeneralSibling);
    D_CS_CHECK(chain.m_tail[3].m_combinator ==
               dc::ast::DCssCombinatorDescendant);
    D_CS_CHECK(chain.m_tail[3].m_compound.m_simples[0].m_name == "e");

    D_CS_CHECK(cs_selectors("a>b", list));
    D_CS_CHECK(list.m_selectors[0].m_tail.size() == 1u);
    D_CS_CHECK(list.m_selectors[0].m_tail[0].m_combinator ==
               dc::ast::DCssCombinatorChild);

    return true;
}

/*
tests_css_selector_specificity
  Verifies the specificity packed as 0x00aabbcc: ids, then classes,
attributes and pseudo-classes, then types and pseudo-elements.
  Tests the following:
  - the universal selector counts nothing,
  - each kind counts in its byte,
  - :not counts the compound it negates,
  - a chain sums its compounds.
*/
bool
tests_css_selector_specificity()
{
    struct
    {
        const char* m_text;
        unsigned    m_specificity;
    } const rows[] =
    {
        { "*",                    0x000000u },
        { "div",                  0x000001u },
        { "#a.b.c",               0x010200u },
        { "a[href]",              0x000101u },
        { "p::before",            0x000002u },
        { "a:first-child::after", 0x000102u },
        { ":not(.x)",             0x000100u },
        { "#a #b",                0x020000u },
        { "a > b + c ~ d e",      0x000005u }
    };
    dc::ast::DCssSelectorList list;

    // each selector's packed specificity
    for (const auto& row : rows)
    {
        D_CS_CHECK(cs_selectors(row.m_text, list));
        D_CS_CHECK(list.m_selectors[0].m_specificity == row.m_specificity);
    }

    return true;
}

/*
tests_css_selector_lists
  Verifies comma-separated lists.
  Tests the following:
  - `a, b` is two selectors, each with its own specificity,
  - a list may not begin or end with a comma, or hold two together,
  - a chain may not end with a combinator.
*/
bool
tests_css_selector_lists()
{
    dc::ast::DCssSelectorList list;

    D_CS_CHECK(cs_selectors("a, #b", list));
    D_CS_CHECK(list.m_selectors.size() == 2u);
    D_CS_CHECK(list.m_selectors[0].m_specificity == 0x000001u);
    D_CS_CHECK(list.m_selectors[1].m_specificity == 0x010000u);

    D_CS_CHECK(!cs_selectors(",a", list));
    D_CS_CHECK(!cs_selectors("a,,b", list));
    D_CS_CHECK(!cs_selectors("a,", list));
    D_CS_CHECK(!cs_selectors("a >", list));

    return true;
}

/*
tests_css_selector_malformed
  Verifies that a simple selector which starts and does not finish fails
the selector, and is not taken for its end, which would widen it.
  Tests the following:
  - `a[x=]`, `a:not(` and `a..b` fail where they stand,
  - so does a stray character after a compound,
  - `:not` takes a compound, not a chain,
  - `#` and `.` need a name,
  - a type selector and `*` come first in their compound, or not at all.
*/
bool
tests_css_selector_malformed()
{
    const char* const bad[] =
    {
        "a[x=]",
        "a:not(",
        "a:not(a b)",
        "a..b",
        "a!",
        "#",
        ".",
        "a[",
        "a b[",
        "[x]a",
        "#i*",
        ".c/**/a",
        ":not([x]a)"
    };
    dc::ast::DCssSelectorList list;

    // each fails, with nothing kept
    for (const char* text : bad)
    {
        D_CS_CHECK(!cs_selectors(text, list));
    }

    return true;
}

/*
tests_css_selector_comments
  Verifies that a comment in a selector is nothing: neither a combinator
nor an end. One directly after a simple selector dropped the rule before.
  Tests the following:
  - `a`, a comment and `.c` are one compound of two, and a comment at the end
    adds nothing,
  - whitespace beside a comment is a descendant combinator all the same,
  - a comment before a combinator, and after one, leaves it be.
*/
bool
tests_css_selector_comments()
{
    dc::ast::DCssSelectorList list;

    D_CS_CHECK(cs_selectors("a/* b */.c/**/", list));
    D_CS_CHECK(list.m_selectors[0].m_head.m_simples.size() == 2u);
    D_CS_CHECK(list.m_selectors[0].m_tail.empty());

    D_CS_CHECK(cs_selectors("a/**/ b", list));
    D_CS_CHECK(list.m_selectors[0].m_tail.size() == 1u);
    D_CS_CHECK(list.m_selectors[0].m_tail[0].m_combinator
                   == dc::ast::DCssCombinatorDescendant);

    D_CS_CHECK(cs_selectors("a/**/>/**/b", list));
    D_CS_CHECK(list.m_selectors[0].m_tail.size() == 1u);
    D_CS_CHECK(list.m_selectors[0].m_tail[0].m_combinator
                   == dc::ast::DCssCombinatorChild);

    return true;
}

/*
tests_css_selector_one_colon
  Verifies that the four pseudo-elements CSS 2 wrote with one colon are
pseudo-elements so written. They were pseudo-classes, of a class's weight.
  Tests the following:
  - `:before`, `:after`, `:first-line` and `:first-letter`, in any case,
    have the kind and the specificity of `::before` and the rest,
  - `:hover` and `:first-child` stay pseudo-classes.
*/
bool
tests_css_selector_one_colon()
{
    const char* const elements[] =
    {
        "p:before",
        "p:AFTER",
        "p:first-line",
        "p:first-letter"
    };
    dc::ast::DCssSelectorList list;

    // each is an element's part, and counts as one
    for (const char* text : elements)
    {
        D_CS_CHECK(cs_selectors(text, list));
        D_CS_CHECK(list.m_selectors[0].m_head.m_simples[1].m_kind
                       == dc::ast::DCssSimpleKindPseudoElement);
        D_CS_CHECK(list.m_selectors[0].m_specificity == 0x000002u);
    }

    D_CS_CHECK(cs_selectors("p:hover:first-child", list));
    D_CS_CHECK(list.m_selectors[0].m_specificity == 0x000201u);

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
