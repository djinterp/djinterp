/*******************************************************************************
* djinterp [re_std]                                       complex_tuple_size.hpp
*
* tuple_size for complex:
*   A complex number is a tuple of two, its real and its imaginary part,
* C++26's; here from C++11, where tuple_size starts.
*
* HOW TO USE
* ----------
*   Include this header for re_std::tuple_size<re_std::complex<Type> >, part of
* re_std's <complex>.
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
* path:      /inc/re_std/cpp/complex/complex_tuple_size.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_COMPLEX_TUPLE_SIZE_HPP
#define RE_STD_COMPLEX_TUPLE_SIZE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "./complex.hpp"                         // complex
#include "../tuple/tuple_size.hpp"               // tuple_size
#include "../type_traits/integral_constant.hpp"  // integral_constant


namespace re_std
{

// tuple_size<complex<Type>>
//   trait: 2, as a std::size_t integral_constant.
template<typename Type>
struct tuple_size<complex<Type> >
    : re_std::integral_constant<std::size_t, 2>
{};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_COMPLEX_TUPLE_SIZE_HPP
