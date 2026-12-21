/*******************************************************************************
* djinterp [env]                                                  cfg_env_imap.h
*
* Configuration for env_imap.h, the IMAP library detection header under
* env/net/imap/.
*   Resolves the one switch that decides whether env_imap.h includes the
* version headers libetpan, GNU SASL and VMime publish (decision 105 of the
* register, as decision 60 did for TLS).
*   targets:  env/net/imap/env_imap.h -> D_CFG_ENV_IMAP_PROBE_VERSION
*   requires: cfg_common.h (D_CFG_IS_BOOL)
*
* HOW TO USE
* ----------
*   Not included by a caller: dconfig.h includes it, and so does env_imap.h. Set
* the knob before the first of them, with -D, in cfg_custom.h or in the
* including file.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_ENV_IMAP_PROBE_VERSION: 1, the default, has env_imap.h include the
* version headers libetpan, GNU SASL and, for C++, VMime publish, each where it
* exists; 0 touches none of them, the versions then read 0, unknown, unless
* pre-defined, and VMime reports no IMAP support (decision 105 of the register).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/config/env/imap/cfg_env_imap.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.21
*******************************************************************************/
#ifndef DJINTERP_CONFIG_ENV_NET_IMAP_CFG_ENV_IMAP_H
#define DJINTERP_CONFIG_ENV_NET_IMAP_CFG_ENV_IMAP_H 1

// djinterp
#include "../../../../../config/cfg_common.h"  // D_CFG_IS_BOOL, overrides,
                                               // testing preset


// D_CFG_ENV_IMAP_PROBE_VERSION
//   configuration: 1, the default, has env_imap.h include the version headers
// libetpan (libetpan_version.h), GNU SASL (gsasl-version.h) and VMime
// (vmime/config.hpp, C++ only) publish, each where it exists. 0 keeps
// detection from touching any third-party header: the version macros then
// read 0, unknown, unless pre-defined, and VMime reports no IMAP support,
// since its build configuration is where that is recorded.
#ifndef D_CFG_ENV_IMAP_PROBE_VERSION
    #define D_CFG_ENV_IMAP_PROBE_VERSION 1
#endif  // D_CFG_ENV_IMAP_PROBE_VERSION

// validation: #if reads the switch as a number, so it must be 0 or 1
#if !D_CFG_IS_BOOL(D_CFG_ENV_IMAP_PROBE_VERSION)
    #error "D_CFG_ENV_IMAP_PROBE_VERSION must be 0 or 1"
#endif


#endif  // DJINTERP_CONFIG_ENV_NET_IMAP_CFG_ENV_IMAP_H
