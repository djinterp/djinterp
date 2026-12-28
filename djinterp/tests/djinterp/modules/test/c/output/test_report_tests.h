/*******************************************************************************
* djinterp [test.output]                                     test_report_tests.h
*
* The suite of DTest's C report model, test_report.h: the verdicts and how
* they fold, the check, the unit, the module and the report with their
* tallies, the pass rates, and the file names.
*   The interesting behaviour is in the degenerate cases and how they rise
* through the three folds (checks into a unit, units into a module, modules
* into a run): an empty unit, a skipped check, a pending unit, a counted row
* that failed more than it made. The C++ face's suite has the same cases;
* its parity block holds the two faces to one model.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/output/test_report_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Verdicts
    2.  The model
    3.  Text
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_TEST_REPORT_TESTS_H
#define DJINTERP_TESTS_C_TEST_REPORT_TESTS_H 1

// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../../inc/djinterp/modules/test/c/output/test_report.h"  // the model


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Verdicts
//------------------------------------------------------------------------------

bool
d_tests_test_report_verdict_words(void);

bool
d_tests_test_report_verdict_counts(void);

// 1.2    The model
//------------------------------------------------------------------------------

bool
d_tests_test_report_check_rows(void);

bool
d_tests_test_report_check_said(void);

bool
d_tests_test_report_unit_derives(void);

bool
d_tests_test_report_unit_pins(void);

bool
d_tests_test_report_unit_tallies(void);

bool
d_tests_test_report_module_tallies(void);

bool
d_tests_test_report_report_tallies(void);

bool
d_tests_test_report_null_arguments(void);

// 1.3    Text
//------------------------------------------------------------------------------

bool
d_tests_test_report_rates(void);

bool
d_tests_test_report_file_names(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------

#ifdef DTEST_SPEC_MODE

// dj_internal_tests_test_report_verdict_rows
//   constant: the verdicts block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_report_verdict_rows[] =
{
    D_TEST_CASE(d_tests_test_report_verdict_words,
                "each verdict's word; any other value reads EMPTY; only passed "
                "passes"),
    D_TEST_CASE(d_tests_test_report_verdict_counts,
                "counts fold empty, then failed (errors too), then pending, "
                "then passed")
};

// dj_internal_tests_test_report_model_rows
//   constant: the model block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_report_model_rows[] =
{
    D_TEST_CASE(d_tests_test_report_check_rows,
                "a check's texts and status; a row's checks made, passed and "
                "failed"),
    D_TEST_CASE(d_tests_test_report_check_said,
                "what a check said, in order, a NUL kept; freed to empty"),
    D_TEST_CASE(d_tests_test_report_unit_derives,
                "a unit's verdict follows its checks, derived again on every "
                "add"),
    D_TEST_CASE(d_tests_test_report_unit_pins,
                "a pinned verdict holds; one assigned is derived again on the "
                "next add"),
    D_TEST_CASE(d_tests_test_report_unit_tallies,
                "a unit's tallies over counted rows; a check taken whole; "
                "results"),
    D_TEST_CASE(d_tests_test_report_module_tallies,
                "a module's units and checks; pending is failed, empty "
                "neither"),
    D_TEST_CASE(d_tests_test_report_report_tallies,
                "a run's tallies; an empty module counts failed; the exit "
                "code"),
    D_TEST_CASE(d_tests_test_report_null_arguments,
                "every call takes NULL without harm and answers as its "
                "contract says")
};

// dj_internal_tests_test_report_text_rows
//   constant: the text block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_report_text_rows[] =
{
    D_TEST_CASE(d_tests_test_report_rates,
                "pass rates to two places, never dividing by zero; ratios; "
                "appended"),
    D_TEST_CASE(d_tests_test_report_file_names,
                "every placeholder once; name and title cleaned; text never "
                "re-read")
};

// dj_internal_tests_test_report_blocks
//   constant: the suite's blocks.
static const struct dj_test_block_spec dj_internal_tests_test_report_blocks[] =
{
    { "verdicts",
      "the verdicts and how counts fold into one",
      dj_internal_tests_test_report_verdict_rows,
      sizeof(dj_internal_tests_test_report_verdict_rows) /
          sizeof(dj_internal_tests_test_report_verdict_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "model",
      "the check, the unit, the module and the report",
      dj_internal_tests_test_report_model_rows,
      sizeof(dj_internal_tests_test_report_model_rows) /
          sizeof(dj_internal_tests_test_report_model_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "text",
      "the pass rates, the ratios and the file names",
      dj_internal_tests_test_report_text_rows,
      sizeof(dj_internal_tests_test_report_text_rows) /
          sizeof(dj_internal_tests_test_report_text_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL }
};

// dj_internal_tests_test_report_module
//   constant: the suite.
static const struct dj_test_module_spec dj_internal_tests_test_report_module =
{
    "test_report",
    "test.output: DTest's C report model",
    dj_internal_tests_test_report_blocks,
    sizeof(dj_internal_tests_test_report_blocks) /
        sizeof(dj_internal_tests_test_report_blocks[0]),
    NULL,
    NULL,
    NULL
};

// d_tests_test_report_spec
//   function: the suite's module spec, for the runner.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_test_report_spec(void)
{
    return &dj_internal_tests_test_report_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEST_REPORT_TESTS_H
