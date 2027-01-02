/*******************************************************************************
* djinterp [test]                                      test_suite_tests_faults.c
*
* test_fault.h, through test_suite.h's suite: a test's faults, armed for an
* operation on the paths a glob matches or on every file, at the Nth call,
* from the Nth on, a stretch of calls, or every time; failing a call with an
* errno, or making a read or a write short; matching a descriptor or a stream
* by the path it was opened with; counted, disarmed, and reported as the test
* ends, by its runner, which takes its fault hook away; the thread's, or the
* process's by the scope; and DTest's own I/O past them all.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_faults.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <errno.h>   // EACCES, EIO, ENOENT, ENOSPC
#include <stdio.h>   // remove, snprintf
#include <stdlib.h>  // free
#include <string.h>  // strstr, strlen
// djinterp
#include "../../../../../inc/djinterp/c/dio.h"              // D_IO_OP_*
#include "../../../../../inc/djinterp/c/filesys/dfile.h"  // d_file_open


// a nested run's tests
//------------------------------------------------------------------------------

// dj_internal_tests_faults_seen
//   variable: whether the nested test's fault fired, for the checks after
// the run.
static D_TESTS_TEST_SUITE_PER_THREAD int dj_internal_tests_faults_seen = -1;

// dj_internal_tests_faults_where
//   variable: the scratch path the nested test opens.
static D_TESTS_TEST_SUITE_PER_THREAD char
    dj_internal_tests_faults_where[512];

static bool
d_internal_tests_faults_nested(void)
{
    int fd = -1;

    // armed, and never disarmed by the test: its runner ends it
    (void)d_test_fault_every(D_IO_OP_OPEN,
                             "*dtest_faults_nested*",
                             EACCES);
    fd = d_file_open(dj_internal_tests_faults_where,
                     O_RDONLY);
    dj_internal_tests_faults_seen = ( (fd < 0) &&
                                      (errno == EACCES) ) ? 1 : 0;

    if (fd >= 0)
    {
        (void)d_file_close_fd(fd);
    }

    return true;
}

static const struct dj_test_case_spec dj_internal_tests_faults_rows[] =
{
    D_TEST_CASE(d_internal_tests_faults_nested,
                "a test that arms a fault and leaves it armed")
};

static const struct dj_test_block_spec dj_internal_tests_faults_blocks[] =
{
    { "b", "a fault left armed", dj_internal_tests_faults_rows,
      sizeof(dj_internal_tests_faults_rows) /
          sizeof(dj_internal_tests_faults_rows[0]),
      NULL, NULL, NULL, NULL, NULL }
};

static const struct dj_test_module_spec dj_internal_tests_faults_module =
{
    "m", "a test's faults, ended by its runner",
    dj_internal_tests_faults_blocks, 1u, NULL, NULL, NULL
};

/*
d_internal_tests_faults_run
  Runs the nested module, its report to a file of this process's, which is
then removed.
*/
static int
d_internal_tests_faults_run(void)
{
    const struct dj_test_module_spec* modules[1] =
        { &dj_internal_tests_faults_module };
    char                              path[512]   = {0};
    char                              output[600] = {0};
    char*                             argv[3]     = {NULL};
    int                               argc        = 0;
    int                               code        = 0;

    (void)d_tests_test_suite_path(path,
                                  sizeof(path),
                                  "dtest_faults.txt");
    (void)snprintf(output,
                   sizeof(output),
                   "--output=%s",
                   path);
    argv[argc++] = "tests";
    argv[argc++] = output;
    code         = d_test_run_modules(argc,
                                      argv,
                                      "faults",
                                      modules,
                                      1u);
    (void)remove(path);

    return code;
}

// a scratch file
//------------------------------------------------------------------------------

/*
d_internal_tests_faults_file
  A scratch file of the leaf's, written with a few bytes past every fault.
*/
static bool
d_internal_tests_faults_file(
    char*       _path,
    size_t      _size,
    const char* _name
)
{
    bool written = false;

    (void)d_tests_test_suite_path(_path,
                                  _size,
                                  _name);
    d_test_faults_bypass(true);
    written = (d_file_write_all(_path,
                                "abcdef",
                                6u) == 0);
    d_test_faults_bypass(false);

    return written;
}

// a report's lines
//------------------------------------------------------------------------------

// dj_internal_tests_faults_lines
//   struct: the lines a test's report of its faults gave.
struct dj_internal_tests_faults_lines
{
    size_t count;
    char   text[4][512];
};

static void
d_internal_tests_faults_note(
    void*       _context,
    const char* _text
)
{
    struct dj_internal_tests_faults_lines* const lines =
        (struct dj_internal_tests_faults_lines*)_context;

    if (lines->count < 4u)
    {
        (void)snprintf(lines->text[lines->count],
                       sizeof(lines->text[0]),
                       "%s",
                       _text);
    }

    lines->count++;

    return;
}

// the tests
//------------------------------------------------------------------------------

/*
d_tests_test_suite_faults_arm
  Arming, and a fault that fails one call.
  Tests the following:
  - an arm with no fault, an unknown operation or a first call of 0 is
    refused, as is a short fault for an operation that is not a read or a
    write
  - a fault for the first open of a path fails it with its errno, and lets
    the second through
  - its counts: the calls it matched, and those it failed
  - a path the glob does not match is never counted
*/
bool
d_tests_test_suite_faults_arm(void)
{
    struct dj_test_fault fault  = { D_IO_OP_COUNT, NULL, 1u, 1u, EIO,
                                    D_TEST_FAULT_NOT_SHORT };
    char                 path[512] = {0};
    int                  handle = -1;
    int                  fd     = -1;

    D_TEST_REQUIRE(d_test_faults_available());
    D_TEST_REQUIRE(d_internal_tests_faults_file(path,
                                                sizeof(path),
                                                "dtest_faults_arm.txt"));

    // refused
    D_TEST_EXPECT(d_test_fault_arm(NULL) == -1);
    D_TEST_EXPECT(d_test_fault_arm(&fault) == -1);
    fault.op    = D_IO_OP_OPEN;
    fault.first = 0u;
    D_TEST_EXPECT(d_test_fault_arm(&fault) == -1);
    D_TEST_EXPECT(d_test_fault_short(D_IO_OP_OPEN,
                                     NULL,
                                     1u,
                                     1u) == -1);

    // the first open fails, the second does not
    handle = d_test_fault(D_IO_OP_OPEN,
                          "*dtest_faults_arm.txt",
                          1u,
                          EACCES);
    D_TEST_REQUIRE(handle >= 0);
    errno = 0;
    fd    = d_file_open(path,
                        O_RDONLY);
    D_TEST_EXPECT(fd == -1);
    D_TEST_EXPECT(errno == EACCES);
    fd = d_file_open(path,
                     O_RDONLY);
    D_TEST_EXPECT(fd >= 0);
    (void)d_file_close_fd(fd);
    D_TEST_EXPECT(d_test_fault_fired(handle) == 1u);
    D_TEST_EXPECT(d_test_fault_calls(handle) == 2u);

    // another path, never counted
    errno = 0;
    fd    = d_file_open("dtest_faults_nowhere.txt",
                        O_RDONLY);
    D_TEST_EXPECT(fd == -1);
    D_TEST_EXPECT(errno == ENOENT);
    D_TEST_EXPECT(d_test_fault_calls(handle) == 2u);
    D_TEST_EXPECT(d_test_fault_fired(-1) == 0u);
    D_TEST_EXPECT(d_test_fault_fired(99) == 0u);

    (void)d_test_faults_close(NULL,
                              NULL);
    (void)d_file_remove(path);

    return true;
}

/*
d_tests_test_suite_faults_calls
  Which calls a fault fails.
  Tests the following:
  - from the Nth on: the calls before it run, every one after fails
  - a stretch (first and count): only the calls in it fail
  - every call
  - a fault disarmed fails nothing more, and keeps its counts
  - d_test_faults_fired counts every fault's
*/
bool
d_tests_test_suite_faults_calls(void)
{
    struct dj_test_fault fault = { D_IO_OP_STAT, "*dtest_faults_calls.txt",
                                   2u, 2u, EIO, D_TEST_FAULT_NOT_SHORT };
    char                 path[512] = {0};
    int                  from      = -1;
    int                  stretch   = -1;

    D_TEST_REQUIRE(d_internal_tests_faults_file(path,
                                                sizeof(path),
                                                "dtest_faults_calls.txt"));

    // a stretch: calls 2 and 3
    stretch = d_test_fault_arm(&fault);
    D_TEST_REQUIRE(stretch >= 0);
    D_TEST_EXPECT(d_file_exists(path));
    D_TEST_EXPECT(!d_file_exists(path));
    D_TEST_EXPECT(!d_file_exists(path));
    D_TEST_EXPECT(d_file_exists(path));
    D_TEST_EXPECT(d_test_fault_fired(stretch) == 2u);

    // from the second remove on
    from = d_test_fault_from(D_IO_OP_REMOVE,
                             "*dtest_faults_calls_gone*",
                             2u,
                             EACCES);
    D_TEST_REQUIRE(from >= 0);
    D_TEST_EXPECT(d_file_remove("dtest_faults_calls_gone_1") == -1);
    D_TEST_EXPECT(errno != EACCES);
    errno = 0;
    D_TEST_EXPECT(d_file_remove("dtest_faults_calls_gone_2") == -1);
    D_TEST_EXPECT(errno == EACCES);
    errno = 0;
    D_TEST_EXPECT(d_file_remove("dtest_faults_calls_gone_3") == -1);
    D_TEST_EXPECT(errno == EACCES);
    D_TEST_EXPECT(d_test_fault_fired(from) == 2u);

    // disarmed: nothing more, its counts kept
    D_TEST_EXPECT(d_test_fault_disarm(from));
    D_TEST_EXPECT(!d_test_fault_disarm(from));
    D_TEST_EXPECT(d_file_remove("dtest_faults_calls_gone_4") == -1);
    D_TEST_EXPECT(errno != EACCES);
    D_TEST_EXPECT(d_test_fault_fired(from) == 2u);
    D_TEST_EXPECT(d_test_faults_fired() == 4u);

    // every call, on every file
    D_TEST_REQUIRE(d_test_fault_every(D_IO_OP_MKDIR,
                                      NULL,
                                      ENOSPC) >= 0);
    errno = 0;
    D_TEST_EXPECT(d_dir_create("dtest_faults_calls_dir",
                               0700u) == -1);
    D_TEST_EXPECT(errno == ENOSPC);
    d_test_faults_disarm();
    D_TEST_EXPECT(d_test_faults_fired() == 5u);

    (void)d_test_faults_close(NULL,
                              NULL);
    (void)d_file_remove(path);

    return true;
}

/*
d_tests_test_suite_faults_follow
  A descriptor and a stream matched by the path they were opened with.
  Tests the following:
  - a write fault on one file's path fails its descriptor's writes, and not
    another file's
  - a short write writes the part allowed
  - a stream opened on the path is matched too, through dio's fputs
  - a call that must move everything fails where a short one is due
*/
bool
d_tests_test_suite_faults_follow(void)
{
    char  path[512]  = {0};
    char  other[512] = {0};
    int   fd         = -1;
    int   fd2        = -1;
    FILE* stream     = NULL;

    D_TEST_REQUIRE(d_internal_tests_faults_file(path,
                                                sizeof(path),
                                                "dtest_faults_follow.txt"));
    D_TEST_REQUIRE(d_internal_tests_faults_file(other,
                                                sizeof(other),
                                                "dtest_faults_other.txt"));

    // armed before the files open, which are followed by their paths
    D_TEST_REQUIRE(d_test_fault_every(D_IO_OP_WRITE,
                                      "*dtest_faults_follow.txt",
                                      ENOSPC) >= 0);
    fd  = d_file_open(path,
                      O_WRONLY);
    fd2 = d_file_open(other,
                      O_WRONLY);
    D_TEST_REQUIRE( (fd >= 0) &&
                    (fd2 >= 0) );
    errno = 0;
    D_TEST_EXPECT(d_file_write_fd(fd,
                                  "x",
                                  1u) == -1);
    D_TEST_EXPECT(errno == ENOSPC);
    D_TEST_EXPECT(d_file_write_fd(fd2,
                                  "x",
                                  1u) == 1);

    // a short write, on the other's next
    D_TEST_REQUIRE(d_test_fault_short(D_IO_OP_WRITE,
                                      "*dtest_faults_other.txt",
                                      1u,
                                      2u) >= 0);
    D_TEST_EXPECT(d_file_write_fd(fd2,
                                  "12345",
                                  5u) == 2);
    D_TEST_EXPECT(d_file_write_fd(fd2,
                                  "12345",
                                  5u) == 5);
    (void)d_file_close_fd(fd);
    (void)d_file_close_fd(fd2);

    // a stream, through dio
    stream = d_file_open_stream(path,
                                "a");
    D_TEST_REQUIRE(stream != NULL);
    errno = 0;
    D_TEST_EXPECT(d_fputs("y",
                          stream) == EOF);
    D_TEST_EXPECT(errno == ENOSPC);
    (void)d_file_close_stream(stream);

    // a whole file's write cannot be short: it fails
    d_test_faults_disarm();
    D_TEST_REQUIRE(d_test_fault_short(D_IO_OP_WRITE,
                                      "*dtest_faults_other.txt",
                                      1u,
                                      1u) >= 0);
    errno = 0;
    D_TEST_EXPECT(d_file_write_all(other,
                                   "zz",
                                   2u) == -1);
    D_TEST_EXPECT(errno == ENOSPC);

    (void)d_test_faults_close(NULL,
                              NULL);
    (void)d_file_remove(path);
    (void)d_file_remove(other);

    return true;
}

/*
d_tests_test_suite_faults_report
  What a test is told of its faults as they end.
  Tests the following:
  - a line for each fault armed: its operation, its glob or every file, its
    calls, its errno or its short size, and how many it fired of the calls
    it matched
  - ended, a fault fails nothing more, and its handle counts nothing
  - DTest's own I/O goes past every fault, and comes back
*/
bool
d_tests_test_suite_faults_report(void)
{
    struct dj_internal_tests_faults_lines lines;
    char                                  path[512] = {0};
    int                                   handle    = -1;

    memset(&lines,
           0,
           sizeof(lines));
    D_TEST_REQUIRE(d_internal_tests_faults_file(path,
                                                sizeof(path),
                                                "dtest_faults_report.txt"));

    handle = d_test_fault_every(D_IO_OP_STAT,
                                "*dtest_faults_report.txt",
                                EIO);
    D_TEST_REQUIRE(handle >= 0);
    D_TEST_REQUIRE(d_test_fault_short(D_IO_OP_READ,
                                      NULL,
                                      3u,
                                      7u) >= 0);

    // past every fault, then back
    d_test_faults_bypass(true);
    D_TEST_EXPECT(d_file_exists(path));
    d_test_faults_bypass(false);
    D_TEST_EXPECT(!d_file_exists(path));

    D_TEST_EXPECT(d_test_faults_close(&d_internal_tests_faults_note,
                                      &lines) == 2u);
    D_TEST_REQUIRE(lines.count == 2u);
    D_TEST_EXPECT(strstr(lines.text[0],
                         "fault: stat \"*dtest_faults_report.txt\"") != NULL);
    D_TEST_EXPECT(strstr(lines.text[0],
                         "every call") != NULL);
    D_TEST_EXPECT(strstr(lines.text[0],
                         "fired 1 of the 1 calls it matched") != NULL);
    D_TEST_EXPECT(strstr(lines.text[1],
                         "fault: read on every file, call 3") != NULL);
    D_TEST_EXPECT(strstr(lines.text[1],
                         "short, 7 bytes at most") != NULL);
    D_TEST_EXPECT(strstr(lines.text[1],
                         "fired 0 of the 0 calls it matched") != NULL);

    // ended
    D_TEST_EXPECT(d_file_exists(path));
    D_TEST_EXPECT(d_test_fault_fired(handle) == 0u);
    D_TEST_EXPECT(d_io_fault_hook() == NULL);

    (void)d_file_remove(path);

    return true;
}

/*
d_tests_test_suite_faults_runner
  A test's runner ends the faults the test left armed.
  Tests the following:
  - the nested test's fault fired
  - after its run, the thread has no fault hook, and the path opens
*/
bool
d_tests_test_suite_faults_runner(void)
{
    int fd = -1;

    D_TEST_REQUIRE(d_internal_tests_faults_file(
                       dj_internal_tests_faults_where,
                       sizeof(dj_internal_tests_faults_where),
                       "dtest_faults_nested.txt"));
    dj_internal_tests_faults_seen = -1;
    D_TEST_EXPECT(d_internal_tests_faults_run() == 0);
    D_TEST_EXPECT(dj_internal_tests_faults_seen == 1);
    D_TEST_EXPECT(d_io_fault_hook() == NULL);
    fd = d_file_open(dj_internal_tests_faults_where,
                     O_RDONLY);
    D_TEST_EXPECT(fd >= 0);

    if (fd >= 0)
    {
        (void)d_file_close_fd(fd);
    }

    (void)d_file_remove(dj_internal_tests_faults_where);

    return true;
}

/*
d_tests_test_suite_faults_scope
  Whose a test's faults are.
  Tests the following:
  - a scope it does not know is refused
  - the thread's by default: the thread's hook is set, not the process's
  - armed, only the scope it has is chosen again
  - the process's, chosen first: the process's hook is set, which this
    thread meets as well, and none of its own
*/
bool
d_tests_test_suite_faults_scope(void)
{
    char                           path[512] = {0};
    const struct dj_io_fault_hook* mine      = NULL;

    D_TEST_REQUIRE(d_internal_tests_faults_file(path,
                                                sizeof(path),
                                                "dtest_faults_scope.txt"));
    D_TEST_EXPECT(!d_test_faults_scope(7));

    // the thread's
    D_TEST_REQUIRE(d_test_faults_scope(D_TEST_FAULT_THREAD));
    D_TEST_REQUIRE(d_test_fault_every(D_IO_OP_STAT,
                                      "*dtest_faults_scope.txt",
                                      EIO) >= 0);
    D_TEST_EXPECT(d_test_faults_scope(D_TEST_FAULT_THREAD));
    D_TEST_EXPECT(!d_test_faults_scope(D_TEST_FAULT_PROCESS));
    mine = d_io_fault_set(NULL);
    D_TEST_EXPECT(mine != NULL);
    D_TEST_EXPECT(d_io_fault_hook() == NULL);
    (void)d_io_fault_set(mine);
    D_TEST_EXPECT(!d_file_exists(path));
    (void)d_test_faults_close(NULL,
                              NULL);

    // the process's
    D_TEST_REQUIRE(d_test_faults_scope(D_TEST_FAULT_PROCESS));
    D_TEST_REQUIRE(d_test_fault_every(D_IO_OP_STAT,
                                      "*dtest_faults_scope.txt",
                                      EIO) >= 0);
    D_TEST_EXPECT(d_io_fault_set(NULL) == NULL);
    D_TEST_EXPECT(d_io_fault_hook() != NULL);
    D_TEST_EXPECT(!d_file_exists(path));
    (void)d_test_faults_close(NULL,
                              NULL);
    D_TEST_EXPECT(d_io_fault_hook() == NULL);
    D_TEST_EXPECT(d_file_exists(path));

    (void)d_file_remove(path);

    return true;
}
