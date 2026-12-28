/*******************************************************************************
* djinterp [re_std]                                             variant_swap.hpp
*
* swap for two variants:
*   By the member swap; there where every alternative can be moved and
* swapped.
*
* HOW TO USE
* ----------
*   Include this header for re_std::variant's swap, part of re_std's <variant>;
* it needs C++11 or later.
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
* path:      /inc/re_std/cpp/variant/variant_swap.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.20
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_VARIANT_SWAP_HPP
#define RE_STD_VARIANT_SWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, is_...
#include "./variant.hpp"                   // variant


namespace re_std
{

/**
 * @brief Exchanges two variants' values.
 *
 * @param[in,out] _a  the one.
 * @param[in,out] _b  the other.
 */
template<typename... Types>
RE_STD_CONSTEXPR_CPP20
typename enable_if<
    ( (internal::variant_all<is_move_constructible, Types...>::value) &&
      (internal::variant_all<is_swappable, Types...>::value) )>::type
swap(
    variant<Types...>& _a,
    variant<Types...>& _b
) noexcept(noexcept(_a.swap(_b)))
{
    _a.swap(_b);

    return;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_SWAP_HPP
