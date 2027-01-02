/*******************************************************************************
* djinterp [re_std]                                                     data.hpp
*
* data function header:
* data(c) returns a pointer to the contiguous storage backing the
* container. For containers with member data(), forwards. For raw
* arrays, returns &arr[0]. For initializer_list, returns il.begin().
*
* added in std C++17. Requires the container to be contiguously
* stored — the standard does not enforce this at the type-system
* level, but calling data() on a non-contiguous container yields
* a pointer that does not generalise to the next element via ++.
*
*   It gives way to std's wherever a call finds both; ./gives_way.hpp says how.
*
*   noexcept where what it calls is, as C++26 has it.
*
* HOW TO USE
* ----------
*   Include this header for re_std::data, part of re_std's <iterator>; it needs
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
* path:      /inc/re_std/cpp/iterator/data.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_DATA_HPP
#define RE_STD_ITERATOR_DATA_HPP 1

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
 * @brief Returns a pointer to a container's storage.
 *
 * @param[in,out] _c  the container.
 * @return _c.data().
 */
template<typename    C,
         typename... More>
RE_STD_CONSTEXPR
auto
data(
    C& _c,
    More...
) noexcept(noexcept(_c.data()))
    -> typename internal::gives_way<decltype(_c.data()), More...>::type
{
    return _c.data();
}

/**
 * @brief Returns a pointer to a const container's storage.
 *
 * @param[in] _c  the container.
 * @return _c.data().
 */
template<typename    C,
         typename... More>
RE_STD_CONSTEXPR
auto
data(
    const C& _c,
    More...
) noexcept(noexcept(_c.data()))
    -> typename internal::gives_way<decltype(_c.data()), More...>::type
{
    return _c.data();
}

/**
 * @brief Returns a pointer to an array's first element.
 *
 * @param[in,out] _arr  the array.
 * @return _arr.
 */
template<typename    T,
         std::size_t N,
         typename... More>
RE_STD_CONSTEXPR
typename internal::gives_way<T*, More...>::type
data(
    T (&_arr)[N],
    More...
) RE_STD_NOEXCEPT
{
    return _arr;
}

/**
 * @brief Returns a pointer to an initializer list's elements.
 *
 * @param[in] _il  the list.
 * @return _il.begin().
 */
template<typename    E,
         typename... More>
RE_STD_CONSTEXPR
typename internal::gives_way<const E*, More...>::type
data(
    std::initializer_list<E> _il,
    More...
) RE_STD_NOEXCEPT
{
    return _il.begin();
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_DATA_HPP
