/*******************************************************************************
* re_std [utility]                                               unreachable.hpp
*
* unreachable-code marker:
*   Marks a code path as logically unreachable. Behaviour if reached
* is undefined; the compiler is free to optimise on that assumption,
* typically eliminating the surrounding code or using the marker as
* a hint for path analysis.
*
*   Wraps __builtin_unreachable on GCC / Clang / Intel and __assume(0)
* on MSVC. On unknown compilers, the function enters an infinite loop
* to satisfy [[noreturn]] without invoking UB-on-fall-through.
*
*   STANDARD STATUS:
*   Introduced in C++23. re_std back-ports to C++11+ via the existing
* compiler intrinsics, which all major compilers have shipped for years.
*
* HOW TO USE
* ----------
*   Include this header for re_std::unreachable, part of re_std's <utility>; it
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
* path:      /include/re_std/cpp/utility/unreachable.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_UTILITY_UNREACHABLE_HPP
#define RE_STD_UTILITY_UNREACHABLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

// =============================================================================
// UNREACHABLE
// =============================================================================

/**
 * @brief Marks a path as never reached, so the compiler may assume it is not.
 *
 * @note    [[noreturn]]; the body calls the platform's unreachable intrinsic,
 *          or loops forever on a compiler with none.
 * @warning Reaching it is undefined behavior.
 */
[[noreturn]] inline
void
unreachable() noexcept
{
    #if defined(RE_STD_COMPILER_GCC) \
        || defined(RE_STD_COMPILER_CLANG) \
        || defined(RE_STD_COMPILER_INTEL)
        __builtin_unreachable();
    #elif defined(RE_STD_COMPILER_MSVC)
        __assume(0);
    #else
        // fallback: infinite loop. Satisfies [[noreturn]] without
        // hitting fall-off-end UB.
        for ( ; ; )
        {}
    #endif
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_UTILITY_UNREACHABLE_HPP
