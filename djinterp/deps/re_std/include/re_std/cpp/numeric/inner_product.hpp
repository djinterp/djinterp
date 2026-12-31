/*******************************************************************************
* re_std [numeric]                                             inner_product.hpp
*
* inner_product(_first1, _last1, _first2, _init [, _op1, _op2])
* computes the generalized inner product of two ranges:
*
*   for each i in [0, last1 - first1):
*     _init = _op1(_init, _op2(*_first1, *_first2));
*     advance both inputs;
*
* default: _op1 = operator+, _op2 = operator*  (standard dot product).
*
* added in std C++98; constexpr in C++20. re_std back-ports constexpr
* to C++14+ where the loop body is permitted.
*
* HOW TO USE
* ----------
*   Include this header for re_std::inner_product, part of re_std's <numeric>;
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/numeric/inner_product.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_NUMERIC_INNER_PRODUCT_HPP
#define RE_STD_NUMERIC_INNER_PRODUCT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include "../utility/move.hpp"  // move
#endif


namespace re_std
{

/**
 * @brief Adds to _init the products of [_first1, _last1) with the range at
 *        _first2, pair by pair, with + and *.
 *
 * @note    From C++11 the running value is moved into each step, as C++20 asks.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _init    the starting value.
 * @return the sum.
 */
template<typename InputIt1,
         typename InputIt2,
         typename T>
RE_STD_CONSTEXPR_CPP14
T
inner_product(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2,
    T        _init
)
{
    for (; _first1 != _last1; ++_first1, (void)++_first2)
    {
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            _init = re_std::move(_init) + (*_first1 * *_first2);
        #else
            _init = _init + (*_first1 * *_first2);
        #endif
    }

    return _init;
}

/**
 * @brief Folds into _init, with _op1, the results of _op2 on [_first1, _last1)
 *        and the range at _first2, pair by pair.
 *
 * @note    From C++11 the running value is moved into each step, as C++20 asks.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _init    the starting value.
 * @param[in] _op1     the folding operation, in place of +.
 * @param[in] _op2     the pairing operation, in place of *.
 * @return the result.
 */
template<typename InputIt1,
         typename InputIt2,
         typename T,
         typename BinOp1,
         typename BinOp2>
RE_STD_CONSTEXPR_CPP14
T
inner_product(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2,
    T        _init,
    BinOp1   _op1,
    BinOp2   _op2
)
{
    for (; _first1 != _last1; ++_first1, (void)++_first2)
    {
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            _init = _op1(re_std::move(_init),
                         _op2(*_first1,
                              *_first2));
        #else
            _init = _op1(_init,
                         _op2(*_first1,
                              *_first2));
        #endif
    }

    return _init;
}

}  // re_std


#endif  // RE_STD_NUMERIC_INNER_PRODUCT_HPP
