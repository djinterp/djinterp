/*******************************************************************************
* djinterp [test]                                       test_suite_tests_leaks.c
*
* test_suite.h's suite, section 11: leak checks. The flags that turn them on
* and off, the summary of a run with no leak checker, and, in a run under
* valgrind or with LeakSanitizer, a test that leaks failing while a clean one
* passes. A block leaked on purpose is hidden from the checker while it
* judges, then found again and freed, so the program ends with nothing lost.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_leaks.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdlib.h>  // malloc, free
#include <string.h>  // memset, strstr
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uintptr_t
// valgrind
#if defined(__has_include)
    #if __has_include(<valgrind/memcheck.h>)
        #include <valgrind/memcheck.h>  // VALGRIND_DISABLE_ERROR_REPORTING
        #define D_INTERNAL_TESTS_LEAK_QUIET 1
    #endif  // <valgrind/memcheck.h>
#endif  // __has_include

// D_INTERNAL_TESTS_LEAK_QUIET_BEGIN, D_INTERNAL_TESTS_LEAK_QUIET_END
//   macro: under valgrind, the leak this suite makes on purpose is counted
// but not reported, so it is no error of the program's; elsewhere nothing.
#if defined(D_INTERNAL_TESTS_LEAK_QUIET)
    #define D_INTERNAL_TESTS_LEAK_QUIET_BEGIN  VALGRIND_DISABLE_ERROR_REPORTING
    #define D_INTERNAL_TESTS_LEAK_QUIET_END    VALGRIND_ENABLE_ERROR_REPORTING
#else
    #define D_INTERNAL_TESTS_LEAK_QUIET_BEGIN  ((void)0)
    #define D_INTERNAL_TESTS_LEAK_QUIET_END    ((void)0)
#endif  // D_INTERNAL_TESTS_LEAK_QUIET

// the inner tests' helpers
//------------------------------------------------------------------------------

// D_INTERNAL_TESTS_LEAK_KEY
//   constant: what a leaked block's address is mixed with, so no word in
// memory points at it while the checker looks.
#define D_INTERNAL_TESTS_LEAK_KEY  ((uintptr_t)0x5a5a5a5au)

// dj_internal_tests_test_suite_leaked
//   variable: the block the leaking test lost, its address mixed with the
// key; 0 for none.
static uintptr_t dj_internal_tests_test_suite_leaked = 0u;

// allocates a block and gives back only its mixed address, from a frame of
// its own, so the raw address is in no frame the test keeps
static uintptr_t
d_internal_tests_test_suite_lose_block(void)
{
    unsigned char* volatile block = (unsigned char*)malloc(48u);

    // filled, so the allocation is not optimised out
    if (block)
    {
        memset(block,
               7,
               48u);
    }

    return ( (uintptr_t)block ^ D_INTERNAL_TESTS_LEAK_KEY );
}

// overwrites the stack below the caller, where the block's address was
static void
d_internal_tests_test_suite_scrub(void)
{
    volatile unsigned char area[4096];

    memset((void*)area,
           0,
           sizeof(area));

    return;
}

// the inner tests
//------------------------------------------------------------------------------

static bool
d_internal_tests_test_suite_leak_none(void)
{
    char* const kept = (char*)malloc(16u);

    D_TEST_REQUIRE(kept != NULL);
    free(kept);

    return true;
}

static bool
d_internal_tests_test_suite_leak_one(void)
{
    dj_internal_tests_test_suite_leaked =
        d_internal_tests_test_suite_lose_block();
    d_internal_tests_test_suite_scrub();
    D_TEST_REQUIRE(dj_internal_tests_test_suite_leaked !=
                   D_INTERNAL_TESTS_LEAK_KEY);

    return true;
}

static const struct dj_test_case_spec
dj_internal_tests_test_suite_leak_rows[] =
{
    D_TEST_CASE(d_internal_tests_test_suite_leak_none,
                "frees what it takes"),
    D_TEST_CASE(d_internal_tests_test_suite_leak_one,
                "loses a block")
};

static const struct dj_test_case_spec
dj_internal_tests_test_suite_clean_rows[] =
{
    D_TEST_CASE(d_internal_tests_test_suite_leak_none,
                "frees what it takes"),
    D_TEST_CASE(d_internal_tests_test_suite_leak_none,
                "frees what it takes, again")
};

/**
 * @brief Runs rows as a one-block module in a quiet inner suite with leak
 *        checks on, and gives back its report.
 *
 * @param[in]  _rows     the rows.
 * @param[in]  _count    how many.
 * @param[out] _summary  receives the counts.
 * @return the report, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_test_suite_leak_run(
    const struct dj_test_case_spec* _rows,
    size_t                          _count,
    struct dj_test_summary*         _summary
)
{
    struct dj_test_block_spec    block   = {0};
    struct dj_test_module_spec   module  = {0};
    struct dj_test_suite_options options = {0};
    FILE*                        stream  = NULL;
    int                          code    = 0;
    struct dj_test_suite* const  suite   =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_TESTS,
                                 &stream);

    // no suite
    if (!suite)
    {
        return NULL;
    }

    block.name         = "inner_block";
    block.descriptor   = "the inner block";
    block.tests        = _rows;
    block.count        = _count;
    module.name        = "inner";
    module.descriptor  = "the inner module";
    module.blocks      = &block;
    module.count       = 1;

    d_test_suite_options_init(&options);
    options.stream     = stream;
    options.leak_check = true;
    d_test_suite_set_options(suite,
                             &options);
    d_test_suite_add_module(suite,
                            &module);

    return d_tests_test_suite_report(suite,
                                     stream,
                                     &code,
                                     _summary);
}

/*
d_tests_test_suite_leaks_flags
  Turning leak checks on and off.
  Tests the following:
  - the option starts from D_CFG_TEST_LEAK_CHECK, off in a build that sets
    none
  - --leak-check turns it on and --no-leak-check off, a later flag over an
    earlier
*/
bool
d_tests_test_suite_leaks_flags(void)
{
    struct dj_test_suite_options options = {0};
    char*                        on[2]   = { "tests",
                                             "--leak-check" };
    char*                        off[3]  = { "tests",
                                             "--leak-check",
                                             "--no-leak-check" };

    d_test_suite_options_init(&options);
    D_TEST_EXPECT(options.leak_check ==
                  (D_INTERNAL_TEST_SUITE_LEAK_CHECK != 0));
#if (D_CFG_TEST_LEAK_CHECK == 0)
    D_TEST_EXPECT(!options.leak_check);
#endif

    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             2,
                                             on) == 0);
    D_TEST_EXPECT(options.leak_check);
    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             3,
                                             off) == 0);
    D_TEST_EXPECT(!options.leak_check);

    return true;
}

/*
d_tests_test_suite_leaks_unchecked
  A run with no leak checker.
  Tests the following:
  - each test runs as it would without the setting, and passes
  - the summary says, once, that the tests were not checked
  - d_test_leak_found, asked directly, finds nothing and leaves its message
    empty, with or without a message to fill
*/
bool
d_tests_test_suite_leaks_unchecked(void)
{
    struct dj_test_summary summary = {0};
    char*                  report  = NULL;
    const char*            first   = NULL;

    // a run with a checker judges instead (d_tests_test_suite_leaks_found)
    if (d_test_leak_checker() != D_TEST_LEAK_NONE)
    {
        D_TEST_SKIP("this run has a leak checker");

        return true;
    }

    report = d_internal_tests_test_suite_leak_run(
                 dj_internal_tests_test_suite_clean_rows,
                 2u,
                 &summary);
    D_TEST_REQUIRE(report != NULL);
    first = strstr(report,
                   "leaks:   not checked: no leak checker");
    D_TEST_EXPECT(summary.tests_failed == 0);
    D_TEST_EXPECT(first != NULL);
    D_TEST_EXPECT( (!first) ||
                   (strstr(first + 1,
                           "leaks:   not checked") == NULL) );
    free(report);

    // with no checker there is nothing to find
    char message[64] = "untouched";

    D_TEST_EXPECT(!d_test_leak_found(d_test_leak_mark(),
                                     message,
                                     sizeof(message)));
    D_TEST_EXPECT(message[0] == '\0');
    D_TEST_EXPECT(!d_test_leak_found(0u,
                                     NULL,
                                     0u));

    return true;
}

/*
d_tests_test_suite_leaks_found
  A run under valgrind or with LeakSanitizer.
  Tests the following:
  - the test that frees what it takes passes; the one that loses a block
    fails on one check, saying it leaked
  - the lost block is found again and freed after the run; under valgrind
    its report is held back, so the program has no error of its own
*/
bool
d_tests_test_suite_leaks_found(void)
{
    struct dj_test_summary summary = {0};
    char*                  report  = NULL;

    // no checker, nothing to judge
    if (d_test_leak_checker() == D_TEST_LEAK_NONE)
    {
        D_TEST_SKIP("this run has no leak checker");

        return true;
    }

    dj_internal_tests_test_suite_leaked = 0u;
    D_INTERNAL_TESTS_LEAK_QUIET_BEGIN;
    report = d_internal_tests_test_suite_leak_run(
                 dj_internal_tests_test_suite_leak_rows,
                 2u,
                 &summary);
    D_INTERNAL_TESTS_LEAK_QUIET_END;

    // the block found again and freed, whatever the run said
    if (dj_internal_tests_test_suite_leaked != 0u)
    {
        free((void*)(dj_internal_tests_test_suite_leaked ^
                     D_INTERNAL_TESTS_LEAK_KEY));
        dj_internal_tests_test_suite_leaked = 0u;
    }

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.tests == 2);
    D_TEST_EXPECT(summary.tests_failed == 1);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "the test leaked no memory"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "it leaked"));
    free(report);

    return true;
}
