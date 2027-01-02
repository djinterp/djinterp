/*******************************************************************************
* djinterp [filesys]                                              file_windows.h
*
* <windows.h> as the filesys files take it: lean, with an older SDK's gaps
* filled.
*   A filesys file that names the Win32 API includes this header before it
* includes <windows.h> itself. It sets WIN32_LEAN_AND_MEAN, unless the user
* chose first, includes <windows.h> and <winioctl.h>, and then supplies the
* four constants an older SDK leaves out. Those have to follow the SDK's own
* headers, so that a newer SDK's definitions are the ones that stand; a file
* that included <windows.h> ahead of this header would take the full header.
*   On every other build it includes nothing: its contents stand behind
* D_CFG_FILE_HAS_WIN32.
*
* HOW TO USE
* ----------
*   In a file's Win32 include block, ahead of the Windows headers it names:
*       #if D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)
*           // djinterp
*           #include ".../file_windows.h"  // <windows.h> lean, the SDK's gaps
*           // windows
*           #include <windows.h>  // CreateFileW, GetLastError
*       #endif  // D_CFG_FILE_HAS_WIN32
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. cfg_file_common.h's
* D_CFG_FILE_HAS_WIN32 decides whether it includes anything. Define
* WIN32_LEAN_AND_MEAN, or include <windows.h>, before any djinterp header to
* make that choice for the program.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/filesys/file_windows.h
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
    2.  SDK fallbacks
         1.  FSCTL_GET_REPARSE_POINT
         2.  MAXIMUM_REPARSE_DATA_BUFFER_SIZE
         3.  SYMBOLIC_LINK_FLAG_DIRECTORY
         4.  SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE
*/

#ifndef DJINTERP_C_FILESYS_FILE_WINDOWS_H
#define DJINTERP_C_FILESYS_FILE_WINDOWS_H 1

// djinterp
#include "../../config/cfg_common.h"                 // D_CFG_IS_ON
#include "../../config/c/filesys/cfg_file_common.h"  // D_CFG_FILE_HAS_WIN32


//==============================================================================
// 1.  PLATFORM SUPPORT
//==============================================================================

#if D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)

// 1.1    Windows headers
//------------------------------------------------------------------------------
// 1.1.1
// WIN32_LEAN_AND_MEAN
//   macro: keeps <windows.h> to its core, unless the user chose first.
#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif  // WIN32_LEAN_AND_MEAN

// windows
#include <windows.h>   // the Win32 API, which the fallbacks below follow
#include <winioctl.h>  // FSCTL_GET_REPARSE_POINT, where the SDK has it

// 1.2    SDK fallbacks
//------------------------------------------------------------------------------
// 1.2.1
// FSCTL_GET_REPARSE_POINT
//   constant: the reparse-point ioctl, for SDKs whose <winioctl.h> predates
// it.
#ifndef FSCTL_GET_REPARSE_POINT
    #define FSCTL_GET_REPARSE_POINT 0x000900A8
#endif  // FSCTL_GET_REPARSE_POINT

// 1.2.2
// MAXIMUM_REPARSE_DATA_BUFFER_SIZE
//   constant: the largest reparse-point buffer, for SDKs that omit it.
#ifndef MAXIMUM_REPARSE_DATA_BUFFER_SIZE
    #define MAXIMUM_REPARSE_DATA_BUFFER_SIZE (16 * 1024)
#endif  // MAXIMUM_REPARSE_DATA_BUFFER_SIZE

// 1.2.3
// SYMBOLIC_LINK_FLAG_DIRECTORY
//   constant: CreateSymbolicLink's directory-link flag, for SDKs that omit
// it.
#ifndef SYMBOLIC_LINK_FLAG_DIRECTORY
    #define SYMBOLIC_LINK_FLAG_DIRECTORY 0x1
#endif  // SYMBOLIC_LINK_FLAG_DIRECTORY

// 1.2.4
// SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE
//   constant: CreateSymbolicLink's Developer Mode flag, for SDKs that
// predate Windows 10 1703.
#ifndef SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE
    #define SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE 0x2
#endif  // SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE

#endif  // D_CFG_FILE_HAS_WIN32


#endif  // DJINTERP_C_FILESYS_FILE_WINDOWS_H
