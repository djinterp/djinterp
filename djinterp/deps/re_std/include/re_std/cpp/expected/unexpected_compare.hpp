/*******************************************************************************
* re_std [expected]                                       unexpected_compare.hpp
*
* unexpected comparison header:
*   Provides operator== for two unexpected<E1> / unexpected<E2> wrappers.
* C++20 standard synthesises operator!= from this; re_std ships it
* explicitly on every tier so C++11–C++17 code can rely on it.
*
*   ELEMENT-TYPE REQUIREMENT:
*   E1 and E2 must be equality-comparable; the comparison defers
* directly to their operator==. Heterogeneous error types compare via
* whatever cross-type op== they expose.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <expected> at once: it
* includes each header of its folder, expected/.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/expected/unexpected_compare.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPERATOR==
    ----------
2.  OPERATOR!=  (C++11-C++17 only; synthesised in std from C++20)
    -------------------------------------------------------------
*/

#ifndef RE_STD_EXPECTED_UNEXPECTED_COMPARE_HPP
#define RE_STD_EXPECTED_UNEXPECTED_COMPARE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#include "./unexpected.hpp"  // unexpected


namespace re_std
{


//==============================================================================
// 1.  OPERATOR==
//==============================================================================

/**
 * @brief Tests two unexpecteds for equality, by their errors.
 *
 * @param[in] _lhs  the left one.
 * @param[in] _rhs  the right one.
 * @return _lhs.error() == _rhs.error().
 */
template<typename E1,
         typename E2>
RE_STD_CONSTEXPR_CPP20
bool
operator==(
    unexpected<E1> const& _lhs,
    unexpected<E2> const& _rhs
)
{
    return _lhs.error() == _rhs.error();
}


//==============================================================================
// 2.  OPERATOR!=  (C++11-C++17 only; synthesised in std from C++20)
//==============================================================================

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Tests two unexpecteds for inequality.
 *
 * @param[in] _lhs  the left one.
 * @param[in] _rhs  the right one.
 * @return !(_lhs == _rhs).
 */
template<typename E1,
         typename E2>
RE_STD_CONSTEXPR_CPP20
bool
operator!=(
    unexpected<E1> const& _lhs,
    unexpected<E2> const& _rhs
)
{
    return !(_lhs == _rhs);
}

#endif  // !C++20


}  // re_std


#endif  // RE_STD_EXPECTED_UNEXPECTED_COMPARE_HPP
