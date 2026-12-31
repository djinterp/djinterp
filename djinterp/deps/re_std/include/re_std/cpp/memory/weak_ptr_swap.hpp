/*******************************************************************************
* re_std [memory]                                              weak_ptr_swap.hpp
*
* weak_ptr_swap swap specialization header:
* non-member ADL swap overload for weak_ptr. Delegates to the
* member swap.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <memory> at once: it
* includes each header of its folder, memory/.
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
* path:      /include/re_std/cpp/memory/weak_ptr_swap.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_WEAK_PTR_SWAP_HPP
#define RE_STD_MEMORY_WEAK_PTR_SWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include "./weak_ptr.hpp"  // weak_ptr


namespace re_std
{

/**
 * @brief Exchanges two weak_ptrs, by the member swap.
 *
 * @param[in,out] _lhs  the first.
 * @param[in,out] _rhs  the second.
 */
template<typename T>
RE_STD_INLINE
void
swap(
    weak_ptr<T>& _lhs,
    weak_ptr<T>& _rhs
) RE_STD_NOEXCEPT
{
    _lhs.swap(_rhs);

    return;
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_WEAK_PTR_SWAP_HPP
