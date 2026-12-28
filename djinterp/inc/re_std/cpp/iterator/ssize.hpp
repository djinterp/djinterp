/*******************************************************************************
* djinterp [re_std]                                                    ssize.hpp
*
* The size of a container or an array, as a number that can be negative:
*   re_std::ssize(c) is c.size() in a signed type, ptrdiff_t or one that holds
* more; of an array it is the extent. std has it from C++20, re_std from C++11.
*
*   It gives way to std's wherever a call finds both; ./gives_way.hpp says how.
*
*   noexcept where what it calls is, as C++26 has it.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ssize, part of re_std's <iterator>; it needs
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
* path:      /inc/re_std/cpp/iterator/ssize.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_SSIZE_HPP
#define RE_STD_ITERATOR_SSIZE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "../type_traits/common_type.hpp"  // common_type
    #include "../type_traits/make_signed.hpp"  // make_signed
    #include "./gives_way.hpp"                 // gives_way
    // std
    #include <cstddef>  // size_t, ptrdiff_t


namespace re_std
{

namespace internal
{

    // signed_size
    //   trait: the type of a container's ssize: ptrdiff_t, or the signed kind
    // of Size if that holds more.
    template<typename Size>
    struct signed_size
        : common_type<std::ptrdiff_t, typename make_signed<Size>::type>
    {};

}  // internal

/**
 * @brief Gives a container's size, by its member size(), in a signed type.
 *
 * @param[in] _c  the container.
 * @return the size.
 */
template<typename    C,
         typename... More>
RE_STD_CONSTEXPR
auto
ssize(
    const C& _c,
    More...
) noexcept(noexcept(_c.size()))
    -> typename internal::gives_way
     <
         typename internal::signed_size<decltype(_c.size())>::type,
         More...
     >::type
{
    typedef typename internal::signed_size<decltype(_c.size())>::type Signed;

    return static_cast<Signed>(_c.size());
}

/**
 * @brief Gives an array's extent, in a signed type.
 *
 * @return the extent.
 */
template<typename    T,
         std::size_t N,
         typename... More>
RE_STD_CONSTEXPR
typename internal::gives_way<std::ptrdiff_t, More...>::type
ssize(
    const T (&)[N],
    More...
) RE_STD_NOEXCEPT
{
    return static_cast<std::ptrdiff_t>(N);
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_SSIZE_HPP
