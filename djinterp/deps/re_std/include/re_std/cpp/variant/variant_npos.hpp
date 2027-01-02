/*******************************************************************************
* re_std [variant]                                              variant_npos.hpp
*
* variant_npos sentinel header:
*   Constant returned by variant<Ts...>::index() when the variant
* is in the valueless-by-exception state (entered when an
* alternative's assignment throws and the variant cannot recover).
*
*   Value: static_cast<size_t>(-1).
*
* HOW TO USE
* ----------
*   Include this header for re_std::variant_npos, part of re_std's <variant>; it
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
* path:      /include/re_std/cpp/variant/variant_npos.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VARIANT_NPOS
    ------------
*/

#ifndef RE_STD_VARIANT_NPOS_HPP
#define RE_STD_VARIANT_NPOS_HPP 1

// std
#include <cstddef>  // size_t
// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{


//==============================================================================
// 1.  VARIANT_NPOS
//==============================================================================

RE_STD_CONSTEXPR std::size_t variant_npos = static_cast<std::size_t>(-1);

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_NPOS_HPP
