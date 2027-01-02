/*******************************************************************************
* re_std [algorithm]                                                    move.hpp
*
* move algorithm header:
*   Moves elements from [_first, _last) to the output range starting
* at _d_first via re_std::move (the utility cast). Returns the iterator
* one past the last element written.
*
*   PORTABILITY:
*   - std::move (algorithm) is C++11. Requires rvalue references; cannot
*     be back-ported with correct semantics to C++98 (a copy fallback
*     would silently change meaning).
*   - Coexists with re_std::move (the utility cast in
*     re_std/cpp/utility/move.hpp) via overload resolution: the cast takes
*     one argument; the algorithm takes three iterator arguments.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::move, part of re_std's <algorithm>.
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
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/algorithm/move.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  GATE: rvalue references required
    --------------------------------
1.  COMPATIBILITY MACROS
    --------------------
2.  MOVE (ALGORITHM)
    ----------------
*/

#ifndef RE_STD_ALGORITHM_MOVE_HPP
#define RE_STD_ALGORITHM_MOVE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  GATE: rvalue references required
//==============================================================================

#if RE_STD_LANG_HAS_RVALUE_REFERENCES

// re_std
#include "../utility/move.hpp"  // move


//==============================================================================
// 1.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 2.  MOVE (ALGORITHM)
//==============================================================================

/**
 * @brief Moves [_first, _last) to the range at _d_first, front to back.
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the start of the output.
 * @pre    _d_first is not in [_first, _last).
 * @post   The source elements are valid but unspecified.
 * @return one past the last element written.
 */
template<typename InputIt,
         typename OutputIt>
RE_STD_CONSTEXPR_CPP14
OutputIt
move(
    InputIt  _first,
    InputIt  _last,
    OutputIt _d_first
)
{
    for (; _first != _last; ++_first, (void)++_d_first)
    {
        *_d_first = re_std::move(*_first);
    }

    return _d_first;
}

}  // re_std

#endif  // RE_STD_LANG_HAS_RVALUE_REFERENCES


#endif  // RE_STD_ALGORITHM_MOVE_HPP
