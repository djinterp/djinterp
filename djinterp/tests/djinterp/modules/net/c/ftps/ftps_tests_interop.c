/*******************************************************************************
* djinterp [net]                                            ftps_tests_interop.c
*
* FTP interop tests: the net/ftp/ client, plain, and the net/ftps/ client,
* over TLS through the TLS kernel's OpenSSL engine, against a real server.
*   Opt-in, like the SFTP integration: without FTP_TEST_PORT the suite skips.
*     FTP_TEST_PORT           plain FTP and explicit FTPS (AUTH TLS)
*     FTP_TEST_USER           an account that may write in its directory
*     FTP_TEST_PASSWORD
*     FTP_TEST_ADDRESS        where to connect for plain FTP; 127.0.0.1
*     FTP_TEST_CA             the server's certificate, or its CA: enables FTPS
*     FTP_TEST_TLS_HOST       the name the certificate is checked against;
*                             localhost
*     FTP_TEST_IMPLICIT_PORT  optional: implicit FTPS
*     FTP_TEST_REUSE_PORT     optional: a server requiring TLS session reuse
*                             on data connections, as vsftpd does by default
*   Every session uploads 300 KB, checks its SIZE, downloads and compares it,
* finds it in a listing, and deletes it, in passive and in active mode.
*   Block interop of the suite's module ftps: d_tests_ftps_interop runs each
* kind of session as a test, its outcome a note; what the environment does
* not name is a skipped test.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/ftps/ftps_tests_interop.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.29
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./ftps_tests.h"  // the suite
// std
#include <stdbool.h>  // bool, true, false
#include <stddef.h>   // size_t
#include <stdio.h>    // snprintf
#include <stdlib.h>   // atoi, strtoul
#include <string.h>   // memcpy, memcmp, strstr
// djinterp
#include "../../../../../../inc/djinterp/c/dstdlib.h"  // d_getenv_copy
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp.h"  // d_ftp_client_*
#include "../../../../../../inc/djinterp/modules/net/c/ftps/ftps.h"  // d_ftps_client_*
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls.h"  // dj_tls_context
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls_openssl.h"  // the OpenSSL engine


// dj_internal_suite
//   variable: the suite d_tests_ftps_interop records into; the tests' checks
// reach it through D_TESTS_FTP_INTEROP_CHECK.
static struct dj_test_suite* dj_internal_suite = NULL;

// dj_internal_failed
//   variable: how many of this file's checks have failed, so its section can
// say whether its tests passed.
static size_t dj_internal_failed = 0u;

// dj_internal_user, dj_internal_password
//   variable: FTP_TEST_USER's and FTP_TEST_PASSWORD's values, copied out of
// the environment for the options that point at them.
static char dj_internal_user[128];
static char dj_internal_password[128];

/**
 * @brief Counts a check that failed, and gives back whether it held.
 *
 * @param[in] _held  whether the check held.
 * @return `_held`.
 */
static
bool
d_tests_ftps_interop_held(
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

// D_TESTS_FTP_INTEROP_CHECK
//   macro: one check of the open test, recorded with its condition's text,
// file and line.  A macro, so that the text and the line are the caller's.
#define D_TESTS_FTP_INTEROP_CHECK(c)                                           \
    d_tests_ftps_interop_held(                                                 \
        d_test_suite_check(dj_internal_suite,                                  \
                           ((c) ? true : false),                               \
                           #c,                                                 \
                           __FILE__,                                           \
                           __LINE__))

static char dj_internal_body[300000];
static char dj_internal_back[400000];
static char dj_internal_listing[65536];

// dj_tests_ftp_interop_buffer
//   struct: where a download or a listing lands, and how much of it is used.
struct dj_tests_ftp_interop_buffer
{
    char*  data;
    size_t length;
    size_t capacity;
};

// dj_tests_ftp_interop_source
//   struct: an upload's bytes, and how far the client has read them.
struct dj_tests_ftp_interop_source
{
    const char* data;
    size_t      length;
    size_t      position;
};

/**
 * @brief Appends what a transfer delivers to the buffer `_context` names; what
 *        would not fit is refused as BUFFER_TOO_SMALL.
 *
 * @param[in,out] _context  the buffer.
 * @param[in]     _data     the bytes.
 * @param[in]     _size     how many.
 * @return D_FTP_OK; D_FTP_ERROR_BUFFER_TOO_SMALL for what would not fit.
 */
static
enum dj_ftp_error
sink_mem(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    struct dj_tests_ftp_interop_buffer* m = _context;

    // the buffer is the whole room a download gets
    if (m->length + _size > m->capacity)
    {
        return D_FTP_ERROR_BUFFER_TOO_SMALL;
    }

    memcpy(m->data + m->length,
           _data,
           _size);
    m->length += _size;

    return D_FTP_OK;
}

/**
 * @brief Hands a transfer the next part of the source `_context` names, at most
 *        `_capacity` bytes, and none at its end.
 *
 * @param[in,out] _context   the source.
 * @param[out]    _buffer    receives the bytes.
 * @param[in]     _capacity  the size of `_buffer`.
 * @param[out]    _out       receives how many; 0 at the end.
 * @return D_FTP_OK, always.
 */
static
enum dj_ftp_error
source_mem(
    void*   _context,
    void*   _buffer,
    size_t  _capacity,
    size_t* _out
)
{
    struct dj_tests_ftp_interop_source* s = _context;
    size_t                              n = s->length - s->position;

    // no more than the upload asks for
    if (n > _capacity)
    {
        n = _capacity;
    }

    memcpy(_buffer,
           s->data + s->position,
           n);
    s->position += n;
    *_out = n;

    return D_FTP_OK;
}

/**
 * @brief A variable's value, copied into `_buffer`, or `_fallback` when it is
 *        not set, is empty, or does not fit.
 *
 * @param[in]  _name      the variable's name.
 * @param[out] _buffer    receives the value, terminated.
 * @param[in]  _size      the size of `_buffer`.
 * @param[in]  _fallback  what to give when it is not set, is empty, or does not
 *                        fit.
 * @return the value, in `_buffer`; `_fallback` otherwise.
 */
static
const char*
env(
    const char* _name,
    char*       _buffer,
    size_t      _size,
    const char* _fallback
)
{
    size_t length = 0u;

    // set, not empty, and whole
    return ( (d_getenv_copy(_name,
                            _buffer,
                            _size,
                            &length) == 0) &&
             (length != 0u) )
               ? _buffer
               : _fallback;
}

/**
 * @brief Notes a failure under `_label` in the suite: the error, the last
 *        reply's code, and the TLS and net errors behind it.
 *
 * @param[in] _label  the session's label.
 * @param[in] _c      the client.
 * @param[in] _e      the error.
 */
static
void
report(
    const char*                 _label,
    const struct dj_ftp_client* _c,
    enum dj_ftp_error           _e
)
{
    (void)d_test_suite_note(dj_internal_suite,
                            "%s: %s (reply %u, tls %s, net %s)",
                            _label,
                            d_ftp_error_string(_e),
                            _c->reply.code,
                            d_tls_error_name(
                                (enum dj_tls_error)_c->security_status),
                            d_net_error_string(_c->net_error));

    return;
}

// one session: connect, login, and a file's whole life
/**
 * @brief A file's whole life over an open session: stored, sized, retrieved and
 *        compared, found in a listing, and deleted; then QUIT, and a line
 *        saying how it went.
 *
 * @param[in,out] _c         the client.
 * @param[in]     _label     the session's label.
 * @param[in]     _name      the file's name.
 * @param[in]     _failures  how many failures the suite had before, to say how
 *                           it went.
 */
static
void
session_file(
    struct dj_ftp_client* _c,
    const char*           _label,
    const char*           _name,
    size_t                _failures
)
{
    struct dj_tests_ftp_interop_source up      =
        { dj_internal_body, sizeof dj_internal_body, 0 };
    struct dj_tests_ftp_interop_buffer back    =
        { dj_internal_back, 0, sizeof dj_internal_back };
    struct dj_tests_ftp_interop_buffer listing =
        { dj_internal_listing, 0, sizeof dj_internal_listing - 1u };
    enum dj_ftp_listing_format         format  = D_FTP_LISTING_AUTO;
    enum dj_ftp_error                  e       = D_FTP_OK;

    e = d_ftp_client_store(_c,
                           _name,
                           source_mem,
                           &up);
    D_TESTS_FTP_INTEROP_CHECK(e == D_FTP_OK);
    if (e != D_FTP_OK)
    {
        report(_label,
               _c,
               e);
    }

    D_TESTS_FTP_INTEROP_CHECK( (d_ftp_client_command(_c,
                                                     D_FTP_COMMAND_SIZE,
                                                     _name) == D_FTP_OK)  &&
                               (_c->reply.code == 213u)                   &&
                               (strtoul(_c->reply.text.data,
                                        NULL,
                                        10) == sizeof dj_internal_body) );
    e = d_ftp_client_retrieve(_c,
                              _name,
                              sink_mem,
                              &back);
    D_TESTS_FTP_INTEROP_CHECK( (e == D_FTP_OK)                           &&
                               (back.length == sizeof dj_internal_body)  &&
                               (memcmp(dj_internal_back,
                                       dj_internal_body,
                                       sizeof dj_internal_body) == 0) );
    if (e != D_FTP_OK)
    {
        report(_label,
               _c,
               e);
    }

    e = d_ftp_client_list(_c,
                          NULL,
                          sink_mem,
                          &listing,
                          &format);
    dj_internal_listing[listing.length] = '\0';
    D_TESTS_FTP_INTEROP_CHECK( (e == D_FTP_OK) &&
                               (strstr(dj_internal_listing,
                                       _name) != NULL) );
    D_TESTS_FTP_INTEROP_CHECK(d_ftp_client_command(_c,
                                                   D_FTP_COMMAND_DELE,
                                                   _name) == D_FTP_OK);
    const bool control_tls = _c->control.secured;
    const bool data_tls    = (_c->protection == D_FTP_PROTECTION_PRIVATE);
    D_TESTS_FTP_INTEROP_CHECK(d_ftp_client_quit(_c) == D_FTP_OK);
    (void)d_test_suite_note(dj_internal_suite,
                            "%s: %s, listed as %s, control %s, data %s",
                            _label,
                            (dj_internal_failed == _failures)
                                ? "300000 bytes up and back"
                                : "FAILED",
                            (format == D_FTP_LISTING_MLSX) ? "MLSD" : "LIST",
                            control_tls ? "TLS" : "plain",
                            data_tls ? "TLS" : "plain");

    return;
}

/**
 * @brief One session with the server under `_label`: connect and log in, a
 *        failure of either reported and ending it; the control connection
 *        secured exactly when the options ask; then session_file's transfers,
 *        and close.
 *
 * @param[in] _label  the session's label.
 * @param[in] _o      the options.
 * @param[in] _tls    the context; NULL for a plain session.
 * @param[in] _host   the server's host.
 * @param[in] _port   the server's port.
 *
 * A secured session runs ftps's client, a plain one ftp's.
 */
static
void
session(
    const char*                  _label,
    const struct dj_ftp_options* _o,
    const struct dj_tls_context* _tls,
    const char*                  _host,
    uint16_t                     _port
)
{
    static struct dj_ftp_client  plain  = { 0 };
    static struct dj_ftps_client secure = { 0 };
    struct dj_ftp_client* const  c      = (_tls) ? &secure.ftp : &plain;
    char                         name[64];  // filled before it is read
    enum dj_ftp_error            e      = D_FTP_OK;

    const size_t failures = dj_internal_failed;

    snprintf(name,
             sizeof name,
             "interop_%s.bin",
             _label);
    // a plain session runs ftp's own client, a secured one ftps's
    if (_tls)
    {
        d_ftps_client_init(&secure,
                           _o,
                           _tls);
    }
    else
    {
        d_ftp_client_init(&plain,
                          _o);
    }

    e = d_ftp_client_connect(c,
                             _host,
                             _port);
    D_TESTS_FTP_INTEROP_CHECK(e == D_FTP_OK);
    if (e != D_FTP_OK)
    {
        report(_label,
               c,
               e);
        d_ftp_client_close(c);

        return;
    }

    e = d_ftp_client_login(c);
    D_TESTS_FTP_INTEROP_CHECK(e == D_FTP_OK);
    if (e != D_FTP_OK)
    {
        report(_label,
               c,
               e);
        d_ftp_client_close(c);

        return;
    }

    D_TESTS_FTP_INTEROP_CHECK((_o->security == D_FTP_SECURITY_NONE) ==
                              !c->control.secured);
    session_file(c,
                 _label,
                 name,
                 failures);
    d_ftp_client_close(c);

    return;
}

/**
 * @brief Options for the server: the user and password the environment names,
 *        or ftpuser and none; `_security` and `_mode`; ten seconds to connect.
 *
 * @param[out] _o         the options.
 * @param[in]  _security  the security asked.
 * @param[in]  _mode      the data mode.
 *
 * A secured session protects its data, and requires security.
 */
static
void
options(
    struct dj_ftp_options* _o,
    enum dj_ftp_security   _security,
    enum dj_ftp_data_mode  _mode
)
{
    d_ftp_options_init(_o);
    _o->user               = env("FTP_TEST_USER",
                                 dj_internal_user,
                                 sizeof dj_internal_user,
                                 "ftpuser");
    _o->password           = env("FTP_TEST_PASSWORD",
                                 dj_internal_password,
                                 sizeof dj_internal_password,
                                 "");
    _o->security           = _security;
    _o->data_mode          = _mode;
    _o->connect_timeout_ms = 10000u;

    // a secured session protects its data too, and insists on it
    if (_security != D_FTP_SECURITY_NONE)
    {
        _o->data_protection  = D_FTP_PROTECTION_PRIVATE;
        _o->require_security = true;
    }

    return;
}

/**
 * @brief A context for the client from the options' TLS configuration, trusting
 *        the test CA alone when `_ca` names it, or else the system store alone;
 *        says whether it was made.
 *
 * @param[out] _ctx  the context.
 * @param[in]  _o    the options.
 * @param[in]  _ca   the test CA's path; NULL for the system store.
 * @return 1 when made; 0 otherwise.
 */
static
int
context(
    struct dj_tls_context*       _ctx,
    const struct dj_ftp_options* _o,
    const char*                  _ca
)
{
    struct dj_tls_config config = { 0 };
    d_ftps_client_tls_config(_o,
                             &config);
    config.ca_file          = _ca;
    config.use_system_trust = (_ca == NULL);

    return d_tls_context_init(_ctx,
                              d_tls_engine_openssl(),
                              &config) ==
           D_TLS_OK;
}

/**
 * @brief Plain FTP, passive and active.
 *
 * @param[in] _address  the server's address.
 * @param[in] _port     the server's port.
 */
static
void
run_plain(
    const char* _address,
    uint16_t    _port
)
{
    struct dj_ftp_options o = { 0 };

    (void)d_test_suite_test(dj_internal_suite,
                            "plain FTP");
    options(&o,
            D_FTP_SECURITY_NONE,
            D_FTP_DATA_PASSIVE_AUTO);
    session("plain_passive",
            &o,
            NULL,
            _address,
            _port);
    options(&o,
            D_FTP_SECURITY_NONE,
            D_FTP_DATA_ACTIVE_AUTO);
    session("plain_active",
            &o,
            NULL,
            _address,
            _port);

    return;
}

/**
 * @brief Explicit FTPS, passive and active, over a context trusting `_ca`; then
 *        implicit FTPS, where the server offers it on `_implicit`.
 *
 * @param[in] _ca        the test CA's path; NULL for the system store.
 * @param[in] _tls_host  the name the server's certificate is checked against.
 * @param[in] _port      the server's port.
 * @param[in] _implicit  the port implicit FTPS is offered on; 0 for none.
 */
static
void
run_ftps(
    const char* _ca,
    const char* _tls_host,
    uint16_t    _port,
    uint16_t    _implicit
)
{
    struct dj_ftp_options o   = { 0 };
    struct dj_tls_context ctx = { 0 };

    (void)d_test_suite_test(dj_internal_suite,
                            "explicit FTPS");
    (void)d_test_suite_describe(dj_internal_suite,
                                "AUTH TLS and PROT P, over the OpenSSL "
                                "engine");
    options(&o,
            D_FTP_SECURITY_EXPLICIT,
            D_FTP_DATA_PASSIVE_AUTO);
    D_TESTS_FTP_INTEROP_CHECK(context(&ctx,
                                      &o,
                                      _ca));
    session("explicit_passive",
            &o,
            &ctx,
            _tls_host,
            _port);
    o.data_mode = D_FTP_DATA_ACTIVE_AUTO;
    session("explicit_active",
            &o,
            &ctx,
            _tls_host,
            _port);
    d_tls_context_destroy(&ctx);

    (void)d_test_suite_test(dj_internal_suite,
                            "implicit FTPS");

    // no port for it: nothing to run against
    if (!_implicit)
    {
        (void)d_test_suite_skip(dj_internal_suite,
                                "FTP_TEST_IMPLICIT_PORT not set");
    }
    else
    {
        options(&o,
                D_FTP_SECURITY_IMPLICIT,
                D_FTP_DATA_PASSIVE_AUTO);
        D_TESTS_FTP_INTEROP_CHECK(context(&ctx,
                                          &o,
                                          _ca));
        session("implicit_passive",
                &o,
                &ctx,
                _tls_host,
                _implicit);
        d_tls_context_destroy(&ctx);
    }

    return;
}

/**
 * @brief A certificate the context does not trust ends the session in TLS.
 *
 * @param[in] _tls_host  the name the server's certificate is checked against.
 * @param[in] _port      the server's port.
 */
static
void
run_untrusted(
    const char* _tls_host,
    uint16_t    _port
)
{
    struct dj_ftp_options        o   = { 0 };
    struct dj_tls_context        ctx = { 0 };
    static struct dj_ftps_client c   = { 0 };
    (void)d_test_suite_test(dj_internal_suite,
                            "untrusted certificate");
    options(&o,
            D_FTP_SECURITY_EXPLICIT,
            D_FTP_DATA_PASSIVE_AUTO);
    D_TESTS_FTP_INTEROP_CHECK(context(&ctx,
                                      &o,
                                      NULL));
    d_ftps_client_init(&c,
                       &o,
                       &ctx);
    const enum dj_ftp_error e = d_ftp_client_connect(&c.ftp,
                                                     _tls_host,
                                                     _port);
    D_TESTS_FTP_INTEROP_CHECK( (e == D_FTP_ERROR_TLS) &&
                               (!c.ftp.connected) );
    report("refused",
           &c.ftp,
           e);
    d_ftp_client_close(&c.ftp);
    d_tls_context_destroy(&ctx);

    return;
}

/**
 * @brief A server requiring session reuse on data connections, as vsftpd does
 *        by default: the listing must succeed, which it can only by resuming
 *        the control connection's session (d_tls_session_resume).
 *
 * @param[in] _ca        the test CA's path; NULL for the system store.
 * @param[in] _tls_host  the name the server's certificate is checked against.
 * @param[in] _reuse     the port of the server that requires reuse.
 *
 * A failure is still reported cleanly, and so is the next command after it, to
 * say why.
 */
static
void
run_reuse(
    const char* _ca,
    const char* _tls_host,
    uint16_t    _reuse
)
{
    struct dj_ftp_options              o    = { 0 };
    struct dj_tls_context              ctx  = { 0 };
    static struct dj_ftps_client       c    = { 0 };
    struct dj_tests_ftp_interop_buffer back =
        { dj_internal_back, 0, sizeof dj_internal_back };
    (void)d_test_suite_test(dj_internal_suite,
                            "session reuse");
    (void)d_test_suite_describe(dj_internal_suite,
                                "a server requiring TLS session reuse on "
                                "data connections");
    options(&o,
            D_FTP_SECURITY_EXPLICIT,
            D_FTP_DATA_PASSIVE_AUTO);
    D_TESTS_FTP_INTEROP_CHECK(context(&ctx,
                                      &o,
                                      _ca));
    d_ftps_client_init(&c,
                       &o,
                       &ctx);
    D_TESTS_FTP_INTEROP_CHECK(d_ftp_client_connect(&c.ftp,
                                                   _tls_host,
                                                   _reuse) == D_FTP_OK);
    D_TESTS_FTP_INTEROP_CHECK(d_ftp_client_login(&c.ftp) == D_FTP_OK);
    const enum dj_ftp_error e = d_ftp_client_list(&c.ftp,
                                                  NULL,
                                                  sink_mem,
                                                  &back,
                                                  NULL);
    // the server refuses a data connection that does not resume
    D_TESTS_FTP_INTEROP_CHECK(e == D_FTP_OK);

    if (e == D_FTP_OK)
    {
        (void)d_test_suite_note(dj_internal_suite,
                                "listing: resumed, %zu bytes",
                                back.length);
    }
    else
    {
        // the refusal is reported; vsftpd then ends the session, which
        // the next command must report cleanly as a closed connection
        report("listing",
               &c.ftp,
               e);
        const enum dj_ftp_error next = d_ftp_client_command(&c.ftp,
                                                            D_FTP_COMMAND_NOOP,
                                                            NULL);
        D_TESTS_FTP_INTEROP_CHECK( (next == D_FTP_OK) ||
                                   (next == D_FTP_ERROR_CLOSED) );
        report("next command",
               &c.ftp,
               next);
    }

    d_ftp_client_close(&c.ftp);
    d_tls_context_destroy(&ctx);

    return;
}

/*
d_tests_ftps_interop
  Block interop, against the server the environment names. True if every check
  passed.
  Tests the following:
  - plain FTP against it, a skipped test where FTP_TEST_PORT is not set
  - FTPS where FTP_TEST_CA names a CA and the OpenSSL engine is built, a skipped
    test where either is missing
  - session reuse where FTP_TEST_REUSE_PORT names a port, a skipped test
    otherwise
*/
bool
d_tests_ftps_interop(
    struct dj_test_suite* _suite
)
{
    char         port_buffer[16];  // filled before it is read
    const char*  port_text = env("FTP_TEST_PORT",
                                 port_buffer,
                                 sizeof port_buffer,
                                 NULL);
    const size_t before    = dj_internal_failed;

    dj_internal_suite = _suite;
    (void)d_test_suite_block(_suite,
                             "interop");
    (void)d_test_suite_describe(_suite,
                                "the client against a real server, plain and "
                                "over TLS, where FTP_TEST_PORT names one");

    // no server named: nothing to run against
    if (!port_text)
    {
        (void)d_test_suite_test(_suite,
                                "a real server");
        (void)d_test_suite_skip(_suite,
                                "FTP_TEST_PORT not set");

        return true;
    }

    char           implicit_buffer[16];  // filled before it is read
    char           reuse_buffer[16];  // filled before it is read
    char           address_buffer[64];  // filled before it is read
    char           tls_host_buffer[256];  // filled before it is read
    char           ca_buffer[512];  // filled before it is read
    const uint16_t port                 = (uint16_t)atoi(port_text);
    const uint16_t implicit             =
        (uint16_t)atoi(env("FTP_TEST_IMPLICIT_PORT",
                           implicit_buffer,
                           sizeof implicit_buffer,
                           "0"));

    const uint16_t reuse    = (uint16_t)atoi(env("FTP_TEST_REUSE_PORT",
                                                 reuse_buffer,
                                                 sizeof reuse_buffer,
                                                 "0"));
    const char*    address  = env("FTP_TEST_ADDRESS",
                                  address_buffer,
                                  sizeof address_buffer,
                                  "127.0.0.1");
    const char*    tls_host = env("FTP_TEST_TLS_HOST",
                                  tls_host_buffer,
                                  sizeof tls_host_buffer,
                                  "localhost");
    const char*    ca       = env("FTP_TEST_CA",
                                  ca_buffer,
                                  sizeof ca_buffer,
                                  NULL);

    // a body no compression or line ending leaves alone
    for (size_t i = 0; i < sizeof dj_internal_body; i++)
    {
        dj_internal_body[i] = (char)((i * 2654435761u) >> 13);
    }

    run_plain(address,
              port);

    if (!ca)
    {
        (void)d_test_suite_test(_suite,
                                "FTPS");
        (void)d_test_suite_skip(_suite,
                                "FTP_TEST_CA not set");
    }
    else if (!d_tls_engine_openssl())
    {
        (void)d_test_suite_test(_suite,
                                "FTPS");
        (void)d_test_suite_skip(_suite,
                                "the OpenSSL engine is not built");
    }
    else
    {
        run_ftps(ca,
                 tls_host,
                 port,
                 implicit);
        run_untrusted(tls_host,
                      port);

        // a server requiring session reuse, where the build names one
        if (reuse)
        {
            run_reuse(ca,
                      tls_host,
                      reuse);
        }
        else
        {
            (void)d_test_suite_test(_suite,
                                    "session reuse");
            (void)d_test_suite_skip(_suite,
                                    "FTP_TEST_REUSE_PORT not set");
        }
    }

    return (dj_internal_failed == before);
}
