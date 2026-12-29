/*******************************************************************************
* djinterp [filesys]                                                 file_desc.c
*
* Implementation of the descriptor lifecycle declared in file_desc.h.
*   One policy function, d_internal_desc_flags, keeps every descriptor
* d_file_open makes from a child process - O_CLOEXEC on POSIX, the CRT's
* _O_NOINHERIT on Windows - and on Windows makes it binary, so no call site
* has to remember either; d_file_dup_fd keeps its copy from a child the same
* way. Each call is one platform call behind a per-platform helper; on Windows
* the path goes in the build's text, UTF-16 where it reads paths as UTF-8
* (file_common.h, 6.6). A file opened there only to append goes past the CRT,
* whose append is a move to the end and then a write: CreateFile gives a handle
* that may append and not write, and the system puts its writes at the end. On
* the ISO C backend there are no descriptors, and every function here is a stub
* that reports ENOSYS.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/filesys/file_desc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.15
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../inc/djinterp/c/filesys/file_desc.h"  // corresponding header
// std
#include <errno.h>   // errno, EBADF, EINVAL, ENOSYS
#include <stdarg.h>  // va_list, va_start, va_arg, va_end
#include <stdio.h>   // FILE, fileno
// djinterp
#include "../../../../inc/djinterp/c/filesys/file_common.h"  // D_INTERNAL_FILE_*
#include "../../../../inc/djinterp/c/dio.h"  // D_INTERNAL_IO_FAULTED
#include "../../../../inc/djinterp/config/c/filesys/cfg_file_desc.h"  // D_INTERNAL_FILE_DESC_*
#include "../../../../inc/djinterp/c/dstdlib.h"  // d_getenv_copy
#include "../../../../inc/djinterp/config/cfg_common.h"  // D_CFG_IS_ON
#include "../../../../inc/djinterp/config/c/filesys/cfg_file_common.h"  // D_CFG_FILE_HAS_*
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // intptr_t
#if D_CFG_IS_ON(D_CFG_FILE_HAS_POSIX)
    // posix
    #include <fcntl.h>      // open, fcntl, O_CLOEXEC, F_DUPFD_CLOEXEC
    #include <sys/ioctl.h>  // ioctl, TIOCGWINSZ, struct winsize
    #include <unistd.h>     // close, dup, dup2, isatty
#endif  // D_CFG_FILE_HAS_POSIX
#if D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)
    // djinterp
    #include "../../../../inc/djinterp/env/os/env_windows.h"  // D_ENV_WIN_IS_MINGW
    #include "../../../../inc/djinterp/c/filesys/file_windows.h"  // <windows.h> lean
    // windows
    #include <fcntl.h>     // _O_BINARY, _O_NOINHERIT, _O_APPEND, _O_U8TEXT
    #include <io.h>        // _open, _wopen, _open_osfhandle, _dup, _close
    #include <stdlib.h>    // _get_fmode, _fmode
    #include <sys/stat.h>  // _S_IWRITE
    #include <windows.h>   // CreateFileW, DuplicateHandle, GetFileType
#endif  // D_CFG_FILE_HAS_WIN32


// the large-file interface this source needs (file_common.h, 6.4.1)
D_INTERNAL_FILE_ASSERT_LARGE_FILES;


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// D_INTERNAL_DESC_COLUMNS_MAX
//   constant: the widest COLUMNS taken, as the argument parser and the command
// line kit took it; a wider value is no width.
#define D_INTERNAL_DESC_COLUMNS_MAX  10000u

#if !D_FILE_BACKEND_IS_STDC

// D_INTERNAL_DESC_NOINHERIT
//   constant: the open flag that keeps a descriptor from a child process when
// the build asks (D_CFG_FILE_DESC_CLOEXEC): O_CLOEXEC on POSIX, which exec
// honours; on Windows the CRT's _O_NOINHERIT, whose handle CreateProcess does
// not pass on; 0 where the platform has neither.
#if ( (D_INTERNAL_FILE_DESC_CLOEXEC == 1) &&                                   \
      D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32) )
    #define D_INTERNAL_DESC_NOINHERIT _O_NOINHERIT
#elif ( (D_INTERNAL_FILE_DESC_CLOEXEC == 1) &&                                 \
        defined(O_CLOEXEC) )
    #define D_INTERNAL_DESC_NOINHERIT O_CLOEXEC
#else
    #define D_INTERNAL_DESC_NOINHERIT 0
#endif

// D_INTERNAL_DESC_TMPFILE
//   constant: Linux's O_TMPFILE, which takes a mode as O_CREAT does, or 0 where
// there is none. The library is built without _GNU_SOURCE, so glibc names it
// only as __O_TMPFILE.
#if defined(O_TMPFILE)
    #define D_INTERNAL_DESC_TMPFILE O_TMPFILE
#elif defined(__O_TMPFILE)
    #define D_INTERNAL_DESC_TMPFILE __O_TMPFILE
#else
    #define D_INTERNAL_DESC_TMPFILE 0
#endif

/**
 * @brief Says whether an open with these flags may create a file, and so
 *        carries a mode argument.
 *
 * @param[in] _flags  the open flags.
 * @return nonzero for O_CREAT, or for all of Linux's O_TMPFILE bits; 0
 *         otherwise.
 *
 * Whether a call with these flags may create a file, and so carries a mode
 * argument: O_CREAT, or Linux's O_TMPFILE, which is several bits that must all
 * be present.
 */
static
int
d_internal_desc_takes_mode(
    int _flags
)
{
    const int temporary = D_INTERNAL_DESC_TMPFILE;

    return ( ((_flags & O_CREAT) != 0) ||
             ( (temporary != 0) &&
               ((_flags & temporary) == temporary) ) );
}

/**
 * @brief The creation mode to use: the caller's, or the build's default in
 *        place of a 0.
 *
 * @param[in] _mode  the mode the caller passed.
 * @param[in] _path  the path being opened, for the warning; may be `NULL`.
 * @return `_mode`, or D_CFG_FILE_DESC_CREATE_MODE (with a warning) where
 *         `_mode` is 0.
 *
 * The creation mode a caller passed, unless it is 0: a caller who may create
 * with mode 0 almost certainly forgot the argument rather than intending a file
 * nobody can open, so it becomes D_CFG_FILE_DESC_CREATE_MODE, with a warning.
 */
static
int
d_internal_desc_mode(
    int         _mode,
    const char* _path
)
{
    (void)_path;

    // a forgotten argument, most likely
    if (_mode == 0)
    {
        D_INTERNAL_FILE_NOTIFY(D_FILE_NOTIFY_WARN,
                               0,
                               "d_file_open",
                               D_INTERNAL_FILE_NOTIFY_PATH(_path),
                               "creating with mode 0; using the configured "
                               "default");

        return D_INTERNAL_FILE_DESC_CREATE_MODE;
    }

    return _mode;
}

#if D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)

// D_INTERNAL_DESC_TEXT_MODES
//   constant: every flag that asks the CRT for a text mode - _O_TEXT and the
// wide and UTF-8 ones. A caller who names any of them keeps it, rather than
// having _O_BINARY added beside it.
#define D_INTERNAL_DESC_TEXT_MODES                                             \
    (_O_TEXT | _O_WTEXT | _O_U16TEXT | _O_U8TEXT)

// D_INTERNAL_DESC_MARKED_MODES
//   constant: the text modes whose open reads the file's byte order mark: the
// wide and UTF-8 ones.
#define D_INTERNAL_DESC_MARKED_MODES (_O_WTEXT | _O_U16TEXT | _O_U8TEXT)

// D_INTERNAL_DESC_APPENDER
//   constant: the rights of a handle that only appends. Without the right to
// write, FILE_WRITE_DATA, a file's handle has every write put at the end by
// the system, in one operation with the write.
#define D_INTERNAL_DESC_APPENDER                                               \
    (FILE_APPEND_DATA | FILE_READ_ATTRIBUTES | SYNCHRONIZE)

// D_INTERNAL_DESC_SHARE
//   constant: what others may do with a file that is open here to append:
// read it, write it, and rename or delete it, as on POSIX.
#define D_INTERNAL_DESC_SHARE                                                  \
    (FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE)

// D_INTERNAL_DESC_DEVICE_MAX
//   constant: room for a device's name in the form GetFullPathName gives it,
// "\\\\.\\NUL" or "\\\\.\\CONOUT$", and its terminator.
#define D_INTERNAL_DESC_DEVICE_MAX 16

// D_INTERNAL_DESC_OPEN_CALL
//   macro: the CRT's _open, in the form the build's path text takes
// (file_common.h, 6.6): _wopen where Windows is handed UTF-16. The two below
// are likewise.
#if (D_INTERNAL_FILE_WIDE == 1)
    #define D_INTERNAL_DESC_OPEN_CALL _wopen
#else
    #define D_INTERNAL_DESC_OPEN_CALL _open
#endif  // D_INTERNAL_FILE_WIDE == 1

// D_INTERNAL_DESC_CREATE_FILE
//   macro: CreateFileW, or CreateFileA.
#if (D_INTERNAL_FILE_WIDE == 1)
    #define D_INTERNAL_DESC_CREATE_FILE CreateFileW
#else
    #define D_INTERNAL_DESC_CREATE_FILE CreateFileA
#endif  // D_INTERNAL_FILE_WIDE == 1

// D_INTERNAL_DESC_FULL_PATH
//   macro: GetFullPathNameW, or GetFullPathNameA.
#if (D_INTERNAL_FILE_WIDE == 1)
    #define D_INTERNAL_DESC_FULL_PATH GetFullPathNameW
#else
    #define D_INTERNAL_DESC_FULL_PATH GetFullPathNameA
#endif  // D_INTERNAL_FILE_WIDE == 1

/**
 * @brief Applies this build's open policy to a caller's flags.
 *
 * @param[in] _flags  the caller's open flags.
 * @return the flags to open with.
 *
 * Two additions, each closing a hole the caller would otherwise have to
 * remember at every call site:
 *   _O_NOINHERIT  the descriptor's handle is not inherited by a child process
 *                 - Windows' close-on-exec. Without it, any process spawned
 *                 with handles inherited holds the file open, and on Windows
 *                 an open file cannot be deleted or renamed.
 *   _O_BINARY     a text-mode descriptor translates line endings, so
 *                 d_file_read_fd of N bytes from an N-byte file returns fewer,
 *                 and the caller cannot tell why.
 * A caller who asked for any text mode is left in it.
 */
static
int
d_internal_desc_flags(
    int _flags
)
{
    int flags = _flags | D_INTERNAL_DESC_NOINHERIT;

    // binary, unless the build says otherwise or the caller named a text mode
    if ( (D_INTERNAL_FILE_DESC_BINARY == 1) &&
         ((flags & D_INTERNAL_DESC_TEXT_MODES) == 0) )
    {
        flags |= _O_BINARY;
    }

    return flags;
}

/**
 * @brief Says whether an open asks to append and to do nothing else, which the
 *        system does itself.
 *
 * @param[in] _flags  the open flags, the build's policy applied.
 * @return nonzero for _O_WRONLY with _O_APPEND.
 *
 * One that reads as well keeps the CRT's append: a move to the end before each
 * write. So does one in a wide or UTF-8 text mode, whose open reads the file's
 * byte order mark.
 */
static
int
d_internal_desc_only_appends(
    int _flags
)
{
    return ( ((_flags & (_O_RDONLY | _O_WRONLY | _O_RDWR)) == _O_WRONLY)  &&
             ((_flags & _O_APPEND) != 0)                                  &&
             ((_flags & D_INTERNAL_DESC_MARKED_MODES) == 0) );
}

/**
 * @brief Says whether a character separates a path's components.
 *
 * @param[in] _c  the character.
 * @return nonzero for either of Windows' separators.
 */
static
int
d_internal_desc_is_sep(
    dj_internal_file_nchar_t _c
)
{
    return ( (_c == '\\') ||
             (_c == '/') );
}

/**
 * @brief Says whether a path that starts with two separators names a device or
 *        a pipe.
 *
 * @param[in] _path  the path, in the build's text; must not be `NULL`.
 * @return nonzero for \\.\name, and for \\host\pipe\name, whose host is a
 *         machine, or "." or "?" for this one; 0 for a share's file.
 */
static
int
d_internal_desc_is_rooted_device(
    const dj_internal_file_nchar_t* _path
)
{
    const char* const pipe = "pipe";
    size_t            at   = 2;

    // the first component: a machine, "." or "?"
    while ( (_path[at] != 0) &&
            (!d_internal_desc_is_sep(_path[at])) )
    {
        at++;
    }

    // this machine's devices, its pipes among them
    if ( (at == 3) &&
         (_path[2] == '.') )
    {
        return 1;
    }

    // the second, letter by letter: "pipe" in either case
    for (size_t idx = 0; idx < 4; ++idx)
    {
        // too short, or another name
        if ( (_path[at] == 0) ||
             ((_path[at + 1 + idx] | 0x20) != pipe[idx]) )
        {
            return 0;
        }
    }

    return d_internal_desc_is_sep(_path[at + 5]);
}

/**
 * @brief Says whether a path names a device or a pipe rather than a file.
 *
 * @param[in] _path  the path, in the build's text; must not be `NULL`.
 * @return nonzero for a device or a pipe.
 *
 * Neither has an end to append at, a console is opened only to read or to
 * write, and a pipe takes the right to append for the right to make another of
 * its instances. Windows itself says which short names are devices - NUL, CON
 * or COM1, in any directory - by the form GetFullPathName gives them, \\.\NUL.
 */
static
int
d_internal_desc_is_device(
    const dj_internal_file_nchar_t* _path
)
{
    dj_internal_file_nchar_t full[D_INTERNAL_DESC_DEVICE_MAX] = {0};

    // a share, a device or a pipe says so itself
    if ( (d_internal_desc_is_sep(_path[0])) &&
         (d_internal_desc_is_sep(_path[1])) )
    {
        return d_internal_desc_is_rooted_device(_path);
    }

    const DWORD length = D_INTERNAL_DESC_FULL_PATH(_path,
                                                   D_INTERNAL_DESC_DEVICE_MAX,
                                                   full,
                                                   NULL);

    // no device's name is as long as the room, nor as short as its prefix
    return ( (length > 4)                                  &&
             (length < (DWORD)D_INTERNAL_DESC_DEVICE_MAX)  &&
             (full[0] == '\\')                             &&
             (full[1] == '\\')                             &&
             (full[2] == '.')                              &&
             (full[3] == '\\') );
}

/**
 * @brief Which file an open with these flags makes, finds or empties, as
 *        CreateFile names it.
 *
 * @param[in] _flags  the open flags.
 * @return the disposition, as the CRT's own open reads the flags: _O_EXCL
 *         means nothing without _O_CREAT.
 */
static
DWORD
d_internal_desc_disposition(
    int _flags
)
{
    const int creates   = ((_flags & _O_CREAT) != 0);
    const int truncates = ((_flags & _O_TRUNC) != 0);

    // it has to be new
    if ( (creates) &&
         ((_flags & _O_EXCL) != 0) )
    {
        return CREATE_NEW;
    }

    // or it may be there, and be emptied
    if (creates)
    {
        return (truncates) ? CREATE_ALWAYS : OPEN_ALWAYS;
    }

    return (truncates) ? TRUNCATE_EXISTING : OPEN_EXISTING;
}

/**
 * @brief The attributes and hints an open with these flags gives CreateFile.
 *
 * @param[in] _flags  the open flags.
 * @param[in] _mode   the creation mode.
 * @return the attributes, as the CRT's own open reads the flags and the mode,
 *         but for its umask: a file created without _S_IWRITE is read-only.
 *
 * The CRT's umask, which could make it so too, is not asked: it can be read
 * only by setting it, and another thread's open would meet what was set.
 */
static
DWORD
d_internal_desc_attributes(
    int _flags,
    int _mode
)
{
    const int   creates = ((_flags & _O_CREAT) != 0);
    const DWORD access  = ( (creates) &&
                            ((_mode & _S_IWRITE) == 0) )
                        ? FILE_ATTRIBUTE_READONLY
                        : FILE_ATTRIBUTE_NORMAL;
    const DWORD life    =
        (((_flags & _O_SHORT_LIVED) != 0) ? FILE_ATTRIBUTE_TEMPORARY : 0) |
        (((_flags & _O_TEMPORARY) != 0) ? FILE_FLAG_DELETE_ON_CLOSE : 0);
    const DWORD order   =
        ((_flags & _O_SEQUENTIAL) != 0) ? FILE_FLAG_SEQUENTIAL_SCAN
      : ((_flags & _O_RANDOM) != 0)     ? FILE_FLAG_RANDOM_ACCESS
                                        : 0;

    return access | life | order;
}

#if (D_ENV_WIN_IS_MINGW)

/**
 * @brief The translation the CRT gives an open whose flags name none.
 *
 * @return _O_BINARY, or anything else for text: _fmode itself, since the older
 *         of the two runtimes MinGW links has no _get_fmode.
 */
static
int
d_internal_desc_translation(void)
{
    return _fmode;
}

#else

/**
 * @brief The translation the CRT gives an open whose flags name none.
 *
 * @return _O_BINARY, or anything else for text.
 */
static
int
d_internal_desc_translation(void)
{
    int result = _O_TEXT;

    (void)_get_fmode(&result);

    return result;
}

#endif  // D_ENV_WIN_IS_MINGW

/**
 * @brief The flags a descriptor made on a handle keeps of an open's.
 *
 * @param[in] _flags  the open flags.
 * @return _O_NOINHERIT where it is there, and _O_TEXT for a text mode: the one
 *         the flags name or, where they name none, the CRT's default.
 *
 * _O_APPEND is not among them. With it the CRT would move to the end before
 * each write, which the system does for this handle.
 */
static
int
d_internal_desc_kept_flags(
    int _flags
)
{
    const int kept = _flags & (_O_NOINHERIT | _O_TEXT);

    // a translation is named, or the CRT's own is none
    if ( ((_flags & (_O_BINARY | _O_TEXT)) != 0)  ||
         (d_internal_desc_translation() == _O_BINARY) )
    {
        return kept;
    }

    return kept | _O_TEXT;
}

/**
 * @brief Gives a handle the rights of one that only appends.
 *
 * @param[in] _handle    the handle, which is closed; must be open.
 * @param[in] _inherits  whether a child process inherits the new one.
 * @return the handle to use, or `INVALID_HANDLE_VALUE`, GetLastError() saying
 *         why.
 */
static
HANDLE
d_internal_desc_to_appender(
    HANDLE _handle,
    BOOL   _inherits
)
{
    HANDLE result = INVALID_HANDLE_VALUE;

    return (DuplicateHandle(GetCurrentProcess(),
                            _handle,
                            GetCurrentProcess(),
                            &result,
                            D_INTERNAL_DESC_APPENDER,
                            _inherits,
                            DUPLICATE_CLOSE_SOURCE)) ? result
                                                     : INVALID_HANDLE_VALUE;
}

/**
 * @brief Opens a file only to append, on a handle that may do nothing else.
 *
 * @param[in] _path   the path, in the build's text; must not be `NULL`.
 * @param[in] _flags  the open flags, the build's policy applied.
 * @param[in] _mode   the creation mode, read where the flags may create.
 * @return the descriptor, or -1 with `errno` set.
 *
 * The CRT appends by moving to the end and then writing, and another process
 * can write in between. A handle with FILE_APPEND_DATA and not
 * FILE_WRITE_DATA has the system do both in one, whatever its file pointer
 * says. Only TRUNCATE_EXISTING takes the right to write, which the handle
 * gives up again once the file is empty.
 */
static
int
d_internal_desc_open_append(
    const dj_internal_file_nchar_t* _path,
    int                             _flags,
    int                             _mode
)
{
    const DWORD disposition = d_internal_desc_disposition(_flags);
    const int   truncates   = (disposition == TRUNCATE_EXISTING);
    const DWORD rights      = (truncates) ? GENERIC_WRITE
                                          : D_INTERNAL_DESC_APPENDER;
    const BOOL  inherits    = ((_flags & _O_NOINHERIT) == 0) ? TRUE : FALSE;

    SECURITY_ATTRIBUTES security = { sizeof(security), NULL, inherits };
    HANDLE              handle   =
        D_INTERNAL_DESC_CREATE_FILE(_path,
                                    rights,
                                    D_INTERNAL_DESC_SHARE,
                                    &security,
                                    disposition,
                                    d_internal_desc_attributes(_flags,
                                                               _mode),
                                    NULL);

    // emptied: the right to write goes again
    if ( (truncates) &&
         (handle != INVALID_HANDLE_VALUE) )
    {
        handle = d_internal_desc_to_appender(handle,
                                             inherits);
    }

    // Windows has said why
    if (handle == INVALID_HANDLE_VALUE)
    {
        const int code = d_internal_file_errno_win32(GetLastError());

        D_INTERNAL_FILE_SET_ERR(code);
        (void)code;

        return -1;
    }

    const int result = _open_osfhandle((intptr_t)handle,
                                       d_internal_desc_kept_flags(_flags));

    // the CRT has no descriptor left, and has set errno
    if (result < 0)
    {
        (void)CloseHandle(handle);
    }

    return result;
}

/**
 * @brief Opens a descriptor with the platform's call.
 *
 * @param[in] _path   the path, NUL-terminated; must not be `NULL`.
 * @param[in] _flags  the open flags, the build's policy applied.
 * @param[in] _mode   the creation mode, read where the flags may create.
 * @return the descriptor, or -1 with `errno` set.
 *
 * The CRT's _open, or _wopen, which take the mode as an int, or, for a file
 * opened only to append, d_internal_desc_open_append. Either is given the path
 * in the build's text (d_internal_file_to_native): a path that will not convert
 * fails here, with its reason in errno.
 */
static
int
d_internal_desc_open(
    const char* _path,
    int         _flags,
    int         _mode
)
{
    struct dj_internal_file_native        held = {0};
    const dj_internal_file_nchar_t* const path =
        d_internal_file_native_of(&held,
                                  _path);

    // the conversion has set errno
    if (!path)
    {
        return -1;
    }

    const int appends = ( (d_internal_desc_only_appends(_flags)) &&
                          (!d_internal_desc_is_device(path)) );
    const int result  = (appends) ? d_internal_desc_open_append(path,
                                                                _flags,
                                                                _mode)
                                  : D_INTERNAL_DESC_OPEN_CALL(path,
                                                              _flags,
                                                              _mode);

    d_internal_file_native_release(&held);

    return result;
}

/**
 * @brief The descriptor under a stream.
 *
 * @param[in,out] _stream  the stream; must not be `NULL`.
 * @return the descriptor, or -1 with `errno` `EBADF` for a stream that has
 *         none.
 *
 * The CRT's _fileno, whose answer for a stream with no descriptor - -2, when a
 * program without a console asks about stdout - is not -1 and sets no errno;
 * both are put right here.
 */
static
int
d_internal_desc_fileno(
    FILE* _stream
)
{
    const int fd = _fileno(_stream);

    // any negative answer is the documented -1, with a reason
    if (fd < 0)
    {
        D_INTERNAL_FILE_SET_ERR(EBADF);

        return -1;
    }

    return fd;
}

/**
 * @brief Keeps a duplicate descriptor's handle from a child process.
 *
 * @param[in] _fd  the duplicate; closed here if it cannot be kept back.
 * @return `_fd`, or -1 with `errno` set and `_fd` closed.
 *
 * Keeps a duplicate's handle from a child process, as _O_NOINHERIT keeps an
 * opened one: the CRT's _dup makes the copy inheritable, as POSIX dup clears
 * FD_CLOEXEC. A console's handle is left as it is, since Windows before 8
 * cannot change one - as Python leaves it. A copy that cannot be kept back is
 * closed, and the dup fails with the reason.
 */
static
int
d_internal_desc_noinherit(
    int _fd
)
{
    const HANDLE handle = (HANDLE)_get_osfhandle(_fd);

    // nothing to change on a console, and nothing that can be
    if ( (D_INTERNAL_FILE_DESC_DUP_CLOEXEC == 0)  ||
         (GetFileType(handle) == FILE_TYPE_CHAR)  ||
         (SetHandleInformation(handle,
                               HANDLE_FLAG_INHERIT,
                               0)) )
    {
        return _fd;
    }

    const int code = d_internal_file_errno_win32(GetLastError());

    (void)_close(_fd);
    D_INTERNAL_FILE_SET_ERR(code);
    (void)code;

    return -1;
}

/**
 * @brief Duplicates a descriptor, the copy close-on-exec where the build asks
 *        and the platform allows.
 *
 * @param[in] _fd  the descriptor to copy.
 * @return the new descriptor, or -1 with `errno` set.
 *
 * The CRT's _dup, its copy kept from a child process when the build asks
 * (d_internal_desc_noinherit).
 */
static
int
d_internal_desc_dup(
    int _fd
)
{
    const int result = _dup(_fd);

    return (result < 0) ? result : d_internal_desc_noinherit(result);
}

/**
 * @brief Duplicates a descriptor onto a given number, with POSIX's answer.
 *
 * @param[in] _fd   the descriptor to copy.
 * @param[in] _fd2  the number the copy takes; closed first if open.
 * @return `_fd2`, or -1 with `errno` set.
 *
 * The CRT's _dup2, which reports success as 0 rather than the new descriptor;
 * normalized to the POSIX contract, so callers have one shape to test.
 */
static
int
d_internal_desc_dup2(
    int _fd,
    int _fd2
)
{
    return (_dup2(_fd,
                  _fd2) == 0) ? _fd2 : -1;
}

/**
 * @brief Closes a descriptor with the platform's call.
 *
 * @param[in] _fd  the descriptor.
 * @return 0 on success, or -1 with `errno` set.
 *
 * The CRT's _close.
 */
static
int
d_internal_desc_close(
    int _fd
)
{
    return _close(_fd);
}

/**
 * @brief Says whether a descriptor is a terminal (a console, on Windows).
 *
 * @param[in] _fd  the descriptor.
 * @return 1 for a terminal; 0 for anything else, `errno` as it was; -1 with
 *         `errno` `EBADF` for a descriptor that is not open.
 *
 * A console: a character device whose handle has a console mode. The CRT's
 * _isatty answers for any character device, NUL and the serial ports too.
 */
static
int
d_internal_desc_terminal(
    int _fd
)
{
    const HANDLE handle = (HANDLE)_get_osfhandle(_fd);
    DWORD        mode   = 0;

    if (handle == INVALID_HANDLE_VALUE)
    {
        D_INTERNAL_FILE_SET_ERR(EBADF);

        return -1;
    }

    return ( (GetFileType(handle) == FILE_TYPE_CHAR) &&
             (GetConsoleMode(handle,
                             &mode)) ) ? 1 : 0;
}

/**
 * @brief The width of the console a descriptor is.
 *
 * @param[in] _fd  the descriptor.
 * @return its window's width in columns; 0 when it is no console, or the
 *         console will not say.
 */
static
size_t
d_internal_desc_columns(
    int _fd
)
{
    const HANDLE               handle = (HANDLE)_get_osfhandle(_fd);
    CONSOLE_SCREEN_BUFFER_INFO info;

    // no handle, or no console behind it
    if ( (handle == INVALID_HANDLE_VALUE)  ||
         (!GetConsoleScreenBufferInfo(handle,
                                      &info)) )
    {
        return 0u;
    }

    const int width = info.srWindow.Right - info.srWindow.Left + 1;

    return (width > 0) ? (size_t)width : 0u;
}

#else

/**
 * @brief Applies this build's open policy to a caller's flags.
 *
 * @param[in] _flags  the caller's open flags.
 * @return the flags to open with.
 *
 * O_CLOEXEC, atomic with the open. Setting it afterwards with fcntl leaves a
 * window in which another thread's fork+exec inherits the descriptor.
 */
static
int
d_internal_desc_flags(
    int _flags
)
{
    return _flags | D_INTERNAL_DESC_NOINHERIT;
}

/**
 * @brief Opens a descriptor with the platform's call.
 *
 * @param[in] _path   the path, NUL-terminated; must not be `NULL`.
 * @param[in] _flags  the open flags, the build's policy applied.
 * @param[in] _mode   the creation mode, read where the flags may create.
 * @return the descriptor, or -1 with `errno` set.
 *
 * POSIX open, which takes the mode as a mode_t.
 */
static
int
d_internal_desc_open(
    const char* _path,
    int         _flags,
    int         _mode
)
{
    return open(_path,
                _flags,
                (mode_t)_mode);
}

/**
 * @brief The descriptor under a stream.
 *
 * @param[in,out] _stream  the stream; must not be `NULL`.
 * @return the descriptor, or -1 with `errno` `EBADF` for a stream that has
 *         none.
 *
 * POSIX fileno, which already answers -1 with EBADF for a stream that has no
 * descriptor.
 */
static
int
d_internal_desc_fileno(
    FILE* _stream
)
{
    return fileno(_stream);
}

#if ( (D_INTERNAL_FILE_DESC_DUP_CLOEXEC == 1) &&                               \
      defined(F_DUPFD_CLOEXEC) )

/**
 * @brief Duplicates a descriptor, the copy close-on-exec where the build asks
 *        and the platform allows.
 *
 * @param[in] _fd  the descriptor to copy.
 * @return the new descriptor, or -1 with `errno` set.
 *
 * POSIX dup() clears close-on-exec on the copy, so a careful O_CLOEXEC open
 * followed by a dup silently yields an inheritable descriptor. F_DUPFD_CLOEXEC
 * is atomic; a kernel too old to know that command gets dup plus FD_CLOEXEC
 * instead, which leaves a brief window but still ends in the right state.
 */
static
int
d_internal_desc_dup(
    int _fd
)
{
    int result = fcntl(_fd,
                       F_DUPFD_CLOEXEC,
                       0);

    // an old kernel may not know the command; fall back rather than fail
    if ( (result < 0) &&
         (errno == EINVAL) )
    {
        D_INTERNAL_FILE_NOTIFY(D_FILE_NOTIFY_INFO,
                               0,
                               "d_file_dup_fd",
                               NULL,
                               "F_DUPFD_CLOEXEC unsupported; falling back to "
                               "dup");
        result = dup(_fd);

        // restore close-on-exec, which dup cleared
        if (result >= 0)
        {
            (void)fcntl(result,
                        F_SETFD,
                        FD_CLOEXEC);
        }
    }

    return result;
}

#else

/**
 * @brief Duplicates a descriptor, the copy close-on-exec where the build asks
 *        and the platform allows.
 *
 * @param[in] _fd  the descriptor to copy.
 * @return the new descriptor, or -1 with `errno` set.
 *
 * POSIX dup, whose copy is inheritable: the build does not ask otherwise, or
 * the platform cannot do it atomically.
 */
static
int
d_internal_desc_dup(
    int _fd
)
{
    return dup(_fd);
}

#endif  // D_INTERNAL_FILE_DESC_DUP_CLOEXEC == 1 && F_DUPFD_CLOEXEC

/**
 * @brief Duplicates a descriptor onto a given number, with POSIX's answer.
 *
 * @param[in] _fd   the descriptor to copy.
 * @param[in] _fd2  the number the copy takes; closed first if open.
 * @return `_fd2`, or -1 with `errno` set.
 *
 * POSIX dup2, which already returns the new descriptor.
 */
static
int
d_internal_desc_dup2(
    int _fd,
    int _fd2
)
{
    return dup2(_fd,
                _fd2);
}

/**
 * @brief Closes a descriptor with the platform's call.
 *
 * @param[in] _fd  the descriptor.
 * @return 0 on success, or -1 with `errno` set.
 *
 * POSIX close.
 */
static
int
d_internal_desc_close(
    int _fd
)
{
    return close(_fd);
}

/**
 * @brief Says whether a descriptor is a terminal (a console, on Windows).
 *
 * @param[in] _fd  the descriptor.
 * @return 1 for a terminal; 0 for anything else, `errno` as it was; -1 with
 *         `errno` `EBADF` for a descriptor that is not open.
 *
 * POSIX isatty, whose 0 sets errno: EBADF is a failure, and any other reason
 * (ENOTTY, or EINVAL where a system says so) is only "not a terminal", with
 * errno as it was.
 */
static
int
d_internal_desc_terminal(
    int _fd
)
{
    const int kept = errno;

    if (isatty(_fd))
    {
        return 1;
    }

    if (errno == EBADF)
    {
        return -1;
    }

    errno = kept;

    return 0;
}

/**
 * @brief The width of the terminal a descriptor is.
 *
 * @param[in] _fd  the descriptor.
 * @return the width TIOCGWINSZ reports; 0 when it is no terminal, the system
 *         will not say, or it hides TIOCGWINSZ from the build.
 */
static
size_t
d_internal_desc_columns(
    int _fd
)
{
#if defined(TIOCGWINSZ)
    struct winsize size;  // filled before it is read
    const int      kept = errno;

    // no terminal, or one that will not say
    if (ioctl(_fd,
              TIOCGWINSZ,
              &size) != 0)
    {
        errno = kept;

        return 0u;
    }

    return (size_t)size.ws_col;
#else
    (void)_fd;

    return 0u;
#endif  // TIOCGWINSZ
}

#endif  // D_CFG_FILE_HAS_WIN32

#endif  // !D_FILE_BACKEND_IS_STDC


//==============================================================================
// 1.  DESCRIPTORS
//==============================================================================

/**
 * @brief The COLUMNS variable's width.
 *
 * @return its value where it is a whole decimal number from 1 to
 *         D_INTERNAL_DESC_COLUMNS_MAX; 0 for no variable, or anything else.
 */
static
size_t
d_internal_desc_columns_variable(void)
{
    char   text[16] = { '\0' };
    size_t length   = 0u;
    size_t columns  = 0u;

    // no variable, or one too long to be a width
    if (d_getenv_copy("COLUMNS",
                      text,
                      sizeof(text),
                      &length) != 0)
    {
        return 0u;
    }

    // each digit, until one is not
    for (size_t at = 0u; at < length; ++at)
    {
        if ( (text[at] < '0') ||
             (text[at] > '9') )
        {
            return 0u;
        }

        columns = (columns * 10u) + (size_t)(text[at] - '0');
    }

    return ( (columns >= 1u) &&
             (columns <= D_INTERNAL_DESC_COLUMNS_MAX) ) ? columns : 0u;
}

#if D_FILE_BACKEND_IS_STDC

/*
d_file_open
  The ISO C backend has no descriptors, and none can be emulated, so this only
reports ENOSYS.
*/
int
d_file_open(
    const char* _path,
    int         _flags,
    ...
)
{
    (void)_path;
    (void)_flags;

    D_INTERNAL_FILE_FAIL(ENOSYS,
                         "d_file_open",
                         NULL,
                         "no descriptors on the ISO C backend",
                         -1);
}

/*
d_file_descriptor_stream
  The ISO C backend has no descriptors, so this only reports ENOSYS.
*/
int
d_file_descriptor_stream(
    FILE* _stream
)
{
    (void)_stream;

    D_INTERNAL_FILE_FAIL(ENOSYS,
                         "d_file_descriptor_stream",
                         NULL,
                         "no descriptors on the ISO C backend",
                         -1);
}

/*
d_file_is_terminal
  The ISO C backend has no descriptors, so this only reports ENOSYS.
*/
int
d_file_is_terminal(
    int _fd
)
{
    (void)_fd;

    D_INTERNAL_FILE_FAIL(ENOSYS,
                         "d_file_is_terminal",
                         NULL,
                         "no descriptors on the ISO C backend",
                         -1);
}

/*
d_file_is_terminal_stream
  The ISO C backend has no descriptors, so this only reports ENOSYS.
*/
int
d_file_is_terminal_stream(
    FILE* _stream
)
{
    (void)_stream;

    D_INTERNAL_FILE_FAIL(ENOSYS,
                         "d_file_is_terminal_stream",
                         NULL,
                         "no descriptors on the ISO C backend",
                         -1);
}

/*
d_file_terminal_columns
  The ISO C backend has no descriptors to measure, so only COLUMNS can say.
*/
size_t
d_file_terminal_columns(
    int _fd
)
{
    (void)_fd;

    return d_internal_desc_columns_variable();
}

/*
d_file_dup_fd
  The ISO C backend has no descriptors, so this only reports ENOSYS.
*/
int
d_file_dup_fd(
    int _fd
)
{
    (void)_fd;

    D_INTERNAL_FILE_FAIL(ENOSYS,
                         "d_file_dup_fd",
                         NULL,
                         "no descriptors on the ISO C backend",
                         -1);
}

/*
d_file_dup2_fd
  The ISO C backend has no descriptors, so this only reports ENOSYS.
*/
int
d_file_dup2_fd(
    int _fd,
    int _fd2
)
{
    (void)_fd;
    (void)_fd2;

    D_INTERNAL_FILE_FAIL(ENOSYS,
                         "d_file_dup2_fd",
                         NULL,
                         "no descriptors on the ISO C backend",
                         -1);
}

/*
d_file_close_fd
  The ISO C backend has no descriptors, so this only reports ENOSYS.
*/
int
d_file_close_fd(
    int _fd
)
{
    (void)_fd;

    D_INTERNAL_FILE_FAIL(ENOSYS,
                         "d_file_close_fd",
                         NULL,
                         "no descriptors on the ISO C backend",
                         -1);
}

#else

/*
d_file_open
  POSIX leaves O_CREAT without a mode undefined, and in practice the call reads
whatever is on the stack and creates a file with those permissions - a
security bug wearing the costume of a typo. So the mode is always read when
the flags may create (d_internal_desc_takes_mode: O_TMPFILE as well as
O_CREAT), and a mode of 0 is taken for a forgotten argument and replaced
(d_internal_desc_mode); the two cases cannot be told apart.
*/
int
d_file_open(
    const char* _path,
    int         _flags,
    ...
)
{
    // parameter validation
    D_INTERNAL_FILE_REQUIRE(_path != NULL,
                            EINVAL,
                            "d_file_open",
                            NULL,
                            "path is NULL",
                            -1);

    int mode = D_INTERNAL_FILE_DESC_CREATE_MODE;

    // the mode argument exists only when the call may create
    if (d_internal_desc_takes_mode(_flags))
    {
        va_list args;

        va_start(args,
                 _flags);
        mode = d_internal_desc_mode((int)va_arg(args,
                                                int),
                                    _path);
        va_end(args);
    }

    D_INTERNAL_IO_FAULT_SCOPE;

    // a test's fault point (file_common.h, 6.2.7)
    D_INTERNAL_FILE_FAULT(D_IO_OP_OPEN,
                          _path,
                          NULL,
                          -1,
                          NULL,
                          "d_file_open",
                          -1);

    int result = -1;

    D_INTERNAL_FILE_RETRY_EINTR(result,
                                d_internal_desc_open(
                                    _path,
                                    d_internal_desc_flags(_flags),
                                    mode));

    // report the failure; errno is the platform's
    if (result < 0)
    {
        D_INTERNAL_FILE_NOTIFY(D_FILE_NOTIFY_ERROR,
                               errno,
                               "d_file_open",
                               D_INTERNAL_FILE_NOTIFY_PATH(_path),
                               "open failed");

        return result;
    }

    // a fault hook follows the descriptor by its path
    D_INTERNAL_IO_OPENED(_path,
                         result,
                         NULL);

    return result;
}

/*
d_file_descriptor_stream
  A lookup, not an acquisition: nothing is opened, and the stream keeps
ownership of what is returned. A stream with no descriptor answers -1 with
EBADF on every platform (d_internal_desc_fileno).
*/
int
d_file_descriptor_stream(
    FILE* _stream
)
{
    // parameter validation
    D_INTERNAL_FILE_REQUIRE(_stream != NULL,
                            EINVAL,
                            "d_file_descriptor_stream",
                            NULL,
                            "stream is NULL",
                            -1);

    return d_internal_desc_fileno(_stream);
}

/*
d_file_dup_fd
  The copy is kept from a child process when the build asks
(d_internal_desc_dup), where the platform's own dup would clear that.
*/
int
d_file_dup_fd(
    int _fd
)
{
    // parameter validation
    D_INTERNAL_FILE_REQUIRE(_fd >= 0,
                            EBADF,
                            "d_file_dup_fd",
                            NULL,
                            "descriptor is negative",
                            -1);

    D_INTERNAL_IO_FAULT_SCOPE;

    // a test's fault point (file_common.h, 6.2.7)
    D_INTERNAL_FILE_FAULT(D_IO_OP_DUP,
                          NULL,
                          NULL,
                          _fd,
                          NULL,
                          "d_file_dup_fd",
                          -1);

    int result = -1;

    D_INTERNAL_FILE_RETRY_EINTR(result,
                                d_internal_desc_dup(_fd));

    // report the failure; errno is the platform's
    if (result < 0)
    {
        D_INTERNAL_FILE_NOTIFY(D_FILE_NOTIFY_ERROR,
                               errno,
                               "d_file_dup_fd",
                               NULL,
                               "dup failed");
    }

    return result;
}

/*
d_file_dup2_fd
  Close-on-exec is deliberately left alone: the usual reason to call dup2 is
to install a descriptor on 0, 1 or 2 for a child to inherit, and forcing the
flag would defeat the call.
*/
int
d_file_dup2_fd(
    int _fd,
    int _fd2
)
{
    // parameter validation
    D_INTERNAL_FILE_REQUIRE(_fd >= 0,
                            EBADF,
                            "d_file_dup2_fd",
                            NULL,
                            "source descriptor is negative",
                            -1);
    D_INTERNAL_FILE_REQUIRE(_fd2 >= 0,
                            EBADF,
                            "d_file_dup2_fd",
                            NULL,
                            "target descriptor is negative",
                            -1);

    D_INTERNAL_IO_FAULT_SCOPE;

    // a test's fault point (file_common.h, 6.2.7)
    D_INTERNAL_FILE_FAULT(D_IO_OP_DUP,
                          NULL,
                          NULL,
                          _fd,
                          NULL,
                          "d_file_dup2_fd",
                          -1);

    int result = -1;

    D_INTERNAL_FILE_RETRY_EINTR(result,
                                d_internal_desc_dup2(_fd,
                                                     _fd2));

    // report the failure; errno is the platform's
    if (result < 0)
    {
        D_INTERNAL_FILE_NOTIFY(D_FILE_NOTIFY_ERROR,
                               errno,
                               "d_file_dup2_fd",
                               NULL,
                               "dup2 failed");
    }

    return result;
}

/*
d_file_close_fd
  Note what is NOT here: an EINTR retry. On Linux a close that returns EINTR
has already closed the descriptor, so retrying closes whatever a racing thread
just opened onto the same number - a use-after-free with a file handle. POSIX
2008 made the state unspecified precisely because implementations disagreed.
Closing once and reporting the error is the only defensible behaviour.
*/
int
d_file_close_fd(
    int _fd
)
{
    // parameter validation
    D_INTERNAL_FILE_REQUIRE(_fd >= 0,
                            EBADF,
                            "d_file_close_fd",
                            NULL,
                            "descriptor is negative",
                            -1);

    D_INTERNAL_IO_FAULT_SCOPE;

    // a test's fault point: asked first, but the descriptor is closed all
    // the same, as it is when a close fails (file_common.h, 6.2.6)
    const int fault = D_INTERNAL_IO_FAULTED(D_IO_OP_CLOSE,
                                            NULL,
                                            NULL,
                                            _fd,
                                            NULL,
                                            NULL);

    D_INTERNAL_IO_CLOSED(_fd,
                         NULL);

    // deliberately not wrapped in D_INTERNAL_FILE_RETRY_EINTR - see above
    const int result = d_internal_desc_close(_fd);

    // closed, and failed at the fault point
    if (result == 0)
    {
        D_INTERNAL_FILE_FAULT_FAIL(fault,
                                   "d_file_close_fd",
                                   NULL,
                                   -1);
    }

    // report the failure; the descriptor is released either way
    if (result < 0)
    {
        D_INTERNAL_FILE_NOTIFY(D_FILE_NOTIFY_ERROR,
                               errno,
                               "d_file_close_fd",
                               NULL,
                               "close failed; the descriptor is gone "
                               "regardless");
    }

    return result;
}

/*
d_file_is_terminal
  A question, not a change: nothing about the descriptor is touched, and a
descriptor that is not a terminal is no failure (d_internal_desc_terminal).
*/
int
d_file_is_terminal(
    int _fd
)
{
    // parameter validation
    D_INTERNAL_FILE_REQUIRE(_fd >= 0,
                            EBADF,
                            "d_file_is_terminal",
                            NULL,
                            "descriptor is negative",
                            -1);

    return d_internal_desc_terminal(_fd);
}

/*
d_file_is_terminal_stream
  The stream's descriptor, asked as d_file_is_terminal asks one: a stream
with none fails as d_file_descriptor_stream does.
*/
int
d_file_is_terminal_stream(
    FILE* _stream
)
{
    const int fd = d_file_descriptor_stream(_stream);

    return (fd < 0) ? -1 : d_internal_desc_terminal(fd);
}

/*
d_file_terminal_columns
  The terminal measured, where the descriptor is one that says; else COLUMNS.
A negative descriptor measures nothing and is no failure.
*/
size_t
d_file_terminal_columns(
    int _fd
)
{
    const size_t measured = (_fd >= 0) ? d_internal_desc_columns(_fd) : 0u;

    return (measured > 0u)
           ? measured
           : d_internal_desc_columns_variable();
}


#endif  // D_FILE_BACKEND_IS_STDC
