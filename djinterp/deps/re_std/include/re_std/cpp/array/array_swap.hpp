/*******************************************************************************
* re_std [array]                                                  array_swap.hpp
*
* array swap specialization header:
*   Provides a non-member swap overload for re_std::array. ADL-friendly;
* delegates to the array::swap member function (element-wise swap).
*
*   CONSTRAINT:
*   std::swap-for-array is constrained on is_swappable_v<Type> from
* C++17. re_std omits the constraint — Type's swappability is
* enforced naturally at instantiation of the member swap (which
* uses copy-assign of Type, requiring CopyAssignable). This is a
* slight relaxation vs std but avoids dragging in is_swappable
* infrastructure for a corner case rarely exercised in user code.
*
*   CONSTEXPR:
*   constexpr from C++20 (P1023, applied through to the member swap).
* Pre-C++20 the qualifier degrades to empty via RE_STD_CONSTEXPR_CPP20.
*
* HOW TO USE
* ----------
*   Include this header for re_std::swap, part of re_std's <array>.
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
* path:      /include/re_std/cpp/array/array_swap.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.19
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  swap (array specialization)
    ---------------------------
*/

#ifndef RE_STD_ARRAY_SWAP_HPP
#define RE_STD_ARRAY_SWAP_HPP 1

// FROM C++98: re_std::array is C++98's now (array.hpp), and its swap
// with it.
#include "../../config.hpp"  // RE_STD_* configuration

// std
#include <cstddef>  // size_t
// re_std
#include "./array.hpp"  // array, swap


namespace re_std
{


//==============================================================================
// 1.  swap (array specialization)
//==============================================================================

/**
 * @brief Exchanges the elements of two arrays of one type and size, by the
 *        member swap.
 *
 * @param[in,out] _lhs  the first array.
 * @param[in,out] _rhs  the second array.
 */
template<typename Type,
         std::size_t Size>
RE_STD_CONSTEXPR_CPP20
void
swap(
    array<Type, Size>& _lhs,
    array<Type, Size>& _rhs
) RE_STD_NOEXCEPT_IF(noexcept(_lhs.swap(_rhs)))
{
    _lhs.swap(_rhs);

    return;
}

}  // re_std


#endif  // RE_STD_ARRAY_SWAP_HPP
