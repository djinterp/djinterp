/*******************************************************************************
* re_std [format]                                                    vformat.hpp
*
* Format with arguments that are kept already:
*   vformat and vformat_to take a format string of any kind and the arguments as
* make_format_args keeps them. A function of a program's own that is to write by
* a format string calls them, and is no template itself; format and format_to
* are such, for everyone.
*
* HOW TO USE
* ----------
*   Include this header, or <format>'s umbrella, for re_std::vformat, part of
* re_std's <format>.
*
*   void log(re_std::string_view _format, re_std::format_args _args)
*   {
*       write(re_std::vformat(_format, _args));
*   }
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
* path:      /include/re_std/cpp/format/vformat.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: WRITING BY A FORMAT STRING
    ------------------------------------
2.  VFORMAT
    -------
3.  VFORMAT_TO
    ----------
*/

#ifndef RE_STD_FORMAT_VFORMAT_HPP
#define RE_STD_FORMAT_VFORMAT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_args.hpp"           // basic_format_args
#include "./format_context.hpp"        // basic_format_context, format_args
#include "./format_error.hpp"          // format_throw
#include "./format_parse_context.hpp"  // basic_format_parse_context
#include "./format_scan.hpp"           // format_scan
#include "./format_sink.hpp"           // format_string_sink
#include "./format_spec.hpp"           // format_spec
#include "./format_write.hpp"          // format_write_value
#include "../string/basic_string.hpp"               // basic_string
#include "../string/string_typedefs.hpp"            // string, wstring
#include "../string_view/basic_string_view.hpp"     // basic_string_view
#include "../string_view/string_view_typedefs.hpp"  // string_view, wstring_view
#include "../utility/move.hpp"                      // move
#include "../variant/monostate.hpp"                 // monostate

// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: WRITING BY A FORMAT STRING
//==============================================================================

namespace internal
{

    // format_filler
    //   struct: writes the texts and the fields of a format string.
    template<typename CharT>
    struct format_filler
    {
        // context_type
        //   type: the context every formatter is given.
        typedef basic_format_context<format_sink_iterator<CharT>,
                                     CharT> context_type;

        format_sink<CharT>&                m_sink;
        basic_format_parse_context<CharT>& m_options;
        context_type&                      m_context;

        /**
         * @brief Writes a text.
         *
         * @param[in] _first  the text.
         * @param[in] _last   its end.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        text(
            const CharT* _first,
            const CharT* _last
        ) const
        {
            m_sink.write(_first,
                         static_cast<std::size_t>(_last - _first));

            return;
        }

        /**
         * @brief Writes a field.
         *
         * @param[in] _id  the number of its argument.
         * @throws format_error if there is no such argument, or its options are
         *         wrong.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        field(
            std::size_t _id
        ) const
        {
            const basic_format_arg<context_type> argument = m_context.arg(_id);

            argument.visit(*this);

            return;
        }

        /**
         * @brief Refuses an argument that is not there.
         *
         * @throws format_error, always.
         */
        [[noreturn]]
        void
        operator()(
            monostate
        ) const
        {
            internal::format_throw(
                "format: more arguments asked for than there are");
        }

        /**
         * @brief Writes an argument of a type of a program's own.
         *
         * @param[in] _value  the argument.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        operator()(
            const typename basic_format_arg<context_type>::handle& _value
        ) const
        {
            _value.format(m_options,
                          m_context);

            return;
        }

        /**
         * @brief Writes an argument of one of <format>'s own types.
         *
         * @param[in] _value  the argument.
         * @throws format_error if its options are wrong.
         */
        template<typename Type>
        RE_STD_CONSTEXPR_CPP20
        void
        operator()(
            const Type& _value
        ) const
        {
            format_spec<CharT> spec;

            m_options.advance_to(internal::format_parse_spec(
                m_options,
                spec,
                format_argument_of<Type, CharT>::value));

            if ( (spec.width_id >= 0) ||
                 (spec.precision_id >= 0) )
            {
                spec = internal::format_resolve(spec,
                                                m_context);
            }

            internal::format_write_value(m_sink,
                                         spec,
                                         _value,
                                         m_context.asked_locale());

            return;
        }
    };

    /**
     * @brief Writes by a format string to a sink.
     *
     * @param[in,out] _sink    the sink.
     * @param[in]     _format  the format string.
     * @param[in]     _args    the arguments.
     * @param[in]     _locale  the locale, or nullptr for the one that is set.
     * @throws format_error if the string is wrong, or no string for these
     *         arguments.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_into(
        format_sink<CharT>&         _sink,
        basic_string_view<CharT>    _format,
        format_args_of<CharT>       _args,
        const format_locale<CharT>* _locale
    )
    {
        typedef format_filler<CharT>          filler;
        typedef typename filler::context_type context_type;

        const format_sink_iterator<CharT> out(_sink);
        basic_format_parse_context<CharT> options(_format);
        context_type                      context(out,
                                                  _args,
                                                  _locale);
        filler                            taker = {_sink, options, context};

        internal::format_scan(options,
                              taker);

        return;
    }

    /**
     * @brief Writes by a format string to a string.
     *
     * @param[in] _format  the format string.
     * @param[in] _args    the arguments.
     * @param[in] _locale  the locale, or nullptr for the one that is set.
     * @return the string.
     * @throws format_error if the string is wrong, or no string for these
     *         arguments.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    basic_string<CharT>
    format_write_string(
        basic_string_view<CharT>    _format,
        format_args_of<CharT>       _args,
        const format_locale<CharT>* _locale
    )
    {
        format_string_sink<CharT> sink;

        internal::format_write_into<CharT>(sink,
                                           _format,
                                           _args,
                                           _locale);

        return sink.take();
    }

    /**
     * @brief Writes by a format string through an iterator.
     *
     * @param[in] _out     the iterator.
     * @param[in] _format  the format string.
     * @param[in] _args    the arguments.
     * @param[in] _locale  the locale, or nullptr for the one that is set.
     * @return the iterator behind what was written.
     * @throws format_error if the string is wrong, or no string for these
     *         arguments.
     */
    template<typename CharT,
             typename Out>
    RE_STD_CONSTEXPR_CPP20
    Out
    format_write_out(
        Out                         _out,
        basic_string_view<CharT>    _format,
        format_args_of<CharT>       _args,
        const format_locale<CharT>* _locale
    )
    {
        format_output_sink<Out, CharT> sink(re_std::move(_out));

        internal::format_write_into<CharT>(sink,
                                           _format,
                                           _args,
                                           _locale);

        return sink.finish();
    }

    /**
     * @brief Writes by a format string where a formatter writes, with no sink
     *        between.
     *
     * @param[in] _out     a context's out().
     * @param[in] _format  the format string.
     * @param[in] _args    the arguments.
     * @param[in] _locale  the locale, or nullptr for the one that is set.
     * @return it.
     * @throws format_error if the string is wrong, or no string for these
     *         arguments.
     */
    template<typename CharT>
    RE_STD_CONSTEXPR_CPP20
    format_sink_iterator<CharT>
    format_write_out(
        format_sink_iterator<CharT> _out,
        basic_string_view<CharT>    _format,
        format_args_of<CharT>       _args,
        const format_locale<CharT>* _locale
    )
    {
        internal::format_write_into<CharT>(_out.sink(),
                                           _format,
                                           _args,
                                           _locale);

        return _out;
    }

}  // internal


//==============================================================================
// 2.  VFORMAT
//==============================================================================

/**
 * @brief Writes arguments into a string by a format string that may be known
 *        only as the program runs.
 *
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments, from make_format_args.
 * @return the string.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 */
RE_STD_NODISCARD
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
string
vformat(
    string_view _format,
    format_args _args
)
{
    return internal::format_write_string<char>(_format,
                                               _args,
                                               nullptr);
}

/**
 * @brief Writes arguments into a string by a format string that may be known
 *        only as the program runs.
 *
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments, from make_format_args.
 * @return the string.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 */
RE_STD_NODISCARD
RE_STD_CONSTEXPR_CPP20 RE_STD_INLINE
wstring
vformat(
    wstring_view _format,
    wformat_args _args
)
{
    return internal::format_write_string<wchar_t>(_format,
                                                  _args,
                                                  nullptr);
}


//==============================================================================
// 3.  VFORMAT_TO
//==============================================================================

/**
 * @brief Writes arguments through an iterator by a format string that may be
 *        known only as the program runs.
 *
 * @param[in] _out     the iterator.
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments, from make_format_args.
 * @return the iterator behind what was written.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 */
template<typename Out>
RE_STD_CONSTEXPR_CPP20
Out
vformat_to(
    Out         _out,
    string_view _format,
    format_args _args
)
{
    return internal::format_write_out<char>(re_std::move(_out),
                                            _format,
                                            _args,
                                            nullptr);
}

/**
 * @brief Writes arguments through an iterator by a format string that may be
 *        known only as the program runs.
 *
 * @param[in] _out     the iterator.
 * @param[in] _format  the format string.
 * @param[in] _args    the arguments, from make_format_args.
 * @return the iterator behind what was written.
 * @throws format_error if the string is wrong, or no string for these
 *         arguments.
 */
template<typename Out>
RE_STD_CONSTEXPR_CPP20
Out
vformat_to(
    Out          _out,
    wstring_view _format,
    wformat_args _args
)
{
    return internal::format_write_out<wchar_t>(re_std::move(_out),
                                               _format,
                                               _args,
                                               nullptr);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_VFORMAT_HPP
