/*******************************************************************************
* djinterp [env]                                                    cfg_env_db.h
*
* Per-module configuration for env_db.h. Owns D_CFG_ENV_DB_CUSTOM and the
* pre-defined-detection auto-activation logic for it.
*
*   User overrides arrive through cfg_common.h. It never includes the
* dconfig.h umbrella: reached from here, that re-entered env detection
* before it had finished.
*
*   targets:  modules/db/env/env_db.h -> D_CFG_ENV_DB_CUSTOM
*   requires: cfg_common.h (D_CFG_IS_BOOL, D_CFG_CUSTOM, user overrides)
*
* HOW TO USE
* ----------
*   Not included by a caller: env_db.h includes it, and so does dconfig.h. Set a
* knob before the first of them, with -D, in cfg_custom.h or in the including
* file.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Detection is fixed when
* the build compiles.
*
* CONFIGURATION
* -------------
*   D_CFG_ENV_DB_CUSTOM: 0, the default, detects the database from the vendors'
* macros; 1 takes the pre-defined D_ENV_DB_DETECTED_* results as given, and any
* of them, defined first, sets it to 1.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/config/env/cfg_env_db.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.22
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_CONFIG_ENV_DB_CFG_ENV_DB_H
#define DJINTERP_CONFIG_ENV_DB_CFG_ENV_DB_H 1

// cfg_common.h, never the dconfig.h umbrella: it picks up user overrides
// itself, and the umbrella, reached from here, re-entered env detection
// before it had finished
#include "../../../../config/cfg_common.h"  // D_CFG_* helpers, user overrides


// D_CFG_ENV_DB_CUSTOM
//   configuration: master database environment detection control flag.
// values:
//   0 (default): perform full automatic detection
//   1: skip all detection (requires pre-defined D_ENV_DB_DETECTED_*
//      variables)
// Pre-defining any D_ENV_DB_DETECTED_* variable automatically enables
// custom mode below.
#ifndef D_CFG_ENV_DB_CUSTOM
    #define D_CFG_ENV_DB_CUSTOM 0
#endif  // D_CFG_ENV_DB_CUSTOM

// auto-detection: check for pre-defined D_ENV_DB_DETECTED_* variables
// and automatically enable custom mode
#if ( defined(D_ENV_DB_DETECTED_MARIADB)     ||  \
      defined(D_ENV_DB_DETECTED_MYSQL)       ||  \
      defined(D_ENV_DB_DETECTED_POSTGRESQL)  ||  \
      defined(D_ENV_DB_DETECTED_SQLITE)      ||  \
      defined(D_ENV_DB_DETECTED_MONGODB)     ||  \
      defined(D_ENV_DB_DETECTED_REDIS)       ||  \
      defined(D_ENV_DB_DETECTED_ARANGODB)    ||  \
      defined(D_ENV_DB_DETECTED_ORACLE)      ||  \
      defined(D_ENV_DB_DETECTED_MSSQL)       ||  \
      defined(D_ENV_DB_DETECTED_DB2)         ||  \
      defined(D_ENV_DB_DETECTED_FIREBASE)    ||  \
      defined(D_ENV_DB_DETECTED_CASSANDRA)   ||  \
      defined(D_ENV_DB_DETECTED_COUCHDB)     ||  \
      defined(D_ENV_DB_DETECTED_NEO4J)       ||  \
      defined(D_ENV_DB_DETECTED_UNKNOWN) )
    #undef  D_CFG_ENV_DB_CUSTOM
    #define D_CFG_ENV_DB_CUSTOM 1
#endif

// validation: #if reads the switch as a number, so it must be 0 or 1
#if !D_CFG_IS_BOOL(D_CFG_ENV_DB_CUSTOM)
    #error "D_CFG_ENV_DB_CUSTOM must be 0 or 1"
#endif


#endif  // DJINTERP_CONFIG_ENV_DB_CFG_ENV_DB_H
