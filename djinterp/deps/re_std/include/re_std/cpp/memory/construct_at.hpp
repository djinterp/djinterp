/*******************************************************************************
* re_std [memory]                                               construct_at.hpp
*
* placement-new wrapper, normalised to look like a function call:
*   re_std::construct_at(_p, _args...) is equivalent to
*   ::new (static_cast<void*>(_p)) T(re_std::forward<Args>(_args)...).
* The C++20 std introduces this so that constexpr-allocator code can
* construct objects at known addresses without writing the placement-new
* expression directly (which is not constexpr until C++20).
*
* portability:
*   re_std back-ports the function to C++11+. The constexpr qualification
* is honest: it is applied only on C++20+, where the compiler is
* required to permit placement new in constant expressions. On C++11
* through C++17 the function is plain, matching what the language
* permits.
*
* C++11+ floor:
*   Requires variadic templates and perfect forwarding. On C++98/03 the
* header is empty. Code that needs construct_at on C++98 must do the
* placement-new directly.
*
* HOW TO USE
* ----------
*   Include this header for re_std::construct_at, part of re_std's <memory>; it
* needs C++11 or later.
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
* path:      /include/re_std/cpp/memory/construct_at.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.01
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_CONSTRUCT_AT_HPP
#define RE_STD_MEMORY_CONSTRUCT_AT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #if !RE_STD_HAS_HEADER_NEW
        // without <new>, placement-new is not declared. Skip the entire
        // body rather than emitting a hard error.
    #else

        #include <new>                     // placement new
        #include "../utility/forward.hpp"  // forward

namespace re_std
{

// =============================================================================
// construct_at
// =============================================================================

/**
 * @brief Builds a T at _p from _args, by placement new; constexpr, as C++20
 *        allows placement new there.
 *
 * @param[in] _p     the storage.
 * @param[in] _args  T's constructor's arguments, forwarded.
 * @return _p, as the new object's pointer.
 */
#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    template<typename T,
             typename... Args>
    constexpr
    T*
    construct_at(
        T*        _p,
        Args&&... _args
    )
    {
        return ::new (static_cast<void*>(_p))
            T(re_std::forward<Args>(_args)...);
    }

#else

    /**
     * @brief Builds a T at _p from _args, by placement new (before C++20, not
     *        constexpr).
     *
     * @param[in] _p     the storage.
     * @param[in] _args  T's constructor's arguments, forwarded.
     * @return _p, as the new object's pointer.
     */
    template<typename T,
             typename... Args>
    T*
    construct_at(
        T*        _p,
        Args&&... _args
    )
    {
        return ::new (static_cast<void*>(_p))
            T(re_std::forward<Args>(_args)...);
    }

#endif

}  // re_std
    #endif  // RE_STD_HAS_HEADER_NEW

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_CONSTRUCT_AT_HPP
