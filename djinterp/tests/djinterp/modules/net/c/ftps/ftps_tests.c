/*******************************************************************************
* djinterp [net]                                                    ftps_tests.c
*
* The section of net's FTPS suite, in DTest's C face, module ftps: the TLS
* layer under the FTP client's own helpers, over ftp_tests_fake.h's scripted
* transport and the OpenSSL engine, as block adapter; then the blocks
* loopback (ftps_tests_loopback.c) and interop (ftps_tests_interop.c).
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/ftps/ftps_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.20
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./ftps_tests.h"  // corresponding header
// std
#include <stdbool.h>  // bool, true, false
#include <stddef.h>   // size_t
#include <string.h>   // strcpy
// djinterp
#include "../../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_text
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp.h"    // d_ftp_*
#include "../../../../../../inc/djinterp/modules/net/c/ftps/ftps.h"  // d_ftps_*
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls_openssl.h"  // the OpenSSL engine
#include "../../../../../../src/djinterp/modules/net/c/ftp/ftp_client_internal.h"  // the client's helpers
#include "../ftp/ftp_tests_fake.h"  // the scripted transport


// dj_internal_suite
//   variable: the suite d_tests_ftps records into; the tests' checks reach it
// through D_TESTS_FTPS_CHECK.
static struct dj_test_suite* dj_internal_suite = NULL;

// dj_internal_failed
//   variable: how many of this file's checks have failed, so its section can
// say whether its tests passed.
static size_t dj_internal_failed = 0u;

/**
 * @brief Counts a check that failed, and gives back whether it held.
 *
 * @param[in] _held  whether the check held.
 * @return `_held`.
 */
static
bool
d_tests_ftps_held(
    bool _held
)
{
    // a failure counts toward the section's result
    if (!_held)
    {
        ++dj_internal_failed;
    }

    return _held;
}

// D_TESTS_FTPS_CHECK
//   macro: one check of the open test, recorded with its condition's text,
// file and line.  A macro, so that the text and the line are the caller's.
#define D_TESTS_FTPS_CHECK(c)                                                  \
    d_tests_ftps_held(d_test_suite_check(dj_internal_suite,                    \
                                         ((c) ? true : false),                 \
                                         #c,                                   \
                                         __FILE__,                             \
                                         __LINE__))

static struct dj_ftps_client dj_internal_fc;

/**
 * @brief dj_internal_fc's kernel status, as d_ftps_client_tls_status gives it.
 *
 * @return the status.
 */
static
enum dj_tls_error
fc_tls(void)
{
    return d_ftps_client_tls_status(&dj_internal_fc);
}

/**
 * @brief The session of dj_internal_fc's that runs over `_k`.
 *
 * @param[in] _k  the connection.
 * @return the control connection's session, or the data connection's.
 */
static
struct dj_tls_session*
d_tests_ftps_session_of(
    const struct dj_ftp_connection* _k
)
{
    return (_k == &dj_internal_fc.ftp.control) ? &dj_internal_fc.control_tls
                                               : &dj_internal_fc.data_tls;
}

/**
 * @brief Starts a TLS session for ftp.example over the connection's scripted
 *        transport, as the layer's secure leaves one; the connection is secured
 *        when the session starts.
 *
 * @param[in,out] _k    the connection.
 * @param[in]     _ctx  the context.
 * @return 1 when secured; 0 otherwise.
 */
static
int
secured(
    struct dj_ftp_connection*    _k,
    const struct dj_tls_context* _ctx
)
{
    const struct dj_pack_text host = { "ftp.example", 11 };
    _k->secured =
        d_tls_session_init(d_tests_ftps_session_of(_k),
                           _ctx,
                           &_k->tcp.base,
                           host) == D_TLS_OK;

    return _k->secured;
}

/**
 * @brief Destroys the connection's TLS session, and marks it unsecured.
 *
 * @param[in,out] _k  the connection.
 */
static
void
unsecured(
    struct dj_ftp_connection* _k
)
{
    d_tls_session_destroy(d_tests_ftps_session_of(_k));
    _k->secured = false;

    return;
}

/**
 * @brief The TLS adapter: securing a connection, and judging failures under
 *        TLS.
 *
 * Tests the following: - skipped without the TLS engine - a handshake whose
 * transport times out: TIMED_OUT, no session, the TLS status TRANSPORT, and the
 * net error kept - a handshake whose peer hangs up: TLS, its status TRUNCATED -
 * under TLS, a read's transport failure judged TIMED_OUT, with its net error -
 * under TLS, a write cut short by a reset judged CLOSED, the net error
 * CONNECTION_RESET
 */
static
void
t_adapter_tls(void)
{
    struct dj_ftp_options o      = { 0 };
    struct dj_tls_config  c      = { 0 };
    struct dj_tls_context ctx    = { 0 };
    char                  buf[8];  // filled before it is read
    size_t                n      = 0;
    enum dj_ftp_io        st     = D_FTP_IO_OK;
    d_ftp_options_init(&o);
    o.verify_peer = false;
    o.verify_host = false;
    d_ftps_client_tls_config(&o,
                             &c);

    // without OpenSSL, or a context of it, the adapter goes untested
    if ( (!d_tls_engine_openssl())            ||
         (d_tls_context_init(&ctx,
                             d_tls_engine_openssl(),
                             &c) != D_TLS_OK) )
    {
        (void)d_test_suite_skip(dj_internal_suite,
                                "no TLS engine for the adapter's TLS half");

        return;
    }

    d_ftps_client_init(&dj_internal_fc,
                       &o,
                       &ctx);
    strcpy(dj_internal_fc.ftp.host,
           "ftp.example");
    // securing: a handshake whose transport times out leaves no session and
    // says why; one whose peer hangs up is TLS's failure
    d_tests_ftp_fake_on(&dj_internal_fc.ftp.control,
                        NULL,
                        D_NET_ERROR_TIMED_OUT,
                        0,
                        D_NET_OK);
    D_TESTS_FTPS_CHECK( (d_ftp_internal_client_secure(
                             &dj_internal_fc.ftp,
                             &dj_internal_fc.ftp.control) ==
                         D_FTP_ERROR_TIMED_OUT)                &&
                        (!dj_internal_fc.ftp.control.secured)  &&
                        (g_ftp_fake.out_len > 0) );
    D_TESTS_FTPS_CHECK( (fc_tls() == D_TLS_ERROR_TRANSPORT)  &&
                        (dj_internal_fc.ftp.net_error ==
                         D_NET_ERROR_TIMED_OUT)              &&
                        (dj_internal_fc.ftp.control.failure ==
                         D_NET_ERROR_TIMED_OUT) );
    d_tests_ftp_fake_on(&dj_internal_fc.ftp.control,
                        NULL,
                        D_NET_OK,
                        0,
                        D_NET_OK);
    D_TESTS_FTPS_CHECK( (d_ftp_internal_client_secure(
                             &dj_internal_fc.ftp,
                             &dj_internal_fc.ftp.control) ==
                         D_FTP_ERROR_TLS)                      &&
                        (!dj_internal_fc.ftp.control.secured)  &&
                        (fc_tls() == D_TLS_ERROR_TRUNCATED)    &&
                        (dj_internal_fc.ftp.net_error == D_NET_OK) );
    // in force: a read's transport error, then a write's, reach the judgment
    d_tests_ftp_fake_on(&dj_internal_fc.ftp.control,
                        NULL,
                        D_NET_ERROR_TIMED_OUT,
                        0,
                        D_NET_OK);
    D_TESTS_FTPS_CHECK(secured(&dj_internal_fc.ftp.control,
                               &ctx));
    st = d_ftp_internal_client_read(&dj_internal_fc.ftp,
                                    &dj_internal_fc.ftp.control,
                                    buf,
                                    sizeof buf,
                                    &n);
    D_TESTS_FTPS_CHECK( (st == D_FTP_IO_TRANSPORT)  &&
                        (d_ftp_internal_client_failure(
                             &dj_internal_fc.ftp,
                             &dj_internal_fc.ftp.control,
                             st,
                             D_FTP_ERROR_CLOSED) ==
                         D_FTP_ERROR_TIMED_OUT)     &&
                        (dj_internal_fc.ftp.net_error ==
                         D_NET_ERROR_TIMED_OUT) );
    unsecured(&dj_internal_fc.ftp.control);
    d_tests_ftp_fake_on(&dj_internal_fc.ftp.control,
                        NULL,
                        D_NET_OK,
                        0,
                        D_NET_ERROR_CONNECTION_RESET);
    D_TESTS_FTPS_CHECK(secured(&dj_internal_fc.ftp.control,
                               &ctx));
    st = d_ftp_internal_client_write(&dj_internal_fc.ftp,
                                     &dj_internal_fc.ftp.control,
                                     "NOOP\r\n",
                                     6);
    D_TESTS_FTPS_CHECK( (st == D_FTP_IO_TRUNCATED)  &&
                        (d_ftp_internal_client_failure(
                             &dj_internal_fc.ftp,
                             &dj_internal_fc.ftp.control,
                             st,
                             D_FTP_ERROR_CLOSED) ==
                         D_FTP_ERROR_CLOSED)        &&
                        (dj_internal_fc.ftp.net_error ==
                         D_NET_ERROR_CONNECTION_RESET) );
    unsecured(&dj_internal_fc.ftp.control);
    d_tls_context_destroy(&ctx);

    return;
}

/*
d_tests_ftps
  The suite's section: opens module ftps, then the block adapter's one test,
  then the blocks loopback and interop, which open their own. True if every
  check of the three passed.
  Tests the following:
  - the TLS adapter
  - the loopback block (d_tests_ftps_loopback)
  - the interop block, against a real server where one is named
    (d_tests_ftps_interop)
*/
bool
d_tests_ftps(
    struct dj_test_suite* _suite
)
{
    const size_t before   = dj_internal_failed;
    bool         loopback = true;
    bool         interop  = true;

    dj_internal_suite = _suite;
    (void)d_test_suite_module(_suite,
                              "ftps");
    (void)d_test_suite_describe(_suite,
                                "FTPS: the TLS layer over the FTP client, "
                                "over a scripted transport, over loopback "
                                "against a threaded server, and against a "
                                "real server where one is named");
    (void)d_test_suite_block(_suite,
                             "adapter");
    (void)d_test_suite_test(_suite,
                            "TLS adapter");
    t_adapter_tls();

    loopback = d_tests_ftps_loopback(_suite);
    interop  = d_tests_ftps_interop(_suite);

    return ( (dj_internal_failed == before)  &&
             (loopback)                      &&
             (interop) );
}
