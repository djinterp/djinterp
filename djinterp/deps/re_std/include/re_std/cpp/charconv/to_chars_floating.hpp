/*******************************************************************************
* re_std [charconv]                                        to_chars_floating.hpp
*
* to_chars of a floating-point value:
*   With no precision, the fewest characters that from_chars reads back as the
* same value; with one, what printf writes, exactly rounded. Neither has a zero
* byte at the end or knows a locale.
*
*   THE THREE FORMS are to_chars(first, last, value), which takes the shorter of
* the fixed and the scientific notation, and the fixed one if they are as long;
* with a chars_format, which takes that one; and with a precision too, which is
* printf's %f, %e, %g or %a. general without a precision is fixed from 1e-4 to
* less than 1e6, as %g is.
*
*   EVERY DIGIT IS THE VALUE'S OWN. A half is rounded to the even digit,
* whatever the current rounding mode, and an integer too long for the digits of
* its type is written out, not filled with zeros: 1e23 in fixed notation is
* 99999999999999991611392.
*
*   IN HEXADECIMAL a 1 stands before the point, for a subnormal value and a long
* double too, where libraries differ; a 2 if a precision rounded it up so far.
* There is no 0x, as in std.
*
*   INFINITIES AND NaNs are inf, -inf, nan and -nan.
*
*   IF THE TEXT DOES NOT FIT, ec is errc::value_too_large, ptr is the end of the
* room, and what is in it is not specified.
*
*   A CONSTANT EXPRESSION may write any value from C++14, which std's to_chars
* of a floating-point value cannot do yet.
*
* HOW TO USE
* ----------
*   Include this header for re_std::to_chars of a floating-point value, part of
* re_std's <charconv>.
*
*     char text[32];
*
*     re_std::to_chars(text, text + 32, 0.1);                    // 0.1
*     re_std::to_chars(text, text + 32, 1e100);                  // 1e+100
*     re_std::to_chars(text, text + 32, 2.5,
*                      re_std::chars_format::fixed, 2);          // 2.50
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
* path:      /include/re_std/cpp/charconv/to_chars_floating.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT IS NO FINITE NUMBER
    ------------------------
2.  LAYING DIGITS OUT
    -----------------
3.  THE FEWEST DIGITS
    -----------------
4.  A NUMBER OF DIGITS
    ------------------
5.  HEXADECIMAL
    -----------
6.  TO_CHARS
    --------
*/

#ifndef RE_STD_CHARCONV_TO_CHARS_FLOATING_HPP
#define RE_STD_CHARCONV_TO_CHARS_FLOATING_HPP 1

// std
#include <cstddef>  // ptrdiff_t
// re_std
#include "../../config.hpp"             // RE_STD_* configuration
#include "../cmath/representation.hpp"  // frexp, ldexp
#include "../system_error/errc.hpp"     // errc
#include "./charconv_exact.hpp"         // charconv_exact
#include "./charconv_internal.hpp"      // charconv_format, charconv_split
#include "./charconv_quick.hpp"         // charconv_quick
#include "./chars_format.hpp"           // chars_format
#include "./to_chars_result.hpp"        // to_chars_result


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  WHAT IS NO FINITE NUMBER
//==============================================================================

    // charconv_room
    //   struct: where a text goes: the room, and the place of its next
    // character. What a function below needs is asked for first.
    struct charconv_room
    {
        // where the next character goes, and the end of the room
        char* at;
        char* last;

        /**
         * @brief Tells whether so many characters fit.
         *
         * @param[in] _count  how many.
         * @return true if they do.
         */
        RE_STD_CONSTEXPR_CPP14
        bool
        has(
            std::ptrdiff_t _count
        ) const RE_STD_NOEXCEPT
        {
            return (last - at) >= _count;
        }

        /**
         * @brief Writes a character, which has to fit.
         *
         * @param[in] _character  the character.
         */
        RE_STD_CONSTEXPR_CPP14
        void
        put(
            char _character
        ) RE_STD_NOEXCEPT
        {
            *at = _character;
            ++at;

            return;
        }

        /**
         * @brief Writes characters, which have to fit.
         *
         * @param[in] _from   the first.
         * @param[in] _count  how many.
         */
        RE_STD_CONSTEXPR_CPP14
        void
        put(
            const char* _from,
            int         _count
        ) RE_STD_NOEXCEPT
        {
            for (int i = 0; i < _count; ++i)
            {
                at[i] = _from[i];
            }

            at += _count;

            return;
        }

        /**
         * @brief Writes zeros, which have to fit.
         *
         * @param[in] _count  how many; none if less than 0.
         */
        RE_STD_CONSTEXPR_CPP14
        void
        put_zeros(
            int _count
        ) RE_STD_NOEXCEPT
        {
            for (int i = 0; i < _count; ++i)
            {
                put('0');
            }

            return;
        }
    };

    /**
     * @brief Writes an infinity or a NaN.
     *
     * @param[in,out] _room    where.
     * @param[in]     _is_nan  which.
     * @return false if it does not fit.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    bool
    charconv_put_special(
        charconv_room& _room,
        bool           _is_nan
    ) RE_STD_NOEXCEPT
    {
        if (!_room.has(3))
        {
            return false;
        }

        _room.put(_is_nan ? "nan" : "inf", 3);

        return true;
    }


//==============================================================================
// 2.  LAYING DIGITS OUT
//==============================================================================

    // charconv_digits
    //   struct: the digits of a value, and the first one's power of ten; no
    // digits for 0.
    struct charconv_digits
    {
        // the digits, how many, and the power
        char figure[40];
        int  count;
        int  exponent;
    };

    /**
     * @brief Finds the greater of two numbers.
     *
     * @param[in] _left   one.
     * @param[in] _right  the other.
     * @return the greater.
     */
    RE_STD_CONSTEXPR_INLINE
    int
    charconv_greater(
        int _left,
        int _right
    ) RE_STD_NOEXCEPT
    {
        return (_left < _right) ? _right : _left;
    }

    /**
     * @brief Counts the characters of a decimal exponent, with its e and sign.
     *
     * @param[in] _exponent  the exponent.
     * @return how many: 4 or more, as it has two digits at least.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    int
    charconv_exponent_size(
        int _exponent
    ) RE_STD_NOEXCEPT
    {
        const int size = (_exponent < 0) ? -_exponent : _exponent;

        return (size < 100) ? 4 : ((size < 1000) ? 5 : 6);
    }

    /**
     * @brief Writes a decimal exponent, which has to fit.
     *
     * @param[in,out] _room      where.
     * @param[in]     _exponent  the exponent.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    void
    charconv_put_exponent(
        charconv_room& _room,
        int            _exponent
    ) RE_STD_NOEXCEPT
    {
        const int count = charconv_exponent_size(_exponent) - 2;

        _room.put('e');
        _room.put((_exponent < 0) ? '-' : '+');
        charconv_write_digits(_room.at,
                              static_cast<charconv_wide>(
                                  (_exponent < 0) ? -_exponent : _exponent),
                              count);
        _room.at += count;

        return;
    }

    /**
     * @brief Counts the characters digits take in fixed notation.
     *
     * @param[in] _exponent  the first digit's power of ten.
     * @param[in] _places    how many digits after the point; 0 for no point.
     * @return how many.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    std::ptrdiff_t
    charconv_fixed_size(
        int _exponent,
        int _places
    ) RE_STD_NOEXCEPT
    {
        return (static_cast<std::ptrdiff_t>(charconv_greater(_exponent, 0)) +
                1) +
               ((_places > 0) ? (static_cast<std::ptrdiff_t>(_places) + 1) : 0);
    }

    /**
     * @brief Writes digits in fixed notation, zeros where there are none.
     *
     * @param[in,out] _room      where.
     * @param[in]     _figure    the digits.
     * @param[in]     _count     how many; none after the last place.
     * @param[in]     _exponent  the first one's power of ten.
     * @param[in]     _places    how many digits after the point.
     * @return false if it does not fit.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    bool
    charconv_put_fixed(
        charconv_room& _room,
        const char*    _figure,
        int            _count,
        int            _exponent,
        int            _places
    ) RE_STD_NOEXCEPT
    {
        if (!_room.has(charconv_fixed_size(_exponent, _places)))
        {
            return false;
        }

        int before = 0;

        if (_exponent >= 0)
        {
            before = (_count < (_exponent + 1)) ? _count : (_exponent + 1);
            _room.put(_figure, before);
            _room.put_zeros((_exponent + 1) - before);
        }
        else
        {
            _room.put('0');
        }

        if (_places > 0)
        {
            const int gap  = (_exponent < 0) ? ((-_exponent) - 1) : 0;
            const int lead = (gap < _places) ? gap : _places;

            _room.put('.');
            _room.put_zeros(lead);
            _room.put(_figure + before, _count - before);
            _room.put_zeros((_places - lead) - (_count - before));
        }

        return true;
    }

    /**
     * @brief Writes digits in scientific notation, zeros where there are none.
     *
     * @param[in,out] _room      where.
     * @param[in]     _figure    the digits.
     * @param[in]     _count     how many, 1 or more; one more than places at
     *                           most.
     * @param[in]     _exponent  the first one's power of ten.
     * @param[in]     _places    how many digits after the point.
     * @return false if it does not fit.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    bool
    charconv_put_scientific(
        charconv_room& _room,
        const char*    _figure,
        int            _count,
        int            _exponent,
        int            _places
    ) RE_STD_NOEXCEPT
    {
        if (!_room.has(charconv_fixed_size(0, _places) +
                       charconv_exponent_size(_exponent)))
        {
            return false;
        }

        _room.put(_figure[0]);

        if (_places > 0)
        {
            _room.put('.');
            _room.put(_figure + 1, _count - 1);
            _room.put_zeros(_places - (_count - 1));
        }

        charconv_put_exponent(_room, _exponent);

        return true;
    }


//==============================================================================
// 3.  THE FEWEST DIGITS
//==============================================================================

    /**
     * @brief Finds the fewest digits that read back as a value.
     *
     * @param[out] _digits  receives them, no zero at the end.
     * @param[in]  _value   the value; finite and greater than 0.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    void
    charconv_find_shortest(
        charconv_digits& _digits,
        Float            _value
    ) RE_STD_NOEXCEPT
    {
#if RE_STD_INTERNAL_CHARCONV_IS_WIDE
        typedef charconv_format<Float> format;

        if (format::is_double)
        {
            const charconv_parts parts = charconv_split(_value);
            const int            bits  = format::digits;
            const int            least = format::least;
            int                  ten   = 0;
            charconv_wide        found =
                charconv_shortest_quick(
                    &ten,
                    parts,
                    ( (parts.mantissa == (static_cast<charconv_wide>(1u) <<
                                          (bits - 1))) &&
                      (parts.exponent > least) ));

            while ((found % 10u) == 0u)
            {
                found /= 10u;
                ++ten;
            }

            _digits.count    = charconv_count_digits(found);
            _digits.exponent = (ten + _digits.count) - 1;
            charconv_write_digits(_digits.figure, found, _digits.count);

            return;
        }
#endif

        _digits.count = charconv_shortest_exact(_digits.figure,
                                                &_digits.exponent,
                                                _value);

        return;
    }

    /**
     * @brief Writes a value in fixed notation, with no more digits after the
     *        point than read back as it, and all of an integer's.
     *
     * @param[in,out] _room    where.
     * @param[in]     _digits  its shortest digits.
     * @param[in]     _value   the value; finite and greater than 0.
     * @return false if it does not fit.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    bool
    charconv_put_shortest_fixed(
        charconv_room&         _room,
        const charconv_digits& _digits,
        Float                  _value
    ) RE_STD_NOEXCEPT
    {
        // two to the type's bits, from where every value is an integer that may
        // have more digits than were found
        const Float whole = static_cast<Float>(
            re_std::ldexp(static_cast<Float>(1),
                          numeric_limits<Float>::digits));

        if ( (_digits.count <= _digits.exponent) &&
             (_value >= whole) )
        {
            charconv_exact<Float> number(_value);
            const int             count = number.exponent() + 1;

            if (!_room.has(count))
            {
                return false;
            }

            static_cast<void>(number.write(_room.at, count));
            _room.at += count;

            return true;
        }

        return charconv_put_fixed(
                   _room,
                   _digits.figure,
                   _digits.count,
                   _digits.exponent,
                   charconv_greater((_digits.count - 1) - _digits.exponent, 0));
    }

    /**
     * @brief Writes a value by the fewest digits that read back as it.
     *
     * @param[in,out] _room    where.
     * @param[in]     _value   the value; finite and greater than 0.
     * @param[in]     _format  the notation; none for the shorter of two.
     * @return false if it does not fit.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    bool
    charconv_put_shortest(
        charconv_room& _room,
        Float          _value,
        int            _format
    ) RE_STD_NOEXCEPT
    {
        charconv_digits digits = { "", 0, 0 };

        charconv_find_shortest(digits, _value);

        const int places   = digits.count - 1;
        bool      is_fixed = (_format == static_cast<int>(chars_format::fixed));

        if (_format == static_cast<int>(chars_format::general))
        {
            is_fixed = ( (digits.exponent >= -4) &&
                         (digits.exponent < 6) );
        }
        else if (_format == 0)
        {
            is_fixed =
                (charconv_fixed_size(
                     digits.exponent,
                     charconv_greater(places - digits.exponent, 0)) <=
                 (charconv_fixed_size(0, places) +
                  charconv_exponent_size(digits.exponent)));
        }

        return is_fixed
            ? charconv_put_shortest_fixed(_room, digits, _value)
            : charconv_put_scientific(_room,
                                      digits.figure,
                                      digits.count,
                                      digits.exponent,
                                      places);
    }


//==============================================================================
// 4.  A NUMBER OF DIGITS
//==============================================================================

    // charconv_rounded
    //   class: a value whose first digits are to be found, once: by one product
    // where that can tell, and by big numbers where not.
    template<typename Float>
    class charconv_rounded
    {
        // format
        //   type: the value's measures.
        typedef charconv_format<Float> format;

    public:
        /**
         * @brief Takes a value.
         *
         * @param[in] _value  the value; finite and greater than 0.
         */
        explicit RE_STD_CONSTEXPR_CPP14
        charconv_rounded(
            Float _value
        ) RE_STD_NOEXCEPT
            : m_value(_value),
              m_exponent(0),
              m_is_quick(false)
        {
#if RE_STD_INTERNAL_CHARCONV_IS_WIDE
            if (format::is_quick)
            {
                const charconv_quick quick(charconv_split(m_value));

                m_exponent = quick.exponent();
                m_is_quick = quick.is_known();
            }
#endif

            if (!m_is_quick)
            {
                m_exponent = charconv_exact<Float>(m_value).exponent();
            }
        }

        /**
         * @brief Finds the value's decimal exponent, before any rounding.
         *
         * @return the greatest power of ten no greater than the value.
         */
        RE_STD_CONSTEXPR_CPP14
        int
        exponent() const RE_STD_NOEXCEPT
        {
            return m_exponent;
        }

        /**
         * @brief Writes the first digits, the last of them rounded.
         *
         * @param[out] _to     receives them.
         * @param[in]  _count  how many, 0 or more.
         * @return true if they were rounded up to the next power of ten, a 1
         *         and zeros; with a _count of 0 the 1 is not written.
         */
        RE_STD_CONSTEXPR_CPP14
        bool
        write(
            char* _to,
            int   _count
        ) const RE_STD_NOEXCEPT
        {
#if RE_STD_INTERNAL_CHARCONV_IS_WIDE
            if ( m_is_quick &&
                 (_count <= 17) )
            {
                const charconv_quick quick(charconv_split(m_value));
                charconv_wide        digits = 0u;

                if (quick.first_digits(&digits, _count))
                {
                    if (charconv_count_digits(digits) > _count)
                    {
                        // ten to the count, or for no digit a 0 or a 1
                        if (_count > 0)
                        {
                            charconv_write_digits(_to, digits / 10u, _count);
                        }

                        return digits != 0u;
                    }

                    charconv_write_digits(_to, digits, _count);

                    return false;
                }
            }
#endif

            return charconv_exact<Float>(m_value).write(_to, _count);
        }

    private:
        Float m_value;
        int   m_exponent;
        bool  m_is_quick;
    };

    /**
     * @brief Moves the last characters written one on, and puts a point before
     *        them. There has to be room.
     *
     * @param[in,out] _room   where.
     * @param[in]     _count  how many.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    void
    charconv_insert_point(
        charconv_room& _room,
        int            _count
    ) RE_STD_NOEXCEPT
    {
        for (int i = 0; i < _count; ++i)
        {
            _room.at[-i] = _room.at[-i - 1];
        }

        _room.at[-_count] = '.';
        ++_room.at;

        return;
    }

    /**
     * @brief Writes a value as %f does.
     *
     * @param[in,out] _room       where.
     * @param[in]     _value      the value; finite and greater than 0.
     * @param[in]     _precision  how many digits after the point.
     * @return false if it does not fit.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    bool
    charconv_put_fixed_digits(
        charconv_room& _room,
        Float          _value,
        int            _precision
    ) RE_STD_NOEXCEPT
    {
        typedef charconv_format<Float> format;

        const charconv_rounded<Float> number(_value);
        const int                     exponent = number.exponent();

        if (!_room.has(charconv_fixed_size(exponent, _precision)))
        {
            return false;
        }

        // no value has a digit further on than its least bit's
        const int   most   = -format::least;
        const int   places = (_precision < most) ? _precision : most;
        const int   count  = (exponent + 1) + places;
        char* const start  = _room.at;

        if (count < 0)
        {
            return charconv_put_fixed(_room, "", 0, 0, _precision);
        }

        if (exponent < 0)
        {
            _room.put('0');

            if (_precision > 0)
            {
                _room.put('.');
                _room.put_zeros((-exponent) - 1);
            }
        }

        if (number.write(_room.at, count))
        {
            // rounded up to a power of ten: a 1 and zeros, a place further up
            _room.at = start;

            return charconv_put_fixed(_room, "1", 1, exponent + 1, _precision);
        }

        _room.at += count;

        if ( (exponent >= 0) &&
             (_precision > 0) )
        {
            charconv_insert_point(_room, places);
        }

        _room.put_zeros(_precision - places);

        return true;
    }

    /**
     * @brief Writes a value as %e does.
     *
     * @param[in,out] _room       where.
     * @param[in]     _value      the value; finite and greater than 0.
     * @param[in]     _precision  how many digits after the point.
     * @return false if it does not fit.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    bool
    charconv_put_scientific_digits(
        charconv_room& _room,
        Float          _value,
        int            _precision
    ) RE_STD_NOEXCEPT
    {
        const int            most   = charconv_format<Float>::decimals;
        const int            places = (_precision < most) ? _precision : most;
        const std::ptrdiff_t size   = charconv_fixed_size(0, _precision);

        // the least there can be; rounding may lengthen the exponent or shorten
        // it
        if (!_room.has(size + 4))
        {
            return false;
        }

        const charconv_rounded<Float> number(_value);
        int                           exponent = number.exponent();

        exponent += number.write(_room.at, places + 1) ? 1 : 0;

        if (!_room.has(size + charconv_exponent_size(exponent)))
        {
            return false;
        }

        _room.at += places + 1;

        if (_precision > 0)
        {
            charconv_insert_point(_room, places);
            _room.put_zeros(_precision - places);
        }

        charconv_put_exponent(_room, exponent);

        return true;
    }

    /**
     * @brief Writes a value as %g does, through a buffer of its own: zeros at
     *        the end are left out, so what fits is known only after.
     *
     * @param[in,out] _room       where.
     * @param[in]     _value      the value; finite and greater than 0.
     * @param[in]     _precision  how many digits, 1 or more.
     * @return false if it does not fit.
     */
    template<int Size,
             typename Float>
    RE_STD_CONSTEXPR_CPP14
    bool
    charconv_put_general_through(
        charconv_room& _room,
        Float          _value,
        int            _precision
    ) RE_STD_NOEXCEPT
    {
        const charconv_rounded<Float> number(_value);
        char                          figure[Size] = {};
        int                           count        =
            (_precision < Size) ? _precision : Size;
        int                           exponent     = number.exponent();

        exponent += number.write(figure, count) ? 1 : 0;

        while ( (count > 1) &&
                (figure[count - 1] == '0') )
        {
            --count;
        }

        return ( (exponent >= -4) &&
                 (exponent < _precision) )
            ? charconv_put_fixed(_room,
                                 figure,
                                 count,
                                 exponent,
                                 charconv_greater((count - 1) - exponent, 0))
            : charconv_put_scientific(_room,
                                      figure,
                                      count,
                                      exponent,
                                      count - 1);
    }

    /**
     * @brief Writes a value as %g does.
     *
     * @param[in,out] _room       where.
     * @param[in]     _value      the value; finite and greater than 0.
     * @param[in]     _precision  how many digits.
     * @return false if it does not fit.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    bool
    charconv_put_general_digits(
        charconv_room& _room,
        Float          _value,
        int            _precision
    ) RE_STD_NOEXCEPT
    {
        const int precision = charconv_greater(_precision, 1);

        // no value has more digits than decimals says
        return (precision <= 40)
            ? charconv_put_general_through<40>(_room, _value, precision)
            : charconv_put_general_through<charconv_format<Float>::decimals>(
                  _room, _value, precision);
    }


//==============================================================================
// 5.  HEXADECIMAL
//==============================================================================

    /**
     * @brief Writes a value as %a does, without the 0x.
     *
     * @param[in,out] _room       where.
     * @param[in]     _value      the value; finite and greater than 0.
     * @param[in]     _precision  how many digits after the point; as many as
     *                            the value has if less than 0.
     * @return false if it does not fit.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    bool
    charconv_put_hexadecimal(
        charconv_room& _room,
        Float          _value,
        int            _precision
    ) RE_STD_NOEXCEPT
    {
        // a 1, and four bits a digit after it
        const int all        = (charconv_format<Float>::digits + 2) / 4;
        int       exponent   = 0;
        Float     rest       = re_std::frexp(_value, &exponent);
        int       figure[32] = {};
        int       lead       = 1;
        int       count      = ( (_precision < 0) || (_precision > all) )
                                   ? all
                                   : _precision;

        rest = (rest * static_cast<Float>(2)) - static_cast<Float>(1);
        --exponent;

        for (int i = 0; i < count; ++i)
        {
            rest      *= static_cast<Float>(16);
            figure[i] = static_cast<int>(rest);
            rest      -= static_cast<Float>(figure[i]);
        }

        // the rest is rounded, a half to the even digit
        const Float half = static_cast<Float>(0.5);
        const int   last = (count == 0) ? lead : figure[count - 1];

        if ( (rest > half) ||
             ( (rest == half) && ((last % 2) != 0) ) )
        {
            int i = count - 1;

            while ( (i >= 0) &&
                    (figure[i] == 15) )
            {
                figure[i] = 0;
                --i;
            }

            if (i >= 0)
            {
                ++figure[i];
            }
            else
            {
                ++lead;
            }
        }

        while ( (_precision < 0)  &&
                (count > 0)       &&
                (figure[count - 1] == 0) )
        {
            --count;
        }

        const int places = (_precision < 0) ? count : _precision;
        const int size   = (exponent < 0) ? -exponent : exponent;
        const int digits =
            charconv_count_digits(static_cast<charconv_wide>(size));

        if (!_room.has(charconv_fixed_size(0, places) + (digits + 2)))
        {
            return false;
        }

        _room.put(charconv_figures[lead]);

        if (places > 0)
        {
            _room.put('.');

            for (int i = 0; i < count; ++i)
            {
                _room.put(charconv_figures[figure[i]]);
            }

            _room.put_zeros(places - count);
        }

        _room.put('p');
        _room.put((exponent < 0) ? '-' : '+');
        charconv_write_digits(_room.at,
                              static_cast<charconv_wide>(size),
                              digits);
        _room.at += digits;

        return true;
    }


//==============================================================================
// 6.  TO_CHARS
//==============================================================================

    /**
     * @brief Writes 0.
     *
     * @param[in,out] _room       where.
     * @param[in]     _format     the notation; none for a 0 alone.
     * @param[in]     _precision  how many digits after the point.
     * @return false if it does not fit.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    bool
    charconv_put_zero(
        charconv_room& _room,
        int            _format,
        int            _precision
    ) RE_STD_NOEXCEPT
    {
        if (_format == static_cast<int>(chars_format::scientific))
        {
            return charconv_put_scientific(_room, "0", 1, 0, _precision);
        }

        const bool is_hex = (_format == static_cast<int>(chars_format::hex));
        const int  places = ( is_hex ||
                              (_format ==
                               static_cast<int>(chars_format::fixed)) )
                                ? _precision
                                : 0;

        if (!_room.has(charconv_fixed_size(0, places) + (is_hex ? 3 : 0)))
        {
            return false;
        }

        static_cast<void>(charconv_put_fixed(_room, "0", 1, 0, places));

        if (is_hex)
        {
            _room.put("p+0", 3);
        }

        return true;
    }

    /**
     * @brief Writes any value.
     *
     * @param[out] _first      where.
     * @param[in]  _last       the end of the room.
     * @param[in]  _value      the value.
     * @param[in]  _format     the notation; none for the shorter of two.
     * @param[in]  _precision  the precision; for the fewest characters, less
     *                         than 0.
     * @return where the text ends, and the error.
     */
    template<typename Float>
    RE_STD_CONSTEXPR_CPP14
    to_chars_result
    charconv_write_floating(
        char* _first,
        char* _last,
        Float _value,
        int   _format,
        int   _precision
    ) RE_STD_NOEXCEPT
    {
        const bool      is_nan   = !(_value == _value);
        const bool      negative = charconv_is_negative(_value);
        charconv_room   room     = { _first, _last };
        to_chars_result result   = { _last, errc::value_too_large };
        bool            fits     = true;

        if (negative)
        {
            if (!room.has(1))
            {
                return result;
            }

            room.put('-');
        }

        // a NaN is not touched: a constant expression may not
        const Float value = ( negative && !is_nan ) ? -_value : _value;

        if ( is_nan ||
             (value > (numeric_limits<Float>::max)()) )
        {
            fits = charconv_put_special(room, is_nan);
        }
        else if (value == Float())
        {
            fits = charconv_put_zero(room,
                                     _format,
                                     charconv_greater(_precision, 0));
        }
        else if (_format == static_cast<int>(chars_format::hex))
        {
            fits = charconv_put_hexadecimal(room, value, _precision);
        }
        else if (_precision < 0)
        {
            fits = charconv_put_shortest(room, value, _format);
        }
        else if (_format == static_cast<int>(chars_format::fixed))
        {
            fits = charconv_put_fixed_digits(room, value, _precision);
        }
        else if (_format == static_cast<int>(chars_format::scientific))
        {
            fits = charconv_put_scientific_digits(room, value, _precision);
        }
        else
        {
            fits = charconv_put_general_digits(room, value, _precision);
        }

        if (fits)
        {
            result.ptr = room.at;
            result.ec  = errc();
        }

        return result;
    }

    /**
     * @brief Finds what a precision asks for: as in printf, one less than 0 is
     *        none, which is 6, or in hexadecimal as many digits as there are.
     *
     * @param[in] _format     the notation.
     * @param[in] _precision  the precision.
     * @return the precision to write with.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    int
    charconv_precision(
        chars_format _format,
        int          _precision
    ) RE_STD_NOEXCEPT
    {
        return ( (_precision < 0) &&
                 (_format != chars_format::hex) )
            ? 6
            : _precision;
    }

}  // internal

/**
 * @brief Writes a float by the fewest characters that read back as it.
 *
 * @param[out] _first  where.
 * @param[in]  _last   the end of the room.
 * @param[in]  _value  the value.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char* _first,
    char* _last,
    float _value
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_floating(_first, _last, _value, 0, -1);
}

/**
 * @brief Writes a float in one notation, by the fewest characters that
 *        read back as it.
 *
 * @param[out] _first   where.
 * @param[in]  _last    the end of the room.
 * @param[in]  _value   the value.
 * @param[in]  _format  the notation.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char*        _first,
    char*        _last,
    float        _value,
    chars_format _format
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_floating(_first,
                                             _last,
                                             _value,
                                             static_cast<int>(_format),
                                             -1);
}

/**
 * @brief Writes a float as printf does with a precision.
 *
 * @param[out] _first      where.
 * @param[in]  _last       the end of the room.
 * @param[in]  _value      the value.
 * @param[in]  _format     the notation: %f, %e, %g or %a.
 * @param[in]  _precision  the precision; less than 0 for none.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char*        _first,
    char*        _last,
    float        _value,
    chars_format _format,
    int          _precision
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_floating(
               _first,
               _last,
               static_cast<double>(_value),
               static_cast<int>(_format),
               internal::charconv_precision(_format, _precision));
}

/**
 * @brief Writes a double by the fewest characters that read back as it.
 *
 * @param[out] _first  where.
 * @param[in]  _last   the end of the room.
 * @param[in]  _value  the value.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char*  _first,
    char*  _last,
    double _value
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_floating(_first, _last, _value, 0, -1);
}

/**
 * @brief Writes a double in one notation, by the fewest characters that
 *        read back as it.
 *
 * @param[out] _first   where.
 * @param[in]  _last    the end of the room.
 * @param[in]  _value   the value.
 * @param[in]  _format  the notation.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char*        _first,
    char*        _last,
    double       _value,
    chars_format _format
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_floating(_first,
                                             _last,
                                             _value,
                                             static_cast<int>(_format),
                                             -1);
}

/**
 * @brief Writes a double as printf does with a precision.
 *
 * @param[out] _first      where.
 * @param[in]  _last       the end of the room.
 * @param[in]  _value      the value.
 * @param[in]  _format     the notation: %f, %e, %g or %a.
 * @param[in]  _precision  the precision; less than 0 for none.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char*        _first,
    char*        _last,
    double       _value,
    chars_format _format,
    int          _precision
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_floating(
               _first,
               _last,
               _value,
               static_cast<int>(_format),
               internal::charconv_precision(_format, _precision));
}

/**
 * @brief Writes a long double by the fewest characters that read back as it.
 *
 * @param[out] _first  where.
 * @param[in]  _last   the end of the room.
 * @param[in]  _value  the value.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char*       _first,
    char*       _last,
    long double _value
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_floating(_first, _last, _value, 0, -1);
}

/**
 * @brief Writes a long double in one notation, by the fewest characters that
 *        read back as it.
 *
 * @param[out] _first   where.
 * @param[in]  _last    the end of the room.
 * @param[in]  _value   the value.
 * @param[in]  _format  the notation.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char*        _first,
    char*        _last,
    long double  _value,
    chars_format _format
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_floating(_first,
                                             _last,
                                             _value,
                                             static_cast<int>(_format),
                                             -1);
}

/**
 * @brief Writes a long double as printf does with a precision.
 *
 * @param[out] _first      where.
 * @param[in]  _last       the end of the room.
 * @param[in]  _value      the value.
 * @param[in]  _format     the notation: %f, %e, %g or %a.
 * @param[in]  _precision  the precision; less than 0 for none.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
to_chars_result
to_chars(
    char*        _first,
    char*        _last,
    long double  _value,
    chars_format _format,
    int          _precision
) RE_STD_NOEXCEPT
{
    return internal::charconv_write_floating(
               _first,
               _last,
               _value,
               static_cast<int>(_format),
               internal::charconv_precision(_format, _precision));
}

#if !RE_STD_LANG_IS_CPP11_OR_HIGHER

// Below C++11 an enumerator of chars_format converts to a base as readily as to
// the class, so an overload each takes it as it is.

/**
 * @brief Writes a float in one notation, named by its enumerator.
 *
 * @param[out] _first   where.
 * @param[in]  _last    the end of the room.
 * @param[in]  _value   the value.
 * @param[in]  _format  the notation.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_INLINE
to_chars_result
to_chars(
    char*               _first,
    char*               _last,
    float               _value,
    chars_format::flags _format
)
{
    return re_std::to_chars(_first, _last, _value, chars_format(_format));
}

/**
 * @brief Writes a double in one notation, named by its enumerator.
 *
 * @param[out] _first   where.
 * @param[in]  _last    the end of the room.
 * @param[in]  _value   the value.
 * @param[in]  _format  the notation.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_INLINE
to_chars_result
to_chars(
    char*               _first,
    char*               _last,
    double              _value,
    chars_format::flags _format
)
{
    return re_std::to_chars(_first, _last, _value, chars_format(_format));
}

/**
 * @brief Writes a long double in one notation, named by its enumerator.
 *
 * @param[out] _first   where.
 * @param[in]  _last    the end of the room.
 * @param[in]  _value   the value.
 * @param[in]  _format  the notation.
 * @return where the text ends, and errc::value_too_large if it does not fit.
 */
RE_STD_INLINE
to_chars_result
to_chars(
    char*               _first,
    char*               _last,
    long double         _value,
    chars_format::flags _format
)
{
    return re_std::to_chars(_first, _last, _value, chars_format(_format));
}

#endif  // !RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_CHARCONV_TO_CHARS_FLOATING_HPP
