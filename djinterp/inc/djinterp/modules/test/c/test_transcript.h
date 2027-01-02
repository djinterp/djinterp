/*******************************************************************************
* djinterp [test]                                              test_transcript.h
*
* Transcripts: a file of commands and the output each should print, run by
* a shell as one test, as cram's and lit's tests are.
*   A line of two spaces and "$ " is a command; a line of two spaces and
* "> " right after it goes on with it. The lines of two spaces after a
* command are what it should print, its standard output and standard error
* together, each a line as it stands unless its last word says otherwise:
* (re), a POSIX extended regular expression (c/util/dregex.h) the whole line
* matches; (glob), in which * is any run of characters, ? any one and \ the
* next itself; (esc), with escapes such as \\, \t, \r and \xHH; and, before
* or after another, (no-eol), a last line no newline ends. A command whose
* status is not 0 prints [N] after its output. Every other line is prose.
*   Each command is a check, which holds when it printed what its lines
* say, line for line. One that differs fails, showing its lines as written
* beside what it printed, a line that still matched shown as written. A
* transcript that differs is updated as a snapshot is: --update, or the
* snapshot mode rewrite, writes into the file what each command printed;
* pending writes NAME.t.new beside it for scripts/dtest/dtest_snapshots.py;
* new writes what a command printed where it has no line written.
*   One shell runs the commands in turn, so what one sets holds for the
* next: sh where the system has one, else cmd, or the shell the run names.
* They start in a directory of the check's own, with TESTDIR (the
* transcript's directory) and TESTFILE (its name) in the environment, and
* LC_ALL, LANG and LANGUAGE C, TZ GMT and COLUMNS 80.
*
* HOW TO USE
* ----------
*     D_TEST_TRANSCRIPT(cli, usage, "cli/usage.t")
*     D_TEST_TRANSCRIPTS(cli, each, "cli")
*
*   cli/usage.t, beside the test's source:
*     The tool says how it is used.
*
*       $ printf 'usage: tool FILE\n'
*       usage: tool FILE
*       $ false
*       [1]
*       $ echo "pid $$"
*       pid [0-9]+ (re)
*
* OPTIONS
* -------
*   dj_test_suite_options' transcript_shell (--transcript-shell=SHELL), and
* the djin row of the same name; dj_test_transcript_options
* (test_transcript_options.h), a check's own shell and variables.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_TRANSCRIPT_SHELL (cfg_test_suite.h): the run's shell, ""
* for sh where the system has one, else cmd.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_transcript.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  D_TEST_TRANSCRIPT_* dialects
2.  TYPES
    -----
    1.  dj_test_transcripts
3.  FUNCTIONS
    ---------
    1.  Checks
    2.  The shell
    3.  A folder of transcripts
4.  MACROS
    ------
    1.  D_TEST_CHECK_TRANSCRIPT
    2.  D_TEST_EXPECT_TRANSCRIPT
    3.  D_TEST_REQUIRE_TRANSCRIPT
    4.  D_TEST_TRANSCRIPT
    5.  D_TEST_TRANSCRIPTS
*/

#ifndef DJINTERP_C_TEST_TRANSCRIPT_H
#define DJINTERP_C_TEST_TRANSCRIPT_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"        // framework root
#include "./test_compare.h"             // D_INTERNAL_TEST_REQUIRED
#include "./test_each.h"                // dj_test_each, d_test_param
#include "./test_register.h"            // D_INTERNAL_TEST_DEFINE
#include "./test_suite.h"               // dj_test_suite
#include "./test_transcript_options.h"  // dj_test_transcript_options


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    D_TEST_TRANSCRIPT_* dialects
//------------------------------------------------------------------------------
// D_TEST_TRANSCRIPT_DIALECT_SH
//   constant: the script a POSIX shell reads, which every shell but cmd is
// given.
#define D_TEST_TRANSCRIPT_DIALECT_SH   0

// D_TEST_TRANSCRIPT_DIALECT_CMD
//   constant: the batch file Windows' cmd reads.
#define D_TEST_TRANSCRIPT_DIALECT_CMD  1


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    dj_test_transcripts
//------------------------------------------------------------------------------
// dj_test_transcripts
//   struct: a folder of transcripts, the source D_TEST_TRANSCRIPTS makes:
// the source file that names it, whose directory a relative folder is read
// from, and the folder. Its cases are the folder's files whose names end in
// .t, in the order of their names' bytes, each named for its file with the
// .t left out; a folder that cannot be read is one case, "none", which
// fails saying why.
struct dj_test_transcripts
{
    const char* file;  // the source that names the folder; may be NULL
    const char* dir;   // the folder
};

D_EXTERN_C_BEGIN


//==============================================================================
// 3.  FUNCTIONS
//==============================================================================

// 3.1    Checks
//------------------------------------------------------------------------------
/**
 * @brief Runs a transcript and records a check for each of its commands, as
 *        the run's snapshot mode says: compared, and written again in place
 *        or beside itself where the mode asks (D_TEST_SNAPSHOT_*).
 *
 * @note A transcript that cannot be read, holds no command or is not well
 *       formed (output with no command before it, an escape or a regex that
 *       does not read) fails one check, saying why, and runs nothing. In a
 *       build with no process pipes the test is skipped, saying so.
 *
 * @param[in,out] _suite    the suite; `NULL` is the suite a spec run is in,
 *                          or the check sink installed.
 * @param[in]     _path     the transcript; a relative path is read from the
 *                          directory of `_file`.
 * @param[in]     _options  its shell and variables; `NULL` for the run's
 *                          shell and none.
 * @param[in]     _file     the source that names the transcript; may be
 *                          `NULL`, for the working directory.
 * @param[in]     _line     its line.
 * @return `true` when every command printed what the transcript says, or the
 *         test was skipped; `false` otherwise.
 */
bool
d_test_transcript_check(
    struct dj_test_suite*                    _suite,
    const char*                              _path,
    const struct dj_test_transcript_options* _options,
    const char*                              _file,
    int                                      _line
);

// 3.2    The shell
//------------------------------------------------------------------------------
/**
 * @brief The shell a check runs its commands in: the one named, or, for
 *        none, sh where the system has one (always on POSIX; on Windows, a
 *        sh.exe on the PATH), else cmd.
 *
 * @param[in]  _shell  the shell named; `NULL` or "" for none.
 * @param[out] _out    receives the shell, terminated, cut to fit.
 * @param[in]  _size   its room; 0 writes nothing.
 * @return the shell's length as written.
 */
size_t
d_test_transcript_shell(
    const char* _shell,
    char*       _out,
    size_t      _size
);

/**
 * @brief The script a shell is given, by its program's name: cmd's for cmd
 *        (or cmd.exe, in any case, in any directory), else sh's.
 *
 * @param[in] _shell  the shell, as d_test_transcript_shell gives it; `NULL`
 *                    is sh.
 * @return D_TEST_TRANSCRIPT_DIALECT_SH or _CMD.
 */
int
d_test_transcript_dialect(
    const char* _shell
);

// 3.3    A folder of transcripts
//------------------------------------------------------------------------------
/**
 * @brief Counts a folder's transcripts, for D_TEST_TRANSCRIPTS' source
 *        (fn_test_each_count).
 *
 * @param[in] _source  a struct dj_test_transcripts.
 * @return its .t files, or 1 when the folder cannot be read.
 */
size_t
d_test_transcripts_count(
    const void* _source
);

/**
 * @brief Gives a folder's transcript `_index`, its file's name, in
 *        `_scratch` (fn_test_each_at).
 *
 * @param[in]  _source   a struct dj_test_transcripts.
 * @param[in]  _index    the case.
 * @param[out] _scratch  receives the name, terminated; "" when the folder
 *                       cannot be read.
 * @param[in]  _size     its room.
 * @return `_scratch`, or `NULL` when there is no such case or no room.
 */
const void*
d_test_transcripts_at(
    const void* _source,
    size_t      _index,
    void*       _scratch,
    size_t      _size
);

/**
 * @brief Names a folder's case: its file's name with the .t left out, or
 *        "none" (fn_test_each_name).
 *
 * @param[in]  _source  a struct dj_test_transcripts.
 * @param[in]  _case    the case, as d_test_transcripts_at gave it.
 * @param[in]  _index   its index.
 * @param[out] _buffer  receives the name, terminated, cut to fit.
 * @param[in]  _size    its room.
 * @return the length it wanted, as snprintf gives it.
 */
int
d_test_transcripts_name(
    const void* _source,
    const void* _case,
    size_t      _index,
    char*       _buffer,
    size_t      _size
);

/**
 * @brief Runs one of a folder's transcripts, as d_test_transcript_check
 *        does; for no case, or "", fails saying why the folder could not be
 *        read, or skips one that holds no transcript.
 *
 * @param[in,out] _suite    the suite; `NULL` as for d_test_transcript_check.
 * @param[in]     _set      the folder.
 * @param[in]     _name     the transcript's file name, as
 *                          d_test_transcripts_at gave it; may be `NULL`.
 * @param[in]     _options  as for d_test_transcript_check; may be `NULL`.
 * @param[in]     _line     the line that names the folder.
 * @return as d_test_transcript_check's.
 */
bool
d_test_transcripts_check(
    struct dj_test_suite*                    _suite,
    const struct dj_test_transcripts*        _set,
    const char*                              _name,
    const struct dj_test_transcript_options* _options,
    int                                      _line
);

D_EXTERN_C_END


//==============================================================================
// 4.  MACROS
//==============================================================================

// 4.1    D_TEST_CHECK_TRANSCRIPT
//------------------------------------------------------------------------------
// D_TEST_CHECK_TRANSCRIPT
//   macro: runs the transcript _path, a check against _suite for each of its
// commands; its value is whether every one held.
#define D_TEST_CHECK_TRANSCRIPT(_suite, _path)                                 \
    d_test_transcript_check((_suite),                                          \
                            (_path),                                           \
                            NULL,                                              \
                            __FILE__,                                          \
                            __LINE__)

// D_TEST_CHECK_TRANSCRIPT_WITH
//   macro: D_TEST_CHECK_TRANSCRIPT with a check's options, a pointer to
// dj_test_transcript_options.
#define D_TEST_CHECK_TRANSCRIPT_WITH(_suite, _path, _options)                  \
    d_test_transcript_check((_suite),                                          \
                            (_path),                                           \
                            (_options),                                        \
                            __FILE__,                                          \
                            __LINE__)

// 4.2    D_TEST_EXPECT_TRANSCRIPT
//------------------------------------------------------------------------------
// D_TEST_EXPECT_TRANSCRIPT
//   macro: D_TEST_CHECK_TRANSCRIPT in a spec test, going on after a failure.
#define D_TEST_EXPECT_TRANSCRIPT(_path)                                        \
    D_TEST_CHECK_TRANSCRIPT(NULL,                                              \
                            _path)

// D_TEST_EXPECT_TRANSCRIPT_WITH
//   macro: D_TEST_EXPECT_TRANSCRIPT with a check's options.
#define D_TEST_EXPECT_TRANSCRIPT_WITH(_path, _options)                         \
    D_TEST_CHECK_TRANSCRIPT_WITH(NULL,                                         \
                                 _path,                                        \
                                 _options)

// 4.3    D_TEST_REQUIRE_TRANSCRIPT
//------------------------------------------------------------------------------
// D_TEST_REQUIRE_TRANSCRIPT
//   macro: D_TEST_EXPECT_TRANSCRIPT, returning false from the test when a
// command failed.
#define D_TEST_REQUIRE_TRANSCRIPT(_path)                                       \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_TRANSCRIPT(_path))

// D_TEST_REQUIRE_TRANSCRIPT_WITH
//   macro: D_TEST_REQUIRE_TRANSCRIPT with a check's options.
#define D_TEST_REQUIRE_TRANSCRIPT_WITH(_path, _options)                        \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_TRANSCRIPT_WITH(_path,              \
                                                           _options))

// 4.4    D_TEST_TRANSCRIPT
//------------------------------------------------------------------------------
// D_TEST_TRANSCRIPT_TAGGED
//   macro: defines and registers a test, block/name in the file's module, as
// D_TEST_TAGGED does with its tags (test_marks.h), that runs the transcript
// _path, a string literal, read from the source's directory where it is
// relative. A transcript written for sh may ask by requires:NAME for a probe
// of the program's own that holds where a sh runs it (test_probe.h). With
// D_CFG_TEST_ENABLED 0 the test is checked and not built.
#if D_INTERNAL_TEST_SUITE_ENABLED
    #define D_TEST_TRANSCRIPT_TAGGED(_block, _name, _path, _tags)              \
        D_INTERNAL_TEST_DEFINE(_block, _name, "the transcript " _path, 0u,     \
                               (_tags), NULL)                                  \
        {                                                                      \
            return D_TEST_CHECK_TRANSCRIPT(NULL,                               \
                                           _path);                             \
        }
#else
    #define D_TEST_TRANSCRIPT_TAGGED(_block, _name, _path, _tags)              \
        D_INTERNAL_TEST_DEFINE_UNUSED(_block, _name, "the transcript " _path,  \
                                      0u)                                      \
        {                                                                      \
            (void)(_path);                                                     \
                                                                               \
            return true;                                                       \
        }
#endif  // D_INTERNAL_TEST_SUITE_ENABLED

// D_TEST_TRANSCRIPT
//   macro: D_TEST_TRANSCRIPT_TAGGED with no tags.
#define D_TEST_TRANSCRIPT(_block, _name, _path)                                \
    D_TEST_TRANSCRIPT_TAGGED(_block, _name, _path, NULL)

// 4.5    D_TEST_TRANSCRIPTS
//------------------------------------------------------------------------------
// D_TEST_TRANSCRIPTS_TAGGED
//   macro: defines and registers a test, block/name, with its tags, run for
// each transcript in the folder _dir, a string literal, read from the
// source's directory where it is relative: each .t file a case, name[file]
// with the .t left out, a test of its own or the cases in one test, as the
// run's each says (test_each.h).
#if D_INTERNAL_TEST_SUITE_ENABLED
    #define D_TEST_TRANSCRIPTS_TAGGED(_block, _name, _dir, _tags)              \
        static const struct dj_test_transcripts                                \
            D_INTERNAL_TEST_ID(transcripts, _block, _name) =                   \
            {                                                                  \
                __FILE__,                                                      \
                (_dir)                                                         \
            };                                                                 \
        static const struct dj_test_each                                       \
            D_INTERNAL_TEST_ID(each, _block, _name) =                          \
            {                                                                  \
                &D_INTERNAL_TEST_ID(transcripts, _block, _name),               \
                0u,                                                            \
                0u,                                                            \
                &d_test_transcripts_at,                                        \
                &d_test_transcripts_name,                                      \
                &d_test_transcripts_count                                      \
            };                                                                 \
        D_INTERNAL_TEST_DEFINE(_block, _name, "the transcripts in " _dir, 0u,  \
                               (_tags),                                        \
                               &D_INTERNAL_TEST_ID(each, _block, _name))       \
        {                                                                      \
            return d_test_transcripts_check(                                   \
                       NULL,                                                   \
                       &D_INTERNAL_TEST_ID(transcripts, _block, _name),        \
                       (const char*)d_test_param(),                            \
                       NULL,                                                   \
                       __LINE__);                                              \
        }
#else
    #define D_TEST_TRANSCRIPTS_TAGGED(_block, _name, _dir, _tags)              \
        D_INTERNAL_TEST_DEFINE_UNUSED(_block, _name, "the transcripts in "     \
                                      _dir, 0u)                                \
        {                                                                      \
            (void)(_dir);                                                      \
                                                                               \
            return true;                                                       \
        }
#endif  // D_INTERNAL_TEST_SUITE_ENABLED

// D_TEST_TRANSCRIPTS
//   macro: D_TEST_TRANSCRIPTS_TAGGED with no tags.
#define D_TEST_TRANSCRIPTS(_block, _name, _dir)                                \
    D_TEST_TRANSCRIPTS_TAGGED(_block, _name, _dir, NULL)


#endif  // DJINTERP_C_TEST_TRANSCRIPT_H
