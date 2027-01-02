/*******************************************************************************
* re_std [format]                                                format_args.hpp
*
* The arguments of format, all together:
*   basic_format_args is a view of them, which a function of a program's own can
* take without a template: vformat and vformat_to do. make_format_args, in the
* header of that name, makes what it is a view of.
*
* HOW TO USE
* ----------
*   Include this header for re_std::basic_format_args, part of re_std's
* <format>. re_std::format_args is its name for char.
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
* path:      /include/re_std/cpp/format/format_args.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: WHERE THE ARGUMENTS OF A CALL ARE
    -------------------------------------------
2.  BASIC_FORMAT_ARGS
    -----------------
*/

#ifndef RE_STD_FORMAT_ARGS_HPP
#define RE_STD_FORMAT_ARGS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_arg.hpp"  // basic_format_arg

// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: WHERE THE ARGUMENTS OF A CALL ARE
//==============================================================================

namespace internal
{

    // format_arg_store
    //   struct: the arguments of a call, one after another. It keeps none of
    // the strings and objects they are; they have to be there as long as it is.
    template<typename    Context,
             typename... Args>
    struct format_arg_store
    {
        // count
        //   constant: how many there are.
        static constexpr std::size_t count = sizeof...(Args);

        basic_format_arg<Context> m_args[(count == 0) ? 1 : count];

        /**
         * @brief Keeps them.
         *
         * @param[in] _args  the arguments.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        format_arg_store(
            Args&... _args
        ) noexcept
            : m_args{basic_format_arg<Context>(format_making(), _args)...}
        {}
    };

}  // internal


//==============================================================================
// 2.  BASIC_FORMAT_ARGS
//==============================================================================

// basic_format_args
//   class: a view of the arguments of a call.
template<typename Context>
class basic_format_args
{
public:
    /**
     * @brief Makes a view of none.
     */
    constexpr
    basic_format_args() noexcept
        : m_args(nullptr),
          m_count(0)
    {}

    /**
     * @brief Makes a view of the arguments that make_format_args kept.
     *
     * @param[in] _store  they; it has to be there as long as the view is.
     */
    template<typename... Args>
    constexpr
    basic_format_args(
        const internal::format_arg_store<Context, Args...>& _store
    ) noexcept
        : m_args(_store.m_args),
          m_count(sizeof...(Args))
    {}

    /**
     * @brief Gives an argument.
     *
     * @param[in] _index  its number.
     * @return it, or none where there is none of that number.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_format_arg<Context>
    get(
        std::size_t _index
    ) const noexcept
    {
        if (_index < m_count)
        {
            return m_args[_index];
        }

        return basic_format_arg<Context>();
    }

private:
    const basic_format_arg<Context>* m_args;
    std::size_t                      m_count;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

    // basic_format_args
    //   deduction guide: the context of what make_format_args kept.
    template<typename    Context,
             typename... Args>
    basic_format_args(internal::format_arg_store<Context, Args...>)
        -> basic_format_args<Context>;

#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_ARGS_HPP
