/*******************************************************************************
* re_std [variant]                                                 monostate.hpp
*
* monostate header:
*   Empty trivial unit type. Used as the first alternative in a
* variant when the natural first alternative isn't default-
* constructible. variant<monostate, expensive_t> is default-
* constructible to the monostate state; variant<expensive_t>
* would not be unless expensive_t had a default ctor.
*
*   All instances compare equal; ordering is reflexive (always
* false for < and > between two monostates, true for == and >=
* and <=).
*
* HOW TO USE
* ----------
*   Include this header for re_std::monostate, part of re_std's <variant>; it
* needs C++11 or later.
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
* path:      /include/re_std/cpp/variant/monostate.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MONOSTATE
    ---------
2.  COMPARISON OPERATORS
    --------------------
*/

#ifndef RE_STD_VARIANT_MONOSTATE_HPP
#define RE_STD_VARIANT_MONOSTATE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{


//==============================================================================
// 1.  MONOSTATE
//==============================================================================

// monostate
//   class: empty type. Trivially default-constructible, trivially
// copyable, trivially destructible.
struct monostate {};


//==============================================================================
// 2.  COMPARISON OPERATORS
//==============================================================================
// all monostates compare equal. Ordering relations are total but
// trivial.

/**
 * @brief Compares two monostates with ==: all monostates are equal.
 *
 * @return true.
 */
RE_STD_CONSTEXPR inline
bool
operator==(
    monostate,
    monostate
) RE_STD_NOEXCEPT
{
    return true;
}

/**
 * @brief Compares two monostates with !=: all monostates are equal.
 *
 * @return false.
 */
RE_STD_CONSTEXPR inline
bool
operator!=(
    monostate,
    monostate
) RE_STD_NOEXCEPT
{
    return false;
}

/**
 * @brief Compares two monostates with <: all monostates are equal.
 *
 * @return false.
 */
RE_STD_CONSTEXPR inline
bool
operator<(
    monostate,
    monostate
) RE_STD_NOEXCEPT
{
    return false;
}

/**
 * @brief Compares two monostates with >: all monostates are equal.
 *
 * @return false.
 */
RE_STD_CONSTEXPR inline
bool
operator>(
    monostate,
    monostate
) RE_STD_NOEXCEPT
{
    return false;
}

/**
 * @brief Compares two monostates with <=: all monostates are equal.
 *
 * @return true.
 */
RE_STD_CONSTEXPR inline
bool
operator<=(
    monostate,
    monostate
) RE_STD_NOEXCEPT
{
    return true;
}

/**
 * @brief Compares two monostates with >=: all monostates are equal.
 *
 * @return true.
 */
RE_STD_CONSTEXPR inline
bool
operator>=(
    monostate,
    monostate
) RE_STD_NOEXCEPT
{
    return true;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_MONOSTATE_HPP
