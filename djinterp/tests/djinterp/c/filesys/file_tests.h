/*******************************************************************************
* djinterp [filesys]                                                file_tests.h
*
*   Unit tests for the djinterp fs subframework (c/filesys/file_*), written in
* DTest's C face (modules/test/c/test_suite.h). The C modules are exercised
* here; the C++ facade (dfile.hpp and friends) is out of scope.
*
* AUTHORING MODEL
* ---------------
*   These tests use DTest's imperative surface: each section translation unit
* defines one `void d_fs_tests_<section>(struct dj_test_suite*)` that opens a
* module, then a block per public function, then a test per behaviour, making
* expression-capturing checks (D_FS_CHECK) against the open test.  The runner
* (config tree) creates one suite, splices every section into it, and reports it
* once.  The runner enumerates the section builders by name, as the authoring
* guide's runner does.
*
* ENVIRONMENT
* -----------
*   d_fs_test_setup builds an isolated, ABSOLUTE-pathed scratch directory and
* one standard fixture file before any section runs; the absolute path keeps the
* suite correct even across a d_dir_set_current test.  d_fs_test_teardown
* removes the tree afterwards.  Fixtures a test needs to exist are created with
* d_fs_test_write, which uses raw stdio rather than the code under test, so a
* broken d_file_write_all cannot mask a failure elsewhere.
*
*
* requires:  C17
* path:      /tests/djinterp/c/filesys/file_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.21
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_FILE_TESTS_H_
#define DJINTERP_FILE_TESTS_H_ 1

// std
#include <stdbool.h>
#include <stddef.h>
// djinterp
// the fs umbrella: a test harness is exactly the case the umbrella exists for
//   Spelled from the include root, so a single -Iinc suffices. Written as
// bare "file.h" this also needed a -I pointing into inc/djinterp/c/fs, which
// no other TU in the project wants.
#include "../../../../inc/djinterp/c/filesys/dfile.h"
// DTest's C face: the suite, its builders and D_TEST_CHECK. This is the C ABI
// the suite was first written against as dtest_*, under the C guide's names.
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"

// T_PRINT, T_SINK, T_COPY_TO, T_FALSE, T_MISSING_STATUS_OK
//   the shell commands the pipe tests run, in the shell d_pipe_open uses:
// /bin/sh on POSIX, cmd.exe on Windows, whose more stands in for cat (and
// may end the text with a line break) and which reports a missing command as
// 1
#if defined(_WIN32)
    #define T_PRINT(_text)               "<nul set /p =" _text
    #define T_SINK                       "more > nul"
    #define T_COPY_TO(_file)             "more > " _file
    #define T_FALSE                      "exit 1"
    #define T_MISSING_STATUS_OK(_status) ((_status) != 0)
#else
    #define T_PRINT(_text)               "printf " _text
    #define T_SINK                       "cat > /dev/null"
    #define T_COPY_TO(_file)             "cat > " _file
    #define T_FALSE                      "false"
    #define T_MISSING_STATUS_OK(_status) ((_status) == 127)
#endif

#if defined(__cplusplus)
extern "C"
{
#endif

/******************************************************************************
 * TEST CONFIGURATION
 *****************************************************************************/

// D_FS_TEST_DIR
//   constant: base name of the scratch directory. Resolved to an absolute
// path at setup so the suite survives a d_dir_set_current test that leaves the working
// directory elsewhere.
#define D_FS_TEST_DIR       "djinterp_fs_test_tmp"

// D_FS_TEST_FILE
//   constant: name of the standard fixture file created by setup.
#define D_FS_TEST_FILE      "sample.txt"

// D_FS_TEST_CONTENT
//   constant: exact bytes of the standard fixture file. No embedded NUL, so a
// NUL-terminating read can be compared with strcmp as well as memcmp.
#define D_FS_TEST_CONTENT   "Hello, djinterp fs!\nSecond line.\n"

// D_FS_TEST_PATH_BUF
//   constant: buffer size for constructed test paths.
#define D_FS_TEST_PATH_BUF  512

/******************************************************************************
 * ASSERTION MACRO
 *****************************************************************************/

// D_FS_CHECK
//   macro: record a boolean condition against the open test, carrying the
// source text of the condition plus its file and line so the report can name
// exactly what failed. A test passes iff every check made against it held.
// Every case opens its test first with d_test_suite_test.
#define D_FS_CHECK(_suite, _expr) D_TEST_CHECK(_suite, _expr)

/******************************************************************************
 * TEST ENVIRONMENT HELPERS
 *****************************************************************************/

// d_fs_test_setup
//   function: create the scratch directory (absolute) and the standard
// fixture file. Call once, before any section runs.
// returns true on success, false otherwise.
bool d_fs_test_setup(void);

// d_fs_test_teardown
//   function: remove every file in the scratch directory and the directory
// itself. Call once, after the suite has run.
// returns true on success, false otherwise.
bool d_fs_test_teardown(void);

// d_fs_test_root
//   function: the absolute path of the scratch directory, valid between setup
// and teardown.
// returns a pointer to internal storage; never NULL after a successful setup.
const char* d_fs_test_root(void);

// d_fs_test_path
//   function: join _name onto the scratch directory into _buf.
// returns _buf on success, or NULL on failure.
char* d_fs_test_path(
    char*       _buf,
    size_t      _bufsize,
    const char* _name
);

// d_fs_test_write
//   function: create or replace the file at _path with exactly _size bytes of
// _data, using raw stdio rather than the code under test. This is how a test
// stages a fixture without depending on d_file_write_all.
// returns true on success, false otherwise.
bool d_fs_test_write(
    const char* _path,
    const void* _data,
    size_t      _size
);

/******************************************************************************
 * SECTION BUILDERS  (one per like-group module; each populates one module)
 *****************************************************************************/

// I.    Foundation      - notifications, backend/level naming (file_common)
void d_fs_tests_common(
    struct dj_test_suite* _suite
);

// II.   Streams         - fopen / fopen_s / freopen / freopen_s / fdopen /
//                          fclose (file_open)
void d_fs_tests_open(
    struct dj_test_suite* _suite
);

// III.  Descriptors     - open / fileno / dup / dup2 / close (file_desc)
void d_fs_tests_desc(
    struct dj_test_suite* _suite
);

// III.f Appending       - open, only to append (file_desc); a block of III.
void d_fs_tests_append(
    struct dj_test_suite* _suite
);

// IV.   Transfer        - read / read_full / pread / write / write_full /
//                          pwrite / fread_all* / fwrite_all / fappend_all
//                          (file_io)
void d_fs_tests_io(
    struct dj_test_suite* _suite
);

// IV.i  Whole writes    - write_all_with (file_io); a block of IV.
void d_fs_tests_write(
    struct dj_test_suite* _suite
);

// V.    Position        - fseeko / ftello / rewind / ftruncate /
//                          ftruncate_stream (file_seek)
void d_fs_tests_seek(
    struct dj_test_suite* _suite
);

// VI.   Durability      - fsync / fsync_stream / fflush (file_sync)
void d_fs_tests_sync(
    struct dj_test_suite* _suite
);

// VII.  Locking         - flock / flock_stream (file_lock)
void d_fs_tests_lock(
    struct dj_test_suite* _suite
);

// VIII. Metadata        - stat / lstat / fstat / access / chmod / file_size /
//                          file_size_stream / exists / is_file / is_dir
//                          (file_stat)
void d_fs_tests_stat(
    struct dj_test_suite* _suite
);

// IX.   Paths           - dirname / basename / get_extension / path_stem /
//                          path_join / path_is_absolute / path_root_length /
//                          path_normalize (file_path)
void d_fs_tests_path(
    struct dj_test_suite* _suite
);

// X.    Directories     - mkdir / mkdir_p / rmdir / opendir / readdir /
//                          rewinddir / closedir / getcwd / chdir / realpath
//                          (file_dir)
void d_fs_tests_dir(
    struct dj_test_suite* _suite
);

// XI.   Operations      - remove / unlink / rename / copy_file (file_ops)
void d_fs_tests_ops(
    struct dj_test_suite* _suite
);

// XII.  Temporaries     - tmpfile / tmpfile_s / mkstemp / tmpnam_s / tempdir
//                          (file_temp)
void d_fs_tests_temp(
    struct dj_test_suite* _suite
);

// XIII. Links           - symlink / readlink / is_symlink (file_link).
//   Always declared; the definition is compiled out when the platform has no
// symbolic links, and the runner splices it in only when they are available.
void d_fs_tests_link(
    struct dj_test_suite* _suite
);

// XIV.  Pipes           - popen / pclose (file_pipe). As links above.
void d_fs_tests_pipe(
    struct dj_test_suite* _suite
);

// XV.   Capacity        - space (file_space)
void d_fs_tests_space(
    struct dj_test_suite* _suite
);

#if defined(__cplusplus)
}  // extern "C"
#endif

#endif  // DJINTERP_FILE_TESTS_H_

/******************************************************************************
 * THE BLOCKS BUILT BY d_tests_file_run_all
 *   Each area's second block, which the runner adds after the sections
 * above; their own scratch directory (D_TEST_FILE_TEMP_DIR) and helpers.
 *****************************************************************************/
                                                              // dj_test_object

/******************************************************************************
 * TEST CONFIGURATION
 *****************************************************************************/

// D_TEST_FILE_TEMP_DIR
//   constant: base directory for the suite's scratch files.
#define D_TEST_FILE_TEMP_DIR       "file_test_tmp"

// D_TEST_FILE_TEST_FILENAME
//   constant: the standard fixture file.
#define D_TEST_FILE_TEST_FILENAME  "test_file.txt"

// D_TEST_FILE_TEST_CONTENT
//   constant: the fixture's contents. Written in binary mode, so its length
// is its byte count on every platform - a text-mode write would make this
// 37 bytes on Windows and 35 everywhere else, and every size assertion in the
// suite would need a platform branch.
#define D_TEST_FILE_TEST_CONTENT   "Hello, World!\nThis is a test file.\n"

// D_TEST_FILE_PATH_BUF
//   constant: buffer size for path construction in tests.
#define D_TEST_FILE_PATH_BUF       512

// D_TEST_FILE_MAX_ASSERTS
//   constant: the largest number of assertions any one group may hold.
//   Groups build into a local array of this size and report the count they
// actually filled, rather than declaring a count up front and hoping it
// matches. See d_tests_file_group.
#define D_TEST_FILE_MAX_ASSERTS    24

// D_TEST_FILE_HOST_SEP
//   constant: the separator the RUNNING system accepts, which is not the same
// question as D_CFG_FILE_PATH_SYNTAX. That knob says which grammar the lexical
// module reads and writes; this says what the kernel under the test will open.
// They agree on a native build and disagree on a cross-grammar one, and the
// harness needs the second.
#if D_CFG_IS_ON(D_CFG_FILE_HAS_WIN32)
#   define D_TEST_FILE_HOST_SEP    '\\'
#else
#   define D_TEST_FILE_HOST_SEP    '/'
#endif

// D_TEST_FILE_EMIT_SEP
//   constant: the separator file_path EMITS, as a string, for building the
// expected results of lexical assertions.
//   Three separators are in play and they are not the same question:
//     - what file_path ACCEPTS as input   - both, under the Windows grammar
//     - what file_path EMITS              - this
//     - what the running kernel opens     - D_TEST_FILE_HOST_SEP
//   D_FILE_PATH_UNDERSTANDS_WINDOWS is the module's own published answer, and
// its comment already says the suite uses it to decide which syntax to assert.
// It did not: every expected string was written with a literal '/', so the
// whole lexical group failed the first time the cross grammar was built.
#if D_FILE_PATH_UNDERSTANDS_WINDOWS
#   define D_TEST_FILE_EMIT_SEP    "\\"
#else
#   define D_TEST_FILE_EMIT_SEP    "/"
#endif

/******************************************************************************
 * TEST UTILITIES
 *****************************************************************************/

// d_tests_file_setup
//   function: creates the scratch directory and the fixture file.
// returns true on success.
bool d_tests_file_setup(void);

// d_tests_file_teardown
//   function: removes the scratch directory and everything in it.
// returns true on success.
bool d_tests_file_teardown(void);

// d_tests_file_path
//   function: builds a path inside the scratch directory.
// writes to _buf and returns it, or NULL on failure.
char* d_tests_file_path(
    char*       _buf,
    size_t      _bufsize,
    const char* _filename
);

char* d_tests_file_child(
    char*       _buf,
    size_t      _bufsize,
    const char* _parent,
    const char* _name
);

/******************************************************************************
 * PER-MODULE SUITES  (one per c/filesys module, same order as dfile.h)
 *****************************************************************************/

// I.    file_common  - notifications, backend introspection
bool d_tests_file_common_all(struct dj_test_suite* _suite);

// II.   file_open
bool d_tests_file_open_all(struct dj_test_suite* _suite);

// III.  file_desc
bool d_tests_file_desc_all(struct dj_test_suite* _suite);

// IV.   file_io
bool d_tests_file_io_all(struct dj_test_suite* _suite);

// V.    file_seek
bool d_tests_file_seek_all(struct dj_test_suite* _suite);

// VI.   file_sync
bool d_tests_file_sync_all(struct dj_test_suite* _suite);

// VII.  file_lock
bool d_tests_file_lock_all(struct dj_test_suite* _suite);

// VIII. file_stat
bool d_tests_file_stat_all(struct dj_test_suite* _suite);

// IX.   file_path
bool d_tests_file_path_all(struct dj_test_suite* _suite);

// X.    file_dir
bool d_tests_file_dir_all(struct dj_test_suite* _suite);

// XI.   file_ops
bool d_tests_file_ops_all(struct dj_test_suite* _suite);

// XII.  file_temp
bool d_tests_file_temp_all(struct dj_test_suite* _suite);

// XIII. file_link
//   Compiled only where the platform has symbolic links. The suite omits the
// whole group otherwise rather than reporting an empty pass.
#if D_FILE_LINK_IS_AVAILABLE
bool d_tests_file_link_all(struct dj_test_suite* _suite);

#endif

// XIV.  file_pipe
#if D_FILE_PIPE_IS_AVAILABLE
bool d_tests_file_pipe_all(struct dj_test_suite* _suite);

#endif

// XV.   file_space
#if D_FILE_SPACE_IS_AVAILABLE
bool d_tests_file_space_all(struct dj_test_suite* _suite);

#endif

// XVI.  fault points (dio's fault hook, which every module's calls ask)
bool d_tests_file_fault_all(struct dj_test_suite* _suite);

// master runner
bool d_tests_file_run_all(struct dj_test_suite* _suite);
