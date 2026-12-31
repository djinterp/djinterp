/*******************************************************************************
* re_std [format]                                                formattable.hpp
*
* Whether a type can be written, as a concept (C++20):
*   formattable<Type, CharT> holds where re_std::formatter is there for Type and
* has what a formatter has to have: a parse that gives an iterator of the
* options, and a format, const, that gives one of the context.
*
* HOW TO USE
* ----------
*   Include this header for re_std::formattable, part of re_std's <format>.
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
* requires:  C++20 <--> C++26
* path:      /include/re_std/cpp/format/formattable.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_FORMAT_FORMATTABLE_HPP
#define RE_STD_FORMAT_FORMATTABLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

#include "./format_context.hpp"        // basic_format_context
#include "./format_parse_context.hpp"  // basic_format_parse_context
#include "./formatter.hpp"             // formatter
#include "../concepts/same_as.hpp"               // same_as
#include "../concepts/semiregular.hpp"           // semiregular
#include "../type_traits/remove_const.hpp"       // remove_const
#include "../type_traits/remove_reference.hpp"   // remove_reference


namespace re_std
{
namespace internal
{

    // formattable_with
    //   concept: whether a formatter can write a Type to a Context.
    template<typename Type,
             typename Context,
             typename Formatter = typename Context::template formatter_type<
                 typename remove_const<Type>::type> >
    concept formattable_with =
        semiregular<Formatter> &&
        requires(
            Formatter&       _formatter,
            const Formatter& _writer,
            Type&&           _value,
            Context&         _context,
            basic_format_parse_context
            <
                typename Context::char_type
            >&               _options
        )
        {
            { _formatter.parse(_options) }
                -> same_as<typename basic_format_parse_context
                           <
                               typename Context::char_type
                           >::iterator>;
            { _writer.format(_value, _context) }
                -> same_as<typename Context::iterator>;
        };

}  // internal

// formattable
//   concept: whether format can write a Type, among characters of CharT.
template<typename Type,
         typename CharT>
concept formattable =
    internal::formattable_with
    <
        typename remove_reference<Type>::type,
        basic_format_context<internal::format_sink_iterator<CharT>,
                             CharT>
    >;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_FORMATTABLE_HPP
