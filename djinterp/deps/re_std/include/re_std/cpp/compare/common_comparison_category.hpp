/*******************************************************************************
* re_std [compare]                                common_comparison_category.hpp
*
* common_comparison_category meta-function header:
*   Per [cmp.common]: yields the weakest common comparison category
* among the input types. The "weakness" ranking is:
*     strong_ordering   <  weak_ordering   <  partial_ordering
* (where < means "stronger than").
*
*   RULES:
*   - If sizeof...(Ts) == 0: type is strong_ordering.
*   - If any T_i is not one of the three category types: type is void.
*   - Otherwise: type is the weakest among the T_i.
*
*     common_comparison_category<strong_ordering>::type
*       -> strong_ordering
*     common_comparison_category<strong_ordering, weak_ordering>::type
*       -> weak_ordering
*     common_comparison_category<weak_ordering, partial_ordering>::type
*       -> partial_ordering
*     common_comparison_category<int>::type
*       -> void  (int is not a category)
*
*   IMPLEMENTATION:
*   A recursive partial-spec pattern: the 0-arg case yields
* strong_ordering; the 1-arg case yields the input iff it is a
* category, else void; the N-arg case folds via an internal
* pick_weaker helper that returns the weaker of two categories or
* void if either is non-category.
*
*   PORTABILITY:
*   C++11+ (variadic templates + the three category classes).
*
* HOW TO USE
* ----------
*   Include this header for re_std::common_comparison_category, part of re_std's
* <compare>.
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
* path:      /include/re_std/cpp/compare/common_comparison_category.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.17
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL CATEGORY-DETECTION + WEAKNESS RANK
    -------------------------------------------
2.  COMMON_COMPARISON_CATEGORY
    --------------------------
3.  COMMON_COMPARISON_CATEGORY_T (C++14+ alias)
    -------------------------------------------
*/

#ifndef RE_STD_COMPARE_COMMON_COMPARISON_CATEGORY_HPP
#define RE_STD_COMPARE_COMMON_COMPARISON_CATEGORY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_IS_CPP11_OR_HIGHER &&                                        \
      RE_STD_LANG_HAS_VARIADIC_TEMPLATES )

// re_std
#include "./partial_ordering.hpp"                // partial_ordering, internal
#include "./weak_ordering.hpp"                   // weak_ordering, internal
#include "./strong_ordering.hpp"                 // strong_ordering, internal
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../type_traits/conditional.hpp"        // conditional
#include "../type_traits/is_same.hpp"            // is_same


namespace re_std
{


//==============================================================================
// 1.  INTERNAL CATEGORY-DETECTION + WEAKNESS RANK
//==============================================================================

namespace internal
{

    // is_cmp_category
    //   trait: true iff T is one of the three comparison category
    // classes. Used to gate the common_comparison_category trait —
    // non-category inputs yield void.
    template<typename T>
    struct is_cmp_category
        : integral_constant<bool,
              is_same<T, partial_ordering>::value  ||
              is_same<T, weak_ordering>::value     ||
              is_same<T, strong_ordering>::value>
    {};

    // cmp_rank
    //   trait: weakness rank for a comparison category.
    //     strong_ordering  -> 0  (strongest)
    //     weak_ordering    -> 1
    //     partial_ordering -> 2  (weakest)
    // Higher rank = weaker. Not specialised for non-categories;
    // is_cmp_category is the gate.
    template<typename T>
    struct cmp_rank;

    // cmp_rank<strong_ordering>
    //   trait: strong_ordering ranks 0, the strongest.
    template<>
    struct cmp_rank<strong_ordering>
        : integral_constant<int, 0>
    {};

    // cmp_rank<weak_ordering>
    //   trait: weak_ordering ranks 1.
    template<>
    struct cmp_rank<weak_ordering>
        : integral_constant<int, 1>
    {};

    // cmp_rank<partial_ordering>
    //   trait: partial_ordering ranks 2, the weakest.
    template<>
    struct cmp_rank<partial_ordering>
        : integral_constant<int, 2>
    {};

    // pick_weaker
    //   trait: returns the weaker of two categories, or void if
    // either argument is void (sticky-void propagation).
    template<typename T,
             typename U>
    struct pick_weaker
    {
        // type
        //   type: whichever of T and U ranks higher, that is, is weaker.
        typedef typename conditional<
                              (cmp_rank<T>::value >= cmp_rank<U>::value),
                              T,
                              U
                          >::type type;
    };

    // pick_weaker<void, T>
    //   trait: void as the first operand: the result is void.
    template<typename T>
    struct pick_weaker<void, T>
    {
        // type
        //   type: void.
        typedef void type;
    };

    // pick_weaker<T, void>
    //   trait: void as the second operand: the result is void.
    template<typename T>
    struct pick_weaker<T, void>
    {
        // type
        //   type: void.
        typedef void type;
    };

    // pick_weaker<void, void>
    //   trait: void as both operands: the result is void.
    template<>
    struct pick_weaker<void, void>
    {
        // type
        //   type: void.
        typedef void type;
    };

}  // internal


//==============================================================================
// 2.  COMMON_COMPARISON_CATEGORY
//==============================================================================

// primary template — undefined; matched by the partial specs below.
template<typename... Ts>
struct common_comparison_category;

// common_comparison_category<>
//   trait: the empty pack: strong_ordering, per [cmp.common]/3.
template<>
struct common_comparison_category<>
{
    // type
    //   type: strong_ordering.
    typedef strong_ordering type;
};

// common_comparison_category<T>
//   trait: one type: T where T is a comparison category, else void.
template<typename T>
struct common_comparison_category<T>
{
    // type
    //   type: T where T is a comparison category, else void.
    typedef typename conditional<
                          internal::is_cmp_category<T>::value,
                          T,
                          void
                      >::type type;
};

// common_comparison_category<T, Rest...>
//   trait: two or more types: folded with pick_weaker, so the weakest wins and
// any void makes the result void.
template<typename T,
         typename... Rest>
struct common_comparison_category<T, Rest...>
{
    // type
    //   type: the weaker of T's category and the rest's.
    typedef typename internal::pick_weaker<
                          typename common_comparison_category<T>::type,
                          typename common_comparison_category<Rest...>::type
                      >::type type;
};


//==============================================================================
// 3.  COMMON_COMPARISON_CATEGORY_T (C++14+ alias)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    template<typename... Ts>
    using common_comparison_category_t
        = typename common_comparison_category<Ts...>::type;

#endif

}  // re_std

#endif  // C++11+ && variadic templates


#endif  // RE_STD_COMPARE_COMMON_COMPARISON_CATEGORY_HPP
