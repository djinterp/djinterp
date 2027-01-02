/*******************************************************************************
* re_std [ranges]                                              subrange_kind.hpp
*
* subrange_kind enum header:
*   Provides the two-value enumeration that distinguishes a sized
* subrange from an unsized one. subrange<I, S, K> stores a cached
* size when K == subrange_kind::sized; the cached field is omitted
* when K == subrange_kind::unsized, saving a word per subrange.
*
*   PORTABILITY:
*   - C++11+: scoped enumeration (enum class : unsigned char).
*   - C++98/03: struct-wrapper fallback. subrange_kind is a struct
*     holding a sole nested unscoped enum 'sized / unsized', and a
*     value typedef. Calls of the form 'subrange_kind::sized' compile
*     unchanged on both paths.
*
* HOW TO USE
* ----------
*   Include this header for re_std::subrange_kind, part of re_std's <ranges>.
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
* path:      /include/re_std/cpp/ranges/subrange_kind.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SUBRANGE_KIND
    -------------
*/

#ifndef RE_STD_RANGES_SUBRANGE_KIND_HPP
#define RE_STD_RANGES_SUBRANGE_KIND_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  SUBRANGE_KIND
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// subrange_kind
//   enum: classifies a subrange as size-tracking (cached integer
// length) or not. The non-sized form omits the cached length and is
// the default when iter/sentinel are not sized_sentinel_for.
enum class subrange_kind : unsigned char
{
    unsized = 0,
    sized   = 1
};

#else

// subrange_kind
//   struct: C++98/03 stand-in for the scoped enum. Provides the same
// member names so that 'subrange_kind::sized' compiles on both paths.
// note: this is a struct not a namespace so it can appear as a
// non-type template parameter via its nested 'value' typedef.
struct subrange_kind
{
    enum value
    {
        unsized = 0,
        sized   = 1
    };
};

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_RANGES_SUBRANGE_KIND_HPP
