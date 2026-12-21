/*******************************************************************************
* djinterp [tools]                                                      checks.h
*
* bitwisedom's checks that run its programs: the command line by transcript,
* each generated header compiled, each bitfield read and written back, and
* each platform example compiled beside the platform's own headers. Each is
* one test of DTest's C face (modules/test/c/test_suite.h), run by
* checks_runner.c, one check a run.
*   A check is chosen and given what it needs on the runner's command line:
* its kind, then its values as KEY=VALUE, then DTest's own options. Every
* program it runs is started with its arguments as given, never through a
* shell, with its standard input read from a file and its standard output
* and standard error written to files; what it wrote is compared with DTest's
* text check, so a difference is a note on the test, line by line.
*
* HOW TO USE
* ----------
*     bitwisedom_checks cli BITWISEDOM=... BITWISEDOM_GEN=... TRANSCRIPT=...
*                           WORK=... [EMULATOR=...] [--update]
*     bitwisedom_checks header GEN=... EXAMPLE=... | SHEET=... LEVEL=...
*                              FORM=... LANGUAGE=c|cxx COMPILER=... FLAG=...
*                              STYLE=gnu|msvc WORK=... [RUN=ON] [WORD=...]
*                              [EMULATOR=...]
*     bitwisedom_checks bitfield GEN=... FILE=... WORK=... [EMULATOR=...]
*     bitwisedom_checks platform GEN=... EXAMPLE=... CHECK=... COMPILER=...
*                                STYLE=gnu|msvc WORK=... [EMULATOR=...]
*
*   EMULATOR is what runs a program built for another machine, as CMake's
* CMAKE_CROSSCOMPILING_EMULATOR gives it: its words separated by `;`, empty
* for none. A transcript, and the update mode (`--update`), are
* checks_cli.c's: in the update mode a transcript that differs is rewritten,
* its output lines only, and the test fails, noted "updated".
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /tests/djinterp/tools/bitwisedom/checks.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RECORDS
    -------
    1.  Limits
         1.  D_TESTS_BITWISEDOM_VALUES_MAX
         2.  D_TESTS_BITWISEDOM_RUNNER_MAX
         3.  D_TESTS_BITWISEDOM_WORDS_MAX
    2.  Texts
         1.  dj_tests_bitwisedom_text
    3.  Programs
         1.  dj_tests_bitwisedom_run
2.  OPERATIONS
    ----------
    1.  The runner's command line
         1.  d_tests_bitwisedom_take
         2.  d_tests_bitwisedom_value
    2.  Texts
         1.  d_tests_bitwisedom_text_add
         2.  d_tests_bitwisedom_text_free
    3.  Programs
         1.  d_tests_bitwisedom_run
         2.  d_tests_bitwisedom_ran
    4.  The checks
         1.  d_tests_bitwisedom_cli
         2.  d_tests_bitwisedom_header
         3.  d_tests_bitwisedom_bitfield
         4.  d_tests_bitwisedom_platform
*/

#ifndef DJINTERP_TOOLS_BITWISEDOM_TESTS_CHECKS_H
#define DJINTERP_TOOLS_BITWISEDOM_TESTS_CHECKS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // checks


//==============================================================================
// 1.  RECORDS
//==============================================================================

// 1.1    Limits
//------------------------------------------------------------------------------
// 1.1.1
// D_TESTS_BITWISEDOM_VALUES_MAX
//   constant: the most KEY=VALUE values the runner keeps; one more is
// refused.
#define D_TESTS_BITWISEDOM_VALUES_MAX 32

// 1.1.2
// D_TESTS_BITWISEDOM_RUNNER_MAX
//   constant: the most arguments the runner hands DTest; one more is
// refused.
#define D_TESTS_BITWISEDOM_RUNNER_MAX 32

// 1.1.3
// D_TESTS_BITWISEDOM_WORDS_MAX
//   constant: the most words a program is started with, its emulator's
// included; one more is refused.
#define D_TESTS_BITWISEDOM_WORDS_MAX  64

// 1.2    Texts
//------------------------------------------------------------------------------
// 1.2.1
// dj_tests_bitwisedom_text
//   struct: bytes that grow as they are added, kept NUL-terminated past
// their length; all zeros is the empty text, and d_tests_bitwisedom_text_free
// gives its memory back.
struct dj_tests_bitwisedom_text
{
    char*  data;      // the bytes, or NULL before the first is added
    size_t length;    // how many there are
    size_t capacity;  // how many data has room for, its NUL's included
};

// 1.3    Programs
//------------------------------------------------------------------------------
// 1.3.1
// dj_tests_bitwisedom_run
//   struct: a program to start, and where it reads and writes. The lists
// end with a NULL; a NULL list is an empty one.
struct dj_tests_bitwisedom_run
{
    const char*        prefix;  // its emulator's words, `;` between; NULL
                                // or "" for none
    const char* const* argv;    // the program, then its arguments
    const char*        work;    // the directory it runs in; NULL for this
                                // process's
    const char*        input;   // the file it reads as standard input;
                                // NULL for none
    const char*        output;  // the file its standard output is written
                                // to
    const char*        error;   // the file its standard error is written to
    const char* const* set;     // NAME=VALUE, each set in its environment
    const char* const* unset;   // NAME, each unset in its environment
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    The runner's command line
//------------------------------------------------------------------------------
// 2.1.1
// d_tests_bitwisedom_take
/**
 * @brief Takes the runner's own arguments - the check's kind, and its
 *        KEY=VALUE values - from its command line, and hands on the rest.
 *
 * @note The kind is the first argument; each argument after it that holds a
 *       `=` and does not start with `-` is a value, kept for
 *       d_tests_bitwisedom_value; every other argument is DTest's.
 *
 * @param[in]  _argc   the argument count, as main received it.
 * @param[in]  _argv   the arguments, as main received them; they must
 *                     outlive the run.
 * @param[out] _words  receives the program's name and DTest's arguments,
 *                     then a NULL; room for D_TESTS_BITWISEDOM_RUNNER_MAX
 *                     and the NULL.
 * @param[out] _count  receives how many `_words` holds before its NULL.
 * @return the kind; NULL, said on standard error, for none, or for more
 *         values or arguments than there is room for.
 */
const char*
d_tests_bitwisedom_take(
    int    _argc,
    char** _argv,
    char** _words,
    int*   _count
);

// 2.1.2
// d_tests_bitwisedom_value
/**
 * @brief A value the runner was given: the text after `KEY=`.
 *
 * @param[in] _key  the key.
 * @return the value, the last given for the key; "" for a key not given.
 */
const char*
d_tests_bitwisedom_value(
    const char* _key
);

// 2.2    Texts
//------------------------------------------------------------------------------
// 2.2.1
// d_tests_bitwisedom_text_add
/**
 * @brief Adds bytes at a text's end, keeping it NUL-terminated.
 *
 * @param[in,out] _text   the text.
 * @param[in]     _bytes  the bytes; may be NULL only when `_size` is 0.
 * @param[in]     _size   how many.
 * @return whether there was memory for them; a text that ran out is left as
 *         it was.
 */
bool
d_tests_bitwisedom_text_add(
    struct dj_tests_bitwisedom_text* _text,
    const char*                      _bytes,
    size_t                           _size
);

// 2.2.2
// d_tests_bitwisedom_text_free
/**
 * @brief Gives a text's memory back, leaving it empty.
 *
 * @param[in,out] _text  the text.
 */
void
d_tests_bitwisedom_text_free(
    struct dj_tests_bitwisedom_text* _text
);

// 2.3    Programs
//------------------------------------------------------------------------------
// 2.3.1
// d_tests_bitwisedom_run
/**
 * @brief Starts a program, waits for it to end, and says how it ended.
 *
 * @note It is started with its arguments as given, not through a shell: on
 *       POSIX by fork and execvp, which looks a program without a `/` up on
 *       PATH; on Windows by CreateProcessW, each argument quoted as the C
 *       runtime reads its command line back, which looks a program up as
 *       CreateProcessW does. Its environment is this process's, with `unset`
 *       taken out and `set` put in.
 *
 * @param[in]  _run     the program, and where it reads and writes.
 * @param[out] _status  receives its exit status: the code it exited with;
 *                      on POSIX 128 + N for death by signal N, and 127 for
 *                      a program that could not be started or a file that
 *                      could not be opened.
 * @return 0 when it ran; -1 when it could not be started here, `_status`
 *         left alone.
 */
int
d_tests_bitwisedom_run(
    const struct dj_tests_bitwisedom_run* _run,
    int*                                  _status
);

// 2.3.2
// d_tests_bitwisedom_ran
/**
 * @brief Runs a program as d_tests_bitwisedom_run does, its output and its
 *        errors to `_log`, and checks that it exited with 0.
 *
 * @note A program that failed is a failed check, noted with what it wrote,
 *       its command line, and its status.
 *
 * @param[in] _what    what the run does, the check's words.
 * @param[in] _prefix  its emulator's words, as dj_tests_bitwisedom_run's.
 * @param[in] _argv    the program, then its arguments, then a NULL.
 * @param[in] _work    the directory it runs in.
 * @param[in] _log     the file both its streams are written to.
 * @return whether it exited with 0.
 */
bool
d_tests_bitwisedom_ran(
    const char*        _what,
    const char*        _prefix,
    const char* const* _argv,
    const char*        _work,
    const char*        _log
);

// 2.4    The checks
//------------------------------------------------------------------------------
// 2.4.1
// d_tests_bitwisedom_cli
/**
 * @brief Runs one transcript of the command line, and compares what each of
 *        its commands writes and exits with.
 *
 * @note The values: BITWISEDOM, BITWISEDOM_GEN, TRANSCRIPT, WORK, EMULATOR.
 *       The transcript's form is checks_cli.c's.
 *
 * @return whether every command did as the transcript says.
 */
bool
d_tests_bitwisedom_cli(void);

// 2.4.2
// d_tests_bitwisedom_header
/**
 * @brief Writes an example's header and its self-test at a level, and
 *        compiles the self-test - links and runs it too, with RUN.
 *
 * @note The values: GEN, EXAMPLE or SHEET, LEVEL, FORM, LANGUAGE, COMPILER,
 *       FLAG, STYLE, WORK, RUN, WORD and EMULATOR.
 *
 * @return whether the self-test compiled, and, with RUN, ran and passed.
 */
bool
d_tests_bitwisedom_header(void);

// 2.4.3
// d_tests_bitwisedom_bitfield
/**
 * @brief Reads a bitfield and writes it back, and compares the two.
 *
 * @note The values: GEN, FILE, WORK and EMULATOR.
 *
 * @return whether what was written back is the file read, line ends aside.
 */
bool
d_tests_bitwisedom_bitfield(void);

// 2.4.4
// d_tests_bitwisedom_platform
/**
 * @brief Writes a platform example's header and compiles the check that
 *        compares it, beside the platform's own headers.
 *
 * @note The values: GEN, EXAMPLE, CHECK, COMPILER, STYLE, WORK and EMULATOR.
 *
 * @return whether the check compiled: every value is the platform's.
 */
bool
d_tests_bitwisedom_platform(void);


#endif  // DJINTERP_TOOLS_BITWISEDOM_TESTS_CHECKS_H
