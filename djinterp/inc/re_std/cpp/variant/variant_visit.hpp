/*******************************************************************************
* djinterp [re_std]                                            variant_visit.hpp
*
* visit:
*   Calls a function with the alternatives that some variants hold: of one, of
* several, or of none. The function has to give the same type whatever they
* hold; visit<R> has the result become an R, or dropped where R is void.
*   Each alternative is given as its variant is: moved from where that is an
* rvalue. A class that derives from a variant is taken for the variant.
*   A variant without a value makes it throw bad_variant_access.
*
* HOW TO USE
* ----------
*   Include this header for re_std::visit, part of re_std's <variant>; it needs
* C++11 or later:
*
*     re_std::variant<int, re_std::string> v = "text";
*     re_std::visit(print_it(), v);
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
* path:      /inc/re_std/cpp/variant/variant_visit.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.20
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_VARIANT_VARIANT_VISIT_HPP
#define RE_STD_VARIANT_VARIANT_VISIT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../utility/declval.hpp"    // declval
#include "../utility/forward.hpp"    // forward
#include "./variant.hpp"             // variant
#include "./variant_visitation.hpp"  // visit_variants, as_variant


namespace re_std
{

/**
 * @brief Calls _visitor with what each of _variants holds.
 *
 * @param[in] _visitor   the visitor, forwarded.
 * @param[in] _variants  the variants, forwarded.
 * @return what it gives.
 */
template<typename    Visitor,
         typename... Variants>
RE_STD_CONSTEXPR_CPP14
typename internal::visited_result<Visitor, Variants...>::type
visit(
    Visitor&&     _visitor,
    Variants&&... _variants
)
{
    return internal::visit_variants<
        typename internal::visited_result<Visitor, Variants...>::type,
        false>(re_std::forward<Visitor>(_visitor),
               internal::as_variant(re_std::forward<Variants>(_variants))...);
}

/**
 * @brief Calls _visitor with what each of _variants holds, for a Result.
 *
 * @param[in] _visitor   the visitor, forwarded.
 * @param[in] _variants  the variants, forwarded.
 * @return what it gives, as a Result; nothing where that is void.
 */
template<typename    Result,
         typename    Visitor,
         typename... Variants,
         typename = void_t<decltype(internal::as_variant(
             re_std::declval<Variants>()))...> >
RE_STD_CONSTEXPR_CPP14
Result
visit(
    Visitor&&     _visitor,
    Variants&&... _variants
)
{
    return internal::visit_variants<Result, true>(
        re_std::forward<Visitor>(_visitor),
        internal::as_variant(re_std::forward<Variants>(_variants))...);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_VARIANT_VISIT_HPP
