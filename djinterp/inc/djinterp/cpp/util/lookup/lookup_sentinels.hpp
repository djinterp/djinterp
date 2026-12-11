/*******************************************************************************
* djinterp [utility]                                        lookup_sentinels.hpp
*
* The two lookup sentinels, factored into their own dependency-free header so
* that both lookup.hpp (the search families) and bsearch.hpp (the engine the
* sorted family delegates to) can share them without a cyclic include.
* `bsearch.hpp` reports misses with these values; `lookup.hpp` re-exports them
* as part of its public surface (sections 1 and onward). Nothing else belongs
* here.
*
* HOW TO USE
* ----------
*   Compare a lookup's result with DLookupNotFound, or an index with
* lookup_npos; lookup.hpp re-exports both.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/cpp/util/lookup/lookup_sentinels.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.03
*                                                            revised: 2026.12.06
*******************************************************************************/

#ifndef DJINTERP_UTIL_LOOKUP_SENTINELS_HPP
#define DJINTERP_UTIL_LOOKUP_SENTINELS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../djinterp.hpp"  // framework root


NS_DJINTERP

// DLookupNotFound
//   type: sentinel returned by find_*<...>::type (and DBsearchBy) when no
// entry matches the search.  Inspectable: callers can detect a miss via the
// ::found bool or by checking the returned type against this tag.
struct DLookupNotFound
{};

// lookup_npos
//   value: "no position" sentinel - the maximum value of
// std::size_t. Mirrors the std::string::npos convention: an
// unsigned-max marker returned by lookups to mean "not found".
// Kept unsigned (not ssize_t) so comparisons against .size() and
// other size_t indices stay sign-clean.
//
//   Resolution order:
//     1. C++17+   - inline variable: a single definition shared
//        across all translation units.
//     2. C++11/14 - static constexpr: internal linkage, so each TU
//        gets its own copy. Harmless for an integral by-value
//        constant; the only observable difference is the variable's
//        address, which a sentinel never depends on.
#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    inline constexpr std::size_t lookup_npos = static_cast<std::size_t>(-1);
#else
    static constexpr std::size_t lookup_npos = static_cast<std::size_t>(-1);
#endif  // D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES

NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_UTIL_LOOKUP_SENTINELS_HPP
