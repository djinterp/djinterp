/*******************************************************************************
* re_std [queue]                                         priority_queue_swap.hpp
*
* The swap of two priority queues:
*   by exchanging their containers and their orders, whatever they hold.
*
* HOW TO USE
* ----------
*   Include this header for the swap of re_std::priority_queue, part of re_std's
* <queue>.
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
* path:      /include/re_std/cpp/queue/priority_queue_swap.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_QUEUE_PRIORITY_QUEUE_SWAP_HPP
#define RE_STD_QUEUE_PRIORITY_QUEUE_SWAP_HPP 1

// re_std
#include "../../config.hpp"                 // RE_STD_* configuration
#include "./priority_queue.hpp"             // priority_queue
#include "../memory/container_adaptor.hpp"  // adaptor_if_swaps


namespace re_std
{

/**
 * @brief Swaps two priority queues, where their containers and their orders can
 *        be swapped.
 *
 * @param[in,out] _first   one.
 * @param[in,out] _second  the other.
 */
template<typename Type,
         typename Container,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
typename internal::adaptor_if_swaps<Container, Compare>::type
swap(
    priority_queue<Type, Container, Compare>& _first,
    priority_queue<Type, Container, Compare>& _second
) RE_STD_NOEXCEPT_IF(
    noexcept(_first.swap(_second)))
{
    _first.swap(_second);

    return;
}

}  // re_std


#endif  // RE_STD_QUEUE_PRIORITY_QUEUE_SWAP_HPP
