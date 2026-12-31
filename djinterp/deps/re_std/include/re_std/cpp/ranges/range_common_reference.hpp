/*******************************************************************************
* re_std [ranges]                                     range_common_reference.hpp
*
* range_common_reference range-adaptor header:
*   range_common_reference_t<R> - the common reference type of a range's
* reference and rvalue-reference types.
*
*   WHAT IT IS FOR.
*   An algorithm that may hold an element either as a reference into the range
* or as a moved-from rvalue needs one type that both convert to.  For an
* ordinary container that is just `T&`; for a proxy range - vector<bool>, or a
* zip_view yielding a tuple of references - the two differ, and this alias is
* what names the type generic code must use.
*
*   It is a one-line composition over pieces that already exist, which is why
* it was the only <ranges> gap not waiting on an adaptor.
*
*   STD IS C++20; re_std IS C++11 - it needs only alias templates and
* common_reference, both of which re_std already has.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::range_common_reference_t, part of
* re_std's <ranges>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/range_common_reference.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_RANGES_RANGE_COMMON_REFERENCE_HPP
#define RE_STD_RANGES_RANGE_COMMON_REFERENCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // common_reference
#include "./range_reference_t.hpp"         // range_reference_t
#include "./range_rvalue_reference_t.hpp"  // range_rvalue_reference_t


namespace re_std
{
namespace ranges
{

// range_common_reference_t
//   alias: the common reference of a range's reference and rvalue-reference.
template<typename Range>
using range_common_reference_t = typename common_reference<
    range_reference_t<Range>,
    range_rvalue_reference_t<Range> >::type;

}  // ranges
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_RANGE_COMMON_REFERENCE_HPP
