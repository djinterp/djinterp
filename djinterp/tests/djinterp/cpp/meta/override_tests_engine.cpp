/*******************************************************************************
* djinterp [meta]                                      override_tests_engine.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/override_tests_engine.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <type_traits>  // std::is_same_v
// djinterp
#include "override_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

// ---------------------------------------------------------------------------
//  the standard scenario
// ---------------------------------------------------------------------------
//   Base carries keys 1, 2 and 4; delta carries 2 and 3.  That gives one
// base-only key (1 and 4), one overlapping key (2) and one delta-only key
// (3), so a single pair of lists exercises all three hooks at once and the
// four results below differ from one another in every interesting way.

// ov_std_base
//   type: the base side of the standard scenario.
using ov_std_base = ov_list<ov_entry<1, ov_base>,
                            ov_entry<2, ov_base>,
                            ov_entry<4, ov_base>>;

// ov_std_delta
//   type: the delta side - one overlap, one extension.
using ov_std_delta = ov_list<ov_entry<2, ov_delta>,
                             ov_entry<3, ov_delta>>;

// ov_std_subset
//   type: a delta that is a strict SUBSET of base's keys, so no policy is
// ever asked about an extension.
using ov_std_subset = ov_list<ov_entry<2, ov_delta>>;

/*
tests_override_engine_primitives
  The five primitives driven end to end by a real walk.
  Tests the following:
  - each primitive produces exactly the documented result list, with the
    `dropped` positions filtered out by the engine rather than appearing
    in the output
  - result ORDER is base order followed by delta's extensions in delta
    order, which is what makes the results comparable at all
  - DStrictSubset and a policy whose on_delta_only is outright ill-formed
    both survive a delta that introduces no new key: the engine's lazy
    lookup never consults them, and this function compiling is that claim
*/
bool
tests_override_engine_primitives()
{
    bool ok = true;

    // DKeepBase: base wins on the overlap, delta's extension discarded
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DKeepBase, ov_std_base, ov_std_delta>,
                       ov_list<ov_entry<1, ov_base>,
                               ov_entry<2, ov_base>,
                               ov_entry<4, ov_base>>>);

    // DKeepDelta: delta wins on the overlap and may extend.  Note the
    // extension lands last, after the whole base pass
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DKeepDelta, ov_std_base, ov_std_delta>,
                       ov_list<ov_entry<1, ov_base>,
                               ov_entry<2, ov_delta>,
                               ov_entry<4, ov_base>,
                               ov_entry<3, ov_delta>>>);

    // DDropExtras: DKeepDelta's overlap, DKeepBase's refusal to extend
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DDropExtras, ov_std_base, ov_std_delta>,
                       ov_list<ov_entry<1, ov_base>,
                               ov_entry<2, ov_delta>,
                               ov_entry<4, ov_base>>>);

    // DDropUnmatchedBase: filter to delta - only delta's keys survive,
    // and they carry delta's payloads
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DDropUnmatchedBase,
                                  ov_std_base, ov_std_delta>,
                       ov_list<ov_entry<2, ov_delta>,
                               ov_entry<3, ov_delta>>>);

    // DStrictSubset over a genuine subset: same answer as DDropExtras,
    // and the assert is never reached
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DStrictSubset,
                                  ov_std_base, ov_std_subset>,
                       ov_list<ov_entry<1, ov_base>,
                               ov_entry<2, ov_delta>,
                               ov_entry<4, ov_base>>>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DStrictSubset,
                                  ov_std_base, ov_std_subset>,
                       ov_apply_t<DDropExtras,
                                  ov_std_base, ov_std_subset>>);

    // the same laziness, stated without a static_assert in play: this
    // policy's on_delta_only is ill-formed for EVERY argument, so the
    // walk touching it even once would fail the build
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<ov_hostile_delta,
                                  ov_std_base, ov_std_subset>,
                       ov_list<ov_entry<1, ov_base>,
                               ov_entry<2, ov_delta>,
                               ov_entry<4, ov_base>>>);

    // no two primitives agree on this scenario except where documented
    D_OV_CHECK(ok,
               !std::is_same_v<
                       ov_apply_t<DKeepBase, ov_std_base, ov_std_delta>,
                       ov_apply_t<DKeepDelta, ov_std_base, ov_std_delta>>);
    D_OV_CHECK(ok,
               !std::is_same_v<
                       ov_apply_t<DDropExtras, ov_std_base, ov_std_delta>,
                       ov_apply_t<DKeepDelta, ov_std_base, ov_std_delta>>);

    return ok;
}

/*
tests_override_engine_edge_cases
  The degenerate shapes a real container will eventually hand an engine.
  Tests the following:
  - both sides empty, base empty, delta empty
  - fully disjoint keys and fully overlapping keys
  - with an empty delta, every non-filtering policy is the identity on
    base, and DDropUnmatchedBase annihilates it
  - with an empty base, only the extension-allowing policies produce
    anything at all
  - applying DKeepDelta twice with the same delta is idempotent, which is
    the property that makes a chain of overrides well behaved
*/
bool
tests_override_engine_edge_cases()
{
    bool ok = true;

    using empty  = ov_list<>;
    using only_1 = ov_list<ov_entry<1, ov_base>>;
    using only_2 = ov_list<ov_entry<2, ov_delta>>;
    using dup_1  = ov_list<ov_entry<1, ov_delta>>;

    // both sides empty - every policy yields nothing
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DKeepDelta, empty, empty>, ov_list<>>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DKeepBase, empty, empty>, ov_list<>>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DStrictSubset, empty, empty>, ov_list<>>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DDropUnmatchedBase, empty, empty>,
                       ov_list<>>);

    // empty delta: the identity on base, except for the filter
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DKeepDelta, ov_std_base, empty>,
                       ov_std_base>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DKeepBase, ov_std_base, empty>,
                       ov_std_base>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DDropExtras, ov_std_base, empty>,
                       ov_std_base>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DStrictSubset, ov_std_base, empty>,
                       ov_std_base>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DDropUnmatchedBase, ov_std_base, empty>,
                       ov_list<>>);

    // empty base: only the extension-allowing policies produce anything
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DKeepDelta, empty, only_2>, only_2>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DDropUnmatchedBase, empty, only_2>,
                       only_2>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DKeepBase, empty, only_2>, ov_list<>>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DDropExtras, empty, only_2>, ov_list<>>);

    // fully disjoint keys - the overlap hook is never used
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DKeepDelta, only_1, only_2>,
                       ov_list<ov_entry<1, ov_base>,
                               ov_entry<2, ov_delta>>>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DDropExtras, only_1, only_2>, only_1>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DDropUnmatchedBase, only_1, only_2>,
                       only_2>);

    // fully overlapping keys - no hook but on_both is ever used, so even
    // DStrictSubset is safe
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DKeepDelta, only_1, dup_1>, dup_1>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DKeepBase, only_1, dup_1>, only_1>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DStrictSubset, only_1, dup_1>, dup_1>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DDropUnmatchedBase, only_1, dup_1>,
                       dup_1>);

    // applying the same delta twice changes nothing the second time
    using once  = ov_apply_t<DKeepDelta, ov_std_base, ov_std_delta>;
    using twice = ov_apply_t<DKeepDelta, once, ov_std_delta>;

    D_OV_CHECK(ok,
               std::is_same_v<once, twice>);

    // and the filtering policy is idempotent for the same reason
    using filtered = ov_apply_t<DDropUnmatchedBase,
                                ov_std_base, ov_std_delta>;

    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DDropUnmatchedBase, filtered,
                                  ov_std_delta>,
                       filtered>);

    return ok;
}

/*
tests_override_engine_custom_policies
  Combinator-built policies driven by the same walk.
  Tests the following:
  - a custom binary merge reaches the engine intact and produces entries
    that are neither operand
  - policies proved behaviourally equal at the hook level really do
    produce identical engine output, which is the statement that the
    hooks are the WHOLE of a policy's observable behaviour
  - relaxing DStrictSubset with DWithOnDeltaOnly lets a delta-only key
    through: here the engine genuinely DOES invoke on_delta_only, so this
    is the case that would fire the base policy's assert if the derived
    alias merely hid it instead of replacing it
*/
bool
tests_override_engine_custom_policies()
{
    bool ok = true;

    // a custom merge on the overlap, extensions still allowed
    using merging = DWithOnBoth<DKeepDelta, ov_merge_payloads>;

    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<merging, ov_std_base, ov_std_delta>,
                       ov_list<ov_entry<1, ov_base>,
                               ov_entry<2, ov_merged<ov_base, ov_delta>>,
                               ov_entry<4, ov_base>,
                               ov_entry<3, ov_delta>>>);

    // equal at the hooks implies equal through the engine
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DWithOnDeltaOnly<DKeepDelta,
                                                     always_drop>,
                                  ov_std_base, ov_std_delta>,
                       ov_apply_t<DDropExtras, ov_std_base,
                                  ov_std_delta>>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DWithOnBaseOnly<DKeepDelta,
                                                    always_drop>,
                                  ov_std_base, ov_std_delta>,
                       ov_apply_t<DDropUnmatchedBase, ov_std_base,
                                  ov_std_delta>>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DWithOnDeltaOnly<
                                      DWithOnBoth<DKeepDelta,
                                                   always_keep_left>,
                                      always_drop>,
                                  ov_std_base, ov_std_delta>,
                       ov_apply_t<DKeepBase, ov_std_base, ov_std_delta>>);

    // ... and replacing only the OVERLAP hook is not enough to get
    // there: that composition still inherits DKeepDelta's lenient
    // extension hook, so its result differs from DKeepBase's by exactly
    // delta's new key.  This isolates which hook contributes which part
    // of the walk's output
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<DWithOnBoth<DKeepDelta,
                                               always_keep_left>,
                                  ov_std_base, ov_std_delta>,
                       ov_list<ov_entry<1, ov_base>,
                               ov_entry<2, ov_base>,
                               ov_entry<4, ov_base>,
                               ov_entry<3, ov_delta>>>);
    D_OV_CHECK(ok,
               !std::is_same_v<
                       ov_apply_t<DWithOnBoth<DKeepDelta,
                                               always_keep_left>,
                                  ov_std_base, ov_std_delta>,
                       ov_apply_t<DKeepBase, ov_std_base, ov_std_delta>>);

    // the sharp case: a relaxed DStrictSubset over a delta that DOES
    // extend.  The engine's lazy lookup resolves to false here, so
    // on_delta_only is really invoked - and it must reach the derived
    // alias, not the base's assert
    using relaxed = DWithOnDeltaOnly<DStrictSubset, identity_t>;

    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<relaxed, ov_std_base, ov_std_delta>,
                       ov_list<ov_entry<1, ov_base>,
                               ov_entry<2, ov_delta>,
                               ov_entry<4, ov_base>,
                               ov_entry<3, ov_delta>>>);
    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<relaxed, ov_std_base, ov_std_delta>,
                       ov_apply_t<DKeepDelta, ov_std_base, ov_std_delta>>);

    // a fully stacked policy still walks correctly
    using stacked =
        DWithOnDeltaOnly<
            DWithOnBaseOnly<
                DWithOnBoth<DKeepBase, always_keep_right>,
                always_drop>,
            identity_t>;

    D_OV_CHECK(ok,
               std::is_same_v<
                       ov_apply_t<stacked, ov_std_base, ov_std_delta>,
                       ov_apply_t<DDropUnmatchedBase, ov_std_base,
                                  ov_std_delta>>);

    return ok;
}

NS_END  // testing
NS_END  // djinterp
