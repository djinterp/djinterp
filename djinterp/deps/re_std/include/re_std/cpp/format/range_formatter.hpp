/*******************************************************************************
* re_std [format]                                            range_formatter.hpp
*
* How a range is written:
*   [1, 2, 3], or {1, 2, 3} for a set and {1: 2} for a map; and its elements by
* the options after a second colon, {::x} for hexadecimal ones. Strings and
* characters among them stand between quotes, if there are no such options.
*
*   range_formatter is what a program derives from to write a range of its own.
*
* HOW TO USE
* ----------
*   Include this header, or <format>'s umbrella, to write ranges; part of
* re_std's <format>.
*
*   re_std::format("{::02x}", bytes);   // [0a, ff]
*   re_std::format("{:n}", numbers);    // 1, 2, 3
*   re_std::format("{:s}", letters);    // abc, of a range of characters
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
* path:      /include/re_std/cpp/format/range_formatter.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: WHAT STANDS AROUND ELEMENTS
    -------------------------------------
2.  RANGE_FORMATTER
    ---------------
3.  INTERNAL: THE FORMATTER OF A RANGE
    ----------------------------------
*/

#ifndef RE_STD_FORMAT_RANGE_FORMATTER_HPP
#define RE_STD_FORMAT_RANGE_FORMATTER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./formatter.hpp"      // formatter, formatter_chosen
#include "./format_context.hpp"  // basic_format_context
#include "./format_error.hpp"    // format_throw
#include "./format_sink.hpp"     // format_string_sink
#include "./format_spec.hpp"     // format_spec
#include "./format_traits.hpp"   // range_format, format_range_of
#include "./format_write.hpp"    // format_write_words
#include "../string/basic_string.hpp"            // basic_string
#include "../string_view/basic_string_view.hpp"  // basic_string_view
#include "../type_traits/conditional.hpp"        // conditional
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../type_traits/is_same.hpp"            // is_same


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: WHAT STANDS AROUND ELEMENTS
//==============================================================================

namespace internal
{

    // format_marks
    //   struct: the marks that ranges and tuples are written with.
    template<typename CharT>
    struct format_marks
    {
        // comma, colon, brackets, braces, parentheses
        //   constant: they, those that open before those that close.
        static constexpr CharT comma[2]       = {',', ' '};
        static constexpr CharT colon[2]       = {':', ' '};
        static constexpr CharT brackets[2]    = {'[', ']'};
        static constexpr CharT braces[2]      = {'{', '}'};
        static constexpr CharT parentheses[2] = {'(', ')'};
    };

#if !RE_STD_LANG_IS_CPP17_OR_HIGHER
    // the definitions that a constant of a class needs below C++17
    template<typename CharT>
    constexpr CharT format_marks<CharT>::comma[2];

    template<typename CharT>
    constexpr CharT format_marks<CharT>::colon[2];

    template<typename CharT>
    constexpr CharT format_marks<CharT>::brackets[2];

    template<typename CharT>
    constexpr CharT format_marks<CharT>::braces[2];

    template<typename CharT>
    constexpr CharT format_marks<CharT>::parentheses[2];
#endif

    /**
     * @brief Sets the type ? in a formatter that has it.
     *
     * @param[in,out] _formatter  the formatter.
     */
    template<typename Formatter>
    RE_STD_CONSTEXPR_CPP20
    auto
    format_set_debug(
        Formatter& _formatter,
        int
    ) -> decltype(static_cast<void>(_formatter.set_debug_format()))
    {
        _formatter.set_debug_format();

        return;
    }

    /**
     * @brief Does nothing with a formatter that has no type ?.
     */
    template<typename Formatter>
    RE_STD_CONSTEXPR_CPP20
    void
    format_set_debug(
        Formatter&,
        long
    ) noexcept
    {
        return;
    }

    /**
     * @brief Reads the width of a range or of a tuple, and what fills it.
     *
     * @param[in,out] _context  the options.
     * @param[out]    _spec     they.
     * @return their end.
     * @throws format_error if they are wrong.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    const CharT*
    format_parse_around(
        basic_format_parse_context<CharT>& _context,
        format_spec<CharT>&                _spec
    )
    {
        const CharT*       at  = _context.begin();
        const CharT* const end = _context.end();

        if ( (at != end) &&
             (*at != '}') )
        {
            internal::format_parse_align(at,
                                         end,
                                         _spec,
                                         true);
            internal::format_parse_width(_context,
                                         at,
                                         end,
                                         _spec);
        }

        return at;
    }

    /**
     * @brief Writes what a formatter writes, filled to a width.
     *
     * @param[in]     _spec       the options.
     * @param[in]     _formatter  what writes: write_all of it does.
     * @param[in]     _value      what it writes.
     * @param[in,out] _context    where to write.
     * @return the iterator behind it.
     */
    template<typename CharT,
             typename Formatter,
             typename Value,
             typename Context>
    RE_STD_CONSTEXPR_CPP20
    typename Context::iterator
    format_write_around(
        const format_spec<CharT>& _spec,
        const Formatter&          _formatter,
        Value&                    _value,
        Context&                  _context
    )
    {
        const format_spec<CharT> spec = internal::format_resolve(_spec,
                                                                 _context);

        if (spec.width <= 0)
        {
            return _formatter.write_all(_value,
                                        _context);
        }

        typedef typename Context::iterator iterator;

        format_string_sink<CharT> written;
        Context                   inner(iterator(written),
                                        _context.args(),
                                        _context.asked_locale());
        iterator                  out = _context.out();

        _formatter.write_all(_value,
                             inner);
        internal::format_write_words(out.sink(),
                                     spec,
                                     written.view());

        return out;
    }

}  // internal


//==============================================================================
// 2.  RANGE_FORMATTER
//==============================================================================

// range_formatter
//   class: how a range of Type is written: its elements, between brackets and
// with commas.
// | [[fill]align][width][n][m | s | ?s][:options of an element]
template<typename Type,
         typename CharT = char>
class range_formatter
{
    typedef internal::format_marks<CharT> marks;

public:
    /**
     * @brief Makes one with [, ] and a comma.
     */
    RE_STD_CONSTEXPR_CPP20
    range_formatter()
        : m_underlying(),
          m_spec(),
          m_separator(marks::comma, 2),
          m_open(marks::brackets, 1),
          m_close(marks::brackets + 1, 1),
          m_kind('\0')
    {}

    /**
     * @brief Sets what stands between the elements.
     *
     * @param[in] _separator  the string; it has to be there as long as the
     *                        formatter is.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    set_separator(
        basic_string_view<CharT> _separator
    ) noexcept
    {
        m_separator = _separator;

        return;
    }

    /**
     * @brief Sets what stands around them.
     *
     * @param[in] _open   what stands before them.
     * @param[in] _close  what stands after them; both have to be there as long
     *                    as the formatter is.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    set_brackets(
        basic_string_view<CharT> _open,
        basic_string_view<CharT> _close
    ) noexcept
    {
        m_open  = _open;
        m_close = _close;

        return;
    }

    /**
     * @brief Gives the formatter of an element.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    formatter<Type, CharT>&
    underlying() noexcept
    {
        return m_underlying;
    }

    /**
     * @brief Gives the formatter of an element.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    const formatter<Type, CharT>&
    underlying() const noexcept
    {
        return m_underlying;
    }

    /**
     * @brief Reads the options.
     *
     * @param[in,out] _context  they.
     * @return their end.
     * @throws format_error if they are wrong.
     */
    RE_STD_CONSTEXPR_CPP20
    typename basic_format_parse_context<CharT>::iterator
    parse(
        basic_format_parse_context<CharT>& _context
    )
    {
        const CharT*       at  = internal::format_parse_around(_context,
                                                               m_spec);
        const CharT* const end = _context.end();

        const bool is_bare = ( (at != end) &&
                               (*at == 'n') );

        if (is_bare)
        {
            set_brackets(basic_string_view<CharT>(),
                         basic_string_view<CharT>());
            ++at;
        }

        if ( (at != end) &&
             (*at == 'm') )
        {
            m_set_map(m_underlying,
                      integral_constant
                      <
                          bool,
                          internal::format_is_couple<Type>::value
                      >());

            if (!is_bare)
            {
                set_brackets(basic_string_view<CharT>(marks::braces, 1),
                             basic_string_view<CharT>(marks::braces + 1, 1));
            }

            set_separator(basic_string_view<CharT>(marks::comma, 2));
            ++at;
        }
        else if ( (at != end) &&
                  ( (*at == 's') ||
                    (*at == '?') ) )
        {
            m_kind = static_cast<char>(*at);

            if (*at == '?')
            {
                ++at;
            }

            if ( (at == end)                     ||
                 (*at != 's')                    ||
                 (!is_same<Type, CharT>::value)  ||
                 (is_bare) )
            {
                internal::format_throw("format: a range that is no string");
            }

            ++at;
        }

        if ( (at != end)   &&
             (*at == ':')  &&
             (m_kind == '\0') )
        {
            ++at;
        }
        else if ( (at != end) &&
                  (*at != '}') )
        {
            internal::format_throw("format: options that no range has");
        }
        else if (m_kind == '\0')
        {
            internal::format_set_debug(m_underlying,
                                       0);
        }

        _context.advance_to(at);

        return m_underlying.parse(_context);
    }

    /**
     * @brief Writes a range.
     *
     * @param[in]     _range    the range, whose elements are of Type.
     * @param[in,out] _context  where to write.
     * @return the iterator behind it.
     * @throws format_error if a width that is an argument is wrong.
     */
    template<typename Range,
             typename Context>
    RE_STD_CONSTEXPR_CPP20
    typename Context::iterator
    format(
        Range&&  _range,
        Context& _context
    ) const
    {
        return internal::format_write_around(m_spec,
                                             *this,
                                             _range,
                                             _context);
    }

    /**
     * @brief Writes a range without its width.
     *
     * @note    re_std's own.
     *
     * @param[in]     _range    the range.
     * @param[in,out] _context  where to write.
     * @return the iterator behind it.
     */
    template<typename Range,
             typename Context>
    RE_STD_CONSTEXPR_CPP20
    typename Context::iterator
    write_all(
        Range&   _range,
        Context& _context
    ) const
    {
        if (m_kind != '\0')
        {
            return m_write_string(_range,
                                  _context,
                                  is_same<Type, CharT>());
        }

        typename Context::iterator out      = _context.out();
        bool                       is_first = true;
        auto                       at       = internal::format_begin(_range);
        const auto                 end      = internal::format_end(_range);

        out.sink().write(m_open.data(),
                         m_open.size());

        for (; at != end; ++at)
        {
            if (!is_first)
            {
                out.sink().write(m_separator.data(),
                                 m_separator.size());
            }

            is_first = false;
            _context.advance_to(out);

            auto&& element = *at;

            out = m_underlying.format(element,
                                      _context);
        }

        out.sink().write(m_close.data(),
                         m_close.size());

        return out;
    }

private:
    formatter<Type, CharT>       m_underlying;
    internal::format_spec<CharT> m_spec;
    basic_string_view<CharT>     m_separator;
    basic_string_view<CharT>     m_open;
    basic_string_view<CharT>     m_close;
    char                         m_kind;       // 's', '?' for ?s, or 0

    /**
     * @brief Writes pairs as those of a map: key: value.
     *
     * @param[in,out] _pairs  the formatter of the pairs. It is a parameter of a
     *                        template, as a formatter of anything else does not
     *                        have what is asked of it here.
     */
    template<typename Formatter>
    static RE_STD_CONSTEXPR_CPP20
    void
    m_set_map(
        Formatter& _pairs,
        true_type
    )
    {
        _pairs.set_brackets(basic_string_view<CharT>(),
                            basic_string_view<CharT>());
        _pairs.set_separator(basic_string_view<CharT>(marks::colon, 2));

        return;
    }

    /**
     * @brief Refuses to write as a map what is not of pairs.
     *
     * @throws format_error, always.
     */
    template<typename Formatter>
    [[noreturn]]
    static
    void
    m_set_map(
        Formatter&,
        false_type
    )
    {
        internal::format_throw("format: a map whose elements are no pairs");
    }

    /**
     * @brief Writes a range of characters as a string.
     *
     * @param[in]     _range    the range.
     * @param[in,out] _context  where to write.
     * @return the iterator behind it.
     */
    template<typename Range,
             typename Context>
    RE_STD_CONSTEXPR_CPP20
    typename Context::iterator
    m_write_string(
        Range&   _range,
        Context& _context,
        true_type
    ) const
    {
        basic_string<CharT>          text;
        internal::format_spec<CharT> spec;
        typename Context::iterator   out = _context.out();
        auto                         at  = internal::format_begin(_range);
        const auto                   end = internal::format_end(_range);

        for (; at != end; ++at)
        {
            text.push_back(*at);
        }

        spec.type = m_kind;
        internal::format_write_value(
            out.sink(),
            spec,
            basic_string_view<CharT>(text.data(), text.size()),
            _context.asked_locale());

        return out;
    }

    /**
     * @brief Writes nothing: parse refused to.
     *
     * @param[in,out] _context  where nothing is written.
     * @return its iterator.
     */
    template<typename Range,
             typename Context>
    RE_STD_CONSTEXPR_CPP20
    typename Context::iterator
    m_write_string(
        Range&,
        Context& _context,
        false_type
    ) const
    {
        return _context.out();
    }
};


//==============================================================================
// 3.  INTERNAL: THE FORMATTER OF A RANGE
//==============================================================================

namespace internal
{

    // formatter_of_range
    //   class: the formatter of a range, by how it is written: as a sequence.
    template<typename     Type,
             typename     CharT,
             range_format Kind>
    class formatter_of_range
        : public range_formatter<Type, CharT>
    {
    };

    // formatter_of_range<Type, CharT, range_format::set>
    //   class: that of a set, between braces.
    template<typename Type,
             typename CharT>
    class formatter_of_range<Type, CharT, range_format::set>
        : public range_formatter<Type, CharT>
    {
        typedef format_marks<CharT> marks;

    public:
        /**
         * @brief Makes one with braces.
         */
        RE_STD_CONSTEXPR_CPP20
        formatter_of_range()
        {
            this->set_brackets(basic_string_view<CharT>(marks::braces, 1),
                               basic_string_view<CharT>(marks::braces + 1, 1));
        }
    };

    // formatter_of_range<Type, CharT, range_format::map>
    //   class: that of a map, between braces and with colons.
    template<typename Type,
             typename CharT>
    class formatter_of_range<Type, CharT, range_format::map>
        : public range_formatter<Type, CharT>
    {
        typedef format_marks<CharT> marks;

    public:
        /**
         * @brief Makes one with braces and colons.
         */
        RE_STD_CONSTEXPR_CPP20
        formatter_of_range()
        {
            this->set_brackets(basic_string_view<CharT>(marks::braces, 1),
                               basic_string_view<CharT>(marks::braces + 1, 1));
            this->underlying().set_brackets(basic_string_view<CharT>(),
                                            basic_string_view<CharT>());
            this->underlying().set_separator(
                basic_string_view<CharT>(marks::colon, 2));
        }
    };

    // formatter_of_text
    //   class: the formatter of a range of characters that is written as the
    // string they are.
    template<typename CharT,
             bool     IsDebug>
    class formatter_of_text
    {
    public:
        /**
         * @brief Reads the options, which are those of a string.
         *
         * @param[in,out] _context  they.
         * @return their end.
         * @throws format_error if they are wrong.
         */
        RE_STD_CONSTEXPR_CPP20
        typename basic_format_parse_context<CharT>::iterator
        parse(
            basic_format_parse_context<CharT>& _context
        )
        {
            const CharT* const end = m_underlying.parse(_context);

            if (IsDebug)
            {
                m_underlying.set_debug_format();
            }

            return end;
        }

        /**
         * @brief Writes the range.
         *
         * @param[in]     _range    the range.
         * @param[in,out] _context  where to write.
         * @return the iterator behind it.
         */
        template<typename Range,
                 typename Context>
        RE_STD_CONSTEXPR_CPP20
        typename Context::iterator
        format(
            Range&&  _range,
            Context& _context
        ) const
        {
            basic_string<CharT> text;
            auto                at  = internal::format_begin(_range);
            const auto          end = internal::format_end(_range);

            for (; at != end; ++at)
            {
                text.push_back(*at);
            }

            return m_underlying.format(
                basic_string_view<CharT>(text.data(), text.size()),
                _context);
        }

    private:
        formatter<basic_string_view<CharT>, CharT> m_underlying;
    };

    // formatter_of_range<Type, CharT, range_format::string>
    //   class: that of a range that is a string.
    template<typename Type,
             typename CharT>
    class formatter_of_range<Type, CharT, range_format::string>
        : public formatter_of_text<CharT, false>
    {
    };

    // formatter_of_range<Type, CharT, range_format::debug_string>
    //   class: that of one that is a string between quotes.
    template<typename Type,
             typename CharT>
    class formatter_of_range<Type, CharT, range_format::debug_string>
        : public formatter_of_text<CharT, true>
    {
    };

    // formatter_chosen<Range, CharT, format_family::range>
    //   class: the formatter of a range. It takes the range const where the
    // elements of a const one can be written.
    template<typename Range,
             typename CharT>
    class formatter_chosen<Range, CharT, format_family::range>
    {
        // range_type
        //   type: Range, const or not.
        typedef typename conditional
        <
            format_range_written<const Range, CharT>::value,
            const Range,
            Range
        >::type range_type;

        // underlying_type
        //   type: what writes it.
        typedef formatter_of_range
        <
            typename format_range_of<range_type>::type,
            CharT,
            format_kind_said<Range>::value
        > underlying_type;

    public:
        /**
         * @brief Sets what stands between the elements.
         *
         * @param[in] _separator  the string; it has to be there as long as the
         *                        formatter is.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        set_separator(
            basic_string_view<CharT> _separator
        ) noexcept
        {
            m_underlying.set_separator(_separator);

            return;
        }

        /**
         * @brief Sets what stands around them.
         *
         * @param[in] _open   what stands before them.
         * @param[in] _close  what stands after them; both have to be there as
         *                    long as the formatter is.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        set_brackets(
            basic_string_view<CharT> _open,
            basic_string_view<CharT> _close
        ) noexcept
        {
            m_underlying.set_brackets(_open,
                                      _close);

            return;
        }

        /**
         * @brief Reads the options.
         *
         * @param[in,out] _context  they.
         * @return their end.
         * @throws format_error if they are wrong.
         */
        RE_STD_CONSTEXPR_CPP20
        typename basic_format_parse_context<CharT>::iterator
        parse(
            basic_format_parse_context<CharT>& _context
        )
        {
            return m_underlying.parse(_context);
        }

        /**
         * @brief Writes a range.
         *
         * @param[in]     _range    the range.
         * @param[in,out] _context  where to write.
         * @return the iterator behind it.
         * @throws format_error if a width that is an argument is wrong.
         */
        template<typename Context>
        RE_STD_CONSTEXPR_CPP20
        typename Context::iterator
        format(
            range_type& _range,
            Context&    _context
        ) const
        {
            return m_underlying.format(_range,
                                       _context);
        }

    private:
        underlying_type m_underlying;
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_RANGE_FORMATTER_HPP
