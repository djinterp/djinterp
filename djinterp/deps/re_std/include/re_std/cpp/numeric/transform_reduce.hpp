/*******************************************************************************
* re_std [numeric]                                          transform_reduce.hpp
*
* generalisation of reduce that fuses a transformation step:
*
*   transform_reduce(f1, l1, f2, init)
*       == reduce(zip-with(*, [f1..l1), [f2..)), init, +)   conceptually
*
*   transform_reduce(f1, l1, f2, init, reduce_op, transform_op)
*       == like above but with the supplied ops
*
*   transform_reduce(first, last, init, reduce_op, unary_op)
*       == reduce(transform([first..last), unary_op), init, reduce_op)
*
* like reduce(), the reduce_op is required to be associative AND
* commutative; re_std's implementation is currently serial.
*
* added in std C++17.
*
* HOW TO USE
* ----------
*   Include this header for re_std::transform_reduce, part of re_std's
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
* path:      /include/re_std/cpp/numeric/transform_reduce.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_NUMERIC_TRANSFORM_REDUCE_HPP
#define RE_STD_NUMERIC_TRANSFORM_REDUCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include "../utility/move.hpp"  // move


namespace re_std
{

/**
 * @brief Folds into _init, with _reduce, the results of _transform on [_first1,
 *        _last1) and the range at _first2, pair by pair.
 *
 * @param[in] _first1     the first range's first element.
 * @param[in] _last1      one past its last.
 * @param[in] _first2     the second range's first element.
 * @param[in] _init       the starting value.
 * @param[in] _reduce     the folding operation.
 * @param[in] _transform  the pairing operation.
 * @return the result.
 */
template<typename InputIt1,
         typename InputIt2,
         typename T,
         typename BinReduceOp,
         typename BinTransformOp>
RE_STD_CONSTEXPR_CPP14
T
transform_reduce(
    InputIt1       _first1,
    InputIt1       _last1,
    InputIt2       _first2,
    T              _init,
    BinReduceOp    _reduce,
    BinTransformOp _transform
)
{
    for (; _first1 != _last1; ++_first1, (void)++_first2)
    {
        _init = _reduce(re_std::move(_init),
                        _transform(*_first1, *_first2));
    }

    return _init;
}

/**
 * @brief Adds to _init the products of [_first1, _last1) with the range at
 *        _first2, pair by pair.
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
transform_reduce(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2,
    T        _init
)
{
    for (; _first1 != _last1; ++_first1, (void)++_first2)
    {
        _init = re_std::move(_init) + (*_first1 * *_first2);
    }

    return _init;
}

/**
 * @brief Folds into _init, with _reduce, the results of _transform on each
 *        element of [_first, _last).
 *
 * @param[in] _first      the first element.
 * @param[in] _last       one past the last element.
 * @param[in] _init       the starting value.
 * @param[in] _reduce     the folding operation.
 * @param[in] _transform  the operation on each element.
 * @return the result.
 */
template<typename InputIt,
         typename T,
         typename BinReduceOp,
         typename UnaryTransformOp>
RE_STD_CONSTEXPR_CPP14
T
transform_reduce(
    InputIt          _first,
    InputIt          _last,
    T                _init,
    BinReduceOp      _reduce,
    UnaryTransformOp _transform
)
{
    for (; _first != _last; ++_first)
    {
        _init = _reduce(re_std::move(_init),
                        _transform(*_first));
    }

    return _init;
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_NUMERIC_TRANSFORM_REDUCE_HPP
