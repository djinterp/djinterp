/*******************************************************************************
* djinterp [re_std]                                                 dangling.hpp
*
* dangling:
*   What an algorithm gives back in the place of an iterator of a range that was
* handed to it as an rvalue, and is gone when it returns: a type that cannot be
* taken for one.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::dangling, part of re_std's <ranges>;
* it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/dangling.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_DANGLING_HPP
#define RE_STD_RANGES_DANGLING_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

namespace ranges
{

    // dangling
    //   struct: what stands for an iterator, or for a subrange, of a range that
    // is gone when it is given back. Made of anything, and good for nothing.
    struct dangling
    {
        dangling() = default;

        /**
         * @brief Makes one of what would have been given.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR
        dangling(
            Args&&...
        ) RE_STD_NOEXCEPT
        {}
    };

}  // ranges

using ranges::dangling;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_DANGLING_HPP
