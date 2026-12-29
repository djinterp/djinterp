/*******************************************************************************
* djinterp [test]                                             fakes_wrap_tests.c
*
* Fakes scripts/dtest/dtest_fakes.py wrote of two of uart.h's functions as the
* link's wrappers (dtest_fakes, WRAP), in a program that links the port's unit
* behind them: the report's calls reach the fakes, their records and mocks;
* D_TEST_FAKE_REAL reaches the real function, to call it or to answer the
* fake's calls; and the unit's other functions are its own. Where the link
* wraps no call (D_TEST_WRAPPED_FAKES 0, off an ELF system) the tests skip.
* Registered tests, run by djinterp_c_test_main's main.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/fakes/fakes_wrap_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#define D_TEST_MODULE fakes_wrap
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST
#include "../../../../../../inc/djinterp/modules/test/c/test_wrap.h"   // the wrap
// tests
#include "./report.h"   // d_tests_report_*
#include "./uart.h"     // dj_tests_uart_errors, d_tests_uart_init
#include "uart_fakes.h"  // the wrappers, written as the program builds


D_TEST(wrap, reached, "the report's calls reach the wrappers")
{
#if D_TEST_WRAPPED_FAKES
    struct dj_test_mock_expect* const sent =
        D_TEST_MOCK_EXPECT(d_tests_uart_send);

    D_TEST_REQUIRE(sent != NULL);
    d_tests_uart_status_fake.return_val = 0;
    D_TEST_MOCK_ARG_STR(sent, 0, "ready");
    D_TEST_MOCK_RETURNS(sent, int, 9);
    D_TEST_EXPECT(d_tests_report_ready() == 9);
    D_TEST_EXPECT(d_tests_uart_status_fake.call_count == 1u);
    D_TEST_EXPECT(d_tests_uart_send_fake.call_count == 1u);
#else
    D_TEST_SKIP("the link wraps no call here: an ELF system's alone do");
#endif

    return true;
}

D_TEST(wrap, real, "the real functions behind the wrappers, and the rest")
{
#if D_TEST_WRAPPED_FAKES
    const int errors = dj_tests_uart_errors;

    // the real send through the fake: it refuses, the port not set up
    d_tests_uart_status_fake.custom_fake =
        D_TEST_FAKE_REAL(d_tests_uart_status);
    d_tests_uart_send_fake.custom_fake   = D_TEST_FAKE_REAL(d_tests_uart_send);
    D_TEST_EXPECT(d_tests_report_ready() == -1);
    D_TEST_EXPECT(d_tests_uart_status_fake.call_count == 1u);
    D_TEST_EXPECT(d_tests_uart_send_fake.call_count == 0u);

    // the unit's own d_tests_uart_init, not faked, sets the port up
    d_tests_uart_init(9600u);
    D_TEST_EXPECT(d_tests_report_ready() == 5);
    D_TEST_EXPECT(d_tests_uart_send_fake.call_count == 1u);
    D_TEST_EXPECT(D_TEST_FAKE_REAL(d_tests_uart_send)(NULL, 0u) == -1);
    D_TEST_EXPECT(dj_tests_uart_errors == errors + 1);
    D_TEST_EXPECT(d_tests_uart_send_fake.call_count == 1u);
    d_tests_uart_init(0u);
#else
    D_TEST_SKIP("the link wraps no call here: an ELF system's alone do");
#endif

    return true;
}
