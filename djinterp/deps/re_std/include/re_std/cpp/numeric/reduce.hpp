/*******************************************************************************
* re_std [numeric]                                                    reduce.hpp
*
* reduce algorithm header:
* reduce([first, last [, init [, op]]]) is a generalised fold over a
* range. Unlike accumulate, the binary operation is REQUIRED to be
* associative AND commutative — the implementation is allowed to
* reorder evaluation, including in parallel.
*
* overloads:
*   reduce(first, last)              -> default init = T(), default op = +
*   reduce(first, last, init)        -> default op = +
*   reduce(first, last, init, op)
*
* IMPLEMENTATION NOTE:
*   re_std's implementation is currently a SERIAL left-to-right fold,
*   identical in result to accumulate(). The interface still requires
*   the assoc + commut contract from the user, so when re_std grows
*   parallel-execution support, calling code does not need to change.
*
* added in std C++17.
*
* HOW TO USE
* ----------
*   Include this header for re_std::T, part of re_std's <numeric>; it needs
* C++11 or later.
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
* path:      /include/re_std/cpp/numeric/reduce.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_NUMERIC_REDUCE_HPP
#define RE_STD_NUMERIC_REDUCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include "../iterator/iterator_traits.hpp"  // iterator_traits
    #include "../utility/move.hpp"              // move


namespace re_std
{

/**
 * @brief Folds [_first, _last) with _op, starting from _init, in order.
 *
 * @note    std lets reduce regroup and reorder; this one folds left to right,
 *          which any associative, commutative _op allows.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _init   the starting value.
 * @param[in] _op     the operation.
 * @return the result.
 */
template<typename InputIt,
         typename T,
         typename BinOp>
RE_STD_CONSTEXPR_CPP14
T
reduce(
    InputIt _first,
    InputIt _last,
    T       _init,
    BinOp   _op
)
{
    for (; _first != _last; ++_first)
    {
        _init = _op(re_std::move(_init),
                    *_first);
    }

    return _init;
}

/**
 * @brief Folds [_first, _last) with +, starting from _init.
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
reduce(
    InputIt _first,
    InputIt _last,
    T       _init
)
{
    for (; _first != _last; ++_first)
    {
        _init = re_std::move(_init) + *_first;
    }

    return _init;
}

/**
 * @brief Folds [_first, _last) with +, starting from a value-initialized
 *        element type, as the standard says.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @return the sum.
 */
template<typename InputIt>
RE_STD_CONSTEXPR_CPP14
typename iterator_traits<InputIt>::value_type
reduce(
    InputIt _first,
    InputIt _last
)
{
    typedef typename iterator_traits<InputIt>::value_type T;

    return re_std::reduce(_first,
                          _last,
                          T());
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_NUMERIC_REDUCE_HPP
