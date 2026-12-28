/*******************************************************************************
* djinterp [re_std]                                                    empty.hpp
*
* empty function header:
* empty(c) returns true iff the container is empty. For containers
* with a member empty(), forwards. For raw arrays, always false (a
* zero-extent array is ill-formed in standard C++). For
* initializer_list, uses .size() == 0.
*
* added in std C++17.
*
*   It gives way to std's wherever a call finds both; ./gives_way.hpp says how.
*
*   noexcept where what it calls is, as C++26 has it.
*
* HOW TO USE
* ----------
*   Include this header for re_std::empty, part of re_std's <iterator>; it needs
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
* path:      /inc/re_std/cpp/iterator/empty.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_EMPTY_HPP
#define RE_STD_ITERATOR_EMPTY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "./gives_way.hpp"  // gives_way
    // std
    #include <cstddef>           // size_t
    #include <initializer_list>  // initializer_list


namespace re_std
{

/**
 * @brief Tests whether a container is empty.
 *
 * @param[in] _c  the container.
 * @return _c.empty().
 */
template<typename    C,
         typename... More>
RE_STD_CONSTEXPR
auto
empty(
    const C& _c,
    More...
) noexcept(noexcept(_c.empty()))
    -> typename internal::gives_way<decltype(_c.empty()), More...>::type
{
    return _c.empty();
}

/**
 * @brief Tests whether an array is empty: never, as an array of zero elements
 *        is ill-formed.
 *
 * @return false.
 */
template<typename    T,
         std::size_t N,
         typename... More>
RE_STD_CONSTEXPR
typename internal::gives_way<bool, More...>::type
empty(
    const T (&)[N],
    More...
) RE_STD_NOEXCEPT
{
    return false;
}

/**
 * @brief Tests whether an initializer list is empty.
 *
 * @param[in] _il  the list.
 * @return _il.size() == 0.
 */
template<typename    E,
         typename... More>
RE_STD_CONSTEXPR
typename internal::gives_way<bool, More...>::type
empty(
    std::initializer_list<E> _il,
    More...
) RE_STD_NOEXCEPT
{
    return _il.size() == 0;
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_EMPTY_HPP
