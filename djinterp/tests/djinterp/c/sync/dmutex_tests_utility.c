/*******************************************************************************
* djinterp [sync]                                         dmutex_tests_utility.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/sync/dmutex_tests_utility.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "dmutex_tests.h"


/*
d_tests_hardware_concurrency
  Tests the d_thread_hardware_concurrency function.
  Tests the following:
  - returns a positive value (at least 1)
  - calling twice gives the same result
  - result is a reasonable value (< 4096 cores)
*/
bool d_tests_hardware_concurrency(
    struct dj_test_suite* _suite
)
{
    bool result;
    int  cores;
    int  cores2;

    d_test_suite_test(_suite, "hardware_concurrency");

    result = true;

    // test 1: returns at least 1
    cores  = d_thread_hardware_concurrency();
    result = D_TEST_CHECK_MSG(_suite,
                              "hw_concurrency_positive",
                              cores >= 1,
                              "d_thread_hardware_concurrency should return >= 1") && result;

    // test 2: consistent across calls
    cores2 = d_thread_hardware_concurrency();
    result = D_TEST_CHECK_MSG(_suite,
                              "hw_concurrency_consistent",
                              cores == cores2,
                              "Two calls should return the same value") && result;

    // test 3: reasonable upper bound
    result = D_TEST_CHECK_MSG(_suite,
                              "hw_concurrency_reasonable",
                              cores < 4096,
                              "Core count should be < 4096 (sanity check)") && result;

    return result;
}

/*
d_tests_backend
  Tests which threads dmutex.h takes.
  Tests the following:
  - exactly one of C11's threads, POSIX threads and Windows threads backs the
    types (they are tested in that order)
  - C11's threads only at C11 or later, and never on Windows, where Windows'
    own threads back them under MSVC and MinGW-w64 alike
*/
bool d_tests_backend(
    struct dj_test_suite* _suite
)
{
    bool result;
    int  backends;
    bool c11_allowed;
    bool windows;

    d_test_suite_test(_suite, "backend");

    result = true;

    // test 1: at least one backend; the first of them backs the types
    backends = D_MUTEX_HAS_C11_THREADS + D_MUTEX_HAS_PTHREAD +
               D_MUTEX_HAS_WINDOWS_THREADS;
    result   = D_TEST_CHECK_MSG(_suite,
                                "backend_one_at_least",
                                backends >= 1,
                                "dmutex.h should take one backend") && result;

    // test 2: C11's threads only at C11 or later
#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
    c11_allowed = true;
#else
    c11_allowed = false;
#endif
    result = D_TEST_CHECK_MSG(_suite,
                              "backend_c11_level",
                              !D_MUTEX_HAS_C11_THREADS || c11_allowed,
                              "C11's threads need C11 or later") && result;

    // test 3: Windows takes its own threads
#if defined(_WIN32) || defined(_WIN64)
    windows = true;
#else
    windows = false;
#endif
    result = D_TEST_CHECK_MSG(_suite,
                              "backend_windows",
                              !windows ||
                              (!D_MUTEX_HAS_C11_THREADS &&
                               D_MUTEX_HAS_WINDOWS_THREADS),
                              "Windows should take its own threads") && result;

    return result;
}

/*
d_tests_utility_all
  Aggregation function that runs all utility function tests.
*/
bool d_tests_utility_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_block(_suite, "utility_all");

    result = true;

    result = d_tests_hardware_concurrency(_suite) && result;
    result = d_tests_backend(_suite) && result;

    return result;
}
