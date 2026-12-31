/*******************************************************************************
* re_std [new]                                                       nothrow.hpp
*
* nothrow tag + constant header:
*   re_std::nothrow_t (tag type) and re_std::nothrow (constant) are
* using-declarations from std::. The non-throwing operator-new
* overload `operator new(size_t, nothrow_t const&)` is the only
* common use — the rest of the standard's nothrow infrastructure
* lives in the runtime.
*
*   PORTABILITY:
*   Both have been in <new> since C++98. No back-port needed.
*
* HOW TO USE
* ----------
*   Include this header for re_std::nothrow and re_std::nothrow_t, part of
* re_std's <new>.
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
* path:      /include/re_std/cpp/new/nothrow.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NOTHROW
    -------
*/

#ifndef RE_STD_NEW_NOTHROW_HPP
#define RE_STD_NEW_NOTHROW_HPP 1

// std
#include <new>  // nothrow
// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  NOTHROW
//==============================================================================

using std::nothrow_t;
using std::nothrow;

}  // re_std


#endif  // RE_STD_NEW_NOTHROW_HPP
