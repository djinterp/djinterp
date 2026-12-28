/*******************************************************************************
* djinterp [re_std]                                       optional_three_way.hpp
*
* operator<=> for optionals:
*   Two optionals, an optional and nullopt, an optional and a value; of the
* same type or of two that compare by <=>. An empty optional equals an empty
* one, and is less than any other and than any value.
*
* HOW TO USE
* ----------
*   Include this header for re_std::optional's operator<=>, part of re_std's
* <optional>; it needs C++20.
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
* path:      /inc/re_std/cpp/optional/optional_three_way.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.25
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_OPTIONAL_THREE_WAY_HPP
#define RE_STD_OPTIONAL_THREE_WAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// re_std
#include "../compare/compare_three_way_result.hpp"   // compare_three_way_result
#include "../compare/strong_ordering.hpp"            // strong_ordering
#include "../compare/three_way_comparable_with.hpp"  // the concept
#include "./nullopt.hpp"                             // nullopt_t
#include "./optional.hpp"                            // optional
#include "./optional_compares.hpp"                   // is_derived_optional


namespace re_std
{

/**
 * @brief Orders two optionals, an empty one before any other.
 *
 * @param[in] _a  the left one.
 * @param[in] _b  the right one.
 * @return the order of their values, or of whether they have one.
 */
template<typename                        Type,
         three_way_comparable_with<Type> Other>
constexpr
compare_three_way_result_t<Type, Other>
operator<=>(
    const optional<Type>&  _a,
    const optional<Other>& _b
)
{
    if ( (_a.has_value()) &&
         (_b.has_value()) )
    {
        return (*_a <=> *_b);
    }

    return (_a.has_value() <=> _b.has_value());
}

/**
 * @brief Orders an optional and nullopt.
 *
 * @param[in] _a  the optional.
 * @return equal where it is empty, else greater.
 */
template<typename Type>
constexpr
strong_ordering
operator<=>(
    const optional<Type>& _a,
    nullopt_t
) noexcept
{
    return (_a.has_value() <=> false);
}

/**
 * @brief Orders an optional and a value.
 *
 * @param[in] _a  the optional.
 * @param[in] _b  the value.
 * @return the order of the optional's value and _b; less where it is empty.
 */
template<typename Type,
         typename Other>
    requires (    (!internal::is_derived_optional<Other>::value)
               && three_way_comparable_with<Other, Type> )
constexpr
compare_three_way_result_t<Type, Other>
operator<=>(
    const optional<Type>& _a,
    const Other&          _b
)
{
    if (_a.has_value())
    {
        return (*_a <=> _b);
    }

    return strong_ordering::less;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_OPTIONAL_THREE_WAY_HPP
