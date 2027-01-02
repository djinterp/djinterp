/*******************************************************************************
* djinterp [net]                                              smtp_fuzz_server.c
*
* A fuzz harness for the SMTP and LMTP servers: the input is all that a client
* says, in pieces of a size the room gives.
*   Every callback reads all that it is handed: the session, the address and the
* message. The options choose the protocol, small limits, whether a sender has
* to sign in, and a connection that breaks part way.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/net/c/smtp/smtp_fuzz_server.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <stddef.h>  // size_t
#include <string.h>  // strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/lmtp/lmtp_server.h"  // under test
#include "../../../../../../inc/djinterp/modules/net/c/smtp/smtp_server.h"  // under test
#include "../net_fuzz.h"  // the input, a connection
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


// D_FUZZ_SMTP_REFUSED
//   constant: an address of as many bytes is refused.
#define D_FUZZ_SMTP_REFUSED 7u

// D_FUZZ_SMTP_BREAK
//   constant: how many bytes a server sends before its connection breaks,
// where it does.
#define D_FUZZ_SMTP_BREAK 640u

// D_FUZZ_SMTP_MAIL
//   constant: a message's commands and its text.
#define D_FUZZ_SMTP_MAIL                                                      \
    "MAIL FROM:<s@example.org> SIZE=20 BODY=8BITMIME\r\n"                     \
    "RCPT TO:<a@example.org>\r\nRCPT TO:<b@example.org>\r\n"                  \
    "RCPT TO:<c@d.ef>\r\nDATA\r\nFrom: a\r\n\r\n..dot\r\nend\r\n.\r\n"

const struct dj_fuzz_net_seed dj_fuzz_net_seeds[] =
{
    D_FUZZ_NET_SEED("\x08\0" "EHLO c.example.org\r\n"
                    "AUTH PLAIN AHVzZXIAc2VjcmV0\r\n" D_FUZZ_SMTP_MAIL
                    "NOOP\r\nRSET\r\nVRFY x\r\nHELP\r\nQUIT\r\n"),
    D_FUZZ_NET_SEED("\x00\x05" "HELO c\r\nAUTH LOGIN\r\n"
                    "dXNlcg==\r\nc2VjcmV0\r\n"
                    D_FUZZ_SMTP_MAIL D_FUZZ_SMTP_MAIL "QUIT\r\n"),
    D_FUZZ_NET_SEED("\x01\0" "LHLO c.example.org\r\n" D_FUZZ_SMTP_MAIL
                    "QUIT\r\n"),
    D_FUZZ_NET_SEED("\x86\0" "EHLO c\r\n" D_FUZZ_SMTP_MAIL "QUIT\r\n"),
    D_FUZZ_NET_SEED("\x00\0" "EHLO c\nMAIL FROM:<>\nRCPT TO:<a@b>\nDATA\n"
                    "x\n.\nQUIT\n")
};

const size_t dj_fuzz_net_seed_count =
    sizeof(dj_fuzz_net_seeds) / sizeof(dj_fuzz_net_seeds[0]);

/**
 * @brief Reads a string, where there is one.
 *
 * @param[in] _string  the string, or `NULL`.
 */
static
void
d_fuzz_smtp_look(
    const char* _string
)
{
    if (_string)
    {
        d_fuzz_net_read(_string,
                        strlen(_string));
    }

    return;
}

/**
 * @brief Reads all that a session says of itself.
 *
 * @param[in] _session  the session.
 */
static
void
d_fuzz_smtp_look_session(
    const struct dj_smtp_session_info* _session
)
{
    d_fuzz_smtp_look(_session->client_domain);
    d_fuzz_smtp_look(_session->user);
    d_fuzz_smtp_look(_session->sender);

    // each recipient so far
    for (size_t at = 0u; at < _session->recipient_count; ++at)
    {
        d_fuzz_smtp_look(_session->recipients[at]);
    }

    return;
}

/**
 * @brief The answer to a sender or a recipient: refused by its length, so that
 *        the input can choose.
 *
 * @param[in] _context  not used.
 * @param[in] _session  the session.
 * @param[in] _address  the address.
 * @return 0 to accept it; 550 to refuse it.
 */
static
unsigned int
d_fuzz_smtp_on_address(
    void*                              _context,
    const struct dj_smtp_session_info* _session,
    const char*                        _address
)
{
    (void)_context;
    d_fuzz_smtp_look_session(_session);
    d_fuzz_smtp_look(_address);

    return (strlen(_address) == D_FUZZ_SMTP_REFUSED) ? 550u : 0u;
}

/**
 * @brief The answer to a message.
 *
 * @param[in] _context  not used.
 * @param[in] _session  the session.
 * @param[in] _data     the message.
 * @param[in] _size     its size.
 * @return 0, which accepts it.
 */
static
unsigned int
d_fuzz_smtp_on_message(
    void*                              _context,
    const struct dj_smtp_session_info* _session,
    const char*                        _data,
    size_t                             _size
)
{
    (void)_context;
    d_fuzz_smtp_look_session(_session);
    d_fuzz_net_read(_data,
                    _size);

    return 0u;
}

/**
 * @brief The answer to a message for one of its recipients, which LMTP asks for
 *        each.
 *
 * @param[in] _context    not used.
 * @param[in] _session    the session.
 * @param[in] _which      the recipient's place.
 * @param[in] _recipient  the recipient.
 * @param[in] _data       the message.
 * @param[in] _size       its size.
 * @return 0 to accept it; 450 for every other one.
 */
static
unsigned int
d_fuzz_smtp_on_delivery(
    void*                              _context,
    const struct dj_smtp_session_info* _session,
    size_t                             _which,
    const char*                        _recipient,
    const char*                        _data,
    size_t                             _size
)
{
    (void)_context;
    d_fuzz_smtp_look_session(_session);
    d_fuzz_smtp_look(_recipient);
    d_fuzz_net_read(_data,
                    _size);

    return ((_which % 2u) == 0u) ? 0u : 450u;
}

/**
 * @brief Whether someone may sign in.
 *
 * @param[in] _context  not used.
 * @param[in] _user     who.
 * @param[in] _secret   by what.
 * @return true where the two are more than three bytes together.
 */
static
bool
d_fuzz_smtp_on_auth(
    void*       _context,
    const char* _user,
    const char* _secret
)
{
    (void)_context;

    return (strlen(_user) + strlen(_secret) > 3u);
}

/*
LLVMFuzzerTestOneInput
  A session's result isn't asked: how it ends is the input's to say.
*/
int
LLVMFuzzerTestOneInput(
    const uint8_t* _data,
    size_t         _size
)
{
    struct dj_fuzz_net_input      input   = {0};
    struct dj_fuzz_net_peer       peer    = {0};
    struct dj_smtp_server_config  config  = {0};
    struct dj_smtp_server_handler handler = {0};

    if (!d_fuzz_net_input_init(&input,
                               _data,
                               _size,
                               SIZE_MAX))
    {
        return 0;
    }

    const unsigned options = input.options;
    const bool     lmtp    = ((options & 1u) != 0u);

    d_fuzz_net_peer_init(&peer,
                         input.text,
                         input.room,
                         ((options & 128u) != 0u) ? D_FUZZ_SMTP_BREAK : 0u);
    d_smtp_server_handler_init(&handler);
    handler.mail    = d_fuzz_smtp_on_address;
    handler.rcpt    = d_fuzz_smtp_on_address;
    handler.message = d_fuzz_smtp_on_message;
    handler.deliver = d_fuzz_smtp_on_delivery;
    handler.auth    = d_fuzz_smtp_on_auth;

    if (lmtp)
    {
        d_lmtp_server_config_init(&config);
    }
    else
    {
        d_smtp_server_config_init(&config);
    }

    config.domain              = "s.example.org";
    config.max_message_size    = ((options & 2u) != 0u) ? 16u : 4096u;
    config.max_recipients      = ((options & 4u) != 0u) ? 2u : 10u;
    config.require_auth        = ((options & 8u) != 0u);
    config.secure              = ((options & 16u) != 0u);
    config.allow_insecure_auth = true;

    if (lmtp)
    {
        (void)d_lmtp_server_session(&peer.base,
                                    &config,
                                    &handler);
    }
    else
    {
        (void)d_smtp_server_session(&peer.base,
                                    &config,
                                    &handler);
    }

    d_fuzz_net_input_free(&input);

    return 0;
}
