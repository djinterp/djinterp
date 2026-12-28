/*******************************************************************************
* djinterp [re_std]                                        variant_three_way.hpp
*
* operator<=> for variants:
*   By which alternative they hold, in the order of the types, and a variant
* without a value before any other; and of two that hold the same, by the
* alternative's own <=>. The result is of the weakest category among theirs.
*
* HOW TO USE
* ----------
*   Include this header for re_std::variant's operator<=>, part of re_std's
* <variant>; it needs C++20.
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
* path:      /inc/re_std/cpp/variant/variant_three_way.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.25
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_VARIANT_THREE_WAY_HPP
#define RE_STD_VARIANT_THREE_WAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../compare/common_comparison_category.hpp"  // the weakest of some
#include "../compare/compare_three_way_result.hpp"    // of each
#include "../compare/three_way_comparable.hpp"        // the concept
#include "./variant.hpp"                              // variant
#include "./variant_dispatch.hpp"                     // variant_switch
#include "./variant_visitation.hpp"                   // variant_access


namespace re_std
{

namespace internal
{

    // variant_step_orders
    //   struct: the step that orders two alternatives of one number.
    template<typename Category>
    struct variant_step_orders
    {
        /**
         * @brief Orders alternative Index of two variants.
         *
         * @param[in] _a  the left variant.
         * @param[in] _b  the right one.
         * @return their order.
         */
        template<std::size_t Index,
                 typename    Variant>
        static constexpr
        Category
        at(
            const Variant& _a,
            const Variant& _b
        )
        {
            return (variant_access::at<Index>(_a) <=>
                    variant_access::at<Index>(_b));
        }
    };

}  // internal

/**
 * @brief Orders two variants.
 *
 * @param[in] _a  the left variant.
 * @param[in] _b  the right one.
 * @return their order.
 */
template<typename... Types>
    requires (three_way_comparable<Types> && ...)
constexpr
common_comparison_category_t<compare_three_way_result_t<Types>...>
operator<=>(
    const variant<Types...>& _a,
    const variant<Types...>& _b
)
{
    // category
    //   type: the result's.
    typedef common_comparison_category_t<compare_three_way_result_t<Types>...>
        category;

    // the number of one without a value, plus 1, is 0
    if (_a.index() != _b.index())
    {
        return ((_a.index() + 1) <=> (_b.index() + 1));
    }

    if (_a.valueless_by_exception())
    {
        return strong_ordering::equal;
    }

    return internal::variant_switch<
        category,
        internal::variant_step_orders<category>,
        0,
        sizeof...(Types)>::call(_a.index(),
                                _a,
                                _b);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_VARIANT_THREE_WAY_HPP
