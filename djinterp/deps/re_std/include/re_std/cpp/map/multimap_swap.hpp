/*******************************************************************************
* re_std [map]                                                 multimap_swap.hpp
*
* The swap of two multimaps:
*   by exchanging what they hold, whatever they hold, and their orders.
*
* HOW TO USE
* ----------
*   Include this header for the swap of re_std::multimap, part of re_std's
* <map>.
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
* path:      /include/re_std/cpp/map/multimap_swap.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_MAP_MULTIMAP_SWAP_HPP
#define RE_STD_MAP_MULTIMAP_SWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./multimap.hpp"    // multimap


namespace re_std
{

/**
 * @brief Swaps two multimaps, by exchanging what they hold.
 *
 * @param[in,out] _first   one.
 * @param[in,out] _second  the other.
 */
template<typename Key,
         typename Mapped,
         typename Compare,
         typename Allocator>
RE_STD_CONSTEXPR_CPP20
void
swap(
    multimap<Key, Mapped, Compare, Allocator>& _first,
    multimap<Key, Mapped, Compare, Allocator>& _second
) RE_STD_NOEXCEPT_IF(
    noexcept(_first.swap(_second)))
{
    _first.swap(_second);

    return;
}

}  // re_std


#endif  // RE_STD_MAP_MULTIMAP_SWAP_HPP
