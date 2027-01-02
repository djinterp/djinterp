/*******************************************************************************
* re_std [format]                                              format_string.hpp
*
* The first argument of format:
*   a format_string<Args...> is made of a literal, and from C++20 on it is
* checked as the program compiles: a brace without its other, an option its
* argument has not, or an argument that is not there stops the compiler. Below
* C++20 the string is checked when format reads it, which throws a format_error.
*
*   A STRING THAT IS NO CONSTANT goes through dynamic_format, or to vformat.
*
* HOW TO USE
* ----------
*   Include this header for re_std::format_string, which a function of a
* program's own takes to hand it on to format, part of re_std's <format>.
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
* path:      /include/re_std/cpp/format/format_string.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: THE CHECK OF A FORMAT STRING
    --------------------------------------
2.  A STRING THAT IS NOT KNOWN YET
    ------------------------------
3.  BASIC_FORMAT_STRING
    -------------------
*/

#ifndef RE_STD_FORMAT_STRING_HPP
#define RE_STD_FORMAT_STRING_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_arg.hpp"            // format_argument_of
#include "./format_parse_context.hpp"  // basic_format_parse_context
#include "./format_scan.hpp"           // format_scan
#include "./format_spec.hpp"           // format_spec, format_parse_spec
#include "./formatter.hpp"             // formatter
#include "./range_formatter.hpp"       // formatter, of ranges
#include "./tuple_formatter.hpp"       // formatter, of tuples
#include "../string_view/basic_string_view.hpp"     // basic_string_view
#include "../string_view/string_view_typedefs.hpp"  // string_view
#include "../type_traits/enable_if.hpp"             // enable_if
#include "../type_traits/is_convertible.hpp"        // is_convertible
#include "../type_traits/remove_cvref.hpp"          // remove_cvref
#include "../type_traits/type_identity.hpp"         // type_identity

// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: THE CHECK OF A FORMAT STRING
//==============================================================================

namespace internal
{

    /**
     * @brief Reads the options of an argument, as its formatter does.
     *
     * @param[in,out] _context  the options.
     * @return their end.
     * @throws format_error if they are wrong.
     */
    template<typename Type,
             typename CharT>
    RE_STD_CONSTEXPR_CPP20
    typename basic_format_parse_context<CharT>::iterator
    format_check_object(
        basic_format_parse_context<CharT>& _context
    )
    {
        formatter<Type, CharT> checked;

        return checked.parse(_context);
    }

    // format_checker
    //   struct: checks the fields of a format string.
    template<typename CharT>
    struct format_checker
    {
        // reader
        //   type: what reads the options of an argument.
        typedef typename basic_format_parse_context<CharT>::iterator (*reader)(
            basic_format_parse_context<CharT>&);

        basic_format_parse_context<CharT>& m_context;
        const format_argument*             m_kinds;
        const reader*                      m_readers;

        /**
         * @brief Takes a text, which is always right.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        text(
            const CharT*,
            const CharT*
        ) const noexcept
        {
            return;
        }

        /**
         * @brief Checks the options of an argument.
         *
         * @param[in] _id  its number, of which there is one.
         * @throws format_error if they are wrong.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        field(
            std::size_t _id
        ) const
        {
            if (m_kinds[_id] == format_argument::handle)
            {
                m_context.advance_to(m_readers[_id](m_context));
            }
            else
            {
                format_spec<CharT> spec;

                m_context.advance_to(internal::format_parse_spec(m_context,
                                                                 spec,
                                                                 m_kinds[_id]));
            }

            return;
        }
    };

    /**
     * @brief Checks a format string against the types of its arguments.
     *
     * @param[in] _format  the string.
     * @throws format_error if it is wrong.
     */
    template<typename    CharT,
             typename... Types>
    RE_STD_CONSTEXPR_CPP20
    void
    format_check(
        basic_string_view<CharT> _format
    )
    {
        static_assert(
            (format_all<format_is_written<Types, CharT>::value...>::value),
            "an argument is of a type that re_std::formatter is not there for, "
            "or whose formatter has no format that is const");

        typedef format_checker<CharT> checker;

        // one more, for an array may not be of none
        const format_argument kinds[sizeof...(Types) + 1] =
        {
            format_argument_of<Types, CharT>::value...,
            format_argument::none
        };
        const typename checker::reader readers[sizeof...(Types) + 1] =
        {
            &internal::format_check_object<Types, CharT>...,
            nullptr
        };

        basic_format_parse_context<CharT> context(_format,
                                                  kinds,
                                                  sizeof...(Types));
        checker                           taker = {context, kinds, readers};

        internal::format_scan(context,
                              taker);

        return;
    }

}  // internal


//==============================================================================
// 2.  A STRING THAT IS NOT KNOWN YET
//==============================================================================

// basic_dynamic_format_string
//   class: a format string that is read as the program runs, and not checked
// as it compiles.
template<typename CharT>
class basic_dynamic_format_string
{
public:
    /**
     * @brief Makes one.
     *
     * @param[in] _format  the string.
     */
    constexpr explicit
    basic_dynamic_format_string(
        basic_string_view<CharT> _format
    ) noexcept
        : m_format(_format)
    {}

#if !RE_STD_LANG_IS_CPP17_OR_HIGHER
    // below C++17 a function that gives one moves it
    basic_dynamic_format_string(basic_dynamic_format_string&&) = default;
#endif

    basic_dynamic_format_string(const basic_dynamic_format_string&) = delete;
    basic_dynamic_format_string& operator=(
        const basic_dynamic_format_string&) = delete;

    /**
     * @brief Gives the string.
     *
     * @note    re_std's own.
     *
     * @return it.
     */
    constexpr
    basic_string_view<CharT>
    get() const noexcept
    {
        return m_format;
    }

private:
    basic_string_view<CharT> m_format;
};

/**
 * @brief Has format take a string that is read as the program runs (C++26).
 *
 * @param[in] _format  the string.
 * @return what format takes for a format string.
 */
constexpr
basic_dynamic_format_string<char>
dynamic_format(
    string_view _format
) noexcept
{
    return basic_dynamic_format_string<char>(_format);
}

/**
 * @brief Has format take a string that is read as the program runs (C++26).
 *
 * @param[in] _format  the string.
 * @return what format takes for a format string.
 */
constexpr
basic_dynamic_format_string<wchar_t>
dynamic_format(
    wstring_view _format
) noexcept
{
    return basic_dynamic_format_string<wchar_t>(_format);
}

/**
 * @brief Has format take a string that is read as the program runs: the name
 *        that dynamic_format had before C++26 was done.
 *
 * @param[in] _format  the string.
 * @return what format takes for a format string.
 */
constexpr
basic_dynamic_format_string<char>
runtime_format(
    string_view _format
) noexcept
{
    return basic_dynamic_format_string<char>(_format);
}

/**
 * @brief Has format take a string that is read as the program runs: the name
 *        that dynamic_format had before C++26 was done.
 *
 * @param[in] _format  the string.
 * @return what format takes for a format string.
 */
constexpr
basic_dynamic_format_string<wchar_t>
runtime_format(
    wstring_view _format
) noexcept
{
    return basic_dynamic_format_string<wchar_t>(_format);
}


//==============================================================================
// 3.  BASIC_FORMAT_STRING
//==============================================================================

// basic_format_string
//   class: a format string for arguments of these types. From C++20 on it is
// checked against them as the program compiles.
template<typename    CharT,
         typename... Args>
class basic_format_string
{
public:
#if RE_STD_LANG_HAS_CONSTEVAL

    /**
     * @brief Checks a string, and stops the compiler if it is wrong.
     *
     * @param[in] _format  the string: a constant.
     */
    template<typename String,
             typename = typename enable_if
             <
                 is_convertible<const String&, basic_string_view<CharT> >::value
             >::type>
    consteval
    basic_format_string(
        const String& _format
    )
        : m_format(_format)
    {
        internal::format_check<CharT,
                               typename remove_cvref<Args>::type...>(m_format);
    }

#else

    /**
     * @brief Takes a string, which is checked when it is read.
     *
     * @param[in] _format  the string.
     */
    template<typename String,
             typename = typename enable_if
             <
                 is_convertible<const String&, basic_string_view<CharT> >::value
             >::type>
    constexpr
    basic_format_string(
        const String& _format
    )
        : m_format(_format)
    {}

#endif

    /**
     * @brief Takes a string that is not known yet.
     *
     * @param[in] _format  what dynamic_format gave.
     */
    constexpr
    basic_format_string(
        const basic_dynamic_format_string<CharT>& _format
    ) noexcept
        : m_format(_format.get())
    {}

    /**
     * @brief Gives the string.
     *
     * @return it.
     */
    constexpr
    basic_string_view<CharT>
    get() const noexcept
    {
        return m_format;
    }

private:
    basic_string_view<CharT> m_format;
};

// format_string, wformat_string
//   type: those of char and wchar_t, for a function that takes one and the
// arguments; which are deduced from the arguments alone.
template<typename... Args>
using format_string =
    basic_format_string<char, typename type_identity<Args>::type...>;
template<typename... Args>
using wformat_string =
    basic_format_string<wchar_t, typename type_identity<Args>::type...>;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_STRING_HPP
