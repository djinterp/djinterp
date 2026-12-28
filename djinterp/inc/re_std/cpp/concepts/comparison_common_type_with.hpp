/*******************************************************************************
* djinterp [re_std]                              comparison_common_type_with.hpp
*
* the standard's exposition-only comparison-common-type-with:
*   What equality_comparable_with, totally_ordered_with and
* three_way_comparable_with ask of two types besides the comparisons: that both
* mean values of one third type. C++20 asked that references to both convert to
* it, which a type that is only moved cannot do; since C++23, as a correction of
* C++20, a temporary of it may: so that a unique_ptr and nullptr are
* equality_comparable_with each other.
*
* HOW TO USE
* ----------
*   Include it from a re_std header that states one of the three; a program has
* no use for it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++20 <--> C++26
* path:      /inc/re_std/cpp/concepts/comparison_common_type_with.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_CONCEPTS_COMPARISON_COMMON_TYPE_WITH_HPP
#define RE_STD_CONCEPTS_COMPARISON_COMMON_TYPE_WITH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// re_std
#include "../type_traits/common_reference.hpp"  // common_reference
#include "../type_traits/remove_cvref.hpp"      // remove_cvref
#include "./convertible_to.hpp"                 // convertible_to
#include "./same_as.hpp"                        // same_as


namespace re_std
{

namespace internal
{

    // comparison_common_type_of
    //   concept: whether a T and a U, both without reference, each become a
    // Common, by reference or, if they can only be moved, as a temporary.
    template<typename T,
             typename U,
             typename Common = typename common_reference<const T&,
                                                         const U&>::type>
    concept comparison_common_type_of
        =  same_as<typename common_reference<const T&, const U&>::type,
                   typename common_reference<const U&, const T&>::type>
        && (    convertible_to<const T&, const Common&>
             || convertible_to<T, const Common&> )
        && (    convertible_to<const U&, const Common&>
             || convertible_to<U, const Common&> );

    // comparison_common_type_with
    //   concept: the same of any two types.
    template<typename TypeA,
             typename TypeB>
    concept comparison_common_type_with
        = comparison_common_type_of<typename remove_cvref<TypeA>::type,
                                    typename remove_cvref<TypeB>::type>;

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_CONCEPTS_COMPARISON_COMMON_TYPE_WITH_HPP
