/*******************************************************************************
* re_std [algorithm]                                            replace_copy.hpp
*
* replace_copy algorithm header:
*   Out-of-place sibling of replace. Copies elements from
* [_first, _last) into the output range starting at _d_first, substituting
* _new_value for every input element equal to _old_value. Returns the
* iterator one past the last element written.
*
*   PORTABILITY:
*   - std::replace_copy is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::replace_copy, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/replace_copy.hpp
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
1.  REPLACE_COPY
    ------------
*/

#ifndef RE_STD_ALGORITHM_REPLACE_COPY_HPP
#define RE_STD_ALGORITHM_REPLACE_COPY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  REPLACE_COPY
//==============================================================================

/**
 * @brief Copies the range to _d_first, with _new_value in place of each element
 *        equal to _old_value.
 *
 * @param[in] _first      the first element.
 * @param[in] _last       one past the last element.
 * @param[in] _d_first    the start of the output.
 * @param[in] _old_value  the value to replace.
 * @param[in] _new_value  its replacement.
 * @return one past the last element written.
 */
template<typename InputIt,
         typename OutputIt,
         typename Type>
RE_STD_CONSTEXPR_CPP14
OutputIt
replace_copy(
    InputIt     _first,
    InputIt     _last,
    OutputIt    _d_first,
    const Type& _old_value,
    const Type& _new_value
)
{
    for (; _first != _last; ++_first, (void)++_d_first)
    {
        if (*_first == _old_value)
        {
            *_d_first = _new_value;
        }
        else
        {
            *_d_first = *_first;
        }
    }

    return _d_first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_REPLACE_COPY_HPP
