/*******************************************************************************
* re_std [algorithm]                                           copy_backward.hpp
*
* copy_backward algorithm header:
*   Copies elements from [_first, _last) into the range ending at
* _d_last, walking in reverse so that elements adjacent to the source's
* tail end up adjacent to the destination's tail. Useful when source
* and destination overlap and _d_last lies inside (_first, _last].
* Returns the iterator pointing to the FIRST element of the destination
* range (i.e. _d_last - (_last - _first)).
*
*   PORTABILITY:
*   - std::copy_backward is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::copy_backward, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/copy_backward.hpp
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
1.  COPY_BACKWARD
    -------------
*/

#ifndef RE_STD_ALGORITHM_COPY_BACKWARD_HPP
#define RE_STD_ALGORITHM_COPY_BACKWARD_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  COPY_BACKWARD
//==============================================================================

/**
 * @brief Copies [_first, _last) to the range ending at _d_last, back to front,
 *        so a destination that overlaps the source's end works.
 *
 * @param[in] _first   the first element.
 * @param[in] _last    one past the last element.
 * @param[in] _d_last  one past the end of the output.
 * @pre    _d_last is not in (_first, _last].
 * @return the first element written: the new start of the output.
 */
template<typename BidirIt1,
         typename BidirIt2>
RE_STD_CONSTEXPR_CPP14
BidirIt2
copy_backward(
    BidirIt1 _first,
    BidirIt1 _last,
    BidirIt2 _d_last
)
{
    while (_first != _last)
    {
        --_last;
        --_d_last;
        *_d_last = *_last;
    }

    return _d_last;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_COPY_BACKWARD_HPP
