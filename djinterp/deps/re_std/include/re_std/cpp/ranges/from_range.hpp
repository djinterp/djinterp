/*******************************************************************************
* re_std [ranges]                                                 from_range.hpp
*
* The tag of a constructor that takes a range:
*   from_range_t, C++23's, tells the constructor of a container that its next
* argument is a range whose elements it is to take: re_std::string
* text(re_std::from_range, letters). from_range is one of it.
*
*   FROM C++11, where re_std's ranges begin. Below C++17 from_range is a
* constant of each translation unit, since a variable cannot be inline there.
*
* HOW TO USE
* ----------
*   Include this header, or that of the container, for re_std::from_range_t and
* re_std::from_range, part of re_std's <ranges>.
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
* path:      /include/re_std/cpp/ranges/from_range.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef RE_STD_RANGES_FROM_RANGE_HPP
#define RE_STD_RANGES_FROM_RANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

// from_range_t
//   struct: the type of the tag. It takes no braces that hold nothing, so that
// {} does not mean it.
struct from_range_t
{
    /**
     * @brief Makes the tag.
     */
    explicit
    from_range_t() = default;
};

// from_range
//   constant: the tag.
RE_STD_INLINE_VAR RE_STD_CONSTEXPR_VAR from_range_t from_range = from_range_t();

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_FROM_RANGE_HPP
