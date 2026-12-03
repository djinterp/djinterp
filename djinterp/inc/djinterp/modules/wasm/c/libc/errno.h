/*******************************************************************************
* djinterp [c][wasm]                                                     errno.h
*
* errno, for a wasm32 build: one module, one thread, so a plain global.
*   The names are WASI's, all of them, and so are their numbers, so a module
* gives the same numbers whether it is built on this library or on
* wasi-sdk's; strerror says each. No code may depend on a number: natively
* they differ from one platform to the next already.
*
* HOW TO USE
* ----------
*   A unit compiled with the wasm32 kit's flags (build/wasm/build.sh
* --cflags, or wasm.mk's DJINTERP_WASM_CFLAGS) has this folder on
* -isystem, so it includes <errno.h> as C's own; the program links the
* kit's archive, libdjinterp_wasm_libc.a.
*
* OPTIONS
* -------
*   None.
*
* CONFIGURATION
* -------------
*   None.
*
*
* path:      /inc/djinterp/modules/wasm/c/libc/errno.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.30
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_ERRNO_H
#define DJINTERP_C_WASM_LIBC_ERRNO_H 1

#ifdef __cplusplus
extern "C" {
#endif

extern int errno;

#define E2BIG           1   // an argument list too long
#define EACCES          2   // permission denied
#define EADDRINUSE      3   // the address is in use
#define EADDRNOTAVAIL   4   // the address is not available
#define EAFNOSUPPORT    5   // the address family is not supported
#define EAGAIN          6   // not now: try again
#define EALREADY        7   // already under way
#define EBADF           8   // no such stream
#define EBADMSG         9   // a bad message
#define EBUSY           10  // busy
#define ECANCELED       11  // cancelled
#define ECHILD          12  // no child
#define ECONNABORTED    13  // the connection was aborted
#define ECONNREFUSED    14  // the connection was refused
#define ECONNRESET      15  // the connection was reset
#define EDEADLK         16  // it would deadlock
#define EDESTADDRREQ    17  // a destination is needed
#define EDOM            18  // an argument outside a function's domain
#define EDQUOT          19  // over quota
#define EEXIST          20  // it exists already
#define EFAULT          21  // a bad address
#define EFBIG           22  // a file too large
#define EHOSTUNREACH    23  // the host is unreachable
#define EIDRM           24  // the identifier was removed
#define EILSEQ          25  // bytes that are not a character
#define EINPROGRESS     26  // in progress
#define EINTR           27  // interrupted
#define EINVAL          28  // an argument no call accepts
#define EIO             29  // the device failed
#define EISCONN         30  // already connected
#define EISDIR          31  // a directory
#define ELOOP           32  // too many links
#define EMFILE          33  // too many open files
#define EMLINK          34  // too many links to it
#define EMSGSIZE        35  // a message too long
#define EMULTIHOP       36  // multihop
#define ENAMETOOLONG    37  // a name too long
#define ENETDOWN        38  // the network is down
#define ENETRESET       39  // the network dropped it
#define ENETUNREACH     40  // the network is unreachable
#define ENFILE          41  // too many open files in all
#define ENOBUFS         42  // no buffer space
#define ENODEV          43  // no such device
#define ENOENT          44  // no such file
#define ENOEXEC         45  // not an executable
#define ENOLCK          46  // no lock left
#define ENOLINK         47  // the link is gone
#define ENOMEM          48  // no memory left to give
#define ENOMSG          49  // no such message
#define ENOPROTOOPT     50  // no such protocol option
#define ENOSPC          51  // the host had nowhere to put the bytes
#define ENOSYS          52  // the host does not offer this
#define ENOTCONN        53  // not connected
#define ENOTDIR         54  // not a directory
#define ENOTEMPTY       55  // not empty
#define ENOTRECOVERABLE 56  // not recoverable
#define ENOTSOCK        57  // not a socket
#define ENOTSUP         58  // not supported
#define ENOTTY          59  // not a terminal
#define ENXIO           60  // no such device or address
#define EOVERFLOW       61  // a value too large for its type
#define EOWNERDEAD      62  // its owner died
#define EPERM           63  // not permitted
#define EPIPE           64  // the reader is gone
#define EPROTO          65  // a protocol error
#define EPROTONOSUPPORT 66  // the protocol is not supported
#define EPROTOTYPE      67  // the wrong protocol
#define ERANGE          68  // a result too large or too small to hold
#define EROFS           69  // read only
#define ESPIPE          70  // it cannot seek
#define ESRCH           71  // no such process
#define ESTALE          72  // stale
#define ETIMEDOUT       73  // timed out
#define ETXTBSY         74  // the text is busy
#define EXDEV           75  // across devices
#define ENOTCAPABLE     76  // not capable

#define EWOULDBLOCK     EAGAIN
#define EOPNOTSUPP      ENOTSUP

#ifdef __cplusplus
}
#endif

#endif  // DJINTERP_C_WASM_LIBC_ERRNO_H
