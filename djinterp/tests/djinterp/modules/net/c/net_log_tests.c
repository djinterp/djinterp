/*******************************************************************************
* djinterp [net]                                                 net_log_tests.c
*
*   The suite of net's codes for the log (net_log.h), in DTest's C face: the
* table's rows against dj_net_error and against the classes and grades
* ruled for them (the log's decisions 78 and 81, net's 50), its templates,
* and its registration.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/net_log_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.19
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./net_log_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // strcmp
// djinterp
#include "../../../../../inc/djinterp/modules/net/c/net_log.h"  // under test
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, uint16_t


//==============================================================================
// HARNESS
//==============================================================================

// D_TESTS_NET_LOG_CHECK
//   macro: records one check against the open test.  A macro, so that
// D_TEST_CHECK takes the caller's condition and line.
#define D_TESTS_NET_LOG_CHECK(_cond)  D_TEST_CHECK(dj_internal_suite, _cond)

// dj_internal_suite
//   state: the suite every check goes to, set by the section.
static struct dj_test_suite* dj_internal_suite = NULL;

// dj_tests_net_log_row
//   struct: what a row must be: its enumerator, its code, its class and
// grade as ruled.
struct dj_tests_net_log_row
{
    int32_t                   number;
    const struct dj_msg_code* code;
    uint16_t                  class_id;
    uint16_t                  grade;
};

/**
 * @brief Every row against what it must be: numbered as its enumerator, of its
 *        table, with a name, its class and its grade; and the table holds them
 *        all, in their order.
 *
 * @param[in] _module  net's log module.
 * @param[in] _rows    the rows.
 * @param[in] _count   how many.
 */
static
void
d_tests_net_log_rows(
    const struct dj_msg_module*        _module,
    const struct dj_tests_net_log_row* _rows,
    size_t                             _count
)
{
    D_TESTS_NET_LOG_CHECK(_module->count == _count);

    // each row against the table's entry for its code
    for (size_t i = 0u; i < _count; ++i)
    {
        const struct dj_msg_code* code = _rows[i].code;

        D_TESTS_NET_LOG_CHECK( (code->number == _rows[i].number)      &&
                               (code->module == _module)              &&
                               (code->class_id == _rows[i].class_id)  &&
                               (code->grade == _rows[i].grade) );
        D_TESTS_NET_LOG_CHECK( (i < _module->count) &&
                               (_module->codes[i] == code) );
#if D_CFG_LOG_CODES
        D_TESTS_NET_LOG_CHECK( (code->name != NULL)  &&
                               (code->text != NULL)  &&
                               (code->facts != NULL) );
#endif  // D_CFG_LOG_CODES
    }

    return;
}

/**
 * @brief Every template compiles against its facts.
 *
 * @param[in] _module  net's log module.
 */
static
void
d_tests_net_log_templates(
    const struct dj_msg_module* _module
)
{
    const struct dj_msg_code*        bad   = NULL;
    struct dj_ostream_template_error error = {0};

    D_TESTS_NET_LOG_CHECK(d_log_module_check(_module,
                                             &bad,
                                             &error) ==
                          D_OSTREAM_TEMPLATE_OK);
    D_TESTS_NET_LOG_CHECK(bad == NULL);

    return;
}


//==============================================================================
// TESTS
//==============================================================================

/*
d_tests_net_log_table
  The table.
  Tests the following:
  - 21 rows, one for each code but D_NET_OK, numbered as dj_net_error
    numbers it, in order, of the table "net"
  - each row's class and grade as ruled
  - every template compiles against its facts
*/
static
void
d_tests_net_log_table(void)
{
    static const struct dj_tests_net_log_row rows[] =
    {
        { D_NET_ERROR_CLOSED, &dj_log_code_net_closed,
          D_MSG_CLASS_FORMAT_TRUNCATED, D_MSG_GRADE_FAILED },
        { D_NET_ERROR_WOULD_BLOCK, &dj_log_code_net_would_block,
          D_MSG_CLASS_IO_WOULD_BLOCK, D_MSG_GRADE_SOFT },
        { D_NET_ERROR_TIMED_OUT, &dj_log_code_net_timed_out,
          D_MSG_CLASS_IO_TIMED_OUT, D_MSG_GRADE_FAILED },
        { D_NET_ERROR_INTERRUPTED, &dj_log_code_net_interrupted,
          D_MSG_CLASS_IO_INTERRUPTED, D_MSG_GRADE_SOFT },
        { D_NET_ERROR_CONNECTION_RESET, &dj_log_code_net_connection_reset,
          D_MSG_CLASS_IO_RESET, D_MSG_GRADE_FAILED },
        { D_NET_ERROR_CONNECTION_REFUSED, &dj_log_code_net_connection_refused,
          D_MSG_CLASS_IO_REFUSED, D_MSG_GRADE_FAILED },
        { D_NET_ERROR_CONNECTION_ABORTED, &dj_log_code_net_connection_aborted,
          D_MSG_CLASS_IO_FAILED, D_MSG_GRADE_FAILED },
        { D_NET_ERROR_ADDRESS_IN_USE, &dj_log_code_net_address_in_use,
          D_MSG_CLASS_RESOURCE_IN_USE, D_MSG_GRADE_FAILED },
        { D_NET_ERROR_ADDRESS_INVALID, &dj_log_code_net_address_invalid,
          D_MSG_CLASS_FORMAT_MALFORMED, D_MSG_GRADE_REJECTED },
        { D_NET_ERROR_HOST_UNREACHABLE, &dj_log_code_net_host_unreachable,
          D_MSG_CLASS_IO_UNREACHABLE, D_MSG_GRADE_FAILED },
        { D_NET_ERROR_NETWORK_DOWN, &dj_log_code_net_network_down,
          D_MSG_CLASS_IO_UNREACHABLE, D_MSG_GRADE_FAILED },
        { D_NET_ERROR_ACCESS_DENIED, &dj_log_code_net_access_denied,
          D_MSG_CLASS_ACCESS_DENIED, D_MSG_GRADE_FAILED },
        { D_NET_ERROR_INVALID_ARGUMENT, &dj_log_code_net_invalid_argument,
          D_MSG_CLASS_ARGUMENT_INVALID, D_MSG_GRADE_REJECTED },
        { D_NET_ERROR_MESSAGE_TOO_LARGE, &dj_log_code_net_message_too_large,
          D_MSG_CLASS_QUANTITY_SIZE, D_MSG_GRADE_REJECTED },
        { D_NET_ERROR_TOO_MANY_OPEN_FILES, &dj_log_code_net_too_many_open_files,
          D_MSG_CLASS_RESOURCE_BUDGET, D_MSG_GRADE_FAILED },
        { D_NET_ERROR_OUT_OF_MEMORY, &dj_log_code_net_out_of_memory,
          D_MSG_CLASS_RESOURCE_MEMORY, D_MSG_GRADE_FAILED },
        { D_NET_ERROR_UNKNOWN, &dj_log_code_net_unknown,
          D_MSG_CLASS_GENERIC_CALLEE, D_MSG_GRADE_FAILED },
        { D_NET_ERROR_PROTOCOL, &dj_log_code_net_protocol,
          D_MSG_CLASS_FORMAT_MALFORMED, D_MSG_GRADE_FAILED },
        { D_NET_ERROR_UNSUPPORTED, &dj_log_code_net_unsupported,
          D_MSG_CLASS_OPERATION_UNSUPPORTED, D_MSG_GRADE_REJECTED },
        { D_NET_ERROR_ADDRESS_UNAVAILABLE, &dj_log_code_net_address_unavailable,
          D_MSG_CLASS_LOOKUP_NOT_FOUND, D_MSG_GRADE_FAILED },
        { D_NET_ERROR_HOST_NOT_FOUND, &dj_log_code_net_host_not_found,
          D_MSG_CLASS_LOOKUP_NOT_FOUND, D_MSG_GRADE_FAILED }
    };

    (void)d_test_suite_block(dj_internal_suite,
                             "net_log");
    (void)d_test_suite_test(dj_internal_suite,
                            "the table");

    D_TESTS_NET_LOG_CHECK(strcmp(dj_log_module_net.name,
                                 "net") == 0);
    d_tests_net_log_rows(&dj_log_module_net,
                         rows,
                         sizeof(rows) / sizeof(rows[0]));
    d_tests_net_log_templates(&dj_log_module_net);

    return;
}

/*
d_tests_net_log_add
  Registering.
  Tests the following:
  - the table registers, and again without harm
  - then a code is found by its number, and none for D_NET_OK
*/
static
void
d_tests_net_log_add(void)
{
    (void)d_test_suite_test(dj_internal_suite,
                            "registering");

    D_TESTS_NET_LOG_CHECK(d_net_log_add() == 0);
    D_TESTS_NET_LOG_CHECK(d_net_log_add() == 0);
    D_TESTS_NET_LOG_CHECK(
        d_log_code_find("net",
                        3u,
                        (int32_t)D_NET_ERROR_HOST_NOT_FOUND) ==
        &dj_log_code_net_host_not_found);
    D_TESTS_NET_LOG_CHECK(d_log_code_find("net",
                                          3u,
                                          (int32_t)D_NET_ERROR_CLOSED) ==
                          &dj_log_code_net_closed);
    D_TESTS_NET_LOG_CHECK(d_log_code_find("net",
                                          3u,
                                          (int32_t)D_NET_OK) == NULL);

    return;
}


//==============================================================================
// RUN
//==============================================================================

/*
d_tests_net_log
  The suite's section for net's log codes.
  Tests the following:
  - the table: a row for each code, its class and grade, and its templates
    (d_tests_net_log_table)
  - registering, twice without harm (d_tests_net_log_add)
*/
void
d_tests_net_log(
    struct dj_test_suite* _suite
)
{
    dj_internal_suite = _suite;

    (void)d_test_suite_module(_suite,
                              "net_log");
    (void)d_test_suite_describe(_suite,
                                "net's codes for the log");

    d_tests_net_log_table();
    d_tests_net_log_add();

    dj_internal_suite = NULL;

    return;
}
