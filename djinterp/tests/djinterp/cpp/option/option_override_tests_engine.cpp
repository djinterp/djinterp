/*******************************************************************************
* djinterp [option]                             option_override_tests_engine.cpp
*
*   Section IV of the option_override.hpp suite: the option_set_override engine
* (and its internal tuple_to_option_set lift).
*
*   The engine walks two option_sets - A (base) and B (delta) - and produces a
* new DOptionSet:
*     - for each option in A: on_both<A_opt, B_opt> if its key is in B, else
*       on_base_only<A_opt>;
*     - for each option in B whose key is NOT in A: on_delta_only<B_opt>;
*   with `dropped` results filtered out.  The result PRESERVES A's ordering for
* A's keys, then appends B-only keys in B's order.
*
*   This section fixes the POLICY at DOverrideReplace (DKeepDelta) and probes
* the ENGINE's structural behavior: the tuple<->DOptionSet lift, empty-operand
* handling on both sides, disjoint-vs-overlapping ordering, whole-option
* replacement on an overlap, and the _t / ::type equivalence.  Per-policy
* decision tables live in section V.
*
*   Result verification is by exact type identity: DOptionSet<Opts...> is a
* class template whose identity is its ordered entry pack, and the engine
* yields DOptionSet<...> via tuple_to_option_set, so std::is_same against a
* hand-written DOptionSet<...> is a precise check of both contents and order.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/option/option_override_tests_engine.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.06
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <tuple>        // std::tuple
#include <type_traits>  // std::is_same
// djinterp
#include "./option_override_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

// engine_tuple_to_option_set
//   internal::tuple_to_option_set lifts a std::tuple<options...> back to
// DOptionSet<options...>, including the empty tuple -> DOptionSet<>.
bool engine_tuple_to_option_set()
{
    constexpr bool ok =
        std::is_same<
            typename ::djinterp::internal::tuple_to_option_set<
                std::tuple<DOption<ov_key::a>, DOption<ov_key::b, DOvP>>>::type,
            DOptionSet<DOption<ov_key::a>, DOption<ov_key::b, DOvP>>>::value &&
        std::is_same<
            typename ::djinterp::internal::tuple_to_option_set<
                std::tuple<>>::type,
            DOptionSet<>>::value;

    static_assert(ok,
                  "tuple_to_option_set: tuple<opts...> -> option_set<opts...> (incl. empty)");
    return ok;
}

// engine_result_is_option_set
//   whatever the operands, the engine yields a DOptionSet<...> specialization.
bool engine_result_is_option_set()
{
    using result = option_set_override_t<
        DOptionSet<DOption<ov_key::a, DOvP>>,
        DOptionSet<DOption<ov_key::a, DOvQ>>,
        DOverrideReplace>;

    constexpr bool ok = is_option_set_v<result>;

    static_assert(ok, "option_set_override_t yields an option_set<...>");
    return ok;
}

// engine_empty_base
//   an empty base means every delta key is a B-only extension: under
// DKeepDelta they are all kept, in B's order.
bool engine_empty_base()
{
    constexpr bool ok =
        std::is_same<
            option_set_override_t<DOptionSet<>,
                                  DOptionSet<DOption<ov_key::a, DOvP>,
                                             DOption<ov_key::b, DOvQ>>,
                                  DOverrideReplace>,
            DOptionSet<DOption<ov_key::a, DOvP>,
                       DOption<ov_key::b, DOvQ>>>::value;

    static_assert(ok,
                  "empty base: all delta keys kept as B-only extensions (B order)");
    return ok;
}

// engine_empty_delta
//   an empty delta means every base key is base-only: under DKeepDelta they
// pass through unchanged, in A's order.
bool engine_empty_delta()
{
    constexpr bool ok =
        std::is_same<
            option_set_override_t<DOptionSet<DOption<ov_key::a>,
                                             DOption<ov_key::b, DOvP>>,
                                  DOptionSet<>,
                                  DOverrideReplace>,
            DOptionSet<DOption<ov_key::a>, DOption<ov_key::b, DOvP>>>::value;

    static_assert(ok, "empty delta: base passes through unchanged (A order)");
    return ok;
}

// engine_both_empty
//   two empty operands produce the empty option_set.
bool engine_both_empty()
{
    constexpr bool ok =
        std::is_same<
            option_set_override_t<DOptionSet<>, DOptionSet<>, DOverrideReplace>,
            DOptionSet<>>::value;

    static_assert(ok, "empty base + empty delta -> option_set<>");
    return ok;
}

// engine_disjoint_preserves_order
//   with no shared keys, the result is A's options (base-only) followed by
// B's options (delta-only) - A-block then B-block.
bool engine_disjoint_preserves_order()
{
    constexpr bool ok =
        std::is_same<
            option_set_override_t<DOptionSet<DOption<ov_key::a, DOvP>>,
                                  DOptionSet<DOption<ov_key::c, DOvR>>,
                                  DOverrideReplace>,
            DOptionSet<DOption<ov_key::a, DOvP>,
                       DOption<ov_key::c, DOvR>>>::value;

    static_assert(ok, "disjoint keys: [A base-only...] then [B delta-only...]");
    return ok;
}

// engine_overlap_replaces_whole_option
//   on a shared key under DKeepDelta, on_both yields the WHOLE delta option -
// the base option's args are dropped, not merged (contrast DArgUnionDelta).
bool engine_overlap_replaces_whole_option()
{
    constexpr bool ok =
        std::is_same<
            option_set_override_t<DOptionSet<DOption<ov_key::b, DOvP, DOvQ>>,
                                  DOptionSet<DOption<ov_key::b, DOvR>>,
                                  DOverrideReplace>,
            DOptionSet<DOption<ov_key::b, DOvR>>>::value;

    static_assert(ok,
                  "overlap under keep_delta: whole delta option replaces base (args dropped)");
    return ok;
}

// engine_overlap_preserves_base_order
//   an overridden key stays in its ORIGINAL base position; only its value is
// replaced.  Base {a, b, c} overridden at b keeps order a, b(delta), c.
bool engine_overlap_preserves_base_order()
{
    constexpr bool ok =
        std::is_same<
            option_set_override_t<
                DOptionSet<DOption<ov_key::a, DOvP>,
                           DOption<ov_key::b, DOvQ>,
                           DOption<ov_key::c, DOvR>>,
                DOptionSet<DOption<ov_key::b, DOvS>>,
                DOverrideReplace>,
            DOptionSet<DOption<ov_key::a, DOvP>,
                       DOption<ov_key::b, DOvS>,
                       DOption<ov_key::c, DOvR>>>::value;

    static_assert(ok,
                  "overridden key keeps its base position; only its value changes");
    return ok;
}

// engine_t_alias_matches_struct
//   the _t alias is exactly option_set_override<...>::type.
bool engine_t_alias_matches_struct()
{
    using a = DOptionSet<DOption<ov_key::a, DOvP>, DOption<ov_key::b, DOvQ>>;
    using b = DOptionSet<DOption<ov_key::b, DOvR>, DOption<ov_key::c, DOvS>>;

    constexpr bool ok =
        std::is_same<
            option_set_override_t<a, b, DOverrideReplace>,
            typename option_set_override<a, b, DOverrideReplace>::type>::value;

    static_assert(ok,
                  "option_set_override_t<A,B,P> == option_set_override<A,B,P>::type");
    return ok;
}

#endif  // C++20 concepts available

// ---------------------------------------------------------------------------
// block provider  (empty below C++20)
// ---------------------------------------------------------------------------
::djinterp::test::DBlockSpec option_override_engine_block()
{
    ::djinterp::test::DBlockSpec b;
    b.name       = "IV. option_set_override engine";
    b.descriptor = "engine structure under keep_delta: lift, empties, ordering, whole-option replace";

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS
    b.tests = {
        { "engine_tuple_to_option_set",
          "tuple_to_option_set: tuple<opts...> -> option_set<opts...> (incl. empty)",
          &engine_tuple_to_option_set },
        { "engine_result_is_option_set",
          "option_set_override_t yields an option_set<...>",
          &engine_result_is_option_set },
        { "engine_empty_base",
          "empty base: all delta keys kept as B-only extensions (B order)",
          &engine_empty_base },
        { "engine_empty_delta",
          "empty delta: base passes through unchanged (A order)",
          &engine_empty_delta },
        { "engine_both_empty",
          "empty + empty -> option_set<>",
          &engine_both_empty },
        { "engine_disjoint_preserves_order",
          "disjoint keys: [A base-only...] then [B delta-only...]",
          &engine_disjoint_preserves_order },
        { "engine_overlap_replaces_whole_option",
          "overlap under keep_delta: whole delta option replaces base",
          &engine_overlap_replaces_whole_option },
        { "engine_overlap_preserves_base_order",
          "overridden key keeps its base position; only its value changes",
          &engine_overlap_preserves_base_order },
        { "engine_t_alias_matches_struct",
          "option_set_override_t<A,B,P> == option_set_override<A,B,P>::type",
          &engine_t_alias_matches_struct },
    };
#else
    b.descriptor = "IV. option_set_override engine (skipped: requires C++20)";
#endif

    return b;
}

NS_END  // testing
NS_END  // djinterp
