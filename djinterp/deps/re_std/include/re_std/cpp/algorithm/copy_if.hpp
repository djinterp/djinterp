/*******************************************************************************
* re_std [algorithm]                                                 copy_if.hpp
*
* copy_if algorithm header:
*   Copies elements from [_first, _last) for which _pred returns true
* into the output range starting at _d_first. Returns the iterator one
* past the last copied element.
*
*   PORTABILITY:
*   - std::copy_if is C++11; re_std back-ports to C++98 (no language
*     blocker — just predicate + conditional assign).
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::copy_if, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/copy_if.hpp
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
1.  COPY_IF
    -------
*/

#ifndef RE_STD_ALGORITHM_COPY_IF_HPP
#define RE_STD_ALGORITHM_COPY_IF_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  COPY_IF
//==============================================================================

/**
 * @brief Copies the elements for which _pred holds to the range at _d_first.
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the start of the output.
 * @param[in] _pred     the predicate.
 * @return one past the last element written.
 */
template<typename InputIt,
         typename OutputIt,
         typename Pred>
RE_STD_CONSTEXPR_CPP14
OutputIt
copy_if(
    InputIt  _first,
    InputIt  _last,
    OutputIt _d_first,
    Pred     _pred
)
{
    for (; _first != _last; ++_first)
    {
        if (_pred(*_first))
        {
            *_d_first = *_first;
            ++_d_first;
        }
    }

    return _d_first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_COPY_IF_HPP
