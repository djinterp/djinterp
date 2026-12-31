/*******************************************************************************
* re_std [format]                                              format_locale.hpp
*
* Format with a std::locale:
*   the overloads of format, format_to, format_to_n, formatted_size, vformat and
* vformat_to that take a locale, whose separators, point and words the option L
* writes; and, with this header, a context's locale().
*
*   THE UMBRELLA LEAVES IT OUT, for it brings <locale> in, and with it std's
* strings and streams. Without it L asks the locale that is set, which
* std::locale::global sets too.
*
* HOW TO USE
* ----------
*   Include this header beside <format>'s umbrella:
*
*   re_std::format(std::locale("de_DE.UTF-8"), "{:L}", 1234567);
*   // "1.234.567"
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
* path:      /include/re_std/cpp/format/format_locale.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: ASKING A STD::LOCALE
    ------------------------------
2.  VFORMAT AND VFORMAT_TO
    ----------------------
3.  FORMAT, FORMAT_TO, FORMAT_TO_N AND FORMATTED_SIZE
    -------------------------------------------------
*/

#ifndef RE_STD_FORMAT_LOCALE_HPP
#define RE_STD_FORMAT_LOCALE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_context.hpp"    // format_context
#include "./format_string.hpp"     // format_string
#include "./formatter.hpp"         // formatter
#include "./make_format_args.hpp"  // make_format_args
#include "./range_formatter.hpp"   // formatter, of ranges
#include "./tuple_formatter.hpp"   // formatter, of tuples
#include "./format_punctuation.hpp"  // format_locale, format_punctuation
#include "./format_sink.hpp"       // format_output_sink
#include "./format_to.hpp"         // format_to_n_result
#include "./vformat.hpp"           // format_write_into
#include "../string/string_typedefs.hpp"            // string, wstring
#include "../string_view/string_view_typedefs.hpp"  // string_view, wstring_view
#include "../utility/move.hpp"                      // move

// std
#include <cstddef>   // size_t
#include <ctime>     // tm
#include <iterator>  // ostreambuf_iterator
#include <locale>    // locale, numpunct, time_put, use_facet
#include <sstream>   // basic_ostringstream, which a time_put writes to
#include <string>    // string, which a numpunct gives


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: ASKING A STD::LOCALE
//==============================================================================

namespace internal
{

    /**
     * @brief Asks a std::locale how it writes numbers and bool.
     *
     * @param[in]  _locale       the std::locale.
     * @param[out] _punctuation  what it says.
     */
    template<typename CharT>
    void
    format_ask_locale(
        const void*                _locale,
        format_punctuation<CharT>& _punctuation
    )
    {
        typedef std::numpunct<CharT> facet;

        const facet&                   said  =
            std::use_facet<facet>(*static_cast<const std::locale*>(_locale));
        const std::string              sizes = said.grouping();
        const std::basic_string<CharT> yes   = said.truename();
        const std::basic_string<CharT> no    = said.falsename();

        _punctuation.point.assign(1,
                                  said.decimal_point());
        _punctuation.separator.assign(1,
                                      said.thousands_sep());
        _punctuation.grouping.assign(sizes.data(),
                                     sizes.size());
        _punctuation.truth.assign(yes.data(),
                                  yes.size());
        _punctuation.falsehood.assign(no.data(),
                                      no.size());

        return;
    }

    /**
     * @brief Has a std::locale write a part of a time, for <chrono>.
     *
     * @param[in]     _locale    the locale.
     * @param[in]     _time      the time, a std::tm.
     * @param[in]     _letter    the letter of the conversion.
     * @param[in]     _modifier  the E or the O before it, or 0.
     * @param[in,out] _text      what the text is added to.
     */
    template<typename CharT>
    void
    format_time_locale(
        const void*          _locale,
        const void*          _time,
        char                 _letter,
        char                 _modifier,
        basic_string<CharT>& _text
    )
    {
        typedef std::time_put<CharT> facet;

        const std::locale&               locale =
            *static_cast<const std::locale*>(_locale);
        std::basic_ostringstream<CharT>  stream;

        stream.imbue(locale);
        std::use_facet<facet>(locale).put(
            std::ostreambuf_iterator<CharT>(stream),
            stream,
            stream.fill(),
            static_cast<const std::tm*>(_time),
            _letter,
            _modifier);

        const std::basic_string<CharT> written = stream.str();

        _text.append(written.data(),
                     written.size());

        return;
    }

    /**
     * @brief Keeps a std::locale for a call.
     *
     * @param[in] _locale  it; it has to be there as long as the call lasts.
     * @return what the call takes.
     */
    template<typename CharT>
    format_locale<CharT>
    format_keep_locale(
        const std::locale& _locale
    )
    {
        return format_locale<CharT>
        {
            &_locale,
            &internal::format_ask_locale<CharT>,
            &internal::format_time_locale<CharT>
        };
    }

    // format_locale_type
    //   trait: std::locale, for a context's locale().
    template<typename CharT>
    struct format_locale_type
    {
        // type
        //   type: std::locale.
        typedef std::locale type;

        /**
         * @brief Gives the locale of a call.
         *
         * @param[in] _locale  what the call was given.
         * @return it, or the global one if there was none.
         */
        static
        type
        get(
            const format_locale<CharT>* _locale
        )
        {
            return (_locale == nullptr)
                       ? std::locale()
                       : *static_cast<const std::locale*>(_locale->object);
        }
    };

}  // internal


//==============================================================================
// 2.  VFORMAT AND VFORMAT_TO
//==============================================================================

/**
 * @brief Writes arguments into a string by a format string that may be known
 *        only as the program runs.
 *
 * @param[in] _locale  the locale, for the option L.
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments.
 * @return the string.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 */
RE_STD_NODISCARD
inline
string
vformat(
    const std::locale& _locale,
    string_view        _format,
    format_args        _args
)
{
    const internal::format_locale<char> locale =
        internal::format_keep_locale<char>(_locale);

    return internal::format_write_string<char>(_format,
                                               _args,
                                               &locale);
}

/**
 * @brief Writes arguments into a string by a format string that may be known
 *        only as the program runs.
 *
 * @param[in] _locale  the locale, for the option L.
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments.
 * @return the string.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 */
RE_STD_NODISCARD
inline
wstring
vformat(
    const std::locale& _locale,
    wstring_view       _format,
    wformat_args       _args
)
{
    const internal::format_locale<wchar_t> locale =
        internal::format_keep_locale<wchar_t>(_locale);

    return internal::format_write_string<wchar_t>(_format,
                                                  _args,
                                                  &locale);
}

/**
 * @brief Writes arguments through an iterator by a format string that may be
 *        known only as the program runs.
 *
 * @param[in] _out     the iterator.
 * @param[in] _locale  the locale, for the option L.
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments.
 * @return the iterator behind what was written.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 */
template<typename Out>
Out
vformat_to(
    Out                _out,
    const std::locale& _locale,
    string_view        _format,
    format_args        _args
)
{
    const internal::format_locale<char> locale =
        internal::format_keep_locale<char>(_locale);

    return internal::format_write_out<char>(re_std::move(_out),
                                            _format,
                                            _args,
                                            &locale);
}

/**
 * @brief Writes arguments through an iterator by a format string that may be
 *        known only as the program runs.
 *
 * @param[in] _out     the iterator.
 * @param[in] _locale  the locale, for the option L.
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments.
 * @return the iterator behind what was written.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 */
template<typename Out>
Out
vformat_to(
    Out                _out,
    const std::locale& _locale,
    wstring_view       _format,
    wformat_args       _args
)
{
    const internal::format_locale<wchar_t> locale =
        internal::format_keep_locale<wchar_t>(_locale);

    return internal::format_write_out<wchar_t>(re_std::move(_out),
                                               _format,
                                               _args,
                                               &locale);
}


//==============================================================================
// 3.  FORMAT, FORMAT_TO, FORMAT_TO_N AND FORMATTED_SIZE
//==============================================================================

/**
 * @brief Writes arguments into a string.
 *
 * @param[in] _locale  the locale, for the option L.
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @return the string.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 */
template<typename... Args>
RE_STD_NODISCARD
string
format(
    const std::locale&     _locale,
    format_string<Args...> _format,
    Args&&...              _args
)
{
    return re_std::vformat(_locale,
                           _format.get(),
                           re_std::make_format_args(_args...));
}

/**
 * @brief Writes arguments into a string.
 *
 * @param[in] _locale  the locale, for the option L.
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @return the string.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 */
template<typename... Args>
RE_STD_NODISCARD
wstring
format(
    const std::locale&      _locale,
    wformat_string<Args...> _format,
    Args&&...               _args
)
{
    return re_std::vformat(_locale,
                           _format.get(),
                           re_std::make_wformat_args(_args...));
}

/**
 * @brief Writes arguments through an iterator.
 *
 * @param[in] _out     the iterator.
 * @param[in] _locale  the locale, for the option L.
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @return the iterator behind what was written.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 */
template<typename    Out,
         typename... Args>
Out
format_to(
    Out                    _out,
    const std::locale&     _locale,
    format_string<Args...> _format,
    Args&&...              _args
)
{
    return re_std::vformat_to(re_std::move(_out),
                              _locale,
                              _format.get(),
                              re_std::make_format_args(_args...));
}

/**
 * @brief Writes arguments through an iterator.
 *
 * @param[in] _out     the iterator.
 * @param[in] _locale  the locale, for the option L.
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @return the iterator behind what was written.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 */
template<typename    Out,
         typename... Args>
Out
format_to(
    Out                     _out,
    const std::locale&      _locale,
    wformat_string<Args...> _format,
    Args&&...               _args
)
{
    return re_std::vformat_to(re_std::move(_out),
                              _locale,
                              _format.get(),
                              re_std::make_wformat_args(_args...));
}

/**
 * @brief Writes arguments through an iterator, a number of characters at most.
 *
 * @param[in] _out     the iterator.
 * @param[in] _count   the most characters.
 * @param[in] _locale  the locale, for the option L.
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @return the iterator behind what was written, and how many characters there
 *         would have been with no limit.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 */
template<typename    Out,
         typename... Args>
format_to_n_result<Out>
format_to_n(
    Out                                             _out,
    typename internal::format_difference<Out>::type _count,
    const std::locale&                              _locale,
    format_string<Args...>                          _format,
    Args&&...                                       _args
)
{
    typedef typename internal::format_difference<Out>::type difference;

    const internal::format_locale<char> locale =
        internal::format_keep_locale<char>(_locale);

    internal::format_output_sink<Out, char> sink(
        re_std::move(_out),
        (_count > 0) ? static_cast<std::size_t>(_count) : 0u);

    internal::format_write_into<char>(sink,
                                      _format.get(),
                                      re_std::make_format_args(_args...),
                                      &locale);

    Out out = sink.finish();

    return format_to_n_result<Out>
    {
        re_std::move(out),
        static_cast<difference>(sink.count())
    };
}

/**
 * @brief Writes arguments through an iterator, a number of characters at most.
 *
 * @param[in] _out     the iterator.
 * @param[in] _count   the most characters.
 * @param[in] _locale  the locale, for the option L.
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @return the iterator behind what was written, and how many characters there
 *         would have been with no limit.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 */
template<typename    Out,
         typename... Args>
format_to_n_result<Out>
format_to_n(
    Out                                             _out,
    typename internal::format_difference<Out>::type _count,
    const std::locale&                              _locale,
    wformat_string<Args...>                         _format,
    Args&&...                                       _args
)
{
    typedef typename internal::format_difference<Out>::type difference;

    const internal::format_locale<wchar_t> locale =
        internal::format_keep_locale<wchar_t>(_locale);

    internal::format_output_sink<Out, wchar_t> sink(
        re_std::move(_out),
        (_count > 0) ? static_cast<std::size_t>(_count) : 0u);

    internal::format_write_into<wchar_t>(sink,
                                         _format.get(),
                                         re_std::make_wformat_args(_args...),
                                         &locale);

    Out out = sink.finish();

    return format_to_n_result<Out>
    {
        re_std::move(out),
        static_cast<difference>(sink.count())
    };
}

/**
 * @brief Counts the characters that format would write.
 *
 * @param[in] _locale  the locale, for the option L.
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @return how many there are.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 */
template<typename... Args>
RE_STD_NODISCARD
std::size_t
formatted_size(
    const std::locale&     _locale,
    format_string<Args...> _format,
    Args&&...              _args
)
{
    const internal::format_locale<char> locale =
        internal::format_keep_locale<char>(_locale);

    internal::format_output_sink<char*, char> sink(nullptr,
                                               0);

    internal::format_write_into<char>(sink,
                                      _format.get(),
                                      re_std::make_format_args(_args...),
                                      &locale);
    sink.finish();

    return sink.count();
}

/**
 * @brief Counts the characters that format would write.
 *
 * @param[in] _locale  the locale, for the option L.
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @return how many there are.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 */
template<typename... Args>
RE_STD_NODISCARD
std::size_t
formatted_size(
    const std::locale&      _locale,
    wformat_string<Args...> _format,
    Args&&...               _args
)
{
    const internal::format_locale<wchar_t> locale =
        internal::format_keep_locale<wchar_t>(_locale);

    internal::format_output_sink<wchar_t*, wchar_t> sink(nullptr,
                                               0);

    internal::format_write_into<wchar_t>(sink,
                                         _format.get(),
                                         re_std::make_wformat_args(_args...),
                                         &locale);
    sink.finish();

    return sink.count();
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_LOCALE_HPP
