/*******************************************************************************
* re_std [format]                                                  format_to.hpp
*
* Text made of values, written through an iterator:
*   format_to writes to an array, to a std::back_inserter, or to any other
* output iterator, and format_to_n writes no more characters than it is told,
* and tells how many there would have been.
*
*   NEITHER WRITES A NULL CHARACTER at the end.
*
* HOW TO USE
* ----------
*   Include this header, or <format>'s umbrella, for re_std::format_to, part of
* re_std's <format>. A formatter of a program's own calls it with its context's
* out().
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
* path:      /include/re_std/cpp/format/format_to.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FORMAT_TO
    ---------
2.  FORMAT_TO_N
    -----------
*/

#ifndef RE_STD_FORMAT_TO_HPP
#define RE_STD_FORMAT_TO_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_context.hpp"    // format_context
#include "./format_string.hpp"     // format_string
#include "./formatter.hpp"         // formatter
#include "./make_format_args.hpp"  // make_format_args
#include "./range_formatter.hpp"   // formatter, of ranges
#include "./tuple_formatter.hpp"   // formatter, of tuples
#include "./format_sink.hpp"       // format_output_sink
#include "./vformat.hpp"           // vformat_to
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../type_traits/conditional.hpp"   // conditional
#include "../type_traits/is_void.hpp"       // is_void
#include "../type_traits/void_t.hpp"        // void_t
#include "../utility/move.hpp"              // move

// std
#include <cstddef>  // size_t, ptrdiff_t


namespace re_std
{


//==============================================================================
// 1.  FORMAT_TO
//==============================================================================

/**
 * @brief Writes arguments through an iterator.
 *
 * @param[in] _out     the iterator.
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @return the iterator behind what was written.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 */
template<typename    Out,
         typename... Args>
RE_STD_CONSTEXPR_CPP20
Out
format_to(
    Out                    _out,
    format_string<Args...> _format,
    Args&&...              _args
)
{
    return re_std::vformat_to(re_std::move(_out),
                              _format.get(),
                              re_std::make_format_args(_args...));
}

/**
 * @brief Writes arguments through an iterator.
 *
 * @param[in] _out     the iterator.
 * @param[in] _format  the format string: from C++20 on a constant, or what
 *                     dynamic_format gives.
 * @param[in] _args    the arguments.
 * @return the iterator behind what was written.
 * @throws format_error if the string is wrong, which it can be here if it was
 *         not checked.
 */
template<typename    Out,
         typename... Args>
RE_STD_CONSTEXPR_CPP20
Out
format_to(
    Out                     _out,
    wformat_string<Args...> _format,
    Args&&...               _args
)
{
    return re_std::vformat_to(re_std::move(_out),
                              _format.get(),
                              re_std::make_wformat_args(_args...));
}


//==============================================================================
// 2.  FORMAT_TO_N
//==============================================================================

namespace internal
{

    // format_difference
    //   trait: the type of the distances of an iterator: ptrdiff_t where the
    // iterator says it has none.
    template<typename Out,
             typename = void>
    struct format_difference
    {
        // type
        //   type: ptrdiff_t.
        typedef std::ptrdiff_t type;
    };

    // format_difference<Out, ...>
    //   trait: that of iterator_traits.
    template<typename Out>
    struct format_difference
    <
        Out,
        void_t<typename iterator_traits<Out>::difference_type>
    >
    {
        // type
        //   type: difference_type, or ptrdiff_t if that is void.
        typedef typename conditional
        <
            is_void<typename iterator_traits<Out>::difference_type>::value,
            std::ptrdiff_t,
            typename iterator_traits<Out>::difference_type
        >::type type;
    };

}  // internal

// format_to_n_result
//   struct: what format_to_n gives.
template<typename Out>
struct format_to_n_result
{
    Out                                             out;   // behind the last
    typename internal::format_difference<Out>::type size;  // of the whole text
};

/**
 * @brief Writes arguments through an iterator, a number of characters at most.
 *
 * @param[in] _out     the iterator.
 * @param[in] _count   the most characters.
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
RE_STD_CONSTEXPR_CPP20
format_to_n_result<Out>
format_to_n(
    Out                                             _out,
    typename internal::format_difference<Out>::type _count,
    format_string<Args...>                          _format,
    Args&&...                                       _args
)
{
    typedef typename internal::format_difference<Out>::type difference;

    internal::format_output_sink<Out, char> sink(
        re_std::move(_out),
        (_count > 0) ? static_cast<std::size_t>(_count) : 0u);

    internal::format_write_into<char>(sink,
                                      _format.get(),
                                      re_std::make_format_args(_args...),
                                      nullptr);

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
RE_STD_CONSTEXPR_CPP20
format_to_n_result<Out>
format_to_n(
    Out                                             _out,
    typename internal::format_difference<Out>::type _count,
    wformat_string<Args...>                         _format,
    Args&&...                                       _args
)
{
    typedef typename internal::format_difference<Out>::type difference;

    internal::format_output_sink<Out, wchar_t> sink(
        re_std::move(_out),
        (_count > 0) ? static_cast<std::size_t>(_count) : 0u);

    internal::format_write_into<wchar_t>(sink,
                                         _format.get(),
                                         re_std::make_wformat_args(_args...),
                                         nullptr);

    Out out = sink.finish();

    return format_to_n_result<Out>
    {
        re_std::move(out),
        static_cast<difference>(sink.count())
    };
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_TO_HPP
