/*******************************************************************************
* re_std [algorithm]                                                find_end.hpp
*
* find_end algorithm header:
*   Returns an iterator to the beginning of the LAST occurrence of
* [_first2, _last2) as a subsequence of [_first1, _last1). Two
* overloads:
*   - default operator==
*   - custom binary predicate
*
*   PORTABILITY:
*   - std::find_end is C++98.
*   - Empty-needle behaviour: per std (C++11+ clarification), an empty
*     needle returns _last1. Note the asymmetry with std::search, which
*     returns _first1 on an empty needle.
*   - O(N*M) naive scan. Boyer-Moore-style preprocessing is a separate
*     facility (default_searcher / boyer_moore_searcher in <functional>).
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::find_end, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/find_end.hpp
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
1.  FIND_END (DEFAULT ==)
    ---------------------
2.  FIND_END (CUSTOM PRED)
    ----------------------
*/

#ifndef RE_STD_ALGORITHM_FIND_END_HPP
#define RE_STD_ALGORITHM_FIND_END_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  FIND_END (DEFAULT ==)
//==============================================================================

/**
 * @brief Finds the last occurrence of [_first2, _last2) in [_first1, _last1),
 *        by operator==.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @return its first element; _last1 when there is none or the needle is empty.
 */
template<typename ForwardIt1,
         typename ForwardIt2>
RE_STD_CONSTEXPR_CPP14
ForwardIt1
find_end(
    ForwardIt1 _first1,
    ForwardIt1 _last1,
    ForwardIt2 _first2,
    ForwardIt2 _last2
)
{
    // empty needle: return _last1 (matches std)
    if (_first2 == _last2)
    {
        return _last1;
    }

    ForwardIt1 result = _last1;

    while (_first1 != _last1)
    {
        // try to match needle starting at _first1
        ForwardIt1 it1 = _first1;
        ForwardIt2 it2 = _first2;

        while ( (it1 != _last1)  &&
                (it2 != _last2)  &&
                (*it1 == *it2) )
        {
            ++it1;
            ++it2;
        }

        if (it2 == _last2)
        {
            // full needle matched at _first1; remember and keep scanning
            result = _first1;
        }

        ++_first1;
    }

    return result;
}


//==============================================================================
// 2.  FIND_END (CUSTOM PRED)
//==============================================================================

/**
 * @brief Finds the last occurrence of [_first2, _last2) in [_first1, _last1),
 *        by _pred.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @param[in] _pred    the equality predicate.
 * @return its first element; _last1 when there is none or the needle is empty.
 */
template<typename ForwardIt1,
         typename ForwardIt2,
         typename BinaryPred>
RE_STD_CONSTEXPR_CPP14
ForwardIt1
find_end(
    ForwardIt1 _first1,
    ForwardIt1 _last1,
    ForwardIt2 _first2,
    ForwardIt2 _last2,
    BinaryPred _pred
)
{
    if (_first2 == _last2)
    {
        return _last1;
    }

    ForwardIt1 result = _last1;

    while (_first1 != _last1)
    {
        ForwardIt1 it1 = _first1;
        ForwardIt2 it2 = _first2;

        while ( (it1 != _last1)  &&
                (it2 != _last2)  &&
                _pred(*it1, *it2) )
        {
            ++it1;
            ++it2;
        }

        if (it2 == _last2)
        {
            result = _first1;
        }

        ++_first1;
    }

    return result;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_FIND_END_HPP
