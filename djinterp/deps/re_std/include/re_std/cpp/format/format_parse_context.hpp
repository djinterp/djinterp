/*******************************************************************************
* re_std [format]                                       format_parse_context.hpp
*
* What a formatter reads its options from:
*   basic_format_parse_context is the rest of a format string, from after the
* colon of a field on. A formatter's parse reads its options from begin(), and
* returns where they end: at the field's closing brace. A width or a precision
* may be an argument too, {} or {3}, which next_arg_id and check_arg_id give and
* take; a format string numbers all its arguments or none.
*
*   FROM C++20 IT IS READ AS THE PROGRAM COMPILES, and then the context knows
* what each argument is: check_dynamic_spec, C++26's, asks.
*
* HOW TO USE
* ----------
*   Include this header for re_std::format_parse_context, which a formatter of a
* program's own takes, part of re_std's <format>.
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
* path:      /include/re_std/cpp/format/format_parse_context.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: THE KINDS OF ARGUMENT
    -------------------------------
2.  BASIC_FORMAT_PARSE_CONTEXT
    --------------------------
*/

#ifndef RE_STD_FORMAT_PARSE_CONTEXT_HPP
#define RE_STD_FORMAT_PARSE_CONTEXT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_error.hpp"  // format_throw
#include "../string_view/basic_string_view.hpp"  // basic_string_view

// std
#include <cstddef>  // size_t, ptrdiff_t


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: THE KINDS OF ARGUMENT
//==============================================================================

namespace internal
{

    // format_argument
    //   enum: what an argument is kept as.
    enum class format_argument
        : unsigned char
    {
        none,
        boolean,
        character,
        integer,
        unsigned_integer,
        long_integer,
        unsigned_long_integer,
        single,
        real,
        long_real,
        c_string,
        text,
        pointer,
        handle
    };

    // format_argument_of
    //   trait: what an argument of Type is kept as, among characters of CharT;
    // format_arg.hpp's.
    template<typename Type,
             typename CharT>
    struct format_argument_of;

}  // internal


//==============================================================================
// 2.  BASIC_FORMAT_PARSE_CONTEXT
//==============================================================================

// basic_format_parse_context
//   class: what is left to read of a format string, from a formatter's options
// on; and which argument is next.
template<typename CharT>
class basic_format_parse_context
{
public:
    // char_type
    //   type: CharT.
    typedef CharT char_type;

    // const_iterator, iterator
    //   type: an iterator of the format string.
    typedef typename basic_string_view<CharT>::const_iterator const_iterator;
    typedef const_iterator                                    iterator;

    /**
     * @brief Begins to read a format string.
     *
     * @param[in] _format  the string.
     */
    constexpr explicit
    basic_format_parse_context(
        basic_string_view<CharT> _format
    ) noexcept
        : m_begin(_format.begin()),
          m_end(_format.end()),
          m_kinds(nullptr),
          m_count(0),
          m_next(0)
    {}

    /**
     * @brief Begins to read a format string whose arguments' kinds are known,
     *        as they are while a program compiles.
     *
     * @note    re_std's own; the standard has no way to say this.
     *
     * @param[in] _format  the string.
     * @param[in] _kinds   what each argument is kept as.
     * @param[in] _count   how many there are.
     */
    constexpr
    basic_format_parse_context(
        basic_string_view<CharT>         _format,
        const internal::format_argument* _kinds,
        std::size_t                      _count
    ) noexcept
        : m_begin(_format.begin()),
          m_end(_format.end()),
          m_kinds(_kinds),
          m_count(_count),
          m_next(0)
    {}

    basic_format_parse_context(const basic_format_parse_context&) = delete;
    basic_format_parse_context& operator=(
        const basic_format_parse_context&) = delete;

    /**
     * @brief Gives where the reading is.
     *
     * @return an iterator to the next character.
     */
    constexpr
    const_iterator
    begin() const noexcept
    {
        return m_begin;
    }

    /**
     * @brief Gives the end of the format string.
     *
     * @return it.
     */
    constexpr
    const_iterator
    end() const noexcept
    {
        return m_end;
    }

    /**
     * @brief Says how far the reading has come.
     *
     * @param[in] _at  the next character to read.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    advance_to(
        const_iterator _at
    )
    {
        m_begin = _at;

        return;
    }

    /**
     * @brief Gives the next argument, for a field or a width that says no
     *        number.
     *
     * @return the argument's number.
     * @throws format_error if an argument was asked for by its number before.
     */
    RE_STD_CONSTEXPR_CPP14
    std::size_t
    next_arg_id()
    {
        if (m_next < 0)
        {
            internal::format_throw(
                "format: an argument without a number after one with a number");
        }

        const std::size_t id = static_cast<std::size_t>(m_next);

        ++m_next;
        m_ask(id);

        return id;
    }

    /**
     * @brief Takes an argument by its number.
     *
     * @param[in] _id  the number.
     * @throws format_error if an argument was asked for without a number
     *         before.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    check_arg_id(
        std::size_t _id
    )
    {
        if (m_next > 0)
        {
            internal::format_throw(
                "format: an argument with a number after one without a number");
        }

        m_next = -1;
        m_ask(_id);

        return;
    }

    /**
     * @brief Asks that an argument is of one of some types, where that is known
     *        (C++26).
     *
     * @param[in] _id  its number.
     * @throws format_error if it is of none of them.
     */
    template<typename... Types>
    RE_STD_CONSTEXPR_CPP14
    void
    check_dynamic_spec(
        std::size_t _id
    )
    {
        static_assert(sizeof...(Types) != 0,
                      "check_dynamic_spec asks for one type at least");

        const internal::format_argument wanted[] =
        {
            internal::format_argument_of<Types, CharT>::value...
        };

        if (m_kinds == nullptr)
        {
            return;
        }

        m_ask(_id);

        for (std::size_t i = 0; i < sizeof...(Types); ++i)
        {
            if (m_kinds[_id] == wanted[i])
            {
                return;
            }
        }

        internal::format_throw(
            "format: an argument of another type than its place takes");

        return;
    }

    /**
     * @brief Asks that an argument is an integer, where that is known (C++26).
     *
     * @param[in] _id  its number.
     * @throws format_error if it is none.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    check_dynamic_spec_integral(
        std::size_t _id
    )
    {
        check_dynamic_spec<int,
                           unsigned int,
                           long long,
                           unsigned long long>(_id);

        return;
    }

    /**
     * @brief Asks that an argument is a string, where that is known (C++26).
     *
     * @param[in] _id  its number.
     * @throws format_error if it is none.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    check_dynamic_spec_string(
        std::size_t _id
    )
    {
        check_dynamic_spec<const CharT*,
                           basic_string_view<CharT> >(_id);

        return;
    }

private:
    const_iterator                   m_begin;
    const_iterator                   m_end;
    const internal::format_argument* m_kinds;
    std::size_t                      m_count;
    std::ptrdiff_t                   m_next;  // -1 once one has a number

    /**
     * @brief Asks that there is an argument of a number, where that is known.
     *
     * @param[in] _id  the number.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    m_ask(
        std::size_t _id
    ) const
    {
        if ( (m_kinds != nullptr) &&
             (_id >= m_count) )
        {
            internal::format_throw(
                "format: more arguments asked for than there are");
        }

        return;
    }
};

// format_parse_context, wformat_parse_context
//   type: the contexts of char and wchar_t.
typedef basic_format_parse_context<char>    format_parse_context;
typedef basic_format_parse_context<wchar_t> wformat_parse_context;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_PARSE_CONTEXT_HPP
