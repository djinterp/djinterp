/*******************************************************************************
* re_std [tuple]                                            forward_as_tuple.hpp
*
* forward_as_tuple factory header:
*   Constructs a tuple of forwarding references to its arguments.
* Suitable for forwarding heterogeneous arguments to a function that
* accepts a tuple, preserving value categories exactly:
*
*     forward_as_tuple(1, x, foo())
*       -> tuple<int&&, X&, Foo&&>
*
*   Note that the resulting tuple may contain dangling references if
* it outlives the temporaries bound to its rvalue elements; per the
* standard, forward_as_tuple is intended for immediate consumption.
*
*   PORTABILITY:
*   Requires variadic templates and rvalue references (C++11+).
*
* HOW TO USE
* ----------
*   Include this header for re_std::forward_as_tuple, part of re_std's <tuple>.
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
* path:      /include/re_std/cpp/tuple/forward_as_tuple.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FORWARD_AS_TUPLE
    ----------------
*/

#ifndef RE_STD_TUPLE_FORWARD_AS_TUPLE_HPP
#define RE_STD_TUPLE_FORWARD_AS_TUPLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_VARIADIC_TEMPLATES &&                            \
      RE_STD_LANG_HAS_RVALUE_REFERENCES )

// re_std
#include "./tuple.hpp"  // tuple


namespace re_std
{


//==============================================================================
// 1.  FORWARD_AS_TUPLE
//==============================================================================

/**
 * @brief Makes a tuple of references to the arguments: lvalues as lvalue
 *        references, rvalues as rvalue references.
 *
 * @param[in] _args  the arguments, forwarded.
 * @return a tuple<Types&&...>.
 */
template<typename... Types>
RE_STD_CONSTEXPR
tuple<Types&&...>
forward_as_tuple(
    Types&&... _args
) RE_STD_NOEXCEPT
{
    return tuple<Types&&...>(static_cast<Types&&>(_args)...);
}

}  // re_std

#endif  // variadic templates && rvalue references


#endif  // RE_STD_TUPLE_FORWARD_AS_TUPLE_HPP
