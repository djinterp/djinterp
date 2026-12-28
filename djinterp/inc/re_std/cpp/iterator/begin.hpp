/*******************************************************************************
* djinterp [re_std]                                                    begin.hpp
*
* free-function begin(container) - the canonical way to start a range
* iteration in generic code. Three overload categories:
*
*   1. container with a member begin()       - delegates to c.begin()
*      (both const and non-const overloads)
*   2. raw array T(&)[N]                     - returns &arr[0]
*   3. initializer_list<E>                   - returns il.begin()
*
* generic algorithms should always use re_std::begin(c) rather than
* c.begin(), because (a) it handles arrays, and (b) ADL picks up
* user-defined begin overloads for types that don't have a member.
*
* the standard idiom for ADL-aware code:
*
*   using re_std::begin;
*   auto it = begin(c);
*
*   It gives way to std's wherever a call finds both; ./gives_way.hpp says how.
* So that idiom also takes what is std's, and the same with `using std::begin`
* what is re_std's.
*
* added in std C++11; size_t-based array overload existed earlier.
*
*   noexcept where what it calls is, as C++26 has it.
*
* HOW TO USE
* ----------
*   Include this header for re_std::begin, part of re_std's <iterator>; it needs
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
* path:      /inc/re_std/cpp/iterator/begin.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_BEGIN_HPP
#define RE_STD_ITERATOR_BEGIN_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "../initializer_list/begin.hpp"  // begin(initializer_list<E>)
    #include "./gives_way.hpp"                // gives_way
    // std
    #include <cstddef>  // size_t


namespace re_std
{

/**
 * @brief Returns the start of a container, by its member begin().
 *
 * @param[in,out] _c  the container.
 * @return _c.begin().
 */
template<typename    C,
         typename... More>
RE_STD_CONSTEXPR
auto
begin(
    C& _c,
    More...
) noexcept(noexcept(_c.begin()))
    -> typename internal::gives_way<decltype(_c.begin()), More...>::type
{
    return _c.begin();
}

/**
 * @brief Returns the start of a const container, by its member begin().
 *
 * @param[in] _c  the container.
 * @return _c.begin().
 */
template<typename    C,
         typename... More>
RE_STD_CONSTEXPR
auto
begin(
    const C& _c,
    More...
) noexcept(noexcept(_c.begin()))
    -> typename internal::gives_way<decltype(_c.begin()), More...>::type
{
    return _c.begin();
}

/**
 * @brief Returns the start of an array.
 *
 * @param[in,out] _arr  the array.
 * @return a pointer to its first element.
 */
template<typename    T,
         std::size_t N,
         typename... More>
RE_STD_CONSTEXPR
typename internal::gives_way<T*, More...>::type
begin(
    T (&_arr)[N],
    More...
) RE_STD_NOEXCEPT
{
    return _arr;
}

// 3. initializer_list: defined once, in initializer_list/begin.hpp, where
//    std declares it (<initializer_list>), and included above.

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_BEGIN_HPP
