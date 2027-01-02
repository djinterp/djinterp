/*******************************************************************************
* re_std [numeric]                                  transform_exclusive_scan.hpp
*
* like exclusive_scan but applies _unary_op to each input before
* folding:
*
*   d[0] = init
*   d[1] = bin_op(init,    unary(src[0]))
*   d[i] = bin_op(d[i-1],  unary(src[i-1]))
*
* HOW TO USE
* ----------
*   Include this header for re_std::transform_exclusive_scan, part of re_std's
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
* path:      /include/re_std/cpp/numeric/transform_exclusive_scan.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_NUMERIC_TRANSFORM_EXCLUSIVE_SCAN_HPP
#define RE_STD_NUMERIC_TRANSFORM_EXCLUSIVE_SCAN_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include "../utility/move.hpp"  // move


namespace re_std
{

/**
 * @brief Writes the running results of _bin_op over _unary_op of each element,
 *        each without its own, starting from _init, to _d_first.
 *
 * @param[in] _first     the first element.
 * @param[in] _last      one past the last element.
 * @param[in] _d_first   the start of the output.
 * @param[in] _init      the first value written.
 * @param[in] _bin_op    the folding operation.
 * @param[in] _unary_op  the operation on each element.
 * @return one past the last element written.
 */
template<typename InputIt,
         typename OutputIt,
         typename T,
         typename BinOp,
         typename UnaryOp>
RE_STD_CONSTEXPR_CPP14
OutputIt
transform_exclusive_scan(
    InputIt  _first,
    InputIt  _last,
    OutputIt _d_first,
    T        _init,
    BinOp    _bin_op,
    UnaryOp  _unary_op
)
{
    while (_first != _last)
    {
        T next = _bin_op(_init,
                         _unary_op(*_first));
        *_d_first = re_std::move(_init);
        _init = re_std::move(next);
        ++_first;
        ++_d_first;
    }

    return _d_first;
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_NUMERIC_TRANSFORM_EXCLUSIVE_SCAN_HPP
