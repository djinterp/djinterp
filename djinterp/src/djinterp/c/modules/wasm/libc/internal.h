/*******************************************************************************
* djinterp [c][wasm]                                                  internal.h
*
* What the library's sources share and a program never sees: the host's
* imports, as the library calls them, and the few functions one source
* gives another.
*   Each import comes from the module "env", and is listed in imports.txt,
* the link's allow-list. The library calls none of them while a module is
* being instantiated: it has no start function and no static initializer
* that calls out, so an import is first called from a program's first
* exported call.
*
*
* path:      /src/djinterp/c/modules/wasm/libc/internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.11.18
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_INTERNAL_H
#define DJINTERP_C_WASM_LIBC_INTERNAL_H 1

#include <stddef.h>  // size_t
#include <stdint.h>  // int32_t, int64_t, uint32_t
#include <stdio.h>   // FILE


//==============================================================================
// 1.  THE HOST'S IMPORTS
//==============================================================================

#define D_LIBC_HOST_IMPORT(name)                                               \
    __attribute__((import_module("env"), import_name(#name)))

// writes _size bytes to the host's stream _stream (1 standard output, 2
// standard error); returns _size when the host took them all, fewer when it
// had nowhere to put the rest, and -1 for no such stream
D_LIBC_HOST_IMPORT(d_host_write)
int32_t d_host_write(int32_t     _stream,
                     const void* _bytes,
                     uint32_t    _size);

// copies the value of the environment variable _name into _value, at most
// _size - 1 bytes and a NUL; returns -1 when it is unset, and otherwise its
// whole length, which is _size or more when the copy was cut short
D_LIBC_HOST_IMPORT(d_host_getenv)
int32_t d_host_getenv(const char* _name,
                      char*       _value,
                      uint32_t    _size);

// a clock's nanoseconds: 0 the real time since 1970-01-01 00:00 UTC, 1 a
// monotonic count from an unspecified start; -1 when the host has no such
// clock
D_LIBC_HOST_IMPORT(d_host_clock)
int64_t d_host_clock(int32_t _which);

// says why the module stops, just before it traps
D_LIBC_HOST_IMPORT(d_host_abort)
void    d_host_abort(const char* _why,
                     uint32_t    _size);

// writes a real as printf's conversion _conv would, with _precision (-1 for
// the default) and the flags '+' (1), ' ' (2) and '#' (4); returns the
// length it would have written
D_LIBC_HOST_IMPORT(gt_host_format_real)
int     gt_host_format_real(double _value,
                            int    _conv,
                            int    _precision,
                            int    _flags,
                            char*  _out,
                            int    _capacity);

// reads a real as strtod does; _consumed gets the characters read, 0 for
// none, and _range 1 when the value overflowed or underflowed
D_LIBC_HOST_IMPORT(gt_host_strtod)
double  gt_host_strtod(const char* _text,
                       int*        _consumed,
                       int*        _range);


//==============================================================================
// 2.  BETWEEN THE LIBRARY'S SOURCES
//==============================================================================

// stdio.c: writes _size bytes to _stream, and returns how many the host
// took; fewer than _size sets the stream's error and errno
size_t d_libc_write(FILE*       _stream,
                    const void* _bytes,
                    size_t      _size);

// stdlib.c: tells the host why, then traps
__attribute__((noreturn)) void d_libc_stop(const char* _why,
                                           size_t      _size);


#endif  // DJINTERP_C_WASM_LIBC_INTERNAL_H
