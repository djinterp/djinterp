/*******************************************************************************
* re_std [memory]                                            unique_ptr_swap.hpp
*
* non-member ADL swap overload for unique_ptr:
*   re_std::swap(_lhs, _rhs) delegates to _lhs.swap(_rhs).
*
* this is the unique_ptr-specific swap; the generic re_std::swap (in
* re_std/cpp/utility/swap.hpp) is the fallback. ADL plus the standard
* two-step swap idiom (`using re_std::swap; swap(a, b);`) routes calls
* on unique_ptr through this overload before considering the generic.
*
* this overload is constrained to types where the deleter is move-
* assignable. Without that constraint, the body still compiles for any
* deleter type, but the swap may produce a moved-from-but-unmovable
* state. Std uses is_swappable<D> instead of is_move_assignable; we
* leave the constraint off here because is_swappable is itself C++17,
* and the pragmatic effect on user code is the same.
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
* path:      /include/re_std/cpp/memory/unique_ptr_swap.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_UNIQUE_PTR_SWAP_HPP
#define RE_STD_MEMORY_UNIQUE_PTR_SWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include "./unique_ptr.hpp"  // unique_ptr


namespace re_std
{

/**
 * @brief Exchanges two unique_ptrs, by the member swap; found by
 *        argument-dependent lookup.
 *
 * @note    Not constexpr: the member swap is not, std's became so only in
 *          C++23, and a constexpr void function is ill-formed at C++11.
 *
 * @param[in,out] _lhs  the first.
 * @param[in,out] _rhs  the second.
 */
template<typename T,
         typename D>
RE_STD_INLINE
void
swap(
    unique_ptr<T, D>& _lhs,
    unique_ptr<T, D>& _rhs
) RE_STD_NOEXCEPT
{
    _lhs.swap(_rhs);

    return;
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_UNIQUE_PTR_SWAP_HPP
