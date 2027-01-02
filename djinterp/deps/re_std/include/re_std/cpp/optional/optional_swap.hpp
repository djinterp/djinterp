/*******************************************************************************
* re_std [optional]                                            optional_swap.hpp
*
* optional_swap swap specialization header:
*   non-member swap for optional<T>.
*
*   Constrained on move_constructible AND swappable, matching std.  Both are
* needed and for different reasons: the engaged/engaged case swaps the
* contained values (swappable), while the mixed case moves one across and
* destroys the other (move_constructible).  A type satisfying only one of the
* two would compile here and then fail inside the body on the other path.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <optional> at once: it
* includes each header of its folder, optional/.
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
* path:      /include/re_std/cpp/optional/optional_swap.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_OPTIONAL_SWAP_HPP
#define RE_STD_OPTIONAL_SWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // enable_if, is_move_constructible,
                                           // is_swappable
#include "./optional.hpp"                  // optional


namespace re_std
{

/**
 * @brief Exchanges the states of two optionals, by the member swap.
 *
 * @param[in,out] _a  the first optional.
 * @param[in,out] _b  the second optional.
 */
template<typename Type>
typename enable_if<   is_move_constructible<Type>::value
                   && is_swappable<Type>::value, void>::type
swap(
    optional<Type>& _a,
    optional<Type>& _b
) RE_STD_NOEXCEPT_IF(noexcept(_a.swap(_b)))
{
    _a.swap(_b);

    return;
}

}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_OPTIONAL_SWAP_HPP
