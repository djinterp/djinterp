/*******************************************************************************
* djinterp [filesys]                                             cfg_file_lock.h
*
* Build-time configuration for c/filesys/file_lock.h - advisory file locking.
*
*   ADVISORY. Every lock here is a convention between programs that agree to
* check. Nothing stops a process that does not ask from writing the file
* anyway. If you need a lock that cannot be ignored, this module cannot give
* you one and neither can POSIX.
*
*   targets:  c/filesys/file_lock.h, c/filesys/file_lock.c ->
*             D_INTERNAL_FILE_LOCK_BACKEND
*   requires: cfg_file_common.h
*
* HOW TO USE
* ----------
*   Set a knob with -D, or in cfg_custom.h, before any djinterp header;
* file_lock.h includes this one. Each knob holds its default where it is not
* set.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The knobs below, in their sections; the D_INTERNAL_ values are derived from
* them and are not set from outside.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/c/filesys/cfg_file_lock.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.15
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  Backend selection
         1.  D_CFG_FILE_LOCK_BACKEND_AUTO
         2.  D_CFG_FILE_LOCK_BACKEND_FLOCK
         3.  D_CFG_FILE_LOCK_BACKEND_FCNTL
         4.  D_CFG_FILE_LOCK_BACKEND
2.  VALIDATION
    ----------
    1.  Knob validation
3.  RESOLVED VALUES
    ---------------
    1.  Effective values
         1.  D_INTERNAL_FILE_LOCK_BACKEND_WIN32
         2.  D_INTERNAL_FILE_LOCK_BACKEND
4.  QUERIES
    -------
    1.  Public query macros
         1.  D_FILE_LOCK_IS_PER_DESCRIPTION
*/

#ifndef DJINTERP_CONFIG_C_FILESYS_CFG_FILE_LOCK_H
#define DJINTERP_CONFIG_C_FILESYS_CFG_FILE_LOCK_H 1

// djinterp
#include "../../cfg_common.h"  // D_CFG_* helpers, user overrides
#include "cfg_file_common.h"  // shared filesys knobs, D_CFG_IS_BOOL


//==============================================================================
// 1.  KNOBS
//==============================================================================

// 1.1    Backend selection
//------------------------------------------------------------------------------
// a selection, and it decides semantics, not just which symbol gets
// called. The two POSIX locking APIs are not two spellings of one idea; they
// disagree about what a lock is attached to, and code written for one is
// silently wrong on the other.

// 1.1.1
// D_CFG_FILE_LOCK_BACKEND_AUTO
//   constant: pick whichever the platform offers, preferring flock.
#define D_CFG_FILE_LOCK_BACKEND_AUTO   0

// 1.1.2
// D_CFG_FILE_LOCK_BACKEND_FLOCK
//   constant: BSD flock(2). The lock belongs to the OPEN FILE DESCRIPTION -
// so it survives dup(), is shared by a fork()ed child, and is released only
// when the last descriptor referring to that open is closed.
//   Notably NOT per-process: two opens of the same file in one process take
// two independent locks and can deadlock against each other.
//   Historically unreliable over NFS, where it may be silently local-only -
// which is to say, no lock at all with respect to the other machine.
#define D_CFG_FILE_LOCK_BACKEND_FLOCK  1

// 1.1.3
// D_CFG_FILE_LOCK_BACKEND_FCNTL
//   constant: POSIX fcntl(F_SETLK). The lock belongs to the PROCESS, and it
// carries the worst footgun in POSIX: closing ANY descriptor to that file
// drops every lock the process holds on it. A library that opens the file to
// read a byte and closes it has just released your lock, from another
// function, with no diagnostic.
//   In exchange it works over NFS, and it is the only option where flock is
// absent (Solaris, some embedded libcs).
#define D_CFG_FILE_LOCK_BACKEND_FCNTL  2

// 1.1.4
// D_CFG_FILE_LOCK_BACKEND
//   knob: which locking semantics this build has. AUTO prefers flock, whose
// footguns are the less surprising pair, where the platform declares it
// (D_CFG_FILE_HAS_FLOCK) - which Darwin and the BSDs do not for a build at
// the C guide's POSIX level, so AUTO is fcntl there unless the build asks to
// see their extensions.
//   Pin FCNTL if your locks must hold across NFS, and then never close a
// second descriptor to a locked file.
//   No effect on Windows, which has one backend of its own, LockFileEx: the
// lock belongs to the descriptor's handle, as flock's to the open file
// description, but Windows enforces it - see file_lock.h.
#ifndef D_CFG_FILE_LOCK_BACKEND
    #define D_CFG_FILE_LOCK_BACKEND D_CFG_FILE_LOCK_BACKEND_AUTO
#endif  // D_CFG_FILE_LOCK_BACKEND

#if !D_CFG_IS_INT_LITERAL(D_CFG_FILE_LOCK_BACKEND)
    #error "D_CFG_FILE_LOCK_BACKEND must name one of its values; a "           \
           "misspelled name would read as 0"
#endif


//==============================================================================
// 2.  VALIDATION
//==============================================================================

// 2.1    Knob validation
//------------------------------------------------------------------------------
#if ( (D_CFG_NORM(D_CFG_FILE_LOCK_BACKEND) < D_CFG_FILE_LOCK_BACKEND_AUTO) ||  \
      (D_CFG_NORM(D_CFG_FILE_LOCK_BACKEND) > D_CFG_FILE_LOCK_BACKEND_FCNTL) )
    #error "D_CFG_FILE_LOCK_BACKEND must be one of D_CFG_FILE_LOCK_BACKEND_*"
#endif

#if ( (D_CFG_NORM(D_CFG_FILE_LOCK_BACKEND) ==                                  \
       D_CFG_FILE_LOCK_BACKEND_FLOCK)       &&                                 \
      (D_CFG_IS_OFF(D_CFG_FILE_HAS_FLOCK))  &&                                 \
      (D_CFG_IS_OFF(D_CFG_FILE_HAS_WIN32)) )
    #error "D_CFG_FILE_LOCK_BACKEND == FLOCK but D_CFG_FILE_HAS_FLOCK is 0"
#endif


//==============================================================================
// 3.  RESOLVED VALUES
//==============================================================================

// 3.1    Effective values
//------------------------------------------------------------------------------
// 3.1.1
// D_INTERNAL_FILE_LOCK_BACKEND_WIN32
//   constant: the backend Windows resolves to, LockFileEx; not a knob value,
// since nothing selects it but Windows itself.
#define D_INTERNAL_FILE_LOCK_BACKEND_WIN32 3

// 3.1.2
// D_INTERNAL_FILE_LOCK_BACKEND
//   resolved: the resolved backend - never AUTO. Windows has only its own,
// whatever the knob says.
#if D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)
    #define D_INTERNAL_FILE_LOCK_BACKEND D_INTERNAL_FILE_LOCK_BACKEND_WIN32
#elif (D_CFG_NORM(D_CFG_FILE_LOCK_BACKEND) != D_CFG_FILE_LOCK_BACKEND_AUTO)
    #define D_INTERNAL_FILE_LOCK_BACKEND D_CFG_NORM(D_CFG_FILE_LOCK_BACKEND)
#elif D_CFG_IS_ON(D_CFG_FILE_HAS_FLOCK)
    #define D_INTERNAL_FILE_LOCK_BACKEND D_CFG_FILE_LOCK_BACKEND_FLOCK
#else
    #define D_INTERNAL_FILE_LOCK_BACKEND D_CFG_FILE_LOCK_BACKEND_FCNTL
#endif


//==============================================================================
// 4.  QUERIES
//==============================================================================

// 4.1    Public query macros
//------------------------------------------------------------------------------
// 4.1.1
// D_FILE_LOCK_IS_PER_DESCRIPTION
//   query: 1 when a lock belongs to the open file description (flock) - or,
// on Windows, to the descriptor's handle - so closing another descriptor to
// the file leaves it; 0 when it belongs to the process (fcntl) and any close
// drops it. Safe in #if.
#define D_FILE_LOCK_IS_PER_DESCRIPTION                                         \
    ( (D_INTERNAL_FILE_LOCK_BACKEND == D_CFG_FILE_LOCK_BACKEND_FLOCK) ||       \
      (D_INTERNAL_FILE_LOCK_BACKEND == D_INTERNAL_FILE_LOCK_BACKEND_WIN32) )


#endif  // DJINTERP_CONFIG_C_FILESYS_CFG_FILE_LOCK_H
