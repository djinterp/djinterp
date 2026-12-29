/*******************************************************************************
* djinterp [filesys]                                         file_tests_append.c
*
*   III.f  d_file_open, only to append. The system puts each write of such a
* descriptor at the end of its file, in one operation with the move there, on
* Windows as on POSIX. The proof is the file position: the suite takes it back
* to the start with the system's own calls, not the C runtime's, and writes with
* them, and what was written still lands at the end.
*   What else an open's flags ask is as it is for any other open: to make a
* file, to refuse one that is there or one that is not, to empty it. A file
* open to append can be renamed and removed, and a device takes what is written
* to it.
*
*
* requires:  C17
* path:      /tests/djinterp/c/filesys/file_tests_append.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <errno.h>   // errno, EEXIST, ENOENT
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // free
#include <string.h>  // memcmp, strlen
// djinterp
#include "file_tests.h"  // the sections, D_FS_CHECK, d_test_suite_*

#if !D_FILE_BACKEND_IS_STDC

#if D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)
    // djinterp
    #include "../../../../inc/djinterp/c/filesys/file_windows.h"  // <windows.h> lean
    // windows
    #include <io.h>       // _get_osfhandle
    #include <windows.h>  // SetFilePointer, WriteFile
#else
    // posix
    #include <unistd.h>  // lseek, write
#endif  // D_CFG_FILE_HAS_WIN32


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// D_INTERNAL_TESTS_APPEND_NULL
//   constant: the platform's device that takes what is written and keeps none.
#if D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)
    #define D_INTERNAL_TESTS_APPEND_NULL "NUL"
#else
    #define D_INTERNAL_TESTS_APPEND_NULL "/dev/null"
#endif  // D_CFG_FILE_HAS_WIN32

// D_INTERNAL_TESTS_APPEND_NEW
//   constant: the flags of an open that appends and may make the file.
#define D_INTERNAL_TESTS_APPEND_NEW (O_WRONLY | O_APPEND | O_CREAT)

// D_INTERNAL_TESTS_APPEND_MODE
//   constant: the mode of a file made here.
#define D_INTERNAL_TESTS_APPEND_MODE (S_IRUSR | S_IWUSR)

/**
 * @brief Writes a text through a descriptor.
 *
 * @param[in] _fd    the descriptor; one that did not open writes nothing.
 * @param[in] _text  the text; must not be `NULL`.
 * @return whether all of it was written.
 */
static
bool
d_internal_tests_append_put(
    int         _fd,
    const char* _text
)
{
    const size_t length = strlen(_text);

    return ( (_fd >= 0) &&
             (d_file_write_full_fd(_fd,
                                   _text,
                                   length) == (ssize_t)length) );
}

#if D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)

/**
 * @brief Writes a text with the system's own calls, the file position moved to
 *        the start first.
 *
 * @param[in] _fd    the descriptor; one that did not open writes nothing.
 * @param[in] _text  the text; must not be `NULL`.
 * @return whether all of it was written.
 */
static
bool
d_internal_tests_append_raw(
    int         _fd,
    const char* _text
)
{
    const DWORD length  = (DWORD)strlen(_text);
    DWORD       written = 0;

    // no descriptor, no handle to ask for
    if (_fd < 0)
    {
        return false;
    }

    const HANDLE handle = (HANDLE)_get_osfhandle(_fd);

    return ( (SetFilePointer(handle,
                             0,
                             NULL,
                             FILE_BEGIN) == 0)  &&
             (WriteFile(handle,
                        _text,
                        length,
                        &written,
                        NULL))                  &&
             (written == length) );
}

#else

/**
 * @brief Writes a text with the system's own calls, the file position moved to
 *        the start first.
 *
 * @param[in] _fd    the descriptor; one that did not open writes nothing.
 * @param[in] _text  the text; must not be `NULL`.
 * @return whether all of it was written.
 */
static
bool
d_internal_tests_append_raw(
    int         _fd,
    const char* _text
)
{
    const size_t length = strlen(_text);

    return ( (_fd >= 0)              &&
             (lseek(_fd,
                    0,
                    SEEK_SET) == 0)  &&
             (write(_fd,
                    _text,
                    length) == (ssize_t)length) );
}

#endif  // D_CFG_FILE_HAS_WIN32

/**
 * @brief Whether a file holds a text and nothing else.
 *
 * @param[in] _path  the file's path; must not be `NULL`.
 * @param[in] _text  the text; must not be `NULL`.
 * @return whether it does.
 */
static
bool
d_internal_tests_append_holds(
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
 * @brief Closes a descriptor, where one was opened.
 *
 * @param[in] _fd  the descriptor, or -1.
 * @return whether there was one and it closed.
 */
static
bool
d_internal_tests_append_close(
    int _fd
)
{
    return ( (_fd >= 0) &&
             (d_file_close_fd(_fd) == 0) );
}


//==============================================================================
// 1.  TESTS
//==============================================================================

/**
 * @brief Tests where writes land: at the end, whatever the file position, and
 *        whoever else has written.
 *
 * @param[in,out] _suite  the suite.
 */
static
void
d_internal_tests_append_lands(
    struct dj_test_suite* _suite
)
{
    char path[D_FS_TEST_PATH_BUF];

    d_fs_test_path(path,
                   sizeof(path),
                   "append_lands.txt");
    d_test_suite_test(_suite,
                      "the system appends, wherever the file position is");

    const int first = d_file_open(path,
                                  D_INTERNAL_TESTS_APPEND_NEW,
                                  D_INTERNAL_TESTS_APPEND_MODE);

    D_FS_CHECK(_suite,
               first >= 0);
    D_FS_CHECK(_suite,
               d_internal_tests_append_put(first,
                                           "abc"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_raw(first,
                                           "def"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_holds(path,
                                             "abcdef"));

    d_test_suite_test(_suite,
                      "two descriptors on one file write after each other");

    const int second = d_file_open(path,
                                   O_WRONLY | O_APPEND);

    D_FS_CHECK(_suite,
               second >= 0);
    D_FS_CHECK(_suite,
               d_internal_tests_append_put(second,
                                           "1"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_put(first,
                                           "2"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_raw(second,
                                           "3"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_raw(first,
                                           "4"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_holds(path,
                                             "abcdef1234"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_close(second));
    D_FS_CHECK(_suite,
               d_internal_tests_append_close(first));

    d_test_suite_test(_suite,
                      "a whole-file append goes to the end too");
    D_FS_CHECK(_suite,
               d_file_append_all(path,
                                 "5\n",
                                 2) == 0);
    D_FS_CHECK(_suite,
               d_internal_tests_append_holds(path,
                                             "abcdef12345\n"));
    D_FS_CHECK(_suite,
               d_file_remove(path) == 0);
}

/**
 * @brief Tests what an open to append makes, refuses and empties, as any open
 *        does.
 *
 * @param[in,out] _suite  the suite.
 */
static
void
d_internal_tests_append_opens(
    struct dj_test_suite* _suite
)
{
    char path[D_FS_TEST_PATH_BUF];
    int  fd = -1;

    d_fs_test_path(path,
                   sizeof(path),
                   "append_opens.txt");
    d_test_suite_test(_suite,
                      "a file that is not there is made only if asked");
    errno = 0;
    D_FS_CHECK(_suite,
               d_file_open(path,
                           O_WRONLY | O_APPEND) == -1);
    D_FS_CHECK(_suite,
               errno == ENOENT);

    fd = d_file_open(path,
                     D_INTERNAL_TESTS_APPEND_NEW | O_EXCL,
                     D_INTERNAL_TESTS_APPEND_MODE);
    D_FS_CHECK(_suite,
               d_internal_tests_append_put(fd,
                                           "old"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_close(fd));

    d_test_suite_test(_suite,
                      "O_EXCL refuses one that is there");
    errno = 0;
    fd    = d_file_open(path,
                        D_INTERNAL_TESTS_APPEND_NEW | O_EXCL,
                        D_INTERNAL_TESTS_APPEND_MODE);
    D_FS_CHECK(_suite,
               fd == -1);
    D_FS_CHECK(_suite,
               errno == EEXIST);
    D_FS_CHECK(_suite,
               d_internal_tests_append_holds(path,
                                             "old"));

    d_test_suite_test(_suite,
                      "O_TRUNC empties it, then it appends");
    fd = d_file_open(path,
                     O_WRONLY | O_APPEND | O_TRUNC);
    D_FS_CHECK(_suite,
               d_internal_tests_append_put(fd,
                                           "new"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_raw(fd,
                                           "er"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_close(fd));
    D_FS_CHECK(_suite,
               d_internal_tests_append_holds(path,
                                             "newer"));

    d_test_suite_test(_suite,
                      "O_TRUNC with O_CREAT empties it as well");
    fd = d_file_open(path,
                     D_INTERNAL_TESTS_APPEND_NEW | O_TRUNC,
                     D_INTERNAL_TESTS_APPEND_MODE);
    D_FS_CHECK(_suite,
               d_internal_tests_append_put(fd,
                                           "last"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_raw(fd,
                                           "ly"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_close(fd));
    D_FS_CHECK(_suite,
               d_internal_tests_append_holds(path,
                                             "lastly"));
    D_FS_CHECK(_suite,
               d_file_remove(path) == 0);

    d_test_suite_test(_suite,
                      "a directory is refused");
    d_fs_test_path(path,
                   sizeof(path),
                   "append_directory");
    D_FS_CHECK(_suite,
               d_dir_create(path,
                            0700) == 0);
    D_FS_CHECK(_suite,
               d_file_open(path,
                           O_WRONLY | O_APPEND) == -1);
    D_FS_CHECK(_suite,
               d_dir_remove(path) == 0);
}

/**
 * @brief Tests a read-only file: made by an open to append it still takes that
 *        open's writes.
 *
 * @param[in,out] _suite  the suite.
 */
static
void
d_internal_tests_append_read_only(
    struct dj_test_suite* _suite
)
{
    char     path[D_FS_TEST_PATH_BUF];
    uint32_t mode = 0;

    d_fs_test_path(path,
                   sizeof(path),
                   "append_read_only.txt");
    d_test_suite_test(_suite,
                      "a read-only file takes its maker's writes");

    const int fd = d_file_open(path,
                               D_INTERNAL_TESTS_APPEND_NEW | O_EXCL,
                               S_IRUSR);

    D_FS_CHECK(_suite,
               d_internal_tests_append_put(fd,
                                           "once"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_close(fd));
    D_FS_CHECK(_suite,
               d_internal_tests_append_holds(path,
                                             "once"));
    D_FS_CHECK(_suite,
               d_file_mode(path,
                           &mode) == 0);
    D_FS_CHECK(_suite,
               (mode & S_IWUSR) == 0);
    D_FS_CHECK(_suite,
               d_file_chmod(path,
                            D_INTERNAL_TESTS_APPEND_MODE) == 0);
    D_FS_CHECK(_suite,
               d_file_remove(path) == 0);
}

/**
 * @brief Tests what others may do with a file that is open to append: rename it
 *        and remove it.
 *
 * @param[in,out] _suite  the suite.
 */
static
void
d_internal_tests_append_shares(
    struct dj_test_suite* _suite
)
{
    char path[D_FS_TEST_PATH_BUF];
    char moved[D_FS_TEST_PATH_BUF];

    d_fs_test_path(path,
                   sizeof(path),
                   "append_shares.txt");
    d_fs_test_path(moved,
                   sizeof(moved),
                   "append_shares.1.txt");
    d_test_suite_test(_suite,
                      "an open file is renamed, and still appended to");

    const int fd = d_file_open(path,
                               D_INTERNAL_TESTS_APPEND_NEW,
                               D_INTERNAL_TESTS_APPEND_MODE);

    D_FS_CHECK(_suite,
               d_internal_tests_append_put(fd,
                                           "one"));
    D_FS_CHECK(_suite,
               d_file_rename(path,
                             moved,
                             0) == 0);
    D_FS_CHECK(_suite,
               !d_file_exists(path));
    D_FS_CHECK(_suite,
               d_internal_tests_append_put(fd,
                                           "two"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_holds(moved,
                                             "onetwo"));

    d_test_suite_test(_suite,
                      "an open file is removed");
    D_FS_CHECK(_suite,
               d_file_remove(moved) == 0);
    D_FS_CHECK(_suite,
               d_internal_tests_append_close(fd));
    D_FS_CHECK(_suite,
               !d_file_exists(moved));
}

/**
 * @brief Tests a device, which has no end to append at and takes the writes.
 *
 * @param[in,out] _suite  the suite.
 */
static
void
d_internal_tests_append_device(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "a device opened to append takes the writes");

    const int fd = d_file_open(D_INTERNAL_TESTS_APPEND_NULL,
                               D_INTERNAL_TESTS_APPEND_NEW,
                               D_INTERNAL_TESTS_APPEND_MODE);

    D_FS_CHECK(_suite,
               d_internal_tests_append_put(fd,
                                           "gone"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_close(fd));
}

#if D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)

/**
 * @brief Tests Windows' own flags and forms: a text mode, a temporary file, and
 *        a pipe by its name.
 *
 * @param[in,out] _suite  the suite.
 */
static
void
d_internal_tests_append_windows(
    struct dj_test_suite* _suite
)
{
    char path[D_FS_TEST_PATH_BUF];
    int  fd = -1;

    d_fs_test_path(path,
                   sizeof(path),
                   "append_windows.txt");
    d_test_suite_test(_suite,
                      "a text mode translates, and a binary one not");
    fd = d_file_open(path,
                     D_INTERNAL_TESTS_APPEND_NEW | _O_TEXT,
                     D_INTERNAL_TESTS_APPEND_MODE);
    D_FS_CHECK(_suite,
               d_internal_tests_append_put(fd,
                                           "a\n"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_close(fd));
    fd = d_file_open(path,
                     O_WRONLY | O_APPEND | _O_BINARY);
    D_FS_CHECK(_suite,
               d_internal_tests_append_put(fd,
                                           "b\n"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_close(fd));
    D_FS_CHECK(_suite,
               d_internal_tests_append_holds(path,
                                             "a\r\nb\n"));

    d_test_suite_test(_suite,
                      "a temporary one goes when it is closed");
    fd = d_file_open(path,
                     O_WRONLY | O_APPEND | _O_TEMPORARY | _O_SEQUENTIAL);
    D_FS_CHECK(_suite,
               d_internal_tests_append_put(fd,
                                           "c"));
    D_FS_CHECK(_suite,
               d_internal_tests_append_close(fd));
    D_FS_CHECK(_suite,
               !d_file_exists(path));

    d_test_suite_test(_suite,
                      "a pipe that is there is written to");

    const HANDLE pipe = CreateNamedPipeA("\\\\.\\pipe\\djinterp_append_tests",
                                         PIPE_ACCESS_INBOUND,
                                         PIPE_TYPE_BYTE,
                                         1,
                                         16,
                                         16,
                                         0,
                                         NULL);
    char         read[8] = {0};
    DWORD        got     = 0;

    D_FS_CHECK(_suite,
               pipe != INVALID_HANDLE_VALUE);

    // by either of the two forms the name has on this machine: one instance
    // takes one client, so the first has to be the open that writes
    fd = d_file_open("\\\\?\\PIPE\\djinterp_append_tests",
                     O_WRONLY | O_APPEND);
    D_FS_CHECK(_suite,
               d_internal_tests_append_put(fd,
                                           "pipe"));

    const bool arrived = ( (ReadFile(pipe,
                                     read,
                                     4,
                                     &got,
                                     NULL))  &&
                           (got == 4)        &&
                           (memcmp(read,
                                   "pipe",
                                   4) == 0) );

    D_FS_CHECK(_suite,
               arrived);
    D_FS_CHECK(_suite,
               d_internal_tests_append_close(fd));
    (void)CloseHandle(pipe);
}

#endif  // D_CFG_FILE_HAS_WIN32

#endif  // !D_FILE_BACKEND_IS_STDC

/*
d_fs_tests_append
  The block, where the backend has descriptors; none otherwise, and the
descriptors' own section says so.
*/
void
d_fs_tests_append(
    struct dj_test_suite* _suite
)
{
#if D_FILE_BACKEND_IS_STDC
    (void)_suite;
#else
    d_test_suite_block(_suite,
                       "d_file_open, only to append");
    d_internal_tests_append_lands(_suite);
    d_internal_tests_append_opens(_suite);
    d_internal_tests_append_read_only(_suite);
    d_internal_tests_append_shares(_suite);
    d_internal_tests_append_device(_suite);
    #if D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)
        d_internal_tests_append_windows(_suite);
    #endif  // D_CFG_FILE_HAS_WIN32
#endif  // D_FILE_BACKEND_IS_STDC

    return;
}
