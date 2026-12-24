/*******************************************************************************
* djinterp [test]                                   test_suite_tests_lifecycle.c
*
* test_suite.h's lifecycle: the listeners and what they are told, the hooks
* and what their failures do, pausing, a test's time limit after it returns,
* the arrays-equal check, and the JUnit report.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_lifecycle.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // FILE, snprintf, remove
#include <stdlib.h>  // free
#include <string.h>  // strcmp, strlen, strstr
// djinterp
#include "../../../../../inc/djinterp/c/util/timer/timer.h"  // d_clock_ns


// D_TESTS_TEST_SUITE_LIFE_DIR
//   constant: where the JUnit cases write their reports: the leaf's output
// directory when the build gives one, else the working directory.
#ifdef D_TEST_OUTPUT_DIR
    #define D_TESTS_TEST_SUITE_LIFE_DIR D_TEST_OUTPUT_DIR
#else
    #define D_TESTS_TEST_SUITE_LIFE_DIR "."
#endif  // D_TEST_OUTPUT_DIR

// D_TESTS_TEST_SUITE_LIFE_MAX
//   constant: the events a recorder keeps.
#define D_TESTS_TEST_SUITE_LIFE_MAX 128


//==============================================================================
// 8.  LIFECYCLE
//==============================================================================

// dj_tests_test_suite_recorder
//   struct: what a listener heard: each event's kind, its node's kind, id
// and name (copied: a node's texts are borrowed for the call alone), and the
// session's counts.
struct dj_tests_test_suite_recorder
{
    int         kinds[D_TESTS_TEST_SUITE_LIFE_MAX];
    int         nodes[D_TESTS_TEST_SUITE_LIFE_MAX];
    size_t      ids[D_TESTS_TEST_SUITE_LIFE_MAX];
    char        names[D_TESTS_TEST_SUITE_LIFE_MAX][32];
    size_t      count;
    size_t      passed;
    size_t      failed;
    char        check[128];
    int         verdict;
};

// dj_internal_tests_test_suite_life
//   variable: the hooks' and tests' counts, and what the hooks answer.
static struct
{
    int  setups;
    int  teardowns;
    int  befores;
    int  afters;
    int  ran;
    bool setup_ok;
    bool teardown_ok;
    bool before_ok;
    bool after_ok;
} dj_internal_tests_test_suite_life;

/**
 * @brief Resets the hooks' counts, every hook to hold.
 */
static void
d_internal_tests_test_suite_life_reset(void)
{
    memset(&dj_internal_tests_test_suite_life,
           0,
           sizeof(dj_internal_tests_test_suite_life));
    dj_internal_tests_test_suite_life.setup_ok    = true;
    dj_internal_tests_test_suite_life.teardown_ok = true;
    dj_internal_tests_test_suite_life.before_ok   = true;
    dj_internal_tests_test_suite_life.after_ok    = true;

    return;
}

// the hooks: each counts its calls and answers as told
static bool
d_internal_tests_test_suite_life_setup(void)
{
    dj_internal_tests_test_suite_life.setups++;

    return dj_internal_tests_test_suite_life.setup_ok;
}

static bool
d_internal_tests_test_suite_life_teardown(void)
{
    dj_internal_tests_test_suite_life.teardowns++;

    return dj_internal_tests_test_suite_life.teardown_ok;
}

static bool
d_internal_tests_test_suite_life_before(void)
{
    dj_internal_tests_test_suite_life.befores++;

    return dj_internal_tests_test_suite_life.before_ok;
}

static bool
d_internal_tests_test_suite_life_after(void)
{
    dj_internal_tests_test_suite_life.afters++;

    return dj_internal_tests_test_suite_life.after_ok;
}

// the inner tests: one passes, one fails, one skips, one pauses the run
static bool
d_internal_tests_test_suite_life_pass(void)
{
    dj_internal_tests_test_suite_life.ran++;
    D_TEST_REQUIRE(1 + 1 == 2);

    return true;
}

static bool
d_internal_tests_test_suite_life_fail(void)
{
    dj_internal_tests_test_suite_life.ran++;
    D_TEST_EXPECT(1 + 1 == 3);

    return true;
}

static bool
d_internal_tests_test_suite_life_skip(void)
{
    dj_internal_tests_test_suite_life.ran++;
    D_TEST_SKIP("not today");

    return true;
}

static bool
d_internal_tests_test_suite_life_pause(void)
{
    dj_internal_tests_test_suite_life.ran++;
    d_test_suite_pause(NULL);
    D_TEST_REQUIRE(d_test_suite_paused(NULL));

    return true;
}

static bool
d_internal_tests_test_suite_life_slow(void)
{
    const uint64_t started = d_clock_ns();

    dj_internal_tests_test_suite_life.ran++;

    // thirty milliseconds, by the clock, wherever the test runs
    while (d_clock_ns() - started < 30000000u)
    {
    }

    D_TEST_REQUIRE(true);

    return true;
}

/**
 * @brief A listener that keeps what it hears.
 *
 * @param[in,out] _context  the recorder.
 * @param[in]     _payload  the event.
 * @return the recorder's verdict.
 */
static int
d_internal_tests_test_suite_life_hear(
    void*                               _context,
    const struct dj_test_event_payload* _payload
)
{
    struct dj_tests_test_suite_recorder* const rec =
        (struct dj_tests_test_suite_recorder*)_context;
    const size_t                               at  = rec->count;

    if (at >= D_TESTS_TEST_SUITE_LIFE_MAX)
    {
        return D_TEST_VERDICT_PASS;
    }

    rec->kinds[at] = (int)_payload->kind;
    rec->nodes[at] = -1;
    rec->ids[at]   = 0;
    rec->names[at][0] = '\0';

    // a node's event, a check's, or the session's
    if ( (_payload->kind == D_TEST_EVENT_CHECK_FAILED) &&
         (_payload->context) )
    {
        const struct dj_test_suite_event_check* const check =
            (const struct dj_test_suite_event_check*)_payload->context;

        rec->nodes[at] = check->node->kind;
        rec->ids[at]   = check->node->id;
        (void)snprintf(rec->names[at],
                       sizeof(rec->names[at]),
                       "%s",
                       check->node->name);
        (void)snprintf(rec->check,
                       sizeof(rec->check),
                       "%s",
                       check->text);
    }
    else if (_payload->kind == D_TEST_EVENT_SESSION_END)
    {
        const struct dj_test_suite_event_session* const session =
            (const struct dj_test_suite_event_session*)_payload->context;

        rec->passed = session->passed;
        rec->failed = session->failed;
    }
    else if (_payload->context)
    {
        const struct dj_test_suite_event_node* const node =
            (const struct dj_test_suite_event_node*)_payload->context;

        rec->nodes[at] = node->kind;
        rec->ids[at]   = node->id;
        (void)snprintf(rec->names[at],
                       sizeof(rec->names[at]),
                       "%s",
                       node->name);
    }

    rec->count++;

    return rec->verdict;
}

/**
 * @brief Binds a recorder to every kind of the alphabet.
 *
 * @param[in,out] _suite  the suite.
 * @param[in,out] _rec    the recorder.
 * @return `true` when every kind was bound.
 */
static bool
d_internal_tests_test_suite_life_listen(
    struct dj_test_suite*                _suite,
    struct dj_tests_test_suite_recorder* _rec
)
{
    for (int kind = 0; kind < (int)D_TEST_EVENT_KIND_COUNT; kind++)
    {
        if (d_test_suite_on(_suite,
                            kind,
                            d_internal_tests_test_suite_life_hear,
                            _rec) == 0)
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Where a recorder heard a kind of event, from a place on.
 *
 * @param[in] _rec   the recorder.
 * @param[in] _kind  the kind.
 * @param[in] _from  the first place to look.
 * @return its place, or the recorder's count when it did not.
 */
static size_t
d_internal_tests_test_suite_life_find(
    const struct dj_tests_test_suite_recorder* _rec,
    int                                        _kind,
    size_t                                     _from
)
{
    for (size_t i = _from; i < _rec->count; i++)
    {
        if (_rec->kinds[i] == _kind)
        {
            return i;
        }
    }

    return _rec->count;
}

/**
 * @brief A quiet inner suite with options of the caller's, as the settings
 *        cases make one.
 *
 * @param[in]  _options  the options; the stream is set here.
 * @param[out] _stream   the suite's stream, for d_tests_test_suite_report.
 * @return the suite, or `NULL`.
 */
static struct dj_test_suite*
d_internal_tests_test_suite_life_suite(
    struct dj_test_suite_options* _options,
    FILE**                        _stream
)
{
    struct dj_test_suite* const suite =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_TESTS,
                                 _stream);

    if (!suite)
    {
        return NULL;
    }

    _options->stream = *_stream;
    d_test_suite_set_options(suite,
                             _options);

    return suite;
}

/*
d_tests_test_suite_life_events
  The alphabet, as a run tells it.
  Tests the following:
  - the session starts first and ends last, with its passed and failed
  - a module and each block start and end around their tests, a block's
    node saying it is a block
  - each test starts, then passes, fails or is skipped, then ends, with one
    id across its events
  - a failed check is told inside its test, with its text
  - a listener that consumes an event keeps it from those bound after
  - unbound, a listener hears nothing; a kind outside the alphabet binds
    nothing
  - a quiet run (--no-listeners) tells no one
*/
bool
d_tests_test_suite_life_events(void)
{
    static const struct dj_test_case_spec rows[] =
    {
        D_TEST_CASE(d_internal_tests_test_suite_life_pass, "passes"),
        D_TEST_CASE(d_internal_tests_test_suite_life_fail, "fails"),
        D_TEST_CASE(d_internal_tests_test_suite_life_skip, "skips")
    };
    static const struct dj_test_block_spec blocks[] =
    {
        { "first",  "two",  rows,     2, NULL, NULL, NULL, NULL },
        { "second", "one",  rows + 2, 1, NULL, NULL, NULL, NULL }
    };
    static const struct dj_test_module_spec module =
    {
        "life", "the lifecycle", blocks, 2, NULL, NULL
    };

    struct dj_tests_test_suite_recorder first   = {0};
    struct dj_tests_test_suite_recorder second  = {0};
    struct dj_test_suite_options        options = {0};
    FILE*                               stream  = NULL;
    char*                               report  = NULL;
    size_t                              at      = 0;

    d_internal_tests_test_suite_life_reset();
    d_test_suite_options_init(&options);

    struct dj_test_suite* suite =
        d_internal_tests_test_suite_life_suite(&options,
                                               &stream);

    D_TEST_REQUIRE(suite != NULL);
    D_TEST_REQUIRE(d_internal_tests_test_suite_life_listen(suite,
                                                           &first));
    D_TEST_REQUIRE(d_test_suite_on(suite,
                                   D_TEST_EVENT_KIND_COUNT,
                                   d_internal_tests_test_suite_life_hear,
                                   &first) == 0);
    D_TEST_REQUIRE(d_test_suite_on(suite,
                                   -1,
                                   d_internal_tests_test_suite_life_hear,
                                   &first) == 0);
    D_TEST_REQUIRE(d_test_suite_add_module(suite,
                                           &module));
    report = d_tests_test_suite_report(suite,
                                       stream,
                                       NULL,
                                       NULL);
    D_TEST_REQUIRE(report != NULL);
    free(report);

    // the session brackets the run
    D_TEST_REQUIRE(first.count > 2);
    D_TEST_REQUIRE(first.kinds[0] == D_TEST_EVENT_SESSION_START);
    D_TEST_REQUIRE(first.kinds[first.count - 1] == D_TEST_EVENT_SESSION_END);
    D_TEST_REQUIRE( (first.passed == 1) &&
                    (first.failed == 1) );

    // the module, then the first block
    D_TEST_REQUIRE( (first.kinds[1] == D_TEST_EVENT_MODULE_START)  &&
                    (first.nodes[1] == D_TEST_SUITE_NODE_MODULE)   &&
                    (strcmp(first.names[1],
                            "life") == 0) );
    D_TEST_REQUIRE( (first.kinds[2] == D_TEST_EVENT_MODULE_START)  &&
                    (first.nodes[2] == D_TEST_SUITE_NODE_BLOCK)    &&
                    (strcmp(first.names[2],
                            "first") == 0) );

    // the passing test: start, passed, end, one id
    D_TEST_REQUIRE( (first.kinds[3] == D_TEST_EVENT_TEST_START)   &&
                    (first.kinds[4] == D_TEST_EVENT_TEST_PASSED)  &&
                    (first.kinds[5] == D_TEST_EVENT_TEST_END) );
    D_TEST_REQUIRE( (first.ids[3] == first.ids[4]) &&
                    (first.ids[4] == first.ids[5]) );

    // the failing test: its check told inside it
    at = d_internal_tests_test_suite_life_find(&first,
                                               D_TEST_EVENT_CHECK_FAILED,
                                               0);
    D_TEST_REQUIRE(at == 7);
    D_TEST_REQUIRE( (first.kinds[6] == D_TEST_EVENT_TEST_START)   &&
                    (first.kinds[8] == D_TEST_EVENT_TEST_FAILED)  &&
                    (first.kinds[9] == D_TEST_EVENT_TEST_END) );
    D_TEST_REQUIRE(first.ids[7] == first.ids[6]);
    D_TEST_REQUIRE(strstr(first.check,
                          "1 + 1 == 3") != NULL);

    // the first block ends, the second starts, and its test is skipped
    D_TEST_REQUIRE( (first.kinds[10] == D_TEST_EVENT_MODULE_END) &&
                    (first.ids[10] == first.ids[2]) );
    D_TEST_REQUIRE(first.kinds[11] == D_TEST_EVENT_MODULE_START);
    D_TEST_REQUIRE(d_internal_tests_test_suite_life_find(
                       &first,
                       D_TEST_EVENT_TEST_SKIPPED,
                       0) == 13);

    // the second block, then the module, end
    D_TEST_REQUIRE( (first.kinds[first.count - 3] ==
                     D_TEST_EVENT_MODULE_END) &&
                    (first.nodes[first.count - 3] ==
                     D_TEST_SUITE_NODE_BLOCK) );
    D_TEST_REQUIRE( (first.kinds[first.count - 2] ==
                     D_TEST_EVENT_MODULE_END) &&
                    (first.nodes[first.count - 2] ==
                     D_TEST_SUITE_NODE_MODULE) );

    // a consuming listener keeps the event from the next; off unbinds
    memset(&first,
           0,
           sizeof(first));
    first.verdict = D_TEST_VERDICT_CONSUME;
    suite         = d_internal_tests_test_suite_life_suite(&options,
                                                           &stream);
    D_TEST_REQUIRE(suite != NULL);

    const size_t handle = d_test_suite_on(suite,
                                          D_TEST_EVENT_TEST_START,
                                          d_internal_tests_test_suite_life_hear,
                                          &first);

    D_TEST_REQUIRE(handle != 0);
    D_TEST_REQUIRE(d_test_suite_on(suite,
                                   D_TEST_EVENT_TEST_START,
                                   d_internal_tests_test_suite_life_hear,
                                   &second) != 0);
    D_TEST_REQUIRE(d_test_suite_add_module(suite,
                                           &module));
    D_TEST_REQUIRE(d_test_suite_off(suite,
                                    handle));
    D_TEST_REQUIRE(!d_test_suite_off(suite,
                                     handle));
    report = d_tests_test_suite_report(suite,
                                       stream,
                                       NULL,
                                       NULL);
    free(report);
    D_TEST_REQUIRE(first.count == 3);
    D_TEST_REQUIRE(second.count == 0);

    // a quiet run tells no one
    memset(&first,
           0,
           sizeof(first));
    options.listeners = false;
    suite             = d_internal_tests_test_suite_life_suite(&options,
                                                               &stream);
    D_TEST_REQUIRE(suite != NULL);
    D_TEST_REQUIRE(d_internal_tests_test_suite_life_listen(suite,
                                                           &first));
    D_TEST_REQUIRE(d_test_suite_add_module(suite,
                                           &module));
    report = d_tests_test_suite_report(suite,
                                       stream,
                                       NULL,
                                       NULL);
    free(report);
    D_TEST_REQUIRE(first.count == 0);

    return true;
}

/**
 * @brief Runs a module of a block of the pass, fail and pass tests, with
 *        every hook, under a hook_failure policy.
 *
 * @param[in]  _policy   the options' hook_failure.
 * @param[out] _summary  the run's summary.
 * @return the report, the caller's to free.
 */
static char*
d_internal_tests_test_suite_life_hooked(
    int                     _policy,
    struct dj_test_summary* _summary
)
{
    static const struct dj_test_case_spec rows[] =
    {
        D_TEST_CASE(d_internal_tests_test_suite_life_pass, "passes"),
        D_TEST_CASE(d_internal_tests_test_suite_life_pass, "passes again"),
        D_TEST_CASE(d_internal_tests_test_suite_life_pass, "and again")
    };
    static const struct dj_test_block_spec blocks[] =
    {
        { "hooked", "every hook", rows, 3,
          d_internal_tests_test_suite_life_setup,
          d_internal_tests_test_suite_life_teardown,
          d_internal_tests_test_suite_life_before,
          d_internal_tests_test_suite_life_after }
    };
    static const struct dj_test_module_spec module =
    {
        "hooks", "the hooks", blocks, 1, NULL, NULL
    };

    struct dj_test_suite_options options = {0};
    FILE*                        stream  = NULL;

    d_test_suite_options_init(&options);
    options.hook_failure = _policy;

    struct dj_test_suite* const suite =
        d_internal_tests_test_suite_life_suite(&options,
                                               &stream);

    if (!suite)
    {
        return NULL;
    }

    (void)d_test_suite_add_module(suite,
                                  &module);

    return d_tests_test_suite_report(suite,
                                     stream,
                                     NULL,
                                     _summary);
}

/*
d_tests_test_suite_life_hooks
  A block's hooks, and what a failure of each does.
  Tests the following:
  - setup and teardown run once, before_each and after_each once a test
  - a failed setup skips the block's tests, naming it, and its teardown is
    not run; with fail they fail; with stop none runs
  - a failed before_each skips its test, or fails it; with stop the run ends
  - a failed after_each fails its test; a failed teardown fails the last
*/
bool
d_tests_test_suite_life_hooks(void)
{
    struct dj_test_summary summary = {0};
    char*                  report  = NULL;

    // every hook, each holding
    d_internal_tests_test_suite_life_reset();
    report = d_internal_tests_test_suite_life_hooked(D_TEST_SUITE_HOOK_SKIP,
                                                     &summary);
    D_TEST_REQUIRE(report != NULL);
    free(report);
    D_TEST_REQUIRE( (dj_internal_tests_test_suite_life.setups == 1)     &&
                    (dj_internal_tests_test_suite_life.teardowns == 1)  &&
                    (dj_internal_tests_test_suite_life.befores == 3)    &&
                    (dj_internal_tests_test_suite_life.afters == 3)     &&
                    (dj_internal_tests_test_suite_life.ran == 3) );
    D_TEST_REQUIRE(summary.tests_failed == 0);

    // a failed setup: skipped, naming it; no teardown
    d_internal_tests_test_suite_life_reset();
    dj_internal_tests_test_suite_life.setup_ok = false;
    report = d_internal_tests_test_suite_life_hooked(D_TEST_SUITE_HOOK_SKIP,
                                                     &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "setup of block hooked "
                                              "failed"));
    free(report);
    D_TEST_REQUIRE( (dj_internal_tests_test_suite_life.ran == 0)        &&
                    (dj_internal_tests_test_suite_life.teardowns == 0)  &&
                    (summary.tests_skipped == 3) );

    // with fail, failed; with stop, not run
    d_internal_tests_test_suite_life_reset();
    dj_internal_tests_test_suite_life.setup_ok = false;
    free(d_internal_tests_test_suite_life_hooked(D_TEST_SUITE_HOOK_FAIL,
                                                 &summary));
    D_TEST_REQUIRE( (dj_internal_tests_test_suite_life.ran == 0) &&
                    (summary.tests_failed == 3) );

    d_internal_tests_test_suite_life_reset();
    dj_internal_tests_test_suite_life.setup_ok = false;
    free(d_internal_tests_test_suite_life_hooked(D_TEST_SUITE_HOOK_STOP,
                                                 &summary));
    D_TEST_REQUIRE( (dj_internal_tests_test_suite_life.ran == 0) &&
                    (summary.tests_not_run == 3) );

    // a failed before_each: skipped; failed; or failed, and the run ends
    d_internal_tests_test_suite_life_reset();
    dj_internal_tests_test_suite_life.before_ok = false;
    report = d_internal_tests_test_suite_life_hooked(D_TEST_SUITE_HOOK_SKIP,
                                                     &summary);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "before_each of block hooked "
                                              "failed"));
    free(report);
    D_TEST_REQUIRE( (dj_internal_tests_test_suite_life.ran == 0)     &&
                    (dj_internal_tests_test_suite_life.afters == 0)  &&
                    (summary.tests_skipped == 3) );

    d_internal_tests_test_suite_life_reset();
    dj_internal_tests_test_suite_life.before_ok = false;
    free(d_internal_tests_test_suite_life_hooked(D_TEST_SUITE_HOOK_FAIL,
                                                 &summary));
    D_TEST_REQUIRE(summary.tests_failed == 3);

    d_internal_tests_test_suite_life_reset();
    dj_internal_tests_test_suite_life.before_ok = false;
    free(d_internal_tests_test_suite_life_hooked(D_TEST_SUITE_HOOK_STOP,
                                                 &summary));
    D_TEST_REQUIRE( (summary.tests_failed == 1) &&
                    (summary.tests_not_run == 2) );

    // a failed after_each fails its test; a failed teardown, the last
    d_internal_tests_test_suite_life_reset();
    dj_internal_tests_test_suite_life.after_ok = false;
    report = d_internal_tests_test_suite_life_hooked(D_TEST_SUITE_HOOK_SKIP,
                                                     &summary);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "after_each of block hooked "
                                              "failed"));
    free(report);
    D_TEST_REQUIRE( (dj_internal_tests_test_suite_life.ran == 3) &&
                    (summary.tests_failed == 3) );

    d_internal_tests_test_suite_life_reset();
    dj_internal_tests_test_suite_life.teardown_ok = false;
    report = d_internal_tests_test_suite_life_hooked(D_TEST_SUITE_HOOK_SKIP,
                                                     &summary);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "teardown of block hooked "
                                              "failed"));
    free(report);
    D_TEST_REQUIRE(summary.tests_failed == 1);

    return true;
}

/*
d_tests_test_suite_life_module_hooks
  A module's hooks, and an imperative suite's.
  Tests the following:
  - a module's setup runs once before its blocks, its teardown once after
  - a failed module setup guards every block's tests; their blocks' own
    setups do not run
  - d_test_suite_hooks gives an imperative suite's next block its hooks
  - a run stopped before a block does not set it up
*/
bool
d_tests_test_suite_life_module_hooks(void)
{
    static const struct dj_test_case_spec rows[] =
    {
        D_TEST_CASE(d_internal_tests_test_suite_life_pass, "passes"),
        D_TEST_CASE(d_internal_tests_test_suite_life_fail, "fails")
    };
    static const struct dj_test_block_spec blocks[] =
    {
        { "one", "a test", rows, 1,
          d_internal_tests_test_suite_life_before, NULL, NULL, NULL },
        { "two", "a test", rows, 1,
          d_internal_tests_test_suite_life_before, NULL, NULL, NULL }
    };
    static const struct dj_test_module_spec module =
    {
        "set", "a module's hooks", blocks, 2,
        d_internal_tests_test_suite_life_setup,
        d_internal_tests_test_suite_life_teardown
    };
    static const struct dj_test_block_spec stopping[] =
    {
        { "fails", "stops", rows + 1, 1, NULL, NULL, NULL, NULL },
        { "later", "set up only if run", rows, 1,
          d_internal_tests_test_suite_life_setup,
          d_internal_tests_test_suite_life_teardown, NULL, NULL }
    };
    static const struct dj_test_module_spec stopped =
    {
        "stopped", "stops before a block", stopping, 2, NULL, NULL
    };

    struct dj_test_suite_options options = {0};
    struct dj_test_summary       summary = {0};
    struct dj_test_hooks         hooks   = {0};
    FILE*                        stream  = NULL;
    struct dj_test_suite*        suite   = NULL;

    // the module's, once each; the blocks' setups (before here) twice
    d_internal_tests_test_suite_life_reset();
    d_test_suite_options_init(&options);
    suite = d_internal_tests_test_suite_life_suite(&options,
                                                   &stream);
    D_TEST_REQUIRE(suite != NULL);
    D_TEST_REQUIRE(d_test_suite_add_module(suite,
                                           &module));
    free(d_tests_test_suite_report(suite,
                                   stream,
                                   NULL,
                                   &summary));
    D_TEST_REQUIRE( (dj_internal_tests_test_suite_life.setups == 1)     &&
                    (dj_internal_tests_test_suite_life.teardowns == 1)  &&
                    (dj_internal_tests_test_suite_life.befores == 2)    &&
                    (dj_internal_tests_test_suite_life.ran == 2) );

    // a failed module setup guards every block
    d_internal_tests_test_suite_life_reset();
    dj_internal_tests_test_suite_life.setup_ok = false;
    suite = d_internal_tests_test_suite_life_suite(&options,
                                                   &stream);
    D_TEST_REQUIRE(suite != NULL);
    D_TEST_REQUIRE(d_test_suite_add_module(suite,
                                           &module));
    free(d_tests_test_suite_report(suite,
                                   stream,
                                   NULL,
                                   &summary));
    D_TEST_REQUIRE( (dj_internal_tests_test_suite_life.ran == 0)        &&
                    (dj_internal_tests_test_suite_life.befores == 0)    &&
                    (dj_internal_tests_test_suite_life.teardowns == 0)  &&
                    (summary.tests_skipped == 2) );

    // an imperative suite's next block
    d_internal_tests_test_suite_life_reset();
    hooks.before_each = d_internal_tests_test_suite_life_before;
    hooks.after_each  = d_internal_tests_test_suite_life_after;
    suite = d_internal_tests_test_suite_life_suite(&options,
                                                   &stream);
    D_TEST_REQUIRE(suite != NULL);
    D_TEST_REQUIRE(d_test_suite_module(suite,
                                       "imperative"));
    D_TEST_REQUIRE(d_test_suite_hooks(suite,
                                      &hooks));
    D_TEST_REQUIRE(d_test_suite_block(suite,
                                      "hooked"));
    D_TEST_REQUIRE(d_test_suite_test(suite,
                                     "one"));
    D_TEST_CHECK(suite,
                 true);
    D_TEST_REQUIRE(d_test_suite_test(suite,
                                     "two"));
    D_TEST_CHECK(suite,
                 true);
    D_TEST_REQUIRE(!d_test_suite_hooks(NULL,
                                       &hooks));
    free(d_tests_test_suite_report(suite,
                                   stream,
                                   NULL,
                                   &summary));
    D_TEST_REQUIRE( (dj_internal_tests_test_suite_life.befores == 2) &&
                    (dj_internal_tests_test_suite_life.afters == 2) );

    // stopped before a block: it is not set up, nor torn down
    d_internal_tests_test_suite_life_reset();
    options.stop_on_failure = true;
    suite = d_internal_tests_test_suite_life_suite(&options,
                                                   &stream);
    D_TEST_REQUIRE(suite != NULL);
    D_TEST_REQUIRE(d_test_suite_add_module(suite,
                                           &stopped));
    free(d_tests_test_suite_report(suite,
                                   stream,
                                   NULL,
                                   &summary));
    D_TEST_REQUIRE( (dj_internal_tests_test_suite_life.setups == 0)     &&
                    (dj_internal_tests_test_suite_life.teardowns == 0)  &&
                    (summary.tests_not_run == 1) );

    return true;
}

/**
 * @brief A listener that resumes a paused run as a block starts.
 *
 * @param[in] _context  the suite.
 * @param[in] _payload  the event.
 * @return D_TEST_VERDICT_PASS.
 */
static int
d_internal_tests_test_suite_life_resume(
    void*                               _context,
    const struct dj_test_event_payload* _payload
)
{
    const struct dj_test_suite_event_node* const node =
        (const struct dj_test_suite_event_node*)_payload->context;

    if (node->kind == D_TEST_SUITE_NODE_BLOCK)
    {
        d_test_suite_resume((struct dj_test_suite*)_context);
    }

    return D_TEST_VERDICT_PASS;
}

/*
d_tests_test_suite_life_pausing
  A paused run.
  Tests the following:
  - a test that pauses the run keeps the tests after it from running: they
    are skipped, "paused", and their clock does not run
  - with paused_tests omit they are left out of the report and the counts
  - resumed, the tests after run again
  - d_test_suite_paused says so; NULL is the suite a spec run is in
*/
bool
d_tests_test_suite_life_pausing(void)
{
    static const struct dj_test_case_spec rows[] =
    {
        D_TEST_CASE(d_internal_tests_test_suite_life_pause, "pauses"),
        D_TEST_CASE(d_internal_tests_test_suite_life_pass, "paused"),
        D_TEST_CASE(d_internal_tests_test_suite_life_pass, "resumed")
    };
    static const struct dj_test_block_spec blocks[] =
    {
        { "pausing", "pauses", rows, 2, NULL, NULL, NULL, NULL },
        { "resuming", "resumes", rows + 2, 1, NULL, NULL, NULL, NULL }
    };
    static const struct dj_test_module_spec module =
    {
        "pause", "pausing", blocks, 2, NULL, NULL
    };

    struct dj_test_suite_options options = {0};
    struct dj_test_summary       summary = {0};
    FILE*                        stream  = NULL;
    struct dj_test_suite*        suite   = NULL;
    char*                        report  = NULL;

    // reported: skipped, "paused", until a block start resumes the run
    d_internal_tests_test_suite_life_reset();
    d_test_suite_options_init(&options);
    suite = d_internal_tests_test_suite_life_suite(&options,
                                                   &stream);
    D_TEST_REQUIRE(suite != NULL);
    D_TEST_REQUIRE(!d_test_suite_paused(suite));
    D_TEST_REQUIRE(d_test_suite_on(suite,
                                   D_TEST_EVENT_MODULE_START,
                                   d_internal_tests_test_suite_life_resume,
                                   suite) != 0);
    D_TEST_REQUIRE(d_test_suite_add_module(suite,
                                           &module));
    report = d_tests_test_suite_report(suite,
                                       stream,
                                       NULL,
                                       &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "paused"));
    free(report);
    D_TEST_REQUIRE( (dj_internal_tests_test_suite_life.ran == 2)  &&
                    (summary.tests == 3)                          &&
                    (summary.tests_skipped == 1) );

    // omitted: neither listed nor counted
    d_internal_tests_test_suite_life_reset();
    options.paused_tests = D_TEST_SUITE_PAUSED_OMIT;
    suite = d_internal_tests_test_suite_life_suite(&options,
                                                   &stream);
    D_TEST_REQUIRE(suite != NULL);
    D_TEST_REQUIRE(d_test_suite_on(suite,
                                   D_TEST_EVENT_MODULE_START,
                                   d_internal_tests_test_suite_life_resume,
                                   suite) != 0);
    D_TEST_REQUIRE(d_test_suite_add_module(suite,
                                           &module));
    report = d_tests_test_suite_report(suite,
                                       stream,
                                       NULL,
                                       &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(!d_tests_test_suite_contains(report,
                                               "[FAIL]"));
    D_TEST_EXPECT(!d_tests_test_suite_contains(report,
                                               "no checks"));
    free(report);
    D_TEST_REQUIRE( (dj_internal_tests_test_suite_life.ran == 2)  &&
                    (summary.tests == 2)                          &&
                    (summary.tests_skipped == 0) );

    return true;
}

/*
d_tests_test_suite_life_limit
  A test's time limit, as the after mode holds it.
  Tests the following:
  - a test that returns past its row's limit fails, saying how long it ran
  - a row's own limit wins over the options' timeout_ms; a row with none
    takes the options'
  - a test within its limit passes
*/
bool
d_tests_test_suite_life_limit(void)
{
    static const struct dj_test_case_spec over[] =
    {
        D_TEST_CASE_TIMEOUT(
            d_internal_tests_test_suite_life_slow, "too slow", 5)
    };
    static const struct dj_test_case_spec within[] =
    {
        D_TEST_CASE_TIMEOUT(
            d_internal_tests_test_suite_life_slow, "in time", 60000)
    };
    static const struct dj_test_case_spec unlimited[] =
    {
        D_TEST_CASE(d_internal_tests_test_suite_life_slow, "the options' limit")
    };
    static const struct dj_test_block_spec blocks[] =
    {
        { "over",      "", over,      1, NULL, NULL, NULL, NULL },
        { "within",    "", within,    1, NULL, NULL, NULL, NULL },
        { "unlimited", "", unlimited, 1, NULL, NULL, NULL, NULL }
    };
    static const struct dj_test_module_spec module =
    {
        "limits", "time limits", blocks, 3, NULL, NULL
    };

    struct dj_test_suite_options options = {0};
    struct dj_test_summary       summary = {0};
    FILE*                        stream  = NULL;
    struct dj_test_suite*        suite   = NULL;
    char*                        report  = NULL;

    // the rows' own limits; no run limit
    d_test_suite_options_init(&options);
    options.timeout_mode = D_TEST_SUITE_TIMEOUT_AFTER;
    options.timeout_ms   = 0;
    suite = d_internal_tests_test_suite_life_suite(&options,
                                                   &stream);
    D_TEST_REQUIRE(suite != NULL);
    D_TEST_REQUIRE(d_test_suite_add_module(suite,
                                           &module));
    report = d_tests_test_suite_report(suite,
                                       stream,
                                       NULL,
                                       &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "over its 5 ms limit"));
    free(report);
    D_TEST_REQUIRE(summary.tests_failed == 1);

    // the run's limit for the row without one; the rows' own still win
    options.timeout_ms = 10;
    suite = d_internal_tests_test_suite_life_suite(&options,
                                                   &stream);
    D_TEST_REQUIRE(suite != NULL);
    D_TEST_REQUIRE(d_test_suite_add_module(suite,
                                           &module));
    report = d_tests_test_suite_report(suite,
                                       stream,
                                       NULL,
                                       &summary);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "over its 10 ms limit"));
    free(report);
    D_TEST_REQUIRE(summary.tests_failed == 2);

    return true;
}

// dj_internal_tests_test_suite_life_pair
//   struct: an element compared by a comparator of its own: only `key`
// counts.
struct dj_internal_tests_test_suite_life_pair
{
    int key;
    int noise;
};

static int
d_internal_tests_test_suite_life_by_key(
    const void* _a,
    const void* _b
)
{
    const struct dj_internal_tests_test_suite_life_pair* const a =
        (const struct dj_internal_tests_test_suite_life_pair*)_a;
    const struct dj_internal_tests_test_suite_life_pair* const b =
        (const struct dj_internal_tests_test_suite_life_pair*)_b;

    return (a->key > b->key) - (a->key < b->key);
}

/*
d_tests_test_suite_life_arrays
  The arrays-equal check.
  Tests the following:
  - equal arrays hold, by their bytes or by a comparator
  - a difference fails, listing each differing index and its elements'
    bytes, the count first
  - past array_diffs differences the rest is "..."
  - NULL arrays are equal to each other, or with no elements
*/
bool
d_tests_test_suite_life_arrays(void)
{
    const int a[5] = { 1, 2, 3, 4, 5 };
    const int b[5] = { 1, 2, 3, 4, 5 };
    const int c[5] = { 1, 9, 3, 9, 9 };
    const struct dj_internal_tests_test_suite_life_pair
    p[2] = { { 1, 7 }, { 2, 8 } };
    const struct dj_internal_tests_test_suite_life_pair
    q[2] = { { 1, 0 }, { 2, 0 } };

    struct dj_test_suite_options options = {0};
    FILE*                        stream  = NULL;
    struct dj_test_suite*        suite   = NULL;
    char*                        report  = NULL;

    d_test_suite_options_init(&options);
    options.show        = D_TEST_SUITE_SHOW_CHECKS;
    options.array_diffs = 2;
    suite = d_internal_tests_test_suite_life_suite(&options,
                                                   &stream);
    D_TEST_REQUIRE(suite != NULL);
    D_TEST_REQUIRE(d_test_suite_test(suite,
                                     "arrays"));
    D_TEST_REQUIRE(D_TEST_CHECK_ARRAY_EQ(suite,
                                         a,
                                         b,
                                         5));
    D_TEST_REQUIRE(D_TEST_CHECK_ARRAY_EQ_CMP(
                       suite,
                       p,
                       q,
                       2,
                       d_internal_tests_test_suite_life_by_key));
    D_TEST_REQUIRE(!D_TEST_CHECK_ARRAY_EQ(suite,
                                          p,
                                          q,
                                          2));
    D_TEST_REQUIRE(!D_TEST_CHECK_ARRAY_EQ(suite,
                                          a,
                                          c,
                                          5));
    D_TEST_REQUIRE(d_test_suite_check_array_at(suite,
                                               "nulls",
                                               NULL,
                                               NULL,
                                               3,
                                               sizeof(int),
                                               NULL,
                                               NULL,
                                               0));
    D_TEST_REQUIRE(!d_test_suite_check_array_at(suite,
                                                "one null",
                                                a,
                                                NULL,
                                                3,
                                                sizeof(int),
                                                NULL,
                                                NULL,
                                                0));
    D_TEST_REQUIRE(d_test_suite_check_array_at(suite,
                                               "none",
                                               a,
                                               NULL,
                                               0,
                                               sizeof(int),
                                               NULL,
                                               NULL,
                                               0));
    report = d_tests_test_suite_report(suite,
                                       stream,
                                       NULL,
                                       NULL);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "3 of 5 elements differ: "));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "; ..."));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[1] "));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "one array is NULL"));
    free(report);

    return true;
}

/**
 * @brief Makes a path in the leaf's output directory.
 *
 * @param[out] _path  the path.
 * @param[in]  _size  its room.
 * @param[in]  _name  the file's name.
 * @return `true` when it fit.
 */
static bool
d_internal_tests_test_suite_life_path(
    char*       _path,
    size_t      _size,
    const char* _name
)
{
    const int length = snprintf(_path,
                                _size,
                                "%s/%s",
                                D_TESTS_TEST_SUITE_LIFE_DIR,
                                _name);

    return ( (length > 0) &&
             ((size_t)length < _size) );
}

static bool
d_internal_tests_test_suite_life_odd_name(void)
{
    D_TEST_REQUIRE(1 < 2);

    return true;
}

/*
d_tests_test_suite_life_junit
  The JUnit report.
  Tests the following:
  - one testsuite per module and one testcase per test, classed
    module.block, with its time
  - a failure carries its first check's text, a skip its reason
  - the XML's five characters are escaped
  - a quiet run still writes it: it is the suite's own
  - a second report on one suite is refused, and a NULL path
*/
bool
d_tests_test_suite_life_junit(void)
{
    static const struct dj_test_case_spec rows[] =
    {
        D_TEST_CASE(d_internal_tests_test_suite_life_pass, "passes"),
        D_TEST_CASE(d_internal_tests_test_suite_life_fail, "fails"),
        D_TEST_CASE(d_internal_tests_test_suite_life_skip, "skips"),
        { "a<b & \"c\"", "escaped",
          d_internal_tests_test_suite_life_odd_name, 0u }
    };
    static const struct dj_test_block_spec blocks[] =
    {
        { "block", "all", rows, 4, NULL, NULL, NULL, NULL }
    };
    static const struct dj_test_module_spec module =
    {
        "junit", "the report", blocks, 1, NULL, NULL
    };

    struct dj_test_suite_options options = {0};
    FILE*                        stream  = NULL;
    struct dj_test_suite*        suite   = NULL;
    char                         path[512] = {0};
    char*                        xml     = NULL;

    D_TEST_REQUIRE(d_internal_tests_test_suite_life_path(path,
                                                         sizeof(path),
                                                         "dtest_junit.xml"));
    (void)remove(path);

    d_internal_tests_test_suite_life_reset();
    d_test_suite_options_init(&options);
    options.listeners = false;
    suite = d_internal_tests_test_suite_life_suite(&options,
                                                   &stream);
    D_TEST_REQUIRE(suite != NULL);
    D_TEST_REQUIRE(d_test_suite_report_junit(suite,
                                             path));
    D_TEST_REQUIRE(!d_test_suite_report_junit(suite,
                                              path));
    D_TEST_REQUIRE(!d_test_suite_report_junit(suite,
                                              NULL));
    D_TEST_REQUIRE(d_test_suite_add_module(suite,
                                           &module));
    free(d_tests_test_suite_report(suite,
                                   stream,
                                   NULL,
                                   NULL));

    xml = d_tests_test_suite_read_file(path);
    D_TEST_REQUIRE(xml != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(xml,
                                              "<testsuites"));
    D_TEST_EXPECT(d_tests_test_suite_contains(xml,
                                              "<testsuite name=\"junit\""));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      xml,
                      "<testcase classname=\"junit.block\" "
                      "name=\"d_internal_tests_test_suite_life_pass\" "
                      "time=\""));
    D_TEST_EXPECT(d_tests_test_suite_contains(xml,
                                              "<failure message=\"1 + 1 == 3"));
    D_TEST_EXPECT(d_tests_test_suite_contains(xml,
                                              "<skipped message=\"not "
                                              "today\"/>"));
    D_TEST_EXPECT(d_tests_test_suite_contains(xml,
                                              "name=\"a&lt;b &amp; "
                                              "&quot;c&quot;\""));
    free(xml);
    (void)remove(path);

    return true;
}
