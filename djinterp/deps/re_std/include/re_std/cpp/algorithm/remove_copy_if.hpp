/*******************************************************************************
* re_std [algorithm]                                          remove_copy_if.hpp
*
* remove_copy_if algorithm header:
*   Out-of-place sibling of remove_if. Copies elements from
* [_first, _last) to the output range starting at _d_first, skipping
* those for which _pred returns true. Returns the iterator one past the
* last element written.
*
*   PORTABILITY:
*   - std::remove_copy_if is C++98.
*   - Pure copy semantics.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::remove_copy_if, part of re_std's
* <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/remove_copy_if.hpp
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
1.  REMOVE_COPY_IF
    --------------
*/

#ifndef RE_STD_ALGORITHM_REMOVE_COPY_IF_HPP
#define RE_STD_ALGORITHM_REMOVE_COPY_IF_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  REMOVE_COPY_IF
//==============================================================================

/**
 * @brief Copies the elements for which _pred does not hold to the range at
 *        _d_first.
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
remove_copy_if(
    InputIt  _first,
    InputIt  _last,
    OutputIt _d_first,
    Pred     _pred
)
{
    for (; _first != _last; ++_first)
    {
        if (!_pred(*_first))
        {
            *_d_first = *_first;
            ++_d_first;
        }
    }

    return _d_first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_REMOVE_COPY_IF_HPP
