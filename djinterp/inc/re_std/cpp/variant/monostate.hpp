/*******************************************************************************
* djinterp [re_std]                                                monostate.hpp
*
* monostate:
*   A type of one value, with nothing in it: the first alternative of a variant
* that is to be made of nothing where its other alternatives cannot be, or that
* is to be able to hold none of them.
*   Any two of them are equal.
*
* HOW TO USE
* ----------
*   Include this header for re_std::monostate, part of re_std's <variant>, and
* of <utility> as C++26 has it; it needs C++11 or later. Its hash is in
* monostate_hash.hpp.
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
* path:      /inc/re_std/cpp/variant/monostate.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.20
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_VARIANT_MONOSTATE_HPP
#define RE_STD_VARIANT_MONOSTATE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../compare/strong_ordering.hpp"  // strong_ordering
#endif


namespace re_std
{

// monostate
//   struct: the type of one value.
struct monostate
{};

/**
 * @brief Compares two of them by ==: they are equal.
 *
 * @return true.
 */
RE_STD_CONSTEXPR_INLINE
bool
operator==(
    monostate,
    monostate
) RE_STD_NOEXCEPT
{
    return true;
}

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Compares two of them by !=: they are equal.
 *
 * @return false.
 */
RE_STD_CONSTEXPR_INLINE
bool
operator!=(
    monostate,
    monostate
) RE_STD_NOEXCEPT
{
    return false;
}

/**
 * @brief Compares two of them by <: they are equal.
 *
 * @return false.
 */
RE_STD_CONSTEXPR_INLINE
bool
operator<(
    monostate,
    monostate
) RE_STD_NOEXCEPT
{
    return false;
}

/**
 * @brief Compares two of them by >: they are equal.
 *
 * @return false.
 */
RE_STD_CONSTEXPR_INLINE
bool
operator>(
    monostate,
    monostate
) RE_STD_NOEXCEPT
{
    return false;
}

/**
 * @brief Compares two of them by <=: they are equal.
 *
 * @return true.
 */
RE_STD_CONSTEXPR_INLINE
bool
operator<=(
    monostate,
    monostate
) RE_STD_NOEXCEPT
{
    return true;
}

/**
 * @brief Compares two of them by >=: they are equal.
 *
 * @return true.
 */
RE_STD_CONSTEXPR_INLINE
bool
operator>=(
    monostate,
    monostate
) RE_STD_NOEXCEPT
{
    return true;
}

#else

/**
 * @brief Orders two of them: they are equal.
 *
 * @return equal.
 */
constexpr
strong_ordering
operator<=>(
    monostate,
    monostate
) noexcept
{
    return strong_ordering::equal;
}

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_MONOSTATE_HPP
