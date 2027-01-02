/*******************************************************************************
* re_std [algorithm]                                                  remove.hpp
*
* remove algorithm header:
*   In-place compaction. Walks [_first, _last) and pulls every element
* not equal to _value forward to overwrite the removed positions.
* Returns the iterator one past the last KEPT element; elements in
* [returned, _last) are in valid-but-unspecified state.
*
*   PORTABILITY:
*   - std::remove is C++98. C++11 strengthened the kept-element transfer
*     from copy assignment to move assignment. re_std honours the same
*     evolution: copy on C++98/03, move on C++11+ (gated on
*     RE_STD_LANG_HAS_RVALUE_REFERENCES).
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Implementation forwards through find for the skip-prefix scan, so
*     this header includes find.hpp.
*
* HOW TO USE
* ----------
*   Include this header for re_std::remove, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/remove.hpp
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
1.  REMOVE
    ------
*/

#ifndef RE_STD_ALGORITHM_REMOVE_HPP
#define RE_STD_ALGORITHM_REMOVE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./find.hpp"  // find
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
    #include "../utility/move.hpp"  // move
#endif


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  REMOVE
//==============================================================================

/**
 * @brief Moves the elements not equal to _value to the front, in order.
 *
 * @note    The tail [returned, _last) is valid but unspecified: erase it to
 *          shrink a container, the erase-remove idiom.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _value  the value.
 * @return one past the last element kept.
 */
template<typename ForwardIt,
         typename Type>
RE_STD_CONSTEXPR_CPP14
ForwardIt
remove(
    ForwardIt   _first,
    ForwardIt   _last,
    const Type& _value
)
{
    // skip the matchless prefix
    _first = re_std::find(_first,
                          _last,
                          _value);
    if (_first == _last)
    {
        return _first;
    }

    // _first now points at the first removable element; pull subsequent
    // non-matching elements forward over it
    ForwardIt it = _first;
    ++it;

    for (; it != _last; ++it)
    {
        if (!(*it == _value))
        {
#if RE_STD_LANG_HAS_RVALUE_REFERENCES
            *_first = re_std::move(*it);
#else
            *_first = *it;
#endif
            ++_first;
        }
    }

    return _first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_REMOVE_HPP
