/*******************************************************************************
* re_std [algorithm]                                              shift_left.hpp
*
* shift_left algorithm header:
*   Shifts the elements of [_first, _last) leftward by _n positions.
* Elements in the first _n positions are overwritten; the result is the
* original suffix [_first + _n, _last) packed at the beginning. Returns
* the iterator one past the last element of the new (shorter) valid
* range — i.e. _first + ((_last - _first) - _n), or _first if _n >= the
* range length.
*
*   PORTABILITY:
*   - std::shift_left is C++20; re_std back-ports to C++98 (no language
*     blocker — the algorithm is just a forward walk with assignment).
*   - C++11+ uses move assignment for the shifted elements; C++98 uses
*     copy assignment (gated on RE_STD_LANG_HAS_RVALUE_REFERENCES).
*   - constexpr in std from C++20; re_std lifts to C++14.
*   - Non-positive _n is a no-op that returns _last.
*
* HOW TO USE
* ----------
*   Include this header for re_std::shift_left, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/shift_left.hpp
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
1.  SHIFT_LEFT
    ----------
*/

#ifndef RE_STD_ALGORITHM_SHIFT_LEFT_HPP
#define RE_STD_ALGORITHM_SHIFT_LEFT_HPP 1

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
// 1.  SHIFT_LEFT
//==============================================================================

/**
 * @brief Moves the elements _n places toward the front (C++20).
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _n      the distance.
 * @return one past the last element of the shortened range; _last for _n of 0
 *         or less, _first for _n at least the length.
 */
template<typename ForwardIt>
RE_STD_CONSTEXPR_CPP14
ForwardIt
shift_left(
    ForwardIt                                            _first,
    ForwardIt                                            _last,
    typename iterator_traits<ForwardIt>::difference_type _n
)
{
    if (_n <= 0)
    {
        return _last;
    }

    // advance the source pointer by _n, watching for premature end
    ForwardIt source = _first;
    typename iterator_traits<ForwardIt>::difference_type i = 0;
    while ( (i < _n) &&
            (source != _last) )
    {
        ++source;
        ++i;
    }
    if (source == _last)
    {
        // _n >= range length: the entire range is "shifted out"
        return _first;
    }

    // pull [_source, _last) forward over [_first, ...)
    ForwardIt dest = _first;
    while (source != _last)
    {
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
        *dest = re_std::move(*source);
#else
        *dest = *source;
#endif
        ++dest;
        ++source;
    }

    return dest;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_SHIFT_LEFT_HPP
