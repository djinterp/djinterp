/*******************************************************************************
* re_std [numeric]                                            exclusive_scan.hpp
*
* exclusive_scan writes the running fold up to but EXCLUDING the
* corresponding input:
*   d[0] = init
*   d[1] = op(init, src[0])
*   d[i] = op(d[i-1], src[i-1])
*
* the standard requires init be passed explicitly — there is no
* default-init overload on exclusive_scan.
*
* op must be associative (parallel-friendly). serial here.
*
* return value: iterator past the last destination written.
*
* HOW TO USE
* ----------
*   Include this header for re_std::exclusive_scan, part of re_std's <numeric>;
* it needs C++11 or later.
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
* path:      /include/re_std/cpp/numeric/exclusive_scan.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_NUMERIC_EXCLUSIVE_SCAN_HPP
#define RE_STD_NUMERIC_EXCLUSIVE_SCAN_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include "../utility/move.hpp"  // move


namespace re_std
{

/**
 * @brief Writes the running sums with +, each without its own element, starting
 *        from _init, to _d_first.
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the start of the output.
 * @param[in] _init     the first value written.
 * @return one past the last element written.
 */
template<typename InputIt,
         typename OutputIt,
         typename T>
RE_STD_CONSTEXPR_CPP14
OutputIt
exclusive_scan(
    InputIt  _first,
    InputIt  _last,
    OutputIt _d_first,
    T        _init
)
{
    while (_first != _last)
    {
        T next = _init + *_first;
        *_d_first = re_std::move(_init);
        _init = re_std::move(next);
        ++_first;
        ++_d_first;
    }

    return _d_first;
}

/**
 * @brief Writes the running results of _op, each without its own element,
 *        starting from _init, to _d_first.
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the start of the output.
 * @param[in] _init     the first value written.
 * @param[in] _op       the operation.
 * @return one past the last element written.
 */
template<typename InputIt,
         typename OutputIt,
         typename T,
         typename BinOp>
RE_STD_CONSTEXPR_CPP14
OutputIt
exclusive_scan(
    InputIt  _first,
    InputIt  _last,
    OutputIt _d_first,
    T        _init,
    BinOp    _op
)
{
    while (_first != _last)
    {
        T next = _op(_init,
                     *_first);
        *_d_first = re_std::move(_init);
        _init = re_std::move(next);
        ++_first;
        ++_d_first;
    }

    return _d_first;
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_NUMERIC_EXCLUSIVE_SCAN_HPP
