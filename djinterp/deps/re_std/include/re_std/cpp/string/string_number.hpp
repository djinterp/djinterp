/*******************************************************************************
* re_std [string]                                              string_number.hpp
*
* What the numbers in strings share:
*   the report of a text that is no number, and the reading of what a number
* begins with: the spaces and the sign. string_to_integer.hpp and
* string_to_floating.hpp go on from there.
*
* HOW TO USE
* ----------
*   A header of re_std's <string> includes this one; a program has no need to.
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
* path:      /include/re_std/cpp/string/string_number.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT GOES WRONG
    ---------------
2.  WHAT A NUMBER BEGINS WITH
    -------------------------
*/

#ifndef RE_STD_STRING_NUMBER_HPP
#define RE_STD_STRING_NUMBER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_HAS_EXCEPTIONS
    // std
    #include <stdexcept>  // invalid_argument
#else
    // std
    #include <cstdlib>  // abort
#endif


namespace re_std
{


//==============================================================================
// 1.  WHAT GOES WRONG
//==============================================================================

namespace internal
{

    /**
     * @brief Reports a text that begins with no number.
     *
     * @warning With exceptions off it aborts the program.
     *
     * @param[in] _message  the function that was asked.
     * @throws std::invalid_argument.
     */
    inline
    void
    string_throw_invalid_argument(
        const char* _message
    )
    {
        #if RE_STD_HAS_EXCEPTIONS
            throw std::invalid_argument(_message);
        #else
            static_cast<void>(_message);
            std::abort();
        #endif
    }

}  // internal


//==============================================================================
// 2.  WHAT A NUMBER BEGINS WITH
//==============================================================================

namespace internal
{

    /**
     * @brief Tells whether a character is one of the spaces that may stand
     *        before a number: those of the C locale.
     *
     * @param[in] _character  the character.
     * @return true if it is.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP14
    bool
    string_is_space(
        CharT _character
    ) RE_STD_NOEXCEPT
    {
        return ( (_character == static_cast<CharT>(' '))   ||
                 (_character == static_cast<CharT>('\t'))  ||
                 (_character == static_cast<CharT>('\n'))  ||
                 (_character == static_cast<CharT>('\v'))  ||
                 (_character == static_cast<CharT>('\f'))  ||
                 (_character == static_cast<CharT>('\r')) );
    }

    /**
     * @brief Finds the digit a character is, up to base 36.
     *
     * @param[in] _character  the character.
     * @return the digit, or 36 for none.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP14
    int
    string_digit(
        CharT _character
    ) RE_STD_NOEXCEPT
    {
        if ( (_character >= static_cast<CharT>('0')) &&
             (_character <= static_cast<CharT>('9')) )
        {
            return static_cast<int>(_character - static_cast<CharT>('0'));
        }

        const char* const lower = "abcdefghijklmnopqrstuvwxyz";
        const char* const upper = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

        for (int i = 0; i < 26; ++i)
        {
            if ( (_character == static_cast<CharT>(lower[i])) ||
                 (_character == static_cast<CharT>(upper[i])) )
            {
                return 10 + i;
            }
        }

        return 36;
    }

    /**
     * @brief Goes past the spaces and the sign a number begins with.
     *
     * @param[in]  _at     the text.
     * @param[in]  _end    its end.
     * @param[out] _minus  whether the sign was a minus.
     * @return what follows.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP14
    const CharT*
    string_past_sign(
        const CharT* _at,
        const CharT* _end,
        bool&        _minus
    ) RE_STD_NOEXCEPT
    {
        while ( (_at != _end) &&
                (internal::string_is_space(*_at)) )
        {
            ++_at;
        }

        _minus = false;

        if (_at != _end)
        {
            _minus = (*_at == static_cast<CharT>('-'));

            if ( (_minus) ||
                 (*_at == static_cast<CharT>('+')) )
            {
                ++_at;
            }
        }

        return _at;
    }

}  // internal

}  // re_std


#endif  // RE_STD_STRING_NUMBER_HPP
