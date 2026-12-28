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
*                                                            revised: 2026.12.26
*******************************************************************************/
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // SEES_POSIX
#include "../../../../../inc/djinterp/modules/test/c/test_wrap.h"   // its header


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
__real_open(
    const char* _path,
    int         _flags,
    ...
);

#if defined(__GLIBC__)
int
__real_open64(
    const char* _path,
    int         _flags,
    ...
);

#endif  // __GLIBC__
int
__real_openat(
    int         _dirfd,
    const char* _path,
    int         _flags,
    ...
);

#if defined(__GLIBC__)
int
__real_openat64(
    int         _dirfd,
    const char* _path,
    int         _flags,
    ...
);

#endif  // __GLIBC__
int
__real_creat(
    const char* _path,
    mode_t      _mode
);

#if defined(__GLIBC__)
int
__real_creat64(
    const char* _path,
    mode_t      _mode
);

#endif  // __GLIBC__
int
__real_close(
    int _fd
);

ssize_t
__real_read(
    int    _fd,
    void*  _buf,
    size_t _count
);

ssize_t
__real_pread(
    int    _fd,
    void*  _buf,
    size_t _count,
    long   _offset
);

#if defined(__GLIBC__)
ssize_t
__real_pread64(
    int     _fd,
    void*   _buf,
    size_t  _count,
    int64_t _offset
);

#endif  // __GLIBC__
ssize_t
__real_write(
    int         _fd,
    const void* _buf,
    size_t      _count
);

ssize_t
__real_pwrite(
    int         _fd,
    const void* _buf,
    size_t      _count,
    long        _offset
);

#if defined(__GLIBC__)
ssize_t
__real_pwrite64(
    int         _fd,
    const void* _buf,
    size_t      _count,
    int64_t     _offset
);

#endif  // __GLIBC__
long
__real_lseek(
    int  _fd,
    long _offset,
    int  _whence
);

#if defined(__GLIBC__)
int64_t
__real_lseek64(
    int     _fd,
    int64_t _offset,
    int     _whence
);

#endif  // __GLIBC__
int
__real_fsync(
    int _fd
);

int
__real_fdatasync(
    int _fd
);

int
__real_ftruncate(
    int  _fd,
    long _length
);

#if defined(__GLIBC__)
int
__real_ftruncate64(
    int     _fd,
    int64_t _length
);

#endif  // __GLIBC__
int
__real_truncate(
    const char* _path,
    long        _length
);

#if defined(__GLIBC__)
int
__real_truncate64(
    const char* _path,
    int64_t     _length
);

#endif  // __GLIBC__
int
__real_dup(
    int _fd
);

int
__real_dup2(
    int _fd,
    int _fd2
);

int
__real_rename(
    const char* _old,
    const char* _new
);

int
__real_renameat(
    int         _olddirfd,
    const char* _old,
    int         _newdirfd,
    const char* _new
);

int
__real_unlink(
    const char* _path
);

int
__real_unlinkat(
    int         _dirfd,
    const char* _path,
    int         _flags
);

int
__real_remove(
    const char* _path
);

int
__real_mkdir(
    const char* _path,
    mode_t      _mode
);

int
__real_rmdir(
    const char* _path
);

FILE*
__real_fopen(
    const char* _path,
    const char* _mode
);

#if defined(__GLIBC__)
FILE*
__real_fopen64(
    const char* _path,
    const char* _mode
);

#endif  // __GLIBC__
FILE*
__real_fdopen(
    int         _fd,
    const char* _mode
);

int
__real_fclose(
    FILE* _stream
);

size_t
__real_fread(
    void*  _buf,
    size_t _size,
    size_t _count,
    FILE*  _stream
);

size_t
__real_fwrite(
    const void* _buf,
    size_t      _size,
    size_t      _count,
    FILE*       _stream
);

int
__real_fflush(
    FILE* _stream
);

int
__real_fseek(
    FILE* _stream,
    long  _offset,
    int   _whence
);

int
__real_fseeko(
    FILE* _stream,
    long  _offset,
    int   _whence
);

#if defined(__GLIBC__)
int
__real_fseeko64(
    FILE*   _stream,
    int64_t _offset,
    int     _whence
);

#endif  // __GLIBC__
char*
__real_fgets(
    char* _str,
    int   _num,
    FILE* _stream
);

int
__real_fputs(
    const char* _str,
    FILE*       _stream
);

#if defined(__GLIBC__)
ssize_t
__real___read_chk(
    int    _fd,
    void*  _buf,
    size_t _count,
    size_t _room
);

ssize_t
__real___pread_chk(
    int    _fd,
    void*  _buf,
    size_t _count,
    long   _offset,
    size_t _room
);

ssize_t
__real___pread64_chk(
    int     _fd,
    void*   _buf,
    size_t  _count,
    int64_t _offset,
    size_t  _room
);

size_t
__real___fread_chk(
    void*  _buf,
    size_t _room,
    size_t _size,
    size_t _count,
    FILE*  _stream
);

char*
__real___fgets_chk(
    char*  _str,
    size_t _room,
    int    _num,
    FILE*  _stream
);
#endif  // __GLIBC__

// the wrappers, which the link puts in front of each call
int
__wrap_open(
    const char* _path,
    int         _flags,
    ...
);

#if defined(__GLIBC__)
int
__wrap_open64(
    const char* _path,
    int         _flags,
    ...
);

#endif  // __GLIBC__
int
__wrap_openat(
    int         _dirfd,
    const char* _path,
    int         _flags,
    ...
);

#if defined(__GLIBC__)
int
__wrap_openat64(
    int         _dirfd,
    const char* _path,
    int         _flags,
    ...
);

#endif  // __GLIBC__
int
__wrap_creat(
    const char* _path,
    mode_t      _mode
);

#if defined(__GLIBC__)
int
__wrap_creat64(
    const char* _path,
    mode_t      _mode
);

#endif  // __GLIBC__
int
__wrap_close(
    int _fd
);

ssize_t
__wrap_read(
    int    _fd,
    void*  _buf,
    size_t _count
);

ssize_t
__wrap_pread(
    int    _fd,
    void*  _buf,
    size_t _count,
    long   _offset
);

#if defined(__GLIBC__)
ssize_t
__wrap_pread64(
    int     _fd,
    void*   _buf,
    size_t  _count,
    int64_t _offset
);

#endif  // __GLIBC__
ssize_t
__wrap_write(
    int         _fd,
    const void* _buf,
    size_t      _count
);

ssize_t
__wrap_pwrite(
    int         _fd,
    const void* _buf,
    size_t      _count,
    long        _offset
);

#if defined(__GLIBC__)
ssize_t
__wrap_pwrite64(
    int         _fd,
    const void* _buf,
    size_t      _count,
    int64_t     _offset
);

#endif  // __GLIBC__
long
__wrap_lseek(
    int  _fd,
    long _offset,
    int  _whence
);

#if defined(__GLIBC__)
int64_t
__wrap_lseek64(
    int     _fd,
    int64_t _offset,
    int     _whence
);

#endif  // __GLIBC__
int
__wrap_fsync(
    int _fd
);

int
__wrap_fdatasync(
    int _fd
);

int
__wrap_ftruncate(
    int  _fd,
    long _length
);

#if defined(__GLIBC__)
int
__wrap_ftruncate64(
    int     _fd,
    int64_t _length
);

#endif  // __GLIBC__
int
__wrap_truncate(
    const char* _path,
    long        _length
);

#if defined(__GLIBC__)
int
__wrap_truncate64(
    const char* _path,
    int64_t     _length
);

#endif  // __GLIBC__
int
__wrap_dup(
    int _fd
);

int
__wrap_dup2(
    int _fd,
    int _fd2
);

int
__wrap_rename(
    const char* _old,
    const char* _new
);

int
__wrap_renameat(
    int         _olddirfd,
    const char* _old,
    int         _newdirfd,
    const char* _new
);

int
__wrap_unlink(
    const char* _path
);

int
__wrap_unlinkat(
    int         _dirfd,
    const char* _path,
    int         _flags
);

int
__wrap_remove(
    const char* _path
);

int
__wrap_mkdir(
    const char* _path,
    mode_t      _mode
);

int
__wrap_rmdir(
    const char* _path
);

FILE*
__wrap_fopen(
    const char* _path,
    const char* _mode
);

#if defined(__GLIBC__)
FILE*
__wrap_fopen64(
    const char* _path,
    const char* _mode
);

#endif  // __GLIBC__
FILE*
__wrap_fdopen(
    int         _fd,
    const char* _mode
);

int
__wrap_fclose(
    FILE* _stream
);

size_t
__wrap_fread(
    void*  _buf,
    size_t _size,
    size_t _count,
    FILE*  _stream
);

size_t
__wrap_fwrite(
    const void* _buf,
    size_t      _size,
    size_t      _count,
    FILE*       _stream
);

int
__wrap_fflush(
    FILE* _stream
);

int
__wrap_fseek(
    FILE* _stream,
    long  _offset,
    int   _whence
);

int
__wrap_fseeko(
    FILE* _stream,
    long  _offset,
    int   _whence
);

#if defined(__GLIBC__)
int
__wrap_fseeko64(
    FILE*   _stream,
    int64_t _offset,
    int     _whence
);

#endif  // __GLIBC__
char*
__wrap_fgets(
    char* _str,
    int   _num,
    FILE* _stream
);

int
__wrap_fputs(
    const char* _str,
    FILE*       _stream
);

#if defined(__GLIBC__)
ssize_t
__wrap___read_chk(
    int    _fd,
    void*  _buf,
    size_t _count,
    size_t _room
);

ssize_t
__wrap___pread_chk(
    int    _fd,
    void*  _buf,
    size_t _count,
    long   _offset,
    size_t _room
);

ssize_t
__wrap___pread64_chk(
    int     _fd,
    void*   _buf,
    size_t  _count,
    int64_t _offset,
    size_t  _room
);

size_t
__wrap___fread_chk(
    void*  _buf,
    size_t _room,
    size_t _size,
    size_t _count,
    FILE*  _stream
);

char*
__wrap___fgets_chk(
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
__wrap_open
  Asked by its path; the descriptor it opens is followed by it.
*/
int
__wrap_open(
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

    fd = __real_open(_path,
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
__wrap_open64
  As __wrap_open.
*/
int
__wrap_open64(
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

    fd = __real_open64(_path,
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
__wrap_openat
  Asked by the path as given, relative to its directory or not.
*/
int
__wrap_openat(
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

    fd = __real_openat(_dirfd,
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
__wrap_openat64
  As __wrap_openat.
*/
int
__wrap_openat64(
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

    fd = __real_openat64(_dirfd,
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
__wrap_creat
  An open, asked by its path.
*/
int
__wrap_creat(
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

    fd = __real_creat(_path,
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
__wrap_creat64
  As __wrap_creat.
*/
int
__wrap_creat64(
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

    fd = __real_creat64(_path,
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
__wrap_close
  Closed whatever the fault point says, as a failed close is.
*/
int
__wrap_close(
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

    result = __real_close(_fd);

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
__wrap_read
  A failure, or a read of fewer bytes, even none.
*/
ssize_t
__wrap_read(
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

    return __real_read(_fd,
                       _buf,
                       allowed);
}

/*
__wrap_pread
  As __wrap_read.
*/
ssize_t
__wrap_pread(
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

    return __real_pread(_fd,
                        _buf,
                        allowed,
                        _offset);
}

#if defined(__GLIBC__)

/*
__wrap_pread64
  As __wrap_read.
*/
ssize_t
__wrap_pread64(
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

    return __real_pread64(_fd,
                          _buf,
                          allowed,
                          _offset);
}

#endif  // __GLIBC__

/*
__wrap_write
  A failure, or a write of fewer bytes, even none.
*/
ssize_t
__wrap_write(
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

    return __real_write(_fd,
                        _buf,
                        allowed);
}

/*
__wrap_pwrite
  As __wrap_write.
*/
ssize_t
__wrap_pwrite(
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

    return __real_pwrite(_fd,
                         _buf,
                         allowed,
                         _offset);
}

#if defined(__GLIBC__)

/*
__wrap_pwrite64
  As __wrap_write.
*/
ssize_t
__wrap_pwrite64(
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

    return __real_pwrite64(_fd,
                           _buf,
                           allowed,
                           _offset);
}

#endif  // __GLIBC__

/*
__wrap_lseek
  A seek on the descriptor.
*/
long
__wrap_lseek(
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

    return __real_lseek(_fd,
                        _offset,
                        _whence);
}

#if defined(__GLIBC__)

/*
__wrap_lseek64
  As __wrap_lseek.
*/
int64_t
__wrap_lseek64(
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

    return __real_lseek64(_fd,
                          _offset,
                          _whence);
}

#endif  // __GLIBC__

/*
__wrap_fsync
  A sync of the descriptor.
*/
int
__wrap_fsync(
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

    return __real_fsync(_fd);
}

/*
__wrap_fdatasync
  A sync of the descriptor.
*/
int
__wrap_fdatasync(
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

    return __real_fdatasync(_fd);
}

/*
__wrap_ftruncate
  A truncate of the descriptor.
*/
int
__wrap_ftruncate(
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

    return __real_ftruncate(_fd,
                            _length);
}

#if defined(__GLIBC__)

/*
__wrap_ftruncate64
  As __wrap_ftruncate.
*/
int
__wrap_ftruncate64(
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

    return __real_ftruncate64(_fd,
                              _length);
}

#endif  // __GLIBC__

/*
__wrap_truncate
  A truncate, asked by its path.
*/
int
__wrap_truncate(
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

    return __real_truncate(_path,
                           _length);
}

#if defined(__GLIBC__)

/*
__wrap_truncate64
  As __wrap_truncate.
*/
int
__wrap_truncate64(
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

    return __real_truncate64(_path,
                             _length);
}

#endif  // __GLIBC__

/*
__wrap_dup
  A dup of the descriptor; the copy is not followed.
*/
int
__wrap_dup(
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

    return __real_dup(_fd);
}

/*
__wrap_dup2
  As __wrap_dup.
*/
int
__wrap_dup2(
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

    return __real_dup2(_fd,
                       _fd2);
}

/*
__wrap_rename
  Asked by either name.
*/
int
__wrap_rename(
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

    return __real_rename(_old,
                         _new);
}

/*
__wrap_renameat
  Asked by either name, as given.
*/
int
__wrap_renameat(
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

    return __real_renameat(_olddirfd,
                           _old,
                           _newdirfd,
                           _new);
}

/*
__wrap_unlink
  A removal, asked by its path.
*/
int
__wrap_unlink(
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

    return __real_unlink(_path);
}

/*
__wrap_unlinkat
  A directory's removal with AT_REMOVEDIR, a file's without.
*/
int
__wrap_unlinkat(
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

    return __real_unlinkat(_dirfd,
                           _path,
                           _flags);
}

/*
__wrap_remove
  A removal, asked by its path.
*/
int
__wrap_remove(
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

    return __real_remove(_path);
}

/*
__wrap_mkdir
  Asked by its path.
*/
int
__wrap_mkdir(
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

    return __real_mkdir(_path,
                        _mode);
}

/*
__wrap_rmdir
  Asked by its path.
*/
int
__wrap_rmdir(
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

    return __real_rmdir(_path);
}

/*
__wrap_fopen
  Asked by its path; the stream it opens, and its descriptor, are
followed by it.
*/
FILE*
__wrap_fopen(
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

    stream = __real_fopen(_path,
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
__wrap_fopen64
  As __wrap_fopen.
*/
FILE*
__wrap_fopen64(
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

    stream = __real_fopen64(_path,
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
__wrap_fdopen
  An open of the descriptor; the stream joins what follows it.
*/
FILE*
__wrap_fdopen(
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

    stream = __real_fdopen(_fd,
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
__wrap_fclose
  Closed whatever the fault point says, as a failed fclose is.
*/
int
__wrap_fclose(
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

    result = __real_fclose(_stream);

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
__wrap_fread
  A failure, or fewer whole items.
*/
size_t
__wrap_fread(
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

    return __real_fread(_buf,
                        _size,
                        count,
                        _stream);
}

/*
__wrap_fwrite
  A failure, or fewer whole items.
*/
size_t
__wrap_fwrite(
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

    return __real_fwrite(_buf,
                         _size,
                         count,
                         _stream);
}

/*
__wrap_fflush
  A sync of the stream, or of every stream for NULL.
*/
int
__wrap_fflush(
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

    return __real_fflush(_stream);
}

/*
__wrap_fseek
  A seek on the stream.
*/
int
__wrap_fseek(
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

    return __real_fseek(_stream,
                        _offset,
                        _whence);
}

/*
__wrap_fseeko
  As __wrap_fseek.
*/
int
__wrap_fseeko(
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

    return __real_fseeko(_stream,
                         _offset,
                         _whence);
}

#if defined(__GLIBC__)

/*
__wrap_fseeko64
  As __wrap_fseek.
*/
int
__wrap_fseeko64(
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

    return __real_fseeko64(_stream,
                           _offset,
                           _whence);
}

#endif  // __GLIBC__

/*
__wrap_fgets
  A failure, or a shorter line, one character at least.
*/
char*
__wrap_fgets(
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

    return __real_fgets(_str,
                        num,
                        _stream);
}

/*
__wrap_fputs
  A failure, or the part allowed and then a full disk.
*/
int
__wrap_fputs(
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
            (void)__real_fwrite(_str,
                                1,
                                allowed,
                                _stream);
            errno = ENOSPC;

            return EOF;
        }
    }

    return __real_fputs(_str,
                        _stream);
}

#if defined(__GLIBC__)

/*
__wrap___read_chk
  glibc's fortified read, as __wrap_read.
*/
ssize_t
__wrap___read_chk(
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

    return __real___read_chk(_fd,
                             _buf,
                             allowed,
                             _room);
}

/*
__wrap___pread_chk
  glibc's fortified pread, as __wrap_read.
*/
ssize_t
__wrap___pread_chk(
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

    return __real___pread_chk(_fd,
                              _buf,
                              allowed,
                              _offset,
                              _room);
}

/*
__wrap___pread64_chk
  glibc's fortified pread64, as __wrap_read.
*/
ssize_t
__wrap___pread64_chk(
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

    return __real___pread64_chk(_fd,
                                _buf,
                                allowed,
                                _offset,
                                _room);
}

/*
__wrap___fread_chk
  glibc's fortified fread, as __wrap_fread.
*/
size_t
__wrap___fread_chk(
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

    return __real___fread_chk(_buf,
                              _room,
                              _size,
                              count,
                              _stream);
}

/*
__wrap___fgets_chk
  glibc's fortified fgets, as __wrap_fgets.
*/
char*
__wrap___fgets_chk(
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

    return __real___fgets_chk(_str,
                              _room,
                              num,
                              _stream);
}

#endif  // __GLIBC__


#endif  // D_INTERNAL_TEST_WRAP_FILES
