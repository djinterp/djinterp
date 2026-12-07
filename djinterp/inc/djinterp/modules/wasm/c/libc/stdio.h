/*******************************************************************************
* djinterp [c][wasm]                                                     stdio.h
*
* Formatting into a buffer, and two streams, for a wasm32 build. Everything
* is formatted here, reals exactly: every digit of %f, %e, %g and %a is the
* double's own, at any precision, rounded half to even, as glibc writes it
* (a library built with D_CFG_WASM_REALS_HOST asks the host instead).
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
*   None.
*
* CONFIGURATION
* -------------
*   D_CFG_WASM_REALS, given to the library's own build with -D (build.sh's
* FLAGs, wasm.mk's DJINTERP_WASM_LIBC_FLAGS): D_CFG_WASM_REALS_C, the
* default, writes reals in C; D_CFG_WASM_REALS_HOST asks the host.
*
*
* path:      /inc/djinterp/modules/wasm/c/libc/stdio.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.30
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
int
snprintf(
    char*       _buffer,
    size_t      _capacity,
    const char* _format,
    ...
);
int
vsnprintf(
    char*       _buffer,
    size_t      _capacity,
    const char* _format,
    va_list     _args
);
int
sprintf(
    char*       _buffer,
    const char* _format,
    ...
);
int
vsprintf(
    char*       _buffer,
    const char* _format,
    va_list     _args
);

// to a stream
int
fprintf(
    FILE*       _stream,
    const char* _format,
    ...
);
int
vfprintf(
    FILE*       _stream,
    const char* _format,
    va_list     _args
);
int
printf(
    const char* _format,
    ...
);
int
vprintf(
    const char* _format,
    va_list     _args
);
int
fputc(
    int   _c,
    FILE* _stream
);
int
putc(
    int   _c,
    FILE* _stream
);
int
putchar(
    int _c
);
int
fputs(
    const char* _text,
    FILE*       _stream
);
int
puts(
    const char* _text
);
size_t
fwrite(
    const void* _data,
    size_t      _size,
    size_t      _count,
    FILE*       _stream
);
int
fflush(
    FILE* _stream
);
int
ferror(
    FILE* _stream
);
int
feof(
    FILE* _stream
);
void
clearerr(
    FILE* _stream
);

// files the host holds, to read
FILE*
fopen(
    const char* _name,
    const char* _mode
);
FILE*
freopen(
    const char* _name,
    const char* _mode,
    FILE*       _stream
);
int
fclose(
    FILE* _stream
);
size_t
fread(
    void*  _data,
    size_t _size,
    size_t _count,
    FILE*  _stream
);
int
fgetc(
    FILE* _stream
);
int
getc(
    FILE* _stream
);
int
ungetc(
    int   _c,
    FILE* _stream
);
char*
fgets(
    char* _text,
    int   _size,
    FILE* _stream
);
int
fseek(
    FILE* _stream,
    long  _offset,
    int   _whence
);
long
ftell(
    FILE* _stream
);
void
rewind(
    FILE* _stream
);
int
remove(
    const char* _name
);
int
rename(
    const char* _old,
    const char* _new
);
FILE*
tmpfile(void);

#ifdef __cplusplus
}
#endif  // __cplusplus

#endif  // DJINTERP_C_WASM_LIBC_STDIO_H
