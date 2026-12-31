/*******************************************************************************
* re_std [format]                                         format_punctuation.hpp
*
* How a locale writes a number, for the option L:
*   its point, what parts its figures into groups, how large they are, and its
* words for true and false. A call of format that is given a std::locale asks
* that; one that is given none asks the locale that is set, by C's localeconv,
* so that re_std needs no <locale> for it.
*
* HOW TO USE
* ----------
*   A header of re_std's <format> includes this one; a program has no need to.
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
* path:      /include/re_std/cpp/format/format_punctuation.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PUNCTUATION
    ---------------
2.  C'S LOCALE
    ----------
*/

#ifndef RE_STD_FORMAT_PUNCTUATION_HPP
#define RE_STD_FORMAT_PUNCTUATION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../string/basic_string.hpp"                 // basic_string
#include "../string/string_typedefs.hpp"             // string, wstring
#include "../type_traits/is_constant_evaluated.hpp"  // is_constant_evaluated

// std
#include <clocale>  // lconv, localeconv
#include <cstddef>  // size_t
#include <cstring>  // strlen
#include <cwchar>   // mbstate_t, mbrtowc


namespace re_std
{
namespace internal
{


//==============================================================================
// 1.  THE PUNCTUATION
//==============================================================================

    // format_punctuation
    //   struct: how a locale writes numbers and bool.
    template<typename CharT>
    struct format_punctuation
    {
        basic_string<CharT> point;      // what parts a fraction off
        basic_string<CharT> separator;  // what parts groups of figures
        string              grouping;   // their sizes, as lconv has them
        basic_string<CharT> truth;      // true, in words
        basic_string<CharT> falsehood;  // false, in words
    };

    // format_locale
    //   struct: a locale, whatever its type, and what asks it.
    template<typename CharT>
    struct format_locale
    {
        // asker
        //   type: the function that asks it.
        typedef void (*asker)(const void*,
                              format_punctuation<CharT>&);

        // time_writer
        //   type: the function that has it write a part of a time, a std::tm:
        // the one that a letter names, with a modifier or 0 before it.
        typedef void (*time_writer)(const void*,
                                    const void*,
                                    char,
                                    char,
                                    basic_string<CharT>&);

        const void* object;
        asker       ask;
        time_writer write_time;
    };


//==============================================================================
// 2.  C'S LOCALE
//==============================================================================

    /**
     * @brief Copies what C says of a locale.
     *
     * @param[in]  _words  it, in the characters of that locale.
     * @param[out] _taken  the copy.
     */
    inline
    void
    format_take_words(
        const char* _words,
        string&     _taken
    )
    {
        _taken = _words;

        return;
    }

    /**
     * @brief Makes wide what C says of a locale.
     *
     * @param[in]  _words  it, in the characters of that locale.
     * @param[out] _taken  it, in wide characters; as much as there is of it
     *                     before what is none.
     */
    inline
    void
    format_take_words(
        const char* _words,
        wstring&    _taken
    )
    {
        std::mbstate_t state = std::mbstate_t();
        std::size_t    left  = std::strlen(_words);

        while (left != 0)
        {
            wchar_t           taken = L'\0';
            const std::size_t count = std::mbrtowc(&taken,
                                                   _words,
                                                   left,
                                                   &state);

            // 0 is a null character, and the two greatest are no character
            if ( (count == 0) ||
                 (count > left) )
            {
                break;
            }

            _taken.push_back(taken);
            _words += count;
            left   -= count;
        }

        return;
    }

    /**
     * @brief Asks the locale that C's setlocale set, and std::locale::global
     *        with it.
     *
     * @note    C has no words for true and false; they stay empty, and are true
     *          and false.
     *
     * @param[out] _punctuation  what it says.
     */
    template<typename CharT>
    void
    format_ask_c(
        const void*,
        format_punctuation<CharT>& _punctuation
    )
    {
        const std::lconv* const said = std::localeconv();

        internal::format_take_words(said->decimal_point,
                                    _punctuation.point);
        internal::format_take_words(said->thousands_sep,
                                    _punctuation.separator);
        _punctuation.grouping = said->grouping;

        return;
    }

    /**
     * @brief Asks a locale.
     *
     * @param[in] _locale  the locale, or nullptr for the one that is set.
     * @return what it says; and in a constant expression what the locale "C"
     *         does.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    format_punctuation<CharT>
    format_ask(
        const format_locale<CharT>* _locale
    )
    {
        format_punctuation<CharT> punctuation;

        if (!re_std::is_constant_evaluated())
        {
            if (_locale == nullptr)
            {
                internal::format_ask_c(nullptr,
                                       punctuation);
            }
            else
            {
                _locale->ask(_locale->object,
                             punctuation);
            }
        }

        if (punctuation.point.empty())
        {
            punctuation.point.push_back(static_cast<CharT>('.'));
        }

        return punctuation;
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_PUNCTUATION_HPP
