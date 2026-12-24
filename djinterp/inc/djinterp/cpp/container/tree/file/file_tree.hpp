/*******************************************************************************
* djinterp [container]                                             file_tree.hpp
*
* DFileTree: a filesystem tree, scanned by the host's backend.
*   The single public entry point. Including this header pulls in the
* OS-independent core (file_tree_common.hpp), the backend configuration
* (cfg_filesys.h), and every scanner backend that has been enabled for this
* build, then exposes one selectable type:
*       DFileTree<DOperatingSystem OS = DOperatingSystem::automatic>
*   The OS template parameter chooses the scan backend. Passing no argument
* selects DOperatingSystem::automatic, which resolves at compile time to the
* backend matching the detected D_ENV_OS_ID. A trailing Options... pack carries
* the framework's per-axis options (container_options.hpp) through to
* DFileTreeCore; it is trailing, so every existing instantiation keeps
* compiling untouched.
*   Fail-safe backend selection. A foreign backend is hidden by default. Naming
* a backend that has not been enabled is a compile error, not a silent no-op -
* you cannot accidentally build code that can never run on the current host:
*       // on a Linux build, with no config flags set:
*       DFileTree<DOperatingSystem::windows10> t;   // error: backend disabled
*   To deliberately allow a foreign backend (e.g. for a cross-compile or a host
* abstraction layer), opt in before including this header - either with a
* #define or a -D on the command line. See cfg_filesys.h:
*       #define D_CFG_FILESYS_ALLOW_WINDOWS 1
*       #include "file_tree.hpp"
*       DFileTree<DOperatingSystem::windows10> t;   // now permitted
*   The native backend (matching D_ENV_OS_ID) is always enabled; you can always
* build for the platform you are on.
*
* HOW TO USE
* ----------
*   Include it, declare a DFileTree<> (the detected backend) or
* DFileTree<DOperatingSystem::X>, scan(path), and resolve, read and walk the
* nodes.
*     #include "file_tree.hpp"
*     using namespace djinterp;
*     DFileTree<> ft;                       // automatic -> detected backend
*     ft.scan("/home/me/project");
*     DFileNodeId n = ft.resolve("src/core/main.cpp");
*     std::string p = ft.full_path(n);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The D_CFG_FILESYS_ALLOW_* knobs (cfg_filesys.h) admit a foreign backend; the
* native backend is always on. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/tree/file/file_tree.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.22
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  os_scanner (DOperatingSystem -> scanner policy)
    -----------------------------------------------
2.  file_tree
    ---------
*/

#ifndef DJINTERP_CONTAINER_TREE_FILE_TREE_HPP
#define DJINTERP_CONTAINER_TREE_FILE_TREE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// only meaningful in C++ mode
#ifndef __cplusplus
    #error "file_tree.hpp can only be used in C++ compilation mode"
#endif  // __cplusplus

// djinterp
#include "./file_tree_common.hpp"  // also pulls in cfg_filesys.h

// backend inclusion
// Include each backend header that cfg_filesys.h has enabled for this
// build.  The native backend is always enabled; foreign backends only
// when the user opted in.  A disabled backend's header is NOT included,
// so its selector has no os_scanner specialization and naming it is a
// compile error (see the primary os_scanner template below).
//
// Inclusion order respects the layering (posix < bsd < {linux, apple} <
// ios); each header also includes what it needs, and the include guards
// make the repetition harmless.

#if D_FILESYS_ENABLE_POSIX
    #include "./file_tree_posix.hpp"  // DPosixScanner
#endif

#if D_FILESYS_ENABLE_BSD
    #include "./file_tree_bsd.hpp"  // DBsdScanner
#endif

#if D_FILESYS_ENABLE_LINUX
    #include "./file_tree_linux.hpp"  // DLinuxScanner
#endif

#if D_FILESYS_ENABLE_APPLE
    #include "./file_tree_apple.hpp"  // DFileNode, through file_tree_common.hpp
#endif

#if D_FILESYS_ENABLE_IOS
    #include "./file_tree_ios.hpp"  // DFileNode, through file_tree_common.hpp
#endif

#if D_FILESYS_ENABLE_WINDOWS
    #include "./file_tree_windows.hpp"  // DFileNode, through
                                        // file_tree_common.hpp
#endif

NS_DJINTERP


//==============================================================================
// 1.  os_scanner (DOperatingSystem -> scanner policy)
//==============================================================================

// disabled_backend_selected
//   trait: dependent-false helper so the primary os_scanner template
// can static_assert with a readable message only when actually instantiated
// for a disabled selector.
template<DOperatingSystem OS>
struct disabled_backend_selected
{
    static constexpr bool value = false;
};

// os_scanner (primary)
//   Reached only for selectors whose backend was NOT enabled for this build.
// Instantiating it is a hard error carrying remediation guidance. Enabled
// selectors hit one of the specializations below instead.
template<DOperatingSystem OS>
struct os_scanner
{
    static_assert(
        disabled_backend_selected<OS>::value,
        "file_tree: the requested operating_system backend is not enabled "
        "for this build. It is foreign to the current target and hidden by "
        "default. Opt in before including file_tree.hpp by defining the "
        "matching D_CFG_FILESYS_ALLOW_* flag (per-OS, OS-group, or the "
        "master D_CFG_FILESYS_ALLOW_FOREIGN). See cfg_filesys.h.");

    // Provide a type so that, past the static_assert, dependent code
    // still names something and the diagnostic stays focused on the assertion
    // rather than a cascade of 'no member type' errors.
    using type = DNullScanner;
};

// --- detected-backend selector for `automatic` ------------------- Resolve
// the detected target onto its concrete selector. The native
// backend is always enabled, so the corresponding specialization below always
// exists.

#if   D_FILESYS_NATIVE_WINDOWS
    #if (D_ENV_OS_ID == D_ENV_OS_FLAG_WIN_PC_10) || \
        (D_ENV_OS_ID == D_ENV_OS_FLAG_WIN_PC_11)
        D_STATIC_CONSTEXPR DOperatingSystem detected_os =
            DOperatingSystem::windows10;
    #else
        D_STATIC_CONSTEXPR DOperatingSystem detected_os =
            DOperatingSystem::windows;
    #endif
#elif D_FILESYS_NATIVE_IOS
    D_STATIC_CONSTEXPR DOperatingSystem detected_os =
        DOperatingSystem::ios;
#elif D_FILESYS_NATIVE_APPLE
    D_STATIC_CONSTEXPR DOperatingSystem detected_os =
        DOperatingSystem::apple;
#elif D_FILESYS_NATIVE_LINUX
    D_STATIC_CONSTEXPR DOperatingSystem detected_os =
        DOperatingSystem::linux_generic;
#elif D_FILESYS_NATIVE_BSD
    D_STATIC_CONSTEXPR DOperatingSystem detected_os =
        DOperatingSystem::bsd;
#elif D_FILESYS_NATIVE_POSIX
    D_STATIC_CONSTEXPR DOperatingSystem detected_os =
        DOperatingSystem::posix;
#else
    D_STATIC_CONSTEXPR DOperatingSystem detected_os =
        DOperatingSystem::none;
#endif

// --- per-selector specializations (only for enabled backends) ---- Each is
// defined iff its backend header was included above. A
// disabled selector therefore has no specialization and falls through to the
// asserting primary template.

#if D_FILESYS_ENABLE_POSIX
    template<> struct os_scanner<DOperatingSystem::posix>
    { using type = DPosixScanner; };
#endif

#if D_FILESYS_ENABLE_BSD
    template<> struct os_scanner<DOperatingSystem::bsd>
    { using type = DBsdScanner; };
#endif

#if D_FILESYS_ENABLE_LINUX
    template<> struct os_scanner<DOperatingSystem::linux_generic>
    { using type = DLinuxScanner; };
#endif

#if D_FILESYS_ENABLE_APPLE
    template<> struct os_scanner<DOperatingSystem::apple>
    { using type = DAppleScanner; };
#endif

#if D_FILESYS_ENABLE_IOS
    template<> struct os_scanner<DOperatingSystem::ios>
    { using type = DIosScanner; };
#endif

#if D_FILESYS_ENABLE_WINDOWS
    template<> struct os_scanner<DOperatingSystem::windows>
    { using type = DWindowsScanner; };

    template<> struct os_scanner<DOperatingSystem::windows10>
    { using type = DWindows10Scanner; };

    template<> struct os_scanner<DOperatingSystem::windows11>
    { using type = DWindows10Scanner; };
#endif

// `none` is always available: an explicit, portable no-op tree.
template<> struct os_scanner<DOperatingSystem::none>
{ using type = DNullScanner; };

NS_INTERNAL

    // resolve_os
    //   maps a DOperatingSystem selector onto its scanner policy, routing
    // `automatic` through detected_os.
    template<DOperatingSystem OS>
    struct resolve_os
    {
        using type = typename os_scanner<OS>::type;
    };

    // resolve_os<DOperatingSystem::automatic>
    //   trait: the `DOperatingSystem::automatic` case; it maps to `typename
    // os_scanner<detected_os>::type`.
    template<>
    struct resolve_os<DOperatingSystem::automatic>
    {
        using type = typename os_scanner<detected_os>::type;
    };

NS_END  // internal


//==============================================================================
// 2.  file_tree
//==============================================================================

// DFileTree
//   alias: the public, OS-parameterized file tree. Selects the scanner backend
// named by OS (defaulting to the detected backend) and inherits the full
// OS-independent surface from DFileTreeCore: scan / resolve / name / name_str
// / full_path / visit_* / add_child / clear / operator[] / size / empty /
// nodes.
//
//   Naming a disabled foreign backend is a compile error; see cfg_filesys.h to
// opt in. Pool selects the node store. It sits BEFORE Options because
// DFileTreeCore takes it there, and it must be pointer-stable: every node
// link and every DFileNodeId is a raw pointer into it. A djinterp pool
// (memory/pool.hpp) never moves a slot; any other pool is a compile error (see
// the guard in file_tree_common.hpp), not a crash later.
template<DOperatingSystem OS      = DOperatingSystem::automatic,
         typename         Pool    = ::djinterp::DPool<DFileNode>,
         typename...      Options>
using DFileTree =
    DFileTreeCore<typename internal::resolve_os<OS>::type,
                   Pool,
                   Options...>;

// DFileTreeDefault
//   type: the detected-backend file tree, for code that wants a plain
// non-template name. NOTE that `DFileTree` is a template ALIAS - naming it
// bare, as `const file_tree&`, is ill-formed. Use this, or DFileTree<>, or
// template on the tree type.
using DFileTreeDefault = DFileTree<DOperatingSystem::automatic>;

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TREE_FILE_TREE_HPP
