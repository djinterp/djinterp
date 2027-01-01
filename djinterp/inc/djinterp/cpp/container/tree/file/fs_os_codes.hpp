/*******************************************************************************
* djinterp [container]                                           fs_os_codes.hpp
*
* The values of fs_os.hpp's DOperatingSystem, as #defines. Each value is
* defined and commented here and nowhere else: fs_os.hpp's enum takes its
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/container/tree/file/fs_os_codes.hpp"
*     if (value == D_OPERATING_SYSTEM_AUTOMATIC_V)
*         ...
*   or include fs_os.hpp, which includes this file.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/container/tree/file/fs_os_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.31
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DOperatingSystem
    ----------------
    1.  D_OPERATING_SYSTEM_AUTOMATIC_V
    2.  D_OPERATING_SYSTEM_POSIX_V
    3.  D_OPERATING_SYSTEM_LINUX_GENERIC_V
    4.  D_OPERATING_SYSTEM_BSD_V
    5.  D_OPERATING_SYSTEM_APPLE_V
    6.  D_OPERATING_SYSTEM_IOS_V
    7.  D_OPERATING_SYSTEM_WINDOWS_V
    8.  D_OPERATING_SYSTEM_WINDOWS10_V
    9.  D_OPERATING_SYSTEM_WINDOWS11_V
    10. D_OPERATING_SYSTEM_NONE_V
*/

#ifndef DJINTERP_CONTAINER_TREE_FILE_FS_OS_CODES_HPP
#define DJINTERP_CONTAINER_TREE_FILE_FS_OS_CODES_HPP 1


//==============================================================================
// 1.  DOperatingSystem
//==============================================================================
// DOperatingSystem's values (fs_os.hpp, 1).

// 1.1
// D_OPERATING_SYSTEM_AUTOMATIC_V
//   value: detected from D_ENV_OS_ID at compile time.
#define D_OPERATING_SYSTEM_AUTOMATIC_V      0

// 1.2
// D_OPERATING_SYSTEM_POSIX_V
//   value: portable baseline.
#define D_OPERATING_SYSTEM_POSIX_V          1

// 1.3
// D_OPERATING_SYSTEM_LINUX_GENERIC_V
//   value: Linux fast paths (statx / getdents64).
#define D_OPERATING_SYSTEM_LINUX_GENERIC_V  2

// 1.4
// D_OPERATING_SYSTEM_BSD_V
//   value: BSD family (dirent::d_type).
#define D_OPERATING_SYSTEM_BSD_V            3

// 1.5
// D_OPERATING_SYSTEM_APPLE_V
//   value: macOS (getattrlistbulk / birthtime).
#define D_OPERATING_SYSTEM_APPLE_V          4

// 1.6
// D_OPERATING_SYSTEM_IOS_V
//   value: iOS (sandbox-aware Darwin).
#define D_OPERATING_SYSTEM_IOS_V            5

// 1.7
// D_OPERATING_SYSTEM_WINDOWS_V
//   value: generic Win32.
#define D_OPERATING_SYSTEM_WINDOWS_V        6

// 1.8
// D_OPERATING_SYSTEM_WINDOWS10_V
//   value: Win32 with modern hints.
#define D_OPERATING_SYSTEM_WINDOWS10_V      7

// 1.9
// D_OPERATING_SYSTEM_WINDOWS11_V
//   value: alias of windows10 backend.
#define D_OPERATING_SYSTEM_WINDOWS11_V      8

// 1.10
// D_OPERATING_SYSTEM_NONE_V
//   value: null backend; never touches the OS.
#define D_OPERATING_SYSTEM_NONE_V           255


#endif  // DJINTERP_CONTAINER_TREE_FILE_FS_OS_CODES_HPP
