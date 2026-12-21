/*******************************************************************************
* djinterp [db]                                              cfg_sqlite_common.h
*
* Build-time configuration shared by every module of djinterp's SQLite layer
* (modules/db/c/sqlite/sqlite_*.h).
*   One knob decides what the layer is built over: SQLite, or stubs that
* report D_DB_UNSUPPORTED, so that code using the layer compiles and links
* where SQLite is absent and decides at run time, as the libcurl binding does.
* It defaults to whether sqlite3.h can be found.
*   Built over SQLite, the layer's sources need sqlite3.h, which reaches them
* through env_sqlite.h, and env_sqlite.h includes it only when
* D_CFG_ENV_USING_SQLITE is 1. This file therefore sets that knob for the
* layer's own sources - each defines D_INTERNAL_SQLITE_SOURCE before its
* first include - unless the build already has, and only then includes
* cfg_env_sqlite.h, so that env's cascade honours the value (the config
* README, 6.2). A build that asks for SQLite but sets that knob to 0, or
* includes dconfig.h first (which resolves env's config before this one),
* stops at the layer's sources with an #error; it sets
* D_CFG_ENV_USING_SQLITE=1 itself.
*   Nothing else that includes the layer, modules/db/cpp's sqlite_connection
* among it, has sqlite3.h in scope, unless the program asks for env's detection
* itself. The public headers never include it: it spells `long long`, which ISO
* C++98 refuses, and the headers are meant to be consumable from C++98 on.
*
*   A second knob says whether the layer calls SQLite's extension loading,
* which a library may leave out: Apple's system SQLite has neither its
* functions nor their declarations.
*
*   targets:  modules/db/c/sqlite/sqlite_*.h and their sources ->
*             D_INTERNAL_SQLITE, D_SQLITE_FLOOR_VERSION_NUMBER;
*             src/djinterp/modules/db/c/sqlite/sqlite_internal.h ->
*             D_INTERNAL_SQLITE_LOAD_EXTENSION
*   requires: cfg_common.h, cfg_env_sqlite.h
*
* HOW TO USE
* ----------
*   Not included by a caller: sqlite_common.h includes it, as do the layer's
* sources and dconfig.h. Set a knob before the first of them, with -D, in
* cfg_custom.h or in the including file.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Whether the layer is
* built over SQLite, and whether it can load extensions, is fixed by the build:
* built as stubs, each call answers D_DB_UNSUPPORTED.
*
* CONFIGURATION
* -------------
*   D_CFG_SQLITE: 1 builds the layer over SQLite, which stops a build without it
* with an #error, 0 as stubs that answer D_DB_UNSUPPORTED; by default, whether
* sqlite3.h can be found. D_CFG_SQLITE_LOAD_EXTENSION: 1 calls SQLite's
* extension loading, 0 answers D_DB_UNSUPPORTED for it; 0 by default on Apple's
* platforms, whose system SQLite has neither function, and 1 elsewhere. The
* floor, D_SQLITE_FLOOR_VERSION_NUMBER, is 3.7.17.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/config/c/sqlite/cfg_sqlite_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.12
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BINDING
    -------
    1.  Environment-defaulted enable
         1.  D_CFG_SQLITE
    2.  Extension loading
         1.  D_CFG_SQLITE_LOAD_EXTENSION
2.  DEPENDENCIES
    ------------
    1.  SQLite detection
         1.  D_CFG_ENV_USING_SQLITE
3.  VALIDATION
    ----------
    1.  Knob validation
4.  RESOLVED VALUES
    ---------------
    1.  Effective values
         1.  D_INTERNAL_SQLITE
5.  QUERIES
    -------
    1.  Version floor
         1.  D_SQLITE_FLOOR_VERSION_NUMBER
*/

#ifndef DJINTERP_CONFIG_C_DB_SQLITE_CFG_SQLITE_COMMON_H
#define DJINTERP_CONFIG_C_DB_SQLITE_CFG_SQLITE_COMMON_H 1

// djinterp
#include "../../../../../config/cfg_common.h"  // D_CFG_IS_ON, D_CFG_IS_BOOL,
                                               // user overrides


//==============================================================================
// 1.  BINDING
//==============================================================================
// Whether the layer runs over SQLite. Without it every function reports
// D_DB_UNSUPPORTED, or false, 0 or NULL where it cannot fail.

// 1.1    Environment-defaulted enable
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_SQLITE
//   knob: build the layer over SQLite (1) or as stubs (0). Defaults to 1
// where sqlite3.h can be found - at D_CFG_ENV_SQLITE_C_PATH when the build
// names one, else as <sqlite3.h> - and to 0 where it cannot; to 1 where the
// preprocessor has no __has_include to look with. Define it as 1 to require
// SQLite, which stops a build that lacks it with an #error, or as 0 to build
// the stubs whatever is installed.
#ifndef D_CFG_SQLITE
    #if defined(__has_include)
        #if defined(D_CFG_ENV_SQLITE_C_PATH)
            #if __has_include(D_CFG_ENV_SQLITE_C_PATH)
                #define D_CFG_SQLITE 1
            #else
                #define D_CFG_SQLITE 0
            #endif
        #elif __has_include(<sqlite3.h>)
            #define D_CFG_SQLITE 1
        #else
            #define D_CFG_SQLITE 0
        #endif
    #else
        #define D_CFG_SQLITE 1
    #endif
#endif  // D_CFG_SQLITE

// 1.2    Extension loading
//------------------------------------------------------------------------------
// 1.2.1
// D_CFG_SQLITE_LOAD_EXTENSION
//   knob: whether the layer calls SQLite's extension loading -
// sqlite3_load_extension and sqlite3_enable_load_extension - (1), or answers
// D_DB_UNSUPPORTED for it (0). Defaults to 0 on Apple's platforms, whose
// system SQLite has neither function, in its library or its header, and to 1
// elsewhere; define it as 1 there for an SQLite of the program's own. A
// build whose SQLite leaves loading out (SQLITE_OMIT_LOAD_EXTENSION, which
// the layer's build must then define too) answers D_DB_UNSUPPORTED whatever
// this says.
#ifndef D_CFG_SQLITE_LOAD_EXTENSION
    #if defined(__APPLE__)
        #define D_CFG_SQLITE_LOAD_EXTENSION 0
    #else
        #define D_CFG_SQLITE_LOAD_EXTENSION 1
    #endif
#endif  // D_CFG_SQLITE_LOAD_EXTENSION


//==============================================================================
// 2.  DEPENDENCIES
//==============================================================================

// 2.1    SQLite detection
//------------------------------------------------------------------------------
// 2.1.1
// D_CFG_ENV_USING_SQLITE
//   knob (env's): turned on here for the layer's own sources, when the layer
// is built over SQLite, before env's own default can turn it off, so that
// they find sqlite3.h. A source says it is one by defining
// D_INTERNAL_SQLITE_SOURCE before its first include; everything else keeps
// env's default. A value the build gave first wins.
#if ( (D_CFG_IS_ON(D_CFG_SQLITE)) &&                                           \
      defined(D_INTERNAL_SQLITE_SOURCE) )
    #ifndef D_CFG_ENV_USING_SQLITE
        #define D_CFG_ENV_USING_SQLITE 1
    #endif  // D_CFG_ENV_USING_SQLITE
#endif

// djinterp
#include "../../env/sqlite/cfg_env_sqlite.h"  // env's SQLite knobs


//==============================================================================
// 3.  VALIDATION
//==============================================================================

// 3.1    Knob validation
//------------------------------------------------------------------------------
// validation: #if reads each knob as a number, so it must be 0 or 1
#if !D_CFG_IS_BOOL(D_CFG_SQLITE)
    #error "D_CFG_SQLITE must be 0 or 1"
#endif

#if !D_CFG_IS_BOOL(D_CFG_SQLITE_LOAD_EXTENSION)
    #error "D_CFG_SQLITE_LOAD_EXTENSION must be 0 or 1"
#endif


//==============================================================================
// 4.  RESOLVED VALUES
//==============================================================================

// 4.1    Effective values
//------------------------------------------------------------------------------
// 4.1.1
// D_INTERNAL_SQLITE
//   brief: 1 when the layer is built over SQLite, 0 when it is built as
// stubs; the sources choose their implementation by it.
#if D_CFG_IS_ON(D_CFG_SQLITE)
    #define D_INTERNAL_SQLITE 1
#else
    #define D_INTERNAL_SQLITE 0
#endif


//==============================================================================
// 5.  QUERIES
//==============================================================================

// 5.1    Version floor
//------------------------------------------------------------------------------
// 5.1.1
// D_SQLITE_FLOOR_VERSION_NUMBER
//   query: the oldest SQLite the layer supports, 3.7.17 (2013), the release
// Red Hat Enterprise Linux 7 ships, encoded as SQLite encodes a version
// (MAJOR*1000000 + MINOR*1000 + PATCH) and so comparable with
// sqlite3_libversion_number(). Every C API the layer calls without a version
// test exists there; its sources stop with an #error below it. Safe in #if.
#define D_SQLITE_FLOOR_VERSION_NUMBER 3007017


#endif  // DJINTERP_CONFIG_C_DB_SQLITE_CFG_SQLITE_COMMON_H
