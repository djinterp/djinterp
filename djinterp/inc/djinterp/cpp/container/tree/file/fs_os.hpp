/*******************************************************************************
* djinterp [container]                                                 fs_os.hpp
*
* DOperatingSystem: the selector that picks a filesystem backend.
*   Defines the DOperatingSystem enum - the public selector shared by the
* filesystem layer (DFileTree<>, DFileAttributes<>) to choose a backend. Its
* values mirror the env.h D_ENV_OS_FLAG_* families so a detected D_ENV_OS_ID can
* be folded onto one of them, and so cfg_filesys.h's D_CFG_FILESYS_ALLOW_*
* gating lines up one-to-one with the members here.
*   This header is deliberately tiny and dependency-free (beyond the framework
* prelude): it is the single definition point for the selector, so the tree and
* attribute layers cannot drift out of sync.
*
* HOW TO USE
* ----------
*   Include it and name a backend for DFileTree or DFileAttributes with a
* DOperatingSystem value (automatic picks the detected host).
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/tree/file/fs_os.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.22
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DOperatingSystem
    ----------------
*/

#ifndef DJINTERP_CONTAINER_TREE_FILE_FS_OS_HPP
#define DJINTERP_CONTAINER_TREE_FILE_FS_OS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// only meaningful in C++ mode
#ifndef __cplusplus
    #error "fs_os.hpp can only be used in C++ compilation mode"
#endif  // __cplusplus

// djinterp
#include "../../../djinterp.hpp"  // framework root
#include "./fs_os_codes.hpp"      // its enum's values
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t

NS_DJINTERP


//==============================================================================
// 1.  DOperatingSystem
//==============================================================================

// DOperatingSystem
//   enum: selects which backend a filesystem facility uses (DFileTree<>,
// DFileAttributes<>). Values intentionally mirror the env.h D_ENV_OS_FLAG_*
// families so a detected D_ENV_OS_ID can be folded onto one of these.
//
//   The enum is the *public selector*; each facility maps a value onto a
// concrete backend policy. Members whose backend is not enabled for the
// current build (see cfg_filesys.h) are a compile error to select - you cannot
// name a backend that could never run unless you opt in. Values:
// fs_os_codes.hpp, 1.
enum class DOperatingSystem : re_std::uint8_t
{
    // generic families
    automatic     = D_OPERATING_SYSTEM_AUTOMATIC_V,
    posix         = D_OPERATING_SYSTEM_POSIX_V,

    // unix-like specializations
    linux_generic = D_OPERATING_SYSTEM_LINUX_GENERIC_V,
    bsd           = D_OPERATING_SYSTEM_BSD_V,
    apple         = D_OPERATING_SYSTEM_APPLE_V,
    ios           = D_OPERATING_SYSTEM_IOS_V,

    // windows
    windows       = D_OPERATING_SYSTEM_WINDOWS_V,
    windows10     = D_OPERATING_SYSTEM_WINDOWS10_V,
    windows11     = D_OPERATING_SYSTEM_WINDOWS11_V,

    // explicit no-op
    none          = D_OPERATING_SYSTEM_NONE_V
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TREE_FILE_FS_OS_HPP
