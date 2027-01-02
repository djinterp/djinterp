/*******************************************************************************
* re_std [variant]                                              variant_swap.hpp
*
* variant swap header:
*   ADL-friendly non-member swap delegating to the member swap.
*
* HOW TO USE
* ----------
*   Include this header for re_std::swap, part of re_std's <variant>; it needs
* C++11 or later.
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
* path:      /include/re_std/cpp/variant/variant_swap.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_VARIANT_SWAP_HPP
#define RE_STD_VARIANT_SWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./variant.hpp"  // variant


namespace re_std
{

/**
 * @brief Exchanges two variants, by the member swap.
 *
 * @param[in,out] _lhs  the first variant.
 * @param[in,out] _rhs  the second variant.
 */
template<typename... Types>
void
swap(
    variant<Types...>& _lhs,
    variant<Types...>& _rhs
)
{
    _lhs.swap(_rhs);

    return;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_SWAP_HPP
