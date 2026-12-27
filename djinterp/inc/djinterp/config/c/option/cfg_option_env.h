/*******************************************************************************
* djinterp [option]                                             cfg_option_env.h
*
* Configuration for option_env.h and option_env_registry.h: the room the
* program's djin registry has, and what an import does with a value it could
* not bind.
*   The registry is the program's root frame (option_env_registry.h): it
* lists every djin, and holds the program-wide settings - from files, the
* environment and the command line - of the variables it declares itself.
* Its storage is static, sized here, so a build that never uses the registry
* pays for it only if it links option_env_registry.c. A djin's own frame is
* its module's, sized by the module's configuration, or, for a djin made
* from a table (D_OPTION_ENV_DJIN_DEFINE), by its table and the text room
* here.
*   targets:  c/option/option_env_registry.h ->
*                 D_CFG_OPTION_ENV_REGISTRY_BINDINGS,
*                 D_CFG_OPTION_ENV_REGISTRY_VARIABLES,
*                 D_CFG_OPTION_ENV_REGISTRY_TEXT,
*                 D_CFG_OPTION_ENV_REGISTRY_DJINS
*             c/option/option_env.h -> D_CFG_OPTION_ENV_IMPORT_REPORT,
*                 D_CFG_OPTION_ENV_DJIN_TEXT, D_CFG_OPTION_THREADSAFE
*   requires: cfg_common.h
*
* HOW TO USE
* ----------
*   option_env.h includes it. A build sets a knob by defining it before the
* first include, or on the command line; each knob left undefined takes the
* default shown here.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The D_CFG_OPTION_ENV_* knobs, each described where it is defined: the
* longest value read, the build's reader and whether the stock one is
* built, the stock import report, scoped imports, a djin's text arena and
* the registry's room; and D_CFG_OPTION_THREADSAFE.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/c/option/cfg_option_env.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.04
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  The registry's room
         1.  D_CFG_OPTION_ENV_REGISTRY_BINDINGS
         2.  D_CFG_OPTION_ENV_REGISTRY_VARIABLES
         3.  D_CFG_OPTION_ENV_REGISTRY_TEXT
         4.  D_CFG_OPTION_ENV_REGISTRY_DJINS
    2.  Importing
         1.  D_CFG_OPTION_ENV_IMPORT_REPORT
         2.  D_CFG_OPTION_ENV_SCOPED_IMPORT
         3.  D_CFG_OPTION_ENV_GETENV
         4.  D_CFG_OPTION_ENV_GETENV_C
         5.  D_CFG_OPTION_ENV_VALUE_MAX
    3.  A djin made from a table
         1.  D_CFG_OPTION_ENV_DJIN_TEXT
    4.  Threads
         1.  D_CFG_OPTION_THREADSAFE
2.  VALIDATION
    ----------
    1.  Ranges
*/

#ifndef DJINTERP_CONFIG_C_OPTION_CFG_OPTION_ENV_H
#define DJINTERP_CONFIG_C_OPTION_CFG_OPTION_ENV_H 1

// djinterp
#include "../../cfg_common.h"  // D_CFG_NORM, user overrides


//==============================================================================
// 1.  KNOBS
//==============================================================================

// 1.1    The registry's room
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_OPTION_ENV_REGISTRY_BINDINGS
//   configuration: the bindings the registry's root frame holds at once, one
// per source per variable bound there. 256 by default.
#ifndef D_CFG_OPTION_ENV_REGISTRY_BINDINGS
    #define D_CFG_OPTION_ENV_REGISTRY_BINDINGS 256
#endif  // D_CFG_OPTION_ENV_REGISTRY_BINDINGS

// 1.1.2
// D_CFG_OPTION_ENV_REGISTRY_VARIABLES
//   configuration: the program-wide variables the root frame itself can
// declare - what every djin beneath it sees. 64 by default.
#ifndef D_CFG_OPTION_ENV_REGISTRY_VARIABLES
    #define D_CFG_OPTION_ENV_REGISTRY_VARIABLES 64
#endif  // D_CFG_OPTION_ENV_REGISTRY_VARIABLES

// 1.1.3
// D_CFG_OPTION_ENV_REGISTRY_TEXT
//   configuration: the bytes of the root frame's text arena, which it
// compacts when it fills. 4096 by default.
#ifndef D_CFG_OPTION_ENV_REGISTRY_TEXT
    #define D_CFG_OPTION_ENV_REGISTRY_TEXT 4096
#endif  // D_CFG_OPTION_ENV_REGISTRY_TEXT

// 1.1.4
// D_CFG_OPTION_ENV_REGISTRY_DJINS
//   configuration: the djins the registry lists. 32 by default.
#ifndef D_CFG_OPTION_ENV_REGISTRY_DJINS
    #define D_CFG_OPTION_ENV_REGISTRY_DJINS 32
#endif  // D_CFG_OPTION_ENV_REGISTRY_DJINS

// 1.2    Importing
//------------------------------------------------------------------------------
// 1.2.1
// D_CFG_OPTION_ENV_IMPORT_REPORT
//   configuration: what d_option_env_import and d_option_env_registry_import
// do with a value they could not bind, where no report is passed: 0 nothing,
// the first failure returned; 1 the stock report, a line on standard error
// for each, through the stream's console (d_option_env_report_write, in
// option_env_report.c, which a build with 1 links, with the console unit).
// A library never writes to a program's error stream unasked, so 0 by
// default; import_each takes any report.
#ifndef D_CFG_OPTION_ENV_IMPORT_REPORT
    #define D_CFG_OPTION_ENV_IMPORT_REPORT 0
#endif  // D_CFG_OPTION_ENV_IMPORT_REPORT

// 1.2.2
// D_CFG_OPTION_ENV_SCOPED_IMPORT
//   configuration: whether an import reads a scope's settings too, one name
// per scope and variable made as an unscoped name is: desc.shelf.ring from
// DJINTERP_DESC_SHELF_RING. With it, two pairs that would make one name are
// refused when the second is declared (option_env's decision 47). 1 by
// default; 0 reads unscoped names alone, as before.
#ifndef D_CFG_OPTION_ENV_SCOPED_IMPORT
    #define D_CFG_OPTION_ENV_SCOPED_IMPORT 1
#endif  // D_CFG_OPTION_ENV_SCOPED_IMPORT

// 1.2.3
// D_CFG_OPTION_ENV_GETENV
//   configuration: the reader an import asks for each variable where no
// frame along the chain has one of its own (d_option_env_set_getenv): a
// function of fn_option_env_getenv's type, which this build declares.
// d_option_env_getenv_c by default, which reads through the runtime's
// d_getenv_copy (dstdlib.h): getenv_s under the Microsoft runtime, getenv
// elsewhere. A build for a host with no environment of its own names the
// host's (option_env's decision 83), and may leave the stock reader out
// (D_CFG_OPTION_ENV_GETENV_C).
#ifndef D_CFG_OPTION_ENV_GETENV
    #define D_CFG_OPTION_ENV_GETENV d_option_env_getenv_c

    // D_INTERNAL_OPTION_ENV_GETENV_STOCK
    //   internal: defined where the build names no reader, so the stock
    // one is the build's; 2.1 refuses D_CFG_OPTION_ENV_GETENV_C 0 with it.
    #define D_INTERNAL_OPTION_ENV_GETENV_STOCK 1
#endif  // D_CFG_OPTION_ENV_GETENV

// 1.2.4
// D_CFG_OPTION_ENV_GETENV_C
//   configuration: whether this build makes the stock reader,
// d_option_env_getenv_c, which reads through the runtime's d_getenv_copy:
// 1 by default; 0 neither declares nor defines it, so a build for a host
// with no C environment, a wasm module among them, links no d_getenv_copy
// and needs no dstdlib.c. A build with 0 names its reader in
// D_CFG_OPTION_ENV_GETENV; 0 with that knob left to its default is
// refused, and so, at link time, is 0 with it naming the stock reader. A
// frame may still be given any reader at run time (d_option_env_set_getenv).
#ifndef D_CFG_OPTION_ENV_GETENV_C
    #define D_CFG_OPTION_ENV_GETENV_C 1
#endif  // D_CFG_OPTION_ENV_GETENV_C

// 1.2.5
// D_CFG_OPTION_ENV_VALUE_MAX
//   configuration: the bytes an import reads a value into, its NUL among
// them: a longer value is refused and reported, never cut short. 4096 by
// default, the registry's text room, so no value the registry could bind is
// refused for it.
#ifndef D_CFG_OPTION_ENV_VALUE_MAX
    #define D_CFG_OPTION_ENV_VALUE_MAX 4096
#endif  // D_CFG_OPTION_ENV_VALUE_MAX

// 1.3    A djin made from a table
//------------------------------------------------------------------------------
// 1.3.1
// D_CFG_OPTION_ENV_DJIN_TEXT
//   configuration: the bytes of text arena each djin made by
// D_OPTION_ENV_DJIN_DEFINE keeps for its text settings' values, which it
// compacts when it fills; its bindings are counted from its table, one a
// source a scope a setting, and need no knob. A module whose text settings
// want more names its own with D_OPTION_ENV_DJIN_DEFINE_TEXT. 256 by
// default.
#ifndef D_CFG_OPTION_ENV_DJIN_TEXT
    #define D_CFG_OPTION_ENV_DJIN_TEXT 256
#endif  // D_CFG_OPTION_ENV_DJIN_TEXT

// 1.4    Threads
//------------------------------------------------------------------------------
// 1.4.1
// D_CFG_OPTION_THREADSAFE
//   configuration: how option_env's frames are read while a thread may
// change them. 0, the default: configure, then run; a setting written while
// another thread reads one is a data race, and nothing is spent on threads.
// 1: a sequence lock: a change waits for any other change, and a read takes
// no lock, reading again when a change ran across it. 2: a mutex around
// every read and every change. Where the platform has no atomics, 1 builds
// as 2, and the build says so. With 1 or 2, a frame's text is never moved
// or written over while the frame lives: its arena is not compacted, and a
// clear does not rewind it, so text a reader holds stays as it was; text
// that no longer fits is refused, and d_option_env_init starts the arena
// again.
#ifndef D_CFG_OPTION_THREADSAFE
    #define D_CFG_OPTION_THREADSAFE 0
#endif  // D_CFG_OPTION_THREADSAFE


//==============================================================================
// 2.  VALIDATION
//==============================================================================

// 2.1    Ranges
//------------------------------------------------------------------------------
#if ( (D_CFG_NORM(D_CFG_OPTION_ENV_REGISTRY_BINDINGS) < 1)   ||                \
      (D_CFG_NORM(D_CFG_OPTION_ENV_REGISTRY_VARIABLES) < 1)  ||                \
      (D_CFG_NORM(D_CFG_OPTION_ENV_REGISTRY_TEXT) < 1)       ||                \
      (D_CFG_NORM(D_CFG_OPTION_ENV_REGISTRY_DJINS) < 1) )
    #error "D_CFG_OPTION_ENV_REGISTRY_* sizes must be positive"
#endif

#if ( (D_CFG_OPTION_ENV_IMPORT_REPORT < 0) ||                                 \
      (D_CFG_OPTION_ENV_IMPORT_REPORT > 1) )
    #error "D_CFG_OPTION_ENV_IMPORT_REPORT must be 0 (none) or 1 (stderr)"
#endif

#if ( (D_CFG_OPTION_ENV_SCOPED_IMPORT < 0) ||                                 \
      (D_CFG_OPTION_ENV_SCOPED_IMPORT > 1) )
    #error "D_CFG_OPTION_ENV_SCOPED_IMPORT must be 0 or 1"
#endif

#if ( (D_CFG_OPTION_ENV_GETENV_C < 0) ||                                      \
      (D_CFG_OPTION_ENV_GETENV_C > 1) )
    #error "D_CFG_OPTION_ENV_GETENV_C must be 0 or 1"
#endif

#if ( (D_CFG_OPTION_ENV_GETENV_C == 0) &&                                     \
      defined(D_INTERNAL_OPTION_ENV_GETENV_STOCK) )
    #error "D_CFG_OPTION_ENV_GETENV_C 0 needs D_CFG_OPTION_ENV_GETENV set"
#endif

#if (D_CFG_NORM(D_CFG_OPTION_ENV_VALUE_MAX) < 2)
    #error "D_CFG_OPTION_ENV_VALUE_MAX must be at least 2: a byte and its NUL"
#endif

#if (D_CFG_NORM(D_CFG_OPTION_ENV_DJIN_TEXT) < 0)
    #error "D_CFG_OPTION_ENV_DJIN_TEXT must not be negative"
#endif

#if ( (D_CFG_OPTION_THREADSAFE < 0) ||                                        \
      (D_CFG_OPTION_THREADSAFE > 2) )
    #error "D_CFG_OPTION_THREADSAFE must be 0 (none), 1 (seqlock) or 2 (mutex)"
#endif


#endif  // DJINTERP_CONFIG_C_OPTION_CFG_OPTION_ENV_H
