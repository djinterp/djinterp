/*******************************************************************************
* re_std [queue]                                                  queue_swap.hpp
*
* The swap of two queues:
*   by exchanging their containers, whatever they hold.
*
* HOW TO USE
* ----------
*   Include this header for the swap of re_std::queue, part of re_std's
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
* path:      /include/re_std/cpp/queue/queue_swap.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_QUEUE_SWAP_HPP
#define RE_STD_QUEUE_SWAP_HPP 1

// re_std
#include "../../config.hpp"                 // RE_STD_* configuration
#include "./queue.hpp"                      // queue
#include "../memory/container_adaptor.hpp"  // adaptor_if_swaps


namespace re_std
{

/**
 * @brief Swaps two queues, where their containers can be swapped.
 *
 * @param[in,out] _first   one.
 * @param[in,out] _second  the other.
 */
template<typename Type,
         typename Container>
RE_STD_CONSTEXPR_CPP14
typename internal::adaptor_if_swaps<Container>::type
swap(
    queue<Type, Container>& _first,
    queue<Type, Container>& _second
) RE_STD_NOEXCEPT_IF(
    noexcept(_first.swap(_second)))
{
    _first.swap(_second);

    return;
}

}  // re_std


#endif  // RE_STD_QUEUE_SWAP_HPP
