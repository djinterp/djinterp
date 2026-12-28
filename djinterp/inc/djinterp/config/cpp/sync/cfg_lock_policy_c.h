/*******************************************************************************
* djinterp [sync]                                            cfg_lock_policy_c.h
*
* Build-time configuration for cpp/sync/lock_policy_c.hpp: what DCExclusive
* does when the thread that holds it calls lock() again, and whether it can
* tell on POSIX.
*   DCExclusive is not recursive. Where its mutex can tell that the caller of
* lock() already holds it - djinterp's C mutex on Windows always, an
* error-checking pthread mutex on POSIX where D_CFG_LOCK_POLICY_C_CHECKED asks
* for one - the call is refused rather than left to deadlock, and
* D_CFG_LOCK_POLICY_C_RELOCK says how: by throwing std::system_error, as
* std::mutex may, or by ending the program. A handler the program installs
* with set_relock_handler is called first, at run time.
*
*   targets:  cpp/sync/lock_policy_c.hpp -> DCMutexC, DCMutexPosix and the
*             DCExclusive policy over them
*   requires: cfg_common.h, env_cpp98.h
*
* HOW TO USE
* ----------
*   Set either knob with -D, or in cfg_custom.h, before any djinterp header;
* lock_policy_c.hpp includes this one.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. At run time,
* lock_policy_c.hpp's set_relock_handler installs a handler a refused lock()
* calls before the knob's answer.
*
* CONFIGURATION
* -------------
*   D_CFG_LOCK_POLICY_C_RELOCK, one of D_LOCK_POLICY_C_RELOCK_THROW (the
* default) and D_LOCK_POLICY_C_RELOCK_ABORT: what a refused lock() does.
*   D_CFG_LOCK_POLICY_C_CHECKED, 0 (the default) or 1: whether DCExclusive's
* mutex on POSIX is an error-checking one, which refuses its holder as the C
* mutex does on Windows.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/cpp/sync/cfg_lock_policy_c.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  A refused relock
         1.  D_LOCK_POLICY_C_RELOCK_THROW
         2.  D_LOCK_POLICY_C_RELOCK_ABORT
         3.  D_CFG_LOCK_POLICY_C_RELOCK
    2.  POSIX
         1.  D_CFG_LOCK_POLICY_C_CHECKED
2.  VALIDATION
    ----------
    1.  Knob validation
3.  RESOLVED VALUES
    ---------------
    1.  Effective values
         1.  D_INTERNAL_LOCK_POLICY_C_RELOCK
*/

#ifndef DJINTERP_CONFIG_CPP_SYNC_CFG_LOCK_POLICY_C_H
#define DJINTERP_CONFIG_CPP_SYNC_CFG_LOCK_POLICY_C_H 1

// djinterp
#include "../../cfg_common.h"             // D_CFG_IS_BOOL, D_CFG_IS_INT_LITERAL
#include "../../../env/cpp/env_cpp98.h"  // D_ENV_CPP98_HAS_EXCEPTION


//==============================================================================
// 1.  KNOBS
//==============================================================================

// 1.1    A refused relock
//------------------------------------------------------------------------------
// 1.1.1
// D_LOCK_POLICY_C_RELOCK_THROW
//   constant: a refused lock() throws std::system_error, its code
// resource_deadlock_would_occur, as std::mutex may; where exceptions are off,
// it ends the program instead.
#define D_LOCK_POLICY_C_RELOCK_THROW 1

// 1.1.2
// D_LOCK_POLICY_C_RELOCK_ABORT
//   constant: a refused lock() ends the program (std::abort), with exceptions
// or without.
#define D_LOCK_POLICY_C_RELOCK_ABORT 2

// 1.1.3
// D_CFG_LOCK_POLICY_C_RELOCK
//   knob: what DCExclusive's lock() does when it is refused: its caller holds
// the mutex already, or the system failed the wait. One of
// D_LOCK_POLICY_C_RELOCK_*; the default, THROW, is std::mutex's answer and the
// containers' for a broken precondition. Either way lock() never returns
// without the mutex, and a handler installed with set_relock_handler is called
// first.
#ifndef D_CFG_LOCK_POLICY_C_RELOCK
    #define D_CFG_LOCK_POLICY_C_RELOCK D_LOCK_POLICY_C_RELOCK_THROW
#endif  // D_CFG_LOCK_POLICY_C_RELOCK

// 1.2    POSIX
//------------------------------------------------------------------------------
// 1.2.1
// D_CFG_LOCK_POLICY_C_CHECKED
//   knob: 1 for DCExclusive's mutex on POSIX to be an error-checking pthread
// mutex (PTHREAD_MUTEX_ERRORCHECK), so that its holder's lock() is refused, as
// the C mutex refuses it on Windows, and answered as D_CFG_LOCK_POLICY_C_RELOCK
// says; 0 for the default pthread mutex, under which that call deadlocks (POSIX
// leaves it undefined). Off by default: an error-checking mutex checks its
// owner on every lock, and a program that never relocks pays for nothing.
#ifndef D_CFG_LOCK_POLICY_C_CHECKED
    #define D_CFG_LOCK_POLICY_C_CHECKED 0
#endif  // D_CFG_LOCK_POLICY_C_CHECKED


//==============================================================================
// 2.  VALIDATION
//==============================================================================

// 2.1    Knob validation
//------------------------------------------------------------------------------
#if !D_CFG_IS_INT_LITERAL(D_CFG_LOCK_POLICY_C_RELOCK)
    #error "D_CFG_LOCK_POLICY_C_RELOCK must name one of its values; a "        \
           "misspelled D_LOCK_POLICY_C_RELOCK_* reads as 0"
#endif

#if ( (D_CFG_NORM(D_CFG_LOCK_POLICY_C_RELOCK) !=                               \
       D_LOCK_POLICY_C_RELOCK_THROW) &&                                        \
      (D_CFG_NORM(D_CFG_LOCK_POLICY_C_RELOCK) !=                               \
       D_LOCK_POLICY_C_RELOCK_ABORT) )
    #error "D_CFG_LOCK_POLICY_C_RELOCK must be one of the "                    \
           "D_LOCK_POLICY_C_RELOCK_* values"
#endif

#if !D_CFG_IS_BOOL(D_CFG_LOCK_POLICY_C_CHECKED)
    #error "D_CFG_LOCK_POLICY_C_CHECKED must be literally 0 or 1"
#endif


//==============================================================================
// 3.  RESOLVED VALUES
//==============================================================================

// 3.1    Effective values
//------------------------------------------------------------------------------
// 3.1.1
// D_INTERNAL_LOCK_POLICY_C_RELOCK
//   constant: what a refused lock() does in this build: THROW where it was
// asked for and exceptions are on; ABORT otherwise.
#if ( (D_CFG_NORM(D_CFG_LOCK_POLICY_C_RELOCK) ==                               \
       D_LOCK_POLICY_C_RELOCK_THROW) &&                                        \
      (D_ENV_CPP98_HAS_EXCEPTION == 1) )
    #define D_INTERNAL_LOCK_POLICY_C_RELOCK D_LOCK_POLICY_C_RELOCK_THROW
#else
    #define D_INTERNAL_LOCK_POLICY_C_RELOCK D_LOCK_POLICY_C_RELOCK_ABORT
#endif  // D_CFG_LOCK_POLICY_C_RELOCK, D_ENV_CPP98_HAS_EXCEPTION


#endif  // DJINTERP_CONFIG_CPP_SYNC_CFG_LOCK_POLICY_C_H
