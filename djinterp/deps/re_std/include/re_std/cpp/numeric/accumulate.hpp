/*******************************************************************************
* re_std [numeric]                                                accumulate.hpp
*
* accumulate algorithm header:
* accumulate(_first, _last, _init [, _op]) folds [_first, _last) into
* the accumulator _init via _op (default: operator+). Strict left-fold
* semantics: the operations are applied in iteration order.
*
*   accumulate({ 1, 2, 3, 4 }, 0)       == 10
*   accumulate({ 1, 2, 3, 4 }, 1, *)    == 24    // factorial-like
*
* contrast with reduce(): accumulate is GUARANTEED to be a left-fold
* in iteration order. reduce() may reorder evaluations and so requires
* an associative-and-commutative op.
*
* added in std C++98; constexpr in C++20. re_std back-ports the
* constexpr to C++14+ on every tier.
*
* HOW TO USE
* ----------
*   Include this header for re_std::accumulate, part of re_std's <numeric>; it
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
* path:      /include/re_std/cpp/numeric/accumulate.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_NUMERIC_ACCUMULATE_HPP
#define RE_STD_NUMERIC_ACCUMULATE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include "../utility/move.hpp"  // move
#endif


namespace re_std
{

/**
 * @brief Folds [_first, _last) from the left with +, starting from _init.
 *
 * @note    From C++11 the running value is moved into each step, as C++20 asks.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _init   the starting value.
 * @return the sum.
 */
template<typename InputIt,
         typename T>
RE_STD_CONSTEXPR_CPP14
T
accumulate(
    InputIt _first,
    InputIt _last,
    T       _init
)
{
    for (; _first != _last; ++_first)
    {
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            // move the running total through each step so user-defined
            // T types with non-trivial copy can move-fold.
            _init = re_std::move(_init) + *_first;
        #else
            _init = _init + *_first;
        #endif
    }

    return _init;
}

/**
 * @brief Folds [_first, _last) from the left with _op, starting from _init.
 *
 * @note    From C++11 the running value is moved into each step, as C++20 asks.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _init   the starting value.
 * @param[in] _op     the operation, called as _op(acc, element).
 * @return the result.
 */
template<typename InputIt,
         typename T,
         typename BinOp>
RE_STD_CONSTEXPR_CPP14
T
accumulate(
    InputIt _first,
    InputIt _last,
    T       _init,
    BinOp   _op
)
{
    for (; _first != _last; ++_first)
    {
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            _init = _op(re_std::move(_init),
                        *_first);
        #else
            _init = _op(_init,
                        *_first);
        #endif
    }

    return _init;
}

}  // re_std


#endif  // RE_STD_NUMERIC_ACCUMULATE_HPP
