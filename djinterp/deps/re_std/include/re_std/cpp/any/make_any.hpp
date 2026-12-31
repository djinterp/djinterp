/*******************************************************************************
* re_std [any]                                                      make_any.hpp
*
* make_any factory header:
*   Provides factory functions for constructing re_std::any objects
* with emplaced values. Mirrors the C++17 std::make_any interface:
*   - make_any<T>(args...)                   - forwards to T constructor
*   - make_any<T>(initializer_list, args...) - initializer_list overload
*
*   PORTABILITY:
*   Requires variadic templates (C++11+). Not available on C++98/03;
* use direct construction via the any value constructors instead.
*
* HOW TO USE
* ----------
*   Include this header for re_std::make_any, part of re_std's <any>.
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
* path:      /include/re_std/cpp/any/make_any.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MAKE_ANY
    --------
*/

#ifndef RE_STD_ANY_MAKE_ANY_HPP
#define RE_STD_ANY_MAKE_ANY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./any.hpp"         // any, emplace

// gate: requires variadic templates
#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

// std
#include <initializer_list>  // initializer_list


namespace re_std
{


//==============================================================================
// 1.  MAKE_ANY
//==============================================================================

/**
 * @brief Constructs an any holding a Type built from _args.
 *
 * @param[in] _args  the arguments forwarded to Type's constructor.
 * @return the any.
 */
template<typename Type,
         typename... Args>
any
make_any(
    Args&&... _args
)
{
    any result;
    result.template emplace<Type>(static_cast<Args&&>(_args)...);

    return result;
}

/**
 * @brief Constructs an any holding a Type built from an initializer_list and
 *        _args.
 *
 * @param[in] _il    the list, passed first to Type's constructor.
 * @param[in] _args  the further arguments forwarded to Type's constructor.
 * @return the any.
 */
template<typename Type,
         typename U,
         typename... Args>
any
make_any(
    std::initializer_list<U> _il,
    Args&&...                _args
)
{
    any result;
    result.template emplace<Type>(_il,
                                  static_cast<Args&&>(_args)...);

    return result;
}

}  // re_std

#endif  // RE_STD_LANG_HAS_VARIADIC_TEMPLATES


#endif  // RE_STD_ANY_MAKE_ANY_HPP
