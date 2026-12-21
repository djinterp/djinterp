/*******************************************************************************
* djinterp [wasm]                                                        errno.h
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
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99 <--> C23
* path:      /inc/djinterp/modules/wasm/c/libc/errno.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_ERRNO_H
#define DJINTERP_C_WASM_LIBC_ERRNO_H 1

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

extern int errno;

// E2BIG
//   constant: an argument list too long.
#define E2BIG 1

// EACCES
//   constant: permission denied.
#define EACCES 2

// EADDRINUSE
//   constant: the address is in use.
#define EADDRINUSE 3

// EADDRNOTAVAIL
//   constant: the address is not available.
#define EADDRNOTAVAIL 4

// EAFNOSUPPORT
//   constant: the address family is not supported.
#define EAFNOSUPPORT 5

// EAGAIN
//   constant: not now: try again.
#define EAGAIN 6

// EALREADY
//   constant: already under way.
#define EALREADY 7

// EBADF
//   constant: no such stream.
#define EBADF 8

// EBADMSG
//   constant: a bad message.
#define EBADMSG 9

// EBUSY
//   constant: busy.
#define EBUSY 10

// ECANCELED
//   constant: cancelled.
#define ECANCELED 11

// ECHILD
//   constant: no child.
#define ECHILD 12

// ECONNABORTED
//   constant: the connection was aborted.
#define ECONNABORTED 13

// ECONNREFUSED
//   constant: the connection was refused.
#define ECONNREFUSED 14

// ECONNRESET
//   constant: the connection was reset.
#define ECONNRESET 15

// EDEADLK
//   constant: it would deadlock.
#define EDEADLK 16

// EDESTADDRREQ
//   constant: a destination is needed.
#define EDESTADDRREQ 17

// EDOM
//   constant: an argument outside a function's domain.
#define EDOM 18

// EDQUOT
//   constant: over quota.
#define EDQUOT 19

// EEXIST
//   constant: it exists already.
#define EEXIST 20

// EFAULT
//   constant: a bad address.
#define EFAULT 21

// EFBIG
//   constant: a file too large.
#define EFBIG 22

// EHOSTUNREACH
//   constant: the host is unreachable.
#define EHOSTUNREACH 23

// EIDRM
//   constant: the identifier was removed.
#define EIDRM 24

// EILSEQ
//   constant: bytes that are not a character.
#define EILSEQ 25

// EINPROGRESS
//   constant: in progress.
#define EINPROGRESS 26

// EINTR
//   constant: interrupted.
#define EINTR 27

// EINVAL
//   constant: an argument no call accepts.
#define EINVAL 28

// EIO
//   constant: the device failed.
#define EIO 29

// EISCONN
//   constant: already connected.
#define EISCONN 30

// EISDIR
//   constant: a directory.
#define EISDIR 31

// ELOOP
//   constant: too many links.
#define ELOOP 32

// EMFILE
//   constant: too many open files.
#define EMFILE 33

// EMLINK
//   constant: too many links to it.
#define EMLINK 34

// EMSGSIZE
//   constant: a message too long.
#define EMSGSIZE 35

// EMULTIHOP
//   constant: multihop.
#define EMULTIHOP 36

// ENAMETOOLONG
//   constant: a name too long.
#define ENAMETOOLONG 37

// ENETDOWN
//   constant: the network is down.
#define ENETDOWN 38

// ENETRESET
//   constant: the network dropped it.
#define ENETRESET 39

// ENETUNREACH
//   constant: the network is unreachable.
#define ENETUNREACH 40

// ENFILE
//   constant: too many open files in all.
#define ENFILE 41

// ENOBUFS
//   constant: no buffer space.
#define ENOBUFS 42

// ENODEV
//   constant: no such device.
#define ENODEV 43

// ENOENT
//   constant: no such file.
#define ENOENT 44

// ENOEXEC
//   constant: not an executable.
#define ENOEXEC 45

// ENOLCK
//   constant: no lock left.
#define ENOLCK 46

// ENOLINK
//   constant: the link is gone.
#define ENOLINK 47

// ENOMEM
//   constant: no memory left to give.
#define ENOMEM 48

// ENOMSG
//   constant: no such message.
#define ENOMSG 49

// ENOPROTOOPT
//   constant: no such protocol option.
#define ENOPROTOOPT 50

// ENOSPC
//   constant: the host had nowhere to put the bytes.
#define ENOSPC 51

// ENOSYS
//   constant: the host does not offer this.
#define ENOSYS 52

// ENOTCONN
//   constant: not connected.
#define ENOTCONN 53

// ENOTDIR
//   constant: not a directory.
#define ENOTDIR 54

// ENOTEMPTY
//   constant: not empty.
#define ENOTEMPTY 55

// ENOTRECOVERABLE
//   constant: not recoverable.
#define ENOTRECOVERABLE 56

// ENOTSOCK
//   constant: not a socket.
#define ENOTSOCK 57

// ENOTSUP
//   constant: not supported.
#define ENOTSUP 58

// ENOTTY
//   constant: not a terminal.
#define ENOTTY 59

// ENXIO
//   constant: no such device or address.
#define ENXIO 60

// EOVERFLOW
//   constant: a value too large for its type.
#define EOVERFLOW 61

// EOWNERDEAD
//   constant: its owner died.
#define EOWNERDEAD 62

// EPERM
//   constant: not permitted.
#define EPERM 63

// EPIPE
//   constant: the reader is gone.
#define EPIPE 64

// EPROTO
//   constant: a protocol error.
#define EPROTO 65

// EPROTONOSUPPORT
//   constant: the protocol is not supported.
#define EPROTONOSUPPORT 66

// EPROTOTYPE
//   constant: the wrong protocol.
#define EPROTOTYPE 67

// ERANGE
//   constant: a result too large or too small to hold.
#define ERANGE 68

// EROFS
//   constant: read only.
#define EROFS 69

// ESPIPE
//   constant: it cannot seek.
#define ESPIPE 70

// ESRCH
//   constant: no such process.
#define ESRCH 71

// ESTALE
//   constant: stale.
#define ESTALE 72

// ETIMEDOUT
//   constant: timed out.
#define ETIMEDOUT 73

// ETXTBSY
//   constant: the text is busy.
#define ETXTBSY 74

// EXDEV
//   constant: across devices.
#define EXDEV 75

// ENOTCAPABLE
//   constant: not capable.
#define ENOTCAPABLE 76

// EWOULDBLOCK
//   constant: EAGAIN, by its other name.
#define EWOULDBLOCK EAGAIN

// EOPNOTSUPP
//   constant: ENOTSUP, by its other name.
#define EOPNOTSUPP ENOTSUP

#ifdef __cplusplus
}
#endif  // __cplusplus


#endif  // DJINTERP_C_WASM_LIBC_ERRNO_H
