/*******************************************************************************
* djinterp [net]                                           ftps_tests_loopback.c
*
* FTPS tests: the net/ftps/ client over real loopback sockets, secured through
* the TLS kernel with a deterministic test engine, against a threaded server
* that the same kernel secures in the server role. Both live in
* ftps_tests_support.c, which the C++ suite shares.
*   The engine ("toy") frames every message as a TLS record, so the kernel's
* sniffing, pumping, and identity checks all run for real; its "encryption"
* is the identity. Its client contexts cache one session per host and offer
* it again, which is how a real engine resumes the control session on FTPS
* data connections.
*   Block loopback of the suite's module ftps: d_tests_ftps_loopback runs
* each scenario as a test of its own.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/ftps/ftps_tests_loopback.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.29
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./ftps_tests.h"  // the suite
// djinterp
#include "./ftps_tests_support.h"  // the server, the toy engine
// std
#include <stdbool.h>  // bool, true, false
#include <stddef.h>   // size_t
#include <string.h>   // memcpy, memcmp
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp.h"  // d_ftp_client_*
#include "../../../../../../inc/djinterp/modules/net/c/ftps/ftps.h"  // d_ftps_client_*
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls.h"  // d_tls_session_info


// dj_internal_suite
//   variable: the suite d_tests_ftps_loopback records into; the tests' checks
// reach it through D_TESTS_FTPS_CHECK.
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

// ---------------------------------------------------------------------------
// the scenarios
// ---------------------------------------------------------------------------
static struct
{
    char   data[300000];
    size_t len;
} dj_internal_sink;
static struct dj_ftps_client dj_internal_client;
static struct dj_tls_context dj_internal_ctx;

/**
 * @brief Appends what a transfer delivers to dj_internal_sink; what would not
 *        fit is refused as BUFFER_TOO_SMALL.
 *
 * @param[in] _c  the sink's context, unused.
 * @param[in] _d  the bytes.
 * @param[in] _n  how many.
 * @return D_FTP_OK; D_FTP_ERROR_BUFFER_TOO_SMALL for what would not fit.
 */
static
enum dj_ftp_error
sink_mem(
    void*       _c,
    const void* _d,
    size_t      _n
)
{
    (void)_c;

    // the buffer is the whole room a download gets
    if (dj_internal_sink.len + _n > sizeof dj_internal_sink.data)
    {
        return D_FTP_ERROR_BUFFER_TOO_SMALL;
    }

    memcpy(dj_internal_sink.data + dj_internal_sink.len,
           _d,
           _n);
    dj_internal_sink.len += _n;

    return D_FTP_OK;
}

// dj_tests_ftps_source
//   struct: an upload's bytes, and how far the client has read them.
struct dj_tests_ftps_source
{
    const char* data;
    size_t      len, pos;
};

/**
 * @brief Hands a transfer the next part of the source `_c` names, at most
 *        `_cap` bytes, and none at its end.
 *
 * @param[in,out] _c    the source.
 * @param[out]    _b    receives the bytes.
 * @param[in]     _cap  the size of `_b`.
 * @param[out]    _out  receives how many; 0 at the end.
 * @return D_FTP_OK, always.
 */
static
enum dj_ftp_error
source_mem(
    void*   _c,
    void*   _b,
    size_t  _cap,
    size_t* _out
)
{
    struct dj_tests_ftps_source* s = _c;
    size_t                       n = s->len - s->pos;

    // no more than the upload asks for
    if (n > _cap)
    {
        n = _cap;
    }

    memcpy(_b,
           s->data + s->pos,
           n);
    s->pos += n;
    *_out = n;

    return D_FTP_OK;
}

/**
 * @brief The scenarios' options: alice's login, five seconds for each timeout,
 *        and `_security`.
 *
 * @param[out] _o         the options.
 * @param[in]  _security  the security asked.
 */
static
void
options(
    struct dj_ftp_options* _o,
    enum dj_ftp_security   _security
)
{
    d_ftp_options_init(_o);
    _o->security            = _security;
    _o->user                = "alice";
    _o->password            = "secret";
    _o->connect_timeout_ms  = 5000;
    _o->response_timeout_ms = 5000;
    _o->idle_timeout_ms     = 5000;

    return;
}

/**
 * @brief Makes the client's context over the toy engine from the options' TLS
 *        configuration, starts the server with `_cfg`, and initializes the
 *        client; a failed context is noted, and either failure undoes what was
 *        made and answers 0.
 *
 * @param[in,out] _s    the server.
 * @param[in]     _cfg  the server's configuration.
 * @param[in]     _o    the client's options.
 * @return 1 when ready; 0 otherwise.
 */
static
int
setup(
    struct dj_tests_ftps_server*       _s,
    struct dj_tests_ftps_server_config _cfg,
    const struct dj_ftp_options*       _o
)
{
    struct dj_tls_config c = { 0 };
    d_ftps_client_tls_config(_o,
                             &c);
    const enum dj_tls_error st = d_tls_context_init(&dj_internal_ctx,
                                                    &TOY,
                                                    &c);

    // no client context: the reason in the report
    if (st != D_TLS_OK)
    {
        (void)d_test_suite_note(dj_internal_suite,
                                "client context: %s",
                                d_tls_error_name(st));

        return 0;
    }

    // no server: the client's context goes back
    if (!d_tests_ftps_server_start(_s,
                                   _cfg))
    {
        d_tls_context_destroy(&dj_internal_ctx);

        return 0;
    }

    d_ftps_client_init(&dj_internal_client,
                       _o,
                       &dj_internal_ctx);

    return 1;
}

/**
 * @brief Closes the client, stops the server, and destroys the client's
 *        context.
 *
 * @param[in,out] _s  the server.
 */
static
void
teardown(
    struct dj_tests_ftps_server* _s
)
{
    d_ftp_client_close(&dj_internal_client.ftp);
    d_tests_ftps_server_stop(_s);
    d_tls_context_destroy(&dj_internal_ctx);

    return;
}

/**
 * @brief Fetches hello.txt into dj_internal_sink, and says whether it came
 *        back as HELLO's 24 bytes.
 *
 * @return 1 when it came back whole; 0 otherwise.
 */
static
int
fetch_hello(void)
{
    dj_internal_sink.len = 0;

    return ( (d_ftp_client_retrieve(&dj_internal_client.ftp,
                                    "hello.txt",
                                    sink_mem,
                                    NULL) ==
                  D_FTP_OK)                &&
             (dj_internal_sink.len == 24)  &&
             (!memcmp(dj_internal_sink.data,
                      HELLO,
                      24)) );
}

/**
 * @brief t_explicit's second half, over its secured session: an MLSD listing
 *        with one file and one directory, then SIZE, and the refusals of a
 *        transfer or a CCC sent as a plain command.
 */
static
void
t_explicit_listing(void)
{
    enum dj_ftp_listing_format fmt = D_FTP_LISTING_UNIX;

    dj_internal_sink.len = 0;
    D_TESTS_FTPS_CHECK( (d_ftp_client_list(&dj_internal_client.ftp,
                                           NULL,
                                           sink_mem,
                                           NULL,
                                           &fmt) == D_FTP_OK) &&
                        (fmt == D_FTP_LISTING_MLSX) );
    struct dj_pack_text cur   = { dj_internal_sink.data, dj_internal_sink.len };
    struct dj_pack_text line  = { 0 };
    struct dj_ftp_entry e     = { 0 };
    int                 files = 0;
    int                 dirs  = 0;

    // each line of the listing
    while (d_net_line_next(&cur,
                           &line))
    {
        // a line that is an entry, counted by its kind
        if (d_ftp_listing_parse(line.data,
                                line.length,
                                fmt,
                                NULL,
                                &e) ==
            D_FTP_LINE_ENTRY)
        {
            files += e.type == D_FTP_ENTRY_FILE;
            dirs += e.type == D_FTP_ENTRY_DIRECTORY;
        }
    }

    D_TESTS_FTPS_CHECK( (files == 1) &&
                        (dirs == 1) );
    D_TESTS_FTPS_CHECK( (d_ftp_client_command(&dj_internal_client.ftp,
                                              D_FTP_COMMAND_SIZE,
                                              "hello.txt") == D_FTP_OK) &&
                        (dj_internal_client.ftp.reply.code == 213) );
    D_TESTS_FTPS_CHECK(d_ftp_client_command(&dj_internal_client.ftp,
                                            D_FTP_COMMAND_RETR,
                                            "x") ==
                       D_FTP_ERROR_INVALID_ARGUMENT);
    D_TESTS_FTPS_CHECK(d_ftp_client_command(&dj_internal_client.ftp,
                                            D_FTP_COMMAND_CCC,
                                            NULL) ==
                       D_FTP_ERROR_INVALID_ARGUMENT);

    return;
}

/**
 * @brief Explicit FTPS.
 *
 * Tests the following: - connect secures the control connection, and FEAT
 * offers EPSV, MLST and UTF8 - the control session is TLS 1.3, fresh, with the
 * server's certificate - login sets protection P - hello.txt and big.bin come
 * back whole, up.txt is stored, and t_explicit_listing's listings are read -
 * QUIT disconnects, and the control connection is no longer secured - the
 * server saw one login, TYPE I, and no user in the clear - all four data
 * connections were TLS, each resuming the control session - the upload arrived
 * clean and whole, and the client waited for the server's close_notify
 */
static
void
t_explicit(void)
{
    struct dj_tests_ftps_server        s    = { 0 };
    struct dj_tests_ftps_server_config cfg  = { 0 };
    struct dj_ftp_options              o    = { 0 };
    struct dj_tests_ftps_source        up   = { "upload body\r\n", 13, 0 };
    struct dj_tls_info                 info = { 0 };
    cfg.require_reuse               = 1;
    options(&o,
            D_FTP_SECURITY_EXPLICIT);

    // no server to talk to: the test fails here
    if (!setup(&s,
               cfg,
               &o))
    {
        D_TESTS_FTPS_CHECK(0);

        return;
    }

    D_TESTS_FTPS_CHECK( (d_ftp_client_connect(&dj_internal_client.ftp,
                                              "localhost",
                                              s.port) == D_FTP_OK) &&
                        (dj_internal_client.ftp.control.secured) );
    D_TESTS_FTPS_CHECK(
        (dj_internal_client.ftp.features &
         (D_FTP_FEATURE_EPSV | D_FTP_FEATURE_MLST | D_FTP_FEATURE_UTF8)) ==
        (D_FTP_FEATURE_EPSV | D_FTP_FEATURE_MLST | D_FTP_FEATURE_UTF8));
    D_TESTS_FTPS_CHECK( (d_tls_session_info(&dj_internal_client.control_tls,
                                            &info))             &&
                        (info.version == D_TLS_VERSION_TLS1_3)  &&
                        (!info.resumed)                         &&
                        (info.has_peer_certificate) );
    D_TESTS_FTPS_CHECK( (d_ftp_client_login(&dj_internal_client.ftp) ==
                         D_FTP_OK) &&
                        (dj_internal_client.ftp.protection ==
                         D_FTP_PROTECTION_PRIVATE) );
    D_TESTS_FTPS_CHECK(fetch_hello());
    dj_internal_sink.len = 0;
    D_TESTS_FTPS_CHECK( (d_ftp_client_retrieve(&dj_internal_client.ftp,
                                               "big.bin",
                                               sink_mem,
                                               NULL) == D_FTP_OK)  &&
                        (dj_internal_sink.len == sizeof g_big)     &&
                        (!memcmp(dj_internal_sink.data,
                                 g_big,
                                 sizeof g_big)) );
    D_TESTS_FTPS_CHECK(d_ftp_client_store(&dj_internal_client.ftp,
                                          "up.txt",
                                          source_mem,
                                          &up) == D_FTP_OK);
    t_explicit_listing();
    D_TESTS_FTPS_CHECK( (d_ftp_client_quit(&dj_internal_client.ftp) ==
                         D_FTP_OK)                           &&
                        (!dj_internal_client.ftp.connected)  &&
                        (!dj_internal_client.ftp.control.secured) );
    teardown(&s);
    D_TESTS_FTPS_CHECK( (!s.saw_user_in_clear)  &&
                        (s.logins == 1)         &&
                        (s.type == 'I') );
    D_TESTS_FTPS_CHECK( (s.data_tls == 4)      &&
                        (s.data_resumed == 4)  &&
                        (s.data_fresh == 0) );
    D_TESTS_FTPS_CHECK( (s.upload_clean)      &&
                        (s.stored_len == 13)  &&
                        (!memcmp(s.stored,
                                 "upload body\r\n",
                                 13)) );
    D_TESTS_FTPS_CHECK(
        s.upload_waited); // the client waited for the server's close_notify

    return;
}

/**
 * @brief Implicit FTPS.
 *
 * Tests the following: - the control connection is secured on connect - login,
 * and hello.txt comes back whole - the one data connection was TLS, resuming
 * the control session, and the user never went in the clear
 */
static
void
t_implicit(void)
{
    struct dj_tests_ftps_server        s   = { 0 };
    struct dj_tests_ftps_server_config cfg = { 0 };
    struct dj_ftp_options              o   = { 0 };
    cfg.implicit             = 1;
    options(&o,
            D_FTP_SECURITY_IMPLICIT);

    // no server to talk to: the test fails here
    if (!setup(&s,
               cfg,
               &o))
    {
        D_TESTS_FTPS_CHECK(0);

        return;
    }

    D_TESTS_FTPS_CHECK( (d_ftp_client_connect(&dj_internal_client.ftp,
                                              "localhost",
                                              s.port) == D_FTP_OK) &&
                        (dj_internal_client.ftp.control.secured) );
    D_TESTS_FTPS_CHECK( (d_ftp_client_login(&dj_internal_client.ftp) ==
                         D_FTP_OK) &&
                        (fetch_hello()) );
    D_TESTS_FTPS_CHECK(d_ftp_client_quit(&dj_internal_client.ftp) == D_FTP_OK);
    teardown(&s);
    D_TESTS_FTPS_CHECK( (!s.saw_user_in_clear)  &&
                        (s.data_tls == 1)       &&
                        (s.data_resumed == 1) );

    return;
}

/**
 * @brief A server that refuses AUTH.
 *
 * Tests the following: - a client requiring security fails with SECURITY,
 * unconnected, with no login and no user in the clear - a client accepting
 * plaintext connects unsecured, logs in under protection C, and fetches
 * hello.txt over a plain data connection
 */
static
void
t_downgrade(void)
{
    struct dj_tests_ftps_server        s   = { 0 };
    struct dj_tests_ftps_server_config cfg = { 0 };
    struct dj_ftp_options              o   = { 0 };
    cfg.refuse_auth          = 1;
    options(&o,
            D_FTP_SECURITY_EXPLICIT); // require_security by default

    // no server to talk to: the test fails here
    if (!setup(&s,
               cfg,
               &o))
    {
        D_TESTS_FTPS_CHECK(0);

        return;
    }

    D_TESTS_FTPS_CHECK( (d_ftp_client_connect(&dj_internal_client.ftp,
                                              "localhost",
                                              s.port) ==
                         D_FTP_ERROR_SECURITY) &&
                        (!dj_internal_client.ftp.connected) );
    teardown(&s);
    D_TESTS_FTPS_CHECK( (!s.saw_user_in_clear) &&
                        (s.logins == 0) );

    o.require_security = false; // the caller accepts plaintext

    // again, for a caller that accepts plaintext
    if (!setup(&s,
               cfg,
               &o))
    {
        D_TESTS_FTPS_CHECK(0);

        return;
    }

    D_TESTS_FTPS_CHECK( (d_ftp_client_connect(&dj_internal_client.ftp,
                                              "localhost",
                                              s.port) == D_FTP_OK) &&
                        (!dj_internal_client.ftp.control.secured) );
    D_TESTS_FTPS_CHECK( (d_ftp_client_login(&dj_internal_client.ftp) ==
                         D_FTP_OK)                &&
                        (dj_internal_client.ftp.protection ==
                         D_FTP_PROTECTION_CLEAR)  &&
                        (fetch_hello()) );
    D_TESTS_FTPS_CHECK(d_ftp_client_quit(&dj_internal_client.ftp) == D_FTP_OK);
    teardown(&s);
    D_TESTS_FTPS_CHECK( (s.saw_user_in_clear)  &&
                        (s.data_plain == 1)    &&
                        (s.data_tls == 0) );

    return;
}

/**
 * @brief A reply injected before the TLS handshake.
 *
 * Tests the following: - connect fails with SECURITY, or with TLS and the
 * status NOT_TLS, and the client is not connected - no login, and no user in
 * the clear
 */
static
void
t_injection(void)
{
    struct dj_tests_ftps_server        s   = { 0 };
    struct dj_tests_ftps_server_config cfg = { 0 };
    struct dj_ftp_options              o   = { 0 };
    enum dj_ftp_error                  err = D_FTP_OK;
    cfg.inject               = 1;
    options(&o,
            D_FTP_SECURITY_EXPLICIT);
    if (!setup(&s,
               cfg,
               &o))
    {
        D_TESTS_FTPS_CHECK(0);

        return;
    }

    err = d_ftp_client_connect(&dj_internal_client.ftp,
                               "localhost",
                               s.port);
    D_TESTS_FTPS_CHECK( (err == D_FTP_ERROR_SECURITY) ||
                        ( (err == D_FTP_ERROR_TLS) &&
                          (d_ftps_client_tls_status(&dj_internal_client) ==
                           D_TLS_ERROR_NOT_TLS) ) );
    D_TESTS_FTPS_CHECK(!dj_internal_client.ftp.connected);
    teardown(&s);
    D_TESTS_FTPS_CHECK( (s.logins == 0) &&
                        (!s.saw_user_in_clear) );

    return;
}

/**
 * @brief A server requiring session reuse, and a client engine without it.
 *
 * Tests the following: - a retrieval fails with TLS, on the server's 522 - the
 * control connection carries on: SIZE answers 213 - the one data connection was
 * fresh, and never became TLS
 */
static
void
t_reuse_required(void)
{
    struct dj_tests_ftps_server        s   = { 0 };
    struct dj_tests_ftps_server_config cfg = { 0 };
    struct dj_ftp_options              o   = { 0 };
    cfg.require_reuse        = 1;
    options(&o,
            D_FTP_SECURITY_EXPLICIT);
    g_toy.client_cache = 0; // an engine without resumption
    if (!setup(&s,
               cfg,
               &o))
    {
        D_TESTS_FTPS_CHECK(0);
        g_toy.client_cache = 1;

        return;
    }

    D_TESTS_FTPS_CHECK( (d_ftp_client_connect(&dj_internal_client.ftp,
                                              "localhost",
                                              s.port) == D_FTP_OK) &&
                        (d_ftp_client_login(&dj_internal_client.ftp) ==
                         D_FTP_OK) );
    dj_internal_sink.len = 0;
    D_TESTS_FTPS_CHECK( (d_ftp_client_retrieve(&dj_internal_client.ftp,
                                               "hello.txt",
                                               sink_mem,
                                               NULL) == D_FTP_ERROR_TLS) &&
                        (dj_internal_client.ftp.reply.code == 522) );
    D_TESTS_FTPS_CHECK( (d_ftp_client_command(&dj_internal_client.ftp,
                                              D_FTP_COMMAND_SIZE,
                                              "hello.txt") == D_FTP_OK) &&
                        (dj_internal_client.ftp.reply.code == 213) );
    D_TESTS_FTPS_CHECK(d_ftp_client_quit(&dj_internal_client.ftp) == D_FTP_OK);
    teardown(&s);
    g_toy.client_cache = 1;
    D_TESTS_FTPS_CHECK( (s.data_fresh == 1) &&
                        (s.data_tls == 0) );

    return;
}

/**
 * @brief A data connection cut without close_notify.
 *
 * Tests the following: - the retrieval fails with TLS, its status TRUNCATED,
 * though the server's 226 came and all 24 bytes arrived - the control
 * connection carries on, and QUIT succeeds
 */
static
void
t_truncation(void)
{
    struct dj_tests_ftps_server        s   = { 0 };
    struct dj_tests_ftps_server_config cfg = { 0 };
    struct dj_ftp_options              o   = { 0 };
    cfg.truncate             = 1;
    options(&o,
            D_FTP_SECURITY_EXPLICIT);
    if (!setup(&s,
               cfg,
               &o))
    {
        D_TESTS_FTPS_CHECK(0);

        return;
    }

    D_TESTS_FTPS_CHECK( (d_ftp_client_connect(&dj_internal_client.ftp,
                                              "localhost",
                                              s.port) == D_FTP_OK) &&
                        (d_ftp_client_login(&dj_internal_client.ftp) ==
                         D_FTP_OK) );
    dj_internal_sink.len = 0;
    D_TESTS_FTPS_CHECK(d_ftp_client_retrieve(&dj_internal_client.ftp,
                                             "hello.txt",
                                             sink_mem,
                                             NULL) ==
                       D_FTP_ERROR_TLS);
    D_TESTS_FTPS_CHECK( (d_ftps_client_tls_status(&dj_internal_client) ==
                         D_TLS_ERROR_TRUNCATED)                     &&
                        (dj_internal_client.ftp.reply.code == 226)  &&
                        (dj_internal_sink.len == 24) );
    D_TESTS_FTPS_CHECK(d_ftp_client_quit(&dj_internal_client.ftp) == D_FTP_OK);
    teardown(&s);

    return;
}

/**
 * @brief A server that refuses EPSV, and puts a bogus address in its PASV
 *        reply.
 *
 * Tests the following: - two fetches succeed over PASV, and the client keeps
 * the refusal: EPSV is tried once - both data connections were TLS
 */
static
void
t_pasv_fallback(void)
{
    struct dj_tests_ftps_server        s   = { 0 };
    struct dj_tests_ftps_server_config cfg = { 0 };
    struct dj_ftp_options              o   = { 0 };
    cfg.refuse_epsv          = 1;
    cfg.bogus_pasv           = 1;
    options(&o,
            D_FTP_SECURITY_EXPLICIT);
    if (!setup(&s,
               cfg,
               &o))
    {
        D_TESTS_FTPS_CHECK(0);

        return;
    }

    D_TESTS_FTPS_CHECK( (d_ftp_client_connect(&dj_internal_client.ftp,
                                              "localhost",
                                              s.port) == D_FTP_OK) &&
                        (d_ftp_client_login(&dj_internal_client.ftp) ==
                         D_FTP_OK) );
    D_TESTS_FTPS_CHECK( (fetch_hello())  &&
                        (fetch_hello())  &&
                        (dj_internal_client.ftp.extended_refused) );
    D_TESTS_FTPS_CHECK(d_ftp_client_quit(&dj_internal_client.ftp) == D_FTP_OK);
    teardown(&s);
    D_TESTS_FTPS_CHECK( (s.epsv_count == 1) &&
                        (s.data_tls == 2) );

    return;
}

/**
 * @brief Active mode.
 *
 * Tests the following: - a fetch and an upload, over data connections the
 * server opens - both were TLS and resumed the session, and the upload arrived
 * clean and whole
 */
static
void
t_active(void)
{
    struct dj_tests_ftps_server        s   = { 0 };
    struct dj_tests_ftps_server_config cfg = { 0 };
    struct dj_ftp_options              o   = { 0 };
    struct dj_tests_ftps_source        up  = { "active\r\n", 8, 0 };
    options(&o,
            D_FTP_SECURITY_EXPLICIT);
    o.data_mode = D_FTP_DATA_ACTIVE_AUTO;
    if (!setup(&s,
               cfg,
               &o))
    {
        D_TESTS_FTPS_CHECK(0);

        return;
    }

    D_TESTS_FTPS_CHECK( (d_ftp_client_connect(&dj_internal_client.ftp,
                                              "localhost",
                                              s.port) == D_FTP_OK) &&
                        (d_ftp_client_login(&dj_internal_client.ftp) ==
                         D_FTP_OK) );
    D_TESTS_FTPS_CHECK( (fetch_hello()) &&
                        (d_ftp_client_store(&dj_internal_client.ftp,
                                            "a.txt",
                                            source_mem,
                                            &up) == D_FTP_OK) );
    D_TESTS_FTPS_CHECK(d_ftp_client_quit(&dj_internal_client.ftp) == D_FTP_OK);
    teardown(&s);
    D_TESTS_FTPS_CHECK( (s.data_tls == 2)      &&
                        (s.data_resumed == 2)  &&
                        (s.stored_len == 8)    &&
                        (s.upload_clean) );

    return;
}

/**
 * @brief CCC after login.
 *
 * Tests the following: - the control connection returns to the clear, the data
 * protection stays P, and a fetch works - the server saw CCC, and the one data
 * connection was TLS
 */
static
void
t_ccc(void)
{
    struct dj_tests_ftps_server        s   = { 0 };
    struct dj_tests_ftps_server_config cfg = { 0 };
    struct dj_ftp_options              o   = { 0 };
    options(&o,
            D_FTP_SECURITY_EXPLICIT);
    o.clear_control = true;
    if (!setup(&s,
               cfg,
               &o))
    {
        D_TESTS_FTPS_CHECK(0);

        return;
    }

    D_TESTS_FTPS_CHECK( (d_ftp_client_connect(&dj_internal_client.ftp,
                                              "localhost",
                                              s.port) == D_FTP_OK) &&
                        (d_ftp_client_login(&dj_internal_client.ftp) ==
                         D_FTP_OK) );
    D_TESTS_FTPS_CHECK( (!dj_internal_client.ftp.control.secured)  &&
                        (dj_internal_client.ftp.protection ==
                         D_FTP_PROTECTION_PRIVATE)                 &&
                        (fetch_hello()) );
    D_TESTS_FTPS_CHECK(d_ftp_client_quit(&dj_internal_client.ftp) == D_FTP_OK);
    teardown(&s);
    D_TESTS_FTPS_CHECK( (s.ccc_done) &&
                        (s.data_tls == 1) );

    return;
}

/**
 * @brief Certificate verification.
 *
 * Tests the following: - a certificate for another host fails connect with TLS,
 * the status VERIFY, before any login or user - a chain that does not validate
 * fails it the same way - a context that checks less than the options ask, or
 * none at all, is refused as INVALID_ARGUMENT
 */
static
void
t_verify(void)
{
    struct dj_tests_ftps_server        s   = { 0 };
    struct dj_tests_ftps_server_config cfg = { 0 };
    struct dj_ftp_options              o   = { 0 };
    struct dj_tls_config               c   = { 0 };
    options(&o,
            D_FTP_SECURITY_EXPLICIT);
    g_toy.cert_name = "evil.example"; // a certificate for another host
    if (!setup(&s,
               cfg,
               &o))
    {
        D_TESTS_FTPS_CHECK(0);
        g_toy.cert_name = "localhost";

        return;
    }

    D_TESTS_FTPS_CHECK( (d_ftp_client_connect(&dj_internal_client.ftp,
                                              "localhost",
                                              s.port) == D_FTP_ERROR_TLS) &&
                        (d_ftps_client_tls_status(&dj_internal_client) ==
                         D_TLS_ERROR_VERIFY) );
    teardown(&s);
    g_toy.cert_name = "localhost";
    D_TESTS_FTPS_CHECK( (s.logins == 0) &&
                        (!s.saw_user_in_clear) );

    g_toy.chain_verdict =
        D_TLS_VERIFY_FLAG_UNTRUSTED; // a chain that does not validate
    if (!setup(&s,
               cfg,
               &o))
    {
        D_TESTS_FTPS_CHECK(0);
        g_toy.chain_verdict = 0;

        return;
    }

    D_TESTS_FTPS_CHECK( (d_ftp_client_connect(&dj_internal_client.ftp,
                                              "localhost",
                                              s.port) == D_FTP_ERROR_TLS) &&
                        (d_ftps_client_tls_status(&dj_internal_client) ==
                         D_TLS_ERROR_VERIFY) );
    teardown(&s);
    g_toy.chain_verdict = 0;

    d_tls_config_init(&c,
                      D_TLS_ROLE_CLIENT);
    c.verify = D_TLS_VERIFY_NONE; // a context that checks less than asked
    D_TESTS_FTPS_CHECK(d_tls_context_init(&dj_internal_ctx,
                                          &TOY,
                                          &c) == D_TLS_OK);
    d_ftps_client_init(&dj_internal_client,
                       &o,
                       &dj_internal_ctx);
    D_TESTS_FTPS_CHECK(d_ftp_client_connect(&dj_internal_client.ftp,
                                            "localhost",
                                            1) ==
                       D_FTP_ERROR_INVALID_ARGUMENT);
    d_ftps_client_init(&dj_internal_client,
                       &o,
                       NULL);
    D_TESTS_FTPS_CHECK(d_ftp_client_connect(&dj_internal_client.ftp,
                                            "localhost",
                                            1) ==
                       D_FTP_ERROR_INVALID_ARGUMENT);
    d_tls_context_destroy(&dj_internal_ctx);

    return;
}

/**
 * @brief TYPE A transfers.
 *
 * Tests the following: - the server's CRLF line ends come back as LF - LF line
 * ends go up as CRLF, and the server saw TYPE A
 */
static
void
t_ascii(void)
{
    struct dj_tests_ftps_server        s   = { 0 };
    struct dj_tests_ftps_server_config cfg = { 0 };
    struct dj_ftp_options              o   = { 0 };
    struct dj_tests_ftps_source        up  = { "a\nb\n", 4, 0 };
    options(&o,
            D_FTP_SECURITY_EXPLICIT);
    o.type.data_type = D_FTP_TYPE_ASCII;
    o.type.format    = D_FTP_FORMAT_NONE;
    if (!setup(&s,
               cfg,
               &o))
    {
        D_TESTS_FTPS_CHECK(0);

        return;
    }

    D_TESTS_FTPS_CHECK( (d_ftp_client_connect(&dj_internal_client.ftp,
                                              "localhost",
                                              s.port) == D_FTP_OK) &&
                        (d_ftp_client_login(&dj_internal_client.ftp) ==
                         D_FTP_OK) );
    dj_internal_sink.len = 0;
    D_TESTS_FTPS_CHECK( (d_ftp_client_retrieve(&dj_internal_client.ftp,
                                               "hello.txt",
                                               sink_mem,
                                               NULL) == D_FTP_OK)  &&
                        (dj_internal_sink.len == 22)               &&
                        (!memcmp(dj_internal_sink.data,
                                 "Hello, FTPS!\nLine two\n",
                                 22)) );
    D_TESTS_FTPS_CHECK(d_ftp_client_store(&dj_internal_client.ftp,
                                          "a.txt",
                                          source_mem,
                                          &up) == D_FTP_OK);
    D_TESTS_FTPS_CHECK(d_ftp_client_quit(&dj_internal_client.ftp) == D_FTP_OK);
    teardown(&s);
    D_TESTS_FTPS_CHECK( (s.type == 'A')      &&
                        (s.stored_len == 6)  &&
                        (!memcmp(s.stored,
                                 "a\r\nb\r\n",
                                 6)) );

    return;
}

/**
 * @brief Plain FTP, and logins.
 *
 * Tests the following: - a retrieval before login is BAD_SEQUENCE - login, and
 * hello.txt comes back over a plain data connection - a second login, and a
 * second QUIT, are BAD_SEQUENCE - a wrong password is LOGIN_DENIED, on the
 * server's 530, and leaves the client logged out
 */
static
void
t_plain_and_login(void)
{
    struct dj_tests_ftps_server        s   = { 0 };
    struct dj_tests_ftps_server_config cfg = { 0 };
    struct dj_ftp_options              o   = { 0 };
    options(&o,
            D_FTP_SECURITY_NONE);
    if (!setup(&s,
               cfg,
               &o))
    {
        D_TESTS_FTPS_CHECK(0);

        return;
    }

    D_TESTS_FTPS_CHECK( (d_ftp_client_connect(&dj_internal_client.ftp,
                                              "127.0.0.1",
                                              s.port) == D_FTP_OK) &&
                        (!dj_internal_client.ftp.control.secured) );
    D_TESTS_FTPS_CHECK(d_ftp_client_retrieve(&dj_internal_client.ftp,
                                             "hello.txt",
                                             sink_mem,
                                             NULL) ==
                       D_FTP_ERROR_BAD_SEQUENCE);
    D_TESTS_FTPS_CHECK( (d_ftp_client_login(&dj_internal_client.ftp) ==
                         D_FTP_OK) &&
                        (fetch_hello()) );
    D_TESTS_FTPS_CHECK(d_ftp_client_login(&dj_internal_client.ftp) ==
                       D_FTP_ERROR_BAD_SEQUENCE);
    D_TESTS_FTPS_CHECK( (d_ftp_client_quit(&dj_internal_client.ftp) ==
                         D_FTP_OK) &&
                        (d_ftp_client_quit(&dj_internal_client.ftp) ==
                         D_FTP_ERROR_BAD_SEQUENCE) );
    teardown(&s);
    D_TESTS_FTPS_CHECK(s.data_plain == 1);

    o.password = "wrong";
    if (!setup(&s,
               cfg,
               &o))
    {
        D_TESTS_FTPS_CHECK(0);

        return;
    }

    D_TESTS_FTPS_CHECK(d_ftp_client_connect(&dj_internal_client.ftp,
                                            "127.0.0.1",
                                            s.port) ==
                       D_FTP_OK);
    D_TESTS_FTPS_CHECK( (d_ftp_client_login(&dj_internal_client.ftp) ==
                         D_FTP_ERROR_LOGIN_DENIED)           &&
                        (!dj_internal_client.ftp.logged_in)  &&
                        (dj_internal_client.ftp.reply.code == 530) );
    D_TESTS_FTPS_CHECK(d_ftp_client_quit(&dj_internal_client.ftp) == D_FTP_OK);
    teardown(&s);

    return;
}

// dj_tests_ftps_case
//   struct: a row of dj_internal_tests_ftps_cases: a test's name, and the
// function that makes its checks.
struct dj_tests_ftps_case
{
    const char* name;
    void        (*run)(void);
};

// dj_internal_tests_ftps_cases
//   constant: block loopback's tests, in the order run.
static const struct dj_tests_ftps_case dj_internal_tests_ftps_cases[] =
{
    { "explicit FTPS",   t_explicit },
    { "implicit FTPS",   t_implicit },
    { "downgrade",       t_downgrade },
    { "injection",       t_injection },
    { "reuse required",  t_reuse_required },
    { "truncation",      t_truncation },
    { "PASV fallback",   t_pasv_fallback },
    { "active mode",     t_active },
    { "CCC",             t_ccc },
    { "verification",    t_verify },
    { "ASCII",           t_ascii },
    { "plain and login", t_plain_and_login }
};

/*
d_tests_ftps_loopback
  Block loopback: fills the big file's pattern, then runs each scenario as a
  test of its own. True if every check passed.
  Tests the following:
  - every scenario, over the toy engine, against a threaded server
*/
bool
d_tests_ftps_loopback(
    struct dj_test_suite* _suite
)
{
    const size_t COUNT  = sizeof(dj_internal_tests_ftps_cases) /
                          sizeof(dj_internal_tests_ftps_cases[0]);
    const size_t before = dj_internal_failed;

    dj_internal_suite = _suite;
    (void)d_test_suite_block(_suite,
                             "loopback");
    (void)d_test_suite_describe(_suite,
                                "the client over loopback, secured by the "
                                "toy engine, against a threaded server");

    // a body whose every byte differs from the one before
    for (size_t i = 0; i < sizeof g_big; i++)
    {
        g_big[i] = (char)(i * 31u + 7u);
    }

    // each scenario in order, a test of its own
    for (size_t i = 0u; i < COUNT; ++i)
    {
        (void)d_test_suite_test(_suite,
                                dj_internal_tests_ftps_cases[i].name);
        dj_internal_tests_ftps_cases[i].run();
    }

    return (dj_internal_failed == before);
}
