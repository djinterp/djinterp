/*******************************************************************************
* djinterp [env]                                                     env_errno.h
*
* The reasons djinterp reports through errno, each with a name on every system.
*   ISO C has <errno.h> name three: EDOM, ERANGE and EILSEQ. The rest are
* POSIX's, and the C library of a small system can lack any of them. Each is a
* reason that a caller acts on, a full disk or a file that is not there, so none
* is worth folding into another. This header includes <errno.h> and gives each
* name djinterp uses that it lacks a number of its own.
*   A number given here is Linux's and 30000 more, past every number a C library
* gives and within the smallest int. Only the name means anything: strerror does
* not know the number, and code that compares errno with one of these names
* includes this header too.
*
* HOW TO USE
* ----------
*   Include it where <errno.h> would be, and use the names.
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
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/env/c/env_errno.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NAMES
    -----
    1.  Arguments, memory and text
    2.  Files
    3.  Connections
    4.  Second names
*/

#ifndef DJINTERP_ENV_C_ENV_ERRNO_H
#define DJINTERP_ENV_C_ENV_ERRNO_H 1

// std
#include <errno.h>  // errno, and every name the C library has


//==============================================================================
// 1.  NAMES
//==============================================================================

// 1.1    Arguments, memory and text
//------------------------------------------------------------------------------
// 1.1.1
// EINVAL
//   constant: an argument that is not valid.
#ifndef EINVAL
    #define EINVAL 30022
#endif  // EINVAL

// 1.1.2
// EFAULT
//   constant: an address that is not one.
#ifndef EFAULT
    #define EFAULT 30014
#endif  // EFAULT

// 1.1.3
// ENOMEM
//   constant: no memory left.
#ifndef ENOMEM
    #define ENOMEM 30012
#endif  // ENOMEM

// 1.1.4
// EOVERFLOW
//   constant: a value too large for its type.
#ifndef EOVERFLOW
    #define EOVERFLOW 30075
#endif  // EOVERFLOW

// 1.1.5
// EILSEQ
//   constant: bytes that are not a character.
#ifndef EILSEQ
    #define EILSEQ 30084
#endif  // EILSEQ

// 1.1.6
// ENOSYS
//   constant: a call this system does not have.
#ifndef ENOSYS
    #define ENOSYS 30038
#endif  // ENOSYS

// 1.1.7
// ENOTSUP
//   constant: an operation that is not supported here.
#ifndef ENOTSUP
    #define ENOTSUP 30095
#endif  // ENOTSUP

// 1.1.8
// EINTR
//   constant: interrupted before it had done anything.
#ifndef EINTR
    #define EINTR 30004
#endif  // EINTR

// 1.1.9
// EAGAIN
//   constant: not now; asked again, it may.
#ifndef EAGAIN
    #define EAGAIN 30011
#endif  // EAGAIN

// 1.1.10
// EBUSY
//   constant: in use.
#ifndef EBUSY
    #define EBUSY 30016
#endif  // EBUSY

// 1.1.11
// ETIMEDOUT
//   constant: the time given ran out.
#ifndef ETIMEDOUT
    #define ETIMEDOUT 30110
#endif  // ETIMEDOUT

// 1.2    Files
//------------------------------------------------------------------------------
// 1.2.1
// EBADF
//   constant: no such descriptor, or one not open for this.
#ifndef EBADF
    #define EBADF 30009
#endif  // EBADF

// 1.2.2
// ENOENT
//   constant: no such file or directory.
#ifndef ENOENT
    #define ENOENT 30002
#endif  // ENOENT

// 1.2.3
// EEXIST
//   constant: it is there already.
#ifndef EEXIST
    #define EEXIST 30017
#endif  // EEXIST

// 1.2.4
// ENOTDIR
//   constant: a directory was needed, and this is none.
#ifndef ENOTDIR
    #define ENOTDIR 30020
#endif  // ENOTDIR

// 1.2.5
// EISDIR
//   constant: a directory, where none may be.
#ifndef EISDIR
    #define EISDIR 30021
#endif  // EISDIR

// 1.2.6
// ENOTEMPTY
//   constant: a directory that is not empty.
#ifndef ENOTEMPTY
    #define ENOTEMPTY 30039
#endif  // ENOTEMPTY

// 1.2.7
// ENAMETOOLONG
//   constant: a name too long.
#ifndef ENAMETOOLONG
    #define ENAMETOOLONG 30036
#endif  // ENAMETOOLONG

// 1.2.8
// ELOOP
//   constant: too many symbolic links on the way.
#ifndef ELOOP
    #define ELOOP 30040
#endif  // ELOOP

// 1.2.9
// EMLINK
//   constant: too many links to one file.
#ifndef EMLINK
    #define EMLINK 30031
#endif  // EMLINK

// 1.2.10
// EXDEV
//   constant: another device.
#ifndef EXDEV
    #define EXDEV 30018
#endif  // EXDEV

// 1.2.11
// EACCES
//   constant: permission denied.
#ifndef EACCES
    #define EACCES 30013
#endif  // EACCES

// 1.2.12
// EPERM
//   constant: not permitted, whatever the permissions.
#ifndef EPERM
    #define EPERM 30001
#endif  // EPERM

// 1.2.13
// EROFS
//   constant: a read-only file system.
#ifndef EROFS
    #define EROFS 30030
#endif  // EROFS

// 1.2.14
// EIO
//   constant: the device failed.
#ifndef EIO
    #define EIO 30005
#endif  // EIO

// 1.2.15
// EFBIG
//   constant: a file too large.
#ifndef EFBIG
    #define EFBIG 30027
#endif  // EFBIG

// 1.2.16
// ENOSPC
//   constant: no space left on the device.
#ifndef ENOSPC
    #define ENOSPC 30028
#endif  // ENOSPC

// 1.2.17
// EDQUOT
//   constant: no space left for this user.
#ifndef EDQUOT
    #define EDQUOT 30122
#endif  // EDQUOT

// 1.2.18
// ESPIPE
//   constant: no position to move: a pipe, or its like.
#ifndef ESPIPE
    #define ESPIPE 30029
#endif  // ESPIPE

// 1.2.19
// EPIPE
//   constant: nobody left to read what is written.
#ifndef EPIPE
    #define EPIPE 30032
#endif  // EPIPE

// 1.2.20
// ENOLCK
//   constant: no lock to be had.
#ifndef ENOLCK
    #define ENOLCK 30037
#endif  // ENOLCK

// 1.2.21
// EMFILE
//   constant: too many files open in the process.
#ifndef EMFILE
    #define EMFILE 30024
#endif  // EMFILE

// 1.2.22
// ENFILE
//   constant: too many files open in the system.
#ifndef ENFILE
    #define ENFILE 30023
#endif  // ENFILE

// 1.3    Connections
//------------------------------------------------------------------------------
// 1.3.1
// EADDRINUSE
//   constant: the address is in use.
#ifndef EADDRINUSE
    #define EADDRINUSE 30098
#endif  // EADDRINUSE

// 1.3.2
// EADDRNOTAVAIL
//   constant: the address is not one of this machine's.
#ifndef EADDRNOTAVAIL
    #define EADDRNOTAVAIL 30099
#endif  // EADDRNOTAVAIL

// 1.3.3
// EAFNOSUPPORT
//   constant: an address family this system does not have.
#ifndef EAFNOSUPPORT
    #define EAFNOSUPPORT 30097
#endif  // EAFNOSUPPORT

// 1.3.4
// ENETDOWN
//   constant: the network is down.
#ifndef ENETDOWN
    #define ENETDOWN 30100
#endif  // ENETDOWN

// 1.3.5
// ENETUNREACH
//   constant: no way to the network.
#ifndef ENETUNREACH
    #define ENETUNREACH 30101
#endif  // ENETUNREACH

// 1.3.6
// EHOSTUNREACH
//   constant: no way to the host.
#ifndef EHOSTUNREACH
    #define EHOSTUNREACH 30113
#endif  // EHOSTUNREACH

// 1.3.7
// ECONNREFUSED
//   constant: the other side refused the connection.
#ifndef ECONNREFUSED
    #define ECONNREFUSED 30111
#endif  // ECONNREFUSED

// 1.3.8
// ECONNRESET
//   constant: the other side dropped the connection.
#ifndef ECONNRESET
    #define ECONNRESET 30104
#endif  // ECONNRESET

// 1.3.9
// ECONNABORTED
//   constant: the connection was given up on this side.
#ifndef ECONNABORTED
    #define ECONNABORTED 30103
#endif  // ECONNABORTED

// 1.3.10
// EINPROGRESS
//   constant: under way, and not finished.
#ifndef EINPROGRESS
    #define EINPROGRESS 30115
#endif  // EINPROGRESS

// 1.3.11
// ENOBUFS
//   constant: no buffer left for it.
#ifndef ENOBUFS
    #define ENOBUFS 30105
#endif  // ENOBUFS

// 1.4    Second names
//------------------------------------------------------------------------------
// 1.4.1
// EWOULDBLOCK
//   constant: EAGAIN, by the name sockets and locks use. Some systems give
// the two different numbers, so code that asks for one asks for both.
#ifndef EWOULDBLOCK
    #define EWOULDBLOCK EAGAIN
#endif  // EWOULDBLOCK

// 1.4.2
// EOPNOTSUPP
//   constant: ENOTSUP, by the name sockets use; two numbers on some
// systems, as above.
#ifndef EOPNOTSUPP
    #define EOPNOTSUPP ENOTSUP
#endif  // EOPNOTSUPP


#endif  // DJINTERP_ENV_C_ENV_ERRNO_H
