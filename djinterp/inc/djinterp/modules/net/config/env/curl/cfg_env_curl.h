/*******************************************************************************
* djinterp [env]                                                  cfg_env_curl.h
*
* Configuration for env_curl.h, the libcurl detection header under
* env/net/curl/.
*   Resolves the one switch that decides whether env_curl.h includes
* <curl/curlver.h> to read libcurl's version (decision 105 of the register,
* as decision 60 did for TLS).
*   targets:  env/net/curl/env_curl.h -> D_CFG_ENV_CURL_PROBE_VERSION
*   requires: cfg_common.h (D_CFG_IS_BOOL)
*
* HOW TO USE
* ----------
*   Not included by a caller: dconfig.h includes it, and so does env_curl.h. Set
* the knob before the first of them, with -D, in cfg_custom.h or in the
* including file.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_ENV_CURL_PROBE_VERSION: 1, the default, has env_curl.h include
* <curl/curlver.h> where it exists, for its version macros only; 0 keeps
* detection from touching any curl header, and the version then reads 0,
* unknown, unless pre-defined (decision 105 of the register).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/config/env/curl/cfg_env_curl.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.21
*******************************************************************************/
#ifndef DJINTERP_CONFIG_ENV_NET_CURL_CFG_ENV_CURL_H
#define DJINTERP_CONFIG_ENV_NET_CURL_CFG_ENV_CURL_H 1

// djinterp
#include "../../../../../config/cfg_common.h"  // D_CFG_IS_BOOL, overrides,
                                               // testing preset


// D_CFG_ENV_CURL_PROBE_VERSION
//   configuration: 1, the default, has env_curl.h include <curl/curlver.h>
// where it exists; it defines only the version macros, and brings in no
// declarations or linkage. 0 keeps detection from touching any curl header,
// and the version macros then read 0, unknown, unless pre-defined.
#ifndef D_CFG_ENV_CURL_PROBE_VERSION
    #define D_CFG_ENV_CURL_PROBE_VERSION 1
#endif  // D_CFG_ENV_CURL_PROBE_VERSION

// validation: #if reads the switch as a number, so it must be 0 or 1
#if !D_CFG_IS_BOOL(D_CFG_ENV_CURL_PROBE_VERSION)
    #error "D_CFG_ENV_CURL_PROBE_VERSION must be 0 or 1"
#endif


#endif  // DJINTERP_CONFIG_ENV_NET_CURL_CFG_ENV_CURL_H
