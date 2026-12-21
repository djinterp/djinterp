/*******************************************************************************
* djinterp [filesys]                                               file_temp.hpp
*
* Temporary-file support (roadmap Phase 8).
*   The atomic, safe part of temp handling - creating an anonymous scratch
* file - is a METHOD on DFile (DFile::open_temp), because a temp file IS a file
* and wants DFile's RAII. What remains here is the one query that returns a path
* rather than a handle: where the system keeps its temporary files.
*   WHY NOT A NAME GENERATOR. file_temp.h offers d_file_temp_name, and
* deliberately labels it racy: a name handed back is not a file, and between
* generating it and opening it another process can win the name. This header
* does not surface that - the safe pattern is DFile::open_temp (choose the name
* and open it as one atomic step, with no name ever exposed), and
* temp_directory_path only tells you the DIRECTORY, for when you must place a
* named artifact there yourself and accept the responsibility that comes with
* a name.
*
* HOW TO USE
* ----------
*   Include it, or dfile.hpp. DFile::open_temp makes an anonymous scratch file
* safely; temp_directory_path only names the directory, for a file that must
* have a name.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. cfg_file_temp.h's knobs shape the calls
* it makes.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/filesys/file_temp.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.18
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TEMPORARY FILES
    ---------------
    1.  Location
*/

#ifndef DJINTERP_FILESYS_FILE_TEMP_HPP
#define DJINTERP_FILESYS_FILE_TEMP_HPP 1

// std
#include <cerrno>   // ENOMEM
#include <cstddef>  // std::size_t
// djinterp
#include "file_path.hpp"                // DPath
#include "file_common.hpp"              // DError, the D_* kit
#include "../../c/filesys/file_temp.h"  // d_dir_temp


NS_DJINTERP


//==============================================================================
// 1.  TEMPORARY FILES
//==============================================================================

// 1.1    Location
//------------------------------------------------------------------------------
/**
 * @brief Reports the directory the system uses for temporary files, honouring
 *        TMPDIR and the platform's rules as c/filesys decides them.
 *
 * @note Rare to fail, but a caller that must write there should check rather
 *       than assume "/tmp".
 *
 * @param[out] _ec  cleared on success; set when the location cannot be
 *                  determined.
 * @return the directory, or an invalid path on failure.
 */
inline
DPath
temp_directory_path(
    DError& _ec
)
{
    internal::DPathScratch scratch;

    // D_FILE_PATH_MAX and a terminator: on the stack where that is small, on
    // the heap where a long-path build makes it 32 KiB
    if (!scratch.grow((std::size_t)D_FILE_PATH_MAX + 1))
    {
        _ec.assign(ENOMEM);

        return DPath(static_cast<const char*>(0));
    }

    // c/filesys decides where the directory is, and reports through errno;
    // the answer then is an invalid path, not an empty one, which would name
    // the working directory to anything joined onto it
    if (!d_dir_temp(scratch.data(),
                    scratch.size()))
    {
        _ec = DError::from_errno();

        return DPath(static_cast<const char*>(0));
    }

    _ec.clear();

    return DPath(scratch.data());
}

NS_END  // djinterp


#endif  // DJINTERP_FILESYS_FILE_TEMP_HPP
