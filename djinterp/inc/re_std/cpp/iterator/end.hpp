/*******************************************************************************
* djinterp [re_std]                                                      end.hpp
*
* end function header:
* free-function end(container) — see begin.hpp for design notes.
*
*   It gives way to std's wherever a call finds both; ./gives_way.hpp says how.
*
*   noexcept where what it calls is, as C++26 has it.
*
* HOW TO USE
* ----------
*   Include this header for re_std::end, part of re_std's <iterator>; it needs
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
* path:      /inc/re_std/cpp/iterator/end.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_END_HPP
#define RE_STD_ITERATOR_END_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "../initializer_list/end.hpp"  // end(initializer_list<E>)
    #include "./gives_way.hpp"              // gives_way
    // std
    #include <cstddef>  // size_t


namespace re_std
{

/**
 * @brief Returns the end of a container, by its member end().
 *
 * @param[in,out] _c  the container.
 * @return _c.end().
 */
template<typename    C,
         typename... More>
RE_STD_CONSTEXPR
auto
end(
    C& _c,
    More...
) noexcept(noexcept(_c.end()))
    -> typename internal::gives_way<decltype(_c.end()), More...>::type
{
    return _c.end();
}

/**
 * @brief Returns the end of a const container, by its member end().
 *
 * @param[in] _c  the container.
 * @return _c.end().
 */
template<typename    C,
         typename... More>
RE_STD_CONSTEXPR
auto
end(
    const C& _c,
    More...
) noexcept(noexcept(_c.end()))
    -> typename internal::gives_way<decltype(_c.end()), More...>::type
{
    return _c.end();
}

/**
 * @brief Returns the end of an array.
 *
 * @param[in,out] _arr  the array.
 * @return _arr + N.
 */
template<typename    T,
         std::size_t N,
         typename... More>
RE_STD_CONSTEXPR
typename internal::gives_way<T*, More...>::type
end(
    T (&_arr)[N],
    More...
) RE_STD_NOEXCEPT
{
    return _arr + N;
}

// initializer_list: defined once, in initializer_list/end.hpp, where std
// declares it (<initializer_list>), and included above.

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_END_HPP
