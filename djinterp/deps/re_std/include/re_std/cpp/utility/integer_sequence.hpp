/*******************************************************************************
* re_std [utility]                                          integer_sequence.hpp
*
* compile-time integer pack:
*   integer_sequence<T, Is...> wraps a parameter pack of compile-time
* integer values. Most commonly used (via the index_sequence alias and
* the make_index_sequence factory) to expand a tuple's element list
* across a function call.
*
*   Members:
*     value_type     - the integer type T
*     static size()  - sizeof...(Is)
*
*   Family in this file:
*     integer_sequence<T, Is...>   - the class template
*     index_sequence<Is...>        - alias for integer_sequence<size_t, Is...>
*
*   The factory generators (make_integer_sequence, make_index_sequence,
*   index_sequence_for) live in make_integer_sequence.hpp.
*
*   STANDARD STATUS:
*   Introduced in C++14. Requires variadic templates and (for
* index_sequence) alias templates. Both are C++11+ features.
*
* HOW TO USE
* ----------
*   Include this header for re_std::integer_sequence and re_std::index_sequence,
* part of re_std's <utility>.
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
* path:      /include/re_std/cpp/utility/integer_sequence.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_UTILITY_INTEGER_SEQUENCE_HPP
#define RE_STD_UTILITY_INTEGER_SEQUENCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

// std
#include <cstddef>  // std::size_t


namespace re_std
{

// =============================================================================
// INTEGER_SEQUENCE
// =============================================================================

// integer_sequence
//   class: holds a compile-time pack of integer values of type Type.
// The size() function is constexpr-eligible from C++11 (single
// return statement of a sizeof... expression).
template<typename Type,
         Type... Values>
struct integer_sequence
{
    // value_type
    //   type: Type, the type of the integers.
    typedef Type value_type;

    /**
     * @brief Returns the number of values in the pack.
     *
     * @return sizeof...(Values).
     */
    static RE_STD_CONSTEXPR
    std::size_t size() noexcept
    {
        return sizeof...(Values);
    }
};

// =============================================================================
// INDEX_SEQUENCE
// =============================================================================

// index_sequence
//   alias: integer_sequence specialised on std::size_t. Available
// only when alias templates are; the generators in
// make_integer_sequence.hpp are gated the same way.
#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

    template<std::size_t... Indices>
    using index_sequence = integer_sequence<std::size_t, Indices...>;

#endif

}  // re_std

#endif  // RE_STD_LANG_HAS_VARIADIC_TEMPLATES


#endif  // RE_STD_UTILITY_INTEGER_SEQUENCE_HPP
