/*******************************************************************************
* djinterp [tools]                                                  cli_system.c
*
* What the command-line kit asks of the operating system, declared in
* cli_internal.h (section 1).
*   The one source of the kit that includes a system header. Each question
* is answered by the implementation env_cli.h's facts select, chosen whole, a
* function at a time: a terminal through the console API or filesys's
* d_file_is_terminal, its width through TIOCGWINSZ or the console's screen
* buffer, the standard streams in binary mode on Windows and a console
* written through WriteConsoleW, the environment through _wgetenv on Windows
* and dstdlib's d_getenv_copy elsewhere, the program's file through the
* system's own way of saying it, modules through dlopen or LoadLibraryExW,
* and a privileged run through AT_SECURE, issetugid or the process's IDs. On
* Windows every text that crosses is UTF-8 on the kit's side and UTF-16 on
* the system's.
*   The C runtime's calls that Microsoft's runtime refuses are made through
* the tree's portable forms: d_file_is_terminal and d_file_access for isatty
* and access, d_getenv_copy for getenv, and d_strerror_r for strerror.
*   Needs POSIX.1-2008 with XSI where the C library hides it in a strict ISO
* mode, as the C guide has every build give it (`-D_XOPEN_SOURCE=700`); and,
* on macOS and FreeBSD, the headers' own extensions, which that level hides
* on neither.
*
*
* path:      /src/djinterp/tools/cli/c/cli_system.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.22
*                                                            revised: 2026.12.11
*******************************************************************************/
#include "./cli_internal.h"  // corresponding header
// std
#include <errno.h>    // errno, EILSEQ, EINVAL, ENOENT, ENOMEM, ERANGE
#include <stdbool.h>  // bool
#include <stdio.h>    // stdin, stdout, stderr, fwrite, fflush
#include <stdlib.h>   // __argc and __argv on Windows, and the hooks' malloc,
                      // realloc and free
#include <string.h>   // memcpy, strcmp, strlen, strchr, strrchr
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/dstdlib.h"  // d_getenv_copy
#include "../../../../../inc/djinterp/c/string_fn.h"  // d_strerror_r
#include "../../../../../inc/djinterp/c/filesys/file_desc.h"  // terminals
#include "../../../../../inc/djinterp/c/filesys/file_dir.h"  // d_path_resolve
#include "../../../../../inc/djinterp/c/filesys/file_stat.h"  // d_file_access
#include "../../../../../inc/djinterp/tools/cli/c/cli_io.h"  // dj_cli_stream
#include "../../../../../inc/djinterp/env/tools/cli/env_cli.h"  // D_ENV_CLI_*
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t

// platform
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    // WIN32_LEAN_AND_MEAN
    //   constant: windows.h without the parts of the API the kit does not
    // use, unless the build already asks for that.
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif  // WIN32_LEAN_AND_MEAN
    #include <windows.h>    // GetStdHandle, GetConsoleMode, WriteConsoleW,
                            // LoadLibraryExW, GetModuleFileNameW
    #include <fcntl.h>      // _O_BINARY
    #include <io.h>         // _setmode, _fileno
    #include <sys/stat.h>   // _S_IFMT, _S_IFREG, _S_IFDIR
    #include <wchar.h>      // wchar_t, _wgetenv
#else
    #include <sys/stat.h>   // S_ISREG, S_ISDIR
#endif
#if (D_ENV_CLI_CONSOLE == D_ENV_CLI_CONSOLE_POSIX)
    #include <sys/ioctl.h>  // ioctl, TIOCGWINSZ, struct winsize
    #include <unistd.h>     // readlink, X_OK
#elif !D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    #include <unistd.h>     // readlink, X_OK
#endif
#if (D_ENV_CLI_MODULES == D_ENV_CLI_MODULES_DLOPEN)
    #include <dlfcn.h>      // dlopen, dlsym, dlclose, dlerror
#endif
#if (D_ENV_CLI_PRIVILEGE == D_ENV_CLI_PRIVILEGE_AUXVAL)
    // after the C library's own headers, which say which it is
    #include "../../../../../inc/djinterp/env/os/env_linux.h"  // D_ENV_LINUX_*
    #if ( (D_ENV_LINUX_GLIBC_HAS_GETAUXVAL)  ||                               \
          (D_ENV_LINUX_MUSL_HAS_GETAUXVAL)   ||                               \
          (D_ENV_OS_ID == D_ENV_OS_FLAG_ANDROID) )
        #include <sys/auxv.h>   // getauxval, AT_SECURE

        // D_INTERNAL_CLI_SYSTEM_AUXVAL
        //   constant: 1 where the C library has getauxval, 0 where it does
        // not.
        #define D_INTERNAL_CLI_SYSTEM_AUXVAL 1
    #else
        #define D_INTERNAL_CLI_SYSTEM_AUXVAL 0
    #endif
#endif
#if (D_ENV_CLI_EXECUTABLE == D_ENV_CLI_EXECUTABLE_MACOS)
    #include <mach-o/dyld.h>  // _NSGetExecutablePath
#elif (D_ENV_CLI_EXECUTABLE == D_ENV_CLI_EXECUTABLE_SYSCTL)
    #include <sys/types.h>    // u_int
    #include <sys/sysctl.h>   // sysctl, CTL_KERN, KERN_PROC,
                              // KERN_PROC_PATHNAME
#endif


//==============================================================================
// 0.  WIDE TEXT (Windows)
//==============================================================================

#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)

/**
 * @brief Converts UTF-8 to UTF-16, in a block to be freed with
 *        D_INTERNAL_CLI_FREE.
 *
 * @param[in] _text    the text.
 * @param[in] _length  its length in bytes; (size_t)-1 for a C string, whose
 *                     NUL is converted too.
 * @param[out] _units  receives how many UTF-16 units were written, not
 *                     counting a NUL; may be NULL.
 * @return the text, NUL-terminated; or NULL, errno set: EILSEQ when it is
 *         not UTF-8, ENOMEM when there is no room.
 */
static
wchar_t*
d_internal_cli_widen(
    const char* _text,
    size_t      _length,
    size_t*     _units
)
{
    const int length = (_length == (size_t)-1)
                       ? -1
                       : (int)_length;
    const int units  = (_length == 0u)
                       ? 0
                       : MultiByteToWideChar(CP_UTF8,
                                             MB_ERR_INVALID_CHARS,
                                             _text,
                                             length,
                                             NULL,
                                             0);

    // not UTF-8, or empty
    if ( (units <= 0) &&
         (_length != 0u) )
    {
        errno = EILSEQ;

        return NULL;
    }

    wchar_t* const wide = (wchar_t*)D_INTERNAL_CLI_MALLOC(
                              ((size_t)units + 1u) * sizeof(wchar_t));

    // no room
    if (!wide)
    {
        errno = ENOMEM;

        return NULL;
    }

    // convert, and terminate past what a length-given text holds
    if (units > 0)
    {
        (void)MultiByteToWideChar(CP_UTF8,
                                  MB_ERR_INVALID_CHARS,
                                  _text,
                                  length,
                                  wide,
                                  units);
    }

    wide[units] = L'\0';

    // the units, the NUL's left off where the length was not given
    if (_units != NULL)
    {
        *_units = (length < 0)
                  ? (size_t)units - 1u
                  : (size_t)units;
    }

    return wide;
}

/**
 * @brief Converts UTF-16 to UTF-8, in a block to be freed with
 *        D_INTERNAL_CLI_FREE.
 *
 * @param[in] _text  the NUL-terminated text.
 * @return the text, NUL-terminated, or NULL when there is no room - or
 *         when it does not convert, which UTF-16 always does, a unit that
 *         pairs with nothing becoming U+FFFD.
 */
static
char*
d_internal_cli_narrow(
    const wchar_t* _text
)
{
    const int bytes = WideCharToMultiByte(CP_UTF8,
                                          0,
                                          _text,
                                          -1,
                                          NULL,
                                          0,
                                          NULL,
                                          NULL);

    // nothing converts
    if (bytes <= 0)
    {
        return NULL;
    }

    char* const narrow = (char*)D_INTERNAL_CLI_MALLOC((size_t)bytes);

    // no room
    if (!narrow)
    {
        return NULL;
    }

    (void)WideCharToMultiByte(CP_UTF8,
                              0,
                              _text,
                              -1,
                              narrow,
                              bytes,
                              NULL,
                              NULL);

    return narrow;
}

/**
 * @brief The console handle of a standard stream, or NULL when the stream
 *        is no console.
 *
 * @param[in] _stream  a dj_cli_stream value.
 * @return the handle, or NULL.
 */
static
HANDLE
d_internal_cli_console(
    int _stream
)
{
    const DWORD which  = (_stream == (int)D_CLI_STREAM_INPUT)
                         ? STD_INPUT_HANDLE
                         : (_stream == (int)D_CLI_STREAM_OUTPUT)
                           ? STD_OUTPUT_HANDLE
                           : STD_ERROR_HANDLE;
    const HANDLE handle = GetStdHandle(which);
    DWORD        mode   = 0;

    // a console answers GetConsoleMode; a file or a pipe does not
    if ( (handle == NULL)                  ||
         (handle == INVALID_HANDLE_VALUE)  ||
         (!GetConsoleMode(handle,
                          &mode)) )
    {
        return NULL;
    }

    return handle;
}

#endif  // D_ENV_IS_OS_WINDOWS


//==============================================================================
// 1.  THE SYSTEM
//==============================================================================

// 1.1    Terminals
//------------------------------------------------------------------------------
/*
d_cli_internal_is_terminal
  A console on Windows, d_file_is_terminal's answer on POSIX, and nothing
elsewhere.
*/
bool
d_cli_internal_is_terminal(
    int _stream
)
{
    // only the three standard streams
    if ( (_stream < (int)D_CLI_STREAM_INPUT) ||
         (_stream > (int)D_CLI_STREAM_ERROR) )
    {
        return false;
    }

#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    return (d_internal_cli_console(_stream) != NULL);
#elif (D_ENV_CLI_CONSOLE == D_ENV_CLI_CONSOLE_POSIX)
    return (d_file_is_terminal(_stream) == 1);
#else
    return false;
#endif
}

#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)

// ENABLE_VIRTUAL_TERMINAL_PROCESSING
//   constant: the console's mode for escape sequences, for an SDK too old
// to name it.
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
    #define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif  // ENABLE_VIRTUAL_TERMINAL_PROCESSING

/*
d_cli_internal_take_sequences
  A Windows console takes ANSI sequences once
ENABLE_VIRTUAL_TERMINAL_PROCESSING is on, which Windows 10 from 1511 accepts
and an older console refuses - the refusal is the answer.
*/
bool
d_cli_internal_take_sequences(
    int _stream
)
{
    const HANDLE console = d_internal_cli_console(_stream);
    DWORD        mode    = 0;

    // no console, or one that will not say its mode
    if ( (console == NULL) ||
         (!GetConsoleMode(console,
                          &mode)) )
    {
        return false;
    }

    // already on, or turned on now
    return ( ((mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0u) ||
             (SetConsoleMode(console,
                             mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING)
                  != 0) );
}

/*
d_cli_internal_terminal_columns
  The console's window; 0 when standard output is no console, or the
system will not say.
*/
size_t
d_cli_internal_terminal_columns(void)
{
    const HANDLE               console = d_internal_cli_console(
                                             (int)D_CLI_STREAM_OUTPUT);
    CONSOLE_SCREEN_BUFFER_INFO info;

    // no console, or one that will not say
    if ( (console == NULL) ||
         (!GetConsoleScreenBufferInfo(console,
                                      &info)) )
    {
        return 0u;
    }

    return (size_t)(info.srWindow.Right - info.srWindow.Left + 1);
}

#else

/*
d_cli_internal_take_sequences
  A terminal takes ANSI sequences as it is.
*/
bool
d_cli_internal_take_sequences(
    int _stream
)
{
    return d_cli_internal_is_terminal(_stream);
}

#if ( (D_ENV_CLI_CONSOLE == D_ENV_CLI_CONSOLE_POSIX) &&                        \
      defined(TIOCGWINSZ) )

/*
d_cli_internal_terminal_columns
  TIOCGWINSZ's; 0 when standard output is no terminal, or the system will
not say.
*/
size_t
d_cli_internal_terminal_columns(void)
{
    struct winsize size = {0};

    // no terminal, or one that will not say
    if ( (d_file_is_terminal(STDOUT_FILENO) != 1) ||
         (ioctl(STDOUT_FILENO,
                TIOCGWINSZ,
                &size) != 0) )
    {
        return 0u;
    }

    return (size_t)size.ws_col;
}

#else

/*
d_cli_internal_terminal_columns
  0: the system has no way to say.
*/
size_t
d_cli_internal_terminal_columns(void)
{
    return 0u;
}

#endif  // D_ENV_CLI_CONSOLE_POSIX && TIOCGWINSZ

#endif  // D_ENV_IS_OS_WINDOWS

// 1.2    The standard streams
//------------------------------------------------------------------------------
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)

/*
d_cli_internal_binary_streams
  Windows' C runtime opens the standard streams in text mode, which writes
CR LF for every LF (R18 wants LF) and reads a Ctrl-Z as the end; binary mode
writes and reads the bytes as they are. Once is enough, and a flag says
whether it has been done.
*/
void
d_cli_internal_binary_streams(void)
{
    static int done = 0;

    // the first call only
    if (!done)
    {
        done = 1;
        (void)fflush(stdout);
        (void)fflush(stderr);
        (void)_setmode(_fileno(stdin),
                       _O_BINARY);
        (void)_setmode(_fileno(stdout),
                       _O_BINARY);
        (void)_setmode(_fileno(stderr),
                       _O_BINARY);
    }

    return;
}

#else

/*
d_cli_internal_binary_streams
  Nothing: the standard streams take the bytes as they are.
*/
void
d_cli_internal_binary_streams(void)
{
    return;
}

#endif  // D_ENV_IS_OS_WINDOWS

#if (D_INTERNAL_CLI_CONSOLE_WIDE == 1)

/**
 * @brief How long a UTF-8 sequence its lead byte starts is, by RFC 3629's
 *        ranges: 1 to 4, or 1 for a byte that leads nothing, which is then
 *        written as it is and replaced by the conversion.
 *
 * @param[in] _lead  the byte.
 * @return the sequence's length.
 */
static
size_t
d_internal_cli_utf8_length(
    unsigned char _lead
)
{
    // ASCII, a continuation byte or an overlong lead: one
    if (_lead < 0xC2u)
    {
        return 1u;
    }

    // two
    if (_lead < 0xE0u)
    {
        return 2u;
    }

    // three
    if (_lead < 0xF0u)
    {
        return 3u;
    }

    return (_lead < 0xF5u) ? 4u : 1u;
}

/**
 * @brief Writes UTF-8 to a console as UTF-16, all of it.
 *
 * @param[in] _console  the console.
 * @param[in] _data     the text, whole sequences.
 * @param[in] _size     its length.
 * @return `true` if the console took every unit.
 */
static
bool
d_internal_cli_console_write(
    HANDLE      _console,
    const char* _data,
    size_t      _size
)
{
    size_t         units = 0u;
    wchar_t* const wide  = d_internal_cli_widen(_data,
                                                _size,
                                                &units);

    // text that is not UTF-8 goes as the code page would read it
    if (!wide)
    {
        DWORD written = 0;

        return ( (WriteFile(_console,
                            _data,
                            (DWORD)_size,
                            &written,
                            NULL) != 0) &&
                 (written == (DWORD)_size) );
    }

    size_t at = 0u;
    bool   ok = true;

    // the console may take fewer units than it was given
    while ( (ok) &&
            (at < units) )
    {
        DWORD wrote = 0;

        ok = ( (WriteConsoleW(_console,
                              wide + at,
                              (DWORD)(units - at),
                              &wrote,
                              NULL) != 0) &&
               (wrote > 0u) );
        at += (size_t)wrote;
    }

    D_INTERNAL_CLI_FREE(wide);

    return ok;
}

#endif  // D_INTERNAL_CLI_CONSOLE_WIDE

#if (D_INTERNAL_CLI_CONSOLE_WIDE == 1)

// dj_internal_cli_held / dj_internal_cli_held_size
//   variables: the start of a UTF-8 sequence a write to each standard stream
// ended in, held back until the write that finishes it.
static unsigned char dj_internal_cli_held[3][4];
static size_t        dj_internal_cli_held_size[3];

/**
 * @brief Finishes the sequence held back from a stream's last write with
 *        the first bytes of this one, and writes it.
 *
 * @param[in]  _console  the console.
 * @param[in]  _which    the stream, a dj_cli_stream value.
 * @param[in]  _bytes    this write's bytes.
 * @param[in]  _size     how many.
 * @param[out] _used     receives how many of them it took.
 * @return 1 when the sequence was written, or none was held; 0 when this
 *         write did not finish it either, every byte now held; -1 when the
 *         console refused it.
 */
static
int
d_internal_cli_console_finish(
    HANDLE               _console,
    size_t               _which,
    const unsigned char* _bytes,
    size_t               _size,
    size_t*              _used
)
{
    unsigned char* const held = dj_internal_cli_held[_which];
    size_t* const        size = &dj_internal_cli_held_size[_which];

    *_used = 0u;

    // nothing held
    if (*size == 0u)
    {
        return 1;
    }

    const size_t need = d_internal_cli_utf8_length(held[0]);

    // the sequence's bytes, as many as this write has
    while ( (*size < need) &&
            (*_used < _size) )
    {
        held[(*size)++] = _bytes[(*_used)++];
    }

    // still short: kept for the next write
    if (*size < need)
    {
        return 0;
    }

    *size = 0u;

    return d_internal_cli_console_write(_console,
                                        (const char*)held,
                                        need)
           ? 1
           : -1;
}

/**
 * @brief Holds back the start of a UTF-8 sequence the end of a write
 *        splits, for the next write to finish.
 *
 * @param[in] _which  the stream, a dj_cli_stream value.
 * @param[in] _bytes  the write's bytes.
 * @param[in] _used   where the bytes still to write begin.
 * @param[in] _size   how many bytes there are.
 * @return where the bytes to write now end.
 */
static
size_t
d_internal_cli_console_hold(
    size_t               _which,
    const unsigned char* _bytes,
    size_t               _used,
    size_t               _size
)
{
    size_t end  = _size;
    size_t back = 0u;

    // the continuation bytes at the end, at most three
    while ( (back < 3u)    &&
            (end > _used)  &&
            ((_bytes[end - 1u] & 0xC0u) == 0x80u) )
    {
        --end;
        ++back;
    }

    // a lead byte whose sequence is longer than what follows it
    if ( (end > _used) &&
         (d_internal_cli_utf8_length(_bytes[end - 1u]) > (back + 1u)) )
    {
        --end;
        dj_internal_cli_held_size[_which] = _size - end;
        memcpy(dj_internal_cli_held[_which],
               _bytes + end,
               _size - end);

        return end;
    }

    return _size;
}

/**
 * @brief Writes UTF-8 to a standard stream that is a console: whole
 *        sequences, as UTF-16, a sequence a write splits held back until
 *        the next.
 *
 * @param[in] _console  the console.
 * @param[in] _stream   the stream, a dj_cli_stream value.
 * @param[in] _data     the bytes.
 * @param[in] _size     how many.
 * @return `_size` when the console took them, or held them; 0 when it
 *         refused them.
 */
static
size_t
d_internal_cli_write_console(
    HANDLE      _console,
    int         _stream,
    const void* _data,
    size_t      _size
)
{
    const unsigned char* const bytes = (const unsigned char*)_data;
    size_t                     used  = 0u;
    const int                  done  =
        d_internal_cli_console_finish(_console,
                                      (size_t)_stream,
                                      bytes,
                                      _size,
                                      &used);

    // refused, or all of it held
    if (done <= 0)
    {
        return (done == 0) ? _size : 0u;
    }

    const size_t end = d_internal_cli_console_hold((size_t)_stream,
                                                   bytes,
                                                   used,
                                                   _size);

    return ( (end == used) ||
             (d_internal_cli_console_write(_console,
                                           (const char*)(bytes + used),
                                           end - used)) )
           ? _size
           : 0u;
}

/**
 * @brief Writes UTF-8 bound for a Windows console, where the stream is one:
 *        what the C runtime buffered first, then the text.
 *
 * @param[in]  _stream   a dj_cli_stream.
 * @param[in]  _file     its FILE.
 * @param[in]  _data     the bytes.
 * @param[in]  _size     their count.
 * @param[out] _written  receives the count written, where it is a console.
 * @return `true` if the stream is a console, the text then written to it.
 */
static
bool
d_internal_cli_write_if_console(
    int         _stream,
    FILE*       _file,
    const void* _data,
    size_t      _size,
    size_t*     _written
)
{
    const HANDLE console = d_internal_cli_console(_stream);

    // no console: the bytes go to the stream
    if (console == NULL)
    {
        return false;
    }

    (void)fflush(_file);
    *_written = d_internal_cli_write_console(console,
                                             _stream,
                                             _data,
                                             _size);

    return true;
}

#else

/**
 * @brief Where no console takes UTF-16: none is a console.
 *
 * @param[in]  _stream   unused.
 * @param[in]  _file     unused.
 * @param[in]  _data     unused.
 * @param[in]  _size     unused.
 * @param[out] _written  unused.
 * @return `false`.
 */
static
bool
d_internal_cli_write_if_console(
    int         _stream,
    FILE*       _file,
    const void* _data,
    size_t      _size,
    size_t*     _written
)
{
    (void)_stream;
    (void)_file;
    (void)_data;
    (void)_size;
    (void)_written;

    return false;
}

#endif  // D_INTERNAL_CLI_CONSOLE_WIDE

/*
d_cli_internal_write_stream
  A Windows console takes UTF-16, so UTF-8 bound for one is converted, a
sequence split across two writes held back until the rest arrives. Anything
else - a file, a pipe, a POSIX terminal - takes the bytes, flushed at
once, so that a diagnostic and a result written in turn reach a terminal in
that order.
*/
size_t
d_cli_internal_write_stream(
    int         _stream,
    const void* _data,
    size_t      _size
)
{
    // nothing to write
    if ( (!_data) ||
         (_size == 0u) )
    {
        return 0u;
    }

    d_cli_internal_binary_streams();

    FILE* const stream = (_stream == (int)D_CLI_STREAM_ERROR)
                         ? stderr
                         : stdout;
    size_t      held   = 0u;

    // a console: what the C runtime buffered first, then the text
    if (d_internal_cli_write_if_console(_stream,
                                        stream,
                                        _data,
                                        _size,
                                        &held))
    {
        return held;
    }

    const size_t written = fwrite(_data,
                                  1u,
                                  _size,
                                  stream);

    // a short write, or a flush that failed, is a failure
    if ( (fflush(stream) != 0) ||
         (written != _size) )
    {
        return (written < _size) ? written : 0u;
    }

    return written;
}

// 1.3    The environment
//------------------------------------------------------------------------------
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)

/**
 * @brief Reads a variable with _wgetenv, the environment being UTF-16: the
 *        name widened, the value narrowed into a block of the kit's.
 *
 * @param[in]  _name   the variable's name, in ASCII.
 * @param[out] _value  receives the value, or NULL when it is unset.
 * @return 0; or ENOMEM, for the name or the value.
 */
static
int
d_internal_cli_getenv_system(
    const char* _name,
    char**      _value
)
{
    wchar_t* const name = d_internal_cli_widen(_name,
                                               (size_t)-1,
                                               NULL);

    // no room for the name
    if (!name)
    {
        return ENOMEM;
    }

    const wchar_t* const value = _wgetenv(name);

    *_value = (value != NULL) ? d_internal_cli_narrow(value) : NULL;
    D_INTERNAL_CLI_FREE(name);

    return ( (value != NULL) &&
             (*_value == NULL) ) ? ENOMEM : 0;
}

#else

/**
 * @brief Reads a variable with dstdlib's d_getenv_copy, into a block of the
 *        kit's.
 *
 * @param[in]  _name   the variable's name.
 * @param[out] _value  receives the value, or NULL when it is unset.
 * @return 0; or ENOMEM.
 */
static
int
d_internal_cli_getenv_system(
    const char* _name,
    char**      _value
)
{
    size_t length = 0u;
    int    result = d_getenv_copy(_name,
                                  NULL,
                                  0u,
                                  &length);

    // set, at its length, until a copy holds it whole: the value can grow
    // between asking its length and copying it
    while (result == ERANGE)
    {
        char* const copy = (char*)D_INTERNAL_CLI_MALLOC(length + 1u);

        // no room for the value
        if (!copy)
        {
            return ENOMEM;
        }

        result = d_getenv_copy(_name,
                               copy,
                               length + 1u,
                               &length);

        // copied: the value
        if (result == 0)
        {
            *_value = copy;

            return 0;
        }

        D_INTERNAL_CLI_FREE(copy);
    }

    // unset, or a name no variable can have
    return 0;
}

#endif  // D_ENV_IS_OS_WINDOWS

/*
d_cli_internal_getenv
  _wgetenv on Windows, whose environment is UTF-16, converted; dstdlib's
d_getenv_copy elsewhere, into a block of the kit's, so the caller frees
either the same way. The name is ASCII, as every variable the kit reads is
named. A value there and not copied is the want of memory, not a variable
unset; a name the environment cannot hold is a variable unset, as getenv
answers it.
*/
int
d_cli_internal_getenv(
    const char* _name,
    char**      _value
)
{
    // nowhere to put it, or no name
    if (!_value)
    {
        return EINVAL;
    }

    *_value = NULL;

    // no name: no value
    if (!_name)
    {
        return 0;
    }

    return d_internal_cli_getenv_system(_name,
                                        _value);
}

#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)

/*
d_cli_internal_main_arguments
  The runtime's own record of what it gave main, `__argc` and `__argv`,
compared by text: MinGW's startup hands main a copy of `__argv`, not
`__argv` itself, so an address says nothing. A program built on wmain has
no `__argv`, and its arguments are its own to convert.
*/
bool
d_cli_internal_main_arguments(
    int                _argc,
    const char* const* _argv
)
{
    char** const given = __argv;

    // none to compare, or not as many
    if ( (!_argv)  ||
         (!given)  ||
         (_argc != __argc) )
    {
        return false;
    }

    // each the same text
    for (int index = 0; index < _argc; ++index)
    {
        // one that differs, or is missing from either
        if ( (!_argv[index])  ||
             (!given[index])  ||
             (strcmp(_argv[index],
                     given[index]) != 0) )
        {
            return false;
        }
    }

    return true;
}

#else

/*
d_cli_internal_main_arguments
  Never: main's arguments are converted only on Windows.
*/
bool
d_cli_internal_main_arguments(
    int                _argc,
    const char* const* _argv
)
{
    (void)_argc;
    (void)_argv;

    return false;
}

#endif  // D_ENV_IS_OS_WINDOWS

// 1.4    The program's file
//------------------------------------------------------------------------------
#if (D_ENV_CLI_EXECUTABLE == D_ENV_CLI_EXECUTABLE_ARGV) ||                     \
    (D_ENV_CLI_EXECUTABLE == D_ENV_CLI_EXECUTABLE_SOLARIS)

/**
 * @brief Tries one directory of PATH for the program: the directory, `/`
 *        and the name, which must be a file that runs.
 *
 * @param[in]  _directory  the directory; an empty one is the current.
 * @param[in]  _length     its length.
 * @param[in]  _name       the program's name.
 * @param[out] _path       receives the program's path, resolved, when it
 *                         is there.
 * @return 0 when it is there; ENOENT when it is not; ENOMEM.
 */
static
int
d_internal_cli_try_path(
    const char* _directory,
    size_t      _length,
    const char* _name,
    char**      _path
)
{
    const size_t      name      = strlen(_name);
    const char* const directory = (_length > 0u) ? _directory : ".";
    const size_t      length    = (_length > 0u) ? _length : 1u;
    char* const       whole     = (char*)D_INTERNAL_CLI_MALLOC(length +
                                                               name + 2u);
    int               result    = ENOENT;

    // no memory
    if (!whole)
    {
        return ENOMEM;
    }

    memcpy(whole,
           directory,
           length);
    whole[length] = '/';
    memcpy(whole + length + 1u,
           _name,
           name + 1u);

    // there, and it runs
    if (d_file_access(whole,
                      X_OK) == 0)
    {
        *_path = d_path_resolve(whole,
                                NULL,
                                0u);
        result = (*_path != NULL) ? 0 : ENOENT;
    }

    D_INTERNAL_CLI_FREE(whole);

    return result;
}

/**
 * @brief Works out the program's file from `argv[0]`: resolved where it
 *        names a directory, and looked for along PATH where it does not.
 *
 * @param[in]  _argv0  the program's `argv[0]`.
 * @param[out] _path   receives the path, to be freed with
 *                     D_INTERNAL_CLI_FREE.
 * @return 0, or an errno value.
 */
static
int
d_internal_cli_executable_argv(
    const char* _argv0,
    char**      _path
)
{
    // nothing to work from
    if ( (!_argv0) ||
         (_argv0[0] == '\0') )
    {
        return ENOENT;
    }

    // a path: resolve it
    if (strchr(_argv0,
               '/') != NULL)
    {
        *_path = d_path_resolve(_argv0,
                                NULL,
                                0u);

        return (*_path != NULL) ? 0 : ENOENT;
    }

    char*       search = NULL;
    const int   read   = d_cli_internal_getenv("PATH",
                                               &search);
    const char* at     = search;
    int         result = (read == ENOMEM) ? ENOMEM : ENOENT;

    // each directory of PATH in turn, until the program is found
    while ( (at != NULL) &&
            (result == ENOENT) )
    {
        const char* const end = strchr(at,
                                       ':');

        result = d_internal_cli_try_path(at,
                                         (end != NULL) ? (size_t)(end - at)
                                                       : strlen(at),
                                         _argv0,
                                         _path);
        at     = (end != NULL) ? (end + 1) : NULL;
    }

    D_INTERNAL_CLI_FREE(search);

    return result;
}

#endif  // D_ENV_CLI_EXECUTABLE_ARGV || D_ENV_CLI_EXECUTABLE_SOLARIS

#if (D_ENV_CLI_EXECUTABLE == D_ENV_CLI_EXECUTABLE_WINDOWS)

/**
 * @brief The program's file as Windows says it: GetModuleFileNameW, its
 *        buffer grown until the name fits.
 *
 * @param[out] _path  receives the path, in UTF-8.
 * @return 0, ENOENT or ENOMEM.
 */
static
int
d_internal_cli_executable_system(
    char** _path
)
{
    DWORD    room   = MAX_PATH;
    DWORD    length = 0u;
    wchar_t* wide   = NULL;

    // grow until the name fits
    for (;;)
    {
        wchar_t* const grown = (wchar_t*)D_INTERNAL_CLI_REALLOC(
                                   wide,
                                   (size_t)room * sizeof(wchar_t));

        // no memory
        if (!grown)
        {
            D_INTERNAL_CLI_FREE(wide);

            return ENOMEM;
        }

        wide   = grown;
        length = GetModuleFileNameW(NULL,
                                    wide,
                                    room);

        // failed, or fitted
        if ( (length == 0u) ||
             (length < room) )
        {
            break;
        }

        room *= 2u;
    }

    *_path = (length > 0u) ? d_internal_cli_narrow(wide) : NULL;
    D_INTERNAL_CLI_FREE(wide);

    // a name the system gave, and no room to convert it
    return (*_path != NULL) ? 0 : (length > 0u) ? ENOMEM : ENOENT;
}

#elif (D_ENV_CLI_EXECUTABLE == D_ENV_CLI_EXECUTABLE_PROC)

/**
 * @brief The program's file as the process file system says it: the link
 *        D_ENV_CLI_EXECUTABLE_LINK, read into a buffer grown until it fits.
 *
 * @param[out] _path  receives the path.
 * @return 0, ENOENT when the process file system is not mounted, or ENOMEM.
 */
static
int
d_internal_cli_executable_system(
    char** _path
)
{
    size_t room = 256u;
    char*  text = NULL;

    // grow until the link fits
    for (;;)
    {
        char* const grown = (char*)D_INTERNAL_CLI_REALLOC(text,
                                                          room);

        // no memory
        if (!grown)
        {
            D_INTERNAL_CLI_FREE(text);

            return ENOMEM;
        }

        text = grown;

        const ssize_t length = readlink(D_ENV_CLI_EXECUTABLE_LINK,
                                        text,
                                        room);

        // no link: the process file system is not mounted
        if (length < 0)
        {
            D_INTERNAL_CLI_FREE(text);

            return ENOENT;
        }

        // the link fits: the path
        if ((size_t)length < room)
        {
            text[length] = '\0';
            *_path       = text;

            return 0;
        }

        room *= 2u;
    }
}

#elif (D_ENV_CLI_EXECUTABLE == D_ENV_CLI_EXECUTABLE_MACOS)

/**
 * @brief The program's file as dyld says it, resolved.
 *
 * @param[out] _path  receives the path.
 * @return 0, ENOENT or ENOMEM.
 */
static
int
d_internal_cli_executable_system(
    char** _path
)
{
    uint32_t room = 0u;

    (void)_NSGetExecutablePath(NULL,
                               &room);

    char* const text = (char*)D_INTERNAL_CLI_MALLOC((size_t)room + 1u);

    // no room, or no answer
    if (!text)
    {
        return ENOMEM;
    }

    // the path, into the room asked for
    if (_NSGetExecutablePath(text,
                             &room) != 0)
    {
        D_INTERNAL_CLI_FREE(text);

        return ENOENT;
    }

    *_path = d_path_resolve(text,
                            NULL,
                            0u);
    D_INTERNAL_CLI_FREE(text);

    return (*_path != NULL) ? 0 : ENOENT;
}

#elif (D_ENV_CLI_EXECUTABLE == D_ENV_CLI_EXECUTABLE_SYSCTL)

/**
 * @brief The program's file as the kernel says it: KERN_PROC_PATHNAME, its
 *        length asked first.
 *
 * @param[out] _path  receives the path.
 * @return 0, ENOENT or ENOMEM.
 */
static
int
d_internal_cli_executable_system(
    char** _path
)
{
    int    request[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PATHNAME, -1 };
    size_t room       = 0u;

    // how long, then the path
    if (sysctl(request,
               4u,
               NULL,
               &room,
               NULL,
               0u) != 0)
    {
        return ENOENT;
    }

    char* const text = (char*)D_INTERNAL_CLI_MALLOC(room + 1u);

    // no memory
    if (!text)
    {
        return ENOMEM;
    }

    // the path, into the room asked for
    if (sysctl(request,
               4u,
               text,
               &room,
               NULL,
               0u) != 0)
    {
        D_INTERNAL_CLI_FREE(text);

        return ENOENT;
    }

    text[room] = '\0';
    *_path     = text;

    return 0;
}

#endif  // D_ENV_CLI_EXECUTABLE

/*
d_cli_internal_executable
  The system's own answer, where it has one, and `argv[0]` where it has
none: the implementation is chosen whole, a function each.
*/
int
d_cli_internal_executable(
    const char* _argv0,
    char**      _path
)
{
    *_path = NULL;

#if (D_ENV_CLI_EXECUTABLE == D_ENV_CLI_EXECUTABLE_SOLARIS)
    const char* const name = getexecname();

    // relative to where the process started, as argv[0] would be
    return d_internal_cli_executable_argv((name != NULL) ? name : _argv0,
                                          _path);
#elif (D_ENV_CLI_EXECUTABLE == D_ENV_CLI_EXECUTABLE_ARGV)
    return d_internal_cli_executable_argv(_argv0,
                                          _path);
#else
    (void)_argv0;

    return d_internal_cli_executable_system(_path);
#endif
}

#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)

/*
d_cli_internal_directory_end
  Both separators Windows takes, `/` and `\`: the later of the two.
*/
const char*
d_cli_internal_directory_end(
    const char* _path
)
{
    const char* const slash = strrchr(_path,
                                      '/');
    const char* const back  = strrchr(_path,
                                      '\\');

    return ( (back != NULL) &&
             ( (slash == NULL) ||
               (back > slash) ) )
           ? back
           : slash;
}

/*
d_cli_internal_stem_length
  The last four bytes against `.exe`, each letter folded to lower case, as
Windows matches a file's name without regard to case.
*/
size_t
d_cli_internal_stem_length(
    const char* _file
)
{
    const size_t length = strlen(_file);

    // `.exe`, in any case, is not part of the name
    return ( (length > 4u)                           &&
             (_file[length - 4u] == '.')             &&
             ( (_file[length - 3u] | 0x20) == 'e' )  &&
             ( (_file[length - 2u] | 0x20) == 'x' )  &&
             ( (_file[length - 1u] | 0x20) == 'e' ) )
           ? (length - 4u)
           : length;
}

#else

/*
d_cli_internal_directory_end
  POSIX's one separator, `/`.
*/
const char*
d_cli_internal_directory_end(
    const char* _path
)
{
    return strrchr(_path,
                   '/');
}

/*
d_cli_internal_stem_length
  The whole name: no suffix marks a program's file here.
*/
size_t
d_cli_internal_stem_length(
    const char* _file
)
{
    return strlen(_file);
}

#endif  // D_ENV_IS_OS_WINDOWS

// 1.5    Modules
//------------------------------------------------------------------------------
#if (D_ENV_CLI_MODULES == D_ENV_CLI_MODULES_DLOPEN)

/**
 * @brief Opens a module with dlopen: RTLD_NOW, so a module missing a symbol
 *        is refused here rather than when a call reaches it, and
 *        RTLD_LOCAL, so its symbols resolve nothing loaded after it.
 *
 * @param[in]     _path    the module's file.
 * @param[out]    _module  receives the module.
 * @param[in,out] _why     dlerror's words, on failure; may be NULL.
 * @return D_ARG_OK, or D_ARG_ERROR_FILE.
 */
static
int
d_internal_cli_open_system(
    const char*           _path,
    void**                _module,
    struct dj_arg_buffer* _why
)
{
    *_module = dlopen(_path,
                      RTLD_NOW | RTLD_LOCAL);

    // dlerror's words say why
    if ( (*_module == NULL) &&
         (_why != NULL) )
    {
        const char* const words = dlerror();

        (void)d_arg_buffer_append_cstr(_why,
                                       (words != NULL)
                                       ? words
                                       : "it could not be loaded");
    }

    return (*_module != NULL) ? D_ARG_OK : D_ARG_ERROR_FILE;
}

#elif (D_ENV_CLI_MODULES == D_ENV_CLI_MODULES_WINDOWS)

/**
 * @brief Opens a module with LoadLibraryExW, LOAD_WITH_ALTERED_SEARCH_PATH,
 *        so the libraries it needs are looked for beside it first; its name
 *        widened, which is the one place opening it asks for memory.
 *
 * @param[in]     _path    the module's file, in UTF-8.
 * @param[out]    _module  receives the module.
 * @param[in,out] _why     why not, on failure; may be NULL.
 * @return D_ARG_OK; D_ARG_ERROR_FILE; or D_ARG_ERROR_OUT_OF_MEMORY when
 *         there was no room for the name.
 */
static
int
d_internal_cli_open_system(
    const char*           _path,
    void**                _module,
    struct dj_arg_buffer* _why
)
{
    wchar_t* const path  = d_internal_cli_widen(_path,
                                                (size_t)-1,
                                                NULL);
    const int      wrong = errno;

    // no room for the name the system takes
    if ( (!path) &&
         (wrong == ENOMEM) )
    {
        return D_ARG_ERROR_OUT_OF_MEMORY;
    }

    const bool    named  = (path != NULL);
    const HMODULE module = (named)
                           ? LoadLibraryExW(path,
                                            NULL,
                                            LOAD_WITH_ALTERED_SEARCH_PATH)
                           : NULL;
    const DWORD   code   = GetLastError();

    D_INTERNAL_CLI_FREE(path);

    // a name that is not UTF-8 names no file
    if ( (!named) &&
         (_why != NULL) )
    {
        (void)d_arg_buffer_append_cstr(_why,
                                       "its name is not UTF-8");
    }
    else if ( (!module) &&
              (_why != NULL) )
    {
        // the system's code says why another was not loaded
        (void)d_arg_buffer_printf(_why,
                                  "it could not be loaded (Windows error "
                                  "%lu)",
                                  (unsigned long)code);
    }

    *_module = (void*)module;

    return (module != NULL) ? D_ARG_OK : D_ARG_ERROR_FILE;
}

#else

/**
 * @brief Where there are no modules: says so.
 *
 * @param[in]     _path    unused.
 * @param[out]    _module  unused.
 * @param[in,out] _why     why not; may be NULL.
 * @return D_ARG_ERROR_FILE.
 */
static
int
d_internal_cli_open_system(
    const char*           _path,
    void**                _module,
    struct dj_arg_buffer* _why
)
{
    (void)_path;
    (void)_module;

    // why, where it is asked for
    if (_why != NULL)
    {
        (void)d_arg_buffer_append_cstr(_why,
                                       "this system has no loadable "
                                       "modules");
    }

    return D_ARG_ERROR_FILE;
}

#endif  // D_ENV_CLI_MODULES

/*
d_cli_internal_module_open
  The system's own way of opening a module, as env_cli.h selects it.
*/
int
d_cli_internal_module_open(
    const char*           _path,
    void**                _module,
    struct dj_arg_buffer* _why
)
{
    *_module = NULL;

    return d_internal_cli_open_system(_path,
                                      _module,
                                      _why);
}

#if (D_ENV_CLI_MODULES == D_ENV_CLI_MODULES_DLOPEN)

/*
d_cli_internal_module_entry
  dlsym gives an object pointer, copied into the function pointer it is,
which POSIX guarantees can hold it and ISO C forbids casting to.
*/
dj_cli_plugin_entry_fn
d_cli_internal_module_entry(
    void* _module
)
{
    dj_cli_plugin_entry_fn entry = NULL;

    D_STATIC_ASSERT(sizeof(void*) == sizeof(entry),
                    "a data pointer must hold a function pointer for dlsym");

    // no module
    if (!_module)
    {
        return NULL;
    }

    void* const symbol = dlsym(_module,
                               D_CLI_PLUGIN_ENTRY_NAME);

    // copied, since ISO C has no cast from one to the other
    if (symbol != NULL)
    {
        memcpy(&entry,
               &symbol,
               sizeof(entry));
    }

    return entry;
}

#elif (D_ENV_CLI_MODULES == D_ENV_CLI_MODULES_WINDOWS)

/*
d_cli_internal_module_entry
  GetProcAddress gives a FARPROC, copied into the function pointer it is.
*/
dj_cli_plugin_entry_fn
d_cli_internal_module_entry(
    void* _module
)
{
    dj_cli_plugin_entry_fn entry = NULL;

    D_STATIC_ASSERT(sizeof(FARPROC) == sizeof(entry),
                    "FARPROC and the entry point must be one size");

    // no module
    if (!_module)
    {
        return NULL;
    }

    const FARPROC symbol = GetProcAddress((HMODULE)_module,
                                          D_CLI_PLUGIN_ENTRY_NAME);

    // found
    if (symbol != NULL)
    {
        memcpy(&entry,
               &symbol,
               sizeof(entry));
    }

    return entry;
}

#else

/*
d_cli_internal_module_entry
  None: there are no modules.
*/
dj_cli_plugin_entry_fn
d_cli_internal_module_entry(
    void* _module
)
{
    (void)_module;

    return NULL;
}

#endif  // D_ENV_CLI_MODULES

/*
d_cli_internal_module_close
  dlclose or FreeLibrary.
*/
void
d_cli_internal_module_close(
    void* _module
)
{
    // nothing open
    if (!_module)
    {
        return;
    }

#if (D_ENV_CLI_MODULES == D_ENV_CLI_MODULES_DLOPEN)
    (void)dlclose(_module);
#elif (D_ENV_CLI_MODULES == D_ENV_CLI_MODULES_WINDOWS)
    (void)FreeLibrary((HMODULE)_module);
#endif

    return;
}

// 1.6    Errors and files
//------------------------------------------------------------------------------
/*
d_cli_internal_error_text
  string_fn's d_strerror_r, into the caller's buffer: the system's words,
whole, or "unknown error" where they do not fit or there is no buffer.
*/
const char*
d_cli_internal_error_text(
    int    _errnum,
    char*  _buffer,
    size_t _size
)
{
    // the system's words, whole
    if ( (_buffer != NULL) &&
         (d_strerror_r(_errnum,
                       _buffer,
                       _size) == 0) )
    {
        return _buffer;
    }

    return "unknown error";
}

/*
d_cli_internal_mode_kind
  S_ISREG and S_ISDIR, or the runtime's _S_IFMT bits on Windows.
*/
int
d_cli_internal_mode_kind(
    uint32_t _mode
)
{
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    const uint32_t kind = _mode & (uint32_t)_S_IFMT;

    return (kind == (uint32_t)_S_IFREG) ? 1
         : (kind == (uint32_t)_S_IFDIR) ? 2
                                        : 0;
#else
    const mode_t mode = (mode_t)_mode;

    return (S_ISREG(mode)) ? 1
         : (S_ISDIR(mode)) ? 2
                           : 0;
#endif
}

// 1.7    Privileges
//------------------------------------------------------------------------------
#if defined(D_TESTING)
#if (D_TESTING == 1)
// dj_internal_cli_system_pretend
//   variable, testing builds: the answer d_cli_internal_privileged gives
// instead of the system's, or -1 for the system's.
static int dj_internal_cli_system_pretend = -1;

/*
d_cli_internal_privileged_pretend
  0 or 1 from now on; -1, the system's answer again.
*/
void
d_cli_internal_privileged_pretend(
    int _answer
)
{
    dj_internal_cli_system_pretend = ( (_answer == 0) ||
                                       (_answer == 1) )
                                     ? _answer
                                     : -1;

    return;
}

/**
 * @brief The test's pretence, where it set one.
 *
 * @return 0 or 1; -1 for the system's answer.
 */
static
int
d_internal_cli_system_pretence(void)
{
    return dj_internal_cli_system_pretend;
}

#else

/**
 * @brief Where no test can pretend: the system's answer.
 *
 * @return -1.
 */
static
int
d_internal_cli_system_pretence(void)
{
    return -1;
}

#endif  // D_TESTING

#else

/**
 * @brief Where no test can pretend: the system's answer.
 *
 * @return -1.
 */
static
int
d_internal_cli_system_pretence(void)
{
    return -1;
}

#endif  // defined(D_TESTING)

/**
 * @brief Asks the system whether the run has privileges its caller lacks.
 *
 * @return `true` if it has.
 *
 * AT_SECURE where the C library gives it, which counts capabilities too;
 * issetugid on the BSDs and Apple's; else the real IDs against the
 * effective ones; never on Windows, where no caller's elevation is
 * inherited.
 */
static
bool
d_internal_cli_system_privileged(void)
{
#if ( (D_ENV_CLI_PRIVILEGE == D_ENV_CLI_PRIVILEGE_AUXVAL) &&                  \
      (D_INTERNAL_CLI_SYSTEM_AUXVAL == 1) )
    return (getauxval(AT_SECURE) != 0ul);
#elif (D_ENV_CLI_PRIVILEGE == D_ENV_CLI_PRIVILEGE_ISSETUGID)
    return (issetugid() != 0);
#elif ( (D_ENV_CLI_PRIVILEGE == D_ENV_CLI_PRIVILEGE_IDS) ||                   \
        (D_ENV_CLI_PRIVILEGE == D_ENV_CLI_PRIVILEGE_AUXVAL) )
    return ( (getuid() != geteuid()) ||
             (getgid() != getegid()) );
#else
    return false;
#endif
}

/*
d_cli_internal_privileged
  A test's pretence, where it set one; else the system's answer.
*/
bool
d_cli_internal_privileged(void)
{
    const int pretence = d_internal_cli_system_pretence();

    // a test's pretence, where it set one
    if (pretence >= 0)
    {
        return (pretence == 1);
    }

    return d_internal_cli_system_privileged();
}
