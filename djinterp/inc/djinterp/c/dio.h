/*******************************************************************************
* djinterp [core]                                                          dio.h
*
* Cross-platform variants of certain `stdio.h` functions.
*   Portable, safer wrappers for standard I/O: the secure formatted-input and
* formatted-output variants, bounded line input, and the stream error state.
* Stream positioning is c/filesys's: d_file_tell_stream and d_file_seek_stream,
* in filesys/file_seek.h, which d_fgetpos and d_fsetpos only wrapped (decision
* 39 of the register). The checked scanf family is the framework's
* own and the same everywhere. The secure printf and gets variants map to
* Annex K or MSVC's implementations where D_ENV_C_HAS_SCANF_S is set, and to
* the standard functions otherwise; see each contract for where the two
* differ.
*   Its fault points fail djinterp's I/O on cue, for a test of the code's
* error paths: before each file operation of c/filesys and each stream call
* here, the calling thread's fault hook is asked whether to fail it, with an
* errno value, or to make a read or a write short (section 5). The C
* library's own calls reach the same hook where a program wraps them
* (DTest's test_wrap.h).
*
* HOW TO USE
* ----------
*   Include it and call the d_ form where the <stdio.h> one would go:
* d_sscanf_s(text, "%d", &value) for checked input, d_snprintf(buffer,
* sizeof(buffer), "%s", name) for bounded output, d_fgets for a line.
* d_io_fault_set(&hook) puts a fault hook in front of the calling thread's
* I/O, and d_io_fault_set(NULL) takes it away; a test's faults (DTest's
* test_fault.h) are one.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_FAULTS (1) builds the fault points in; 0 leaves them out, so no
* operation asks a hook. env's D_ENV_C_HAS_SCANF_S chooses Annex K's or
* MSVC's secure functions where the C library has them.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/dio.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.05.19
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FORMATTED INPUT
    ---------------
    1.  The scanf family
2.  FORMATTED OUTPUT
    ----------------
    1.  The printf family
3.  CHARACTER AND STRING I/O
    ------------------------
    1.  Line and string I/O
4.  ERROR HANDLING
    --------------
    1.  Stream error state
5.  FAULT POINTS
    ------------
    1.  Configuration
         1.  D_CFG_TEST_FAULTS
         2.  D_IO_HAS_FAULTS
    2.  Operations
         1.  D_IO_OP_OPEN .. D_IO_OP_PIPE
         2.  D_IO_OP_COUNT
    3.  A call
         1.  dj_io_fault_call
    4.  The hook
         1.  dj_io_fault_hook
    5.  Setting a hook
    6.  Fault points
    7.  The fault points' macros
*/

#ifndef DJINTERP_C_DIO_H
#define DJINTERP_C_DIO_H 1

// std
#include <stdarg.h>  // va_list
#include <stdio.h>   // FILE, size_t
// djinterp
#include "./djinterp.h"  // framework root
// re_std
#include "../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64: its floor


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64

//   C linkage for everything below, so a C++ translation unit can consume this
// header and link against the C archive. Both spellings expand to nothing
// under a C compiler, so a C-only build sees no trace of them.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FORMATTED INPUT
//==============================================================================

// 1.1    The scanf family
//------------------------------------------------------------------------------
/**
 * @brief Reads formatted data from a string (sscanf equivalent).
 *
 * @param[in]  _buffer  the string to read.
 * @param[in]  _format  the format.
 * @param[out] ...      the objects receiving the fields.
 * @return the number of fields converted and assigned, or EOF on an input
 *         failure before the first conversion.
 */
int
d_sscanf(
    const char* _buffer,
    const char* _format,
    ...
);

/**
 * @brief Reads formatted data from a string, with the C11 Annex K checks
 *        (sscanf_s equivalent).
 *
 * @note The framework's own implementation, the same on every platform: each
 *       directive goes alone to the C library's vsscanf, so the conversions'
 *       syntax and locale are the library's, and the checks are this
 *       function's. Each %c, %s and %[ that is not suppressed takes two
 *       arguments: its buffer, then the buffer's size in elements as a size_t
 *       (Annex K's rsize_t). Microsoft's own sscanf_s takes an unsigned int
 *       there; a call written for it passes a size_t here instead.
 * @note A field its buffer cannot hold, terminator included, is a matching
 *       failure, never a truncation, and a %s or %[ buffer of nonzero size is
 *       left holding the empty string. A %c or %lc that meets the end of
 *       input before its width is an input failure, suppressed or not. A
 *       suppressed conversion counts as a conversion before an input failure,
 *       as the standard has it: "5" against "%*d%d" returns 0, where glibc's
 *       sscanf returns EOF. A wide conversion's width counts what the library
 *       counts: characters on glibc, bytes on musl.
 * @warning A null _buffer, _format or target, and a conversion specification
 *          the standard leaves undefined, are runtime-constraint violations:
 *          the call returns EOF and reads no further. No constraint handler
 *          is called.
 *
 * @param[in]  _buffer  the string to read.
 * @param[in]  _format  the format.
 * @param[out] ...      the objects receiving the fields, each %c, %s and %[
 *                      followed by its buffer's size in elements, a size_t.
 * @return the number of fields assigned; EOF on a runtime-constraint
 *         violation, or on an input failure before the first conversion.
 */
int
d_sscanf_s(
    const char* _buffer,
    const char* _format,
    ...
);

/**
 * @brief Reads formatted data from a string with a va_list (vsscanf
 *        equivalent).
 *
 * @param[in] _buffer  the string to read.
 * @param[in] _format  the format.
 * @param[in] _argptr  the objects receiving the fields.
 * @return the number of fields converted and assigned, or EOF on an input
 *         failure before the first conversion.
 */
int
d_vsscanf(
    const char* _buffer,
    const char* _format,
    va_list     _argptr
);

/**
 * @brief Reads formatted data from a string with a va_list, with the C11
 *        Annex K checks (vsscanf_s equivalent).
 *
 * @note Everything noted at d_sscanf_s() applies.
 *
 * @param[in] _buffer  the string to read.
 * @param[in] _format  the format.
 * @param[in] _argptr  the objects receiving the fields, with buffer sizes as
 *                     for d_sscanf_s().
 * @return the number of fields assigned; EOF on a runtime-constraint
 *         violation, or on an input failure before the first conversion.
 */
int
d_vsscanf_s(
    const char* _buffer,
    const char* _format,
    va_list     _argptr
);

/**
 * @brief Reads formatted data from a stream (fscanf equivalent).
 *
 * @param[in,out] _stream  the stream to read.
 * @param[in]     _format  the format.
 * @param[out]    ...      the objects receiving the fields.
 * @return the number of fields converted and assigned, or EOF on an input
 *         failure before the first conversion.
 */
int
d_fscanf(
    FILE*       _stream,
    const char* _format,
    ...
);

/**
 * @brief Reads formatted data from a stream, with the C11 Annex K checks
 *        (fscanf_s equivalent).
 *
 * @note Everything noted at d_sscanf_s() applies, over vfscanf. A stream is
 *       read once, so a %s or %[ is read with its width capped at its
 *       buffer's size less one, then checked for going on: a field that does
 *       has had that many characters consumed when the matching failure is
 *       reported. Where the library counts a wide conversion's width in
 *       bytes, as musl does, the cap is conservative: a multibyte field that
 *       would fit its buffer can fail.
 *
 * @param[in,out] _stream  the stream to read.
 * @param[in]     _format  the format.
 * @param[out]    ...      the objects receiving the fields, with buffer sizes
 *                         as for d_sscanf_s().
 * @return the number of fields assigned; EOF on a runtime-constraint
 *         violation, or on an input failure before the first conversion.
 */
int
d_fscanf_s(
    FILE*       _stream,
    const char* _format,
    ...
);


//==============================================================================
// 2.  FORMATTED OUTPUT
//==============================================================================

// 2.1    The printf family
//------------------------------------------------------------------------------
/**
 * @brief Writes formatted data to a bounded buffer (sprintf_s equivalent).
 *
 * @param[out] _buffer  the buffer to write.
 * @param[in]  _size    the size of `_buffer` in bytes, terminator included.
 * @param[in]  _format  the format.
 * @param[in]  ...      the values to format.
 * @return as d_vsprintf_s().
 */
int
d_sprintf_s(
    char*       _buffer,
    size_t      _size,
    const char* _format,
    ...
);

/**
 * @brief Writes formatted data to a bounded buffer with a va_list (vsprintf_s
 *        equivalent).
 *
 * @note where D_ENV_C_HAS_SCANF_S is not set this is vsnprintf, which
 *       truncates the output where vsprintf_s would report the overflow.
 *
 * @param[out] _buffer  the buffer to write.
 * @param[in]  _size    the size of `_buffer` in bytes, terminator included.
 * @param[in]  _format  the format.
 * @param[in]  _argptr  the values to format.
 * @return with vsprintf_s, the number of characters written, excluding the
 *         terminator, or -1 on failure: for a NULL `_buffer` or a `_size`
 *         of 0, and, with `_buffer` emptied, for output longer than
 *         `_size` - 1 characters or that cannot be formatted (vsprintf_s
 *         is given none of these); with the vsnprintf fallback, the length
 *         the full output would have had.
 */
int
d_vsprintf_s(
    char*       _buffer,
    size_t      _size,
    const char* _format,
    va_list     _argptr
);

/**
 * @brief Writes formatted data to a bounded buffer (snprintf equivalent).
 *
 * @param[out] _buffer  the buffer to write.
 * @param[in]  _size    the size of `_buffer` in bytes, terminator included.
 * @param[in]  _format  the format.
 * @param[in]  ...      the values to format.
 * @return as d_vsnprintf().
 */
int
d_snprintf(
    char*       _buffer,
    size_t      _size,
    const char* _format,
    ...
);

/**
 * @brief Writes formatted data to a bounded buffer with a va_list (vsnprintf
 *        equivalent).
 *
 * @note under MSVC before Visual Studio 2015 this is _vsnprintf, which returns
 *       -1 and leaves the buffer unterminated when the output does not fit.
 *
 * @param[out] _buffer  the buffer to write.
 * @param[in]  _size    the size of `_buffer` in bytes, terminator included.
 * @param[in]  _format  the format.
 * @param[in]  _argptr  the values to format.
 * @return the length the full output would have had, excluding the terminator,
 *         or a negative value on an encoding error.
 */
int
d_vsnprintf(
    char*       _buffer,
    size_t      _size,
    const char* _format,
    va_list     _argptr
);

/**
 * @brief Measures what a format would expand to, without writing it.
 *
 * @note It formats a copy of `_argptr`, which the caller can then pass on
 *       unread; under MSVC before Visual Studio 2015, whose _vsnprintf cannot
 *       measure, it asks _vscprintf.
 *
 * @param[in] _format  the format.
 * @param[in] _argptr  the values to format.
 * @return the expansion's length, excluding the terminator; a negative value
 *         when the format cannot be expanded.
 */
int
d_vformat_length(
    const char* _format,
    va_list     _argptr
);

/**
 * @brief Formats onto the heap, the storage made to fit (vasprintf
 *        equivalent).
 *
 * @param[out] _out     receives the text, terminated, to be given back with
 *                      free(); NULL on failure. Not NULL itself.
 * @param[in]  _format  the format.
 * @param[in]  _argptr  the values to format.
 * @return the text's length, excluding the terminator; -1 when the format
 *         cannot be expanded or the storage cannot be had, `*_out` then
 *         NULL.
 */
int
d_vasprintf(
    char**      _out,
    const char* _format,
    va_list     _argptr
);

/**
 * @brief Formats onto the heap, the storage made to fit (asprintf
 *        equivalent).
 *
 * @param[out] _out     receives the text, as d_vasprintf() gives it.
 * @param[in]  _format  the format.
 * @param[in]  ...      the values to format.
 * @return as d_vasprintf().
 */
int
d_asprintf(
    char**      _out,
    const char* _format,
    ...
);


//==============================================================================
// 3.  CHARACTER AND STRING I/O
//==============================================================================

// 3.1    Line and string I/O
//------------------------------------------------------------------------------
/**
 * @brief Reads a line from stdin into a bounded buffer (gets_s equivalent).
 *
 * @note gets_s where the C library has it: Annex K's, Microsoft's runtime,
 *       and MinGW's when it links the Universal CRT (MinGW's msvcrt has none,
 *       though it has scanf_s). Elsewhere this reads with fgets: a line
 *       longer than the buffer is then returned in parts rather than failing,
 *       the rest remaining in stdin.
 *
 * @param[out] _buffer  receives the line, without its newline.
 * @param[in]  _size    the size of `_buffer` in bytes.
 * @return `_buffer`, or `NULL` for a `NULL` `_buffer`, a zero `_size`, end of
 *         file, or a read error.
 */
char*
d_gets_s(
    char*  _buffer,
    size_t _size
);

/**
 * @brief Writes a string to a stream (fputs equivalent).
 *
 * @param[in]     _str     the string to write.
 * @param[in,out] _stream  the stream.
 * @return a non-negative value on success, or EOF on error.
 */
int
d_fputs(
    const char* _str,
    FILE*       _stream
);

/**
 * @brief Reads a line from a stream (fgets equivalent).
 *
 * @param[out]    _str     receives the line, newline included.
 * @param[in]     _num     the size of `_str` in bytes.
 * @param[in,out] _stream  the stream.
 * @return `_str`, or `NULL` at end of file or on a read error.
 */
char*
d_fgets(
    char* _str,
    int   _num,
    FILE* _stream
);


//==============================================================================
// 4.  ERROR HANDLING
//==============================================================================

// 4.1    Stream error state
//------------------------------------------------------------------------------
/**
 * @brief Prints a prefix and the description of errno to stderr (perror
 *        equivalent).
 *
 * @param[in] _s  the prefix; may be `NULL` or empty for none.
 */
void
d_perror(
    const char* _s
);

/**
 * @brief Tests a stream's end-of-file indicator (feof equivalent).
 *
 * @param[in] _stream  the stream.
 * @return nonzero if the indicator is set.
 */
int
d_feof(
    FILE* _stream
);

/**
 * @brief Tests a stream's error indicator (ferror equivalent).
 *
 * @param[in] _stream  the stream.
 * @return nonzero if the indicator is set.
 */
int
d_ferror(
    FILE* _stream
);

/**
 * @brief Clears a stream's end-of-file and error indicators (clearerr
 *        equivalent).
 *
 * @param[in,out] _stream  the stream.
 */
void
d_clearerr(
    FILE* _stream
);


//==============================================================================
// 5.  FAULT POINTS
//==============================================================================

// 5.1    Configuration
//------------------------------------------------------------------------------
// 5.1.1
// D_CFG_TEST_FAULTS
//   knob: 1, the default, builds djinterp's I/O fault points in: each file
// operation of c/filesys, and each stream call of section 3, asks the
// calling thread's fault hook (5.5) whether to fail. 0 builds them out: no
// operation asks, and a hook that is set changes nothing.
#ifndef D_CFG_TEST_FAULTS
    #define D_CFG_TEST_FAULTS 1
#endif  // D_CFG_TEST_FAULTS

// 5.1.2
// D_IO_HAS_FAULTS
//   constant: 1 when the build has its fault points, as D_CFG_TEST_FAULTS
// says.
#ifndef D_IO_HAS_FAULTS
    #if (D_CFG_TEST_FAULTS != 0)
        #define D_IO_HAS_FAULTS 1
    #else
        #define D_IO_HAS_FAULTS 0
    #endif  // D_CFG_TEST_FAULTS != 0
#endif  // D_IO_HAS_FAULTS

// 5.2    Operations
//------------------------------------------------------------------------------
// 5.2.1
// D_IO_OP_OPEN .. D_IO_OP_PIPE
//   constant: the operation a fault point names, as a hook is asked about
// it and a fault is armed for it. D_IO_OP_OPEN is opening a file, a stream
// or a directory.
#define D_IO_OP_OPEN      0

// D_IO_OP_CLOSE
//   constant: closing a file, a stream or a directory.
#define D_IO_OP_CLOSE     1

// D_IO_OP_READ
//   constant: reading a file, a stream or a directory's entries.
#define D_IO_OP_READ      2

// D_IO_OP_WRITE
//   constant: writing a file or a stream.
#define D_IO_OP_WRITE     3

// D_IO_OP_SEEK
//   constant: moving a position, or telling it.
#define D_IO_OP_SEEK      4

// D_IO_OP_SYNC
//   constant: flushing a stream, or syncing a file to its device.
#define D_IO_OP_SYNC      5

// D_IO_OP_STAT
//   constant: reading a file's status, size or mode, or whether it is there.
#define D_IO_OP_STAT      6

// D_IO_OP_RENAME
//   constant: renaming or moving a file.
#define D_IO_OP_RENAME    7

// D_IO_OP_REMOVE
//   constant: removing a file.
#define D_IO_OP_REMOVE    8

// D_IO_OP_MKDIR
//   constant: making a directory.
#define D_IO_OP_MKDIR     9

// D_IO_OP_RMDIR
//   constant: removing a directory.
#define D_IO_OP_RMDIR     10

// D_IO_OP_LINK
//   constant: making a symbolic link, or reading one.
#define D_IO_OP_LINK      11

// D_IO_OP_LOCK
//   constant: locking a file, or unlocking it.
#define D_IO_OP_LOCK      12

// D_IO_OP_TRUNCATE
//   constant: setting a file's size.
#define D_IO_OP_TRUNCATE  13

// D_IO_OP_CHMOD
//   constant: setting a file's permissions.
#define D_IO_OP_CHMOD     14

// D_IO_OP_COPY
//   constant: copying a file.
#define D_IO_OP_COPY      15

// D_IO_OP_TEMP
//   constant: making a temporary file, or its name.
#define D_IO_OP_TEMP      16

// D_IO_OP_DUP
//   constant: duplicating a descriptor.
#define D_IO_OP_DUP       17

// D_IO_OP_CHDIR
//   constant: reading the working directory, or setting it.
#define D_IO_OP_CHDIR     18

// D_IO_OP_SPACE
//   constant: reading a file system's space.
#define D_IO_OP_SPACE     19

// D_IO_OP_PIPE
//   constant: opening a pipe to a command, or closing it.
#define D_IO_OP_PIPE      20

// 5.2.2
// D_IO_OP_COUNT
//   constant: how many operations there are, one more than the last.
#define D_IO_OP_COUNT     21

// 5.3    A call
//------------------------------------------------------------------------------
// 5.3.1
// dj_io_fault_call
//   struct: one operation, as a fault point asks a hook about it and tells
// it what the operation opened or is closing. A field the operation has no
// use for is NULL, or -1 for a descriptor.
struct dj_io_fault_call
{
    int         op;      // one of D_IO_OP_*
    const char* path;    // the path it names
    const char* target;  // its second path: a rename's new name, a copy's
                         // destination, a link's target
    int         fd;      // the descriptor it works on
    const void* stream;  // the stream or directory it works on
    size_t      size;    // a read's or a write's count, which a hook may
                         // lower for a short one; 0 for other operations
};

// 5.4    The hook
//------------------------------------------------------------------------------
// 5.4.1
// dj_io_fault_hook
//   struct: what a program puts in front of djinterp's I/O to fail an
// operation on cue. Each fault point calls ask before its operation runs,
// and opened and closed follow the files the operations open, so that a hook
// can match a descriptor or a stream by the path it was opened with. Any of
// the three may be NULL. A test's faults (DTest's test_fault.h) are one.
struct dj_io_fault_hook
{
    // an errno value to fail the call with, or 0 to let it run; for a read
    // or a write, 0 with _call->size lowered makes it a short one
    int  (*ask)(void* _context, struct dj_io_fault_call* _call);
    // a file, stream or directory the call opened: its path, fd and stream
    void (*opened)(void* _context, const struct dj_io_fault_call* _call);
    // one the call is about to close: its fd and stream
    void (*closed)(void* _context, const struct dj_io_fault_call* _call);
    void* context;  // given to all three
};

// 5.5    Setting a hook
//------------------------------------------------------------------------------
/**
 * @brief Puts a fault hook in front of the calling thread's I/O, or takes it
 *        away.
 *
 * @note Where the compiler has no thread-local storage, the calling
 *       thread's hook is the process's (d_io_fault_set_process). With
 *       D_CFG_TEST_FAULTS 0 it sets nothing.
 *
 * @param[in] _hook  the hook, which must outlive its use; `NULL` for none,
 *                   so the process's or none.
 * @return the thread's hook before, or `NULL`.
 */
const struct dj_io_fault_hook*
d_io_fault_set(
    const struct dj_io_fault_hook* _hook
);

/**
 * @brief Puts a fault hook in front of the I/O of every thread without one
 *        of its own, or takes it away.
 *
 * @note Set it while no other thread does I/O, as before the threads that
 *       use it start.
 *
 * @param[in] _hook  the hook, which must outlive its use; `NULL` for none.
 * @return the process's hook before, or `NULL`.
 */
const struct dj_io_fault_hook*
d_io_fault_set_process(
    const struct dj_io_fault_hook* _hook
);

/**
 * @brief The fault hook the calling thread's I/O asks: its own, else the
 *        process's.
 *
 * @return it, or `NULL` for none.
 */
const struct dj_io_fault_hook*
d_io_fault_hook(void);

// 5.6    Fault points
//------------------------------------------------------------------------------
/**
 * @brief Asks the calling thread's fault hook whether an operation fails:
 *        what each fault point of djinterp's does before its operation, and
 *        what any other I/O layer may do before its own.
 *
 * @param[in]     _op      one of D_IO_OP_*.
 * @param[in]     _path    the path the operation names, or `NULL`.
 * @param[in]     _target  its second path, or `NULL`.
 * @param[in]     _fd      the descriptor it works on, or -1.
 * @param[in]     _stream  the stream or directory it works on, or `NULL`.
 * @param[in,out] _size    a read's or a write's count, which the hook may
 *                         lower; `NULL` for any other operation.
 * @return the errno value the operation fails with, or 0 to run it, as it
 *         is with no hook, or D_CFG_TEST_FAULTS 0.
 */
int
d_io_fault_ask(
    int         _op,
    const char* _path,
    const char* _target,
    int         _fd,
    const void* _stream,
    size_t*     _size
);

/**
 * @brief Tells the calling thread's fault hook of a file, stream or
 *        directory an operation opened.
 *
 * @param[in] _path    the path it was opened with, or `NULL`.
 * @param[in] _fd      its descriptor, or -1.
 * @param[in] _stream  its stream or directory, or `NULL`.
 */
void
d_io_fault_opened(
    const char* _path,
    int         _fd,
    const void* _stream
);

/**
 * @brief Tells the calling thread's fault hook of a file, stream or
 *        directory an operation is about to close.
 *
 * @param[in] _fd      its descriptor, or -1.
 * @param[in] _stream  its stream or directory, or `NULL`.
 */
void
d_io_fault_closed(
    int         _fd,
    const void* _stream
);

/**
 * @brief Quiets the calling thread's fault points while one of djinterp's
 *        calls does what it has already asked about at its head: the
 *        operations it makes through other calls of djinterp's are not asked
 *        about again, and are still followed (opened, closed).
 *
 * @param[in] _on  nonzero to begin a quiet stretch, 0 to end one; they nest.
 */
void
d_io_fault_quiet(
    int _on
);

/**
 * @brief Marks one of djinterp's I/O calls as under way on the calling
 *        thread, so that the C library calls it makes are not asked about
 *        again where a program wraps them (DTest's test_wrap.h).
 *
 * @return nonzero when it marked one, to hand to d_io_fault_leave.
 */
int
d_io_fault_enter(void);

/**
 * @brief Ends what d_io_fault_enter marked.
 *
 * @param[in] _entered  what d_io_fault_enter returned.
 */
void
d_io_fault_leave(
    const int* _entered
);

/**
 * @brief How many of djinterp's I/O calls are under way on the calling
 *        thread, as d_io_fault_enter marks them.
 *
 * @return the count; 0 outside every call.
 */
int
d_io_fault_depth(void);

/**
 * @brief An operation's name: "open", "close", "read" and the rest.
 *
 * @param[in] _op  one of D_IO_OP_*.
 * @return the name, or "unknown"; never `NULL`.
 */
const char*
d_io_op_name(
    int _op
);

// 5.7    The fault points' macros
//------------------------------------------------------------------------------
// D_INTERNAL_IO_FAULTED
//   macro: the errno value a fault point's operation fails with, or 0: the
// hook's answer, or 0 with fault points built out, when no argument is
// evaluated.
#if D_IO_HAS_FAULTS
    #define D_INTERNAL_IO_FAULTED(_op, _path, _target, _fd, _stream, _size)   \
        d_io_fault_ask((_op),                                                  \
                       (_path),                                                \
                       (_target),                                              \
                       (_fd),                                                  \
                       (_stream),                                              \
                       (_size))
#else
    #define D_INTERNAL_IO_FAULTED(_op, _path, _target, _fd, _stream, _size)   \
        0
#endif  // D_IO_HAS_FAULTS

// D_INTERNAL_IO_OPENED
//   macro: tells the hook of what an operation opened.
#if D_IO_HAS_FAULTS
    #define D_INTERNAL_IO_OPENED(_path, _fd, _stream)                          \
        d_io_fault_opened((_path),                                             \
                          (_fd),                                               \
                          (_stream))
#else
    #define D_INTERNAL_IO_OPENED(_path, _fd, _stream)                          \
        ((void)0)
#endif  // D_IO_HAS_FAULTS

// D_INTERNAL_IO_CLOSED
//   macro: tells the hook of what an operation is about to close.
#if D_IO_HAS_FAULTS
    #define D_INTERNAL_IO_CLOSED(_fd, _stream)                                 \
        d_io_fault_closed((_fd),                                               \
                          (_stream))
#else
    #define D_INTERNAL_IO_CLOSED(_fd, _stream)                                 \
        ((void)0)
#endif  // D_IO_HAS_FAULTS

// D_INTERNAL_IO_QUIET_BEGIN
//   macro: begins a quiet stretch (d_io_fault_quiet), where fault points are
// built in.
#if D_IO_HAS_FAULTS
    #define D_INTERNAL_IO_QUIET_BEGIN                                          \
        d_io_fault_quiet(1)
#else
    #define D_INTERNAL_IO_QUIET_BEGIN                                          \
        ((void)0)
#endif  // D_IO_HAS_FAULTS

// D_INTERNAL_IO_QUIET_END
//   macro: ends it.
#if D_IO_HAS_FAULTS
    #define D_INTERNAL_IO_QUIET_END                                            \
        d_io_fault_quiet(0)
#else
    #define D_INTERNAL_IO_QUIET_END                                            \
        ((void)0)
#endif  // D_IO_HAS_FAULTS

// D_INTERNAL_IO_FAULT_MARKS
//   constant: 1 where a djinterp I/O call marks itself under way for its
// length: an ELF target, where a program may wrap the C library's calls,
// with GCC's or Clang's cleanup attribute to end the mark however the call
// returns. Elsewhere nothing wraps the C library, and nothing is marked.
#if ( (D_IO_HAS_FAULTS)  &&                                                    \
      defined(__ELF__)   &&                                                    \
      ( defined(__GNUC__) ||                                                   \
        defined(__clang__) ) )
    #define D_INTERNAL_IO_FAULT_MARKS 1
#else
    #define D_INTERNAL_IO_FAULT_MARKS 0
#endif

// D_INTERNAL_IO_FAULT_SCOPE
//   macro: at the head of a djinterp I/O call, after its parameter checks:
// marks it under way until it returns (d_io_fault_enter), where calls are
// marked; else nothing. One to a function.
#if D_INTERNAL_IO_FAULT_MARKS
    #define D_INTERNAL_IO_FAULT_SCOPE                                          \
        const int d_internal_io_fault_mark                                     \
            __attribute__((cleanup(d_io_fault_leave))) = d_io_fault_enter()
#else
    #define D_INTERNAL_IO_FAULT_SCOPE                                          \
        ((void)0)
#endif  // D_INTERNAL_IO_FAULT_MARKS

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_DIO_H
