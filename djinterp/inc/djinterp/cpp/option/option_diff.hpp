/*******************************************************************************
* djinterp [option]                                              option_diff.hpp
*
*   Diff and merge utilities for DOptionSet<>, in both of the shapes
* DOptionSet itself dispatches over (option_set.hpp): the type-level pack
* form, DOptionSet<opt0, opt1, ...>, an immutable compile-time aggregate of
* DOption<> types; and the run-time map form, DOptionSet<Key, Value>, a
* container from keys to values with begin, end, contains, find and insert.
* The header is two self-contained halves that never refer to each other.
*
*   The first, sections 1 to 5, is compile-time: traits that diff entirely
* at the type level, yielding DKeyList<...> results and bool and size_t
* values, built on the public query traits (option_set.hpp) and the
* congruity and extractor machinery (option_set_compare.hpp). Merge is the
* policy-driven option_set_override engine (option_override.hpp);
* diff_merge_t lets a run-time DMergeMode name a policy.
*
*   The second, sections 6 to 8, is run-time: functions that diff any value
* type with the map surface - begin, end, it->key, it->value, contains,
* find - and return a std::vector<key_type>. A diff of values needs the
* mapped_type's operator==.
*
*   The version before the reconciliation of 2026.06.03 targeted a run-time
* "option_layer" chain (parent_type, no_parent, is_overridden,
* contains_locally) that never existed in this subframework; that layer
* diffing is gone. The run-time key and value diff and merge that could be
* kept are the second half, matched to the real option_set_map surface; the
* compile-time half is the one it always lacked.
*
* HOW TO USE
* ----------
*   option_set_added_keys<A, B> names the keys B adds to A, as a DKeyList;
* option_added_keys(base, derived) returns them from two run-time maps.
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
* path:      /inc/djinterp/cpp/option/option_diff.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.12
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KEY-LIST SET OPERATIONS
    -----------------------
    1.  Key-list set operations
         1.  key_list_append
         2.  key_list_append<...>
         3.  key_list_filter_present
         4.  key_list_filter_present<...>
         5.  key_list_filter_dispatch
         6.  key_list_filter_dispatch<...>
2.  KEY-LEVEL DIFF TRAITS
    ---------------------
    1.  Key-level diff traits
         1.  option_set_added_keys
              1.  option_set_added_keys_t
         2.  option_set_removed_keys
              1.  option_set_removed_keys_t
         3.  option_set_common_keys
              1.  option_set_common_keys_t
3.  VALUE-LEVEL DIFF TRAITS
    -----------------------
    1.  Value-level diff traits
         1.  kl_filter_changed
         2.  kl_filter_changed<...>
         3.  kl_changed_dispatch
         4.  kl_changed_dispatch<...>
         5.  option_set_changed_keys
              1.  option_set_changed_keys_t
         6.  option_set_unchanged_keys
              1.  option_set_unchanged_keys_t
4.  DIFF SUMMARY
    ------------
    1.  Diff summary
         1.  option_set_diff_count
              1.  option_set_diff_count_v
         2.  option_set_value_equal
              1.  option_set_value_equal_v
5.  MERGE BRIDGE
    ------------
    1.  Merge bridge
         1.  DMergeMode
         2.  DMergeKeepExtend
         3.  merge_mode_policy
         4.  merge_mode_policy<...>
         5.  merge_mode_policy<...>
         6.  diff_merge_t
              1.  diff_merge_t
6.  KEY-LEVEL DIFF AT RUN TIME
    --------------------------
    1.  Key-level diff at run time
         1.  option_keys_in
         2.  option_added_keys
         3.  option_removed_keys
         4.  option_common_keys
7.  VALUE-LEVEL DIFF AT RUN TIME
    ----------------------------
    1.  Value-level diff at run time
         1.  option_changed_keys
         2.  option_unchanged_keys
         3.  option_diff_count
         4.  option_sets_equal
8.  MERGE AT RUN TIME
    -----------------
    1.  Merge at run time
         1.  option_merge
*/

#ifndef DJINTERP_OPTION_DIFF_HPP
#define DJINTERP_OPTION_DIFF_HPP 1

// djinterp
#include "../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER, the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::integral_constant, std::conditional_t
#include <vector>       // std::vector
// djinterp
#include "../djinterp.hpp"           // framework root
#include "./option.hpp"              // DOption<>
#include "./option_set.hpp"          // DOptionSet<>, its queries
#include "./option_set_compare.hpp"  // DKeyList, keys, congruity, extractors
#include "./option_override.hpp"     // option_set_override_t + policies


NS_DJINTERP

// ###########################################################################
// PART A - COMPILE-TIME
// ###########################################################################


//==============================================================================
// 1.  KEY-LIST SET OPERATIONS
//==============================================================================
// Compile time, over DOptionSet<opt...>: added, removed and common keys.
//
//   These operate on the DKeyList<...> packs produced by
// option_set_keys_t (option_set_compare.hpp).  They are the type-level
// analogs of PART B's runtime key-vector builders.

NS_INTERNAL

// 1.1    Key-list set operations
//------------------------------------------------------------------------------
    // 1.1.1
    // key_list_append
    //   trait: append one NTTP key to a DKeyList<...>.
    template<typename List,
             auto     Key>
    struct key_list_append;

    // 1.1.2
    // key_list_append<...>
    //   trait: the key appended to the list.
    template<auto... Ks,
             auto    Key>
    struct key_list_append<DKeyList<Ks...>, Key>
    {
        using type = DKeyList<Ks..., Key>;
    };

    // 1.1.3
    // key_list_filter_present
    //   trait: walk Source keys, keep those whose presence in Other
    // equals Want.  With Want == true  this yields the intersection of
    // Source with Other; with Want == false it yields Source minus
    // Other.  Other is a DOptionSet queried via option_set_contains_v.
    template<typename Other,
             bool     Want,
             typename Acc,
             auto...  SourceKeys>
    struct key_list_filter_present
    {
        using type = Acc;
    };

    // 1.1.4
    // key_list_filter_present<...>
    //   trait: one key kept or dropped, then the rest.
    template<typename Other,
             bool     Want,
             typename Acc,
             auto     Head,
             auto...  Tail>
    struct key_list_filter_present<Other, Want, Acc, Head, Tail...>
    {
    private:
        static D_CONSTEXPR bool keep =
            (option_set_contains_v<Other, Head> == Want);

        using next_acc = std::conditional_t<
            keep,
            typename key_list_append<Acc, Head>::type,
            Acc>;

    public:
        using type = typename key_list_filter_present<
            Other, Want, next_acc, Tail...>::type;
    };

    // 1.1.5
    // key_list_filter_dispatch
    //   trait: unpack a DKeyList<...> source into key_list_filter_present.
    template<typename SourceList,
             typename Other,
             bool     Want>
    struct key_list_filter_dispatch;

    // 1.1.6
    // key_list_filter_dispatch<...>
    //   trait: the source list unpacked into the filter.
    template<auto...  SourceKeys,
             typename Other,
             bool     Want>
    struct key_list_filter_dispatch<DKeyList<SourceKeys...>, Other, Want>
    {
        using type = typename key_list_filter_present<
            Other, Want, DKeyList<>, SourceKeys...>::type;
    };

NS_END  // internal


//==============================================================================
// 2.  KEY-LEVEL DIFF TRAITS
//==============================================================================
// Compile time.

// 2.1    Key-level diff traits
//------------------------------------------------------------------------------
// 2.1.1
// option_set_added_keys
//   trait: DKeyList<...> of keys present in Derived but not in Base.
// Type-level analog of PART B's option_added_keys.
template<typename Base,
         typename Derived>
struct option_set_added_keys
{
    using type = typename internal::key_list_filter_dispatch<
        option_set_keys_t<Derived>, Base, false>::type;
};

// 2.1.1.1
// option_set_added_keys_t
//   type: option_set_added_keys's result.
template<typename Base,
         typename Derived>
using option_set_added_keys_t =
    typename option_set_added_keys<Base, Derived>::type;

// 2.1.2
// option_set_removed_keys
//   trait: DKeyList<...> of keys present in Base but not in Derived.
template<typename Base,
         typename Derived>
struct option_set_removed_keys
{
    using type = typename internal::key_list_filter_dispatch<
        option_set_keys_t<Base>, Derived, false>::type;
};

// 2.1.2.1
// option_set_removed_keys_t
//   type: option_set_removed_keys's result.
template<typename Base,
         typename Derived>
using option_set_removed_keys_t =
    typename option_set_removed_keys<Base, Derived>::type;

// 2.1.3
// option_set_common_keys
//   trait: DKeyList<...> of keys present in BOTH A and B (drawn from
// A's order).
template<typename A,
         typename B>
struct option_set_common_keys
{
    using type = typename internal::key_list_filter_dispatch<
        option_set_keys_t<A>, B, true>::type;
};

// 2.1.3.1
// option_set_common_keys_t
//   type: option_set_common_keys's result.
template<typename A,
         typename B>
using option_set_common_keys_t = typename option_set_common_keys<A, B>::type;


//==============================================================================
// 3.  VALUE-LEVEL DIFF TRAITS
//==============================================================================
// Compile time: changed and unchanged keys, their extractor a parameter.
//
//   "Value" here is whatever a unary extractor pulls from each option's
// arg pack.  No extractor ships (option_set_compare.hpp retired actual<>,
// default_ and effective with the actual<> carrier); any user extractor
// yielding the {DValueAbsent | DValuePresent<V>} carrier interface.  Comparison
// reuses internal::carrier_eq.

NS_INTERNAL

// 3.1    Value-level diff traits
//------------------------------------------------------------------------------
    // 3.1.1
    // kl_filter_changed
    //   trait: walk A's COMMON keys, keep each per whether the
    // extracted carriers in A and B differ (WantChanged == true) or
    // match (WantChanged == false).  Only keys present in both sets are
    // considered; key-only differences are the domain of added/removed.
    template<typename                 A,
             typename                 B,
             template<typename> typename Extract,
             bool                     WantChanged,
             typename                 Acc,
             auto...                  CommonKeys>
    struct kl_filter_changed
    {
        using type = Acc;
    };

    // 3.1.2
    // kl_filter_changed<...>
    //   trait: one common key kept or dropped by whether its value changed,
    // then the rest.
    template<typename                 A,
             typename                 B,
             template<typename> typename Extract,
             bool                     WantChanged,
             typename                 Acc,
             auto                     Head,
             auto...                  Tail>
    struct kl_filter_changed<A, B, Extract, WantChanged,
                             Acc, Head, Tail...>
    {
    private:
        using a_carrier =
            typename Extract<option_set_find_t<A, Head>>::type;
        using b_carrier =
            typename Extract<option_set_find_t<B, Head>>::type;

        static D_CONSTEXPR bool equal =
            carrier_eq<a_carrier, b_carrier>::value;

        // changed == !equal; keep when (changed == WantChanged).
        static D_CONSTEXPR bool keep = ((!equal) == WantChanged);

        using next_acc = std::conditional_t<
            keep,
            typename key_list_append<Acc, Head>::type,
            Acc>;

    public:
        using type = typename kl_filter_changed<
            A, B, Extract, WantChanged, next_acc, Tail...>::type;
    };

    // 3.1.3
    // kl_changed_dispatch
    //   trait: unpack the common-key list into kl_filter_changed.
    template<typename                 A,
             typename                 B,
             template<typename> typename Extract,
             bool                     WantChanged,
             typename                 CommonList>
    struct kl_changed_dispatch;

    // 3.1.4
    // kl_changed_dispatch<...>
    //   trait: the common keys unpacked into the filter.
    template<typename                 A,
             typename                 B,
             template<typename> typename Extract,
             bool                     WantChanged,
             auto...                  CommonKeys>
    struct kl_changed_dispatch<A, B, Extract, WantChanged,
                               DKeyList<CommonKeys...>>
    {
        using type = typename kl_filter_changed<
            A, B, Extract, WantChanged, DKeyList<>, CommonKeys...>::type;
    };

NS_END  // internal

// 3.1.5
// option_set_changed_keys
//   trait: DKeyList<...> of keys present in BOTH Base and Derived
// whose extracted value differs.  Extractor-parameterized: the caller
// supplies the extractor, as for option_set_value_eq.
template<typename                 Base,
         typename                 Derived,
         template<typename> typename Extract>
struct option_set_changed_keys
{
    using type = typename internal::kl_changed_dispatch<
        Base, Derived, Extract, true,
        option_set_common_keys_t<Base, Derived>>::type;
};

template<typename                 Base,
         typename                 Derived,
// 3.1.5.1
// option_set_changed_keys_t
//   type: option_set_changed_keys's result.
         template<typename> typename Extract>
using option_set_changed_keys_t =
    typename option_set_changed_keys<Base, Derived, Extract>::type;

// 3.1.6
// option_set_unchanged_keys
//   trait: DKeyList<...> of keys present in both sets whose extracted
// value is identical.
template<typename                 Base,
         typename                 Derived,
         template<typename> typename Extract>
struct option_set_unchanged_keys
{
    using type = typename internal::kl_changed_dispatch<
        Base, Derived, Extract, false,
        option_set_common_keys_t<Base, Derived>>::type;
};

template<typename                 Base,
         typename                 Derived,
// 3.1.6.1
// option_set_unchanged_keys_t
//   type: option_set_unchanged_keys's result.
         template<typename> typename Extract>
using option_set_unchanged_keys_t =
    typename option_set_unchanged_keys<Base, Derived, Extract>::type;


//==============================================================================
// 4.  DIFF SUMMARY
//==============================================================================
// Compile time.

// 4.1    Diff summary
//------------------------------------------------------------------------------
// 4.1.1
// option_set_diff_count
//   trait: number of keys that differ between Base and Derived under
// Extract: changed (common keys with differing values) + added + removed.
// Mirrors PART B's option_diff_count.
template<typename                 Base,
         typename                 Derived,
         template<typename> typename Extract>
struct option_set_diff_count
{
    static D_CONSTEXPR std::size_t value =
        ( option_set_changed_keys_t<Base, Derived, Extract>::size +
          option_set_added_keys_t<Base, Derived>::size            +
          option_set_removed_keys_t<Base, Derived>::size );
};

template<typename                 Base,
         typename                 Derived,
// 4.1.1.1
// option_set_diff_count_v
//   constant: option_set_diff_count's value.
         template<typename> typename Extract>
D_CONSTEXPR std::size_t option_set_diff_count_v =
    option_set_diff_count<Base, Derived, Extract>::value;

// 4.1.2
// option_set_value_equal
//   trait: true iff Base and Derived have an empty diff under Extract
// (same keys, same extracted values everywhere).  This is the diff-side
// spelling of option_set_value_eq (option_set_compare.hpp); kept here so
// "are these two diffs empty" reads naturally next to the count.
template<typename                 Base,
         typename                 Derived,
         template<typename> typename Extract>
struct option_set_value_equal :
    std::integral_constant<bool,
        (option_set_diff_count<Base, Derived, Extract>::value == 0)>
{};

template<typename                 Base,
         typename                 Derived,
// 4.1.2.1
// option_set_value_equal_v
//   constant: option_set_value_equal's value.
         template<typename> typename Extract>
D_CONSTEXPR bool option_set_value_equal_v =
    option_set_value_equal<Base, Derived, Extract>::value;


//==============================================================================
// 5.  MERGE BRIDGE
//==============================================================================
// Compile time: DMergeMode to a policy, and diff_merge_t.
//
//   Type-level "merge" is the policy-driven option_set_override engine.
// To let the runtime-style vocabulary (PART B's DMergeMode) name a
// compile-time policy, merge_mode_policy maps each mode to the matching
// override policy, and diff_merge_t applies it.

// 5.1    Merge bridge
//------------------------------------------------------------------------------
// 5.1.1
// DMergeMode
//   enum: conflict-resolution vocabulary shared by both halves.  In
// PART A it selects an override policy via merge_mode_policy; in PART B
// it selects an insert strategy in option_merge.
enum class DMergeMode
{
    // overwrite existing values with the delta's values
    overwrite,

    // keep existing values; add only keys absent from the base
    add_new_only,

    // alias of add_new_only - keep existing, never overwrite
    keep_existing
};

NS_INTERNAL

    // 5.1.2
    // DMergeKeepExtend
    //   type: the base wins on a shared key, and a key only the delta
    // has is added. DOverrideKeep alone drops such a key, which the
    // runtime option_merge never does.
    using DMergeKeepExtend = DWithOnDeltaOnly<DKeepBase, identity_t>;

    // 5.1.3
    // merge_mode_policy
    //   trait: map a DMergeMode to the override policy that realizes
    // it at the type level.
    //     overwrite                  -> DOverrideReplace   (delta wins)
    //     add_new_only/keep_existing -> DMergeKeepExtend  (base wins)
    // In every case delta-only keys are added (extension is allowed),
    // matching the runtime option_merge, which always inserts new keys.
    template<DMergeMode Mode>
    struct merge_mode_policy
    {
        using type = DOverrideReplace;
    };

    // 5.1.4
    // merge_mode_policy<...>
    //   trait: add_new_only: the base wins on a shared key, and the delta's
    // new keys are added.
    template<>
    struct merge_mode_policy<DMergeMode::add_new_only>
    {
        using type = DMergeKeepExtend;
    };

    // 5.1.5
    // merge_mode_policy<...>
    //   trait: keep_existing: the base wins, the delta's new keys dropped.
    template<>
    struct merge_mode_policy<DMergeMode::keep_existing>
    {
        using type = DMergeKeepExtend;
    };

NS_END  // internal

// 5.1.6
// diff_merge_t
//   trait: merge Derived into Base at the type level under a runtime-
// style DMergeMode, yielding a new option_set.  Sugar over
// option_set_override_t with the mode mapped to a policy.  For full
// control (value_only_delta, strict, DArgUnionDelta, ...) call
// option_set_override_t directly.
//
// Usage:
//   using merged = diff_merge_t<base_set, delta_set>;  // overwrite
//   using added  = diff_merge_t<base_set, delta_set, DMergeMode::add_new_only>;
template<typename   Base,
         typename   Derived,
         DMergeMode Mode = DMergeMode::overwrite>
// 5.1.6.1
// diff_merge_t
//   type: diff_merge's result.
using diff_merge_t = option_set_override_t<Base,
                                           Derived,
                           typename internal::merge_mode_policy<Mode>::type>;

// ###########################################################################
// PART B - RUNTIME
// ###########################################################################
//
//   Functions over any value exposing the runtime option_set_map surface
// (the DOptionSet<Key, Value> form, or any type with the same shape):
//     ::key_type, ::mapped_type,
//     begin()/end() over entries with public .key / .value,
//     contains(key), find(key), insert(k,v), insert_or_assign(k,v).
//
//   These never touch the type-level pack form; they are ordinary
// runtime algorithms.


//==============================================================================
// 6.  KEY-LEVEL DIFF AT RUN TIME
//==============================================================================
// Functions over the option_set_map surface.

// 6.1    Key-level diff at run time
//------------------------------------------------------------------------------
// 6.1.1
/**
 * @brief Returns all keys present in _set.
 *
 * @param[in] _set  the option set/map to enumerate.
 * @return a std::vector<key_type> of every key in _set, in iteration order.
 */
template<typename Set>
std::vector<typename Set::key_type>
option_keys_in(
    const Set& _set
)
{
    typedef typename Set::key_type key_type;

    std::vector<key_type> result;

    // every key, in the set's order
    for (auto it = _set.begin(); it != _set.end(); ++it)
    {
        result.push_back(it->key);
    }

    return result;
}

// 6.1.2
/**
 * @brief Keys present in _derived but not in _base (keys the derived set
 *        introduces).
 *
 * @param[in] _base     the baseline set.
 * @param[in] _derived  the set compared against the baseline.
 * @return a std::vector<key_type> of the added keys.
 */
template<typename SetA,
         typename SetB>
std::vector<typename SetA::key_type>
option_added_keys(
    const SetA& _base,
    const SetB& _derived
)
{
    typedef typename SetA::key_type key_type;

    std::vector<key_type> result;

    // collect derived keys absent from base
    for (auto it = _derived.begin(); it != _derived.end(); ++it)
    {
        // a key the base lacks was added
        if (!_base.contains(it->key))
        {
            result.push_back(it->key);
        }
    }

    return result;
}

// 6.1.3
/**
 * @brief Keys present in _base but not in _derived (keys that were dropped).
 *
 * @param[in] _base     the baseline set.
 * @param[in] _derived  the set compared against the baseline.
 * @return a std::vector<key_type> of the removed keys.
 */
template<typename SetA,
         typename SetB>
std::vector<typename SetA::key_type>
option_removed_keys(
    const SetA& _base,
    const SetB& _derived
)
{
    typedef typename SetA::key_type key_type;

    std::vector<key_type> result;

    // collect base keys absent from derived
    for (auto it = _base.begin(); it != _base.end(); ++it)
    {
        // a key the derived set lacks was removed
        if (!_derived.contains(it->key))
        {
            result.push_back(it->key);
        }
    }

    return result;
}

// 6.1.4
/**
 * @brief Keys present in both _a and _b.
 *
 * @param[in] _a  the first set (supplies iteration order).
 * @param[in] _b  the second set.
 * @return a std::vector<key_type> of the shared keys.
 */
template<typename SetA,
         typename SetB>
std::vector<typename SetA::key_type>
option_common_keys(
    const SetA& _a,
    const SetB& _b
)
{
    typedef typename SetA::key_type key_type;

    std::vector<key_type> result;

    // collect a's keys that also appear in b
    for (auto it = _a.begin(); it != _a.end(); ++it)
    {
        // a key both sets hold is common
        if (_b.contains(it->key))
        {
            result.push_back(it->key);
        }
    }

    return result;
}


//==============================================================================
// 7.  VALUE-LEVEL DIFF AT RUN TIME
//==============================================================================
// Require mapped_type to support operator==.

// 7.1    Value-level diff at run time
//------------------------------------------------------------------------------
// 7.1.1
/**
 * @brief Keys present in both sets whose values differ.
 *
 * @param[in] _base     the baseline set.
 * @param[in] _derived  the set compared against the baseline.
 * @return a std::vector<key_type> of the common keys whose values differ.
 */
template<typename SetA,
         typename SetB>
std::vector<typename SetA::key_type>
option_changed_keys(
    const SetA& _base,
    const SetB& _derived
)
{
    typedef typename SetA::key_type key_type;

    std::vector<key_type> result;

    // for each base key also in derived, compare values
    for (auto it = _base.begin(); it != _base.end(); ++it)
    {
        auto derived_it = _derived.find(it->key);

        // a key both hold, whose values differ, changed
        if (derived_it != _derived.end())
        {
            if (!(it->value == derived_it->value))
            {
                result.push_back(it->key);
            }
        }
    }

    return result;
}

// 7.1.2
/**
 * @brief Keys present in both sets with identical values.
 *
 * @param[in] _base     the baseline set.
 * @param[in] _derived  the set compared against the baseline.
 * @return a std::vector<key_type> of the common keys whose values match.
 */
template<typename SetA,
         typename SetB>
std::vector<typename SetA::key_type>
option_unchanged_keys(
    const SetA& _base,
    const SetB& _derived
)
{
    typedef typename SetA::key_type key_type;

    std::vector<key_type> result;

    // for each base key also in derived, compare values
    for (auto it = _base.begin(); it != _base.end(); ++it)
    {
        auto derived_it = _derived.find(it->key);

        // a key both hold, whose values agree, is unchanged
        if (derived_it != _derived.end())
        {
            if (it->value == derived_it->value)
            {
                result.push_back(it->key);
            }
        }
    }

    return result;
}

// 7.1.3
/**
 * @brief Number of keys that differ between _base and _derived (changed + added
 *        + removed).
 *
 * @param[in] _base     the baseline set.
 * @param[in] _derived  the set compared against the baseline.
 * @return the count of differing keys as a std::size_t.
 */
template<typename SetA,
         typename SetB>
std::size_t
option_diff_count(
    const SetA& _base,
    const SetB& _derived
)
{
    std::size_t count;

    count = 0;

    // count removed + changed against base
    for (auto it = _base.begin(); it != _base.end(); ++it)
    {
        auto derived_it = _derived.find(it->key);

        // a base key the derived set lacks, or holds with another value
        if (derived_it == _derived.end())
        {
            // removed
            ++count;
        }
        else if (!(it->value == derived_it->value))
        {
            // changed
            ++count;
        }
    }

    // count added (in derived, absent from base)
    for (auto it = _derived.begin(); it != _derived.end(); ++it)
    {
        // a derived key the base lacks
        if (!_base.contains(it->key))
        {
            ++count;
        }
    }

    return count;
}

// 7.1.4
/**
 * @brief True iff both sets have the same keys with the same values.
 *
 * @param[in] _a  the first set.
 * @param[in] _b  the second set.
 * @return true iff the diff count between _a and _b is zero; false otherwise.
 */
template<typename SetA,
         typename SetB>
bool
option_sets_equal(
    const SetA& _a,
    const SetB& _b
)
{
    return (option_diff_count(_a,
                              _b) == 0);
}


//==============================================================================
// 8.  MERGE AT RUN TIME
//==============================================================================

// 8.1    Merge at run time
//------------------------------------------------------------------------------
// 8.1.1
/**
 * @brief Merges entries from _source into _target per _mode: overwrite
 *        assigns every source key into the target (insert or update);
 *        add_new_only inserts only keys absent from the target;
 *        keep_existing is the same as add_new_only (never overwrites).
 *
 * @param[in,out] _target  the set receiving entries; modified in place.
 * @param[in]     _source  the set whose entries are merged in.
 * @param[in]     _mode    the conflict-resolution strategy; overwrite by
 *                          default.
 * @return the number of entries inserted or modified as a std::size_t.
 */
template<typename Target,
         typename Source>
std::size_t
option_merge(
    Target&       _target,
    const Source& _source,
    DMergeMode    _mode = DMergeMode::overwrite
)
{
    std::size_t count;

    count = 0;

    // fold each source entry into target per the mode
    for (auto it = _source.begin(); it != _source.end(); ++it)
    {
        bool exists = _target.contains(it->key);

        // the two modes that never overwrite insert only what is absent
        if ( (_mode == DMergeMode::add_new_only) ||
             (_mode == DMergeMode::keep_existing) )
        {
            if (!exists)
            {
                _target.insert(it->key,
                               it->value);
                ++count;
            }
        }
        else  // overwrite
        {
            _target.insert_or_assign(it->key,
                                     it->value);
            ++count;
        }
    }

    return count;
}

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_OPTION_DIFF_HPP
