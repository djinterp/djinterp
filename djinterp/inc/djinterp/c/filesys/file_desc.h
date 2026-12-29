/*******************************************************************************
* djinterp [filesys]                                                 file_desc.h
*
* Descriptor lifecycle - getting one, copying one, giving one back - and
* whether one is a terminal.
*   This module owns descriptors, not the bytes that move through them; those
* are file_io. So a program handed a descriptor by its parent, which only ever
* reads it, links file_io and never this.
*   Every descriptor here is close-on-exec by default (D_CFG_FILE_DESC_CLOEXEC)
* - on Windows, not inherited by a child process - including the one
* d_file_dup_fd returns, which POSIX and the Windows CRT would otherwise hand
* back with that silently undone.
*
* HOW TO USE
* ----------
*   Include it, or dfile.h, to get, copy and give back descriptors: d_file_open,
* d_file_dup_fd, d_file_dup2_fd, d_file_close_fd; d_file_is_terminal asks what
* one is, and d_file_terminal_columns how wide a terminal is. Bytes through a
* descriptor are file_io.h's.
*
* OPTIONS
* -------
*   The flags d_file_open takes (O_RDONLY, O_WRONLY or O_RDWR, with O_CREAT and
* the rest) and the creation mode that follows O_CREAT.
*
* CONFIGURATION
* -------------
*   cfg_file_desc.h: close-on-exec (D_CFG_FILE_DESC_CLOEXEC and
* D_CFG_FILE_DESC_DUP_CLOEXEC), binary mode on Windows (D_CFG_FILE_DESC_BINARY)
* and the default creation mode (D_CFG_FILE_DESC_CREATE_MODE).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/filesys/file_desc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.15
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DESCRIPTORS
    -----------
    1.  Acquisition
    2.  Duplication
    3.  Release
    4.  Terminals
*/

#ifndef DJINTERP_C_FILESYS_FILE_DESC_H
#define DJINTERP_C_FILESYS_FILE_DESC_H 1

// std
#include <stdio.h>  // FILE
// djinterp
#include "../djinterp.h"                             // framework root
#include "./file_common.h"                           // foundation
#include "../../config/c/filesys/cfg_file_desc.h"    // module configuration
#include "../../config/cfg_common.h"                 // D_CFG_IS_ON
#include "../../config/c/filesys/cfg_file_common.h"  // D_CFG_FILE_HAS_*
#if ( (D_CFG_IS_ON(D_CFG_FILE_HAS_POSIX)) ||                                   \
      (D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)) )
    // platform
    #include <fcntl.h>  // O_RDONLY, O_CREAT: the flags d_file_open takes
#endif


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  DESCRIPTORS
//==============================================================================
// every function here reports failure as -1 with errno set. The ISO C backend
// has no descriptors, so on it every one of them fails with ENOSYS.

// 1.1    Acquisition
//------------------------------------------------------------------------------
/**
 * @brief Opens a file and returns a descriptor (POSIX open equivalent).
 *
 * @note    Unless the build turns it off, the descriptor is close-on-exec -
 *          on Windows, its handle is not inherited by a child process - and
 *          on Windows it is binary unless `_flags` names a text mode.
 * @note    With D_CFG_FILE_WIDE_PATHS, `_path` is UTF-8 on Windows as
 *          everywhere, and one that is not fails with EILSEQ.
 * @note    With O_WRONLY and O_APPEND the system puts each write at the end
 *          of the file, in one operation with the move there, on Windows as
 *          on POSIX, and others can rename or remove the file meanwhile. A
 *          Windows descriptor opened so does nothing else: truncating or
 *          locking the file through it fails with EACCES, and the CRT's umask
 *          does not apply to a file it creates. One opened O_RDWR | O_APPEND
 *          there can do both, but moves to the end and then writes, so
 *          processes that share a file that way take its lock first.
 * @warning Pass the creation mode whenever `_flags` contains O_CREAT, or
 *          Linux's O_TMPFILE. A mode of 0 is taken for a forgotten argument
 *          and replaced with D_CFG_FILE_DESC_CREATE_MODE.
 *
 * @param[in] _path   the path to open.
 * @param[in] _flags  O_RDONLY, O_WRONLY or O_RDWR, optionally OR'd with
 *                    O_CREAT, O_TRUNC, O_APPEND, O_EXCL and the like.
 * @param[in] ...     the creation mode, as an int; read only when `_flags`
 *                    contains O_CREAT or O_TMPFILE.
 * @return a descriptor, or -1 on failure with errno set.
 * @post The caller owns the descriptor and releases it with d_file_close_fd.
 */
int
d_file_open(
    const char* _path,
    int         _flags,
    ...
);

/**
 * @brief Returns the descriptor a stream is built on.
 *
 * @warning The descriptor is borrowed: the stream still owns it, closing it
 *          out from under the stream is undefined, and it dies with the
 *          stream. Duplicate it with d_file_dup_fd to keep one.
 *
 * @param[in] _stream  an open stream.
 * @return the descriptor, or -1 on failure with errno set: EBADF for a stream
 *         with no descriptor, on Windows as elsewhere.
 */
int
d_file_descriptor_stream(
    FILE* _stream
);

// 1.2    Duplication
//------------------------------------------------------------------------------
/**
 * @brief Duplicates a descriptor onto the lowest free number.
 *
 * @note The copy shares the original's file offset and status flags. It is
 *       close-on-exec when D_CFG_FILE_DESC_DUP_CLOEXEC is set, where plain
 *       dup would clear the flag - on Windows, not inherited by a child,
 *       unless it is a console's, which Windows before 8 cannot change.
 *
 * @param[in] _fd  an open descriptor.
 * @return the new descriptor, or -1 on failure with errno set.
 * @post The caller owns the new descriptor and releases it with
 *       d_file_close_fd.
 */
int
d_file_dup_fd(
    int _fd
);

/**
 * @brief Duplicates a descriptor onto a chosen number, closing whatever was
 *        open there.
 *
 * @note Deliberately not close-on-exec: installing a descriptor on 0, 1 or 2
 *       for a child to inherit is the usual reason to call this. Duplicating
 *       a valid descriptor onto itself is a no-op, not an error.
 *
 * @param[in] _fd   an open descriptor.
 * @param[in] _fd2  the descriptor number to install it onto.
 * @return `_fd2`, or -1 on failure with errno set.
 */
int
d_file_dup2_fd(
    int _fd,
    int _fd2
);

// 1.3    Release
//------------------------------------------------------------------------------
/**
 * @brief Closes a descriptor.
 *
 * @note An interrupted close is not retried: on Linux the descriptor is
 *       already gone, and a retry could close one another thread just opened
 *       onto the same number.
 *
 * @param[in] _fd  the descriptor to close.
 * @return 0, or -1 on failure with errno set.
 * @post `_fd` is released whatever the result, and must not be used again.
 */
int
d_file_close_fd(
    int _fd
);

// 1.4    Terminals
//------------------------------------------------------------------------------
/**
 * @brief Says whether a descriptor is a terminal (POSIX isatty equivalent).
 *
 * @note On Windows a terminal is a console. The NUL device and a serial
 *       port, which the CRT's _isatty calls character devices, are not, and
 *       neither is a pipe, mintty's included.
 *
 * @param[in] _fd  an open descriptor.
 * @return 1 when it is a terminal, 0 when it is not, or -1 on failure with
 *         errno set: EBADF for a descriptor that is not open.
 */
int
d_file_is_terminal(
    int _fd
);

/**
 * @brief The width of the terminal a descriptor is, else the COLUMNS
 *        variable's.
 *
 * @note It measures the terminal (a console's window, on Windows; TIOCGWINSZ
 *       on POSIX), then reads COLUMNS, which a shell sets for its children
 *       and a pipe's reader often has. Neither answer is a failure: errno is
 *       left as it was.
 *
 * @param[in] _fd  the descriptor; 1 for standard output. A negative one, or
 *                 one on the ISO C backend, is not measured.
 * @return the terminal's width in columns where it is a terminal that says;
 *         else COLUMNS's value where it is a whole decimal number from 1 to
 *         10000; else 0.
 */
size_t
d_file_terminal_columns(
    int _fd
);

/**
 * @brief Says whether a stream is a terminal.
 *
 * @param[in] _stream  an open stream.
 * @return as d_file_is_terminal() for the stream's descriptor; -1 with EINVAL
 *         for a NULL stream, and with EBADF for a stream with no descriptor.
 */
int
d_file_is_terminal_stream(
    FILE* _stream
);

D_EXTERN_C_END


#endif  // DJINTERP_C_FILESYS_FILE_DESC_H
