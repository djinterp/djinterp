/*******************************************************************************
* re_std [chrono]                                                  last_spec.hpp
*
* chrono::last:
*   The word that stands for the last day of a month, or the last of a weekday
* in it: 2026y/February/last, and Friday[last].
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::last, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/last_spec.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_LAST_SPEC_HPP
#define RE_STD_CHRONO_LAST_SPEC_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

namespace chrono
{

    // last_spec
    //   struct: the type of last. It holds nothing.
    struct last_spec
    {
        /**
         * @brief Makes the word: only by its name, not from {}.
         */
        explicit
        last_spec() = default;
    };

    // last
    //   constant: the word.
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR last_spec last = last_spec();

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_LAST_SPEC_HPP
