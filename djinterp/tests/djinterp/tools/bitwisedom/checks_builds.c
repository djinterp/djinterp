/*******************************************************************************
* djinterp [tools]                                               checks_builds.c
*
* The checks that build what bitwisedom-gen writes, and the round trip:
*   - a header: bitwisedom-gen writes an example's header and its self-test
*     at a language level, and the compiler compiles the self-test at that
*     level; it fails to compile unless every macro has the value the sheet
*     gives it. A sheet wider than an integer keeps its bits in arrays, which
*     its self-test checks as it runs: with RUN, the self-test is linked and
*     run too, and passes only if it returns 0.
*   - a bitfield: bitwisedom-gen reads one and writes it again as a
*     bitfield, and the two must be the same bytes, line ends aside: a
*     checkout that turned them into CRLFs has not changed the bitfield. The
*     file read is no expected text, so the update mode leaves it alone.
*   - a platform example: its header, from bitwisedom-gen, is compiled beside
*     the platform's own, and its check (tests/platform/<example>.c)
*     compares every value at compile time.
* Each step is a check that the program exited with 0, noted with what it
* wrote when it did not.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/bitwisedom/checks_builds.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./checks.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <stdio.h>    // snprintf
#include <string.h>   // strcmp, strchr, strlen
// djinterp
#include "../../../../inc/djinterp/c/filesys/file_dir.h"  // d_dir_create_parents
#include "../../../../inc/djinterp/c/filesys/file_io.h"    // d_file_read_all
#include "../../../../inc/djinterp/c/filesys/file_path.h"  // d_path_basename


// D_TESTS_BITWISEDOM_PATH_MAX
//   constant: the room a path the checks make is written into; a longer one
// fails its check.
#define D_TESTS_BITWISEDOM_PATH_MAX 1024


//==============================================================================
// 1.  WHAT THE CHECKS SHARE
//==============================================================================

/**
 * @brief Writes a path into a buffer, and checks that it fit.
 *
 * @param[out] _buffer  receives the path; D_TESTS_BITWISEDOM_PATH_MAX
 *                      bytes.
 * @param[in]  _format  a printf format.
 * @param[in]  _first   its first argument.
 * @param[in]  _second  its second; "" when it has one.
 * @param[in]  _third   its third; "" when it has fewer.
 * @return whether it fit; a path that did not is a failed check.
 */
static
bool
d_internal_bitwisedom_path(
    char*       _buffer,
    const char* _format,
    const char* _first,
    const char* _second,
    const char* _third
)
{
    const int written = snprintf(_buffer,
                                 D_TESTS_BITWISEDOM_PATH_MAX,
                                 _format,
                                 _first,
                                 _second,
                                 _third);

    const bool fits = ( (written >= 0) &&
                        (written < D_TESTS_BITWISEDOM_PATH_MAX) );

    return d_test_suite_require(fits,
                                "a path fits",
                                __FILE__,
                                __LINE__);
}

/**
 * @brief Makes the work directory, and checks that it was made.
 *
 * @param[in] _work  the directory.
 * @return whether it is there.
 */
static
bool
d_internal_bitwisedom_work(
    const char* _work
)
{
    const bool made = (d_dir_create_parents(_work,
                                            0755u) == 0);

    (void)d_test_suite_require(made,
                               "the work directory was made",
                               __FILE__,
                               __LINE__);

    // not made: the note says which
    if (!made)
    {
        (void)d_test_suite_note_current("cannot make %s",
                                        _work);
    }

    return made;
}

/**
 * @brief Says whether a CMake truth is true: ON, TRUE, YES, Y or a number
 *        other than 0, without regard to case.
 *
 * @param[in] _value  the value.
 * @return whether it is.
 */
static
bool
d_internal_bitwisedom_truth(
    const char* _value
)
{
    static const char* const truths[] = { "1", "ON", "TRUE", "YES", "Y" };
    char                     upper[8] = {0};
    const size_t             length   = strlen(_value);

    // too long for a truth
    if (length >= sizeof(upper))
    {
        return false;
    }

    // upper-cased, then compared with each
    for (size_t at = 0u; at < length; ++at)
    {
        const char byte = _value[at];

        upper[at] = ( (byte >= 'a') &&
                      (byte <= 'z') )
                        ? (char)(byte - 'a' + 'A')
                        : byte;
    }

    // each of CMake's truths
    for (size_t at = 0u; at < sizeof(truths) / sizeof(truths[0]); ++at)
    {
        // a truth: on
        if (strcmp(upper,
                   truths[at]) == 0)
        {
            return true;
        }
    }

    return false;
}


//==============================================================================
// 2.  THE CHECKS
//==============================================================================

/*
d_tests_bitwisedom_header
  The header and its self-test are named for the source, the word, the
level and the form, so that every test's files stand beside the others' in
the one work directory.
  Tests the following:
  - bitwisedom-gen writes the header and its self-test, and exits with 0
  - the self-test compiles at its level, every warning an error
  - with RUN, the self-test links, runs and exits with 0
*/
bool
d_tests_bitwisedom_header(void)
{
    const char* const sheet    = d_tests_bitwisedom_value("SHEET");
    const char* const word     = d_tests_bitwisedom_value("WORD");
    const char* const work     = d_tests_bitwisedom_value("WORK");
    const char* const prefix   = d_tests_bitwisedom_value("EMULATOR");
    const char* const level    = d_tests_bitwisedom_value("LEVEL");
    const char* const form     = d_tests_bitwisedom_value("FORM");
    const bool        c        = (strcmp(d_tests_bitwisedom_value("LANGUAGE"),
                                         "c") == 0);
    const bool        msvc     = (strcmp(d_tests_bitwisedom_value("STYLE"),
                                         "msvc") == 0);
    const bool        run      =
        d_internal_bitwisedom_truth(d_tests_bitwisedom_value("RUN"));
    char              stem[D_TESTS_BITWISEDOM_PATH_MAX]   = {0};
    char              base[D_TESTS_BITWISEDOM_PATH_MAX]   = {0};
    char              header[D_TESTS_BITWISEDOM_PATH_MAX] = {0};
    char              test[D_TESTS_BITWISEDOM_PATH_MAX]   = {0};
    char              object[D_TESTS_BITWISEDOM_PATH_MAX] = {0};
    char              exe[D_TESTS_BITWISEDOM_PATH_MAX]    = {0};
    char              log[D_TESTS_BITWISEDOM_PATH_MAX]    = {0};
    const char*       write[16]                           = {0};
    size_t            count                               = 0u;
    bool              held                                = true;

    // its stem: the sheet's name up to its first dot, or the example's
    if (sheet[0] != '\0')
    {
        held = (d_path_basename(sheet,
                                stem,
                                sizeof(stem)) != NULL);

        char* const dot = strchr(stem,
                                 '.');

        // the name's first dot: the stem ends there
        if (dot != NULL)
        {
            *dot = '\0';
        }
    }
    else
    {
        held = d_internal_bitwisedom_path(stem,
                                          "%s%s%s",
                                          d_tests_bitwisedom_value("EXAMPLE"),
                                          "",
                                          "");
    }

    // the files' paths, the word's suffix after the stem
    held = ( (held)                                                       &&
             (d_internal_bitwisedom_path(base,
                                         "%s/%s%s",
                                         work,
                                         stem,
                                         (word[0] == '\0') ? "" : "_w"))  &&
             (d_internal_bitwisedom_path(log,
                                         "%s%s_%s",
                                         base,
                                         word,
                                         level))                          &&
             (d_internal_bitwisedom_path(base,
                                         "%s_%s%s",
                                         log,
                                         form,
                                         ""))                             &&
             (d_internal_bitwisedom_path(header,
                                         "%s%s%s",
                                         base,
                                         (c) ? ".h" : ".hpp",
                                         ""))                             &&
             (d_internal_bitwisedom_path(test,
                                         "%s%s%s",
                                         base,
                                         (c) ? ".c" : ".cpp",
                                         ""))                             &&
             (d_internal_bitwisedom_path(object,
                                         "%s%s%s",
                                         (msvc) ? "/Fo" : "",
                                         base,
                                         (msvc) ? ".obj" : ".o"))         &&
             (d_internal_bitwisedom_path(exe,
                                         "%s%s%s",
                                         (msvc) ? "/Fe" : "",
                                         base,
                                         ".exe"))                         &&
             (d_internal_bitwisedom_path(log,
                                         "%s%s%s",
                                         base,
                                         ".log",
                                         ""))                             &&
             (d_internal_bitwisedom_work(work)) );

    // a path too long, or no work directory: the check fails
    if (!held)
    {
        return false;
    }

    // bitwisedom-gen: the sheet or the example, then the header and the
    // self-test, at the level and in the form, with the word
    write[count++] = d_tests_bitwisedom_value("GEN");

    // a sheet, or else the example
    if (sheet[0] != '\0')
    {
        write[count++] = sheet;
    }
    else
    {
        write[count++] = "--example";
        write[count++] = d_tests_bitwisedom_value("EXAMPLE");
    }

    write[count++] = "--level";
    write[count++] = level;
    write[count++] = "--form";
    write[count++] = form;

    // a word, when one is given
    if (word[0] != '\0')
    {
        write[count++] = "--word";
        write[count++] = word;
    }

    write[count++] = "-o";
    write[count++] = header;
    write[count++] = "--self-test";
    write[count++] = test;

    // no header: nothing to compile
    if (!d_tests_bitwisedom_ran("bitwisedom-gen wrote the header and its "
                                "self-test",
                                prefix,
                                write,
                                work,
                                log))
    {
        return false;
    }

    // the compiler: the self-test alone, or linked to run
    const char* const compiler  = d_tests_bitwisedom_value("COMPILER");
    const char* const flag      = d_tests_bitwisedom_value("FLAG");
    const char* const gnu_c[]   =
    {
        compiler, flag, "-Wall", "-Wextra", "-pedantic-errors", "-Werror",
        "-c", test, "-o", object, NULL
    };
    const char* const gnu_run[] =
    {
        compiler, flag, "-Wall", "-Wextra", "-pedantic-errors", "-Werror",
        test, "-o", exe, NULL
    };
    const char* const cl_c[]    =
    {
        compiler, "/nologo", flag, "/W4", "/WX", "/c", test, object, NULL
    };
    const char* const cl_run[]  =
    {
        compiler, "/nologo", flag, "/W4", "/WX", test, object, exe, NULL
    };
    const char* const* const compile = (msvc)
                                           ? ((run) ? cl_run : cl_c)
                                           : ((run) ? gnu_run : gnu_c);

    // the self-test not compiled: nothing more
    if (!d_tests_bitwisedom_ran((run)
                                    ? "the self-test compiled and linked"
                                    : "the self-test compiled",
                                NULL,
                                compile,
                                work,
                                log))
    {
        return false;
    }

    // the self-test's run, where it is run
    if (!run)
    {
        return true;
    }

    const char* const self[] = { (msvc) ? exe + 3 : exe, NULL };

    return d_tests_bitwisedom_ran("the self-test ran and passed",
                                  prefix,
                                  self,
                                  work,
                                  log);
}

/*
d_tests_bitwisedom_bitfield
  The file written back is named as the file read, in the work directory.
  Tests the following:
  - bitwisedom-gen reads the bitfield, writes it back, and exits with 0
  - what it writes back is the file read, line ends aside
*/
bool
d_tests_bitwisedom_bitfield(void)
{
    const char* const file                                 =
        d_tests_bitwisedom_value("FILE");
    const char* const work                                 =
        d_tests_bitwisedom_value("WORK");
    char              name[D_TESTS_BITWISEDOM_PATH_MAX]    = {0};
    char              written[D_TESTS_BITWISEDOM_PATH_MAX] = {0};
    char              log[D_TESTS_BITWISEDOM_PATH_MAX]     = {0};
    size_t            read_size                            = 0u;
    size_t            back_size                            = 0u;

    // its paths, and the work directory
    if ( (d_path_basename(file,
                          name,
                          sizeof(name)) == NULL)  ||
         (!d_internal_bitwisedom_path(written,
                                      "%s/%s%s",
                                      work,
                                      name,
                                      ""))        ||
         (!d_internal_bitwisedom_path(log,
                                      "%s%s%s",
                                      written,
                                      ".log",
                                      ""))        ||
         (!d_internal_bitwisedom_work(work)) )
    {
        return d_test_suite_require(false,
                                    "the bitfield's paths were made",
                                    __FILE__,
                                    __LINE__);
    }

    // there and back
    const char* const back[] =
    {
        d_tests_bitwisedom_value("GEN"), file, "--bitfield", written, NULL
    };

    // not written back: nothing to compare
    if (!d_tests_bitwisedom_ran("bitwisedom-gen wrote the bitfield back",
                                d_tests_bitwisedom_value("EMULATOR"),
                                back,
                                work,
                                log))
    {
        return false;
    }

    // the two compared as buffers, so that no update rewrites the file read
    char* const before = (char*)d_file_read_all(file,
                                                &read_size);
    char* const after  = (char*)d_file_read_all(written,
                                                &back_size);
    const bool  same   =
        D_TEST_CHECK_TEXT(NULL,
                          "what is written back is the bitfield read",
                          d_test_text_buffer(after,
                                             (after == NULL) ? 0u : back_size),
                          d_test_text_buffer(before,
                                             (before == NULL)
                                                 ? 0u
                                                 : read_size));

    D_CFG_FILE_FREE(before);
    D_CFG_FILE_FREE(after);

    return same;
}

/*
d_tests_bitwisedom_platform
  The check includes "<example>.h", which bitwisedom-gen writes in the work
directory, at C11, as macros.
  Tests the following:
  - bitwisedom-gen writes the example's header, and exits with 0
  - the platform's check compiles beside it: every value is the platform's
*/
bool
d_tests_bitwisedom_platform(void)
{
    const char* const example                              =
        d_tests_bitwisedom_value("EXAMPLE");
    const char* const work                                 =
        d_tests_bitwisedom_value("WORK");
    const bool        msvc                                 =
        (strcmp(d_tests_bitwisedom_value("STYLE"),
                "msvc") == 0);
    char              header[D_TESTS_BITWISEDOM_PATH_MAX]  = {0};
    char              object[D_TESTS_BITWISEDOM_PATH_MAX]  = {0};
    char              include[D_TESTS_BITWISEDOM_PATH_MAX] = {0};
    char              log[D_TESTS_BITWISEDOM_PATH_MAX]     = {0};

    // its paths, and the work directory
    if ( (!d_internal_bitwisedom_path(header,
                                      "%s/%s%s",
                                      work,
                                      example,
                                      ".h"))                    ||
         (!d_internal_bitwisedom_path(object,
                                      (msvc) ? "/Fo%s/%s%s" : "%s/%s%s",
                                      work,
                                      example,
                                      (msvc) ? ".obj" : ".o"))  ||
         (!d_internal_bitwisedom_path(include,
                                      "%s%s%s",
                                      (msvc) ? "/I" : "-I",
                                      work,
                                      ""))                      ||
         (!d_internal_bitwisedom_path(log,
                                      "%s/%s%s",
                                      work,
                                      example,
                                      ".log"))                  ||
         (!d_internal_bitwisedom_work(work)) )
    {
        return false;
    }

    // the example's header
    const char* const write[] =
    {
        d_tests_bitwisedom_value("GEN"), "--example", example, "--level",
        "c11", "--form", "macros", "-o", header, NULL
    };

    // no header: nothing to compile
    if (!d_tests_bitwisedom_ran("bitwisedom-gen wrote the example's header",
                                d_tests_bitwisedom_value("EMULATOR"),
                                write,
                                work,
                                log))
    {
        return false;
    }

    // the check, beside the platform's headers
    const char* const compiler = d_tests_bitwisedom_value("COMPILER");
    const char* const check    = d_tests_bitwisedom_value("CHECK");
    const char* const gnu[]    =
    {
        compiler, "-std=gnu11", "-Wall", "-Wextra", include, "-c", check,
        "-o", object, NULL
    };
    const char* const cl[]     =
    {
        compiler, "/nologo", "/std:c11", "/W3", include, "/c", check, object,
        NULL
    };

    return d_tests_bitwisedom_ran("the example agrees with the platform's "
                                  "headers",
                                  NULL,
                                  (msvc) ? cl : gnu,
                                  work,
                                  log);
}
