/*******************************************************************************
* djinterp [test]                                                   wrap_tests.c
*
* test_wrap.c's wrappers of the C library's time calls, and
* test_wrap_files.c's of its file calls, in a program whose link wraps them
* (dtest_wrap_libc): with a test's clock on, clock_gettime, gettimeofday,
* time and timespec_get read it, and nanosleep, clock_nanosleep, usleep and
* sleep move it and return at once; with none, each is the C library's, and
* its sources see D_TEST_WRAPPED_TIME 1 (test_wrap.h). A test's faults fail
* open, read, write, close, fopen, fwrite, fputs, fclose, rename, unlink and
* mkdir, by their paths, and a call through filesys is asked once, at
* filesys's own point; its sources see D_TEST_WRAPPED_FILES 1. Registered
* tests, run by djinterp_c_test_main's main, on an ELF system with POSIX,
* where the wrap is.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/wrap/wrap_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
#define D_TEST_MODULE wrap
// std
#include <errno.h>     // EACCES, EBADF, EIO, ENOSPC, EXDEV
#include <fcntl.h>     // open, O_CREAT
#include <stdio.h>     // fopen, fwrite, fputs, fclose, snprintf
#include <string.h>    // memcmp
#include <sys/stat.h>  // mkdir
#include <sys/time.h>  // gettimeofday
#include <time.h>      // clock_gettime, nanosleep, time
#include <unistd.h>    // read, write, close, lseek, unlink, sleep, usleep
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST
#include "../../../../../../inc/djinterp/modules/test/c/test_wrap.h"   // D_TEST_WRAPPED_TIME
#include "../../../../../../inc/djinterp/c/filesys/dfile.h"            // d_file_open


// usleep is not POSIX 2008's: glibc declares it for _DEFAULT_SOURCE, which a
// strict level leaves out
int
usleep(
    unsigned int _usec
);

/*
d_internal_tests_wrap_ns
  A reading in nanoseconds.
*/
static int64_t
d_internal_tests_wrap_ns(
    clockid_t _clock_id
)
{
    struct timespec ts = {0};

    (void)clock_gettime(_clock_id,
                        &ts);

    return ((int64_t)ts.tv_sec * 1000000000) + (int64_t)ts.tv_nsec;
}

D_TEST(time, reads, "clock_gettime, gettimeofday and time read the clock")
{
    struct timeval tv    = {0};
    int64_t        first = 0;

    D_TEST_REQUIRE(d_test_clock_begin());
    first = d_internal_tests_wrap_ns(CLOCK_MONOTONIC);
    D_TEST_EXPECT(d_internal_tests_wrap_ns(CLOCK_MONOTONIC) == first);
    D_TEST_REQUIRE(d_test_clock_advance_ms(2500));
    D_TEST_EXPECT(d_internal_tests_wrap_ns(CLOCK_MONOTONIC) - first ==
                  (int64_t)2500000000);

    // the calendar
    D_TEST_REQUIRE(d_test_clock_set_wall_ns((int64_t)1000000 * 1000000000 +
                                            500000000));
    D_TEST_EXPECT(time(NULL) == (time_t)1000000);
    D_TEST_EXPECT(gettimeofday(&tv,
                               NULL) == 0);
    D_TEST_EXPECT( (tv.tv_sec == 1000000) &&
                   (tv.tv_usec == 500000) );
    D_TEST_EXPECT(d_internal_tests_wrap_ns(CLOCK_REALTIME) ==
                  (int64_t)1000000 * 1000000000 + 500000000);
    d_test_clock_end();

    return true;
}

D_TEST(time, sleeps, "the C library's sleeps move the clock, at once")
{
    const struct timespec hour  = { 3600, 0 };
    int64_t               real  = 0;
    int64_t               first = 0;
    struct timespec       to    = {0};

    D_TEST_REQUIRE(d_test_clock_begin());
    real  = d_test_clock_real_ns();
    first = d_internal_tests_wrap_ns(CLOCK_MONOTONIC);
    D_TEST_EXPECT(nanosleep(&hour,
                            NULL) == 0);
    D_TEST_EXPECT(sleep(60u) == 0u);
    D_TEST_EXPECT(usleep(250000u) == 0);
    D_TEST_EXPECT(clock_nanosleep(CLOCK_MONOTONIC,
                                  0,
                                  &hour,
                                  NULL) == 0);
    D_TEST_EXPECT(d_internal_tests_wrap_ns(CLOCK_MONOTONIC) - first ==
                  (int64_t)7260250000000);

    // to a time ahead: the clock moves to it; to one passed, not at all
    to.tv_sec  = (time_t)((first / 1000000000) + 10000);
    to.tv_nsec = 0;
    D_TEST_EXPECT(clock_nanosleep(CLOCK_MONOTONIC,
                                  TIMER_ABSTIME,
                                  &to,
                                  NULL) == 0);
    D_TEST_EXPECT(d_internal_tests_wrap_ns(CLOCK_MONOTONIC) ==
                  (int64_t)to.tv_sec * 1000000000);
    D_TEST_EXPECT(clock_nanosleep(CLOCK_MONOTONIC,
                                  TIMER_ABSTIME,
                                  &to,
                                  NULL) == 0);
    D_TEST_EXPECT(d_internal_tests_wrap_ns(CLOCK_MONOTONIC) ==
                  (int64_t)to.tv_sec * 1000000000);
    D_TEST_EXPECT(d_test_clock_sleeps() == 5u);

    // none of it in real time
    D_TEST_EXPECT(d_test_clock_real_ns() - real < 1000000000);
    d_test_clock_end();

    return true;
}

D_TEST(time, wrapped, "the program's sources are told the calls are wrapped")
{
    D_TEST_EXPECT(D_TEST_WRAPPED_TIME == 1);

    return true;
}

D_TEST(time, platform, "with no clock on, each call is the C library's")
{
    const struct timespec tick  = { 0, 2000000 };
    const int64_t         first = d_internal_tests_wrap_ns(CLOCK_MONOTONIC);

    D_TEST_REQUIRE(!d_test_clock_on());
    D_TEST_EXPECT(nanosleep(&tick,
                            NULL) == 0);
    D_TEST_EXPECT(d_internal_tests_wrap_ns(CLOCK_MONOTONIC) - first >=
                  2000000);
    D_TEST_EXPECT(time(NULL) > (time_t)(86400 * 365));

    return true;
}

D_TEST_TAGGED(time, tagged, "a test tagged clock reads it through the calls",
              D_TEST_CLOCK_TAG)
{
    const int64_t first = d_internal_tests_wrap_ns(CLOCK_MONOTONIC);

    D_TEST_REQUIRE(d_test_clock_on());
    D_TEST_EXPECT(sleep(5u) == 0u);
    D_TEST_EXPECT(d_internal_tests_wrap_ns(CLOCK_MONOTONIC) - first ==
                  (int64_t)5000000000);

    return true;
}

// the file calls are POSIX's, which a Unix has; the program is built only on
// an ELF system, where the wrap works
#if defined(__unix__)

/*
d_internal_tests_wrap_path
  A scratch path in the test's temporary directory, made before any fault is
armed.
*/
static bool
d_internal_tests_wrap_path(
    char*       _path,
    size_t      _size,
    const char* _name
)
{
    const char* const dir = d_test_temp_dir();

    return ( (dir) &&
             (snprintf(_path,
                       _size,
                       "%s/%s",
                       dir,
                       _name) < (int)_size) );
}

D_TEST(files, wrapped, "the program's sources are told the file calls are")
{
    D_TEST_EXPECT(D_TEST_WRAPPED_FILES == 1);

    return true;
}

D_TEST(files, descriptors, "open, read, write and close meet a test's faults")
{
    char    path[600] = {0};
    char    buf[16]   = {0};
    int     fd        = -1;

    D_TEST_REQUIRE(d_internal_tests_wrap_path(path,
                                              sizeof(path),
                                              "wrap_desc.txt"));

    // a refused open, then one let through
    D_TEST_REQUIRE(d_test_fault(D_IO_OP_OPEN,
                                "*wrap_desc.txt",
                                1u,
                                EACCES) >= 0);
    errno = 0;
    D_TEST_EXPECT(open(path,
                       O_WRONLY | O_CREAT,
                       0600) == -1);
    D_TEST_EXPECT(errno == EACCES);
    fd = open(path,
              O_RDWR | O_CREAT | O_TRUNC,
              0600);
    D_TEST_REQUIRE(fd >= 0);

    // a short write, then a refused one, by the path it was opened with
    D_TEST_REQUIRE(d_test_fault_short(D_IO_OP_WRITE,
                                      "*wrap_desc.txt",
                                      1u,
                                      3u) >= 0);
    D_TEST_REQUIRE(d_test_fault(D_IO_OP_WRITE,
                                "*wrap_desc.txt",
                                2u,
                                ENOSPC) >= 0);
    D_TEST_EXPECT(write(fd,
                        "abcdef",
                        6u) == 3);
    errno = 0;
    D_TEST_EXPECT(write(fd,
                        "abcdef",
                        6u) == -1);
    D_TEST_EXPECT(errno == ENOSPC);

    // a short read
    D_TEST_REQUIRE(lseek(fd,
                         0,
                         SEEK_SET) == 0);
    D_TEST_REQUIRE(d_test_fault_short(D_IO_OP_READ,
                                      NULL,
                                      1u,
                                      2u) >= 0);
    D_TEST_EXPECT(read(fd,
                       buf,
                       sizeof(buf)) == 2);
    D_TEST_EXPECT(memcmp(buf,
                         "ab",
                         2u) == 0);

    // a failed close closes all the same
    D_TEST_REQUIRE(d_test_fault(D_IO_OP_CLOSE,
                                NULL,
                                1u,
                                EIO) >= 0);
    errno = 0;
    D_TEST_EXPECT(close(fd) == -1);
    D_TEST_EXPECT(errno == EIO);
    errno = 0;
    D_TEST_EXPECT(close(fd) == -1);
    D_TEST_EXPECT(errno == EBADF);

    return true;
}

D_TEST(files, streams, "fopen, fwrite, fputs and fclose meet them too")
{
    char  path[600] = {0};
    FILE* stream    = NULL;

    D_TEST_REQUIRE(d_internal_tests_wrap_path(path,
                                              sizeof(path),
                                              "wrap_stream.txt"));
    D_TEST_REQUIRE(d_test_fault_every(D_IO_OP_WRITE,
                                      "*wrap_stream.txt",
                                      ENOSPC) >= 0);
    stream = fopen(path,
                   "w");
    D_TEST_REQUIRE(stream != NULL);
    errno = 0;
    D_TEST_EXPECT(fwrite("abc",
                         1u,
                         3u,
                         stream) == 0u);
    D_TEST_EXPECT(errno == ENOSPC);
    errno = 0;
    D_TEST_EXPECT(fputs("abc",
                        stream) == EOF);
    D_TEST_EXPECT(errno == ENOSPC);
    d_test_faults_disarm();
    D_TEST_REQUIRE(d_test_fault(D_IO_OP_CLOSE,
                                "*wrap_stream.txt",
                                1u,
                                EIO) >= 0);
    errno = 0;
    D_TEST_EXPECT(fclose(stream) == EOF);
    D_TEST_EXPECT(errno == EIO);

    return true;
}

D_TEST(files, paths, "rename, unlink, mkdir and rmdir meet them by their paths")
{
    char path[600]  = {0};
    char moved[600] = {0};
    int  fd         = -1;

    D_TEST_REQUIRE(d_internal_tests_wrap_path(path,
                                              sizeof(path),
                                              "wrap_path.txt"));
    D_TEST_REQUIRE(d_internal_tests_wrap_path(moved,
                                              sizeof(moved),
                                              "wrap_moved.txt"));
    fd = open(path,
              O_WRONLY | O_CREAT,
              0600);
    D_TEST_REQUIRE(fd >= 0);
    (void)close(fd);

    // by either name
    D_TEST_REQUIRE(d_test_fault_every(D_IO_OP_RENAME,
                                      "*wrap_moved.txt",
                                      EXDEV) >= 0);
    errno = 0;
    D_TEST_EXPECT(rename(path,
                         moved) == -1);
    D_TEST_EXPECT(errno == EXDEV);
    D_TEST_REQUIRE(d_test_fault_every(D_IO_OP_REMOVE,
                                      "*wrap_path.txt",
                                      EACCES) >= 0);
    errno = 0;
    D_TEST_EXPECT(unlink(path) == -1);
    D_TEST_EXPECT(errno == EACCES);
    D_TEST_REQUIRE(d_test_fault_every(D_IO_OP_MKDIR,
                                      NULL,
                                      ENOSPC) >= 0);
    errno = 0;
    D_TEST_EXPECT(mkdir(moved,
                        0700) == -1);
    D_TEST_EXPECT(errno == ENOSPC);
    d_test_faults_disarm();
    D_TEST_EXPECT(unlink(path) == 0);

    return true;
}

D_TEST(files, once, "a call through filesys is asked once, at filesys's point")
{
    char path[600] = {0};
    int  handle    = -1;
    int  counter   = -1;
    int  fd        = -1;

    D_TEST_REQUIRE(d_internal_tests_wrap_path(path,
                                              sizeof(path),
                                              "wrap_once.txt"));
    handle  = d_test_fault_every(D_IO_OP_OPEN,
                                 "*wrap_none*",
                                 EACCES);
    counter = d_test_fault_every(D_IO_OP_WRITE,
                                 NULL,
                                 0);
    D_TEST_REQUIRE( (handle >= 0) &&
                    (counter >= 0) );

    // filesys's open asks at its own point, and its open(2) is not asked
    fd = d_file_open(path,
                     O_WRONLY | O_CREAT,
                     0600);
    D_TEST_REQUIRE(fd >= 0);
    D_TEST_EXPECT(d_file_write_fd(fd,
                                  "a",
                                  1u) == 1);
    (void)d_file_close_fd(fd);
    D_TEST_EXPECT(d_test_fault_calls(counter) == 1u);

    // the C library's own open is asked at its wrapper
    fd = open(path,
              O_WRONLY);
    D_TEST_REQUIRE(fd >= 0);
    D_TEST_EXPECT(write(fd,
                        "b",
                        1u) == 1);
    (void)close(fd);
    D_TEST_EXPECT(d_test_fault_calls(counter) == 2u);
    D_TEST_EXPECT(d_test_fault_calls(handle) == 0u);

    return true;
}


#endif  // __unix__
