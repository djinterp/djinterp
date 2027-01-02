/*******************************************************************************
* re_std [iterator]                                             range_access.hpp
*
* What the header of every container brings of <iterator>:
*   begin, end, cbegin, cend, rbegin, rend, crbegin, crend, size, ssize, empty
* and data, each in a header of its own. std has them in <vector>, <string>,
* <array> and the like as well as in <iterator>, so the umbrella of a container
* includes this.
*
* HOW TO USE
* ----------
*   Include this header for all of them at once; it needs C++11 or later. Below
* that it is empty, as std has none of them there.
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
* path:      /include/re_std/cpp/iterator/range_access.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_ITERATOR_RANGE_ACCESS_HPP
#define RE_STD_ITERATOR_RANGE_ACCESS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./begin.hpp"       // begin
#include "./cbegin.hpp"      // cbegin
#include "./cend.hpp"        // cend
#include "./crbegin.hpp"     // crbegin
#include "./crend.hpp"       // crend
#include "./data.hpp"        // data
#include "./empty.hpp"       // empty
#include "./end.hpp"         // end
#include "./rbegin.hpp"      // rbegin
#include "./rend.hpp"        // rend
#include "./size.hpp"        // size
#include "./ssize.hpp"       // ssize


#endif  // RE_STD_ITERATOR_RANGE_ACCESS_HPP
