/*******************************************************************************
* djinterp [desc]                                                    test_desc.c
*
*   desc's describers of DTest's C types: a run's summary and options, and
* a module's, a block's and a test's spec. For each, its plan, its reader,
* its units and its field list, and for a module's and a block's spec the
* contents a level down; and the layout rows as this library was built. A
* describer reads fields only, so this unit calls none of DTest's
* functions.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/of/test_desc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/c/desc/of/test_desc.h"  // corresponding header

// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // stderr, stdout
#include <string.h>  // strcmp
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t

#if D_INTERNAL_DESC_OF_TEST


//==============================================================================
// 1.  THE SUMMARY
//==============================================================================

// D_TEST_DESC_SUM_PASSED
//   constant: the summary's passed, DTest's verdict, field 0 of its field list.
#define D_TEST_DESC_SUM_PASSED  0u

// D_TEST_DESC_SUM_TESTS
//   constant: the summary's tests run, field 1 of its field list.
#define D_TEST_DESC_SUM_TESTS  1u

// D_TEST_DESC_SUM_TESTS_PASSED
//   constant: the summary's tests passed, field 2 of its field list.
#define D_TEST_DESC_SUM_TESTS_PASSED  2u

// D_TEST_DESC_SUM_TESTS_FAILED
//   constant: the summary's tests failed, field 3 of its field list.
#define D_TEST_DESC_SUM_TESTS_FAILED  3u

// D_TEST_DESC_SUM_TESTS_SKIPPED
//   constant: the summary's tests skipped, field 4 of its field list.
#define D_TEST_DESC_SUM_TESTS_SKIPPED  4u

// D_TEST_DESC_SUM_TESTS_NOT_RUN
//   constant: the summary's tests not run, the run having stopped first, field
// 5 of its field list.
#define D_TEST_DESC_SUM_TESTS_NOT_RUN  5u

// D_TEST_DESC_SUM_CHECKS
//   constant: the summary's checks, field 6 of its field list.
#define D_TEST_DESC_SUM_CHECKS  6u

// D_TEST_DESC_SUM_CHECKS_FAILED
//   constant: the summary's checks failed, field 7 of its field list.
#define D_TEST_DESC_SUM_CHECKS_FAILED  7u

// D_TEST_DESC_SUM_CHECKS_UPDATED
//   constant: the summary's expected texts rewritten, field 8 of its field
// list.
#define D_TEST_DESC_SUM_CHECKS_UPDATED  8u

// D_TEST_DESC_SUM_MODULES
//   constant: the summary's modules, field 9 of its field list.
#define D_TEST_DESC_SUM_MODULES  9u

// D_TEST_DESC_SUM_ELAPSED_NS
//   constant: the summary's time taken, in nanoseconds, field 10 of its field
// list.
#define D_TEST_DESC_SUM_ELAPSED_NS  10u

// D_TEST_DESC_SUM_IF_PASSING
//   constant: the summary's plan bit for a run that passed, at the line.
#define D_TEST_DESC_SUM_IF_PASSING  (1u << 0)

// D_TEST_DESC_SUM_IF_FAILING
//   constant: the summary's plan bit for a run that failed, as DTest's verdict
// has it, at the line.
#define D_TEST_DESC_SUM_IF_FAILING  (1u << 1)

// D_TEST_DESC_SUM_IF_EMPTY
//   constant: the summary's plan bit for a run with no test, at the line.
#define D_TEST_DESC_SUM_IF_EMPTY  (1u << 2)

// D_TEST_DESC_SUM_IF_SKIPPED
//   constant: the summary's plan bit for a run that skipped a test, at the
// sentence.
#define D_TEST_DESC_SUM_IF_SKIPPED  (1u << 3)

// D_TEST_DESC_SUM_IF_FAILURES
//   constant: the summary's plan bit for a run that failed a test or a check,
// at the sentence.
#define D_TEST_DESC_SUM_IF_FAILURES  (1u << 4)

// D_TEST_DESC_SUM_IF_STOPPED
//   constant: the summary's plan bit for a run that stopped with tests not run,
// at the sentence.
#define D_TEST_DESC_SUM_IF_STOPPED  (1u << 5)

// D_TEST_DESC_SUM_IF_UPDATED
//   constant: the summary's plan bit for a run that rewrote an expected text,
// at the sentence.
#define D_TEST_DESC_SUM_IF_UPDATED  (1u << 6)

/**
 * @brief Whether a run failed a test or a check.
 *
 * @param[in] _summary  the run's summary.
 * @return 1 when a test or a check failed; else 0.
 */
static
int
d_internal_test_desc_failed(
    const struct dj_test_summary* _summary
)
{
    return ( (_summary->tests_failed != 0u) ||
             (_summary->checks_failed != 0u) ) ? 1 : 0;
}

/**
 * @brief Whether a run failed, as DTest's verdict has it: a failed test or
 *        check, or a test the run stopped before (test_suite.h, 2.2.1).
 *
 * @note A run with no test fails too, but is told as empty.
 *
 * @param[in] _summary  the run's summary.
 * @return 1 when the run failed; else 0.
 */
static
int
d_internal_test_desc_failing(
    const struct dj_test_summary* _summary
)
{
    return ( (d_internal_test_desc_failed(_summary) != 0) ||
             (_summary->tests_not_run != 0u) ) ? 1 : 0;
}

/**
 * @brief A summary's plan: passing, failing or empty at the line; the
 *        failures, a stop, the skips and the texts rewritten at the sentence.
 *
 * @param[in] _object  the summary described.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring.
 */
static
uint32_t
d_internal_test_desc_summary_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_test_summary* summary =
        (const struct dj_test_summary*)_object;
    uint32_t bits = 0u;

    // at the line: failing, empty or passing
    if (_ring >= D_DESC_RING_LINE)
    {
        // a test failing
        if (d_internal_test_desc_failing(summary) != 0)
        {
            bits |= D_TEST_DESC_SUM_IF_FAILING;
        }
        else
        {
            bits |= (summary->tests == 0u) ? D_TEST_DESC_SUM_IF_EMPTY
                                           : D_TEST_DESC_SUM_IF_PASSING;
        }
    }

    // at the sentence: failures, and tests not run
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        bits |= (d_internal_test_desc_failed(summary) != 0)
                    ? D_TEST_DESC_SUM_IF_FAILURES : 0u;
        bits |= (summary->tests_not_run != 0u)
                    ? D_TEST_DESC_SUM_IF_STOPPED : 0u;
        bits |= (summary->tests_skipped != 0u)
                    ? D_TEST_DESC_SUM_IF_SKIPPED : 0u;
        bits |= (summary->checks_updated != 0u)
                    ? D_TEST_DESC_SUM_IF_UPDATED : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of a summary's fields.
 *
 * @note Passed is DTest's verdict: no test or check failed, none left unrun,
 *       and at least one test; the tests passed are those neither failed,
 *       skipped nor left unrun; an untimed run's time is none.
 *
 * @param[in] _object  the summary described.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_test_desc_summary_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_test_summary* summary =
        (const struct dj_test_summary*)_object;
    size_t settled = summary->tests_failed + summary->tests_skipped +
                     summary->tests_not_run;

    // the field, by its number
    switch (_field)
    {
        case D_TEST_DESC_SUM_PASSED:
            return d_ostream_value_bool(
                       ( (d_internal_test_desc_failing(summary) == 0) &&
                         (summary->tests != 0u) ) ? 1 : 0);
        case D_TEST_DESC_SUM_TESTS:
            return d_ostream_value_size(summary->tests);
        case D_TEST_DESC_SUM_TESTS_PASSED:
            return d_ostream_value_size((summary->tests > settled)
                                            ? (summary->tests - settled)
                                            : 0u);
        case D_TEST_DESC_SUM_TESTS_FAILED:
            return d_ostream_value_size(summary->tests_failed);
        case D_TEST_DESC_SUM_TESTS_SKIPPED:
            return d_ostream_value_size(summary->tests_skipped);
        case D_TEST_DESC_SUM_TESTS_NOT_RUN:
            return d_ostream_value_size(summary->tests_not_run);
        case D_TEST_DESC_SUM_CHECKS:
            return d_ostream_value_size(summary->checks);
        case D_TEST_DESC_SUM_CHECKS_FAILED:
            return d_ostream_value_size(summary->checks_failed);
        case D_TEST_DESC_SUM_CHECKS_UPDATED:
            return d_ostream_value_size(summary->checks_updated);
        case D_TEST_DESC_SUM_MODULES:
            return d_ostream_value_size(summary->modules);
        case D_TEST_DESC_SUM_ELAPSED_NS:
            return (summary->elapsed_ns > 0.0)
                       ? d_ostream_value_real(summary->elapsed_ns)
                       : d_ostream_value_none();
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_test_desc_ops_passing[] =
    { D_DESC_T("passing"), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_failing[] =
    { D_DESC_T("failing"), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_empty[] =
    { D_DESC_T("empty"), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_tests[] =
    { D_DESC_F(D_TEST_DESC_SUM_TESTS), D_DESC_T(" test"), D_DESC_PL,
      D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_checks[] =
    { D_DESC_F(D_TEST_DESC_SUM_CHECKS), D_DESC_T(" check"), D_DESC_PL,
      D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, HEALTH)
static const struct dj_desc_op dj_internal_test_desc_ops_failures[] =
    { D_DESC_T("Its failures: "), D_DESC_F(D_TEST_DESC_SUM_TESTS_FAILED),
      D_DESC_T(" test"), D_DESC_PL, D_DESC_T(" and "),
      D_DESC_F(D_TEST_DESC_SUM_CHECKS_FAILED), D_DESC_T(" check"),
      D_DESC_PL, D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, HEALTH)
static const struct dj_desc_op dj_internal_test_desc_ops_stopped[] =
    { D_DESC_T("It stopped early, with "),
      D_DESC_F(D_TEST_DESC_SUM_TESTS_NOT_RUN), D_DESC_T(" test"), D_DESC_PL,
      D_DESC_T(" not run."), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, STATE)
static const struct dj_desc_op dj_internal_test_desc_ops_skipped[] =
    { D_DESC_T("It skipped "), D_DESC_F(D_TEST_DESC_SUM_TESTS_SKIPPED),
      D_DESC_T(" test"), D_DESC_PL, D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_updated[] =
    { D_DESC_T("It rewrote "), D_DESC_F(D_TEST_DESC_SUM_CHECKS_UPDATED),
      D_DESC_T(" expected text"), D_DESC_PL, D_DESC_T("."), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, COST)
static const struct dj_desc_op dj_internal_test_desc_ops_modules[] =
    { D_DESC_T("It opened "), D_DESC_F(D_TEST_DESC_SUM_MODULES),
      D_DESC_T(" module"), D_DESC_PL, D_DESC_T("."), D_DESC_END };
#endif
static const struct dj_desc_op dj_internal_test_desc_ops_summary[] =
    { D_DESC_T("test summary"), D_DESC_END };

static const struct dj_desc_unit dj_internal_test_desc_summary_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_TEST_DESC_SUM_IF_PASSING,
                0u,
                dj_internal_test_desc_ops_passing),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_TEST_DESC_SUM_IF_FAILING,
                0u,
                dj_internal_test_desc_ops_failing),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_TEST_DESC_SUM_IF_EMPTY,
                0u,
                dj_internal_test_desc_ops_empty),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_test_desc_ops_summary),
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                0u,
                D_TEST_DESC_SUM_IF_EMPTY,
                dj_internal_test_desc_ops_tests),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                0u,
                D_TEST_DESC_SUM_IF_EMPTY,
                dj_internal_test_desc_ops_checks),
#endif
#if D_DESC_BUILT(SENTENCE, HEALTH)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_HEALTH,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_SUM_IF_FAILURES,
                0u,
                dj_internal_test_desc_ops_failures),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_HEALTH,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_SUM_IF_STOPPED,
                0u,
                dj_internal_test_desc_ops_stopped),
#endif
#if D_DESC_BUILT(SENTENCE, STATE)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_SUM_IF_SKIPPED,
                0u,
                dj_internal_test_desc_ops_skipped),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_SUM_IF_UPDATED,
                0u,
                dj_internal_test_desc_ops_updated),
#endif
#if D_DESC_BUILT(DETAILED, COST)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_COST,
                D_DESC_SLOT_REMARK,
                0u,
                D_TEST_DESC_SUM_IF_EMPTY,
                dj_internal_test_desc_ops_modules),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_test_desc_summary_fields[] =
{
    D_DESC_FIELD("passed",
                 "passed",
                 D_DESC_LAYER_HEALTH,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("tests",
                 "tests",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("tests_passed",
                 "tests passed",
                 D_DESC_LAYER_STATE,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("tests_failed",
                 "tests failed",
                 D_DESC_LAYER_HEALTH,
                 0u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("tests_skipped",
                 "tests skipped",
                 D_DESC_LAYER_STATE,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("tests_not_run",
                 "tests not run",
                 D_DESC_LAYER_HEALTH,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("checks",
                 "checks",
                 D_DESC_LAYER_STATE,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("checks_failed",
                 "checks failed",
                 D_DESC_LAYER_HEALTH,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("checks_updated",
                 "expected texts rewritten",
                 D_DESC_LAYER_STATE,
                 1u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("modules",
                 "modules",
                 D_DESC_LAYER_COST,
                 2u,
                 D_DESC_TRUTH_OBSERVED),
    D_DESC_FIELD("elapsed_ns",
                 "time, in nanoseconds",
                 D_DESC_LAYER_COST,
                 2u,
                 D_DESC_TRUTH_OBSERVED)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_test_summary =
{
    "test_summary",
    "test summary",
    D_DESC_UNITS_TABLE(dj_internal_test_desc_summary_units),
    D_DESC_FIELDS_TABLE(dj_internal_test_desc_summary_fields),
    d_internal_test_desc_summary_plan,
    d_internal_test_desc_summary_read,
    NULL
};


//==============================================================================
// 2.  THE OPTIONS
//==============================================================================

// D_TEST_DESC_OPT_SHOW
//   constant: the options' show, what a run lists, field 0 of their field list.
#define D_TEST_DESC_OPT_SHOW  0u

// D_TEST_DESC_OPT_TABLE
//   constant: the options' table, field 1 of their field list.
#define D_TEST_DESC_OPT_TABLE  1u

// D_TEST_DESC_OPT_COLOR
//   constant: the options' color, field 2 of their field list.
#define D_TEST_DESC_OPT_COLOR  2u

// D_TEST_DESC_OPT_FILTER
//   constant: the options' filter, field 3 of their field list.
#define D_TEST_DESC_OPT_FILTER  3u

// D_TEST_DESC_OPT_STREAM
//   constant: the options' stream, where the report goes, field 4 of their
// field list.
#define D_TEST_DESC_OPT_STREAM  4u

// D_TEST_DESC_OPT_OUTPUT
//   constant: the options' output file, field 5 of their field list.
#define D_TEST_DESC_OPT_OUTPUT  5u

// D_TEST_DESC_OPT_TIMING
//   constant: the options' timing, field 6 of their field list.
#define D_TEST_DESC_OPT_TIMING  6u

// D_TEST_DESC_OPT_TIME_UNIT
//   constant: the options' time unit, field 7 of their field list.
#define D_TEST_DESC_OPT_TIME_UNIT  7u

// D_TEST_DESC_OPT_STOP
//   constant: the options' stop_on_failure, field 8 of their field list.
#define D_TEST_DESC_OPT_STOP  8u

// D_TEST_DESC_OPT_MAX_FAILURES
//   constant: the options' max_failures, field 9 of their field list.
#define D_TEST_DESC_OPT_MAX_FAILURES  9u

// D_TEST_DESC_OPT_REPEAT
//   constant: the options' repeat, field 10 of their field list.
#define D_TEST_DESC_OPT_REPEAT  10u

// D_TEST_DESC_OPT_REPEAT_UNTIL
//   constant: the options' repeat_until, field 11 of their field list.
#define D_TEST_DESC_OPT_REPEAT_UNTIL  11u

// D_TEST_DESC_OPT_UPDATE
//   constant: the options' update, whether expected texts are rewritten, field
// 12 of their field list.
#define D_TEST_DESC_OPT_UPDATE  12u

// D_TEST_DESC_OPT_IF_FILTER
//   constant: the options' plan bit for a filter, at the line.
#define D_TEST_DESC_OPT_IF_FILTER  (1u << 0)

// D_TEST_DESC_OPT_IF_FAILURES
//   constant: the options' plan bit for a run that lists its failures, at the
// sentence.
#define D_TEST_DESC_OPT_IF_FAILURES  (1u << 1)

// D_TEST_DESC_OPT_IF_TESTS
//   constant: the options' plan bit for a run that lists its tests, at the
// sentence.
#define D_TEST_DESC_OPT_IF_TESTS  (1u << 2)

// D_TEST_DESC_OPT_IF_CHECKS
//   constant: the options' plan bit for a run that lists its checks, at the
// sentence.
#define D_TEST_DESC_OPT_IF_CHECKS  (1u << 3)

// D_TEST_DESC_OPT_IF_NO_TABLE
//   constant: the options' plan bit for a run without its results table, at the
// sentence.
#define D_TEST_DESC_OPT_IF_NO_TABLE  (1u << 4)

// D_TEST_DESC_OPT_IF_STDERR
//   constant: the options' plan bit for a report to stderr, at the detail.
#define D_TEST_DESC_OPT_IF_STDERR  (1u << 5)

// D_TEST_DESC_OPT_IF_OTHER
//   constant: the options' plan bit for a report to another stream of the
// caller's, at the detail.
#define D_TEST_DESC_OPT_IF_OTHER  (1u << 6)

// D_TEST_DESC_OPT_IF_OSTREAM
//   constant: the options' plan bit for a report to an ostream of the caller's,
// at the detail.
#define D_TEST_DESC_OPT_IF_OSTREAM  (1u << 7)

// D_TEST_DESC_OPT_IF_FILE
//   constant: the options' plan bit for a report to a file the run opens, at
// the detail.
#define D_TEST_DESC_OPT_IF_FILE  (1u << 8)

// D_TEST_DESC_OPT_IF_NONE
//   constant: the options' plan bit for a run that writes no report, at the
// detail.
#define D_TEST_DESC_OPT_IF_NONE  (1u << 9)

// D_TEST_DESC_OPT_IF_TIMED
//   constant: the options' plan bit for a timed run, at the sentence.
#define D_TEST_DESC_OPT_IF_TIMED  (1u << 10)

// D_TEST_DESC_OPT_IF_STOP
//   constant: the options' plan bit for a run that stops after its first
// failing test, at the sentence.
#define D_TEST_DESC_OPT_IF_STOP  (1u << 11)

// D_TEST_DESC_OPT_IF_MAX
//   constant: the options' plan bit for a run that stops after max_failures, at
// the sentence.
#define D_TEST_DESC_OPT_IF_MAX  (1u << 12)

// D_TEST_DESC_OPT_IF_REPEAT
//   constant: the options' plan bit for a run repeated a number of times, at
// the sentence.
#define D_TEST_DESC_OPT_IF_REPEAT  (1u << 13)

// D_TEST_DESC_OPT_IF_UNTIL_FAILURE
//   constant: the options' plan bit for a run repeated until a failure, at the
// sentence.
#define D_TEST_DESC_OPT_IF_UNTIL_FAILURE  (1u << 14)

// D_TEST_DESC_OPT_IF_UPDATE
//   constant: the options' plan bit for a run that rewrites expected texts, at
// the sentence.
#define D_TEST_DESC_OPT_IF_UPDATE  (1u << 15)

// D_TEST_DESC_OPT_IF_ELSEWHERE
//   constant: the options' plan bits for a report anywhere but stdout; the
// stdout unit is shown unless one is set.
#define D_TEST_DESC_OPT_IF_ELSEWHERE      (D_TEST_DESC_OPT_IF_STDERR  |        \
                                           D_TEST_DESC_OPT_IF_OTHER   |        \
                                           D_TEST_DESC_OPT_IF_OSTREAM |        \
                                           D_TEST_DESC_OPT_IF_FILE    |        \
                                           D_TEST_DESC_OPT_IF_NONE)

// what a run lists, by D_TEST_SUITE_SHOW_*
static const char* const dj_internal_test_desc_show_keys[] =
{
    "failures", "tests", "checks"
};

// whether the report is in color, by D_TEST_SUITE_COLOR_*: auto colors it
// where DTest finds a terminal
static const char* const dj_internal_test_desc_color_keys[] =
{
    "auto", "always", "never"
};

D_STATIC_ASSERT(( (D_TEST_SUITE_COLOR_AUTO == 0)    &&
                  (D_TEST_SUITE_COLOR_ALWAYS == 1)  &&
                  (D_TEST_SUITE_COLOR_NEVER == 2) ),
                "test_desc: dj_internal_test_desc_color_keys follows "
                "D_TEST_SUITE_COLOR_*'s order");

// the unit a timed run gives its times in, by D_TEST_SUITE_TIME_*, in
// DTest's own words (--time-unit)
static const char* const dj_internal_test_desc_time_keys[] =
{
    "ns", "us", "ms", "s", "auto"
};

D_STATIC_ASSERT(( (D_TEST_SUITE_TIME_NS == 0)  &&
                  (D_TEST_SUITE_TIME_US == 1)  &&
                  (D_TEST_SUITE_TIME_MS == 2)  &&
                  (D_TEST_SUITE_TIME_S == 3)   &&
                  (D_TEST_SUITE_TIME_AUTO == 4) ),
                "test_desc: dj_internal_test_desc_time_keys follows "
                "D_TEST_SUITE_TIME_*'s order");

// when a repeated run stops, by D_TEST_SUITE_REPEAT_*, in DTest's own words
// (--repeat-until)
static const char* const dj_internal_test_desc_until_keys[] =
{
    "all", "failure"
};

D_STATIC_ASSERT(( (D_TEST_SUITE_REPEAT_ALL == 0) &&
                  (D_TEST_SUITE_REPEAT_UNTIL_FAILURE == 1) ),
                "test_desc: dj_internal_test_desc_until_keys follows "
                "D_TEST_SUITE_REPEAT_*'s order");

/**
 * @brief A key from a table, by a setting's value.
 *
 * @param[in] _keys   the table of keys.
 * @param[in] _count  the keys in the table.
 * @param[in] _value  the setting's value, the key's index.
 * @return the key as a text stream value; none past the table.
 */
static
struct dj_ostream_value
d_internal_test_desc_key(
    const char* const* _keys,
    size_t             _count,
    int                _value
)
{
    return ( (_value >= 0) &&
             ((size_t)_value < _count) )
               ? d_ostream_value_text(_keys[_value])
               : d_ostream_value_none();
}

/**
 * @brief Where a run writes, in DTest's order (test_suite.h, 2.2.1).
 *
 * @note An output by name first: no report for D_TEST_SUITE_OUTPUT_NONE, else
 *       a file the run opens; then an ostream of the caller's; then the
 *       stream, stderr or another of the caller's; else stdout.
 *
 * @param[in] _options  the run's options.
 * @return 0 for stdout, 1 stderr, 2 another stream of the caller's, 3 an
 *         ostream of the caller's, 4 a file the run opens, 5 no report.
 */
static
unsigned
d_internal_test_desc_stream(
    const struct dj_test_suite_options* _options
)
{
    // an output named: none, or a file
    if (_options->output != NULL)
    {
        return (strcmp(_options->output,
                       D_TEST_SUITE_OUTPUT_NONE) == 0)
                   ? 5u : 4u;
    }

    // an ostream
    if (_options->ostream != NULL)
    {
        return 3u;
    }

    // no stream, or stdout
    if ( (_options->stream == NULL) ||
         (_options->stream == stdout) )
    {
        return 0u;
    }

    return (_options->stream == stderr) ? 1u : 2u;
}

/**
 * @brief The run's settings at the sentence: timed; a stop after the first
 *        failing test, or else after max_failures; repeated, and until a
 *        failure; updating.
 *
 * @param[in] _options  the run's options.
 * @return the settings' plan bits, D_TEST_DESC_OPT_IF_*.
 */
static
uint32_t
d_internal_test_desc_options_settings(
    const struct dj_test_suite_options* _options
)
{
    uint32_t bits = 0u;

    bits |= (_options->timing) ? D_TEST_DESC_OPT_IF_TIMED : 0u;

    // a stop after the first failure
    if (_options->stop_on_failure)
    {
        bits |= D_TEST_DESC_OPT_IF_STOP;
    }
    else if (_options->max_failures != 0u)
    {
        bits |= D_TEST_DESC_OPT_IF_MAX;
    }

    // repeated: until a failure, or a count
    if (_options->repeat > 1u)
    {
        bits |= (_options->repeat_until == D_TEST_SUITE_REPEAT_UNTIL_FAILURE)
                    ? D_TEST_DESC_OPT_IF_UNTIL_FAILURE
                    : D_TEST_DESC_OPT_IF_REPEAT;
    }

    bits |= (_options->update) ? D_TEST_DESC_OPT_IF_UPDATE : 0u;

    return bits;
}

/**
 * @brief The options' plan: the filter at the line; what is listed, the table
 *        and the run's settings at the sentence; the stream at the detail.
 *
 * @param[in] _object  the options described.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring.
 */
static
uint32_t
d_internal_test_desc_options_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_test_suite_options* options =
        (const struct dj_test_suite_options*)_object;
    uint32_t bits = 0u;

    // at the line: a filter, where there is one
    if ( (_ring >= D_DESC_RING_LINE)  &&
         (options->filter != NULL)    &&
         (options->filter[0] != '\0') )
    {
        bits |= D_TEST_DESC_OPT_IF_FILTER;
    }

    // at the sentence: what it shows, its table, its settings
    if (_ring >= D_DESC_RING_SENTENCE)
    {
        bits |= (options->show == D_TEST_SUITE_SHOW_FAILURES)
                    ? D_TEST_DESC_OPT_IF_FAILURES : 0u;
        bits |= (options->show == D_TEST_SUITE_SHOW_TESTS)
                    ? D_TEST_DESC_OPT_IF_TESTS : 0u;
        bits |= (options->show == D_TEST_SUITE_SHOW_CHECKS)
                    ? D_TEST_DESC_OPT_IF_CHECKS : 0u;
        bits |= (!options->table) ? D_TEST_DESC_OPT_IF_NO_TABLE : 0u;
        bits |= d_internal_test_desc_options_settings(options);
    }

    // in detail: where it writes
    if (_ring >= D_DESC_RING_DETAILED)
    {
        unsigned stream = d_internal_test_desc_stream(options);

        bits  |= (stream == 1u) ? D_TEST_DESC_OPT_IF_STDERR : 0u;
        bits  |= (stream == 2u) ? D_TEST_DESC_OPT_IF_OTHER : 0u;
        bits  |= (stream == 3u) ? D_TEST_DESC_OPT_IF_OSTREAM : 0u;
        bits  |= (stream == 4u) ? D_TEST_DESC_OPT_IF_FILE : 0u;
        bits  |= (stream == 5u) ? D_TEST_DESC_OPT_IF_NONE : 0u;
    }

    return bits;
}

/**
 * @brief Reads one of the options' fields.
 *
 * @note A show, a color, a time unit or a repeat_until past DTest's constants,
 *       an empty filter, an output that names no file, and a max_failures of
 *       0, no limit, are none. The stream is where the run writes, by DTest's
 *       order.
 *
 * @param[in] _object  the options described.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_test_desc_options_read(
    const void* _object,
    uint32_t    _field
)
{
    static const char* const streams[] =
    {
        "stdout", "stderr", "other", "ostream", "file", "none"
    };
    const struct dj_test_suite_options* options =
        (const struct dj_test_suite_options*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_TEST_DESC_OPT_SHOW:
            return ( (options->show >= 0) &&
                     (options->show <= 2) )
                       ? d_ostream_value_text(
                             dj_internal_test_desc_show_keys[options->show])
                       : d_ostream_value_none();
        case D_TEST_DESC_OPT_TABLE:
            return d_ostream_value_bool(options->table ? 1 : 0);
        case D_TEST_DESC_OPT_COLOR:
            return d_internal_test_desc_key(dj_internal_test_desc_color_keys,
                                            3u,
                                            (int)options->color);
        case D_TEST_DESC_OPT_FILTER:
            return ( (options->filter != NULL) &&
                     (options->filter[0] != '\0') )
                       ? d_ostream_value_text(options->filter)
                       : d_ostream_value_none();
        case D_TEST_DESC_OPT_STREAM:
            return d_ostream_value_text(
                       streams[d_internal_test_desc_stream(options)]);
        case D_TEST_DESC_OPT_OUTPUT:
            return (d_internal_test_desc_stream(options) == 4u)
                       ? d_ostream_value_text(options->output)
                       : d_ostream_value_none();
        case D_TEST_DESC_OPT_TIMING:
            return d_ostream_value_bool(options->timing ? 1 : 0);
        case D_TEST_DESC_OPT_TIME_UNIT:
            return d_internal_test_desc_key(dj_internal_test_desc_time_keys,
                                            5u,
                                            options->time_unit);
        case D_TEST_DESC_OPT_STOP:
            return d_ostream_value_bool(options->stop_on_failure ? 1 : 0);
        case D_TEST_DESC_OPT_MAX_FAILURES:
            return (options->max_failures != 0u)
                       ? d_ostream_value_size(options->max_failures)
                       : d_ostream_value_none();
        case D_TEST_DESC_OPT_REPEAT:
            return d_ostream_value_size(options->repeat);
        case D_TEST_DESC_OPT_REPEAT_UNTIL:
            return d_internal_test_desc_key(dj_internal_test_desc_until_keys,
                                            2u,
                                            options->repeat_until);
        case D_TEST_DESC_OPT_UPDATE:
            return d_ostream_value_bool(options->update ? 1 : 0);
        default:
            return d_ostream_value_none();
    }
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
#if D_DESC_BUILT(LINE, POLICY)
static const struct dj_desc_op dj_internal_test_desc_ops_filter[] =
    { D_DESC_T("for the tests whose path holds "),
      D_DESC_F(D_TEST_DESC_OPT_FILTER), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
static const struct dj_desc_op dj_internal_test_desc_ops_list_failures[] =
    { D_DESC_T("It lists failures only."), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_list_tests[] =
    { D_DESC_T("It lists every test."), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_list_checks[] =
    { D_DESC_T("It lists every check."), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_no_table[] =
    { D_DESC_T("It prints no results table."), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_timed[] =
    { D_DESC_T("It times each test."), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_stop[] =
    { D_DESC_T("It stops after the first failing test."), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_max[] =
    { D_DESC_T("It stops after "), D_DESC_F(D_TEST_DESC_OPT_MAX_FAILURES),
      D_DESC_T(" failing test"), D_DESC_PL, D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_repeat[] =
    { D_DESC_T("It runs "), D_DESC_F(D_TEST_DESC_OPT_REPEAT),
      D_DESC_T(" times."), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_until_failure[] =
    { D_DESC_T("It runs up to "), D_DESC_F(D_TEST_DESC_OPT_REPEAT),
      D_DESC_T(" times, and stops after a run with a failure."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_update[] =
    { D_DESC_T("It rewrites a failing check's expected text in its file."),
      D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, PROVENANCE)
static const struct dj_desc_op dj_internal_test_desc_ops_stdout[] =
    { D_DESC_T("It writes to stdout."), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_stderr[] =
    { D_DESC_T("It writes to stderr."), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_other[] =
    { D_DESC_T("It writes to a stream of the caller's."), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_ostream[] =
    { D_DESC_T("It writes to an output stream of the caller's."),
      D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_file[] =
    { D_DESC_T("It writes to the file "), D_DESC_F(D_TEST_DESC_OPT_OUTPUT),
      D_DESC_T("."), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_none[] =
    { D_DESC_T("It writes no report."), D_DESC_END };
#endif
static const struct dj_desc_op dj_internal_test_desc_ops_options[] =
    { D_DESC_T("test run's options"), D_DESC_END };

static const struct dj_desc_unit dj_internal_test_desc_options_units[] =
{
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_test_desc_ops_options),
#if D_DESC_BUILT(LINE, POLICY)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_COMPLEMENT,
                D_TEST_DESC_OPT_IF_FILTER,
                0u,
                dj_internal_test_desc_ops_filter),
#endif
#if D_DESC_BUILT(SENTENCE, POLICY)
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_OPT_IF_FAILURES,
                0u,
                dj_internal_test_desc_ops_list_failures),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_OPT_IF_TESTS,
                0u,
                dj_internal_test_desc_ops_list_tests),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_OPT_IF_CHECKS,
                0u,
                dj_internal_test_desc_ops_list_checks),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_OPT_IF_NO_TABLE,
                0u,
                dj_internal_test_desc_ops_no_table),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_OPT_IF_TIMED,
                0u,
                dj_internal_test_desc_ops_timed),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_OPT_IF_STOP,
                0u,
                dj_internal_test_desc_ops_stop),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_OPT_IF_MAX,
                0u,
                dj_internal_test_desc_ops_max),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_OPT_IF_REPEAT,
                0u,
                dj_internal_test_desc_ops_repeat),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_OPT_IF_UNTIL_FAILURE,
                0u,
                dj_internal_test_desc_ops_until_failure),
    D_DESC_UNIT(D_DESC_RING_SENTENCE,
                D_DESC_LAYER_POLICY,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_OPT_IF_UPDATE,
                0u,
                dj_internal_test_desc_ops_update),
#endif
#if D_DESC_BUILT(DETAILED, PROVENANCE)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_PROVENANCE,
                D_DESC_SLOT_REMARK,
                0u,
                D_TEST_DESC_OPT_IF_ELSEWHERE,
                dj_internal_test_desc_ops_stdout),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_PROVENANCE,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_OPT_IF_STDERR,
                0u,
                dj_internal_test_desc_ops_stderr),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_PROVENANCE,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_OPT_IF_OTHER,
                0u,
                dj_internal_test_desc_ops_other),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_PROVENANCE,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_OPT_IF_OSTREAM,
                0u,
                dj_internal_test_desc_ops_ostream),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_PROVENANCE,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_OPT_IF_FILE,
                0u,
                dj_internal_test_desc_ops_file),
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_PROVENANCE,
                D_DESC_SLOT_REMARK,
                D_TEST_DESC_OPT_IF_NONE,
                0u,
                dj_internal_test_desc_ops_none),
#endif
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_test_desc_options_fields[] =
{
    D_DESC_FIELD("show",
                 "lists",
                 D_DESC_LAYER_POLICY,
                 0u,
                 D_DESC_TRUTH_RUN_TIME),
    D_DESC_FIELD("table",
                 "results table",
                 D_DESC_LAYER_POLICY,
                 1u,
                 D_DESC_TRUTH_RUN_TIME),
    D_DESC_FIELD("color",
                 "color",
                 D_DESC_LAYER_POLICY,
                 3u,
                 D_DESC_TRUTH_RUN_TIME),
    D_DESC_FIELD("filter",
                 "filter",
                 D_DESC_LAYER_POLICY,
                 1u,
                 D_DESC_TRUTH_RUN_TIME),
    D_DESC_FIELD("stream",
                 "writes to",
                 D_DESC_LAYER_PROVENANCE,
                 2u,
                 D_DESC_TRUTH_RUN_TIME),
    D_DESC_FIELD("output",
                 "output file",
                 D_DESC_LAYER_PROVENANCE,
                 2u,
                 D_DESC_TRUTH_RUN_TIME),
    D_DESC_FIELD("timing",
                 "timed",
                 D_DESC_LAYER_POLICY,
                 1u,
                 D_DESC_TRUTH_RUN_TIME),
    D_DESC_FIELD("time_unit",
                 "time unit",
                 D_DESC_LAYER_POLICY,
                 3u,
                 D_DESC_TRUTH_RUN_TIME),
    D_DESC_FIELD("stop_on_failure",
                 "stops at a failure",
                 D_DESC_LAYER_POLICY,
                 1u,
                 D_DESC_TRUTH_RUN_TIME),
    D_DESC_FIELD("max_failures",
                 "failures before it stops",
                 D_DESC_LAYER_POLICY,
                 1u,
                 D_DESC_TRUTH_RUN_TIME),
    D_DESC_FIELD("repeat",
                 "runs",
                 D_DESC_LAYER_POLICY,
                 1u,
                 D_DESC_TRUTH_RUN_TIME),
    D_DESC_FIELD("repeat_until",
                 "repeats until",
                 D_DESC_LAYER_POLICY,
                 2u,
                 D_DESC_TRUTH_RUN_TIME),
    D_DESC_FIELD("update",
                 "rewrites expected texts",
                 D_DESC_LAYER_POLICY,
                 1u,
                 D_DESC_TRUTH_RUN_TIME)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_test_suite_options =
{
    "test_options",
    "test run's options",
    D_DESC_UNITS_TABLE(dj_internal_test_desc_options_units),
    D_DESC_FIELDS_TABLE(dj_internal_test_desc_options_fields),
    d_internal_test_desc_options_plan,
    d_internal_test_desc_options_read,
    NULL
};


//==============================================================================
// 3.  THE SPECS
//==============================================================================
// A module's, a block's and a test's spec share their first two fields,
// a name and a descriptor, and so their first two units' texts.

// D_TEST_DESC_SPEC_NAME
//   constant: a spec's name, field 0 of each spec's field list.
#define D_TEST_DESC_SPEC_NAME  0u

// D_TEST_DESC_SPEC_DESCRIPTOR
//   constant: a spec's descriptor, field 1 of each spec's field list.
#define D_TEST_DESC_SPEC_DESCRIPTOR  1u

// D_TEST_DESC_SPEC_COUNT
//   constant: field 2 of a spec's field list: a module's blocks, a block's
// tests, or whether a test is runnable.
#define D_TEST_DESC_SPEC_COUNT  2u   // a test's: runnable

// D_TEST_DESC_SPEC_TESTS
//   constant: a module spec's tests across all its blocks, field 3 of its field
// list.
#define D_TEST_DESC_SPEC_TESTS  3u   // a module's tests, all blocks'

// D_TEST_DESC_SPEC_IF_NAMED
//   constant: a spec's plan bit for a name, at the line.
#define D_TEST_DESC_SPEC_IF_NAMED  (1u << 0)

// D_TEST_DESC_SPEC_IF_DESCRIBED
//   constant: a spec's plan bit for a descriptor, at the sentence.
#define D_TEST_DESC_SPEC_IF_DESCRIBED  (1u << 1)

// D_TEST_DESC_SPEC_IF_UNBOUND
//   constant: a test spec's plan bit for a test with no function, at the line.
#define D_TEST_DESC_SPEC_IF_UNBOUND  (1u << 2)

// D_TEST_DESC_SPEC_IF_EMPTY
//   constant: a module or block spec's plan bit for one with nothing in it, at
// the line.
#define D_TEST_DESC_SPEC_IF_EMPTY  (1u << 3)

/**
 * @brief The plan bits a name and a descriptor give a spec.
 *
 * @param[in] _name        the spec's name, or null.
 * @param[in] _descriptor  the spec's descriptor, or null.
 * @param[in] _ring        the ring in force.
 * @return D_TEST_DESC_SPEC_IF_NAMED and _DESCRIBED, as they apply at the ring.
 */
static
uint32_t
d_internal_test_desc_spec_bits(
    const char* _name,
    const char* _descriptor,
    uint32_t    _ring
)
{
    uint32_t bits = 0u;

    // at the line: a name, where there is one
    if ( (_ring >= D_DESC_RING_LINE)  &&
         (_name != NULL)              &&
         (_name[0] != '\0') )
    {
        bits |= D_TEST_DESC_SPEC_IF_NAMED;
    }

    // at the sentence: a descriptor, where there is one
    if ( (_ring >= D_DESC_RING_SENTENCE)  &&
         (_descriptor != NULL)            &&
         (_descriptor[0] != '\0') )
    {
        bits |= D_TEST_DESC_SPEC_IF_DESCRIBED;
    }

    return bits;
}

/**
 * @brief The tests of a module's blocks, all of them.
 *
 * @param[in] _module  the module's spec.
 * @return the tests.
 */
static
size_t
d_internal_test_desc_module_tests(
    const struct dj_test_module_spec* _module
)
{
    size_t total = 0u;

    // each block's tests, counted
    for (size_t index = 0u;
         ( (_module->blocks != NULL) &&
           (index < _module->count) );
         ++index)
    {
        total += _module->blocks[index].count;
    }

    return total;
}

/**
 * @brief A module's spec's plan: its name and descriptor, and whether it is
 *        empty.
 *
 * @param[in] _object  the module's spec described.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring.
 */
static
uint32_t
d_internal_test_desc_module_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_test_module_spec* spec =
        (const struct dj_test_module_spec*)_object;
    uint32_t bits = d_internal_test_desc_spec_bits(spec->name,
                                                   spec->descriptor,
                                                   _ring);

    // at the line: a module of no blocks
    if ( (_ring >= D_DESC_RING_LINE) &&
         (spec->count == 0u) )
    {
        bits |= D_TEST_DESC_SPEC_IF_EMPTY;
    }

    return bits;
}

/**
 * @brief A block's spec's plan: its name and descriptor, and whether it is
 *        empty.
 *
 * @param[in] _object  the block's spec described.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring.
 */
static
uint32_t
d_internal_test_desc_block_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_test_block_spec* spec =
        (const struct dj_test_block_spec*)_object;
    uint32_t bits = d_internal_test_desc_spec_bits(spec->name,
                                                   spec->descriptor,
                                                   _ring);

    // at the line: a block of no tests
    if ( (_ring >= D_DESC_RING_LINE) &&
         (spec->count == 0u) )
    {
        bits |= D_TEST_DESC_SPEC_IF_EMPTY;
    }

    return bits;
}

/**
 * @brief A test's spec's plan: its name and descriptor, and whether it is
 *        unbound.
 *
 * @param[in] _object  the test's spec described.
 * @param[in] _ring    the ring in force.
 * @return the plan's bits: the units that apply at the ring.
 */
static
uint32_t
d_internal_test_desc_case_plan(
    const void* _object,
    uint32_t    _ring
)
{
    const struct dj_test_case_spec* spec =
        (const struct dj_test_case_spec*)_object;
    uint32_t bits = d_internal_test_desc_spec_bits(spec->name,
                                                   spec->descriptor,
                                                   _ring);

    // at the line: a case with no function
    if ( (_ring >= D_DESC_RING_LINE) &&
         (spec->fn == NULL) )
    {
        bits |= D_TEST_DESC_SPEC_IF_UNBOUND;
    }

    return bits;
}

/**
 * @brief Reads one of a module's spec's fields.
 *
 * @param[in] _object  the module's spec described.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_test_desc_module_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_test_module_spec* spec =
        (const struct dj_test_module_spec*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_TEST_DESC_SPEC_NAME:
            return d_ostream_value_text(spec->name);
        case D_TEST_DESC_SPEC_DESCRIPTOR:
            return d_ostream_value_text(spec->descriptor);
        case D_TEST_DESC_SPEC_COUNT:
            return d_ostream_value_size(spec->count);
        case D_TEST_DESC_SPEC_TESTS:
            return d_ostream_value_size(
                       d_internal_test_desc_module_tests(spec));
        default:
            return d_ostream_value_none();
    }
}

/**
 * @brief Reads one of a block's spec's fields.
 *
 * @param[in] _object  the block's spec described.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_test_desc_block_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_test_block_spec* spec =
        (const struct dj_test_block_spec*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_TEST_DESC_SPEC_NAME:
            return d_ostream_value_text(spec->name);
        case D_TEST_DESC_SPEC_DESCRIPTOR:
            return d_ostream_value_text(spec->descriptor);
        case D_TEST_DESC_SPEC_COUNT:
            return d_ostream_value_size(spec->count);
        default:
            return d_ostream_value_none();
    }
}

/**
 * @brief Reads one of a test's spec's fields.
 *
 * @param[in] _object  the test's spec described.
 * @param[in] _field   the field's index in the field list.
 * @return the field's value; none for a field the record does not have.
 */
static
struct dj_ostream_value
d_internal_test_desc_case_read(
    const void* _object,
    uint32_t    _field
)
{
    const struct dj_test_case_spec* spec =
        (const struct dj_test_case_spec*)_object;

    // the field, by its number
    switch (_field)
    {
        case D_TEST_DESC_SPEC_NAME:
            return d_ostream_value_text(spec->name);
        case D_TEST_DESC_SPEC_DESCRIPTOR:
            return d_ostream_value_text(spec->descriptor);
        case D_TEST_DESC_SPEC_COUNT:
            return d_ostream_value_bool((spec->fn != NULL) ? 1 : 0);
        default:
            return d_ostream_value_none();
    }
}

/**
 * @brief A block's contents: its tests, a list of a fact each, the test's
 *        name.
 *
 * @param[in]     _object  the block's spec described.
 * @param[in,out] _sink    the sink, one level down.
 * @return 1 when the sink has stopped; else 0.
 */
static
int
d_internal_test_desc_block_contents(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    const struct dj_test_block_spec* spec =
        (const struct dj_test_block_spec*)_object;
    int                              stopped = 0;

    // no level for the tests
    if (d_desc_enter_list(_sink,
                          "tests",
                          "tests") == 0)
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    // each test, until the sink stops
    for (size_t index = 0u;
         ( (spec->tests != NULL)  &&
           (index < spec->count)  &&
           (stopped == 0) );
         ++index)
    {
        stopped = d_desc_emit(_sink,
                              "test",
                              NULL,
                              d_ostream_value_text(spec->tests[index].name),
                              D_DESC_LAYER_CONTENTS,
                              0u,
                              D_DESC_TRUTH_OBSERVED);
    }
    d_desc_leave(_sink);

    return stopped;
}

/**
 * @brief A module's contents: its blocks, a list of a block's facts, each
 *        item under the block's name, which may be a fact's of the module's.
 *
 * @param[in]     _object  the module's spec described.
 * @param[in,out] _sink    the sink, one level down.
 * @return 1 when the sink has stopped; else 0.
 */
static
int
d_internal_test_desc_module_contents(
    const void*          _object,
    struct dj_desc_sink* _sink
)
{
    const struct dj_test_module_spec* spec =
        (const struct dj_test_module_spec*)_object;
    const struct dj_test_block_spec*  block = NULL;
    int                               stopped = 0;

    // no level for the blocks
    if (d_desc_enter_list(_sink,
                          "blocks",
                          "blocks") == 0)
    {
        return (_sink->stopped != 0u) ? 1 : 0;
    }

    // each block, until the sink stops
    for (size_t index = 0u;
         ( (spec->blocks != NULL)  &&
           (index < spec->count)   &&
           (stopped == 0) );
         ++index)
    {
        block = &spec->blocks[index];

        // no level for the block: the sink's limit, or it has stopped
        if (d_desc_enter(_sink,
                         (block->name != NULL) ? block->name : "block",
                         block->descriptor) == 0)
        {
            stopped = (_sink->stopped != 0u) ? 1 : 0;

            break;
        }

        stopped = (d_desc_facts(&dj_desc_type_dj_test_block_spec,
                                block,
                                _sink) > 0) ? 1 : 0;
        d_desc_leave(_sink);
    }

    d_desc_leave(_sink);

    return ( (stopped != 0) ||
             (_sink->stopped != 0u) ) ? 1 : 0;
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_test_desc_ops_module[] =
    { D_DESC_T("test module"), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_block[] =
    { D_DESC_T("test block"), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_case[] =
    { D_DESC_T("test"), D_DESC_END };
#if D_DESC_BUILT(LINE, STATE)
static const struct dj_desc_op dj_internal_test_desc_ops_unbound[] =
    { D_DESC_T("unbound"), D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_blocks[] =
    { D_DESC_F(D_TEST_DESC_SPEC_COUNT), D_DESC_T(" block"), D_DESC_PL,
      D_DESC_END };
static const struct dj_desc_op dj_internal_test_desc_ops_spec_tests[] =
    { D_DESC_F(D_TEST_DESC_SPEC_COUNT), D_DESC_T(" test"), D_DESC_PL,
      D_DESC_END };
#endif
#if D_DESC_BUILT(LINE, IDENTITY)
static const struct dj_desc_op dj_internal_test_desc_ops_named[] =
    { D_DESC_T("named "), D_DESC_F(D_TEST_DESC_SPEC_NAME), D_DESC_END };
#endif
#if D_DESC_BUILT(SENTENCE, INTENT)
static const struct dj_desc_op dj_internal_test_desc_ops_descriptor[] =
    { D_DESC_T("Its descriptor is \""),
      D_DESC_F(D_TEST_DESC_SPEC_DESCRIPTOR), D_DESC_T("\"."), D_DESC_END };
#endif
#if D_DESC_BUILT(DETAILED, COST)
static const struct dj_desc_op dj_internal_test_desc_ops_all_tests[] =
    { D_DESC_T("Its blocks hold "), D_DESC_F(D_TEST_DESC_SPEC_TESTS),
      D_DESC_T(" test"), D_DESC_PL, D_DESC_T("."), D_DESC_END };
#endif

// D_TEST_DESC_NAMED_UNIT
//   macro: a spec's unit for its name, a row of D_TEST_DESC_SPEC_UNITS; nothing
// when the line's identity is not built.
#if D_DESC_BUILT(LINE, IDENTITY)
    #define D_TEST_DESC_NAMED_UNIT                                             \
        D_DESC_UNIT(D_DESC_RING_LINE,                                          \
                    D_DESC_LAYER_IDENTITY,                                     \
                    D_DESC_SLOT_COMPLEMENT,                                    \
                    D_TEST_DESC_SPEC_IF_NAMED,                                 \
                    0u,                                                        \
                    dj_internal_test_desc_ops_named),
#else
    #define D_TEST_DESC_NAMED_UNIT
#endif

// D_TEST_DESC_DESCRIPTOR_UNIT
//   macro: a spec's unit for its descriptor, a row of D_TEST_DESC_SPEC_UNITS;
// nothing when the sentence's intent is not built.
#if D_DESC_BUILT(SENTENCE, INTENT)
    #define D_TEST_DESC_DESCRIPTOR_UNIT                                        \
        D_DESC_UNIT(D_DESC_RING_SENTENCE,                                      \
                    D_DESC_LAYER_INTENT,                                       \
                    D_DESC_SLOT_REMARK,                                        \
                    D_TEST_DESC_SPEC_IF_DESCRIBED,                             \
                    0u,                                                        \
                    dj_internal_test_desc_ops_descriptor),
#else
    #define D_TEST_DESC_DESCRIPTOR_UNIT
#endif

// D_TEST_DESC_SPEC_UNITS
//   macro: the units each spec has, after its noun.
#define D_TEST_DESC_SPEC_UNITS                                                 \
    D_TEST_DESC_NAMED_UNIT                                                     \
    D_TEST_DESC_DESCRIPTOR_UNIT

static const struct dj_desc_unit dj_internal_test_desc_module_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_TEST_DESC_SPEC_IF_EMPTY,
                0u,
                dj_internal_test_desc_ops_empty),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_test_desc_ops_module),
    D_TEST_DESC_SPEC_UNITS
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                0u,
                D_TEST_DESC_SPEC_IF_EMPTY,
                dj_internal_test_desc_ops_blocks),
#endif
#if D_DESC_BUILT(DETAILED, COST)
    D_DESC_UNIT(D_DESC_RING_DETAILED,
                D_DESC_LAYER_COST,
                D_DESC_SLOT_REMARK,
                0u,
                D_TEST_DESC_SPEC_IF_EMPTY,
                dj_internal_test_desc_ops_all_tests),
#endif
};

static const struct dj_desc_unit dj_internal_test_desc_block_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_TEST_DESC_SPEC_IF_EMPTY,
                0u,
                dj_internal_test_desc_ops_empty),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_test_desc_ops_block),
    D_TEST_DESC_SPEC_UNITS
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                0u,
                D_TEST_DESC_SPEC_IF_EMPTY,
                dj_internal_test_desc_ops_spec_tests),
#endif
};

static const struct dj_desc_unit dj_internal_test_desc_case_units[] =
{
#if D_DESC_BUILT(LINE, STATE)
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_CONDITION,
                D_TEST_DESC_SPEC_IF_UNBOUND,
                0u,
                dj_internal_test_desc_ops_unbound),
#endif
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_test_desc_ops_case),
    D_TEST_DESC_SPEC_UNITS
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
// D_TEST_DESC_SPEC_FIELDS
//   macro: the first two rows each spec's field list has.
#define D_TEST_DESC_SPEC_FIELDS                                                \
    D_DESC_FIELD("name",                                                       \
                 "named",                                                      \
                 D_DESC_LAYER_IDENTITY,                                        \
                 0u,                                                           \
                 D_DESC_TRUTH_BUILD),                                          \
    D_DESC_FIELD("descriptor",                                                 \
                 "descriptor",                                                 \
                 D_DESC_LAYER_INTENT,                                          \
                 1u,                                                           \
                 D_DESC_TRUTH_BUILD)

static const struct dj_desc_field dj_internal_test_desc_module_fields[] =
{
    D_TEST_DESC_SPEC_FIELDS,
    D_DESC_FIELD("block_count",
                 "blocks",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_BUILD),
    D_DESC_FIELD("test_count",
                 "tests",
                 D_DESC_LAYER_COST,
                 2u,
                 D_DESC_TRUTH_BUILD)
};

static const struct dj_desc_field dj_internal_test_desc_block_fields[] =
{
    D_TEST_DESC_SPEC_FIELDS,
    D_DESC_FIELD("test_count",
                 "tests",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_BUILD)
};

static const struct dj_desc_field dj_internal_test_desc_case_fields[] =
{
    D_TEST_DESC_SPEC_FIELDS,
    D_DESC_FIELD("runnable",
                 "runnable",
                 D_DESC_LAYER_STATE,
                 2u,
                 D_DESC_TRUTH_BUILD)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

const struct dj_desc_type dj_desc_type_dj_test_module_spec =
{
    "test_module",
    "test module",
    D_DESC_UNITS_TABLE(dj_internal_test_desc_module_units),
    D_DESC_FIELDS_TABLE(dj_internal_test_desc_module_fields),
    d_internal_test_desc_module_plan,
    d_internal_test_desc_module_read,
    d_internal_test_desc_module_contents
};

const struct dj_desc_type dj_desc_type_dj_test_block_spec =
{
    "test_block",
    "test block",
    D_DESC_UNITS_TABLE(dj_internal_test_desc_block_units),
    D_DESC_FIELDS_TABLE(dj_internal_test_desc_block_fields),
    d_internal_test_desc_block_plan,
    d_internal_test_desc_block_read,
    d_internal_test_desc_block_contents
};

const struct dj_desc_type dj_desc_type_dj_test_case_spec =
{
    "test_case",
    "test",
    D_DESC_UNITS_TABLE(dj_internal_test_desc_case_units),
    D_DESC_FIELDS_TABLE(dj_internal_test_desc_case_fields),
    d_internal_test_desc_case_plan,
    d_internal_test_desc_case_read,
    NULL
};

#endif  // D_INTERNAL_DESC_OF_TEST


//==============================================================================
// 4.  LAYOUT
//==============================================================================

/*
d_desc_of_test_layout
  DTest's layout rows as this library was built: the header's table,
compiled with the library's knobs.
*/
size_t
d_desc_of_test_layout(
    const struct dj_desc_of_layout** _rows
)
{
    return d_desc_of_test_layout_here(_rows);
}
