/*******************************************************************************
* re_std [algorithm]                                               transform.hpp
*
* transform algorithm header:
*   Applies an operation to one or two ranges and writes the results
* to an output range. Two overloads:
*   - unary:  d_first[i] = op(first[i])
*   - binary: d_first[i] = op(first1[i], first2[i])
*
*   PORTABILITY:
*   - std::transform is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::transform, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/transform.hpp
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
1.  TRANSFORM (UNARY)
    -----------------
2.  TRANSFORM (BINARY)
    ------------------
*/

#ifndef RE_STD_ALGORITHM_TRANSFORM_HPP
#define RE_STD_ALGORITHM_TRANSFORM_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  TRANSFORM (UNARY)
//==============================================================================

/**
 * @brief Writes _op of each element to the range at _d_first; _d_first may be
 *        _first, for a transform in place.
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the start of the output.
 * @param[in] _op       the operation.
 * @return one past the last element written.
 */
template<typename InputIt,
         typename OutputIt,
         typename UnaryOp>
RE_STD_CONSTEXPR_CPP14
OutputIt
transform(
    InputIt  _first,
    InputIt  _last,
    OutputIt _d_first,
    UnaryOp  _op
)
{
    for (; _first != _last; ++_first, (void)++_d_first)
    {
        *_d_first = _op(*_first);
    }

    return _d_first;
}


//==============================================================================
// 2.  TRANSFORM (BINARY)
//==============================================================================

/**
 * @brief Writes _op of each pair from [_first1, _last1) and the range at
 *        _first2 to the range at _d_first.
 *
 * @param[in] _first1   the first range's first element.
 * @param[in] _last1    one past its last.
 * @param[in] _first2   the second range's first element.
 * @param[in] _d_first  the start of the output.
 * @param[in] _op       the operation.
 * @pre    The second range is at least as long.
 * @return one past the last element written.
 */
template<typename InputIt1,
         typename InputIt2,
         typename OutputIt,
         typename BinaryOp>
RE_STD_CONSTEXPR_CPP14
OutputIt
transform(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2,
    OutputIt _d_first,
    BinaryOp _op
)
{
    for (; _first1 != _last1; ++_first1, (void)++_first2, (void)++_d_first)
    {
        *_d_first = _op(*_first1,
                        *_first2);
    }

    return _d_first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_TRANSFORM_HPP
