/*******************************************************************************
* re_std [algorithm]                                                  unique.hpp
*
* unique algorithm header:
*   In-place elimination of consecutive duplicates from [_first, _last).
* Returns the iterator one past the last KEPT element; elements in
* [returned, _last) are in valid-but-unspecified state. Two overloads:
*   - default operator==
*   - custom binary predicate
*
*   PORTABILITY:
*   - std::unique is C++98. C++11 strengthened the kept-element
*     transfer from copy to move. re_std matches per-tier (copy on
*     C++98/03, move on C++11+ via RE_STD_LANG_HAS_RVALUE_REFERENCES).
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::unique, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/unique.hpp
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
1.  UNIQUE (DEFAULT ==)
    -------------------
2.  UNIQUE (CUSTOM PRED)
    --------------------
*/

#ifndef RE_STD_ALGORITHM_UNIQUE_HPP
#define RE_STD_ALGORITHM_UNIQUE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
    #include "../utility/move.hpp"  // move
#endif


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  UNIQUE (DEFAULT ==)
//==============================================================================

/**
 * @brief Keeps the first of each run of equal elements, by operator==, moved to
 *        the front.
 *
 * @note    The tail [returned, _last) is valid but unspecified.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @return one past the last element kept.
 */
template<typename ForwardIt>
RE_STD_CONSTEXPR_CPP14
ForwardIt
unique(
    ForwardIt _first,
    ForwardIt _last
)
{
    if (_first == _last)
    {
        return _last;
    }

    ForwardIt result = _first;
    ForwardIt it     = _first;
    ++it;

    for (; it != _last; ++it)
    {
        if (!(*result == *it))
        {
            ++result;
            if (result != it)
            {
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
                *result = re_std::move(*it);
#else
                *result = *it;
#endif
            }
        }
    }

    ++result;

    return result;
}


//==============================================================================
// 2.  UNIQUE (CUSTOM PRED)
//==============================================================================

/**
 * @brief Keeps the first of each run of elements _pred finds equal, moved to
 *        the front.
 *
 * @note    The tail [returned, _last) is valid but unspecified.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _pred   the equality predicate.
 * @return one past the last element kept.
 */
template<typename ForwardIt,
         typename BinaryPred>
RE_STD_CONSTEXPR_CPP14
ForwardIt
unique(
    ForwardIt  _first,
    ForwardIt  _last,
    BinaryPred _pred
)
{
    if (_first == _last)
    {
        return _last;
    }

    ForwardIt result = _first;
    ForwardIt it     = _first;
    ++it;

    for (; it != _last; ++it)
    {
        if (!_pred(*result, *it))
        {
            ++result;
            if (result != it)
            {
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
                *result = re_std::move(*it);
#else
                *result = *it;
#endif
            }
        }
    }

    ++result;

    return result;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_UNIQUE_HPP
