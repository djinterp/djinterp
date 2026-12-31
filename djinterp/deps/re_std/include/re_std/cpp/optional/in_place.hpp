/*******************************************************************************
* re_std [optional]                                                 in_place.hpp
*
* in_place_t / in_place:
*   Disambiguating tag type and instance used by optional, variant, any,
* expected, and other type-erased / sum-type containers to select the
* "construct the held object in-place from these arguments" overload.
*
*   Without this tag, a constructor like `optional(Args&&... args)` would
* be a forwarding-reference catch-all that conflicts with the conversion
* constructor `optional(U&& u)`. The standard's solution is to require
* in-place constructors to take an `in_place_t` first parameter:
*     optional<MyT> opt(in_place, ctor_arg_a, ctor_arg_b);
*
*   STANDARD STATUS:
*   Introduced in C++17 in <utility>. Provided here on C++11+ because
* optional and similar containers want it before the rest of <utility>
* is ported. Once the full <utility> umbrella exists, this file should
* be referenced from there; no migration of users is needed because the
* file path under /re_std/cpp/utility/ is the same it would have if shipped
* as part of the <utility> port from the start.
*
*   PORTABILITY:
*   Available on C++11 and later. C++98/03 omits the trait (the consumers
* it exists for, like optional with in-place construction, are themselves
* C++11+ only).
*
* HOW TO USE
* ----------
*   Include this header for re_std::in_place and re_std::in_place_t, part of
* re_std's <optional>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/optional/in_place.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_OPTIONAL_IN_PLACE_HPP
#define RE_STD_OPTIONAL_IN_PLACE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

    // in_place_t
    //   struct: tag type for in-place construction. Has an explicit
    //           default constructor so that callers must write
    //           `in_place_t{}` or use the `in_place` instance, never
    //           accidentally trigger it via brace-initialization.
    struct in_place_t
    {
        /**
         * @brief Makes the tag that asks for a value to be built in place.
         */
        explicit RE_STD_CONSTEXPR
        in_place_t() RE_STD_NOEXCEPT
        {}
    };

    // in_place
    //   constant: a default-constructed in_place_t. Use this where
    //             possible instead of `in_place_t{}` for readability.
    //
    //             Marked `inline` on C++17+ so all translation units
    //             share a single instance. On C++11/14 the variable
    //             has implicit internal linkage (per the const/constexpr
    //             namespace-scope rule), giving each TU its own copy -
    //             functionally indistinguishable since in_place_t is
    //             stateless.
    #if RE_STD_LANG_IS_CPP17_OR_HIGHER
        inline
    #endif
    RE_STD_CONSTEXPR in_place_t in_place{};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_OPTIONAL_IN_PLACE_HPP
