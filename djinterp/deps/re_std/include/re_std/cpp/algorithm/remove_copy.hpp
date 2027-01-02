/*******************************************************************************
* re_std [algorithm]                                             remove_copy.hpp
*
* remove_copy algorithm header:
*   Out-of-place sibling of remove. Copies elements from
* [_first, _last) to the output range starting at _d_first, skipping
* those equal to _value. Returns the iterator one past the last element
* written.
*
*   PORTABILITY:
*   - std::remove_copy is C++98.
*   - Pure copy semantics (writes to a separate output range); no
*     conditional move dance like in-place remove.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::remove_copy, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/remove_copy.hpp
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
1.  REMOVE_COPY
    -----------
*/

#ifndef RE_STD_ALGORITHM_REMOVE_COPY_HPP
#define RE_STD_ALGORITHM_REMOVE_COPY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  REMOVE_COPY
//==============================================================================

/**
 * @brief Copies the elements not equal to _value to the range at _d_first.
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the start of the output.
 * @param[in] _value    the value.
 * @return one past the last element written.
 */
template<typename InputIt,
         typename OutputIt,
         typename Type>
RE_STD_CONSTEXPR_CPP14
OutputIt
remove_copy(
    InputIt     _first,
    InputIt     _last,
    OutputIt    _d_first,
    const Type& _value
)
{
    for (; _first != _last; ++_first)
    {
        if (!(*_first == _value))
        {
            *_d_first = *_first;
            ++_d_first;
        }
    }

    return _d_first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_REMOVE_COPY_HPP
