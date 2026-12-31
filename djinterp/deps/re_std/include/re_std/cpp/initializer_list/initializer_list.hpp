/*******************************************************************************
* re_std [initializer_list]                                 initializer_list.hpp
*
* the initializer_list class template (compiler-magic re-export):
*   std::initializer_list is the only type a brace-init-list ( { ... } )
*   is ever materialised as; the compiler synthesises it directly and it
*   cannot be reimplemented portably. re_std therefore surfaces it via an
*   identity-preserving using-declaration: re_std::initializer_list IS
*   std::initializer_list, so a braced list binds to either spelling and
*   the two interoperate. C++11 baseline; no C++98 path exists, as the
*   language cannot form the type before C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::initializer_list, part of re_std's
* <initializer_list>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/initializer_list/initializer_list.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.05
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_INITIALIZER_LIST_HPP
#define RE_STD_INITIALIZER_LIST_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


// std
//   <initializer_list> is one of the few standard headers re_std is permitted
// to include directly (the type is compiler-provided and unimplementable).
// std
#include <initializer_list>  // initializer_list

namespace re_std
{

    // initializer_list
    //   type: identity-preserving re-export of std::initializer_list. The
    // compiler only ever materialises a brace-init-list as
    // std::initializer_list, so re_std::initializer_list IS that same type.
    using ::std::initializer_list;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_INITIALIZER_LIST_HPP
