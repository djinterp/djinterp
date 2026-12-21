/*******************************************************************************
* djinterp [meta]                                                cpp_named03.hpp
*
* The C++03 named-requirement traits: the C++98 layer, unchanged.
*   C++03 introduced no new metaprogramming capabilities relevant to named
* requirement detection. This header includes cpp_named98.hpp unmodified and
* serves as a version-consistent entry point for C++03 compilation targets.
*   Supported requirements:
*     - DefaultConstructible  (is_default_constructible)
*     - CopyConstructible     (is_copy_constructible)
*     - CopyAssignable        (is_copy_assignable)
*     - Destructible          (is_destructible)
*   Unsupported (no rvalue references in C++03):
*     - MoveConstructible
*     - MoveAssignable
*
* HOW TO USE
* ----------
*   Include it, or the layer for your standard, and read
* re_std::is_copy_constructible<T>::value and the rest.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles at every level.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/meta/stl/cpp_named03.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.27
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_META_STL_CPP_NAMED03_HPP
#define DJINTERP_META_STL_CPP_NAMED03_HPP 1

// djinterp
#include "../../djinterp.hpp"  // framework root

// only meaningful in C++ mode
#ifndef __cplusplus
    #error "cpp_named03.hpp can only be used in C++ compilation mode"
#endif  // __cplusplus

// C++03 adds no relevant metaprogramming features over C++98
#include "cpp_named98.hpp"  // the C++98 layer, which this one extends


#endif  // DJINTERP_META_STL_CPP_NAMED03_HPP
