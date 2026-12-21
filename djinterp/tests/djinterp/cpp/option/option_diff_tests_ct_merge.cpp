/*******************************************************************************
* djinterp [option]                               option_diff_tests_ct_merge.cpp
*
*   PART A / A.V - the merge bridge.  Covers the DMergeMode vocabulary, the
* internal merge_mode_policy map (overwrite -> DOverrideReplace;
* add_new_only / keep_existing -> DOverrideKeep), and diff_merge_t, which
* applies the mapped policy through the option_set_override engine.
*
*   The diff_merge_t assertions read the merged set back through
* option_set_find_t / option_set_contains_v and lean on option_override.hpp's
* documented whole-option policy semantics: DKeepDelta replaces on shared
* keys, keep_base retains, and BOTH always append delta-only keys.  This
* section rides the concept-constrained override engine and so is C++20-only.
*
*   Fixtures (a/b/c = alpha/beta/gamma):
*     base  a:1 b:2      delta  b:99 c:3      -> b is the contested key
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/option/option_diff_tests_ct_merge.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.21
*******************************************************************************/

// djinterp
#include "./option_diff_tests.hpp"  // corresponding header


NS_DJINTERP
NS_TESTING

// merge fixtures
// a:1 b:2
using m_base  = DOset<opt<diff_key::alpha, 1>, opt<diff_key::beta, 2>>;
// b:99 c:3
using DMDelta = DOset<opt<diff_key::beta, 99>, opt<diff_key::gamma, 3>>;
using m_empty = DOset<>;
// disjoint w/ a
using DMDOnly = DOset<opt<diff_key::gamma, 3>>;

// the individual options, for identity assertions on the merge result
using DBaseA  = opt<diff_key::alpha, 1>;
using DBaseB  = opt<diff_key::beta,  2>;
using DDeltaB = opt<diff_key::beta,  99>;
using DDeltaC = opt<diff_key::gamma, 3>;

::djinterp::test::DBlockSpec option_diff_ct_merge_block()
{
    ::djinterp::test::DBlockSpec block;
    block.name       = "A.V  compile-time merge bridge";
    block.descriptor =
        "merge_mode -> policy map + diff_merge_t (override engine)";

#if D_ENV_LANG_IS_CPP20_OR_HIGHER

    // ---- DMergeMode vocabulary -------------------------------------------

    block.tests.push_back({
        "merge_mode_enumerators_distinct",
        "add_new_only and keep_existing are distinct enumerators",
        []() -> bool
        {
            // they map to the same policy but remain separate names/values
            constexpr bool ok =
                ( static_cast<int>(DMergeMode::add_new_only) !=
                  static_cast<int>(DMergeMode::keep_existing) );
            static_assert(ok, "add_new_only != keep_existing (as values)");
            return ok;
        } });

    // ---- merge_mode_policy : the mode -> override-policy map --------------

    block.tests.push_back({
        "policy_overwrite_is_replace",
        "overwrite maps to override_replace (delta wins)",
        []() -> bool
        {
            constexpr bool ok = std::is_same_v<
                typename ::djinterp::internal::merge_mode_policy<
                    DMergeMode::overwrite>::type,
                ::djinterp::DOverrideReplace >;
            static_assert(ok, "policy(overwrite) == override_replace");
            return ok;
        } });

    block.tests.push_back({
        "policy_add_new_only_keeps_base",
        "add_new_only: base wins on a shared key; a delta-only key is added",
        []() -> bool
        {
            using policy = typename ::djinterp::internal::merge_mode_policy<
                DMergeMode::add_new_only>::type;
            constexpr bool ok =
                ( std::is_same_v<
                      typename policy::template on_both<int, long>, int>  &&
                  std::is_same_v<
                      typename policy::template on_base_only<int>, int>   &&
                  std::is_same_v<
                      typename policy::template on_delta_only<long>, long> );
            static_assert(ok, "policy(add_new_only): base wins, extends");
            return ok;
        } });

    block.tests.push_back({
        "policy_keep_existing_is_add_new_only",
        "keep_existing maps to add_new_only's policy",
        []() -> bool
        {
            constexpr bool ok = std::is_same_v<
                typename ::djinterp::internal::merge_mode_policy<
                    DMergeMode::keep_existing>::type,
                typename ::djinterp::internal::merge_mode_policy<
                    DMergeMode::add_new_only>::type >;
            static_assert(ok, "policy(keep_existing) == add_new_only's");
            return ok;
        } });

    // ---- diff_merge_t : default mode is overwrite ------------------------

    block.tests.push_back({
        "diff_merge_default_is_overwrite",
        "the defaulted mode equals an explicit overwrite",
        []() -> bool
        {
            constexpr bool ok = std::is_same_v<
                ::djinterp::diff_merge_t<m_base, DMDelta>,
                ::djinterp::diff_merge_t<m_base, DMDelta,
                                         DMergeMode::overwrite> >;
            static_assert(ok, "diff_merge_t<> default == overwrite");
            return ok;
        } });

    // ---- diff_merge_t : overwrite (DKeepDelta) ---------------------------

    block.tests.push_back({
        "diff_merge_overwrite_delta_wins",
        "overwrite: contested key takes the delta's option",
        []() -> bool
        {
            using merged =
                ::djinterp::diff_merge_t<m_base, DMDelta,
                                         DMergeMode::overwrite>;
            constexpr bool b_is_delta = std::is_same_v<
                ::djinterp::option_set_find_t<merged, diff_key::beta>,
                DDeltaB >;
            constexpr bool a_is_base = std::is_same_v<
                ::djinterp::option_set_find_t<merged, diff_key::alpha>,
                DBaseA >;
            static_assert(b_is_delta && a_is_base,
                          "overwrite: b<-delta, a<-base");
            return (b_is_delta && a_is_base);
        } });

    block.tests.push_back({
        "diff_merge_overwrite_extends",
        "overwrite: delta-only keys are appended; all keys present",
        []() -> bool
        {
            using merged =
                ::djinterp::diff_merge_t<m_base, DMDelta,
                                         DMergeMode::overwrite>;
            constexpr bool c_is_delta = std::is_same_v<
                ::djinterp::option_set_find_t<merged, diff_key::gamma>,
                DDeltaC >;
            constexpr bool has_all =
                ( ::djinterp::option_set_contains_v<merged, diff_key::alpha>  &&
                  ::djinterp::option_set_contains_v<merged, diff_key::beta>   &&
                  ::djinterp::option_set_contains_v<merged, diff_key::gamma> );
            static_assert(c_is_delta && has_all, "overwrite extends with c");
            return (c_is_delta && has_all);
        } });

    // ---- diff_merge_t : add_new_only / keep_existing (keep_base) ---------

    block.tests.push_back({
        "diff_merge_add_new_only_base_wins",
        "add_new_only: contested key keeps the base's option",
        []() -> bool
        {
            using merged =
                ::djinterp::diff_merge_t<m_base, DMDelta,
                                         DMergeMode::add_new_only>;
            constexpr bool b_is_base = std::is_same_v<
                ::djinterp::option_set_find_t<merged, diff_key::beta>, DBaseB >;
            constexpr bool c_added = std::is_same_v<
                ::djinterp::option_set_find_t<merged, diff_key::gamma>,
                DDeltaC >;
            static_assert(b_is_base && c_added,
                          "add_new_only: b kept, c still added");
            return (b_is_base && c_added);
        } });

    block.tests.push_back({
        "diff_merge_keep_existing_matches_add_new_only",
        "keep_existing produces the same set as add_new_only",
        []() -> bool
        {
            constexpr bool ok = std::is_same_v<
                ::djinterp::diff_merge_t<m_base, DMDelta,
                                         DMergeMode::keep_existing>,
                ::djinterp::diff_merge_t<m_base, DMDelta,
                                         DMergeMode::add_new_only> >;
            static_assert(ok, "keep_existing == add_new_only");
            return ok;
        } });

    // ---- diff_merge_t : edge cases ---------------------------------------

    block.tests.push_back({
        "diff_merge_disjoint",
        "no shared keys -> union of both, mode-independent",
        []() -> bool
        {
            using ov = ::djinterp::diff_merge_t<
                m_base, DMDOnly, DMergeMode::overwrite>;
            using an = ::djinterp::diff_merge_t<
                m_base, DMDOnly, DMergeMode::add_new_only>;
            constexpr bool same_result = std::is_same_v<ov, an>;
            constexpr bool has_all =
                ( ::djinterp::option_set_contains_v<ov, diff_key::alpha>  &&
                  ::djinterp::option_set_contains_v<ov, diff_key::beta>   &&
                  ::djinterp::option_set_contains_v<ov, diff_key::gamma> );
            static_assert(same_result && has_all,
                          "disjoint merge is a union either way");
            return (same_result && has_all);
        } });

    block.tests.push_back({
        "diff_merge_into_empty_base",
        "empty base -> merged is exactly the delta",
        []() -> bool
        {
            using merged =
                ::djinterp::diff_merge_t<m_empty, DMDelta,
                                         DMergeMode::overwrite>;
            constexpr bool has_delta =
                ( ::djinterp::option_set_contains_v<merged, diff_key::beta> &&
                  ::djinterp::option_set_contains_v<merged, diff_key::gamma> );
            constexpr bool b_is_delta = std::is_same_v<
                ::djinterp::option_set_find_t<merged, diff_key::beta>,
                DDeltaB >;
            static_assert(has_delta && b_is_delta, "merge into {} == delta");
            return (has_delta && b_is_delta);
        } });

    block.tests.push_back({
        "diff_merge_empty_delta",
        "empty delta -> base is preserved unchanged",
        []() -> bool
        {
            using merged =
                ::djinterp::diff_merge_t<m_base, m_empty,
                                         DMergeMode::overwrite>;
            constexpr bool a_kept = std::is_same_v<
                ::djinterp::option_set_find_t<merged, diff_key::alpha>,
                DBaseA >;
            constexpr bool b_kept = std::is_same_v<
                ::djinterp::option_set_find_t<merged, diff_key::beta>, DBaseB >;
            static_assert(a_kept && b_kept, "merge with {} delta == base");
            return (a_kept && b_kept);
        } });

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER

    return block;
}

NS_END  // testing
NS_END  // djinterp
