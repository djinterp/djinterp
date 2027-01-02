/*******************************************************************************
* re_std [string]                                                  to_string.hpp
*
* Numbers written as strings:
*   to_string writes an integer in decimal digits, and a floating-point number
* too.
*
*   A FLOATING-POINT NUMBER IS WRITTEN AS THE LEVEL'S STD WRITES IT: to C++23
* with six digits after the point, as printf's %f does, so that 0.5 is 0.500000
* and 1e-9 is 0.000000; from C++26, which changed this, as the shortest text
* that reads back as the same number: 0.5 and 1e-09. re_std's to_chars writes
* both, so neither takes the locale's decimal point.
*
*   CONSTEXPR FROM C++20, which std's are not before C++26, and then for
* integers alone.
*
* HOW TO USE
* ----------
*   Include this header for re_std::to_string, part of re_std's <string>.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/string/to_string.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: WRITING A NUMBER
    --------------------------
2.  TO_STRING
    ---------
*/

#ifndef RE_STD_STRING_TO_STRING_HPP
#define RE_STD_STRING_TO_STRING_HPP 1

// re_std
#include "../../config.hpp"                   // RE_STD_* configuration
#include "./string_typedefs.hpp"              // string
#include "../charconv/chars_format.hpp"       // chars_format
#include "../charconv/to_chars.hpp"           // to_chars
#include "../charconv/to_chars_floating.hpp"  // to_chars
#include "../charconv/to_chars_result.hpp"    // to_chars_result
#include "../limits/numeric_limits.hpp"       // numeric_limits

// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: WRITING A NUMBER
//==============================================================================

namespace internal
{

    /**
     * @brief Writes an integer in decimal digits.
     *
     * @param[in] _value  the number.
     * @return the text.
     */
    template<typename String,
             typename Integer>
    RE_STD_CONSTEXPR_CPP20
    String
    string_of_integer(
        Integer _value
    )
    {
        // three bits are less than a digit; a minus, and one more
        const std::size_t room = sizeof(Integer) * 3 + 2;
        char              text[room] = {};

        const to_chars_result written = re_std::to_chars(text + 0,
                                                         text + room,
                                                         _value);

        return String(text + 0,
                      written.ptr);
    }

    /**
     * @brief Writes a floating-point number, into room of a length.
     *
     * @param[out] _to     the room.
     * @param[in]  _end    its end.
     * @param[in]  _value  the number.
     * @return where it ends, and how it went.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP20
    to_chars_result
    string_write_floating(
        char* _to,
        char* _end,
        Float _value
    )
    {
        #if RE_STD_LANG_IS_CPP26_OR_HIGHER
            return re_std::to_chars(_to,
                                    _end,
                                    _value);
        #else
            return re_std::to_chars(_to,
                                    _end,
                                    _value,
                                    chars_format::fixed,
                                    6);
        #endif
    }

    /**
     * @brief Writes a floating-point number, as the language level's std does.
     *
     * @param[in] _value  the number.
     * @return the text.
     */
    template<typename String,
             typename Float>
    RE_STD_CONSTEXPR_CPP20
    String
    string_of_floating(
        Float _value
    )
    {
        // most numbers are short, and the longest has all the digits before its
        // point
        const std::size_t room       = 64;
        char              text[room] = {};
        to_chars_result   written    =
            internal::string_write_floating(text + 0,
                                            text + room,
                                            _value);

        if (written.ec == errc())
        {
            return String(text + 0,
                          written.ptr);
        }

        string longer;

        longer.resize(room +
                      static_cast<std::size_t>(
                          numeric_limits<Float>::max_exponent10));
        written = internal::string_write_floating(longer.data(),
                                                  longer.data() + longer.size(),
                                                  _value);

        return String(longer.data(),
                      written.ptr);
    }

}  // internal


//==============================================================================
// 2.  TO_STRING
//==============================================================================

/**
 * @brief Writes an int.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
string
to_string(
    int _value
)
{
    return internal::string_of_integer<string>(_value);
}

/**
 * @brief Writes an unsigned int.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
string
to_string(
    unsigned int _value
)
{
    return internal::string_of_integer<string>(_value);
}

/**
 * @brief Writes a long.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
string
to_string(
    long _value
)
{
    return internal::string_of_integer<string>(_value);
}

/**
 * @brief Writes an unsigned long.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
string
to_string(
    unsigned long _value
)
{
    return internal::string_of_integer<string>(_value);
}

#if RE_STD_HAS_LONG_LONG
RE_STD_LONG_LONG_DIAG_PUSH

/**
 * @brief Writes a long long.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
string
to_string(
    long long _value
)
{
    return internal::string_of_integer<string>(_value);
}

/**
 * @brief Writes an unsigned long long.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
string
to_string(
    unsigned long long _value
)
{
    return internal::string_of_integer<string>(_value);
}

RE_STD_LONG_LONG_DIAG_POP
#endif  // RE_STD_HAS_LONG_LONG

/**
 * @brief Writes a float.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
string
to_string(
    float _value
)
{
    return internal::string_of_floating<string>(_value);
}

/**
 * @brief Writes a double.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
string
to_string(
    double _value
)
{
    return internal::string_of_floating<string>(_value);
}

/**
 * @brief Writes a long double.
 *
 * @param[in] _value  the number.
 * @return its text.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
string
to_string(
    long double _value
)
{
    return internal::string_of_floating<string>(_value);
}

}  // re_std


#endif  // RE_STD_STRING_TO_STRING_HPP
