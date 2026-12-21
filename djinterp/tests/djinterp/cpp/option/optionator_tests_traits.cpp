/*******************************************************************************
* djinterp [option]                                  optionator_tests_traits.cpp
*
*   Section VII - the public identification surface.  is_optionator recognizes
* an unsourced optionator<...> head; is_option_chain recognizes a sourced
* pipeline; both strip cv / reference via clean_t in their _v forms.  On C++20
* with concepts, optionator_type / option_chain_type / configurable_stage_type
* restate those verdicts as concepts.  These tests cover the positive and
* negative cases and the cv/ref stripping, with the concept checks nested behind
* the same double gate the header uses.  C++17-gated overall (optionator
* self-suppresses below).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/option/optionator_tests_traits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.21
*******************************************************************************/

// djinterp
#include "./optionator_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

::djinterp::test::DBlockSpec optionator_traits_block()
{
    ::djinterp::test::DBlockSpec block;
    block.name       = "VII.  traits & concepts";
    block.descriptor = "is_optionator / is_option_chain / concepts";

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

    // ---- is_optionator ----------------------------------------------------

    block.tests.push_back({
        "is_optionator_true",
        "an optionator<...> head is recognized (struct and _v forms)",
        []() -> bool
        {
            constexpr bool s = ::djinterp::is_optionator<
                ::djinterp::DOptionator<env>>::value;
            constexpr bool v = ::djinterp::is_optionator_v<
                ::djinterp::DOptionator<env>>;
            static_assert(s && v, "optionator is an optionator");
            return (s && v);
        } });

    block.tests.push_back({
        "is_optionator_false",
        "non-heads (a plain type, an option_set, a chain) are rejected",
        []() -> bool
        {
            auto ch = ::djinterp::DOptionator<env>{} | stage<DSrcTag>();
            constexpr bool a = ::djinterp::is_optionator_v<int>;
            // a DOptionSet
            constexpr bool b = ::djinterp::is_optionator_v<env>;
            bool           c = ::djinterp::is_optionator_v<decltype(ch)>;
            static_assert(!a && !b, "non-optionators rejected");
            return (!a && !b && !c);
        } });

    block.tests.push_back({
        "is_optionator_strips_cvref",
        "is_optionator_v cleans cv / reference before matching",
        []() -> bool
        {
            using opt = ::djinterp::DOptionator<env>;
            constexpr bool ok =
                ::djinterp::is_optionator_v<const opt>  &&
                ::djinterp::is_optionator_v<opt&>       &&
                ::djinterp::is_optionator_v<const opt&>;
            static_assert(ok, "cv/ref stripped");
            return ok;
        } });

    // ---- is_option_chain --------------------------------------------------

    block.tests.push_back({
        "is_option_chain_true",
        "a sourced pipeline is recognized (struct and _v forms)",
        []() -> bool
        {
            auto ch = ::djinterp::DOptionator<env>{} | stage<DSrcTag>();
            using chain = decltype(ch);
            constexpr bool s = ::djinterp::is_option_chain<chain>::value;
            constexpr bool v = ::djinterp::is_option_chain_v<chain>;
            static_assert(s && v, "chain is an option_chain");
            (void)ch;
            return (s && v);
        } });

    block.tests.push_back({
        "is_option_chain_false",
        "an optionator head and a plain type are rejected",
        []() -> bool
        {
            constexpr bool a = ::djinterp::is_option_chain_v<
                ::djinterp::DOptionator<env>>;
            constexpr bool b = ::djinterp::is_option_chain_v<int>;
            static_assert(!a && !b, "non-chains rejected");
            return (!a && !b);
        } });

    block.tests.push_back({
        "is_option_chain_strips_cvref",
        "is_option_chain_v cleans cv / reference before matching",
        []() -> bool
        {
            auto ch = ::djinterp::DOptionator<env>{} | stage<DSrcTag>();
            using chain = decltype(ch);
            constexpr bool ok =
                ::djinterp::is_option_chain_v<const chain>  &&
                ::djinterp::is_option_chain_v<chain&>       &&
                ::djinterp::is_option_chain_v<const chain&>;
            static_assert(ok, "cv/ref stripped");
            (void)ch;
            return ok;
        } });

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

    // ---- concepts (C++20) -------------------------------------------------

    block.tests.push_back({
        "concept_optionator",
        "Optionator is satisfied by a head and by nothing else",
        []() -> bool
        {
            constexpr bool yes =
                ::djinterp::optionator_type< ::djinterp::DOptionator<env> >;
            constexpr bool no  = ::djinterp::optionator_type< int >;
            static_assert(yes && !no, "Optionator concept");
            return (yes && !no);
        } });

    block.tests.push_back({
        "concept_option_chain",
        "OptionChain is satisfied by a pipeline, not by a head",
        []() -> bool
        {
            auto ch = ::djinterp::DOptionator<env>{} | stage<DSrcTag>();
            constexpr bool yes = ::djinterp::option_chain_type< decltype(ch) >;
            constexpr bool no =
                ::djinterp::option_chain_type< ::djinterp::DOptionator<env> >;
            static_assert(yes && !no, "OptionChain concept");
            (void)ch;
            return (yes && !no);
        } });

    block.tests.push_back({
        "concept_configurable_stage",
        "ConfigurableStage tracks adapter presence",
        []() -> bool
        {
            constexpr bool yes = ::djinterp::configurable_stage_type< DSrcTag >;
            constexpr bool no =
                ::djinterp::configurable_stage_type< DUnconfiguredTag >;
            static_assert(yes && !no, "ConfigurableStage concept");
            return (yes && !no);
        } });

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

    return block;
}

NS_END  // testing
NS_END  // djinterp
