/*******************************************************************************
* djinterp [option]                                               option_set.hpp
*
*   The DOptionSet<> core type, and the structural machinery that builds
* one safely: expand_option, the per-entry ::expanded_t customization point;
* flatten_tuples_t, a type-level tuple_cat; run_set_checks, the static
* assertions that every entry is an option, of one key type, its key
* unique; and DOptionSet, the type callers name. The queries over an
* instantiated set - is_option_set, its key_type, contains and find - and
* their C++20 concept analogs live here too, folded in from the former
* option_set_traits.hpp and option_set_concepts.hpp. The concepts, and the
* one constrained query that needs a requires-clause, option_set_key_type,
* compile only where the toolchain has concepts; the rest of the header
* serves down to its own floor.
*
*   Its contract was made stricter on 2026.05.27. DOptionSet accepted any
* "keyed" type before, one exposing ::key and ::key_type; now every entry,
* after expansion through ::expanded_t, must be a DOption<...> by
* is_option_v. A multi-expander, a type exposing ::expanded_t, must expand
* to a tuple of DOption<>s, or to an empty tuple, the right shape for a
* passthrough marker (meta/passthrough.hpp and option_passthrough.hpp). The
* loose is_keyed contract is retired: a custom option-like type meets
* is_option_v, by specializing the trait or, more idiomatically, by being
* some DOption<K, ...> specialization.
*
*   It depends on option.hpp, for DOption<> and is_option_v, and on
* util/lookup, for value_pack_unique, contains_key and find_by_key. It does
* not depend on option_factory.hpp: it speaks only of DOption<>
* instantiations already made.
*
* HOW TO USE
* ----------
*   DOptionSet<DOption<k::a>, DOption<k::b, field<int>>> names a set;
* option_set_contains<S, k::a>::value asks whether it holds a key; an
* instance of a set with field<T> slots reads and writes them with get<>
* and set<>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++17; the concepts
* from C++20. Below C++17, the header is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/option/option_set.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  EXPANSION
    ---------
    1.  Expansion
         1.  expand_option
         2.  expand_option<...>
              1.  expand_option_t
2.  FLATTENING
    ----------
    1.  Flattening
         1.  flatten_tuples_t
3.  SET CHECKS
    ----------
    1.  Set checks
         1.  are_all_options
         2.  are_all_options<...>
         3.  all_same_type
         4.  all_same_type<...>
         5.  all_same_type<...>
         6.  run_set_checks
         7.  run_set_checks<...>
4.  THE OPTION SET
    --------------
    1.  The pack
         1.  DOptionSetPack
5.  FIELDS AND VALUES
    -----------------
    1.  Fields and values
         1.  field
         2.  DUnit
         3.  DUnaryOption
         4.  option_field
         5.  option_field<...>
         6.  store_values
         7.  store_values<...>
         8.  os_slot
         9.  os_slot<...>
         10. option_field_t
6.  QUERIES
    -------
    1.  Queries
         1.  is_option_set
         2.  is_option_set<...>
              1.  is_option_set_v
         3.  option_set_key_type
         4.  option_set_key_type<...>
              1.  option_set_key_type_t
         5.  option_set_contains
         6.  option_set_contains<...>
              1.  option_set_contains_v
         7.  option_set_find
         8.  option_set_find<...>
              1.  option_set_find_t
7.  CONCEPTS
    --------
    1.  Concepts
         1.  keyed_type
         2.  option_set_type
         3.  option_set_containing
         4.  option_set_findable
         5.  non_empty_option_set_type
*/

#ifndef DJINTERP_OPTION_SET_HPP
#define DJINTERP_OPTION_SET_HPP 1

// djinterp
#include "../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER, the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <tuple>        // std::tuple_element_t, std::tuple_size, std::tuple_cat
#include <type_traits>  // std::is_same, std::void_t, std::integral_constant
#include <utility>      // std::declval
// djinterp
#include "../djinterp.hpp"            // framework root
#include "../meta/type_utility.hpp"   // clean_t
#include "../util/lookup/lookup.hpp"  // contains_key, find_by_key
#include "./option.hpp"               // DOption<>, is_option_v


NS_DJINTERP


//==============================================================================
// 1.  EXPANSION
//==============================================================================

// 1.1    Expansion
//------------------------------------------------------------------------------
// 1.1.1
// expand_option
//   trait: yields std::tuple<...> for ONE user-supplied entry.
//   Default specialization: an entry is its own expansion
// (wrapped in a single-element tuple).  An entry opts into
// multi-expansion by exposing a nested `::expanded_t =
// std::tuple<...>` alias.  This is the ONLY customization
// point - detection is structural, so adding a new
// multi-expanding type requires NO specialization here.
//
//   POST-EXPANSION CONTRACT:
//   The flattened union of every entry's expand_option_t MUST
// be a tuple of DOption<>s.  Multi-expanders that yield non-
// option types are rejected by run_set_checks below.  An empty
// tuple is acceptable (passthrough markers use this).
//
// An example multi-expander, a passthrough that contributes nothing:
//   struct my_section_marker : DPassthroughMarker
//   {
//       using expanded_t = std::tuple<>;
//   };
template<typename Entry,
         typename = void>
struct expand_option
{
    using type = std::tuple<Entry>;
};

// 1.1.2
// expand_option<...>
//   trait: an entry exposing ::expanded_t: that tuple.
template<typename Entry>
struct expand_option<Entry, std::void_t<typename Entry::expanded_t>>
{
    using type = typename Entry::expanded_t;
};

// 1.1.2.1
// expand_option_t
//   type: expand_option's result.
template<typename Entry>
using expand_option_t = typename expand_option<Entry>::type;


//==============================================================================
// 2.  FLATTENING
//==============================================================================

// 2.1    Flattening
//------------------------------------------------------------------------------
// 2.1.1
// flatten_tuples_t
//   trait: tuple_cat-style flattening at the type level.
template<typename... Tuples>
using flatten_tuples_t = decltype(std::tuple_cat(std::declval<Tuples>()...));


//==============================================================================
// 3.  SET CHECKS
//==============================================================================

NS_INTERNAL

// 3.1    Set checks
//------------------------------------------------------------------------------
    // 3.1.1
    // are_all_options
    //   trait: true iff every type in the pack satisfies
    // is_option_v.  This is the strict contract DOptionSet
    // enforces post-expansion.
    template<typename...>
    struct are_all_options : std::true_type
    {};

    // 3.1.2
    // are_all_options<...>
    //   trait: the first is an option, and so is each of the rest.
    template<typename    First,
             typename... Rest>
    struct are_all_options<First, Rest...> :
        std::integral_constant<bool,
            ( (is_option_v<First>) &&
              (are_all_options<Rest...>::value) )>
    {};

    // 3.1.3
    // all_same_type
    //   trait: every type in the pack is identical.
    template<typename...>
    struct all_same_type : std::true_type
    {};

    // 3.1.4
    // all_same_type<...>
    //   trait: one type: true.
    template<typename First>
    struct all_same_type<First> : std::true_type
    {};

    // 3.1.5
    // all_same_type<...>
    //   trait: the first two the same, and so the rest.
    template<typename    First,
             typename    Second,
             typename... Rest>
    struct all_same_type<First, Second, Rest...> :
        std::integral_constant<bool,
            ( (std::is_same<First, Second>::value) &&
              (all_same_type<Second, Rest...>::value) )>
    {};

    // 3.1.6
    // run_set_checks
    //   trait: instantiated by DOptionSet on its flat
    // (post-expansion) tuple to fire the strict-option +
    // uniformity + uniqueness static_asserts.  Exposes
    // ::value so callers can force instantiation by depending
    // on it.
    template<typename Tuple>
    struct run_set_checks;

    // run_set_checks<std::tuple<>>
    //   trait: an empty flat tuple, a DOptionSet of passthroughs only, say:
    // true.
    template<>
    struct run_set_checks<std::tuple<>>
    {
        static D_CONSTEXPR bool value = true;
    };

    // 3.1.7
    // run_set_checks<...>
    //   trait: a set with options: each check asserted.
    template<typename    First,
             typename... Rest>
    struct run_set_checks<std::tuple<First, Rest...>>
    {
        D_STATIC_ASSERT((are_all_options<First,
                        Rest...>::value),
                        "option_set: every entry (after expansion through "
                        "::expanded_t) must be an option<...> instantiation "
                        "per is_option_v.  The previous structural "
                        "'is_keyed' contract is no longer accepted.  Custom "
                        "option-like types must satisfy is_option_v - see "
                        "option.hpp.  Multi-expanders must produce a "
                        "std::tuple of option<>s (or an empty tuple for "
                        "passthrough markers).");

        D_STATIC_ASSERT((all_same_type<typename First::key_type,
                        typename Rest::key_type...>::value),
                        "option_set: all options (after expansion) must "
                        "share the same key_type.  Use a single enum / "
                        "class / scope for every key in the set.");

        D_STATIC_ASSERT((value_pack_unique<First::key,
                        Rest::key...>::value),
                        "option_set: all keys (after expansion) must be "
                        "unique.  Multi-expanding entries (those exposing "
                        "::expanded_t) emit ALL of their inner keys - any "
                        "collision with a directly-declared key, or among "
                        "expansions, is caught here.");

        static D_CONSTEXPR bool value = true;
    };

NS_END  // internal


//==============================================================================
// 4.  THE OPTION SET
//==============================================================================

NS_INTERNAL

// 4.1    The pack
//------------------------------------------------------------------------------
// 4.1.1
// DOptionSetPack
//   struct: an option set's entries, expanded, flattened and checked: the
// pack DOptionSet is built over.
template<typename... Entries>
struct DOptionSetPack
{
private:
    // 1. expand each entry per the structural ::expanded_t
    //    convention.
    // 2. flatten the per-entry tuples into one normalized
    //    tuple.
    using flat_tuple = flatten_tuples_t<expand_option_t<Entries>...>;

    // 3. force the checks to fire by depending on ::value.
    //    Accessing the member instantiates run_set_checks,
    //    which runs the nested static_asserts.
    D_STATIC_ASSERT(internal::run_set_checks<flat_tuple>::value,
                    "internal: run_set_checks did not return true (see "
                    "preceding assertion for the real diagnostic).");

public:
    // size
    //   constant: number of options AFTER expansion.
    static D_CONSTEXPR std::size_t size =
        std::tuple_size<flat_tuple>::value;

    // empty
    //   constant: true where no option is left after expansion.
    static D_CONSTEXPR bool empty = (size == 0);

    // flat_options_t
    //   type: the normalized std::tuple<...> of expanded
    // DOption<>s.
    using flat_options_t = flat_tuple;

    // option_at
    //   type: positional access into the flat list.
    template<std::size_t I>
    using option_at = std::tuple_element_t<I, flat_tuple>;
};

NS_END  // internal


//==============================================================================
// 5.  FIELDS AND VALUES
//==============================================================================
// The field marker and the value-carrying option_set.
//
//   DOptionSet is BOTH faces of a configuration in ONE type:
//     - a pure TYPE-LEVEL SCHEMA when its options carry compile-time payloads
//       (val_t<V>, the node-sugar surface): used by compose / override /
//       lowering.  Its derived values_type is then all-unit, so the type is
//       pure - no instance carries storage.
//     - a POPULATED, mutable, constexpr-capable INSTANCE when its options carry
//       a field<T> marker: each field<T> option contributes one runtime slot of
//       type T, addressed by key through get<> / set<>.
//   Both faces share the type-level engine above (internal::DOptionSetPack):
//   the contract, flat_options_t, and key->slot resolution are reused, never
//   re-derived.  The value-carrying face is the construction target of
//   option_generator.hpp (the flat one-statement authoring front-end).

// 5.1    Fields and values
//------------------------------------------------------------------------------
// 5.1.1
// field
//   trait: as an option's first arg, field<T> declares "this key's slot stores
// a runtime T".  Sibling of carrier.hpp's val_t<V> (a compile-time value);
// field<T> carries a runtime value's TYPE.
template<typename Type>
struct field
{
    using type = Type;
};

// 5.1.2
// DUnit
//   type: the empty slot for a key that contributes no runtime value - a
// presence-only (unary) key, or a compile-time val_t<> schema option.  get<> /
// set<> reject a unit slot, directing the caller to contains<>.
struct DUnit
{};

// 5.1.3
// DUnaryOption
//   type: a presence-only flag - sugar for DOption<Key, field<DUnit> >.  Keeps
// the DOption<->slot 1:1 mapping (an empty unit slot); query it with
// contains<Key>().
template<auto Key>
using DUnaryOption = DOption<Key, field<DUnit> >;

NS_INTERNAL

    // 5.1.4
    // option_field
    //   trait: the runtime field type bound to an option - its first arg read
    // as field<T> (-> T); DUnit otherwise (a val_t<> schema option, a unary
    // DOption<K>, or any non-field arg).  THE defaults / value seam: re-point
    // at extract_default_t (option_set_compare.hpp) to source explicit
    // defaults.
    template<typename Opt,
             typename = void>
    struct option_field
    {
        using type = DUnit;
    };

    // 5.1.5
    // option_field<...>
    //   trait: an option whose first arg is field<Type>: a slot storing a Type.
    template<auto        Key,
             typename    Type,
             typename... Rest>
    struct option_field<DOption<Key, field<Type>, Rest...>, void>
    {
        using type = Type;
    };

    // 5.1.6
    // store_values
    //   trait: tuple<option...> -> tuple<option_field<option>::type...> over
    // the normalized (post-expansion) flat option list.  All-unit for a pure
    // schema.
    template<typename Flat>
    struct store_values;

    // 5.1.7
    // store_values<...>
    //   trait: the options' slots as a std::tuple.
    template<typename... Opts>
    struct store_values<std::tuple<Opts...> >
    {
        using type = std::tuple<typename option_field<Opts>::type...>;
    };

    // 5.1.8
    // os_slot
    //   trait: key -> slot index over a flat option tuple, via find_by_key (the
    // same primitive option_set_find uses) - not a re-rolled scan.
    template<auto     Key,
             typename Flat>
    struct os_slot;

    // 5.1.9
    // os_slot<...>
    //   trait: the slot's index among the options.
    template<auto        Key,
             typename... Opts>
    struct os_slot<Key, std::tuple<Opts...> >
    {
        static D_CONSTEXPR bool        found = find_by_key<Key, Opts...>::found;
        static D_CONSTEXPR std::size_t index = find_by_key<Key, Opts...>::index;
    };

NS_END  // internal

// 5.1.10
// option_field_t
//   type: the runtime field type bound to an option (its value's type); DUnit
// when the option carries no runtime value.
template<typename Opt>
using option_field_t = typename internal::option_field<Opt>::type;

#if D_ENV_LANG_IS_CPP20_OR_HIGHER

// DOptionSet
//   struct: the type callers name: the type-level engine and the
// value-carrying face. It inherits the contract, size, flat_options_t and
// option_at from internal::DOptionSetPack, and adds a values_type derived
// from the options' field<T> markers (all unit, and so without storage, for
// a pure schema), a values constructor, and get<>, set<> and contains<> by
// key. key_type is inferred per option from its key (DOption<Key,
// ...>::key_type is decltype(Key)); the head option's key_type is
// option_set_key_type's (section 6).
template<typename... Entries>
struct DOptionSet : internal::DOptionSetPack<Entries...>
{
private:
    using base = internal::DOptionSetPack<Entries...>;

    // slot_of: key -> slot index, via find_by_key.  Clamped to 0 when absent so
    // the friendly static_assert in get/set is the first diagnostic.
    template<auto Key>
    static D_CONSTEXPR std::size_t slot_of =
        ( internal::os_slot<Key, typename base::flat_options_t>::found
              ? internal::os_slot<Key, typename base::flat_options_t>::index
              : std::size_t(0) );

public:
    // values_type: one slot per option (field<T> -> T, otherwise DUnit).
    using values_type =
        typename internal::store_values<typename base::flat_options_t>::type;

    /**
     * @brief Default - every field value-initialized (a schema's all-unit
     *        values cost nothing).
     */
    D_CONSTEXPR
    DOptionSet() = default;

    /**
     * @brief Seed the fields in slot order.  Guarded to the non-empty set so it
     *        does not collide with the default constructor.  This is the
     *        construct-with-values path DOptionGenerator drives; it assumes the
     *        entries ARE the flat options (no multi-expanders), as generated
     *        instances are.
     *
     * @param[in] _values  the values of the set's valued options, in order.
     */
    explicit D_CONSTEXPR
    DOptionSet(
        option_field_t<Entries>... _values
    )
        requires (sizeof...(Entries) > 0)
        : m_values{ static_cast<option_field_t<Entries>&&>(_values)... }
    {}

    /**
     * @brief Whether Key is one of the set's keys (compile time).
     *
     * @return true if the set holds the key.
     */
    template<auto Key>
    static D_CONSTEXPR bool
    contains()
    D_NOEXCEPT
    {
        return internal::os_slot<Key, typename base::flat_options_t>::found;
    }

    /**
     * @brief A reference to the field bound to Key, at its exact declared type.
     *        Rejected for a unit slot (a unary or compile-time-only option).
     *
     * @return the slot's value.
     */
    template<auto Key>
    D_NODISCARD D_CONSTEXPR
    auto& get()
    {
        D_STATIC_ASSERT(contains<Key>(),
                        "option_set::get: Key is not one of this set's keys.");
        D_STATIC_ASSERT(
            (!std::is_same<std::tuple_element_t<slot_of<Key>, values_type>,
                           DUnit>::value),
            "option_set::get: Key carries no runtime value (a unary flag or a "
            "compile-time val_t<> option); query it with contains<Key>().");

        return std::get<slot_of<Key> >(m_values);
    }

    /**
     * @brief A const reference to the field bound to Key, at its exact declared
     *        type. Rejected for a unit slot (a unary or compile-time-only
     *        option).
     *
     * @return the slot's value.
     */
    template<auto Key>
    D_NODISCARD D_CONSTEXPR
    const auto& get() const
    {
        D_STATIC_ASSERT(contains<Key>(),
                        "option_set::get: Key is not one of this set's keys.");
        D_STATIC_ASSERT(
            (!std::is_same<std::tuple_element_t<slot_of<Key>, values_type>,
                           DUnit>::value),
            "option_set::get: Key carries no runtime value (a unary flag or a "
            "compile-time val_t<> option); query it with contains<Key>().");

        return std::get<slot_of<Key> >(m_values);
    }

    /**
     * @brief Assign the field bound to Key.  Rejected for a unit slot.
     *
     * @param[in] _value  the value; an integer is stored as long, a floating
     *                    value as double, a string literal as a string.
     */
    template<auto     Key,
             typename Value>
    D_CONSTEXPR
    void set(
        const Value& _value
    )
    {
        D_STATIC_ASSERT(contains<Key>(),
                        "option_set::set: Key is not one of this set's keys.");
        D_STATIC_ASSERT(
            (!std::is_same<std::tuple_element_t<slot_of<Key>, values_type>,
                           DUnit>::value),
            "option_set::set: Key carries no runtime value.");

        std::get<slot_of<Key> >(m_values) = _value;

        return;
    }

    /**
     * @brief The underlying slot tuple.
     *
     * @return the stored values.
     */
    D_NODISCARD D_CONSTEXPR const values_type&
    values() const
    D_NOEXCEPT
    {
        return m_values;
    }

private:
    values_type m_values{};
};

#else
// below C++20, DOptionSet is the type-level engine only: the value-carrying
// face needs the constructor its requires-clause guards

// DOptionSet
//   struct: the type callers name, the type-level engine alone.
template<typename... Entries>
struct DOptionSet : internal::DOptionSetPack<Entries...>
{};

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER


//==============================================================================
// 6.  QUERIES
//==============================================================================
//
//   Trait machinery OVER an instantiated DOptionSet<> (folded in from the
// former option_set_traits.hpp).  The set-CONSTRUCTION machinery above
// (expand_option, run_set_checks) is the contract DOptionSet enforces;
// these are for querying an already-built set.  Comparison / equality /
// value-extraction traits remain in option_set_compare.hpp.

// 6.1    Queries
//------------------------------------------------------------------------------
// 6.1.1
// is_option_set
//   trait: true iff Type is some DOptionSet<...> specialization.
template<typename Type>
struct is_option_set : std::false_type
{};

// 6.1.2
// is_option_set<...>
//   trait: a DOptionSet: true.
template<typename... Options>
struct is_option_set<DOptionSet<Options...>> : std::true_type
{};

// 6.1.2.1
// is_option_set_v
//   constant: is_option_set's value.
template<typename Type>
D_CONSTEXPR bool is_option_set_v = is_option_set<clean_t<Type>>::value;

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS
// 6.1.3
// option_set_key_type
//   trait: extracts the key_type of a non-empty DOptionSet from the head
// of its normalized option tuple.  Uses a constrained partial
// specialization (requires-clause), so it is available only where the
// toolchain supports concepts; the rest of this section is unconstrained.
template<typename Set>
struct option_set_key_type;

// 6.1.4
// option_set_key_type<...>
//   trait: a DOptionSet: its options' key_type.
template<typename... Options>
    requires (DOptionSet<Options...>::size > 0)
struct option_set_key_type<DOptionSet<Options...>>
{
private:
    using head_option =
        typename DOptionSet<Options...>::template option_at<0>;
public:
    using type = typename head_option::key_type;
};

// 6.1.4.1
// option_set_key_type_t
//   type: option_set_key_type's result.
template<typename Set>
using option_set_key_type_t = typename option_set_key_type<Set>::type;
#endif  // C++20 (constrained option_set_key_type)

// 6.1.5
// option_set_contains
//   trait: true iff the set has an option with key Key.  Walks the
// flat (post-expansion) tuple.
template<typename Set,
         auto     Key>
struct option_set_contains;

// 6.1.6
// option_set_contains<...>
//   trait: a DOptionSet: whether a flat option has the key.
template<typename... Options,
         auto        Key>
struct option_set_contains<DOptionSet<Options...>, Key>
{
private:
    using flat = typename DOptionSet<Options...>::flat_options_t;

    // apply<...>
    //   trait: the flat options unpacked.
    template<typename Tuple>
    struct apply;

    // apply<...>
    //   trait: the flat options unpacked.
    template<typename... Opts>
    struct apply<std::tuple<Opts...>> :
        std::integral_constant<bool,
            contains_key<Key, Opts...>::value>
    {};

public:
    static constexpr bool value = apply<flat>::value;
};

// 6.1.6.1
// option_set_contains_v
//   constant: option_set_contains's value.
template<typename Set,
         auto     Key>
D_CONSTEXPR bool option_set_contains_v =
    option_set_contains<Set, Key>::value;

// 6.1.7
// option_set_find
//   trait: yields the option with key Key, or DLookupNotFound.
template<typename Set,
         auto     Key>
struct option_set_find;

// 6.1.8
// option_set_find<...>
//   trait: a DOptionSet: the flat option with the key.
template<typename... Options,
         auto        Key>
struct option_set_find<DOptionSet<Options...>, Key>
{
private:
    using flat = typename DOptionSet<Options...>::flat_options_t;

    // apply<...>
    //   trait: the flat options unpacked.
    template<typename Tuple>
    struct apply;

    // apply<...>
    //   trait: the flat options unpacked.
    template<typename... Opts>
    struct apply<std::tuple<Opts...>>
    {
        using type  = find_by_key_t<Key, Opts...>;
        static constexpr bool        found = find_by_key<Key, Opts...>::found;
        static constexpr std::size_t index = find_by_key<Key, Opts...>::index;
    };

public:
    using type = typename apply<flat>::type;

    static constexpr bool        found = apply<flat>::found;
    static constexpr std::size_t index = apply<flat>::index;
};

// 6.1.8.1
// option_set_find_t
//   type: option_set_find's result.
template<typename Set,
         auto     Key>
using option_set_find_t = typename option_set_find<Set, Key>::type;


//==============================================================================
// 7.  CONCEPTS
//==============================================================================
// The C++20 analogs, where concepts compile.
//
//   Concept analogs of the query machinery above (folded in from the
// former option_set_concepts.hpp), compiled only where the toolchain
// provides concepts.  Pre-C++20 they are simply absent and the traits
// remain the portable path.

#if D_ENV_LANG_IS_CPP20_OR_HIGHER && D_ENV_CPP_FEATURE_LANG_CONCEPTS

// 7.1    Concepts
//------------------------------------------------------------------------------
// 7.1.1
// keyed_type
//   concept: satisfied iff Type exposes the keyed shape - a nested
// ::key_type alias and a static ::key member.  This is a standalone
// shape check: the old loose is_keyed_v contract has been retired, and
// DOptionSet itself now requires the stricter is_option_v.  keyed_type
// remains useful for constraining your own helpers against the bare key
// shape.
template<typename Type>
concept keyed_type = requires
{
    typename Type::key_type;
    Type::key;
};

// 7.1.2
// option_set_type
//   concept: satisfied iff Type is some DOptionSet<...> specialization.
// Parallels is_option_set_v.
template<typename Type>
concept option_set_type = is_option_set_v<Type>;

// 7.1.3
// option_set_containing
//   concept: satisfied iff Set is a DOptionSet that contains the key
// Key.  Parameterized over the NTTP key for use in requires-clauses.
// Parallels option_set_contains_v.
//
// Example:
//   template<typename Set>
//     requires option_set_containing<Set, cli::verbose>
//   void enable_verbosity();
template<typename Set,
         auto     Key>
concept option_set_containing =
    option_set_type<Set> &&
    requires
    {
        requires option_set_contains_v<Set, Key>;
    };

// 7.1.4
// option_set_findable
//   concept: satisfied iff Set is a DOptionSet and the find trait
// reports `found` for Key.  Functionally identical to
// option_set_containing, but speaks in find vocabulary - useful where a
// downstream constraint wants a paired find_t<> alias to be meaningful.
template<typename Set,
         auto     Key>
concept option_set_findable =
    option_set_type<Set> &&
    requires
    {
        requires option_set_find<Set, Key>::found;
    };

// 7.1.5
// non_empty_option_set_type
//   concept: satisfied iff Set is a non-empty option_set.  Pairs
// naturally with option_set_key_type_t (which requires non-emptiness for
// its single-key-type extraction).
template<typename Set>
concept non_empty_option_set_type = option_set_type<Set> &&
    requires
    {
        requires (Set::size > 0);
    };

#endif  // C++20 concepts available

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_OPTION_SET_HPP
