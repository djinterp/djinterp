/*******************************************************************************
* djinterp [re_std]                                   optional_greater_equal.hpp
*
* operator>= for optionals:
*   Two optionals, an optional and nullopt, an optional and a value; of the
* same type or of two that compare. An empty optional equals an empty one, and
* is less than any other and than any value.
*   From C++20 on, nullopt's is made of == and <=> by the language.
*
* HOW TO USE
* ----------
*   Include this header for re_std::optional's operator>=, part of re_std's
* <optional>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/optional/optional_greater_equal.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.25
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_OPTIONAL_GREATER_EQUAL_HPP
#define RE_STD_OPTIONAL_GREATER_EQUAL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // conjunction, enable_if
#include "../utility/as_bool.hpp"          // as_bool
#include "./nullopt.hpp"                   // nullopt_t
#include "./optional.hpp"                  // optional
#include "./optional_compares.hpp"         // optional_is_greater_or_equal


namespace re_std
{

/**
 * @brief Says whether an optional is greater than or equal to another.
 *
 * @param[in] _a  the left one.
 * @param[in] _b  the right one.
 * @return true if _b is empty, or their values are.
 */
template<typename Type,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<
    internal::optional_is_greater_or_equal<Type, Other>::value,
    bool>::type
operator>=(
    const optional<Type>&  _a,
    const optional<Other>& _b
)
{
    return ( _b.has_value()
             ? ( _a.has_value()
                 ? internal::as_bool(*_a >= *_b)
                 : false )
             : true );
}

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER
/**
 * @brief Says whether an optional is greater than or equal to nullopt.
 *
 * @return true, whatever the optional is.
 */
template<typename Type>
RE_STD_CONSTEXPR
bool
operator>=(
    const optional<Type>&,
    nullopt_t
) RE_STD_NOEXCEPT
{
    return true;
}

/**
 * @brief Says whether nullopt is greater than or equal to an optional.
 *
 * @param[in] _b  the optional.
 * @return true if it is empty.
 */
template<typename Type>
RE_STD_CONSTEXPR
bool
operator>=(
    nullopt_t,
    const optional<Type>& _b
) RE_STD_NOEXCEPT
{
    return (!_b.has_value());
}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Says whether an optional is greater than or equal to a value.
 *
 * @param[in] _a  the optional.
 * @param[in] _b  the value.
 * @return what its own value says; false where it is empty.
 */
template<typename Type,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<
    conjunction<negation<internal::is_optional<Other> >,
                internal::optional_is_greater_or_equal<Type, Other> >::value,
    bool>::type
operator>=(
    const optional<Type>& _a,
    const Other&          _b
)
{
    return ( _a.has_value()
             ? internal::as_bool(*_a >= _b)
             : false );
}

/**
 * @brief Says whether a value is greater than or equal to an optional.
 *
 * @param[in] _a  the value.
 * @param[in] _b  the optional.
 * @return what the optional's value says; true where it is empty.
 */
template<typename Other,
         typename Type>
RE_STD_CONSTEXPR
typename enable_if<
    conjunction<negation<internal::is_optional<Other> >,
                internal::optional_is_greater_or_equal<Other, Type> >::value,
    bool>::type
operator>=(
    const Other&          _a,
    const optional<Type>& _b
)
{
    return ( _b.has_value()
             ? internal::as_bool(_a >= *_b)
             : true );
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_OPTIONAL_GREATER_EQUAL_HPP
