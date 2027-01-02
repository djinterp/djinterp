/*******************************************************************************
* re_std [format]                                               format_write.hpp
*
* How <format>'s own types are written:
*   bool, characters, integers, floating-point numbers, strings and pointers, by
* the options that format_spec.hpp read. The figures are to_chars's; what is
* here is what stands around them: a sign, the zeros after a precision, a
* locale's separators, and the character that fills a field to its width.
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
* path:      /include/re_std/cpp/format/format_write.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FILLING
    -------
2.  WORDS
    -----
3.  A NUMBER, FROM ITS PARTS
    ------------------------
4.  INTEGERS
    --------
5.  BOOL, CHARACTERS, STRINGS AND POINTERS
    --------------------------------------
6.  FLOATING-POINT NUMBERS
    ----------------------
*/

#ifndef RE_STD_FORMAT_WRITE_HPP
#define RE_STD_FORMAT_WRITE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_error.hpp"        // format_throw
#include "./format_escape.hpp"       // format_escape
#include "./format_punctuation.hpp"  // format_punctuation, format_ask
#include "./format_sink.hpp"         // format_sink, format_string_sink
#include "./format_spec.hpp"         // format_spec
#include "./format_unicode.hpp"      // format_text_columns
#include "../charconv/to_chars.hpp"           // to_chars
#include "../charconv/to_chars_floating.hpp"  // to_chars
#include "../cmath/classification.hpp"        // isfinite, isnan, signbit
#include "../limits/numeric_limits.hpp"       // numeric_limits
#include "../string/basic_string.hpp"         // basic_string
#include "../string/string_typedefs.hpp"      // string
#include "../string_view/basic_string_view.hpp"  // basic_string_view
#include "../system_error/errc.hpp"           // errc

// std
#include <cstddef>  // size_t


namespace re_std
{
namespace internal
{


//==============================================================================
// 1.  FILLING
//==============================================================================

    /**
     * @brief Writes the character that fills.
     *
     * @param[in,out] _sink     where to write.
     * @param[in]     _spec     the options.
     * @param[in]     _columns  how often.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_fill(
        format_sink<CharT>&       _sink,
        const format_spec<CharT>& _spec,
        int                       _columns
    )
    {
        if (_spec.fill_size == 0)
        {
            for (; _columns > 0; --_columns)
            {
                _sink.put(static_cast<CharT>(' '));
            }

            return;
        }

        _sink.repeat(_spec.fill,
                     static_cast<std::size_t>(_spec.fill_size),
                     static_cast<std::size_t>(_columns));

        return;
    }

    /**
     * @brief Writes what fills a field before its text.
     *
     * @param[in,out] _sink     where to write.
     * @param[in]     _spec     the options.
     * @param[in]     _columns  how many the text takes.
     * @param[in]     _align    '<' or '>', where the text stands if no option
     *                          says so.
     * @return how often the character is to be written after it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    int
    format_fill_before(
        format_sink<CharT>&       _sink,
        const format_spec<CharT>& _spec,
        std::size_t               _columns,
        char                      _align
    )
    {
        if (static_cast<std::size_t>(_spec.width) <= _columns)
        {
            return 0;
        }

        const int  columns = _spec.width - static_cast<int>(_columns);
        const char align   = (_spec.align != 0) ? _spec.align : _align;
        const int  before  = (align == '<')
                                 ? 0
                                 : ((align == '^') ? (columns / 2) : columns);

        internal::format_fill(_sink,
                              _spec,
                              before);

        return columns - before;
    }


//==============================================================================
// 2.  WORDS
//==============================================================================

    /**
     * @brief Writes a text, cut to the precision and filled to the width.
     *
     * @param[in,out] _sink  where to write.
     * @param[in]     _spec  the options.
     * @param[in]     _text  the text.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_words(
        format_sink<CharT>&       _sink,
        const format_spec<CharT>& _spec,
        basic_string_view<CharT>  _text
    )
    {
        const CharT* const text = _text.data();
        const CharT*       end  = text + _text.size();

        if ( (_spec.width > 0) ||
             (_spec.precision >= 0) )
        {
            const std::size_t most =
                (_spec.precision >= 0)
                    ? static_cast<std::size_t>(_spec.precision)
                    : _text.size() * 2;
            const std::size_t columns =
                internal::format_text_columns(text,
                                              text + _text.size(),
                                              most,
                                              end);
            const int         after   = internal::format_fill_before(_sink,
                                                                     _spec,
                                                                     columns,
                                                                     '<');

            _sink.write(text,
                        static_cast<std::size_t>(end - text));
            internal::format_fill(_sink,
                                  _spec,
                                  after);

            return;
        }

        _sink.write(text,
                    _text.size());

        return;
    }

    /**
     * @brief Writes a text between quotes, for the type ?.
     *
     * @param[in,out] _sink   where to write.
     * @param[in]     _spec   the options.
     * @param[in]     _text   the text.
     * @param[in]     _quote  the quote.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_escaped(
        format_sink<CharT>&       _sink,
        const format_spec<CharT>& _spec,
        basic_string_view<CharT>  _text,
        char                      _quote
    )
    {
        const CharT* const end = _text.data() + _text.size();

        if ( (_spec.width <= 0) &&
             (_spec.precision < 0) )
        {
            internal::format_escape(_sink,
                                    _text.data(),
                                    end,
                                    static_cast<CharT>(_quote));

            return;
        }

        format_string_sink<CharT> escaped;

        internal::format_escape<CharT>(escaped,
                                       _text.data(),
                                       end,
                                       static_cast<CharT>(_quote));
        internal::format_write_words(_sink,
                                     _spec,
                                     escaped.view());

        return;
    }


//==============================================================================
// 3.  A NUMBER, FROM ITS PARTS
//==============================================================================

    // format_number
    //   struct: the parts of a number, in ASCII.
    struct format_number
    {
        const char* sign;           // the sign, and what says the base
        std::size_t sign_size;
        const char* whole;          // the figures before the point
        std::size_t whole_size;
        const char* fraction;       // those after it
        std::size_t fraction_size;
        std::size_t zeros;          // how many 0 are after those
        const char* exponent;       // the exponent, with its letter
        std::size_t exponent_size;
        bool        point;          // whether there is a point
        bool        finite;         // whether it is a number at all
    };

    /**
     * @brief Tells whether a locale parts off a number's last figures.
     *
     * @param[in] _grouping  the sizes of its groups, the last one first.
     * @param[in] _count     how many figures.
     * @return true if a separator is before them.
     */
    RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
    bool
    format_is_group(
        const string& _grouping,
        std::size_t   _count
    )
    {
        std::size_t groups = 0;

        for (std::size_t i = 0; i < _grouping.size();)
        {
            const int size = static_cast<signed char>(_grouping[i]);

            // CHAR_MAX, or no size: there are no more groups
            if ( (size <= 0) ||
                 (size == 127) )
            {
                return false;
            }

            groups += static_cast<std::size_t>(size);

            if (groups >= _count)
            {
                return groups == _count;
            }

            // the last size holds for all that follow
            if ((i + 1) < _grouping.size())
            {
                ++i;
            }
        }

        return false;
    }

    /**
     * @brief Makes the figures before the point as a locale has them.
     *
     * @param[in] _whole        the figures.
     * @param[in] _size         how many.
     * @param[in] _punctuation  what the locale says.
     * @return them, with separators.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    basic_string<CharT>
    format_group(
        const char*                      _whole,
        std::size_t                      _size,
        const format_punctuation<CharT>& _punctuation
    )
    {
        basic_string<CharT> grouped;

        for (std::size_t i = 0; i < _size; ++i)
        {
            if ( (i != 0) &&
                 (internal::format_is_group(_punctuation.grouping,
                                            _size - i)) )
            {
                grouped.append(_punctuation.separator);
            }

            grouped.push_back(static_cast<CharT>(_whole[i]));
        }

        return grouped;
    }

    /**
     * @brief Counts the columns of a text.
     *
     * @param[in] _text  the text.
     * @return how many there are.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    std::size_t
    format_columns_of(
        const basic_string<CharT>& _text
    )
    {
        const CharT* stop = nullptr;

        return internal::format_text_columns(_text.data(),
                                             _text.data() + _text.size(),
                                             _text.size() * 2,
                                             stop);
    }

    /**
     * @brief Writes a number, filled to the width.
     *
     * @param[in,out] _sink    where to write.
     * @param[in]     _spec    the options.
     * @param[in]     _number  its parts.
     * @param[in]     _locale  the locale, for L.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_number(
        format_sink<CharT>&         _sink,
        const format_spec<CharT>&   _spec,
        const format_number&        _number,
        const format_locale<CharT>* _locale
    )
    {
        const bool localized = ( (_spec.localized) &&
                                 (_number.finite) );
        const bool zero      = ( (_spec.zero)        &&
                                 (_spec.align == 0)  &&
                                 (_number.finite) );

        std::size_t         columns = _number.sign_size     +
                                      _number.fraction_size +
                                      _number.zeros         +
                                      _number.exponent_size;
        basic_string<CharT> whole;
        basic_string<CharT> point;

        if (localized)
        {
            const format_punctuation<CharT> punctuation =
                internal::format_ask(_locale);

            whole    = internal::format_group(_number.whole,
                                              _number.whole_size,
                                              punctuation);
            point    = punctuation.point;
            columns += internal::format_columns_of(whole);
            columns += _number.point ? internal::format_columns_of(point) : 0;
        }
        else
        {
            columns += _number.whole_size + (_number.point ? 1 : 0);
        }

        int after = 0;

        if (!zero)
        {
            after = internal::format_fill_before(_sink,
                                                 _spec,
                                                 columns,
                                                 '>');
        }

        _sink.write_ascii(_number.sign,
                          _number.sign_size);

        if (zero)
        {
            for (; columns < static_cast<std::size_t>(_spec.width); ++columns)
            {
                _sink.put(static_cast<CharT>('0'));
            }
        }

        if (localized)
        {
            _sink.write(whole.data(),
                        whole.size());
        }
        else
        {
            _sink.write_ascii(_number.whole,
                              _number.whole_size);
        }

        if (_number.point)
        {
            if (localized)
            {
                _sink.write(point.data(),
                            point.size());
            }
            else
            {
                _sink.put(static_cast<CharT>('.'));
            }
        }

        _sink.write_ascii(_number.fraction,
                          _number.fraction_size);

        for (std::size_t i = 0; i < _number.zeros; ++i)
        {
            _sink.put(static_cast<CharT>('0'));
        }

        _sink.write_ascii(_number.exponent,
                          _number.exponent_size);
        internal::format_fill(_sink,
                              _spec,
                              after);

        return;
    }

    /**
     * @brief Makes the letters of a text large.
     *
     * @param[in,out] _at   the text.
     * @param[in]     _end  its end.
     */
    RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
    void
    format_enlarge(
        char*       _at,
        const char* _end
    ) noexcept
    {
        for (; _at != _end; ++_at)
        {
            if ( (*_at >= 'a') &&
                 (*_at <= 'z') )
            {
                *_at = static_cast<char>(*_at - ('a' - 'A'));
            }
        }

        return;
    }

    /**
     * @brief Writes the sign that a number has.
     *
     * @param[out] _at           where to.
     * @param[in]  _sign         the option.
     * @param[in]  _is_negative  whether the number is less than 0.
     * @return 1 if there is one, else 0.
     */
    RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
    std::size_t
    format_put_sign(
        char* _at,
        char  _sign,
        bool  _is_negative
    ) noexcept
    {
        if (_is_negative)
        {
            *_at = '-';

            return 1;
        }

        if ( (_sign == '+') ||
             (_sign == ' ') )
        {
            *_at = _sign;

            return 1;
        }

        return 0;
    }


//==============================================================================
// 4.  INTEGERS
//==============================================================================

    /**
     * @brief Writes an integer.
     *
     * @param[in,out] _sink         where to write.
     * @param[in]     _spec         the options.
     * @param[in]     _value        the integer without its sign.
     * @param[in]     _is_negative  whether it is less than 0.
     * @param[in]     _locale       the locale, for L.
     * @throws format_error if it is to be a character, and is none.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_integer(
        format_sink<CharT>&         _sink,
        const format_spec<CharT>&   _spec,
        unsigned long long          _value,
        bool                        _is_negative,
        const format_locale<CharT>* _locale
    )
    {
        if (_spec.type == 'c')
        {
            // the least of a signed type is one further from 0 than its
            // greatest
            typedef numeric_limits<CharT> limits;

            const bool         is_signed = limits::is_signed;
            unsigned long long most      =
                static_cast<unsigned long long>((limits::max)());

            most += ( (_is_negative) &&
                      (is_signed) ) ? 1u : 0u;

            if ( (_value > most) ||
                 ( (_is_negative) && (!is_signed) ) )
            {
                internal::format_throw(
                    "format: an integer that is no character");
            }

            const CharT character =
                static_cast<CharT>(_is_negative ? (0u - _value) : _value);

            internal::format_write_words(_sink,
                                         _spec,
                                         basic_string_view<CharT>(&character,
                                                                  1));

            return;
        }

        int  base    = 10;
        char base_of = '\0';

        switch (_spec.type)
        {
            case 'b':
            case 'B':
                base    = 2;
                base_of = _spec.type;
                break;

            case 'o':
                base = 8;
                break;

            case 'x':
            case 'X':
                base    = 16;
                base_of = _spec.type;
                break;

            default:
                break;
        }

        // room: a sign, 0b, and a figure for each bit
        char        room[3 + numeric_limits<unsigned long long>::digits];
        std::size_t sign = internal::format_put_sign(room,
                                                     _spec.sign,
                                                     _is_negative);

        if ( (_spec.alternate) &&
             ( (base_of != '\0') ||
               ( (base == 8) && (_value != 0) ) ) )
        {
            room[sign] = '0';
            ++sign;

            if (base_of != '\0')
            {
                room[sign] = base_of;
                ++sign;
            }
        }

        char* const       whole = room + sign;
        const char* const end   = re_std::to_chars(whole,
                                                   room + sizeof(room),
                                                   _value,
                                                   base).ptr;

        if (_spec.type == 'X')
        {
            internal::format_enlarge(whole,
                                     end);
        }

        if ( (_spec.width <= 0) &&
             (!_spec.localized) )
        {
            _sink.write_ascii(room,
                              static_cast<std::size_t>(end - room));

            return;
        }

        const format_number number =
        {
            room,
            sign,
            whole,
            static_cast<std::size_t>(end - whole),
            whole,
            0,
            0,
            whole,
            0,
            false,
            true
        };

        internal::format_write_number(_sink,
                                      _spec,
                                      number,
                                      _locale);

        return;
    }

    /**
     * @brief Writes an integer.
     *
     * @param[in,out] _sink    where to write.
     * @param[in]     _spec    the options.
     * @param[in]     _value   it.
     * @param[in]     _locale  the locale, for L.
     * @throws format_error if it is to be a character, and is none.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_value(
        format_sink<CharT>&         _sink,
        const format_spec<CharT>&   _spec,
        unsigned long long          _value,
        const format_locale<CharT>* _locale
    )
    {
        internal::format_write_integer(_sink,
                                       _spec,
                                       _value,
                                       false,
                                       _locale);

        return;
    }

    /**
     * @brief Writes an integer.
     *
     * @param[in,out] _sink    where to write.
     * @param[in]     _spec    the options.
     * @param[in]     _value   it.
     * @param[in]     _locale  the locale, for L.
     * @throws format_error if it is to be a character, and is none.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_value(
        format_sink<CharT>&         _sink,
        const format_spec<CharT>&   _spec,
        unsigned int                _value,
        const format_locale<CharT>* _locale
    )
    {
        internal::format_write_integer(_sink,
                                       _spec,
                                       _value,
                                       false,
                                       _locale);

        return;
    }

    /**
     * @brief Writes an integer.
     *
     * @param[in,out] _sink    where to write.
     * @param[in]     _spec    the options.
     * @param[in]     _value   it.
     * @param[in]     _locale  the locale, for L.
     * @throws format_error if it is to be a character, and is none.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_value(
        format_sink<CharT>&         _sink,
        const format_spec<CharT>&   _spec,
        long long                   _value,
        const format_locale<CharT>* _locale
    )
    {
        const unsigned long long size = static_cast<unsigned long long>(_value);

        internal::format_write_integer(_sink,
                                       _spec,
                                       (_value < 0) ? (0u - size) : size,
                                       _value < 0,
                                       _locale);

        return;
    }

    /**
     * @brief Writes an integer.
     *
     * @param[in,out] _sink    where to write.
     * @param[in]     _spec    the options.
     * @param[in]     _value   it.
     * @param[in]     _locale  the locale, for L.
     * @throws format_error if it is to be a character, and is none.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_value(
        format_sink<CharT>&         _sink,
        const format_spec<CharT>&   _spec,
        int                         _value,
        const format_locale<CharT>* _locale
    )
    {
        const unsigned long long size = static_cast<unsigned long long>(_value);

        internal::format_write_integer(_sink,
                                       _spec,
                                       (_value < 0) ? (0u - size) : size,
                                       _value < 0,
                                       _locale);

        return;
    }


//==============================================================================
// 5.  BOOL, CHARACTERS, STRINGS AND POINTERS
//==============================================================================

    /**
     * @brief Writes a word of ASCII.
     *
     * @param[in,out] _sink  where to write.
     * @param[in]     _spec  the options.
     * @param[in]     _word  the word.
     * @param[in]     _size  its size; 8 at most.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_word(
        format_sink<CharT>&       _sink,
        const format_spec<CharT>& _spec,
        const char*               _word,
        std::size_t               _size
    )
    {
        CharT word[8];

        for (std::size_t i = 0; i < _size; ++i)
        {
            word[i] = static_cast<CharT>(_word[i]);
        }

        internal::format_write_words(_sink,
                                     _spec,
                                     basic_string_view<CharT>(word,
                                                              _size));

        return;
    }

    /**
     * @brief Writes a bool: as true or false, or as an integer.
     *
     * @param[in,out] _sink    where to write.
     * @param[in]     _spec    the options.
     * @param[in]     _value   it.
     * @param[in]     _locale  the locale, for L.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_value(
        format_sink<CharT>&         _sink,
        const format_spec<CharT>&   _spec,
        bool                        _value,
        const format_locale<CharT>* _locale
    )
    {
        if (internal::format_is_integral(_spec.type))
        {
            internal::format_write_integer(_sink,
                                           _spec,
                                           _value ? 1u : 0u,
                                           false,
                                           _locale);

            return;
        }

        if (_spec.localized)
        {
            const format_punctuation<CharT> punctuation =
                internal::format_ask(_locale);
            const basic_string<CharT>& word =
                _value ? punctuation.truth : punctuation.falsehood;

            if (!word.empty())
            {
                internal::format_write_words(
                    _sink,
                    _spec,
                    basic_string_view<CharT>(word.data(), word.size()));

                return;
            }
        }

        internal::format_write_word(_sink,
                                    _spec,
                                    _value ? "true" : "false",
                                    _value ? 4u : 5u);

        return;
    }

    /**
     * @brief Writes a character: as it is, between quotes, or as an integer.
     *
     * @param[in,out] _sink    where to write.
     * @param[in]     _spec    the options.
     * @param[in]     _value   it.
     * @param[in]     _locale  the locale, for L.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_character(
        format_sink<CharT>&         _sink,
        const format_spec<CharT>&   _spec,
        CharT                       _value,
        const format_locale<CharT>* _locale
    )
    {
        if (internal::format_is_integral(_spec.type))
        {
            internal::format_write_integer(_sink,
                                           _spec,
                                           internal::format_unit(_value),
                                           false,
                                           _locale);
        }
        else if (_spec.type == '?')
        {
            internal::format_write_escaped(_sink,
                                           _spec,
                                           basic_string_view<CharT>(&_value,
                                                                    1),
                                           '\'');
        }
        else
        {
            internal::format_write_words(_sink,
                                         _spec,
                                         basic_string_view<CharT>(&_value,
                                                                  1));
        }

        return;
    }

    /**
     * @brief Writes a character.
     *
     * @param[in,out] _sink    where to write.
     * @param[in]     _spec    the options.
     * @param[in]     _value   it.
     * @param[in]     _locale  the locale, for L.
     */
    RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
    void
    format_write_value(
        format_sink<char>&         _sink,
        const format_spec<char>&   _spec,
        char                       _value,
        const format_locale<char>* _locale
    )
    {
        internal::format_write_character(_sink,
                                         _spec,
                                         _value,
                                         _locale);

        return;
    }

    /**
     * @brief Writes a character.
     *
     * @param[in,out] _sink    where to write.
     * @param[in]     _spec    the options.
     * @param[in]     _value   it.
     * @param[in]     _locale  the locale, for L.
     */
    RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
    void
    format_write_value(
        format_sink<wchar_t>&         _sink,
        const format_spec<wchar_t>&   _spec,
        wchar_t                       _value,
        const format_locale<wchar_t>* _locale
    )
    {
        internal::format_write_character(_sink,
                                         _spec,
                                         _value,
                                         _locale);

        return;
    }

    /**
     * @brief Writes a string.
     *
     * @param[in,out] _sink   where to write.
     * @param[in]     _spec   the options.
     * @param[in]     _value  it.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_value(
        format_sink<CharT>&       _sink,
        const format_spec<CharT>& _spec,
        basic_string_view<CharT>  _value,
        const format_locale<CharT>*
    )
    {
        if (_spec.type == '?')
        {
            internal::format_write_escaped(_sink,
                                           _spec,
                                           _value,
                                           '"');
        }
        else
        {
            internal::format_write_words(_sink,
                                         _spec,
                                         _value);
        }

        return;
    }

    /**
     * @brief Writes a string that ends in a null character.
     *
     * @param[in,out] _sink    where to write.
     * @param[in]     _spec    the options.
     * @param[in]     _value   it.
     * @param[in]     _locale  the locale, for L.
     * @throws format_error if it is a null pointer.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_value(
        format_sink<CharT>&         _sink,
        const format_spec<CharT>&   _spec,
        const CharT*                _value,
        const format_locale<CharT>* _locale
    )
    {
        if (_value == nullptr)
        {
            internal::format_throw(
                "format: a null pointer that is to be a string");
        }

        internal::format_write_value(_sink,
                                     _spec,
                                     basic_string_view<CharT>(_value),
                                     _locale);

        return;
    }

    /**
     * @brief Writes a pointer, as the number of its byte.
     *
     * @param[in,out] _sink    where to write.
     * @param[in]     _spec    the options.
     * @param[in]     _value   it.
     * @param[in]     _locale  the locale, for L.
     */
    template<typename CharT>
    void
    format_write_value(
        format_sink<CharT>&         _sink,
        const format_spec<CharT>&   _spec,
        const void*                 _value,
        const format_locale<CharT>* _locale
    )
    {
        format_spec<CharT> spec = _spec;

        spec.alternate = true;
        spec.type      = (_spec.type == 'P') ? 'X' : 'x';
        internal::format_write_integer(_sink,
                                       spec,
                                       reinterpret_cast<std::size_t>(_value),
                                       false,
                                       _locale);

        return;
    }


//==============================================================================
// 6.  FLOATING-POINT NUMBERS
//==============================================================================

    /**
     * @brief Writes the figures of a number that is finite.
     *
     * @param[out] _first      where to.
     * @param[in]  _last       the end of the room.
     * @param[in]  _value      the number, not less than 0.
     * @param[in]  _type       the letter of its type, a small one, or 0.
     * @param[in]  _precision  the precision, or -1.
     * @return what to_chars does.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP20
    to_chars_result
    format_put_floating(
        char* _first,
        char* _last,
        Float _value,
        char  _type,
        int   _precision
    )
    {
        const chars_format shape =
            (_type == 'a') ? chars_format::hex
                           : ((_type == 'e')
                                  ? chars_format::scientific
                                  : ((_type == 'f') ? chars_format::fixed
                                                    : chars_format::general));

        if (_precision >= 0)
        {
            return re_std::to_chars(_first,
                                    _last,
                                    _value,
                                    shape,
                                    _precision);
        }

        return (_type == 0) ? re_std::to_chars(_first,
                                               _last,
                                               _value)
                            : re_std::to_chars(_first,
                                               _last,
                                               _value,
                                               shape);
    }

    /**
     * @brief Parts the figures that to_chars wrote.
     *
     * @param[in]  _first     they.
     * @param[in]  _last      their end.
     * @param[in]  _exponent  the letter of the exponent.
     * @param[out] _number    its parts.
     */
    RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
    void
    format_part_floating(
        const char*    _first,
        const char*    _last,
        char           _exponent,
        format_number& _number
    ) noexcept
    {
        const char* at = _first;

        _number.whole = _first;

        while ( (at != _last)  &&
                (*at != '.')   &&
                (*at != _exponent) )
        {
            ++at;
        }

        _number.whole_size = static_cast<std::size_t>(at - _first);
        _number.point      = ( (at != _last) &&
                               (*at == '.') );
        at                += _number.point ? 1 : 0;
        _number.fraction   = at;

        while ( (at != _last) &&
                (*at != _exponent) )
        {
            ++at;
        }

        _number.fraction_size = static_cast<std::size_t>(at - _number.fraction);
        _number.exponent      = at;
        _number.exponent_size = static_cast<std::size_t>(_last - at);

        return;
    }

    /**
     * @brief Counts the figures of a number from the first that is not 0.
     *
     * @param[in] _number  its parts.
     * @return how many there are; for 0, one.
     */
    RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
    int
    format_count_figures(
        const format_number& _number
    ) noexcept
    {
        int count = 0;

        for (std::size_t i = 0; i < _number.whole_size; ++i)
        {
            count += ( (count != 0) ||
                       (_number.whole[i] != '0') ) ? 1 : 0;
        }

        for (std::size_t i = 0; i < _number.fraction_size; ++i)
        {
            count += ( (count != 0) ||
                       (_number.fraction[i] != '0') ) ? 1 : 0;
        }

        return (count == 0) ? 1 : count;
    }

    /**
     * @brief Writes a floating-point number.
     *
     * @param[in,out] _sink    where to write.
     * @param[in]     _spec    the options.
     * @param[in]     _value   it.
     * @param[in]     _locale  the locale, for L.
     */
    template<typename Float,
             typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_floating(
        format_sink<CharT>&         _sink,
        const format_spec<CharT>&   _spec,
        Float                       _value,
        const format_locale<CharT>* _locale
    )
    {
        const bool is_negative = re_std::signbit(_value);
        const bool is_large    = ( (_spec.type >= 'A') &&
                                   (_spec.type <= 'G') );
        const int  to_large    = is_large ? ('A' - 'a') : 0;
        const char type        = static_cast<char>(_spec.type - to_large);

        char          sign[1] = {'\0'};
        format_number number  = {sign, 0, "", 0, "", 0, 0, "", 0, false, true};

        number.sign_size = internal::format_put_sign(sign,
                                                     _spec.sign,
                                                     is_negative);

        if (!re_std::isfinite(_value))
        {
            number.whole      = re_std::isnan(_value)
                                    ? (is_large ? "NAN" : "nan")
                                    : (is_large ? "INF" : "inf");
            number.whole_size = 3;
            number.finite     = false;
            internal::format_write_number(_sink,
                                          _spec,
                                          number,
                                          _locale);

            return;
        }

        // no number of its type has more places than these; past them there are
        // zeros
        constexpr int most_places = numeric_limits<Float>::digits -
                                    numeric_limits<Float>::min_exponent;

        const int   precision = ( (_spec.precision < 0) &&
                                  ( (type == 'e')  ||
                                    (type == 'f')  ||
                                    (type == 'g') ) )
                                    ? 6
                                    : _spec.precision;
        const int   places    = (precision < most_places)
                                    ? precision
                                    : most_places;
        const Float value     = is_negative ? -_value : _value;

        char            room[512];
        string          larger;
        char*           first   = room;
        to_chars_result written = internal::format_put_floating(first,
                                                                first + 512,
                                                                value,
                                                                type,
                                                                places);

        for (std::size_t size = 4096; written.ec != errc(); size *= 2)
        {
            larger.resize(size);
            first   = &larger[0];
            written = internal::format_put_floating(first,
                                                    first + size,
                                                    value,
                                                    type,
                                                    places);
        }

        if (is_large)
        {
            internal::format_enlarge(first,
                                     written.ptr);
        }

        const int exponent = ((type == 'a') ? 'p' : 'e') + to_large;

        internal::format_part_floating(first,
                                       written.ptr,
                                       static_cast<char>(exponent),
                                       number);

        // the zeros past the places there are; g writes none, but with #
        if ( (type != 'g') &&
             (type != 0) )
        {
            number.zeros = static_cast<std::size_t>(precision - places);
        }
        else if ( (type == 'g') &&
                  (_spec.alternate) )
        {
            const int figures = internal::format_count_figures(number);

            number.zeros = (precision > figures)
                               ? static_cast<std::size_t>(precision - figures)
                               : 0;
        }

        number.point = ( (number.point) ||
                         (_spec.alternate) );
        internal::format_write_number(_sink,
                                      _spec,
                                      number,
                                      _locale);

        return;
    }

    /**
     * @brief Writes a floating-point number.
     *
     * @param[in,out] _sink    where to write.
     * @param[in]     _spec    the options.
     * @param[in]     _value   it.
     * @param[in]     _locale  the locale, for L.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_value(
        format_sink<CharT>&         _sink,
        const format_spec<CharT>&   _spec,
        float                       _value,
        const format_locale<CharT>* _locale
    )
    {
        internal::format_write_floating(_sink,
                                        _spec,
                                        _value,
                                        _locale);

        return;
    }

    /**
     * @brief Writes a floating-point number.
     *
     * @param[in,out] _sink    where to write.
     * @param[in]     _spec    the options.
     * @param[in]     _value   it.
     * @param[in]     _locale  the locale, for L.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_value(
        format_sink<CharT>&         _sink,
        const format_spec<CharT>&   _spec,
        double                      _value,
        const format_locale<CharT>* _locale
    )
    {
        internal::format_write_floating(_sink,
                                        _spec,
                                        _value,
                                        _locale);

        return;
    }

    /**
     * @brief Writes a floating-point number.
     *
     * @param[in,out] _sink    where to write.
     * @param[in]     _spec    the options.
     * @param[in]     _value   it.
     * @param[in]     _locale  the locale, for L.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_value(
        format_sink<CharT>&         _sink,
        const format_spec<CharT>&   _spec,
        long double                 _value,
        const format_locale<CharT>* _locale
    )
    {
        internal::format_write_floating(_sink,
                                        _spec,
                                        _value,
                                        _locale);

        return;
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_WRITE_HPP
