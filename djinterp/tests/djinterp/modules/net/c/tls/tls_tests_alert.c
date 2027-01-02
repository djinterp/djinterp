/*******************************************************************************
* djinterp [net]                                               tls_tests_alert.c
*
* Tests of the TLS kernel's alert vocabulary: each alert's RFC name, and what
* it means for a session. Pure lookups, so no engine and no certificates are
* needed.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/tls/tls_tests_alert.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./tls_tests.h"  // corresponding header
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t
// std
#include <string.h>  // strcmp


/**
 * @brief Whether an alert is named `_name`, and means `_error` for a session.
 *
 * @param[in] _alert  the alert's number.
 * @param[in] _name   the name expected; NULL for none.
 * @param[in] _error  the error expected.
 * @return true if both hold; false otherwise.
 */
static
bool
d_internal_tests_tls_alert_is(
    int32_t           _alert,
    const char*       _name,
    enum dj_tls_error _error
)
{
    const char* const name = d_tls_alert_name(_alert);

    // no name expected: none given
    if (!_name)
    {
        return ( (name == NULL) &&
                 (d_tls_alert_error(_alert) == _error) );
    }

    return ( (name != NULL)        &&
             (strcmp(name,
                     _name) == 0)  &&
             (d_tls_alert_error(_alert) == _error) );
}

/*
d_tests_tls_alerts
  The alert vocabulary.
  Tests the following:
  - general_error, which RFC 9846 adds, is 117, is named "general_error", and
    is a protocol error for a session
  - its neighbours keep their names and meanings: certificate_required (116),
    a verification failure, and no_application_protocol (120), a handshake one
  - close_notify closes, and internal_error is the backend's
  - 118, unassigned, has no name and is a protocol error, as a conforming peer
    never sends it
  - D_TLS_ALERT_NONE has no name and is no failure
*/
bool
d_tests_tls_alerts(
    struct dj_test_suite* _suite
)
{
    const bool general =
        ( (D_TLS_ALERT_GENERAL_ERROR == 117) &&
          (d_internal_tests_tls_alert_is(117,
                                         "general_error",
                                         D_TLS_ERROR_PROTOCOL)) );
    const bool neighbours =
        ( (d_internal_tests_tls_alert_is(116,
                                         "certificate_required",
                                         D_TLS_ERROR_VERIFY))     &&
          (d_internal_tests_tls_alert_is(120,
                                         "no_application_protocol",
                                         D_TLS_ERROR_HANDSHAKE))  &&
          (d_internal_tests_tls_alert_is(D_TLS_ALERT_CLOSE_NOTIFY,
                                         "close_notify",
                                         D_TLS_ERROR_CLOSED))     &&
          (d_internal_tests_tls_alert_is(D_TLS_ALERT_INTERNAL_ERROR,
                                         "internal_error",
                                         D_TLS_ERROR_BACKEND)) );
    const bool unnamed =
        ( (d_internal_tests_tls_alert_is(118,
                                         NULL,
                                         D_TLS_ERROR_PROTOCOL)) &&
          (d_internal_tests_tls_alert_is(D_TLS_ALERT_NONE,
                                         NULL,
                                         D_TLS_OK)) );

    const bool first  = D_TESTS_NET_ASSERT(general,
                                           "d_tls_alert_name",
                                           "general_error is 117, named, and "
                                           "a protocol error",
                                           _suite);
    const bool second = D_TESTS_NET_ASSERT(neighbours,
                                           "d_tls_alert_error",
                                           "116, 120, close_notify and "
                                           "internal_error keep their names "
                                           "and meanings",
                                           _suite);
    const bool third  = D_TESTS_NET_ASSERT(unnamed,
                                           "d_tls_alert_name",
                                           "an unassigned alert and none "
                                           "have no name",
                                           _suite);

    return ( (first)   &&
             (second)  &&
             (third) );
}
