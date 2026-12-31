/*******************************************************************************
* re_std [algorithm]                                                mismatch.hpp
*
* mismatch algorithm header:
*   Walks two ranges in parallel and returns the first position where
* they differ. Four overloads:
*   - 3-arg, default operator==        (C++98)
*   - 3-arg, custom binary predicate   (C++98)
*   - 4-arg, default operator==        (C++14 in std; back-ported)
*   - 4-arg, custom binary predicate   (C++14 in std; back-ported)
*
*   PORTABILITY:
*   - std::mismatch is C++98 for the 3-arg forms; the 4-arg forms (with
*     a second end iterator) were added in C++14. re_std back-ports the
*     4-arg forms to C++98 (no language blocker).
*   - Return type is re_std::pair<InputIt1, InputIt2>.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::mismatch, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/mismatch.hpp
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
1.  MISMATCH (3-ARG, DEFAULT ==)
    ----------------------------
2.  MISMATCH (3-ARG + CUSTOM PRED)
    ------------------------------
3.  MISMATCH (4-ARG, DEFAULT ==)
    ----------------------------
4.  MISMATCH (4-ARG + CUSTOM PRED)
    ------------------------------
*/

#ifndef RE_STD_ALGORITHM_MISMATCH_HPP
#define RE_STD_ALGORITHM_MISMATCH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "../utility/pair.hpp"  // pair


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  MISMATCH (3-ARG, DEFAULT ==)
//==============================================================================

/**
 * @brief Finds the first position where [_first1, _last1) and the range at
 *        _first2 differ, by operator==.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @pre    The second range is at least as long.
 * @return the pair of iterators there; _last1 and its partner when none
 *         differs.
 */
template<typename InputIt1,
         typename InputIt2>
RE_STD_CONSTEXPR_CPP14
pair<InputIt1, InputIt2>
mismatch(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2
)
{
    while ( (_first1 != _last1) &&
            (*_first1 == *_first2) )
    {
        ++_first1;
        ++_first2;
    }

    return pair<InputIt1, InputIt2>(_first1,
                                    _first2);
}


//==============================================================================
// 2.  MISMATCH (3-ARG + CUSTOM PRED)
//==============================================================================

/**
 * @brief Finds the first position where [_first1, _last1) and the range at
 *        _first2 differ, by _pred.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _pred    the equality predicate.
 * @pre    The second range is at least as long.
 * @return the pair of iterators there.
 */
template<typename InputIt1,
         typename InputIt2,
         typename BinaryPred>
RE_STD_CONSTEXPR_CPP14
pair<InputIt1, InputIt2>
mismatch(
    InputIt1   _first1,
    InputIt1   _last1,
    InputIt2   _first2,
    BinaryPred _pred
)
{
    while ( (_first1 != _last1) &&
            _pred(*_first1, *_first2) )
    {
        ++_first1;
        ++_first2;
    }

    return pair<InputIt1, InputIt2>(_first1,
                                    _first2);
}


//==============================================================================
// 3.  MISMATCH (4-ARG, DEFAULT ==)
//==============================================================================

/**
 * @brief Finds the first position where two bounded ranges differ, by
 *        operator==, stopping at the shorter's end.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @return the pair of iterators there.
 */
template<typename InputIt1,
         typename InputIt2>
RE_STD_CONSTEXPR_CPP14
pair<InputIt1, InputIt2>
mismatch(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2,
    InputIt2 _last2
)
{
    while ( (_first1 != _last1)  &&
            (_first2 != _last2)  &&
            (*_first1 == *_first2) )
    {
        ++_first1;
        ++_first2;
    }

    return pair<InputIt1, InputIt2>(_first1,
                                    _first2);
}


//==============================================================================
// 4.  MISMATCH (4-ARG + CUSTOM PRED)
//==============================================================================

/**
 * @brief Finds the first position where two bounded ranges differ, by _pred,
 *        stopping at the shorter's end.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @param[in] _pred    the equality predicate.
 * @return the pair of iterators there.
 */
template<typename InputIt1,
         typename InputIt2,
         typename BinaryPred>
RE_STD_CONSTEXPR_CPP14
pair<InputIt1, InputIt2>
mismatch(
    InputIt1   _first1,
    InputIt1   _last1,
    InputIt2   _first2,
    InputIt2   _last2,
    BinaryPred _pred
)
{
    while ( (_first1 != _last1)  &&
            (_first2 != _last2)  &&
            _pred(*_first1, *_first2) )
    {
        ++_first1;
        ++_first2;
    }

    return pair<InputIt1, InputIt2>(_first1,
                                    _first2);
}

}  // re_std


#endif  // RE_STD_ALGORITHM_MISMATCH_HPP
