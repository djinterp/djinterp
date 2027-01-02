/*******************************************************************************
* re_std [new]                                                     bad_alloc.hpp
*
* bad_alloc re-export header:
*   re_std::bad_alloc is a using-alias for std::bad_alloc — the
* exception thrown by the global operator new when memory allocation
* fails. The standard library's runtime supplies the actual
* implementation; re_std's role here is namespace-consistency so
* other re_std modules can write
*
*     throw re_std::bad_alloc();
*
* rather than crossing namespaces.
*
*   PORTABILITY:
*   std::bad_alloc has been in <new> since C++98 (was previously
* xalloc in pre-standard libraries). No back-port needed.
*
* HOW TO USE
* ----------
*   Include this header for re_std::bad_alloc, part of re_std's <new>.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/new/bad_alloc.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BAD_ALLOC
    ---------
*/

#ifndef RE_STD_NEW_BAD_ALLOC_HPP
#define RE_STD_NEW_BAD_ALLOC_HPP 1

// std
#include <new>  // bad_alloc
// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  BAD_ALLOC
//==============================================================================

// using-declaration; works across all standards. Drags std::bad_alloc
// into the re_std namespace by name without copying or aliasing — the
// type identity is preserved (catch on std::bad_alloc& still catches
// re_std::bad_alloc and vice versa).
using std::bad_alloc;

}  // re_std


#endif  // RE_STD_NEW_BAD_ALLOC_HPP
