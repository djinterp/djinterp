/*******************************************************************************
* djinterp [text]                                ostream_template_refuse_tests.c
*
*   The template engine (c/text/ostream_template.h) built with the refusing
* UTF-8 knob, D_CFG_OSTREAM_TEMPLATE_UTF8_REFUSE, in DTest's C face
* (modules/test/c/test_suite.h). The leaf compiles the engine with the knob.
*
*   WHAT THIS PINS. Text that isn't valid UTF-8, written for JSON or XML, is
* refused whole: nothing of it reaches the stream, not even its quote or its
* padding, and the stream fails with D_OSTREAM_INVALID and EILSEQ. Valid text
* is written as under the default, and raw text and CSV pass every byte. A
* stream set to replace, or a value marked "!replace", overrides the knob.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/ostream_template_refuse_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.23
*******************************************************************************/

#include "./ostream_template_refuse_tests.h"  // corresponding header
// std
#include <errno.h>    // EILSEQ
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <string.h>   // strcmp, strlen
// djinterp
#include "../../../../inc/djinterp/c/text/ostream_template.h"  // the engine
#include "../../../../inc/djinterp/c/util/ostream/ostream.h"   // streams
#include "../../../../inc/djinterp/config/c/text/cfg_ostream_template.h"  // D_CFG_OSTREAM_TEMPLATE_UTF8
#include "../../../../inc/djinterp/config/cfg_common.h"        // D_CFG_NORM
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // dj_test_suite
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t

#if (D_CFG_NORM(D_CFG_OSTREAM_TEMPLATE_UTF8) !=                                \
     D_CFG_OSTREAM_TEMPLATE_UTF8_REFUSE)
    #error "this suite is built with D_CFG_OSTREAM_TEMPLATE_UTF8_REFUSE"
#endif

// D_TESTS_TEMPLATE_REFUSE_CHECK
//   macro: one check: counts it, and prints the expression and line on
// failure.
#define D_TESTS_TEMPLATE_REFUSE_CHECK(expr)                                    \
    d_tests_template_refuse_check(((expr) ? 1 : 0),                            \
                                  #expr,                                       \
                                  __LINE__)

// dj_internal_tests_template_refuse_suite
//   the suite being built, for the checks; set by
// d_tests_template_refuse_all.
static struct dj_test_suite* dj_internal_tests_template_refuse_suite;

/**
 * @brief Records one check against the open test.
 *
 * @param[in] _ok          the check's result; nonzero passes.
 * @param[in] _expression  the check's text, as written.
 * @param[in] _line        the line the check is on.
 * @return true if the check passed.
 */
static
bool
d_tests_template_refuse_check(
    int         _ok,
    const char* _expression,
    int         _line
)
{
    return d_test_suite_check(dj_internal_tests_template_refuse_suite,
                              (_ok != 0),
                              _expression,
                              __FILE__,
                              _line);
}

/**
 * @brief Opens a group's test, with its descriptor.
 *
 * @param[in] _name        the test's name.
 * @param[in] _descriptor  what the test checks.
 */
static
void
d_tests_template_refuse_open(
    const char* _name,
    const char* _descriptor
)
{
    (void)d_test_suite_test(dj_internal_tests_template_refuse_suite,
                            _name);
    (void)d_test_suite_describe(dj_internal_tests_template_refuse_suite,
                                _descriptor);

    return;
}

/**
 * @brief Writes one text value under a specification into a fixed stream that
 *        holds "[".
 *
 * @param[in]  _text      the value's text.
 * @param[in]  _spec      the specification's text.
 * @param[out] _out       the fixed stream's array.
 * @param[in]  _capacity  how many bytes _out holds.
 * @param[out] _status    receives the stream's status.
 * @param[out] _errno     receives the stream's errno.
 * @param[out] _written   receives how many bytes the stream took.
 *
 * "[" is written and flushed first, so the array holds "[" and its terminator.
 * A value that is refused leaves the array as the flush did, and the count at
 * 1: nothing of it, not even padding, reached the window.
 */
static
void
d_tests_template_refuse_write(
    const char* _text,
    const char* _spec,
    char*       _out,
    size_t      _capacity,
    int32_t*    _status,
    int32_t*    _errno,
    size_t*     _written
)
{
    const struct dj_ostream_value value = d_ostream_value_text(_text);

    struct dj_ostream_spec spec;  // filled before it is read
    (void)d_ostream_spec_parse(&spec,
                               _spec,
                               strlen(_spec));
    struct dj_ostream       os;  // filled before it is read
    struct dj_ostream_fixed fixed;  // filled before it is read
    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               _out,
                               _capacity,
                               1);
    (void)d_ostream_write(&os,
                          "[",
                          1u);
    (void)d_ostream_flush(&os);
    (void)d_ostream_write_value(&os,
                                &value,
                                &spec);

    *_status = d_ostream_status(&os);
    *_errno  = d_ostream_last_errno(&os);
    (void)d_ostream_close(&os);
    *_written = d_ostream_written(&os);

    return;
}

/*
d_tests_template_refuse_refused
  Tests that invalid UTF-8 bound for JSON or XML is refused under the refusing
knob.
  Tests the following:
  - invalid UTF-8 for JSON is refused: the array holds only what came
    before, the stream took no byte of it, and it fails with
    D_OSTREAM_INVALID and EILSEQ
  - with a width, no padding is written either
  - XML refuses the same way, a truncated sequence included
*/
static
void
d_tests_template_refuse_refused(void)
{
    int32_t status  = 0;
    int32_t error   = 0;
    size_t  written = 0u;

    d_tests_template_refuse_open("refused",
                                 "invalid UTF-8 for JSON or XML writes "
                                 "nothing and fails the stream");

    char out[64];  // filled before it is read
    d_tests_template_refuse_write("x\xFF\xC3y",
                                  "!json",
                                  out,
                                  sizeof(out),
                                  &status,
                                  &error,
                                  &written);
    D_TESTS_TEMPLATE_REFUSE_CHECK( (strcmp(out,
                                           "[") == 0) &&
                                   (written == 1u) );
    D_TESTS_TEMPLATE_REFUSE_CHECK( (status == D_OSTREAM_INVALID) &&
                                   (error == EILSEQ) );

    d_tests_template_refuse_write("\xC0\xAF",
                                  "!json:>8",
                                  out,
                                  sizeof(out),
                                  &status,
                                  &error,
                                  &written);
    D_TESTS_TEMPLATE_REFUSE_CHECK( (strcmp(out,
                                           "[") == 0)  &&
                                   (written == 1u)     &&
                                   (status == D_OSTREAM_INVALID) );

    d_tests_template_refuse_write("a<b\xE2\x82",
                                  "!xml",
                                  out,
                                  sizeof(out),
                                  &status,
                                  &error,
                                  &written);
    D_TESTS_TEMPLATE_REFUSE_CHECK( (strcmp(out,
                                           "[") == 0)             &&
                                   (written == 1u)                &&
                                   (status == D_OSTREAM_INVALID)  &&
                                   (error == EILSEQ) );

    return;
}

/*
d_tests_template_refuse_kept
  Tests what the refusing knob leaves as it was.
  Tests the following:
  - valid UTF-8 for JSON and XML is written as under the default
  - raw text and CSV pass invalid bytes through, and the stream stays well
*/
static
void
d_tests_template_refuse_kept(void)
{
    int32_t status  = 0;
    int32_t error   = 0;
    size_t  written = 0u;

    d_tests_template_refuse_open("kept",
                                 "valid text, and the conversions that carry "
                                 "any byte, are written");

    char out[64];  // filled before it is read
    d_tests_template_refuse_write("caf\xC3\xA9 \xF0\x9F\x98\x80",
                                  "!json",
                                  out,
                                  sizeof(out),
                                  &status,
                                  &error,
                                  &written);
    D_TESTS_TEMPLATE_REFUSE_CHECK(
        strcmp(out,
               "[\"caf\xC3\xA9 \xF0\x9F\x98\x80\"") == 0);
    D_TESTS_TEMPLATE_REFUSE_CHECK( (status == D_OSTREAM_OK) &&
                                   (written == strlen(out)) );

    d_tests_template_refuse_write("a&\xC3\xA9",
                                  "!xml",
                                  out,
                                  sizeof(out),
                                  &status,
                                  &error,
                                  &written);
    D_TESTS_TEMPLATE_REFUSE_CHECK( (strcmp(out,
                                           "[a&amp;\xC3\xA9") == 0) &&
                                   (status == D_OSTREAM_OK) );

    d_tests_template_refuse_write("x\xFFy",
                                  "!raw",
                                  out,
                                  sizeof(out),
                                  &status,
                                  &error,
                                  &written);
    D_TESTS_TEMPLATE_REFUSE_CHECK( (strcmp(out,
                                           "[x\xFFy") == 0) &&
                                   (status == D_OSTREAM_OK) );

    d_tests_template_refuse_write("x\xFFy",
                                  "!csv",
                                  out,
                                  sizeof(out),
                                  &status,
                                  &error,
                                  &written);
    D_TESTS_TEMPLATE_REFUSE_CHECK( (strcmp(out,
                                           "[x\xFFy") == 0) &&
                                   (status == D_OSTREAM_OK) );

    return;
}

/*
d_tests_template_refuse_overridden
  Tests that a value's and a stream's choice override the knob.
  Tests the following:
  - a value marked "!json!replace" is written with U+FFFD under the knob
  - a stream set to D_OSTREAM_UTF8_REPLACE writes every value so, and a
    value marked "!json!refuse" on it is still refused
*/
static
void
d_tests_template_refuse_overridden(void)
{
    const struct dj_ostream_value value   = d_ostream_value_text("x\xFFy");
    int32_t                       status  = 0;
    int32_t                       error   = 0;
    size_t                        written = 0u;

    d_tests_template_refuse_open("overridden",
                                 "the value's choice, then the stream's, win "
                                 "over the knob");

    char out[64];  // filled before it is read
    d_tests_template_refuse_write("x\xFFy",
                                  "!json!replace",
                                  out,
                                  sizeof(out),
                                  &status,
                                  &error,
                                  &written);
    D_TESTS_TEMPLATE_REFUSE_CHECK( (strcmp(out,
                                           "[\"x\xEF\xBF\xBDy\"") == 0) &&
                                   (status == D_OSTREAM_OK) );

    struct dj_ostream       os;  // filled before it is read
    struct dj_ostream_fixed fixed;  // filled before it is read
    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               out,
                               sizeof(out),
                               1);
    (void)d_ostream_set_utf8(&os,
                             D_OSTREAM_UTF8_REPLACE);
    struct dj_ostream_spec spec;  // filled before it is read
    (void)d_ostream_spec_parse(&spec,
                               "!xml",
                               4u);
    (void)d_ostream_write_value(&os,
                                &value,
                                &spec);
    D_TESTS_TEMPLATE_REFUSE_CHECK(d_ostream_is_ok(&os) == 1);
    (void)d_ostream_spec_parse(&spec,
                               "!json!refuse",
                               12u);
    (void)d_ostream_write_value(&os,
                                &value,
                                &spec);
    D_TESTS_TEMPLATE_REFUSE_CHECK( (d_ostream_status(&os) ==
                                    D_OSTREAM_INVALID) &&
                                   (d_ostream_last_errno(&os) == EILSEQ) );
    (void)d_ostream_close(&os);
    D_TESTS_TEMPLATE_REFUSE_CHECK(strcmp(out,
                                         "x\xEF\xBF\xBDy") == 0);

    return;
}

/*
d_tests_template_refuse_all
  Opens the module and its block, then runs every group, each as a test.
*/
void
d_tests_template_refuse_all(
    struct dj_test_suite* _suite
)
{
    dj_internal_tests_template_refuse_suite = _suite;

    (void)d_test_suite_module(_suite,
                              "ostream_template_refuse");
    (void)d_test_suite_describe(_suite,
                                "the template engine with the refusing UTF-8 "
                                "knob");
    (void)d_test_suite_block(_suite,
                             "ostream_template.h");

    d_tests_template_refuse_refused();
    d_tests_template_refuse_kept();
    d_tests_template_refuse_overridden();

    dj_internal_tests_template_refuse_suite = NULL;

    return;
}
