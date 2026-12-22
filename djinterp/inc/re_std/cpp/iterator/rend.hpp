/*******************************************************************************
* djinterp [re_std]                                                     rend.hpp
*
* rend function header:
* rend(c) — reverse-iteration end. Pairs with rbegin(c).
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
* path:      /inc/re_std/cpp/iterator/rend.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_REND_HPP
#define RE_STD_ITERATOR_REND_HPP 1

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
 * @brief Returns the reverse end of a container, by its member rend().
 *
 * @param[in,out] _c  the container.
 * @return _c.rend().
 */
template<typename C>
RE_STD_CONSTEXPR
auto
rend(
    C& _c
) -> decltype(_c.rend())
{
    return _c.rend();
}

/**
 * @brief Returns the reverse end of a const container, by its member rend().
 *
 * @param[in] _c  the container.
 * @return _c.rend().
 */
template<typename C>
RE_STD_CONSTEXPR
auto
rend(
    const C& _c
) -> decltype(_c.rend())
{
    return _c.rend();
}

/**
 * @brief Returns the reverse end of an array.
 *
 * @param[in,out] _arr  the array.
 * @return reverse_iterator<T*>(_arr).
 */
template<typename T,
         std::size_t N>
RE_STD_CONSTEXPR
reverse_iterator<T*>
rend(
    T (&_arr)[N]
)
{
    return reverse_iterator<T*>(_arr);
}

/**
 * @brief Returns the reverse end of an initializer list.
 *
 * @param[in] _il  the list.
 * @return reverse_iterator<const E*>(_il.begin()).
 */
template<typename E>
RE_STD_CONSTEXPR
reverse_iterator<const E*>
rend(
    std::initializer_list<E> _il
)
{
    return reverse_iterator<const E*>(_il.begin());
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_REND_HPP
