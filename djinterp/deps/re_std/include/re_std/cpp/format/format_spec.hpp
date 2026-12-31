/*******************************************************************************
* re_std [format]                                                format_spec.hpp
*
* The options of a field, as <format>'s own types have them:
* [[fill]align][sign][#][0][width][.precision][L][type]
*
*   They are read once, as the program compiles or as it runs, and then hold for
* every value that is written with them; a width or a precision that is an
* argument is asked for each time.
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
* path:      /include/re_std/cpp/format/format_spec.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE OPTIONS OF A FIELD
    ----------------------
2.  READING THEM
    ------------
3.  WHAT A TYPE MAY HAVE
    --------------------
4.  A WIDTH THAT IS AN ARGUMENT
    ---------------------------
*/

#ifndef RE_STD_FORMAT_SPEC_HPP
#define RE_STD_FORMAT_SPEC_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_arg.hpp"            // format_argument
#include "./format_error.hpp"          // format_throw
#include "./format_parse_context.hpp"  // basic_format_parse_context
#include "./format_unicode.hpp"        // format_decode
#include "../limits/numeric_limits.hpp"  // numeric_limits

// std
#include <cstddef>  // size_t


namespace re_std
{
namespace internal
{


//==============================================================================
// 1.  THE OPTIONS OF A FIELD
//==============================================================================

    // format_spec
    //   struct: the options that <format>'s own types have.
    template<typename CharT>
    struct format_spec
    {
        CharT fill[4];       // the character that fills, in its code units
        int   fill_size;     // how many they are; 0 for a space
        int   width;         // the least columns
        int   precision;     // the precision, or -1
        int   width_id;      // the argument that is the width, or -1
        int   precision_id;  // the argument that is the precision, or -1
        char  align;         // '<', '^' or '>', or 0
        char  sign;          // '+', '-' or ' ', or 0
        char  type;          // the letter of the type, or 0
        bool  alternate;     // #
        bool  zero;          // 0
        bool  localized;     // L

        /**
         * @brief Makes one with no option.
         */
        constexpr
        format_spec() noexcept
            : fill{},
              fill_size(0),
              width(0),
              precision(-1),
              width_id(-1),
              precision_id(-1),
              align(0),
              sign(0),
              type(0),
              alternate(false),
              zero(false),
              localized(false)
        {}
    };


//==============================================================================
// 2.  READING THEM
//==============================================================================

    /**
     * @brief Reads a number that is not signed.
     *
     * @param[in,out] _at   where it begins; and then its end.
     * @param[in]     _end  the end of the format string.
     * @return it.
     * @throws format_error if it is no int.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    int
    format_parse_number(
        const CharT*& _at,
        const CharT*  _end
    )
    {
        int value = 0;

        while ( (_at != _end)  &&
                (*_at >= '0')  &&
                (*_at <= '9') )
        {
            const int figure = static_cast<int>(*_at - '0');

            if (value > ((numeric_limits<int>::max)() - figure) / 10)
            {
                internal::format_throw("format: a number too large");
            }

            value = (value * 10) + figure;
            ++_at;
        }

        return value;
    }

    /**
     * @brief Reads the number of an argument, or takes the next one where there
     *        is none.
     *
     * @param[in,out] _context  what is read.
     * @param[in,out] _at       where it begins; and then its end.
     * @param[in]     _end      the end of the format string.
     * @return the number.
     * @throws format_error if it is neither.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    int
    format_parse_id(
        basic_format_parse_context<CharT>& _context,
        const CharT*&                      _at,
        const CharT*                       _end
    )
    {
        if ( (_at == _end)  ||
             (*_at == '}')  ||
             (*_at == ':') )
        {
            return static_cast<int>(_context.next_arg_id());
        }

        if ( (*_at < '0') ||
             (*_at > '9') )
        {
            internal::format_throw("format: a brace with no argument after it");
        }

        int id = 0;

        // no number begins with a 0, but 0
        if (*_at == '0')
        {
            ++_at;
        }
        else
        {
            id = internal::format_parse_number(_at,
                                               _end);
        }

        _context.check_arg_id(static_cast<std::size_t>(id));

        return id;
    }

    /**
     * @brief Reads a width or a precision, which may be an argument.
     *
     * @param[in,out] _context  what is read.
     * @param[in,out] _at       where it begins; and then its end.
     * @param[in]     _end      the end of the format string.
     * @param[out]    _count    the number, if it is one.
     * @param[out]    _id       the argument's number, if it is one.
     * @throws format_error if it is neither.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_parse_count(
        basic_format_parse_context<CharT>& _context,
        const CharT*&                      _at,
        const CharT*                       _end,
        int&                               _count,
        int&                               _id
    )
    {
        if (*_at != '{')
        {
            _count = internal::format_parse_number(_at,
                                                   _end);

            return;
        }

        ++_at;
        _id = internal::format_parse_id(_context,
                                        _at,
                                        _end);

        if ( (_at == _end) ||
             (*_at != '}') )
        {
            internal::format_throw("format: a brace without its other");
        }

        ++_at;
        _context.check_dynamic_spec_integral(static_cast<std::size_t>(_id));

        return;
    }

    /**
     * @brief Tells which alignment a character is.
     *
     * @param[in] _character  the character.
     * @return '<', '^' or '>', or 0 if it is none.
     */
    template<typename CharT>
    constexpr
    char
    format_align_of(
        CharT _character
    ) noexcept
    {
        return (_character == '<')
                   ? '<'
                   : ((_character == '^') ? '^'
                                          : ((_character == '>') ? '>' : '\0'));
    }

    /**
     * @brief Reads an alignment, and the character that fills before it.
     *
     * @param[in,out] _at        where it begins; and then its end.
     * @param[in]     _end       the end of the format string.
     * @param[out]    _spec      the options.
     * @param[in]     _is_range  whether they are those of a range or of a
     *                           tuple, which no colon fills.
     * @throws format_error if the character may not fill.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_parse_align(
        const CharT*&       _at,
        const CharT*        _end,
        format_spec<CharT>& _spec,
        bool                _is_range = false
    )
    {
        // a colon before a > is the one before an element's options
        if ( (_at == _end)  ||
             ( (_is_range)  &&
               (*_at == ':') ) )
        {
            return;
        }

        const format_point first = internal::format_decode(_at,
                                                           _end);

        if ( (first.units < (_end - _at)) &&
             (internal::format_align_of(_at[first.units]) != 0) )
        {
            if ( (!first.valid)  ||
                 (*_at == '{')   ||
                 (*_at == '}') )
            {
                internal::format_throw("format: a character that may not fill");
            }

            // no character has more units than there is room for; the compiler
            // cannot know it
            for (int i = 0; ( (i < 4) && (i < first.units) ); ++i)
            {
                _spec.fill[i] = _at[i];
            }

            _spec.fill_size = first.units;
            _at            += first.units;
        }

        _spec.align = internal::format_align_of(*_at);

        if (_spec.align != 0)
        {
            ++_at;
        }

        return;
    }

    /**
     * @brief Reads a width, if there is one.
     *
     * @param[in,out] _context  what is read.
     * @param[in,out] _at       where it begins; and then its end.
     * @param[in]     _end      the end of the format string.
     * @param[out]    _spec     the options.
     * @throws format_error if it is wrong.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_parse_width(
        basic_format_parse_context<CharT>& _context,
        const CharT*&                      _at,
        const CharT*                       _end,
        format_spec<CharT>&                _spec
    )
    {
        if ( (_at != _end) &&
             ( (*_at == '{') ||
               ( (*_at >= '1') && (*_at <= '9') ) ) )
        {
            internal::format_parse_count(_context,
                                         _at,
                                         _end,
                                         _spec.width,
                                         _spec.width_id);
        }

        return;
    }


//==============================================================================
// 3.  WHAT A TYPE MAY HAVE
//==============================================================================

    /**
     * @brief Tells whether a letter is that of a type of integer.
     *
     * @param[in] _type  the letter.
     * @return true if it is.
     */
    constexpr
    bool
    format_is_integral(
        char _type
    ) noexcept
    {
        return ( (_type == 'd')  ||
                 (_type == 'x')  ||
                 (_type == 'X')  ||
                 (_type == 'b')  ||
                 (_type == 'B')  ||
                 (_type == 'o') );
    }

    /**
     * @brief Tells whether a letter is that of a type of floating-point number.
     *
     * @param[in] _type  the letter.
     * @return true if it is.
     */
    constexpr
    bool
    format_is_floating(
        char _type
    ) noexcept
    {
        return ( (_type == 'a')  ||
                 (_type == 'A')  ||
                 (_type == 'e')  ||
                 (_type == 'E')  ||
                 (_type == 'f')  ||
                 (_type == 'F')  ||
                 (_type == 'g')  ||
                 (_type == 'G') );
    }

    /**
     * @brief Asks that the options are such as an argument may have.
     *
     * @param[in] _spec  the options.
     * @param[in] _kind  what the argument is kept as.
     * @throws format_error if they are not.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_check_spec(
        const format_spec<CharT>& _spec,
        format_argument           _kind
    )
    {
        const char type      = _spec.type;
        bool       known     = (type == 0);
        bool       figures   = false;
        bool       zero      = false;
        bool       precision = false;
        bool       localized = true;

        switch (_kind)
        {
            case format_argument::boolean:
                figures = internal::format_is_integral(type);
                known   = ( (known)        ||
                            (type == 's')  ||
                            (figures) );
                break;

            case format_argument::character:
                figures = internal::format_is_integral(type);
                known   = ( (known)        ||
                            (type == 'c')  ||
                            (type == '?')  ||
                            (figures) );
                break;

            case format_argument::integer:
            case format_argument::unsigned_integer:
            case format_argument::long_integer:
            case format_argument::unsigned_long_integer:
                figures = (type != 'c');
                known   = ( (known)        ||
                            (type == 'c')  ||
                            (internal::format_is_integral(type)) );
                break;

            case format_argument::single:
            case format_argument::real:
            case format_argument::long_real:
                figures   = true;
                precision = true;
                known     = ( (known) ||
                              (internal::format_is_floating(type)) );
                break;

            case format_argument::c_string:
            case format_argument::text:
                precision = true;
                localized = false;
                known     = ( (known)        ||
                              (type == 's')  ||
                              (type == '?') );
                break;

            case format_argument::pointer:
                zero      = true;
                localized = false;
                known     = ( (known)        ||
                              (type == 'p')  ||
                              (type == 'P') );
                break;

            case format_argument::none:
            case format_argument::handle:
                break;
        }

        if (!known)
        {
            internal::format_throw(
                "format: a type that is not one of the argument's");
        }

        if ( (!figures) &&
             ( (_spec.sign != 0) ||
               (_spec.alternate) ) )
        {
            internal::format_throw("format: a sign or # for what is no number");
        }

        if ( (_spec.zero)  &&
             (!figures)    &&
             (!zero) )
        {
            internal::format_throw(
                "format: a 0 before the width of what is no number");
        }

        if ( (!precision) &&
             ( (_spec.precision >= 0) ||
               (_spec.precision_id >= 0) ) )
        {
            internal::format_throw("format: a precision for what has none");
        }

        if ( (!localized) &&
             (_spec.localized) )
        {
            internal::format_throw("format: an L for what no locale changes");
        }

        return;
    }

    /**
     * @brief Reads the options of one of <format>'s own types.
     *
     * @param[in,out] _context  what is read.
     * @param[out]    _spec     the options.
     * @param[in]     _kind     what the argument is kept as.
     * @return their end.
     * @throws format_error if they are wrong.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    const CharT*
    format_parse_spec(
        basic_format_parse_context<CharT>& _context,
        format_spec<CharT>&                _spec,
        format_argument                    _kind
    )
    {
        const CharT*       at  = _context.begin();
        const CharT* const end = _context.end();

        if ( (at == end) ||
             (*at == '}') )
        {
            return at;
        }

        internal::format_parse_align(at,
                                     end,
                                     _spec);

        if ( (at != end) &&
             ( (*at == '+')  ||
               (*at == '-')  ||
               (*at == ' ') ) )
        {
            _spec.sign = static_cast<char>(*at);
            ++at;
        }

        if ( (at != end) &&
             (*at == '#') )
        {
            _spec.alternate = true;
            ++at;
        }

        if ( (at != end) &&
             (*at == '0') )
        {
            _spec.zero = true;
            ++at;
        }

        internal::format_parse_width(_context,
                                     at,
                                     end,
                                     _spec);

        if ( (at != end) &&
             (*at == '.') )
        {
            ++at;

            if ( (at == end) ||
                 ( (*at != '{') &&
                   ( (*at < '0') ||
                     (*at > '9') ) ) )
            {
                internal::format_throw(
                    "format: a point with no precision after it");
            }

            internal::format_parse_count(_context,
                                         at,
                                         end,
                                         _spec.precision,
                                         _spec.precision_id);
        }

        if ( (at != end) &&
             (*at == 'L') )
        {
            _spec.localized = true;
            ++at;
        }

        // what is no letter of ASCII is the letter of no type
        if ( (at != end) &&
             (*at != '}') )
        {
            _spec.type = ( (*at > ' ') &&
                           (*at < 0x7F) )
                             ? static_cast<char>(*at)
                             : ' ';
            ++at;
        }

        if ( (at != end) &&
             (*at != '}') )
        {
            internal::format_throw(
                "format: options that are none, or in another order");
        }

        internal::format_check_spec(_spec,
                                    _kind);

        return at;
    }


//==============================================================================
// 4.  A WIDTH THAT IS AN ARGUMENT
//==============================================================================

    // format_counter
    //   struct: gives the value of an argument that is a width or a precision.
    struct format_counter
    {
        /**
         * @brief Gives an integer.
         *
         * @param[in] _value  it.
         * @return it.
         * @throws format_error if it is less than 0, or no int.
         */
        RE_STD_CONSTEXPR_CPP20
        int
        operator()(
            int _value
        ) const
        {
            if (_value < 0)
            {
                internal::format_throw(
                    "format: a width or a precision less than 0");
            }

            return (*this)(static_cast<unsigned long long>(_value));
        }

        /**
         * @brief Gives an integer.
         *
         * @param[in] _value  it.
         * @return it.
         * @throws format_error if it is less than 0, or no int.
         */
        RE_STD_CONSTEXPR_CPP20
        int
        operator()(
            long long _value
        ) const
        {
            if (_value < 0)
            {
                internal::format_throw(
                    "format: a width or a precision less than 0");
            }

            return (*this)(static_cast<unsigned long long>(_value));
        }

        /**
         * @brief Gives an integer.
         *
         * @param[in] _value  it.
         * @return it.
         * @throws format_error if it is no int.
         */
        RE_STD_CONSTEXPR_CPP20
        int
        operator()(
            unsigned int _value
        ) const
        {
            return (*this)(static_cast<unsigned long long>(_value));
        }

        /**
         * @brief Gives an integer.
         *
         * @param[in] _value  it.
         * @return it.
         * @throws format_error if it is no int.
         */
        RE_STD_CONSTEXPR_CPP20
        int
        operator()(
            unsigned long long _value
        ) const
        {
            const unsigned long long most =
                static_cast<unsigned long long>((numeric_limits<int>::max)());

            if (_value > most)
            {
                internal::format_throw(
                    "format: a width or a precision too large");
            }

            return static_cast<int>(_value);
        }

        /**
         * @brief Refuses what is no integer.
         *
         * @throws format_error, always.
         */
        template<typename Type>
        [[noreturn]]
        int
        operator()(
            const Type&
        ) const
        {
            internal::format_throw(
                "format: a width or a precision that is no integer");
        }
    };

    /**
     * @brief Gives the options with the width and the precision that are
     *        arguments.
     *
     * @param[in] _spec     the options.
     * @param[in] _context  the arguments.
     * @return them.
     * @throws format_error if one of them is there no more, or no integer that
     *         may be one.
     */
    template<typename CharT,
             typename Context>
    RE_STD_CONSTEXPR_CPP20
    format_spec<CharT>
    format_resolve(
        const format_spec<CharT>& _spec,
        const Context&            _context
    )
    {
        format_spec<CharT> spec = _spec;

        if (spec.width_id >= 0)
        {
            spec.width = _context.arg(static_cast<std::size_t>(spec.width_id))
                             .visit(format_counter());
        }

        if (spec.precision_id >= 0)
        {
            spec.precision =
                _context.arg(static_cast<std::size_t>(spec.precision_id))
                    .visit(format_counter());
        }

        return spec;
    }

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_SPEC_HPP
