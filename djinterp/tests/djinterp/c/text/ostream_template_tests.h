/*******************************************************************************
* djinterp [text]                                       ostream_template_tests.h
*
* The template engine's suite in DTest's C face (modules/test/c/test_suite.h).
*   One entry point builds the module "ostream_template" imperatively: a
* block for ostream_template.h, with a test per group of checks. The groups
* are in ostream_template_tests.c, ostream_template_tests_json.c and
* ostream_template_tests_choices.c, which share the helpers below.
*
* TABLE OF CONTENTS
* =================
* 1.  ENTRY POINT
* 2.  SHARED
*     a.  checks and helpers (ostream_template_tests.c)
*     b.  JSON's groups (ostream_template_tests_json.c)
*     c.  the run's choices (ostream_template_tests_choices.c)
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/ostream_template_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ENTRY POINT
    -----------
2.  SHARED
    ------
*/

#ifndef DJINTERP_TESTS_C_TEXT_OSTREAM_TEMPLATE_TESTS_H
#define DJINTERP_TESTS_C_TEXT_OSTREAM_TEMPLATE_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
#include "../../../../inc/djinterp/c/text/ostream_template.h"    // values
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  ENTRY POINT
//==============================================================================

/**
 * @brief Builds and runs the module "ostream_template" in a suite.
 *
 * @param[in,out] _suite  the suite; its tests and checks are added to it.
 */
void
d_tests_template_all(
    struct dj_test_suite* _suite
);


//==============================================================================
// 2.  SHARED
//==============================================================================

// a.  checks and helpers (ostream_template_tests.c)

// D_TESTS_TEMPLATE_CHECK
//   macro: one check: counts it, and prints the expression, file and line
// on failure.
#define D_TESTS_TEMPLATE_CHECK(expr)                                           \
    d_tests_template_check(((expr) ? 1 : 0),                                   \
                           #expr,                                              \
                           __FILE__,                                           \
                           __LINE__)

// dj_tests_template_suite
//   the suite being built; set by d_tests_template_all.
extern struct dj_test_suite* dj_tests_template_suite;

/**
 * @brief Records one check against the open test, at the file and line of the
 *        macro that made it.
 *
 * @param[in] _ok          non-zero when the check passed.
 * @param[in] _expression  the check's text, as the macro wrote it.
 * @param[in] _file        the file the macro is in.
 * @param[in] _line        its line.
 * @return the check's result.
 */
bool
d_tests_template_check(
    int         _ok,
    const char* _expression,
    const char* _file,
    int         _line
);

/**
 * @brief Opens a group's test, with its descriptor.
 *
 * @param[in] _name        the test's name.
 * @param[in] _descriptor  what the test covers.
 */
void
d_tests_template_open(
    const char* _name,
    const char* _descriptor
);

/**
 * @brief Tests xorshift64*: a repeatable stream of random numbers.
 *
 * @return true if every check passed, else false.
 */
uint64_t
d_tests_template_next(void);

/**
 * @brief Writes one value with a specification's text into a buffer,
 *        NUL-terminated.
 *
 * @param[out] _buffer  the buffer.
 * @param[in]  _size    its size in bytes.
 * @param[in]  _value   the value.
 * @param[in]  _spec    the specification's text.
 * @return _buffer.
 */
const char*
d_tests_template_format(
    char*                   _buffer,
    size_t                  _size,
    struct dj_ostream_value _value,
    const char*             _spec
);

/**
 * @brief Whether a value formats as expected.
 *
 * @param[in] _value     the value.
 * @param[in] _spec      the specification's text.
 * @param[in] _expected  the text it should give.
 * @return 1 if it does, else 0.
 */
int
d_tests_template_is(
    struct dj_ostream_value _value,
    const char*             _spec,
    const char*             _expected
);

// b.  JSON's groups (ostream_template_tests_json.c)
/**
 * @brief Tests that a JSON real has the fewest digits that read back.
 */
void
d_tests_template_json_reals(void);

/**
 * @brief Tests random doubles as JSON, under three locales.
 */
void
d_tests_template_json_random(void);

/**
 * @brief Tests how invalid UTF-8 becomes U+FFFD in JSON.
 */
void
d_tests_template_json_utf8(void);

// c.  the run's choices (ostream_template_tests_choices.c)
/**
 * @brief Tests the "!replace" and "!refuse" choices.
 */
void
d_tests_template_utf8_choices(void);

/**
 * @brief Tests digit grouping against Python's format().
 */
void
d_tests_template_grouping(void);

/**
 * @brief Tests which specifications group, and which refuse to.
 */
void
d_tests_template_grouping_rules(void);

/**
 * @brief Tests the 'L' form with and without a grouping record.
 */
void
d_tests_template_locale_form(void);

/**
 * @brief Tests the grouping record a compiled template is rendered with.
 */
void
d_tests_template_grouping_run(void);

/**
 * @brief Tests d_ostream_grouping_init and d_ostream_grouping_set.
 */
void
d_tests_template_grouping_record(void);

/**
 * @brief Tests the log code tables of the stream and pack modules.
 */
void
d_tests_template_code_tables(void);

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEXT_OSTREAM_TEMPLATE_TESTS_H
