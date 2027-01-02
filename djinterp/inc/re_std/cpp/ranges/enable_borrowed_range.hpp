/*******************************************************************************
* djinterp [re_std]                                    enable_borrowed_range.hpp
*
* enable_borrowed_range:
*   Whether the iterators of a range are good when the range is gone, as a
* string_view's are: false, where nobody says so. std's is a variable template
* in ranges::, which starts at C++14; the class template
* re_std::enable_borrowed_range is there from C++11, and the one asks the other.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::enable_borrowed_range, part of
* re_std's <ranges>. To say so of a type of one's own:
*
*     template<>
*     constexpr bool re_std::ranges::enable_borrowed_range<my_view> = true;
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
* path:      /inc/re_std/cpp/ranges/enable_borrowed_range.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_ENABLE_BORROWED_RANGE_HPP
#define RE_STD_RANGES_ENABLE_BORROWED_RANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // integral_constant, false_type
#include "./known_views.hpp"               // is_known_borrowed
#include "./std_range_opt_ins.hpp"         // std_says_borrowed


namespace re_std
{

// enable_borrowed_range
//   trait: whether the iterators of a range outlive it: those of a span, a
// string_view and an optional of a reference do, and those of what std was told
// so of, from C++20 on. Specialised by a program for a type of its own at
// C++11, and at any level.
template<typename Type>
struct enable_borrowed_range
    : disjunction<
          internal::is_known_borrowed<Type>,
          internal::std_says_borrowed<Type> >
{};

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

// enable_borrowed_range_v
//   constant: the same.
template<typename Type>
RE_STD_CONSTEXPR bool enable_borrowed_range_v =
    enable_borrowed_range<Type>::value;

namespace ranges
{

    // enable_borrowed_range
    //   constant: the same, as std has it, and as a program specialises it from
    // C++14 on.
    template<typename Type>
    RE_STD_CONSTEXPR bool enable_borrowed_range =
        re_std::enable_borrowed_range<Type>::value;

}  // ranges

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

namespace internal
{

    // is_borrowing
    //   trait: whether either says so.
    template<typename Type>
    struct is_borrowing
#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES
        : integral_constant<bool, ranges::enable_borrowed_range<Type> >
#else
        : integral_constant<bool, enable_borrowed_range<Type>::value>
#endif
    {};

}  // internal

}  // re_std

#if RE_STD_STD_HAS_RANGE_OPT_INS

// what re_std's span, string_view and optional of a reference give outlives
// them for std as well
template<typename Type>
    requires (re_std::internal::is_known_borrowed<Type>::value)
constexpr bool std::ranges::enable_borrowed_range<Type> = true;

#endif  // RE_STD_STD_HAS_RANGE_OPT_INS

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ENABLE_BORROWED_RANGE_HPP
