/*******************************************************************************
* re_std [cstddef]                                                to_integer.hpp
*
* the to_integer function template:
*   The single documented exit from byte back to the integers:
*
*       re_std::byte b = re_std::byte{0x2A};
*       int n = re_std::to_integer<int>(b);      // 42
*
*   The integer type is explicit and never deduced, which is the whole
* point - widening or narrowing a raw byte is a decision the caller
* states rather than something that happens on the way to an overload.
*
*   THE CONSTRAINT IS SFINAE, NOT static_assert:
*   [cstddef.syn] constrains the template to integer types. Expressing
* that as enable_if (rather than a static_assert in the body) keeps
* to_integer<some_class>(b) a SUBSTITUTION FAILURE, so it drops out of
* overload resolution quietly and other candidates get their chance. A
* static_assert would be a hard error at the point of instantiation and
* would poison any surrounding detection idiom.
*
*   C++11 FLOOR: follows byte.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <cstddef> at once: it
* includes each header of its folder, cstddef/.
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
* path:      /include/re_std/cpp/cstddef/to_integer.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_CSTDDEF_TO_INTEGER_HPP
#define RE_STD_CSTDDEF_TO_INTEGER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./byte.hpp"                      // byte
#include "../type_traits/enable_if.hpp"    // enable_if
#include "../type_traits/is_integral.hpp"  // is_integral


namespace re_std
{

    /**
     * @brief Returns the value of a byte as an integer type.
     *
     * @note    Takes part in overload resolution only when IntType is an
     *          integer type.
     *
     * @param[in] _b  the byte.
     * @return the byte's value as IntType.
     */
    template<typename IntType>
    RE_STD_CONSTEXPR
    typename enable_if<is_integral<IntType>::value, IntType>::type
    to_integer(
        byte _b
    ) RE_STD_NOEXCEPT
    {
        return static_cast<IntType>(_b);
    }

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CSTDDEF_TO_INTEGER_HPP
