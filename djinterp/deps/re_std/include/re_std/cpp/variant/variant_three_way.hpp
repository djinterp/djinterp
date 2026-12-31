/*******************************************************************************
* re_std [variant]                                         variant_three_way.hpp
*
* variant_three_way support header:
*   operator<=> for variant.
*
*   THE ORDERING IS INDEX-FIRST, THEN VALUE, and the valueless state sorts
* BELOW everything. Spelled out, because the order of the checks is the whole
* implementation:
*
*     both valueless          -> equal
*     only left valueless     -> less
*     only right valueless    -> greater
*     indices differ          -> compare the INDICES
*     indices equal           -> compare the held alternatives
*
*   The valueless checks must come first: a valueless variant's index is
* variant_npos, so comparing indices would make it sort ABOVE every real
* alternative rather than below.
*
*   COMPARING THE ALTERNATIVES NEEDS THE INDEX, NOT THE TYPE, which is why
* this dispatches on a linear index chain rather than through visit. With
* duplicate alternative types - variant<int, int> - knowing the type tells you
* nothing about which alternative to read from the right-hand operand.
*
*   STD IS C++20; re_std IS C++20 - hard ceiling, operator<=> is a core
* language feature.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <variant> at once: it
* includes each header of its folder, variant/.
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
* path:      /include/re_std/cpp/variant/variant_three_way.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_VARIANT_THREE_WAY_HPP
#define RE_STD_VARIANT_THREE_WAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // apply
#include "../compare/compare"              // compare
#include "./variant.hpp"                   // variant
#include "./variant_get.hpp"               // get


namespace re_std
{
namespace internal
{

    // variant_cmp_dispatch
    //   struct: orders the alternatives at Index, else steps to Index + 1.
    template<typename Category,
             size_t Index,
             size_t Size>
    struct variant_cmp_dispatch
    {
        /**
         * @brief Orders the alternatives at Index when _index is Index, else
         *        steps to Index + 1.
         *
         * @param[in] _a      the left variant.
         * @param[in] _b      the right variant.
         * @param[in] _index  the index both hold.
         * @return their <=> result as Category.
         */
        template<typename Variant>
        static
        Category apply(
            const Variant& _a,
            const Variant& _b,
            size_t         _index
        )
        {
            if (_index == Index)
            {
                return static_cast<Category>(
                    re_std::get<Index>(_a) <=> re_std::get<Index>(_b));
            }

            return variant_cmp_dispatch<Category, Index + 1, Size>::apply(
                _a, _b, _index);
        }
    };

    // variant_cmp_dispatch<Category, Size, Size>
    //   struct: the end of the dispatch: no index matched.
    template<typename Category,
             size_t Size>
    struct variant_cmp_dispatch<Category, Size, Size>
    {
        /**
         * @brief Ends the dispatch: never reached, valueless being handled
         *        first.
         *
         * @return equal, as Category.
         */
        template<typename Variant>
        static
        Category apply(
            const Variant&,
            const Variant&,
            size_t
        )
        {
            //   unreachable: valueless is handled before dispatch.
            return static_cast<Category>(strong_ordering::equal);
        }
    };

}  // internal

/**
 * @brief Orders two variants (C++20): by index first, a valueless one lowest,
 *        then by the alternatives.
 *
 * @param[in] _a  the left variant.
 * @param[in] _b  the right variant.
 * @return the ordering, in the alternatives' common comparison category.
 */
template<typename... Types>
RE_STD_CONSTEXPR
typename common_comparison_category<
typename compare_three_way_result<Types, Types>::type...>::type
operator<=>(
    const variant<Types...>& _a,
    const variant<Types...>& _b
)
{
    typedef typename common_comparison_category<
        typename compare_three_way_result<Types, Types>::type...>::type
        Category;

    //   valueless first - its index is variant_npos and would otherwise sort
    // above every real alternative.
    if (_a.valueless_by_exception() && _b.valueless_by_exception())
    {
        return static_cast<Category>(strong_ordering::equal);
    }

    if (_a.valueless_by_exception())
    {
        return static_cast<Category>(strong_ordering::less);
    }

    if (_b.valueless_by_exception())
    {
        return static_cast<Category>(strong_ordering::greater);
    }

    if (_a.index() != _b.index())
    {
        return static_cast<Category>(_a.index() <=> _b.index());
    }

    return internal::variant_cmp_dispatch<
        Category, 0, sizeof...(Types)>::apply(_a, _b, _a.index());
}

}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_VARIANT_THREE_WAY_HPP
