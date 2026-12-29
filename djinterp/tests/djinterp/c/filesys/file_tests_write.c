/*******************************************************************************
* djinterp [filesys]                                          file_tests_write.c
*
*   IV.i  d_file_write_all_with. A call chooses what the build chooses for
* d_file_write_all: whether the file is replaced or rewritten in place, and
* whether the call waits for the device. A replacement shows by the file's
* number and by a link that no longer leads to it; a sync shows only at the
* fault points, which every operation asks first, so there the choices are
* counted. The ISO C backend can do neither, and says so.
*
*
* requires:  C17
* path:      /tests/djinterp/c/filesys/file_tests_write.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <errno.h>   // errno, EINVAL, ENOENT, ENOSYS
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // free
#include <string.h>  // memcmp, strlen, strstr
// djinterp
#include "../../../../inc/djinterp/c/dio.h"  // the fault hook
#include "file_tests.h"  // the sections, D_FS_CHECK, d_test_suite_*


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// dj_internal_tests_write_asks
//   struct: a fault hook's context that counts the operations it is asked
// about, by their number.
struct dj_internal_tests_write_asks
{
    int count[D_IO_OP_COUNT];
};

/**
 * @brief Writes a text whole, by a call's own choices.
 *
 * @param[in] _path  the file's path; must not be `NULL`.
 * @param[in] _text  the text; must not be `NULL`.
 * @param[in] _how   the choices, D_FILE_WRITE_*.
 * @return whether it was written.
 */
static
bool
d_internal_tests_write_put(
    const char* _path,
    const char* _text,
    int         _how
)
{
    return (d_file_write_all_with(_path,
                                  _text,
                                  strlen(_text),
                                  _how) == 0);
}

/**
 * @brief Whether a file holds a text and nothing else.
 *
 * @param[in] _path  the file's path; must not be `NULL`.
 * @param[in] _text  the text; must not be `NULL`.
 * @return whether it does.
 */
static
bool
d_internal_tests_write_holds(
    const char* _path,
    const char* _text
)
{
    size_t      size   = 0;
    void* const data   = d_file_read_all(_path,
                                         &size);
    const bool  result = ( (data != NULL)           &&
                           (size == strlen(_text))  &&
                           (memcmp(data,
                                   _text,
                                   size) == 0) );

    free(data);

    return result;
}

/**
 * @brief Tests what no choice changes: the bytes, and what is refused.
 *
 * @param[in,out] _suite  the suite.
 */
static
void
d_internal_tests_write_any(
    struct dj_test_suite* _suite
)
{
    const int hows[] =
    {
        0,
        D_FILE_WRITE_IN_PLACE,
        D_FILE_WRITE_NO_SYNC,
        D_FILE_WRITE_IN_PLACE | D_FILE_WRITE_NO_SYNC
    };

    char path[D_FS_TEST_PATH_BUF];

    d_fs_test_path(path,
                   sizeof(path),
                   "write_any.txt");
    d_test_suite_test(_suite,
                      "every backend writes the bytes, new file or old");

    // the first makes the file, and each shorter text empties it first
    for (size_t at = 0; at < (sizeof(hows) / sizeof(hows[0])); ++at)
    {
        const char* const text = &"every byte\nof it\n"[at];

        D_FS_CHECK(_suite,
                   d_internal_tests_write_put(path,
                                              text,
                                              hows[at]));
        D_FS_CHECK(_suite,
                   d_internal_tests_write_holds(path,
                                                text));
    }

    D_FS_CHECK(_suite,
               d_file_write_all_with(path,
                                     NULL,
                                     0,
                                     0) == 0);
    D_FS_CHECK(_suite,
               d_internal_tests_write_holds(path,
                                            ""));

    d_test_suite_test(_suite,
                      "choices against each other, or unknown, write nothing");

    const int refused[] =
    {
        D_FILE_WRITE_ATOMIC | D_FILE_WRITE_IN_PLACE,
        D_FILE_WRITE_SYNC | D_FILE_WRITE_NO_SYNC,
        0x10,
        -1
    };

    // each leaves the file as it is
    for (size_t at = 0; at < (sizeof(refused) / sizeof(refused[0])); ++at)
    {
        errno = 0;
        D_FS_CHECK(_suite,
                   !d_internal_tests_write_put(path,
                                               "no",
                                               refused[at]));
        D_FS_CHECK(_suite,
                   errno == EINVAL);
    }

    D_FS_CHECK(_suite,
               d_internal_tests_write_holds(path,
                                            ""));

#if D_FILE_VALIDATE_IS_ACTIVE
    d_test_suite_test(_suite,
                      "no path, or no bytes with a size, is EINVAL");
    errno = 0;
    D_FS_CHECK(_suite,
               !d_internal_tests_write_put(NULL,
                                           "no",
                                           0));
    D_FS_CHECK(_suite,
               errno == EINVAL);
    errno = 0;
    D_FS_CHECK(_suite,
               d_file_write_all_with(path,
                                     NULL,
                                     1,
                                     0) == -1);
    D_FS_CHECK(_suite,
               errno == EINVAL);
#endif  // D_FILE_VALIDATE_IS_ACTIVE

    D_FS_CHECK(_suite,
               d_file_remove(path) == 0);
}

#if D_FILE_BACKEND_IS_STDC

/**
 * @brief Tests the two choices ISO C cannot make: refused, nothing written.
 *
 * @param[in,out] _suite  the suite.
 */
static
void
d_internal_tests_write_refused(
    struct dj_test_suite* _suite
)
{
    char path[D_FS_TEST_PATH_BUF];

    d_fs_test_path(path,
                   sizeof(path),
                   "write_refused.txt");
    d_test_suite_test(_suite,
                      "ISO C can neither replace a file nor sync one");
    errno = 0;
    D_FS_CHECK(_suite,
               !d_internal_tests_write_put(path,
                                           "no",
                                           D_FILE_WRITE_ATOMIC));
    D_FS_CHECK(_suite,
               errno == ENOSYS);
    errno = 0;
    D_FS_CHECK(_suite,
               !d_internal_tests_write_put(path,
                                           "no",
                                           D_FILE_WRITE_SYNC));
    D_FS_CHECK(_suite,
               errno == ENOSYS);
    D_FS_CHECK(_suite,
               !d_file_exists(path));
}

#else

/**
 * @brief How many entries of the scratch directory have a text in their name.
 *
 * @param[in] _text  the text; must not be `NULL`.
 * @return how many, or -1 where the directory cannot be read.
 */
static
int
d_internal_tests_write_named(
    const char* _text
)
{
    struct dj_dir_t* const dir   = d_dir_open(d_fs_test_root());
    int                    count = 0;

    if (!dir)
    {
        return -1;
    }

    // each entry's name, until there is none
    for (const char* name = d_dir_read_name(dir,
                                            NULL);
         name != NULL;
         name = d_dir_read_name(dir,
                                NULL))
    {
        count += (strstr(name,
                         _text) != NULL) ? 1 : 0;
    }

    (void)d_dir_close(dir);

    return count;
}

/**
 * @brief Tests a replacement: the new bytes, no temporary left behind, and the
 *        old file untouched where it cannot be made.
 *
 * @param[in,out] _suite  the suite.
 */
static
void
d_internal_tests_write_replaces(
    struct dj_test_suite* _suite
)
{
    char path[D_FS_TEST_PATH_BUF];

    d_fs_test_path(path,
                   sizeof(path),
                   "write_replaces.txt");
    d_test_suite_test(_suite,
                      "a replaced file holds the new bytes, and only them");
    D_FS_CHECK(_suite,
               d_internal_tests_write_put(path,
                                          "a first text",
                                          D_FILE_WRITE_ATOMIC));
    D_FS_CHECK(_suite,
               d_internal_tests_write_holds(path,
                                            "a first text"));
    D_FS_CHECK(_suite,
               d_internal_tests_write_put(path,
                                          "a second",
                                          D_FILE_WRITE_ATOMIC |
                                              D_FILE_WRITE_SYNC));
    D_FS_CHECK(_suite,
               d_internal_tests_write_holds(path,
                                            "a second"));
    D_FS_CHECK(_suite,
               d_internal_tests_write_named("write_replaces") == 1);
    D_FS_CHECK(_suite,
               d_file_remove(path) == 0);

    d_test_suite_test(_suite,
                      "with no directory to make it in, nothing is made");
    d_fs_test_path(path,
                   sizeof(path),
                   "write_absent/file.txt");
    errno = 0;
    D_FS_CHECK(_suite,
               !d_internal_tests_write_put(path,
                                           "no",
                                           D_FILE_WRITE_ATOMIC));
    D_FS_CHECK(_suite,
               errno == ENOENT);
}

#if !D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)

/**
 * @brief A file's number on its device.
 *
 * @param[in] _path  the file's path; must not be `NULL`.
 * @return the number, or 0 where the file cannot be examined.
 */
static
unsigned long long
d_internal_tests_write_number(
    const char* _path
)
{
    struct stat st = {0};

    return (stat(_path,
                 &st) == 0) ? (unsigned long long)st.st_ino : 0u;
}

/**
 * @brief Tests that a call's choice decides whether the file is another one
 *        after it, whatever the build chose.
 *
 * @param[in,out] _suite  the suite.
 */
static
void
d_internal_tests_write_identity(
    struct dj_test_suite* _suite
)
{
    char path[D_FS_TEST_PATH_BUF];

    d_fs_test_path(path,
                   sizeof(path),
                   "write_identity.txt");
    d_test_suite_test(_suite,
                      "in place it stays the same file; replaced it does not");
    D_FS_CHECK(_suite,
               d_internal_tests_write_put(path,
                                          "one",
                                          D_FILE_WRITE_IN_PLACE));

    // held open, so that its number is not given to the replacement
    const int                held   = d_file_open(path,
                                                  O_RDONLY);
    const unsigned long long before = d_internal_tests_write_number(path);

    D_FS_CHECK(_suite,
               d_file_chmod(path,
                            S_IRUSR | S_IWUSR | S_IRGRP) == 0);
    D_FS_CHECK(_suite,
               d_internal_tests_write_put(path,
                                          "two",
                                          D_FILE_WRITE_IN_PLACE));
    D_FS_CHECK(_suite,
               d_internal_tests_write_number(path) == before);
    D_FS_CHECK(_suite,
               d_internal_tests_write_put(path,
                                          "three",
                                          D_FILE_WRITE_ATOMIC));
    D_FS_CHECK(_suite,
               d_internal_tests_write_number(path) != before);

    d_test_suite_test(_suite,
                      "a reader of the old file still reads it, whole");

    char old[8] = {0};

    D_FS_CHECK(_suite,
               d_file_read_full_fd(held,
                                   old,
                                   sizeof(old)) == 3);
    D_FS_CHECK(_suite,
               memcmp(old,
                      "two",
                      3) == 0);
    D_FS_CHECK(_suite,
               d_file_close_fd(held) == 0);

    d_test_suite_test(_suite,
                      "a replacement keeps the old file's permission bits");

    uint32_t mode = 0;

    D_FS_CHECK(_suite,
               d_file_mode(path,
                           &mode) == 0);
    D_FS_CHECK(_suite,
               (mode & 0777u) == (uint32_t)(S_IRUSR | S_IWUSR | S_IRGRP));
    D_FS_CHECK(_suite,
               d_file_remove(path) == 0);
}

#endif  // !D_CFG_FILE_HAS_WIN32

#if D_IO_HAS_FAULTS

/**
 * @brief The counting hook: every operation goes on, and is counted.
 *
 * @param[in,out] _context  a struct dj_internal_tests_write_asks.
 * @param[in]     _call     the operation.
 * @return 0, always.
 */
static
int
d_internal_tests_write_ask(
    void*                    _context,
    struct dj_io_fault_call* _call
)
{
    struct dj_internal_tests_write_asks* const asks =
        (struct dj_internal_tests_write_asks*)_context;

    asks->count[_call->op]++;

    return 0;
}

/**
 * @brief Tests which operations each choice makes, the sync above all, which
 *        nothing else shows.
 *
 * @param[in,out] _suite  the suite.
 */
static
void
d_internal_tests_write_operations(
    struct dj_test_suite* _suite
)
{
    // each choice, and whether it syncs and replaces
    const int rows[][3] =
    {
        { D_FILE_WRITE_IN_PLACE | D_FILE_WRITE_NO_SYNC, 0, 0 },
        { D_FILE_WRITE_IN_PLACE | D_FILE_WRITE_SYNC,    1, 0 },
        { D_FILE_WRITE_ATOMIC | D_FILE_WRITE_NO_SYNC,   0, 1 },
        { D_FILE_WRITE_ATOMIC | D_FILE_WRITE_SYNC,      1, 1 },
        { D_FILE_WRITE_SYNC,
          1,
          D_FILE_WRITE_IS_ATOMIC },
        { D_FILE_WRITE_ATOMIC,
          D_FILE_WRITE_IS_DURABLE,
          1 },
        { 0,
          D_FILE_WRITE_IS_DURABLE,
          D_FILE_WRITE_IS_ATOMIC }
    };

    char path[D_FS_TEST_PATH_BUF];

    d_fs_test_path(path,
                   sizeof(path),
                   "write_operations.txt");
    d_test_suite_test(_suite,
                      "each choice syncs and replaces as it says");

    for (size_t at = 0; at < (sizeof(rows) / sizeof(rows[0])); ++at)
    {
        struct dj_internal_tests_write_asks asks = {0};
        struct dj_io_fault_hook             hook = {0};

        hook.ask     = &d_internal_tests_write_ask;
        hook.context = &asks;
        (void)d_io_fault_set(&hook);

        const bool written = d_internal_tests_write_put(path,
                                                        "text",
                                                        rows[at][0]);

        (void)d_io_fault_set(NULL);
        D_FS_CHECK(_suite,
                   written);
        D_FS_CHECK(_suite,
                   asks.count[D_IO_OP_OPEN] == 1);
        D_FS_CHECK(_suite,
                   asks.count[D_IO_OP_WRITE] == 1);
        D_FS_CHECK(_suite,
                   asks.count[D_IO_OP_SYNC] == rows[at][1]);
        D_FS_CHECK(_suite,
                   asks.count[D_IO_OP_RENAME] == rows[at][2]);
    }

    D_FS_CHECK(_suite,
               d_file_remove(path) == 0);
}

#endif  // D_IO_HAS_FAULTS

#endif  // D_FILE_BACKEND_IS_STDC


//==============================================================================
// 1.  THE BLOCK
//==============================================================================

/*
d_fs_tests_write
  What every backend does, then what this one can or cannot.
*/
void
d_fs_tests_write(
    struct dj_test_suite* _suite
)
{
    d_test_suite_block(_suite,
                       "d_file_write_all_with");
    d_internal_tests_write_any(_suite);

#if D_FILE_BACKEND_IS_STDC
    d_internal_tests_write_refused(_suite);
#else
    d_internal_tests_write_replaces(_suite);
    #if !D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)
        d_internal_tests_write_identity(_suite);
    #endif  // !D_CFG_FILE_HAS_WIN32
    #if D_IO_HAS_FAULTS
        d_internal_tests_write_operations(_suite);
    #endif  // D_IO_HAS_FAULTS
#endif  // D_FILE_BACKEND_IS_STDC

    return;
}
