/*******************************************************************************
* re_std [memory]                                              allocator_arg.hpp
*
* tag type and constant marking allocator-extended ctors:
*   allocator_arg_t  -  empty tag struct.
*   allocator_arg    -  constexpr instance of allocator_arg_t.
*
* both are used to disambiguate constructors that take an allocator as
* their first argument (uses-allocator construction). pair, tuple,
* function, optional, etc. all have ctors of the form
*
*     T(allocator_arg_t, const Allocator&, ...)
*
* and the tag is what makes the overload resolvable at the call site:
*
*     re_std::tuple<int, std::string> t(allocator_arg, my_alloc, 1, "x");
*                                       ^^^^^^^^^^^^^
*                                       this disambiguator
*
* tier behaviour for the allocator_arg constant (matches re_std::nullopt):
*   C++17+   inline constexpr  -  one address across all TUs.
*   C++11+   constexpr         -  internal linkage (per-TU address).
*                                 Fine: tag is used by value, not address.
*   C++98/03 static const      -  internal linkage. Same rationale.
*
* HOW TO USE
* ----------
*   Include this header for re_std::allocator_arg and re_std::allocator_arg_t,
* part of re_std's <memory>.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/memory/allocator_arg.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.01
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_MEMORY_ALLOCATOR_ARG_HPP
#define RE_STD_MEMORY_ALLOCATOR_ARG_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{

// =============================================================================
// allocator_arg_t
// =============================================================================

// allocator_arg_t
//   struct: empty disambiguator type. The explicit default ctor on
//           C++11+ matches the standard and prevents accidental
//           construction from `{}` in some contexts.
struct allocator_arg_t
{
    /**
     * @brief Makes the tag; explicit from C++11, so {} cannot become one by
     *        accident.
     */
    #if RE_STD_LANG_IS_CPP11_OR_HIGHER
        RE_STD_CONSTEXPR explicit
        allocator_arg_t() RE_STD_NOEXCEPT
        {
        }
    #else
        /**
         * @brief Makes the tag (C++98/03): not explicit there, and
         *        allocator_arg_t() works at every standard.
         */
        allocator_arg_t()
        {
        }
    #endif
};

// =============================================================================
// allocator_arg
// =============================================================================

// allocator_arg
//   constant: the canonical instance.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER

    inline constexpr allocator_arg_t allocator_arg{};

#elif RE_STD_LANG_IS_CPP11_OR_HIGHER

    // constexpr at namespace scope is internal linkage in C++11/14.
    // That is fine here: the tag is used by value at call sites, never
    // by address-comparison across TUs.
    constexpr allocator_arg_t allocator_arg = allocator_arg_t();

#else

    static const allocator_arg_t allocator_arg = allocator_arg_t();

#endif

}  // re_std


#endif  // RE_STD_MEMORY_ALLOCATOR_ARG_HPP
