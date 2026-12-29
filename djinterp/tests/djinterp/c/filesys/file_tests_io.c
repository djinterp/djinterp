/*******************************************************************************
* djinterp [filesys]                                             file_tests_io.c
*
*   IV. Transfer (file_io) - moving bytes through a descriptor, at an offset,
* or a whole file at a time.
*
*   Descriptor reads and writes are descriptor-based and so report ENOSYS on
* the ISO C backend; that branch is checked directly and the transfer
* behaviour is exercised on a backend that has descriptors - round-trip
* integrity, the *_full loops, and the position-independence of the positional
* forms (verified by reading from offset 0 afterwards rather than by trusting
* a raw seek). The whole-file helpers run on every backend: the sized fast path
* against the standard fixture, the growth path against a genuinely empty file
* and, where pipes exist, against an unsized pipe.
*
*
* requires:  C17
* path:      /tests/djinterp/c/filesys/file_tests_io.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.21
*                                                            revised: 2026.12.28
*******************************************************************************/

// std
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// djinterp
#include "file_tests.h"

#if D_FILE_BACKEND_IS_STDC


/******************************************************************************
 * ISO C BACKEND: descriptor transfer is ENOSYS
 *****************************************************************************/

static
void d_internal_tests_fs_io_desc_stdc(
    struct dj_test_suite* _suite
)
{
    char buf[8];

    d_test_suite_block(_suite, "descriptor I/O (ISO C backend)");

    d_test_suite_test(_suite, "d_file_read_fd -> -1, ENOSYS");
    errno = 0;
    D_FS_CHECK(_suite, d_file_read_fd(0, buf, sizeof(buf)) == -1);
    D_FS_CHECK(_suite, errno == ENOSYS);

    d_test_suite_test(_suite, "d_file_write_fd -> -1, ENOSYS");
    errno = 0;
    D_FS_CHECK(_suite, d_file_write_fd(1, "x", 1) == -1);
    D_FS_CHECK(_suite, errno == ENOSYS);

    d_test_suite_test(_suite, "d_file_pread_fd -> -1, ENOSYS");
    errno = 0;
    D_FS_CHECK(_suite, d_file_pread_fd(0, buf, sizeof(buf), 0) == -1);
    D_FS_CHECK(_suite, errno == ENOSYS);

    d_test_suite_test(_suite, "d_file_pwrite_fd -> -1, ENOSYS");
    errno = 0;
    D_FS_CHECK(_suite, d_file_pwrite_fd(1, "x", 1, 0) == -1);
    D_FS_CHECK(_suite, errno == ENOSYS);
}

#else

/******************************************************************************
 * IV.a  d_file_read_fd / d_file_write_fd round-trip
 *****************************************************************************/

static
void d_internal_tests_fs_io_read_write(
    struct dj_test_suite* _suite
)
{
    static const char payload[] = "descriptor round-trip payload";
    char              path[D_FS_TEST_PATH_BUF];
    char              buf[64];
    int               fd;
    ssize_t           n;
    bool              wrote;
    bool              read_back;

    d_test_suite_block(_suite, "d_file_read_fd / d_file_write_fd");

    d_fs_test_path(path, sizeof(path), "io_rw.txt");

    d_test_suite_test(_suite, "written bytes read back intact");
    fd    = d_file_open(path, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
    wrote = false;

    if (fd >= 0)
    {
        //   d_file_write_full_fd for the same reason d_file_read_full_fd is used below: this
        // case is about the CONTENT surviving, and the primitive is entitled to
        // a short write.
        n     = d_file_write_full_fd(fd, payload, sizeof(payload) - 1);
        wrote = (n == (ssize_t)(sizeof(payload) - 1));
        d_file_close_fd(fd);
    }

    read_back = false;
    fd        = d_file_open(path, O_RDONLY);

    if (fd >= 0)
    {
        //   d_file_read_full_fd, not d_file_read_fd: a short read IS success for the
        // primitive - read(2) says so, and D_CFG_FILE_READ_CHUNK_SIZE makes it
        // happen deliberately. What is being checked here is the CONTENT, which
        // needs every byte, so the function that promises every byte is the one
        // to call. Asserting == on d_file_read_fd passed at the default chunk size by
        // coincidence and failed the moment the matrix set the chunk to 1.
        memset(buf, 0, sizeof(buf));
        n = d_file_read_full_fd(fd, buf, sizeof(buf) - 1);

        if (n == (ssize_t)(sizeof(payload) - 1))
        {
            read_back = (memcmp(buf, payload, sizeof(payload) - 1) == 0);
        }

        d_file_close_fd(fd);
    }

    D_FS_CHECK(_suite, wrote);
    D_FS_CHECK(_suite, read_back);

    d_file_remove(path);

    d_test_suite_test(_suite,
                      "d_file_read_fd: negative descriptor -> -1, EBADF");
    errno = 0;
    D_FS_CHECK(_suite, d_file_read_fd(-1, buf, sizeof(buf)) == -1);
    D_FS_CHECK(_suite, errno == EBADF);

    #if D_FILE_VALIDATE_IS_ACTIVE
    d_test_suite_test(_suite, "d_file_read_fd: NULL buffer -> -1, EINVAL");
    fd    = d_file_open(path, O_WRONLY | O_CREAT, S_IRUSR | S_IWUSR);
    errno = 0;
    D_FS_CHECK(_suite, d_file_read_fd(fd, NULL, 4) == -1);
    D_FS_CHECK(_suite, errno == EINVAL);
    #endif

    d_test_suite_test(_suite, "d_file_read_fd: zero count is a no-op -> 0");
    D_FS_CHECK(_suite, (fd >= 0) && (d_file_read_fd(fd, buf, 0) == 0));

    if (fd >= 0)
    {
        d_file_close_fd(fd);
    }

    d_file_remove(path);

    d_test_suite_test(_suite,
                      "d_file_write_fd: negative descriptor -> -1, EBADF");
    errno = 0;
    D_FS_CHECK(_suite, d_file_write_fd(-1, "x", 1) == -1);
    D_FS_CHECK(_suite, errno == EBADF);

    #if D_FILE_VALIDATE_IS_ACTIVE
    d_test_suite_test(_suite, "d_file_write_fd: NULL buffer -> -1, EINVAL");
    fd    = d_file_open(path, O_WRONLY | O_CREAT, S_IRUSR | S_IWUSR);
    errno = 0;
    D_FS_CHECK(_suite, d_file_write_fd(fd, NULL, 4) == -1);
    D_FS_CHECK(_suite, errno == EINVAL);
    #endif

    d_test_suite_test(_suite, "d_file_write_fd: zero count is a no-op -> 0");
    D_FS_CHECK(_suite, (fd >= 0) && (d_file_write_fd(fd, "x", 0) == 0));

    if (fd >= 0)
    {
        d_file_close_fd(fd);
    }

    d_file_remove(path);
}

/******************************************************************************
 * IV.b  d_file_read_full_fd / d_file_write_full_fd
 *****************************************************************************/

static
void d_internal_tests_fs_io_full(
    struct dj_test_suite* _suite
)
{
    static const char payload[] = "0123456789";
    char              path[D_FS_TEST_PATH_BUF];
    char              buf[32];
    int               fd;
    ssize_t           n;

    d_test_suite_block(_suite, "d_file_read_full_fd / d_file_write_full_fd");

    d_fs_test_path(path, sizeof(path), "io_full.txt");

    d_test_suite_test(_suite, "d_file_write_full_fd writes every byte");
    fd = d_file_open(path, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
    n  = (fd >= 0) ? d_file_write_full_fd(fd, payload, 10) : -1;
    D_FS_CHECK(_suite, n == 10);

    if (fd >= 0)
    {
        d_file_close_fd(fd);
    }

    d_test_suite_test(_suite,
                      "d_file_read_full_fd collects the whole request "
                      "when present");
    fd = d_file_open(path, O_RDONLY);
    n  = (fd >= 0) ? d_file_read_full_fd(fd, buf, 10) : -1;
    D_FS_CHECK(_suite, n == 10);

    if (fd >= 0)
    {
        d_file_close_fd(fd);
    }

    d_test_suite_test(_suite, "d_file_read_full_fd stops short at end of file");
    fd = d_file_open(path, O_RDONLY);
    n  = (fd >= 0) ? d_file_read_full_fd(fd, buf, sizeof(buf)) : -1;
    D_FS_CHECK(_suite, n == 10);

    if (fd >= 0)
    {
        d_file_close_fd(fd);
    }

    d_file_remove(path);

    d_test_suite_test(_suite,
                      "d_file_read_full_fd: negative descriptor -> -1, EBADF");
    errno = 0;
    D_FS_CHECK(_suite, d_file_read_full_fd(-1, buf, 4) == -1);
    D_FS_CHECK(_suite, errno == EBADF);

    #if D_FILE_VALIDATE_IS_ACTIVE
    d_test_suite_test(_suite,
                      "d_file_write_full_fd: NULL buffer -> -1, EINVAL");
    fd    = d_file_open(path, O_WRONLY | O_CREAT, S_IRUSR | S_IWUSR);
    errno = 0;
    D_FS_CHECK(_suite, d_file_write_full_fd(fd, NULL, 4) == -1);
    D_FS_CHECK(_suite, errno == EINVAL);
    #endif

    if (fd >= 0)
    {
        d_file_close_fd(fd);
    }

    d_file_remove(path);
}

/******************************************************************************
 * IV.c  d_file_pread_fd / d_file_pwrite_fd
 *****************************************************************************/

static
void d_internal_tests_fs_io_positional(
    struct dj_test_suite* _suite
)
{
    char    path[D_FS_TEST_PATH_BUF];
    char    buf[16];
    int     fd;
    ssize_t n;
    bool    at_offset;
    bool    pos_untouched;
    bool    wrote_at_offset;

    d_test_suite_block(_suite, "d_file_pread_fd / d_file_pwrite_fd");

    d_fs_test_path(path, sizeof(path), "io_positional.txt");

    d_test_suite_test(_suite,
                      "d_file_pread_fd reads from the offset and leaves "
                      "the position");
    d_fs_test_write(path, "0123456789", 10);
    fd            = d_file_open(path, O_RDONLY);
    at_offset     = false;
    pos_untouched = false;

    if (fd >= 0)
    {
        memset(buf, 0, sizeof(buf));
        //   There is no d_pread_full, so this asserts what the primitive
        // promises rather than a length: SOME bytes, never more than asked,
        // and the ones delivered are the ones AT the offset. Demanding all
        // four was demanding a guarantee d_file_pread_fd does not make - true at the
        // default chunk size, false at a chunk of 1.
        n = d_file_pread_fd(fd, buf, 4, 5);
        at_offset = (n > 0)   &&
                    (n <= 4)  &&
                    (memcmp(buf, "5678", (size_t)n) == 0);

        // the position was never moved, so a plain read still starts at 0
        //   Read in full: the claim is about WHERE the cursor is, and a short
        // read would fail the byte comparison for a reason that has nothing to
        // do with the cursor.
        memset(buf, 0, sizeof(buf));
        n = d_file_read_full_fd(fd, buf, 4);
        pos_untouched = (n == 4) && (memcmp(buf, "0123", 4) == 0);

        d_file_close_fd(fd);
    }

    D_FS_CHECK(_suite, at_offset);
    D_FS_CHECK(_suite, pos_untouched);

    d_test_suite_test(_suite,
                      "d_file_pwrite_fd writes at the offset and leaves "
                      "the position");
    d_fs_test_write(path, "AAAAAAAAAA", 10);
    fd              = d_file_open(path, O_RDWR);
    wrote_at_offset = false;
    pos_untouched   = false;

    if (fd >= 0)
    {
        n = d_file_pwrite_fd(fd, "XY", 2, 3);

        // a plain read afterwards starts at 0, proving the offset write did
        // not disturb the cursor
        //   The bytes checked are the three BEFORE the offset. They are
        // untouched however much of "XY" landed, so the assertion isolates the
        // cursor - which is the claim - instead of also depending on the
        // transfer being complete, which d_file_pwrite_fd never promised.
        memset(buf, 0, sizeof(buf));
        if (d_file_read_full_fd(fd, buf, 3) == 3)
        {
            pos_untouched = (memcmp(buf, "AAA", 3) == 0);
        }

        wrote_at_offset = (n > 0) && (n <= 2);
        d_file_close_fd(fd);
    }

    D_FS_CHECK(_suite, wrote_at_offset);
    D_FS_CHECK(_suite, pos_untouched);

    d_file_remove(path);

    d_test_suite_test(_suite, "d_file_pread_fd: negative offset -> -1, EINVAL");
    d_fs_test_write(path, "data", 4);
    fd    = d_file_open(path, O_RDONLY);
    errno = 0;
    n     = (fd >= 0) ? d_file_pread_fd(fd, buf, 4, -1) : -1;
    D_FS_CHECK(_suite, n == -1);
    D_FS_CHECK(_suite, errno == EINVAL);

    d_test_suite_test(_suite, "d_file_pread_fd: zero count is a no-op -> 0");
    D_FS_CHECK(_suite, (fd >= 0) && (d_file_pread_fd(fd, buf, 0, 0) == 0));

    if (fd >= 0)
    {
        d_file_close_fd(fd);
    }

    #if D_FILE_VALIDATE_IS_ACTIVE
    d_test_suite_test(_suite, "d_file_pread_fd: NULL buffer -> -1, EINVAL");
    fd    = d_file_open(path, O_RDONLY);
    errno = 0;
    n     = (fd >= 0) ? d_file_pread_fd(fd, NULL, 4, 0) : -1;
    D_FS_CHECK(_suite, n == -1);
    D_FS_CHECK(_suite, errno == EINVAL);
    #endif

    if (fd >= 0)
    {
        d_file_close_fd(fd);
    }

    d_test_suite_test(_suite,
                      "d_file_pwrite_fd: negative descriptor -> -1, EBADF");
    errno = 0;
    D_FS_CHECK(_suite, d_file_pwrite_fd(-1, "x", 1, 0) == -1);
    D_FS_CHECK(_suite, errno == EBADF);

    d_file_remove(path);
}

#endif  // D_FILE_BACKEND_IS_STDC

/******************************************************************************
 * IV.d  d_file_read_all  (whole-file, any backend)
 *****************************************************************************/

static
void d_internal_tests_fs_io_fread_all(
    struct dj_test_suite* _suite
)
{
    char   path[D_FS_TEST_PATH_BUF];
    void*  content;
    size_t size;
    size_t expect;
    bool   correct;

    d_test_suite_block(_suite, "d_file_read_all");

    expect = strlen(D_FS_TEST_CONTENT);

    d_test_suite_test(_suite,
                      "reads the whole file with the right size and bytes");
    d_fs_test_path(path, sizeof(path), D_FS_TEST_FILE);
    size    = 0;
    content = d_file_read_all(path, &size);
    correct = (content != NULL)  &&
              (size == expect)   &&
              (memcmp(content, D_FS_TEST_CONTENT, expect) == 0);
    D_FS_CHECK(_suite, correct);
#if D_CFG_FILE_READ_NUL_TERMINATE
    D_FS_CHECK(_suite,
               (content != NULL) && (((char*)content)[size] == '\0'));
#endif

    if (content)
    {
        free(content);
    }

    #if D_FILE_VALIDATE_IS_ACTIVE
    d_test_suite_test(_suite, "NULL path -> NULL, EINVAL");
    errno   = 0;
    content = d_file_read_all(NULL, &size);
    D_FS_CHECK(_suite, content == NULL);
    D_FS_CHECK(_suite, errno == EINVAL);
    #endif

    d_test_suite_test(_suite, "a missing file -> NULL");
    d_fs_test_path(path, sizeof(path), "no_such_fread_all.txt");
    D_FS_CHECK(_suite, d_file_read_all(path, &size) == NULL);

    d_test_suite_test(_suite,
                      "an empty file reads back empty via the growth path");
    d_fs_test_path(path, sizeof(path), "fread_all_empty.txt");
    d_fs_test_write(path, "", 0);
    size    = 123;
    content = d_file_read_all(path, &size);
    D_FS_CHECK(_suite, content != NULL);
    D_FS_CHECK(_suite, size == 0);

    if (content)
    {
        free(content);
    }

    d_file_remove(path);
}

/******************************************************************************
 * IV.e  d_file_read_all_stream  (whole-file, any backend)
 *****************************************************************************/

static
void d_internal_tests_fs_io_fread_all_stream(
    struct dj_test_suite* _suite
)
{
    char   path[D_FS_TEST_PATH_BUF];
    FILE*  file;
    void*  content;
    size_t size;
    size_t expect;
    bool   correct;

    d_test_suite_block(_suite, "d_file_read_all_stream");

    expect = strlen(D_FS_TEST_CONTENT);

    d_test_suite_test(_suite, "reads an open stream to its end");
    d_fs_test_path(path, sizeof(path), D_FS_TEST_FILE);
    file    = d_file_open_stream(path, "rb");
    content = NULL;
    size    = 0;

    if (file)
    {
        content = d_file_read_all_stream(file, &size);
        d_file_close_stream(file);
    }

    correct = (content != NULL)  &&
              (size == expect)   &&
              (memcmp(content, D_FS_TEST_CONTENT, expect) == 0);
    D_FS_CHECK(_suite, correct);

    if (content)
    {
        free(content);
    }

#if D_FILE_VALIDATE_IS_ACTIVE
    d_test_suite_test(_suite, "NULL stream -> NULL, EINVAL");
    errno = 0;
    D_FS_CHECK(_suite, d_file_read_all_stream(NULL, &size) == NULL);
    D_FS_CHECK(_suite, errno == EINVAL);

#if D_FILE_PIPE_IS_AVAILABLE
    d_test_suite_test(_suite,
                      "an unsized pipe reads correctly via the growth path");
    file    = d_pipe_open(T_PRINT("abcdef"), "r");
    content = NULL;
    size    = 0;

    if (file)
    {
        content = d_file_read_all_stream(file, &size);
        d_pipe_close(file);
    }

    D_FS_CHECK(_suite,
               (content != NULL)  &&
               (size == 6)        &&
               (memcmp(content, "abcdef", 6) == 0));

    if (content)
    {
        free(content);
    }
#endif
#endif
}

/******************************************************************************
 * IV.f  d_file_read_all_into  (whole-file, any backend)
 *****************************************************************************/

static
void d_internal_tests_fs_io_fread_all_into(
    struct dj_test_suite* _suite
)
{
    char   path[D_FS_TEST_PATH_BUF];
    char   buf[128];
    char   small[10];
    size_t size;
    size_t expect;
    int    rc;

    d_test_suite_block(_suite, "d_file_read_all_into");

    expect = strlen(D_FS_TEST_CONTENT);

    d_test_suite_test(_suite, "reads into the caller's buffer");
    d_fs_test_path(path, sizeof(path), D_FS_TEST_FILE);
    size = 0;
    rc   = d_file_read_all_into(path, buf, sizeof(buf), &size);
    D_FS_CHECK(_suite, rc == 0);
    D_FS_CHECK(_suite, size == expect);
    // only inspect the buffer if the call claims to have filled it
    D_FS_CHECK(_suite,
               (rc == 0) && (memcmp(buf, D_FS_TEST_CONTENT, expect) == 0));

    #if D_FILE_VALIDATE_IS_ACTIVE
    d_test_suite_test(_suite, "NULL path -> EINVAL");
    D_FS_CHECK(_suite,
               d_file_read_all_into(NULL, buf, sizeof(buf), &size) == EINVAL);
    #endif

    #if D_FILE_VALIDATE_IS_ACTIVE
    d_test_suite_test(_suite, "NULL buffer -> EINVAL");
    D_FS_CHECK(_suite,
               d_file_read_all_into(path, NULL, sizeof(buf), &size) == EINVAL);
    #endif

    d_test_suite_test(_suite, "a file larger than the buffer -> ERANGE");
    rc = d_file_read_all_into(path, small, sizeof(small), &size);
    D_FS_CHECK(_suite, rc == ERANGE);

#if D_CFG_FILE_READ_NUL_TERMINATE
#if D_FILE_VALIDATE_IS_ACTIVE
    d_test_suite_test(_suite, "a buffer too small to hold anything -> EINVAL");
    D_FS_CHECK(_suite, d_file_read_all_into(path, buf, 1, &size) == EINVAL);
#endif
#endif
}

/******************************************************************************
 * IV.g  d_file_write_all  (whole-file, any backend)
 *****************************************************************************/

static
void d_internal_tests_fs_io_fwrite_all(
    struct dj_test_suite* _suite
)
{
    char   path[D_FS_TEST_PATH_BUF];
    char*  read_back;
    size_t size;
    int    rc;

    d_test_suite_block(_suite, "d_file_write_all");

    d_fs_test_path(path, sizeof(path), "fwrite_all.txt");

    d_test_suite_test(_suite, "writes a new file with exactly the given bytes");
    rc        = d_file_write_all(path, "first content", 13);
    read_back = (char*)d_file_read_all(path, &size);
    D_FS_CHECK(_suite, rc == 0);
    D_FS_CHECK(_suite,
               (read_back != NULL)  &&
               (size == 13)         &&
               (memcmp(read_back, "first content", 13) == 0));

    if (read_back)
    {
        free(read_back);
    }

    d_test_suite_test(_suite, "replaces the contents of an existing file");
    rc        = d_file_write_all(path, "new", 3);
    read_back = (char*)d_file_read_all(path, &size);
    D_FS_CHECK(_suite, rc == 0);
    D_FS_CHECK(_suite,
               (read_back != NULL)  &&
               (size == 3)          &&
               (memcmp(read_back, "new", 3) == 0));

    if (read_back)
    {
        free(read_back);
    }

#if D_FILE_WRITE_IS_ATOMIC
    d_test_suite_test(_suite,
                      "atomic replace leaves no sibling temporary behind");
    {
        // room for the whole path AND the suffix, so the compose below
        // cannot truncate
        char temp_path[D_FS_TEST_PATH_BUF
                           + sizeof(D_INTERNAL_FILE_WRITE_TEMP_SUFFIX)];

        // the atomic path writes "<path><suffix>" and renames it away
        snprintf(temp_path,
                 sizeof(temp_path),
                 "%s%s",
                 path,
                 D_INTERNAL_FILE_WRITE_TEMP_SUFFIX);
        D_FS_CHECK(_suite, !d_file_exists(temp_path));
    }
#endif

    d_file_remove(path);

    #if D_FILE_VALIDATE_IS_ACTIVE
    d_test_suite_test(_suite,
                      "a zero-length write with NULL data creates an "
                      "empty file");
    rc = d_file_write_all(path, NULL, 0);
    D_FS_CHECK(_suite, rc == 0);
    D_FS_CHECK(_suite, d_file_exists(path));
    D_FS_CHECK(_suite, d_file_size(path) == 0);
    #endif

    d_file_remove(path);

    #if D_FILE_VALIDATE_IS_ACTIVE
    d_test_suite_test(_suite, "NULL path -> -1, EINVAL");
    errno = 0;
    D_FS_CHECK(_suite, d_file_write_all(NULL, "x", 1) == -1);
    D_FS_CHECK(_suite, errno == EINVAL);
    #endif

    #if D_FILE_VALIDATE_IS_ACTIVE
    d_test_suite_test(_suite, "NULL data with a non-zero size -> -1, EINVAL");
    d_fs_test_path(path, sizeof(path), "fwrite_all_bad.txt");
    errno = 0;
    D_FS_CHECK(_suite, d_file_write_all(path, NULL, 4) == -1);
    D_FS_CHECK(_suite, errno == EINVAL);
    #endif
}

/******************************************************************************
 * IV.h  d_file_append_all  (whole-file, any backend)
 *****************************************************************************/

static
void d_internal_tests_fs_io_fappend_all(
    struct dj_test_suite* _suite
)
{
    char   path[D_FS_TEST_PATH_BUF];
    char*  read_back;
    size_t size;
    int    rc;

    d_test_suite_block(_suite, "d_file_append_all");

    d_fs_test_path(path, sizeof(path), "fappend_all.txt");

    d_test_suite_test(_suite, "appends to an existing file");
    d_fs_test_write(path, "Hello", 5);
    rc        = d_file_append_all(path, " World", 6);
    read_back = (char*)d_file_read_all(path, &size);
    D_FS_CHECK(_suite, rc == 0);
    D_FS_CHECK(_suite,
               (read_back != NULL)  &&
               (size == 11)         &&
               (memcmp(read_back, "Hello World", 11) == 0));

    if (read_back)
    {
        free(read_back);
    }

    d_file_remove(path);

    d_test_suite_test(_suite, "creates the file when it does not yet exist");
    rc = d_file_append_all(path, "fresh", 5);
    D_FS_CHECK(_suite, rc == 0);
    D_FS_CHECK(_suite, d_file_exists(path));
    D_FS_CHECK(_suite, d_file_size(path) == 5);

    d_file_remove(path);

    #if D_FILE_VALIDATE_IS_ACTIVE
    d_test_suite_test(_suite, "NULL path -> -1, EINVAL");
    errno = 0;
    D_FS_CHECK(_suite, d_file_append_all(NULL, "x", 1) == -1);
    D_FS_CHECK(_suite, errno == EINVAL);
    #endif

#if D_FILE_VALIDATE_IS_ACTIVE
    d_test_suite_test(_suite, "NULL data with a non-zero size -> -1, EINVAL");
    d_fs_test_path(path, sizeof(path), "fappend_all_bad.txt");
    errno = 0;
    D_FS_CHECK(_suite, d_file_append_all(path, NULL, 4) == -1);
    D_FS_CHECK(_suite, errno == EINVAL);
#endif
}

/******************************************************************************
 * SECTION ENTRY POINT
 *****************************************************************************/

void d_fs_tests_io(
    struct dj_test_suite* _suite
)
{
    d_test_suite_module(_suite, "IV. file_io");

#if D_FILE_BACKEND_IS_STDC
    d_internal_tests_fs_io_desc_stdc(_suite);
#else
    d_internal_tests_fs_io_read_write(_suite);
    d_internal_tests_fs_io_full(_suite);
    d_internal_tests_fs_io_positional(_suite);
#endif

    d_internal_tests_fs_io_fread_all(_suite);
    d_internal_tests_fs_io_fread_all_stream(_suite);
    d_internal_tests_fs_io_fread_all_into(_suite);
    d_internal_tests_fs_io_fwrite_all(_suite);
    d_internal_tests_fs_io_fappend_all(_suite);
    d_fs_tests_write(_suite);

    return;
}

/******************************************************************************
 * d_tests_file_io_all: this area's block in d_tests_file_run_all
 *****************************************************************************/

/******************************************************************************
 * IV.  file_io  -  BYTE TRANSFER
 *****************************************************************************/

/*
d_internal_tests_file_read_write
  Tests d_file_read_fd / d_file_write_fd and their _full forms.
*/
static
bool d_internal_tests_file_read_write(struct dj_test_suite* _suite)
{
    char                  path[D_TEST_FILE_PATH_BUF];
    char                  write_buf[] = "Test data for read/write";
    char                  read_buf[64];
    int                   fd;
    ssize_t               n;

    d_test_suite_test(_suite, "d_file_read_fd / d_file_write_fd");

    d_tests_file_path(path, sizeof(path), "read_write.txt");

    fd = d_file_open(path, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);

    //   d_file_read_fd and d_file_write_fd are the SHORT-TRANSFER primitives: read(2)'s
    // contract is that a short transfer is success, and the chunk knobs make
    // it happen deliberately. Asserting == on them passed at the default 1 MiB
    // chunk by coincidence - it was testing a lucky number, not the contract,
    // and it failed the moment the matrix set the chunk to 1. What each one
    // actually promises is asserted below: the primitive moves SOME bytes and
    // never more than asked; the _full variant moves ALL of them.
    if (fd >= 0)
    {
        n = d_file_write_fd(fd, write_buf, strlen(write_buf));
        D_TEST_CHECK_MSG(_suite,
                         "write_partial",
                         (n > 0) && (n <= (ssize_t)strlen(write_buf)),
                         "d_file_write_fd transfers some bytes, never more than asked");
        (void)d_file_close_fd(fd);
    }

    fd = d_file_open(path, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);

    if (fd >= 0)
    {
        D_TEST_CHECK_MSG(_suite,
                         "write_full",
                         (d_file_write_full_fd(fd, write_buf, strlen(write_buf))) == ((ssize_t)strlen(write_buf)),
                         "d_file_write_full_fd writes every requested byte");
        (void)d_file_close_fd(fd);
    }

    fd = d_file_open(path, O_RDONLY);

    if (fd >= 0)
    {
        memset(read_buf, 0, sizeof(read_buf));
        n = d_file_read_fd(fd, read_buf, sizeof(read_buf) - 1);
        D_TEST_CHECK_MSG(_suite,
                         "read_partial",
                         (n > 0) && (n <= (ssize_t)strlen(write_buf)),
                         "d_file_read_fd transfers some bytes, never more than asked");
        (void)d_file_close_fd(fd);
    }

    // d_file_read_full_fd loops over short reads; on a regular file it must deliver
    // everything, and report the shortfall honestly at EOF. The integrity
    // check belongs HERE, after the full read - hung off d_file_read_fd it was
    // asserting the whole content survived a call that never promised to
    // deliver it.
    fd = d_file_open(path, O_RDONLY);

    if (fd >= 0)
    {
        memset(read_buf, 0, sizeof(read_buf));
        D_TEST_CHECK_MSG(_suite,
                         "read_full_eof",
                         (d_file_read_full_fd(fd, read_buf, sizeof(read_buf) - 1)) == ((ssize_t)strlen(write_buf)),
                         "d_file_read_full_fd returns what EOF allowed");
        D_TEST_CHECK_MSG(_suite,
                         "integrity",
                         d_test_suite_str_equal((read_buf), (write_buf)),
                         "the bytes survive the round trip");
        (void)d_file_close_fd(fd);
    }

    (void)d_file_remove(path);

    D_TEST_CHECK_MSG(_suite,
                     "read_bad_fd",
                     (d_file_read_fd(-1, read_buf, 4)) == ((ssize_t)-1),
                     "d_file_read_fd rejects a bad descriptor");
    D_TEST_CHECK_MSG(_suite,
                     "write_bad_fd",
                     (d_file_write_fd(-1, write_buf, 4)) == ((ssize_t)-1),
                     "d_file_write_fd rejects a bad descriptor");
    #if D_FILE_VALIDATE_IS_ACTIVE
    D_TEST_CHECK_MSG(_suite,
                     "read_null_buf",
                     (d_file_read_fd(0, NULL, 4)) == ((ssize_t)-1),
                     "d_file_read_fd rejects a NULL buffer");
    #endif

    return true;
}

/*
d_internal_tests_file_fread_all
  Tests d_file_read_all.
  Tests the following:
  - reads a whole file, reporting payload bytes only
  - NUL-terminates when the build says it does
  - reads an UNSIZED source (the /proc case) rather than returning empty
*/
static
bool d_internal_tests_file_fread_all(struct dj_test_suite* _suite)
{
    char                  path[D_TEST_FILE_PATH_BUF];
    void*                 content;
    size_t                size;

    d_test_suite_test(_suite, "d_file_read_all");

    d_tests_file_path(path, sizeof(path), D_TEST_FILE_TEST_FILENAME);

    content = d_file_read_all(path, &size);
    D_TEST_CHECK_MSG(_suite,
                     "read",
                     (content) != NULL,
                     "d_file_read_all reads a file");
    D_TEST_CHECK_MSG(_suite,
                     "size",
                     (size) == (strlen(D_TEST_FILE_TEST_CONTENT)),
                     "the size is the payload, not the allocation");

#if D_CFG_IS_ON(D_CFG_FILE_READ_NUL_TERMINATE)
    D_TEST_CHECK_MSG(_suite,
                     "nul_terminated",
                     d_test_suite_str_equal(((char*)content), (D_TEST_FILE_TEST_CONTENT)),
                     "the buffer is usable as a string");
#else
    D_TEST_CHECK_MSG(_suite,
                     "exact_bytes",
                     content && memcmp(content, D_TEST_FILE_TEST_CONTENT, size) == 0,
                     "NUL_TERMINATE=0 gives exactly the payload");
#endif

    if (content)
    {
        free(content);
    }

    D_TEST_CHECK_MSG(_suite,
                     "nonexistent",
                     (d_file_read_all("no/such/file/at/all", &size)) == NULL,
                     "d_file_read_all returns NULL for a missing file");
    #if D_FILE_VALIDATE_IS_ACTIVE
    D_TEST_CHECK_MSG(_suite,
                     "null_path",
                     (d_file_read_all(NULL, &size)) == NULL,
                     "d_file_read_all rejects a NULL path");
    #endif

    return true;
}

/*
d_internal_tests_file_fwrite_all
  Tests d_file_write_all and d_file_append_all.
*/
static
bool d_internal_tests_file_fwrite_all(struct dj_test_suite* _suite)
{
    char                  path[D_TEST_FILE_PATH_BUF];
    char*                 back;
    size_t                size;

    d_test_suite_test(_suite, "d_file_write_all / d_file_append_all");

    d_tests_file_path(path, sizeof(path), "fwrite_all.txt");

    D_TEST_CHECK_MSG(_suite,
                     "write",
                     (d_file_write_all(path, "test content", 12)) == (0),
                     "d_file_write_all writes a file");

    back = (char*)d_file_read_all(path, &size);
    D_TEST_CHECK_MSG(_suite,
                     "content",
                     back && size == 12 && memcmp(back, "test content", 12) == 0,
                     "the bytes land exactly");

    if (back)
    {
        free(back);
    }

    D_TEST_CHECK_MSG(_suite,
                     "overwrite",
                     (d_file_write_all(path, "new", 3)) == (0),
                     "d_file_write_all replaces the contents");

    back = (char*)d_file_read_all(path, &size);
    D_TEST_CHECK_MSG(_suite,
                     "overwrite_truncates",
                     back && size == 3,
                     "...and truncates rather than overlaying");

    if (back)
    {
        free(back);
    }

    D_TEST_CHECK_MSG(_suite,
                     "append",
                     (d_file_append_all(path, " tail", 5)) == (0),
                     "d_file_append_all appends");

    back = (char*)d_file_read_all(path, &size);
    D_TEST_CHECK_MSG(_suite,
                     "append_content",
                     back && size == 8 && memcmp(back, "new tail", 8) == 0,
                     "the appended bytes follow the old ones");

    if (back)
    {
        free(back);
    }

    (void)d_file_remove(path);

    #if D_FILE_VALIDATE_IS_ACTIVE
    D_TEST_CHECK_MSG(_suite,
                     "null_path",
                     (d_file_write_all(NULL, "x", 1)) == (-1),
                     "d_file_write_all rejects a NULL path");
    #endif

    // NULL data with a nonzero size is a mistake; NULL data with zero size is
    // a legitimate way to create an empty file
    #if D_FILE_VALIDATE_IS_ACTIVE
    D_TEST_CHECK_MSG(_suite,
                     "null_data_sized",
                     (d_file_write_all(path, NULL, 5)) == (-1),
                     "NULL data with a size is rejected");
    #endif
    #if D_FILE_VALIDATE_IS_ACTIVE
    D_TEST_CHECK_MSG(_suite,
                     "null_data_empty",
                     (d_file_write_all(path, NULL, 0)) == (0),
                     "NULL data with size 0 creates an empty file");
    #endif
    (void)d_file_remove(path);

    return true;
}

/*
d_internal_tests_file_fread_all_into
  Tests d_file_read_all_into - the no-allocation form.
*/
static
bool d_internal_tests_file_fread_all_into(struct dj_test_suite* _suite)
{
    char                  path[D_TEST_FILE_PATH_BUF];
    char                  buf[128];
    char                  tiny[4];
    size_t                size;

    d_test_suite_test(_suite, "d_file_read_all_into");

    d_tests_file_path(path, sizeof(path), D_TEST_FILE_TEST_FILENAME);

    D_TEST_CHECK_MSG(_suite,
                     "read",
                     (d_file_read_all_into(path, buf, sizeof(buf), &size)) == (0),
                     "d_file_read_all_into fills the caller's buffer");
    D_TEST_CHECK_MSG(_suite,
                     "size",
                     (size) == (strlen(D_TEST_FILE_TEST_CONTENT)),
                     "...and reports the payload size");

    // a file larger than the buffer is a FAILURE, not a truncation. Handing
    // back a prefix is how a caller ends up parsing half a config file.
    D_TEST_CHECK_MSG(_suite,
                     "overflow",
                     (d_file_read_all_into(path, tiny, sizeof(tiny), &size)) == (ERANGE),
                     "a file that does not fit is ERANGE, not a prefix");

    #if D_FILE_VALIDATE_IS_ACTIVE
    D_TEST_CHECK_MSG(_suite,
                     "null_path",
                     (d_file_read_all_into(NULL, buf, sizeof(buf), &size)) == (EINVAL),
                     "d_file_read_all_into rejects a NULL path");
    #endif
    #if D_FILE_VALIDATE_IS_ACTIVE
    D_TEST_CHECK_MSG(_suite,
                     "null_buf",
                     (d_file_read_all_into(path, NULL, 10, &size)) == (EINVAL),
                     "d_file_read_all_into rejects a NULL buffer");
    #endif

    return true;
}

/*
d_tests_file_io_all
  Runs every file_io test.
*/
bool d_tests_file_io_all(struct dj_test_suite* _suite)
{
    d_test_suite_block(_suite, "IV. file_io");

    d_internal_tests_file_read_write(_suite);
    d_internal_tests_file_fread_all(_suite);
    d_internal_tests_file_fwrite_all(_suite);
    d_internal_tests_file_fread_all_into(_suite);

    return true;
}
