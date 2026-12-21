/*******************************************************************************
* djinterp [wasm]                                                         host.h
*
*   The host's imports: the five functions a module whose only system is its
* host may call, from the module "env", and the reader that takes option_env's
* environment through one of them. They exist only where env names such a
* module (D_ENV_OS_FLAG_WASM_HOST); natively, and under WASI or Emscripten,
* nothing here is declared, and C's stdio and getenv are that system's.
*   Every host supplies all five, since a module that imports one its host
* lacks cannot start; build/wasm/js/host.mjs gives each a default.
* imports.txt lists them, as the link's allow-list.
*   The rules every import keeps: it is called only from a module's exported
* call, never while the module is instantiated; one thread; a pointer is
* valid for the call alone; names and values pass as bytes.
*
*   targets:  modules on the small C library
*   requires: wasm.h (D_WASM_HAS_HOST)
*
* HOW TO USE
* ----------
*   Call them as functions; the small C library already does, for stdio,
* getenv, files and time. For option_env's environment, name the reader:
*
*     -DD_CFG_OPTION_ENV_GETENV=d_wasm_getenv
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A host's own defaults
* decide what each import does.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/wasm/c/host.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_WASM_HOST_H
#define DJINTERP_C_WASM_HOST_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "./wasm.h"  // D_WASM_HAS_HOST
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t, int64_t, uint32_t

#if D_WASM_HAS_HOST


D_EXTERN_C_BEGIN

// D_WASM_HOST_IMPORT
//   macro: marks the function declared after it as the host's _name, from
// the module "env".
#define D_WASM_HOST_IMPORT(_name)                                              \
    __attribute__((import_module("env"), import_name(#_name)))

/**
 * @brief Writes bytes to one of the host's streams. It never blocks, and
 *        passes the bytes as given.
 *
 * @param[in] _stream  1 for standard output, 2 for standard error.
 * @param[in] _bytes   the bytes.
 * @param[in] _size    their count.
 * @return `_size` when the host took every byte; 0 to `_size` - 1 when it had
 *         nowhere to put the rest (the library reports ENOSPC); -1 for no
 *         such stream (EBADF).
 */
D_WASM_HOST_IMPORT(d_host_write)
int32_t
d_host_write(
    int32_t     _stream,
    const void* _bytes,
    uint32_t    _size
);

/**
 * @brief Copies the value of an environment variable: at most `_size` - 1
 *        bytes and a NUL, when `_size` > 0.
 *
 * @param[in]  _name   the variable's name.
 * @param[out] _value  receives the value and its NUL.
 * @param[in]  _size   `_value`'s size in bytes.
 * @return -1 when the variable is unset; otherwise its whole length without
 *         the NUL, which is `_size` or more when the copy was cut short (ask
 *         again with that length and one).
 */
D_WASM_HOST_IMPORT(d_host_getenv)
int32_t
d_host_getenv(
    const char* _name,
    char*       _value,
    uint32_t    _size
);

/**
 * @brief Copies bytes of a file the host holds. A module writes no files.
 *
 * @param[in]  _name    the file's name, as the host holds it.
 * @param[in]  _offset  the byte to start from.
 * @param[out] _bytes   receives the bytes.
 * @param[in]  _size    the most bytes to copy.
 * @return the count copied, 0 at the file's end; -1 when the host has no such
 *         file (ENOENT), -2 when it holds no files at all (ENOSYS).
 */
D_WASM_HOST_IMPORT(d_host_read)
int32_t
d_host_read(
    const char* _name,
    uint32_t    _offset,
    void*       _bytes,
    uint32_t    _size
);

/**
 * @brief Reads one of the host's clocks. Never fed to a hash.
 *
 * @param[in] _which  0 for the real time, 1 for the monotonic count.
 * @return for 0, nanoseconds since 1970-01-01 00:00 UTC; for 1, nanoseconds
 *         from an unspecified start; -1 when the host has no such clock
 *         (ENOSYS).
 */
D_WASM_HOST_IMPORT(d_host_clock)
int64_t
d_host_clock(
    int32_t _which
);

/**
 * @brief Says why the module stops, just before it traps. It returns, and the
 *        caller then traps.
 *
 * @param[in] _why   the reason, as text not ended by a NUL.
 * @param[in] _size  its length in bytes.
 */
D_WASM_HOST_IMPORT(d_host_abort)
void
d_host_abort(
    const char* _why,
    uint32_t    _size
);

/**
 * @brief Reads an environment variable through d_host_getenv: option_env's
 *        environment reader.
 *
 * @param[in]  _context  unused.
 * @param[in]  _name     the variable's name; `NULL` reads as unset.
 * @param[out] _value    receives the value and its NUL; may be `NULL` to ask
 *                       for the length alone.
 * @param[in]  _size     `_value`'s size in bytes.
 * @param[out] _length   receives the value's length, without the NUL; may be
 *                       `NULL`.
 * @return 1 with the value in `_value`; 0 when the variable is unset; -1 when
 *         `_value` cannot hold it and its NUL, with `*_length` its length, so
 *         that a caller allocates `*_length` + 1.
 */
int32_t
d_wasm_getenv(
    void*       _context,
    const char* _name,
    char*       _value,
    size_t      _size,
    size_t*     _length
);

D_EXTERN_C_END

#endif  // D_WASM_HAS_HOST


#endif  // DJINTERP_C_WASM_HOST_H
