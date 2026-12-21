/*******************************************************************************
* djinterp [net]                                               lmtp_tests_live.c
*
* LMTP's client against a real LMTP server the environment names, such as
* Dovecot's: one session to each transport named, delivering to a mailbox
* that takes mail and, where named, to one the server refuses at RCPT and
* to one it refuses after the data, a mailbox over its quota, say.
*   DJINTERP_TEST_LMTP_SOCKET names a unix-domain socket's path, and
* DJINTERP_TEST_LMTP_HOST and _PORT a server over TCP; DJINTERP_TEST_LMTP_
* ACCEPTS the mailbox that takes mail, _REFUSES the one refused at RCPT, and
* _FULL the one refused after the data, each an address as RCPT gives it,
* local-part@domain; scripts/ci/lmtp_up.sh starts Dovecot so and prints
* them. Without a server and ACCEPTS the test fails: it is a program of its
* own, c_net_lmtp_live_tests, labelled needs-server, which a run without
* servers leaves out (ctest -LE needs-server), and a run with them must
* not pass while testing nothing.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/lmtp/lmtp_tests_live.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./lmtp_tests.h"  // the suite
// std
#include <stdbool.h>  // bool
#include <stdio.h>    // snprintf
#include <stdlib.h>   // strtoul
#include <string.h>   // strlen


// dj_tests_lmtp_live
//   struct: the mailboxes the environment names, in the envelope's order:
// the one that takes mail first, then those named of the other two.
struct dj_tests_lmtp_live
{
    char        accepts[256];
    char        refuses[256];
    char        full[256];
    const char* recipients[3];
    size_t      count;
    size_t      refuses_at;  // the refused one's place, or count
    size_t      full_at;     // the full one's place, or count
};

/**
 * @brief The mailboxes, from the environment; false without ACCEPTS.
 *
 * @param[out] _live  the mailboxes.
 * @return true when ACCEPTS is set; false otherwise.
 */
static
bool
d_tests_lmtp_live_names(
    struct dj_tests_lmtp_live* _live
)
{
    _live->count = 0u;

    // without a mailbox that accepts, there is nothing to deliver
    if (!d_tests_lmtp_setting("DJINTERP_TEST_LMTP_ACCEPTS",
                              _live->accepts,
                              sizeof(_live->accepts)))
    {
        return false;
    }

    _live->recipients[_live->count++] = _live->accepts;
    _live->refuses_at                 = 3u;
    _live->full_at                    = 3u;

    // a mailbox that refuses, and a full one, are optional
    if (d_tests_lmtp_setting("DJINTERP_TEST_LMTP_REFUSES",
                             _live->refuses,
                             sizeof(_live->refuses)))
    {
        _live->refuses_at                 = _live->count;
        _live->recipients[_live->count++] = _live->refuses;
    }

    if (d_tests_lmtp_setting("DJINTERP_TEST_LMTP_FULL",
                             _live->full,
                             sizeof(_live->full)))
    {
        _live->full_at                    = _live->count;
        _live->recipients[_live->count++] = _live->full;
    }

    return true;
}

/**
 * @brief One session: connect, send to the named mailboxes, and quit; whether
 *        the replies are what the names say - the accepting one delivered, the
 *        refused one refused at RCPT and given no final reply, the full one
 *        accepted at RCPT and refused after the data.
 *
 * @param[in,out] _suite    the suite the checks are counted in.
 * @param[in]     _test     the test's name, for its report.
 * @param[in]     _options  the client's options.
 * @param[in]     _live     the mailboxes.
 * @return true when every check held; false otherwise.
 */
static
bool
d_tests_lmtp_live_round(
    struct dj_test_suite*                _suite,
    const char*                          _test,
    const struct dj_smtp_client_options* _options,
    const struct dj_tests_lmtp_live*     _live
)
{
    struct dj_smtp_recipient_status rcpt[3]     = { { .code = 0u } };
    struct dj_smtp_recipient_status delivery[3] = { { .code = 0u } };
    struct dj_smtp_send_report      report      = { .recipients = rcpt,
                                                   .deliveries = delivery };
    const struct dj_smtp_envelope   envelope    =
    {
        .sender          = "djinterp-tests@example.org",
        .recipients      = _live->recipients,
        .recipient_count = _live->count
    };
    struct dj_lmtp_client           client      = {0};
    static const char               MESSAGE[]   =
        "From: djinterp-tests@example.org\r\n"
        "Subject: djinterp's LMTP test\r\n\r\n"
        "Delivered by c_net_lmtp_tests.\r\n.a stuffed line\r\n";
    enum dj_smtp_error              sent        = D_SMTP_ERROR_STATE;
    bool                            result      = true;

    d_lmtp_client_init(&client);

    const enum dj_smtp_error opened = d_lmtp_client_connect(&client,
                                                            _options);

    // a message only over a connection made
    if (opened == D_SMTP_OK)
    {
        sent = d_lmtp_client_send(&client,
                                  &envelope,
                                  MESSAGE,
                                  sizeof(MESSAGE) - 1u,
                                  &report);
    }

    // the reply the session ended on, before QUIT's replaces it
    (void)d_test_suite_note(_suite,
                            "%s: connect %d, send %d; last reply %u %s",
                            _test,
                            (int)opened,
                            (int)sent,
                            client.smtp.reply.code,
                            client.smtp.reply.text);

    // QUIT only where there is a session to end
    if (opened == D_SMTP_OK)
    {
        (void)d_smtp_client_quit(&client.smtp);
    }

    d_smtp_client_close(&client.smtp);

    result = D_TESTS_NET_ASSERT( ( (opened == D_SMTP_OK) &&
                                   (sent == D_SMTP_OK) ),
                                 _test,
                                 "the session opens, and the message is "
                                 "delivered",
                                 _suite) && result;
    result = D_TESTS_NET_ASSERT( ( ((rcpt[0].code / 100u) == 2u) &&
                                   ((delivery[0].code / 100u) == 2u) ),
                                 _test,
                                 "the mailbox that takes mail took it",
                                 _suite) && result;

    if (_live->refuses_at < _live->count)
    {
        result = D_TESTS_NET_ASSERT(
                     ( ((rcpt[_live->refuses_at].code / 100u) == 5u) &&
                       (delivery[_live->refuses_at].code == 0u) ),
                     _test,
                     "the unknown mailbox is refused at RCPT",
                     _suite) && result;
    }

    if (_live->full_at < _live->count)
    {
        const unsigned int final = delivery[_live->full_at].code;

        result = D_TESTS_NET_ASSERT(
                     ( ((rcpt[_live->full_at].code / 100u) == 2u) &&
                       ( ((final / 100u) == 4u) ||
                         ((final / 100u) == 5u) ) ),
                     _test,
                     "the full mailbox is refused after the data, alone",
                     _suite) && result;
    }

    return result;
}

/*
d_tests_lmtp_live
  LMTP against a real server, over each transport the environment names.
  Tests the following:
  - LHLO, a pipelined transaction, and a final reply for each recipient from a
    real LMTP server
  - a mailbox that takes mail is delivered to; one unknown is refused at RCPT;
    one full is refused after the data while the first is delivered
*/
bool
d_tests_lmtp_live(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_lmtp_live     live      = {0};
    struct dj_smtp_client_options options   = {0};
    char                          path[256] = { 0 };
    char                          host[256] = { 0 };
    char                          port[16]  = { 0 };
    bool                          ran       = false;
    bool                          result    = true;

    if (!d_tests_lmtp_live_names(&live))
    {
        return D_TESTS_NET_ASSERT(false,
                                  "live LMTP",
                                  "DJINTERP_TEST_LMTP_ACCEPTS names a mailbox "
                                  "that takes mail",
                                  _suite);
    }

    // over a unix-domain socket
    if (d_tests_lmtp_setting("DJINTERP_TEST_LMTP_SOCKET",
                             path,
                             sizeof(path)))
    {
        d_lmtp_client_options_init(&options);
        options.host  = path;
        options.local = true;
        ran           = true;
        result        = d_tests_lmtp_live_round(_suite,
                                                "live LMTP (unix)",
                                                &options,
                                                &live) && result;
    }

    // over TCP
    if ( (d_tests_lmtp_setting("DJINTERP_TEST_LMTP_HOST",
                               host,
                               sizeof(host))) &&
         (d_tests_lmtp_setting("DJINTERP_TEST_LMTP_PORT",
                               port,
                               sizeof(port))) )
    {
        d_lmtp_client_options_init(&options);
        options.host = host;
        options.port = (unsigned int)strtoul(port,
                                             NULL,
                                             10);
        ran          = true;
        result       = d_tests_lmtp_live_round(_suite,
                                               "live LMTP (TCP)",
                                               &options,
                                               &live) && result;
    }

    if (!ran)
    {
        return D_TESTS_NET_ASSERT(false,
                                  "live LMTP",
                                  "DJINTERP_TEST_LMTP_SOCKET, or "
                                  "DJINTERP_TEST_LMTP_HOST and _PORT, names a "
                                  "server",
                                  _suite);
    }

    return result;
}

/*
d_tests_lmtp_live_section
  c_net_lmtp_live_tests' section: opens the lmtp module, then the test against
  the real server, in a test of its own. Returns whether it held.
  Tests the following:
  - d_tests_lmtp_live, against the server the environment names
*/
bool
d_tests_lmtp_live_section(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "lmtp");
    (void)d_test_suite_describe(_suite,
                                "LMTP's client against a real LMTP server: "
                                "the one the environment names");
    (void)d_test_suite_test(_suite,
                            "a real server");

    return d_tests_lmtp_live(_suite);
}
