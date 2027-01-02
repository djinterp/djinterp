/*******************************************************************************
* djinterp [filesys]                                                 file_open.h
*
* Opening, reopening and closing FILE* streams.
*   Every path this subframework opens as a stream goes through here, so the
* decisions that have to be made uniformly - how a mode string is
* interpreted, whether a stream is inherited across exec, what other
* processes may do to the file meanwhile - are made once and inherited by
* file_io and anything else that needs a stream.
*   This module owns streams only. Raw descriptors are file_desc.h.
*
* HOW TO USE
* ----------
*   Include it, or dfile.h. d_file_open_stream and d_file_reopen_stream open a
* FILE*, d_file_open_stream_fd wraps a descriptor in one, and
* d_file_close_stream closes it.
*
* OPTIONS
* -------
*   The mode string each open takes ("r", "w", "a", with "+" and "b" as fopen
* reads them).
*
* CONFIGURATION
* -------------
*   cfg_file_open.h: binary mode by default, close-on-exec, the buffering mode
* and size (D_CFG_FILE_OPEN_BUFFER_*) and Windows' sharing mode
* (D_CFG_FILE_OPEN_SHARE).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/filesys/file_open.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.15
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STREAMS
    -------
    1.  Stream opening
    2.  Stream closing
*/

#ifndef DJINTERP_C_FILESYS_FILE_OPEN_H
#define DJINTERP_C_FILESYS_FILE_OPEN_H 1

// std
#include <stdio.h>  // FILE
// djinterp
#include "../djinterp.h"                           // framework root
#include "./file_common.h"                         // foundation
#include "../../config/c/filesys/cfg_file_open.h"  // module configuration


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  STREAMS
//==============================================================================
// each open applies the build's policy to the mode: a 'b' when
// D_CFG_FILE_OPEN_BINARY_DEFAULT is set and the caller named neither 'b' nor
// 't' - nor an encoding (",ccs=UTF-8"), which only a text stream may have -
// and the platform's close-on-exec flag when D_CFG_FILE_OPEN_CLOEXEC is set,
// both placed before any encoding. An explicit choice in the caller's mode is
// never overruled. With D_CFG_FILE_WIDE_PATHS a path is UTF-8 on Windows as
// everywhere, and one that is not fails with EILSEQ (cfg_file_common.h,
// 1.5.4).

// 1.1    Stream opening
//------------------------------------------------------------------------------
/**
 * @brief Opens a file as a stream (portable fopen).
 *
 * @param[in] _filename  the path to open.
 * @param[in] _mode      an fopen mode ("r", "w", "a", ...), optionally with
 *                       'b' and '+'.
 * @return the stream, or `NULL` on failure with errno set.
 * @post The caller owns the stream and closes it with d_file_close_stream.
 */
FILE*
d_file_open_stream(
    const char* _filename,
    const char* _mode
);

/**
 * @brief Opens a file as a stream, reporting through the return value (C11
 *        Annex K fopen_s equivalent).
 *
 * @param[out] _stream    receives the stream; cleared to `NULL` before
 *                        anything else can fail, so a caller that ignores the
 *                        result never holds an indeterminate pointer.
 * @param[in]  _filename  the path to open.
 * @param[in]  _mode      an fopen mode.
 * @return 0, or a non-zero error code: EINVAL for a bad argument, otherwise
 *         the platform's errno.
 */
int
d_file_open_stream_s(
    FILE**      _stream,
    const char* _filename,
    const char* _mode
);

/**
 * @brief Reopens an existing stream on a new file or in a new mode (portable
 *        freopen).
 *
 * @warning Per the C contract, a failed reopen closes `_stream` regardless;
 *          the caller must not use it again.
 * @note Without a file, only what the platform can change in place changes.
 *       On Windows that is the translation alone: the stream is made binary
 *       when the mode names 'b' - the build's default included - and text
 *       otherwise.
 *
 * @param[in]     _filename  the path to open, or `NULL` to change the mode of
 *                           `_stream` in place.
 * @param[in]     _mode      the new mode.
 * @param[in,out] _stream    the stream to reopen.
 * @return the reopened stream, or `NULL` on failure.
 */
FILE*
d_file_reopen_stream(
    const char* _filename,
    const char* _mode,
    FILE*       _stream
);

/**
 * @brief Reopens an existing stream, reporting through the return value (C11
 *        Annex K freopen_s equivalent).
 *
 * @warning As with d_file_reopen_stream, a failed reopen closes `_stream`.
 *
 * @param[out]    _newstream  receives the reopened stream, or `NULL`.
 * @param[in]     _filename   the path to open, or `NULL` to change the mode
 *                            of `_stream` in place.
 * @param[in]     _mode       the new mode.
 * @param[in,out] _stream     the stream to reopen.
 * @return 0, or a non-zero error code: EINVAL for a bad argument, otherwise
 *         the platform's errno.
 */
int
d_file_reopen_stream_s(
    FILE**      _newstream,
    const char* _filename,
    const char* _mode,
    FILE*       _stream
);

/**
 * @brief Associates a stream with an already open descriptor (POSIX fdopen
 *        equivalent).
 *
 * @warning The descriptor is adopted, not duplicated: closing the stream
 *          closes `_fd`, and closing `_fd` out from under the stream is
 *          undefined.
 * @note The mode gets the build's binary default, and on Windows its 'b' or
 *       't' is applied to the descriptor, which the CRT would otherwise
 *       leave as it was. Close-on-exec is the descriptor's own.
 *
 * @param[in] _fd    an open descriptor.
 * @param[in] _mode  a mode compatible with how `_fd` was opened.
 * @return the stream, or `NULL` on failure with errno set; ENOSYS on the ISO
 *         C backend, which has no descriptors.
 * @post The stream owns `_fd`.
 */
FILE*
d_file_open_stream_fd(
    int         _fd,
    const char* _mode
);

// 1.2    Stream closing
//------------------------------------------------------------------------------
/**
 * @brief Closes a stream opened by this module.
 *
 * @warning A buffered write that could not be flushed is reported here and
 *          nowhere else; a caller that ignores the result can lose data it
 *          believes it wrote.
 *
 * @param[in] _stream  the stream to close.
 * @return 0, or EOF on failure with errno set.
 * @post `_stream` is closed whatever the result, and must not be used again.
 */
int
d_file_close_stream(
    FILE* _stream
);

D_EXTERN_C_END


#endif  // DJINTERP_C_FILESYS_FILE_OPEN_H
