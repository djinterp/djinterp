/*******************************************************************************
* djinterp [net]                                              tls_tests_main.cpp
*
* Runs the TLS layer's tests; without an engine, or a 64-bit integer type,
* there are none, and it says so.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/tls/tls_tests_main.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./tls_tests.hpp"  // the suite
// posix
#include <unistd.h>  // alarm

#if !(D_INTERNAL_NET_HAS_INT64 == 1)


/*
tests_tls_without_int64
  Without a 64-bit integer type: nothing to test.
  Tests the following:
  - one test, skipped, saying why
*/
static
bool
tests_tls_without_int64()
{
    D_TEST_SKIP("no 64-bit integer type: nothing to test");
}

/**
 * @brief The module of the one test a build without a 64-bit integer type runs,
 *        which says there is nothing to test.
 *
 * @return the module; static, never NULL.
 */
static
const struct dj_test_module_spec*
tests_tls_without_int64_spec()
{
    static const struct dj_test_case_spec   ROWS[]   =
    {
        D_TEST_CASE(tests_tls_without_int64,
                    "int64")
    };
    static const struct dj_test_block_spec  BLOCKS[] =
    {
        { "tls", "net/tls/tls.hpp", ROWS, 1u }
    };
    static const struct dj_test_module_spec MODULE   =
    {
        "cpp_net_tls",
        "net/tls/tls.hpp, without a 64-bit integer type",
        BLOCKS,
        1u
    };

    return &MODULE;
}

#endif  // D_INTERNAL_NET_HAS_INT64

#if (D_INTERNAL_NET_HAS_INT64 == 1)

/*
tests_tls_without_engine
  Without an OpenSSL-family engine: nothing to test.
  Tests the following:
  - one test, skipped, saying why
*/
static
bool
tests_tls_without_engine()
{
    D_TEST_SKIP("no OpenSSL-family engine: nothing to test");
}

/**
 * @brief The module of the one test a build without an OpenSSL-family engine
 *        runs, which says there is nothing to test.
 *
 * @return the module; static, never NULL.
 */
static
const struct dj_test_module_spec*
tests_tls_without_engine_spec()
{
    static const struct dj_test_case_spec   ROWS[]   =
    {
        D_TEST_CASE(tests_tls_without_engine,
                    "engine")
    };
    static const struct dj_test_block_spec  BLOCKS[] =
    {
        { "tls", "net/tls/tls.hpp", ROWS, 1u }
    };
    static const struct dj_test_module_spec MODULE   =
    {
        "cpp_net_tls",
        "net/tls/tls.hpp, without an OpenSSL-family engine",
        BLOCKS,
        1u
    };

    return &MODULE;
}

#endif  // D_INTERNAL_NET_HAS_INT64

/*
main
  Arms the watchdog and runs the suite through DTest, which reports each
test and the tally; without an OpenSSL-family engine, or a 64-bit integer
type, there is nothing to test, and the run says so as a skipped test.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    const struct dj_test_module_spec* modules[1] = { NULL };

    (void)::alarm(60u);

#if (D_INTERNAL_NET_HAS_INT64 == 1)
    modules[0] = (::djinterp::testing::tests_tls_engine())
               ? ::djinterp::testing::tests_tls_spec()
               : tests_tls_without_engine_spec();
#else
    modules[0] = tests_tls_without_int64_spec();
#endif  // D_INTERNAL_NET_HAS_INT64

    return d_test_run_modules(_argc,
                              _argv,
                              "djinterp [net] tls C++ layer tests",
                              modules,
                              1u);
}
