/*******************************************************************************
* djinterp [option]                                       option_set_compare.hpp
*
*   Compile-time comparison traits for DOptionSet<>: three kinds of
* congruity, from weakest to strongest, and a value-equality trait with
* the value's extractor a parameter. Key congruity is the same set of keys,
* their order aside; type congruity the same option type at every key, the
* whole type equal, args pack included; and value equality, under an
* extractor Extract, key congruity with the extracted carriers equal at
* every key.
*
*   The value-equality trait takes its extractor from the caller on
* purpose: a unary extractor mapping an option to a carrier with the
* {DValueAbsent | DValuePresent<V>} interface (section 4). No extractor
* ships here: the earlier actual<>, default_ and effective extractors were
* retired with the actual<> option carrier, so Extract is a required
* template parameter, with no default.
*
*   Every trait goes through DOptionSet's normalized, flat tuple, so
* opposing_unary_pair and any other multi-expander take part as they
* should.
*
* HOW TO USE
* ----------
*   option_set_key_congruent<A, B>::value compares the keys of two sets;
* option_set_value_eq<A, B, Extract>::value their values.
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
* path:      /inc/djinterp/cpp/option/option_set_compare.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.25
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KEY LISTS
    ---------
    1.  Key lists
         1.  DKeyList
         2.  option_set_keys
         3.  option_set_keys<...>
              1.  option_set_keys_t
2.  KEY-LIST OPERATIONS
    -------------------
    1.  Key-list operations
         1.  value_in_pack
         2.  key_list_subset
         3.  key_list_subset<...>
              1.  key_list_subset_v
         4.  key_list_equal
              1.  key_list_equal_v
3.  CONGRUITY
    ---------
    1.  Congruity
         1.  option_set_key_congruent
              1.  option_set_key_congruent_v
         2.  option_set_type_congruent
         3.  option_set_type_congruent<...>
              1.  option_set_type_congruent_v
4.  VALUE CARRIERS
    --------------
    1.  Value carriers
         1.  DValueAbsent
         2.  DValuePresent
         3.  carrier_eq
         4.  carrier_eq<...>
         5.  carrier_eq<...>
5.  VALUE EQUALITY
    --------------
    1.  Value equality
         1.  option_set_value_eq
         2.  option_set_value_eq<...>
              1.  option_set_value_eq_v
*/

#ifndef DJINTERP_OPTION_SET_COMPARE_HPP
#define DJINTERP_OPTION_SET_COMPARE_HPP 1

// djinterp
#include "../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER, the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <tuple>        // std::tuple
#include <type_traits>  // std::is_same_v, std::integral_constant,
                        // std::true_type
// djinterp
#include "../djinterp.hpp"   // framework root
#include "./option.hpp"      // DOption<>, is_option_v
#include "./option_set.hpp"  // DOptionSet<>, its queries


NS_DJINTERP


//==============================================================================
// 1.  KEY LISTS
//==============================================================================

// 1.1    Key lists
//------------------------------------------------------------------------------
// 1.1.1
// DKeyList
//   type: heterogeneous-ready compile-time pack of NTTP keys.
// Lives at the type level so it can be passed around like any other
// type and compared by partial-specialization machinery.
template<auto... Keys>
struct DKeyList
{
    static constexpr std::size_t size = sizeof...(Keys);
};

// 1.1.2
// option_set_keys
//   trait: yields DKeyList<...> of all keys in the FLAT view of Set.
template<typename Set>
struct option_set_keys;

// 1.1.3
// option_set_keys<...>
//   trait: a DOptionSet: its keys as a DKeyList.
template<typename... Options>
struct option_set_keys<DOptionSet<Options...>>
{
private:
    using flat = typename DOptionSet<Options...>::flat_options_t;

    // apply<...>
    //   trait: the flat options unpacked.
    template<typename Type>
    struct apply;

    // apply<...>
    //   trait: the flat options unpacked.
    template<typename... Opts>
    struct apply<std::tuple<Opts...>>
    {
        using type = DKeyList<Opts::key...>;
    };

public:
    using type = typename apply<flat>::type;
};

// 1.1.3.1
// option_set_keys_t
//   type: option_set_keys's result.
template<typename Set>
using option_set_keys_t = typename option_set_keys<Set>::type;


//==============================================================================
// 2.  KEY-LIST OPERATIONS
//==============================================================================

NS_INTERNAL

// 2.1    Key-list operations
//------------------------------------------------------------------------------
    // 2.1.1
    // value_in_pack
    //   trait: true iff K equals any of Ks (NTTP-level OR).
    template<auto    K,
             auto... Ks>
    struct value_in_pack : std::integral_constant<bool, ((K == Ks) || ...)>
    {};

NS_END  // internal

// 2.1.2
// key_list_subset
//   trait: true iff every key in Lhs appears in Rhs.
template<typename Lhs,
         typename Rhs>
struct key_list_subset;

// 2.1.3
// key_list_subset<...>
//   trait: every key of the first list is in the second.
template<auto... Ls,
         auto... Rs>
struct key_list_subset<DKeyList<Ls...>, DKeyList<Rs...>> :
    std::integral_constant<bool,
        ( internal::value_in_pack<Ls, Rs...>::value && ... )>
{};

// 2.1.3.1
// key_list_subset_v
//   constant: key_list_subset's value.
template<typename Lhs,
         typename Rhs>
D_CONSTEXPR bool key_list_subset_v =
    key_list_subset<Lhs, Rhs>::value;

// 2.1.4
// key_list_equal
//   trait: true iff Lhs and Rhs contain the same set of keys
// (order-insensitive).
template<typename Lhs,
         typename Rhs>
struct key_list_equal :
    std::integral_constant<bool,
        ( (key_list_subset<Lhs, Rhs>::value) &&
          (key_list_subset<Rhs, Lhs>::value) )>
{};

// 2.1.4.1
// key_list_equal_v
//   constant: key_list_equal's value.
template<typename Lhs,
         typename Rhs>
D_CONSTEXPR bool key_list_equal_v =
    key_list_equal<Lhs, Rhs>::value;


//==============================================================================
// 3.  CONGRUITY
//==============================================================================

// 3.1    Congruity
//------------------------------------------------------------------------------
// 3.1.1
// option_set_key_congruent
//   trait: true iff A and B have the same key set (order-insensitive).
template<typename A,
         typename B>
struct option_set_key_congruent :
    std::integral_constant<bool,
        key_list_equal<
            option_set_keys_t<A>,
            option_set_keys_t<B>
        >::value>
{};

// 3.1.1.1
// option_set_key_congruent_v
//   constant: option_set_key_congruent's value.
template<typename A,
         typename B>
D_CONSTEXPR bool option_set_key_congruent_v =
    option_set_key_congruent<A, B>::value;

// 3.1.2
// option_set_type_congruent
//   trait: stronger than key-congruent.  True iff the two sets are
// key-congruent AND each option in A is exactly the same type as
// the option at the same key in B (full type equality, including
// args pack).
template<typename A,
         typename B>
struct option_set_type_congruent;

// 3.1.3
// option_set_type_congruent<...>
//   trait: a DOptionSet: the same option type at every key.
template<typename... AOpts,
         typename    B>
struct option_set_type_congruent<DOptionSet<AOpts...>, B>
{
private:
    using flat = typename DOptionSet<AOpts...>::flat_options_t;

    template<typename Opt>
    static constexpr bool matches_in_b =
        ( (option_set_contains_v<B, Opt::key>) &&
          (std::is_same_v<Opt, option_set_find_t<B, Opt::key>>) );

    // apply<...>
    //   trait: the flat options unpacked.
    template<typename Tuple>
    struct apply;

    // apply<...>
    //   trait: the flat options unpacked.
    template<typename... Opts>
    struct apply<std::tuple<Opts...>> :
        std::integral_constant<bool, (matches_in_b<Opts> && ...)>
    {};

public:
    static constexpr bool value =
        ( (option_set_key_congruent_v<DOptionSet<AOpts...>, B>) &&
          (apply<flat>::value) );
};

// 3.1.3.1
// option_set_type_congruent_v
//   constant: option_set_type_congruent's value.
template<typename A,
         typename B>
D_CONSTEXPR bool option_set_type_congruent_v =
    option_set_type_congruent<A, B>::value;


//==============================================================================
// 4.  VALUE CARRIERS
//==============================================================================

// 4.1    Value carriers
//------------------------------------------------------------------------------
// 4.1.1
// DValueAbsent
//   type: extractor result for "this option carries no value of the
// requested kind".
struct DValueAbsent
{
    static constexpr bool has_value = false;
};

// 4.1.2
// DValuePresent
//   type: extractor result carrying the extracted NTTP.
template<auto V>
struct DValuePresent
{
    using value_type = decltype(V);

    static constexpr bool       has_value = true;
    static constexpr value_type value     = V;
};

NS_INTERNAL

    // 4.1.3
    // carrier_eq
    //   trait: structural equality for DValueAbsent / DValuePresent<V>.
    template<typename L,
             typename R>
    struct carrier_eq : std::false_type
    {};

    // 4.1.4
    // carrier_eq<...>
    //   trait: both absent: equal.
    template<>
    struct carrier_eq<DValueAbsent, DValueAbsent> : std::true_type
    {};

    // 4.1.5
    // carrier_eq<...>
    //   trait: both present: equal where the values are.
    template<auto LV,
             auto RV>
    struct carrier_eq<DValuePresent<LV>, DValuePresent<RV>> :
        std::integral_constant<bool, (LV == RV)>
    {};

    // 4.1.6
    // carriers_match
    //   trait: whether an option carries what B's option of its key does.
    // Extract is asked only for options: where B has no such key the answer is
    // no, and it is not asked for what a search that found nothing gives.
    template<typename                 Opt,
             typename                 B,
             template<typename> typename Extract,
             bool                     InB>
    struct carriers_match : std::false_type
    {};

    // 4.1.7
    // carriers_match<...>
    //   trait: a key both have.
    template<typename                 Opt,
             typename                 B,
             template<typename> typename Extract>
    struct carriers_match<Opt, B, Extract, true> :
        carrier_eq<typename Extract<Opt>::type,
                   typename Extract<option_set_find_t<B, Opt::key>>::type>
    {};

NS_END  // internal


//==============================================================================
// 5.  VALUE EQUALITY
//==============================================================================

// 5.1    Value equality
//------------------------------------------------------------------------------
// 5.1.1
// option_set_value_eq
//   trait: parameterized over a single-arg extractor.  Two sets are
// value-equal under Extract iff they are key-congruent and the
// extracted carriers compare equal at every key.
//
//   Extract is any unary trait-style template that yields a type
// satisfying the {DValueAbsent | DValuePresent<V>} interface.
template<typename                 A,
         typename                 B,
         template<typename> typename Extract>
struct option_set_value_eq;

// 5.1.2
// option_set_value_eq<...>
//   trait: a DOptionSet: key-congruent, and equal under Extract at every key.
template<typename... AOpts,
         typename     B,
         template<typename> typename Extract>
struct option_set_value_eq<DOptionSet<AOpts...>, B, Extract>
{
private:
    using flat = typename DOptionSet<AOpts...>::flat_options_t;

    template<typename AOpt>
    static constexpr bool at_key =
        internal::carriers_match<AOpt,
                                 B,
                                 Extract,
                                 option_set_contains_v<B, AOpt::key>>::value;

    // apply<...>
    //   trait: the flat options unpacked.
    template<typename Tuple>
    struct apply;

    // apply<...>
    //   trait: the flat options unpacked.
    template<typename... Opts>
    struct apply<std::tuple<Opts...>> :
        std::integral_constant<bool, (at_key<Opts> && ...)>
    {};

public:
    static constexpr bool value =
        ( (option_set_key_congruent_v<DOptionSet<AOpts...>, B>) &&
          (apply<flat>::value) );
};

// 5.1.2.1
// option_set_value_eq_v
//   constant: option_set_value_eq's value.
template<typename                 A,
         typename                 B,
         template<typename> typename Extract>
D_CONSTEXPR bool option_set_value_eq_v =
    option_set_value_eq<A, B, Extract>::value;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_OPTION_SET_COMPARE_HPP
