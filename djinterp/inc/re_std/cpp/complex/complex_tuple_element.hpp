/*******************************************************************************
* djinterp [re_std]                                    complex_tuple_element.hpp
*
* tuple_element for complex:
*   The type of either part of a complex number, C++26's; here from C++11, where
* tuple_element starts.
*
* HOW TO USE
* ----------
*   Include this header for re_std::tuple_element<Index, re_std::complex<Type>
* >, part of re_std's <complex>.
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
* path:      /inc/re_std/cpp/complex/complex_tuple_element.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_COMPLEX_TUPLE_ELEMENT_HPP
#define RE_STD_COMPLEX_TUPLE_ELEMENT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "./complex.hpp"               // complex
#include "../tuple/tuple_element.hpp"  // tuple_element


namespace re_std
{

// tuple_element<Index, complex<Type>>
//   trait: Type, for an Index of 0 or 1.
template<std::size_t Index,
         typename Type>
struct tuple_element<Index, complex<Type> >
{
    static_assert(Index < 2,
                  "re_std::tuple_element<I, complex<T>>: I must be 0 or 1");

    // type
    //   type: Type: both parts have it.
    typedef Type type;
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_COMPLEX_TUPLE_ELEMENT_HPP
