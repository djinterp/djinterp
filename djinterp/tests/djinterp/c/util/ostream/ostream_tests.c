/*******************************************************************************
* djinterp [utility]                                             ostream_tests.c
*
*   The output stream's suite, in DTest's C face (modules/test/c/test_suite.h):
* the kernel (c/util/ostream/ostream.h), its destinations - a sink, a fixed
* array, a dj_string, a fan-out, a FILE*, the console - the cursors, and the
* formatting unit (c/text/ostream_format.h). Each group below is a test of
* the module "ostream", in a block per header, and each of its checks is
* recorded against that test, so a failing check does not stop its group.
*
*   A DIFFERENTIAL TEST CARRIES MOST OF THE WEIGHT. d_tests_ostream_random
* replays thousands of random operation sequences - writes of every length,
* single characters, cursor batches, reserve and commit, integers, fills,
* flushes - onto every kind of destination at once, and holds each to a
* plain byte array that received the same bytes. Window boundaries, drains,
* growth and spills fall wherever the dice put them.
*
*   The double checks under de_DE.UTF-8 and ps_AF.UTF-8 are left out, with a
* note, where those locales are not installed (localedef -i de_DE -f UTF-8
* de_DE.UTF-8). The console check redirects stdout, so it runs on POSIX only.
* The append check's two writers are processes on POSIX and threads on Windows,
* each with a stream of its own; it is skipped elsewhere. Under Wine, whose
* append is a look at the file's size and then a write, torn records are only
* noted.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/ostream/ostream_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.28
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./ostream_tests.h"  // corresponding header
// std
#include <errno.h>    // errno, ENOENT, EIO
#include <limits.h>   // INT_MIN, LONG_MIN, LONG_MAX, ULONG_MAX
#include <locale.h>   // setlocale
#include <math.h>     // NAN, INFINITY
#include <stdbool.h>  // bool
#include <stdio.h>    // printf, snprintf, fread, FILE
#include <stdlib.h>   // malloc, free
#include <string.h>   // memcmp, memset, strlen, strcmp
// djinterp
#include "../../../../../inc/djinterp/c/util/ostream/ostream.h"  // the kernel
#include "../../../../../inc/djinterp/c/util/ostream/ostream_console.h"  // dj_ostream
#include "../../../../../inc/djinterp/c/util/ostream/ostream_file.h"  // FILE*
#include "../../../../../inc/djinterp/c/text/ostream_format.h"        // doubles
#include "../../../../../inc/djinterp/c/util/sink_common.h"  // spans, sinks
#include "../../../../../inc/djinterp/c/dstring.h"  // dj_string
#include "../../../../../inc/djinterp/c/filesys/file_desc.h"  // d_file_dup_fd
#include "../../../../../inc/djinterp/c/filesys/file_open.h"  // d_file_open_stream
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // dj_test_suite
#include "../../../../../inc/djinterp/config/c/util/ostream/cfg_ostream.h"  // D_CFG_OSTREAM_CONSOLE_POSIX
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // INT64_MIN

#if (D_INTERNAL_OSTREAM_CONSOLE == D_CFG_OSTREAM_CONSOLE_POSIX)
    #include <fcntl.h>     // O_WRONLY, O_CREAT, O_TRUNC
    #include <pthread.h>   // pthread_create, pthread_join
    #include <sys/wait.h>  // waitpid, WIFEXITED, WEXITSTATUS
    #include <unistd.h>    // fork, _exit


    // D_TESTS_OSTREAM_THREADS
    //   constant: 1 where the locale race can be run (POSIX threads).
    #define D_TESTS_OSTREAM_THREADS  1
#else
    // D_TESTS_OSTREAM_THREADS
    //   constant: 0 where it cannot.
    #define D_TESTS_OSTREAM_THREADS  0
#endif

// D_TESTS_OSTREAM_APPENDERS
//   constant: how two writers append at once: 1, forked processes; 2, threads
// of Windows'; 0, not at all.
#if (D_TESTS_OSTREAM_THREADS == 1)
    #define D_TESTS_OSTREAM_APPENDERS  1
#elif ( (D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)) &&                                 \
        (!D_FILE_BACKEND_IS_STDC) )
    // djinterp
    #include "../../../../../inc/djinterp/c/filesys/file_windows.h"  // <windows.h> lean
    // windows
    #include <process.h>  // _beginthreadex
    #include <windows.h>  // CreateEventW, SetEvent, WaitForSingleObject,
                          // CloseHandle, GetModuleHandleW, GetProcAddress

    #define D_TESTS_OSTREAM_APPENDERS  2
#else
    #define D_TESTS_OSTREAM_APPENDERS  0
#endif

// D_TESTS_OSTREAM_CHECK
//   macro: one check, recorded against the test open in the suite.
#define D_TESTS_OSTREAM_CHECK(expr)                                            \
    d_tests_ostream_check(((expr) ? 1 : 0),                                    \
                          #expr,                                               \
                          __LINE__)

// D_TESTS_OSTREAM_CAPACITY
//   constant: the bytes a test sink holds.
#define D_TESTS_OSTREAM_CAPACITY  (1u << 20)

// dj_internal_tests_ostream_suite
//   the suite being built, for the checks; set by d_tests_ostream_all.
static struct dj_test_suite* dj_internal_tests_ostream_suite;

// dj_internal_tests_ostream_failures
//   the checks that failed, so the differential test can stop at its first
// failing run.
static size_t dj_internal_tests_ostream_failures;

/**
 * @brief Records one check against the open test, and counts it when it failed.
 *
 * @param[in] _ok          the check's result; nonzero passes.
 * @param[in] _expression  the check's text, as written.
 * @param[in] _line        the line the check is on.
 * @return true if the check passed.
 */
static
bool
d_tests_ostream_check(
    int         _ok,
    const char* _expression,
    int         _line
)
{
    if (_ok == 0)
    {
        ++dj_internal_tests_ostream_failures;
    }

    return d_test_suite_check(dj_internal_tests_ostream_suite,
                              (_ok != 0),
                              _expression,
                              __FILE__,
                              _line);
}


//==============================================================================
// 1.  A TEST SINK
//==============================================================================

// dj_tests_ostream_sink
//   struct: a sink's context that keeps what it is given, counts its calls,
// and refuses everything past fail_after bytes when that is not 0.
struct dj_tests_ostream_sink
{
    unsigned char* data;
    size_t         size;
    size_t         calls;
    size_t         fail_after;
    int            fail_errno;
    int            flushes;
    int            closes;
    int            released;
};

/**
 * @brief The test sink's write.
 *
 * @param[in,out] _context  the struct dj_tests_ostream_sink.
 * @param[in]     _data     the bytes.
 * @param[in]     _size     how many.
 * @return _size; 0 when it fails.
 *
 * It keeps the bytes, unless they would pass fail_after; then it sets errno and
 * takes none.
 */
static
size_t
d_tests_ostream_sink_write(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_tests_ostream_sink* const sink =
        (struct dj_tests_ostream_sink*)_context;

    ++sink->calls;

    if ( ( (sink->fail_after != 0u) &&
           ((sink->size + _size) > sink->fail_after) ) ||
         ((sink->size + _size) > D_TESTS_OSTREAM_CAPACITY) )
    {
        errno = sink->fail_errno;

        return 0u;
    }

    memcpy(sink->data + sink->size,
           _data,
           _size);
    sink->size += _size;

    return _size;
}

/**
 * @brief The test sink's flush, which it counts.
 *
 * @param[in,out] _context  the struct dj_tests_ostream_sink.
 * @return 1.
 */
static
int32_t
d_tests_ostream_sink_flush(
    void* _context
)
{
    ++((struct dj_tests_ostream_sink*)_context)->flushes;

    return 1;
}

/**
 * @brief The test sink's close, which it counts with whether it released.
 *
 * @param[in,out] _context  the struct dj_tests_ostream_sink.
 * @param[in]     _release  nonzero to release.
 * @return 1.
 */
static
int32_t
d_tests_ostream_sink_close(
    void*   _context,
    int32_t _release
)
{
    struct dj_tests_ostream_sink* const sink =
        (struct dj_tests_ostream_sink*)_context;

    ++sink->closes;
    sink->released += (_release != 0) ? 1 : 0;

    return 1;
}

// dj_internal_tests_ostream_sink_ops
//   table: the test sink's operations.
static const struct dj_ostream_ops dj_internal_tests_ostream_sink_ops =
{
    sizeof(struct dj_ostream_ops),
    NULL,
    &d_tests_ostream_sink_flush,
    &d_tests_ostream_sink_close,
    NULL
};

/**
 * @brief Makes a test sink with its storage.
 *
 * @return the sink, empty.
 */
static
struct dj_tests_ostream_sink
d_tests_ostream_sink_new(void)
{
    struct dj_tests_ostream_sink sink;  // filled before it is read

    memset(&sink,
           0,
           sizeof(sink));
    sink.data       = (unsigned char*)malloc(D_TESTS_OSTREAM_CAPACITY);
    sink.fail_errno = EIO;

    return sink;
}

/**
 * @brief The test sink as a struct dj_pack_sink.
 *
 * @param[in,out] _sink  the test sink.
 * @return the struct dj_pack_sink writing to it.
 */
static
struct dj_pack_sink
d_tests_ostream_as_pack(
    struct dj_tests_ostream_sink* _sink
)
{
    struct dj_pack_sink sink = { .write   = &d_tests_ostream_sink_write,
                                 .context = _sink };

    return sink;
}

/**
 * @brief Whether a test sink holds exactly a C string's bytes.
 *
 * @param[in] _sink      the test sink.
 * @param[in] _expected  the bytes expected, terminated.
 * @return true when it does.
 */
static
bool
d_tests_ostream_sink_is(
    const struct dj_tests_ostream_sink* _sink,
    const char*                         _expected
)
{
    const size_t length = strlen(_expected);

    return ( (_sink->size == length) &&
             (memcmp(_sink->data,
                     _expected,
                     length) == 0) );
}


//==============================================================================
// 2.  GROUPS
//==============================================================================

/*
d_tests_ostream_init
  The contract of d_ostream_init and its refusals.
  Tests the following:
  - a transport is accepted, unbuffered, and ready
  - neither a write nor a grow, and both, are refused as INVALID
  - OWNS_CONTEXT without a close slot is refused, and the stream owns nothing
  - a table smaller than its first version is refused
  - a refused stream's writes, flush and close are safe and fail
  - one UTF-8 choice is kept from the flags, and both are refused
*/
static
bool
d_tests_ostream_init(void)
{
    struct dj_tests_ostream_sink sink  = d_tests_ostream_sink_new();
    struct dj_ostream_ops        small = dj_internal_tests_ostream_sink_ops;

    struct dj_pack_sink none = { .write   = NULL,
                                 .context = NULL };
    small.size   = sizeof(size_t);

    struct dj_ostream os;  // filled before it is read
    D_TESTS_OSTREAM_CHECK(d_ostream_init(&os,
                                         d_tests_ostream_as_pack(&sink),
                                         NULL,
                                         0) == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_is_ok(&os) == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_init(&os,
                                         none,
                                         NULL,
                                         0) == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_status(&os) == D_OSTREAM_INVALID);
    D_TESTS_OSTREAM_CHECK(d_ostream_last_errno(&os) == EINVAL);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "x") == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_flush(&os) == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_init(&os,
                                         d_tests_ostream_as_pack(&sink),
                                         NULL,
                                         D_OSTREAM_OWNS_CONTEXT) == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 0);
    D_TESTS_OSTREAM_CHECK(sink.closes == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_init(&os,
                                         d_tests_ostream_as_pack(&sink),
                                         &small,
                                         0) == 0);
    D_TESTS_OSTREAM_CHECK( (d_ostream_init(&os,
                                           d_tests_ostream_as_pack(&sink),
                                           NULL,
                                           D_OSTREAM_UTF8_REFUSE) == 1) &&
                           (d_ostream_utf8(&os) == D_OSTREAM_UTF8_REFUSE) );
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);
    D_TESTS_OSTREAM_CHECK( (d_ostream_init(
                                &os,
                                d_tests_ostream_as_pack(&sink),
                                NULL,
                                D_OSTREAM_UTF8_REPLACE |
                                D_OSTREAM_UTF8_REFUSE) == 0)             &&
                           (d_ostream_status(&os) == D_OSTREAM_INVALID)  &&
                           (d_ostream_utf8(&os) == 0) );
    D_TESTS_OSTREAM_CHECK(d_ostream_init(NULL,
                                         d_tests_ostream_as_pack(&sink),
                                         NULL,
                                         0) == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_status(NULL) == D_OSTREAM_INVALID);
    D_TESTS_OSTREAM_CHECK(d_ostream_written(NULL) == 0u);
    free(sink.data);

    return true;
}

/*
d_tests_ostream_transport
  A transport's buffering and delivery.
  Tests the following:
  - unbuffered: every write is one sink call
  - buffered: writes gather until the buffer fills or the stream flushes
  - a write at least the buffer's size goes straight on, after the buffer
  - set_buffer delivers the old buffer first
  - written counts what is buffered and what is delivered
  - flush calls the flush slot; close calls the close slot, releasing only
    an owned context
  - a write after close is refused and recorded as CLOSED
*/
static
bool
d_tests_ostream_transport(void)
{
    struct dj_tests_ostream_sink sink = d_tests_ostream_sink_new();

    struct dj_ostream os;  // filled before it is read
    (void)d_ostream_init(&os,
                         d_tests_ostream_as_pack(&sink),
                         &dj_internal_tests_ostream_sink_ops,
                         D_OSTREAM_OWNS_CONTEXT);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "ab") == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_char(&os,
                                               'c') == 1);
    D_TESTS_OSTREAM_CHECK(sink.calls == 2u);
    unsigned char buffer[8];  // filled before it is read
    D_TESTS_OSTREAM_CHECK(d_ostream_set_buffer(&os,
                                               buffer,
                                               sizeof(buffer)));
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "defg") == 1);
    D_TESTS_OSTREAM_CHECK(sink.calls == 2u);
    D_TESTS_OSTREAM_CHECK(d_ostream_written(&os) == 7u);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "hijklmnop") == 1);
    D_TESTS_OSTREAM_CHECK(d_tests_ostream_sink_is(&sink,
                                                  "abcdefghijklmnop"));
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "q") == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_set_buffer(&os,
                                               NULL,
                                               0u) == 1);
    D_TESTS_OSTREAM_CHECK(d_tests_ostream_sink_is(&sink,
                                                  "abcdefghijklmnopq"));
    D_TESTS_OSTREAM_CHECK(d_ostream_set_buffer(&os,
                                               buffer,
                                               sizeof(buffer)));
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "rs") == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_flush(&os) == 1);
    D_TESTS_OSTREAM_CHECK(sink.flushes == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "t") == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);
    D_TESTS_OSTREAM_CHECK( (sink.closes == 1) &&
                           (sink.released == 1) );
    D_TESTS_OSTREAM_CHECK(d_tests_ostream_sink_is(&sink,
                                                  "abcdefghijklmnopqrst"));
    D_TESTS_OSTREAM_CHECK(d_ostream_written(&os) == 20u);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "u") == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_status(&os) == D_OSTREAM_CLOSED);
    D_TESTS_OSTREAM_CHECK(d_ostream_write(&os,
                                          "",
                                          0u) == 0);
    free(sink.data);

    return true;
}

/*
d_tests_ostream_failure
  The sticky status.
  Tests the following:
  - a refused delivery fails the stream with the sink's errno, at the drain
    that meets it
  - later writes are refused without reaching the sink
  - the caller's errno is restored on success
  - close reports the failure, and an owned context is still released
  - d_ostream_fail keeps the first failure only
  - a null write records INVALID
  - a caller's failure delivers what the stream had accepted first: a
    buffered transport's bytes reach the sink, and a fixed array keeps its
    text, terminated
*/
static
bool
d_tests_ostream_failure(void)
{
    struct dj_tests_ostream_sink sink = d_tests_ostream_sink_new();

    sink.fail_after = 6u;
    sink.fail_errno = ENOSPC;
    struct dj_ostream os;  // filled before it is read
    (void)d_ostream_init(&os,
                         d_tests_ostream_as_pack(&sink),
                         &dj_internal_tests_ostream_sink_ops,
                         D_OSTREAM_OWNS_CONTEXT);
    unsigned char buffer[4];  // filled before it is read
    (void)d_ostream_set_buffer(&os,
                               buffer,
                               sizeof(buffer));
    errno = 1234;
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "abcd") == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "ef") == 1);
    D_TESTS_OSTREAM_CHECK(errno == 1234);
    // "ghi" is buffered; the drain that refuses it comes with the next write
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "ghi") == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "jk") == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_status(&os) == D_OSTREAM_FAILED);
    D_TESTS_OSTREAM_CHECK(d_ostream_last_errno(&os) == ENOSPC);

    const size_t calls = sink.calls;

    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "x") == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_char(&os,
                                               'x') == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_reserve(&os,
                                            1u) == NULL);
    D_TESTS_OSTREAM_CHECK(sink.calls == calls);
    D_TESTS_OSTREAM_CHECK(d_ostream_fail(&os,
                                         D_OSTREAM_INVALID,
                                         1) == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_status(&os) == D_OSTREAM_FAILED);
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 0);
    D_TESTS_OSTREAM_CHECK(sink.released == 1);

    sink.fail_after = 0u;
    (void)d_ostream_init(&os,
                         d_tests_ostream_as_pack(&sink),
                         NULL,
                         0);
    D_TESTS_OSTREAM_CHECK(d_ostream_write(&os,
                                          NULL,
                                          3u) == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_status(&os) == D_OSTREAM_INVALID);
    (void)d_ostream_init(&os,
                         d_tests_ostream_as_pack(&sink),
                         NULL,
                         0);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               NULL) == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_status(&os) == D_OSTREAM_INVALID);
    free(sink.data);

    // a caller's failure: what the stream had accepted goes first
    {
        struct dj_tests_ostream_sink kept = d_tests_ostream_sink_new();

        (void)d_ostream_init(&os,
                             d_tests_ostream_as_pack(&kept),
                             NULL,
                             0);
        (void)d_ostream_set_buffer(&os,
                                   buffer,
                                   sizeof(buffer));
        D_TESTS_OSTREAM_CHECK( (d_ostream_write_cstr(&os,
                                                     "abc") == 1) &&
                               (kept.size == 0u) );
        D_TESTS_OSTREAM_CHECK(d_ostream_fail(&os,
                                             D_OSTREAM_INVALID,
                                             EINVAL) == 0);
        D_TESTS_OSTREAM_CHECK( (kept.size == 3u)  &&
                               (memcmp(kept.data,
                                       "abc",
                                       3u) == 0)  &&
                               (d_ostream_status(&os) == D_OSTREAM_INVALID) );
        (void)d_ostream_close(&os);
        free(kept.data);

        char text[8];  // filled before it is read
        memset(text,
               'X',
               sizeof(text));
        struct dj_ostream_fixed fixed;  // filled before it is read
        (void)d_ostream_init_fixed(&os,
                                   &fixed,
                                   text,
                                   sizeof(text),
                                   1);
        D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                                   "ok") == 1);
        D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                                   NULL) == 0);
        (void)d_ostream_close(&os);
        D_TESTS_OSTREAM_CHECK( (strcmp(text,
                                       "ok") == 0) &&
                               (d_ostream_fixed_length(&fixed) == 2u) );
    }

    return true;
}

/*
d_tests_ostream_line_buffering
  A line-buffered transport.
  Tests the following:
  - bytes without a newline stay buffered
  - a write holding a newline drains the whole buffer
  - reserve and commit drain on a committed newline
  - a cursor batch is checked once, at give
*/
static
bool
d_tests_ostream_line_buffering(void)
{
    struct dj_tests_ostream_sink sink = d_tests_ostream_sink_new();

    struct dj_ostream os;  // filled before it is read
    (void)d_ostream_init(&os,
                         d_tests_ostream_as_pack(&sink),
                         NULL,
                         D_OSTREAM_LINE_BUFFERED);
    unsigned char buffer[32];  // filled before it is read
    (void)d_ostream_set_buffer(&os,
                               buffer,
                               sizeof(buffer));
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "ab") == 1);
    D_TESTS_OSTREAM_CHECK(sink.size == 0u);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "c\nd") == 1);
    D_TESTS_OSTREAM_CHECK(d_tests_ostream_sink_is(&sink,
                                                  "abc\nd"));

    char* room = d_ostream_reserve(&os,
                                   3u);

    D_TESTS_OSTREAM_CHECK(room != NULL);

    if (room != NULL)
    {
        memcpy(room,
               "e\nf",
               3u);
        D_TESTS_OSTREAM_CHECK(d_ostream_commit(&os,
                                               3u) == 1);
        D_TESTS_OSTREAM_CHECK(d_tests_ostream_sink_is(&sink,
                                                      "abc\nde\nf"));
    }

    struct dj_ostream_cursor cursor = d_ostream_cursor_take(&os);

    cursor = d_ostream_cursor_write(&os,
                                    cursor,
                                    "gh",
                                    2u);
    cursor = d_ostream_cursor_put(&os,
                                  cursor,
                                  '\n');
    D_TESTS_OSTREAM_CHECK(sink.size == 8u);
    D_TESTS_OSTREAM_CHECK(d_ostream_cursor_give(&os,
                                                cursor) == 1);
    D_TESTS_OSTREAM_CHECK(d_tests_ostream_sink_is(&sink,
                                                  "abc\nde\nfgh\n"));
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);
    free(sink.data);

    return true;
}

/*
d_tests_ostream_fixed
  The fixed destination's snprintf contract.
  Tests the following:
  - what fits is stored and terminated; the rest is counted
  - an exact fit is not truncation; one byte more is
  - reserve near the end gives no room rather than a short one
  - capacity 0 counts only, and set_buffer is refused for storage
*/
static
bool
d_tests_ostream_fixed(void)
{
    char array[8];  // filled before it is read

    struct dj_ostream       os;  // filled before it is read
    struct dj_ostream_fixed fixed;  // filled before it is read
    D_TESTS_OSTREAM_CHECK(d_ostream_init_fixed(&os,
                                               &fixed,
                                               array,
                                               8u,
                                               1));
    D_TESTS_OSTREAM_CHECK(array[0] == '\0');
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "abc") == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_flush(&os) == 1);
    D_TESTS_OSTREAM_CHECK(strcmp(array,
                                 "abc") == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_reserve(&os,
                                            5u) == NULL);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "defg") == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_flush(&os) == 1);
    D_TESTS_OSTREAM_CHECK( (strcmp(array,
                                   "abcdefg") == 0) &&
                           (d_ostream_fixed_truncated(&fixed) == 0) );
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "hij") == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);
    D_TESTS_OSTREAM_CHECK(strcmp(array,
                                 "abcdefg") == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_fixed_length(&fixed) == 7u);
    D_TESTS_OSTREAM_CHECK(d_ostream_fixed_truncated(&fixed) == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_written(&os) == 10u);

    D_TESTS_OSTREAM_CHECK(d_ostream_init_fixed(&os,
                                               &fixed,
                                               NULL,
                                               0u,
                                               0));
    D_TESTS_OSTREAM_CHECK(d_ostream_set_buffer(&os,
                                               array,
                                               8u) == 0);

    for (int i = 0; i < 1000; ++i)
    {
        (void)d_ostream_write_cstr(&os,
                                   "0123456789");
    }

    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_written(&os) == 10000u);

    D_TESTS_OSTREAM_CHECK(d_ostream_init_fixed(&os,
                                               &fixed,
                                               array,
                                               4u,
                                               0));
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "wxyz") == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);
    D_TESTS_OSTREAM_CHECK( (memcmp(array,
                                   "wxyz",
                                   4u) == 0) &&
                           (d_ostream_fixed_truncated(&fixed) == 0) );

    return true;
}

/*
d_tests_ostream_string
  The dj_string destination, written in place.
  Tests the following:
  - appends after what the string held, and is current after flush
  - grows from no capacity, through many doublings, and stays terminated
  - reserve and commit write into the string's own capacity
  - a cursor writes into the string
*/
static
bool
d_tests_ostream_string(void)
{
    struct dj_string* const string = d_string_new_from_cstr("pre:");
    struct dj_ostream       os;  // filled before it is read

    D_TESTS_OSTREAM_CHECK(d_ostream_init_string(&os,
                                                string) == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&os,
                                               "abc") == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_flush(&os) == 1);
    D_TESTS_OSTREAM_CHECK(strcmp(d_string_cstr(string),
                                 "pre:abc") == 0);
    D_TESTS_OSTREAM_CHECK(d_string_length(string) == 7u);

    for (int i = 0; i < 10000; ++i)
    {
        (void)d_ostream_write_int(&os,
                                  i % 10);
    }

    char* const room = d_ostream_reserve(&os,
                                         4u);

    D_TESTS_OSTREAM_CHECK(room != NULL);

    if (room != NULL)
    {
        memcpy(room,
               "WXYZ",
               4u);
        (void)d_ostream_commit(&os,
                               4u);
    }

    struct dj_ostream_cursor cursor = d_ostream_cursor_take(&os);

    cursor = d_ostream_cursor_put(&os,
                                  cursor,
                                  '!');
    D_TESTS_OSTREAM_CHECK(d_ostream_cursor_give(&os,
                                                cursor) == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);
    D_TESTS_OSTREAM_CHECK(d_string_length(string) == 7u + 10000u + 5u);
    D_TESTS_OSTREAM_CHECK(strlen(d_string_cstr(string)) ==
                          d_string_length(string));
    D_TESTS_OSTREAM_CHECK(memcmp(d_string_cstr(string) + 7u,
                                 "0123",
                                 4u) == 0);
    D_TESTS_OSTREAM_CHECK(strcmp(d_string_cstr(string) + 10007u,
                                 "WXYZ!") == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_init_string(&os,
                                                NULL) == 0);
    d_string_free(string);

    return true;
}

/*
d_tests_ostream_numbers
  The integer writers, in place and through a local array.
  Tests the following:
  - the extremes of every width, and zero
  - the same digits whether the window has room or the stream is unbuffered
  - every digit count: each power of ten, one either side, and 2^32
  - hexadecimal, padded and not
*/
static
bool
d_tests_ostream_numbers(void)
{
    struct dj_tests_ostream_sink sink = d_tests_ostream_sink_new();
    struct dj_ostream_fixed      fixed;  // filled before it is read

    char expected[256];  // filled before it is read
    char array[256];  // filled before it is read
    for (int pass = 0; pass < 2; ++pass)
    {
        sink.size = 0u;

        struct dj_ostream os;  // filled before it is read
        if (pass == 0)
        {
            (void)d_ostream_init_fixed(&os,
                                       &fixed,
                                       array,
                                       sizeof(array),
                                       1);
        }
        else
        {
            (void)d_ostream_init(&os,
                                 d_tests_ostream_as_pack(&sink),
                                 NULL,
                                 0);
        }

        (void)d_ostream_write_int(&os,
                                  INT_MIN);
        (void)d_ostream_write_char(&os,
                                   ' ');
        (void)d_ostream_write_long(&os,
                                   LONG_MIN);
        (void)d_ostream_write_char(&os,
                                   ' ');
        (void)d_ostream_write_ulong(&os,
                                    ULONG_MAX);
        (void)d_ostream_write_char(&os,
                                   ' ');
        (void)d_ostream_write_int64(&os,
                                    INT64_MIN);
        (void)d_ostream_write_char(&os,
                                   ' ');
        (void)d_ostream_write_uint64(&os,
                                     UINT64_MAX);
        (void)d_ostream_write_char(&os,
                                   ' ');
        (void)d_ostream_write_uint(&os,
                                   0u);
        (void)d_ostream_write_char(&os,
                                   ' ');
        (void)d_ostream_write_size(&os,
                                   (size_t)4294967296ull);
        (void)d_ostream_write_char(&os,
                                   ' ');
        (void)d_ostream_write_hex(&os,
                                  0xBEEFu,
                                  8);
        (void)d_ostream_write_char(&os,
                                   ' ');
        (void)d_ostream_write_hex(&os,
                                  0u,
                                  0);
        D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);

        (void)snprintf(expected,
                       sizeof(expected),
                       "%d %ld %lu %lld %llu 0 %llu 0000beef 0",
                       INT_MIN,
                       LONG_MIN,
                       ULONG_MAX,
                       (long long)INT64_MIN,
                       (unsigned long long)UINT64_MAX,
                       (unsigned long long)(size_t)4294967296ull);

        D_TESTS_OSTREAM_CHECK( (pass == 0)
                                   ? (strcmp(array,
                                             expected) == 0)
                                   : d_tests_ostream_sink_is(&sink,
                                                             expected) );
    }

    // every power of ten, either side of it, and the 32-bit edge
    uint64_t power = 1u;

    for (int k = 0; k < 20; ++k)
    {
        const uint64_t probes[5] = { power - 1u, power, power + 1u,
                                     (uint64_t)UINT32_MAX,
                                     (uint64_t)UINT32_MAX + 1u };

        for (size_t i = 0u; i < 5u; ++i)
        {
            struct dj_ostream os;  // filled before it is read

            (void)d_ostream_init_fixed(&os,
                                       &fixed,
                                       array,
                                       sizeof(array),
                                       1);
            (void)d_ostream_write_uint64(&os,
                                         probes[i]);
            (void)d_ostream_close(&os);
            (void)snprintf(expected,
                           sizeof(expected),
                           "%llu",
                           (unsigned long long)probes[i]);
            D_TESTS_OSTREAM_CHECK(strcmp(array,
                                         expected) == 0);
        }

        power = (k < 19) ? (power * 10u) : power;
    }

    free(sink.data);

    return true;
}

/*
d_tests_ostream_doubles
  Doubles in the C locale's form, whatever the locale.
  Tests the following:
  - the styles and precisions, nan and the infinities
  - an unknown style is INVALID
  - under de_DE and ps_AF, whose decimal points are ',' and a two-byte
    character, the point is still '.'
*/
static
bool
d_tests_ostream_doubles(void)
{
    const char* const locales[] = { "C", "de_DE.UTF-8", "ps_AF.UTF-8" };

    for (size_t i = 0u; i < (sizeof(locales) / sizeof(locales[0])); ++i)
    {
        if (setlocale(LC_NUMERIC,
                      locales[i]) == NULL)
        {
            (void)d_test_suite_note(dj_internal_tests_ostream_suite,
                                    "left out: locale %s not installed",
                                    locales[i]);

            continue;
        }

        struct dj_ostream       os;  // filled before it is read
        struct dj_ostream_fixed fixed;  // filled before it is read
        char                    array[128];  // filled before it is read
        (void)d_ostream_init_fixed(&os,
                                   &fixed,
                                   array,
                                   sizeof(array),
                                   1);
        (void)d_ostream_write_double(&os,
                                     1.5,
                                     'g',
                                     -1);
        (void)d_ostream_write_char(&os,
                                   ' ');
        (void)d_ostream_write_double(&os,
                                     -0.125,
                                     'f',
                                     3);
        (void)d_ostream_write_char(&os,
                                   ' ');
        (void)d_ostream_write_double(&os,
                                     12345.678,
                                     'e',
                                     2);
        (void)d_ostream_write_char(&os,
                                   ' ');
        (void)d_ostream_write_double(&os,
                                     (double)NAN,
                                     'g',
                                     -1);
        (void)d_ostream_write_char(&os,
                                   ' ');
        (void)d_ostream_write_double(&os,
                                     -(double)INFINITY,
                                     'g',
                                     -1);
        (void)d_ostream_write_char(&os,
                                   ' ');
        (void)d_ostream_write_double(&os,
                                     0.1,
                                     'f',
                                     200);
        D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);
        D_TESTS_OSTREAM_CHECK(strncmp(array,
                                      "1.5 -0.125 1.23e+04 nan -inf 0.1000",
                                      35u) == 0);
        // "0.1" to 64 places: "0." and 64 digits
        D_TESTS_OSTREAM_CHECK(strlen(array) == (29u + 66u));
    }

    (void)setlocale(LC_NUMERIC,
                    "C");

    char array[8];  // filled before it is read

    struct dj_ostream       os;  // filled before it is read
    struct dj_ostream_fixed fixed;  // filled before it is read
    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               array,
                               sizeof(array),
                               1);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_double(&os,
                                                 1.0,
                                                 'x',
                                                 2) == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_status(&os) == D_OSTREAM_INVALID);

    return true;
}

/*
d_tests_ostream_printf
  printf onto every kind of window.
  Tests the following:
  - formatted in place into a storage window, and into a dj_string
  - through the stack for an unbuffered transport
  - longer than the stack buffer: in place where it can be, on the heap
    where it cannot
  - truncated into a fixed array, the whole length still counted
*/
static
bool
d_tests_ostream_printf(void)
{
    struct dj_tests_ostream_sink sink   = d_tests_ostream_sink_new();
    struct dj_string* const      string = d_string_new();
    char                         long_text[1001];  // filled before it is read

    memset(long_text,
           'z',
           1000u);
    long_text[1000] = '\0';

    struct dj_ostream os;  // filled before it is read
    (void)d_ostream_init_string(&os,
                                string);
    (void)d_ostream_printf(&os,
                           "%s=%d;",
                           "x",
                           42);
    (void)d_ostream_printf(&os,
                           "%s",
                           long_text);
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);
    D_TESTS_OSTREAM_CHECK(d_string_length(string) == 5u + 1000u);
    D_TESTS_OSTREAM_CHECK(strncmp(d_string_cstr(string),
                                  "x=42;zzz",
                                  8u) == 0);

    (void)d_ostream_init(&os,
                         d_tests_ostream_as_pack(&sink),
                         NULL,
                         0);
    (void)d_ostream_printf(&os,
                           "[%5.2f]",
                           3.14159);
    (void)d_ostream_printf(&os,
                           "%s",
                           long_text);
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);
    D_TESTS_OSTREAM_CHECK( (sink.size == 7u + 1000u) &&
                           (memcmp(sink.data,
                                   "[ 3.14]zz",
                                   9u) == 0) );

    struct dj_ostream_fixed fixed;  // filled before it is read

    char array[16];  // filled before it is read
    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               array,
                               sizeof(array),
                               1);
    (void)d_ostream_printf(&os,
                           "%s",
                           long_text);
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);
    D_TESTS_OSTREAM_CHECK( (strlen(array) == 15u)             &&
                           (d_ostream_written(&os) == 1000u)  &&
                           (d_ostream_fixed_truncated(&fixed) == 1) );
    D_TESTS_OSTREAM_CHECK(d_ostream_printf(&os,
                                           "x") == 0);
    d_string_free(string);
    free(sink.data);

    return true;
}

/*
d_tests_ostream_fanout
  Several streams at once.
  Tests the following:
  - every target gets every byte, buffered on the fan-out or not
  - ANY keeps going while one target lives; ALL fails with the first death
  - a dead target never starves the living
  - the stream itself as a target, and an empty fan-out, are refused
*/
static
bool
d_tests_ostream_fanout(void)
{
    struct dj_tests_ostream_sink one        = d_tests_ostream_sink_new();
    struct dj_tests_ostream_sink two        = d_tests_ostream_sink_new();
    struct dj_ostream            first      = { 0 };
    struct dj_ostream            second     = { 0 };
    struct dj_ostream*           targets[2] = { &first, &second };
    struct dj_ostream_fanout fanout = { targets, 2u, D_OSTREAM_FANOUT_ANY,
                                        0 };

    two.fail_after = 3u;
    (void)d_ostream_init(&first,
                         d_tests_ostream_as_pack(&one),
                         NULL,
                         0);
    (void)d_ostream_init(&second,
                         d_tests_ostream_as_pack(&two),
                         NULL,
                         0);
    struct dj_ostream fan;  // filled before it is read
    D_TESTS_OSTREAM_CHECK(d_ostream_init_fanout(&fan,
                                                &fanout) == 1);
    unsigned char buffer[16];  // filled before it is read
    (void)d_ostream_set_buffer(&fan,
                               buffer,
                               sizeof(buffer));
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&fan,
                                               "ab") == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_flush(&fan) == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&fan,
                                               "cd") == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&fan) == 1);
    D_TESTS_OSTREAM_CHECK(d_tests_ostream_sink_is(&one,
                                                  "abcd"));
    D_TESTS_OSTREAM_CHECK(d_ostream_status(&second) == D_OSTREAM_FAILED);

    one.size = 0u;
    two.size = 0u;
    (void)d_ostream_init(&first,
                         d_tests_ostream_as_pack(&one),
                         NULL,
                         0);
    (void)d_ostream_init(&second,
                         d_tests_ostream_as_pack(&two),
                         NULL,
                         0);
    fanout.policy = D_OSTREAM_FANOUT_ALL;
    (void)d_ostream_init_fanout(&fan,
                                &fanout);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&fan,
                                               "ab") == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_cstr(&fan,
                                               "cd") == 0);
    D_TESTS_OSTREAM_CHECK(d_tests_ostream_sink_is(&one,
                                                  "abcd"));

    targets[1] = &fan;
    D_TESTS_OSTREAM_CHECK(d_ostream_init_fanout(&fan,
                                                &fanout) == 0);
    fanout.count = 0u;
    D_TESTS_OSTREAM_CHECK(d_ostream_init_fanout(&fan,
                                                &fanout) == 0);
    free(one.data);
    free(two.data);

    return true;
}

/*
d_tests_ostream_spans
  sink_common.h's spans, held to 12-11 for their callers outside the stream.
  Tests the following:
  - D_PACK_TEXT_NONE and D_PACK_BYTES_NONE are empty
  - from_cstr measures to the NUL, and a null pointer is the empty span
  - from_span and bytes_from_span keep the length, past a NUL too, and a null
    pointer is empty whatever the length
  - equal compares the length, then the bytes, so an interior NUL counts,
    and two empty spans are equal whatever their pointers
  - is_empty holds for a null pointer or a zero length
*/
static
bool
d_tests_ostream_spans(void)
{
    const struct dj_pack_text  none_text  = D_PACK_TEXT_NONE;
    const struct dj_pack_bytes none_bytes = D_PACK_BYTES_NONE;
    const char                 ab[3]      = { 'a', '\0', 'b' };
    const char                 ac[3]      = { 'a', '\0', 'c' };

    D_TESTS_OSTREAM_CHECK( (none_text.data == NULL) &&
                           (none_text.length == 0u) );
    D_TESTS_OSTREAM_CHECK( (none_bytes.data == NULL) &&
                           (none_bytes.size == 0u) );

    struct dj_pack_text text = d_pack_text_from_cstr("hello");
    D_TESTS_OSTREAM_CHECK(text.length == 5u);
    text = d_pack_text_from_cstr(NULL);
    D_TESTS_OSTREAM_CHECK( (text.data == NULL) &&
                           (text.length == 0u) );

    text = d_pack_text_from_span(ab,
                                 3u);
    D_TESTS_OSTREAM_CHECK( (text.data == ab) &&
                           (text.length == 3u) );
    text = d_pack_text_from_span(NULL,
                                 7u);
    D_TESTS_OSTREAM_CHECK(text.length == 0u);
    struct dj_pack_bytes bytes = d_pack_bytes_from_span(ab,
                                                        3u);
    D_TESTS_OSTREAM_CHECK( (bytes.data == ab) &&
                           (bytes.size == 3u) );
    bytes = d_pack_bytes_from_span(NULL,
                                   7u);
    D_TESTS_OSTREAM_CHECK(bytes.size == 0u);

    D_TESTS_OSTREAM_CHECK(d_pack_text_equal(d_pack_text_from_span(ab,
                                                                  3u),
                                            d_pack_text_from_span(ab,
                                                                  3u)));
    D_TESTS_OSTREAM_CHECK(!d_pack_text_equal(d_pack_text_from_span(ab,
                                                                   3u),
                                             d_pack_text_from_span(ac,
                                                                   3u)));
    D_TESTS_OSTREAM_CHECK(!d_pack_text_equal(d_pack_text_from_span(ab,
                                                                   3u),
                                             d_pack_text_from_cstr("a")));
    D_TESTS_OSTREAM_CHECK(d_pack_text_equal(none_text,
                                            d_pack_text_from_span(ab,
                                                                  0u)));

    D_TESTS_OSTREAM_CHECK(d_pack_text_is_empty(none_text));
    D_TESTS_OSTREAM_CHECK(d_pack_text_is_empty(d_pack_text_from_span(ab,
                                                                     0u)));
    D_TESTS_OSTREAM_CHECK(!d_pack_text_is_empty(d_pack_text_from_cstr("a")));

    return true;
}

// dj_internal_tests_ostream_sink_calls
//   the number of times d_tests_ostream_half_write has been called.
static size_t dj_internal_tests_ostream_sink_calls = 0u;

/**
 * @brief A sink's write that takes half of what it is offered, rounded down.
 *
 * @param[in] _context  unused.
 * @param[in] _data     unused.
 * @param[in] _size     how many.
 * @return _size / 2.
 *
 * It counts its calls in dj_internal_tests_ostream_sink_calls.
 */
static
size_t
d_tests_ostream_half_write(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    (void)_context;
    (void)_data;
    ++dj_internal_tests_ostream_sink_calls;

    return _size / 2u;
}

/*
d_tests_ostream_sinks
  sink_common.h's counting and buffer sinks, and d_sink_emit.
  Tests the following:
  - a counting sink takes everything and keeps the total
  - a buffer sink copies a write that fits, and counts every byte offered
    in needed
  - a write that doesn't fit copies nothing and raises overflow, and a later
    write that would fit copies nothing either: the buffer holds the
    output's first `written` bytes
  - with no buffer and no capacity, a buffer sink only measures
  - d_sink_emit gives 1 when every byte was taken, and 0 for a short write
    or a sink with no write function; a zero-size write succeeds without
    calling the sink
*/
static
bool
d_tests_ostream_sinks(void)
{
    struct dj_pack_counting_sink counter;  // filled before it is read
    d_pack_counting_sink_init(&counter);
    struct dj_pack_sink sink = d_pack_sink_from_counter(&counter);
    D_TESTS_OSTREAM_CHECK(d_sink_emit(sink,
                                      "hello",
                                      5u) == 1);
    D_TESTS_OSTREAM_CHECK(d_sink_emit(sink,
                                      "!",
                                      1u) == 1);
    D_TESTS_OSTREAM_CHECK(counter.total == 6u);

    unsigned char array[8];  // filled before it is read
    memset(array,
           '.',
           sizeof(array));
    struct dj_pack_buffer_sink buffer;  // filled before it is read
    d_pack_buffer_sink_init(&buffer,
                            array,
                            sizeof(array));
    sink = d_pack_sink_from_buffer(&buffer);
    D_TESTS_OSTREAM_CHECK(d_sink_emit(sink,
                                      "abcde",
                                      5u) == 1);
    D_TESTS_OSTREAM_CHECK( (buffer.written == 5u) &&
                           (!buffer.overflow) );
    D_TESTS_OSTREAM_CHECK(memcmp(array,
                                 "abcde",
                                 5u) == 0);

    // four more would pass the capacity of eight: nothing of them is copied
    D_TESTS_OSTREAM_CHECK(d_sink_emit(sink,
                                      "fghi",
                                      4u) == 1);
    D_TESTS_OSTREAM_CHECK( (buffer.written == 5u) &&
                           (buffer.overflow) );

    // two would fit, but after an overflow nothing more is copied
    D_TESTS_OSTREAM_CHECK(d_sink_emit(sink,
                                      "jk",
                                      2u) == 1);
    D_TESTS_OSTREAM_CHECK(buffer.written == 5u);
    D_TESTS_OSTREAM_CHECK(memcmp(array,
                                 "abcde...",
                                 8u) == 0);
    D_TESTS_OSTREAM_CHECK(buffer.needed == 11u);

    d_pack_buffer_sink_init(&buffer,
                            NULL,
                            0u);
    sink = d_pack_sink_from_buffer(&buffer);
    D_TESTS_OSTREAM_CHECK(d_sink_emit(sink,
                                      "abc",
                                      3u) == 1);
    D_TESTS_OSTREAM_CHECK( (buffer.needed == 3u) &&
                           (buffer.written == 0u) );

    sink.write                 = &d_tests_ostream_half_write;
    sink.context               = NULL;
    dj_internal_tests_ostream_sink_calls = 0u;
    D_TESTS_OSTREAM_CHECK(d_sink_emit(sink,
                                      "abcd",
                                      4u) == 0);
    D_TESTS_OSTREAM_CHECK(d_sink_emit(sink,
                                      "abcd",
                                      0u) == 1);
    D_TESTS_OSTREAM_CHECK(dj_internal_tests_ostream_sink_calls == 1u);

    sink.write = NULL;
    D_TESTS_OSTREAM_CHECK(d_sink_emit(sink,
                                      "abcd",
                                      4u) == 0);
    D_TESTS_OSTREAM_CHECK(d_sink_emit(sink,
                                      "abcd",
                                      0u) == 0);

    return true;
}

/*
d_tests_ostream_sink_bridge
  A stream lowered to a sink, for a producer that takes one.
  Tests the following:
  - d_sink_emit through d_ostream_as_sink reaches the stream's destination
  - a refused stream makes the sink's write short
*/
static
bool
d_tests_ostream_sink_bridge(void)
{
    char array[16];  // filled before it is read

    struct dj_ostream       os;  // filled before it is read
    struct dj_ostream_fixed fixed;  // filled before it is read
    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               array,
                               sizeof(array),
                               1);

    const struct dj_pack_sink sink = d_ostream_as_sink(&os);

    D_TESTS_OSTREAM_CHECK(d_sink_emit(sink,
                                      "hello",
                                      5u) != 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);
    D_TESTS_OSTREAM_CHECK(strcmp(array,
                                 "hello") == 0);
    D_TESTS_OSTREAM_CHECK(sink.write(sink.context,
                                     "x",
                                     1u) == 0u);

    return true;
}

/*
d_tests_ostream_file
  The FILE* destinations.
  Tests the following:
  - a file opened here is written, closed, and holds the bytes
  - appending keeps what was there
  - a borrowed FILE* is flushed, not closed
  - an open that fails keeps the open's errno
*/
static
bool
d_tests_ostream_file(void)
{
    const char* const path = "t_ostream_file.tmp";

    struct dj_ostream os;  // filled before it is read
    D_TESTS_OSTREAM_CHECK(d_ostream_open_file(&os,
                                              path,
                                              0) == 1);
    unsigned char buffer[8];  // filled before it is read
    (void)d_ostream_set_buffer(&os,
                               buffer,
                               sizeof(buffer));
    (void)d_ostream_write_cstr(&os,
                               "first line\n");
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_open_file(&os,
                                              path,
                                              1) == 1);
    (void)d_ostream_write_cstr(&os,
                               "second\n");
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);

    FILE* const file = d_file_open_stream(path,
                                          "rb");

    D_TESTS_OSTREAM_CHECK(file != NULL);

    char text[64];  // filled before it is read
    if (file != NULL)
    {
        const size_t got = fread(text,
                                 1u,
                                 sizeof(text) - 1u,
                                 file);

        text[got] = '\0';
        D_TESTS_OSTREAM_CHECK(strcmp(text,
                                     "first line\nsecond\n") == 0);
        D_TESTS_OSTREAM_CHECK(d_ostream_init_file(&os,
                                                  file,
                                                  0) == 1);
        D_TESTS_OSTREAM_CHECK(d_ostream_close(&os) == 1);
        D_TESTS_OSTREAM_CHECK(d_file_close_stream(file) == 0);
    }

    (void)remove(path);
    D_TESTS_OSTREAM_CHECK(d_ostream_open_file(&os,
                                              "no_such_dir/t_ostream.tmp",
                                              0) == 0);
    D_TESTS_OSTREAM_CHECK( (d_ostream_status(&os) == D_OSTREAM_FAILED) &&
                           (d_ostream_last_errno(&os) == ENOENT) );
    D_TESTS_OSTREAM_CHECK(d_ostream_open_file(&os,
                                              NULL,
                                              0) == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_status(&os) == D_OSTREAM_INVALID);

    return true;
}

// D_TESTS_OSTREAM_APPEND_BUFFER
//   constant: each appender's stream buffer, which every record fits.
#define D_TESTS_OSTREAM_APPEND_BUFFER  65536u

// D_TESTS_OSTREAM_APPEND_WAIT
//   constant: how long one appender waits for the other to open its file, in
// milliseconds.
#define D_TESTS_OSTREAM_APPEND_WAIT    10000u

#if (D_TESTS_OSTREAM_APPENDERS != 0)

// dj_internal_tests_ostream_appender
//   struct: one of the append check's writers: the file, its records, and
// whether every one of them went.
struct dj_internal_tests_ostream_appender
{
    const char* path;
    size_t      count;    // how many records
    size_t      size;     // each one's length
    char        tag;      // what its records are filled with
    bool        written;  // set by the writer when it is done
#if (D_TESTS_OSTREAM_APPENDERS == 2)
    HANDLE      open;     // the event it sets once its file is open
    HANDLE      other;    // the other's
#endif  // D_TESTS_OSTREAM_APPENDERS == 2
};

/**
 * @brief Fills one record of a writer.
 *
 * @param[out] _record  receives the record.
 * @param[in]  _size    its length.
 * @param[in]  _tag     the writer's tag.
 * @param[in]  _seq     the record's number.
 *
 * The record is the tag, six digits of its number, the tag repeated and a
 * newline, _size bytes in all.
 */
static
void
d_tests_ostream_append_record(
    char*  _record,
    size_t _size,
    char   _tag,
    size_t _seq
)
{
    memset(_record,
           _tag,
           _size);
    (void)snprintf(_record + 1,
                   7u,
                   "%06lu",
                   (unsigned long)(_seq % 1000000u));
    _record[7]         = _tag;
    _record[_size - 1] = '\n';

    return;
}

/**
 * @brief Runs one appender: its records through a stream of its own.
 *
 * @param[in,out] _appender  the writer; receives whether every record went.
 *
 * It opens the file to append and writes each record whole into the stream's
 * buffer, then flushes it.
 */
static
void
d_tests_ostream_append_run(
    struct dj_internal_tests_ostream_appender* _appender
)
{
    char* const       record = (char*)malloc(_appender->size);
    void* const       buffer = malloc(D_TESTS_OSTREAM_APPEND_BUFFER);
    struct dj_ostream os;  // filled before it is read
    bool              ok     = ( (record != NULL)  &&
                                 (buffer != NULL)  &&
                                 (d_ostream_open_file(&os,
                                                      _appender->path,
                                                      1) == 1) );

#if (D_TESTS_OSTREAM_APPENDERS == 2)
    // both write from the same moment, or the first could be done before the
    // second starts; a wait that times out only loses that
    (void)SetEvent(_appender->open);
    (void)WaitForSingleObject(_appender->other,
                              D_TESTS_OSTREAM_APPEND_WAIT);
#endif  // D_TESTS_OSTREAM_APPENDERS == 2

    if (ok)
    {
        (void)d_ostream_set_buffer(&os,
                                   buffer,
                                   D_TESTS_OSTREAM_APPEND_BUFFER);

        for (size_t i = 0u;
             ( (ok) &&
               (i < _appender->count) );
             ++i)
        {
            d_tests_ostream_append_record(record,
                                          _appender->size,
                                          _appender->tag,
                                          i);
            ok = ( (d_ostream_write(&os,
                                    record,
                                    _appender->size) == 1) &&
                   (d_ostream_flush(&os) == 1) );
        }

        ok = ( (d_ostream_close(&os) == 1) &&
               (ok) );
    }

    free(record);
    free(buffer);
    _appender->written = ok;

    return;
}

/**
 * @brief Counts the records two appenders wrote that are not whole.
 *
 * @param[in] _path   the file.
 * @param[in] _count  how many records each wrote.
 * @param[in] _size   each one's length.
 * @return the count torn.
 *
 * It reads _path, written by two appenders of _count records of _size bytes
 * each. A record is torn when its length is wrong, its tags are mixed, or it is
 * out of its writer's order.
 */
static
size_t
d_tests_ostream_append_torn(
    const char* _path,
    size_t      _count,
    size_t      _size
)
{
    FILE* const file   = d_file_open_stream(_path,
                                            "rb");
    char* const record = (char*)malloc(_size);
    char* const want   = (char*)malloc(_size);
    size_t      next[2] = { 0u, 0u };
    size_t      whole   = 0u;

    if ( (file != NULL)    &&
         (record != NULL)  &&
         (want != NULL) )
    {
        while (fread(record,
                     1u,
                     _size,
                     file) == _size)
        {
            const int writer = (record[0] == 'b') ? 1 : 0;

            d_tests_ostream_append_record(want,
                                          _size,
                                          record[0],
                                          next[writer]);

            if ( ( (record[0] == 'a') ||
                   (record[0] == 'b') ) &&
                 (memcmp(record,
                         want,
                         _size) == 0) )
            {
                ++next[writer];
                ++whole;
            }
        }
    }

    if (file != NULL)
    {
        (void)d_file_close_stream(file);
    }

    free(record);
    free(want);

    return (2u * _count) - whole;
}

#endif  // D_TESTS_OSTREAM_APPENDERS

#if (D_TESTS_OSTREAM_APPENDERS == 1)

/**
 * @brief Runs two appenders at once, each in a process of its own.
 *
 * @param[in,out] _appenders  the two; each receives whether every record went.
 */
static
void
d_tests_ostream_append_both(
    struct dj_internal_tests_ostream_appender* _appenders
)
{
    pid_t writer[2] = { 0 };

    for (int w = 0; w < 2; ++w)
    {
        writer[w] = fork();

        // the child tells how it went by its status
        if (writer[w] == 0)
        {
            d_tests_ostream_append_run(&_appenders[w]);
            _exit(_appenders[w].written ? 0 : 1);
        }
    }

    for (int w = 0; w < 2; ++w)
    {
        int status = 0;

        _appenders[w].written = ( (writer[w] > 0)            &&
                                  (waitpid(writer[w],
                                           &status,
                                           0) == writer[w])  &&
                                  (WIFEXITED(status))        &&
                                  (WEXITSTATUS(status) == 0) );
    }

    return;
}

#elif (D_TESTS_OSTREAM_APPENDERS == 2)

/**
 * @brief One appender's thread.
 *
 * @param[in,out] _context  a struct dj_internal_tests_ostream_appender.
 * @return 0; the appender says how it went.
 */
static
unsigned int
__stdcall
d_tests_ostream_append_thread(
    void* _context
)
{
    d_tests_ostream_append_run(
        (struct dj_internal_tests_ostream_appender*)_context);

    return 0u;
}

/**
 * @brief Runs two appenders at once, each in a thread of its own.
 *
 * @param[in,out] _appenders  the two; each receives whether every record went.
 *
 * Each has a handle of its own to the file, which is all the system goes by:
 * two processes would have no more between them.
 */
static
void
d_tests_ostream_append_both(
    struct dj_internal_tests_ostream_appender* _appenders
)
{
    HANDLE threads[2] = { NULL, NULL };
    HANDLE opened[2]  = { NULL, NULL };

    // each event stays set, so neither can miss the other's
    for (int w = 0; w < 2; ++w)
    {
        opened[w] = CreateEventW(NULL,
                                 TRUE,
                                 FALSE,
                                 NULL);
    }

    for (int w = 0; w < 2; ++w)
    {
        _appenders[w].open  = opened[w];
        _appenders[w].other = opened[1 - w];
        threads[w]          = (HANDLE)_beginthreadex(
                                  NULL,
                                  0,
                                  &d_tests_ostream_append_thread,
                                  &_appenders[w],
                                  0,
                                  NULL);
    }

    for (int w = 0; w < 2; ++w)
    {
        // one that did not start wrote nothing, and says so
        if (threads[w])
        {
            (void)WaitForSingleObject(threads[w],
                                      INFINITE);
            (void)CloseHandle(threads[w]);
        }
    }

    // an event that was not made is no handle to close
    for (int w = 0; w < 2; ++w)
    {
        if (opened[w])
        {
            (void)CloseHandle(opened[w]);
        }
    }

    return;
}

#endif  // D_TESTS_OSTREAM_APPENDERS

/**
 * @brief Whether the system appends a write in one step, so that no record can
 *        be torn.
 *
 * @return true, but under Wine, which its ntdll names.
 */
static
bool
d_tests_ostream_append_is_whole(void)
{
#if (D_TESTS_OSTREAM_APPENDERS == 2)
    const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");

    return ( (ntdll == NULL) ||
             (GetProcAddress(ntdll,
                             "wine_get_version") == NULL) );
#else
    return true;
#endif  // D_TESTS_OSTREAM_APPENDERS == 2
}

/*
d_tests_ostream_append
  Two writers appending to one file at once through d_ostream_open_file: two
processes on POSIX, two threads on Windows.
  Tests the following:
  - with each record written whole into a 64 KiB stream buffer and flushed,
    no record is torn or mixed: neither 20,000-byte records, which stdio's
    own buffer split before, nor 60,000-byte ones
  - each writer's records arrive in its order, and every one arrives
*/
static
bool
d_tests_ostream_append(void)
{
#if (D_TESTS_OSTREAM_APPENDERS != 0)
    static const size_t sizes[2]  = { 20000u, 60000u };
    static const size_t counts[2] = { 200u, 60u };
    const char* const   path      = "t_ostream_append.tmp";

    for (size_t k = 0u; k < 2u; ++k)
    {
        struct dj_internal_tests_ostream_appender appenders[2] = {0};

        for (int w = 0; w < 2; ++w)
        {
            appenders[w].path  = path;
            appenders[w].count = counts[k];
            appenders[w].size  = sizes[k];
            appenders[w].tag   = (char)('a' + w);
        }

        (void)remove(path);
        d_tests_ostream_append_both(appenders);
        D_TESTS_OSTREAM_CHECK(appenders[0].written);
        D_TESTS_OSTREAM_CHECK(appenders[1].written);

        const size_t torn = d_tests_ostream_append_torn(path,
                                                        counts[k],
                                                        sizes[k]);

        D_TESTS_OSTREAM_CHECK( (torn == 0u) ||
                               (!d_tests_ostream_append_is_whole()) );

        if (torn != 0u)
        {
            (void)d_test_suite_note(dj_internal_tests_ostream_suite,
                                    "%lu of %lu %lu-byte records torn",
                                    (unsigned long)torn,
                                    (unsigned long)(2u * counts[k]),
                                    (unsigned long)sizes[k]);
        }
    }

    (void)remove(path);
#else
    (void)d_test_suite_skip(dj_internal_tests_ostream_suite,
                            "no descriptors to append through, or no way to "
                            "run two writers at once");
#endif

    return true;
}

/*
d_tests_ostream_console
  The console, on POSIX: stdout redirected to a file for the check.
  Tests the following:
  - an unbuffered console stream interleaves with printf in program order
  - a buffered one keeps order once flushed
  - the query of a redirected stdout: not a terminal, binary-safe
*/
static
bool
d_tests_ostream_console(void)
{
#if (D_INTERNAL_OSTREAM_CONSOLE ==  D_CFG_OSTREAM_CONSOLE_POSIX)
    const char* const path     = "t_ostream_console.tmp";
    char              text[64] = "";

    (void)fflush(stdout);

    // stdout's descriptor, pointed at a file; the FILE* stays the same
    const int saved = d_file_dup_fd(1);
    const int file  = d_file_open(path,
                                  O_WRONLY | O_CREAT | O_TRUNC,
                                  0600);

    D_TESTS_OSTREAM_CHECK( (saved >= 0)  &&
                           (file >= 0)   &&
                           (d_file_dup2_fd(file,
                                           1) == 1) );
    (void)d_file_close_fd(file);
    struct dj_ostream         os;  // filled before it is read
    struct dj_ostream_console console;  // filled before it is read
    D_TESTS_OSTREAM_CHECK(d_ostream_init_console(&os,
                                                 &console,
                                                 D_OSTREAM_CONSOLE_OUT,
                                                 0) == 1);
    (void)d_ostream_write_cstr(&os,
                               "a");
    printf("b");
    (void)d_ostream_write_cstr(&os,
                               "c");
    unsigned char buffer[64];  // filled before it is read
    (void)d_ostream_set_buffer(&os,
                               buffer,
                               sizeof(buffer));
    (void)d_ostream_write_cstr(&os,
                               "d");
    (void)d_ostream_flush(&os);
    printf("e");
    struct dj_ostream_info info;  // filled before it is read
    (void)d_ostream_query(&os,
                          &info);
    (void)d_ostream_close(&os);
    (void)fflush(stdout);
    (void)d_file_dup2_fd(saved,
                         1);
    (void)d_file_close_fd(saved);

    FILE* const in = d_file_open_stream(path,
                                        "rb");

    if (in != NULL)
    {
        const size_t got = fread(text,
                                 1u,
                                 sizeof(text) - 1u,
                                 in);

        text[got] = '\0';
        (void)d_file_close_stream(in);
    }

    D_TESTS_OSTREAM_CHECK(strcmp(text,
                                 "abcde") == 0);
    D_TESTS_OSTREAM_CHECK( (info.is_terminal == 0) &&
                           (info.is_binary_safe == 1) );
    (void)remove(path);
#else
    (void)d_test_suite_skip(dj_internal_tests_ostream_suite,
                            "not the POSIX console backend");
#endif

    return true;
}

/*
d_tests_ostream_written64
  The 64-bit count agrees with the size_t one, and the wraps are counted.
  Tests the following:
  - written64 equals written while nothing has wrapped
  - a wrap in delivered is counted once
*/
static
bool
d_tests_ostream_written64(void)
{
    struct dj_ostream_fixed fixed;  // filled before it is read

    struct dj_ostream os;  // filled before it is read
    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               NULL,
                               0u,
                               0);
    (void)d_ostream_fill(&os,
                         'x',
                         1000u);
    D_TESTS_OSTREAM_CHECK(d_ostream_written64(&os) == 1000u);
    (void)d_ostream_flush(&os);

    // a stream that has delivered all but 10 of a size_t's range
    os.delivered = ((size_t)0 - 10u);
    (void)d_ostream_fill(&os,
                         'x',
                         300u);
    (void)d_ostream_flush(&os);
    D_TESTS_OSTREAM_CHECK(os.wraps == 1u);
    D_TESTS_OSTREAM_CHECK(d_ostream_written(&os) == 290u);

    // a size_t's range, 2^N, as two shifts of N/2: one shift of N is out of
    // range where size_t is 64 bits wide, though that branch never runs there
    const unsigned half  = (unsigned)(sizeof(size_t) * CHAR_BIT / 2u);
    const uint64_t range = ((uint64_t)1 << half) << half;

    D_TESTS_OSTREAM_CHECK( (sizeof(size_t) >= sizeof(uint64_t)) ||
                           (d_ostream_written64(&os) == (range + 290u)) );

    return true;
}


//==============================================================================
// 3.  THE DIFFERENTIAL TEST
//==============================================================================

// dj_tests_ostream_random_state
//   struct: one destination under the differential test, and its model.
struct dj_tests_ostream_random_state
{
    struct dj_ostream            os;
    struct dj_tests_ostream_sink sink;
    struct dj_ostream_fixed      fixed;
    struct dj_string*            string;
    unsigned char                buffer[80];
    unsigned char*               array;
    size_t                       capacity;
    int                          kind;
};

static uint64_t dj_internal_tests_ostream_rng = 0x9E3779B97F4A7C15ull;

/**
 * @brief The next number of the tests' xorshift64* generator.
 *
 * @return the number.
 *
 * It is deterministic, so a failure reproduces.
 */
static
uint64_t
d_tests_ostream_next(void)
{
    dj_internal_tests_ostream_rng ^= dj_internal_tests_ostream_rng >> 12;
    dj_internal_tests_ostream_rng ^= dj_internal_tests_ostream_rng << 25;
    dj_internal_tests_ostream_rng ^= dj_internal_tests_ostream_rng >> 27;

    return dj_internal_tests_ostream_rng * 0x2545F4914F6CDD1Dull;
}

/**
 * @brief A random number below _bound.
 *
 * @param[in] _bound  the bound, more than 0.
 * @return the number.
 */
static
size_t
d_tests_ostream_below(
    size_t _bound
)
{
    return (size_t)(d_tests_ostream_next() % (uint64_t)_bound);
}

/**
 * @brief Makes one destination of a kind.
 *
 * @param[in,out] _state  the destination's state.
 * @param[in]     _kind   the kind, 0 to 4.
 *
 * The kinds: 0 an unbuffered transport, 1 a buffered transport of a random
 * size, 2 the same line-buffered, 3 a dj_string, 4 a fixed array of a random
 * size.
 */
static
void
d_tests_ostream_random_open(
    struct dj_tests_ostream_random_state* _state,
    int                                   _kind
)
{
    _state->kind     = _kind;
    _state->string   = NULL;
    _state->array    = NULL;
    _state->sink     = d_tests_ostream_sink_new();
    _state->capacity = 1u + d_tests_ostream_below(2000u);

    if (_kind <= 2)
    {
        (void)d_ostream_init(&_state->os,
                             d_tests_ostream_as_pack(&_state->sink),
                             NULL,
                             (_kind == 2) ? D_OSTREAM_LINE_BUFFERED : 0);

        if (_kind != 0)
        {
            (void)d_ostream_set_buffer(&_state->os,
                                       _state->buffer,
                                       1u + d_tests_ostream_below(
                                                sizeof(_state->buffer)));
        }
    }
    else if (_kind == 3)
    {
        _state->string = d_string_new_with_capacity(d_tests_ostream_below(40u));
        (void)d_ostream_init_string(&_state->os,
                                    _state->string);
    }
    else
    {
        _state->array = (unsigned char*)malloc(_state->capacity);
        (void)d_ostream_init_fixed(&_state->os,
                                   &_state->fixed,
                                   _state->array,
                                   _state->capacity,
                                   0);
    }

    return;
}

/**
 * @brief Does one operation on one stream, and on the model as well.
 *
 * @param[in,out] _os         the stream.
 * @param[in,out] _model      the bytes the stream should hold.
 * @param[in,out] _length     the model's length.
 * @param[in]     _operation  which operation.
 * @param[in]     _bytes      the bytes to write.
 * @param[in]     _size       how many.
 *
 * The operations: 0 a write, 1 a character, 2 a cursor's writes and puts, 3 a
 * reservation and its commit, any other a flush.
 */
static
void
d_tests_ostream_random_step(
    struct dj_ostream* _os,
    unsigned char*     _model,
    size_t*            _length,
    int                _operation,
    const char*        _bytes,
    size_t             _size
)
{
    switch (_operation)
    {
        case 0:
        {
            (void)d_ostream_write(_os,
                                  _bytes,
                                  _size);

            break;
        }
        case 1:
        {
            (void)d_ostream_write_char(_os,
                                       _bytes[0]);
            _size = 1u;

            break;
        }
        case 2:
        {
            struct dj_ostream_cursor cursor = d_ostream_cursor_take(_os);

            for (size_t i = 0u; i < _size; ++i)
            {
                cursor = ((i % 3u) == 0u)
                             ? d_ostream_cursor_write(_os,
                                                      cursor,
                                                      _bytes + i,
                                                      1u)
                             : d_ostream_cursor_put(_os,
                                                    cursor,
                                                    _bytes[i]);
            }

            (void)d_ostream_cursor_give(_os,
                                        cursor);

            break;
        }
        case 3:
        {
            char* const room = d_ostream_reserve(_os,
                                                 _size + 1u);

            if (room != NULL)
            {
                memcpy(room,
                       _bytes,
                       _size);
                (void)d_ostream_commit(_os,
                                       _size);
            }
            else
            {
                (void)d_ostream_write(_os,
                                      _bytes,
                                      _size);
            }

            break;
        }
        default:
        {
            (void)d_ostream_flush(_os);
            _size = 0u;

            break;
        }
    }

    memcpy(_model + *_length,
           _bytes,
           _size);
    *_length += _size;

    return;
}

/**
 * @brief Closes one destination and holds what it received to the model.
 *
 * @param[in,out] _state   the destination's state.
 * @param[in]     _model   the bytes it should hold.
 * @param[in]     _length  how many.
 */
static
void
d_tests_ostream_random_verify(
    struct dj_tests_ostream_random_state* _state,
    const unsigned char*                  _model,
    size_t                                _length
)
{
    D_TESTS_OSTREAM_CHECK(d_ostream_close(&_state->os) == 1);
    D_TESTS_OSTREAM_CHECK(d_ostream_written(&_state->os) == _length);

    if (_state->kind <= 2)
    {
        D_TESTS_OSTREAM_CHECK( (_state->sink.size == _length) &&
                               (memcmp(_state->sink.data,
                                       _model,
                                       _length) == 0) );
    }
    else if (_state->kind == 3)
    {
        D_TESTS_OSTREAM_CHECK( (d_string_length(_state->string) == _length)  &&
                               (memcmp(d_string_cstr(_state->string),
                                       _model,
                                       _length) == 0)                        &&
                               (d_string_cstr(_state->string)[_length] ==
                                '\0') );
        d_string_free(_state->string);
    }
    else
    {
        const size_t kept = (_length < _state->capacity) ? _length
                                                         : _state->capacity;

        D_TESTS_OSTREAM_CHECK( (d_ostream_fixed_length(&_state->fixed) ==
                                kept)               &&
                               (memcmp(_state->array,
                                       _model,
                                       kept) == 0)  &&
                               ( (d_ostream_fixed_truncated(
                                      &_state->fixed) != 0) ==
                                 (_length > _state->capacity) ) );
        free(_state->array);
    }

    free(_state->sink.data);

    return;
}

/*
d_tests_ostream_random
  The differential test: many runs of random operations on all five kinds
of destination at once, each held to a byte array that saw the same bytes.
  Tests the following:
  - every byte arrives, once, in order, whatever the window, the buffer
    size, the growth or the spill
  - written agrees with the model; a fixed array keeps the longest prefix
*/
static
bool
d_tests_ostream_random(void)
{
    const size_t   runs   = 400u;
    const size_t   most   = 200000u;
    unsigned char* model  = (unsigned char*)malloc(most);
    size_t         before = dj_internal_tests_ostream_failures;

    char bytes[300] = { 0 };
    for (size_t run = 0u; run < runs; ++run)
    {
        size_t       length = 0u;
        const size_t steps  =
            1u + d_tests_ostream_below(400u);

        struct dj_tests_ostream_random_state states[5] = { 0 };
        for (int kind = 0; kind < 5; ++kind)
        {
            d_tests_ostream_random_open(&states[kind],
                                        kind);
        }

        for (size_t step = 0u;
             ( (step < steps) &&
               (length + 300u < most) );
             ++step)
        {
            const int    operation = (int)d_tests_ostream_below(5u);
            const size_t size      = (d_tests_ostream_below(4u) == 0u)
                                         ? d_tests_ostream_below(300u)
                                         : d_tests_ostream_below(12u);

            for (size_t i = 0u; i < size; ++i)
            {
                const int letter = 'a' + (int)d_tests_ostream_below(26u);

                bytes[i] = (char)((d_tests_ostream_below(9u) == 0u) ? '\n'
                                                                     : letter);
            }

            bytes[0] = (size == 0u) ? 'q' : bytes[0];

            for (int kind = 0; kind < 5; ++kind)
            {
                size_t copy = length;

                d_tests_ostream_random_step(&states[kind].os,
                                            model,
                                            &copy,
                                            operation,
                                            bytes,
                                            size);

                if (kind == 4)
                {
                    length = copy;
                }
            }
        }

        for (int kind = 0; kind < 5; ++kind)
        {
            d_tests_ostream_random_verify(&states[kind],
                                          model,
                                          length);
        }

        // stop at the first failing run, so its output stays readable
        if (dj_internal_tests_ostream_failures != before)
        {
            (void)d_test_suite_note(dj_internal_tests_ostream_suite,
                                    "first failure in run %lu",
                                    (unsigned long)run);

            break;
        }
    }

    free(model);

    return true;
}


//==============================================================================
// 4.  LOCALES PER CALL (stream 2)
//==============================================================================

/**
 * @brief Writes 1.5, -0.125 and 12345.678 in a locale and says whether the text
 *        is as expected.
 *
 * @param[in] _locale    the locale.
 * @param[in] _expected  the text expected.
 * @return true when it is.
 *
 * It writes through a fixed array, and notes what came where it is not.
 */
static
bool
d_tests_ostream_locale_case(
    const struct dj_ostream_locale* _locale,
    const char*                     _expected
)
{
    char array[128];  // filled before it is read

    struct dj_ostream       os;  // filled before it is read
    struct dj_ostream_fixed fixed;  // filled before it is read
    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               array,
                               sizeof(array),
                               1);
    (void)d_ostream_write_double_l(&os,
                                   1.5,
                                   'g',
                                   -1,
                                   _locale);
    (void)d_ostream_write_char(&os,
                               ' ');
    (void)d_ostream_write_double_l(&os,
                                   -0.125,
                                   'f',
                                   3,
                                   _locale);
    (void)d_ostream_write_char(&os,
                               ' ');
    (void)d_ostream_write_double_l(&os,
                                   12345.678,
                                   'e',
                                   2,
                                   _locale);
    (void)d_ostream_close(&os);

    if (strcmp(array,
               _expected) != 0)
    {
        (void)d_test_suite_note(dj_internal_tests_ostream_suite,
                                "got [%s], expected [%s]",
                                array,
                                _expected);

        return false;
    }

    return true;
}

/**
 * @brief Gets the decimal point the C library gives a locale, as snprintf
 *        writes it there.
 *
 * @param[in]  _name      the locale's name.
 * @param[out] _point     receives the point, NUL-terminated.
 * @param[in]  _capacity  how many bytes _point holds.
 * @return true when the locale could be set and its point fits _point.
 *
 * The program's locale is set to _name for the one call, then put back. glibc
 * gives ps_AF U+066B, two bytes; MSVC's runtime gives it a comma.
 */
static
bool
d_tests_ostream_locale_point(
    const char* _name,
    char*       _point,
    size_t      _capacity
)
{
    const char* now = setlocale(LC_NUMERIC,
                                NULL);

    char saved[64] = { 0 };
    if ( (now == NULL) ||
         (strlen(now) >= sizeof(saved)) )
    {
        return false;
    }

    memcpy(saved,
           now,
           strlen(now) + 1u);

    if (setlocale(LC_NUMERIC,
                  _name) == NULL)
    {
        return false;
    }

    char text[16];  // filled before it is read
    (void)snprintf(text,
                   sizeof(text),
                   "%.1f",
                   1.5);
    (void)setlocale(LC_NUMERIC,
                    saved);

    // "1", the point, "5"
    size_t length = strlen(text);

    if ( (length < 3u)               ||
         (text[0] != '1')            ||
         (text[length - 1u] != '5')  ||
         ((length - 2u) >= _capacity) )
    {
        return false;
    }

    memcpy(_point,
           text + 1,
           length - 2u);
    _point[length - 2u] = '\0';

    return true;
}

/**
 * @brief Checks the named locales, where the build can make them.
 *
 * @param[in] _c_form  the C locale's form.
 *
 * de_DE's ',' and ps_AF's point (U+066B, two bytes, in glibc; a comma in MSVC's
 * runtime) are each written while the program's locale stays C, and held to the
 * point the C library gives that locale; then an unknown name; then the C form
 * under a program locale of de_DE.
 */
static
void
d_tests_ostream_locales_named(
    const struct dj_ostream_locale* _c_form
)
{
    static const char* const names[] = { "de_DE.UTF-8", "ps_AF.UTF-8" };

    struct dj_ostream_locale locale;  // filled before it is read
    char                     point[8];  // filled before it is read
    char                     expected[64];  // filled before it is read
    for (size_t i = 0u; i < (sizeof(names) / sizeof(names[0])); ++i)
    {
        errno = 0;

        if (d_ostream_locale_init(&locale,
                                  names[i]) == 0)
        {
            D_TESTS_OSTREAM_CHECK(errno == ENOENT);
            (void)d_test_suite_note(dj_internal_tests_ostream_suite,
                                    "left out: locale %s not installed",
                                    names[i]);

            continue;
        }

        D_TESTS_OSTREAM_CHECK( (locale.handle != NULL) &&
                               (locale.is_c == 0) );
        D_TESTS_OSTREAM_CHECK(d_tests_ostream_locale_point(names[i],
                                                           point,
                                                           sizeof(point)));
        (void)snprintf(expected,
                       sizeof(expected),
                       "1%s5 -0%s125 1%s23e+04",
                       point,
                       point,
                       point);
        D_TESTS_OSTREAM_CHECK(d_tests_ostream_locale_case(&locale,
                                                          expected));
        D_TESTS_OSTREAM_CHECK(strcmp(setlocale(LC_NUMERIC,
                                               NULL),
                                     "C") == 0);
        d_ostream_locale_close(&locale);
        d_ostream_locale_close(&locale);
        D_TESTS_OSTREAM_CHECK( (locale.handle == NULL) &&
                               (locale.is_c == 0) );
    }

    errno = 0;
    D_TESTS_OSTREAM_CHECK(d_ostream_locale_init(&locale,
                                                "xx_YY.nope") == 0);
    D_TESTS_OSTREAM_CHECK(errno == ENOENT);

    // the program in de_DE: the C form is still '.', and the call leaves the
    // program's locale, and this thread's, as they were
    if ( (setlocale(LC_NUMERIC,
                    "de_DE.UTF-8") == NULL) ||
         (d_ostream_locale_init(&locale,
                                "de_DE.UTF-8") == 0) )
    {
        (void)setlocale(LC_NUMERIC,
                        "C");

        return;
    }

    D_TESTS_OSTREAM_CHECK(d_tests_ostream_locale_case(NULL,
                                                      "1.5 -0.125 1.23e+04"));
    D_TESTS_OSTREAM_CHECK(d_tests_ostream_locale_case(_c_form,
                                                      "1.5 -0.125 1.23e+04"));
    D_TESTS_OSTREAM_CHECK(d_tests_ostream_locale_case(&locale,
                                                      "1,5 -0,125 1,23e+04"));
    char text[32];  // filled before it is read
    (void)snprintf(text,
                   sizeof(text),
                   "%g",
                   1.5);
    D_TESTS_OSTREAM_CHECK(strcmp(text,
                                 "1,5") == 0);
    D_TESTS_OSTREAM_CHECK(strcmp(setlocale(LC_NUMERIC,
                                           NULL),
                                 "de_DE.UTF-8") == 0);

    d_ostream_locale_close(&locale);
    (void)setlocale(LC_NUMERIC,
                    "C");

    return;
}

/*
d_tests_ostream_locales
  Doubles in a locale the caller names, for one call.
  Tests the following:
  - "C" and "POSIX" are the C form under every mechanism, as is no locale
  - a NULL locale or name is EINVAL, and leaves no locale; a write with no
    locale (a zeroed one) is refused as INVALID
  - with locale objects: de_DE's ',' and ps_AF's two-byte point while the
    program stays in C; an unknown name is ENOENT; with the program in de_DE,
    the C form is still '.' and both locales are left as they were
  - without them: a named locale is ENOTSUP
*/
static
bool
d_tests_ostream_locales(void)
{
    struct dj_ostream_locale c_form;  // filled before it is read
    D_TESTS_OSTREAM_CHECK(d_ostream_locale_init(&c_form,
                                                "C") == 1);
    D_TESTS_OSTREAM_CHECK(c_form.is_c == 1);
    struct dj_ostream_locale other;  // filled before it is read
    D_TESTS_OSTREAM_CHECK(d_ostream_locale_init(&other,
                                                "POSIX") == 1);
    D_TESTS_OSTREAM_CHECK(other.is_c == 1);
    D_TESTS_OSTREAM_CHECK(d_tests_ostream_locale_case(NULL,
                                                      "1.5 -0.125 1.23e+04"));
    D_TESTS_OSTREAM_CHECK(d_tests_ostream_locale_case(&other,
                                                      "1.5 -0.125 1.23e+04"));
    d_ostream_locale_close(&other);

    errno = 0;
    D_TESTS_OSTREAM_CHECK( (d_ostream_locale_init(NULL,
                                                  "C") == 0) &&
                           (errno == EINVAL) );
    errno = 0;
    D_TESTS_OSTREAM_CHECK( (d_ostream_locale_init(&other,
                                                  NULL) == 0) &&
                           (errno == EINVAL) );
    D_TESTS_OSTREAM_CHECK( (other.handle == NULL) &&
                           (other.is_c == 0) );

    struct dj_ostream       os;  // filled before it is read
    struct dj_ostream_fixed fixed;  // filled before it is read
    char                    array[32];  // filled before it is read
    // no locale is refused, and the stream records it
    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               array,
                               sizeof(array),
                               1);
    D_TESTS_OSTREAM_CHECK(d_ostream_write_double_l(&os,
                                                   1.5,
                                                   'g',
                                                   -1,
                                                   &other) == 0);
    D_TESTS_OSTREAM_CHECK(d_ostream_status(&os) == D_OSTREAM_INVALID);
    (void)d_ostream_close(&os);
    d_ostream_locale_close(NULL);

    if (d_ostream_locale_named() != 0)
    {
        d_tests_ostream_locales_named(&c_form);
    }
    else
    {
        errno = 0;
        D_TESTS_OSTREAM_CHECK(d_ostream_locale_init(&other,
                                                    "de_DE.UTF-8") == 0);
        D_TESTS_OSTREAM_CHECK(errno != 0);
        (void)d_test_suite_note(dj_internal_tests_ostream_suite,
                                "no locale objects in this build: the C "
                                "form only");
    }

    d_ostream_locale_close(&c_form);

    return true;
}

#if (D_TESTS_OSTREAM_THREADS == 1)

// D_TESTS_OSTREAM_RACE
//   constant: the doubles written, and the locale switches made, at once.
#define D_TESTS_OSTREAM_RACE  20000

/**
 * @brief The other thread, which switches LC_NUMERIC between C and de_DE.UTF-8
 *        again and again.
 *
 * @param[in] _unused  unused.
 * @return NULL.
 */
static
void*
d_tests_ostream_race_switch(
    void* _unused
)
{
    (void)_unused;

    for (int i = 0; i < D_TESTS_OSTREAM_RACE; ++i)
    {
        (void)setlocale(LC_NUMERIC,
                        ((i & 1) != 0) ? "de_DE.UTF-8" : "C");
    }

    return NULL;
}

#endif  // D_TESTS_OSTREAM_THREADS

/*
d_tests_ostream_locale_race
  The C form while another thread changes the program's locale.
  Tests the following:
  - with locale objects, every one of 20000 doubles written while another
    thread switches LC_NUMERIC between C and de_DE.UTF-8 has '.'; nothing
    is checked until both threads are done, so the suite's own formatting
    never meets the switching
*/
static
bool
d_tests_ostream_locale_race(void)
{
#if (D_TESTS_OSTREAM_THREADS == 1)
    size_t wrong = 0u;

    struct dj_ostream_locale probe;  // filled before it is read
    if ( (d_ostream_locale_named() == 0) ||
         (d_ostream_locale_init(&probe,
                                "de_DE.UTF-8") == 0) )
    {
        (void)d_test_suite_skip(dj_internal_tests_ostream_suite,
                                "needs locale objects and de_DE.UTF-8");

        return true;
    }

    d_ostream_locale_close(&probe);

    pthread_t other;  // filled before it is read
    int       started = pthread_create(&other,
                                       NULL,
                                       d_tests_ostream_race_switch,
                                       NULL);
    D_TESTS_OSTREAM_CHECK(started == 0);

    if (started != 0)
    {
        return false;
    }

    for (int i = 0; i < D_TESTS_OSTREAM_RACE; ++i)
    {
        char array[16];  // filled before it is read

        struct dj_ostream       os;  // filled before it is read
        struct dj_ostream_fixed fixed;  // filled before it is read
        (void)d_ostream_init_fixed(&os,
                                   &fixed,
                                   array,
                                   sizeof(array),
                                   1);
        (void)d_ostream_write_double(&os,
                                     1.5,
                                     'g',
                                     -1);
        (void)d_ostream_close(&os);

        if (memcmp(array,
                   "1.5",
                   4u) != 0)
        {
            ++wrong;
        }
    }

    (void)pthread_join(other,
                       NULL);
    (void)setlocale(LC_NUMERIC,
                    "C");

    D_TESTS_OSTREAM_CHECK(wrong == 0u);

    if (wrong != 0u)
    {
        (void)d_test_suite_note(dj_internal_tests_ostream_suite,
                                "%lu of %d had another point",
                                (unsigned long)wrong,
                                D_TESTS_OSTREAM_RACE);
    }
#else
    (void)d_test_suite_skip(dj_internal_tests_ostream_suite,
                            "needs POSIX threads");
#endif

    return true;
}


//==============================================================================
// 5.  THE SUITE
//==============================================================================

// dj_tests_ostream_group
//   struct: one group of checks: the header it tests (the block), its name
// and descriptor (the test), and the function that makes its checks.
struct dj_tests_ostream_group
{
    const char* block;
    const char* name;
    const char* descriptor;
    bool        (*run)(void);
};

/*
d_tests_ostream_all
  Opens the module, a block per header and a test per group, and runs each
group against its test.
*/
void
d_tests_ostream_all(
    struct dj_test_suite* _suite
)
{
    static const struct dj_tests_ostream_group groups[] =
    {
        { "sink_common.h", "spans",
          "the text and byte spans, their makers and their comparison",
          &d_tests_ostream_spans },
        { "sink_common.h", "sinks",
          "the counting and buffer sinks, and d_sink_emit",
          &d_tests_ostream_sinks },
        { "ostream.h", "init",
          "the contract of d_ostream_init and its refusals",
          &d_tests_ostream_init },
        { "ostream.h", "transport",
          "a transport's buffering and delivery",
          &d_tests_ostream_transport },
        { "ostream.h", "failure",
          "the sticky status",
          &d_tests_ostream_failure },
        { "ostream.h", "line buffering",
          "a line-buffered transport",
          &d_tests_ostream_line_buffering },
        { "ostream.h", "fixed",
          "the fixed destination's snprintf contract",
          &d_tests_ostream_fixed },
        { "ostream.h", "dj_string",
          "the dj_string destination, written in place",
          &d_tests_ostream_string },
        { "ostream.h", "numbers",
          "the integer writers, in place and through a local array",
          &d_tests_ostream_numbers },
        { "ostream.h", "fan-out",
          "several streams at once",
          &d_tests_ostream_fanout },
        { "ostream.h", "sink bridge",
          "a stream lowered to a sink, for a producer that takes one",
          &d_tests_ostream_sink_bridge },
        { "ostream.h", "written64",
          "the 64-bit count agrees with the size_t one, and wraps count",
          &d_tests_ostream_written64 },
        { "ostream_file.h", "file",
          "the FILE* destinations",
          &d_tests_ostream_file },
        { "ostream_file.h", "append",
          "two writers appending to one file at once, no record torn",
          &d_tests_ostream_append },
        { "ostream_console.h", "console",
          "the console, on POSIX, with stdout redirected to a file",
          &d_tests_ostream_console },
        { "ostream_format.h", "doubles",
          "doubles in the C locale's form, whatever the locale",
          &d_tests_ostream_doubles },
        { "ostream_format.h", "printf",
          "printf onto every kind of window",
          &d_tests_ostream_printf },
        { "ostream_format.h", "locales",
          "doubles in a locale the caller names, for one call",
          &d_tests_ostream_locales },
        { "ostream_format.h", "locale race",
          "the C form while another thread changes the program's locale",
          &d_tests_ostream_locale_race },
        { "differential", "random operations",
          "every destination at once, held to a byte array",
          &d_tests_ostream_random }
    };

    const char* block = NULL;

    dj_internal_tests_ostream_suite    = _suite;
    dj_internal_tests_ostream_failures = 0u;

    (void)d_test_suite_module(_suite,
                              "ostream");
    (void)d_test_suite_describe(_suite,
                                "the output stream: its kernel, its "
                                "destinations and its formatting");

    for (size_t i = 0u; i < (sizeof(groups) / sizeof(groups[0])); ++i)
    {
        if ( (block == NULL) ||
             (strcmp(block,
                     groups[i].block) != 0) )
        {
            block = groups[i].block;
            (void)d_test_suite_block(_suite,
                                     block);
        }

        (void)d_test_suite_test(_suite,
                                groups[i].name);
        (void)d_test_suite_describe(_suite,
                                    groups[i].descriptor);
        (void)groups[i].run();
    }

    dj_internal_tests_ostream_suite = NULL;

    return;
}
