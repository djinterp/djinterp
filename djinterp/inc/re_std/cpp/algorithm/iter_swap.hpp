/*******************************************************************************
* djinterp [re_std]                                                iter_swap.hpp
*
* iter_swap algorithm header:
*   Swaps the values pointed to by two iterators. Uses the ADL-friendly
* idiom (using re_std::swap; swap(*a, *b);) so that a user-defined
* swap for the value type, if found by ADL, is preferred over
* re_std::swap.
*
*   PORTABILITY:
*   - std::iter_swap is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::iter_swap, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/iter_swap.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY MACROS
    --------------------
1.  ITER_SWAP
    ---------
*/

#ifndef RE_STD_ALGORITHM_ITER_SWAP_HPP
#define RE_STD_ALGORITHM_ITER_SWAP_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "../utility/swap.hpp"  // swap


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  ITER_SWAP
//==============================================================================

/**
 * @brief Exchanges *_a and *_b by an unqualified swap, so a user's swap found
 *        by argument-dependent lookup wins over re_std::swap.
 *
 * @param[in] _a  the first iterator.
 * @param[in] _b  the second iterator.
 */
template<typename ForwardIt1,
         typename ForwardIt2>
RE_STD_CONSTEXPR_CPP14
void
iter_swap(
    ForwardIt1 _a,
    ForwardIt2 _b
)
{
    using re_std::swap;
    swap(*_a,
         *_b);

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_ITER_SWAP_HPP
