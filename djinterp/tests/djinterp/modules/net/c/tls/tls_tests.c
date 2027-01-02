/*******************************************************************************
* djinterp [net]                                                     tls_tests.c
*
* The section of net's TLS suite, in DTest's C face: every test, in the
* order run, each a test of its own in module tls, once the run's world -
* an engine and certificates - is open.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/tls/tls_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.13
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./tls_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/*
d_tests_tls_cases
  Every case in order, each in a test of its own. True if every one held.
  Tests the following:
  - every case of CASES, in order: contexts, sessions and their handshakes,
    exchanges, resumption, closing, failures, host names, trust, ALPN, the net.h
    view, TLS over TLS, and the engine's calls
*/
static
bool
d_tests_tls_cases(
    struct dj_test_suite* _suite
)
{
    static const struct dj_tests_tls_case CASES[] =
    {
        { "contexts",               d_tests_tls_contexts },
        { "session init",           d_tests_tls_init },
        { "handshakes",             d_tests_tls_handshake },
        { "exchanges",              d_tests_tls_exchange },
        { "resumption",             d_tests_tls_resume },
        { "what a session awaits",  d_tests_tls_wants },
        { "close_notify",           d_tests_tls_close_notify },
        { "truncation",             d_tests_tls_truncation },
        { "transport failures",     d_tests_tls_transport_failure },
        { "host names",             d_tests_tls_names },
        { "trust",                  d_tests_tls_trust },
        { "ALPN",                   d_tests_tls_alpn },
        { "plaintext first",        d_tests_tls_plaintext_first },
        { "not TLS",                d_tests_tls_not_tls },
        { "view transfers",         d_tests_tls_view_transfers },
        { "view ends",              d_tests_tls_view_ends },
        { "view failures",          d_tests_tls_view_failures },
        { "view ownership",         d_tests_tls_view_ownership },
        { "view shutdown",          d_tests_tls_view_shutdown },
        { "destroyed views",        d_tests_tls_view_destroyed },
        { "view endpoints",         d_tests_tls_view_endpoints },
        { "TLS over TLS",           d_tests_tls_nested },
        { "names an engine gets",   d_tests_tls_engine_names },
        { "engine session_create",  d_tests_tls_engine_creates },
        { "engine feed and drain",  d_tests_tls_engine_steps }
    };
    bool all = true;

    // each case in order, in a test of its own
    for (size_t i = 0u; i < (sizeof(CASES) / sizeof(CASES[0])); ++i)
    {
        (void)d_test_suite_test(_suite,
                                CASES[i].name);

        const bool passed = CASES[i].run(_suite);
        all = (passed) && all;
    }

    return all;
}

/*
d_tests_tls_engineless
  The tests that need no world: lookups and pure functions.
  Tests the following:
  - every case of CASES, in order: the alerts, and what the kernel decides by
    itself
*/
static
bool
d_tests_tls_engineless(
    struct dj_test_suite* _suite
)
{
    static const struct dj_tests_tls_case CASES[] =
    {
        { "alerts",                 d_tests_tls_alerts },
        { "hosts",                  d_tests_tls_kernel_hosts },
        { "names against a host",   d_tests_tls_kernel_matching },
        { "address literals",       d_tests_tls_kernel_addresses },
        { "ALPN lists",             d_tests_tls_kernel_alpn },
        { "first bytes",            d_tests_tls_kernel_sniffing },
        { "PEM",                    d_tests_tls_kernel_pem },
        { "fingerprints",           d_tests_tls_kernel_fingerprints },
        { "versions and verdicts",  d_tests_tls_kernel_names }
    };
    bool                                  all     = true;

    // each case in order, in a test of its own
    for (size_t i = 0u; i < (sizeof(CASES) / sizeof(CASES[0])); ++i)
    {
        (void)d_test_suite_test(_suite,
                                CASES[i].name);

        const bool passed = CASES[i].run(_suite);
        all = (passed) && all;
    }

    return all;
}

/*
d_tests_tls
  The suite's section: opens its module, runs what needs no engine, then opens
  the run's world, an OpenSSL-family engine and certificates made for the run,
  and runs the cases.
  Tests the following:
  - what needs no world (d_tests_tls_engineless)
  - the cases (d_tests_tls_cases), once the world is made
  - without the world, one skipped test that says so, not a passed one
*/
bool
d_tests_tls(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "tls");
    (void)d_test_suite_describe(_suite,
                                "TLS contexts, sessions and the engine's "
                                "view, over an OpenSSL-family engine and "
                                "certificates the run makes");

    // lookups and pure functions, which need neither an engine nor certificates
    const bool engineless = d_tests_tls_engineless(_suite);

    // no engine, or no certificates: nothing more to test with
    if (!d_tests_tls_world_open())
    {
        (void)d_test_suite_test(_suite,
                                "the run's world");
        (void)d_test_suite_skip(_suite,
                                "no OpenSSL-family engine, or no "
                                "certificates");

        return engineless;
    }

    const bool all = d_tests_tls_cases(_suite);

    d_tests_tls_world_close();

    return ( (engineless) &&
             (all) );
}
