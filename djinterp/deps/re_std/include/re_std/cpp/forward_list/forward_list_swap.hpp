/*******************************************************************************
* re_std [forward_list]                                    forward_list_swap.hpp
*
* The swap of two forward_lists:
*   by exchanging what they hold, whatever they hold.
*
* HOW TO USE
* ----------
*   Include this header for the swap of re_std::forward_list, part of re_std's
* <forward_list>.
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
* path:      /include/re_std/cpp/forward_list/forward_list_swap.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_FORWARD_LIST_SWAP_HPP
#define RE_STD_FORWARD_LIST_SWAP_HPP 1

// re_std
#include "../../config.hpp"    // RE_STD_* configuration
#include "./forward_list.hpp"  // forward_list


namespace re_std
{

/**
 * @brief Swaps two lists, by exchanging what they hold.
 *
 * @param[in,out] _first   one.
 * @param[in,out] _second  the other.
 */
template<typename Type,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
void
swap(
    forward_list<Type, Allocator>& _first,
    forward_list<Type, Allocator>& _second
) RE_STD_NOEXCEPT_IF(
    noexcept(_first.swap(_second)))
{
    _first.swap(_second);

    return;
}

}  // re_std


#endif  // RE_STD_FORWARD_LIST_SWAP_HPP
