/*******************************************************************************
* djinterp [test]                                                  fakes_tests.c
*
* Fakes scripts/dtest/dtest_fakes.py wrote of uart.h's functions, in a program
* that links them in place of the port's unit (dtest_fakes, REPLACES): each
* one's record, a value's result and a void's calls, a structure passed by
* value, a function pointer's parameter by the typedef the script gave it and
* by the header's, an array as its pointer, a string's result; mocks over
* them; and the code under test, report.c, reaching them as it calls the
* port. Registered tests, run by djinterp_c_test_main's main.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/fakes/fakes_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#define D_TEST_MODULE fakes
// std
#include <string.h>  // memcmp
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST
// tests
#include "./report.h"   // d_tests_report_*
#include "uart_fakes.h"  // the fakes, written as the program builds


// a handler of the port's bytes
static void
d_internal_tests_fakes_handler(
    int   _byte,
    void* _context
)
{
    (void)_byte;
    (void)_context;

    return;
}

D_TEST(fakes, records, "each fake keeps its calls, the report's among them")
{
    d_tests_uart_status_fake.return_val = 0;
    d_tests_uart_send_fake.return_val   = 5;
    D_TEST_EXPECT(d_tests_report_ready() == 5);
    D_TEST_EXPECT(d_tests_uart_send_fake.call_count == 1u);
    D_TEST_EXPECT(memcmp(d_tests_uart_send_fake.arg0_val, "ready", 5u) == 0);
    D_TEST_EXPECT(d_tests_uart_send_fake.arg1_val == 5u);
    D_TEST_EXPECT(D_TEST_FAKE_CALLED_AT(0, d_tests_uart_status));
    D_TEST_EXPECT(D_TEST_FAKE_CALLED_AT(1, d_tests_uart_send));

    // the port down: no send
    d_tests_uart_status_fake.return_val = -1;
    D_TEST_EXPECT(d_tests_report_ready() == -1);
    D_TEST_EXPECT(d_tests_uart_send_fake.call_count == 1u);

    // a void fake, and a string's result
    d_tests_uart_init(9600u);
    D_TEST_EXPECT(d_tests_uart_init_fake.arg0_val == 9600u);
    d_tests_uart_name_fake.return_val = "com1";
    D_TEST_EXPECT(d_tests_report_name_length() == 4u);

    return true;
}

D_TEST(fakes, kinds, "a structure, function pointers and an array, as faked")
{
    unsigned char into[4] = {0};

    // a structure by value: the fake keeps it whole
    d_tests_uart_frame_put_fake.return_val = 8;
    D_TEST_EXPECT(d_tests_report_frame(3) == 8);
    D_TEST_EXPECT(d_tests_uart_frame_put_fake.arg0_val.id == 3);
    D_TEST_EXPECT(d_tests_uart_frame_put_fake.arg0_val.data[7] == 7u);

    // a function pointer, by the typedef the script gave it
    d_tests_report_listen(&d_internal_tests_fakes_handler,
                          into);
    D_TEST_EXPECT(d_tests_uart_on_receive_fake.arg0_val ==
                  (d_tests_uart_on_receive_fake_arg0_t)
                      &d_internal_tests_fakes_handler);
    D_TEST_EXPECT(d_tests_uart_on_receive_fake.arg1_val == (void*)into);

    // and by the header's
    d_tests_uart_set_handler(&d_internal_tests_fakes_handler);
    D_TEST_EXPECT(d_tests_uart_set_handler_fake.arg0_val ==
                  &d_internal_tests_fakes_handler);

    // an array: its pointer
    d_tests_uart_read_fake.return_val = 2u;
    D_TEST_EXPECT(d_tests_report_drain(into, sizeof(into)) == 2u);
    D_TEST_EXPECT(d_tests_uart_read_fake.arg0_val == into);
    D_TEST_EXPECT(d_tests_uart_read_fake.arg1_val == sizeof(into));

    return true;
}

D_TEST(fakes, mocked, "mocks over the written fakes")
{
    struct dj_test_mock_expect* const status =
        D_TEST_MOCK_EXPECT(d_tests_uart_status);
    struct dj_test_mock_expect* const sent   =
        D_TEST_MOCK_EXPECT(d_tests_uart_send);
    struct dj_test_mock_expect* const read   =
        D_TEST_MOCK_EXPECT(d_tests_uart_read);
    unsigned char                     into[4] = {0};

    D_TEST_REQUIRE( (status)  &&
                    (sent)    &&
                    (read) );
    D_TEST_MOCK_RETURNS(status, int, 0);
    D_TEST_MOCK_ARG_STR_IS(sent, 0, D_TEST_STR_STARTS, "ready");
    D_TEST_MOCK_ARG_SIZE(sent, 1, D_TEST_OP_EQ, 5u);
    D_TEST_MOCK_RETURNS(sent, int, 7);
    D_TEST_EXPECT(d_tests_report_ready() == 7);

    // what an array's pointer points to, set
    D_TEST_MOCK_ARG_NOT_NULL(read, 0);
    D_TEST_MOCK_SETS(read, 0, unsigned char, 0x5Au);
    D_TEST_MOCK_RETURNS(read, size_t, 1u);
    D_TEST_EXPECT(d_tests_report_drain(into, sizeof(into)) == 1u);
    D_TEST_EXPECT(into[0] == 0x5Au);

    return true;
}
