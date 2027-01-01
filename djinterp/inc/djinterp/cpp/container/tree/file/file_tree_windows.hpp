/*******************************************************************************
* djinterp [container]                                     file_tree_windows.hpp
*
* DWindowsScanner and DWindows10Scanner: the Win32 backends.
*   Defines DWindowsScanner and DWindows10Scanner. The Win32 directory APIs
* return size, type, and timestamps inline with enumeration, so - unlike the
* POSIX baseline - no second metadata call per entry is needed. DWindowsScanner
* uses FindFirstFileExW / FindNextFileW; DWindows10Scanner additionally passes
* FindExInfoBasic and FIND_FIRST_EX_LARGE_FETCH to skip 8.3 short-name
* generation and pull larger batches per call, which measurably speeds
* enumeration on modern Windows.
*   All names are converted from UTF-16 to UTF-8 at the API boundary before
* being interned, matching the core's UTF-8 storage contract.
*
* HOW TO USE
* ----------
*   Used by file_tree.hpp on Windows; name one with
* DFileTree<DOperatingSystem::windows> or
* DFileTree<DOperatingSystem::windows10>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_FILESYS_ALLOW_WINDOWS (cfg_filesys.h) enables this backend on a
* foreign host; the native backend is always on. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/tree/file/file_tree_windows.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.22
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DWindowsScanner
    ---------------
*/

#ifndef DJINTERP_CONTAINER_TREE_FILE_TREE_WINDOWS_HPP
#define DJINTERP_CONTAINER_TREE_FILE_TREE_WINDOWS_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "./file_tree_common.hpp"  // DFileNodeId, DFileType
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t

#if D_FILESYS_ENABLE_WINDOWS

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif  // WIN32_LEAN_AND_MEAN
    // windows
    #include <windows.h>  // FindFirstFileExW, FindNextFileW
#endif

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string, std::wstring

NS_DJINTERP


//==============================================================================
// 1.  DWindowsScanner
//==============================================================================

// DWindowsScanner
//   policy: Win32 directory walk via FindFirstFileExW. Pulls type and size
// from WIN32_FIND_DATAW with no per-entry stat.
//
//   The LargeFetch template parameter selects the modern enumeration hints;
// DWindows10Scanner is the specialization with it enabled.
template<bool LargeFetch>
struct DBasicWindowsScanner
{
#if defined(_WIN32)

    // narrow
    //   converts a UTF-16 buffer to UTF-8.
    static
    std::string narrow(
        const wchar_t* _wide
    )
    {
        if ( (_wide == nullptr) ||
             (_wide[0] == L'\0') )
        {
            return std::string();
        }

        int needed = ::WideCharToMultiByte(CP_UTF8,
                                           0,
                                           _wide,
                                           -1,
                                           nullptr,
                                           0,
                                           nullptr,
                                           nullptr);

        if (needed <= 1)
        {
            return std::string();
        }

        std::string out(static_cast<std::size_t>(needed - 1),
                        '\0');

        ::WideCharToMultiByte(CP_UTF8,
                              0,
                              _wide,
                              -1,
                              &out[0],
                              needed,
                              nullptr,
                              nullptr);

        return out;
    }

    // widen
    //   converts a UTF-8 string to UTF-16 for Win32 APIs.
    static
    std::wstring widen(
        const std::string& _utf8
    )
    {
        if (_utf8.empty())
        {
            return std::wstring();
        }

        int needed = ::MultiByteToWideChar(CP_UTF8,
                                           0,
                                           _utf8.data(),
                                           static_cast<int>(_utf8.size()),
                                           nullptr,
                                           0);

        std::wstring out(static_cast<std::size_t>(needed),
                         L'\0');

        ::MultiByteToWideChar(CP_UTF8,
                              0,
                              _utf8.data(),
                              static_cast<int>(_utf8.size()),
                              &out[0],
                              needed);

        return out;
    }

    // classify
    static
    DFileType classify(
        DWORD _attrs
    )
    {
        if (_attrs & FILE_ATTRIBUTE_REPARSE_POINT)
        {
            return file_type_symlink;
        }

        if (_attrs & FILE_ATTRIBUTE_DIRECTORY)
        {
            return file_type_directory;
        }

        return file_type_regular;
    }

    // is_dot_entry
    static
    bool is_dot_entry(
        const wchar_t* _name
    )
    {
        if (_name[0] != L'.')
        {
            return false;
        }

        if (_name[1] == L'\0')
        {
            return true;
        }

        return ( (_name[1] == L'.') &&
                 (_name[2] == L'\0') );
    }

    // scan
    template<typename Ctx>
    static
    void scan(
        Ctx&               _ctx,
        const std::string& _dir_path,
        DFileNodeId        _parent
    )
    {
        std::wstring pattern = widen(_dir_path + "\\*");

        WIN32_FIND_DATAW fd;

        HANDLE h;

        if (LargeFetch)
        {
            h = ::FindFirstFileExW(pattern.c_str(),
                                   FindExInfoBasic,            // skip 8.3 names
                                   &fd,
                                   FindExSearchNameMatch,
                                   nullptr,
                                   FIND_FIRST_EX_LARGE_FETCH); // bigger batches
        }
        else
        {
            h = ::FindFirstFileExW(pattern.c_str(),
                                   FindExInfoStandard,
                                   &fd,
                                   FindExSearchNameMatch,
                                   nullptr,
                                   0);
        }

        if (h == INVALID_HANDLE_VALUE)
        {
            return;
        }

        do
        {
            if (is_dot_entry(fd.cFileName))
            {
                continue;
            }

            std::string child_name = narrow(fd.cFileName);

            DFileType type = classify(fd.dwFileAttributes);

            re_std::uint64_t sz =
                (static_cast<re_std::uint64_t>(fd.nFileSizeHigh) << 32) |
                static_cast<re_std::uint64_t>(fd.nFileSizeLow);

            DFileNodeId id = _ctx.intern_child(_parent,
                                               child_name.c_str(),
                                               child_name.size(),
                                               type,
                                               sz);

            if (type == file_type_directory)
            {
                _ctx.recurse(_dir_path + "\\" + child_name,
                             id);
            }
        }
        while (::FindNextFileW(h,
                               &fd));

        ::FindClose(h);

        return;
    }

#else  // !_WIN32

    // off-platform stub: compiles, scans nothing, so the umbrella can name
    // this policy on any host.
    template<typename Ctx>
    static
    void scan(
        Ctx&,
        const std::string&,
        DFileNodeId
    )
    {
        return;
    }

#endif  // _WIN32
};

// DWindowsScanner
//   policy: standard Win32 enumeration.
using DWindowsScanner = DBasicWindowsScanner<false>;

// DWindows10Scanner
//   policy: Win32 enumeration with FindExInfoBasic +
// FIND_FIRST_EX_LARGE_FETCH. Also the Windows 11 backend.
using DWindows10Scanner = DBasicWindowsScanner<true>;

NS_END  // djinterp

#else  // !D_FILESYS_ENABLE_WINDOWS

// Windows backend not enabled for this build. Without it this header declares
// nothing, rather than stopping the build: a disabled backend is absent, and
// naming its scanner fails at the point of use (see os_scanner in
// file_tree.hpp). Set D_CFG_FILESYS_ALLOW_WINDOWS (or
// D_CFG_FILESYS_ALLOW_WINDOWS_FAMILY, or D_CFG_FILESYS_ALLOW_FOREIGN) to 1
// before including file_tree.hpp.

#endif  // D_FILESYS_ENABLE_WINDOWS

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TREE_FILE_TREE_WINDOWS_HPP
