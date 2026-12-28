/*******************************************************************************
* djinterp [test]                                                   test_marks.h
*
* What a test says of itself beyond its checks: that it is expected to fail,
* that it does not apply here, and the tags a run picks it by; and what a run
* says of a test: that it is flaky, or in quarantine.
*   D_TEST_XFAIL("issue 41: rounds the wrong way") marks the test being run
* as expected to fail. When it ends, a failure is what was expected: the test
* counts as neither passed nor failed, an expected failure, and its failed
* checks are still shown. A pass is unexpected: it fails the run with a check
* of its own, as the options' xpass_fails says (--xpass=fail, the default), or
* passes with a note (--xpass=pass).
*
*   D_TEST_REQUIRES(have_ipv6(), "no IPv6 here") ends the test, unsupported,
* when the condition is false: it counts as skipped, its reason "unsupported:"
* and the words given, and the summary counts it apart.
*
*   Tags are words, separated by spaces or commas, on a test, a block or a
* module; a test has its own and those of its block and module. A filter
* pattern `tag:NAME` picks the tests that have the tag, and `-tag:NAME`
* leaves them out (--filter=tag:fast,-tag:net). A spec row takes tags by
* D_TEST_CASE_TAGS, a block or module by its `tags` member, a registered test
* by D_TEST_TAGGED, and an imperative suite's node by d_test_suite_tags.
*
*   With retries (--retries=N) a spec test that fails, by a check or its time
* limit, runs again, up to N more times, each attempt afresh: the failed
* one's after_each runs and its scope ends (its directory kept as a
* failure's), the next one's scope opens and its before_each runs, and its
* checks, notes and snapshots start over. A test that passes after a failure
* is flaky: it passes the run, said apart with a note naming its first
* failure, or fails it, as the options' flaky_fails says (--flaky=pass, the
* default, or --flaky=fail). A test expected to fail, or skipped, is not run
* again, nor is one whose hook fails between attempts: its last failure
* stands.
*
*   A quarantine (--quarantine=LIST), patterns as a filter's, names the tests
* whose failures do not fail the run: such a failure is told as skipped,
* "quarantined:" and its first failed check, its checks still shown, and the
* summary counts it apart.
*
*   A test a fixture it asked for could not be up for (test_fixture.h) is
* unresolved: skipped, failed or stopping the run, as the options'
* hook_failure says of a hook, and counted apart.
*
* HOW TO USE
* ----------
*     static bool
*     tests_round_half(void)
*     {
*         D_TEST_XFAIL("issue 41: rounds half down");
*         D_TEST_REQUIRES(d_fenv_has_rounding(), "no rounding control");
*         D_TEST_REQUIRE_EQ_DBL(round_half(2.5), 3.0);
*
*         return true;
*     }
*
*     static const struct dj_test_case_spec rows[] =
*     {
*         D_TEST_CASE_TAGS(tests_round_half, "half rounds up", "fast math")
*     };
*
* OPTIONS
* -------
*   dj_test_suite_options' xpass_fails (--xpass=fail|pass): whether a test
* expected to fail that passes fails the run. retries (--retries=N, 0 to
* 100): how many more times a failing test runs. flaky_fails
* (--flaky=fail|pass): whether a flaky test fails the run. quarantine
* (--quarantine=LIST): the tests whose failures do not fail it.
*
* CONFIGURATION
* -------------
*   D_CFG_TEST_XPASS_FAILS, D_CFG_TEST_RETRIES, D_CFG_TEST_FLAKY_FAILS and
* D_CFG_TEST_QUARANTINE, in modules/test/config/c/cfg_test_suite.h: the
* options' defaults: 1, 0, 0, and the empty string, none.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_marks.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  D_TEST_MARK_*
    2.  D_TEST_OUTCOME_*
2.  FUNCTIONS
    ---------
    1.  Marks
    2.  Tags
3.  MACROS
    ------
    1.  D_TEST_XFAIL
    2.  D_TEST_REQUIRES
    3.  D_TEST_CASE_TAGS
    4.  D_TEST_CASE_TAGS_TIMEOUT
*/

#ifndef DJINTERP_C_TEST_MARKS_H
#define DJINTERP_C_TEST_MARKS_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"  // framework root


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    D_TEST_MARK_*
//------------------------------------------------------------------------------
// D_TEST_MARK_XFAIL
//   constant: a check sink's mark: the test is expected to fail.
#define D_TEST_MARK_XFAIL        1

// D_TEST_MARK_UNSUPPORTED
//   constant: a check sink's mark: the test does not apply here.
#define D_TEST_MARK_UNSUPPORTED  2

// D_TEST_MARK_UNRESOLVED
//   constant: a check sink's mark: a fixture the test asked for could not
// be up (test_fixture.h); skipped, failed or stopping the run, as the
// options' hook_failure says of a hook.
#define D_TEST_MARK_UNRESOLVED   3

// 1.2    D_TEST_OUTCOME_*
//------------------------------------------------------------------------------
// D_TEST_OUTCOME_NONE
//   constant: a test's outcome is its status alone.
#define D_TEST_OUTCOME_NONE         0

// D_TEST_OUTCOME_XFAIL
//   constant: a test expected to fail that failed; told as skipped.
#define D_TEST_OUTCOME_XFAIL        1

// D_TEST_OUTCOME_XPASS
//   constant: a test expected to fail that passed; told as failed, or as
// passed where the options let an unexpected pass through.
#define D_TEST_OUTCOME_XPASS        2

// D_TEST_OUTCOME_UNSUPPORTED
//   constant: a test that does not apply here; told as skipped.
#define D_TEST_OUTCOME_UNSUPPORTED  3

// D_TEST_OUTCOME_FLAKY
//   constant: a test that failed, then passed when the run tried it again
// (--retries); told as passed, or as failed where the options say.
#define D_TEST_OUTCOME_FLAKY        4

// D_TEST_OUTCOME_QUARANTINED
//   constant: a test that failed in quarantine (--quarantine); told as
// skipped, so its failure does not fail the run.
#define D_TEST_OUTCOME_QUARANTINED  5

// D_TEST_OUTCOME_UNRESOLVED
//   constant: a test a fixture it asked for could not be up for
// (test_fixture.h); told as skipped, or as failed, as hook_failure says.
#define D_TEST_OUTCOME_UNRESOLVED   6

// dj_test_suite
//   struct: test_suite.h's suite, opaque here.
struct dj_test_suite;

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

// 2.1    Marks
//------------------------------------------------------------------------------

/**
 * @brief Marks the suite's open test as expected to fail.
 *
 * @param[in,out] _suite   the suite, or `NULL` for the suite being run or
 *                         the check sink installed.
 * @param[in]     _reason  why, for the report; copied; may be `NULL`.
 * @return `true` when a test, or a sink, took the mark.
 *
 * When the test ends, a failure makes it an expected failure, told as
 * skipped; a pass makes it an unexpected pass, which fails it as the
 * options' xpass_fails says.
 */
bool
d_test_suite_xfail(
    struct dj_test_suite* _suite,
    const char*           _reason
);

/**
 * @brief Marks the suite's open test as not applying here: it is skipped,
 *        its reason "unsupported:" and `_why`, and counted apart.
 *
 * @param[in,out] _suite  the suite, or `NULL` for the suite being run or the
 *                        check sink installed.
 * @param[in]     _why    why; copied; may be `NULL`.
 * @return `true` when a test, or a sink, took the mark.
 */
bool
d_test_suite_unsupported(
    struct dj_test_suite* _suite,
    const char*           _why
);

// 2.2    Tags
//------------------------------------------------------------------------------

/**
 * @brief Tags the node an imperative suite opened last: a module, a block or
 *        a test. A test has its own tags and those of its block and module.
 *
 * @param[in,out] _suite  the suite.
 * @param[in]     _tags   words, separated by spaces or commas; copied, and
 *                        added to any the node has.
 * @return `true` when kept; `false` with no node open, or no memory.
 *
 * A test is picked by its block's and module's tags as it opens; its own,
 * given after it opens, are told to listeners and do not pick it.
 */
bool
d_test_suite_tags(
    struct dj_test_suite* _suite,
    const char*           _tags
);

/**
 * @brief Whether a list of tags holds a word.
 *
 * @param[in] _tags    words, separated by spaces or commas; may be `NULL`.
 * @param[in] _name    the word.
 * @param[in] _length  its length.
 * @return `true` when one of the words is it, exactly.
 */
bool
d_test_has_tag(
    const char* _tags,
    const char* _name,
    size_t      _length
);

/**
 * @brief Whether a filter picks a test by its path and its tags: as
 *        d_test_selects (test_suite.h), with patterns `tag:NAME`, which
 *        match a test that has the tag, and `-tag:NAME`.
 *
 * @param[in] _filter  the filter; `NULL` or empty picks every test.
 * @param[in] _path    the test's path, module/block/test.
 * @param[in] _tags    the test's tags, its block's and module's with them;
 *                     may be `NULL`.
 * @return `true` when no pattern leaves the test out and, where the filter
 *         has a pattern that picks tests, one of them matches it.
 */
bool
d_test_selects_tagged(
    const char* _filter,
    const char* _path,
    const char* _tags
);

D_EXTERN_C_END


//==============================================================================
// 3.  MACROS
//==============================================================================

// 3.1    D_TEST_XFAIL
//------------------------------------------------------------------------------
// D_TEST_XFAIL
//   macro: inside a spec test, marks it expected to fail, for _reason.
#define D_TEST_XFAIL(_reason)                                                  \
    ((void)d_test_suite_xfail(NULL,                                            \
                              (_reason)))

// 3.2    D_TEST_REQUIRES
//------------------------------------------------------------------------------
// D_TEST_REQUIRES
//   macro: inside a spec test, ends it as unsupported, for _why, when
// _condition is false, returning true so it counts as neither passed nor
// failed. Evaluates _condition once.
#define D_TEST_REQUIRES(_condition, _why)                                      \
    do                                                                         \
    {                                                                          \
        if (!(_condition))                                                     \
        {                                                                      \
            (void)d_test_suite_unsupported(NULL,                               \
                                           (_why));                            \
                                                                               \
            return true;                                                       \
        }                                                                      \
    } while (0)

// 3.3    D_TEST_CASE_TAGS
//------------------------------------------------------------------------------
// D_TEST_CASE_TAGS
//   macro: D_TEST_CASE (test_suite.h) with the test's tags, words separated
// by spaces or commas.
#define D_TEST_CASE_TAGS(_fn, _descriptor, _tags)                              \
    { #_fn, (_descriptor), &_fn, 0u, (_tags), NULL, __FILE__, __LINE__ }

// 3.4    D_TEST_CASE_TAGS_TIMEOUT
//------------------------------------------------------------------------------
// D_TEST_CASE_TAGS_TIMEOUT
//   macro: D_TEST_CASE_TAGS with the test's own time limit, in
// milliseconds.
#define D_TEST_CASE_TAGS_TIMEOUT(_fn, _descriptor, _tags, _timeout_ms)         \
    { #_fn, (_descriptor), &_fn, (unsigned long)(_timeout_ms), (_tags),        \
      NULL, __FILE__, __LINE__ }


#endif  // DJINTERP_C_TEST_MARKS_H
