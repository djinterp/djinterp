/*******************************************************************************
* djinterp [container]                                       file_tree_apple.hpp
*
* DAppleScanner: the Darwin backend, batched by getattrlistbulk.
*   Defines DAppleScanner, which uses getattrlistbulk to read directory entries
* and their attributes in batches - returning the name, object type, and data
* size for many entries in a single syscall, the pattern purpose-built for tree
* indexing on Apple platforms.
*   getattrlistbulk operates on an open directory fd and is drained in a loop
* until it returns 0. Each pass yields a packed buffer of variable length
* attribute records, which the scanner walks field by field.
*   When the bulk API is unavailable (e.g. building against an old SDK), the
* scanner degrades to the BSD d_type path, which is correct on Darwin since its
* dirent populates d_type.
*   Note: iOS shares the Darwin kernel but runs sandboxed; see
* file_tree_ios.hpp, which reuses this scanner under a sandbox-aware wrapper.
*
* HOW TO USE
* ----------
*   Used by file_tree.hpp on macOS; name it with
* DFileTree<DOperatingSystem::apple>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_FILESYS_ALLOW_APPLE (cfg_filesys.h) enables this backend on a foreign
* host; the native backend is always on. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/tree/file/file_tree_apple.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.22
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DAppleScanner
    -------------
*/

#ifndef DJINTERP_CONTAINER_TREE_FILE_TREE_APPLE_HPP
#define DJINTERP_CONTAINER_TREE_FILE_TREE_APPLE_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "./file_tree_common.hpp"  // DFileNodeId, DFileType
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t,
                                                          // uint64_t

#if D_FILESYS_ENABLE_APPLE

#include "./file_tree_bsd.hpp"  // fallback on Darwin

#include <fcntl.h>   // open, O_RDONLY, O_DIRECTORY
#include <unistd.h>  // close
#include <cstring>   // std::memset, std::strlen
#include <string>    // std::string


// D_FS_HAVE_GETATTRLISTBULK
//   constant: 1 where the target has getattrlistbulk, macOS from 10.10, else 0.
#if defined(__APPLE__)
    // apple
    #include <sys/attr.h>   // getattrlistbulk, attrlist, ATTR_CMN_NAME
    #include <sys/vnode.h>  // VDIR, VREG
    #include <unistd.h>     // close
    #if defined(__MAC_OS_X_VERSION_MIN_REQUIRED) && \
        (__MAC_OS_X_VERSION_MIN_REQUIRED >= 101000)
        #define D_FS_HAVE_GETATTRLISTBULK 1
    #else
        #define D_FS_HAVE_GETATTRLISTBULK 0
    #endif
#else
    #define D_FS_HAVE_GETATTRLISTBULK 0
#endif

NS_DJINTERP


//==============================================================================
// 1.  DAppleScanner
//==============================================================================

// DAppleScanner
//   policy: Darwin directory walk. Prefers getattrlistbulk batch enumeration;
// falls back to the BSD d_type path otherwise.
struct DAppleScanner
{
#if D_FS_HAVE_GETATTRLISTBULK

    // packed attribute layout requested from getattrlistbulk.
    // Order matches the attrgroup bit order, which is how the API packs the
    // per-entry record.
    struct attr_buf_entry
    {
        re_std::uint32_t length;       // total record length
        attribute_set_t returned;   // which attrs are present
        // followed by, in order:
        //   attrreference_t name_ref (ATTR_CMN_NAME)
        //   fsobj_type_t obj_type (ATTR_CMN_OBJTYPE)
        //   off_t data_size (ATTR_FILE_DATALENGTH)
    };

    // map_objtype
    static
    DFileType map_objtype(
        fsobj_type_t _t
    )
    {
        switch (_t)
        {
            case VDIR:  return file_type_directory;
            case VREG:  return file_type_regular;
            case VLNK:  return file_type_symlink;
            default:    return file_type_other;
        }
    }

    // scan_bulk
    //   getattrlistbulk-based enumeration.
    template<typename Ctx>
    static
    void scan_bulk(
        Ctx&               _ctx,
        const std::string& _dir_path,
        DFileNodeId        _parent
    )
    {
        int dfd = ::open(_dir_path.c_str(),
                         O_RDONLY | O_DIRECTORY);

        if (dfd < 0)
        {
            return;
        }

        struct attrlist al;
        std::memset(&al,
                    0,
                    sizeof(al));
        al.bitmapcount = ATTR_BIT_MAP_COUNT;
        al.commonattr  = ATTR_CMN_RETURNED_ATTRS |
                         ATTR_CMN_NAME |
                         ATTR_CMN_OBJTYPE;
        al.fileattr    = ATTR_FILE_DATALENGTH;

        // 64 KiB batch buffer.
        char buf[64 * 1024];

        for (;;)
        {
            int count = ::getattrlistbulk(dfd,
                                          &al,
                                          buf,
                                          sizeof(buf),
                                          0);

            if (count <= 0)
            {
                break;  // 0 = done, <0 = error
            }

            char* cursor = buf;

            for (int i = 0; i < count; ++i)
            {
                char*            field = cursor;
                re_std::uint32_t reclen =
                    *reinterpret_cast<re_std::uint32_t*>(field);
                field += sizeof(re_std::uint32_t);

                attribute_set_t returned =
                    *reinterpret_cast<attribute_set_t*>(field);
                field += sizeof(attribute_set_t);

                const char* name = nullptr;
                DFileType   type = file_type_other;
                re_std::uint64_t sz = 0;

                if (returned.commonattr & ATTR_CMN_NAME)
                {
                    attrreference_t* nr =
                        reinterpret_cast<attrreference_t*>(field);
                    name = reinterpret_cast<const char*>(field)
                           + nr->attr_dataoffset;
                    field += sizeof(attrreference_t);
                }

                if (returned.commonattr & ATTR_CMN_OBJTYPE)
                {
                    fsobj_type_t* ot = reinterpret_cast<fsobj_type_t*>(field);
                    type = map_objtype(*ot);
                    field += sizeof(fsobj_type_t);
                }

                if (returned.fileattr & ATTR_FILE_DATALENGTH)
                {
                    off_t* dl = reinterpret_cast<off_t*>(field);
                    sz = static_cast<re_std::uint64_t>(*dl);
                    field += sizeof(off_t);
                }

                if ( (name != nullptr) &&
                     (!DPosixScanner::is_dot_entry(name)) )
                {
                    std::size_t nlen = std::strlen(name);

                    DFileNodeId id = _ctx.intern_child(_parent,
                                                       name,
                                                       nlen,
                                                       type,
                                                       sz);

                    if (type == file_type_directory)
                    {
                        _ctx.recurse(_dir_path + "/" + std::string(name,
                                                                   nlen),
                                     id);
                    }
                }

                cursor += reclen;
            }
        }

        ::close(dfd);

        return;
    }

#endif  // D_FS_HAVE_GETATTRLISTBULK

    // scan
    template<typename Ctx>
    static
    void scan(
        Ctx&               _ctx,
        const std::string& _dir_path,
        DFileNodeId        _parent
    )
    {
#if D_FS_HAVE_GETATTRLISTBULK
        scan_bulk(_ctx,
                  _dir_path,
                  _parent);
#else
        DBsdScanner::scan(_ctx,
                          _dir_path,
                          _parent);
#endif

        return;
    }
};

NS_END  // djinterp

#else  // !D_FILESYS_ENABLE_APPLE

// Apple/macOS backend not enabled for this build. Without it this header
// declares nothing, rather than stopping the build: a disabled backend is
// absent, and naming its scanner fails at the point of use (see os_scanner in
// file_tree.hpp). Set D_CFG_FILESYS_ALLOW_APPLE (or
// D_CFG_FILESYS_ALLOW_APPLE_FAMILY, or D_CFG_FILESYS_ALLOW_POSIX_FAMILY, or
// D_CFG_FILESYS_ALLOW_FOREIGN) to 1 before including file_tree.hpp.

#endif  // D_FILESYS_ENABLE_APPLE

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TREE_FILE_TREE_APPLE_HPP
