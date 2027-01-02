/*******************************************************************************
* djinterp [parse]                                           css_tests_match.cpp
*
*   The matching block: selectors against the target views a host fills in.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/modules/parse/cpp/css/css_tests_match.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2027.01.01
*******************************************************************************/

// djinterp
#include "./css_tests.hpp"  // D_CS_CHECK, cs_matches, cs_selectors

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_DJINTERP
NS_TESTING

// DCsList
//   struct: a parent `ul` and its three `li` children, each child's view
// pointing at its parent and its previous sibling.
struct DCsList
{
    dc::DStyleTargetView m_parent;
    dc::DStyleTargetView m_items[3];

    DCsList()
    {
        m_parent.m_type_name = "ul";

        // each child, in its place
        for (std::size_t at = 0u; at < 3u; ++at)
        {
            m_items[at].m_type_name          = "li";
            m_items[at].m_parent             = &m_parent;
            m_items[at].m_prev_sibling       = (at > 0u) ? &m_items[at - 1u]
                                                         : nullptr;
            m_items[at].m_index_in_parent    = at;
            m_items[at].m_parent_child_count = 3u;
        }
    }
};

// DCsCall
//   struct: what the pseudo callback was last asked, and what it answers.
struct DCsCall
{
    std::string m_name;
    std::string m_arg;
    int         m_calls;
    bool        m_answer;
};

// cs_pseudo
//   function: a pseudo callback that notes what it was asked in the
// DCsCall _user points at, and gives that call's answer.
static
bool
cs_pseudo(
    const char*                 _name,
    const char*                 _arg,
    const dc::DStyleTargetView& _target,
    void*                       _user
)
{
    DCsCall* const call = static_cast<DCsCall*>(_user);

    (void)_target;

    call->m_name   = _name;
    call->m_arg    = _arg;
    call->m_calls += 1;

    return call->m_answer;
}

/*
tests_css_match_simple
  Verifies type, id, class and universal selectors. Names compare with
their case: the matcher serves any host, not HTML's alone.
  Tests the following:
  - a type, an id and a class match as written and not in another case,
  - every class of a target is looked at,
  - `*` matches a target with no type at all,
  - a compound needs every one of its simple selectors.
*/
bool
tests_css_match_simple()
{
    const char* const        classes[] = { "Primary", "big" };
    dc::DStyleTargetView     target;
    const dc::DStyleMatchOptions none;

    target.m_type_name     = "button";
    target.m_id            = "Go";
    target.m_classes       = classes;
    target.m_classes_count = 2u;

    D_CS_CHECK(cs_matches("button", target, none));
    D_CS_CHECK(!cs_matches("BUTTON", target, none));
    D_CS_CHECK(cs_matches("#Go", target, none));
    D_CS_CHECK(!cs_matches("#go", target, none));
    D_CS_CHECK(cs_matches(".Primary", target, none));
    D_CS_CHECK(!cs_matches(".primary", target, none));
    D_CS_CHECK(cs_matches(".big", target, none));
    D_CS_CHECK(cs_matches("button#Go.Primary.big", target, none));
    D_CS_CHECK(!cs_matches("button.Primary.small", target, none));

    const dc::DStyleTargetView bare;

    D_CS_CHECK(cs_matches("*", bare, none));
    D_CS_CHECK(!cs_matches("button", bare, none));

    return true;
}

/*
tests_css_match_attributes
  Verifies what each attribute operator means.
  Tests the following:
  - presence, and its name's case,
  - `=` whole, `~=` a whole space-separated word, `|=` the value or the
    value then `-`,
  - `^=`, `$=` and `*=` a prefix, suffix or substring, and never an empty
    one,
  - the `i` flag compares the value without its case.
*/
bool
tests_css_match_attributes()
{
    const dc::DStyleTargetAttribute attributes[] =
    {
        dc::DStyleTargetAttribute("lang", "en-US"),
        dc::DStyleTargetAttribute("data-x", "foo bar baz"),
        dc::DStyleTargetAttribute("href", "https://x.org/a.pdf")
    };
    dc::DStyleTargetView         target;
    const dc::DStyleMatchOptions none;

    target.m_attributes       = attributes;
    target.m_attributes_count = 3u;

    D_CS_CHECK(cs_matches("[href]", target, none));
    D_CS_CHECK(!cs_matches("[HREF]", target, none));
    D_CS_CHECK(!cs_matches("[title]", target, none));
    D_CS_CHECK(cs_matches("[lang=\"en-US\"]", target, none));
    D_CS_CHECK(!cs_matches("[lang=\"EN-us\"]", target, none));
    D_CS_CHECK(cs_matches("[lang=\"EN-us\" i]", target, none));
    D_CS_CHECK(cs_matches("[data-x~=bar]", target, none));
    D_CS_CHECK(!cs_matches("[data-x~=ba]", target, none));
    D_CS_CHECK(!cs_matches("[data-x~=\"\"]", target, none));
    D_CS_CHECK(cs_matches("[lang|=en]", target, none));
    D_CS_CHECK(cs_matches("[lang|=en-US]", target, none));
    D_CS_CHECK(!cs_matches("[lang|=e]", target, none));
    D_CS_CHECK(!cs_matches("[lang|=EN]", target, none));
    D_CS_CHECK(cs_matches("[lang|=EN i]", target, none));
    D_CS_CHECK(cs_matches("[href^=https]", target, none));
    D_CS_CHECK(cs_matches("[href$=\".pdf\"]", target, none));
    D_CS_CHECK(cs_matches("[href*=\"x.org\"]", target, none));
    D_CS_CHECK(!cs_matches("[href^=\"\"]", target, none));
    D_CS_CHECK(!cs_matches("[href$=\"\"]", target, none));
    D_CS_CHECK(!cs_matches("[href*=\"\"]", target, none));

    return true;
}

/*
tests_css_match_structural
  Verifies the pseudo-classes the view's tree position answers, and those
it does not.
  Tests the following:
  - :first-child, :last-child and :only-child from the child's place,
  - :root for a target with no parent,
  - :empty, which asks for the target's own children, goes to the host:
    a registered state bit, else the callback; it matched the root
    before, from the parent's count,
  - :nth-child goes to the callback, with its argument.
*/
bool
tests_css_match_structural()
{
    const DCsList                list;
    const dc::DStyleMatchOptions none;

    D_CS_CHECK(cs_matches("li:first-child", list.m_items[0], none));
    D_CS_CHECK(!cs_matches("li:first-child", list.m_items[1], none));
    D_CS_CHECK(cs_matches("li:last-child", list.m_items[2], none));
    D_CS_CHECK(!cs_matches("li:last-child", list.m_items[1], none));
    D_CS_CHECK(!cs_matches("li:only-child", list.m_items[0], none));
    D_CS_CHECK(cs_matches(":root", list.m_parent, none));
    D_CS_CHECK(!cs_matches(":root", list.m_items[0], none));
    D_CS_CHECK(!cs_matches(":empty", list.m_parent, none));
    D_CS_CHECK(!cs_matches(":empty", list.m_items[0], none));

    dc::DStyleMatchOptions states;
    dc::DStyleTargetView   leaf = list.m_items[1];

    states.register_state("empty", 5u);
    leaf.m_state_flags = (static_cast<re_std::uint64_t>(1u) << 5u);

    D_CS_CHECK(cs_matches("li:empty", leaf, states));
    D_CS_CHECK(!cs_matches("li:empty", list.m_items[0], states));

    DCsCall                call = { std::string(), std::string(), 0, true };
    dc::DStyleMatchOptions hook;

    hook.m_pseudo_callback = &cs_pseudo;
    hook.m_pseudo_user     = &call;

    D_CS_CHECK(cs_matches("li:nth-child(2n+1)", list.m_items[0], hook));
    D_CS_CHECK(call.m_name == "nth-child");
    D_CS_CHECK(call.m_arg == "2n+1");
    D_CS_CHECK(cs_matches("li:empty", list.m_items[0], hook));
    D_CS_CHECK(call.m_name == "empty");
    D_CS_CHECK(call.m_calls == 2);

    return true;
}

/*
tests_css_match_combinators
  Verifies the four combinators over a tree.
  Tests the following:
  - `>` asks the parent and ` ` any ancestor,
  - `+` asks the previous sibling and `~` any earlier one,
  - where a combinator admits several targets, a farther one is tried
    when a nearer one fails the rest of the chain.
*/
bool
tests_css_match_combinators()
{
    const DCsList                list;
    const dc::DStyleMatchOptions none;

    D_CS_CHECK(cs_matches("ul > li", list.m_items[1], none));
    D_CS_CHECK(cs_matches("ul li", list.m_items[2], none));
    D_CS_CHECK(!cs_matches("ol li", list.m_items[2], none));
    D_CS_CHECK(cs_matches("li + li", list.m_items[1], none));
    D_CS_CHECK(!cs_matches("li + li", list.m_items[0], none));
    D_CS_CHECK(cs_matches("li ~ li", list.m_items[2], none));
    D_CS_CHECK(!cs_matches("ul + li", list.m_items[0], none));
    D_CS_CHECK(cs_matches("ul > li:last-child", list.m_items[2], none));

    // a > b c: the nearest b has no a for a parent, a farther one has
    dc::DStyleTargetView a;
    dc::DStyleTargetView outer;
    dc::DStyleTargetView inner;
    dc::DStyleTargetView c;

    a.m_type_name     = "a";
    outer.m_type_name = "b";
    outer.m_parent    = &a;
    inner.m_type_name = "b";
    inner.m_parent    = &outer;
    c.m_type_name     = "c";
    c.m_parent        = &inner;

    D_CS_CHECK(cs_matches("a > b c", c, none));
    D_CS_CHECK(!cs_matches("a > b > c", c, none));

    return true;
}

/*
tests_css_match_states
  Verifies the state bits a host registers, :not, and the callback.
  Tests the following:
  - a registered pseudo-class matches when its bit is set, bit 63 too,
  - an unregistered one does not match without a callback,
  - the callback answers what is neither structural nor registered, with
    the user pointer it was given,
  - a pseudo-element is the callback's alone,
  - :not inverts the compound it holds.
*/
bool
tests_css_match_states()
{
    DCsList                list;
    dc::DStyleMatchOptions options;

    options.register_state("hover", 0u);
    options.register_state("top", 63u);
    list.m_items[1].m_state_flags =
        (static_cast<re_std::uint64_t>(1u) << 63u) | 1u;

    D_CS_CHECK(cs_matches("li:hover", list.m_items[1], options));
    D_CS_CHECK(!cs_matches("li:hover", list.m_items[0], options));
    D_CS_CHECK(cs_matches("li:top", list.m_items[1], options));
    D_CS_CHECK(!cs_matches("li:focus", list.m_items[1], options));
    D_CS_CHECK(!cs_matches("li::before", list.m_items[1], options));

    DCsCall call = { std::string(), std::string(), 0, false };

    options.m_pseudo_callback = &cs_pseudo;
    options.m_pseudo_user     = &call;

    D_CS_CHECK(!cs_matches("li:focus", list.m_items[1], options));
    D_CS_CHECK(call.m_name == "focus");
    D_CS_CHECK(call.m_arg.empty());

    call.m_answer = true;

    D_CS_CHECK(cs_matches("li::before", list.m_items[1], options));
    D_CS_CHECK(call.m_name == "before");
    D_CS_CHECK(cs_matches("li:hover", list.m_items[1], options));
    D_CS_CHECK(call.m_calls == 2);

    D_CS_CHECK(cs_matches(":not(.x)", list.m_items[0], options));
    D_CS_CHECK(!cs_matches("li:not(li)", list.m_items[0], options));

    return true;
}

/*
tests_css_match_list_specificity
  Verifies match_selector_list.
  Tests the following:
  - a list matches when any of its selectors does,
  - it gives the highest specificity among those that match,
  - when none matches it leaves the caller's value as it was.
*/
bool
tests_css_match_list_specificity()
{
    const char* const            classes[]   = { "x" };
    dc::DStyleTargetView         target;
    const dc::DStyleMatchOptions none;
    dc::ast::DCssSelectorList    list;
    re_std::uint32_t             specificity = 0xFFFFFFFFu;

    target.m_type_name     = "p";
    target.m_classes       = classes;
    target.m_classes_count = 1u;

    D_CS_CHECK(cs_selectors("p, .x, #y, p.x", list));
    D_CS_CHECK(dc::match_selector_list(list, target, none, &specificity));
    D_CS_CHECK(specificity == 0x000101u);

    specificity = 0xFFFFFFFFu;

    D_CS_CHECK(cs_selectors("#y, div", list));
    D_CS_CHECK(!dc::match_selector_list(list, target, none, &specificity));
    D_CS_CHECK(specificity == 0xFFFFFFFFu);

    return true;
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
