/*******************************************************************************
* djinterp [re_std]                                                 search_n.hpp
*
* search_n algorithm header:
*   Returns an iterator to the first element of the first run of
* _count consecutive elements in [_first, _last) that compare equal to
* _value (or for which _pred(*it, _value) holds). Two overloads:
*   - default operator==
*   - custom binary predicate
*
*   PORTABILITY:
*   - std::search_n is C++98.
*   - _count <= 0 returns _first per LWG 426 (matches every modern
*     standard library).
*   - Uses operator< on _count for the counted loop; Size needs only
*     integral-like comparison-with-zero and decrement (or, here,
*     incrementing a running counter).
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::search_n, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/search_n.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SEARCH_N (DEFAULT ==)
    ---------------------
2.  SEARCH_N (CUSTOM PRED)
    ----------------------
*/

#ifndef RE_STD_ALGORITHM_SEARCH_N_HPP
#define RE_STD_ALGORITHM_SEARCH_N_HPP 1

// re_std
#include "../../config.hpp"   // RE_STD_* configuration
#include "./whole_count.hpp"  // whole_count


namespace re_std
{


//==============================================================================
// 1.  SEARCH_N (DEFAULT ==)
//==============================================================================

/**
 * @brief Finds the first run of _count elements equal to _value.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _count  the run's length.
 * @param[in] _value  the value.
 * @return the run's first element; _first for _count of 0 or less (LWG 426),
 *         _last when there is none.
 */
template<typename ForwardIt,
         typename Size,
         typename Type>
RE_STD_CONSTEXPR_CPP14
ForwardIt
search_n(
    ForwardIt   _first,
    ForwardIt   _last,
    Size        _count,
    const Type& _value
)
{
    typedef typename internal::whole_count<Size>::type whole;

    // a run of none is found at once (LWG 426)
    const whole wanted = static_cast<whole>(_count);
    if (!(wanted > 0))
    {
        return _first;
    }

    for (; _first != _last; ++_first)
    {
        if (!(*_first == _value))
        {
            continue;
        }

        // a run begins: it is long enough in the end, or the range ends, or
        // an element does not match, and none before that one has to be asked
        // again
        ForwardIt candidate = _first;
        whole     matched   = 1;
        while (matched != wanted)
        {
            ++_first;
            if (_first == _last)
            {
                return _last;
            }
            if (!(*_first == _value))
            {
                break;
            }
            ++matched;
        }
        if (matched == wanted)
        {
            return candidate;
        }
    }

    return _last;
}


//==============================================================================
// 2.  SEARCH_N (CUSTOM PRED)
//==============================================================================

/**
 * @brief Finds the first run of _count elements that _pred matches with _value.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _count  the run's length.
 * @param[in] _value  the value.
 * @param[in] _pred   the equality predicate.
 * @return the run's first element; _first for _count of 0 or less, _last when
 *         there is none.
 */
template<typename ForwardIt,
         typename Size,
         typename Type,
         typename BinaryPred>
RE_STD_CONSTEXPR_CPP14
ForwardIt
search_n(
    ForwardIt   _first,
    ForwardIt   _last,
    Size        _count,
    const Type& _value,
    BinaryPred  _pred
)
{
    typedef typename internal::whole_count<Size>::type whole;

    // a run of none is found at once (LWG 426)
    const whole wanted = static_cast<whole>(_count);
    if (!(wanted > 0))
    {
        return _first;
    }

    for (; _first != _last; ++_first)
    {
        if (!_pred(*_first, _value))
        {
            continue;
        }

        // a run begins: it is long enough in the end, or the range ends, or
        // an element does not match, and none before that one has to be asked
        // again
        ForwardIt candidate = _first;
        whole     matched   = 1;
        while (matched != wanted)
        {
            ++_first;
            if (_first == _last)
            {
                return _last;
            }
            if (!_pred(*_first, _value))
            {
                break;
            }
            ++matched;
        }
        if (matched == wanted)
        {
            return candidate;
        }
    }

    return _last;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_SEARCH_N_HPP
