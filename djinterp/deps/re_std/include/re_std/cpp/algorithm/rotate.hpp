/*******************************************************************************
* re_std [algorithm]                                                  rotate.hpp
*
* rotate algorithm header:
*   Performs a left rotation on [_first, _last) such that the element
* originally at _middle becomes the new beginning. Returns the iterator
* to the position where the element originally at _first now sits,
* i.e. _first + (_last - _middle).
*
*   PORTABILITY:
*   - std::rotate is C++98 but returned void until C++11. re_std ships
*     the C++11 (iterator-returning) signature on every tier.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Algorithm: the forward-iterator-only swap-walk from
*     [Stepanov & McJones, "Elements of Programming"]. The natural form
*     is tail-recursive; re_std converts to an outer while(true) loop to
*     avoid relying on the compiler's TCO.
*
* HOW TO USE
* ----------
*   Include this header for re_std::rotate, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/rotate.hpp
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
1.  ROTATE
    ------
*/

#ifndef RE_STD_ALGORITHM_ROTATE_HPP
#define RE_STD_ALGORITHM_ROTATE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./iter_swap.hpp"  // iter_swap


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  ROTATE
//==============================================================================

/**
 * @brief Rotates the range left, so *_middle becomes the first element.
 *
 * @param[in] _first   the first element.
 * @param[in] _middle  the element to bring to the front.
 * @param[in] _last    one past the last element.
 * @return where the old first element went: _first + (_last - _middle).
 */
template<typename ForwardIt>
RE_STD_CONSTEXPR_CPP14
ForwardIt
rotate(
    ForwardIt _first,
    ForwardIt _middle,
    ForwardIt _last
)
{
    if (_first == _middle)
    {
        return _last;
    }

    if (_middle == _last)
    {
        return _first;
    }

    ForwardIt result     = _first;
    bool      result_set = false;

    // outer loop: manually-eliminated tail recursion. Each iteration
    // rotates [_first, _last) by _middle; the residual rotation needed
    // for the suffix becomes the next iteration's input.
    while (true)
    {
        if (_first == _middle)
        {
            return result;
        }

        if (_middle == _last)
        {
            return result;
        }

        ForwardIt write     = _first;
        ForwardIt next_read = _first;  // tracks "unread" boundary
        ForwardIt read      = _middle;

        while (read != _last)
        {
            if (write == next_read)
            {
                next_read = read;
            }

            re_std::iter_swap(write,
                              read);
            ++write;
            ++read;
        }

        // after the first pass, _write points to the new position of
        // the element formerly at _first. Capture it once.
        if (!result_set)
        {
            result     = write;
            result_set = true;
        }

        // tail-recurse on the suffix that still needs rotating
        _first  = write;
        _middle = next_read;
    }
}

}  // re_std


#endif  // RE_STD_ALGORITHM_ROTATE_HPP
