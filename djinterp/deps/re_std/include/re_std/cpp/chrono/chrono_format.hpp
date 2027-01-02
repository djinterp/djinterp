/*******************************************************************************
* re_std [chrono]                                              chrono_format.hpp
*
* The formatters of <chrono>:
*   format("{:%F %T}", system_clock::now()), and the same for every duration,
* for the times of system_clock, utc_clock, tai_clock, gps_clock and file_clock
* and local times, for every type of the calendar and for hh_mm_ss.
*
*   IT COMES BY ITSELF where re_std's <chrono> and <format> are both included,
* whichever is first. <chrono> alone leaves it out, for it brings most of
* <format>.
*
*   THE OPTIONS are fill, alignment and width; a precision, for a duration that
* is a floating-point number; an L, for the names and the numbers of a locale;
* and conversions: {:*>24L%A, %d %B %Y}. Without a conversion a value is written
* as a stream writes it.
*
*   WHAT THE STANDARD LEAVES OPEN: a precision is that of the number, as
* <format> has it, {:.3} of 3.14159 s being 3.14s; a microsecond is us; a
* duration of 100 hours has the %H 100 and the %I of its 24-hour day.
*
* HOW TO USE
* ----------
*   Include re_std's <chrono> and <format>, or this header, for the formatters
* of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/chrono_format.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT EACH TYPE HAS
    ------------------
2.  THE NUMBER OF A DURATION
    ------------------------
3.  THE FORMATTER
    -------------
4.  FORMATTER
    ---------
5.  WHETHER A STREAM MAY BE WRITTEN TO DIRECTLY
    -------------------------------------------
*/

#ifndef RE_STD_CHRONO_FORMAT_HPP
#define RE_STD_CHRONO_FORMAT_HPP 1

// re_std
#include "../../config.hpp"             // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./chrono_fields.hpp"          // chrono_fields, chrono_take
#include "./chrono_format_spec.hpp"     // chrono_format_spec, chrono_parse_spec
#include "./chrono_format_write.hpp"    // chrono_writer, chrono_put_plain
#include "./duration.hpp"               // duration
#include "./hh_mm_ss.hpp"               // chrono_magnitude
#include "./local_time_format.hpp"      // local_time_format_t
#include "../format/format_arg.hpp"     // format_keep
#include "../format/format_context.hpp"  // basic_format_context
#include "../format/format_sink.hpp"    // format_string_sink
#include "../format/format_spec.hpp"    // format_resolve
#include "../format/format_write.hpp"   // format_write_value
#include "../format/formatter.hpp"      // formatter, format_is_quick
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../type_traits/is_arithmetic.hpp"  // is_arithmetic
#include "../type_traits/is_floating_point.hpp"  // is_floating_point
#include "../type_traits/is_integral.hpp"  // is_integral


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  WHAT EACH TYPE HAS
//==============================================================================

    // chrono_parts_of
    //   trait: what a type has that a conversion can write, as bits.
    template<typename Type>
    struct chrono_parts_of;

    template<>
    struct chrono_parts_of<chrono::day>
        : integral_constant<unsigned, chrono_part::day>
    {};

    template<>
    struct chrono_parts_of<chrono::month>
        : integral_constant<unsigned, chrono_part::month>
    {};

    template<>
    struct chrono_parts_of<chrono::year>
        : integral_constant<unsigned, chrono_part::year>
    {};

    template<>
    struct chrono_parts_of<chrono::weekday>
        : integral_constant<unsigned, chrono_part::weekday>
    {};

    template<>
    struct chrono_parts_of<chrono::weekday_indexed>
        : integral_constant<unsigned, chrono_part::weekday>
    {};

    template<>
    struct chrono_parts_of<chrono::weekday_last>
        : integral_constant<unsigned, chrono_part::weekday>
    {};

    template<>
    struct chrono_parts_of<chrono::month_day>
        : integral_constant<unsigned, chrono_part::month | chrono_part::day>
    {};

    template<>
    struct chrono_parts_of<chrono::month_day_last>
        : integral_constant<unsigned, chrono_part::month>
    {};

    template<>
    struct chrono_parts_of<chrono::month_weekday>
        : integral_constant<unsigned,
                            chrono_part::month | chrono_part::weekday>
    {};

    template<>
    struct chrono_parts_of<chrono::month_weekday_last>
        : integral_constant<unsigned,
                            chrono_part::month | chrono_part::weekday>
    {};

    template<>
    struct chrono_parts_of<chrono::year_month>
        : integral_constant<unsigned, chrono_part::year | chrono_part::month>
    {};

    template<>
    struct chrono_parts_of<chrono::year_month_day>
        : integral_constant<unsigned, chrono_part::date>
    {};

    template<>
    struct chrono_parts_of<chrono::year_month_day_last>
        : integral_constant<unsigned, chrono_part::date>
    {};

    template<>
    struct chrono_parts_of<chrono::year_month_weekday>
        : integral_constant<unsigned, chrono_part::date>
    {};

    template<>
    struct chrono_parts_of<chrono::year_month_weekday_last>
        : integral_constant<unsigned, chrono_part::date>
    {};

    // a duration has a time, and a number, of which days may be a part
    template<typename Rep,
             typename Period>
    struct chrono_parts_of<chrono::duration<Rep, Period> >
        : integral_constant<unsigned,
                            chrono_part::time |
                            chrono_part::count>
    {};

    template<typename Duration>
    struct chrono_parts_of<chrono::hh_mm_ss<Duration> >
        : integral_constant<unsigned, chrono_part::time>
    {};

    template<typename Duration>
    struct chrono_parts_of<chrono::time_point<chrono::system_clock, Duration> >
        : integral_constant<unsigned,
                            chrono_part::date |
                            chrono_part::time |
                            chrono_part::zone>
    {};

    template<typename Duration>
    struct chrono_parts_of<chrono::time_point<chrono::utc_clock, Duration> >
        : integral_constant<unsigned,
                            chrono_part::date |
                            chrono_part::time |
                            chrono_part::zone>
    {};

    template<typename Duration>
    struct chrono_parts_of<chrono::time_point<chrono::tai_clock, Duration> >
        : integral_constant<unsigned,
                            chrono_part::date |
                            chrono_part::time |
                            chrono_part::zone>
    {};

    template<typename Duration>
    struct chrono_parts_of<chrono::time_point<chrono::gps_clock, Duration> >
        : integral_constant<unsigned,
                            chrono_part::date |
                            chrono_part::time |
                            chrono_part::zone>
    {};

    template<typename Duration>
    struct chrono_parts_of<chrono::time_point<chrono::file_clock, Duration> >
        : integral_constant<unsigned,
                            chrono_part::date |
                            chrono_part::time |
                            chrono_part::zone>
    {};

    template<typename Duration>
    struct chrono_parts_of<chrono::time_point<chrono::local_t, Duration> >
        : integral_constant<unsigned,
                            chrono_part::date | chrono_part::time>
    {};

    template<typename Duration>
    struct chrono_parts_of<chrono::internal::local_time_format_t<Duration> >
        : integral_constant<unsigned,
                            chrono_part::date |
                            chrono_part::time |
                            chrono_part::zone>
    {};


//==============================================================================
// 2.  THE NUMBER OF A DURATION
//==============================================================================

    /**
     * @brief Writes the number of a duration. One of a char is a number here.
     *
     * @param[in,out] _sink     where to.
     * @param[in]     _spec     the options.
     * @param[in]     _count    the number.
     * @param[in]     _context  the locale.
     */
    template<typename CharT,
             typename Rep,
             typename Context>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_count(
        format_sink<CharT>&       _sink,
        const format_spec<CharT>& _spec,
        const Rep&                _count,
        Context&                  _context,
        true_type
    )
    {
        typedef decltype(+_count) number;

        const number count = +_count;

        format_write_value(
            _sink,
            _spec,
            format_keep<CharT>(
                count,
                format_kind_c<format_argument_of<number, CharT>::value>()),
            _context.asked_locale());

        return;
    }

    /**
     * @brief Writes the number of a duration, one of a program's own type, as
     *        its formatter does.
     *
     * @param[in,out] _sink     where to.
     * @param[in]     _count    the number.
     * @param[in]     _context  the arguments and the locale.
     */
    template<typename CharT,
             typename Rep,
             typename Context>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_count(
        format_sink<CharT>& _sink,
        const format_spec<CharT>&,
        const Rep&          _count,
        Context&            _context,
        false_type
    )
    {
        typedef typename Context::iterator iterator;

        formatter<Rep, CharT>             written;
        basic_format_parse_context<CharT> none((basic_string_view<CharT>()));
        Context                           inner(iterator(_sink),
                                                _context.args(),
                                                _context.asked_locale());

        written.parse(none);
        written.format(_count,
                       inner);

        return;
    }

    /**
     * @brief Writes the number of a duration without its sign.
     *
     * @param[in,out] _sink     where to.
     * @param[in]     _spec     the options.
     * @param[in]     _count    the number, an integer.
     * @param[in]     _context  the locale.
     */
    template<typename CharT,
             typename Rep,
             typename Context>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_size(
        format_sink<CharT>&       _sink,
        const format_spec<CharT>& _spec,
        const Rep&                _count,
        Context&                  _context,
        true_type
    )
    {
        // the least integer has none that is without its sign
        const unsigned long long count =
            static_cast<unsigned long long>(_count);

        internal::chrono_put_count(_sink,
                                   _spec,
                                   (_count < Rep(0)) ? (0 - count) : count,
                                   _context,
                                   true_type());

        return;
    }

    /**
     * @brief Writes the number of a duration without its sign.
     *
     * @param[in,out] _sink     where to.
     * @param[in]     _spec     the options.
     * @param[in]     _count    the number, of another type.
     * @param[in]     _context  the locale.
     */
    template<typename CharT,
             typename Rep,
             typename Context>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_put_size(
        format_sink<CharT>&       _sink,
        const format_spec<CharT>& _spec,
        const Rep&                _count,
        Context&                  _context,
        false_type
    )
    {
        internal::chrono_put_count(_sink,
                                   _spec,
                                   (_count < Rep(0)) ? static_cast<Rep>(-_count)
                                                     : _count,
                                   _context,
                                   is_arithmetic<Rep>());

        return;
    }


//==============================================================================
// 3.  THE FORMATTER
//==============================================================================

    // chrono_formatter
    //   class: the formatter of a Type of <chrono> that is no duration.
    template<typename Type,
             typename CharT>
    class chrono_formatter
    {
    public:
        /**
         * @brief Reads the options of a field.
         *
         * @param[in,out] _context  what is left of the format string.
         * @return The end of the options.
         */
        RE_STD_CONSTEXPR_CPP20
        typename basic_format_parse_context<CharT>::iterator
        parse(
            basic_format_parse_context<CharT>& _context
        )
        {
            return internal::chrono_parse_spec(
                _context,
                m_spec,
                static_cast<unsigned>(chrono_parts_of<Type>::value),
                false);
        }

        /**
         * @brief Writes a value.
         *
         * @param[in]     _value    the value.
         * @param[in,out] _context  where to, and the arguments.
         * @return Where the text ends.
         */
        template<typename Context>
        RE_STD_CONSTEXPR_CPP20
        typename Context::iterator
        format(
            const Type& _value,
            Context&    _context
        ) const
        {
            const format_spec<CharT> spec = format_resolve(m_spec.common,
                                                           _context);

            typename Context::iterator out = _context.out();

            if (spec.width <= 0)
            {
                m_write(out.sink(),
                        _value,
                        _context);

                return out;
            }

            format_string_sink<CharT> written;

            m_write(written,
                    _value,
                    _context);
            format_write_words(out.sink(),
                               spec,
                               written.view());

            return out;
        }

    private:
        chrono_format_spec<CharT> m_spec;

        /**
         * @brief Writes the value alone.
         *
         * @param[in,out] _sink     where to.
         * @param[in]     _value    the value.
         * @param[in]     _context  the locale.
         */
        template<typename Context>
        RE_STD_CONSTEXPR_CPP20
        void
        m_write(
            format_sink<CharT>& _sink,
            const Type&         _value,
            const Context&      _context
        ) const
        {
            chrono_writer<CharT> writer(_sink,
                                        m_spec.common.localized,
                                        _context.asked_locale());

            // both are looked up by what they are given, for those of a time
            // zone are in a header that may come later
            if (m_spec.begin == m_spec.end)
            {
                chrono_put_plain(writer,
                                 _value);
            }
            else
            {
                chrono_take(writer.fields,
                            _value);
                writer.put_specs(m_spec.begin,
                                 m_spec.end);
            }

            return;
        }
    };

    // chrono_formatter<duration<Rep, Period>, CharT>
    //   class: that of a duration. Its number is written as <format> writes a
    // Rep.
    template<typename Rep,
             typename Period,
             typename CharT>
    class chrono_formatter<chrono::duration<Rep, Period>, CharT>
    {
        // is_floating
        //   constant: whether the number may have a precision.
        static constexpr bool is_floating = is_floating_point<Rep>::value;

    public:
        /**
         * @brief Reads the options of a field.
         *
         * @param[in,out] _context  what is left of the format string.
         * @return The end of the options.
         */
        RE_STD_CONSTEXPR_CPP20
        typename basic_format_parse_context<CharT>::iterator
        parse(
            basic_format_parse_context<CharT>& _context
        )
        {
            return internal::chrono_parse_spec(
                _context,
                m_spec,
                static_cast<unsigned>(
                chrono_parts_of<chrono::duration<Rep, Period> >::value),
                is_floating);
        }

        /**
         * @brief Writes a duration.
         *
         * @param[in]     _value    the duration.
         * @param[in,out] _context  where to, and the arguments.
         * @return Where the text ends.
         */
        template<typename Context>
        RE_STD_CONSTEXPR_CPP20
        typename Context::iterator
        format(
            const chrono::duration<Rep, Period>& _value,
            Context&                     _context
        ) const
        {
            format_spec<CharT> spec = format_resolve(m_spec.common,
                                                     _context);
            const int          precision = spec.precision;

            typename Context::iterator out = _context.out();

            // a precision is that of the number, and would cut the text
            spec.precision = -1;

            if (spec.width <= 0)
            {
                m_write(out.sink(),
                        _value,
                        precision,
                        _context);

                return out;
            }

            format_string_sink<CharT> written;

            m_write(written,
                    _value,
                    precision,
                    _context);
            format_write_words(out.sink(),
                               spec,
                               written.view());

            return out;
        }

    private:
        chrono_format_spec<CharT> m_spec;

        /**
         * @brief Writes the duration alone.
         *
         * @param[in,out] _sink       where to.
         * @param[in]     _value      the duration.
         * @param[in]     _precision  of its number, or -1.
         * @param[in,out] _context    the arguments and the locale.
         */
        template<typename Context>
        RE_STD_CONSTEXPR_CPP20
        void
        m_write(
            format_sink<CharT>&          _sink,
            const chrono::duration<Rep, Period>& _value,
            int                          _precision,
            Context&                     _context
        ) const
        {
            chrono_writer<CharT> writer(_sink,
                                        m_spec.common.localized,
                                        _context.asked_locale());

            writer.fields.numerator   = Period::num;
            writer.fields.denominator = Period::den;

            if (m_spec.begin == m_spec.end)
            {
                // as a stream does: with 6 figures, and the groups of a locale
                format_spec<CharT> spec;

                spec.precision = _precision;
                spec.type      = is_floating ? 'g' : '\0';
                spec.localized = m_spec.common.localized;
                internal::chrono_put_count(_sink,
                                           spec,
                                           _value.count(),
                                           _context,
                                           is_arithmetic<Rep>());
                writer.put_unit();

                return;
            }

            internal::chrono_take(writer.fields,
                                  _value);

            if (!m_spec.has_count)
            {
                writer.put_specs(m_spec.begin,
                                 m_spec.end);

                return;
            }

            format_string_sink<CharT> count;
            format_spec<CharT>        spec;

            spec.precision = _precision;
            internal::chrono_put_size(count,
                                      spec,
                                      _value.count(),
                                      _context,
                                      is_integral<Rep>());

            const basic_string_view<CharT> text = count.view();

            writer.count      = text.data();
            writer.count_size = text.size();
            writer.put_specs(m_spec.begin,
                             m_spec.end);

            return;
        }
    };

}  // internal


//==============================================================================
// 4.  FORMATTER
//==============================================================================

// formatter
//   struct: that of each type of <chrono>.
template<typename Rep,
         typename Period,
         typename CharT>
struct formatter<chrono::duration<Rep, Period>, CharT>
    : internal::chrono_formatter
      <
          chrono::duration<Rep, Period>,
          CharT
      >
{};

template<typename CharT>
struct formatter<chrono::day, CharT>
    : internal::chrono_formatter
      <
          chrono::day,
          CharT
      >
{};

template<typename CharT>
struct formatter<chrono::month, CharT>
    : internal::chrono_formatter
      <
          chrono::month,
          CharT
      >
{};

template<typename CharT>
struct formatter<chrono::year, CharT>
    : internal::chrono_formatter
      <
          chrono::year,
          CharT
      >
{};

template<typename CharT>
struct formatter<chrono::weekday, CharT>
    : internal::chrono_formatter
      <
          chrono::weekday,
          CharT
      >
{};

template<typename CharT>
struct formatter<chrono::weekday_indexed, CharT>
    : internal::chrono_formatter
      <
          chrono::weekday_indexed,
          CharT
      >
{};

template<typename CharT>
struct formatter<chrono::weekday_last, CharT>
    : internal::chrono_formatter
      <
          chrono::weekday_last,
          CharT
      >
{};

template<typename CharT>
struct formatter<chrono::month_day, CharT>
    : internal::chrono_formatter
      <
          chrono::month_day,
          CharT
      >
{};

template<typename CharT>
struct formatter<chrono::month_day_last, CharT>
    : internal::chrono_formatter
      <
          chrono::month_day_last,
          CharT
      >
{};

template<typename CharT>
struct formatter<chrono::month_weekday, CharT>
    : internal::chrono_formatter
      <
          chrono::month_weekday,
          CharT
      >
{};

template<typename CharT>
struct formatter<chrono::month_weekday_last, CharT>
    : internal::chrono_formatter
      <
          chrono::month_weekday_last,
          CharT
      >
{};

template<typename CharT>
struct formatter<chrono::year_month, CharT>
    : internal::chrono_formatter
      <
          chrono::year_month,
          CharT
      >
{};

template<typename CharT>
struct formatter<chrono::year_month_day, CharT>
    : internal::chrono_formatter
      <
          chrono::year_month_day,
          CharT
      >
{};

template<typename CharT>
struct formatter<chrono::year_month_day_last, CharT>
    : internal::chrono_formatter
      <
          chrono::year_month_day_last,
          CharT
      >
{};

template<typename CharT>
struct formatter<chrono::year_month_weekday, CharT>
    : internal::chrono_formatter
      <
          chrono::year_month_weekday,
          CharT
      >
{};

template<typename CharT>
struct formatter<chrono::year_month_weekday_last, CharT>
    : internal::chrono_formatter
      <
          chrono::year_month_weekday_last,
          CharT
      >
{};

template<typename Duration,
         typename CharT>
struct formatter<chrono::hh_mm_ss<Duration>, CharT>
    : internal::chrono_formatter
      <
          chrono::hh_mm_ss<Duration>,
          CharT
      >
{};

template<typename Duration,
         typename CharT>
struct formatter<chrono::time_point<chrono::system_clock, Duration>, CharT>
    : internal::chrono_formatter
      <
          chrono::time_point<chrono::system_clock, Duration>,
          CharT
      >
{};

template<typename Duration,
         typename CharT>
struct formatter<chrono::time_point<chrono::utc_clock, Duration>, CharT>
    : internal::chrono_formatter
      <
          chrono::time_point<chrono::utc_clock, Duration>,
          CharT
      >
{};

template<typename Duration,
         typename CharT>
struct formatter<chrono::time_point<chrono::tai_clock, Duration>, CharT>
    : internal::chrono_formatter
      <
          chrono::time_point<chrono::tai_clock, Duration>,
          CharT
      >
{};

template<typename Duration,
         typename CharT>
struct formatter<chrono::time_point<chrono::gps_clock, Duration>, CharT>
    : internal::chrono_formatter
      <
          chrono::time_point<chrono::gps_clock, Duration>,
          CharT
      >
{};

template<typename Duration,
         typename CharT>
struct formatter<chrono::time_point<chrono::file_clock, Duration>, CharT>
    : internal::chrono_formatter
      <
          chrono::time_point<chrono::file_clock, Duration>,
          CharT
      >
{};

template<typename Duration,
         typename CharT>
struct formatter<chrono::time_point<chrono::local_t, Duration>, CharT>
    : internal::chrono_formatter
      <
          chrono::time_point<chrono::local_t, Duration>,
          CharT
      >
{};

template<typename Duration,
         typename CharT>
struct formatter<chrono::internal::local_time_format_t<Duration>, CharT>
    : internal::chrono_formatter
      <
          chrono::internal::local_time_format_t<Duration>,
          CharT
      >
{};


//==============================================================================
// 5.  WHETHER A STREAM MAY BE WRITTEN TO DIRECTLY
//==============================================================================

namespace internal
{

    // format_is_quick
    //   trait: that they may be written straight to a stream: no formatter here
    // waits for a lock. That of a duration of a program's own type may.
    template<typename      Rep,
             typename      Period,
             format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::duration<Rep, Period>,
                           Family,
                           Wide>
        : is_arithmetic<Rep>
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::day,
                           Family,
                           Wide>
        : true_type
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::month,
                           Family,
                           Wide>
        : true_type
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::year,
                           Family,
                           Wide>
        : true_type
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::weekday,
                           Family,
                           Wide>
        : true_type
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::weekday_indexed,
                           Family,
                           Wide>
        : true_type
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::weekday_last,
                           Family,
                           Wide>
        : true_type
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::month_day,
                           Family,
                           Wide>
        : true_type
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::month_day_last,
                           Family,
                           Wide>
        : true_type
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::month_weekday,
                           Family,
                           Wide>
        : true_type
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::month_weekday_last,
                           Family,
                           Wide>
        : true_type
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::year_month,
                           Family,
                           Wide>
        : true_type
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::year_month_day,
                           Family,
                           Wide>
        : true_type
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::year_month_day_last,
                           Family,
                           Wide>
        : true_type
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::year_month_weekday,
                           Family,
                           Wide>
        : true_type
    {};

    template<format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::year_month_weekday_last,
                           Family,
                           Wide>
        : true_type
    {};

    template<typename      Duration,
             format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::hh_mm_ss<Duration>,
                           Family,
                           Wide>
        : true_type
    {};

    template<typename      Duration,
             format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::time_point<chrono::system_clock, Duration>,
                           Family,
                           Wide>
        : true_type
    {};

    template<typename      Duration,
             format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::time_point<chrono::utc_clock, Duration>,
                           Family,
                           Wide>
        : true_type
    {};

    template<typename      Duration,
             format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::time_point<chrono::tai_clock, Duration>,
                           Family,
                           Wide>
        : true_type
    {};

    template<typename      Duration,
             format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::time_point<chrono::gps_clock, Duration>,
                           Family,
                           Wide>
        : true_type
    {};

    template<typename      Duration,
             format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::time_point<chrono::file_clock, Duration>,
                           Family,
                           Wide>
        : true_type
    {};

    template<typename      Duration,
             format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::time_point<chrono::local_t, Duration>,
                           Family,
                           Wide>
        : true_type
    {};

    template<typename      Duration,
             format_family Family,
             format_family Wide>
    struct format_is_quick<chrono::internal::local_time_format_t<Duration>,
                           Family,
                           Wide>
        : true_type
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_FORMAT_HPP
