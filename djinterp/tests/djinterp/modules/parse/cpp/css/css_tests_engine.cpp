/*******************************************************************************
* djinterp [parse]                                          css_tests_engine.cpp
*
*   The engine block: DCssEngine's compiled stylesheet and its cascade.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/css/css_tests_engine.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

// djinterp
#include "./css_tests.hpp"  // D_CS_CHECK, cs_sheet, cs_winner

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_DJINTERP
NS_TESTING

/*
tests_css_engine_cascade
  Verifies the cascade for one origin.
  Tests the following:
  - a later rule beats an earlier one of the same specificity,
  - a more specific rule beats a later, less specific one,
  - !important beats both, however unspecific,
  - a rule the target does not match gives nothing.
*/
bool
tests_css_engine_cascade()
{
    dc::DCssEngine engine;

    engine.compile(cs_sheet("p { color: red; size: one }\n"
                            "p { color: blue }\n"
                            ".x { size: two }\n"
                            "#y { color: black }\n"
                            "* { weight: bold !important }\n"
                            "#y { weight: thin }\n"
                            "p:hover { size: three }"));

    D_CS_CHECK(engine.rule_count() == 7u);

    const char* const    classes[] = { "x" };
    dc::DStyleTargetView target;

    target.m_type_name = "p";

    D_CS_CHECK(cs_winner(engine, target, "color") == "blue");
    D_CS_CHECK(cs_winner(engine, target, "size") == "one");

    target.m_classes       = classes;
    target.m_classes_count = 1u;

    D_CS_CHECK(cs_winner(engine, target, "size") == "two");

    target.m_id = "y";

    D_CS_CHECK(cs_winner(engine, target, "color") == "black");
    D_CS_CHECK(cs_winner(engine, target, "weight") == "bold");
    D_CS_CHECK(cs_winner(engine, target, "margin").empty());

    return true;
}

/*
tests_css_engine_declaration_order
  Verifies that every declaration has a rank of its own, its place in the
sheet. A rule's declarations shared one before, and the sort left which of
a repeated property won to chance.
  Tests the following:
  - of a property a rule repeats forty times, the last wins,
  - matched_rules ranks a rule's declarations one after another, and the
    next rule's after them,
  - a rule's selectors share its declarations' ranks.
*/
bool
tests_css_engine_declaration_order()
{
    std::string text = "p {";

    // forty values for one property
    for (int at = 0; at < 40; ++at)
    {
        text += " c: v" + std::to_string(at) + ";";
    }

    text += " }";

    dc::DCssEngine       engine;
    dc::DStyleTargetView target;

    engine.compile(cs_sheet(text.c_str()));
    target.m_type_name = "p";

    D_CS_CHECK(cs_winner(engine, target, "c") == "v39");

    engine.compile(cs_sheet("p, .x { a: 1; b: 2 } p { c: 3 }"));

    const char* const                    classes[] = { "x" };
    std::vector<dc::DMatchedDeclaration> matched;

    target.m_classes       = classes;
    target.m_classes_count = 1u;

    engine.matched_rules(target,
                         dc::DStyleMatchOptions(),
                         matched);

    D_CS_CHECK(matched.size() == 5u);

    // each match's rank is its declaration's place in the sheet
    for (const dc::DMatchedDeclaration& match : matched)
    {
        const std::string& property = match.m_declaration->m_property;
        unsigned           rank     = 2u;

        // a and b are the first rule's, c the second's
        if (property == "a")
        {
            rank = 0u;
        }
        else if (property == "b")
        {
            rank = 1u;
        }

        D_CS_CHECK(match.m_source_order == rank);
    }

    return true;
}

/*
tests_css_engine_buckets
  Verifies that the engine finds every rule whose rightmost compound the
target could match, whichever bucket it was filed in.
  Tests the following:
  - rules filed by id, class and type are each found,
  - attribute-only and universal rules are found for any target,
  - a target with no type, id or classes still meets the universal rules,
  - a null entry among a target's classes is passed over.
*/
bool
tests_css_engine_buckets()
{
    dc::DCssEngine engine;

    engine.compile(cs_sheet("#i { a: 1 }\n"
                            ".k { b: 2 }\n"
                            "span { c: 3 }\n"
                            "[data] { d: 4 }\n"
                            "* { e: 5 }\n"
                            "div span.k { f: 6 }"));

    const dc::DStyleTargetAttribute attributes[] =
    {
        dc::DStyleTargetAttribute("data", "1")
    };
    const char* const    classes[] = { nullptr, "k" };
    dc::DStyleTargetView parent;
    dc::DStyleTargetView target;

    parent.m_type_name        = "div";
    target.m_type_name        = "span";
    target.m_id               = "i";
    target.m_classes          = classes;
    target.m_classes_count    = 2u;
    target.m_attributes       = attributes;
    target.m_attributes_count = 1u;
    target.m_parent           = &parent;

    dc::DResolvedPropertyMap resolved;

    engine.resolve(target,
                   dc::DStyleMatchOptions(),
                   resolved);

    D_CS_CHECK(resolved.size() == 6u);
    D_CS_CHECK(resolved["a"][0].m_number == 1.0);
    D_CS_CHECK(resolved["f"][0].m_number == 6.0);

    const dc::DStyleTargetView bare;

    engine.resolve(bare,
                   dc::DStyleMatchOptions(),
                   resolved);

    D_CS_CHECK(resolved.size() == 1u);
    D_CS_CHECK(resolved["e"][0].m_number == 5.0);

    return true;
}

/*
tests_css_engine_recompile
  Verifies that compile replaces what the engine held.
  Tests the following:
  - rule_count follows the sheet compiled last,
  - sheet() is the engine's own copy of it,
  - nothing of the earlier sheet applies after.
*/
bool
tests_css_engine_recompile()
{
    dc::DCssEngine       engine;
    dc::DStyleTargetView target;

    target.m_type_name = "p";

    engine.compile(cs_sheet("p { a: x } p { b: y }"));

    D_CS_CHECK(engine.rule_count() == 2u);
    D_CS_CHECK(cs_winner(engine, target, "a") == "x");

    engine.compile(cs_sheet("p { c: z }"));

    D_CS_CHECK(engine.rule_count() == 1u);
    D_CS_CHECK(engine.sheet().m_rules.size() == 1u);
    D_CS_CHECK(cs_winner(engine, target, "a").empty());
    D_CS_CHECK(cs_winner(engine, target, "c") == "z");

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
