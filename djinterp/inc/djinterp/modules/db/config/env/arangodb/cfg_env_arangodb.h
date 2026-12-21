/*******************************************************************************
* djinterp [env]                                              cfg_env_arangodb.h
*
* Per-module configuration for env_arangodb.h. Owns all
* D_CFG_ENV_ARANGODB_* defaults plus D_CFG_ENV_ARANGO_CUSTOM and the
* pre-defined-detection auto-activation logic for it.
*
*   User overrides arrive through cfg_common.h. It never includes the
* dconfig.h umbrella: reached from here, that re-entered env detection
* before it had finished.
*
*   NOTE: ArangoDB has no canonical C client surface; only CPP_PATH is
* provided (velocypack).
*
*   targets:  modules/db/env/arangodb/env_arangodb.h
*             -> D_CFG_ENV_USING_ARANGODB, D_CFG_ENV_ARANGODB_CPP_PATH,
*                D_CFG_ENV_ARANGO_CUSTOM
*   requires: cfg_common.h (D_CFG_IS_BOOL, D_CFG_CUSTOM, user overrides)
*
* HOW TO USE
* ----------
*   Not included by a caller: env_arangodb.h includes it, and so does dconfig.h.
* Set a knob before the first of them, with -D, in cfg_custom.h or in the
* including file.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Detection is fixed when
* the build compiles.
*
* CONFIGURATION
* -------------
*   D_CFG_ENV_USING_ARANGODB: 0, the default, includes no vendor header, and the
* client reads as absent; 1 includes the velocypack header named by
* D_CFG_ENV_ARANGODB_CPP_PATH (<velocypack/vpack.h>), C++ only, as a C build
* stops with an #error. D_CFG_ENV_ARANGO_CUSTOM: 0 detects the version from the
* vendor's macros; 1 takes pre-defined results, and is the default wherever one
* of them is defined first.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/config/env/arangodb/cfg_env_arangodb.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.22
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VENDOR HEADER INCLUSION CONTROL
    -------------------------------
    1.  Client header
         1.  D_CFG_ENV_USING_ARANGODB
         2.  D_CFG_ENV_ARANGODB_CPP_PATH
2.  DETECTION MODE
    --------------
    1.  Client detection
         1.  D_CFG_ENV_ARANGO_CUSTOM
*/

#ifndef DJINTERP_CONFIG_ENV_DB_ARANGODB_CFG_ENV_ARANGODB_H
#define DJINTERP_CONFIG_ENV_DB_ARANGODB_CFG_ENV_ARANGODB_H 1

// cfg_common.h, never the dconfig.h umbrella: it picks up user overrides
// itself, and the umbrella, reached from here, re-entered env detection
// before it had finished
#include "../../../../../config/cfg_common.h"  // D_CFG_* helpers,
                                               // user overrides


//==============================================================================
// 1.  VENDOR HEADER INCLUSION CONTROL
//==============================================================================

// 1.1    Client header
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_ENV_USING_ARANGODB
//   configuration: 1 to enable ArangoDB header inclusion and detection
// (C++ only; raises #error in C builds).
#ifndef D_CFG_ENV_USING_ARANGODB
    #define D_CFG_ENV_USING_ARANGODB 0
#endif  // D_CFG_ENV_USING_ARANGODB

// validation: #if reads the switch as a number, so it must be 0 or 1
#if !D_CFG_IS_BOOL(D_CFG_ENV_USING_ARANGODB)
    #error "D_CFG_ENV_USING_ARANGODB must be 0 or 1"
#endif

// 1.1.2
// D_CFG_ENV_ARANGODB_CPP_PATH
//   configuration: include path for the ArangoDB velocypack C++ header.
#ifndef D_CFG_ENV_ARANGODB_CPP_PATH
    #define D_CFG_ENV_ARANGODB_CPP_PATH <velocypack/vpack.h>
#endif  // D_CFG_ENV_ARANGODB_CPP_PATH


//==============================================================================
// 2.  DETECTION MODE
//==============================================================================

// 2.1    Client detection
//------------------------------------------------------------------------------
// 2.1.1
// D_CFG_ENV_ARANGO_CUSTOM
//   configuration: master ArangoDB environment detection control flag.
// values:
//   0 (default): perform full automatic detection
//   1: skip all detection (requires pre-defined D_ENV_ARANGO_DETECTED_*
//      variables)
// A pre-defined D_ENV_*_DETECTED_* result makes 1 the default, and an
// explicit setting still wins (decision 118 of the register).
#ifndef D_CFG_ENV_ARANGO_CUSTOM
    #if ( defined(D_ENV_ARANGO_DETECTED_VERSION)  ||                           \
          defined(D_ENV_ARANGO_DETECTED_3_4)      ||                           \
          defined(D_ENV_ARANGO_DETECTED_3_5)      ||                           \
          defined(D_ENV_ARANGO_DETECTED_3_6)      ||                           \
          defined(D_ENV_ARANGO_DETECTED_3_7)      ||                           \
          defined(D_ENV_ARANGO_DETECTED_3_8)      ||                           \
          defined(D_ENV_ARANGO_DETECTED_3_9)      ||                           \
          defined(D_ENV_ARANGO_DETECTED_3_10)     ||                           \
          defined(D_ENV_ARANGO_DETECTED_3_11)     ||                           \
          defined(D_ENV_ARANGO_DETECTED_3_12)     ||                           \
          defined(D_ENV_ARANGO_DETECTED_ENTERPRISE) )
        #define D_CFG_ENV_ARANGO_CUSTOM 1
    #else
        #define D_CFG_ENV_ARANGO_CUSTOM 0
    #endif
#endif  // D_CFG_ENV_ARANGO_CUSTOM

// validation: #if reads the switch as a number, so it must be 0 or 1
#if !D_CFG_IS_BOOL(D_CFG_ENV_ARANGO_CUSTOM)
    #error "D_CFG_ENV_ARANGO_CUSTOM must be 0 or 1"
#endif


#endif  // DJINTERP_CONFIG_ENV_DB_ARANGODB_CFG_ENV_ARANGODB_H
