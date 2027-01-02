/*******************************************************************************
* re_std [span]                                            span_range_opt_in.hpp
*
* span range opt-in header:
*   The two ranges customisation points that span must specialise to
* participate in <ranges>:
*
*     enable_borrowed_range<span<T, E>>  -> true
*     enable_view<span<T, E>>            -> true
*
*   WHY THIS IS A SEPARATE HEADER:
*   span.hpp must not include <ranges> - span is a C++11-tier vocabulary
* type and <ranges> sits far above it, so a dependency in that direction
* would drag the whole ranges tower into every span translation unit.
* Putting the opt-in in its own header inverts the dependency: whoever
* wants span to behave as a range includes this, and nobody else pays.
* This is the same split std achieves with a forward-declared variable
* template, which needs C++14 variable templates re_std cannot assume.
*
*   WHAT EACH ONE MEANS:
*   borrowed - a span does not own its elements, so iterators taken from
* an EXPIRING span stay valid; that is exactly the borrowed_range
* contract, and it is what lets ranges algorithms return iterators into
* a span rvalue instead of dangling.
*   view - a span is O(1) to copy and destroy, so it satisfies the view
* semantic requirement and can be piped through view adaptors by value.
*
*   PORTABILITY:
*   std added both in C++20; re_std back-ports them to the C++11 tier the
* ranges traits themselves ship on.
*
* HOW TO USE
* ----------
*   Include this header for re_std::enable_borrowed_range and
* re_std::enable_view, part of re_std's <span>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/span/span_range_opt_in.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ENABLE_BORROWED_RANGE<span>
    ---------------------------
2.  ENABLE_VIEW<span>
    -----------------
*/

#ifndef RE_STD_SPAN_RANGE_OPT_IN_HPP
#define RE_STD_SPAN_RANGE_OPT_IN_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include <cstddef>                              // size_t
#include "./span.hpp"                           // span
#include "./dynamic_extent.hpp"                 // dynamic_extent
#include "../ranges/enable_borrowed_range.hpp"  // enable_borrowed_range
#include "../ranges/enable_view.hpp"            // enable_view
#include "../type_traits/true_type.hpp"         // true_type


namespace re_std
{


//==============================================================================
// 1.  ENABLE_BORROWED_RANGE<span>
//==============================================================================

// enable_borrowed_range<span<Type, Extent>>
//   trait: span refers to storage it does not own, so an iterator
// obtained from a span rvalue outlives that rvalue. Both the fixed- and
// dynamic-extent forms are covered by the one partial specialisation,
// since Extent is a parameter here.
template<typename Type,
         std::size_t Extent>
struct enable_borrowed_range<span<Type, Extent> >
    : true_type
{};


//==============================================================================
// 2.  ENABLE_VIEW<span>
//==============================================================================

// enable_view<span<Type, Extent>>
//   trait: span is a pointer plus (at most) a size, so copy and destroy
// are both O(1) - the semantic requirement view imposes and which no
// syntactic check can verify.
template<typename Type,
         std::size_t Extent>
struct enable_view<span<Type, Extent> >
    : true_type
{};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_SPAN_RANGE_OPT_IN_HPP
