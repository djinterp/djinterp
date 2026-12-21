/*******************************************************************************
* djinterp [math]                                                math_common.hpp
*
* Common foundation for the math subsystem.
*   The shared include that every math header builds on: the framework root,
* whose namespace macros (NS_MATH among them, beside NS_DJINTERP and
* NS_INTERNAL) and level gates every math header uses. Including this header
* (directly or transitively) is sufficient to obtain them; the root alone
* defines D_KEYWORD_MATH and NS_MATH.
*
* HOW TO USE
* ----------
*   Included by every math header; a caller need not. It gives NS_MATH and the
* framework root's other namespace macros and level gates.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles at every level from ISO
* strict C++98.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/math_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.04
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_MATH_MATH_COMMON_HPP
#define DJINTERP_MATH_MATH_COMMON_HPP 1

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root


#endif  // DJINTERP_MATH_MATH_COMMON_HPP
