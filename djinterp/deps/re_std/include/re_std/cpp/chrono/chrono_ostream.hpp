/*******************************************************************************
* re_std [chrono]                                             chrono_ostream.hpp
*
* A time written to a stream:
*   std::cout << system_clock::now(), and the same for a duration, for the times
* of every clock here, for every type of the calendar and for hh_mm_ss. The text
* is that of a {} in a format string.
*
*   IT BRINGS <locale> IN, for the names are those of the stream's locale; so
* the umbrella leaves it out, and a program that writes times to streams
* includes it by itself.
*
*   A DURATION'S NUMBER has the stream's own flags and precision; its width is
* that of the whole text.
*
* HOW TO USE
* ----------
*   Include this header for the operator << of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/chrono_ostream.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_OSTREAM_HPP
#define RE_STD_CHRONO_OSTREAM_HPP 1

// re_std
#include "../../config.hpp"              // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./chrono_format.hpp"           // chrono_parts_of
#include "./chrono_format_write.hpp"     // chrono_writer, chrono_put_plain
#include "./duration.hpp"                // duration
#include "../format/format_locale.hpp"   // format_keep_locale
#include "../format/format_sink.hpp"     // format_string_sink
#include "../type_traits/enable_if.hpp"  // enable_if

#if defined(RE_STD_CHRONO_TIME_ZONES_HPP)
    #include "./zone_format.hpp"  // what << writes of a time in a zone
#endif  // RE_STD_CHRONO_TIME_ZONES_HPP

// std
#include <locale>   // locale
#include <ostream>  // basic_ostream
#include <sstream>  // basic_ostringstream
#include <string>   // basic_string


namespace re_std
{

namespace chrono
{

    /**
     * @brief Writes a duration to a stream: its number and its unit.
     *
     * @param[in,out] _stream  the stream.
     * @param[in]     _value   the duration.
     * @return _stream.
     */
    template<typename CharT,
             typename Traits,
             typename Rep,
             typename Period>
    std::basic_ostream<CharT, Traits>&
    operator<<(
        std::basic_ostream<CharT, Traits>& _stream,
        const duration<Rep, Period>&       _value
    )
    {
        re_std::internal::format_string_sink<CharT> unit;
        re_std::internal::chrono_writer<CharT>      writer(unit,
                                                           false,
                                                           nullptr);

        writer.fields.numerator   = Period::num;
        writer.fields.denominator = Period::den;
        writer.put_unit();

        const basic_string_view<CharT>          text = unit.view();
        std::basic_ostringstream<CharT, Traits> whole;

        whole.flags(_stream.flags());
        whole.imbue(_stream.getloc());
        whole.precision(_stream.precision());

        // + makes a number of a char
        whole << +_value.count();
        whole.write(text.data(),
                    static_cast<std::streamsize>(text.size()));

        return (_stream << whole.str());
    }

    /**
     * @brief Writes a time or a part of a date to a stream.
     *
     * @param[in,out] _stream  the stream.
     * @param[in]     _value   it.
     * @return _stream.
     */
    template<typename CharT,
             typename Traits,
             typename Type>
    typename enable_if
    <
        (re_std::internal::chrono_parts_of<Type>::value !=
             re_std::internal::chrono_part::unknown),
        std::basic_ostream<CharT, Traits>&
    >::type
    operator<<(
        std::basic_ostream<CharT, Traits>& _stream,
        const Type&                        _value
    )
    {
        const std::locale                             locale = _stream.getloc();
        const re_std::internal::format_locale<CharT>  kept   =
            re_std::internal::format_keep_locale<CharT>(locale);
        re_std::internal::format_string_sink<CharT>   written;
        re_std::internal::chrono_writer<CharT>        writer(written,
                                                             true,
                                                             &kept);

        chrono_put_plain(writer,
                         _value);

        const basic_string_view<CharT> text = written.view();

        return (_stream << std::basic_string<CharT, Traits>(text.data(),
                                                            text.size()));
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_OSTREAM_HPP
