/*******************************************************************************
* re_std [numeric]                                       adjacent_difference.hpp
*
* adjacent_difference algorithm header:
* adjacent_difference(_first, _last, _d_first [, _op]) writes the
* sequence
*   d[0] = src[0]
*   d[i] = src[i] - src[i-1]   for i > 0
* into _d_first.
*
* with a custom op, replaces the subtraction. Note _op(b, a) — second
* arg is the EARLIER element, matching std::adjacent_difference.
*
* return value: iterator past the last destination written.
*
* HOW TO USE
* ----------
*   Include this header for re_std::adjacent_difference, part of re_std's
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/numeric/adjacent_difference.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_NUMERIC_ADJACENT_DIFFERENCE_HPP
#define RE_STD_NUMERIC_ADJACENT_DIFFERENCE_HPP 1

// re_std
#include "../../config.hpp"                 // RE_STD_* configuration
#include "../iterator/iterator_traits.hpp"  // iterator_traits

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include "../utility/move.hpp"  // move
#endif


namespace re_std
{

/**
 * @brief Writes the first element, then each element minus the one before it,
 *        to _d_first.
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
adjacent_difference(
    InputIt  _first,
    InputIt  _last,
    OutputIt _d_first
)
{
    if (_first == _last)
    {
        return _d_first;
    }

    typedef typename iterator_traits<InputIt>::value_type value_type;

    value_type prev = *_first;
    *_d_first = prev;

    for (++_first, (void)++_d_first; _first != _last; ++_first, (void)++_d_first)
    {
        value_type cur = *_first;
        // *d = cur - prev
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            *_d_first = cur - re_std::move(prev);
            prev = re_std::move(cur);
        #else
            *_d_first = cur - prev;
            prev = cur;
        #endif
    }

    return _d_first;
}

/**
 * @brief Writes the first element, then _op(element, previous) for each later
 *        one, to _d_first.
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
adjacent_difference(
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

    typedef typename iterator_traits<InputIt>::value_type value_type;

    value_type prev = *_first;
    *_d_first = prev;

    for (++_first, (void)++_d_first; _first != _last; ++_first, (void)++_d_first)
    {
        value_type cur = *_first;
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            *_d_first = _op(cur,
                            re_std::move(prev));
            prev = re_std::move(cur);
        #else
            *_d_first = _op(cur,
                            prev);
            prev = cur;
        #endif
    }

    return _d_first;
}

}  // re_std


#endif  // RE_STD_NUMERIC_ADJACENT_DIFFERENCE_HPP
