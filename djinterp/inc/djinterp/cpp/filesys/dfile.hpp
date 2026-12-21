/*******************************************************************************
* djinterp [filesys]                                                   dfile.hpp
*
* Umbrella for the C++ filesystem layer.
*   Including this one header pulls in the whole layer - the common base,
* every module, and the return surface by value - so a caller who wants "all of
* djinterp's file support" writes a single include rather than tracking the
* dependency order by hand.
*   The layer is a thin RAII / value-type skin over the C c/filesys modules.
* Nothing here makes a platform decision; every OS branch lives in c/filesys,
* and this side uses only the portable macros that layer guarantees.
* Everything public is flat in djinterp:: (never djinterp::filesys::), the
* only nesting being djinterp::internal for implementation helpers.
*   WIDTH. The layer follows the C layer's D_FILE_WIDTH: DFile's offsets,
* DFileStatus's size and time types, file_size and DSpaceInfo are 64-bit where
* it is 64 and 32-bit where it is 32 (DSpaceInfo then counting KiB), failing
* with EOVERFLOW where C does. What only asks a type - DFileKind, exists,
* is_directory, the directory walk, remove_all - has no width and exists on
* every build. Unlike the C twins, the classes that carry a width have one
* name at both widths, so they never change between language levels: where a
* level has had to narrow the width the rest of the build keeps at 64
* (D_FILE_WIDTH_IS_NARROWED, below the 64-bit floor) they are absent, and
* every translation unit of a program must agree on the width it configures,
* as on _FILE_OFFSET_BITS for struct stat.
*   Layering - each file_*.hpp derives from file_common.hpp, and from the
* modules it builds on:
*     file_common.hpp    common to all (prelude + C common + DError)
*     file_path.hpp      DPath           - lexical path value
*     file_stat.hpp      DFileStatus     - metadata + status queries
*     file_stream.hpp    DFile           - RAII FILE* handle (open/io/seek/...)
*     file_dir.hpp       DDirectory      - directory handle + range-for
*     file_ops.hpp                       - remove / rename / copy_file
*     file_link.hpp                      - symlinks
*     file_temp.hpp                      - temp_directory_path
*     file_space.hpp     DSpaceInfo      - filesystem capacity
*     file_recursive.hpp                 - walk / remove_all (on dir+stat+ops)
*     file_pipe.hpp      DProcess        - popen-model command pipe
*     file_expected.hpp                  - re_std::expected return surface
*
* HOW TO USE
* ----------
*   Include it for the whole C++ filesystem layer at once; a library includes
* the modules it uses (file_path.hpp, file_stream.hpp and the rest) instead.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The C modules' knobs (cfg_file_*.h) and
* the path's (cfg_file_path.h) shape the calls the layer makes.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/filesys/dfile.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.19
*                                                            revised: 2026.12.15
*******************************************************************************/

#ifndef DJINTERP_FILESYS_DFILE_HPP
#define DJINTERP_FILESYS_DFILE_HPP 1

// djinterp
#include "file_common.hpp"     // common base: prelude, C common, DError
#include "file_path.hpp"       // DPath
#include "file_stat.hpp"       // DFileStatus, status, symlink_status,
                               // file_size, exists, is_*
#include "file_stream.hpp"     // DFile, the RAII FILE* handle
#include "file_dir.hpp"        // DDirectory and its iterator,
                               // create_directory, remove_directory
#include "file_ops.hpp"        // remove, remove_file, rename, copy_file
#include "file_link.hpp"       // create_symlink, read_symlink, is_symlink
#include "file_temp.hpp"       // temp_directory_path
#include "file_space.hpp"      // DSpaceInfo, space
#include "file_recursive.hpp"  // walk, remove_all
#include "file_pipe.hpp"       // DProcess
#include "file_expected.hpp"   // re_std::expected overloads; inert below
                               // C++11


#endif  // DJINTERP_FILESYS_DFILE_HPP
