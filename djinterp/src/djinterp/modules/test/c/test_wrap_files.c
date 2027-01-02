/*******************************************************************************
* djinterp [test]                                              test_wrap_files.c
*
* The C library's own file calls, routed through dio's fault hook (dio.h,
* section 5), so that a test's faults (test_fault.h) reach code that calls the
* C library directly. A program links this unit, and its link wraps each call
* with GNU ld's or lld's --wrap, on an ELF system: CMake's dtest_wrap_libc
* (TARGET FILES) does both (test_wrap.h).
*   Each wrapper asks the calling thread's fault hook, as djinterp's own file
* operations do: the opens and closes of descriptors and streams, their
* reads, writes, seeks and syncs, and the calls on paths. A call that one of
* djinterp's own operations makes is not asked about again: that operation
* asked at its own fault point (d_io_fault_depth). An open that succeeds is
* told to the hook, so that a later call on its descriptor or stream matches
* by its path; a close closes even where it fails at its fault point; a short
* read or write moves the part the hook allows. glibc's fortified reads
* (__read_chk and its kin) are wrapped beside the plain ones, and its *64
* calls beside theirs.
*   A wrap reaches the calls the program's own objects and static libraries
* make; the C library's calls inside itself, and a shared library's, stay the
* platform's, as do C++'s streams and the formatted calls (fprintf and its
* kin), whose failures come through fflush and fclose. A call whose offset
* is a plain off_t is taken as a long, as the C library's plain symbol is.
*   Where the unit is not built for an ELF system that shows its POSIX calls,
* it is empty.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/test_wrap_files.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.28
*******************************************************************************/
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // SEES_POSIX
#include "../../../../../inc/djinterp/modules/test/c/test_wrap.h"   // the names


// D_INTERNAL_TEST_WRAP_FILES
//   constant: 1 where the wrappers are built: an ELF system whose headers
// show its POSIX calls.
#if ( defined(__ELF__) &&                                                      \
      (D_INTERNAL_TEST_SUITE_SEES_POSIX) )
    #define D_INTERNAL_TEST_WRAP_FILES 1
#else
    #define D_INTERNAL_TEST_WRAP_FILES 0
#endif

#if D_INTERNAL_TEST_WRAP_FILES

// std
#include <errno.h>      // errno, ENOSPC
#include <fcntl.h>      // O_CREAT, O_TMPFILE, AT_REMOVEDIR
#include <stdarg.h>     // va_list, va_start, va_arg, va_end
#include <stdio.h>      // FILE, EOF
#include <string.h>     // strlen
#include <sys/types.h>  // mode_t, ssize_t
// djinterp
#include "../../../../../inc/djinterp/c/dio.h"               // d_io_fault_ask
#include "../../../../../inc/djinterp/c/filesys/file_desc.h"  // a stream's fd
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t

// D_INTERNAL_TEST_WRAP_TAKES_MODE
//   macro: whether an open's flags bring a mode argument: glibc's own test
// where it has one, else O_CREAT's, and O_TMPFILE's where it is known.
#if defined(__OPEN_NEEDS_MODE)
    #define D_INTERNAL_TEST_WRAP_TAKES_MODE(_flags)                            \
        (__OPEN_NEEDS_MODE(_flags))
#elif defined(O_TMPFILE)
    #define D_INTERNAL_TEST_WRAP_TAKES_MODE(_flags)                            \
        ( (((_flags) & O_CREAT) != 0) ||                                       \
          (((_flags) & O_TMPFILE) == O_TMPFILE) )
#else
    #define D_INTERNAL_TEST_WRAP_TAKES_MODE(_flags)                            \
        (((_flags) & O_CREAT) != 0)
#endif

// the C library's own, each of which the link names __real_ for the
// wrapped call
int
D_INTERNAL_TEST_REAL(open)(
    const char* _path,
    int         _flags,
    ...
);

#if defined(__GLIBC__)
int
D_INTERNAL_TEST_REAL(open64)(
    const char* _path,
    int         _flags,
    ...
);
#endif  // __GLIBC__

int
D_INTERNAL_TEST_REAL(openat)(
    int         _dirfd,
    const char* _path,
    int         _flags,
    ...
);

#if defined(__GLIBC__)
int
D_INTERNAL_TEST_REAL(openat64)(
    int         _dirfd,
    const char* _path,
    int         _flags,
    ...
);
#endif  // __GLIBC__

int
D_INTERNAL_TEST_REAL(creat)(
    const char* _path,
    mode_t      _mode
);

#if defined(__GLIBC__)
int
D_INTERNAL_TEST_REAL(creat64)(
    const char* _path,
    mode_t      _mode
);
#endif  // __GLIBC__

int
D_INTERNAL_TEST_REAL(close)(
    int _fd
);

ssize_t
D_INTERNAL_TEST_REAL(read)(
    int    _fd,
    void*  _buf,
    size_t _count
);

ssize_t
D_INTERNAL_TEST_REAL(pread)(
    int    _fd,
    void*  _buf,
    size_t _count,
    long   _offset
);

#if defined(__GLIBC__)
ssize_t
D_INTERNAL_TEST_REAL(pread64)(
    int     _fd,
    void*   _buf,
    size_t  _count,
    int64_t _offset
);
#endif  // __GLIBC__

ssize_t
D_INTERNAL_TEST_REAL(write)(
    int         _fd,
    const void* _buf,
    size_t      _count
);

ssize_t
D_INTERNAL_TEST_REAL(pwrite)(
    int         _fd,
    const void* _buf,
    size_t      _count,
    long        _offset
);

#if defined(__GLIBC__)
ssize_t
D_INTERNAL_TEST_REAL(pwrite64)(
    int         _fd,
    const void* _buf,
    size_t      _count,
    int64_t     _offset
);
#endif  // __GLIBC__

long
D_INTERNAL_TEST_REAL(lseek)(
    int  _fd,
    long _offset,
    int  _whence
);

#if defined(__GLIBC__)
int64_t
D_INTERNAL_TEST_REAL(lseek64)(
    int     _fd,
    int64_t _offset,
    int     _whence
);
#endif  // __GLIBC__

int
D_INTERNAL_TEST_REAL(fsync)(
    int _fd
);

int
D_INTERNAL_TEST_REAL(fdatasync)(
    int _fd
);

int
D_INTERNAL_TEST_REAL(ftruncate)(
    int  _fd,
    long _length
);

#if defined(__GLIBC__)
int
D_INTERNAL_TEST_REAL(ftruncate64)(
    int     _fd,
    int64_t _length
);
#endif  // __GLIBC__

int
D_INTERNAL_TEST_REAL(truncate)(
    const char* _path,
    long        _length
);

#if defined(__GLIBC__)
int
D_INTERNAL_TEST_REAL(truncate64)(
    const char* _path,
    int64_t     _length
);
#endif  // __GLIBC__

int
D_INTERNAL_TEST_REAL(dup)(
    int _fd
);

int
D_INTERNAL_TEST_REAL(dup2)(
    int _fd,
    int _fd2
);

int
D_INTERNAL_TEST_REAL(rename)(
    const char* _old,
    const char* _new
);

int
D_INTERNAL_TEST_REAL(renameat)(
    int         _olddirfd,
    const char* _old,
    int         _newdirfd,
    const char* _new
);

int
D_INTERNAL_TEST_REAL(unlink)(
    const char* _path
);

int
D_INTERNAL_TEST_REAL(unlinkat)(
    int         _dirfd,
    const char* _path,
    int         _flags
);

int
D_INTERNAL_TEST_REAL(remove)(
    const char* _path
);

int
D_INTERNAL_TEST_REAL(mkdir)(
    const char* _path,
    mode_t      _mode
);

int
D_INTERNAL_TEST_REAL(rmdir)(
    const char* _path
);

FILE*
D_INTERNAL_TEST_REAL(fopen)(
    const char* _path,
    const char* _mode
);

#if defined(__GLIBC__)
FILE*
D_INTERNAL_TEST_REAL(fopen64)(
    const char* _path,
    const char* _mode
);
#endif  // __GLIBC__

FILE*
D_INTERNAL_TEST_REAL(fdopen)(
    int         _fd,
    const char* _mode
);

int
D_INTERNAL_TEST_REAL(fclose)(
    FILE* _stream
);

size_t
D_INTERNAL_TEST_REAL(fread)(
    void*  _buf,
    size_t _size,
    size_t _count,
    FILE*  _stream
);

size_t
D_INTERNAL_TEST_REAL(fwrite)(
    const void* _buf,
    size_t      _size,
    size_t      _count,
    FILE*       _stream
);

int
D_INTERNAL_TEST_REAL(fflush)(
    FILE* _stream
);

int
D_INTERNAL_TEST_REAL(fseek)(
    FILE* _stream,
    long  _offset,
    int   _whence
);

int
D_INTERNAL_TEST_REAL(fseeko)(
    FILE* _stream,
    long  _offset,
    int   _whence
);

#if defined(__GLIBC__)
int
D_INTERNAL_TEST_REAL(fseeko64)(
    FILE*   _stream,
    int64_t _offset,
    int     _whence
);
#endif  // __GLIBC__

char*
D_INTERNAL_TEST_REAL(fgets)(
    char* _str,
    int   _num,
    FILE* _stream
);

int
D_INTERNAL_TEST_REAL(fputs)(
    const char* _str,
    FILE*       _stream
);

#if defined(__GLIBC__)
ssize_t
D_INTERNAL_TEST_REAL(__read_chk)(
    int    _fd,
    void*  _buf,
    size_t _count,
    size_t _room
);

ssize_t
D_INTERNAL_TEST_REAL(__pread_chk)(
    int    _fd,
    void*  _buf,
    size_t _count,
    long   _offset,
    size_t _room
);

ssize_t
D_INTERNAL_TEST_REAL(__pread64_chk)(
    int     _fd,
    void*   _buf,
    size_t  _count,
    int64_t _offset,
    size_t  _room
);

size_t
D_INTERNAL_TEST_REAL(__fread_chk)(
    void*  _buf,
    size_t _room,
    size_t _size,
    size_t _count,
    FILE*  _stream
);

char*
D_INTERNAL_TEST_REAL(__fgets_chk)(
    char*  _str,
    size_t _room,
    int    _num,
    FILE*  _stream
);
#endif  // __GLIBC__

// the wrappers, which the link puts in front of each call
int
D_INTERNAL_TEST_WRAPPER(open)(
    const char* _path,
    int         _flags,
    ...
);

#if defined(__GLIBC__)
int
D_INTERNAL_TEST_WRAPPER(open64)(
    const char* _path,
    int         _flags,
    ...
);
#endif  // __GLIBC__

int
D_INTERNAL_TEST_WRAPPER(openat)(
    int         _dirfd,
    const char* _path,
    int         _flags,
    ...
);

#if defined(__GLIBC__)
int
D_INTERNAL_TEST_WRAPPER(openat64)(
    int         _dirfd,
    const char* _path,
    int         _flags,
    ...
);
#endif  // __GLIBC__

int
D_INTERNAL_TEST_WRAPPER(creat)(
    const char* _path,
    mode_t      _mode
);

#if defined(__GLIBC__)
int
D_INTERNAL_TEST_WRAPPER(creat64)(
    const char* _path,
    mode_t      _mode
);
#endif  // __GLIBC__

int
D_INTERNAL_TEST_WRAPPER(close)(
    int _fd
);

ssize_t
D_INTERNAL_TEST_WRAPPER(read)(
    int    _fd,
    void*  _buf,
    size_t _count
);

ssize_t
D_INTERNAL_TEST_WRAPPER(pread)(
    int    _fd,
    void*  _buf,
    size_t _count,
    long   _offset
);

#if defined(__GLIBC__)
ssize_t
D_INTERNAL_TEST_WRAPPER(pread64)(
    int     _fd,
    void*   _buf,
    size_t  _count,
    int64_t _offset
);
#endif  // __GLIBC__

ssize_t
D_INTERNAL_TEST_WRAPPER(write)(
    int         _fd,
    const void* _buf,
    size_t      _count
);

ssize_t
D_INTERNAL_TEST_WRAPPER(pwrite)(
    int         _fd,
    const void* _buf,
    size_t      _count,
    long        _offset
);

#if defined(__GLIBC__)
ssize_t
D_INTERNAL_TEST_WRAPPER(pwrite64)(
    int         _fd,
    const void* _buf,
    size_t      _count,
    int64_t     _offset
);
#endif  // __GLIBC__

long
D_INTERNAL_TEST_WRAPPER(lseek)(
    int  _fd,
    long _offset,
    int  _whence
);

#if defined(__GLIBC__)
int64_t
D_INTERNAL_TEST_WRAPPER(lseek64)(
    int     _fd,
    int64_t _offset,
    int     _whence
);
#endif  // __GLIBC__

int
D_INTERNAL_TEST_WRAPPER(fsync)(
    int _fd
);

int
D_INTERNAL_TEST_WRAPPER(fdatasync)(
    int _fd
);

int
D_INTERNAL_TEST_WRAPPER(ftruncate)(
    int  _fd,
    long _length
);

#if defined(__GLIBC__)
int
D_INTERNAL_TEST_WRAPPER(ftruncate64)(
    int     _fd,
    int64_t _length
);
#endif  // __GLIBC__

int
D_INTERNAL_TEST_WRAPPER(truncate)(
    const char* _path,
    long        _length
);

#if defined(__GLIBC__)
int
D_INTERNAL_TEST_WRAPPER(truncate64)(
    const char* _path,
    int64_t     _length
);
#endif  // __GLIBC__

int
D_INTERNAL_TEST_WRAPPER(dup)(
    int _fd
);

int
D_INTERNAL_TEST_WRAPPER(dup2)(
    int _fd,
    int _fd2
);

int
D_INTERNAL_TEST_WRAPPER(rename)(
    const char* _old,
    const char* _new
);

int
D_INTERNAL_TEST_WRAPPER(renameat)(
    int         _olddirfd,
    const char* _old,
    int         _newdirfd,
    const char* _new
);

int
D_INTERNAL_TEST_WRAPPER(unlink)(
    const char* _path
);

int
D_INTERNAL_TEST_WRAPPER(unlinkat)(
    int         _dirfd,
    const char* _path,
    int         _flags
);

int
D_INTERNAL_TEST_WRAPPER(remove)(
    const char* _path
);

int
D_INTERNAL_TEST_WRAPPER(mkdir)(
    const char* _path,
    mode_t      _mode
);

int
D_INTERNAL_TEST_WRAPPER(rmdir)(
    const char* _path
);

FILE*
D_INTERNAL_TEST_WRAPPER(fopen)(
    const char* _path,
    const char* _mode
);

#if defined(__GLIBC__)
FILE*
D_INTERNAL_TEST_WRAPPER(fopen64)(
    const char* _path,
    const char* _mode
);
#endif  // __GLIBC__

FILE*
D_INTERNAL_TEST_WRAPPER(fdopen)(
    int         _fd,
    const char* _mode
);

int
D_INTERNAL_TEST_WRAPPER(fclose)(
    FILE* _stream
);

size_t
D_INTERNAL_TEST_WRAPPER(fread)(
    void*  _buf,
    size_t _size,
    size_t _count,
    FILE*  _stream
);

size_t
D_INTERNAL_TEST_WRAPPER(fwrite)(
    const void* _buf,
    size_t      _size,
    size_t      _count,
    FILE*       _stream
);

int
D_INTERNAL_TEST_WRAPPER(fflush)(
    FILE* _stream
);

int
D_INTERNAL_TEST_WRAPPER(fseek)(
    FILE* _stream,
    long  _offset,
    int   _whence
);

int
D_INTERNAL_TEST_WRAPPER(fseeko)(
    FILE* _stream,
    long  _offset,
    int   _whence
);

#if defined(__GLIBC__)
int
D_INTERNAL_TEST_WRAPPER(fseeko64)(
    FILE*   _stream,
    int64_t _offset,
    int     _whence
);
#endif  // __GLIBC__

char*
D_INTERNAL_TEST_WRAPPER(fgets)(
    char* _str,
    int   _num,
    FILE* _stream
);

int
D_INTERNAL_TEST_WRAPPER(fputs)(
    const char* _str,
    FILE*       _stream
);

#if defined(__GLIBC__)
ssize_t
D_INTERNAL_TEST_WRAPPER(__read_chk)(
    int    _fd,
    void*  _buf,
    size_t _count,
    size_t _room
);

ssize_t
D_INTERNAL_TEST_WRAPPER(__pread_chk)(
    int    _fd,
    void*  _buf,
    size_t _count,
    long   _offset,
    size_t _room
);

ssize_t
D_INTERNAL_TEST_WRAPPER(__pread64_chk)(
    int     _fd,
    void*   _buf,
    size_t  _count,
    int64_t _offset,
    size_t  _room
);

size_t
D_INTERNAL_TEST_WRAPPER(__fread_chk)(
    void*  _buf,
    size_t _room,
    size_t _size,
    size_t _count,
    FILE*  _stream
);

char*
D_INTERNAL_TEST_WRAPPER(__fgets_chk)(
    char*  _str,
    size_t _room,
    int    _num,
    FILE*  _stream
);
#endif  // __GLIBC__

/**
 * @brief Whether a wrapped call asks the fault hook: one is set, and no
 *        operation of djinterp's own is under way on the thread, which
 *        asked at its own fault point.
 *
 * @return nonzero when it asks.
 */
static
int
d_internal_test_wrap_asks(void)
{
    return ( (d_io_fault_depth() == 0) &&
             (d_io_fault_hook() != NULL) );
}

/*
D_INTERNAL_TEST_WRAPPER
  open: asked by its path; the descriptor it opens is followed by it.
*/
int
D_INTERNAL_TEST_WRAPPER(open)(
    const char* _path,
    int         _flags,
    ...
)
{
    const int asks = d_internal_test_wrap_asks();
    int       mode = 0;
    int       fd   = -1;

    // the mode is there only when the call may create
    if (D_INTERNAL_TEST_WRAP_TAKES_MODE(_flags))
    {
        va_list args;

        va_start(args,
                 _flags);
        mode = va_arg(args,
                      int);
        va_end(args);
    }

    // a test's fault point
    if (asks)
    {
        const int fault = d_io_fault_ask(D_IO_OP_OPEN,
                                         _path,
                                         NULL,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    fd = D_INTERNAL_TEST_REAL(open)(_path,
                                    _flags,
                                    mode);

    // followed by its path
    if ( (asks) &&
         (fd >= 0) )
    {
        d_io_fault_opened(_path,
                          fd,
                          NULL);
    }

    return fd;
}

#if defined(__GLIBC__)

/*
D_INTERNAL_TEST_WRAPPER
  open64: as open.
*/
int
D_INTERNAL_TEST_WRAPPER(open64)(
    const char* _path,
    int         _flags,
    ...
)
{
    const int asks = d_internal_test_wrap_asks();
    int       mode = 0;
    int       fd   = -1;

    // the mode is there only when the call may create
    if (D_INTERNAL_TEST_WRAP_TAKES_MODE(_flags))
    {
        va_list args;

        va_start(args,
                 _flags);
        mode = va_arg(args,
                      int);
        va_end(args);
    }

    // a test's fault point
    if (asks)
    {
        const int fault = d_io_fault_ask(D_IO_OP_OPEN,
                                         _path,
                                         NULL,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    fd = D_INTERNAL_TEST_REAL(open64)(_path,
                                      _flags,
                                      mode);

    // followed by its path
    if ( (asks) &&
         (fd >= 0) )
    {
        d_io_fault_opened(_path,
                          fd,
                          NULL);
    }

    return fd;
}

#endif  // __GLIBC__

/*
D_INTERNAL_TEST_WRAPPER
  openat: asked by the path as given, relative to its directory or not.
*/
int
D_INTERNAL_TEST_WRAPPER(openat)(
    int         _dirfd,
    const char* _path,
    int         _flags,
    ...
)
{
    const int asks = d_internal_test_wrap_asks();
    int       mode = 0;
    int       fd   = -1;

    // the mode is there only when the call may create
    if (D_INTERNAL_TEST_WRAP_TAKES_MODE(_flags))
    {
        va_list args;

        va_start(args,
                 _flags);
        mode = va_arg(args,
                      int);
        va_end(args);
    }

    // a test's fault point
    if (asks)
    {
        const int fault = d_io_fault_ask(D_IO_OP_OPEN,
                                         _path,
                                         NULL,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    fd = D_INTERNAL_TEST_REAL(openat)(_dirfd,
                                      _path,
                                      _flags,
                                      mode);

    // followed by its path
    if ( (asks) &&
         (fd >= 0) )
    {
        d_io_fault_opened(_path,
                          fd,
                          NULL);
    }

    return fd;
}

#if defined(__GLIBC__)

/*
D_INTERNAL_TEST_WRAPPER
  openat64: as openat.
*/
int
D_INTERNAL_TEST_WRAPPER(openat64)(
    int         _dirfd,
    const char* _path,
    int         _flags,
    ...
)
{
    const int asks = d_internal_test_wrap_asks();
    int       mode = 0;
    int       fd   = -1;

    // the mode is there only when the call may create
    if (D_INTERNAL_TEST_WRAP_TAKES_MODE(_flags))
    {
        va_list args;

        va_start(args,
                 _flags);
        mode = va_arg(args,
                      int);
        va_end(args);
    }

    // a test's fault point
    if (asks)
    {
        const int fault = d_io_fault_ask(D_IO_OP_OPEN,
                                         _path,
                                         NULL,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    fd = D_INTERNAL_TEST_REAL(openat64)(_dirfd,
                                        _path,
                                        _flags,
                                        mode);

    // followed by its path
    if ( (asks) &&
         (fd >= 0) )
    {
        d_io_fault_opened(_path,
                          fd,
                          NULL);
    }

    return fd;
}

#endif  // __GLIBC__

/*
D_INTERNAL_TEST_WRAPPER
  creat: an open, asked by its path.
*/
int
D_INTERNAL_TEST_WRAPPER(creat)(
    const char* _path,
    mode_t      _mode
)
{
    const int asks = d_internal_test_wrap_asks();
    int       fd   = -1;

    // a test's fault point
    if (asks)
    {
        const int fault = d_io_fault_ask(D_IO_OP_OPEN,
                                         _path,
                                         NULL,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    fd = D_INTERNAL_TEST_REAL(creat)(_path,
                                     _mode);

    // followed by its path
    if ( (asks) &&
         (fd >= 0) )
    {
        d_io_fault_opened(_path,
                          fd,
                          NULL);
    }

    return fd;
}

#if defined(__GLIBC__)

/*
D_INTERNAL_TEST_WRAPPER
  creat64: as creat.
*/
int
D_INTERNAL_TEST_WRAPPER(creat64)(
    const char* _path,
    mode_t      _mode
)
{
    const int asks = d_internal_test_wrap_asks();
    int       fd   = -1;

    // a test's fault point
    if (asks)
    {
        const int fault = d_io_fault_ask(D_IO_OP_OPEN,
                                         _path,
                                         NULL,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    fd = D_INTERNAL_TEST_REAL(creat64)(_path,
                                       _mode);

    // followed by its path
    if ( (asks) &&
         (fd >= 0) )
    {
        d_io_fault_opened(_path,
                          fd,
                          NULL);
    }

    return fd;
}

#endif  // __GLIBC__

/*
D_INTERNAL_TEST_WRAPPER
  close: closed whatever the fault point says, as a failed close is.
*/
int
D_INTERNAL_TEST_WRAPPER(close)(
    int _fd
)
{
    const int asks  = d_internal_test_wrap_asks();
    int       fault = 0;
    int       result = -1;

    // a test's fault point, asked first: the descriptor is closed all the
    // same, as it is when a close fails
    if (asks)
    {
        fault = d_io_fault_ask(D_IO_OP_CLOSE,
                               NULL,
                               NULL,
                               _fd,
                               NULL,
                               NULL);
        d_io_fault_closed(_fd,
                          NULL);
    }

    result = D_INTERNAL_TEST_REAL(close)(_fd);

    // closed, and failed at the fault point
    if ( (result == 0) &&
         (fault != 0) )
    {
        errno = fault;

        return -1;
    }

    return result;
}

/*
D_INTERNAL_TEST_WRAPPER
  read: a failure, or a read of fewer bytes, even none.
*/
ssize_t
D_INTERNAL_TEST_WRAPPER(read)(
    int    _fd,
    void*  _buf,
    size_t _count
)
{
    size_t allowed = _count;

    // a test's fault point: a failure, or fewer bytes
    if ( (_count > 0u) &&
         (d_internal_test_wrap_asks()) )
    {
        const int fault = d_io_fault_ask(D_IO_OP_READ,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         &allowed);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(read)(_fd,
                                      _buf,
                                      allowed);
}

/*
D_INTERNAL_TEST_WRAPPER
  pread: as read.
*/
ssize_t
D_INTERNAL_TEST_WRAPPER(pread)(
    int    _fd,
    void*  _buf,
    size_t _count,
    long   _offset
)
{
    size_t allowed = _count;

    // a test's fault point: a failure, or fewer bytes
    if ( (_count > 0u) &&
         (d_internal_test_wrap_asks()) )
    {
        const int fault = d_io_fault_ask(D_IO_OP_READ,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         &allowed);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(pread)(_fd,
                                       _buf,
                                       allowed,
                                       _offset);
}

#if defined(__GLIBC__)

/*
D_INTERNAL_TEST_WRAPPER
  pread64: as read.
*/
ssize_t
D_INTERNAL_TEST_WRAPPER(pread64)(
    int     _fd,
    void*   _buf,
    size_t  _count,
    int64_t _offset
)
{
    size_t allowed = _count;

    // a test's fault point: a failure, or fewer bytes
    if ( (_count > 0u) &&
         (d_internal_test_wrap_asks()) )
    {
        const int fault = d_io_fault_ask(D_IO_OP_READ,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         &allowed);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(pread64)(_fd,
                                         _buf,
                                         allowed,
                                         _offset);
}

#endif  // __GLIBC__

/*
D_INTERNAL_TEST_WRAPPER
  write: a failure, or a write of fewer bytes, even none.
*/
ssize_t
D_INTERNAL_TEST_WRAPPER(write)(
    int         _fd,
    const void* _buf,
    size_t      _count
)
{
    size_t allowed = _count;

    // a test's fault point: a failure, or fewer bytes
    if ( (_count > 0u) &&
         (d_internal_test_wrap_asks()) )
    {
        const int fault = d_io_fault_ask(D_IO_OP_WRITE,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         &allowed);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(write)(_fd,
                                       _buf,
                                       allowed);
}

/*
D_INTERNAL_TEST_WRAPPER
  pwrite: as write.
*/
ssize_t
D_INTERNAL_TEST_WRAPPER(pwrite)(
    int         _fd,
    const void* _buf,
    size_t      _count,
    long        _offset
)
{
    size_t allowed = _count;

    // a test's fault point: a failure, or fewer bytes
    if ( (_count > 0u) &&
         (d_internal_test_wrap_asks()) )
    {
        const int fault = d_io_fault_ask(D_IO_OP_WRITE,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         &allowed);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(pwrite)(_fd,
                                        _buf,
                                        allowed,
                                        _offset);
}

#if defined(__GLIBC__)

/*
D_INTERNAL_TEST_WRAPPER
  pwrite64: as write.
*/
ssize_t
D_INTERNAL_TEST_WRAPPER(pwrite64)(
    int         _fd,
    const void* _buf,
    size_t      _count,
    int64_t     _offset
)
{
    size_t allowed = _count;

    // a test's fault point: a failure, or fewer bytes
    if ( (_count > 0u) &&
         (d_internal_test_wrap_asks()) )
    {
        const int fault = d_io_fault_ask(D_IO_OP_WRITE,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         &allowed);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(pwrite64)(_fd,
                                          _buf,
                                          allowed,
                                          _offset);
}

#endif  // __GLIBC__

/*
D_INTERNAL_TEST_WRAPPER
  lseek: a seek on the descriptor.
*/
long
D_INTERNAL_TEST_WRAPPER(lseek)(
    int  _fd,
    long _offset,
    int  _whence
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_SEEK,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(lseek)(_fd,
                                       _offset,
                                       _whence);
}

#if defined(__GLIBC__)

/*
D_INTERNAL_TEST_WRAPPER
  lseek64: as lseek.
*/
int64_t
D_INTERNAL_TEST_WRAPPER(lseek64)(
    int     _fd,
    int64_t _offset,
    int     _whence
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_SEEK,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(lseek64)(_fd,
                                         _offset,
                                         _whence);
}

#endif  // __GLIBC__

/*
D_INTERNAL_TEST_WRAPPER
  fsync: a sync of the descriptor.
*/
int
D_INTERNAL_TEST_WRAPPER(fsync)(
    int _fd
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_SYNC,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(fsync)(_fd);
}

/*
D_INTERNAL_TEST_WRAPPER
  fdatasync: a sync of the descriptor.
*/
int
D_INTERNAL_TEST_WRAPPER(fdatasync)(
    int _fd
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_SYNC,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(fdatasync)(_fd);
}

/*
D_INTERNAL_TEST_WRAPPER
  ftruncate: a truncate of the descriptor.
*/
int
D_INTERNAL_TEST_WRAPPER(ftruncate)(
    int  _fd,
    long _length
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_TRUNCATE,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(ftruncate)(_fd,
                                           _length);
}

#if defined(__GLIBC__)

/*
D_INTERNAL_TEST_WRAPPER
  ftruncate64: as ftruncate.
*/
int
D_INTERNAL_TEST_WRAPPER(ftruncate64)(
    int     _fd,
    int64_t _length
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_TRUNCATE,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(ftruncate64)(_fd,
                                             _length);
}

#endif  // __GLIBC__

/*
D_INTERNAL_TEST_WRAPPER
  truncate: a truncate, asked by its path.
*/
int
D_INTERNAL_TEST_WRAPPER(truncate)(
    const char* _path,
    long        _length
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_TRUNCATE,
                                         _path,
                                         NULL,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(truncate)(_path,
                                          _length);
}

#if defined(__GLIBC__)

/*
D_INTERNAL_TEST_WRAPPER
  truncate64: as truncate.
*/
int
D_INTERNAL_TEST_WRAPPER(truncate64)(
    const char* _path,
    int64_t     _length
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_TRUNCATE,
                                         _path,
                                         NULL,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(truncate64)(_path,
                                            _length);
}

#endif  // __GLIBC__

/*
D_INTERNAL_TEST_WRAPPER
  dup: a dup of the descriptor; the copy is not followed.
*/
int
D_INTERNAL_TEST_WRAPPER(dup)(
    int _fd
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_DUP,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(dup)(_fd);
}

/*
D_INTERNAL_TEST_WRAPPER
  dup2: as dup.
*/
int
D_INTERNAL_TEST_WRAPPER(dup2)(
    int _fd,
    int _fd2
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_DUP,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(dup2)(_fd,
                                      _fd2);
}

/*
D_INTERNAL_TEST_WRAPPER
  rename: asked by either name.
*/
int
D_INTERNAL_TEST_WRAPPER(rename)(
    const char* _old,
    const char* _new
)
{
    // a test's fault point, by either name
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_RENAME,
                                         _old,
                                         _new,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(rename)(_old,
                                        _new);
}

/*
D_INTERNAL_TEST_WRAPPER
  renameat: asked by either name, as given.
*/
int
D_INTERNAL_TEST_WRAPPER(renameat)(
    int         _olddirfd,
    const char* _old,
    int         _newdirfd,
    const char* _new
)
{
    // a test's fault point, by either name
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_RENAME,
                                         _old,
                                         _new,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(renameat)(_olddirfd,
                                          _old,
                                          _newdirfd,
                                          _new);
}

/*
D_INTERNAL_TEST_WRAPPER
  unlink: a removal, asked by its path.
*/
int
D_INTERNAL_TEST_WRAPPER(unlink)(
    const char* _path
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_REMOVE,
                                         _path,
                                         NULL,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(unlink)(_path);
}

/*
D_INTERNAL_TEST_WRAPPER
  unlinkat: a directory's removal with AT_REMOVEDIR, a file's without.
*/
int
D_INTERNAL_TEST_WRAPPER(unlinkat)(
    int         _dirfd,
    const char* _path,
    int         _flags
)
{
    // a test's fault point: a directory's removal, or a file's
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(((_flags & AT_REMOVEDIR) != 0)
                                             ? D_IO_OP_RMDIR
                                             : D_IO_OP_REMOVE,
                                         _path,
                                         NULL,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(unlinkat)(_dirfd,
                                          _path,
                                          _flags);
}

/*
D_INTERNAL_TEST_WRAPPER
  remove: a removal, asked by its path.
*/
int
D_INTERNAL_TEST_WRAPPER(remove)(
    const char* _path
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_REMOVE,
                                         _path,
                                         NULL,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(remove)(_path);
}

/*
D_INTERNAL_TEST_WRAPPER
  mkdir: asked by its path.
*/
int
D_INTERNAL_TEST_WRAPPER(mkdir)(
    const char* _path,
    mode_t      _mode
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_MKDIR,
                                         _path,
                                         NULL,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(mkdir)(_path,
                                       _mode);
}

/*
D_INTERNAL_TEST_WRAPPER
  rmdir: asked by its path.
*/
int
D_INTERNAL_TEST_WRAPPER(rmdir)(
    const char* _path
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_RMDIR,
                                         _path,
                                         NULL,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(rmdir)(_path);
}

/*
D_INTERNAL_TEST_WRAPPER
  fopen: asked by its path; the stream it opens, and its descriptor, are
followed by it.
*/
FILE*
D_INTERNAL_TEST_WRAPPER(fopen)(
    const char* _path,
    const char* _mode
)
{
    const int asks   = d_internal_test_wrap_asks();
    FILE*     stream = NULL;

    // a test's fault point
    if (asks)
    {
        const int fault = d_io_fault_ask(D_IO_OP_OPEN,
                                         _path,
                                         NULL,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return NULL;
        }
    }

    stream = D_INTERNAL_TEST_REAL(fopen)(_path,
                                         _mode);

    // followed by its path, with its descriptor
    if ( (asks) &&
         (stream) )
    {
        d_io_fault_opened(_path,
                          d_file_descriptor_stream(stream),
                          stream);
    }

    return stream;
}

#if defined(__GLIBC__)

/*
D_INTERNAL_TEST_WRAPPER
  fopen64: as fopen.
*/
FILE*
D_INTERNAL_TEST_WRAPPER(fopen64)(
    const char* _path,
    const char* _mode
)
{
    const int asks   = d_internal_test_wrap_asks();
    FILE*     stream = NULL;

    // a test's fault point
    if (asks)
    {
        const int fault = d_io_fault_ask(D_IO_OP_OPEN,
                                         _path,
                                         NULL,
                                         -1,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return NULL;
        }
    }

    stream = D_INTERNAL_TEST_REAL(fopen64)(_path,
                                           _mode);

    // followed by its path, with its descriptor
    if ( (asks) &&
         (stream) )
    {
        d_io_fault_opened(_path,
                          d_file_descriptor_stream(stream),
                          stream);
    }

    return stream;
}

#endif  // __GLIBC__

/*
D_INTERNAL_TEST_WRAPPER
  fdopen: an open of the descriptor; the stream joins what follows it.
*/
FILE*
D_INTERNAL_TEST_WRAPPER(fdopen)(
    int         _fd,
    const char* _mode
)
{
    const int asks   = d_internal_test_wrap_asks();
    FILE*     stream = NULL;

    // a test's fault point
    if (asks)
    {
        const int fault = d_io_fault_ask(D_IO_OP_OPEN,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return NULL;
        }
    }

    stream = D_INTERNAL_TEST_REAL(fdopen)(_fd,
                                          _mode);

    // followed by its path, with its descriptor
    if ( (asks) &&
         (stream) )
    {
        d_io_fault_opened(NULL,
                          d_file_descriptor_stream(stream),
                          stream);
    }

    return stream;
}

/*
D_INTERNAL_TEST_WRAPPER
  fclose: closed whatever the fault point says, as a failed fclose is.
*/
int
D_INTERNAL_TEST_WRAPPER(fclose)(
    FILE* _stream
)
{
    const int asks   = d_internal_test_wrap_asks();
    int       fault  = 0;
    int       result = EOF;

    // a test's fault point, asked first: the stream is closed all the
    // same, as it is when fclose fails
    if (asks)
    {
        fault = d_io_fault_ask(D_IO_OP_CLOSE,
                               NULL,
                               NULL,
                               -1,
                               _stream,
                               NULL);
        d_io_fault_closed(-1,
                          _stream);
    }

    result = D_INTERNAL_TEST_REAL(fclose)(_stream);

    // closed, and failed at the fault point
    if ( (result == 0) &&
         (fault != 0) )
    {
        errno = fault;

        return EOF;
    }

    return result;
}

/*
D_INTERNAL_TEST_WRAPPER
  fread: a failure, or fewer whole items.
*/
size_t
D_INTERNAL_TEST_WRAPPER(fread)(
    void*  _buf,
    size_t _size,
    size_t _count,
    FILE*  _stream
)
{
    size_t count = _count;

    // a test's fault point: a failure, or fewer whole items
    if ( (_size > 0u)                      &&
         (_count > 0u)                     &&
         (_count <= ((size_t)-1) / _size)  &&
         (d_internal_test_wrap_asks()) )
    {
        size_t allowed = _size * _count;

        const int fault = d_io_fault_ask(D_IO_OP_READ,
                                         NULL,
                                         NULL,
                                         -1,
                                         _stream,
                                         &allowed);

        if (fault != 0)
        {
            errno = fault;

            return 0u;
        }

        count = allowed / _size;
    }

    return D_INTERNAL_TEST_REAL(fread)(_buf,
                                       _size,
                                       count,
                                       _stream);
}

/*
D_INTERNAL_TEST_WRAPPER
  fwrite: a failure, or fewer whole items.
*/
size_t
D_INTERNAL_TEST_WRAPPER(fwrite)(
    const void* _buf,
    size_t      _size,
    size_t      _count,
    FILE*       _stream
)
{
    size_t count = _count;

    // a test's fault point: a failure, or fewer whole items
    if ( (_size > 0u)                      &&
         (_count > 0u)                     &&
         (_count <= ((size_t)-1) / _size)  &&
         (d_internal_test_wrap_asks()) )
    {
        size_t allowed = _size * _count;

        const int fault = d_io_fault_ask(D_IO_OP_WRITE,
                                         NULL,
                                         NULL,
                                         -1,
                                         _stream,
                                         &allowed);

        if (fault != 0)
        {
            errno = fault;

            return 0u;
        }

        count = allowed / _size;
    }

    return D_INTERNAL_TEST_REAL(fwrite)(_buf,
                                        _size,
                                        count,
                                        _stream);
}

/*
D_INTERNAL_TEST_WRAPPER
  fflush: a sync of the stream, or of every stream for NULL.
*/
int
D_INTERNAL_TEST_WRAPPER(fflush)(
    FILE* _stream
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_SYNC,
                                         NULL,
                                         NULL,
                                         -1,
                                         _stream,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return EOF;
        }
    }

    return D_INTERNAL_TEST_REAL(fflush)(_stream);
}

/*
D_INTERNAL_TEST_WRAPPER
  fseek: a seek on the stream.
*/
int
D_INTERNAL_TEST_WRAPPER(fseek)(
    FILE* _stream,
    long  _offset,
    int   _whence
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_SEEK,
                                         NULL,
                                         NULL,
                                         -1,
                                         _stream,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(fseek)(_stream,
                                       _offset,
                                       _whence);
}

/*
D_INTERNAL_TEST_WRAPPER
  fseeko: as fseek.
*/
int
D_INTERNAL_TEST_WRAPPER(fseeko)(
    FILE* _stream,
    long  _offset,
    int   _whence
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_SEEK,
                                         NULL,
                                         NULL,
                                         -1,
                                         _stream,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(fseeko)(_stream,
                                        _offset,
                                        _whence);
}

#if defined(__GLIBC__)

/*
D_INTERNAL_TEST_WRAPPER
  fseeko64: as fseek.
*/
int
D_INTERNAL_TEST_WRAPPER(fseeko64)(
    FILE*   _stream,
    int64_t _offset,
    int     _whence
)
{
    // a test's fault point
    if (d_internal_test_wrap_asks())
    {
        const int fault = d_io_fault_ask(D_IO_OP_SEEK,
                                         NULL,
                                         NULL,
                                         -1,
                                         _stream,
                                         NULL);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(fseeko64)(_stream,
                                          _offset,
                                          _whence);
}

#endif  // __GLIBC__

/*
D_INTERNAL_TEST_WRAPPER
  fgets: a failure, or a shorter line, one character at least.
*/
char*
D_INTERNAL_TEST_WRAPPER(fgets)(
    char* _str,
    int   _num,
    FILE* _stream
)
{
    int num = _num;

    // a test's fault point: a failure, or a shorter line, one character
    // at least
    if ( (_num > 1) &&
         (d_internal_test_wrap_asks()) )
    {
        size_t allowed = (size_t)(_num - 1);

        const int fault = d_io_fault_ask(D_IO_OP_READ,
                                         NULL,
                                         NULL,
                                         -1,
                                         _stream,
                                         &allowed);

        if (fault != 0)
        {
            errno = fault;

            return NULL;
        }

        num = (int)((allowed > 0u) ? allowed : 1u) + 1;
    }

    return D_INTERNAL_TEST_REAL(fgets)(_str,
                                       num,
                                       _stream);
}

/*
D_INTERNAL_TEST_WRAPPER
  fputs: a failure, or the part allowed and then a full disk.
*/
int
D_INTERNAL_TEST_WRAPPER(fputs)(
    const char* _str,
    FILE*       _stream
)
{
    // a test's fault point: a failure, or the part allowed and then a
    // full disk
    if ( (_str) &&
         (d_internal_test_wrap_asks()) )
    {
        const size_t length  = strlen(_str);
        size_t       allowed = length;

        const int    fault   = d_io_fault_ask(D_IO_OP_WRITE,
                                              NULL,
                                              NULL,
                                              -1,
                                              _stream,
                                              &allowed);

        if (fault != 0)
        {
            errno = fault;

            return EOF;
        }

        if (allowed < length)
        {
            (void)D_INTERNAL_TEST_REAL(fwrite)(_str,
                                               1,
                                               allowed,
                                               _stream);
            errno = ENOSPC;

            return EOF;
        }
    }

    return D_INTERNAL_TEST_REAL(fputs)(_str,
                                       _stream);
}

#if defined(__GLIBC__)

/*
D_INTERNAL_TEST_WRAPPER
  __read_chk: glibc's fortified read, as read.
*/
ssize_t
D_INTERNAL_TEST_WRAPPER(__read_chk)(
    int    _fd,
    void*  _buf,
    size_t _count,
    size_t _room
)
{
    size_t allowed = _count;

    // a test's fault point: a failure, or fewer bytes
    if ( (_count > 0u) &&
         (d_internal_test_wrap_asks()) )
    {
        const int fault = d_io_fault_ask(D_IO_OP_READ,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         &allowed);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(__read_chk)(_fd,
                                            _buf,
                                            allowed,
                                            _room);
}

/*
D_INTERNAL_TEST_WRAPPER
  __pread_chk: glibc's fortified pread, as read.
*/
ssize_t
D_INTERNAL_TEST_WRAPPER(__pread_chk)(
    int    _fd,
    void*  _buf,
    size_t _count,
    long   _offset,
    size_t _room
)
{
    size_t allowed = _count;

    // a test's fault point: a failure, or fewer bytes
    if ( (_count > 0u) &&
         (d_internal_test_wrap_asks()) )
    {
        const int fault = d_io_fault_ask(D_IO_OP_READ,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         &allowed);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(__pread_chk)(_fd,
                                             _buf,
                                             allowed,
                                             _offset,
                                             _room);
}

/*
D_INTERNAL_TEST_WRAPPER
  __pread64_chk: glibc's fortified pread64, as read.
*/
ssize_t
D_INTERNAL_TEST_WRAPPER(__pread64_chk)(
    int     _fd,
    void*   _buf,
    size_t  _count,
    int64_t _offset,
    size_t  _room
)
{
    size_t allowed = _count;

    // a test's fault point: a failure, or fewer bytes
    if ( (_count > 0u) &&
         (d_internal_test_wrap_asks()) )
    {
        const int fault = d_io_fault_ask(D_IO_OP_READ,
                                         NULL,
                                         NULL,
                                         _fd,
                                         NULL,
                                         &allowed);

        if (fault != 0)
        {
            errno = fault;

            return -1;
        }
    }

    return D_INTERNAL_TEST_REAL(__pread64_chk)(_fd,
                                               _buf,
                                               allowed,
                                               _offset,
                                               _room);
}

/*
D_INTERNAL_TEST_WRAPPER
  __fread_chk: glibc's fortified fread, as fread.
*/
size_t
D_INTERNAL_TEST_WRAPPER(__fread_chk)(
    void*  _buf,
    size_t _room,
    size_t _size,
    size_t _count,
    FILE*  _stream
)
{
    size_t count = _count;

    // a test's fault point: a failure, or fewer whole items
    if ( (_size > 0u)                      &&
         (_count > 0u)                     &&
         (_count <= ((size_t)-1) / _size)  &&
         (d_internal_test_wrap_asks()) )
    {
        size_t allowed = _size * _count;

        const int fault = d_io_fault_ask(D_IO_OP_READ,
                                         NULL,
                                         NULL,
                                         -1,
                                         _stream,
                                         &allowed);

        if (fault != 0)
        {
            errno = fault;

            return 0u;
        }

        count = allowed / _size;
    }

    return D_INTERNAL_TEST_REAL(__fread_chk)(_buf,
                                             _room,
                                             _size,
                                             count,
                                             _stream);
}

/*
D_INTERNAL_TEST_WRAPPER
  __fgets_chk: glibc's fortified fgets, as fgets.
*/
char*
D_INTERNAL_TEST_WRAPPER(__fgets_chk)(
    char*  _str,
    size_t _room,
    int    _num,
    FILE*  _stream
)
{
    int num = _num;

    // a test's fault point: a failure, or a shorter line, one character
    // at least
    if ( (_num > 1) &&
         (d_internal_test_wrap_asks()) )
    {
        size_t allowed = (size_t)(_num - 1);

        const int fault = d_io_fault_ask(D_IO_OP_READ,
                                         NULL,
                                         NULL,
                                         -1,
                                         _stream,
                                         &allowed);

        if (fault != 0)
        {
            errno = fault;

            return NULL;
        }

        num = (int)((allowed > 0u) ? allowed : 1u) + 1;
    }

    return D_INTERNAL_TEST_REAL(__fgets_chk)(_str,
                                             _room,
                                             num,
                                             _stream);
}

#endif  // __GLIBC__


#endif  // D_INTERNAL_TEST_WRAP_FILES
