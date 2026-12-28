/*******************************************************************************
* djinterp [re_std]                                          shared_ptr_swap.hpp
*
* swap of two shared_ptr:
*   Exchanges what two own, and touches no count.
*
* HOW TO USE
* ----------
*   swap(p, q), after using re_std::swap; or p.swap(q).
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
* path:      /inc/re_std/cpp/memory/shared_ptr_swap.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_SHARED_PTR_SWAP_HPP
#define RE_STD_MEMORY_SHARED_PTR_SWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./shared_ptr.hpp"  // shared_ptr


namespace re_std
{

/**
 * @brief Exchanges what two own.
 *
 * @param[in,out] _a  the one.
 * @param[in,out] _b  the other.
 */
template<typename Type>
void
swap(
    shared_ptr<Type>& _a,
    shared_ptr<Type>& _b
) RE_STD_NOEXCEPT
{
    _a.swap(_b);

    return;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_SHARED_PTR_SWAP_HPP
