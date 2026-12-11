/*******************************************************************************
* djinterp [re_std]                                 range_rvalue_reference_t.hpp
*
* range_rvalue_reference_t header:
*   Provides the C++20 range_rvalue_reference_t<R> alias —
* the rvalue-reference projection of a range's element type as
* produced by re_std::iter_move on its iterators. Trivially
* iter_rvalue_reference_t<iterator_t<R>>.
*
*   PORTABILITY:
*   - C++11+; depends on iterator_t (Phase R1) and
*     iter_rvalue_reference_t (Phase R22).
*
* HOW TO USE
* ----------
*   Include this header for re_std::range_rvalue_reference_t and
* re_std::range_rvalue_reference, part of re_std's <ranges>; it needs C++11 or
* later.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no RE_STD_CFG_ knob changes it; the language level config.hpp finds
* chooses what it declares.
*
*
* path:      /inc/re_std/cpp/ranges/range_rvalue_reference_t.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.11
*******************************************************************************/

#ifndef RE_STD_RANGES_RANGE_RVALUE_REFERENCE_T_HPP
#define RE_STD_RANGES_RANGE_RVALUE_REFERENCE_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../iterator/iter_move.hpp"  // iter_rvalue_reference
#include "./iterator_t.hpp"           // iterator_t


namespace re_std
{

// range_rvalue_reference<R>
//   trait: iter_rvalue_reference<iterator_t<R>>.
template<typename R>
struct range_rvalue_reference
{
    // type
    //   type: the result of range_rvalue_reference.
    typedef typename iter_rvalue_reference<iterator_t<R> >::type type;
};

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
// range_rvalue_reference_t
//   type: the type iter_move gives for the range's iterator.
template<typename R>
using range_rvalue_reference_t = typename range_rvalue_reference<R>::type;
#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

#endif  // RE_STD_RANGES_RANGE_RVALUE_REFERENCE_T_HPP
