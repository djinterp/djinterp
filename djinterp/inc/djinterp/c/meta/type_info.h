/*******************************************************************************
* djinterp [meta]                                                    type_info.h
*
*   The umbrella header of the bit-efficient type information: it includes
* type_info_common.h, the definitions both faces share, and under C the C
* face's own, type_info_c.h. No C header includes a C++ one, so a C++ caller
* includes type_info_cpp.hpp itself.
*
* HOW TO USE
* ----------
*   Include type_info.h rather than its parts; under C++, include
* type_info_cpp.hpp as well for the C++ face's bits.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/meta/type_info.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.12.06
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_META_TYPE_INFO_H
#define DJINTERP_C_META_TYPE_INFO_H 1

// djinterp
#include "./type_info_common.h"  // the shared definitions
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64: its floor


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64

#if D_ENV_LANG_USING_CPP
    // C++ modifier bits (32-47) and their feature-gated SET macros live in
    // type_info_cpp.hpp, which C++ callers include themselves: no C header
    // includes C++.
#else
    #include "./type_info_c.h"  // the C face: bits 24-31, _Generic
#endif

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_META_TYPE_INFO_H
