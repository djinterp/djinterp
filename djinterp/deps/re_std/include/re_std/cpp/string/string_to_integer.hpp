/*******************************************************************************
* re_std [string]                                          string_to_integer.hpp
*
* Integers read from strings:
*   stoi, stol, stoul, stoll and stoull read the number that a string begins
* with, past any spaces, and say how much of the string it was. They throw where
* there is none, and where it does not fit.
*
*   THEY READ AS strtol DOES in the C locale, whatever the program's, and do not
* call it: errno stays as it is. Base 0 takes 0x as 16 and 0 as 8, and from
* C++26, which has C23's strtol, 0b as 2. A minus before a number for stoul
* turns it round, so that -1 is the largest.
*
*   CONSTEXPR FROM C++20, which std's are not.
*
* HOW TO USE
* ----------
*   Include this header for re_std::stoi, re_std::stol, re_std::stoul,
* re_std::stoll and re_std::stoull, part of re_std's <string>.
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
* path:      /include/re_std/cpp/string/string_to_integer.hpp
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

#ifndef RE_STD_STRING_TO_INTEGER_HPP
#define RE_STD_STRING_TO_INTEGER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./string_number.hpp"    // string_past_sign, string_digit
#include "./string_typedefs.hpp"  // string, wstring
#include "../charconv/charconv_internal.hpp"     // charconv_wide
#include "../string_view/basic_string_view.hpp"  // sv_throw_out_of_range

// std
#include <climits>  // CHAR_BIT
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: READING A NUMBER
//==============================================================================

namespace internal
{

    /**
     * @brief Reads the integer a text begins with, as strtol does.
     *
     * @param[in]  _text   the text.
     * @param[in]  _count  how many characters it has.
     * @param[out] _used   where to say how many were read; or null.
     * @param[in]  _base   the base, 2 to 36, or 0 to go by what the number
     *                     begins with.
     * @param[in]  _name   the function that was asked.
     * @return the number.
     * @throws re_std::invalid_argument if the text begins with no number.
     * @throws re_std::out_of_range if it does not fit.
     */
    template<typename Integer,
             typename CharT>
    RE_STD_CONSTEXPR_CPP20
    Integer
    string_to_integer(
        const CharT* _text,
        std::size_t  _count,
        std::size_t* _used,
        int          _base,
        const char*  _name
    )
    {
        const CharT* const end   = _text + _count;
        bool               minus = false;
        const CharT*       at    = internal::string_past_sign(_text,
                                                              end,
                                                              minus);

        // 0x, which is part of the number only if a digit follows it
        if ( ( (_base == 0) || (_base == 16) )       &&
             (end - at > 2)                          &&
             (at[0] == static_cast<CharT>('0'))      &&
             ( (at[1] == static_cast<CharT>('x')) ||
               (at[1] == static_cast<CharT>('X')) )  &&
             (internal::string_digit(at[2]) < 16) )
        {
            at    += 2;
            _base  = 16;
        }
        #if RE_STD_LANG_IS_CPP26_OR_HIGHER
            // 0b, which C23 adds, and C++26 with it
            else if ( ( (_base == 0) || (_base == 2) )        &&
                      (end - at > 2)                          &&
                      (at[0] == static_cast<CharT>('0'))      &&
                      ( (at[1] == static_cast<CharT>('b')) ||
                        (at[1] == static_cast<CharT>('B')) )  &&
                      (internal::string_digit(at[2]) < 2) )
            {
                at    += 2;
                _base  = 2;
            }
        #endif
        else if (_base == 0)
        {
            _base = ( (at != end) &&
                      (at[0] == static_cast<CharT>('0')) ) ? 8 : 10;
        }

        if ( (_base < 2)   ||
             (_base > 36)  ||
             (at == end)   ||
             (internal::string_digit(*at) >= _base) )
        {
            internal::string_throw_invalid_argument(_name);
        }

        // a type without a sign takes one, and turns the number round, as
        // strtoul does
        const bool          is_signed = (static_cast<Integer>(-1) <
                                         static_cast<Integer>(1));
        const int           bits      =
            static_cast<int>(sizeof(Integer) * CHAR_BIT) - (is_signed ? 1 : 0);
        const charconv_wide top       =
            static_cast<charconv_wide>(1u) << (bits - 1);
        const charconv_wide most      = ((top - 1u) + top) +
                                        ( ((is_signed) && (minus)) ? 1u : 0u);
        const charconv_wide base      = static_cast<charconv_wide>(_base);
        charconv_wide       value     = 0u;
        bool                too_far   = false;

        for (; at != end; ++at)
        {
            const int figure = internal::string_digit(*at);

            if (figure >= _base)
            {
                break;
            }

            const charconv_wide digit = static_cast<charconv_wide>(figure);

            if (value > ((most - digit) / base))
            {
                too_far = true;
            }
            else
            {
                value = (value * base) + digit;
            }
        }

        if (too_far)
        {
            internal::sv_throw_out_of_range(_name);
        }

        if (_used != RE_STD_NULLPTR)
        {
            *_used = static_cast<std::size_t>(at - _text);
        }

        if (!minus)
        {
            return static_cast<Integer>(value);
        }

        // the least number has no positive one: it is reached one step short
        if ( (is_signed) &&
             (value != 0u) )
        {
            return static_cast<Integer>(-static_cast<Integer>(value - 1u) - 1);
        }

        return static_cast<Integer>(static_cast<charconv_wide>(0u) - value);
    }

}  // internal


//==============================================================================
// 2.  THE FUNCTIONS
//==============================================================================

/**
 * @brief Reads the int a text begins with, after spaces.
 *
 * @param[in]  _text  the text.
 * @param[out] _used  where to say how many characters were read, spaces
 *                    included; or null.
 * @param[in]  _base  the base, 2 to 36, or 0: 16 after 0x, 8 after 0, and else
 *                    10.
 * @return the number.
 * @throws re_std::invalid_argument if the text begins with no number.
 * @throws re_std::out_of_range if the number is no int.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
int
stoi(
    const string& _text,
    std::size_t*  _used = RE_STD_NULLPTR,
    int           _base = 10
)
{
    return internal::string_to_integer<int>(_text.data(),
                                            _text.size(),
                                            _used,
                                            _base,
                                            "stoi");
}

/**
 * @brief Reads the int a text begins with, after spaces.
 *
 * @param[in]  _text  the text.
 * @param[out] _used  where to say how many characters were read, spaces
 *                    included; or null.
 * @param[in]  _base  the base, 2 to 36, or 0: 16 after 0x, 8 after 0, and else
 *                    10.
 * @return the number.
 * @throws re_std::invalid_argument if the text begins with no number.
 * @throws re_std::out_of_range if the number is no int.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
int
stoi(
    const wstring& _text,
    std::size_t*   _used = RE_STD_NULLPTR,
    int            _base = 10
)
{
    return internal::string_to_integer<int>(_text.data(),
                                            _text.size(),
                                            _used,
                                            _base,
                                            "stoi");
}

/**
 * @brief Reads the long a text begins with, after spaces.
 *
 * @param[in]  _text  the text.
 * @param[out] _used  where to say how many characters were read, spaces
 *                    included; or null.
 * @param[in]  _base  the base, 2 to 36, or 0: 16 after 0x, 8 after 0, and else
 *                    10.
 * @return the number.
 * @throws re_std::invalid_argument if the text begins with no number.
 * @throws re_std::out_of_range if the number is no long.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
long
stol(
    const string& _text,
    std::size_t*  _used = RE_STD_NULLPTR,
    int           _base = 10
)
{
    return internal::string_to_integer<long>(_text.data(),
                                             _text.size(),
                                             _used,
                                             _base,
                                             "stol");
}

/**
 * @brief Reads the long a text begins with, after spaces.
 *
 * @param[in]  _text  the text.
 * @param[out] _used  where to say how many characters were read, spaces
 *                    included; or null.
 * @param[in]  _base  the base, 2 to 36, or 0: 16 after 0x, 8 after 0, and else
 *                    10.
 * @return the number.
 * @throws re_std::invalid_argument if the text begins with no number.
 * @throws re_std::out_of_range if the number is no long.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
long
stol(
    const wstring& _text,
    std::size_t*   _used = RE_STD_NULLPTR,
    int            _base = 10
)
{
    return internal::string_to_integer<long>(_text.data(),
                                             _text.size(),
                                             _used,
                                             _base,
                                             "stol");
}

/**
 * @brief Reads the unsigned long a text begins with, after spaces.
 *
 * @param[in]  _text  the text.
 * @param[out] _used  where to say how many characters were read, spaces
 *                    included; or null.
 * @param[in]  _base  the base, 2 to 36, or 0: 16 after 0x, 8 after 0, and else
 *                    10.
 * @return the number.
 * @throws re_std::invalid_argument if the text begins with no number.
 * @throws re_std::out_of_range if the number is no unsigned long.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
unsigned long
stoul(
    const string& _text,
    std::size_t*  _used = RE_STD_NULLPTR,
    int           _base = 10
)
{
    return internal::string_to_integer<unsigned long>(_text.data(),
                                                      _text.size(),
                                                      _used,
                                                      _base,
                                                      "stoul");
}

/**
 * @brief Reads the unsigned long a text begins with, after spaces.
 *
 * @param[in]  _text  the text.
 * @param[out] _used  where to say how many characters were read, spaces
 *                    included; or null.
 * @param[in]  _base  the base, 2 to 36, or 0: 16 after 0x, 8 after 0, and else
 *                    10.
 * @return the number.
 * @throws re_std::invalid_argument if the text begins with no number.
 * @throws re_std::out_of_range if the number is no unsigned long.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
unsigned long
stoul(
    const wstring& _text,
    std::size_t*   _used = RE_STD_NULLPTR,
    int            _base = 10
)
{
    return internal::string_to_integer<unsigned long>(_text.data(),
                                                      _text.size(),
                                                      _used,
                                                      _base,
                                                      "stoul");
}

#if RE_STD_HAS_LONG_LONG
RE_STD_LONG_LONG_DIAG_PUSH

/**
 * @brief Reads the long long a text begins with, after spaces.
 *
 * @param[in]  _text  the text.
 * @param[out] _used  where to say how many characters were read, spaces
 *                    included; or null.
 * @param[in]  _base  the base, 2 to 36, or 0: 16 after 0x, 8 after 0, and else
 *                    10.
 * @return the number.
 * @throws re_std::invalid_argument if the text begins with no number.
 * @throws re_std::out_of_range if the number is no long long.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
long long
stoll(
    const string& _text,
    std::size_t*  _used = RE_STD_NULLPTR,
    int           _base = 10
)
{
    return internal::string_to_integer<long long>(_text.data(),
                                                  _text.size(),
                                                  _used,
                                                  _base,
                                                  "stoll");
}

/**
 * @brief Reads the long long a text begins with, after spaces.
 *
 * @param[in]  _text  the text.
 * @param[out] _used  where to say how many characters were read, spaces
 *                    included; or null.
 * @param[in]  _base  the base, 2 to 36, or 0: 16 after 0x, 8 after 0, and else
 *                    10.
 * @return the number.
 * @throws re_std::invalid_argument if the text begins with no number.
 * @throws re_std::out_of_range if the number is no long long.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
long long
stoll(
    const wstring& _text,
    std::size_t*   _used = RE_STD_NULLPTR,
    int            _base = 10
)
{
    return internal::string_to_integer<long long>(_text.data(),
                                                  _text.size(),
                                                  _used,
                                                  _base,
                                                  "stoll");
}

RE_STD_LONG_LONG_DIAG_POP
#endif  // RE_STD_HAS_LONG_LONG

#if RE_STD_HAS_LONG_LONG
RE_STD_LONG_LONG_DIAG_PUSH

/**
 * @brief Reads the unsigned long long a text begins with, after spaces.
 *
 * @param[in]  _text  the text.
 * @param[out] _used  where to say how many characters were read, spaces
 *                    included; or null.
 * @param[in]  _base  the base, 2 to 36, or 0: 16 after 0x, 8 after 0, and else
 *                    10.
 * @return the number.
 * @throws re_std::invalid_argument if the text begins with no number.
 * @throws re_std::out_of_range if the number is no unsigned long long.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
unsigned long long
stoull(
    const string& _text,
    std::size_t*  _used = RE_STD_NULLPTR,
    int           _base = 10
)
{
    return internal::string_to_integer<unsigned long long>(_text.data(),
                                                           _text.size(),
                                                           _used,
                                                           _base,
                                                           "stoull");
}

/**
 * @brief Reads the unsigned long long a text begins with, after spaces.
 *
 * @param[in]  _text  the text.
 * @param[out] _used  where to say how many characters were read, spaces
 *                    included; or null.
 * @param[in]  _base  the base, 2 to 36, or 0: 16 after 0x, 8 after 0, and else
 *                    10.
 * @return the number.
 * @throws re_std::invalid_argument if the text begins with no number.
 * @throws re_std::out_of_range if the number is no unsigned long long.
 */
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
unsigned long long
stoull(
    const wstring& _text,
    std::size_t*   _used = RE_STD_NULLPTR,
    int            _base = 10
)
{
    return internal::string_to_integer<unsigned long long>(_text.data(),
                                                           _text.size(),
                                                           _used,
                                                           _base,
                                                           "stoull");
}

RE_STD_LONG_LONG_DIAG_POP
#endif  // RE_STD_HAS_LONG_LONG

}  // re_std


#endif  // RE_STD_STRING_TO_INTEGER_HPP
