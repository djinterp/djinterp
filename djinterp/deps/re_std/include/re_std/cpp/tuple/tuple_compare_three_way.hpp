/*******************************************************************************
* re_std [tuple]                                     tuple_compare_three_way.hpp
*
* tuple operator<=> header:
*   Adds the C++20 three-way comparison operator to re_std::tuple.
* Returns the common_comparison_category over all element-wise <=>
* results; lexicographic semantics matching the existing classic
* operators in tuple_compare.hpp.
*
*     tuple<int, int>(1, 2) <=> tuple<int, int>(1, 3)
*       -> strong_ordering::less
*     tuple<int, double>(1, 1.0) <=> tuple<int, double>(1, 1.0)
*       -> partial_ordering::equivalent
*       (common category clamps to partial because of the double)
*
*   ARITY MISMATCH: two tuples of different length have no order, and the
* overload is not there for them. Nor is it where two elements have none.
*
*   A PAIR, an array or a complex number is ordered with a tuple too, as std has
* it from C++23.
*
*   An element is ordered by the standard's synth-three-way
* (compare/synth_three_way.hpp): by its <=>, or by a weak ordering made of its
* < where it has none. The result is one of std's categories, since the built-in
* <=> gives those.
*
*   PORTABILITY:
*   Entire file gated on RE_STD_LANG_IS_CPP20_OR_HIGHER. On C++11-17
* the classic six comparison operators from tuple_compare.hpp
* remain the only comparison surface.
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
* requires:  C++20 <--> C++26
* path:      /include/re_std/cpp/tuple/tuple_compare_three_way.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.17
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: RECURSIVE THREE-WAY HELPER
    ------------------------------------
2.  OPERATOR<=>
    -----------
*/

#ifndef RE_STD_TUPLE_COMPARE_THREE_WAY_HPP
#define RE_STD_TUPLE_COMPARE_THREE_WAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../compare/synth_three_way.hpp"  // internal::synth_three_way
#include "./tuple.hpp"                     // tuple
#include "./tuple_compare.hpp"             // ==, which goes with it
#include "./tuple_param.hpp"               // tuple_like, tuple_types
#include "./tuple_storage.hpp"             // internal::tuple_pieces


namespace re_std
{


//==============================================================================
// 1.  OPERATOR<=>
//==============================================================================

namespace internal
{

    // tuple_3way_result
    //   trait: the category that comparing each of one list with that of the
    // other gives; none where there are not as many, or two have no order.
    template<typename As,
             typename Bs>
    struct tuple_3way_result
    {};

    template<typename... As,
             typename... Bs>
    requires (sizeof...(As) == sizeof...(Bs)) &&
             (requires { typename synth_three_way_result<As, Bs>; } && ...)
    struct tuple_3way_result<tuple_types<As...>, tuple_types<Bs...> >
    {
        // type
        //   type: that, one of std's.
        typedef ::std::common_comparison_category_t<
            synth_three_way_result<As, Bs>...> type;
    };

    /**
     * @brief Orders elements I to N - 1 of two tuples, or of a tuple and what
     *        stands for one.
     *
     * @param[in] _t  the left one.
     * @param[in] _u  the right one.
     * @return the ordering of the first two that are not equivalent, or equal.
     */
    template<std::size_t I,
             std::size_t N,
             typename    Result,
             typename    Left,
             typename    Right>
    constexpr
    Result
    tuple_3way_impl(
        const Left&  _t,
        const Right& _u
    )
    {
        if constexpr (I < N)
        {
            const Result order = internal::synth_three_way(
                tuple_pieces<Left>::template part<I>(_t),
                tuple_pieces<Right>::template part<I>(_u));

            if (order != 0)
            {
                return order;
            }

            return internal::tuple_3way_impl<I + 1, N, Result>(_t,
                                                               _u);
        }
        else
        {
            (void)_t;
            (void)_u;

            return ::std::strong_ordering::equal;
        }
    }

}  // internal

/**
 * @brief Orders two tuples lexicographically (C++20).
 *
 * @note    It is there only for as many elements, all of which have an order.
 *
 * @param[in] _lhs  the left tuple.
 * @param[in] _rhs  the right tuple.
 * @return the first ordering that is not equal, else equal, in std's common
 *         comparison category of the elements; each by its <=>, or its < where
 *         it has none.
 */
template<typename... A,
         typename... B>
constexpr
typename internal::tuple_3way_result<internal::tuple_types<A...>,
                                     internal::tuple_types<B...> >::type
operator<=>(
    const tuple<A...>& _lhs,
    const tuple<B...>& _rhs
)
{
    typedef typename internal::tuple_3way_result<
        internal::tuple_types<A...>,
        internal::tuple_types<B...> >::type result_type;

    return internal::tuple_3way_impl<0, sizeof...(A), result_type>(_lhs,
                                                                   _rhs);
}

/**
 * @brief Orders a tuple and what stands for one, a pair, an array or a complex
 *        number (C++23). The two may stand the other way round.
 *
 * @param[in] _lhs   the tuple.
 * @param[in] _like  what stands for one.
 * @return the ordering, as that of two tuples.
 */
template<typename... Types,
         typename    Like>
requires (internal::tuple_like<Like>::value)
constexpr
typename internal::tuple_3way_result<
    internal::tuple_types<Types...>,
    typename internal::tuple_like<Like>::types>::type
operator<=>(
    const tuple<Types...>& _lhs,
    const Like&            _like
)
{
    typedef typename internal::tuple_3way_result<
        internal::tuple_types<Types...>,
        typename internal::tuple_like<Like>::types>::type result_type;

    return internal::tuple_3way_impl<0, sizeof...(Types), result_type>(_lhs,
                                                                       _like);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_TUPLE_COMPARE_THREE_WAY_HPP
