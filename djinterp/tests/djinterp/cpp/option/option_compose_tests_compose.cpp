/*******************************************************************************
* djinterp [option]                             option_compose_tests_compose.cpp
*
*   Section IV of the option_compose.hpp suite: build a set from empty.
*
*     compose_options_as_t<_Policy, _Surfaces...> / compose_options_t<...>
*         - fold _Surfaces... into DOptionSet<> under _Policy (default
*           DOverrideReplace) - the from-scratch counterpart to with_options.
*
*   Since compose is with_options anchored at DOptionSet<>, the tests focus on
* that anchoring: building a set from several surfaces; the empty pack (which
* yields the empty set); a same-key collision within the pack (later wins); the
* explicit-policy form; and the header's worked example (three defopt surfaces
* composed into the three-option set), which also confirms defopt and compose
* interoperate.
*
*   (Whole file gated on C++20 concepts - see the suite header.)
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/option/option_compose_tests_compose.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.07
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <type_traits>  // std::is_same
// djinterp
#include "option_compose_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

// compose_build_from_empty
//   several surfaces compose into the corresponding set, built from empty.
bool compose_build_from_empty()
{
    constexpr bool ok =
        std::is_same<compose_options_t<DOption<oc_key::a>,
                                       DOption<oc_key::b, DOcVal<5>>>,
                     DOptionSet<DOption<oc_key::a>,
                                DOption<oc_key::b, DOcVal<5>>>>::value;

    static_assert(ok, "compose_options: build a set from surfaces");
    return ok;
}

// compose_empty
//   composing nothing yields the empty set.
bool compose_empty()
{
    constexpr bool ok =
        std::is_same<compose_options_t<>, DOptionSet<>>::value;

    static_assert(ok, "compose_options<> == option_set<>");
    return ok;
}

// compose_collision_later_wins
//   a same-key collision within the pack resolves left-to-right (later wins).
bool compose_collision_later_wins()
{
    constexpr bool ok =
        std::is_same<compose_options_t<DOption<oc_key::a, DOcVal<1>>,
                                       DOption<oc_key::a, DOcVal<2>>>,
                     DOptionSet<DOption<oc_key::a, DOcVal<2>>>>::value;

    static_assert(ok, "compose_options: same-key collision - last wins");
    return ok;
}

// compose_as_explicit_policy
//   the explicit-policy form with DOverrideReplace matches the default form.
bool compose_as_explicit_policy()
{
    constexpr bool ok =
        std::is_same<compose_options_as_t<DOverrideReplace, DOption<oc_key::a>,
                                          DOption<oc_key::b>>,
                     DOptionSet<DOption<oc_key::a>, DOption<oc_key::b>>>::value;

    static_assert(ok,
                  "compose_options_as<override_replace>: matches the default form");
    return ok;
}

// compose_doc_example
//   the header's worked example: three defopt surfaces composed into the
// three-option set (defopt and compose interoperate).
bool compose_doc_example()
{
    using result = compose_options_t<
        DDefopt<oc_key::a, DOcVal<1>>,
        DDefopt<oc_key::b, DOcVal<2>>,
        DDefopt<oc_key::c, DOcVal<3>>>;

    constexpr bool ok =
        std::is_same<result,
            DOptionSet<DOption<oc_key::a, DOcVal<1>>,
                       DOption<oc_key::b, DOcVal<2>>,
                       DOption<oc_key::c, DOcVal<3>>>>::value;

    static_assert(ok, "compose_options: documented three-defopt example");
    return ok;
}

#endif  // C++20 concepts

// ---------------------------------------------------------------------------
// block provider
// ---------------------------------------------------------------------------
::djinterp::test::DBlockSpec option_compose_compose_block()
{
    ::djinterp::test::DBlockSpec b;
    b.name = "IV. compose_options / compose_options_as";
#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS
    b.descriptor = "build a set from empty (build, empty, collision, explicit policy, doc example)";
    b.tests = {
        { "compose_build_from_empty",     "build a set from surfaces",                &compose_build_from_empty },
        { "compose_empty",                "compose_options<> == option_set<>",        &compose_empty },
        { "compose_collision_later_wins", "same-key collision - last wins",           &compose_collision_later_wins },
        { "compose_as_explicit_policy",   "explicit override_replace matches default",&compose_as_explicit_policy },
        { "compose_doc_example",          "documented three-defopt example",          &compose_doc_example },
    };
#else
    b.descriptor = "skipped: option_compose.hpp needs C++20 concepts";
#endif
    return b;
}

NS_END  // testing
NS_END  // djinterp
