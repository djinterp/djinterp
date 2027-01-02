/*******************************************************************************
* re_std [string]                                         string_to_floating.hpp
*
* Floating-point numbers read from strings:
*   stof, stod and stold read the number that a string begins with, past any
* spaces, and say how much of the string it was. They throw where there is none,
* and where it is too large or so small that only 0 is left.
*
*   THEY READ WHAT strtod READS, by re_std's from_chars: decimal numbers,
* hexadecimal ones after 0x, inf, infinity, nan and nan(...). The result is the
* nearest number there is. The decimal point is a point, where strtod takes the
* program's locale; errno stays as it is; and a number below the normal ones
* that is not 0 is returned, where std's functions throw if the C library calls
* it out of range, as glibc does.
*
*   CONSTEXPR FROM C++20, which std's are not.
*
* HOW TO USE
* ----------
*   Include this header for re_std::stof, re_std::stod and re_std::stold, part
* of re_std's <string>.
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
* path:      /include/re_std/cpp/string/string_to_floating.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: READING A NUMBER
    --------------------------
2.  THE FUNCTIONS
    -------------
*/

#ifndef RE_STD_STRING_TO_FLOATING_HPP
#define RE_STD_STRING_TO_FLOATING_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./string_number.hpp"    // string_past_sign, string_digit
#include "./string_typedefs.hpp"  // string, wstring
#include "../charconv/chars_format.hpp"           // chars_format
#include "../charconv/from_chars_floating.hpp"    // from_chars
#include "../charconv/from_chars_result.hpp"      // from_chars_result
#include "../string_view/basic_string_view.hpp"   // sv_throw_out_of_range

// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: READING A NUMBER
//==============================================================================

namespace internal
{

    /**
     * @brief Finds the character of char that a number may be written with,
     *        which another character is.
     *
     * @param[in] _character  the character.
     * @return it, or a null where it is none.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP14
    char
    string_narrow(
        CharT _character
    ) RE_STD_NOEXCEPT
    {
        const char* const known = "0123456789+-.()_"
                                  "abcdefghijklmnopqrstuvwxyz"
                                  "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

        for (int i = 0; known[i] != '\0'; ++i)
        {
            if (_character == static_cast<CharT>(known[i]))
            {
                return known[i];
            }
        }

        return '\0';
    }

    /**
     * @brief Reads the floating-point number a text of char begins with, past
     *        the spaces and the sign.
     *
     * @param[in]  _at     the text.
     * @param[in]  _end    its end.
     * @param[out] _value  the number.
     * @return where it ends, and how it went.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP20
    from_chars_result
    string_read_floating(
        const char* _at,
        const char* _end,
        Float&      _value
    )
    {
        // a sign of its own is from_chars's to read, and there has been one
        if ( (_at == _end) ||
             (*_at == '-') )
        {
            from_chars_result none = from_chars_result();

            none.ptr = _at;
            none.ec  = errc::invalid_argument;

            return none;
        }

        // strtod reads 0x, and from_chars is told of it
        if ( (_end - _at > 2)  &&
             (_at[0] == '0')   &&
             ( (_at[1] == 'x') || (_at[1] == 'X') ) )
        {
            const from_chars_result read =
                re_std::from_chars(_at + 2,
                                   _end,
                                   _value,
                                   chars_format::hex);

            if ( (_at[2] != '-')                      &&
                 (read.ec != errc::invalid_argument)  &&
                 (internal::string_digit(_at[(_at[2] == '.') ? 3 : 2]) < 16) )
            {
                return read;
            }
        }

        return re_std::from_chars(_at,
                                  _end,
                                  _value);
    }

    /**
     * @brief Reads the floating-point number a text begins with, as strtod
     *        does.
     *
     * @param[in]  _text   the text.
     * @param[in]  _count  how many characters it has.
     * @param[out] _used   where to say how many were read; or null.
     * @param[in]  _name   the function that was asked.
     * @return the number.
     * @throws re_std::invalid_argument if the text begins with no number.
     * @throws re_std::out_of_range if it is too large, or so small that it is
     *         0.
     */
    template<typename Float,
             typename CharT>
    RE_STD_CONSTEXPR_CPP20
    Float
    string_to_floating(
        const CharT* _text,
        std::size_t  _count,
        std::size_t* _used,
        const char*  _name
    )
    {
        const CharT* const end   = _text + _count;
        bool               minus = false;
        const CharT* const at    = internal::string_past_sign(_text,
                                                              end,
                                                              minus);
        Float              value = Float(0);
        string             plain;

        // the number in char, as far as there can be one
        for (const CharT* next = at; next != end; ++next)
        {
            const char character = internal::string_narrow(*next);

            if (character == '\0')
            {
                break;
            }

            plain.push_back(character);
        }

        const from_chars_result read = internal::string_read_floating(
            static_cast<const char*>(plain.data()),
            static_cast<const char*>(plain.data() + plain.size()),
            value);

        if (read.ec == errc::invalid_argument)
        {
            internal::string_throw_invalid_argument(_name);
        }

        if (read.ec == errc::result_out_of_range)
        {
            internal::sv_throw_out_of_range(_name);
        }

        if (_used != RE_STD_NULLPTR)
        {
            *_used = static_cast<std::size_t>(at - _text) +
                     static_cast<std::size_t>(read.ptr - plain.data());
        }

        return (minus) ? -value : value;
    }

}  // internal


//==============================================================================
// 2.  THE FUNCTIONS
//==============================================================================

/**
 * @brief Reads the float a text begins with, after spaces.
 *
 * @param[in]  _text  the text.
 * @param[out] _used  where to say how many characters were read, spaces
 *                    included; or null.
 * @return the number.
 * @throws re_std::invalid_argument if the text begins with no number.
 * @throws re_std::out_of_range if it is too large, or so small that it is 0.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
float
stof(
    const string& _text,
    std::size_t*  _used = RE_STD_NULLPTR
)
{
    return internal::string_to_floating<float>(_text.data(),
                                               _text.size(),
                                               _used,
                                               "stof");
}

/**
 * @brief Reads the float a text begins with, after spaces.
 *
 * @param[in]  _text  the text.
 * @param[out] _used  where to say how many characters were read, spaces
 *                    included; or null.
 * @return the number.
 * @throws re_std::invalid_argument if the text begins with no number.
 * @throws re_std::out_of_range if it is too large, or so small that it is 0.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
float
stof(
    const wstring& _text,
    std::size_t*   _used = RE_STD_NULLPTR
)
{
    return internal::string_to_floating<float>(_text.data(),
                                               _text.size(),
                                               _used,
                                               "stof");
}

/**
 * @brief Reads the double a text begins with, after spaces.
 *
 * @param[in]  _text  the text.
 * @param[out] _used  where to say how many characters were read, spaces
 *                    included; or null.
 * @return the number.
 * @throws re_std::invalid_argument if the text begins with no number.
 * @throws re_std::out_of_range if it is too large, or so small that it is 0.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
double
stod(
    const string& _text,
    std::size_t*  _used = RE_STD_NULLPTR
)
{
    return internal::string_to_floating<double>(_text.data(),
                                                _text.size(),
                                                _used,
                                                "stod");
}

/**
 * @brief Reads the double a text begins with, after spaces.
 *
 * @param[in]  _text  the text.
 * @param[out] _used  where to say how many characters were read, spaces
 *                    included; or null.
 * @return the number.
 * @throws re_std::invalid_argument if the text begins with no number.
 * @throws re_std::out_of_range if it is too large, or so small that it is 0.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
double
stod(
    const wstring& _text,
    std::size_t*   _used = RE_STD_NULLPTR
)
{
    return internal::string_to_floating<double>(_text.data(),
                                                _text.size(),
                                                _used,
                                                "stod");
}

/**
 * @brief Reads the long double a text begins with, after spaces.
 *
 * @param[in]  _text  the text.
 * @param[out] _used  where to say how many characters were read, spaces
 *                    included; or null.
 * @return the number.
 * @throws re_std::invalid_argument if the text begins with no number.
 * @throws re_std::out_of_range if it is too large, or so small that it is 0.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
long double
stold(
    const string& _text,
    std::size_t*  _used = RE_STD_NULLPTR
)
{
    return internal::string_to_floating<long double>(_text.data(),
                                                     _text.size(),
                                                     _used,
                                                     "stold");
}

/**
 * @brief Reads the long double a text begins with, after spaces.
 *
 * @param[in]  _text  the text.
 * @param[out] _used  where to say how many characters were read, spaces
 *                    included; or null.
 * @return the number.
 * @throws re_std::invalid_argument if the text begins with no number.
 * @throws re_std::out_of_range if it is too large, or so small that it is 0.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
long double
stold(
    const wstring& _text,
    std::size_t*   _used = RE_STD_NULLPTR
)
{
    return internal::string_to_floating<long double>(_text.data(),
                                                     _text.size(),
                                                     _used,
                                                     "stold");
}

}  // re_std


#endif  // RE_STD_STRING_TO_FLOATING_HPP
