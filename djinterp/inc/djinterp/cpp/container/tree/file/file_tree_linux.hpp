/*******************************************************************************
* djinterp [container]                                       file_tree_linux.hpp
*
* DLinuxScanner: the Linux backend, d_type plus statx.
*   Defines DLinuxScanner, which builds on the BSD d_type fast path and upgrades
* the per-entry metadata call from fstatat to statx where the kernel and libc
* provide it (Linux 4.11+, glibc 2.28+). statx lets the scanner request only the
* fields file_entry needs via a mask (STATX_TYPE | STATX_SIZE), and - unlike
* stat - can return the file birth time (STATX_BTIME) that plain POSIX cannot.
*   statx availability is probed at compile time via <sys/stat.h> / __NR_statx.
* When it is unavailable the scanner degrades to the BSD d_type + fstatat path,
* so the header compiles and runs on older kernels and on non-glibc libcs.
*
* HOW TO USE
* ----------
*   Used by file_tree.hpp on Linux; name it with
* DFileTree<DOperatingSystem::linux_generic>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_FILESYS_ALLOW_LINUX (cfg_filesys.h) enables this backend on a foreign
* host; the native backend is always on. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/tree/file/file_tree_linux.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.22
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DLinuxScanner
    -------------
*/

#ifndef DJINTERP_CONTAINER_TREE_FILE_TREE_LINUX_HPP
#define DJINTERP_CONTAINER_TREE_FILE_TREE_LINUX_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "./file_tree_common.hpp"  // file_type_unknown, DFileType, DFileNodeId
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t

#if D_FILESYS_ENABLE_LINUX

#include "./file_tree_bsd.hpp"  // d_type fast path + fallback

#include <dirent.h>    // opendir, readdir, closedir, DT_DIR
#include <fcntl.h>     // AT_SYMLINK_NOFOLLOW
#include <sys/stat.h>  // statx, fstatat, S_ISDIR, S_ISREG
#include <cstring>     // std::strlen
#include <string>      // std::string


// D_FS_HAVE_STATX
//   constant: 1 where the C library declares statx and its flags, else 0.
#if defined(__linux__) && defined(STATX_TYPE) && defined(AT_STATX_SYNC_AS_STAT)
    #define D_FS_HAVE_STATX 1
#else
    #define D_FS_HAVE_STATX 0
#endif

NS_DJINTERP


//==============================================================================
// 1.  DLinuxScanner
//==============================================================================

// DLinuxScanner
//   policy: Linux directory walk. Consults d_type, then issues a masked statx
// (or fstatat fallback) only when a size or a missing type must be resolved.
struct DLinuxScanner
{
#if D_FS_HAVE_STATX

    // statx_size_type
    //   resolves type (if unknown) and size for _name relative to _dfd via a
    // masked statx. Returns true on success.
    static
    bool statx_size_type(
        int               _dfd,
        const char*       _name,
        DFileType&        _io_type,
        re_std::uint64_t& _out_size
    )
    {
        struct statx stx;

        unsigned int mask = STATX_TYPE | STATX_SIZE;

        if (::statx(_dfd,
                    _name,
                    AT_SYMLINK_NOFOLLOW | AT_STATX_DONT_SYNC,
                    mask,
                    &stx) != 0)
        {
            return false;
        }

        if (_io_type == file_type_unknown)
        {
            mode_t m = stx.stx_mode;

            if (S_ISLNK(m))
            {
                _io_type = file_type_symlink;
            }
            else if (S_ISDIR(m))
            {
                _io_type = file_type_directory;
            }
            else if (S_ISREG(m))
            {
                _io_type = file_type_regular;
            }
            else
            {
                _io_type = file_type_other;
            }
        }

        _out_size = static_cast<re_std::uint64_t>(stx.stx_size);

        return true;
    }

#endif  // D_FS_HAVE_STATX

    // resolve_size_type
    //   fills type (if unknown) and size, preferring statx and falling back to
    // fstatat.
    static
    bool resolve_size_type(
        int               _dfd,
        const char*       _name,
        DFileType&        _io_type,
        re_std::uint64_t& _out_size
    )
    {
#if D_FS_HAVE_STATX
        return statx_size_type(_dfd,
                               _name,
                               _io_type,
                               _out_size);
#else
        struct stat st;

        if (::fstatat(_dfd,
                      _name,
                      &st,
                      AT_SYMLINK_NOFOLLOW) != 0)
        {
            return false;
        }

        if (_io_type == file_type_unknown)
        {
            _io_type = DPosixScanner::classify(st.st_mode);
        }

        _out_size = static_cast<re_std::uint64_t>(st.st_size);

        return true;
#endif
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
        DIR* dir = ::opendir(_dir_path.c_str());

        if (dir == nullptr)
        {
            return;
        }

        int dfd = dirfd(dir);

        struct dirent* ent;

        while ((ent = ::readdir(dir)) != nullptr)
        {
            const char* child_name = ent->d_name;

            if (DPosixScanner::is_dot_entry(child_name))
            {
                continue;
            }

            std::size_t child_len = std::strlen(child_name);

#ifdef DT_DIR
            DFileType type = DBsdScanner::type_from_dtype(ent->d_type);
#else
            DFileType type = file_type_unknown;
#endif  // DT_DIR
            re_std::uint64_t sz = 0;

            if ( (type == file_type_unknown) ||
                 (type == file_type_regular) )
            {
                if (!resolve_size_type(dfd,
                                       child_name,
                                       type,
                                       sz))
                {
                    if (type == file_type_unknown)
                    {
                        continue;
                    }
                }
            }

            DFileNodeId id = _ctx.intern_child(_parent,
                                               child_name,
                                               child_len,
                                               type,
                                               sz);

            if (type == file_type_directory)
            {
                _ctx.recurse(_dir_path + "/" + child_name,
                             id);
            }
        }

        ::closedir(dir);

        return;
    }
};

NS_END  // djinterp

#else  // !D_FILESYS_ENABLE_LINUX

// Linux backend not enabled for this build. Without it this header declares
// nothing, rather than stopping the build: a disabled backend is absent, and
// naming its scanner fails at the point of use (see os_scanner in
// file_tree.hpp). Set D_CFG_FILESYS_ALLOW_LINUX (or
// D_CFG_FILESYS_ALLOW_POSIX_FAMILY, or D_CFG_FILESYS_ALLOW_FOREIGN) to 1 before
// including file_tree.hpp.

#endif  // D_FILESYS_ENABLE_LINUX

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TREE_FILE_TREE_LINUX_HPP
