/*******************************************************************************
* djinterp [test]                                                test_snapshot.h
*
* Snapshots: a test's output checked against a file the check names for
* itself, written the first time, and reviewed when it changes.
*   D_TEST_REQUIRE_SNAPSHOT(text) compares a text with the snapshot of the
* check: a file whose path the run's template makes from the test's source
* directory and its module, block and name, by default
* {dir}/snapshots/{module}.{block}.{name}.snap beside the test's source. A
* test with more than one snapshot names each, D_TEST_REQUIRE_SNAPSHOT_NAMED,
* or takes {name}-2, {name}-3 for the second and third it leaves unnamed.
*   What a run does with a snapshot that is missing or differs is its
* snapshot mode: check (the default) fails the check; new writes a missing
* snapshot and passes it, failing one that differs; pending writes NAME.new
* beside a missing or differing snapshot and fails the check, for
* scripts/dtest/dtest_snapshots.py to show and accept or drop; rewrite writes
* the snapshot in place and fails the check as updated, as --update does a
* text file's. --update makes a check run a rewrite.
*   Before it is compared or written, the text is redacted: each rule's
* pattern, wherever it matches, is replaced by the rule's replacement, so a
* time, an address or a path that changes from run to run does not. A
* pattern matches itself, but for: # one or more digits; @ one or more hex
* digits; ? any one character; * the shortest run of characters, within a
* line, that lets the rest match; \ the next character, itself. Rules come
* from the options' snapshot_redact, "PATTERN=REPLACEMENT", separated by ';'
* or newlines, and from d_test_snapshot_redact.
*
* HOW TO USE
* ----------
*     static bool
*     tests_render(void)
*     {
*         char* const text = render(&document);
*
*         D_TEST_EXPECT_SNAPSHOT(text);
*         D_TEST_EXPECT_SNAPSHOT_NAMED(summary_of(&document), "summary");
*         free(text);
*
*         return true;
*     }
*
*     $ ./tests --snapshot=pending --snapshot-redact='0x@=ADDR'
*     $ python3 scripts/dtest/dtest_snapshots.py tests/
*
* OPTIONS
* -------
*   dj_test_suite_options' snapshot (--snapshot=check|new|pending|rewrite),
* snapshot_path (--snapshot-path=TEMPLATE, with {dir}, {file}, {module},
* {block}, {test} and {name}) and snapshot_redact (--snapshot-redact=RULES).
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_SNAPSHOT, D_CFG_TEST_SNAPSHOT_PATH and
* D_CFG_TEST_SNAPSHOT_REDACT, in modules/test/config/c/cfg_test_suite.h: the
* defaults, check, the template above, and no rule.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_snapshot.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  D_TEST_SNAPSHOT_*
2.  FUNCTIONS
    ---------
    1.  Checks
    2.  Redaction
    3.  Defaults
3.  MACROS
    ------
    1.  D_TEST_CHECK_SNAPSHOT
    2.  D_TEST_REQUIRE_SNAPSHOT
    3.  D_TEST_EXPECT_SNAPSHOT
*/

#ifndef DJINTERP_C_TEST_SNAPSHOT_H
#define DJINTERP_C_TEST_SNAPSHOT_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"  // framework root


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    D_TEST_SNAPSHOT_*
//------------------------------------------------------------------------------
// D_TEST_SNAPSHOT_CHECK
//   constant: the snapshot mode that only compares: a missing or differing
// snapshot fails the check. The default.
#define D_TEST_SNAPSHOT_CHECK      0

// D_TEST_SNAPSHOT_NEW
//   constant: a missing snapshot is written, and the check passes; one that
// differs fails it.
#define D_TEST_SNAPSHOT_NEW        1

// D_TEST_SNAPSHOT_PENDING
//   constant: a missing or differing snapshot is written beside, NAME.new,
// for review, and the check fails.
#define D_TEST_SNAPSHOT_PENDING    2

// D_TEST_SNAPSHOT_REWRITE
//   constant: a missing or differing snapshot is written in place, and the
// check fails as updated.
#define D_TEST_SNAPSHOT_REWRITE    3

// D_TEST_SNAPSHOT_RULES_MAX
//   constant: the most rules d_test_snapshot_redact keeps.
#define D_TEST_SNAPSHOT_RULES_MAX  32

// dj_test_suite
//   struct: test_suite.h's suite, opaque here.
struct dj_test_suite;

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

// 2.1    Checks
//------------------------------------------------------------------------------
/**
 * @brief Records one check that a text is its snapshot, as the run's mode
 *        says: compared, and written where missing or differing as the mode
 *        allows (D_TEST_SNAPSHOT_*).
 *
 * @param[in,out] _suite  the suite; `NULL` is the suite a spec run is in, or
 *                        the check sink installed.
 * @param[in]     _name   the snapshot's name, or `NULL` for the test's, with
 *                        -2, -3 for the second and third so named.
 * @param[in]     _text   the text, NUL-terminated; `NULL` fails the check.
 * @param[in]     _file   the check's source file, whose directory is {dir};
 *                        may be `NULL`, for ".".
 * @param[in]     _line   its line.
 * @return `true` when the text, redacted, is its snapshot, or a new one was
 *         written in the new mode; `false` otherwise.
 */
bool
d_test_suite_check_snapshot(
    struct dj_test_suite* _suite,
    const char*           _name,
    const char*           _text,
    const char*           _file,
    int                   _line
);

/**
 * @brief The snapshot mode a check made against a suite takes, for a writer
 *        of a suite's own that keeps expected texts in another form, as
 *        transcripts are kept (test_transcript.h).
 *
 * @param[in] _suite  the suite; `NULL` as for d_test_suite_check_snapshot.
 * @return D_TEST_SNAPSHOT_*: the suite's, or, with none, the default for
 *         checks made with no suite. The update mode is not folded in:
 *         d_test_suite_updating says it, and makes check a rewrite.
 */
int
d_test_suite_snapshot_mode(
    const struct dj_test_suite* _suite
);

/**
 * @brief Makes a snapshot's path from a template.
 *
 * @param[in]  _template  the template; `NULL` is the default,
 *                        D_CFG_TEST_SNAPSHOT_PATH. {dir}, {file}, {module},
 *                        {block}, {test} and {name} are replaced, each name
 *                        with any character a file name cannot hold made
 *                        '_'.
 * @param[in]  _file      the source file; may be `NULL`.
 * @param[in]  _module    the module's name; may be `NULL`.
 * @param[in]  _block     the block's name; may be `NULL`.
 * @param[in]  _test      the test's name; may be `NULL`.
 * @param[in]  _name      the snapshot's name; may be `NULL`, for the test's.
 * @param[out] _out       receives the path, terminated.
 * @param[in]  _size      its room.
 * @return the path's length, or 0 when it does not fit.
 */
size_t
d_test_snapshot_path(
    const char* _template,
    const char* _file,
    const char* _module,
    const char* _block,
    const char* _test,
    const char* _name,
    char*       _out,
    size_t      _size
);

// 2.2    Redaction
//------------------------------------------------------------------------------
/**
 * @brief Adds a rule every snapshot is redacted by, after the options'.
 *
 * @param[in] _pattern      the pattern; copied.
 * @param[in] _replacement  what replaces a match; copied; `NULL` for "".
 * @return `true` when kept; `false` for a `NULL` or empty pattern, no
 *         memory, or D_TEST_SNAPSHOT_RULES_MAX rules already.
 *
 * The rules are the whole process's: a worker thread's test beside others is
 * refused them, and fails, saying why (test_jobs.h).
 */
bool
d_test_snapshot_redact(
    const char* _pattern,
    const char* _replacement
);

/**
 * @brief Forgets the rules d_test_snapshot_redact added; refused, as it is,
 *        to a worker thread's test beside others.
 */
void
d_test_snapshot_redact_clear(void);

/**
 * @brief Redacts a text: the rules in `_rules` (the options' form), then
 *        those d_test_snapshot_redact added.
 *
 * @warning Allocates: free the result.
 *
 * @param[in] _text   the text; NUL-terminated.
 * @param[in] _rules  rules, "PATTERN=REPLACEMENT" separated by ';' or
 *                    newlines; may be `NULL`.
 * @return the redacted text, or `NULL` for a `NULL` text or no memory.
 */
char*
d_test_snapshot_redacted(
    const char* _text,
    const char* _rules
);

// 2.3    Defaults
//------------------------------------------------------------------------------
/**
 * @brief Sets the snapshot mode, template and rules for checks made with no
 *        suite, as the C++ face's runner does for its run.
 *
 * @param[in] _mode      D_TEST_SNAPSHOT_*.
 * @param[in] _template  the path's template, or `NULL` for the default; it
 *                       must outlive its use.
 * @param[in] _rules     the rules, or `NULL`; they must outlive their use.
 *
 * The defaults are the whole process's: a worker thread's test beside others
 * is refused them, and fails, saying why (test_jobs.h).
 */
void
d_test_suite_set_snapshot_default(
    int         _mode,
    const char* _template,
    const char* _rules
);

/**
 * @brief The snapshot mode for checks made with no suite.
 *
 * @return D_TEST_SNAPSHOT_*; it starts as D_CFG_TEST_SNAPSHOT.
 */
int
d_test_suite_snapshot_default(void);

/**
 * @brief The template for checks made with no suite; `NULL` is the
 *        default.
 *
 * @return the template, or `NULL`.
 */
const char*
d_test_suite_snapshot_path_default(void);

/**
 * @brief The rules for checks made with no suite; may be `NULL`.
 *
 * @return the rules, or `NULL`.
 */
const char*
d_test_suite_snapshot_redact_default(void);

D_EXTERN_C_END


//==============================================================================
// 3.  MACROS
//==============================================================================

// 3.1    D_TEST_CHECK_SNAPSHOT
//------------------------------------------------------------------------------
// D_TEST_CHECK_SNAPSHOT
//   macro: one snapshot check against _suite, named after its test; its
// value is whether it held.
#define D_TEST_CHECK_SNAPSHOT(_suite, _text)                                  \
    d_test_suite_check_snapshot((_suite),                                     \
                                NULL,                                         \
                                (_text),                                      \
                                __FILE__,                                     \
                                __LINE__)

// D_TEST_CHECK_SNAPSHOT_NAMED
//   macro: D_TEST_CHECK_SNAPSHOT with the snapshot's own name.
#define D_TEST_CHECK_SNAPSHOT_NAMED(_suite, _text, _name)                     \
    d_test_suite_check_snapshot((_suite),                                     \
                                (_name),                                      \
                                (_text),                                      \
                                __FILE__,                                     \
                                __LINE__)

// 3.2    D_TEST_REQUIRE_SNAPSHOT
//------------------------------------------------------------------------------
// D_TEST_REQUIRE_SNAPSHOT
//   macro: a snapshot check in a spec test that returns false from it when
// the check fails, as D_TEST_REQUIRE does.
#define D_TEST_REQUIRE_SNAPSHOT(_text)                                        \
    do                                                                        \
    {                                                                         \
        if (!d_test_suite_check_snapshot(NULL,                                \
                                         NULL,                                \
                                         (_text),                             \
                                         __FILE__,                            \
                                         __LINE__))                           \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    } while (0)

// D_TEST_REQUIRE_SNAPSHOT_NAMED
//   macro: D_TEST_REQUIRE_SNAPSHOT with the snapshot's own name.
#define D_TEST_REQUIRE_SNAPSHOT_NAMED(_text, _name)                           \
    do                                                                        \
    {                                                                         \
        if (!d_test_suite_check_snapshot(NULL,                                \
                                         (_name),                             \
                                         (_text),                             \
                                         __FILE__,                            \
                                         __LINE__))                           \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    } while (0)

// 3.3    D_TEST_EXPECT_SNAPSHOT
//------------------------------------------------------------------------------
// D_TEST_EXPECT_SNAPSHOT
//   macro: D_TEST_REQUIRE_SNAPSHOT that goes on after a failure, as
// D_TEST_EXPECT does. Its value is the check's result.
#define D_TEST_EXPECT_SNAPSHOT(_text)                                         \
    d_test_suite_check_snapshot(NULL,                                         \
                                NULL,                                         \
                                (_text),                                      \
                                __FILE__,                                     \
                                __LINE__)

// D_TEST_EXPECT_SNAPSHOT_NAMED
//   macro: D_TEST_EXPECT_SNAPSHOT with the snapshot's own name.
#define D_TEST_EXPECT_SNAPSHOT_NAMED(_text, _name)                            \
    d_test_suite_check_snapshot(NULL,                                         \
                                (_name),                                      \
                                (_text),                                      \
                                __FILE__,                                     \
                                __LINE__)


#endif  // DJINTERP_C_TEST_SNAPSHOT_H
