/*******************************************************************************
* djinterp [option]                                    option_tests_concepts.cpp
*
*   Section IV of the option.hpp suite: the C++20 concept analogs.
*
*     option_type<_Type>        - satisfied iff is_option_v<_Type> (so it strips
*                            cv/ref, exactly like the trait it parallels).
*     unary_option_type<_Type> - option_type<_Type> AND _Type::has_args ==
*                            false.
*     args_option_type<_Type>  - option_type<_Type> AND _Type::has_args ==
*                            true, with a reachable _Type::args_type.
*
*   These exist only where the toolchain provides concepts; below C++20 the
* whole section is gated out and the block provider yields an empty block, so
* the runner needs no version gate at its call site.
*
*   The concepts are exercised three ways for rigor: as constexpr booleans
* (tracking the trait, including the cv/ref asymmetry between option_type,
* which cleans, and unary_option_type/args_option_type, which read the member
* directly and so soft-fail on a reference), as mutually-exclusive /
* jointly-exhaustive classifiers over DOption<> types, and as actual OVERLOAD
* CONSTRAINTS that steer template selection.
*
*
* path:      /tests/djinterp/cpp/option/option_tests_concepts.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.06
*                                                            revised: 2026.12.15
*******************************************************************************/

// djinterp
#include "option_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

namespace
{
    // constrained-overload probe: two classify() overloads, each accepting a
    // different concept, so which one is viable proves the concept steers
    // selection (not merely that it evaluates to a bool).
    template<unary_option_type _T>
    constexpr int classify(_T) { return 1; }

    template<args_option_type _T>
    constexpr int classify(_T) { return 2; }
}

// concept_option_tracks_trait
//   option_type is exactly the concept face of is_option_v: true for options
// (including cv/ref-decorated ones, since it cleans), false for non-options
// and for the duck-typed decoy.
bool concept_option_tracks_trait()
{
    constexpr bool ok =
        option_type<DOption<opt_key::alpha>>                &&
        option_type<DOption<opt_key::alpha, DArgA>>         &&
        option_type<DOption<opt_key::alpha>&>               &&   // cleans
        option_type<const DOption<opt_key::alpha>>          &&
        option_type<const DOption<opt_key::alpha, DArgA>&>  &&
        !option_type<int>                                  &&
        !option_type<void>                                 &&
        !option_type<DOptionDecoy>;

    static_assert(ok, "Option tracks is_option_v (cleans cv/ref)");
    return ok;
}

// concept_unary_positive_negative
//   unary_option_type holds for a unary option and fails for an args option and
// for a non-option.
bool concept_unary_positive_negative()
{
    constexpr bool ok =
        unary_option_type<DOption<opt_key::alpha>>       &&
        unary_option_type<DOption<nullptr>>              &&
        !unary_option_type<DOption<opt_key::alpha, DArgA>>   &&
        !unary_option_type<int>;

    static_assert(ok, "UnaryOption: true for unary, false otherwise");
    return ok;
}

// concept_args_positive_negative
//   args_option_type holds for an args option of any arity and fails for a
// unary option and for a non-option.
bool concept_args_positive_negative()
{
    constexpr bool ok =
        args_option_type<DOption<opt_key::alpha, DArgA>>            &&
        args_option_type<DOption<opt_key::alpha, DArgA, DArgB>>     &&
        !args_option_type<DOption<opt_key::alpha>>                  &&
        !args_option_type<int>;

    static_assert(ok, "ArgsOption: true for args form, false otherwise");
    return ok;
}

// concept_unary_args_exclusive
//   over DOption<> types the two shape concepts partition the space: exactly
// one of unary_option_type / args_option_type holds (their values differ), and
// neither holds for a non-option.
bool concept_unary_args_exclusive()
{
    constexpr bool ok =
        (unary_option_type<DOption<opt_key::alpha>>
             != args_option_type<DOption<opt_key::alpha>>)                 &&
        (unary_option_type<DOption<opt_key::alpha, DArgA>>
             != args_option_type<DOption<opt_key::alpha, DArgA>>)          &&
        (!unary_option_type<int> && !args_option_type<int>);

    static_assert(ok, "UnaryOption and ArgsOption partition option<> types");
    return ok;
}

// concept_reference_edge
//   the documented cv/ref asymmetry: option_type cleans (so
// option_type<DOption<K>&> is true), but unary_option_type / args_option_type
// read _Type::has_args directly, so on a reference type the nested requirement
// is unsatisfied - a well-formed false, not a hard error.
bool concept_reference_edge()
{
    constexpr bool ok =
        option_type<DOption<opt_key::alpha>&>            &&   // cleans -> true
        // member access on ref -> false
        !unary_option_type<DOption<opt_key::alpha>&>      &&
        // member access on ref -> false
        !args_option_type<DOption<opt_key::alpha, DArgA>&>;

    static_assert(ok,
                  "Option cleans; UnaryOption/ArgsOption soft-fail on references");
    return ok;
}

// concept_constrains_overloads
//   the concepts actually CONSTRAIN: a unary option selects the
// unary_option_type overload (1), an args option selects the args_option_type
// overload (2), resolved entirely at compile time.
bool concept_constrains_overloads()
{
    constexpr bool ok =
        (classify(DOption<opt_key::alpha>{})        == 1)  &&
        (classify(DOption<nullptr>{})               == 1)  &&
        (classify(DOption<opt_key::alpha, DArgA>{}) == 2)  &&
        (classify(DOption<opt_key::alpha, DArgA, DArgB>{}) == 2);

    static_assert(ok, "UnaryOption/ArgsOption steer overload resolution");
    return ok;
}

#endif  // C++20 concepts available

// ---------------------------------------------------------------------------
// block provider  (empty below C++20: there is no concept surface to test)
// ---------------------------------------------------------------------------
::djinterp::test::DBlockSpec option_concepts_block()
{
    ::djinterp::test::DBlockSpec b;
    b.name       = "concepts";
    b.descriptor = "Option / UnaryOption / ArgsOption C++20 concept analogs";

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS
    b.tests = {
        { "concept_option_tracks_trait",
          "Option is the concept face of is_option_v (cleans cv/ref)",
          &concept_option_tracks_trait },
        { "concept_unary_positive_negative",
          "UnaryOption: true for unary options, false for args/non-options",
          &concept_unary_positive_negative },
        { "concept_args_positive_negative",
          "ArgsOption: true for args options, false for unary/non-options",
          &concept_args_positive_negative },
        { "concept_unary_args_exclusive",
          "UnaryOption and ArgsOption partition the option<> space",
          &concept_unary_args_exclusive },
        { "concept_reference_edge",
          "Option cleans; UnaryOption/ArgsOption soft-fail on references",
          &concept_reference_edge },
        { "concept_constrains_overloads",
          "the shape concepts steer overload resolution, not just bools",
          &concept_constrains_overloads },
    };
#else
    // Pre-C++20: option.hpp exposes no concept surface, so nothing to verify.
    b.descriptor =
        "Option / UnaryOption / ArgsOption (skipped: concepts require C++20)";
#endif

    return b;
}

NS_END  // testing
NS_END  // djinterp
