/*******************************************************************************
* re_std [algorithm]                                                  search.hpp
*
* search algorithm header:
*   Finds the first occurrence of [_first2, _last2) as a subsequence
* of [_first1, _last1). Three overloads:
*   - default operator==                              (C++98)
*   - custom binary predicate                         (C++98)
*   - generic Searcher callable (C++17 form)          (back-ported)
*
*   PORTABILITY:
*   - std::search (the two C++98 forms) is C++98.
*   - Empty-needle behaviour: per std, an empty needle returns _first1.
*     Note the asymmetry with find_end, which returns _last1.
*   - The C++17 Searcher overload delegates to _searcher(_first, _last)
*     and returns the first iterator of the resulting pair. Per C++17+
*     [func.search.default], any Searcher's operator() returns
*     pair<It, It> — the concrete searcher types (default_searcher,
*     boyer_moore_searcher, boyer_moore_horspool_searcher) live in
*     <functional> and are deferred there; users may supply their own
*     conforming searcher today.
*   - O(N*M) naive scan in the equality / predicate forms.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::search, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/search.hpp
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
1.  SEARCH (DEFAULT ==)
    -------------------
2.  SEARCH (CUSTOM PRED)
    --------------------
3.  SEARCH (C++17 SEARCHER FORM)
    ----------------------------
*/

#ifndef RE_STD_ALGORITHM_SEARCH_HPP
#define RE_STD_ALGORITHM_SEARCH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  SEARCH (DEFAULT ==)
//==============================================================================

/**
 * @brief Finds the first occurrence of [_first2, _last2) in [_first1, _last1),
 *        by operator==.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @return its first element; _first1 for an empty needle, _last1 when there is
 *         none.
 */
template<typename ForwardIt1,
         typename ForwardIt2>
RE_STD_CONSTEXPR_CPP14
ForwardIt1
search(
    ForwardIt1 _first1,
    ForwardIt1 _last1,
    ForwardIt2 _first2,
    ForwardIt2 _last2
)
{
    // empty needle: return _first1 (matches std; note asymmetry with
    // find_end which returns _last1)
    if (_first2 == _last2)
    {
        return _first1;
    }

    while (_first1 != _last1)
    {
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
            return _first1;
        }

        if (it1 == _last1)
        {
            return _last1;
        }

        ++_first1;
    }

    return _last1;
}


//==============================================================================
// 2.  SEARCH (CUSTOM PRED)
//==============================================================================

/**
 * @brief Finds the first occurrence of [_first2, _last2) in [_first1, _last1),
 *        by _pred.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @param[in] _pred    the equality predicate.
 * @return its first element; _first1 for an empty needle, _last1 when there is
 *         none.
 */
template<typename ForwardIt1,
         typename ForwardIt2,
         typename BinaryPred>
RE_STD_CONSTEXPR_CPP14
ForwardIt1
search(
    ForwardIt1 _first1,
    ForwardIt1 _last1,
    ForwardIt2 _first2,
    ForwardIt2 _last2,
    BinaryPred _pred
)
{
    if (_first2 == _last2)
    {
        return _first1;
    }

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
            return _first1;
        }

        if (it1 == _last1)
        {
            return _last1;
        }

        ++_first1;
    }

    return _last1;
}


//==============================================================================
// 3.  SEARCH (C++17 SEARCHER FORM)
//==============================================================================

/**
 * @brief Searches the range with _searcher, one of <functional>'s searchers or
 *        any object called as _searcher(first, last) for a pair of iterators.
 *
 * @param[in] _first     the first element.
 * @param[in] _last      one past the last element.
 * @param[in] _searcher  the searcher.
 * @return the first iterator of the pair it returns.
 */
template<typename ForwardIt,
         typename Searcher>
RE_STD_CONSTEXPR_CPP14
ForwardIt
search(
    ForwardIt       _first,
    ForwardIt       _last,
    const Searcher& _searcher
)
{
    return _searcher(_first,
                     _last).first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_SEARCH_HPP
