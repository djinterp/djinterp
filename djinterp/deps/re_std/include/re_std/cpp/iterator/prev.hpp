/*******************************************************************************
* re_std [iterator]                                                     prev.hpp
*
* prev function header:
* prev(_it, _n=1) returns a copy of _it stepped backward by _n
* positions. Requires bidirectional or random-access category.
*
* implemented as advance(_it, -_n).
*
* added in std C++11.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <iterator> at once: it
* includes each header of its folder, iterator/.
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
* path:      /include/re_std/cpp/iterator/prev.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.08
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_PREV_HPP
#define RE_STD_ITERATOR_PREV_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include "./iterator_traits.hpp"  // iterator_traits
    #include "./advance.hpp"          // advance


namespace re_std
{

/**
 * @brief Returns the iterator _n before _it.
 *
 * @param[in] _it  the iterator, bidirectional.
 * @param[in] _n   the distance; 1 by default.
 * @return the iterator, moved back.
 */
template<typename It>
RE_STD_CONSTEXPR_CPP14
It
prev(
    It                                            _it,
    typename iterator_traits<It>::difference_type _n = 1
)
{
    re_std::advance(_it,
                    -_n);

    return _it;
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_PREV_HPP
