/*******************************************************************************
* re_std [array]                                                    to_array.hpp
*
* to_array factory header:
*   Provides the two C++20 to_array overloads:
*
*     to_array(Type (&)[N])    -> array<remove_cv_t<Type>, N>
*     to_array(Type (&&)[N])   -> array<remove_cv_t<Type>, N>
*
*   Both overloads strip cv-qualification from the element type and
* construct an array<remove_cv_t<Type>, N> by copying (lvalue
* overload) or moving (rvalue overload) each element.
*
*   PORTABILITY:
*   to_array entered the standard in C++20; re_std back-ports it to
* C++11 via index_sequence expansion. Requires:
*   - rvalue references (C++11+)
*   - variadic templates (C++11+)
*   - index_sequence + make_index_sequence (C++14+ in std; re_std
*     ships these in <utility> back-ported to C++11)
*
*   The implementation is constexpr from C++11 (matching std's C++20
* introduction-as-constexpr) — re_std is ahead of std on tier
* availability but offers the same constexpr-ness from intro.
*
*   MULTIDIMENSIONAL ARRAYS:
*   Type may not itself be an array type — to_array on a 2-D array
* is ill-formed per [array.creation]. re_std enforces this via
* static_assert.
*
*   Uses:
*     array.hpp                    - the array class
*     type_traits/remove_cv.hpp    - remove_cv trait
*     type_traits/is_array.hpp     - is_array trait (for the assert)
*     utility/integer_sequence.hpp - index_sequence machinery
*
* HOW TO USE
* ----------
*   Include this header for re_std::to_array, part of re_std's <array>.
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
* path:      /include/re_std/cpp/array/to_array.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TO_ARRAY (lvalue)
    -----------------
2.  TO_ARRAY (rvalue)
    -----------------
*/

#ifndef RE_STD_ARRAY_TO_ARRAY_HPP
#define RE_STD_ARRAY_TO_ARRAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


// gate: to_array requires variadic templates + rvalue references +
// index_sequence — effectively the same set as re_std::make_any.
#if ( RE_STD_LANG_HAS_VARIADIC_TEMPLATES &&                            \
      RE_STD_LANG_HAS_RVALUE_REFERENCES )

// std
#include <cstddef>  // size_t

#include "./array.hpp"                            // array
#include "../type_traits/remove_cv.hpp"           // remove_cv
#include "../type_traits/is_array.hpp"            // is_array
#include "../utility/integer_sequence.hpp"        // index_sequence
#include "../utility/make_integer_sequence.hpp"   // make_index_sequence

namespace re_std
{

namespace internal
{

    /**
     * @brief Copies the elements of a C array into an array, one per index of
     *        the pack.
     *
     * @param[in,out] _src  the C array.
     * @return an array whose elements are copies of the source's.
     */
    template<typename Type,
             std::size_t N,
             std::size_t... Is>
    RE_STD_CONSTEXPR
    array<typename re_std::remove_cv<Type>::type, N>
    to_array_lvalue(
        Type (&_src)[N],
        re_std::index_sequence<Is...>
    )
    {
        return array<typename re_std::remove_cv<Type>::type, N>{
            { _src[Is]... }
        };
    }

    /**
     * @brief Moves the elements of a C array into an array, one per index of
     *        the pack.
     *
     * @param[in,out] _src  the C array rvalue.
     * @return an array whose elements are moved from the source's.
     */
    template<typename Type,
             std::size_t N,
             std::size_t... Is>
    RE_STD_CONSTEXPR
    array<typename re_std::remove_cv<Type>::type, N>
    to_array_rvalue(
        Type (&&_src)[N],
        re_std::index_sequence<Is...>
    )
    {
        return array<typename re_std::remove_cv<Type>::type, N>{
            { static_cast<Type&&>(_src[Is])... }
        };
    }

}  // internal


//==============================================================================
// 1.  TO_ARRAY (lvalue)
//==============================================================================

/**
 * @brief Makes an array<remove_cv_t<Type>, N> from a C array, copying each
 *        element.
 *
 * @param[in,out] _src  the C array; its elements may not be arrays.
 * @return the new array.
 */
template<typename Type,
         std::size_t N>
RE_STD_CONSTEXPR
array<typename re_std::remove_cv<Type>::type, N>
to_array(
    Type (&_src)[N]
)
{
    // multidimensional input forbidden per [array.creation]/p2.
    static_assert(!re_std::is_array<Type>::value,
        "re_std::to_array: source array element type may not itself be an array");

    return internal::to_array_lvalue(_src,
                                     re_std::make_index_sequence<N>{});
}


//==============================================================================
// 2.  TO_ARRAY (rvalue)
//==============================================================================

/**
 * @brief Makes an array<remove_cv_t<Type>, N> from a C array rvalue, moving
 *        each element.
 *
 * @param[in,out] _src  the C array rvalue; its elements may not be arrays.
 * @return the new array.
 */
template<typename Type,
         std::size_t N>
RE_STD_CONSTEXPR
array<typename re_std::remove_cv<Type>::type, N>
to_array(
    Type (&&_src)[N]
)
{
    static_assert(!re_std::is_array<Type>::value,
        "re_std::to_array: source array element type may not itself be an array");

    return internal::to_array_rvalue(static_cast<Type (&&)[N]>(_src),
                                     re_std::make_index_sequence<N>{});
}

}  // re_std

#endif  // VARIADIC_TEMPLATES && RVALUE_REFERENCES


#endif  // RE_STD_ARRAY_TO_ARRAY_HPP
