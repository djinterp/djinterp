/*******************************************************************************
* djinterp [test]                                                 test_pattern.h
*
* Patterns: a text checked against a script of directives, as LLVM's
* FileCheck checks one, where an exact snapshot would churn on addresses,
* times or order. The text is any a test has: what it captured (test_suite.h,
* d_test_captured), a file, or a string; so are the patterns.
*   A line of the patterns holding the prefix, CHECK by default, then a
* colon, is a directive, wherever it stands in the line, so patterns may sit
* in a source file's comments; every other line is passed over. The rest of
* the line after the colon, its spaces trimmed, is the directive's pattern:
*   - CHECK: the first match at or after the last match's end;
*   - CHECK-NEXT: one on the line right after the last match's;
*   - CHECK-SAME: one on the last match's own line, after it;
*   - CHECK-EMPTY: the line after the last match's is empty (no pattern);
*   - CHECK-NOT: no match between the last match and the next one, or the
*     text's end;
*   - CHECK-DAG: a run of them matching in any order after the last match,
*     no two of their matches overlapping; the next directive goes on after
*     the run's farthest;
*   - CHECK-COUNT-n: n matches, each after the one before;
*   - CHECK-LABEL: found first, in order, cutting the text into pieces;
*     the directives after a label keep to the piece it begins.
*   A pattern matches within one line. Its text matches itself, a run of
* spaces and tabs any run of them unless the options make spaces strict;
* {{regex}} is a POSIX extended regular expression (c/util/dregex.h), which
* ends at the first }}; [[NAME:regex]] matches as the regex does, which
* ends at the first ]] outside its brackets, and defines NAME as what it
* matched; [[NAME]] matches what NAME holds, for the directives after it.
* A name starts with a letter or _, then letters, digits and _.
*   A failure says which directive failed, by its line in the patterns,
* where its search began in the text, and the line nearest what it wanted:
* the check shows that line beneath it, beside the directive as written.
* Patterns that cannot be read as patterns fail the check, saying why. The
* functions are djinterp_c_test_text's, a library of its own, so that a
* program that matches no pattern links no regular expressions through DTest.
*   C++11 and later have a matcher too (cpp/test_pattern.hpp):
* D_TEST_EXPECT_MATCH(text, matches_patterns(patterns)).
*
* HOW TO USE
* ----------
*     D_TEST_REQUIRE(d_test_capture(D_TEST_STDOUT));
*     print_ports(&router);
*     D_TEST_EXPECT_MATCHES(d_test_captured(D_TEST_STDOUT),
*                           d_test_text_cstr("CHECK: ports: [[N:[0-9]+]]\n"
*                                            "CHECK-NEXT: eth0 up\n"
*                                            "CHECK-NOT: down\n"
*                                            "CHECK: [[N]] up"));
*     D_TEST_EXPECT_MATCHES(d_test_text_file("router.log"),
*                           d_test_text_file("router.chk"));
*
* OPTIONS
* -------
*   A check's own, dj_test_pattern_options (test_pattern_options.h): the
* prefix, strict spaces, whole lines; d_test_pattern_options_init fills them
* from the knobs.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_PATTERN_PREFIX, _STRICT, _WHOLE_LINES and _VARIABLES
* (cfg_test_pattern.h): the options' defaults, and the room for variables.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_pattern.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  D_TEST_PATTERN_* directives
    2.  D_TEST_PATTERN_* outcomes
2.  TYPES
    -----
    1.  dj_test_pattern_result
3.  FUNCTIONS
    ---------
    1.  Matching
    2.  Checks
4.  MACROS
    ------
    1.  D_TEST_CHECK_MATCHES
    2.  D_TEST_EXPECT_MATCHES
    3.  D_TEST_REQUIRE_MATCHES
*/

#ifndef DJINTERP_C_TEST_PATTERN_H
#define DJINTERP_C_TEST_PATTERN_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"     // framework root
#include "./test_compare.h"          // D_INTERNAL_TEST_REQUIRED
#include "./test_pattern_options.h"  // dj_test_pattern_options
#include "./test_suite.h"            // dj_test_text


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    D_TEST_PATTERN_* directives
//------------------------------------------------------------------------------
// D_TEST_PATTERN_NONE
//   constant: no directive, as a result names when the patterns failed as a
// whole, or a text could not be had.
#define D_TEST_PATTERN_NONE   (-1)

// D_TEST_PATTERN_CHECK
//   constant: CHECK, the first match after the last.
#define D_TEST_PATTERN_CHECK  0

// D_TEST_PATTERN_NEXT
//   constant: CHECK-NEXT, a match on the next line.
#define D_TEST_PATTERN_NEXT   1

// D_TEST_PATTERN_SAME
//   constant: CHECK-SAME, a match on the same line.
#define D_TEST_PATTERN_SAME   2

// D_TEST_PATTERN_NOT
//   constant: CHECK-NOT, no match before the next.
#define D_TEST_PATTERN_NOT    3

// D_TEST_PATTERN_DAG
//   constant: CHECK-DAG, a match in any order with its run.
#define D_TEST_PATTERN_DAG    4

// D_TEST_PATTERN_EMPTY
//   constant: CHECK-EMPTY, an empty next line.
#define D_TEST_PATTERN_EMPTY  5

// D_TEST_PATTERN_COUNT
//   constant: CHECK-COUNT-n, n matches.
#define D_TEST_PATTERN_COUNT  6

// D_TEST_PATTERN_LABEL
//   constant: CHECK-LABEL, a match that cuts the text.
#define D_TEST_PATTERN_LABEL  7

// 1.2    D_TEST_PATTERN_* outcomes
//------------------------------------------------------------------------------
// D_TEST_PATTERN_HELD
//   constant: every directive held.
#define D_TEST_PATTERN_HELD       0

// D_TEST_PATTERN_FAILED
//   constant: a directive did not hold in the text.
#define D_TEST_PATTERN_FAILED     1

// D_TEST_PATTERN_BAD
//   constant: the patterns could not be read as patterns.
#define D_TEST_PATTERN_BAD        2

// D_TEST_PATTERN_NO_TEXT
//   constant: the text or the patterns could not be had: no text, or a
// file that could not be read.
#define D_TEST_PATTERN_NO_TEXT    3

// D_TEST_PATTERN_NO_MEMORY
//   constant: memory ran out.
#define D_TEST_PATTERN_NO_MEMORY  4

// D_TEST_PATTERN_WHY_SIZE
//   constant: the room for a result's words, NUL included.
#define D_TEST_PATTERN_WHY_SIZE   240


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    dj_test_pattern_result
//------------------------------------------------------------------------------
// dj_test_pattern_result
//   struct: how a text met its patterns. Lines count from 1; 0 is none.
struct dj_test_pattern_result
{
    int    outcome;       // D_TEST_PATTERN_HELD to _NO_MEMORY
    int    kind;          // the directive that failed, or D_TEST_PATTERN_NONE
    size_t pattern_line;  // its line in the patterns
    size_t from_line;     // the text's line its search began on
    size_t found_line;    // where it matched when that was the fault
    size_t near_line;     // the text's line nearest what it wanted
    size_t held;          // how many directives held
    char   why[D_TEST_PATTERN_WHY_SIZE];  // the fault in words; "" if none
};

D_EXTERN_C_BEGIN


//==============================================================================
// 3.  FUNCTIONS
//==============================================================================

// 3.1    Matching
//------------------------------------------------------------------------------
/**
 * @brief Whether a text meets its patterns; records nothing.
 *
 * @param[in]  _text              the text; may be `NULL` when its length is
 *                                0.
 * @param[in]  _text_length       its length in bytes.
 * @param[in]  _patterns          the patterns; may be `NULL` when their
 *                                length is 0.
 * @param[in]  _patterns_length   their length in bytes.
 * @param[in]  _options           how to read them; `NULL` is the knobs'.
 * @param[out] _result            how it went; may be `NULL`.
 * @return `true` when every directive held.
 *
 * A line ends at a newline, a carriage return before it dropped. Patterns
 * with no directive, an unknown one (PREFIX-WORD: for a WORD not listed), a
 * NEXT, SAME or EMPTY with no match before it, an empty pattern (but
 * EMPTY's, which must be empty), a COUNT of 0, a label that defines or uses
 * a variable, a variable used before it is defined, a regex dregex cannot
 * compile, or {{ or [[ unclosed are D_TEST_PATTERN_BAD.
 */
bool
d_test_pattern_match(
    const char*                           _text,
    size_t                                _text_length,
    const char*                           _patterns,
    size_t                                _patterns_length,
    const struct dj_test_pattern_options* _options,
    struct dj_test_pattern_result*        _result
);

/**
 * @brief A directive's name with its prefix, as its result's words say it:
 *        "CHECK-NEXT" for D_TEST_PATTERN_NEXT and "CHECK".
 *
 * @param[in]  _kind    D_TEST_PATTERN_CHECK to _LABEL.
 * @param[in]  _prefix  the prefix; `NULL` is the knob's.
 * @param[in]  _count   COUNT's n, which its name holds.
 * @param[out] _buffer  receives the name, cut to fit, NUL-terminated.
 * @param[in]  _size    the buffer's size; at least 1.
 * @return `_buffer`, or "" for a kind not listed.
 */
const char*
d_test_pattern_name(
    int         _kind,
    const char* _prefix,
    size_t      _count,
    char*       _buffer,
    size_t      _size
);

// 3.2    Checks
//------------------------------------------------------------------------------
/**
 * @brief Records a check that a text meets its patterns, in `_suite`, or,
 *        given `NULL`, in the suite being run or the check sink installed.
 *
 * @param[in,out] _suite          the suite, or `NULL`.
 * @param[in]     _name           what the check calls the text; `NULL` is
 *                                `_text_text`.
 * @param[in]     _text           the text: bytes, a file or none.
 * @param[in]     _patterns       the patterns, the same.
 * @param[in]     _options        how to read them; `NULL` is the knobs'.
 * @param[in]     _text_text      `_text` as written.
 * @param[in]     _patterns_text  `_patterns` as written.
 * @param[in]     _file           the source file; may be `NULL`.
 * @param[in]     _line           the source line.
 * @return whether every directive held.
 *
 * A failure's text says the fault; beneath it, the text's line nearest what
 * the directive wanted, or where it matched when that was the fault, beside
 * the directive as written. A file is read as the text checks read one,
 * past any fault a test armed.
 */
bool
d_test_pattern_check(
    struct dj_test_suite*                 _suite,
    const char*                           _name,
    struct dj_test_text                   _text,
    struct dj_test_text                   _patterns,
    const struct dj_test_pattern_options* _options,
    const char*                           _text_text,
    const char*                           _patterns_text,
    const char*                           _file,
    int                                   _line
);

D_EXTERN_C_END


//==============================================================================
// 4.  MACROS
//==============================================================================

// 4.1    D_TEST_CHECK_MATCHES
//------------------------------------------------------------------------------
// D_TEST_CHECK_MATCHES
//   macro: a check against _suite that the text _actual, a dj_test_text,
// meets the patterns _patterns, another; _name names the text, or NULL.
#define D_TEST_CHECK_MATCHES(_suite, _name, _actual, _patterns)                \
    d_test_pattern_check((_suite),                                             \
                         (_name),                                              \
                         (_actual),                                            \
                         (_patterns),                                          \
                         NULL,                                                 \
                         #_actual,                                             \
                         #_patterns,                                           \
                         __FILE__,                                             \
                         __LINE__)

// D_TEST_CHECK_MATCHES_WITH
//   macro: D_TEST_CHECK_MATCHES with a check's options, a pointer to
// dj_test_pattern_options.
#define D_TEST_CHECK_MATCHES_WITH(_suite, _name, _actual, _patterns,           \
                                  _options)                                    \
    d_test_pattern_check((_suite),                                             \
                         (_name),                                              \
                         (_actual),                                            \
                         (_patterns),                                          \
                         (_options),                                           \
                         #_actual,                                             \
                         #_patterns,                                           \
                         __FILE__,                                             \
                         __LINE__)

// 4.2    D_TEST_EXPECT_MATCHES
//------------------------------------------------------------------------------
// D_TEST_EXPECT_MATCHES
//   macro: D_TEST_CHECK_MATCHES in a spec test, going on after a failure.
#define D_TEST_EXPECT_MATCHES(_actual, _patterns)                              \
    D_TEST_CHECK_MATCHES(NULL,                                                 \
                         NULL,                                                 \
                         _actual,                                              \
                         _patterns)

// D_TEST_EXPECT_MATCHES_WITH
//   macro: D_TEST_EXPECT_MATCHES with a check's options.
#define D_TEST_EXPECT_MATCHES_WITH(_actual, _patterns, _options)               \
    D_TEST_CHECK_MATCHES_WITH(NULL,                                            \
                              NULL,                                            \
                              _actual,                                         \
                              _patterns,                                       \
                              _options)

// 4.3    D_TEST_REQUIRE_MATCHES
//------------------------------------------------------------------------------
// D_TEST_REQUIRE_MATCHES
//   macro: D_TEST_EXPECT_MATCHES, returning false from the test when it
// fails.
#define D_TEST_REQUIRE_MATCHES(_actual, _patterns)                             \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_MATCHES(_actual,                    \
                                                   _patterns))

// D_TEST_REQUIRE_MATCHES_WITH
//   macro: D_TEST_REQUIRE_MATCHES with a check's options.
#define D_TEST_REQUIRE_MATCHES_WITH(_actual, _patterns, _options)              \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_MATCHES_WITH(_actual,               \
                                                        _patterns,             \
                                                        _options))


#endif  // DJINTERP_C_TEST_PATTERN_H
