/*******************************************************************************
* djinterp [test.output]                    test_report_document_tests_content.c
*
* The content block of test_report_document_tests.h, and the suite's
* fixtures: the keys, the formatting, what a report binds, and the
* emitters through a plain renderer.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/output/test_report_document_tests_content.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.26
*******************************************************************************/

#include "./test_report_document_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // strcmp, strstr


//==============================================================================
// 1.  FIXTURES
//==============================================================================

/*
d_tests_report_doc_sample
  Builds the suite's report.
*/
bool
d_tests_report_doc_sample(
    struct dj_test_report* _report
)
{
    struct dj_test_report_module* module = NULL;  // the last one added
    struct dj_test_report_unit*   unit   = NULL;
    bool                          ok     = true;

    d_test_report_init(_report);

    ok = d_string_assign_cstr(&_report->title,
                              "Nightly");
    ok = ok && d_string_assign_cstr(&_report->author,
                                    "the build");
    ok = ok && d_string_assign_cstr(&_report->notes,
                                    "run on a quiet machine");

    // alpha: a unit of three checks, and an empty one; filled before beta is
    // added, which may move it
    module = d_test_report_add_module(_report,
                                      "alpha",
                                      "the first module");
    ok     = ok && (module != NULL);

    unit = (ok) ? d_test_report_module_add_unit(module,
                                                "arith",
                                                "sums and differences")
                : NULL;
    ok   = ok && (unit != NULL);
    ok   = ok && (d_test_report_unit_add_check_detail(unit,
                                                      "adds",
                                                      D_TEST_STATUS_PASSED,
                                                      "1 + 1 == 2",
                                                      "2",
                                                      "2") != NULL);
    ok   = ok && (d_test_report_unit_add_check_detail(unit,
                                                      "subtracts",
                                                      D_TEST_STATUS_FAILED,
                                                      NULL,
                                                      NULL,
                                                      NULL) != NULL);
    ok   = ok && (d_test_report_unit_add_check_detail(unit,
                                                      "divides",
                                                      D_TEST_STATUS_SKIPPED,
                                                      "x / 0",
                                                      NULL,
                                                      NULL) != NULL);
    ok   = ok && (d_test_report_module_add_unit(module,
                                                "empty",
                                                NULL) != NULL);

    // beta: one unit of a pending check
    module = d_test_report_add_module(_report,
                                      "beta",
                                      NULL);
    ok     = ok && (module != NULL);

    unit = (ok) ? d_test_report_module_add_unit(module,
                                                "later",
                                                NULL)
                : NULL;
    ok   = ok && (unit != NULL);
    ok   = ok && (d_test_report_unit_add_check_detail(unit,
                                                      "waits",
                                                      D_TEST_STATUS_PENDING,
                                                      "ready()",
                                                      "true",
                                                      "false") != NULL);

    return ok;
}

/*
d_tests_report_doc_plain
  Runs `_emit` against a plain renderer and copies its text.
*/
bool
d_tests_report_doc_plain(
    bool              (*_emit)(const struct dj_test_report*,
                               const struct dj_doc_renderer*),
    const struct dj_test_report* _report,
    struct dj_string*            _out
)
{
    struct dj_doc_plain_renderer plain;
    struct dj_doc_renderer       renderer;
    const char*                  text   = NULL;
    size_t                       length = 0;
    bool                         ok     = true;

    ok = (d_doc_plain_renderer_init(&plain,
                                    &renderer) != 0);
    ok = ok && (d_doc_render_begin_document(&renderer,
                                            NULL) != 0);
    ok = ok && _emit(_report,
                     &renderer);
    ok = ok && (d_doc_render_end_document(&renderer) != 0);

    text = d_doc_plain_renderer_text(&plain,
                                     &length);
    ok   = ok && d_string_assign_buffer(_out,
                                        text,
                                        length);

    d_doc_plain_renderer_free(&plain);

    return ok;
}

/*
d_internal_tests_report_doc_unit_0_0
  Emits the sample's first unit's table, as an emitter of the whole report.
*/
static bool
d_internal_tests_report_doc_unit_0_0(
    const struct dj_test_report*  _report,
    const struct dj_doc_renderer* _renderer
)
{
    return d_test_report_emit_unit_table(&_report->modules[0].units[0],
                                         _renderer);
}

/*
d_internal_tests_report_doc_module_0
  Emits the sample's first module's figures.
*/
static bool
d_internal_tests_report_doc_module_0(
    const struct dj_test_report*  _report,
    const struct dj_doc_renderer* _renderer
)
{
    return d_test_report_emit_module_summary(&_report->modules[0],
                                             _renderer);
}


//==============================================================================
// 2.  TESTS
//==============================================================================

/*
d_tests_test_report_document_keys
  The three keys, at small places and at the widest a size_t holds, and a
NULL buffer answered with NULL.
*/
bool
d_tests_test_report_document_keys(void)
{
    char key[D_TEST_REPORT_KEY_CAPACITY];

    D_TEST_REQUIRE(strcmp(d_test_report_key_run_summary(),
                          "run.summary") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_key_module_summary(0u,
                                                           key),
                          "module.0.summary") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_key_module_summary(12u,
                                                           key),
                          "module.12.summary") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_key_unit(3u,
                                                 40u,
                                                 key),
                          "unit.3.40") == 0);
    D_TEST_REQUIRE(d_test_report_key_unit(1u,
                                          2u,
                                          key) == key);

    // the widest places fit the capacity
    D_TEST_REQUIRE(d_test_report_key_unit((size_t)-1,
                                          (size_t)-1,
                                          key) == key);
    D_TEST_REQUIRE(strlen(key) < D_TEST_REPORT_KEY_CAPACITY);
    D_TEST_REQUIRE(strncmp(key,
                           "unit.",
                           5u) == 0);

    // no buffer
    D_TEST_REQUIRE(d_test_report_key_module_summary(0u,
                                                    NULL) == NULL);
    D_TEST_REQUIRE(d_test_report_key_unit(0u,
                                          0u,
                                          NULL) == NULL);

    return true;
}

/*
d_tests_test_report_document_formatting
  Each status's token and style, an unknown status's, and the tally at
zero and at the widest.
*/
bool
d_tests_test_report_document_formatting(void)
{
    char tally[D_TEST_REPORT_TALLY_CAPACITY];

    D_TEST_REQUIRE(strcmp(d_test_report_status_text(D_TEST_STATUS_PASSED),
                          "PASS") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_status_text(D_TEST_STATUS_FAILED),
                          "FAIL") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_status_text(D_TEST_STATUS_SKIPPED),
                          "SKIP") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_status_text(D_TEST_STATUS_PENDING),
                          ".....") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_status_text(D_TEST_STATUS_ERROR),
                          "ERROR") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_status_text((dj_test_status)99),
                          "?") == 0);

    D_TEST_REQUIRE(strcmp(d_test_report_status_style(D_TEST_STATUS_PASSED),
                          "verdict.pass") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_status_style(D_TEST_STATUS_FAILED),
                          "verdict.fail") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_status_style(D_TEST_STATUS_SKIPPED),
                          "verdict.skip") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_status_style(D_TEST_STATUS_PENDING),
                          "verdict.pend") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_status_style(D_TEST_STATUS_ERROR),
                          "verdict.error") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_status_style((dj_test_status)99),
                          "") == 0);

    D_TEST_REQUIRE(strcmp(d_test_report_tally_text(0u,
                                                   0u,
                                                   tally),
                          "0 / 0") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_tally_text(7u,
                                                   10u,
                                                   tally),
                          "7 / 10") == 0);
    D_TEST_REQUIRE(d_test_report_tally_text((size_t)-1,
                                            (size_t)-1,
                                            tally) == tally);
    D_TEST_REQUIRE(strlen(tally) < D_TEST_REPORT_TALLY_CAPACITY);
    D_TEST_REQUIRE(d_test_report_tally_text(1u,
                                            2u,
                                            NULL) == NULL);

    return true;
}

/*
d_tests_test_report_document_binding
  The sample binds the run's key, each module's and each unit's, and no
other: places out of range, a leading zero, a sign, a place too wide for a
size_t, a tail after the key, a key cut short. Resolving an unbound key
emits nothing and says so; a bound one says it found it.
*/
bool
d_tests_test_report_document_binding(void)
{
    static const char* const misses[] =
    {
        "", "run", "run.summary ", "module.2.summary", "module.0",
        "module.0.summaryx", "module.00.summary", "module.+0.summary",
        "module.-0.summary", "module..summary",
        "module.99999999999999999999999.summary", "unit.0.2", "unit.0.3",
        "unit.1.1", "unit.2.0", "unit.01.0", "unit.0.01", "unit.0.",
        "unit.0", "unit..0", "unit.0.0.", "unit.0.0x", "unit. 0.0",
        "UNIT.0.0", "unit.0.99999999999999999999999"
    };
    struct dj_test_report        report;
    struct dj_doc_plain_renderer plain;
    struct dj_doc_renderer       renderer;
    char                         key[D_TEST_REPORT_KEY_CAPACITY];
    size_t                       length = 0;
    size_t                       i      = 0;
    bool                         found  = true;

    D_TEST_REQUIRE(d_tests_report_doc_sample(&report));
    D_TEST_REQUIRE(d_doc_plain_renderer_init(&plain,
                                             &renderer) != 0);

    // every key the report gives
    D_TEST_REQUIRE(d_test_report_binds_content(&report,
                                               "run.summary"));
    D_TEST_REQUIRE(d_test_report_binds_content(
                       &report,
                       d_test_report_key_module_summary(0u,
                                                        key)));
    D_TEST_REQUIRE(d_test_report_binds_content(
                       &report,
                       d_test_report_key_module_summary(1u,
                                                        key)));
    D_TEST_REQUIRE(d_test_report_binds_content(&report,
                                               d_test_report_key_unit(0u,
                                                                      0u,
                                                                      key)));
    D_TEST_REQUIRE(d_test_report_binds_content(&report,
                                               d_test_report_key_unit(0u,
                                                                      1u,
                                                                      key)));
    D_TEST_REQUIRE(d_test_report_binds_content(&report,
                                               d_test_report_key_unit(1u,
                                                                      0u,
                                                                      key)));

    // and none it does not
    for (i = 0; i < (sizeof(misses) / sizeof(misses[0])); ++i)
    {
        D_TEST_REQUIRE(!d_test_report_binds_content(&report,
                                                    misses[i]));
        D_TEST_REQUIRE(d_test_report_resolve_content(&report,
                                                     misses[i],
                                                     &renderer,
                                                     &found));
        D_TEST_REQUIRE(!found);
    }

    // an unbound key emitted nothing
    (void)d_doc_plain_renderer_text(&plain,
                                    &length);
    D_TEST_REQUIRE(length == 0u);

    // a bound one is found, and emits
    D_TEST_REQUIRE(d_test_report_resolve_content(&report,
                                                 "unit.1.0",
                                                 &renderer,
                                                 &found));
    D_TEST_REQUIRE(found);
    D_TEST_REQUIRE(strstr(d_doc_plain_renderer_text(&plain,
                                                    &length),
                          "ready()") != NULL);
    D_TEST_REQUIRE(d_test_report_resolve_content(&report,
                                                 "run.summary",
                                                 &renderer,
                                                 NULL));

    // NULLs
    D_TEST_REQUIRE(!d_test_report_binds_content(NULL,
                                                "run.summary"));
    D_TEST_REQUIRE(!d_test_report_binds_content(&report,
                                                NULL));
    found = true;
    D_TEST_REQUIRE(!d_test_report_resolve_content(&report,
                                                  "run.summary",
                                                  NULL,
                                                  &found));
    D_TEST_REQUIRE(!found);
    D_TEST_REQUIRE(!d_test_report_resolve_content(NULL,
                                                  "run.summary",
                                                  &renderer,
                                                  NULL));

    d_doc_plain_renderer_free(&plain);
    d_test_report_free(&report);

    return true;
}

/*
d_tests_test_report_document_emitters
  A unit's table holds its header, each check's token, place and texts, a
check with no expression shown by its description; a module's figures and
the run's figures, its verdict and its notes. NULL arguments are refused.
*/
bool
d_tests_test_report_document_emitters(void)
{
    struct dj_test_report report;
    struct dj_string      text = { 0u, NULL, 0u };
    const char*           t    = NULL;

    D_TEST_REQUIRE(d_tests_report_doc_sample(&report));

    // a unit's table
    D_TEST_REQUIRE(d_tests_report_doc_plain(
                       &d_internal_tests_report_doc_unit_0_0,
                       &report,
                       &text));
    t = d_test_report_text(&text);
    D_TEST_REQUIRE(strstr(t,
                          "sums and differences") != NULL);
    D_TEST_REQUIRE(strstr(t,
                          "RESULT") != NULL);
    D_TEST_REQUIRE(strstr(t,
                          "ASSERTION") != NULL);
    D_TEST_REQUIRE(strstr(t,
                          "1 + 1 == 2") != NULL);
    D_TEST_REQUIRE(strstr(t,
                          "FAIL") != NULL);
    D_TEST_REQUIRE(strstr(t,
                          "subtracts") != NULL);
    D_TEST_REQUIRE(strstr(t,
                          "divides") == NULL);
    D_TEST_REQUIRE(strstr(t,
                          "x / 0") != NULL);
    D_TEST_REQUIRE(strstr(t,
                          "SKIP") != NULL);

    // a module's figures
    D_TEST_REQUIRE(d_tests_report_doc_plain(
                       &d_internal_tests_report_doc_module_0,
                       &report,
                       &text));
    t = d_test_report_text(&text);
    D_TEST_REQUIRE(strstr(t,
                          "the first module") != NULL);
    D_TEST_REQUIRE(strstr(t,
                          "Tests") != NULL);
    D_TEST_REQUIRE(strstr(t,
                          "1 / 3") != NULL);

    // the run's figures
    D_TEST_REQUIRE(d_tests_report_doc_plain(&d_test_report_emit_run_summary,
                                            &report,
                                            &text));
    t = d_test_report_text(&text);
    D_TEST_REQUIRE(strstr(t,
                          "Modules") != NULL);
    D_TEST_REQUIRE(strstr(t,
                          "1 / 4") != NULL);
    D_TEST_REQUIRE(strstr(t,
                          "FAILED") != NULL);
    D_TEST_REQUIRE(strstr(t,
                          "run on a quiet machine") != NULL);

    // NULLs
    D_TEST_REQUIRE(!d_test_report_emit_unit_table(NULL,
                                                  NULL));
    D_TEST_REQUIRE(!d_test_report_emit_module_summary(&report.modules[0],
                                                      NULL));
    D_TEST_REQUIRE(!d_test_report_emit_run_summary(NULL,
                                                   NULL));

    d_string_free_contents(&text);
    d_test_report_free(&report);

    return true;
}
