/*******************************************************************************
* djinterp [sync]                                                 sync_windows.h
*
* <windows.h> as the sync files take it: lean.
*   A sync file that names the Win32 API includes this header before it
* includes <windows.h> itself. It sets WIN32_LEAN_AND_MEAN, unless the user
* chose first, and includes <windows.h>, so that the threading, condition and
* Interlocked declarations arrive without the rest of the SDK; a file that
* included <windows.h> ahead of this header would take the full header.
*   On every other build it includes nothing: its contents stand behind the
* Windows targets dmutex.h's D_MUTEX_HAS_WINDOWS_THREADS detects (_WIN32,
* _WIN64 and Cygwin's __CYGWIN__).
*
* HOW TO USE
* ----------
*   In a file's Windows include block, ahead of the Windows headers it names:
*       #if D_MUTEX_HAS_WINDOWS_THREADS
*           // djinterp
*           #include "./sync_windows.h"  // <windows.h> lean
*           // windows
*           #include <windows.h>  // SRWLOCK, CRITICAL_SECTION
*       #endif  // D_MUTEX_HAS_WINDOWS_THREADS
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Define WIN32_LEAN_AND_MEAN, or
* include <windows.h>, before any djinterp header to make that choice for the
* program.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/sync/sync_windows.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PLATFORM SUPPORT
    ----------------
    1.  Windows headers
         1.  WIN32_LEAN_AND_MEAN
*/

#ifndef DJINTERP_C_SYNC_WINDOWS_H
#define DJINTERP_C_SYNC_WINDOWS_H 1


//==============================================================================
// 1.  PLATFORM SUPPORT
//==============================================================================

#if ( defined(_WIN32)  ||                                                      \
      defined(_WIN64)  ||                                                      \
      defined(__CYGWIN__) )

// 1.1    Windows headers
//------------------------------------------------------------------------------
// 1.1.1
// WIN32_LEAN_AND_MEAN
//   macro: keeps <windows.h> to its core, unless the user chose first.
#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif  // WIN32_LEAN_AND_MEAN

// windows
#include <windows.h>  // the Win32 API

#endif  // _WIN32 || _WIN64 || __CYGWIN__


#endif  // DJINTERP_C_SYNC_WINDOWS_H
