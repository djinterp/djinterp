/*******************************************************************************
* djinterp [re_std]                                      disable_sized_range.hpp
*
* disable_sized_range:
*   Whether a type's size() is not to be asked by ranges::size, for it takes
* long, or is none: false, where nobody says so.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::disable_sized_range, part of
* re_std's <ranges>.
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
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/ranges/disable_sized_range.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_DISABLE_SIZED_RANGE_HPP
#define RE_STD_RANGES_DISABLE_SIZED_RANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // integral_constant, false_type
#include "./std_range_opt_ins.hpp"         // std_disables_size


namespace re_std
{

// disable_sized_range
//   trait: whether size() of a range is not to be asked: where std was told
// so, from C++20 on.
// Specialised by a program for a type of its own at C++11, and at any level.
template<typename Type>
struct disable_sized_range
    : internal::std_disables_size<Type>
{};

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

// disable_sized_range_v
//   constant: the same.
template<typename Type>
RE_STD_CONSTEXPR bool disable_sized_range_v = disable_sized_range<Type>::value;

namespace ranges
{

    // disable_sized_range
    //   constant: the same, as std has it, and as a program specialises it from
    // C++14 on.
    template<typename Type>
    RE_STD_CONSTEXPR bool disable_sized_range =
        re_std::disable_sized_range<Type>::value;

}  // ranges

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

namespace internal
{

    // is_size_disabled
    //   trait: whether either says so.
    template<typename Type>
    struct is_size_disabled
#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES
        : integral_constant<bool, ranges::disable_sized_range<Type> >
#else
        : integral_constant<bool, disable_sized_range<Type>::value>
#endif
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_DISABLE_SIZED_RANGE_HPP
