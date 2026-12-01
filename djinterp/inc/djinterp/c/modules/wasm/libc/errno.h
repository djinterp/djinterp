/*******************************************************************************
* djinterp [c][wasm]                                                     errno.h
*
* errno, for a wasm32 build: one module, one thread, so a plain global.
*   The names are those djinterp's portable modules use, and their numbers
* are WASI's, so a module gives the same numbers whether it is built on this
* library or on wasi-sdk's. No code may depend on a number: natively they
* differ from one platform to the next already.
*
*
* path:      /inc/djinterp/c/modules/wasm/libc/errno.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.18
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_ERRNO_H
#define DJINTERP_C_WASM_LIBC_ERRNO_H 1

#ifdef __cplusplus
extern "C" {
#endif

extern int errno;

#define EBADF     8   // no such stream
#define EDOM      18  // an argument outside a function's domain
#define EILSEQ    25  // bytes that are not a character
#define EINTR     27  // interrupted
#define EINVAL    28  // an argument no call accepts
#define EIO       29  // the device failed
#define ENOENT    44  // no such file
#define ENOMEM    48  // no memory left to give
#define ENOSPC    51  // the host had nowhere to put the bytes
#define ENOSYS    52  // the host does not offer this
#define ENOTSUP   58  // not supported
#define EOVERFLOW 61  // a value too large for its type
#define EPIPE     64  // the reader is gone
#define ERANGE    68  // a result too large or too small to hold

#ifdef __cplusplus
}
#endif

#endif  // DJINTERP_C_WASM_LIBC_ERRNO_H
