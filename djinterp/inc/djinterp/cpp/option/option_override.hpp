/*******************************************************************************
* djinterp [option]                                          option_override.hpp
*
*   The option-aware override engine, and the option-specific policies
* built on the abstract override foundation. The engine,
* option_set_override, walks two flat option tuples, A the base and B the
* delta, and emits a new DOptionSet under a policy the caller names: for
* each option in A, policy::on_both<A_opt, B_opt> where its key is in B,
* else policy::on_base_only<A_opt>; then for each option in B whose key is
* not in A, policy::on_delta_only<B_opt>. A policy may return `dropped` to
* filter a position out; otherwise it returns a DOption<>-shaped type,
* appended to the accumulator.
*
*   on_delta_only is reached through a lazy SFINAE wrapper, instantiated
* only for keys that really are in B and not in A: what lets DStrictSubset
* fail hard on an extension without the concept probe firing its assertion
* early.
*
*   It gives one option-aware merge metafunction, merge_args_union<B, D>,
* the args concatenated, D's first, so that a first-match find_arg makes
* the delta win without a separate dedupe; and four policies for direct
* use: DOverrideReplace, DKeepDelta; DOverrideSubset, DDropExtras;
* DOverrideStrict, DStrictSubset; and DArgUnionDelta, DWithOnBoth<DKeepDelta,
* merge_args_union>.
*
* HOW TO USE
* ----------
*   option_set_override_t<Base, Delta, DOverrideReplace> names the merged
* set; option_compose.hpp's idioms reach it for most callers.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++17; below it, the
* header is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/option/option_override.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  REBUILDING AN OPTION
    --------------------
    1.  Rebuilding an option
         1.  option_args_as_tuple
         2.  option_args_as_tuple<...>
              1.  option_args_as_tuple_t
         3.  rebuild_option_from_tuple
         4.  rebuild_option_from_tuple<...>
         5.  rebuild_option_from_tuple<...>
         6.  replace_or_append_arg
         7.  option_swap_arg
         8.  option_swap_arg<...>
         9.  option_swap_arg<...>
2.  MERGING ARGUMENTS
    -----------------
    1.  Merging arguments
         1.  merge_args_union
         2.  merge_args_union<...>
         3.  merge_args_union<...>
         4.  merge_args_union<...>
         5.  merge_args_union<...>
3.  LAZY DELTA SELECTION
    --------------------
    1.  Lazy delta selection
         1.  lazy_delta_only
         2.  lazy_delta_only<...>
         3.  append_if_kept
         4.  append_if_kept<...>
4.  THE OVERRIDE ENGINE
    -------------------
    1.  The override engine
         1.  ov_pick
         2.  ov_pick<...>
         3.  override_walk_a
         4.  override_walk_a<...>
         5.  override_walk_b_extras
         6.  override_walk_b_extras<...>
         7.  tuple_to_option_set
         8.  tuple_to_option_set<...>
         9.  option_set_override
         10. option_set_override<...>
              1.  option_set_override_t
5.  READY-MADE POLICIES
    -------------------
    1.  Ready-made policies
         1.  DArgUnionDelta
*/

#ifndef DJINTERP_OPTION_OVERRIDE_HPP
#define DJINTERP_OPTION_OVERRIDE_HPP 1

// djinterp
#include "../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER, the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // kept for includers
#include <tuple>        // std::tuple_cat, std::tuple
#include <type_traits>  // std::conditional_t
#include <utility>      // std::declval
// djinterp
#include "../djinterp.hpp"       // framework root
#include "../meta/override.hpp"  // the override paradigm
#include "./option.hpp"          // DOption<>, is_option_v
#include "./option_set.hpp"      // DOptionSet<>, its queries


NS_DJINTERP


//==============================================================================
// 1.  REBUILDING AN OPTION
//==============================================================================

NS_INTERNAL

// 1.1    Rebuilding an option
//------------------------------------------------------------------------------
    // 1.1.1
    // option_args_as_tuple
    //   trait: yields std::tuple<args...> of an option (empty
    // tuple for a unary option).
    template<typename Opt>
    struct option_args_as_tuple
    {
        using type = std::tuple<>;
    };

    // 1.1.2
    // option_args_as_tuple<...>
    //   trait: an option with args: its args as a std::tuple.
    template<auto        Key,
             typename    First,
             typename... Rest>
    struct option_args_as_tuple<DOption<Key, First, Rest...>>
    {
        using type = std::tuple<First, Rest...>;
    };

    // 1.1.2.1
    // option_args_as_tuple_t
    //   type: option_args_as_tuple's result.
    template<typename Opt>
    using option_args_as_tuple_t =
        typename option_args_as_tuple<Opt>::type;

    // 1.1.3
    // rebuild_option_from_tuple
    //   trait: rebuilds DOption<Key, args...> from a std::tuple
    // of arg types.  Inverse of option_args_as_tuple for a known key.
    template<auto     Key,
             typename Tup>
    struct rebuild_option_from_tuple;

    // 1.1.4
    // rebuild_option_from_tuple<...>
    //   trait: no args: the unary DOption<Key>.
    template<auto Key>
    struct rebuild_option_from_tuple<Key, std::tuple<>>
    {
        using type = DOption<Key>;
    };

    // 1.1.5
    // rebuild_option_from_tuple<...>
    //   trait: args: DOption<Key, Args...>.
    template<auto        Key,
             typename... Args>
    struct rebuild_option_from_tuple<Key, std::tuple<Args...>>
    {
        using type = DOption<Key, Args...>;
    };

    // 1.1.6
    // replace_or_append_arg
    //   trait: walk In..., emit Out... where each arg satisfying
    // Predicate is replaced by New.  If no arg matched at the end,
    // append New.  (Formerly used by the removed merge_actual_only;
    //  currently unused � see the section II note.)
    template<template<typename> typename Predicate,
             typename                    New,
             typename                    Out,
             bool                        Replaced,
             typename...                 In>
    struct replace_or_append_arg;

    // replace_or_append_arg<Predicate, New, std::tuple<Out...>, Replaced>
    //   trait: no more input: New appended where nothing was replaced.
    template<template<typename> typename Predicate,
             typename                    New,
             typename...                 Out,
             bool                        Replaced>
    struct replace_or_append_arg<Predicate, New,
                                 std::tuple<Out...>, Replaced>
    {
        using type = std::conditional_t<
            Replaced,
            std::tuple<Out...>,
            std::tuple<Out..., New>>;
    };

    // replace_or_append_arg<..., Head, Tail...>
    //   trait: the head replaced where it matches, then the rest.
    template<template<typename> typename Predicate,
             typename                    New,
             typename...                 Out,
             bool                        Replaced,
             typename                    Head,
             typename...                 Tail>
    struct replace_or_append_arg<Predicate, New,
                                 std::tuple<Out...>, Replaced,
                                 Head, Tail...>
    {
    private:
        static constexpr bool head_matches = Predicate<Head>::value;

        using head_emit = std::conditional_t<head_matches, New, Head>;

    public:
        using type = typename replace_or_append_arg<
            Predicate, New,
            std::tuple<Out..., head_emit>,
            ( (Replaced) ||
              (head_matches) ),
            Tail...>::type;
    };

    // 1.1.7
    // option_swap_arg
    //   trait: produce a new DOption<Key, ...> with the same args as
    // Opt except that any arg matching Predicate is replaced by
    // NewArg.  If no arg matched, NewArg is appended.
    template<typename                  Opt,
             template<typename> typename  Predicate,
             typename                  NewArg>
    struct option_swap_arg;

    // 1.1.8
    // option_swap_arg<...>
    //   trait: an option with args: the matching arg replaced, or NewArg
    // appended.
    template<auto                      Key,
             typename...               Args,
             template<typename> typename  Predicate,
             typename                  NewArg>
    struct option_swap_arg<DOption<Key, Args...>, Predicate, NewArg>
    {
    private:
        using new_args_tuple = typename replace_or_append_arg<
            Predicate, NewArg,
            std::tuple<>, false,
            Args...>::type;

    public:
        using type = typename rebuild_option_from_tuple<
            Key, new_args_tuple>::type;
    };

    // 1.1.9
    // option_swap_arg<...>
    //   trait: a unary option: NewArg its one arg.
    template<auto                      Key,
             template<typename> typename  Predicate,
             typename                  NewArg>
    struct option_swap_arg<DOption<Key>, Predicate, NewArg>
    {
        using type = DOption<Key, NewArg>;
    };

NS_END  // internal


//==============================================================================
// 2.  MERGING ARGUMENTS
//==============================================================================

// NOTE: `merge_actual_only` was removed here.  It belonged to the
// obsolete `actual<>` value-merge feature: it depended on the
// `is_actual` / `option_actual_tag_t<>` / `option_has_actual_v<>`
// vocabulary, which was retired together with the `actual<>` option
// carrier (no longer defined anywhere in the option layer).  Its only
// consumers, the `value_only_delta` / `value_only_strict` policies in
// section V, were never instantiated and have likewise been removed.
// The generic swap helpers in section I (option_swap_arg,
// replace_or_append_arg, rebuild_option_from_tuple) are left in place
// but are now unused; remove them too if a full cleanup is desired.

// 2.1    Merging arguments
//------------------------------------------------------------------------------
// 2.1.1
// merge_args_union
//   trait: concatenated args with D's first, B's second.  Because
// option_find_arg / find_arg return the FIRST match, putting D's
// args first means D wins for any role queried by predicate (actual,
// default_, verifier, description, opposes, ...) without requiring
// the metafn to know any specific predicate.  The result tuple may
// carry duplicates by tag role; downstream queries skip them by
// design.
// Primary template: a neutral fallback for operands that are NOT a matching
// pair of same-keyed options.  It exists so DArgUnionDelta (section V) can
// satisfy the container-agnostic OverridePolicy concept, whose probe forms
// on_both<int, int> == merge_args_union<int, int>::type.  Every REAL engine
// call supplies two options sharing a key and therefore selects one of the
// partial specializations below; the primary is only ever reached by the
// concept probe (or by deliberate misuse, which now yields `dropped` rather
// than a hard error).
template<typename B,
         typename D>
struct merge_args_union
{
    using type = DDropped;
};

// 2.1.2
// merge_args_union<...>
//   trait: both with args: the delta's first, then the base's.
template<auto        Key,
         typename... BaseArgs,
         typename... DeltaArgs>
struct merge_args_union<DOption<Key, BaseArgs...>, DOption<Key, DeltaArgs...>>
{
    using type = DOption<Key, DeltaArgs..., BaseArgs...>;
};

// 2.1.3
// merge_args_union<...>
//   trait: only the delta with args: the delta's.
template<auto        Key,
         typename... DeltaArgs>
struct merge_args_union<DOption<Key>, DOption<Key, DeltaArgs...>>
{
    using type = DOption<Key, DeltaArgs...>;
};

// 2.1.4
// merge_args_union<...>
//   trait: only the base with args: the base's.
template<auto        Key,
         typename... BaseArgs>
struct merge_args_union<DOption<Key, BaseArgs...>, DOption<Key>>
{
    using type = DOption<Key, BaseArgs...>;
};

// 2.1.5
// merge_args_union<...>
//   trait: neither with args: the unary option.
template<auto Key>
struct merge_args_union<DOption<Key>, DOption<Key>>
{
    using type = DOption<Key>;
};


//==============================================================================
// 3.  LAZY DELTA SELECTION
//==============================================================================

NS_INTERNAL

// 3.1    Lazy delta selection
//------------------------------------------------------------------------------
    // 3.1.1
    // lazy_delta_only
    //   trait: lazy access to a policy's on_delta_only<D> alias.
    // When Drop is true, the policy alias is NEVER instantiated -
    // this is what protects DStrictSubset's static_assert from firing
    // for keys that already exist in base.  When Drop is false (the
    // key is genuinely delta-only), the policy alias is instantiated
    // and any embedded assert fires legitimately.
    template<bool     Drop,
             typename Policy,
             typename D>
    struct lazy_delta_only
    {
        using type = typename Policy::template on_delta_only<D>;
    };

    // 3.1.2
    // lazy_delta_only<...>
    //   trait: a key only the delta has: the policy's on_delta_only<D>,
    // instantiated only here.
    template<typename Policy,
             typename D>
    struct lazy_delta_only<true, Policy, D>
    {
        using type = DDropped;
    };

    // 3.1.3
    // append_if_kept
    //   trait: appends Type to a std::tuple<...> unless Type is the
    // dropped sentinel.
    template<typename Tup,
             typename Type>
    struct append_if_kept
    {
        using type = decltype(std::tuple_cat(std::declval<Tup>(),
                                             std::declval<std::tuple<Type>>()));
    };

    // 3.1.4
    // append_if_kept<...>
    //   trait: a dropped position: the tuple as it was.
    template<typename Tup>
    struct append_if_kept<Tup, DDropped>
    {
        using type = Tup;
    };

NS_END  // internal


//==============================================================================
// 4.  THE OVERRIDE ENGINE
//==============================================================================

NS_INTERNAL

// 4.1    The override engine
//------------------------------------------------------------------------------
    // 4.1.1
    // ov_pick
    //   trait: the base-vs-both branch of override_walk_a, at namespace scope
    // so it is portable (an equivalent member specialization is a non-standard
    // extension GCC rejects).  Laziness is preserved exactly: on_both and
    // option_set_find_t are named ONLY in the InB == true specialization, so a
    // base-only key never instantiates the merge (crucial for merge-based
    // policies such as DArgUnionDelta) and the concept probe is never engaged.
    template<bool     InB,
             typename Policy,
             typename B,
             typename Head>
    struct ov_pick
    {
        using type = typename Policy::template on_base_only<Head>;
    };

    // 4.1.2
    // ov_pick<...>
    //   trait: a key the delta shares: the policy's on_both.
    template<typename Policy,
             typename B,
             typename Head>
    struct ov_pick<true, Policy, B, Head>
    {
        using type = typename Policy::template on_both<
            Head,
            option_set_find_t<B, Head::key>>;
    };

    // 4.1.3
    // override_walk_a
    //   trait: for each option in A, look it up in B and apply the
    // appropriate policy hook (on_both or on_base_only).
    template<typename    Policy,
             typename    B,
             typename    Acc,
             typename... AOpts>
    struct override_walk_a
    {
        using type = Acc;
    };

    // 4.1.4
    // override_walk_a<...>
    //   trait: one of the base's options picked, then the rest.
    template<typename    Policy,
             typename    B,
             typename    Acc,
             typename    Head,
             typename... Tail>
    struct override_walk_a<Policy, B, Acc, Head, Tail...>
    {
    private:
        static constexpr bool in_b =
            option_set_contains_v<B, Head::key>;

        using produced =
            typename ov_pick<in_b, Policy, B, Head>::type;

        using next_acc =
            typename append_if_kept<Acc, produced>::type;

    public:
        using type = typename override_walk_a<
            Policy, B, next_acc, Tail...>::type;
    };

    // 4.1.5
    // override_walk_b_extras
    //   trait: walk B's options, emit on_delta_only for keys NOT
    // already produced from A.  Uses lazy_delta_only so a strict
    // policy's assert is only triggered when an actual extension is
    // detected.
    template<typename    Policy,
             typename    A,
             typename    Acc,
             typename... BOpts>
    struct override_walk_b_extras
    {
        using type = Acc;
    };

    // 4.1.6
    // override_walk_b_extras<...>
    //   trait: one of the delta's options, kept where the base lacks its
    // key, then the rest.
    template<typename    Policy,
             typename    A,
             typename    Acc,
             typename    Head,
             typename... Tail>
    struct override_walk_b_extras<Policy, A, Acc, Head, Tail...>
    {
    private:
        static constexpr bool in_a =
            option_set_contains_v<A, Head::key>;

        // in_a == true  -> already handled by walk_a, drop here.
        // in_a == false -> ask the policy what to do with the extension.
        using produced =
            typename lazy_delta_only<in_a, Policy, Head>::type;

        using next_acc =
            typename append_if_kept<Acc, produced>::type;

    public:
        using type = typename override_walk_b_extras<
            Policy, A, next_acc, Tail...>::type;
    };

    // 4.1.7
    // tuple_to_option_set
    //   trait: lift a std::tuple<options...> back into DOptionSet<...>.
    template<typename Tup>
    struct tuple_to_option_set;

    // 4.1.8
    // tuple_to_option_set<...>
    //   trait: a std::tuple's options as an option_set.
    template<typename... Opts>
    struct tuple_to_option_set<std::tuple<Opts...>>
    {
        using type = DOptionSet<Opts...>;
    };

NS_END  // internal

// 4.1.9
// option_set_override
//   trait: yields DOptionSet<...> = A overridden by B under Policy.
//   The result preserves A's ordering for keys present in A, with
// B-only extensions (if the policy allows them) appended in B's
// order.  Duplicate keys are caught by DOptionSet's own checks at
// final instantiation - so a policy that produces a colliding key
// is a hard error at the right moment.
template<typename                        A,
         typename                        B,
         D_CONCEPT_PARAM(OverridePolicy) Policy>
struct option_set_override;

// 4.1.10
// option_set_override<...>
//   trait: two option_sets: the base walked, then the delta's extras.
template<typename...                     AOpts,
         typename...                     BOpts,
         D_CONCEPT_PARAM(OverridePolicy) Policy>
struct option_set_override<DOptionSet<AOpts...>,
                           DOptionSet<BOpts...>,
                           Policy>
{
    //   THE CONTRACT, restored below C++20. D_CONCEPT_PARAM elides the
    // constraint on tiers without concepts, so this is where it is checked
    // instead. One assertion covers the whole family: every alias in
    // option_compose.hpp funnels through option_set_override_t into this
    // specialization, and an alias template has no body to assert in.
    D_STATIC_ASSERT(
        is_override_policy<Policy>::value,
        "option_set_override: Policy must expose nested template aliases "
        "on_base_only<B> and on_both<B, D>. See is_override_policy in "
        "core/meta/override.hpp.");

private:
    using a_flat = typename DOptionSet<AOpts...>::flat_options_t;
    using b_flat = typename DOptionSet<BOpts...>::flat_options_t;

    // unpack_a<...>
    //   trait: the base's flat options unpacked into the walk.
    template<typename Type>
    struct unpack_a;

    // unpack_a<...>
    //   trait: the base's flat options unpacked into the walk.
    template<typename... O>
    struct unpack_a<std::tuple<O...>>
    {
        using type = typename internal::override_walk_a<
            Policy, DOptionSet<BOpts...>, std::tuple<>, O...>::type;
    };

    using after_a = typename unpack_a<a_flat>::type;

    // unpack_b<...>
    //   trait: the delta's flat options unpacked into the walk.
    template<typename Type>
    struct unpack_b;

    // unpack_b<...>
    //   trait: the delta's flat options unpacked into the walk.
    template<typename... O>
    struct unpack_b<std::tuple<O...>>
    {
        using type = typename internal::override_walk_b_extras<
            Policy, DOptionSet<AOpts...>, after_a, O...>::type;
    };

    using merged_tuple = typename unpack_b<b_flat>::type;

public:
    using type =
        typename internal::tuple_to_option_set<merged_tuple>::type;
};

// 4.1.10.1
// option_set_override_t
//   type: option_set_override's result.
template<typename                        A,
         typename                        B,
         D_CONCEPT_PARAM(OverridePolicy) Policy>
using option_set_override_t =
    typename option_set_override<A, B, Policy>::type;


//==============================================================================
// 5.  READY-MADE POLICIES
//==============================================================================

// the paradigm's primitives, given names that read well at call sites in
// the option vocabulary

// DOverrideReplace
//   type: the standard override, DKeepDelta: the delta wins.
using DOverrideReplace = DKeepDelta;

// DOverrideKeep
//   type: keep_base: the base wins, the delta ignored.
using DOverrideKeep = DKeepBase;

// DOverrideSubset
//   type: DDropExtras: the delta must overlap the base.
using DOverrideSubset = DDropExtras;

// DOverrideStrict
//   type: DStrictSubset: a delta that extends the base is an error.
using DOverrideStrict = DStrictSubset;

// DOverrideFilter
//   type: DDropUnmatchedBase: only the delta's keys are kept.
using DOverrideFilter = DDropUnmatchedBase;

// NOTE: `value_only_delta` / `value_only_strict` removed with the
// obsolete `merge_actual_only` (see section II).  If the value-only
// merge feature is reinstated, restore the `actual<>` vocabulary
// first, then re-add these two aliases.

// 5.1    Ready-made policies
//------------------------------------------------------------------------------
// 5.1.1
// DArgUnionDelta
//   type: union of args (D first, B second).  All B args are
// preserved; D args win on any tag-role lookup via find_arg's
// first-match semantics.
using DArgUnionDelta =
    DWithOnBoth<DKeepDelta, merge_args_union>;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_OPTION_OVERRIDE_HPP
