/*******************************************************************************
* djinterp [re_std]                                                     rend.hpp
*
* rend function header:
* rend(c) — reverse-iteration end. Pairs with rbegin(c).
*
*   It gives way to std's wherever a call finds both; ./gives_way.hpp says how.
*
*   noexcept where what it calls is, as C++26 has it.
*
* HOW TO USE
* ----------
*   Include this header for re_std::rend, part of re_std's <iterator>; it needs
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
* path:      /inc/re_std/cpp/iterator/rend.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_REND_HPP
#define RE_STD_ITERATOR_REND_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "./gives_way.hpp"         // gives_way
    #include "./reverse_iterator.hpp"  // reverse_iterator
    // std
    #include <cstddef>           // size_t
    #include <initializer_list>  // initializer_list


namespace re_std
{

/**
 * @brief Returns the reverse end of a container, by its member rend().
 *
 * @param[in,out] _c  the container.
 * @return _c.rend().
 */
template<typename    C,
         typename... More>
RE_STD_CONSTEXPR
auto
rend(
    C& _c,
    More...
) noexcept(noexcept(_c.rend()))
    -> typename internal::gives_way<decltype(_c.rend()), More...>::type
{
    return _c.rend();
}

/**
 * @brief Returns the reverse end of a const container, by its member rend().
 *
 * @param[in] _c  the container.
 * @return _c.rend().
 */
template<typename    C,
         typename... More>
RE_STD_CONSTEXPR
auto
rend(
    const C& _c,
    More...
) noexcept(noexcept(_c.rend()))
    -> typename internal::gives_way<decltype(_c.rend()), More...>::type
{
    return _c.rend();
}

/**
 * @brief Returns the reverse end of an array.
 *
 * @param[in,out] _arr  the array.
 * @return reverse_iterator<T*>(_arr).
 */
template<typename    T,
         std::size_t N,
         typename... More>
RE_STD_CONSTEXPR
typename internal::gives_way<reverse_iterator<T*>, More...>::type
rend(
    T (&_arr)[N],
    More...
) RE_STD_NOEXCEPT
{
    return reverse_iterator<T*>(_arr);
}

/**
 * @brief Returns the reverse end of an initializer list.
 *
 * @param[in] _il  the list.
 * @return reverse_iterator<const E*>(_il.begin()).
 */
template<typename    E,
         typename... More>
RE_STD_CONSTEXPR
typename internal::gives_way<reverse_iterator<const E*>, More...>::type
rend(
    std::initializer_list<E> _il,
    More...
) RE_STD_NOEXCEPT
{
    return reverse_iterator<const E*>(_il.begin());
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_REND_HPP
