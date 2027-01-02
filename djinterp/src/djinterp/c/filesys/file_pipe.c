/*******************************************************************************
* djinterp [filesys]                                                 file_pipe.c
*
* Implementation of the process pipes declared in file_pipe.h.
*   popen and pclose on POSIX, with the parent's end of the pipe kept from
* the children started after it; _popen and _pclose on Windows, where the mode
* gains a 'b' when the build asks for binary pipes and the caller has not
* chosen. One helper per platform. The whole file compiles to nothing when
* this build has no pipes.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/filesys/file_pipe.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.15
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../inc/djinterp/c/filesys/file_pipe.h"  // corresponding header
// std
#include <errno.h>   // errno, EINVAL
#include <stdio.h>   // FILE, popen, pclose, fileno
#include <string.h>  // memcpy, strchr, strlen
// djinterp
#include "../../../../inc/djinterp/c/filesys/file_common.h"  // D_INTERNAL_FILE_*
#include "../../../../inc/djinterp/c/dio.h"  // D_INTERNAL_IO_FAULTED
#include "../../../../inc/djinterp/config/c/filesys/cfg_file_pipe.h"  // D_INTERNAL_FILE_PIPE_*
#include "../../../../inc/djinterp/config/cfg_common.h"      // D_CFG_IS_ON
#include "../../../../inc/djinterp/config/c/filesys/cfg_file_common.h"  // D_CFG_FILE_HAS_*
#if D_CFG_IS_ON(D_CFG_FILE_HAS_POSIX)
    // posix
    #include <fcntl.h>     // fcntl, F_GETFD, F_SETFD, FD_CLOEXEC
    #include <sys/wait.h>  // the status tests: WIFEXITED, WEXITSTATUS,
                           // WIFSIGNALED, WTERMSIG
#endif  // D_CFG_FILE_HAS_POSIX

#if (D_INTERNAL_FILE_HAS_PIPES == 1)


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// D_INTERNAL_PIPE_POPEN
//   constant: the platform's popen - _popen on Windows, and _wpopen with the
// command converted where the build hands Windows UTF-16
// (d_internal_pipe_wpopen).
// D_INTERNAL_PIPE_PCLOSE
//   constant: the platform's pclose - _pclose on Windows.
#if (D_INTERNAL_FILE_WIDE == 1)
    #define D_INTERNAL_PIPE_POPEN  d_internal_pipe_wpopen
    #define D_INTERNAL_PIPE_PCLOSE _pclose
#elif D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)
    #define D_INTERNAL_PIPE_POPEN  _popen
    #define D_INTERNAL_PIPE_PCLOSE _pclose
#else
    #define D_INTERNAL_PIPE_POPEN  popen
    #define D_INTERNAL_PIPE_PCLOSE pclose
#endif  // D_CFG_FILE_HAS_WIN32

#if (D_INTERNAL_FILE_WIDE == 1)

/**
 * @brief _wpopen, given the command and the mode as UTF-16. A command is
 *        text, not a path: it is converted whole, onto the heap, and takes
 *        no path's limit or prefix.
 *
 * @param[in] _command  the command line, in UTF-8.
 * @param[in] _mode     the mode, in the letters _popen takes.
 * @return the stream, or `NULL` with errno set: EILSEQ for a command that is
 *         not UTF-8, EINVAL for a mode past seven letters, ENOMEM, or the
 *         CRT's reason.
 */
static
FILE*
d_internal_pipe_wpopen(
    const char* _command,
    const char* _mode
)
{
    wchar_t mode[8]  = {0};
    size_t  letters  = 0;

    // a mode's letters are ASCII, each its own UTF-16 unit
    while ( (_mode[letters] != '\0') &&
            (letters < (sizeof(mode) / sizeof(mode[0])) - 1) )
    {
        mode[letters] = (wchar_t)(unsigned char)_mode[letters];
        letters++;
    }

    // a mode longer than any _popen takes
    if (_mode[letters] != '\0')
    {
        D_INTERNAL_FILE_SET_ERR(EINVAL);

        return NULL;
    }

    size_t units = 0;

    // a command that is not WTF-8 has no UTF-16 form: measured first, the
    // way every path is converted (d_internal_file_to_native_text)
    if (d_internal_file_wtf8_to_utf16(_command,
                                      D_INTERNAL_FILE_TERMINATED,
                                      NULL,
                                      0,
                                      &units) != 0)
    {
        D_INTERNAL_FILE_SET_ERR(EILSEQ);

        return NULL;
    }

    wchar_t* const command =
        (wchar_t*)d_internal_file_alloc((units + 1) * sizeof(*command));

    // d_internal_file_alloc has reported the failure
    if (!command)
    {
        return NULL;
    }

    (void)d_internal_file_wtf8_to_utf16(_command,
                                        D_INTERNAL_FILE_TERMINATED,
                                        command,
                                        units + 1,
                                        NULL);

    FILE* const stream = _wpopen(command,
                                 mode);
    const int   saved  = errno;

    d_internal_file_free(command);
    errno = saved;

    return stream;
}

#endif  // D_INTERNAL_FILE_WIDE == 1

#if (D_INTERNAL_FILE_PIPE_MODE_CHAR != 0)

// D_INTERNAL_PIPE_MODE_MAX
//   constant: room for any mode the platforms accept - "r" or "w", the
// letters after it, the one this build adds - and the terminator.
#define D_INTERNAL_PIPE_MODE_MAX 8

/**
 * @brief Copies the caller's mode with this build's letter appended, unless the
 *        caller has chosen already.
 *
 * @param[in]  _mode  the caller's mode string; must not be `NULL`.
 * @param[out] _buf   receives the mode, NUL-terminated; of
 *                    `D_INTERNAL_PIPE_MODE_MAX` bytes.
 * @return 1 on success, or 0 for a mode too long to be one, with `errno`
 *         `EINVAL`.
 *
 * The caller's mode in _buf, with this build's letter appended unless the
 * caller has made that choice already: 'b', for binary pipes on Windows, stands
 * aside for a 'b' or a 't'; 'e', glibc's close-on-exec, for an 'e'. An explicit
 * choice is never overruled, as in file_open. A mode too long to be one is
 * malformed.
 */
static
int
d_internal_pipe_mode(
    const char* _mode,
    char*       _buf
)
{
    const char   letter = (char)D_INTERNAL_FILE_PIPE_MODE_CHAR;
    const size_t length = strlen(_mode);
    const int    chosen = ( (strchr(_mode,
                                    letter) != NULL) ||
                            ( (letter == 'b') &&
                              (strchr(_mode,
                                      't') != NULL) ) );

    // the mode, the letter and the terminator must fit
    if ((length + 2) > D_INTERNAL_PIPE_MODE_MAX)
    {
        D_INTERNAL_FILE_FAIL(EINVAL,
                             "d_pipe_open",
                             NULL,
                             "mode string is malformed",
                             0);
    }

    memcpy(_buf,
           _mode,
           length);
    _buf[length]     = chosen ? '\0' : letter;
    _buf[length + 1] = '\0';

    return 1;
}

/**
 * @brief Starts a command with the platform's popen, with the mode this build
 *        wants.
 *
 * @param[in] _command  the command line, NUL-terminated; must not be `NULL`.
 * @param[in] _mode     the caller's mode string; must not be `NULL`.
 * @return the stream, or `NULL` with `errno` set.
 *
 * The platform's popen, given the mode with this build's letter
 * (d_internal_pipe_mode): on glibc that is 'e', which makes the parent's end
 * close-on-exec atomically.
 */
static
FILE*
d_internal_pipe_raw(
    const char* _command,
    const char* _mode
)
{
    char mode[D_INTERNAL_PIPE_MODE_MAX] = {0};

    // d_internal_pipe_mode has already reported a malformed mode
    if (!d_internal_pipe_mode(_mode,
                              mode))
    {
        return NULL;
    }

    return D_INTERNAL_PIPE_POPEN(_command,
                                 mode);
}

#elif (D_INTERNAL_FILE_PIPE_CLOEXEC == 1)

/**
 * @brief Starts a command with the platform's popen, with the mode this build
 *        wants.
 *
 * @param[in] _command  the command line, NUL-terminated; must not be `NULL`.
 * @param[in] _mode     the caller's mode string; must not be `NULL`.
 * @return the stream, or `NULL` with `errno` set.
 *
 * popen, then close-on-exec for the parent's end, which this platform's popen
 * takes no letter for. Without it every child started later inherits the pipe,
 * and a "w" pipe's command, waiting for an end of input that the other child's
 * copy keeps from coming, outlives the close. The child popen started already
 * has its own end and is unaffected. A refusal is reported, not fatal: the pipe
 * works.
 */
static
FILE*
d_internal_pipe_raw(
    const char* _command,
    const char* _mode
)
{
    FILE* const stream = popen(_command,
                               _mode);
    const int   fd     = (stream != NULL) ? fileno(stream) : -1;
    const int   flags  = (fd >= 0) ? fcntl(fd,
                                           F_GETFD)
                                   : -1;

    // kept from later children, or said that it is not
    if ( (stream != NULL) &&
         ( (flags < 0) ||
           (fcntl(fd,
                  F_SETFD,
                  flags | FD_CLOEXEC) != 0) ) )
    {
        D_INTERNAL_FILE_NOTIFY(D_FILE_NOTIFY_WARN,
                               errno,
                               "d_pipe_open",
                               NULL,
                               "the pipe could not be made close-on-exec; "
                               "children started later inherit it");
    }

    return stream;
}

#else

/**
 * @brief Starts a command with the platform's popen, with the mode this build
 *        wants.
 *
 * @param[in] _command  the command line, NUL-terminated; must not be `NULL`.
 * @param[in] _mode     the caller's mode string; must not be `NULL`.
 * @return the stream, or `NULL` with `errno` set.
 *
 * The platform's popen as it is: on Windows the CRT keeps the parent's end from
 * the child itself, and this build adds no letter to the mode.
 */
static
FILE*
d_internal_pipe_raw(
    const char* _command,
    const char* _mode
)
{
    return D_INTERNAL_PIPE_POPEN(_command,
                                 _mode);
}

#endif  // D_INTERNAL_FILE_PIPE_MODE_CHAR, D_INTERNAL_FILE_PIPE_CLOEXEC


//==============================================================================
// 1.  PIPES
//==============================================================================

/*
d_pipe_open
  The command goes through the system shell, with everything the declaration
warns of. The child inherits every descriptor that is not close-on-exec, which
is why D_CFG_FILE_CLOEXEC_DEFAULT is on: inheritance becomes something asked
for rather than something that happens - and the pipe's own end, which popen
leaves inheritable, is kept back too (d_internal_pipe_raw).
*/
FILE*
d_pipe_open(
    const char* _command,
    const char* _mode
)
{
    // parameter validation
    D_INTERNAL_FILE_REQUIRE(_command != NULL,
                            EINVAL,
                            "d_pipe_open",
                            NULL,
                            "command is NULL",
                            NULL);
    D_INTERNAL_FILE_REQUIRE(_mode != NULL,
                            EINVAL,
                            "d_pipe_open",
                            NULL,
                            "mode is NULL",
                            NULL);
    D_INTERNAL_FILE_REQUIRE(( (_mode[0] == 'r') ||
                              (_mode[0] == 'w') ),
                            EINVAL,
                            "d_pipe_open",
                            NULL,
                            "mode must begin with 'r' or 'w'",
                            NULL);

    D_INTERNAL_IO_FAULT_SCOPE;

    // a test's fault point, by the command it runs (file_common.h, 6.2.7)
    D_INTERNAL_FILE_FAULT(D_IO_OP_PIPE,
                          _command,
                          NULL,
                          -1,
                          NULL,
                          "d_pipe_open",
                          NULL);

    D_INTERNAL_FILE_NOTIFY(D_FILE_NOTIFY_TRACE,
                           0,
                           "d_pipe_open",
                           NULL,
                           "running a command through the system shell");

    FILE* const result = d_internal_pipe_raw(_command,
                                             _mode);

    // report the failure; errno is the platform's
    if (!result)
    {
        D_INTERNAL_FILE_NOTIFY(D_FILE_NOTIFY_ERROR,
                               errno,
                               "d_pipe_open",
                               NULL,
                               "popen failed");

        return NULL;
    }

    // a fault hook follows the stream by its command
    D_INTERNAL_IO_OPENED(_command,
                         -1,
                         result);

    return result;
}

/*
d_pipe_close
  The platform's status is passed through untouched. Smoothing a POSIX wait
status into an exit code here would discard the signal information it
carries; d_pipe_exit_code does that decoding for the callers who want it.
*/
int
d_pipe_close(
    FILE* _stream
)
{
    // parameter validation
    D_INTERNAL_FILE_REQUIRE(_stream != NULL,
                            EINVAL,
                            "d_pipe_close",
                            NULL,
                            "stream is NULL",
                            -1);

    D_INTERNAL_IO_FAULT_SCOPE;

    // a test's fault point: asked first, but the pipe is closed, and its
    // command waited for, all the same (file_common.h, 6.2.6)
    const int fault = D_INTERNAL_IO_FAULTED(D_IO_OP_PIPE,
                                            NULL,
                                            NULL,
                                            -1,
                                            _stream,
                                            NULL);

    D_INTERNAL_IO_CLOSED(-1,
                         _stream);

    const int result = D_INTERNAL_PIPE_PCLOSE(_stream);

    // closed, and failed at the fault point
    if (result != -1)
    {
        D_INTERNAL_FILE_FAULT_FAIL(fault,
                                   "d_pipe_close",
                                   NULL,
                                   -1);
    }

    // only -1 is OUR failure; anything else is the child's business
    if (result == -1)
    {
        D_INTERNAL_FILE_NOTIFY(D_FILE_NOTIFY_ERROR,
                               errno,
                               "d_pipe_close",
                               NULL,
                               "could not wait for the child");
    }

    return result;
}

#if D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)

/*
d_pipe_exit_code
  Windows' _pclose returns the command's exit code itself, so the decode is
the identity, for every value: a crash ends a process with an NTSTATUS such as
0xC0000005, negative as an int, which must not be mistaken for the -1 of a
failed wait. An exit code of 0xFFFFFFFF is that -1 as well, and nothing can
tell those two apart.
*/
int
d_pipe_exit_code(
    int _status
)
{
    return _status;
}

#else

/*
d_pipe_exit_code
  The shell's vocabulary: N for a normal exit, 128+N for death by signal N.
That convention folds `exit 143` and SIGTERM onto one value; the trade is made
here rather than in each caller, so that every caller makes the same one. A
status that is neither a normal exit nor a signal comes back unchanged rather
than mapped onto a plausible-looking number.
*/
int
d_pipe_exit_code(
    int _status
)
{
    // a negative status reports a failed wait, not an exit code
    if (_status < 0)
    {
        return -1;
    }

    // a normal exit reports its own code
    if (WIFEXITED(_status))
    {
        return WEXITSTATUS(_status);
    }

    // death by signal N reports 128 + N, as the shell does
    if (WIFSIGNALED(_status))
    {
        return 128 + WTERMSIG(_status);
    }

    return _status;
}

#endif  // D_CFG_FILE_HAS_WIN32


#endif  // D_INTERNAL_FILE_HAS_PIPES
