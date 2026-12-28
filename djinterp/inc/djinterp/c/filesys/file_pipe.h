/*******************************************************************************
* djinterp [filesys]                                                 file_pipe.h
*
* Process pipes.
*   d_pipe_open runs its argument through a SHELL - /bin/sh -c on POSIX,
* cmd.exe /c on Windows. That means every shell metacharacter in the string is
* interpreted, so building the command from anything a user influenced is a
* command-injection vulnerability. No configuration here prevents that; the
* only fix is not to call it. Use posix_spawn / CreateProcess with an argument
* vector when the command is not a literal.
*   The whole API is compiled out when D_INTERNAL_FILE_HAS_PIPES is 0 - guard
* with D_FILE_PIPE_IS_AVAILABLE.
*
* HOW TO USE
* ----------
*   Include it, or dfile.h, and guard each use with D_FILE_PIPE_IS_AVAILABLE.
* d_pipe_open runs a command through the shell, d_pipe_close waits for it and
* d_pipe_exit_code reads what it returned; never hand it untrusted text.
*
* OPTIONS
* -------
*   The mode d_pipe_open takes: "r" to read the child's output, "w" to write its
* input.
*
* CONFIGURATION
* -------------
*   cfg_file_pipe.h: binary mode on Windows (D_CFG_FILE_PIPE_BINARY); and
* close-on-exec, from cfg_file_common.h (D_CFG_FILE_CLOEXEC_DEFAULT).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/filesys/file_pipe.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.15
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PIPES
    -----
    1.  Process pipes
*/

#ifndef DJINTERP_C_FILESYS_FILE_PIPE_H
#define DJINTERP_C_FILESYS_FILE_PIPE_H 1

// std
#include <stdio.h>  // FILE
// djinterp
#include "../djinterp.h"                             // framework root
#include "./file_common.h"                           // foundation
#include "../../config/c/filesys/cfg_file_pipe.h"    // module configuration
#include "../../config/c/filesys/cfg_file_common.h"  // D_INTERNAL_FILE_HAS_PIPES

#if (D_INTERNAL_FILE_HAS_PIPES == 1)


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PIPES
//==============================================================================
// POSIX pclose returns a wait status, not an exit code: `exit 3` yields 768.
// d_pipe_exit_code decodes it - N for a normal exit, 128+N for death by
// signal N, -1 for a failed reap - so callers never see the raw encoding. On
// Windows _pclose already returns the code, so the call is the identity there,
// for every value: a crashed command's NTSTATUS, negative as an int, is not
// the -1 of a failed wait.
// The decode lives in this module because <sys/wait.h> is an OS header and the
// C++ layer may not read one.

// 1.1    Process pipes
//------------------------------------------------------------------------------
/**
 * @brief Runs a command through the system shell and connects a stream to
 *        its standard input or output.
 *
 * @warning The command goes through a shell, so every metacharacter is
 *          interpreted: a command built from anything a user influenced is a
 *          command-injection vulnerability, and no quoting survives both
 *          shells.
 * @note With D_CFG_FILE_CLOEXEC_DEFAULT on, the parent's end of the pipe is
 *       close-on-exec, so a child started later cannot hold it open - for a
 *       "w" pipe, keep the command from ever seeing the end of its input.
 *       Windows' CRT does this itself.
 *
 * @param[in] _command  the command line, passed to the shell.
 * @param[in] _mode     "r" to read the child's stdout, "w" to write its
 *                      stdin; on Windows a 'b' or 't' may follow, and wins
 *                      over D_CFG_FILE_PIPE_BINARY.
 * @return an open stream, or `NULL` on failure with errno set.
 * @post Close the stream with d_pipe_close - never fclose, which does not
 *       reap the child.
 */
FILE*
d_pipe_open(
    const char* _command,
    const char* _mode
);

/**
 * @brief Closes a pipe and waits for the child to finish.
 *
 * @warning The result is the child's status, not a success flag: 0 means the
 *          command ran and succeeded, other values report how it ended, and
 *          only -1 means the wait itself failed. d_pipe_exit_code decodes it.
 *
 * @param[in] _stream  a stream from d_pipe_open.
 * @return the platform's status - a wait(2) status on POSIX, the exit code
 *         on Windows - or -1 if the wait failed.
 * @post `_stream` is closed and must not be used again.
 */
int
d_pipe_close(
    FILE* _stream
);

/**
 * @brief Decodes what d_pipe_close returned into the command's exit code, in
 *        the shell's vocabulary.
 *
 * @param[in] _status  the value d_pipe_close returned.
 * @return N for a normal exit, 128 + N for death by signal N, -1 when
 *         `_status` reports a failed wait, and any other status unchanged;
 *         on Windows the exit code itself, whatever its sign.
 */
int
d_pipe_exit_code(
    int _status
);

D_EXTERN_C_END

#endif  // D_INTERNAL_FILE_HAS_PIPES


#endif  // DJINTERP_C_FILESYS_FILE_PIPE_H
