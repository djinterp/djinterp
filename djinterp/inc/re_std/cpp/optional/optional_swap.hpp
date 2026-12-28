/*******************************************************************************
* djinterp [re_std]                                            optional_swap.hpp
*
* swap for two optionals:
*   By the member swap; there where what they hold can be moved and swapped, and
* for two optionals of a reference, which exchange what they refer to.
*
* HOW TO USE
* ----------
*   Include this header for re_std::optional's swap, part of re_std's
* <optional>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/optional/optional_swap.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.25
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_OPTIONAL_SWAP_HPP
#define RE_STD_OPTIONAL_SWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, is_...
#include "./optional.hpp"                  // optional


namespace re_std
{

/**
 * @brief Exchanges two optionals.
 *
 * @param[in,out] _a  the one.
 * @param[in,out] _b  the other.
 */
template<typename Type>
RE_STD_CONSTEXPR_CPP20
typename enable_if<
    ( (is_reference<Type>::value) ||
      ( (is_move_constructible<Type>::value) &&
        (is_swappable<Type>::value) ) )>::type
swap(
    optional<Type>& _a,
    optional<Type>& _b
) noexcept(noexcept(_a.swap(_b)))
{
    _a.swap(_b);

    return;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_OPTIONAL_SWAP_HPP
