/*******************************************************************************
* re_std [format]                                             format_context.hpp
*
* What a formatter writes to:
*   basic_format_context has the iterator to write through, out(), which a
* formatter gives back behind what it wrote; the arguments of the call; and,
* once format_locale.hpp is included, its locale().
*
*   EVERY CALL WRITES THROUGH ONE TYPE OF ITERATOR, whatever it writes to, so a
* formatter for format_context serves them all.
*
* HOW TO USE
* ----------
*   Include this header for re_std::format_context, which a formatter of a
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
* path:      /include/re_std/cpp/format/format_context.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: A LOCALE THAT IS ASKED FOR
    ------------------------------------
2.  BASIC_FORMAT_CONTEXT
    --------------------
*/

#ifndef RE_STD_FORMAT_CONTEXT_HPP
#define RE_STD_FORMAT_CONTEXT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_args.hpp"         // basic_format_args
#include "./format_fwd.hpp"          // formatter
#include "./format_punctuation.hpp"  // format_locale
#include "./format_sink.hpp"         // format_sink_iterator
#include "../utility/move.hpp"       // move

// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: A LOCALE THAT IS ASKED FOR
//==============================================================================

namespace internal
{

    // format_locale_type
    //   trait: std::locale, once format_locale.hpp is included; till then it is
    // not there, and neither is a context's locale().
    template<typename CharT>
    struct format_locale_type;

}  // internal


//==============================================================================
// 2.  BASIC_FORMAT_CONTEXT
//==============================================================================

// basic_format_context
//   class: what a formatter's format is given: where to write, the arguments,
// and the locale.
template<typename Out,
         typename CharT>
class basic_format_context
{
public:
    // iterator
    //   type: the iterator to write through.
    typedef Out iterator;

    // char_type
    //   type: CharT.
    typedef CharT char_type;

    // formatter_type
    //   type: the formatter of a Type.
    template<typename Type>
    using formatter_type = formatter<Type, CharT>;

    /**
     * @brief Makes one.
     *
     * @note    re_std's own; the standard has no way to make one.
     *
     * @param[in] _out     where to write.
     * @param[in] _args    the arguments.
     * @param[in] _locale  the locale, or nullptr for the one that is set.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_format_context(
        Out                                     _out,
        basic_format_args<basic_format_context> _args,
        const internal::format_locale<CharT>*   _locale = nullptr
    )
        : m_out(re_std::move(_out)),
          m_args(_args),
          m_locale(_locale)
    {}

    basic_format_context(const basic_format_context&) = delete;
    basic_format_context& operator=(const basic_format_context&) = delete;

    /**
     * @brief Gives an argument of the call.
     *
     * @param[in] _id  its number.
     * @return it, or none where there is none of that number.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_format_arg<basic_format_context>
    arg(
        std::size_t _id
    ) const noexcept
    {
        return m_args.get(_id);
    }

    /**
     * @brief Gives the locale that the call was given, or the global one (with
     *        format_locale.hpp included).
     *
     * @return it.
     */
    template<typename Locale = internal::format_locale_type<CharT>>
    typename Locale::type
    locale() const
    {
        return Locale::get(m_locale);
    }

    /**
     * @brief Gives where to write.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR_CPP20
    iterator
    out()
    {
        return re_std::move(m_out);
    }

    /**
     * @brief Says where the writing has come to.
     *
     * @param[in] _out  the iterator behind what was written.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    advance_to(
        iterator _out
    )
    {
        m_out = re_std::move(_out);

        return;
    }

    /**
     * @brief Gives the arguments, for a context like this one that writes
     *        elsewhere.
     *
     * @note    re_std's own.
     *
     * @return they.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_format_args<basic_format_context>
    args() const noexcept
    {
        return m_args;
    }

    /**
     * @brief Gives what asks the locale.
     *
     * @note    re_std's own.
     *
     * @return it, or nullptr for the locale that is set.
     */
    RE_STD_CONSTEXPR_CPP20
    const internal::format_locale<CharT>*
    asked_locale() const noexcept
    {
        return m_locale;
    }

private:
    Out                                     m_out;
    basic_format_args<basic_format_context> m_args;
    const internal::format_locale<CharT>*   m_locale;
};

// format_context, wformat_context
//   type: the contexts of char and wchar_t.
typedef basic_format_context<internal::format_sink_iterator<char>,
                             char>    format_context;
typedef basic_format_context<internal::format_sink_iterator<wchar_t>,
                             wchar_t> wformat_context;

// format_args, wformat_args
//   type: the arguments of a call with char and wchar_t.
typedef basic_format_args<format_context>  format_args;
typedef basic_format_args<wformat_context> wformat_args;

namespace internal
{

    // format_args_of
    //   type: the arguments of a call with CharT.
    template<typename CharT>
    using format_args_of =
        basic_format_args<basic_format_context<format_sink_iterator<CharT>,
                                               CharT> >;

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_CONTEXT_HPP
