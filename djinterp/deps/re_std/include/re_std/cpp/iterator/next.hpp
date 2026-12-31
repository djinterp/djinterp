/*******************************************************************************
* re_std [iterator]                                                     next.hpp
*
* next function header:
* next(_it, _n=1) returns a copy of _it advanced by _n positions.
* Convenience wrapper around advance() that takes the iterator by
* value and returns the result.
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
* path:      /include/re_std/cpp/iterator/next.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.08
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_NEXT_HPP
#define RE_STD_ITERATOR_NEXT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    #include "./iterator_traits.hpp"  // iterator_traits
    #include "./advance.hpp"          // advance


namespace re_std
{

/**
 * @brief Returns the iterator _n ahead of _it.
 *
 * @param[in] _it  the iterator.
 * @param[in] _n   the distance; 1 by default.
 * @pre    _n is not negative unless It is bidirectional.
 * @return the iterator, advanced.
 */
template<typename It>
RE_STD_CONSTEXPR_CPP14
It
next(
    It                                            _it,
    typename iterator_traits<It>::difference_type _n = 1
)
{
    re_std::advance(_it,
                    _n);

    return _it;
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_NEXT_HPP
