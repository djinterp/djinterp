/*******************************************************************************
* djinterp [container]                              ordered_container_traits.hpp
*
* The order axis: whether a container's positions carry meaning.
*   The order axis, container-side traits: is a container's iteration order a
* meaningful, stable property (is_ordered_container), what kind of order is it
* (DOrderingKind: sequence-position vs sorted-by-key), and - for code that must
* dispatch on physical shape - how is that order laid out in memory
* (DSequentialLayout: contiguous / linked / tree / hashed). These are the
* compile-time classifiers of the order axis and nothing else; the order
* operations (the DOrderedBase CRTP mixin and the free order algorithms) live in
* container/ordered_container.hpp, which includes this header. A downstream unit
* that only needs to ask "is this ordered?" pays for the traits alone.
*   Ordering is intrinsic here: whether position carries meaning, not whether a
* holder is permitted to observe it (that is the access axis,
* read_write_container_traits.hpp).
*   Portability. C++11 baseline. Each `_v` companion is emitted through the
* trait_detect macros (inline variable on C++17+, variable template on C++14,
* absent on C++11 - the `::value` / `::type` members are always present).
*
* HOW TO USE
* ----------
*   Include it and ask is_ordered_container, is_unordered_container,
* ordering_kind_of or sequential_layout_of.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/traits/ordered_container_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.01
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ORDER-AXIS TRAITS
    -----------------
    1.  Sequential layout
*/

#ifndef DJINTERP_CONTAINER_TRAITS_ORDERED_CONTAINER_TRAITS_HPP
#define DJINTERP_CONTAINER_TRAITS_ORDERED_CONTAINER_TRAITS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::integral_constant, std::false_type
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"                        // framework root
#include "../../meta/trait_detect.hpp"               // D_TYPE_TRAIT_* detection
                                                     // macros
#include "./iterable_container_traits.hpp"           // is_iterable_container
#include "../iterator/iterator_category_traits.hpp"  // is_*_iterable
                                                     // (sequential_layout_of
                                                     // consumes)


NS_DJINTERP


//==============================================================================
// 1.  ORDER-AXIS TRAITS
//==============================================================================

NS_INTERNAL

    // has_key_type_helper
    //   helper: detects a `key_type` alias - the associative / keyed tell. A
    // keyed container has bag or keyed identity (permutation-invariant), so
    // its presence marks a container as UNORDERED in the positional sense.
    template<typename Type,
             typename = void>
    struct has_key_type_helper : std::false_type
    {};

    // has_key_type_helper specialization
    //   helper: the detected case - selected when the type declares the
    // nested type `key_type`.
    template<typename Type>
    struct has_key_type_helper<Type,
        D_VOID_T<typename clean_t<Type>::key_type>>
        : std::true_type
    {};

NS_END  // internal

// is_ordered_container
//   trait: true iff the container has positional identity - it is iterable and
// carries no associative key_type, so it is a positional sequence (e_1, ...,
// e_n).
template<typename Type>
struct is_ordered_container
    : std::integral_constant<bool,
            is_iterable_container<clean_t<Type>>::value
         && !internal::has_key_type_helper<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_ordered_container)

// is_unordered_container
//   trait: true iff the container is iterable but permutation-invariant - a
// keyed / associative container, whose identity is its bag, not any order.
template<typename Type>
struct is_unordered_container
    : std::integral_constant<bool,
            is_iterable_container<clean_t<Type>>::value
         && internal::has_key_type_helper<clean_t<Type>>::value>
{};

D_TYPE_TRAIT_VALUE_BOOL(is_unordered_container)

// DOrderingKind
//   enum: a container's position on the order axis.
enum class DOrderingKind
{
    non_container,  // not an (iterable) container
    unordered,      // permutation-invariant (associative); no positional order
    ordered         // positional identity (a sequence)
};

// ordering_kind_name
//   function: a stable spelling, for diagnostics and agent-facing summaries.
constexpr
const char*
ordering_kind_name(
    DOrderingKind _k
) noexcept
{
    return ( _k == DOrderingKind::non_container ? "non_container"
           : _k == DOrderingKind::unordered     ? "unordered"
           :                                       "ordered" );
}

// ordering_kind_of
//   trait: classifies a type - non_container when not iterable, unordered when
// keyed / associative, else ordered.
template<typename Type>
struct ordering_kind_of
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr DOrderingKind value =
        ( !is_iterable_container<clean_type>::value )
              ? DOrderingKind::non_container
      : (  internal::has_key_type_helper<clean_type>::value )
              ? DOrderingKind::unordered
      :         DOrderingKind::ordered;

    using type = std::integral_constant<DOrderingKind, value>;
};

// ordering_kind_of_t / ordering_kind_of_v
//   type / value: the carrier and, where the language permits, the value
// companion of ordering_kind_of.
template<typename Type>
using ordering_kind_of_t = typename ordering_kind_of<Type>::type;

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr DOrderingKind ordering_kind_of_v =
        ordering_kind_of<Type>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr DOrderingKind ordering_kind_of_v =
        ordering_kind_of<Type>::value;
#endif

// 1.1    Sequential layout
//------------------------------------------------------------------------------
// The storage shape of an ordered container.

NS_INTERNAL

    // has_c_str_helper
    //   helper: detects a c_str() accessor - the mark of a text buffer.
    template<typename Type,
             typename = void>
    struct has_c_str_helper : std::false_type
    {};

    // has_c_str_helper specialization
    //   helper: the detected case - selected when the type exposes the member
    // function `c_str()`.
    template<typename Type>
    struct has_c_str_helper<Type,
        D_VOID_T<decltype(std::declval<const clean_t<Type>&>().c_str())>>
        : std::true_type
    {};

NS_END  // internal

// DSequentialLayout
//   enum: the storage shape of an ordered container, as its iterator category
// and storage accessors reveal it. This is a REPRESENTATION classification -
// the Order axis proper abstracts backing away - offered for code that must
// dispatch on storage shape.
enum class DSequentialLayout
{
    none,               // not an ordered container
    array_like,         // contiguous, random-access (array, vector)
    deque_like,         // random-access, non-contiguous (deque)
    list_like,          // bidirectional, not random-access (list)
    forward_list_like,  // forward only (forward_list)
    string_like         // a text buffer (has c_str())
};

// sequential_layout_name
//   function: a stable spelling, for diagnostics and agent-facing summaries.
constexpr
const char*
sequential_layout_name(
    DSequentialLayout _l
) noexcept
{
    return ( _l == DSequentialLayout::none              ? "none"
           : _l == DSequentialLayout::array_like        ? "array_like"
           : _l == DSequentialLayout::deque_like        ? "deque_like"
           : _l == DSequentialLayout::list_like         ? "list_like"
           : _l == DSequentialLayout::forward_list_like ? "forward_list_like"
           :                                              "string_like" );
}

// sequential_layout_of
//   trait: classifies an ordered container by storage shape. Only an ordered
// container has a layout; the checks run strongest-category-first, so a deque
// (random-access, no data()) is not mistaken for a list, nor a text buffer for
// a bare array.
template<typename Type>
struct sequential_layout_of
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr DSequentialLayout value =
        ( !is_ordered_container<clean_type>::value )
              ? DSequentialLayout::none
      : (  internal::has_c_str_helper<clean_type>::value )
              ? DSequentialLayout::string_like
      : (  is_contiguous_iterable<clean_type>::value )
              ? DSequentialLayout::array_like
      : (  is_random_access_iterable<clean_type>::value )
              ? DSequentialLayout::deque_like
      : (  is_bidirectional_iterable<clean_type>::value )
              ? DSequentialLayout::list_like
      : (  is_forward_iterable<clean_type>::value )
              ? DSequentialLayout::forward_list_like
      :         DSequentialLayout::none;

    using type = std::integral_constant<DSequentialLayout, value>;
};

// sequential_layout_of_t / sequential_layout_of_v
//   type / value: the carrier and, where the language permits, the value
// companion of sequential_layout_of.
template<typename Type>
using sequential_layout_of_t = typename sequential_layout_of<Type>::type;

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    template<typename Type>
    inline constexpr DSequentialLayout sequential_layout_of_v =
        sequential_layout_of<Type>::value;
#elif D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr DSequentialLayout sequential_layout_of_v =
        sequential_layout_of<Type>::value;
#endif

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TRAITS_ORDERED_CONTAINER_TRAITS_HPP
