/*******************************************************************************
* djinterp [filesys]                                          file_tests_fault.c
*
*   XVI. Fault points (dio's fault hook) - each operation that reaches the
* platform asks the calling thread's hook first. A recorder stands in for a
* test's faults: it keeps what each call asked with, fails the operation it
* is told to, and shortens a read or a write. The cases check that the calls
* ask with their operation and their paths, descriptors and streams; that a
* failure sets errno and hands back the call's failure value, and leaves
* nothing done; that a close still closes; that a short write writes fewer
* bytes; that a call which does its work through other calls asks once, at
* its head; and that dio's own stream calls ask as filesys's do. Where the
* build leaves its fault points out (D_CFG_TEST_FAULTS 0), the hook is never
* set, and that is what is checked.
*
*
* requires:  C17
* path:      /tests/djinterp/c/filesys/file_tests_fault.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.31
*******************************************************************************/

// std
#include <errno.h>   // EACCES, EBADF, EBUSY, EIO, ENOSPC
#include <stdio.h>   // FILE, EOF, rewind, snprintf
#include <stdlib.h>  // free
#include <string.h>  // memcmp, memset, strcmp
// djinterp
#include "../../../../inc/djinterp/c/dio.h"  // the fault hook
#include "file_tests.h"                      // the suite's helpers


// d_internal_tests_fault_recorder
//   struct: a hook's context that keeps what the calls asked, and fails or
// shortens the ones it is told to.
struct d_internal_tests_fault_recorder
{
    int         asks;          // how many calls asked
    int         ops[64];       // each call's operation, while room lasts
    int         last_op;
    char        last_path[D_FS_TEST_PATH_BUF];
    char        last_target[D_FS_TEST_PATH_BUF];
    int         last_fd;
    const void* last_stream;
    size_t      last_size;
    int         fail_op;       // the operation to fail, or -1
    int         fail_error;    // its errno
    size_t      shorten;       // the most bytes a read or write moves
    int         opened;        // what was opened, and with what
    int         opened_fd;
    const void* opened_stream;
    char        opened_path[D_FS_TEST_PATH_BUF];
    int         closed;        // what was closed
    int         closed_fd;
    const void* closed_stream;
};

/*
d_internal_tests_fault_copy
  A path into a fixed buffer, or empty for NULL.
*/
static
void
d_internal_tests_fault_copy(
    char*       _out,
    const char* _path
)
{
    if (!_path)
    {
        _out[0] = '\0';

        return;
    }

    (void)snprintf(_out,
                   D_FS_TEST_PATH_BUF,
                   "%s",
                   _path);

    return;
}

/*
d_internal_tests_fault_ask
  Keeps the call, then fails or shortens it as told.
*/
static
int
d_internal_tests_fault_ask(
    void*                    _context,
    struct dj_io_fault_call* _call
)
{
    struct d_internal_tests_fault_recorder* const rec =
        (struct d_internal_tests_fault_recorder*)_context;

    if (rec->asks < (int)(sizeof(rec->ops) / sizeof(rec->ops[0])))
    {
        rec->ops[rec->asks] = _call->op;
    }

    rec->asks++;
    rec->last_op     = _call->op;
    rec->last_fd     = _call->fd;
    rec->last_stream = _call->stream;
    rec->last_size   = _call->size;
    d_internal_tests_fault_copy(rec->last_path,
                                _call->path);
    d_internal_tests_fault_copy(rec->last_target,
                                _call->target);

    // the operation it fails
    if (_call->op == rec->fail_op)
    {
        return rec->fail_error;
    }

    // a short read or write
    if (_call->size > rec->shorten)
    {
        _call->size = rec->shorten;
    }

    return 0;
}

/*
d_internal_tests_fault_opened
  Keeps what was opened.
*/
static
void
d_internal_tests_fault_opened(
    void*                          _context,
    const struct dj_io_fault_call* _call
)
{
    struct d_internal_tests_fault_recorder* const rec =
        (struct d_internal_tests_fault_recorder*)_context;

    rec->opened++;
    rec->opened_fd     = _call->fd;
    rec->opened_stream = _call->stream;
    d_internal_tests_fault_copy(rec->opened_path,
                                _call->path);

    return;
}

/*
d_internal_tests_fault_closed
  Keeps what was closed.
*/
static
void
d_internal_tests_fault_closed(
    void*                          _context,
    const struct dj_io_fault_call* _call
)
{
    struct d_internal_tests_fault_recorder* const rec =
        (struct d_internal_tests_fault_recorder*)_context;

    rec->closed++;
    rec->closed_fd     = _call->fd;
    rec->closed_stream = _call->stream;

    return;
}

/*
d_internal_tests_fault_reset
  A recorder that has seen nothing, and fails and shortens nothing.
*/
static
void
d_internal_tests_fault_reset(
    struct d_internal_tests_fault_recorder* _rec
)
{
    memset(_rec,
           0,
           sizeof(*_rec));
    _rec->fail_op = -1;
    _rec->shorten = (size_t)-1;

    return;
}

/*
d_internal_tests_fault_hook
  The recorder's hook.
*/
static
struct dj_io_fault_hook
d_internal_tests_fault_hook(
    struct d_internal_tests_fault_recorder* _rec
)
{
    struct dj_io_fault_hook hook;

    hook.ask     = &d_internal_tests_fault_ask;
    hook.opened  = &d_internal_tests_fault_opened;
    hook.closed  = &d_internal_tests_fault_closed;
    hook.context = _rec;

    return hook;
}

/******************************************************************************
 * XVI.a  the hook itself
 *****************************************************************************/

static
void
d_internal_tests_fault_setting(
    struct dj_test_suite* _suite
)
{
    struct d_internal_tests_fault_recorder rec;
    struct dj_io_fault_hook                hook;

    d_internal_tests_fault_reset(&rec);
    hook = d_internal_tests_fault_hook(&rec);

    d_test_suite_test(_suite, "names each operation, and none past them");
    D_FS_CHECK(_suite, strcmp(d_io_op_name(D_IO_OP_OPEN), "open") == 0);
    D_FS_CHECK(_suite, strcmp(d_io_op_name(D_IO_OP_PIPE), "pipe") == 0);
    D_FS_CHECK(_suite, strcmp(d_io_op_name(D_IO_OP_COUNT), "unknown") == 0);
    D_FS_CHECK(_suite, strcmp(d_io_op_name(-1), "unknown") == 0);

#if D_IO_HAS_FAULTS
    d_test_suite_test(_suite, "a thread's hook is set, read and taken away");
    D_FS_CHECK(_suite, d_io_fault_set(&hook) == NULL);
    D_FS_CHECK(_suite, d_io_fault_hook() == &hook);
    D_FS_CHECK(_suite, d_io_fault_set(NULL) == &hook);
    D_FS_CHECK(_suite, d_io_fault_hook() == NULL);

    d_test_suite_test(_suite, "with no hook, a call asks nothing and runs");
    D_FS_CHECK(_suite, d_io_fault_ask(D_IO_OP_OPEN,
                                      "x",
                                      NULL,
                                      -1,
                                      NULL,
                                      NULL) == 0);

    d_test_suite_test(_suite, "a mark is made only while a hook is set");
    D_FS_CHECK(_suite, d_io_fault_enter() == 0);
    D_FS_CHECK(_suite, d_io_fault_depth() == 0);
    (void)d_io_fault_set(&hook);
    {
        const int entered = d_io_fault_enter();

        D_FS_CHECK(_suite, entered == 1);
        D_FS_CHECK(_suite, d_io_fault_depth() == 1);
        d_io_fault_leave(&entered);
    }
    D_FS_CHECK(_suite, d_io_fault_depth() == 0);

    d_test_suite_test(_suite, "a quiet stretch asks nothing, and nests");
    d_io_fault_quiet(1);
    d_io_fault_quiet(1);
    D_FS_CHECK(_suite, d_io_fault_ask(D_IO_OP_OPEN,
                                      "x",
                                      NULL,
                                      -1,
                                      NULL,
                                      NULL) == 0);
    d_io_fault_quiet(0);
    D_FS_CHECK(_suite, rec.asks == 0);
    d_io_fault_quiet(0);
    (void)d_io_fault_ask(D_IO_OP_OPEN,
                         "x",
                         NULL,
                         -1,
                         NULL,
                         NULL);
    D_FS_CHECK(_suite, rec.asks == 1);
    (void)d_io_fault_set(NULL);
#else
    d_test_suite_test(_suite, "built out: no hook is set, and none asks");
    D_FS_CHECK(_suite, d_io_fault_set(&hook) == NULL);
    D_FS_CHECK(_suite, d_io_fault_hook() == NULL);
    D_FS_CHECK(_suite, d_io_fault_ask(D_IO_OP_OPEN,
                                      "x",
                                      NULL,
                                      -1,
                                      NULL,
                                      NULL) == 0);
    D_FS_CHECK(_suite, rec.asks == 0);
#endif  // D_IO_HAS_FAULTS
}

#if D_IO_HAS_FAULTS

/******************************************************************************
 * XVI.b  descriptors
 *****************************************************************************/

static
void
d_internal_tests_fault_descriptors(
    struct dj_test_suite* _suite
)
{
#if !D_FILE_BACKEND_IS_STDC
    struct d_internal_tests_fault_recorder rec;
    struct dj_io_fault_hook                hook;
    char                                   path[D_FS_TEST_PATH_BUF];
    int                                    fd = -1;

    d_internal_tests_fault_reset(&rec);
    hook = d_internal_tests_fault_hook(&rec);
    d_tests_file_path(path, sizeof(path), "fault_desc.txt");
    (void)d_io_fault_set(&hook);

    d_test_suite_test(_suite, "an open asks by its path, and is followed");
    fd = d_file_open(path, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
    D_FS_CHECK(_suite, fd >= 0);
    D_FS_CHECK(_suite, rec.asks == 1);
    D_FS_CHECK(_suite, rec.last_op == D_IO_OP_OPEN);
    D_FS_CHECK(_suite, strcmp(rec.last_path, path) == 0);
    D_FS_CHECK(_suite, rec.opened == 1);
    D_FS_CHECK(_suite, rec.opened_fd == fd);
    D_FS_CHECK(_suite, strcmp(rec.opened_path, path) == 0);

    d_test_suite_test(_suite, "a write asks by its descriptor, with its count");
    D_FS_CHECK(_suite, d_file_write_fd(fd, "hello", 5) == 5);
    D_FS_CHECK(_suite, rec.last_op == D_IO_OP_WRITE);
    D_FS_CHECK(_suite, rec.last_fd == fd);
    D_FS_CHECK(_suite, rec.last_size == 5u);

    d_test_suite_test(_suite, "a short write writes the part allowed");
    rec.shorten = 2u;
    D_FS_CHECK(_suite, d_file_write_fd(fd, "world", 5) == 2);
    rec.shorten = (size_t)-1;

    d_test_suite_test(_suite, "a failed write sets errno, and writes nothing");
    rec.fail_op    = D_IO_OP_WRITE;
    rec.fail_error = ENOSPC;
    errno          = 0;
    D_FS_CHECK(_suite, d_file_write_fd(fd, "more", 4) == -1);
    D_FS_CHECK(_suite, errno == ENOSPC);
    rec.fail_op = -1;

    d_test_suite_test(_suite, "a full write takes its short writes in turn");
    rec.shorten = 1u;
    D_FS_CHECK(_suite, d_file_write_full_fd(fd, "ab", 2) == 2);
    rec.shorten = (size_t)-1;

    d_test_suite_test(_suite, "a failed sync, and a failed truncate");
    rec.fail_op    = D_IO_OP_SYNC;
    rec.fail_error = EIO;
    errno          = 0;
    D_FS_CHECK(_suite, d_file_sync_fd(fd) == -1);
    D_FS_CHECK(_suite, errno == EIO);
    rec.fail_op = D_IO_OP_TRUNCATE;
    errno       = 0;
    D_FS_CHECK(_suite, d_file_truncate_fd64(fd, 0) == -1);
    D_FS_CHECK(_suite, errno == EIO);
    rec.fail_op = -1;

    d_test_suite_test(_suite, "a failed close closes all the same");
    rec.fail_op    = D_IO_OP_CLOSE;
    rec.fail_error = EIO;
    errno          = 0;
    D_FS_CHECK(_suite, d_file_close_fd(fd) == -1);
    D_FS_CHECK(_suite, errno == EIO);
    D_FS_CHECK(_suite, rec.closed == 1);
    D_FS_CHECK(_suite, rec.closed_fd == fd);
    rec.fail_op = -1;
    errno       = 0;
    D_FS_CHECK(_suite, d_file_close_fd(fd) == -1);
    D_FS_CHECK(_suite, errno == EBADF);

    d_test_suite_test(_suite, "the file holds what the calls let through");
    {
        struct dj_stat_t st;

        memset(&st, 0, sizeof(st));
        D_FS_CHECK(_suite, d_file_stat(path, &st) == 0);
        D_FS_CHECK(_suite, st.st_size == 9);
    }

    d_test_suite_test(_suite, "a refused open creates nothing");
    D_FS_CHECK(_suite, d_file_remove(path) == 0);
    rec.fail_op    = D_IO_OP_OPEN;
    rec.fail_error = EACCES;
    errno          = 0;
    D_FS_CHECK(_suite, d_file_open(path,
                                   O_WRONLY | O_CREAT,
                                   S_IRUSR | S_IWUSR) == -1);
    D_FS_CHECK(_suite, errno == EACCES);
    rec.fail_op = -1;
    D_FS_CHECK(_suite, !d_file_exists(path));

    (void)d_io_fault_set(NULL);
#else
    (void)_suite;
#endif  // !D_FILE_BACKEND_IS_STDC
}

/******************************************************************************
 * XVI.c  paths and whole files
 *****************************************************************************/

static
void
d_internal_tests_fault_paths(
    struct dj_test_suite* _suite
)
{
    struct d_internal_tests_fault_recorder rec;
    struct dj_io_fault_hook                hook;
    char                                   path[D_FS_TEST_PATH_BUF];
    char                                   moved[D_FS_TEST_PATH_BUF];
    int                                    asked = 0;

    d_internal_tests_fault_reset(&rec);
    hook = d_internal_tests_fault_hook(&rec);
    d_tests_file_path(path, sizeof(path), "fault_whole.txt");
    d_tests_file_path(moved, sizeof(moved), "fault_moved.txt");
    (void)d_io_fault_set(&hook);

    d_test_suite_test(_suite, "a whole-file write asks once for each operation");
    D_FS_CHECK(_suite, d_file_write_all(path, "abc", 3) == 0);
    asked = 2 + ((D_INTERNAL_FILE_WRITE_SYNC == 1) ? 1 : 0) +
                ((D_INTERNAL_FILE_WRITE_ATOMIC == 1) ? 1 : 0);
    D_FS_CHECK(_suite, rec.asks == asked);
    D_FS_CHECK(_suite, rec.ops[0] == D_IO_OP_OPEN);
    D_FS_CHECK(_suite, rec.ops[1] == D_IO_OP_WRITE);

    d_test_suite_test(_suite, "a refused whole-file write leaves the old file");
    rec.fail_op    = D_IO_OP_WRITE;
    rec.fail_error = ENOSPC;
    errno          = 0;
    D_FS_CHECK(_suite, d_file_write_all(path, "defg", 4) == -1);
    D_FS_CHECK(_suite, errno == ENOSPC);
    rec.fail_op = -1;
    {
        size_t      size = 0;
        void* const data = d_file_read_all(path, &size);

        D_FS_CHECK(_suite, (data != NULL) && (size == 3u));
        D_FS_CHECK(_suite, (data != NULL) && (memcmp(data, "abc", 3) == 0));
        free(data);
    }

    d_test_suite_test(_suite, "a query asks by its path, and fails as absent");
    rec.asks = 0;
    D_FS_CHECK(_suite, d_file_exists(path));
    D_FS_CHECK(_suite, rec.last_op == D_IO_OP_STAT);
    D_FS_CHECK(_suite, strcmp(rec.last_path, path) == 0);
    rec.fail_op    = D_IO_OP_STAT;
    rec.fail_error = EIO;
    D_FS_CHECK(_suite, !d_file_exists(path));
    rec.fail_op = -1;

    d_test_suite_test(_suite, "a rename asks by both its names");
    D_FS_CHECK(_suite, d_file_rename(path, moved, 1) == 0);
    D_FS_CHECK(_suite, rec.last_op == D_IO_OP_RENAME);
    D_FS_CHECK(_suite, strcmp(rec.last_path, path) == 0);
    D_FS_CHECK(_suite, strcmp(rec.last_target, moved) == 0);
    rec.fail_op    = D_IO_OP_RENAME;
    rec.fail_error = EACCES;
    errno          = 0;
    D_FS_CHECK(_suite, d_file_rename(moved, path, 1) == -1);
    D_FS_CHECK(_suite, errno == EACCES);
    D_FS_CHECK(_suite, d_file_exists(moved));
    rec.fail_op = -1;

    d_test_suite_test(_suite, "a removal asks by its path");
    D_FS_CHECK(_suite, d_file_remove(moved) == 0);
    D_FS_CHECK(_suite, rec.last_op == D_IO_OP_REMOVE);
    D_FS_CHECK(_suite, strcmp(rec.last_path, moved) == 0);

    (void)d_io_fault_set(NULL);
}

/******************************************************************************
 * XVI.d  directories
 *****************************************************************************/

static
void
d_internal_tests_fault_directories(
    struct dj_test_suite* _suite
)
{
#if !D_FILE_BACKEND_IS_STDC
    struct d_internal_tests_fault_recorder rec;
    struct dj_io_fault_hook                hook;
    char                                   path[D_FS_TEST_PATH_BUF];
    struct dj_dir_t*                       dir = NULL;

    d_internal_tests_fault_reset(&rec);
    hook = d_internal_tests_fault_hook(&rec);
    d_tests_file_path(path, sizeof(path), "fault_dir");
    (void)d_io_fault_set(&hook);

    d_test_suite_test(_suite, "a directory is made, opened, read, closed, gone");
    D_FS_CHECK(_suite, d_dir_create(path, S_IRWXU) == 0);
    D_FS_CHECK(_suite, rec.last_op == D_IO_OP_MKDIR);
    dir = d_dir_open(path);
    D_FS_CHECK(_suite, dir != NULL);
    D_FS_CHECK(_suite, rec.last_op == D_IO_OP_OPEN);
    D_FS_CHECK(_suite, rec.opened_stream == dir);

    if (dir)
    {
        (void)d_dir_read(dir);
        D_FS_CHECK(_suite, rec.last_op == D_IO_OP_READ);
        D_FS_CHECK(_suite, rec.last_stream == dir);
        D_FS_CHECK(_suite, d_dir_close(dir) == 0);
        D_FS_CHECK(_suite, rec.last_op == D_IO_OP_CLOSE);
        D_FS_CHECK(_suite, rec.closed_stream == dir);
    }

    d_test_suite_test(_suite, "a refused rmdir leaves the directory");
    rec.fail_op    = D_IO_OP_RMDIR;
    rec.fail_error = EBUSY;
    errno          = 0;
    D_FS_CHECK(_suite, d_dir_remove(path) == -1);
    D_FS_CHECK(_suite, errno == EBUSY);
    D_FS_CHECK(_suite, d_dir_exists(path));
    rec.fail_op = -1;
    D_FS_CHECK(_suite, d_dir_remove(path) == 0);

    (void)d_io_fault_set(NULL);
#else
    (void)_suite;
#endif  // !D_FILE_BACKEND_IS_STDC
}

/******************************************************************************
 * XVI.e  streams, filesys's and dio's
 *****************************************************************************/

static
void
d_internal_tests_fault_streams(
    struct dj_test_suite* _suite
)
{
    struct d_internal_tests_fault_recorder rec;
    struct dj_io_fault_hook                hook;
    char                                   path[D_FS_TEST_PATH_BUF];
    char                                   line[16];
    FILE*                                  stream = NULL;

    d_internal_tests_fault_reset(&rec);
    hook = d_internal_tests_fault_hook(&rec);
    d_tests_file_path(path, sizeof(path), "fault_stream.txt");
    (void)d_io_fault_set(&hook);

    d_test_suite_test(_suite, "a stream opens asking by its path, followed");
    stream = d_file_open_stream(path, "w+b");
    D_FS_CHECK(_suite, stream != NULL);
    D_FS_CHECK(_suite, rec.last_op == D_IO_OP_OPEN);
    D_FS_CHECK(_suite, rec.opened_stream == stream);

    if (!stream)
    {
        (void)d_io_fault_set(NULL);

        return;
    }

    d_test_suite_test(_suite, "dio's fputs asks a write of its stream");
    D_FS_CHECK(_suite, d_fputs("abcdef\n", stream) >= 0);
    D_FS_CHECK(_suite, rec.last_op == D_IO_OP_WRITE);
    D_FS_CHECK(_suite, rec.last_stream == stream);
    D_FS_CHECK(_suite, rec.last_size == 7u);

    d_test_suite_test(_suite, "a short fputs writes its part, then is full");
    rec.shorten = 3u;
    errno       = 0;
    D_FS_CHECK(_suite, d_fputs("xyz123\n", stream) == EOF);
    D_FS_CHECK(_suite, errno == ENOSPC);
    rec.shorten = (size_t)-1;

    d_test_suite_test(_suite, "a flush asks a sync of its stream");
    D_FS_CHECK(_suite, d_file_flush_stream(stream) == 0);
    D_FS_CHECK(_suite, rec.last_op == D_IO_OP_SYNC);
    D_FS_CHECK(_suite, rec.last_stream == stream);

    d_test_suite_test(_suite, "dio's fgets asks a read, and reads short");
    rewind(stream);
    rec.shorten = 2u;
    D_FS_CHECK(_suite, d_fgets(line, (int)sizeof(line), stream) == line);
    D_FS_CHECK(_suite, rec.last_op == D_IO_OP_READ);
    D_FS_CHECK(_suite, strcmp(line, "ab") == 0);
    rec.shorten    = (size_t)-1;
    rec.fail_op    = D_IO_OP_READ;
    rec.fail_error = EIO;
    errno          = 0;
    D_FS_CHECK(_suite, d_fgets(line, (int)sizeof(line), stream) == NULL);
    D_FS_CHECK(_suite, errno == EIO);
    rec.fail_op = -1;

    d_test_suite_test(_suite, "a failed stream close closes all the same");
    rec.fail_op    = D_IO_OP_CLOSE;
    rec.fail_error = EIO;
    errno          = 0;
    D_FS_CHECK(_suite, d_file_close_stream(stream) == EOF);
    D_FS_CHECK(_suite, errno == EIO);
    D_FS_CHECK(_suite, rec.closed_stream == stream);
    rec.fail_op = -1;

    d_test_suite_test(_suite, "the file holds what the calls let through");
    {
        size_t      size = 0;
        void* const data = d_file_read_all(path, &size);

        D_FS_CHECK(_suite, (data != NULL) && (size == 10u));
        D_FS_CHECK(_suite, (data != NULL) &&
                           (memcmp(data, "abcdef\nxyz", 10) == 0));
        free(data);
    }

    (void)d_file_remove(path);
    (void)d_io_fault_set(NULL);
}

#endif  // D_IO_HAS_FAULTS

/*
d_tests_file_fault_all
  Runs every fault point test.
*/
bool d_tests_file_fault_all(struct dj_test_suite* _suite)
{
    d_test_suite_block(_suite, "XVI. fault points");

    d_internal_tests_fault_setting(_suite);
#if D_IO_HAS_FAULTS
    d_internal_tests_fault_descriptors(_suite);
    d_internal_tests_fault_paths(_suite);
    d_internal_tests_fault_directories(_suite);
    d_internal_tests_fault_streams(_suite);
#endif  // D_IO_HAS_FAULTS

    return true;
}
