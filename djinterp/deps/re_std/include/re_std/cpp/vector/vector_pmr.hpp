/*******************************************************************************
* re_std [vector]                                                 vector_pmr.hpp
*
* a vector that asks a memory_resource:
*   pmr::vector<T> is vector<T> with a polymorphic_allocator, and so of one type
* wherever its memory comes from.
*
* HOW TO USE
* ----------
*   Include this header for re_std::pmr::vector, part of re_std's <vector>; its
* allocator is in re_std's <memory_resource>. std has it from C++17.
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
* path:      /include/re_std/cpp/vector/vector_pmr.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_VECTOR_PMR_HPP
#define RE_STD_VECTOR_PMR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "../memory_resource/polymorphic_allocator_fwd.hpp"  // of a type
    #include "./vector.hpp"                                      // vector


namespace re_std
{

namespace pmr
{

// vector
//   type: that vector.
template<typename Type>
using vector = re_std::vector<Type, polymorphic_allocator<Type> >;

}  // namespace pmr

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VECTOR_PMR_HPP
