/*******************************************************************************
* djinterp [re_std]                                                    crend.hpp
*
* crend function header:
* crend(c) — explicit const reverse iteration end. Pairs with crbegin.
*
*   It gives way to std's wherever a call finds both; ./gives_way.hpp says how.
*
* HOW TO USE
* ----------
*   Include this header for re_std::crend, part of re_std's <iterator>; it needs
* C++11 or later.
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
* path:      /inc/re_std/cpp/iterator/crend.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_CREND_HPP
#define RE_STD_ITERATOR_CREND_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "./rend.hpp"       // rend
    #include "./gives_way.hpp"  // gives_way


namespace re_std
{

/**
 * @brief Returns the reverse end of a container, as a const iterator.
 *
 * @param[in] _c  the container.
 * @return re_std::rend(_c), _c being const.
 */
template<typename    C,
         typename... More>
RE_STD_CONSTEXPR
auto
crend(
    const C& _c,
    More...
) noexcept(noexcept(re_std::rend(_c)))
    -> typename internal::gives_way<decltype(re_std::rend(_c)), More...>::type
{
    return re_std::rend(_c);
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_CREND_HPP
