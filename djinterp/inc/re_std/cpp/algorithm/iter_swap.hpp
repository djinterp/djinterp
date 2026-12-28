/*******************************************************************************
* djinterp [re_std]                                                iter_swap.hpp
*
* iter_swap algorithm header:
*   Swaps the values pointed to by two iterators. A user-defined swap for the
* value type, if found by ADL, is preferred over re_std::swap, and std's generic
* one is no second candidate beside it (utility/swap.hpp).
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
*                                                            revised: 2026.12.22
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
#include "../iterator/iterator_traits.hpp"  // iterator_traits, for swap_at
#include "../utility/swap.hpp"              // internal::swap_at


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  ITER_SWAP
//==============================================================================

/**
 * @brief Exchanges *_a and *_b by a user's swap, where argument-dependent
 *        lookup finds one, and otherwise by re_std::swap.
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
    internal::swap_at(_a,
                      _b);

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_ITER_SWAP_HPP
