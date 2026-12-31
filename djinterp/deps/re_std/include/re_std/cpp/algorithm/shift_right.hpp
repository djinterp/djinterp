/*******************************************************************************
* re_std [algorithm]                                             shift_right.hpp
*
* shift_right algorithm header:
*   Shifts the elements of [_first, _last) rightward by _n positions.
* The last _n positions are overwritten; the result is the original
* prefix [_first, _last - _n) packed at the end. Returns the iterator
* to the new beginning of the valid range — i.e. _first + _n, or _last
* if _n >= the range length.
*
*   PORTABILITY:
*   - std::shift_right is C++20 and requires only ForwardIterator. re_std
*     requires a BIDIRECTIONAL iterator (DEVIATION FROM STD) because the
*     forward-only algorithm is essentially a hidden rotate; the
*     additional complexity is judged not worth the niche use case here.
*     Forward-only callers will get a hard compile error on --_last.
*   - C++11+ uses move assignment; C++98 uses copy
*     (gated on RE_STD_LANG_HAS_RVALUE_REFERENCES).
*   - constexpr in std from C++20; re_std lifts to C++14.
*   - Non-positive _n is a no-op that returns _first.
*
* HOW TO USE
* ----------
*   Include this header for re_std::shift_right, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/shift_right.hpp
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
1.  SHIFT_RIGHT
    -----------
*/

#ifndef RE_STD_ALGORITHM_SHIFT_RIGHT_HPP
#define RE_STD_ALGORITHM_SHIFT_RIGHT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
    #include "../utility/move.hpp"  // move
#endif


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  SHIFT_RIGHT
//==============================================================================

/**
 * @brief Moves the elements _n places toward the back (C++20); a bidirectional
 *        range, as the header says.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _n      the distance.
 * @return the new first element; _first for _n of 0 or less, _last for _n at
 *         least the length.
 */
template<typename BidirIt>
RE_STD_CONSTEXPR_CPP14
BidirIt
shift_right(
    BidirIt                                            _first,
    BidirIt                                            _last,
    typename iterator_traits<BidirIt>::difference_type _n
)
{
    if (_n <= 0)
    {
        return _first;
    }

    // walk a "source end" pointer backward _n steps from _last;
    // it then equals (_last - _n) and bounds the source range.
    BidirIt source_end = _last;
    typename iterator_traits<BidirIt>::difference_type i = 0;
    while ( (i < _n) &&
            (source_end != _first) )
    {
        --source_end;
        ++i;
    }
    if (source_end == _first && i < _n)
    {
        // never reached this branch; safety guard
        return _last;
    }

    if (i < _n)
    {
        // _n >= range length
        return _last;
    }

    // move [_first, _source_end) into [_first + _n, _last), walking
    // backward to avoid overwriting unread source elements
    BidirIt src = source_end;
    BidirIt dst = _last;
    while (src != _first)
    {
        --src;
        --dst;
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
        *dst = re_std::move(*src);
#else
        *dst = *src;
#endif
    }

    return dst;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_SHIFT_RIGHT_HPP
