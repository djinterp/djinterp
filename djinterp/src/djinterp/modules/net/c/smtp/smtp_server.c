/*******************************************************************************
* djinterp [c][net]                                                smtp_server.c
*
* djinterp SMTP server - implementation.
*   The session engine: a loop that reads one command, dispatches it on its
* verb, and answers with an RFC 3463 enhanced status on every reply that may
* carry one. Session state lives on the heap - a session is long-lived and
* may run on a thread with a small stack - and message data grows by
* doubling up to the configured limit, so memory tracks the largest message
* actually received rather than the largest allowed. STARTTLS makes a TLS
* session of the TLS kernel over the connection, held in that state.
*   In LMTP (RFC 2033) the same loop says LHLO's reply where EHLO's would
* be, refuses EHLO and HELO, and answers the data once for each recipient
* accepted, as soon as each is decided.
*
*
* path:      /src/djinterp/modules/net/c/smtp/smtp_server.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.05
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/net/c/smtp/smtp_server.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <stdlib.h>   // calloc, free, realloc
#include <string.h>   // memchr, memcpy, strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_text
#include "../../../../../../inc/djinterp/modules/net/c/codec/codec_digest.h"  // d_net_wipe
#include "../../../../../../inc/djinterp/modules/net/c/codec/codec_line.h"  // d_net_line_is_clean
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // connections
#include "../../../../../../inc/djinterp/modules/net/c/smtp/smtp_common.h"  // replies
#include "../../../../../../inc/djinterp/modules/net/c/smtp/smtp_reader.h"  // dj_smtp_reader
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls.h"  // TLS sessions
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // SIZE_MAX


// D_INTERNAL_SMTP_USER_MAX
//   macro: storage for an authenticated identity, NUL included.
#define D_INTERNAL_SMTP_USER_MAX      256u

// D_INTERNAL_SMTP_MESSAGE_START
//   macro: first allocation for message data; it doubles from here.
#define D_INTERNAL_SMTP_MESSAGE_START 16384u

// dj_internal_smtp_session
//   struct: everything one session knows. `info` points into the storage
// members, so callbacks always see stable strings. The reader reads
// `connection` until STARTTLS, and then `tls`'s view.
struct dj_internal_smtp_session
{
    struct dj_smtp_reader                reader;
    struct dj_net_connection*            connection;
    struct dj_tls_session                tls;
    bool                                has_tls;
    const struct dj_smtp_server_config*  config;
    const struct dj_smtp_server_handler* handler;
    struct dj_smtp_session_info          info;
    char*                               recipient_storage;
    const char**                        recipient_list;
    char*                               message;
    size_t                              message_length;
    size_t                              message_capacity;
    unsigned int                        errors;
    bool                                greeted;
    bool                                extended;
    bool                                in_mail;
    bool                                quit;
    char                                client_domain[D_SMTP_DOMAIN_MAX + 1u];
    char                                user[D_INTERNAL_SMTP_USER_MAX];
    char                                sender[D_SMTP_PATH_MAX];
    char                                line[D_SMTP_LINE_MAX];
};

// dj_internal_smtp_verdict
//   struct: a reply decided before it is sent; a code of 0 accepts.
struct dj_internal_smtp_verdict
{
    unsigned int code;
    const char*  status;
    const char*  text;
};

// dj_internal_smtp_intake
//   struct: what went wrong while message data was being received. Once any
// flag is set, the rest of the data is consumed and discarded.
struct dj_internal_smtp_intake
{
    bool oversize;
    bool overlong;
    bool no_memory;
};

/**
 * @brief Writes every byte through the stream the session reads.
 *
 * @param[in,out] _session  the session; keeps what the connection reported when
 *                          it fails.
 * @param[in]     _data     the bytes.
 * @param[in]     _length   how many.
 * @return D_SMTP_OK, or the connection's failure, as SMTP's.
 *
 * Writes every byte through the stream the session reads, keeping what the
 * connection reported when it fails, as the reader does for reads.
 */
static
enum dj_smtp_error
d_internal_smtp_send(
    struct dj_internal_smtp_session* _session,
    const void*                      _data,
    size_t                           _length
)
{
    const enum dj_net_error written =
        d_net_write_all(_session->reader.connection,
                        _data,
                        _length,
                        NULL);

    // a failed write is kept as the session's cause
    if (written != D_NET_OK)
    {
        _session->reader.net_error = written;
    }

    return d_smtp_error_from_net(written);
}

/**
 * @brief Sends one reply, an enhanced status opening its text.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _code     the reply code.
 * @param[in]     _status   the enhanced status, or NULL.
 * @param[in]     _text     the text; each '\n' starts a continuation line.
 * @return D_SMTP_OK, or the error of a reply that could not be formatted or
 *         sent.
 *
 * Sends one reply. An enhanced status opens the text (RFC 2034); the text's
 * '\n's become continuation lines through d_smtp_reply_format().
 */
static
enum dj_smtp_error
d_internal_smtp_respond(
    struct dj_internal_smtp_session* _session,
    unsigned int                     _code,
    const char*                      _status,
    const char*                      _text
)
{
    char                 text_storage[D_SMTP_REPLY_TEXT_MAX]  = { 0 };
    char                 reply_storage[D_SMTP_REPLY_TEXT_MAX] = { 0 };
    struct dj_smtp_buffer text   = { .data     = text_storage,
                                    .capacity = sizeof(text_storage),
                                    .length   = 0 };
    struct dj_smtp_buffer reply  = { .data     = reply_storage,
                                    .capacity = sizeof(reply_storage),
                                    .length   = 0 };
    enum dj_smtp_error    result = D_SMTP_OK;

    // the enhanced status code first, when the reply has one
    if (_status)
    {
        result = d_smtp_buffer_append_text(&text,
                                           _status);

        if (result == D_SMTP_OK)
        {
            result = d_smtp_buffer_append_text(&text,
                                               " ");
        }
    }

    if (result == D_SMTP_OK)
    {
        result = d_smtp_buffer_append_text(&text,
                                           _text);
    }

    if (result == D_SMTP_OK)
    {
        result = d_smtp_reply_format(&reply,
                                     _code,
                                     NULL,
                                     text.data);
    }

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_send(_session,
                                      reply.data,
                                      reply.length);
    }

    return result;
}

/**
 * @brief Answers a syntax or sequence error, and counts it.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _code     the reply code.
 * @param[in]     _status   the enhanced status, or NULL.
 * @param[in]     _text     the text; each '\n' starts a continuation line.
 * @return D_SMTP_OK once answered; D_SMTP_ERROR_PROTOCOL past the limit, the
 *         client told why and to be dropped; or the reply's error.
 *
 * Answers a syntax or sequence error and counts it; past the limit, the client
 * is told why and dropped rather than served indefinitely.
 */
static
enum dj_smtp_error
d_internal_smtp_fault(
    struct dj_internal_smtp_session* _session,
    unsigned int                     _code,
    const char*                      _status,
    const char*                      _text
)
{
    _session->errors += 1;

    // too many errors: the server ends the session
    if (_session->errors > D_SMTP_SERVER_ERRORS_MAX)
    {
        (void)d_internal_smtp_respond(_session,
                                      421u,
                                      "4.7.0",
                                      "Too many errors, closing connection");

        return D_SMTP_ERROR_PROTOCOL;
    }

    return d_internal_smtp_respond(_session,
                                   _code,
                                   _status,
                                   _text);
}

/**
 * @brief Sends a policy's verdict, which is not counted as a fault.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _verdict  the code, status and text.
 * @return D_SMTP_OK, or the error of a reply that could not be sent.
 *
 * Sends a verdict; refusals decided by policy are not client errors and are not
 * counted.
 */
static
enum dj_smtp_error
d_internal_smtp_refuse(
    struct dj_internal_smtp_session*       _session,
    const struct dj_internal_smtp_verdict* _verdict
)
{
    return d_internal_smtp_respond(_session,
                                   _verdict->code,
                                   _verdict->status,
                                   _verdict->text);
}

/**
 * @brief Turns a callback's answer into a verdict.
 *
 * @param[in] _code       the answer: 0 accepts; a 4yz or 5yz code refuses.
 * @param[in] _permanent  the enhanced status for a 5yz refusal.
 * @param[in] _transient  the enhanced status for a 4yz refusal.
 * @param[in] _text       the reply's text.
 * @return the verdict; for any other code, the callback's own fault, answered
 *         as a local error.
 */
static
struct dj_internal_smtp_verdict
d_internal_smtp_decide(
    unsigned int _code,
    const char*  _permanent,
    const char*  _transient,
    const char*  _text
)
{
    struct dj_internal_smtp_verdict verdict = { .code   = _code,
                                               .status = _permanent,
                                               .text   = _text };

    // a 4xx code takes the transient status, a 5xx the permanent
    if (d_smtp_code_is_transient(_code))
    {
        verdict.status = _transient;
    }
    else if ( (_code != 0) &&
              (!d_smtp_code_is_permanent(_code)) )
    {
        verdict.code   = 451u;
        verdict.status = "4.3.0";
        verdict.text   = "Local error in processing";
    }

    return verdict;
}

/**
 * @brief Appends up to three strings, NULL ones skipped.
 *
 * @param[in,out] _buffer  appended to.
 * @param[in]     _first   the first, or NULL.
 * @param[in]     _second  the second, or NULL.
 * @param[in]     _third   the third, or NULL.
 * @return D_SMTP_OK, or the buffer's error.
 *
 * Appends up to three strings; NULL ones are skipped.
 */
static
enum dj_smtp_error
d_internal_smtp_join(
    struct dj_smtp_buffer* _buffer,
    const char*            _first,
    const char*            _second,
    const char*            _third
)
{
    const char* const parts[3] = { _first, _second, _third };
    enum dj_smtp_error result   = D_SMTP_OK;

    // the parts in order, the absent ones left out
    for (size_t i = 0; ( (i < 3)               &&
                         (result == D_SMTP_OK) ); ++i)
    {
        if (parts[i])
        {
            result = d_smtp_buffer_append_text(_buffer,
                                               parts[i]);
        }
    }

    return result;
}

/**
 * @brief Ends the transaction in progress, keeping the message buffer.
 *
 * @param[in,out] _session  the session.
 *
 * Ends the transaction in progress (RSET, a new EHLO, or a finished DATA); the
 * message buffer is kept for reuse.
 */
static
void
d_internal_smtp_reset(
    struct dj_internal_smtp_session* _session
)
{
    _session->in_mail              = false;
    _session->sender[0]            = '\0';
    _session->message_length       = 0;
    _session->info.sender          = NULL;
    _session->info.recipient_count = 0;
    _session->info.eight_bit       = false;
    _session->info.utf8            = false;

    return;
}

/**
 * @brief Gives the mechanisms AUTH may use now.
 *
 * @param[in] _session  the session.
 * @return the configured mechanisms when a verifier is set and the channel is
 *         protected, or its protection explicitly waived; D_SMTP_AUTH_NONE
 *         otherwise.
 */
static
unsigned int
d_internal_smtp_auth_offer(
    const struct dj_internal_smtp_session* _session
)
{
    // AUTH only with a handler, and only under TLS unless allowed
    if ( (!_session->handler->auth) ||
         ( (!_session->info.secure) &&
           (!_session->config->allow_insecure_auth) ) )
    {
        return D_SMTP_AUTH_NONE;
    }

    return _session->config->auth_mechanisms &
           (unsigned int)(D_SMTP_AUTH_PLAIN | D_SMTP_AUTH_LOGIN);
}

/**
 * @brief Whether STARTTLS may be offered: a plaintext session with a server
 *        context.
 *
 * @param[in] _session  the session.
 * @return true if it may; false otherwise.
 */
static
bool
d_internal_smtp_can_starttls(
    const struct dj_internal_smtp_session* _session
)
{
    return ( (!_session->info.secure) &&
             (_session->config->tls != NULL) );
}

/**
 * @brief Sends the EHLO reply: a greeting line, then one line per extension
 *        offered now.
 *
 * @param[in,out] _session  the session.
 * @return D_SMTP_OK, or the error of a reply that could not be sent.
 *
 * The EHLO reply: a greeting line, then one line per extension offered now.
 */
static
enum dj_smtp_error
d_internal_smtp_ehlo(
    struct dj_internal_smtp_session* _session
)
{
    char                 storage[D_SMTP_REPLY_TEXT_MAX] = { 0 };
    struct dj_smtp_buffer text   = { .data     = storage,
                                    .capacity = sizeof(storage),
                                    .length   = 0 };
    const unsigned int   auth   = d_internal_smtp_auth_offer(_session);
    enum dj_smtp_error    result = d_internal_smtp_join(
        &text,
        _session->config->domain,
        " Hello ",
        _session->client_domain);

    if (result == D_SMTP_OK)
    {
        result = d_smtp_buffer_append_text(&text,
                                           "\nPIPELINING\nSIZE ");
    }

    if (result == D_SMTP_OK)
    {
        result = d_smtp_buffer_append_number(
                     &text,
                     _session->config->max_message_size);
    }

    if (result == D_SMTP_OK)
    {
        result = d_smtp_buffer_append_text(
                     &text,
                     "\n8BITMIME\nENHANCEDSTATUSCODES\nSMTPUTF8");
    }

    // STARTTLS, when the server can upgrade
    if ( (result == D_SMTP_OK) &&
         (d_internal_smtp_can_starttls(_session)) )
    {
        result = d_smtp_buffer_append_text(&text,
                                           "\nSTARTTLS");
    }

    // AUTH, with the mechanisms it accepts
    if ( (result == D_SMTP_OK) &&
         (auth != D_SMTP_AUTH_NONE) )
    {
        result = d_internal_smtp_join(
                     &text,
                     "\nAUTH",
                     ((auth & D_SMTP_AUTH_PLAIN) != 0u) ? " PLAIN" : NULL,
                     ((auth & D_SMTP_AUTH_LOGIN) != 0u) ? " LOGIN" : NULL);
    }

    return (result == D_SMTP_OK) ? d_internal_smtp_respond(_session,
                                                           250u,
                                                           NULL,
                                                           text.data)
                                 : result;
}

/**
 * @brief Answers EHLO and HELO, ending any transaction.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _command   the command, parsed.
 * @param[in]     _extended  whether it is EHLO.
 * @return D_SMTP_OK once the command is answered, a refusal included; or the
 *         error that ends the session: a reply that could not be sent, or one
 *         fault too many.
 *
 * EHLO and HELO. The argument is taken as one token - a domain, an address
 * literal, or whatever a misconfigured client calls itself - as long as it is
 * safe to echo. A greeting ends any transaction (RFC 5321 section 4.1.4).
 */
static
enum dj_smtp_error
d_internal_smtp_on_hello(
    struct dj_internal_smtp_session* _session,
    const struct dj_smtp_command*    _command,
    bool                             _extended
)
{
    const size_t             length   = _command->argument_length;
    const struct dj_pack_text argument = { _command->argument,
                                          length };

    // a domain argument, of a length and form SMTP accepts
    if ( (length == 0)                    ||
         (length > D_SMTP_DOMAIN_MAX)     ||
         (!d_net_line_is_clean(argument)) ||
         (memchr(_command->argument,
                 ' ',
                 length)) )
    {
        return d_internal_smtp_fault(_session,
                                     501u,
                                     "5.5.4",
                                     "Invalid domain name");
    }

    memcpy(_session->client_domain,
           _command->argument,
           length);
    _session->client_domain[length] = '\0';

    d_internal_smtp_reset(_session);
    _session->greeted  = true;
    _session->extended = _extended;

    // EHLO lists the extensions; HELO says only hello
    if (_extended)
    {
        return d_internal_smtp_ehlo(_session);
    }

    char                     storage[D_SMTP_REPLY_TEXT_MAX] = { 0 };
    struct dj_smtp_buffer    text   = { .data     = storage,
                                        .capacity = sizeof(storage),
                                        .length   = 0 };
    const enum dj_smtp_error result = d_internal_smtp_join(
        &text,
        _session->config->domain,
        " Hello ",
        _session->client_domain);

    return (result == D_SMTP_OK) ? d_internal_smtp_respond(_session,
                                                           250u,
                                                           NULL,
                                                           text.data)
                                 : result;
}

/**
 * @brief Makes TLS over the session's connection, and runs its handshake.
 *
 * @param[in,out] _session  the session.
 * @return D_SMTP_OK, the reader then reading the TLS session's view;
 *         D_SMTP_ERROR_OUT_OF_MEMORY; or the TLS failure, as SMTP's.
 *
 * Makes TLS over the session's connection from the configuration's context, a
 * server naming no one, and runs its handshake; on success the reader reads the
 * TLS session's view. A session not made holds nothing to release; one made is
 * released with the session, whatever its handshake did.
 */
static
enum dj_smtp_error
d_internal_smtp_secure(
    struct dj_internal_smtp_session* _session
)
{
    const struct dj_pack_text none   = { "",
                                        0u };
    enum dj_tls_error         status = d_tls_session_init(&_session->tls,
                                                          _session->config->tls,
                                                          _session->connection,
                                                          none);

    if (status != D_TLS_OK)
    {
        return (status == D_TLS_ERROR_OUT_OF_MEMORY)
                   ? D_SMTP_ERROR_OUT_OF_MEMORY
                   : D_SMTP_ERROR_TLS;
    }

    _session->has_tls = true;
    status            = d_tls_session_handshake(&_session->tls);

    // a failed handshake ends the session, judged with what lay beneath it
    if (status != D_TLS_OK)
    {
        const enum dj_net_error cause =
            d_tls_session_transport_error(&_session->tls);

        return d_smtp_error_from_tls(status,
                                     cause);
    }

    d_smtp_reader_init(&_session->reader,
                       &_session->tls.base);

    return D_SMTP_OK;
}

/**
 * @brief Answers STARTTLS, upgrades, and starts the session over.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _command  the command, parsed.
 * @return D_SMTP_OK once the command is answered, a refusal included; or the
 *         error that ends the session: a reply that could not be sent, or one
 *         fault too many. A failed handshake ends the session too.
 *
 * After the 220, anything the client pipelined in plaintext is discarded before
 * the handshake (CVE-2011-0411), and afterwards the session starts over:
 * nothing learnt in plaintext carries forward (RFC 3207 section 4.2). A failed
 * handshake leaves no usable channel, so it ends the session.
 */
static
enum dj_smtp_error
d_internal_smtp_on_starttls(
    struct dj_internal_smtp_session* _session,
    const struct dj_smtp_command*    _command
)
{
    // STARTTLS takes no argument
    if (_command->argument_length > 0)
    {
        return d_internal_smtp_fault(_session,
                                     501u,
                                     "5.5.4",
                                     "Syntax error, no parameters allowed");
    }

    // only after a greeting, and only once
    if ( (!_session->greeted) ||
         (_session->info.secure) )
    {
        return d_internal_smtp_fault(_session,
                                     503u,
                                     "5.5.1",
                                     "Bad sequence of commands");
    }

    // a server without a TLS context cannot upgrade
    if (!d_internal_smtp_can_starttls(_session))
    {
        return d_internal_smtp_fault(_session,
                                     502u,
                                     "5.5.1",
                                     "STARTTLS not available");
    }

    const enum dj_smtp_error ready = d_internal_smtp_respond(_session,
                                                             220u,
                                                             "2.0.0",
                                                             "Ready to start "
                                                             "TLS");

    if (ready != D_SMTP_OK)
    {
        return ready;
    }

    d_smtp_reader_discard(&_session->reader);

    const enum dj_smtp_error upgraded = d_internal_smtp_secure(_session);

    if (upgraded != D_SMTP_OK)
    {
        return upgraded;
    }

    d_internal_smtp_reset(_session);
    _session->greeted          = false;
    _session->extended         = false;
    _session->client_domain[0] = '\0';
    _session->user[0]          = '\0';
    _session->info.user        = NULL;
    _session->info.secure      = true;

    return D_SMTP_OK;
}

/**
 * @brief Decodes one SASL response.
 *
 * @param[in]     _text    the response.
 * @param[in]     _length  its length.
 * @param[in,out] _buffer  takes the decoded bytes.
 * @return D_SMTP_OK, "=" an empty response; D_SMTP_ERROR_AUTH for "*", a
 *         cancel; or the base64 decoding's error.
 *
 * One SASL response: "*" cancels (reported as D_SMTP_ERROR_AUTH), "=" is an
 * empty initial response (RFC 4954 section 4), and anything else is base64.
 */
static
enum dj_smtp_error
d_internal_smtp_sasl_decode(
    const char*            _text,
    size_t                 _length,
    struct dj_smtp_buffer* _buffer
)
{
    // "*" cancels the exchange
    if ( (_length == 1) &&
         (_text[0] == '*') )
    {
        return D_SMTP_ERROR_AUTH;
    }

    // "=" is an empty response
    if ( (_length == 1) &&
         (_text[0] == '=') )
    {
        return D_SMTP_OK;
    }

    return d_smtp_buffer_append_from_base64(_buffer,
                                            _text,
                                            _length);
}

/**
 * @brief Sends a 334 challenge, and decodes the client's response.
 *
 * @param[in,out] _session    the session.
 * @param[in]     _challenge  the challenge, in base64.
 * @param[in,out] _buffer     takes the decoded response.
 * @return D_SMTP_OK; D_SMTP_ERROR_PROTOCOL for a response line too long; the
 *         decoding's error; or the reply's or the read's.
 *
 * Sends a 334 challenge and decodes the client's response.
 */
static
enum dj_smtp_error
d_internal_smtp_sasl_read(
    struct dj_internal_smtp_session* _session,
    const char*                      _challenge,
    struct dj_smtp_buffer*           _buffer
)
{
    size_t                  length = 0;
    const enum dj_smtp_error asked  = d_internal_smtp_respond(_session,
                                                              334u,
                                                              NULL,
                                                              _challenge);

    if (asked != D_SMTP_OK)
    {
        return asked;
    }

    const enum dj_smtp_error read = d_smtp_reader_line(&_session->reader,
                                                       _session->line,
                                                       sizeof(_session->line),
                                                       &length);

    // an overlong response cannot be decoded, but the stream is still in step
    if (read != D_SMTP_OK)
    {
        return (read == D_SMTP_ERROR_LINE_TOO_LONG) ? D_SMTP_ERROR_PROTOCOL
                                                    : read;
    }

    return d_internal_smtp_sasl_decode(_session->line,
                                       length,
                                       _buffer);
}

/**
 * @brief Judges a failed SASL exchange.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _result   the exchange's failure.
 * @return `_result` for a failed connection, which ends the session; else the
 *         fault's answer to a cancelled or undecodable response, which ends the
 *         exchange alone.
 *
 * A cancelled or undecodable response ends the exchange, not the session; a
 * connection that failed ends it, whatever it reported - a TLS record that
 * broke TLS reads as PROTOCOL too - which the cause the reader kept tells.
 */
static
enum dj_smtp_error
d_internal_smtp_sasl_failure(
    struct dj_internal_smtp_session* _session,
    enum dj_smtp_error               _result
)
{
    // the connection failed: there is no exchange left to end
    if (_session->reader.net_error != D_NET_OK)
    {
        return _result;
    }

    if (_result == D_SMTP_ERROR_AUTH)
    {
        return d_internal_smtp_fault(_session,
                                     501u,
                                     "5.7.0",
                                     "Authentication cancelled");
    }

    if ( (_result == D_SMTP_ERROR_PROTOCOL) ||
         (_result == D_SMTP_ERROR_LINE_TOO_LONG) )
    {
        return d_internal_smtp_fault(_session,
                                     501u,
                                     "5.5.2",
                                     "Cannot decode response");
    }

    return _result;
}

/**
 * @brief Asks the handler to authenticate, records the identity, and counts a
 *        refusal as a fault.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _user     the user.
 * @param[in]     _secret   the secret.
 * @return D_SMTP_OK once the command is answered, a refusal included; or the
 *         error that ends the session: a reply that could not be sent, or one
 *         fault too many.
 *
 * Asks the handler, records the identity on success, and counts a refusal as an
 * error so that password guessing ends in a dropped connection.
 */
static
enum dj_smtp_error
d_internal_smtp_verify(
    struct dj_internal_smtp_session* _session,
    const char*                      _user,
    const char*                      _secret
)
{
    const struct dj_smtp_server_handler* handler = _session->handler;
    const size_t                        length  = strlen(_user);
    const struct dj_pack_text            user    = { _user,
                                                    length };

    // a user name that fits, and credentials the handler accepts
    if ( (length == 0)                      ||
         (length >= sizeof(_session->user)) ||
         (!d_net_line_is_clean(user))       ||
         (!handler->auth(handler->context,
                         _user,
                         _secret)) )
    {
        return d_internal_smtp_fault(_session,
                                     535u,
                                     "5.7.8",
                                     "Authentication credentials invalid");
    }

    memcpy(_session->user,
           _user,
           length + 1u);
    _session->info.user = _session->user;

    return d_internal_smtp_respond(_session,
                                   235u,
                                   "2.7.0",
                                   "Authentication successful");
}

/**
 * @brief Splits a decoded PLAIN message, and verifies it.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _decoded  "authzid NUL authcid NUL password".
 * @return D_SMTP_OK once the command is answered, a refusal included; or the
 *         error that ends the session: a reply that could not be sent, or one
 *         fault too many. An authorization identity other than empty or the
 *         user is refused.
 *
 * Splits a decoded PLAIN message, "authzid NUL authcid NUL password". Proxy
 * authorization is not supported, so an authorization identity must be empty or
 * equal to the user.
 */
static
enum dj_smtp_error
d_internal_smtp_plain_check(
    struct dj_internal_smtp_session* _session,
    const struct dj_smtp_buffer*     _decoded
)
{
    const char* data   = _decoded->data;
    const char* end    = data + _decoded->length;
    const char* first  = memchr(data,
                                '\0',
                                _decoded->length);
    const char* second = (first) ? memchr(first + 1,
                                          '\0',
                                          (size_t)(end - first - 1))
                                 : NULL;

    // PLAIN's three fields: two NULs, and no third
    if ( (!second) ||
         (memchr(second + 1,
                 '\0',
                 (size_t)(end - second - 1))) )
    {
        return d_internal_smtp_fault(_session,
                                     501u,
                                     "5.5.2",
                                     "Malformed PLAIN response");
    }

    // an authorization identity, when given, must be the user's own
    if ( (first != data) &&
         (strcmp(data,
                 first + 1) != 0) )
    {
        return d_internal_smtp_fault(_session,
                                     535u,
                                     "5.7.8",
                                     "Authorization identity refused");
    }

    return d_internal_smtp_verify(_session,
                                  first + 1,
                                  second + 1);
}

/**
 * @brief Runs PLAIN, with an initial response or after an empty challenge.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _initial  the initial response, or NULL.
 * @param[in]     _length   its length.
 * @return D_SMTP_OK once the command is answered, a refusal included; or the
 *         error that ends the session: a reply that could not be sent, or one
 *         fault too many.
 *
 * PLAIN, with the message as the initial response or, failing that, after an
 * empty challenge.
 */
static
enum dj_smtp_error
d_internal_smtp_auth_plain(
    struct dj_internal_smtp_session* _session,
    const char*                      _initial,
    size_t                           _length
)
{
    char                 storage[D_SMTP_LINE_MAX] = { 0 };
    struct dj_smtp_buffer decoded = { .data     = storage,
                                     .capacity = sizeof(storage),
                                     .length   = 0 };
    enum dj_smtp_error    result  = (_initial)
                                   ? d_internal_smtp_sasl_decode(_initial,
                                                                 _length,
                                                                 &decoded)
                                   : d_internal_smtp_sasl_read(_session,
                                                               "",
                                                               &decoded);

    result = (result == D_SMTP_OK)
             ? d_internal_smtp_plain_check(_session,
                                           &decoded)
             : d_internal_smtp_sasl_failure(_session,
                                            result);

    d_net_wipe(storage,
               sizeof(storage));

    return result;
}

/**
 * @brief Runs LOGIN: the user, then the password.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _initial  the user as an initial response, or NULL.
 * @param[in]     _length   its length.
 * @return D_SMTP_OK once the command is answered, a refusal included; or the
 *         error that ends the session: a reply that could not be sent, or one
 *         fault too many.
 *
 * LOGIN: the user (possibly as an initial response), then the password, each
 * prompted with the traditional base64 of "Username:" and "Password:".
 */
static
enum dj_smtp_error
d_internal_smtp_auth_login(
    struct dj_internal_smtp_session* _session,
    const char*                      _initial,
    size_t                           _length
)
{
    char                 user_storage[D_INTERNAL_SMTP_USER_MAX] = { 0 };
    char                 secret_storage[D_SMTP_LINE_MAX]        = { 0 };
    struct dj_smtp_buffer user   = { .data     = user_storage,
                                    .capacity = sizeof(user_storage),
                                    .length   = 0 };
    struct dj_smtp_buffer secret = { .data     = secret_storage,
                                    .capacity = sizeof(secret_storage),
                                    .length   = 0 };
    enum dj_smtp_error    result = (_initial)
                                  ? d_internal_smtp_sasl_decode(_initial,
                                                                _length,
                                                                &user)
                                  : d_internal_smtp_sasl_read(_session,
                                                              "VXNlcm5hbWU6",
                                                              &user);

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_sasl_read(_session,
                                           "UGFzc3dvcmQ6",
                                           &secret);
    }

    if (result != D_SMTP_OK)
    {
        result = d_internal_smtp_sasl_failure(_session,
                                              result);
    }
    else if ( (strlen(user.data) != user.length) ||
              (strlen(secret.data) != secret.length) )
    {
        result = d_internal_smtp_fault(_session,
                                       501u,
                                       "5.5.2",
                                       "Malformed LOGIN response");
    }
    else
    {
        result = d_internal_smtp_verify(_session,
                                        user.data,
                                        secret.data);
    }

    d_net_wipe(secret_storage,
               sizeof(secret_storage));

    return result;
}

/**
 * @brief Answers AUTH.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _command  the command, parsed.
 * @return D_SMTP_OK once the command is answered, a refusal included; or the
 *         error that ends the session: a reply that could not be sent, or one
 *         fault too many.
 *
 * AUTH follows EHLO, precedes any transaction, and succeeds once (RFC 4954
 * section 4). Offered only over TLS unless waived; asked for anyway, it draws
 * 538, the code RFC 4954 reserves for "encryption required".
 */
static
enum dj_smtp_error
d_internal_smtp_on_auth(
    struct dj_internal_smtp_session* _session,
    const struct dj_smtp_command*    _command
)
{
    const unsigned int offered = d_internal_smtp_auth_offer(_session);
    const char*        text    = _command->argument;
    const size_t       length  = _command->argument_length;
    size_t             name    = 0;

    // AUTH after EHLO, outside a transaction, and only once
    if ( (!_session->extended) ||
         (_session->in_mail)   ||
         (_session->info.user) )
    {
        return d_internal_smtp_fault(_session,
                                     503u,
                                     "5.5.1",
                                     "Bad sequence of commands");
    }

    // a server without an auth handler takes no AUTH
    if (!_session->handler->auth)
    {
        return d_internal_smtp_fault(_session,
                                     502u,
                                     "5.5.1",
                                     "AUTH not available");
    }

    if (offered == D_SMTP_AUTH_NONE)
    {
        return d_internal_smtp_fault(_session,
                                     538u,
                                     "5.7.11",
                                     "Encryption required for requested "
                                     "authentication mechanism");
    }

    // the mechanism's name runs to the first space
    while ( (name < length) &&
            (text[name] != ' ') )
    {
        ++name;
    }

    const unsigned int mechanism = (unsigned int)d_smtp_auth_from_name(text,
                                                                       name);
    const char*        initial   = (name < length) ? text + name + 1 : NULL;
    const size_t       rest      = (name < length) ? length - name - 1 : 0;

    // a mechanism the server did not offer
    if ((mechanism & offered) == 0u)
    {
        return d_internal_smtp_fault(_session,
                                     504u,
                                     "5.5.4",
                                     "Unrecognized authentication type");
    }

    return (mechanism == D_SMTP_AUTH_PLAIN)
           ? d_internal_smtp_auth_plain(_session,
                                        initial,
                                        rest)
           : d_internal_smtp_auth_login(_session,
                                        initial,
                                        rest);
}

/**
 * @brief Reads SIZE's value (RFC 1870): one or more decimal digits.
 *
 * @param[in]  _value     the value.
 * @param[in]  _size      its length.
 * @param[out] _declared  the size.
 * @return true if read; false for anything else, and for a size past SIZE_MAX.
 */
static
bool
d_internal_smtp_size_declared(
    const char* _value,
    size_t      _size,
    size_t*     _declared
)
{
    size_t declared = 0;

    for (size_t i = 0; i < _size; ++i)
    {
        // a digit, and room for another
        if ( (!d_net_ascii_is_digit(_value[i])) ||
             (declared > (SIZE_MAX - 9u) / 10u) )
        {
            return false;
        }

        declared = (declared * 10u) + (size_t)(_value[i] - '0');
    }

    *_declared = declared;

    return (_size > 0);
}

/**
 * @brief Reads BODY's value (RFC 6152): 8BITMIME, which the session records, or
 *        7BIT.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _value    the value.
 * @param[in]     _size     its length.
 * @return true for either; false for any other body type.
 */
static
bool
d_internal_smtp_body_declared(
    struct dj_internal_smtp_session* _session,
    const char*                      _value,
    size_t                           _size
)
{
    const struct dj_pack_text value = { _value,
                                       _size };

    _session->info.eight_bit = d_net_ascii_ieq_cstr(value,
                                                    "8BITMIME");

    return ( (_session->info.eight_bit) ||
             (d_net_ascii_ieq_cstr(value,
                                   "7BIT")) );
}

/**
 * @brief Judges one MAIL parameter.
 *
 * @param[in,out] _session    the session.
 * @param[in]     _parameter  the parameter.
 * @return the verdict: code 0 to accept it.
 *
 * Every parameter belongs to an extension, so none is valid after HELO; SIZE is
 * checked against the limit here, before any data is sent (RFC 1870).
 */
static
struct dj_internal_smtp_verdict
d_internal_smtp_mail_parameter(
    struct dj_internal_smtp_session* _session,
    const struct dj_smtp_parameter*  _parameter
)
{
    const struct dj_internal_smtp_verdict accepted = { 0u, NULL, NULL };
    const struct dj_internal_smtp_verdict unknown  = { 555u,
                                                      "5.5.4",
                                                      "Unsupported MAIL "
                                                      "parameter" };
    const struct dj_pack_text keyword = { _parameter->keyword,
                                         _parameter->keyword_length };
    const char*              value   = _parameter->value;
    const size_t             size    = _parameter->value_length;

    // HELO's session takes no parameters
    if (!_session->extended)
    {
        return unknown;
    }

    // BODY= declares 7BIT or 8BITMIME
    if ( (value) &&
         (d_net_ascii_ieq_cstr(keyword,
                               "BODY")) )
    {
        return (d_internal_smtp_body_declared(_session,
                                              value,
                                              size)) ? accepted
                                                     : unknown;
    }

    // SMTPUTF8 marks the transaction as UTF-8
    if ( (!value) &&
         (d_net_ascii_ieq_cstr(keyword,
                               "SMTPUTF8")) )
    {
        _session->info.utf8 = true;

        return accepted;
    }

    if ( (!value) ||
         (!d_net_ascii_ieq_cstr(keyword,
                                "SIZE")) )
    {
        return unknown;
    }

    size_t declared = 0;

    // a SIZE that is not a number
    if (!d_internal_smtp_size_declared(value,
                                       size,
                                       &declared))
    {
        return unknown;
    }

    // a declared size past the limit is refused before the body
    if (declared > _session->config->max_message_size)
    {
        const struct dj_internal_smtp_verdict oversize =
            { 552u,
              "5.3.4",
              "Message size exceeds fixed maximum message size" };

        return oversize;
    }

    return accepted;
}

/**
 * @brief Judges MAIL: its parameters, its sender, then the handler's decision.
 *
 * @param[in,out] _session  the session, which keeps the sender.
 * @param[in]     _path     the reverse-path; null is legal, anything else a
 *                          mailbox.
 * @return the verdict: code 0 accepts the lot.
 */
static
struct dj_internal_smtp_verdict
d_internal_smtp_mail_sender(
    struct dj_internal_smtp_session* _session,
    const struct dj_smtp_path*       _path
)
{
    const char*             cursor    = _path->parameters;
    const char*             end       = (cursor) ? cursor +
                                                   _path->parameters_length
                                                 : NULL;
    struct dj_smtp_parameter parameter = { .keyword = NULL };
    struct dj_internal_smtp_verdict verdict = { 0u, NULL, NULL };

    while ( (verdict.code == 0) &&
            (cursor) &&
            (d_smtp_parameter_next(&cursor,
                                   end,
                                   &parameter)) )
    {
        verdict = d_internal_smtp_mail_parameter(_session,
                                                 &parameter);
    }

    // the null reverse-path is legal; anything else must be a mailbox
    if ( (verdict.code == 0)         &&
         (_path->address_length > 0) &&
         (!d_smtp_address_is_valid(_path->address,
                                   _path->address_length,
                                   _session->info.utf8)) )
    {
        verdict.code   = 553u;
        verdict.status = "5.1.7";
        verdict.text   = "Bad sender address syntax";
    }

    if (verdict.code != 0)
    {
        return verdict;
    }

    const struct dj_smtp_server_handler* handler = _session->handler;

    memcpy(_session->sender,
           _path->address,
           _path->address_length);
    _session->sender[_path->address_length] = '\0';

    return d_internal_smtp_decide(
               (handler->mail) ? handler->mail(handler->context,
                                               &_session->info,
                                               _session->sender)
                               : 0u,
               "5.7.1",
               "4.7.1",
               "Sender rejected");
}

/**
 * @brief Answers MAIL FROM.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _command  the command, parsed.
 * @return D_SMTP_OK once the command is answered, a refusal included; or the
 *         error that ends the session: a reply that could not be sent, or one
 *         fault too many.
 *
 * MAIL FROM: sequencing and policy first, then syntax, parameters, the sender
 * itself, and finally the handler's decision.
 */
static
enum dj_smtp_error
d_internal_smtp_on_mail(
    struct dj_internal_smtp_session* _session,
    const struct dj_smtp_command*    _command
)
{
    const struct dj_smtp_server_config* config = _session->config;
    struct dj_smtp_path                 path   = { .address = NULL };

    // MAIL only after a greeting, outside a transaction
    if ( (!_session->greeted) ||
         (_session->in_mail) )
    {
        return d_internal_smtp_fault(_session,
                                     503u,
                                     "5.5.1",
                                     "Bad sequence of commands");
    }

    // a server that requires TLS or AUTH has it before MAIL
    if ( ( (config->require_tls) &&
           (!_session->info.secure) ) ||
         ( (config->require_auth) &&
           (!_session->info.user) ) )
    {
        return d_internal_smtp_fault(_session,
                                     530u,
                                     "5.7.0",
                                     (config->require_tls &&
                                      !_session->info.secure)
                                     ? "Must issue a STARTTLS command first"
                                     : "Authentication required");
    }

    if (d_smtp_path_parse(_command->argument,
                          _command->argument_length,
                          "FROM:",
                          &path) != D_SMTP_OK)
    {
        return d_internal_smtp_fault(_session,
                                     501u,
                                     "5.5.4",
                                     "Syntax: MAIL FROM:<address>");
    }

    d_internal_smtp_reset(_session);

    const struct dj_internal_smtp_verdict verdict =
        d_internal_smtp_mail_sender(_session,
                                    &path);

    // a refused parameter ends the transaction before it starts
    if (verdict.code != 0)
    {
        d_internal_smtp_reset(_session);

        return d_internal_smtp_refuse(_session,
                                      &verdict);
    }

    _session->in_mail     = true;
    _session->info.sender = _session->sender;

    return d_internal_smtp_respond(_session,
                                   250u,
                                   "2.1.0",
                                   "Sender OK");
}

/**
 * @brief Whether a recipient is a mailbox, or the bare "postmaster" every
 *        server must accept (RFC 5321, section 4.5.1).
 *
 * @param[in] _session  the session.
 * @param[in] _path     the forward-path.
 * @return true if it is; false otherwise.
 */
static
bool
d_internal_smtp_recipient_valid(
    const struct dj_internal_smtp_session* _session,
    const struct dj_smtp_path*             _path
)
{
    const struct dj_pack_text address = { _path->address,
                                         _path->address_length };

    return ( (d_net_ascii_ieq_cstr(address,
                                   "postmaster")) ||
             (d_smtp_address_is_valid(_path->address,
                                      _path->address_length,
                                      _session->info.utf8)) );
}

/**
 * @brief Puts a valid recipient to the handler, and adds it on acceptance.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _path     the recipient.
 * @return D_SMTP_OK, or the error of a reply that could not be sent.
 *
 * A valid recipient within the limit: copied into the next slot, put to the
 * handler, and on its acceptance added to the transaction.
 */
static
enum dj_smtp_error
d_internal_smtp_add_recipient(
    struct dj_internal_smtp_session* _session,
    const struct dj_smtp_path*       _path
)
{
    const size_t count = _session->info.recipient_count;
    char* const  slot  = _session->recipient_storage +
                         (count * D_SMTP_PATH_MAX);

    memcpy(slot,
           _path->address,
           _path->address_length);
    slot[_path->address_length] = '\0';

    const struct dj_smtp_server_handler*  handler = _session->handler;
    const struct dj_internal_smtp_verdict verdict = d_internal_smtp_decide(
        (handler->rcpt) ? handler->rcpt(handler->context,
                                        &_session->info,
                                        slot)
                        : 0u,
        "5.1.1",
        "4.2.1",
        "Recipient rejected");

    if (verdict.code != 0)
    {
        return d_internal_smtp_refuse(_session,
                                      &verdict);
    }

    _session->recipient_list[count] = slot;
    _session->info.recipient_count  = count + 1u;

    return d_internal_smtp_respond(_session,
                                   250u,
                                   "2.1.5",
                                   "Recipient OK");
}

/**
 * @brief Answers RCPT TO.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _command  the command, parsed.
 * @return D_SMTP_OK once the command is answered, a refusal included; or the
 *         error that ends the session: a reply that could not be sent, or one
 *         fault too many.
 *
 * RCPT TO: no RCPT parameters are offered (DSN is not advertised), and the
 * recipient limit answers 452, which tells the client to retry the rest in a
 * later transaction (RFC 5321 section 4.5.3.1.10).
 */
static
enum dj_smtp_error
d_internal_smtp_on_rcpt(
    struct dj_internal_smtp_session* _session,
    const struct dj_smtp_command*    _command
)
{
    struct dj_smtp_path path = { .address = NULL };

    // RCPT only within a transaction
    if (!_session->in_mail)
    {
        return d_internal_smtp_fault(_session,
                                     503u,
                                     "5.5.1",
                                     "Need MAIL before RCPT");
    }

    if ( (d_smtp_path_parse(_command->argument,
                            _command->argument_length,
                            "TO:",
                            &path) != D_SMTP_OK) ||
         (path.parameters) )
    {
        return d_internal_smtp_fault(_session,
                                     501u,
                                     "5.5.4",
                                     "Syntax: RCPT TO:<address>");
    }

    // postmaster, or an address valid as the transaction allows (UTF-8 or
    // not)
    if (!d_internal_smtp_recipient_valid(_session,
                                         &path))
    {
        return d_internal_smtp_fault(_session,
                                     553u,
                                     "5.1.3",
                                     "Bad recipient address syntax");
    }

    const size_t count = _session->info.recipient_count;

    // no more recipients than the server takes
    if (count >= _session->config->max_recipients)
    {
        return d_internal_smtp_respond(_session,
                                       452u,
                                       "4.5.3",
                                       "Too many recipients");
    }

    return d_internal_smtp_add_recipient(_session,
                                         &path);
}

/**
 * @brief Grows the message buffer by doubling, never past what the size limit
 *        can use.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _capacity  the room needed.
 * @return true if there is room; false when memory runs out.
 *
 * So a session holds memory in proportion to what it received.
 */
static
bool
d_internal_smtp_reserve(
    struct dj_internal_smtp_session* _session,
    size_t                           _capacity
)
{
    // room enough already
    if (_capacity <= _session->message_capacity)
    {
        return true;
    }

    const size_t ceiling = _session->config->max_message_size + 1u;
    size_t       grown   = (_session->message_capacity > 0)
                           ? _session->message_capacity
                           : D_INTERNAL_SMTP_MESSAGE_START;

    // doubling until it fits
    while (grown < _capacity)
    {
        grown = (grown > SIZE_MAX / 2u) ? _capacity : grown * 2u;
    }

    // never past the message limit, when that still fits
    if ( (ceiling >= _capacity) &&
         (grown > ceiling) )
    {
        grown = ceiling;
    }

    char* resized = realloc(_session->message,
                            grown);

    if (!resized)
    {
        return false;
    }

    _session->message          = resized;
    _session->message_capacity = grown;

    return true;
}

/**
 * @brief Appends one data line and its CRLF.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _payload  the line, unstuffed.
 * @param[in]     _length   its length.
 * @param[in,out] _intake   what the data so far amounts to.
 *
 * Line endings are normalized: a line that arrived with a bare LF is stored
 * with CRLF like any other.
 */
static
void
d_internal_smtp_store(
    struct dj_internal_smtp_session* _session,
    const char*                      _payload,
    size_t                           _length,
    struct dj_internal_smtp_intake*  _intake
)
{
    const size_t needed = _session->message_length + _length + 2u;

    // a body already refused is read through, not kept
    if ( (_intake->oversize) ||
         (_intake->overlong) ||
         (_intake->no_memory) )
    {
        return;
    }

    // past the limit: refused at the end, not stored
    if (needed > _session->config->max_message_size)
    {
        _intake->oversize = true;

        return;
    }

    if (!d_internal_smtp_reserve(_session,
                                 needed + 1u))
    {
        _intake->no_memory = true;

        return;
    }

    char* cursor = _session->message + _session->message_length;

    if (_length > 0)
    {
        memcpy(cursor,
               _payload,
               _length);
    }

    cursor[_length]          = '\r';
    cursor[_length + 1u]     = '\n';
    cursor[_length + 2u]     = '\0';
    _session->message_length = needed;

    return;
}

/**
 * @brief Reads message data up to the end marker.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _intake   the data and what limits it broke.
 * @return D_SMTP_OK at the marker, or the read's error.
 *
 * Reads message data up to the end marker. Only a "." line terminated by CRLF
 * and preceded by a CRLF ends the data; a dot framed by a bare LF is content.
 * That removes the disagreement between servers that SMTP smuggling exploits.
 */
static
enum dj_smtp_error
d_internal_smtp_receive(
    struct dj_internal_smtp_session* _session,
    struct dj_internal_smtp_intake*  _intake
)
{
    bool previous_crlf = true;

    for (;;)
    {
        size_t                  length = 0;
        const char*             data   = NULL;
        size_t                  size   = 0;
        const enum dj_smtp_error read   = d_smtp_reader_line(
                                             &_session->reader,
                                             _session->line,
                                             sizeof(_session->line),
                                             &length);

        if ( (read != D_SMTP_OK) &&
             (read != D_SMTP_ERROR_LINE_TOO_LONG) )
        {
            return read;
        }

        const bool marker = d_smtp_data_unstuff(_session->line,
                                                length,
                                                &data,
                                                &size);

        // the end marker, on a line of its own after CRLF
        if ( (read == D_SMTP_OK)       &&
             (marker)                  &&
             (previous_crlf)           &&
             (_session->reader.crlf) )
        {
            return D_SMTP_OK;
        }

        // a line too long spoils the message, read through to its end
        if (read == D_SMTP_ERROR_LINE_TOO_LONG)
        {
            _intake->overlong = true;
        }

        // a loosely framed marker is stored as the content it is
        d_internal_smtp_store(_session,
                              (marker) ? _session->line : data,
                              (marker) ? length : size,
                              _intake);

        previous_crlf = _session->reader.crlf;
    }
}

/**
 * @brief Gives the verdict on received data: limits first, then the handler.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _intake   what the data amounted to.
 * @return the verdict.
 */
static
struct dj_internal_smtp_verdict
d_internal_smtp_judge(
    struct dj_internal_smtp_session*      _session,
    const struct dj_internal_smtp_intake* _intake
)
{
    const struct dj_smtp_server_handler* handler = _session->handler;

    if (_intake->oversize)
    {
        const struct dj_internal_smtp_verdict oversize =
            { 552u,
              "5.3.4",
              "Message size exceeds fixed maximum message size" };

        return oversize;
    }

    if ( (_intake->overlong) ||
         (_intake->no_memory) )
    {
        const struct dj_internal_smtp_verdict failed =
            (_intake->overlong)
            ? (struct dj_internal_smtp_verdict){ 500u, "5.5.2",
                                                "Line too long" }
            : (struct dj_internal_smtp_verdict){ 452u, "4.3.1",
                                                "Insufficient system storage" };

        return failed;
    }

    return d_internal_smtp_decide(
               (handler->message)
               ? handler->message(handler->context,
                                  &_session->info,
                                  (_session->message) ? _session->message : "",
                                  _session->message_length)
               : 0u,
               "5.6.0",
               "4.3.0",
               "Message rejected");
}

/**
 * @brief Sends LMTP's final replies, one for each recipient accepted, in order.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _intake   the data and what limits it broke.
 * @return D_SMTP_OK, or the error of a reply that could not be sent.
 *
 * LMTP's final replies: one for each recipient accepted, in the order of their
 * RCPTs, each sent as it is decided (RFC 2033 section 5). A limit the data
 * broke refuses every recipient alike; otherwise the handler's `deliver`
 * decides each, or, without one, its `message` decides once for all.
 */
static
enum dj_smtp_error
d_internal_smtp_deliveries(
    struct dj_internal_smtp_session*      _session,
    const struct dj_internal_smtp_intake* _intake
)
{
    const struct dj_smtp_server_handler* handler = _session->handler;
    const bool                          each    =
        ( (handler->deliver)    &&
          (!_intake->oversize)  &&
          (!_intake->overlong)  &&
          (!_intake->no_memory) );
    const struct dj_internal_smtp_verdict shared = (each)
        ? (struct dj_internal_smtp_verdict){ 0u, NULL, NULL }
        : d_internal_smtp_judge(_session,
                                _intake);
    enum dj_smtp_error result = D_SMTP_OK;

    for (size_t at = 0u;
         ( (result == D_SMTP_OK) &&
           (at < _session->info.recipient_count) );
         ++at)
    {
        const struct dj_internal_smtp_verdict verdict = (each)
            ? d_internal_smtp_decide(
                  handler->deliver(handler->context,
                                   &_session->info,
                                   at,
                                   _session->info.recipients[at],
                                   (_session->message) ? _session->message
                                                       : "",
                                   _session->message_length),
                  "5.6.0",
                  "4.3.0",
                  "Message rejected")
            : shared;

        result = (verdict.code != 0) ? d_internal_smtp_refuse(_session,
                                                              &verdict)
                                     : d_internal_smtp_respond(
                                           _session,
                                           250u,
                                           "2.0.0",
                                           "Message accepted");
    }

    return result;
}

/**
 * @brief Answers DATA, reads the message, and sends the final replies.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _command  the command, parsed.
 * @return D_SMTP_OK once the command is answered, a refusal included; or the
 *         error that ends the session: a reply that could not be sent, or one
 *         fault too many.
 *
 * DATA with no recipient accepted draws 554, the reply RFC 2920 requires so
 * that a pipelining client which already sent DATA knows no data should follow;
 * LMTP's is 503 (RFC 2033 section 4.2). The transaction ends with the final
 * replies, whatever they are.
 */
static
enum dj_smtp_error
d_internal_smtp_on_data(
    struct dj_internal_smtp_session* _session,
    const struct dj_smtp_command*    _command
)
{
    struct dj_internal_smtp_intake intake = { .oversize  = false,
                                             .overlong  = false,
                                             .no_memory = false };

    if (_command->argument_length > 0)
    {
        return d_internal_smtp_fault(_session,
                                     501u,
                                     "5.5.4",
                                     "Syntax error, no parameters allowed");
    }

    if (!_session->in_mail)
    {
        return d_internal_smtp_fault(_session,
                                     503u,
                                     "5.5.1",
                                     "Need MAIL before DATA");
    }

    if (_session->info.recipient_count == 0)
    {
        return d_internal_smtp_respond(
                   _session,
                   (_session->config->dialect == D_SMTP_DIALECT_LMTP) ? 503u
                                                                      : 554u,
                   "5.5.1",
                   "No valid recipients");
    }

    enum dj_smtp_error result = d_internal_smtp_respond(
                                   _session,
                                   354u,
                                   NULL,
                                   "Start mail input; end with <CRLF>.<CRLF>");

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_receive(_session,
                                         &intake);
    }

    if (result != D_SMTP_OK)
    {
        return result;
    }

    // LMTP: a reply for each recipient, before the transaction ends
    if (_session->config->dialect == D_SMTP_DIALECT_LMTP)
    {
        result = d_internal_smtp_deliveries(_session,
                                            &intake);
        d_internal_smtp_reset(_session);

        return result;
    }

    const struct dj_internal_smtp_verdict verdict = d_internal_smtp_judge(
                                                       _session,
                                                       &intake);

    d_internal_smtp_reset(_session);

    return (verdict.code != 0) ? d_internal_smtp_refuse(_session,
                                                        &verdict)
                               : d_internal_smtp_respond(_session,
                                                         250u,
                                                         "2.0.0",
                                                         "Message accepted");
}

/**
 * @brief Runs one command, by verb.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _command  the command, parsed.
 * @return D_SMTP_OK once the command is answered, a refusal included; or the
 *         error that ends the session: a reply that could not be sent, or one
 *         fault too many.
 *
 * One command, by verb. VRFY answers 252 - "cannot verify, but will try" - as
 * RFC 5321 section 3.5.3 recommends for a server that does not disclose its
 * users. LMTP's greeting is LHLO alone: EHLO and HELO are refused, never with a
 * positive reply (RFC 2033 section 4.1), and SMTP knows no LHLO.
 *
 * It runs past 100 lines because it is the dispatch, one branch for each verb,
 * as the guides allow.
 */
static
enum dj_smtp_error
d_internal_smtp_dispatch(
    struct dj_internal_smtp_session* _session,
    const struct dj_smtp_command*    _command
)
{
    const bool lmtp = (_session->config->dialect == D_SMTP_DIALECT_LMTP);

    switch (_command->verb)
    {
        case D_SMTP_VERB_EHLO:
        case D_SMTP_VERB_HELO:

            // an LMTP server takes LHLO alone
            if (lmtp)
            {
                return d_internal_smtp_fault(_session,
                                             500u,
                                             "5.5.1",
                                             "This is LMTP: say LHLO");
            }

            return d_internal_smtp_on_hello(_session,
                                            _command,
                                            (_command->verb ==
                                             D_SMTP_VERB_EHLO));

        case D_SMTP_VERB_LHLO:
            if (lmtp)
            {
                return d_internal_smtp_on_hello(_session,
                                                _command,
                                                true);
            }

            break;

        case D_SMTP_VERB_STARTTLS:
            return d_internal_smtp_on_starttls(_session,
                                               _command);

        case D_SMTP_VERB_AUTH:
            return d_internal_smtp_on_auth(_session,
                                           _command);

        case D_SMTP_VERB_MAIL:
            return d_internal_smtp_on_mail(_session,
                                           _command);

        case D_SMTP_VERB_RCPT:
            return d_internal_smtp_on_rcpt(_session,
                                           _command);

        case D_SMTP_VERB_DATA:
            return d_internal_smtp_on_data(_session,
                                           _command);

        case D_SMTP_VERB_RSET:
            d_internal_smtp_reset(_session);

            return d_internal_smtp_respond(_session,
                                           250u,
                                           "2.0.0",
                                           "Reset state");

        case D_SMTP_VERB_NOOP:
            return d_internal_smtp_respond(_session,
                                           250u,
                                           "2.0.0",
                                           "OK");

        case D_SMTP_VERB_QUIT:
            _session->quit = true;

            return d_internal_smtp_respond(_session,
                                           221u,
                                           "2.0.0",
                                           "Closing connection");

        case D_SMTP_VERB_VRFY:
            return d_internal_smtp_respond(_session,
                                           252u,
                                           "2.5.0",
                                           "Cannot VRFY user, but will "
                                           "accept message");

        case D_SMTP_VERB_HELP:
            return d_internal_smtp_respond(_session,
                                           214u,
                                           "2.0.0",
                                           (lmtp) ? "See RFC 2033"
                                                  : "See RFC 5321");

        case D_SMTP_VERB_UNKNOWN:
        default:
            break;
    }

    return d_internal_smtp_fault(_session,
                                 500u,
                                 "5.5.2",
                                 "Command not recognized");
}

/**
 * @brief Reads and runs one command.
 *
 * @param[in,out] _session  the session.
 * @return D_SMTP_OK once the command is answered, a refusal included; or the
 *         error that ends the session: a reply that could not be sent, or one
 *         fault too many, or the read's error, an idle client told why first.
 *
 * Reads and runs one command. An idle client is told why before it is dropped
 * (RFC 5321 section 4.5.3.2).
 */
static
enum dj_smtp_error
d_internal_smtp_next(
    struct dj_internal_smtp_session* _session
)
{
    size_t                  length  = 0;
    struct dj_smtp_command   command = { .verb = D_SMTP_VERB_UNKNOWN };
    const enum dj_smtp_error read    = d_smtp_reader_line(
        &_session->reader,
        _session->line,
        sizeof(_session->line),
        &length);

    if (read == D_SMTP_ERROR_LINE_TOO_LONG)
    {
        return d_internal_smtp_fault(_session,
                                     500u,
                                     "5.5.2",
                                     "Line too long");
    }

    // a client gone quiet is told why the server closes
    if (read == D_SMTP_ERROR_TIMED_OUT)
    {
        (void)d_internal_smtp_respond(_session,
                                      421u,
                                      "4.4.2",
                                      "Timeout, closing connection");
    }

    if (read != D_SMTP_OK)
    {
        return read;
    }

    (void)d_smtp_command_parse(_session->line,
                               length,
                               &command);

    return d_internal_smtp_dispatch(_session,
                                    &command);
}

/**
 * @brief Allocates a session and its recipient storage, all or nothing.
 *
 * @param[in] _connection  the connection, the caller's.
 * @param[in] _config      the configuration.
 * @param[in] _handler     the handler.
 * @return the session, which d_internal_smtp_session_free releases; or NULL.
 *
 * Allocates a session and its recipient storage in one go, all or nothing.
 */
static
struct dj_internal_smtp_session*
d_internal_smtp_session_new(
    struct dj_net_connection*            _connection,
    const struct dj_smtp_server_config*  _config,
    const struct dj_smtp_server_handler* _handler
)
{
    struct dj_internal_smtp_session* session = calloc(1,
                                                      sizeof(*session));
    char*                           storage = (session)
                                              ? calloc(_config->max_recipients,
                                                       D_SMTP_PATH_MAX)
                                              : NULL;
    const char**                    list    = (storage)
                                              ? calloc(_config->max_recipients,
                                                       sizeof(*list))
                                              : NULL;

    if (!list)
    {
        free(storage);
        free(session);

        return NULL;
    }

    d_smtp_reader_init(&session->reader,
                       _connection);
    session->connection           = _connection;
    session->config               = _config;
    session->handler              = _handler;
    session->recipient_storage    = storage;
    session->recipient_list       = list;
    session->info.client_domain   = session->client_domain;
    session->info.recipients      = list;
    session->info.secure          = _config->secure;

    return session;
}

/**
 * @brief Releases a session, and everything it allocated or made.
 *
 * @param[in,out] _session  the session; freed.
 *
 * Releases a session and everything it allocated or made.
 */
static
void
d_internal_smtp_session_free(
    struct dj_internal_smtp_session* _session
)
{
    // the TLS session STARTTLS made, if it made one
    if (_session->has_tls)
    {
        d_tls_session_destroy(&_session->tls);
    }

    free(_session->message);
    free(_session->recipient_storage);
    free((void*)_session->recipient_list);
    free(_session);

    return;
}

/*
d_smtp_server_config_init
  The documented defaults: "localhost", the message and recipient
limits of smtp_server.h, PLAIN and LOGIN, no TLS context, nothing
required, AUTH in the clear refused, the channel taken as plain, SMTP.
*/
void
d_smtp_server_config_init(
    struct dj_smtp_server_config* _config
)
{
    // parameter validation first
    if (!_config)
    {
        return;
    }

    _config->domain              = "localhost";
    _config->max_message_size    = D_SMTP_SERVER_MESSAGE_MAX;
    _config->max_recipients      = D_SMTP_SERVER_RECIPIENTS_MAX;
    _config->auth_mechanisms     = D_SMTP_AUTH_PLAIN | D_SMTP_AUTH_LOGIN;
    _config->tls                 = NULL;
    _config->require_tls         = false;
    _config->require_auth        = false;
    _config->allow_insecure_auth = false;
    _config->secure              = false;
    _config->dialect             = D_SMTP_DIALECT_SMTP;

    return;
}

/*
d_smtp_server_handler_init
  No context and no callbacks: every sender and recipient is then
accepted, a message accepted and discarded, and AUTH not offered.
*/
void
d_smtp_server_handler_init(
    struct dj_smtp_server_handler* _handler
)
{
    // parameter validation first
    if (!_handler)
    {
        return;
    }

    _handler->context = NULL;
    _handler->mail    = NULL;
    _handler->rcpt    = NULL;
    _handler->message = NULL;
    _handler->auth    = NULL;
    _handler->deliver = NULL;

    return;
}

/**
 * @brief Whether a session can run on a configuration.
 *
 * @param[in] _config  the configuration.
 * @return true for a valid domain, limits above zero and, when there is a
 *         context, a server's; false otherwise.
 */
static
bool
d_internal_smtp_config_ok(
    const struct dj_smtp_server_config* _config
)
{
    return ( (_config->domain)                          &&
             (_config->max_message_size > 0)            &&
             (_config->max_recipients > 0)              &&
             (_config->dialect <= D_SMTP_DIALECT_LMTP)  &&
             (d_smtp_domain_is_valid(_config->domain,
                                     strlen(_config->domain),
                                     false)) &&
             ( (!_config->tls) ||
               ( (_config->tls->engine) &&
                 (_config->tls->plan.role == D_TLS_ROLE_SERVER) ) ) );
}

/*
d_smtp_server_session
  Greets, then runs one command per turn until QUIT or until the connection
ends. A TLS session STARTTLS made says close_notify as the session ends,
where it still can, and goes with the session; the connection is never
closed here: the caller that opened it decides its fate.
*/
enum dj_smtp_error
d_smtp_server_session(
    struct dj_net_connection*            _connection,
    const struct dj_smtp_server_config*  _config,
    const struct dj_smtp_server_handler* _handler
)
{
    // parameter validation first
    if ( (!d_net_connection_is_complete(_connection)) ||
         (!_config)                                   ||
         (!_handler)                                  ||
         (!d_internal_smtp_config_ok(_config)) )
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    struct dj_internal_smtp_session* session = d_internal_smtp_session_new(
                                                  _connection,
                                                  _config,
                                                  _handler);

    if (!session)
    {
        return D_SMTP_ERROR_OUT_OF_MEMORY;
    }

    char                 storage[D_SMTP_COMMAND_LINE_MAX] = { 0 };
    struct dj_smtp_buffer text   = { .data     = storage,
                                    .capacity = sizeof(storage),
                                    .length   = 0 };
    enum dj_smtp_error    result = d_internal_smtp_join(
                                     &text,
                                     _config->domain,
                                     (_config->dialect == D_SMTP_DIALECT_LMTP)
                                     ? " LMTP ready"
                                     : " ESMTP ready",
                                     NULL);

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_respond(session,
                                         220u,
                                         NULL,
                                         text.data);
    }

    while ( (result == D_SMTP_OK) &&
            (!session->quit) )
    {
        result = d_internal_smtp_next(session);
    }

    // a stream TLS carries is judged by the TLS session, when it failed
    result = d_smtp_error_from_tls_session((session->has_tls) ? &session->tls
                                                      : NULL,
                                           result,
                                           NULL,
                                           NULL);

    // TLS ends in an orderly way where it still can, so a client sees no
    // truncation: a failed session cannot, and one the client closed owes
    // nothing more
    if (session->has_tls)
    {
        (void)d_tls_session_shutdown(&session->tls);
    }

    d_internal_smtp_session_free(session);

    return result;
}
