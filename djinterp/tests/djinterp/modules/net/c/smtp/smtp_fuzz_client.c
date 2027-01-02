/*******************************************************************************
* djinterp [net]                                              smtp_fuzz_client.c
*
* A fuzz harness for the SMTP and LMTP clients: the input is all that a server
* says, from its greeting on, in pieces of a size the room gives.
*   The client greets, signs in by a mechanism the options choose, and sends a
* message to three recipients; what it reports of each is read.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/net/c/smtp/smtp_fuzz_client.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <stddef.h>  // size_t
#include <stdlib.h>  // free
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/lmtp/lmtp_client.h"  // under test
#include "../../../../../../inc/djinterp/modules/net/c/smtp/smtp_client.h"  // under test
#include "../net_fuzz.h"  // the input, a connection
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


// D_FUZZ_SMTP_RECIPIENTS
//   constant: how many a message is sent to.
#define D_FUZZ_SMTP_RECIPIENTS 3u

// D_FUZZ_SMTP_GREETING
//   constant: a server's first words, to the end of what it can do.
#define D_FUZZ_SMTP_GREETING                                                  \
    "220 h ESMTP\r\n250-h\r\n250-SIZE 1000\r\n"                               \
    "250-AUTH PLAIN LOGIN CRAM-MD5 XOAUTH2\r\n250-PIPELINING\r\n"             \
    "250-8BITMIME\r\n250-SMTPUTF8\r\n250 ENHANCEDSTATUSCODES\r\n"

// D_FUZZ_SMTP_DELIVERY
//   constant: its answers to two messages, and to the end.
#define D_FUZZ_SMTP_DELIVERY                                                  \
    "250 ok\r\n250 ok\r\n550 5.1.1 no\r\n250 ok\r\n354 go\r\n"                \
    "250 2.0.0 done\r\n250 noop\r\n250 ok\r\n250 ok\r\n250 ok\r\n250 ok\r\n"  \
    "354 go\r\n250 ok\r\n221 bye\r\n"

const struct dj_fuzz_net_seed dj_fuzz_net_seeds[] =
{
    D_FUZZ_NET_SEED("\x10\0" D_FUZZ_SMTP_GREETING "235 2.7.0 ok\r\n"
                    D_FUZZ_SMTP_DELIVERY),
    D_FUZZ_NET_SEED("\x2E\x07" D_FUZZ_SMTP_GREETING "334 VXNlcm5hbWU6\r\n"
                    "334 UGFzc3dvcmQ6\r\n235 ok\r\n" D_FUZZ_SMTP_DELIVERY),
    D_FUZZ_NET_SEED("\x42\0" D_FUZZ_SMTP_GREETING
                    "334 PDE4OTYuNjk3MTcwOTUyQHBvc3RvZmZpY2UucmVzdG9uLm1jaS5u"
                    "ZXQ+\r\n235 ok\r\n" D_FUZZ_SMTP_DELIVERY),
    D_FUZZ_NET_SEED("\x80\x01" D_FUZZ_SMTP_GREETING "334 e30=\r\n535 no\r\n"
                    D_FUZZ_SMTP_DELIVERY),
    D_FUZZ_NET_SEED("\x01\0" D_FUZZ_SMTP_GREETING D_FUZZ_SMTP_DELIVERY)
};

const size_t dj_fuzz_net_seed_count =
    sizeof(dj_fuzz_net_seeds) / sizeof(dj_fuzz_net_seeds[0]);

// dj_fuzz_smtp_message
//   struct: a message to send, and room for what comes of it.
struct dj_fuzz_smtp_message
{
    struct dj_smtp_envelope         envelope;
    struct dj_smtp_recipient_status recipients[D_FUZZ_SMTP_RECIPIENTS];
    struct dj_smtp_recipient_status deliveries[D_FUZZ_SMTP_RECIPIENTS];
    struct dj_smtp_send_report      report;
};

/**
 * @brief Readies a message.
 *
 * @param[out] _message  the message; it points into itself.
 * @param[in]  _options  the input's: 4 says its body has eight bits, 8 that its
 *                       addresses are in UTF-8.
 */
static
void
d_fuzz_smtp_message_init(
    struct dj_fuzz_smtp_message* _message,
    unsigned                     _options
)
{
    static const char* const to[D_FUZZ_SMTP_RECIPIENTS] =
    {
        "a@example.org",
        "b@example.org",
        "c@example.org"
    };

    _message->envelope.sender          = "s@example.org";
    _message->envelope.recipients      = to;
    _message->envelope.recipient_count = D_FUZZ_SMTP_RECIPIENTS;
    _message->envelope.eight_bit       = ((_options & 4u) != 0u);
    _message->envelope.utf8            = ((_options & 8u) != 0u);
    _message->report.recipients        = _message->recipients;
    _message->report.deliveries        = _message->deliveries;

    return;
}

/**
 * @brief An SMTP client's whole session.
 *
 * @param[in]     _input   the input; its options' upper four bits are the
 *                         mechanism.
 * @param[in,out] _peer    the connection to the server.
 * @param[in]     _attach  how the client takes it.
 */
static
void
d_fuzz_smtp_session(
    const struct dj_fuzz_net_input*             _input,
    struct dj_fuzz_net_peer*                    _peer,
    const struct dj_smtp_client_attach_options* _attach
)
{
    static const char              text[]      = "From: a\r\n\r\n.hi\r\n";
    struct dj_smtp_client* const   client      =
        d_fuzz_net_room(sizeof(*client));
    struct dj_fuzz_smtp_message    message     = {0};
    struct dj_smtp_credentials     credentials = {0};

    credentials.user      = "user";
    credentials.secret    = "secret";
    credentials.mechanism = _input->options >> 4;
    d_fuzz_smtp_message_init(&message,
                             _input->options);
    d_smtp_client_init(client);

    if ( (d_smtp_client_attach_with(client,
                                    &_peer->base,
                                    _attach) == D_SMTP_OK)  &&
         (d_smtp_client_greeting(client) == D_SMTP_OK)      &&
         (d_smtp_client_hello(client,
                              NULL) == D_SMTP_OK) )
    {
        (void)d_smtp_client_authenticate(client,
                                         &credentials);
        (void)d_smtp_client_send(client,
                                 &message.envelope,
                                 text,
                                 sizeof(text) - 1u,
                                 &message.report);
        (void)d_smtp_client_noop(client);
        (void)d_smtp_client_send(client,
                                 &message.envelope,
                                 "x",
                                 1u,
                                 &message.report);
        (void)d_smtp_client_quit(client);
    }

    d_smtp_client_close(client);
    free(client);

    return;
}

/**
 * @brief An LMTP client's, whose server answers for each recipient after the
 *        message.
 *
 * @param[in]     _input   the input.
 * @param[in,out] _peer    the connection to the server.
 * @param[in]     _attach  how the client takes it.
 */
static
void
d_fuzz_lmtp_session(
    const struct dj_fuzz_net_input*             _input,
    struct dj_fuzz_net_peer*                    _peer,
    const struct dj_smtp_client_attach_options* _attach
)
{
    static const char            text[]  = "From: a\r\n\r\n.hi\r\n";
    struct dj_lmtp_client* const client  = d_fuzz_net_room(sizeof(*client));
    struct dj_fuzz_smtp_message  message = {0};

    d_fuzz_smtp_message_init(&message,
                             _input->options);
    d_lmtp_client_init(client);

    if ( (d_lmtp_client_attach(client,
                               &_peer->base,
                               _attach) == D_SMTP_OK)          &&
         (d_smtp_client_greeting(&client->smtp) == D_SMTP_OK)  &&
         (d_smtp_client_hello(&client->smtp,
                              NULL) == D_SMTP_OK) )
    {
        (void)d_lmtp_client_send(client,
                                 &message.envelope,
                                 text,
                                 sizeof(text) - 1u,
                                 &message.report);
    }

    d_smtp_client_close(&client->smtp);
    free(client);

    return;
}

/*
LLVMFuzzerTestOneInput
  The first option chooses the protocol, the second whether the connection is
said to be secure, which lets a password be sent.
*/
int
LLVMFuzzerTestOneInput(
    const uint8_t* _data,
    size_t         _size
)
{
    struct dj_fuzz_net_input            input  = {0};
    struct dj_fuzz_net_peer             peer   = {0};
    struct dj_smtp_client_attach_options attach = {0};

    if (!d_fuzz_net_input_init(&input,
                               _data,
                               _size,
                               SIZE_MAX))
    {
        return 0;
    }

    d_fuzz_net_peer_init(&peer,
                         input.text,
                         input.room,
                         0u);
    d_smtp_client_attach_options_init(&attach);
    attach.secure              = ((input.options & 2u) != 0u);
    attach.helo_domain         = "c.example.org";
    attach.allow_insecure_auth = true;

    if ((input.options & 1u) != 0u)
    {
        d_fuzz_lmtp_session(&input,
                            &peer,
                            &attach);
    }
    else
    {
        d_fuzz_smtp_session(&input,
                            &peer,
                            &attach);
    }

    d_fuzz_net_input_free(&input);

    return 0;
}
