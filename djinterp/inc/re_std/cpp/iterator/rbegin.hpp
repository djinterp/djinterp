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
* path:      /inc/re_std/cpp/iterator/rbegin.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_RBEGIN_HPP
#define RE_STD_ITERATOR_RBEGIN_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // std
    #include <cstddef>           // size_t
    #include <initializer_list>  // initializer_list

    #include "./reverse_iterator.hpp"  // reverse_iterator


namespace re_std
{

/**
 * @brief Returns the reverse start of a container, by its member rbegin().
 *
 * @param[in,out] _c  the container.
 * @return _c.rbegin().
 */
template<typename C>
RE_STD_CONSTEXPR
auto
rbegin(
    C& _c
) -> decltype(_c.rbegin())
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
template<typename C>
RE_STD_CONSTEXPR
auto
rbegin(
    const C& _c
) -> decltype(_c.rbegin())
{
    return _c.rbegin();
}

/**
 * @brief Returns the reverse start of an array.
 *
 * @param[in,out] _arr  the array.
 * @return reverse_iterator<T*>(_arr + N).
 */
template<typename T,
         std::size_t N>
RE_STD_CONSTEXPR
reverse_iterator<T*>
rbegin(
    T (&_arr)[N]
)
{
    return reverse_iterator<T*>(_arr + N);
}

/**
 * @brief Returns the reverse start of an initializer list.
 *
 * @param[in] _il  the list.
 * @return reverse_iterator<const E*>(_il.end()).
 */
template<typename E>
RE_STD_CONSTEXPR
reverse_iterator<const E*>
rbegin(
    std::initializer_list<E> _il
)
{
    return reverse_iterator<const E*>(_il.end());
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_RBEGIN_HPP
