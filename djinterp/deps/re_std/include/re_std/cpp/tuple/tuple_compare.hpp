/*******************************************************************************
* re_std [tuple]                                               tuple_compare.hpp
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
*   Two tuples need not be of one type, only have as many elements, which can
* be compared. From C++20 on a tuple is also equal, or not, to what stands for
* one: a pair, an array or a complex number, as std has it from C++23.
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
* path:      /include/re_std/cpp/tuple/tuple_compare.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.26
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
#include "../type_traits/enable_if.hpp"  // enable_if
#include "./tuple.hpp"                   // tuple
#include "./tuple_param.hpp"             // tuple_like, tuple_types
#include "./tuple_storage.hpp"           // tuple_access, tuple_pieces


namespace re_std
{


//==============================================================================
// 1.  EQUALITY (==, !=)
//==============================================================================

namespace internal
{

    // tuple_eq_impl
    //   struct: compares the elements from the number I on, of two tuples or of
    // what stands for one, whose parts are A and B.
    template<std::size_t I,
             std::size_t N>
    struct tuple_eq_impl
    {
        /**
         * @brief Tests elements I to N - 1 for equality, in order.
         *
         * @param[in] _a  the left tuple.
         * @param[in] _b  the right tuple.
         * @return true when element I of both is equal and the rest are.
         */
        template<typename A,
                 typename B>
        static RE_STD_CONSTEXPR
        bool eq(
            const A& _a,
            const B& _b
        )
        {
            return ( (static_cast<bool>(
                          tuple_pieces<A>::template part<I>(_a) ==
                          tuple_pieces<B>::template part<I>(_b))) &&
                     (tuple_eq_impl<I + 1, N>::eq(_a, _b)) );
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

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // tuple_equals
    //   constant: whether each of one list can be compared with that of the
    // other by ==.
    template<typename As,
             typename Bs>
    inline constexpr bool tuple_equals = false;

    template<typename... As,
             typename... Bs>
    requires (sizeof...(As) == sizeof...(Bs))
    inline constexpr bool
    tuple_equals<tuple_types<As...>, tuple_types<Bs...> > =
        (requires(As _a, Bs _b) { static_cast<bool>(_a == _b); } && ...);

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // internal

/**
 * @brief Tests whether _lhs is equal to _rhs, element by element, in order.
 *
 * @note    It is there only for as many elements, and from C++26 only where all
 *          of them have ==, as std's.
 *
 * @param[in] _lhs  the left tuple.
 * @param[in] _rhs  the right tuple.
 * @return true when every element is equal.
 */
template<typename... A,
         typename... B>
RE_STD_CONSTEXPR
typename enable_if<(sizeof...(A) == sizeof...(B)), bool>::type
operator==(
    const tuple<A...>& _lhs,
    const tuple<B...>& _rhs
)
#if RE_STD_LANG_IS_CPP26_OR_HIGHER
    requires (internal::tuple_equals<internal::tuple_types<const A&...>,
                                     internal::tuple_types<const B&...> >)
#endif
{
    return internal::tuple_eq_impl<0, sizeof...(A)>::eq(_lhs,
                                                        _rhs);
}

/**
 * @brief Tests whether _lhs is not equal to _rhs, element by element, in order.
 *
 * @param[in] _lhs  the left tuple.
 * @param[in] _rhs  the right tuple.
 * @return true when an element differs: !(_lhs == _rhs).
 */
template<typename... A,
         typename... B>
RE_STD_CONSTEXPR
typename enable_if<(sizeof...(A) == sizeof...(B)), bool>::type
operator!=(
    const tuple<A...>& _lhs,
    const tuple<B...>& _rhs
)
#if RE_STD_LANG_IS_CPP26_OR_HIGHER
    requires requires { _lhs == _rhs; }
#endif
{
    return !(_lhs == _rhs);
}

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Tests whether a tuple is equal to what stands for one, a pair, an
 *        array or a complex number, element by element (C++23). The two may
 *        stand the other way round.
 *
 * @param[in] _lhs   the tuple.
 * @param[in] _like  what stands for one.
 * @return true when every element is equal.
 */
template<typename... Types,
         typename    Like>
requires (internal::tuple_equals<
              internal::tuple_types<const Types&...>,
              typename internal::tuple_given_with<
                  const Like&,
                  typename internal::tuple_like<Like>::types>::type> &&
          internal::tuple_like<Like>::value)
constexpr
bool
operator==(
    const tuple<Types...>& _lhs,
    const Like&            _like
)
{
    return internal::tuple_eq_impl<0, sizeof...(Types)>::eq(_lhs,
                                                            _like);
}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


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
            return ( (static_cast<bool>(tuple_access::element<I>(_a) <
                                        tuple_access::element<I>(_b))) ||
                     ( (!static_cast<bool>(tuple_access::element<I>(_b) <
                                           tuple_access::element<I>(_a))) &&
                       (tuple_lt_impl<I + 1, N>::lt(_a, _b)) ) );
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

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // tuple_less
    //   constant: whether each of one list can be compared with that of the
    // other by <, either way.
    template<typename As,
             typename Bs>
    inline constexpr bool tuple_less = false;

    template<typename... As,
             typename... Bs>
    requires (sizeof...(As) == sizeof...(Bs))
    inline constexpr bool
    tuple_less<tuple_types<As...>, tuple_types<Bs...> > =
        (requires(As _a, Bs _b)
         {
             static_cast<bool>(_a < _b);
             static_cast<bool>(_b < _a);
         } && ...);

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // internal

/**
 * @brief Tests whether _lhs is less than _rhs, element by element, in order.
 *
 * @note    It is there only for as many elements, and from C++20 only where all
 *          of them have <, as std's order is.
 *
 * @param[in] _lhs  the left tuple.
 * @param[in] _rhs  the right tuple.
 * @return true when the first element that differs is less in _lhs.
 */
template<typename... A,
         typename... B>
RE_STD_CONSTEXPR
typename enable_if<(sizeof...(A) == sizeof...(B)), bool>::type
operator<(
    const tuple<A...>& _lhs,
    const tuple<B...>& _rhs
)
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires (internal::tuple_less<internal::tuple_types<const A&...>,
                                   internal::tuple_types<const B&...> >)
#endif
{
    return internal::tuple_lt_impl<0, sizeof...(A)>::lt(_lhs,
                                                        _rhs);
}

/**
 * @brief Tests whether _lhs is less than or equal to _rhs, element by element,
 *        in order.
 *
 * @param[in] _lhs  the left tuple.
 * @param[in] _rhs  the right tuple.
 * @return !(_rhs < _lhs).
 */
template<typename... A,
         typename... B>
RE_STD_CONSTEXPR
typename enable_if<(sizeof...(A) == sizeof...(B)), bool>::type
operator<=(
    const tuple<A...>& _lhs,
    const tuple<B...>& _rhs
)
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires requires { _rhs < _lhs; }
#endif
{
    return !(_rhs < _lhs);
}

/**
 * @brief Tests whether _lhs is greater than _rhs, element by element, in order.
 *
 * @param[in] _lhs  the left tuple.
 * @param[in] _rhs  the right tuple.
 * @return _rhs < _lhs.
 */
template<typename... A,
         typename... B>
RE_STD_CONSTEXPR
typename enable_if<(sizeof...(A) == sizeof...(B)), bool>::type
operator>(
    const tuple<A...>& _lhs,
    const tuple<B...>& _rhs
)
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires requires { _rhs < _lhs; }
#endif
{
    return _rhs < _lhs;
}

/**
 * @brief Tests whether _lhs is greater than or equal to _rhs, element by
 *        element, in order.
 *
 * @param[in] _lhs  the left tuple.
 * @param[in] _rhs  the right tuple.
 * @return !(_lhs < _rhs).
 */
template<typename... A,
         typename... B>
RE_STD_CONSTEXPR
typename enable_if<(sizeof...(A) == sizeof...(B)), bool>::type
operator>=(
    const tuple<A...>& _lhs,
    const tuple<B...>& _rhs
)
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires requires { _lhs < _rhs; }
#endif
{
    return !(_lhs < _rhs);
}

}  // re_std

#endif  // variadic templates && rvalue references


#endif  // RE_STD_TUPLE_COMPARE_HPP
