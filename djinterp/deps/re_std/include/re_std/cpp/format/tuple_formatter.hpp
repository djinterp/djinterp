/*******************************************************************************
* re_std [format]                                            tuple_formatter.hpp
*
* How a pair or a tuple is written:
*   (1, "one"): its elements, each with no option, strings and characters
* between quotes. {:n} leaves the parentheses out, and {:m} writes a pair as 1:
* "one".
*
*   STD'S PAIR AND TUPLE ARE WRITTEN TOO, and so is every pair that has first
* and second.
*
* HOW TO USE
* ----------
*   Include this header, or <format>'s umbrella, to write pairs and tuples; part
* of re_std's <format>.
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
* path:      /include/re_std/cpp/format/tuple_formatter.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ELEMENTS OF A TUPLE
    -----------------------
2.  THE FORMATTER OF A TUPLE
    ------------------------
*/

#ifndef RE_STD_FORMAT_TUPLE_FORMATTER_HPP
#define RE_STD_FORMAT_TUPLE_FORMATTER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./formatter.hpp"        // formatter, formatter_chosen
#include "./range_formatter.hpp"  // format_marks, format_write_around
#include "./format_error.hpp"     // format_throw
#include "./format_spec.hpp"      // format_spec
#include "./format_traits.hpp"    // format_pair_of
#include "../string_view/basic_string_view.hpp"  // basic_string_view
#include "../tuple/tuple_get.hpp"                // get
#include "../type_traits/conditional.hpp"        // conditional
#include "../type_traits/remove_cvref.hpp"       // remove_cvref
#include "../type_traits/remove_reference.hpp"   // remove_reference

// std
#include <cstddef>  // size_t


namespace re_std
{
namespace internal
{


//==============================================================================
// 1.  THE ELEMENTS OF A TUPLE
//==============================================================================

namespace format_adl
{

    using re_std::get;

    /**
     * @brief Gives an element of a tuple, by the get beside its type.
     *
     * @param[in] _tuple  the tuple.
     * @return it.
     */
    template<std::size_t Index,
             typename    Tuple>
    RE_STD_CONSTEXPR_CPP20
    auto
    get_element(
        Tuple& _tuple
    ) -> decltype(get<Index>(_tuple))
    {
        return get<Index>(_tuple);
    }

}  // format_adl

    // format_element
    //   struct: gives an element: of a tuple.
    template<std::size_t Index,
             bool        IsPair>
    struct format_element
    {
        /**
         * @brief Gives it.
         *
         * @param[in] _tuple  the tuple.
         * @return it.
         */
        template<typename Tuple>
        static RE_STD_CONSTEXPR_CPP20
        auto
        of(
            Tuple& _tuple
        ) -> decltype(format_adl::get_element<Index>(_tuple))
        {
            return format_adl::get_element<Index>(_tuple);
        }
    };

    // format_element<0, true>
    //   struct: the first of a pair.
    template<>
    struct format_element<0, true>
    {
        /**
         * @brief Gives it.
         *
         * @param[in] _pair  the pair.
         * @return it.
         */
        template<typename Pair>
        static RE_STD_CONSTEXPR_CPP20
        auto
        of(
            Pair& _pair
        ) -> decltype((_pair.first))
        {
            return (_pair.first);
        }
    };

    // format_element<1, true>
    //   struct: the second of a pair.
    template<>
    struct format_element<1, true>
    {
        /**
         * @brief Gives it.
         *
         * @param[in] _pair  the pair.
         * @return it.
         */
        template<typename Pair>
        static RE_STD_CONSTEXPR_CPP20
        auto
        of(
            Pair& _pair
        ) -> decltype((_pair.second))
        {
            return (_pair.second);
        }
    };

    // format_elements
    //   struct: the formatters of a tuple's elements, from the one of a number
    // on: none.
    template<typename    CharT,
             bool        IsPair,
             std::size_t Index,
             typename... Types>
    struct format_elements
    {
        /**
         * @brief Reads no options.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        parse(
            basic_format_parse_context<CharT>&
        ) const noexcept
        {
            return;
        }

        /**
         * @brief Writes nothing.
         */
        template<typename Tuple,
                 typename Context>
        RE_STD_CONSTEXPR_CPP20
        void
        write(
            Tuple&,
            Context&,
            basic_string_view<CharT>
        ) const noexcept
        {
            return;
        }
    };

    // format_elements<CharT, IsPair, Index, First, Rest...>
    //   struct: one, and those after it.
    template<typename    CharT,
             bool        IsPair,
             std::size_t Index,
             typename    First,
             typename... Rest>
    struct format_elements<CharT, IsPair, Index, First, Rest...>
    {
        formatter<typename remove_cvref<First>::type,
                  CharT>                                   m_first;
        format_elements<CharT, IsPair, Index + 1, Rest...> m_rest;

        /**
         * @brief Has each read that there are no options; strings and
         *        characters stand between quotes then.
         *
         * @param[in,out] _context  the options.
         * @throws format_error if there are some.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        parse(
            basic_format_parse_context<CharT>& _context
        )
        {
            const auto at = m_first.parse(_context);

            if ( (at != _context.end()) &&
                 (*at != '}') )
            {
                internal::format_throw("format: options that no tuple has");
            }

            internal::format_set_debug(m_first,
                                       0);
            m_rest.parse(_context);

            return;
        }

        /**
         * @brief Writes each.
         *
         * @param[in]     _tuple      the tuple.
         * @param[in,out] _context    where to write.
         * @param[in]     _separator  what stands between them.
         */
        template<typename Tuple,
                 typename Context>
        RE_STD_CONSTEXPR_CPP20
        void
        write(
            Tuple&                   _tuple,
            Context&                 _context,
            basic_string_view<CharT> _separator
        ) const
        {
            if (Index != 0)
            {
                typename Context::iterator out = _context.out();

                out.sink().write(_separator.data(),
                                 _separator.size());
                _context.advance_to(out);
            }

            _context.advance_to(
                m_first.format(format_element<Index, IsPair>::of(_tuple),
                               _context));
            m_rest.write(_tuple,
                         _context,
                         _separator);

            return;
        }
    };

    // format_elements_of
    //   trait: the formatters of all elements of a pair or of a tuple, and
    // whether those that are const can be written.
    template<typename Tuple,
             typename CharT>
    struct format_elements_of;

    // format_elements_of<Tuple<Types...>, CharT>
    //   trait: they.
    template<template<typename...> class Tuple,
             typename...                 Types,
             typename                    CharT>
    struct format_elements_of<Tuple<Types...>, CharT>
    {
        // count
        //   constant: how many elements there are.
        static constexpr std::size_t count = sizeof...(Types);

        // takes_const
        //   constant: whether they can be written when they are const.
        static constexpr bool takes_const =
            format_all
            <
                format_takes
                <
                    const typename remove_reference<Types>::type,
                    CharT
                >::value...
            >::value;

        // type
        //   type: the formatters.
        typedef format_elements
        <
            CharT,
            format_pair_of<Tuple<Types...> >::value,
            0,
            Types...
        > type;
    };


//==============================================================================
// 2.  THE FORMATTER OF A TUPLE
//==============================================================================

    // formatter_chosen<Tuple, CharT, format_family::tuple>
    //   class: the formatter of a pair or of a tuple: its elements, between
    // parentheses and with commas.
    // | [[fill]align][width][m | n]
    template<typename Tuple,
             typename CharT>
    class formatter_chosen<Tuple, CharT, format_family::tuple>
    {
        typedef format_marks<CharT>              marks;
        typedef format_elements_of<Tuple, CharT> elements;

        // tuple_type
        //   type: Tuple, const or not.
        typedef typename conditional<elements::takes_const,
                                     const Tuple,
                                     Tuple>::type tuple_type;

    public:
        /**
         * @brief Makes one with (, ) and a comma.
         */
        RE_STD_CONSTEXPR_CPP20
        formatter_chosen()
            : m_elements(),
              m_spec(),
              m_separator(marks::comma, 2),
              m_open(marks::parentheses, 1),
              m_close(marks::parentheses + 1, 1)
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
            m_open  = _open;
            m_close = _close;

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
            const CharT*       at  = internal::format_parse_around(_context,
                                                                   m_spec);
            const CharT* const end = _context.end();

            if ( (at != end) &&
                 ( (*at == 'n') ||
                   (*at == 'm') ) )
            {
                if (*at == 'm')
                {
                    if (elements::count != 2)
                    {
                        internal::format_throw(
                            "format: an m for a tuple that is no pair");
                    }

                    set_separator(basic_string_view<CharT>(marks::colon, 2));
                }

                set_brackets(basic_string_view<CharT>(),
                             basic_string_view<CharT>());
                ++at;
            }

            if ( (at != end) &&
                 (*at != '}') )
            {
                internal::format_throw("format: options that no tuple has");
            }

            _context.advance_to(at);
            m_elements.parse(_context);

            return at;
        }

        /**
         * @brief Writes a pair or a tuple.
         *
         * @param[in]     _tuple    it.
         * @param[in,out] _context  where to write.
         * @return the iterator behind it.
         * @throws format_error if a width that is an argument is wrong.
         */
        template<typename Context>
        RE_STD_CONSTEXPR_CPP20
        typename Context::iterator
        format(
            tuple_type& _tuple,
            Context&    _context
        ) const
        {
            return internal::format_write_around(m_spec,
                                                 *this,
                                                 _tuple,
                                                 _context);
        }

        /**
         * @brief Writes it without its width.
         *
         * @param[in]     _tuple    it.
         * @param[in,out] _context  where to write.
         * @return the iterator behind it.
         */
        template<typename Context>
        RE_STD_CONSTEXPR_CPP20
        typename Context::iterator
        write_all(
            tuple_type& _tuple,
            Context&    _context
        ) const
        {
            typename Context::iterator out = _context.out();

            out.sink().write(m_open.data(),
                             m_open.size());
            _context.advance_to(out);
            m_elements.write(_tuple,
                             _context,
                             m_separator);
            out = _context.out();
            out.sink().write(m_close.data(),
                             m_close.size());

            return out;
        }

    private:
        typename elements::type  m_elements;
        format_spec<CharT>       m_spec;
        basic_string_view<CharT> m_separator;
        basic_string_view<CharT> m_open;
        basic_string_view<CharT> m_close;
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_TUPLE_FORMATTER_HPP
