/*******************************************************************************
* re_std [any]                                                      any_swap.hpp
*
* any swap specialization header:
*   Provides a non-member swap overload for re_std::any. This is the
* any-specific ADL swap; the master swap module (swap.hpp) is a separate,
* independent header.
*   The swap is implemented by delegating to the any::swap member function,
* which handles both SBO and heap storage paths.
*
* HOW TO USE
* ----------
*   Include this header for re_std::swap, part of re_std's <any>.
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
* path:      /include/re_std/cpp/any/any_swap.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  swap (any specialization)
    -------------------------
*/

#ifndef RE_STD_ANY_SWAP_HPP
#define RE_STD_ANY_SWAP_HPP 1

// any.hpp exists wherever `long long` does (decision 4.6), so this header
// does too: under ISO strict C++98 it is empty, as any.hpp is.
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_HAS_LONG_LONG

// re_std
#include "./any.hpp"  // any, swap


namespace re_std
{


//==============================================================================
// 1.  swap (any specialization)
//==============================================================================

/**
 * @brief Exchanges the contents of two any objects.
 *
 * @note    Delegates to any::swap. Not constexpr, as std's is not: any manages
 *          its storage at run time.
 *
 * @param[in,out] _lhs  the first any.
 * @param[in,out] _rhs  the second any.
 */
RE_STD_INLINE
void
swap(
    any& _lhs,
    any& _rhs
) RE_STD_NOEXCEPT
{
    _lhs.swap(_rhs);

    return;
}

}  // re_std

#endif  // RE_STD_HAS_LONG_LONG


#endif  // RE_STD_ANY_SWAP_HPP
