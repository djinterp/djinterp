/*******************************************************************************
* re_std [format]                                           make_format_args.hpp
*
* What a call of vformat is given:
*   make_format_args and make_wformat_args keep the arguments of a call, and
* format_args is a view of what they give.
*
*   THEY TAKE NO TEMPORARY, whose end would come before vformat reads it: keep a
* value in a variable first.
*
* HOW TO USE
* ----------
*   Include this header for re_std::make_format_args, part of re_std's <format>.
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
* path:      /include/re_std/cpp/format/make_format_args.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_FORMAT_MAKE_FORMAT_ARGS_HPP
#define RE_STD_FORMAT_MAKE_FORMAT_ARGS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_context.hpp"  // format_context
#include "./format_traits.hpp"   // format_all


namespace re_std
{
/**
 * @brief Keeps the arguments of a call, for vformat.
 *
 * @param[in] _args  the arguments; none is copied that is a string or of a type
 *                   of its own, so they have to be there as long as what is
 *                   returned.
 * @return what keeps them, and format_args takes.
 */
template<typename    Context = format_context,
         typename... Args>
RE_STD_CONSTEXPR_CPP20
internal::format_arg_store<Context, Args...>
make_format_args(
    Args&... _args
)
{
    static_assert(
        (internal::format_all
        <
            internal::format_is_written<Args,
                                        typename Context::char_type>::value...
        >::value),
        "an argument is of a type that re_std::formatter is not there for, or "
        "whose formatter has no format that is const");

    return internal::format_arg_store<Context, Args...>(_args...);
}

/**
 * @brief Keeps the arguments of a call with wchar_t, for vformat.
 *
 * @param[in] _args  the arguments.
 * @return what keeps them, and wformat_args takes.
 */
template<typename... Args>
RE_STD_CONSTEXPR_CPP20
internal::format_arg_store<wformat_context, Args...>
make_wformat_args(
    Args&... _args
)
{
    return re_std::make_format_args<wformat_context>(_args...);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_MAKE_FORMAT_ARGS_HPP
