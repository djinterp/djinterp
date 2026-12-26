/*******************************************************************************
* djinterp [wasm]                                                        stdio.h
*
* Formatting into a buffer, and two streams, for a wasm32 build. Everything
* is formatted here, reals exactly: every digit of %f, %e, %g and %a is the
* double's own, at any precision, rounded half to even, as glibc writes it
* (a library built with D_CFG_WASM_REALS_HOST asks the host instead), and
* with L, a long double's, binary128's on wasm32, in every build (the host's
* writer has a double's precision alone).
*   Standard output and standard error are written through the host's
* d_host_write. Nothing is held back: each call writes what it has, so
* fflush has nothing to do. A write the host cannot take whole sets the
* stream's error, and errno to ENOSPC (it had nowhere to put the rest) or
* EBADF (it has no such stream). A module reads no standard input: its
* input comes through its exports, so there is no stdin.
*   Files are those the host holds, read through d_host_read and never
* written: fopen for reading, fread, fgetc, fgets, ungetc, fseek, ftell. A
* mode that writes, remove, rename and tmpfile get EROFS.
*
* HOW TO USE
* ----------
*   A unit compiled with the wasm32 kit's flags (build/wasm/build.sh
* --cflags, or wasm.mk's DJINTERP_WASM_CFLAGS) has this folder on
* -isystem, so it includes <stdio.h> as C's own; the program links the
* kit's archive, libdjinterp_wasm_libc.a.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_WASM_REALS, given to the library's own build with -D (build.sh's
* FLAGs, wasm.mk's DJINTERP_WASM_LIBC_FLAGS): D_CFG_WASM_REALS_C, the
* default, writes reals in C; D_CFG_WASM_REALS_HOST asks the host.
*
*
* requires:  C99 <--> C23
* path:      /inc/djinterp/modules/wasm/c/libc/stdio.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_STDIO_H
#define DJINTERP_C_WASM_LIBC_STDIO_H 1

#include <stdarg.h>  // va_list
#include <stddef.h>  // size_t, NULL

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

// EOF
//   constant: the end of a stream, or a failure.
#define EOF      (-1)

// SEEK_SET
//   constant: fseek's offset is from the stream's start.
#define SEEK_SET 0

// SEEK_CUR
//   constant: fseek's offset is from where the stream is.
#define SEEK_CUR 1

// SEEK_END
//   constant: fseek's offset is from the stream's end.
#define SEEK_END 2

// a stream: opaque, and only ever used through a pointer
typedef struct dj_libc_stream FILE;

extern FILE* const stdout;
extern FILE* const stderr;

// stdout
//   macro: the standard output stream, as C requires stdout to be a macro.
#define stdout (stdout)

// stderr
//   macro: the standard error stream, as C requires stderr to be a macro.
#define stderr (stderr)

// into a buffer
/**
 * @brief As C's: formats into a buffer of `_capacity` bytes, the text cut to
 *        fit and NUL-terminated.
 *
 * @param[out] _buffer    receives the text; may be `NULL` when `_capacity` is
 *                        0.
 * @param[in]  _capacity  `_buffer`'s size in bytes.
 * @param[in]  _format    the format.
 * @return the length the whole text has, without its NUL, or a negative value
 *         on an encoding error.
 */
int
snprintf(
    char*       _buffer,
    size_t      _capacity,
    const char* _format,
    ...
);

/**
 * @brief As C's: snprintf with its arguments in a va_list.
 *
 * @param[out] _buffer    receives the text; may be `NULL` when `_capacity` is
 *                        0.
 * @param[in]  _capacity  `_buffer`'s size in bytes.
 * @param[in]  _format    the format.
 * @param[in]  _args      the format's arguments.
 * @return the length the whole text has, without its NUL, or a negative value
 *         on an encoding error.
 */
int
vsnprintf(
    char*       _buffer,
    size_t      _capacity,
    const char* _format,
    va_list     _args
);

/**
 * @brief As C's: formats into a buffer assumed to have room.
 *
 * @param[out] _buffer  receives the text and its NUL.
 * @param[in]  _format  the format.
 * @return the length written, without the NUL.
 */
int
sprintf(
    char*       _buffer,
    const char* _format,
    ...
);

/**
 * @brief As C's: sprintf with its arguments in a va_list.
 *
 * @param[out] _buffer  receives the text and its NUL.
 * @param[in]  _format  the format.
 * @param[in]  _args    the format's arguments.
 * @return the length written, without the NUL.
 */
int
vsprintf(
    char*       _buffer,
    const char* _format,
    va_list     _args
);

// to a stream
/**
 * @brief As C's: formats onto a stream.
 *
 * @param[in,out] _stream  the stream.
 * @param[in]     _format  the format.
 * @return the count of bytes written, or a negative value when the stream took
 *         fewer.
 */
int
fprintf(
    FILE*       _stream,
    const char* _format,
    ...
);

/**
 * @brief As C's: fprintf with its arguments in a va_list.
 *
 * @param[in,out] _stream  the stream.
 * @param[in]     _format  the format.
 * @param[in]     _args    the format's arguments.
 * @return the count of bytes written, or a negative value when the stream took
 *         fewer.
 */
int
vfprintf(
    FILE*       _stream,
    const char* _format,
    va_list     _args
);

/**
 * @brief As C's: formats onto stdout.
 *
 * @param[in] _format  the format.
 * @return the count of bytes written, or a negative value when the stream took
 *         fewer.
 */
int
printf(
    const char* _format,
    ...
);

/**
 * @brief As C's: printf with its arguments in a va_list.
 *
 * @param[in] _format  the format.
 * @param[in] _args    the format's arguments.
 * @return the count of bytes written, or a negative value when the stream took
 *         fewer.
 */
int
vprintf(
    const char* _format,
    va_list     _args
);

/**
 * @brief As C's: writes one character to a stream.
 *
 * @param[in]     _c       the character, converted to an unsigned char.
 * @param[in,out] _stream  the stream.
 * @return the character written, or EOF with the stream's error set.
 */
int
fputc(
    int   _c,
    FILE* _stream
);

/**
 * @brief As C's: fputc.
 *
 * @param[in]     _c       the character, converted to an unsigned char.
 * @param[in,out] _stream  the stream.
 * @return the character written, or EOF with the stream's error set.
 */
int
putc(
    int   _c,
    FILE* _stream
);

/**
 * @brief As C's: fputc onto stdout.
 *
 * @param[in] _c  the character, converted to an unsigned char.
 * @return the character written, or EOF with the stream's error set.
 */
int
putchar(
    int _c
);

/**
 * @brief As C's: writes a string to a stream, without its NUL.
 *
 * @param[in]     _text    the string.
 * @param[in,out] _stream  the stream.
 * @return a nonnegative value, or EOF with the stream's error set.
 */
int
fputs(
    const char* _text,
    FILE*       _stream
);

/**
 * @brief As C's: writes a string and a newline to stdout.
 *
 * @param[in] _text  the string.
 * @return a nonnegative value, or EOF with the stream's error set.
 */
int
puts(
    const char* _text
);

/**
 * @brief As C's: writes `_count` items of `_size` bytes to a stream.
 *
 * @param[in]     _data    the items.
 * @param[in]     _size    an item's size in bytes.
 * @param[in]     _count   the count of items.
 * @param[in,out] _stream  the stream.
 * @return the count of items written whole; fewer than `_count` with the
 *         stream's error set.
 */
size_t
fwrite(
    const void* _data,
    size_t      _size,
    size_t      _count,
    FILE*       _stream
);

/**
 * @brief As C's, with nothing held back to flush.
 *
 * @param[in,out] _stream  the stream, or `NULL` for all of them.
 * @return 0.
 */
int
fflush(
    FILE* _stream
);

/**
 * @brief As C's: whether a stream's error is set.
 *
 * @param[in] _stream  the stream.
 * @return nonzero when it is set, 0 when it is not.
 */
int
ferror(
    FILE* _stream
);

/**
 * @brief As C's: whether a stream's end-of-file indicator is set.
 *
 * @param[in] _stream  the stream.
 * @return nonzero when it is set, 0 when it is not.
 */
int
feof(
    FILE* _stream
);

/**
 * @brief As C's: clears a stream's error and end-of-file indicators.
 *
 * @param[in,out] _stream  the stream.
 */
void
clearerr(
    FILE* _stream
);

// files the host holds, to read
/**
 * @brief As C's, for reading only: opens a file the host holds.
 *
 * @param[in] _name  the file's name, as the host holds it.
 * @param[in] _mode  "r" or "rb"; a mode that would write is refused.
 * @return the stream; `NULL`, with EROFS for a mode that would write, ENOENT
 *         when the host holds no such file, ENOSYS when it holds none at all.
 */
FILE*
fopen(
    const char* _name,
    const char* _mode
);

/**
 * @brief Reopens nothing: a stream is not reopened.
 *
 * @param[in] _name    unused.
 * @param[in] _mode    unused.
 * @param[in] _stream  unused.
 * @return `NULL`, with ENOSYS.
 */
FILE*
freopen(
    const char* _name,
    const char* _mode,
    FILE*       _stream
);

/**
 * @brief As C's: closes a stream and frees it; stdout and stderr stay open.
 *
 * @param[in,out] _stream  the stream.
 * @return 0, or EOF with EBADF for a `NULL` stream.
 */
int
fclose(
    FILE* _stream
);

/**
 * @brief As C's: reads `_count` items of `_size` bytes from a stream.
 *
 * @param[out]    _data    receives the items.
 * @param[in]     _size    an item's size in bytes.
 * @param[in]     _count   the count of items.
 * @param[in,out] _stream  the stream.
 * @return the count of items read whole; fewer than `_count` at the end or on
 *         an error, with the stream's indicator set.
 */
size_t
fread(
    void*  _data,
    size_t _size,
    size_t _count,
    FILE*  _stream
);

/**
 * @brief As C's: reads one character from a stream.
 *
 * @param[in,out] _stream  the stream.
 * @return the character as an unsigned char, or EOF at the end or on an error.
 */
int
fgetc(
    FILE* _stream
);

/**
 * @brief As C's: fgetc.
 *
 * @param[in,out] _stream  the stream.
 * @return the character as an unsigned char, or EOF at the end or on an error.
 */
int
getc(
    FILE* _stream
);

/**
 * @brief As C's: pushes one character back onto a stream.
 *
 * @param[in]     _c       the character.
 * @param[in,out] _stream  the stream.
 * @return `_c` as an unsigned char, or EOF when it cannot be pushed back: one
 *         byte waits at a time.
 */
int
ungetc(
    int   _c,
    FILE* _stream
);

/**
 * @brief As C's: reads a line, or as much of it as fits, from a stream.
 *
 * @param[out]    _text    receives the line, its newline and a NUL.
 * @param[in]     _size    `_text`'s size in bytes.
 * @param[in,out] _stream  the stream.
 * @return `_text`, or `NULL` at the end before any character, or on an error.
 */
char*
fgets(
    char* _text,
    int   _size,
    FILE* _stream
);

/**
 * @brief As C's: moves a stream's position.
 *
 * @param[in,out] _stream  the stream.
 * @param[in]     _offset  the offset.
 * @param[in]     _whence  SEEK_SET, SEEK_CUR or SEEK_END.
 * @return 0, or nonzero when it cannot move there.
 */
int
fseek(
    FILE* _stream,
    long  _offset,
    int   _whence
);

/**
 * @brief As C's: a stream's position.
 *
 * @param[in] _stream  the stream.
 * @return the position in bytes from the start, or -1 on an error.
 */
long
ftell(
    FILE* _stream
);

/**
 * @brief As C's: moves a stream to its start and clears its error.
 *
 * @param[in,out] _stream  the stream.
 */
void
rewind(
    FILE* _stream
);

/**
 * @brief Removes nothing: to a module, its host's files are read only.
 *
 * @param[in] _name  unused.
 * @return -1, with EROFS.
 */
int
remove(
    const char* _name
);

/**
 * @brief Renames nothing: to a module, its host's files are read only.
 *
 * @param[in] _old  unused.
 * @param[in] _new  unused.
 * @return -1, with EROFS.
 */
int
rename(
    const char* _old,
    const char* _new
);

/**
 * @brief Opens nothing: to a module, its host's files are read only.
 *
 * @return `NULL`, with EROFS.
 */
FILE*
tmpfile(void);

#ifdef __cplusplus
}
#endif  // __cplusplus


#endif  // DJINTERP_C_WASM_LIBC_STDIO_H
