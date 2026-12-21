/*******************************************************************************
* djinterp [net]                                             smtp_tests_main.cpp
*
* Runs the SMTP C++ facade's tests; without a 64-bit integer type there
* are none, and it says so.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/smtp/smtp_tests_main.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./smtp_tests.hpp"  // the suite
// std
#include <csignal>  // std::signal, SIGPIPE
// posix
#include <unistd.h>  // alarm

#if !(D_INTERNAL_NET_HAS_INT64 == 1)


/*
tests_smtp_without_int64
  Without a 64-bit integer type: nothing to test.
  Tests the following:
  - one test, skipped, saying why
*/
static
bool
tests_smtp_without_int64()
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
tests_smtp_without_int64_spec()
{
    static const struct dj_test_case_spec   ROWS[]   =
    {
        D_TEST_CASE(tests_smtp_without_int64,
                    "int64")
    };
    static const struct dj_test_block_spec  BLOCKS[] =
    {
        { "smtp", "net/smtp/smtp.hpp", ROWS, 1u }
    };
    static const struct dj_test_module_spec MODULE   =
    {
        "cpp_net_smtp",
        "net/smtp/smtp.hpp, without a 64-bit integer type",
        BLOCKS,
        1u
    };

    return &MODULE;
}

#endif  // D_INTERNAL_NET_HAS_INT64

/*
main
  Arms the watchdog, ignores SIGPIPE for the sockets, and runs the suite
through DTest, which reports each test and the tally; without a 64-bit
integer type there is nothing to test, and the run says so as a skipped
test.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    const struct dj_test_module_spec* modules[1] = { NULL };

    (void)::alarm(60u);
    (void)std::signal(SIGPIPE,
                      SIG_IGN);

#if (D_INTERNAL_NET_HAS_INT64 == 1)
    modules[0] = ::djinterp::testing::tests_smtp_spec();
#else
    modules[0] = tests_smtp_without_int64_spec();
#endif  // D_INTERNAL_NET_HAS_INT64

    const int code = d_test_run_modules(_argc,
                                        _argv,
                                        "djinterp [net] smtp C++ facade tests",
                                        modules,
                                        1u);

#if (D_INTERNAL_NET_HAS_INT64 == 1)
    // the certificates the TLS tests made go once every test has run
    ::djinterp::testing::tests_smtp_finish();
#endif  // D_INTERNAL_NET_HAS_INT64

    return code;
}
