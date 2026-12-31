/*******************************************************************************
* re_std [format]                                                  formatter.hpp
*
* How a type is written:
*   formatter<Type> reads the options of a field in parse, and writes a value by
* them in format. It is there for bool, the characters, the integers, the
* floating-point types, strings, and pointers to void; and, by the headers
* range_formatter.hpp and tuple_formatter.hpp, for ranges, pairs and tuples.
*
*   STD'S TYPES HAVE ONE TOO: std::string, std::vector and std::tuple are known
* by what they have.
*
* HOW TO USE
* ----------
*   Include this header, or <format>'s umbrella, for re_std::formatter, and
* specialise it for a type of a program's own; most derive from one that is
* there:
*
*   template<>
*   struct re_std::formatter<color>
*       : re_std::formatter<re_std::string_view>
*   {
*       auto format(color _color, re_std::format_context& _context) const
*       {
*           return re_std::formatter<re_std::string_view>::format(
*               name_of(_color), _context);
*       }
*   };
*
*   format is const, and parse is constexpr from C++20 on, where the compiler
* reads the options.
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
* path:      /include/re_std/cpp/format/formatter.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: THE FORMATTERS OF EACH FAMILY
    ---------------------------------------
2.  FORMATTER
    ---------
3.  ENABLE_NONLOCKING_FORMATTER_OPTIMIZATION
    ----------------------------------------
*/

#ifndef RE_STD_FORMAT_FORMATTER_HPP
#define RE_STD_FORMAT_FORMATTER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_arg.hpp"            // basic_format_arg
#include "./format_parse_context.hpp"  // basic_format_parse_context
#include "./format_spec.hpp"           // format_spec
#include "./format_traits.hpp"         // format_family_of
#include "./format_write.hpp"          // format_write_value
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../type_traits/remove_cvref.hpp"       // remove_cvref


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: THE FORMATTERS OF EACH FAMILY
//==============================================================================

namespace internal
{

    // formatter_chosen
    //   class: the formatter of a type, by its family. Those of ranges and of
    // tuples are in headers of their own.
    template<typename      Type,
             typename      CharT,
             format_family Family>
    class formatter_chosen;

    // formatter_chosen<Type, CharT, format_family::none>
    //   class: none: it can be neither made nor copied.
    template<typename Type,
             typename CharT>
    class formatter_chosen<Type, CharT, format_family::none>
    {
    public:
        formatter_chosen() = delete;
        formatter_chosen(const formatter_chosen&) = delete;
        formatter_chosen& operator=(const formatter_chosen&) = delete;
    };

    // formatter_chosen<Type, CharT, format_family::kept>
    //   class: that of one of <format>'s own types.
    template<typename Type,
             typename CharT>
    class formatter_chosen<Type, CharT, format_family::kept>
    {
    public:
        /**
         * @brief Reads the options.
         *
         * @param[in,out] _context  the options.
         * @return their end.
         * @throws format_error if they are wrong.
         */
        RE_STD_CONSTEXPR_CPP20
        typename basic_format_parse_context<CharT>::iterator
        parse(
            basic_format_parse_context<CharT>& _context
        )
        {
            typedef format_argument_of<Type, CharT> kind;

            return internal::format_parse_spec(_context,
                                               m_spec,
                                               kind::value);
        }

        /**
         * @brief Writes a value.
         *
         * @param[in]     _value    the value.
         * @param[in,out] _context  where to write.
         * @return the iterator behind it.
         * @throws format_error if a width or a precision that is an argument is
         *         wrong.
         */
        template<typename Context>
        RE_STD_CONSTEXPR_CPP20
        typename Context::iterator
        format(
            const Type& _value,
            Context&    _context
        ) const
        {
            typedef format_argument_of<Type, CharT> kind;

            typename Context::iterator out = _context.out();

            internal::format_write_value(
                out.sink(),
                internal::format_resolve(m_spec, _context),
                internal::format_keep<CharT>(_value,
                                             format_kind_c<kind::value>()),
                _context.asked_locale());

            return out;
        }

    protected:
        format_spec<CharT> m_spec;
    };

    // formatter_chosen<Type, CharT, format_family::character>
    //   class: that of a character or a string, which has the type ?.
    template<typename Type,
             typename CharT>
    class formatter_chosen<Type, CharT, format_family::character>
        : public formatter_chosen<Type, CharT, format_family::kept>
    {
    public:
        /**
         * @brief Sets the type ?, which writes between quotes.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        set_debug_format() noexcept
        {
            this->m_spec.type = '?';

            return;
        }
    };

    // formatter_chosen<Type, CharT, format_family::reference>
    //   class: that of what stands for a bool.
    template<typename Type,
             typename CharT>
    class formatter_chosen<Type, CharT, format_family::reference>
        : private formatter_chosen<bool, CharT, format_family::kept>
    {
        typedef formatter_chosen<bool, CharT, format_family::kept> base;

    public:
        using base::parse;

        /**
         * @brief Writes the bool.
         *
         * @param[in]     _value    what stands for it.
         * @param[in,out] _context  where to write.
         * @return the iterator behind it.
         * @throws format_error if a width that is an argument is wrong.
         */
        template<typename Context>
        RE_STD_CONSTEXPR_CPP20
        typename Context::iterator
        format(
            const Type& _value,
            Context&    _context
        ) const
        {
            return base::format(static_cast<bool>(_value),
                                _context);
        }
    };

}  // internal


//==============================================================================
// 2.  FORMATTER
//==============================================================================

// formatter
//   class: how a value of a type is written: parse reads the options of a
// field, and format writes a value by them. It is there for <format>'s own
// types, and for ranges, pairs and tuples of what it is there for; a program
// specialises it for its own.
template<typename Type,
         typename CharT>
struct formatter
    : internal::formatter_chosen
      <
          Type,
          CharT,
          internal::format_family_of<Type, CharT>::value
      >
{
};


//==============================================================================
// 3.  ENABLE_NONLOCKING_FORMATTER_OPTIMIZATION
//==============================================================================

namespace internal
{

    // format_is_quick
    //   trait: whether to write a Type can neither wait for a lock nor write
    // elsewhere: whether it is one of <format>'s own types.
    template<typename Type,
             format_family Family = format_family_of<Type, char>::value,
             format_family Wide   = format_family_of<Type, wchar_t>::value>
    struct format_is_quick
        : integral_constant
          <
              bool,
              (Family == format_family::kept)       ||
              (Family == format_family::character)  ||
              (Family == format_family::reference)  ||
              (Wide == format_family::character)
          >
    {
    };

    // format_are_quick
    //   trait: whether all elements of a pair or of a tuple are such.
    template<typename Tuple>
    struct format_are_quick;

    // format_are_quick<Tuple<Types...>>
    //   trait: whether they are.
    template<template<typename...> class Tuple,
             typename...                 Types>
    struct format_are_quick<Tuple<Types...> >
        : format_all
          <
              format_is_quick<typename remove_cvref<Types>::type>::value...
          >
    {
    };

    // format_is_quick<Type, format_family::tuple, Wide>
    //   trait: that of a pair or of a tuple.
    template<typename      Type,
             format_family Wide>
    struct format_is_quick<Type, format_family::tuple, Wide>
        : format_are_quick<Type>
    {
    };

}  // internal

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // enable_nonlocking_formatter_optimization
    //   constant: whether <print> may write a Type straight to a stream it has
    // locked. A program specialises it for a type of its own whose formatter
    // waits for no lock.
    template<typename Type>
    constexpr bool enable_nonlocking_formatter_optimization =
        internal::format_is_quick<Type>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_FORMATTER_HPP
