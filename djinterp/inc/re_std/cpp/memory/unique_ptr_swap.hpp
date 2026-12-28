/*******************************************************************************
* djinterp [re_std]                                          unique_ptr_swap.hpp
*
* swap of two unique_ptr:
*   Exchanges what two own. It is there where their deleters can be exchanged;
* two whose deleters are references to what cannot are exchanged by three
* moves, as anything else is.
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
* path:      /inc/re_std/cpp/memory/unique_ptr_swap.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_UNIQUE_PTR_SWAP_HPP
#define RE_STD_MEMORY_UNIQUE_PTR_SWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, is_convertible
#include "./unique_ptr.hpp"                // unique_ptr


namespace re_std
{

/**
 * @brief Exchanges what two own.
 *
 * @param[in,out] _a  the one.
 * @param[in,out] _b  the other.
 */
template<typename Type,
         typename Deleter>
RE_STD_CONSTEXPR_CPP20
typename enable_if<is_swappable<Deleter>::value, void>::type
swap(
    unique_ptr<Type, Deleter>& _a,
    unique_ptr<Type, Deleter>& _b
) RE_STD_NOEXCEPT
{
    _a.swap(_b);

    return;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_UNIQUE_PTR_SWAP_HPP
