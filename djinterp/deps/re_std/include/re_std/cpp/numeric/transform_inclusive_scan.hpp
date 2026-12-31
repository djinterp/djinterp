/*******************************************************************************
* re_std [numeric]                                  transform_inclusive_scan.hpp
*
* like inclusive_scan but applies _unary_op to each input before
* folding via _bin_op:
*
*   d[0] = unary(src[0])
*   d[i] = bin_op(d[i-1], unary(src[i]))
*
* with explicit init:
*   d[0] = bin_op(init, unary(src[0]))
*   d[i] = bin_op(d[i-1], unary(src[i]))
*
* HOW TO USE
* ----------
*   Include this header for re_std::transform_inclusive_scan, part of re_std's
* <numeric>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/numeric/transform_inclusive_scan.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_NUMERIC_TRANSFORM_INCLUSIVE_SCAN_HPP
#define RE_STD_NUMERIC_TRANSFORM_INCLUSIVE_SCAN_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include "../utility/move.hpp"  // move


namespace re_std
{

/**
 * @brief Writes the running results of _bin_op over _unary_op of each element,
 *        each with its own, to _d_first.
 *
 * @param[in] _first     the first element.
 * @param[in] _last      one past the last element.
 * @param[in] _d_first   the start of the output.
 * @param[in] _bin_op    the folding operation.
 * @param[in] _unary_op  the operation on each element.
 * @return one past the last element written.
 */
template<typename InputIt,
         typename OutputIt,
         typename BinOp,
         typename UnaryOp>
RE_STD_CONSTEXPR_CPP14
OutputIt
transform_inclusive_scan(
    InputIt  _first,
    InputIt  _last,
    OutputIt _d_first,
    BinOp    _bin_op,
    UnaryOp  _unary_op
)
{
    if (_first == _last)
    {
        return _d_first;
    }

    auto acc = _unary_op(*_first);
    *_d_first = acc;
    for (++_first, (void)++_d_first;
         _first != _last;
         ++_first, (void)++_d_first)
    {
        acc = _bin_op(re_std::move(acc),
                      _unary_op(*_first));
        *_d_first = acc;
    }

    return _d_first;
}

/**
 * @brief Writes the running results of _bin_op from _init over _unary_op of
 *        each element, each with its own, to _d_first.
 *
 * @param[in] _first     the first element.
 * @param[in] _last      one past the last element.
 * @param[in] _d_first   the start of the output.
 * @param[in] _bin_op    the folding operation.
 * @param[in] _unary_op  the operation on each element.
 * @param[in] _init      the value before the first.
 * @return one past the last element written.
 */
template<typename InputIt,
         typename OutputIt,
         typename BinOp,
         typename UnaryOp,
         typename T>
RE_STD_CONSTEXPR_CPP14
OutputIt
transform_inclusive_scan(
    InputIt  _first,
    InputIt  _last,
    OutputIt _d_first,
    BinOp    _bin_op,
    UnaryOp  _unary_op,
    T        _init
)
{
    for (; _first != _last; ++_first, (void)++_d_first)
    {
        _init = _bin_op(re_std::move(_init),
                        _unary_op(*_first));
        *_d_first = _init;
    }

    return _d_first;
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_NUMERIC_TRANSFORM_INCLUSIVE_SCAN_HPP
