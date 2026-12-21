/*******************************************************************************
* djinterp [env]                                                cfg_env_catch2.h
*
* Configuration for env_catch2.h, the Catch2 detection header under
* modules/test/env/catch2/.
*   Resolves the one switch that decides whether env_catch2.h includes
* <catch2/catch_version_macros.hpp> to read Catch2's version, as
* cfg_env_curl.h's does for libcurl's.
*   targets:  modules/test/env/catch2/env_catch2.h ->
*             D_CFG_ENV_CATCH2_PROBE_VERSION
*   requires: cfg_common.h (D_CFG_IS_BOOL)
*
* HOW TO USE
* ----------
*   Not included by a caller: env_catch2.h includes it. Set the knob before
* that header is read, with -D, in cfg_custom.h or in the including file.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_ENV_CATCH2_PROBE_VERSION: 1, the default, has env_catch2.h include
* <catch2/catch_version_macros.hpp> where it exists, for its version macros
* only; 0 keeps detection from touching any Catch2 header, and the version
* then reads 0, unknown, unless Catch2 was included first or the version is
* pre-defined.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/config/env/catch2/cfg_env_catch2.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/
#ifndef DJINTERP_CONFIG_ENV_TEST_CATCH2_CFG_ENV_CATCH2_H
#define DJINTERP_CONFIG_ENV_TEST_CATCH2_CFG_ENV_CATCH2_H 1

// djinterp
#include "../../../../../config/cfg_common.h"  // D_CFG_IS_BOOL, overrides


// D_CFG_ENV_CATCH2_PROBE_VERSION
//   configuration: 1, the default, has env_catch2.h include
// <catch2/catch_version_macros.hpp> where it exists; it defines only the
// version macros, and brings in no declarations. 0 keeps detection from
// touching any Catch2 header, and the version macros then read 0, unknown,
// unless Catch2 was read first or they are pre-defined.
#ifndef D_CFG_ENV_CATCH2_PROBE_VERSION
    #define D_CFG_ENV_CATCH2_PROBE_VERSION 1
#endif  // D_CFG_ENV_CATCH2_PROBE_VERSION

// validation: #if reads the switch as a number, so it must be 0 or 1
#if !D_CFG_IS_BOOL(D_CFG_ENV_CATCH2_PROBE_VERSION)
    #error "D_CFG_ENV_CATCH2_PROBE_VERSION must be 0 or 1"
#endif


#endif  // DJINTERP_CONFIG_ENV_TEST_CATCH2_CFG_ENV_CATCH2_H
