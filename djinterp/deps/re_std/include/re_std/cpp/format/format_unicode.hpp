/*******************************************************************************
* re_std [format]                                             format_unicode.hpp
*
* The columns a text takes:
*   <format> fills a field to a width in columns, and cuts a string to a
* precision in them. A column is not a character of the program's: an accented
* letter may be two code points and an emoji seven, and a Chinese character is
* two columns wide. This header parts a text into extended grapheme clusters,
* what a reader takes for characters, by the rules of UAX #29 as Unicode 18.0
* has them, and counts 2 columns for one whose first code point is wide and 1
* for any other, as the standard has it ([format.string.std]).
*
*   A TEXT IS TAKEN TO BE UTF-8, UTF-16 OR UTF-32, by the size of its
* characters. char is, where the compiler writes its literals in UTF-8, which
* GCC and Clang do and MSVC does with /utf-8; elsewhere a character of char is a
* column. What is not well-formed is a column for each part that Unicode would
* replace by U+FFFD.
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
* path:      /include/re_std/cpp/format/format_unicode.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHETHER A TEXT IS UNICODE
    -------------------------
2.  ONE CODE POINT
    --------------
3.  WHAT A CHARACTER IS
    -------------------
4.  COLUMNS
    -------
*/

#ifndef RE_STD_FORMAT_UNICODE_HPP
#define RE_STD_FORMAT_UNICODE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_characters.hpp"  // format_characters
#include "../cstdint/cstdint.hpp"   // uint_least16_t, uint_least32_t
#include "../type_traits/conditional.hpp"        // conditional
#include "../type_traits/integral_constant.hpp"  // integral_constant

// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  WHETHER A TEXT IS UNICODE
//==============================================================================

namespace internal
{

    // format_is_unicode
    //   trait: whether a text of CharT is UTF-8, UTF-16 or UTF-32: true.
    template<typename CharT>
    struct format_is_unicode
    {
        // value
        //   constant: true.
        static constexpr bool value = true;
    };

    // format_is_unicode<char>
    //   trait: whether the compiler writes a literal of char in UTF-8, by which
    // <format> takes every text of char to be.
    template<>
    struct format_is_unicode<char>
    {
        // value
        //   constant: whether it does. MSVC names its character set, and would
        // warn of the literal in any other than UTF-8.
#if ( defined(_MSC_VER) && !defined(__clang__) )
    #ifdef _MSVC_EXECUTION_CHARACTER_SET
        static constexpr bool value = (_MSVC_EXECUTION_CHARACTER_SET == 65001);
    #else
        static constexpr bool value = false;
    #endif
#else
        static constexpr bool value = (sizeof("\u00A7") == 3);
#endif
    };

}  // internal


//==============================================================================
// 2.  ONE CODE POINT
//==============================================================================

namespace internal
{

    // format_point
    //   struct: a code point read from a text, or code units that are none.
    struct format_point
    {
        uint_least32_t code;   // the code point; U+FFFD where there is none
        int            units;  // how many code units it is
        bool           valid;  // whether it is one
    };

    /**
     * @brief Reads the code point a text of UTF-8 begins with.
     *
     * @param[in] _at   the text.
     * @param[in] _end  its end; not _at.
     * @return it; or how many units begin one that does not go on.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP14
    format_point
    format_decode(
        const CharT* _at,
        const CharT* _end,
        integral_constant<int, 1>
    ) noexcept
    {
        const uint_least32_t first = static_cast<unsigned char>(*_at);

        if (first < 0x80u)
        {
            return format_point{first, 1, true};
        }

        // how many units follow, and what the first of them may be
        int            more  = 0;
        uint_least32_t least = 0x80u;
        uint_least32_t most  = 0xBFu;
        uint_least32_t code  = 0u;

        if ( (first >= 0xC2u) &&
             (first <= 0xDFu) )
        {
            more = 1;
            code = first & 0x1Fu;
        }
        else if ( (first & 0xF0u) == 0xE0u )
        {
            more  = 2;
            code  = first & 0x0Fu;
            least = (first == 0xE0u) ? 0xA0u : 0x80u;
            most  = (first == 0xEDu) ? 0x9Fu : 0xBFu;
        }
        else if ( (first >= 0xF0u) &&
                  (first <= 0xF4u) )
        {
            more  = 3;
            code  = first & 0x07u;
            least = (first == 0xF0u) ? 0x90u : 0x80u;
            most  = (first == 0xF4u) ? 0x8Fu : 0xBFu;
        }
        else
        {
            return format_point{0xFFFDu, 1, false};
        }

        for (int units = 1; units <= more; ++units)
        {
            if (_at + units == _end)
            {
                return format_point{0xFFFDu, units, false};
            }

            const uint_least32_t next = static_cast<unsigned char>(_at[units]);

            if ( (next < least) ||
                 (next > most) )
            {
                return format_point{0xFFFDu, units, false};
            }

            code  = (code << 6) | (next & 0x3Fu);
            least = 0x80u;
            most  = 0xBFu;
        }

        return format_point{code, more + 1, true};
    }

    /**
     * @brief Reads the code point a text of UTF-16 begins with.
     *
     * @param[in] _at   the text.
     * @param[in] _end  its end; not _at.
     * @return it; or a surrogate that stands alone.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP14
    format_point
    format_decode(
        const CharT* _at,
        const CharT* _end,
        integral_constant<int, 2>
    ) noexcept
    {
        const uint_least32_t first = static_cast<uint_least16_t>(*_at);

        if ( (first < 0xD800u) ||
             (first > 0xDFFFu) )
        {
            return format_point{first, 1, true};
        }

        if ( (first < 0xDC00u) &&
             (_end - _at > 1) )
        {
            const uint_least32_t second = static_cast<uint_least16_t>(_at[1]);

            if ( (second >= 0xDC00u) &&
                 (second <= 0xDFFFu) )
            {
                return format_point{0x10000u + ((first - 0xD800u) << 10) +
                                        (second - 0xDC00u),
                                    2,
                                    true};
            }
        }

        return format_point{0xFFFDu, 1, false};
    }

    /**
     * @brief Reads the code point a text of UTF-32 begins with.
     *
     * @param[in] _at  the text.
     * @return it; or a number that is none.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP14
    format_point
    format_decode(
        const CharT* _at,
        const CharT*,
        integral_constant<int, 4>
    ) noexcept
    {
        const uint_least32_t code = static_cast<uint_least32_t>(*_at);

        if ( (code > 0x10FFFFu) ||
             ( (code >= 0xD800u) &&
               (code <= 0xDFFFu) ) )
        {
            return format_point{0xFFFDu, 1, false};
        }

        return format_point{code, 1, true};
    }

    /**
     * @brief Gives a code unit as a number.
     *
     * @param[in] _unit  the unit.
     * @return it, not less than 0.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP14
    uint_least32_t
    format_unit(
        CharT _unit
    ) noexcept
    {
        typedef typename conditional
        <
            sizeof(CharT) == 1,
            unsigned char,
            typename conditional
            <
                sizeof(CharT) == 2,
                uint_least16_t,
                uint_least32_t
            >::type
        >::type number;

        return static_cast<uint_least32_t>(static_cast<number>(_unit));
    }

    /**
     * @brief Reads a character of a text that is not Unicode: any code unit.
     *
     * @param[in] _at  the text.
     * @return it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP14
    format_point
    format_decode(
        const CharT* _at,
        const CharT*,
        integral_constant<int, 0>
    ) noexcept
    {
        return format_point{internal::format_unit(*_at), 1, true};
    }

    /**
     * @brief Reads the character a text begins with, by the size of its code
     *        units.
     *
     * @param[in] _at   the text.
     * @param[in] _end  its end; not _at.
     * @return it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP14
    format_point
    format_decode(
        const CharT* _at,
        const CharT* _end
    ) noexcept
    {
        return internal::format_decode(
            _at,
            _end,
            integral_constant<int, format_is_unicode<CharT>::value
                                       ? static_cast<int>(sizeof(CharT))
                                       : 0>());
    }

}  // internal


//==============================================================================
// 3.  WHAT A CHARACTER IS
//==============================================================================

namespace internal
{

    // format_class
    //   enum: a character's Grapheme_Cluster_Break, as format_characters
    // numbers it, with the Hangul syllables that end in no consonant and those
    // that do.
    enum format_class
    {
        format_class_other = 0,
        format_class_cr,
        format_class_lf,
        format_class_control,
        format_class_extend,
        format_class_joiner,
        format_class_region,
        format_class_prepend,
        format_class_spacing,
        format_class_hangul_l,
        format_class_hangul_v,
        format_class_hangul_t,
        format_class_hangul_lv,
        format_class_hangul_lvt
    };

    /**
     * @brief Finds a character's entry in format_characters.
     *
     * @param[in] _code  the code point.
     * @return the entry.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    uint_least32_t
    format_character(
        uint_least32_t _code
    ) noexcept
    {
        int least = 0;
        int most  = format_character_count - 1;

        // the last entry whose first character is not after it
        while (least < most)
        {
            const int middle = (least + most + 1) / 2;

            if ((format_characters[middle] & 0x1FFFFFu) <= _code)
            {
                least = middle;
            }
            else
            {
                most = middle - 1;
            }
        }

        return format_characters[least];
    }

    /**
     * @brief Tells what class a character is of.
     *
     * @param[in] _entry  its entry.
     * @param[in] _code   the code point.
     * @return the class.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    format_class
    format_class_of(
        uint_least32_t _entry,
        uint_least32_t _code
    ) noexcept
    {
        const format_class found =
            static_cast<format_class>((_entry >> 21) & 15u);

        // a syllable block for each pair of the 28 that share a beginning
        if ( (found == format_class_hangul_lv) &&
             (((_code - 0xAC00u) % 28u) != 0u) )
        {
            return format_class_hangul_lvt;
        }

        return found;
    }

    /**
     * @brief Tells whether a character is Extended_Pictographic.
     *
     * @param[in] _entry  its entry.
     * @return true if it is.
     */
    constexpr
    bool
    format_is_pictograph(
        uint_least32_t _entry
    ) noexcept
    {
        return ((_entry >> 25) & 1u) != 0u;
    }

    /**
     * @brief Gives a character's Indic_Conjunct_Break.
     *
     * @param[in] _entry  its entry.
     * @return 1 for a consonant, 2 for what links two, 3 for what may stand
     *         between, 0 for any other.
     */
    constexpr
    int
    format_conjunct(
        uint_least32_t _entry
    ) noexcept
    {
        return static_cast<int>((_entry >> 26) & 3u);
    }

    /**
     * @brief Counts the columns a character takes.
     *
     * @param[in] _entry  its entry.
     * @return 2 for a wide one, 1 for any other.
     */
    constexpr
    int
    format_columns(
        uint_least32_t _entry
    ) noexcept
    {
        return 1 + static_cast<int>((_entry >> 28) & 1u);
    }

    /**
     * @brief Tells whether an escaped text spells a character by its number,
     *        whatever stands before it.
     *
     * @param[in] _entry  its entry.
     * @return true for a separator but the space, a control character and one
     *         that is not assigned.
     */
    constexpr
    bool
    format_is_hidden(
        uint_least32_t _entry
    ) noexcept
    {
        return ((_entry >> 29) & 1u) != 0u;
    }

    /**
     * @brief Tells whether a character is Grapheme_Extend: it goes with the one
     *        before it.
     *
     * @param[in] _entry  its entry.
     * @return true if it is.
     */
    constexpr
    bool
    format_is_extending(
        uint_least32_t _entry
    ) noexcept
    {
        return ((_entry >> 30) & 1u) != 0u;
    }

}  // internal


//==============================================================================
// 4.  COLUMNS
//==============================================================================

namespace internal
{

    /**
     * @brief Goes past an extended grapheme cluster, what a reader takes for
     *        one character, by the rules of UAX #29.
     *
     * @param[in,out] _at   where it begins; and then its end.
     * @param[in]     _end  the end of the text; not _at.
     * @return the columns it takes: those of its first character.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP14
    int
    format_past_cluster(
        const CharT*& _at,
        const CharT*  _end
    ) noexcept
    {
        const format_point first = internal::format_decode(_at, _end);
        uint_least32_t     entry = internal::format_character(first.code);
        format_class       last  = internal::format_class_of(entry, first.code);
        const int          width = internal::format_columns(entry);

        // flags: a sign of a region that may take another
        bool region = (last == format_class_region);

        // emoji: a pictograph, and then a joiner after it, which takes another
        bool pictograph = internal::format_is_pictograph(entry);
        bool joined     = false;

        // conjuncts: a sign that links the consonant after it
        bool linked = (internal::format_conjunct(entry) == 2);

        _at += first.units;

        while (_at != _end)
        {
            const format_point next     = internal::format_decode(_at, _end);
            entry                       = internal::format_character(next.code);
            const format_class now      = internal::format_class_of(entry,
                                                                    next.code);
            const int          conjunct = internal::format_conjunct(entry);
            bool               goes_on  = false;

            if ( (last == format_class_cr)  ||
                 (last == format_class_lf)  ||
                 (last == format_class_control) )
            {
                goes_on = ( (last == format_class_cr) &&
                            (now == format_class_lf) );
            }
            else if ( (now == format_class_cr)  ||
                      (now == format_class_lf)  ||
                      (now == format_class_control) )
            {
                goes_on = false;
            }
            else if ( (now == format_class_extend)   ||
                      (now == format_class_joiner)   ||
                      (now == format_class_spacing)  ||
                      (last == format_class_prepend) )
            {
                goes_on = true;
            }
            else if (last == format_class_hangul_l)
            {
                goes_on = ( (now == format_class_hangul_l)   ||
                            (now == format_class_hangul_v)   ||
                            (now == format_class_hangul_lv)  ||
                            (now == format_class_hangul_lvt) );
            }
            else if ( (last == format_class_hangul_lv) ||
                      (last == format_class_hangul_v) )
            {
                goes_on = ( (now == format_class_hangul_v) ||
                            (now == format_class_hangul_t) );
            }
            else if ( (last == format_class_hangul_lvt) ||
                      (last == format_class_hangul_t) )
            {
                goes_on = (now == format_class_hangul_t);
            }

            goes_on = ( (goes_on)                                     ||
                        ( (region) && (now == format_class_region) )  ||
                        ( (linked) && (conjunct == 1) )               ||
                        ( (joined) &&
                          (internal::format_is_pictograph(entry)) ) );

            if (!goes_on)
            {
                break;
            }

            region     = ( (!region) &&
                           (now == format_class_region) );
            joined     = ( (pictograph) &&
                           (now == format_class_joiner) );
            pictograph = ( (internal::format_is_pictograph(entry)) ||
                           ( (pictograph) &&
                             (now == format_class_extend) ) );
            linked     = ( (conjunct == 2) ||
                           ( (linked) && (conjunct == 3) ) );
            last       = now;
            _at       += next.units;
        }

        return width;
    }

    /**
     * @brief Counts the columns a text takes, as far as they may be.
     *
     * @param[in]  _text  the text.
     * @param[in]  _end   its end.
     * @param[in]  _most  the most columns.
     * @param[out] _stop  the end of the part of it that takes no more.
     * @return the columns that part takes.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP14
    std::size_t
    format_text_columns(
        const CharT*  _text,
        const CharT*  _end,
        std::size_t   _most,
        const CharT*& _stop
    ) noexcept
    {
        std::size_t columns = 0;

        if (!format_is_unicode<CharT>::value)
        {
            columns = static_cast<std::size_t>(_end - _text);
            columns = (columns < _most) ? columns : _most;
            _stop   = _text + columns;

            return columns;
        }

        while (_text != _end)
        {
            const CharT* next  = _text + 1;
            int          width = 1;

            // a character of ASCII goes with nothing but what extends it, which
            // none of ASCII does
            if ( ((static_cast<uint_least32_t>(*_text) - 0x20u) > 0x5Eu) ||
                 ( (next != _end) &&
                   (static_cast<uint_least32_t>(*next) > 0x7Fu) ) )
            {
                next  = _text;
                width = internal::format_past_cluster(next, _end);
            }

            if (columns + static_cast<std::size_t>(width) > _most)
            {
                break;
            }

            columns += static_cast<std::size_t>(width);
            _text    = next;
        }

        _stop = _text;

        return columns;
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_UNICODE_HPP
