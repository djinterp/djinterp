/*******************************************************************************
* djinterp [re_std]                                            tuple_compare.hpp
*
* tuple comparison operators header:
*   Provides ==, !=, <, <=, >, >= for re_std::tuple. Comparison is
* lexicographic over the elements: tuples are equal iff every pair of
* corresponding elements compares equal; less iff the first non-equal
* pair compares less.
*
*     tuple<int, int>(1, 2) == tuple<int, int>(1, 2)   -> true
*     tuple<int, int>(1, 2) <  tuple<int, int>(1, 3)   -> true
*     tuple<int, int>(2, 0) >  tuple<int, int>(1, 9)   -> true
*
*   PORTABILITY:
*   Requires variadic templates (C++11+). On C++20+ the spaceship
* operator could be added; this header sticks to the classic six
* operators which work uniformly on C++11 through C++26.
*
*   The implementation is recursive and avoids std::tuple_size /
* std::get of std::tuple, instead using re_std's own.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <tuple> at once: it
* includes each header of its folder, tuple/.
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
* path:      /inc/re_std/cpp/tuple/tuple_compare.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  EQUALITY (==, !=)
    -----------------
2.  ORDERING (<, <=, >, >=)
    -----------------------
*/

#ifndef RE_STD_TUPLE_COMPARE_HPP
#define RE_STD_TUPLE_COMPARE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_VARIADIC_TEMPLATES &&                            \
      RE_STD_LANG_HAS_RVALUE_REFERENCES )

// std
#include <cstddef>  // size_t
// re_std
#include "./tuple.hpp"          // tuple
#include "./tuple_get.hpp"      // re_std::get<I>(tuple)


namespace re_std
{


//==============================================================================
// 1.  EQUALITY (==, !=)
//==============================================================================

namespace internal
{

    // tuple_eq_impl
    //   trait: recursive lexicographic equality. Index parameter
    // walks from 0 to N. Generic case compares head and recurses.
    template<std::size_t I,
             std::size_t N>
    struct tuple_eq_impl
    {
        /**
         * @brief Tests elements I to N - 1 of two tuples for equality, in
         *        order.
         *
         * @param[in] _a  the left tuple.
         * @param[in] _b  the right tuple.
         * @return true when get<I>(_a) == get<I>(_b) and the rest are equal.
         */
        template<typename A,
                 typename B>
        static RE_STD_CONSTEXPR
        bool eq(
            const A& _a,
            const B& _b
        )
        {
            return ( get<I>(_a) == get<I>(_b) ) &&
                   tuple_eq_impl<I + 1, N>::eq(_a, _b);
        }
    };

    // tuple_eq_impl<N, N>
    //   struct: the end of the element-wise comparison: every element compared
    // equal.
    template<std::size_t N>
    struct tuple_eq_impl<N, N>
    {
        /**
         * @brief Ends the comparison: every element compared equal.
         *
         * @return true.
         */
        template<typename A,
                 typename B>
        static RE_STD_CONSTEXPR
        bool eq(
            const A&,
            const B&
        )
        {
            return true;
        }
    };

}  // internal

/**
 * @brief Tests two tuples of one arity for equality, element by element.
 *
 * @param[in] _lhs  the left tuple.
 * @param[in] _rhs  the right tuple.
 * @pre    The arities match, checked at compile time.
 * @return true when every pair of elements compares equal.
 */
template<typename... A,
         typename... B>
RE_STD_CONSTEXPR
bool
operator==(
    const tuple<A...>& _lhs,
    const tuple<B...>& _rhs
)
{
    static_assert(sizeof...(A) == sizeof...(B),
                  "tuple operator==: arity mismatch");

    return internal::tuple_eq_impl<0, sizeof...(A)>::eq(_lhs,
                                                        _rhs);
}

/**
 * @brief Tests two tuples of one arity for inequality: !(_lhs == _rhs).
 *
 * @param[in] _lhs  the left tuple.
 * @param[in] _rhs  the right tuple.
 * @return true when some pair of elements differs.
 */
template<typename... A,
         typename... B>
RE_STD_CONSTEXPR
bool
operator!=(
    const tuple<A...>& _lhs,
    const tuple<B...>& _rhs
)
{
    return !(_lhs == _rhs);
}


//==============================================================================
// 2.  ORDERING (<, <=, >, >=)
//==============================================================================

namespace internal
{

    // tuple_lt_impl
    //   trait: recursive lexicographic less-than. At each step:
    //   - if a < b at this element: true
    //   - else if b < a at this element: false
    //   - else recurse on tail
    template<std::size_t I,
             std::size_t N>
    struct tuple_lt_impl
    {
        /**
         * @brief Compares elements I to N - 1 of two tuples lexicographically
         *        by <.
         *
         * @param[in] _a  the left tuple.
         * @param[in] _b  the right tuple.
         * @return true when the first unequal element of _a is less.
         */
        template<typename A,
                 typename B>
        static RE_STD_CONSTEXPR
        bool lt(
            const A& _a,
            const B& _b
        )
        {
            return ( get<I>(_a) < get<I>(_b) )
                ? true
                : ( get<I>(_b) < get<I>(_a) )
                    ? false
                    : tuple_lt_impl<I + 1, N>::lt(_a, _b);
        }
    };

    // tuple_lt_impl<N, N>
    //   struct: the end of the lexicographic comparison: no element compared
    // less.
    template<std::size_t N>
    struct tuple_lt_impl<N, N>
    {
        /**
         * @brief Ends the comparison: no element compared less.
         *
         * @return false.
         */
        template<typename A,
                 typename B>
        static RE_STD_CONSTEXPR
        bool lt(
            const A&,
            const B&
        )
        {
            return false;
        }
    };

}  // internal

/**
 * @brief Compares two tuples of one arity lexicographically by <.
 *
 * @param[in] _lhs  the left tuple.
 * @param[in] _rhs  the right tuple.
 * @pre    The arities match, checked at compile time.
 * @return true when _lhs orders before _rhs.
 */
template<typename... A,
         typename... B>
RE_STD_CONSTEXPR
bool
operator<(
    const tuple<A...>& _lhs,
    const tuple<B...>& _rhs
)
{
    static_assert(sizeof...(A) == sizeof...(B),
                  "tuple operator<: arity mismatch");

    return internal::tuple_lt_impl<0, sizeof...(A)>::lt(_lhs,
                                                        _rhs);
}

/**
 * @brief Compares two tuples of one arity lexicographically with <=.
 *
 * @param[in] _lhs  the left tuple.
 * @param[in] _rhs  the right tuple.
 * @return !(_rhs < _lhs).
 */
template<typename... A,
         typename... B>
RE_STD_CONSTEXPR
bool
operator<=(
    const tuple<A...>& _lhs,
    const tuple<B...>& _rhs
)
{
    return !(_rhs < _lhs);
}

/**
 * @brief Compares two tuples of one arity lexicographically with >.
 *
 * @param[in] _lhs  the left tuple.
 * @param[in] _rhs  the right tuple.
 * @return _rhs < _lhs.
 */
template<typename... A,
         typename... B>
RE_STD_CONSTEXPR
bool
operator>(
    const tuple<A...>& _lhs,
    const tuple<B...>& _rhs
)
{
    return _rhs < _lhs;
}

/**
 * @brief Compares two tuples of one arity lexicographically with >=.
 *
 * @param[in] _lhs  the left tuple.
 * @param[in] _rhs  the right tuple.
 * @return !(_lhs < _rhs).
 */
template<typename... A,
         typename... B>
RE_STD_CONSTEXPR
bool
operator>=(
    const tuple<A...>& _lhs,
    const tuple<B...>& _rhs
)
{
    return !(_lhs < _rhs);
}

}  // re_std

#endif  // variadic templates && rvalue references


#endif  // RE_STD_TUPLE_COMPARE_HPP
