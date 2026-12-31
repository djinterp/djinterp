/*******************************************************************************
* re_std [numeric]                                               partial_sum.hpp
*
* partial_sum(_first, _last, _d_first [, _op]) writes the running fold
* (default: operator+) of [_first, _last) into _d_first:
*
*   d[0] = src[0]
*   d[1] = d[0] + src[1]
*   d[2] = d[1] + src[2]
*   ...
*
* preserves source order; serial only.
*
* return value:
*   iterator to one past the last destination element written.
*
* HOW TO USE
* ----------
*   Include this header for re_std::partial_sum, part of re_std's <numeric>; it
* needs C++11 or later.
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
* path:      /include/re_std/cpp/numeric/partial_sum.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_NUMERIC_PARTIAL_SUM_HPP
#define RE_STD_NUMERIC_PARTIAL_SUM_HPP 1

// re_std
#include "../../config.hpp"                 // RE_STD_* configuration
#include "../iterator/iterator_traits.hpp"  // iterator_traits

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include "../utility/move.hpp"  // move
#endif


namespace re_std
{

/**
 * @brief Writes the running sums of [_first, _last) with + to _d_first.
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the start of the output.
 * @return one past the last element written.
 */
template<typename InputIt,
         typename OutputIt>
RE_STD_CONSTEXPR_CPP14
OutputIt
partial_sum(
    InputIt  _first,
    InputIt  _last,
    OutputIt _d_first
)
{
    if (_first == _last)
    {
        return _d_first;
    }

    typename iterator_traits<InputIt>::value_type acc = *_first;
    *_d_first = acc;

    for (++_first, (void)++_d_first; _first != _last; ++_first, (void)++_d_first)
    {
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            acc = re_std::move(acc) + *_first;
        #else
            acc = acc + *_first;
        #endif
        *_d_first = acc;
    }

    return _d_first;
}

/**
 * @brief Writes the running results of _op over [_first, _last) to _d_first.
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the start of the output.
 * @param[in] _op       the operation.
 * @return one past the last element written.
 */
template<typename InputIt,
         typename OutputIt,
         typename BinOp>
RE_STD_CONSTEXPR_CPP14
OutputIt
partial_sum(
    InputIt  _first,
    InputIt  _last,
    OutputIt _d_first,
    BinOp    _op
)
{
    if (_first == _last)
    {
        return _d_first;
    }

    typename iterator_traits<InputIt>::value_type acc = *_first;
    *_d_first = acc;

    for (++_first, (void)++_d_first; _first != _last; ++_first, (void)++_d_first)
    {
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            acc = _op(re_std::move(acc),
                      *_first);
        #else
            acc = _op(acc,
                      *_first);
        #endif
        *_d_first = acc;
    }

    return _d_first;
}

}  // re_std


#endif  // RE_STD_NUMERIC_PARTIAL_SUM_HPP
