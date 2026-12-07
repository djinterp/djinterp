/*******************************************************************************
* djinterp [c][dynload]                                            cfg_dynload.h
*
*   Build-time configuration for the dynload module (modules/dynload/c): the
* limits a loader holds files to, how a verified module reaches the system's
* loader, and what goes into the layout fingerprint a module and its host
* must share. Each knob is #ifndef-guarded, so a user's -D wins, and each is
* checked.
*   No knob turns signature checking off: every module a loader opens is
* signed by a key its program trusts, in every build.
*
*   targets:  modules/dynload/c (dynload.c, dynload_sig.c, dynload_file.c)
*   requires: cfg_common.h (helpers)
*
* HOW TO USE
* ----------
*   Nothing to call: dconfig.h and dynload_module.h include this file.
* Define a knob before that, or pass it with -D, to change its default:
*
*     cc -DD_CFG_DYNLOAD_STAGE=D_CFG_DYNLOAD_STAGE_PATH ...
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. What a program
* chooses at run time (its trusted keys, its directories, the crypto context
* that verifies) it passes to d_dynload_init (dynload.h).
*
* CONFIGURATION
* -------------
*   D_CFG_DYNLOAD_STAGE (D_CFG_DYNLOAD_STAGE_MEMORY, the default, or
* D_CFG_DYNLOAD_STAGE_PATH); D_CFG_DYNLOAD_MODULE_MAX (256 MiB);
* D_CFG_DYNLOAD_SIGNATURE_MAX (2048); D_CFG_DYNLOAD_PATH_MAX (1024);
* D_CFG_DYNLOAD_INTERFACES_MAX (64); D_CFG_DYNLOAD_LAYOUT_EXTRA (0); and,
* left undefined by default, D_CFG_DYNLOAD_PLATFORM and
* D_CFG_DYNLOAD_SUFFIX. Each is resolved as D_INTERNAL_DYNLOAD_*.
*
*
* path:      /inc/djinterp/modules/dynload/config/c/cfg_dynload.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.04
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STAGING
    -------
    1.  How a verified module is loaded
         1.  D_CFG_DYNLOAD_STAGE_MEMORY
         2.  D_CFG_DYNLOAD_STAGE_PATH
         3.  D_CFG_DYNLOAD_STAGE
2.  LIMITS
    ------
    1.  Sizes
         1.  D_CFG_DYNLOAD_MODULE_MAX
         2.  D_CFG_DYNLOAD_SIGNATURE_MAX
         3.  D_CFG_DYNLOAD_PATH_MAX
         4.  D_CFG_DYNLOAD_INTERFACES_MAX
3.  IDENTITY
    --------
    1.  What a module and its host share
         1.  D_CFG_DYNLOAD_LAYOUT_EXTRA
         2.  D_CFG_DYNLOAD_PLATFORM
         3.  D_CFG_DYNLOAD_SUFFIX
4.  RESOLVED VALUES
    ---------------
    1.  What the module reads
         1.  D_INTERNAL_DYNLOAD_STAGE
         2.  D_INTERNAL_DYNLOAD_MODULE_MAX
         3.  D_INTERNAL_DYNLOAD_SIGNATURE_MAX
         4.  D_INTERNAL_DYNLOAD_PATH_MAX
         5.  D_INTERNAL_DYNLOAD_INTERFACES_MAX
         6.  D_INTERNAL_DYNLOAD_LAYOUT_EXTRA
*/

#ifndef DJINTERP_CONFIG_C_DYNLOAD_CFG_DYNLOAD_H
#define DJINTERP_CONFIG_C_DYNLOAD_CFG_DYNLOAD_H 1

// djinterp
#include "../../../../config/cfg_common.h"  // D_CFG_NORM, D_CFG_IS_BOOL


//==============================================================================
// 1.  STAGING
//==============================================================================
// A module is read once, through a descriptor the loader opened, and its
// bytes hashed as they are read. The question this section answers is how
// the system's loader then gets exactly those bytes, and not a file someone
// swapped in after they were checked.


// 1.1    How a verified module is loaded
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_DYNLOAD_STAGE_MEMORY
//   constant: on Linux and Android, the bytes are copied as they are hashed
// into a sealed memory file, which the system's loader opens; no path is
// read twice, so where the module lies needs no checking. Each loaded
// module keeps one descriptor open, its memory file's. Where a memory file
// cannot be had (no memfd_create, no /proc), and on every other system, the
// path method below is used.
#define D_CFG_DYNLOAD_STAGE_MEMORY 0

// 1.1.2
// D_CFG_DYNLOAD_STAGE_PATH
//   constant: the system's loader opens the module's own path. On POSIX
// systems the file and every directory above it must then belong to root
// or to the program's effective user and be writable by no one else, so
// that no other user can change the file between its check and its load;
// on Windows the file is held open, shared for reading only, from before
// it is read until after it is loaded, so no one can change it.
#define D_CFG_DYNLOAD_STAGE_PATH   1

// 1.1.3
// D_CFG_DYNLOAD_STAGE
//   configuration: how a verified module is loaded.
#ifndef D_CFG_DYNLOAD_STAGE
    #define D_CFG_DYNLOAD_STAGE D_CFG_DYNLOAD_STAGE_MEMORY
#endif  // D_CFG_DYNLOAD_STAGE

#if ( (D_CFG_NORM(D_CFG_DYNLOAD_STAGE) != D_CFG_DYNLOAD_STAGE_MEMORY) &&       \
      (D_CFG_NORM(D_CFG_DYNLOAD_STAGE) != D_CFG_DYNLOAD_STAGE_PATH) )
    #error "D_CFG_DYNLOAD_STAGE must be D_CFG_DYNLOAD_STAGE_MEMORY or _PATH"
#endif


//==============================================================================
// 2.  LIMITS
//==============================================================================


// 2.1    Sizes
//------------------------------------------------------------------------------
// 2.1.1
// D_CFG_DYNLOAD_MODULE_MAX
//   configuration: the largest module, in bytes, a loader reads: 256 MiB by
// default. A larger file is refused before it is read.
#ifndef D_CFG_DYNLOAD_MODULE_MAX
    #define D_CFG_DYNLOAD_MODULE_MAX 268435456
#endif  // D_CFG_DYNLOAD_MODULE_MAX

#if ( (D_CFG_NORM(D_CFG_DYNLOAD_MODULE_MAX) < 1024) ||                         \
      (D_CFG_NORM(D_CFG_DYNLOAD_MODULE_MAX) > 2147483647) )
    #error "D_CFG_DYNLOAD_MODULE_MAX must be from 1024 to 2147483647"
#endif

// 2.1.2
// D_CFG_DYNLOAD_SIGNATURE_MAX
//   configuration: the largest signature file, in bytes. A signature's text
// is about 600 bytes; the limit bounds what a malformed one can make the
// loader read.
#ifndef D_CFG_DYNLOAD_SIGNATURE_MAX
    #define D_CFG_DYNLOAD_SIGNATURE_MAX 2048
#endif  // D_CFG_DYNLOAD_SIGNATURE_MAX

#if ( (D_CFG_NORM(D_CFG_DYNLOAD_SIGNATURE_MAX) < 1024) ||                      \
      (D_CFG_NORM(D_CFG_DYNLOAD_SIGNATURE_MAX) > 16384) )
    #error "D_CFG_DYNLOAD_SIGNATURE_MAX must be from 1024 to 16384"
#endif

// 2.1.3
// D_CFG_DYNLOAD_PATH_MAX
//   configuration: the longest path, in bytes with its terminator, a loader
// builds or keeps for a module.
#ifndef D_CFG_DYNLOAD_PATH_MAX
    #define D_CFG_DYNLOAD_PATH_MAX 1024
#endif  // D_CFG_DYNLOAD_PATH_MAX

#if ( (D_CFG_NORM(D_CFG_DYNLOAD_PATH_MAX) < 256) ||                            \
      (D_CFG_NORM(D_CFG_DYNLOAD_PATH_MAX) > 32768) )
    #error "D_CFG_DYNLOAD_PATH_MAX must be from 256 to 32768"
#endif

// 2.1.4
// D_CFG_DYNLOAD_INTERFACES_MAX
//   configuration: the most interfaces one module's record may list.
#ifndef D_CFG_DYNLOAD_INTERFACES_MAX
    #define D_CFG_DYNLOAD_INTERFACES_MAX 64
#endif  // D_CFG_DYNLOAD_INTERFACES_MAX

#if ( (D_CFG_NORM(D_CFG_DYNLOAD_INTERFACES_MAX) < 1) ||                        \
      (D_CFG_NORM(D_CFG_DYNLOAD_INTERFACES_MAX) > 4096) )
    #error "D_CFG_DYNLOAD_INTERFACES_MAX must be from 1 to 4096"
#endif


//==============================================================================
// 3.  IDENTITY
//==============================================================================


// 3.1    What a module and its host share
//------------------------------------------------------------------------------
// 3.1.1
// D_CFG_DYNLOAD_LAYOUT_EXTRA
//   configuration: a number from 0 to 65535 folded into the layout
// fingerprint (dynload_module.h, 1.2), 0 by default. A program whose modules
// and host exchange structures that its own knobs shape gives this a value
// derived from those knobs, the same in the host's build and its modules',
// so that a module built with other knobs is refused rather than run on a
// layout it does not share.
#ifndef D_CFG_DYNLOAD_LAYOUT_EXTRA
    #define D_CFG_DYNLOAD_LAYOUT_EXTRA 0
#endif  // D_CFG_DYNLOAD_LAYOUT_EXTRA

#if ( (D_CFG_NORM(D_CFG_DYNLOAD_LAYOUT_EXTRA) < 0) ||                          \
      (D_CFG_NORM(D_CFG_DYNLOAD_LAYOUT_EXTRA) > 65535) )
    #error "D_CFG_DYNLOAD_LAYOUT_EXTRA must be from 0 to 65535"
#endif

// 3.1.2
// D_CFG_DYNLOAD_PLATFORM
//   configuration: undefined by default, when env_dynload.h names the
// platform ("linux-x86_64"). Defined, a string literal naming it instead,
// for a platform env_dynload.h does not know. A module is signed for one
// platform, and a loader refuses a module signed for another.

// 3.1.3
// D_CFG_DYNLOAD_SUFFIX
//   configuration: undefined by default, when env_dynload.h gives the
// platform's suffix (".so", ".dylib", ".dll"). Defined, a string literal a
// loader appends to a module's name to make its file's name instead.


//==============================================================================
// 4.  RESOLVED VALUES
//==============================================================================


// 4.1    What the module reads
//------------------------------------------------------------------------------
// 4.1.1
// D_INTERNAL_DYNLOAD_STAGE
//   constant: the resolved staging method.
#define D_INTERNAL_DYNLOAD_STAGE           D_CFG_NORM(D_CFG_DYNLOAD_STAGE)

// 4.1.2
// D_INTERNAL_DYNLOAD_MODULE_MAX
//   constant: the resolved largest module.
#define D_INTERNAL_DYNLOAD_MODULE_MAX      D_CFG_NORM(D_CFG_DYNLOAD_MODULE_MAX)

// 4.1.3
// D_INTERNAL_DYNLOAD_SIGNATURE_MAX
//   constant: the resolved largest signature file.
#define D_INTERNAL_DYNLOAD_SIGNATURE_MAX                                       \
    D_CFG_NORM(D_CFG_DYNLOAD_SIGNATURE_MAX)

// 4.1.4
// D_INTERNAL_DYNLOAD_PATH_MAX
//   constant: the resolved longest path.
#define D_INTERNAL_DYNLOAD_PATH_MAX        D_CFG_NORM(D_CFG_DYNLOAD_PATH_MAX)

// 4.1.5
// D_INTERNAL_DYNLOAD_INTERFACES_MAX
//   constant: the resolved most interfaces.
#define D_INTERNAL_DYNLOAD_INTERFACES_MAX                                      \
    D_CFG_NORM(D_CFG_DYNLOAD_INTERFACES_MAX)

// 4.1.6
// D_INTERNAL_DYNLOAD_LAYOUT_EXTRA
//   constant: the resolved extra fingerprint.
#define D_INTERNAL_DYNLOAD_LAYOUT_EXTRA                                        \
    D_CFG_NORM(D_CFG_DYNLOAD_LAYOUT_EXTRA)


#endif  // DJINTERP_CONFIG_C_DYNLOAD_CFG_DYNLOAD_H
