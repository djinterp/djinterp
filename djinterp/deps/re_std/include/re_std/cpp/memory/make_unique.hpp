/*******************************************************************************
* re_std [memory]                                                make_unique.hpp
*
* factory functions for unique_ptr:
*   make_unique<T>(_args...)       single T,         value-initialized
*   make_unique<T[]>(_n)           dynamic array,     value-initialized
*   make_unique_for_overwrite<T>()    single T,      default-init (C++20+)
*   make_unique_for_overwrite<T[]>(_n) array,         default-init (C++20+)
*
* the bounded-array form (e.g. make_unique<int[5]>) is intentionally
* not provided. With both the non-array overload (1) and the
* unbounded-array overload (2) constrained out, calls of that form
* fail overload resolution at the call site — same end result as the
* standard's = delete spec, with less code.
*
* C++11+ floor:
*   make_unique was added in C++14, re_std back-ports to C++11.
*   make_unique_for_overwrite was added in C++20, re_std back-ports
*   to C++11+.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <memory> at once: it
* includes each header of its folder, memory/.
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
* path:      /include/re_std/cpp/memory/make_unique.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_MAKE_UNIQUE_HPP
#define RE_STD_MEMORY_MAKE_UNIQUE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // std
    #include <cstddef>  // size_t

    #include "./unique_ptr.hpp"                       // unique_ptr
    #include "../type_traits/enable_if.hpp"           // enable_if
    #include "../type_traits/is_array.hpp"            // is_array
    #include "../type_traits/is_unbounded_array.hpp"  // is_unbounded_array
    #include "../type_traits/remove_extent.hpp"       // remove_extent
    #include "../utility/forward.hpp"                 // forward


namespace re_std
{

// =============================================================================
// make_unique  -  non-array form (value-initialised)
// =============================================================================

/**
 * @brief Makes a unique_ptr<T> owning a T built from _args.
 *
 * @param[in] _args  T's constructor's arguments, forwarded.
 * @pre    T is not an array type; arrays have their own overload.
 * @return the unique_ptr.
 */
template<typename T,
         typename... Args>
typename enable_if
<
    !is_array<T>::value,
    unique_ptr<T>
>::type
make_unique(
    Args&&... _args
)
{
    return unique_ptr<T>(new T(re_std::forward<Args>(_args)...));
}

// =============================================================================
// make_unique  -  unbounded-array form (value-initialised)
// =============================================================================

/**
 * @brief Makes a unique_ptr<T[]> owning _n value-initialized elements.
 *
 * @param[in] _n  how many elements.
 * @pre    T is an array of unknown bound, such as int[]; int[5] has no
 *         overload.
 * @return the unique_ptr.
 */
template<typename T>
typename enable_if
<
    is_unbounded_array<T>::value,
    unique_ptr<T>
>::type
make_unique(
    std::size_t _n
)
{
    typedef typename remove_extent<T>::type element_type;

    return unique_ptr<T>(new element_type[_n]());
}

// =============================================================================
// make_unique_for_overwrite  -  C++20+
// =============================================================================
//
// The "for_overwrite" forms produce default-initialised storage (no
// parens on the new-expression), which for trivial types means
// uninitialised memory. The expectation is that the caller will
// immediately overwrite every element.
//
// std added this in C++20. re_std back-ports to C++11+.

#if RE_STD_LANG_IS_CPP11_OR_HIGHER  // (already true here, kept for clarity)

    /**
     * @brief Makes a unique_ptr<T> owning a default-initialized T: a scalar is
     *        left uninitialized.
     *
     * @return the unique_ptr.
     */
    template<typename T>
    typename enable_if
    <
        !is_array<T>::value,
        unique_ptr<T>
    >::type
    make_unique_for_overwrite()
    {
        return unique_ptr<T>(new T);
    }

    /**
     * @brief Makes a unique_ptr<T[]> owning _n default-initialized elements.
     *
     * @param[in] _n  how many elements.
     * @return the unique_ptr.
     */
    template<typename T>
    typename enable_if
    <
        is_unbounded_array<T>::value,
        unique_ptr<T>
    >::type
    make_unique_for_overwrite(
        std::size_t _n
    )
    {
        typedef typename remove_extent<T>::type element_type;

        return unique_ptr<T>(new element_type[_n]);
    }

#endif

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_MAKE_UNIQUE_HPP
