/*******************************************************************************
* re_std [algorithm]                                                   equal.hpp
*
* equal algorithm header:
*   Whether two ranges hold equal elements in the same order. Four overloads:
*   - 3-arg, default operator==        (C++98)
*   - 3-arg, custom binary predicate   (C++98)
*   - 4-arg, default operator==        (C++14 in std; back-ported)
*   - 4-arg, custom binary predicate   (C++14 in std; back-ported)
*
*   PORTABILITY:
*   - The 4-arg forms (with a second end iterator) were added in C++14, and also
*     find ranges of two lengths unequal. re_std back-ports them to C++98 (no
*     language blocker).
*   - std compares two random-access ranges' lengths first; re_std's 4-arg forms
*     walk to the end of the shorter, for the same answer.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::equal, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/equal.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  EQUAL (3-ARG, DEFAULT ==)
    -------------------------
2.  EQUAL (3-ARG + CUSTOM PRED)
    ---------------------------
3.  EQUAL (4-ARG, DEFAULT ==)
    -------------------------
4.  EQUAL (4-ARG + CUSTOM PRED)
    ---------------------------
*/

#ifndef RE_STD_ALGORITHM_EQUAL_HPP
#define RE_STD_ALGORITHM_EQUAL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  EQUAL (3-ARG, DEFAULT ==)
//==============================================================================

/**
 * @brief Whether [_first1, _last1) and the range at _first2 are equal, element by
 *        element, by operator==.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @pre    The second range is at least as long.
 * @return true when no element differs.
 */
template<typename InputIt1,
         typename InputIt2>
RE_STD_CONSTEXPR_CPP14
bool
equal(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2
)
{
    while (_first1 != _last1)
    {
        if (!(*_first1 == *_first2))
        {
            return false;
        }

        ++_first1;
        ++_first2;
    }

    return true;
}


//==============================================================================
// 2.  EQUAL (3-ARG + CUSTOM PRED)
//==============================================================================

/**
 * @brief Whether [_first1, _last1) and the range at _first2 are equal, element by
 *        element, by _pred.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _pred    the equality predicate.
 * @pre    The second range is at least as long.
 * @return true when no element differs.
 */
template<typename InputIt1,
         typename InputIt2,
         typename BinaryPred>
RE_STD_CONSTEXPR_CPP14
bool
equal(
    InputIt1   _first1,
    InputIt1   _last1,
    InputIt2   _first2,
    BinaryPred _pred
)
{
    while (_first1 != _last1)
    {
        if (!_pred(*_first1, *_first2))
        {
            return false;
        }

        ++_first1;
        ++_first2;
    }

    return true;
}


//==============================================================================
// 3.  EQUAL (4-ARG, DEFAULT ==)
//==============================================================================

/**
 * @brief Whether [_first1, _last1) and [_first2, _last2) are equal, element by
 *        element, by operator==.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @return true when no element differs and the lengths do not.
 */
template<typename InputIt1,
         typename InputIt2>
RE_STD_CONSTEXPR_CPP14
bool
equal(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2,
    InputIt2 _last2
)
{
    while ( (_first1 != _last1) &&
            (_first2 != _last2) )
    {
        if (!(*_first1 == *_first2))
        {
            return false;
        }

        ++_first1;
        ++_first2;
    }

    // equal only where both end
    return ( (_first1 == _last1) &&
             (_first2 == _last2) );
}


//==============================================================================
// 4.  EQUAL (4-ARG + CUSTOM PRED)
//==============================================================================

/**
 * @brief Whether [_first1, _last1) and [_first2, _last2) are equal, element by
 *        element, by _pred.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @param[in] _pred    the equality predicate.
 * @return true when no element differs and the lengths do not.
 */
template<typename InputIt1,
         typename InputIt2,
         typename BinaryPred>
RE_STD_CONSTEXPR_CPP14
bool
equal(
    InputIt1   _first1,
    InputIt1   _last1,
    InputIt2   _first2,
    InputIt2   _last2,
    BinaryPred _pred
)
{
    while ( (_first1 != _last1) &&
            (_first2 != _last2) )
    {
        if (!_pred(*_first1, *_first2))
        {
            return false;
        }

        ++_first1;
        ++_first2;
    }

    // equal only where both end
    return ( (_first1 == _last1) &&
             (_first2 == _last2) );
}

}  // re_std


#endif  // RE_STD_ALGORITHM_EQUAL_HPP
