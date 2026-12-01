/*******************************************************************************
* djinterp [c][wasm]                                                     stdio.h
*
* Formatting into a buffer, and two streams, for a wasm32 build. Everything
* is formatted here, reals exactly: every digit of %f, %e, %g and %a is the
* double's own, at any precision, rounded half to even, as glibc writes it
* (a library built with D_CFG_WASM_REALS_HOST asks the host instead).
*   The streams are standard output and standard error, written through the
* host's d_host_write. Nothing is held back: each call writes what it has,
* so fflush has nothing to do. A write the host cannot take whole sets the
* stream's error, and errno to ENOSPC (it had nowhere to put the rest) or
* EBADF (it has no such stream). A module reads no standard input: its
* input comes through its exports, so there is no stdin.
*
*
* path:      /inc/djinterp/c/modules/wasm/libc/stdio.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.18
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_STDIO_H
#define DJINTERP_C_WASM_LIBC_STDIO_H 1

#include <stdarg.h>  // va_list
#include <stddef.h>  // size_t, NULL

#ifdef __cplusplus
extern "C" {
#endif

#define EOF (-1)

// a stream: opaque, and only ever used through a pointer
typedef struct dj_libc_stream FILE;

extern FILE* const stdout;
extern FILE* const stderr;

#define stdout (stdout)
#define stderr (stderr)

// into a buffer
int    snprintf(char* _buffer, size_t _capacity, const char* _format, ...);
int    vsnprintf(char*       _buffer,
                 size_t      _capacity,
                 const char* _format,
                 va_list     _args);

// to a stream
int    fprintf(FILE* _stream, const char* _format, ...);
int    vfprintf(FILE* _stream, const char* _format, va_list _args);
int    printf(const char* _format, ...);
int    vprintf(const char* _format, va_list _args);
int    fputc(int _c, FILE* _stream);
int    putc(int _c, FILE* _stream);
int    putchar(int _c);
int    fputs(const char* _text, FILE* _stream);
int    puts(const char* _text);
size_t fwrite(const void* _data, size_t _size, size_t _count, FILE* _stream);
int    fflush(FILE* _stream);
int    ferror(FILE* _stream);
void   clearerr(FILE* _stream);

#ifdef __cplusplus
}
#endif

#endif  // DJINTERP_C_WASM_LIBC_STDIO_H
