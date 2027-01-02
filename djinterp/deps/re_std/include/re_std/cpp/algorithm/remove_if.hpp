/*******************************************************************************
* re_std [algorithm]                                               remove_if.hpp
*
* remove_if algorithm header:
*   In-place compaction. Walks [_first, _last) and pulls every element
* for which _pred returns false forward to overwrite the removed
* positions. Returns the iterator one past the last KEPT element.
*
*   PORTABILITY:
*   - std::remove_if is C++98. C++11 strengthened to move assignment.
*     re_std matches per-tier (copy on C++98, move on C++11+).
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Forwards through find_if for the skip-prefix scan.
*
* HOW TO USE
* ----------
*   Include this header for re_std::remove_if, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/remove_if.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY MACROS
    --------------------
1.  REMOVE_IF
    ---------
*/

#ifndef RE_STD_ALGORITHM_REMOVE_IF_HPP
#define RE_STD_ALGORITHM_REMOVE_IF_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./find_if.hpp"  // find_if
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
    #include "../utility/move.hpp"  // move
#endif


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  REMOVE_IF
//==============================================================================

/**
 * @brief Moves the elements for which _pred does not hold to the front, in
 *        order.
 *
 * @note    The tail [returned, _last) is valid but unspecified: erase it to
 *          shrink a container, the erase-remove idiom.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _pred   the predicate.
 * @return one past the last element kept.
 */
template<typename ForwardIt,
         typename Pred>
RE_STD_CONSTEXPR_CPP14
ForwardIt
remove_if(
    ForwardIt _first,
    ForwardIt _last,
    Pred      _pred
)
{
    // skip the matchless prefix
    _first = re_std::find_if(_first,
                             _last,
                             _pred);
    if (_first == _last)
    {
        return _first;
    }

    ForwardIt it = _first;
    ++it;

    for (; it != _last; ++it)
    {
        if (!_pred(*it))
        {
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
            *_first = re_std::move(*it);
#else
            *_first = *it;
#endif
            ++_first;
        }
    }

    return _first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_REMOVE_IF_HPP
