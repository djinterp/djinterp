/*******************************************************************************
* djinterp [re_std]                                                   rbegin.hpp
*
* rbegin function header:
* rbegin(c) returns an iterator to the last element, traversing in
* reverse. For containers with member rbegin(), forwards. For raw
* arrays and initializer_list, wraps end()/il.end() in a
* reverse_iterator.
*
* added in std C++14.
*
*   It gives way to std's wherever a call finds both; ./gives_way.hpp says how.
*
*   noexcept where what it calls is, as C++26 has it.
*
* HOW TO USE
* ----------
*   Include this header for re_std::rbegin, part of re_std's <iterator>; it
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
* path:      /inc/re_std/cpp/iterator/rbegin.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_RBEGIN_HPP
#define RE_STD_ITERATOR_RBEGIN_HPP 1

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
 * @brief Returns the reverse start of a container, by its member rbegin().
 *
 * @param[in,out] _c  the container.
 * @return _c.rbegin().
 */
template<typename    C,
         typename... More>
RE_STD_CONSTEXPR
auto
rbegin(
    C& _c,
    More...
) noexcept(noexcept(_c.rbegin()))
    -> typename internal::gives_way<decltype(_c.rbegin()), More...>::type
{
    return _c.rbegin();
}

/**
 * @brief Returns the reverse start of a const container, by its member
 *        rbegin().
 *
 * @param[in] _c  the container.
 * @return _c.rbegin().
 */
template<typename    C,
         typename... More>
RE_STD_CONSTEXPR
auto
rbegin(
    const C& _c,
    More...
) noexcept(noexcept(_c.rbegin()))
    -> typename internal::gives_way<decltype(_c.rbegin()), More...>::type
{
    return _c.rbegin();
}

/**
 * @brief Returns the reverse start of an array.
 *
 * @param[in,out] _arr  the array.
 * @return reverse_iterator<T*>(_arr + N).
 */
template<typename    T,
         std::size_t N,
         typename... More>
RE_STD_CONSTEXPR
typename internal::gives_way<reverse_iterator<T*>, More...>::type
rbegin(
    T (&_arr)[N],
    More...
) RE_STD_NOEXCEPT
{
    return reverse_iterator<T*>(_arr + N);
}

/**
 * @brief Returns the reverse start of an initializer list.
 *
 * @param[in] _il  the list.
 * @return reverse_iterator<const E*>(_il.end()).
 */
template<typename    E,
         typename... More>
RE_STD_CONSTEXPR
typename internal::gives_way<reverse_iterator<const E*>, More...>::type
rbegin(
    std::initializer_list<E> _il,
    More...
) RE_STD_NOEXCEPT
{
    return reverse_iterator<const E*>(_il.end());
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_RBEGIN_HPP
