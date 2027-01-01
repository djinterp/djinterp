/*******************************************************************************
* djinterp [net]                                                starttls_tests.c
*
* The section of net's STARTTLS suite, in DTest's C face: every test, in
* the order run, each a test of its own in module starttls. A watchdog
* ends a run that hangs.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/starttls/starttls_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.07
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./starttls_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
// posix
#include <unistd.h>  // alarm


// dj_internal_tests_starttls_cases
//   constant: the tests every run makes, in the order run.
static const struct dj_tests_starttls_case dj_internal_tests_starttls_cases[] =
{
    { "defaults",             d_tests_starttls_defaults },
    { "init arguments",       d_tests_starttls_init_arguments },
    { "init values",          d_tests_starttls_init_values },
    { "init contexts",        d_tests_starttls_init_contexts },
    { "new session",          d_tests_starttls_new_session },
    { "close",                d_tests_starttls_close },
    { "ownership",            d_tests_starttls_ownership },
    { "NULL queries",         d_tests_starttls_null_queries },
    { "names",                d_tests_starttls_names },
    { "errors to net",        d_tests_starttls_errors_to_net },
    { "errors from net",      d_tests_starttls_errors_from_net },
    { "lines",                d_tests_starttls_lines },
    { "lines trickled",       d_tests_starttls_lines_trickled },
    { "line endings",         d_tests_starttls_line_endings },
    { "failed session",       d_tests_starttls_failed_session },
    { "line limit",           d_tests_starttls_line_limit },
    { "literal",              d_tests_starttls_literal },
    { "byte refusals",        d_tests_starttls_byte_refusals },
    { "stream ends",          d_tests_starttls_stream_ends },
    { "send line",            d_tests_starttls_send_line },
    { "send limit",           d_tests_starttls_send_limit },
    { "send long",            d_tests_starttls_send_long },
    { "broken writes",        d_tests_starttls_broken_writes },
    { "broken reads",         d_tests_starttls_broken_reads },
    { "policy and offer",     d_tests_starttls_policy_offer },
    { "policy and reply",     d_tests_starttls_policy_reply },
    { "policy and callbacks", d_tests_starttls_policy_callbacks },
    { "negotiate refusals",   d_tests_starttls_negotiate_refusals },
    { "client upgrade",       d_tests_starttls_upgrade_client },
    { "secure traffic",       d_tests_starttls_secure_traffic },
    { "server upgrade",       d_tests_starttls_upgrade_server },
    { "implicit upgrade",     d_tests_starttls_upgrade_implicit },
    { "client injection",     d_tests_starttls_injection_client },
    { "server injection",     d_tests_starttls_injection_server },
    { "leftover dropped",     d_tests_starttls_leftover_dropped },
    { "engine failures",      d_tests_starttls_engine_failures },
    { "failure details",      d_tests_starttls_failure_details },
    { "upgrade disabled",     d_tests_starttls_upgrade_disabled },
    { "secure end",           d_tests_starttls_secure_end },
    { "secure failures",      d_tests_starttls_secure_failures },
    { "optional client cert", d_tests_starttls_optional_client },
    { "TCP exchange",         d_tests_starttls_tcp_exchange },
    { "TCP ownership",        d_tests_starttls_tcp_ownership },
    { "TCP deadline",         d_tests_starttls_tcp_deadline },
    { "TCP peer vanished",    d_tests_starttls_tcp_vanished }
};

// dj_internal_tests_starttls_openssl_cases
//   constant: the tests run against the OpenSSL-family engine, when it and
// the run's certificates are there, in the order run.
static const struct dj_tests_starttls_case
dj_internal_tests_starttls_openssl_cases[] =
{
    { "OpenSSL STARTTLS",            d_tests_starttls_openssl_starttls },
    { "OpenSSL implicit TLS",        d_tests_starttls_openssl_implicit },
    { "OpenSSL verification",        d_tests_starttls_openssl_verify },
    { "OpenSSL unverified",          d_tests_starttls_openssl_unverified },
    { "OpenSSL truncation",          d_tests_starttls_openssl_truncation },
    { "OpenSSL injection",           d_tests_starttls_openssl_injection },
    { "OpenSSL pipelined command",   d_tests_starttls_openssl_pipelined },
    { "OpenSSL client certificates",
      d_tests_starttls_openssl_client_cert }
};

/**
 * @brief Runs the `_count` tests of `_cases` in order, each in a test of its
 *        own.
 *
 * @param[in]     _cases  the tests.
 * @param[in]     _count  how many.
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return true when every one passed; false otherwise.
 */
static
bool
d_tests_starttls_run_cases(
    const struct dj_tests_starttls_case* _cases,
    size_t                               _count,
    struct dj_test_suite*                _suite
)
{
    bool all = true;

    // each case in order, in a test of its own
    for (size_t i = 0u; i < _count; ++i)
    {
        (void)d_test_suite_test(_suite,
                                _cases[i].name);

        const bool passed = _cases[i].run(_suite);
        all = (passed) && all;
    }

    return all;
}

/*
d_tests_starttls
  The suite's section: arms the watchdog, opens its module, then a test per
  case.
  Tests the following:
  - every case, in order, each a test of its own: the upgrade of a plain session
    over the scripted peer's toy engine, and over TCP
  - the OpenSSL-family engine's cases, once their setup succeeds, and a skipped
    test otherwise
*/
bool
d_tests_starttls(
    struct dj_test_suite* _suite
)
{
    const size_t COUNT   = sizeof(dj_internal_tests_starttls_cases) /
                           sizeof(dj_internal_tests_starttls_cases[0]);
    const size_t OPENSSL = sizeof(dj_internal_tests_starttls_openssl_cases) /
                           sizeof(dj_internal_tests_starttls_openssl_cases[0]);
    bool         all     = true;

    // a run that hangs ends instead of waiting forever
    (void)alarm(120u);
    (void)d_test_suite_module(_suite,
                              "starttls");
    (void)d_test_suite_describe(_suite,
                                "STARTTLS: the upgrade of a plain session, "
                                "over the scripted peer's toy engine, over "
                                "TCP, and over an OpenSSL-family engine");

    all = d_tests_starttls_run_cases(dj_internal_tests_starttls_cases,
                                     COUNT,
                                     _suite);

    // no engine, or no certificates: the engine's tests cannot run
    if (!d_tests_starttls_openssl_setup())
    {
        (void)d_test_suite_test(_suite,
                                "OpenSSL tests");
        (void)d_test_suite_skip(_suite,
                                "no OpenSSL-family engine, or no "
                                "certificates");
        d_tests_starttls_openssl_teardown();

        return all;
    }

    all = d_tests_starttls_run_cases(dj_internal_tests_starttls_openssl_cases,
                                     OPENSSL,
                                     _suite) && all;
    d_tests_starttls_openssl_teardown();

    return all;
}
