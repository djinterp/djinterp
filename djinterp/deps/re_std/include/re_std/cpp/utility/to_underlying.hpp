/*******************************************************************************
* re_std [utility]                                             to_underlying.hpp
*
* enum-to-underlying-type cast:
*   Yields the underlying integral value of an enumeration. Equivalent
* to static_cast<underlying_type<E>::type>(e), but spelled out so that
* the cast is unambiguous in generic code.
*
*   STANDARD STATUS:
*   Introduced in C++23 (P1682R3). re_std back-ports to C++11+ where the
* underlying_type intrinsic is available (gated on
* RE_STD_HAS_UNDERLYING_TYPE).
*
*   GATING:
*   When RE_STD_HAS_UNDERLYING_TYPE is 0 (no compiler intrinsic), the
* function is not defined at all. Callers should gate their use on
* the same macro - this matches the policy used by underlying_type
* itself.
*
* HOW TO USE
* ----------
*   Include this header for re_std::to_underlying, part of re_std's <utility>;
* it needs C++11 or later.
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
* path:      /include/re_std/cpp/utility/to_underlying.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_UTILITY_TO_UNDERLYING_HPP
#define RE_STD_UTILITY_TO_UNDERLYING_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/underlying_type.hpp"  // underlying_type,
                                               // RE_STD_HAS_UNDERLYING_TYPE

#if RE_STD_HAS_UNDERLYING_TYPE


namespace re_std
{

// =============================================================================
// TO_UNDERLYING
// =============================================================================

/**
 * @brief Converts an enumeration value to its underlying integer type.
 *
 * @param[in] _e  the value.
 * @return static_cast<underlying_type_t<Enum>>(_e).
 */
template<typename Enum>
RE_STD_CONSTEXPR
typename underlying_type<Enum>::type
to_underlying(
    Enum _e
) noexcept
{
    return static_cast<typename underlying_type<Enum>::type>(_e);
}

}  // re_std

#endif  // RE_STD_HAS_UNDERLYING_TYPE

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_UTILITY_TO_UNDERLYING_HPP
