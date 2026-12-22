/*******************************************************************************
* djinterp [re_std]                                  tuple_compare_three_way.hpp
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
*   ARITY MISMATCH: the constraint sizeof...(A) == sizeof...(B)
* on the template restricts the overload to matching arities;
* a different-arity comparison won't find this overload and will
* fail to compile (clearer error than a template-instantiation
* failure mid-pack-expansion).
*
*   IMPLEMENTATION:
*   Recursive helper internal::tuple_3way_impl walks indices 0..N-1
* via `if constexpr`. At each index, computes get<I>(t) <=> get<I>(u)
* cast to the precomputed common result type; returns the first
* non-equal-to-0 result, or the identity (strong_ordering::equal
* cast to the result type) after the last index.
*
*   The synth-three-way machinery from the std spec (which falls
* back to weak_ordering from `<` and `==` when `<=>` is ill-formed)
* is NOT implemented in this back-port — element types without
* operator<=> will cause a compile error at the decltype site.
* Users needing the synth-fallback can apply compare_weak_order_fallback
* element-wise via a custom routine.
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
* path:      /inc/re_std/cpp/tuple/tuple_compare_three_way.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.17
*                                                            revised: 2026.12.21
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
#include "./tuple.hpp"                     // tuple
#include "./tuple_get.hpp"                 // get
#include "../compare/strong_ordering.hpp"  // strong_ordering, internal
#include "../compare/common_comparison_category.hpp"  // common_comparison_category
#include "../utility/declval.hpp"          // declval


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: RECURSIVE THREE-WAY HELPER
//==============================================================================

namespace internal
{

    // tuple_3way_impl
    //   function: recursive lexicographic three-way comparison.
    // Walks indices 0..N-1. At each index, computes the per-element
    // <=> (cast to the precomputed common result ResultT). Returns
    // the first non-equal result, else returns the identity after
    // the last index.
    /**
     * @brief Orders elements I to N - 1 of two tuples by <=>, in order.
     *
     * @note    _identity is always equal as ResultT; for empty tuples it is
     *          returned at once.
     *
     * @param[in] _t         the left tuple.
     * @param[in] _u         the right tuple.
     * @param[in] _identity  equal, as ResultT.
     * @return the first element pair's result that is not equal, else
     *         _identity.
     */
    template<std::size_t I,
             std::size_t N,
             typename ResultT,
             typename TT,
             typename UU>
    constexpr
    ResultT
    tuple_3way_impl(
        const TT& _t,
        const UU& _u,
        ResultT   _identity
    )
    {
        if constexpr (I == N)
        {
            return _identity;
        }
        else
        {
            ResultT c = static_cast<ResultT>(get<I>(_t) <=> get<I>(_u));
            if (c != 0)
            {
                return c;
            }

            return tuple_3way_impl<I + 1, N, ResultT>(_t,
                                                      _u,
                                                      _identity);
        }
    }

}  // internal


//==============================================================================
// 2.  OPERATOR<=>
//==============================================================================

/**
 * @brief Orders two tuples of one arity lexicographically (C++20).
 *
 * @note    Constrained to matching arities, so a mismatch reads as no matching
 *          operator.
 *
 * @param[in] _lhs  the left tuple.
 * @param[in] _rhs  the right tuple.
 * @return the ordering, in the common comparison category of the elements' <=>
 *         results.
 */
template<typename... A,
         typename... B>
requires (sizeof...(A) == sizeof...(B))
constexpr
common_comparison_category_t<
    decltype(re_std::declval<const A&>() <=> re_std::declval<const B&>())...>
operator<=>(
    const tuple<A...>& _lhs,
    const tuple<B...>& _rhs
)
{
    typedef common_comparison_category_t<
                decltype(re_std::declval<const A&>() <=> re_std::declval<const B&>())...
            > result_type;

    return internal::tuple_3way_impl<0, sizeof...(A), result_type>(
        _lhs,
        _rhs,
        static_cast<result_type>(strong_ordering::equal));
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_TUPLE_COMPARE_THREE_WAY_HPP
