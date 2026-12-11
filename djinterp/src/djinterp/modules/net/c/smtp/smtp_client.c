/*******************************************************************************
* djinterp [c][net]                                                smtp_client.c
*
* djinterp SMTP client - implementation.
*   The client state machine over a net.h connection, with TLS from the TLS
* kernel and connections from tcp.h. Command lines are assembled from
* validated parts into fixed buffers, so nothing a caller passes can smuggle
* CR or LF onto the wire; SASL buffers holding secrets are wiped through
* volatile stores once used.
*   LMTP (RFC 2033) is a dialect of the same machine: LHLO where EHLO is,
* no HELO, and one final reply for each recipient accepted where SMTP has
* one for the data.
*
*
* path:      /src/djinterp/modules/net/c/smtp/smtp_client.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.05
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/net/c/smtp/smtp_client.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <stdio.h>    // snprintf
#include <string.h>   // memchr, memcpy, memset, strchr, strlen
// djinterp
#include "../../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_bytes, dj_pack_text
#include "../../../../../../inc/djinterp/modules/net/c/codec/codec_digest.h"  // d_net_hmac, d_net_wipe
#include "../../../../../../inc/djinterp/modules/net/c/codec/codec_hex.h"  // d_net_hex_encode
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // connections
#include "../../../../../../inc/djinterp/modules/net/c/smtp/smtp_common.h"  // replies
#include "../../../../../../inc/djinterp/modules/net/c/smtp/smtp_reader.h"  // dj_smtp_reader
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls.h"  // TLS sessions
#include "../../../../../../inc/djinterp/modules/net/c/tcp/tcp.h"  // connecting
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


// D_INTERNAL_SMTP_CHUNK
//   macro: bytes of encoded message data, or of pipelined commands, gathered
// per write.
#define D_INTERNAL_SMTP_CHUNK     8192u

// D_INTERNAL_SMTP_SASL_MAX
//   macro: the largest SASL message the client assembles, before base64.
#define D_INTERNAL_SMTP_SASL_MAX  2048u

// D_INTERNAL_SMTP_DATA_LINE
//   macro: the longest message line, without its CRLF (RFC 5321 4.5.3.1.6).
#define D_INTERNAL_SMTP_DATA_LINE 998u

// dj_internal_smtp_pipeline
//   struct: what the replies to a pipelined batch said: whether MAIL was
// accepted, how many recipients were, and the refusal to keep for the
// caller.
struct dj_internal_smtp_pipeline
{
    bool                mail_ok;
    size_t              accepted;
    struct dj_smtp_reply cause;
};

// D_INTERNAL_SMTP_AWAITED
//   macro: the code a send's report gives a recipient accepted, until its
// final reply comes; no reply has it, since codes run from 200 to 599.
#define D_INTERNAL_SMTP_AWAITED   1u

// dj_internal_smtp_finals
//   struct: where the final replies to the data go, and what they said.
// In order, the k-th reply goes to `replies[k]`, within `capacity`; by
// marks, to the entries marked D_INTERNAL_SMTP_AWAITED, in order, SMTP's
// one reply to every such entry. `refusal` is the last reply not 2yz.
struct dj_internal_smtp_finals
{
    struct dj_smtp_recipient_status* replies;
    size_t                          capacity;
    bool                            marked;
    size_t                          count;      // final replies read
    size_t                          positive;   // of them, 2yz
    size_t                          delivered;  // recipients given a 2yz
    size_t                          next;       // the next entry to fill
    unsigned int                    last;       // the last one's code
    bool                            refused;    // `refusal` holds one
    struct dj_smtp_reply             refusal;
};

/**
 * @brief Judges a failed read or write of the session's stream by the TLS
 *        session beneath it.
 *
 * @param[in,out] _client  the client; keeps a failed TLS session's status in
 *                         `tls_status`.
 * @param[in]     _result  the failure, in net's terms made SMTP's.
 * @return the failure, as d_smtp_error_from_tls_session judges it.
 *
 * What a failed read or write of the session's stream is: judged by the TLS
 * session beneath it, when this client made one and it failed, whose status is
 * then kept in `tls_status`.
 */
static
enum dj_smtp_error
d_internal_smtp_judge(
    struct dj_smtp_client* _client,
    enum dj_smtp_error     _result
)
{
    return d_smtp_error_from_tls_session((_client->has_tls) ? &_client->tls
                                                    : NULL,
                                         _result,
                                         &_client->tls_status,
                                         &_client->reader.net_error);
}

/**
 * @brief Writes every byte through the stream the session reads.
 *
 * @param[in,out] _client  the client; keeps what the connection reported when
 *                         it fails.
 * @param[in]     _data    the bytes.
 * @param[in]     _length  how many.
 * @return D_SMTP_OK, or the stream's error, judged.
 *
 * Writes every byte through the stream the session reads, keeping what the
 * connection reported when it fails, as the reader does for reads.
 */
static
enum dj_smtp_error
d_internal_smtp_send(
    struct dj_smtp_client* _client,
    const void*            _data,
    size_t                 _length
)
{
    const enum dj_net_error written =
        d_net_write_all(_client->reader.connection,
                        _data,
                        _length,
                        NULL);

    if (written == D_NET_OK)
    {
        return D_SMTP_OK;
    }

    _client->reader.net_error = written;

    return d_internal_smtp_judge(_client,
                                 d_smtp_error_from_net(written));
}

/**
 * @brief Appends every part, or none.
 *
 * @param[in,out] _buffer  appended to; on failure, rolled back.
 * @param[in]     _parts   the parts, each a span.
 * @param[in]     _count   how many.
 * @return D_SMTP_OK, or the buffer's error.
 *
 * Appends every part, each a span, or none: on failure the buffer is rolled
 * back to its length on entry.
 */
static
enum dj_smtp_error
d_internal_smtp_compose(
    struct dj_smtp_buffer*     _buffer,
    const struct dj_pack_text* _parts,
    size_t                     _count
)
{
    const size_t saved = _buffer->length;

    // the parts in order; a part that will not fit undoes them all
    for (size_t i = 0; i < _count; ++i)
    {
        const enum dj_smtp_error result = d_smtp_buffer_append(
            _buffer,
            _parts[i].data,
            _parts[i].length);

        if (result != D_SMTP_OK)
        {
            _buffer->length      = saved;
            _buffer->data[saved] = '\0';

            return result;
        }
    }

    return D_SMTP_OK;
}

/**
 * @brief Reads one complete reply into the session, a long line kept truncated.
 *
 * @param[in,out] _client  the client.
 * @return D_SMTP_OK; the parser's error for a malformed reply; or the stream's
 *         error, judged.
 *
 * Reads one complete reply into the session. A line longer than the kernel's
 * line buffer is kept in truncated form rather than failing: servers may send
 * long greetings and EHLO lists, and the code and status always survive.
 */
static
enum dj_smtp_error
d_internal_smtp_read_reply(
    struct dj_smtp_client* _client
)
{
    char line[D_SMTP_LINE_MAX] = { 0 };

    d_smtp_reply_clear(&_client->reply);

    // lines accumulate until the one without a hyphen
    while (!_client->reply.complete)
    {
        size_t                  length  = 0;
        const enum dj_smtp_error outcome = d_smtp_reader_line(&_client->reader,
                                                              line,
                                                              sizeof(line),
                                                              &length);

        // a line too long is kept as far as it fits; any other failure ends the
        // reply
        if ( (outcome != D_SMTP_OK) &&
             (outcome != D_SMTP_ERROR_LINE_TOO_LONG) )
        {
            return d_internal_smtp_judge(_client,
                                         outcome);
        }

        const enum dj_smtp_error parsed = d_smtp_reply_feed(&_client->reply,
                                                            line,
                                                            length);

        // a line that breaks the reply's form ends it
        if (parsed != D_SMTP_OK)
        {
            return parsed;
        }

        // the reply is marked as cut short
        if (outcome == D_SMTP_ERROR_LINE_TOO_LONG)
        {
            _client->reply.truncated = true;
        }
    }

    return D_SMTP_OK;
}

/**
 * @brief Sends one complete command line, and reads its reply.
 *
 * @param[in,out] _client  the client.
 * @param[in]     _line    the line, with its CRLF.
 * @param[in]     _length  its length.
 * @param[in]     _class   the reply's expected first digit.
 * @return D_SMTP_OK on a reply of the class expected; D_SMTP_ERROR_REJECTED on
 *         any other, left in the client; or the stream's error, judged.
 *
 * Sends one complete command line and reads its reply. The reply's class (its
 * first digit) must match `_class`; any other reply is a rejection, left in the
 * session for the caller.
 */
static
enum dj_smtp_error
d_internal_smtp_exchange(
    struct dj_smtp_client* _client,
    const char*            _line,
    size_t                 _length,
    unsigned int           _class
)
{
    const enum dj_smtp_error sent = d_internal_smtp_send(_client,
                                                         _line,
                                                         _length);

    if (sent != D_SMTP_OK)
    {
        return sent;
    }

    const enum dj_smtp_error received = d_internal_smtp_read_reply(_client);

    if (received != D_SMTP_OK)
    {
        return received;
    }

    return ((_client->reply.code / 100u) == _class) ? D_SMTP_OK
                                                    : D_SMTP_ERROR_REJECTED;
}

/**
 * @brief Exchanges a fixed command, such as "RSET\r\n".
 *
 * @param[in,out] _client  the client.
 * @param[in]     _line    the line, with its CRLF.
 * @param[in]     _class   the reply's expected first digit.
 * @return D_SMTP_OK on a reply of the class expected; D_SMTP_ERROR_REJECTED on
 *         any other, left in the client; or the stream's error, judged.
 *
 * d_internal_smtp_exchange() for a fixed command such as "RSET\r\n".
 */
static
enum dj_smtp_error
d_internal_smtp_command(
    struct dj_smtp_client* _client,
    const char*            _line,
    unsigned int           _class
)
{
    return d_internal_smtp_exchange(_client,
                                    _line,
                                    strlen(_line),
                                    _class);
}

/*
d_smtp_client_options_init
  Every field to the documented default: SMTP over TCP, STARTTLS, no TLS
context, the connect and I/O timeouts of smtp_client.h, AUTH in the clear
refused.
*/
void
d_smtp_client_options_init(
    struct dj_smtp_client_options* _options
)
{
    // parameter validation first
    if (!_options)
    {
        return;
    }

    _options->host                = NULL;
    _options->port                = 0;
    _options->security            = D_SMTP_SECURITY_STARTTLS;
    _options->tls                 = NULL;
    _options->server_name         = NULL;
    _options->helo_domain         = NULL;
    _options->connect_timeout_ms  = D_SMTP_CLIENT_CONNECT_TIMEOUT_MS;
    _options->io_timeout_ms       = D_SMTP_CLIENT_IO_TIMEOUT_MS;
    _options->allow_insecure_auth = false;
    _options->dialect             = D_SMTP_DIALECT_SMTP;
    _options->local               = false;

    return;
}

/*
d_smtp_client_init
  Zeroes the whole client, then sets what zero does not mean: the
reader with no connection, an unopened TCP connection, the closed state,
and D_TLS_OK. Zero is SMTP's dialect.
*/
void
d_smtp_client_init(
    struct dj_smtp_client* _client
)
{
    // parameter validation first
    if (!_client)
    {
        return;
    }

    memset(_client,
           0,
           sizeof(*_client));
    d_smtp_reader_init(&_client->reader,
                       NULL);
    d_tcp_connection_init(&_client->tcp);
    _client->state      = D_SMTP_CLIENT_CLOSED;
    _client->tls_status = D_TLS_OK;

    return;
}

/**
 * @brief Validates and stores the identity EHLO announces.
 *
 * @param[in,out] _client  the client.
 * @param[in]     _domain  the identity, or NULL to keep the one stored.
 * @return D_SMTP_OK, or D_SMTP_ERROR_INVALID_ARGUMENT for an identity EHLO
 *         cannot carry, or NULL with none stored.
 *
 * Validates and stores the identity announced in EHLO; NULL keeps the one
 * already stored, which must then exist.
 */
static
enum dj_smtp_error
d_internal_smtp_set_helo(
    struct dj_smtp_client* _client,
    const char*            _domain
)
{
    // no domain: the one set already, if any
    if (!_domain)
    {
        return (_client->helo[0] != '\0') ? D_SMTP_OK
                                          : D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    const size_t length = strlen(_domain);

    // a domain the buffer holds, and that SMTP accepts
    if ( (length >= sizeof(_client->helo)) ||
         (!d_smtp_domain_is_valid(_domain,
                                  length,
                                  false)) )
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    memcpy(_client->helo,
           _domain,
           length + 1u);

    return D_SMTP_OK;
}

/*
d_smtp_client_attach
  d_smtp_client_attach_with() with the defaults and `_secure`.
*/
enum dj_smtp_error
d_smtp_client_attach(
    struct dj_smtp_client*    _client,
    struct dj_net_connection* _connection,
    bool                      _secure
)
{
    struct dj_smtp_client_attach_options options = { .secure = false };

    d_smtp_client_attach_options_init(&options);
    options.secure = _secure;

    return d_smtp_client_attach_with(_client,
                                     _connection,
                                     &options);
}

/*
d_smtp_client_attach_options_init
  The defaults are the refusals: nothing is taken as encrypted, and AUTH
waits for TLS. The dialect is SMTP.
*/
void
d_smtp_client_attach_options_init(
    struct dj_smtp_client_attach_options* _options
)
{
    // defaults only into options that are there
    if (_options)
    {
        _options->secure              = false;
        _options->helo_domain         = NULL;
        _options->allow_insecure_auth = false;
        _options->dialect             = D_SMTP_DIALECT_SMTP;
    }

    return;
}

/*
d_smtp_client_attach_with
  The connection is borrowed: close leaves it to its owner. The identity is
checked and kept before anything else changes, so a malformed one leaves
the client as it was. What explained an earlier session's end - its reply,
its causes - is forgotten here, where a new one starts, and so is an
earlier session's leave to authenticate in the clear.
*/
enum dj_smtp_error
d_smtp_client_attach_with(
    struct dj_smtp_client*                      _client,
    struct dj_net_connection*                   _connection,
    const struct dj_smtp_client_attach_options* _options
)
{
    // parameter validation first
    if ( (!_client)                                 ||
         (!_options)                                ||
         (_options->dialect > D_SMTP_DIALECT_LMTP)  ||
         (!d_net_connection_is_complete(_connection)) )
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    if (_client->state != D_SMTP_CLIENT_CLOSED)
    {
        return D_SMTP_ERROR_STATE;
    }

    // an identity given now is the one hello() reuses
    if ( (_options->helo_domain) &&
         (d_internal_smtp_set_helo(_client,
                                   _options->helo_domain) != D_SMTP_OK) )
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    _client->connection = _connection;
    d_smtp_reader_init(&_client->reader,
                       _connection);
    d_smtp_capabilities_clear(&_client->capabilities);
    d_smtp_reply_clear(&_client->reply);

    _client->state               = D_SMTP_CLIENT_GREETING;
    _client->tls_status          = D_TLS_OK;
    _client->secure              = _options->secure;
    _client->allow_insecure_auth = _options->allow_insecure_auth;
    _client->authenticated       = false;
    _client->utf8                = false;
    _client->dialect             = _options->dialect;
    _client->accepted            = 0u;

    return D_SMTP_OK;
}

/*
d_smtp_client_greeting
  Reads one reply. Only 220 opens a session; 554, or any other code,
is the server refusing it, D_SMTP_ERROR_REJECTED, and the client stays
where it was.
*/
enum dj_smtp_error
d_smtp_client_greeting(
    struct dj_smtp_client* _client
)
{
    // parameter validation first
    if (!_client)
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    if (_client->state != D_SMTP_CLIENT_GREETING)
    {
        return D_SMTP_ERROR_STATE;
    }

    const enum dj_smtp_error result = d_internal_smtp_read_reply(_client);

    if (result != D_SMTP_OK)
    {
        return result;
    }

    // 220 opens the session; 554 or anything else refuses it
    if (_client->reply.code != 220u)
    {
        return D_SMTP_ERROR_REJECTED;
    }

    _client->state = D_SMTP_CLIENT_HELLO;

    return D_SMTP_OK;
}

/**
 * @brief Exchanges EHLO, LMTP's LHLO, or HELO.
 *
 * @param[in,out] _client    the client.
 * @param[in]     _extended  whether it is EHLO or LHLO, whose reply lists the
 *                           extensions.
 * @return D_SMTP_OK on a reply of the class expected; D_SMTP_ERROR_REJECTED on
 *         any other, left in the client; or the stream's error, judged.
 *
 * One EHLO or HELO exchange - LMTP's LHLO, where EHLO would be. EHLO's reply,
 * and LHLO's, lists the extensions; HELO's carries none, so the capabilities
 * are cleared.
 */
static
enum dj_smtp_error
d_internal_smtp_greet(
    struct dj_smtp_client* _client,
    bool                   _extended
)
{
    char                              storage[D_SMTP_COMMAND_LINE_MAX] = { 0 };
    struct dj_smtp_buffer              line    = { .data     = storage,
                                                  .capacity = sizeof(storage),
                                                  .length   = 0 };
    const char* const                 verb    =
        (!_extended)                                 ? "HELO "
        : (_client->dialect == D_SMTP_DIALECT_LMTP)  ? "LHLO "
                                                     : "EHLO ";
    const struct dj_pack_text parts[] =
    {
        { verb,                            5 },
        { _client->helo,                   strlen(_client->helo) },
        { "\r\n",                          2 }
    };
    enum dj_smtp_error result = d_internal_smtp_compose(&line,
                                                        parts,
                                                        3);

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_exchange(_client,
                                          line.data,
                                          line.length,
                                          2u);
    }

    if (result != D_SMTP_OK)
    {
        return result;
    }

    d_smtp_capabilities_clear(&_client->capabilities);

    // EHLO's reply names the extensions; HELO's names none
    if (_extended)
    {
        result = d_smtp_capabilities_parse(&_client->capabilities,
                                           &_client->reply);
    }

    // greeted, the client is ready
    if (result == D_SMTP_OK)
    {
        _client->state = D_SMTP_CLIENT_READY;
    }

    return result;
}

/*
d_smtp_client_hello
  Keeps the identity first, then sends EHLO. A server that does not
know EHLO answers 500 or 502 (RFC 5321 section 3.2), and HELO is tried
once; any other refusal stands. LMTP says LHLO and tries nothing after: an
LMTP server never accepts HELO (RFC 2033 section 4.1). A client already
READY says hello again, as after STARTTLS.
*/
enum dj_smtp_error
d_smtp_client_hello(
    struct dj_smtp_client* _client,
    const char*            _domain
)
{
    // parameter validation first
    if (!_client)
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    if ( (_client->state != D_SMTP_CLIENT_HELLO) &&
         (_client->state != D_SMTP_CLIENT_READY) )
    {
        return D_SMTP_ERROR_STATE;
    }

    const enum dj_smtp_error named = d_internal_smtp_set_helo(_client,
                                                              _domain);

    if (named != D_SMTP_OK)
    {
        return named;
    }

    const enum dj_smtp_error result = d_internal_smtp_greet(_client,
                                                            true);

    // a server that does not know EHLO answers 500 or 502 (RFC 5321 3.2)
    if ( (result == D_SMTP_ERROR_REJECTED)               &&
         (_client->dialect == D_SMTP_DIALECT_SMTP)       &&
         ( (_client->reply.code == 500u) ||
           (_client->reply.code == 502u) ) )
    {
        return d_internal_smtp_greet(_client,
                                     false);
    }

    return result;
}

/**
 * @brief Whether a context and name can make a client's TLS session.
 *
 * @param[in] _tls          the context: made, and for a client.
 * @param[in] _server_name  the name the kernel checks, required when the
 *                          context checks names.
 * @return true if they can; false otherwise.
 *
 * The name is checked here, so a bad one is refused before anything is sent.
 */
static
bool
d_internal_smtp_tls_usable(
    const struct dj_tls_context* _tls,
    const char*                  _server_name
)
{
    const struct dj_pack_text name =
    {
        (_server_name) ? _server_name : "",
        (_server_name) ? strlen(_server_name) : 0u
    };

    // a context, for a client
    if ( (!_tls)         ||
         (!_tls->engine) ||
         (_tls->plan.role != D_TLS_ROLE_CLIENT) )
    {
        return false;
    }

    // no name, or one a TLS session can carry
    if (name.length == 0u)
    {
        return (!_tls->plan.verify_hostname);
    }

    return ( (d_tls_host_is_ip(name)) ||
             (d_tls_hostname_is_valid(name)) );
}

/**
 * @brief Whether plaintext arrived after the STARTTLS go-ahead.
 *
 * @param[in] _client  the client.
 * @return true if the reader holds bytes, or the connection can count bytes
 *         waiting; false otherwise.
 *
 * Either would be read as though TLS had protected it.
 */
static
bool
d_internal_smtp_injected(
    const struct dj_smtp_client* _client
)
{
    size_t waiting = 0;

    return ( (d_smtp_reader_pending(&_client->reader) > 0) ||
             ( (d_net_connection_available(_client->connection,
                                           &waiting)) &&
               (waiting > 0) ) );
}

/**
 * @brief What a TLS session the kernel would not make is.
 *
 * @param[in] _status  the kernel's status.
 * @return D_SMTP_ERROR_OUT_OF_MEMORY, or D_SMTP_ERROR_TLS for anything else the
 *         engine refused.
 *
 * What a TLS session the kernel would not make is: a lack of memory, or
 * anything else the engine refused, since the arguments were checked first.
 */
static
enum dj_smtp_error
d_internal_smtp_unmade(
    enum dj_tls_error _status
)
{
    return (_status == D_TLS_ERROR_OUT_OF_MEMORY) ? D_SMTP_ERROR_OUT_OF_MEMORY
                                                  : D_SMTP_ERROR_TLS;
}

/**
 * @brief Makes TLS over the session's connection, and runs its handshake.
 *
 * @param[in,out] _client       the client; on failure keeps the kernel's status
 *                              and the connection's error, and a session made,
 *                              until close.
 * @param[in]     _tls          the context.
 * @param[in]     _server_name  the name to verify.
 * @return D_SMTP_OK, the reader then reading the session's view; or the
 *         failure, as SMTP's.
 *
 * Makes TLS over the session's connection from `_tls`, a client naming
 * `_server_name`, and runs its handshake. On success the reader reads the
 * session's view. On failure the kernel's status is kept in `tls_status`, the
 * connection's error in the reader, and a session made is kept, for its record
 * of why, until close.
 */
static
enum dj_smtp_error
d_internal_smtp_secure(
    struct dj_smtp_client*       _client,
    const struct dj_tls_context* _tls,
    const char*                  _server_name
)
{
    const char* const        name   = (_server_name) ? _server_name : "";
    const struct dj_pack_text host   = { name,
                                        strlen(name) };
    enum dj_tls_error         status = d_tls_session_init(&_client->tls,
                                                          _tls,
                                                          _client->connection,
                                                          host);

    // a session not made holds nothing to release
    if (status != D_TLS_OK)
    {
        _client->tls_status = status;

        return d_internal_smtp_unmade(status);
    }

    _client->has_tls = true;
    status           = d_tls_session_handshake(&_client->tls);

    if (status != D_TLS_OK)
    {
        const enum dj_net_error cause =
            d_tls_session_transport_error(&_client->tls);

        _client->tls_status = status;

        // the connection's own error is the cause beneath TLS
        if (cause != D_NET_OK)
        {
            _client->reader.net_error = cause;
        }

        return d_smtp_error_from_tls(status,
                                     cause);
    }

    d_smtp_reader_init(&_client->reader,
                       &_client->tls.base);
    _client->secure = true;

    return D_SMTP_OK;
}

/*
d_smtp_client_starttls
  Everything is checked before STARTTLS is sent. After the go-ahead the
server awaits a handshake, so a failure from there on leaves nothing to say
in plaintext, and the client is left to be closed.
*/
enum dj_smtp_error
d_smtp_client_starttls(
    struct dj_smtp_client*       _client,
    const struct dj_tls_context* _tls,
    const char*                  _server_name
)
{
    // parameter validation first
    if ( (!_client) ||
         (!d_internal_smtp_tls_usable(_tls,
                                      _server_name)) )
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    if ( (_client->state != D_SMTP_CLIENT_READY) ||
         (_client->secure) )
    {
        return D_SMTP_ERROR_STATE;
    }

    if ((_client->capabilities.extensions & D_SMTP_EXTENSION_STARTTLS) == 0u)
    {
        return D_SMTP_ERROR_UNSUPPORTED;
    }

    enum dj_smtp_error result = d_internal_smtp_command(_client,
                                                        "STARTTLS\r\n",
                                                        2u);

    if (result != D_SMTP_OK)
    {
        return result;
    }

    // plaintext after the 220 would be read as though protected: a
    // response-injection attempt
    result = (d_internal_smtp_injected(_client))
                 ? D_SMTP_ERROR_PROTOCOL
                 : d_internal_smtp_secure(_client,
                                          _tls,
                                          _server_name);

    // a failed upgrade leaves no session to go on with
    if (result != D_SMTP_OK)
    {
        _client->state = D_SMTP_CLIENT_QUIT;

        return result;
    }

    // everything learnt before the handshake is discarded (RFC 3207 4.2)
    _client->state = D_SMTP_CLIENT_HELLO;
    d_smtp_capabilities_clear(&_client->capabilities);

    return d_smtp_client_hello(_client,
                               NULL);
}

/**
 * @brief Reads a negative reply during AUTH as a refusal of the credentials.
 *
 * @param[in] _result  the exchange's result.
 * @return D_SMTP_ERROR_AUTH for D_SMTP_ERROR_REJECTED; else `_result`.
 *
 * A negative reply during AUTH is a refusal of the credentials.
 */
static
enum dj_smtp_error
d_internal_smtp_auth_result(
    enum dj_smtp_error _result
)
{
    return (_result == D_SMTP_ERROR_REJECTED) ? D_SMTP_ERROR_AUTH : _result;
}

/**
 * @brief Sends a prefix and the base64 of some bytes as one line, wiped once
 *        sent.
 *
 * @param[in,out] _client  the client.
 * @param[in]     _prefix  the line's start, or NULL.
 * @param[in]     _data    the bytes.
 * @param[in]     _length  how many.
 * @param[in]     _class   the reply's expected first digit.
 * @return D_SMTP_OK on a reply of the class expected; D_SMTP_ERROR_REJECTED on
 *         any other, left in the client; or the stream's error, judged.
 *
 * Sends `_prefix` and the base64 of `_data` as one line and expects a reply of
 * `_class`. The line holds a secret, so it is wiped once sent.
 */
static
enum dj_smtp_error
d_internal_smtp_auth_respond(
    struct dj_smtp_client* _client,
    const char*            _prefix,
    const void*            _data,
    size_t                 _length,
    unsigned int           _class
)
{
    char                 storage[D_SMTP_LINE_MAX] = { 0 };
    struct dj_smtp_buffer line = { .data     = storage,
                                  .capacity = sizeof(storage),
                                  .length   = 0 };
    enum dj_smtp_error    result = d_smtp_buffer_append_text(&line,
                                                             _prefix);

    if (result == D_SMTP_OK)
    {
        result = d_smtp_buffer_append_base64(&line,
                                             _data,
                                             _length);
    }

    if (result == D_SMTP_OK)
    {
        result = d_smtp_buffer_append_text(&line,
                                           "\r\n");
    }

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_exchange(_client,
                                          line.data,
                                          line.length,
                                          _class);
    }

    d_net_wipe(storage,
               sizeof(storage));

    return result;
}

/**
 * @brief Authenticates with PLAIN, as the initial response (RFC 4616).
 *
 * @param[in,out] _client       the client.
 * @param[in]     _credentials  the user and the secret.
 * @return D_SMTP_OK once authenticated; D_SMTP_ERROR_AUTH for refused
 *         credentials; or the exchange's error.
 *
 * RFC 4616: an empty authorization identity, the user and the password,
 * separated by NULs, sent as the AUTH command's initial response.
 */
static
enum dj_smtp_error
d_internal_smtp_auth_plain(
    struct dj_smtp_client*            _client,
    const struct dj_smtp_credentials* _credentials
)
{
    char                              raw[D_INTERNAL_SMTP_SASL_MAX] = { 0 };
    struct dj_smtp_buffer              message = { .data     = raw,
                                                  .capacity = sizeof(raw),
                                                  .length   = 0 };
    const struct dj_pack_text parts[] =
    {
        { "",                   1 },
        { _credentials->user,   strlen(_credentials->user) },
        { "",                   1 },
        { _credentials->secret, strlen(_credentials->secret) }
    };
    enum dj_smtp_error result = d_internal_smtp_compose(&message,
                                                        parts,
                                                        4);

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_auth_respond(_client,
                                              "AUTH PLAIN ",
                                              message.data,
                                              message.length,
                                              2u);
    }

    d_net_wipe(raw,
               sizeof(raw));

    return d_internal_smtp_auth_result(result);
}

/**
 * @brief Authenticates with LOGIN: the user, then the password, each answering
 *        a 334.
 *
 * @param[in,out] _client       the client.
 * @param[in]     _credentials  the user and the secret.
 * @return D_SMTP_OK once authenticated; D_SMTP_ERROR_AUTH for refused
 *         credentials; or the exchange's error.
 *
 * LOGIN: two 334 challenges, answered with the base64 user, then password.
 */
static
enum dj_smtp_error
d_internal_smtp_auth_login(
    struct dj_smtp_client*            _client,
    const struct dj_smtp_credentials* _credentials
)
{
    enum dj_smtp_error result = d_internal_smtp_command(_client,
                                                        "AUTH LOGIN\r\n",
                                                        3u);

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_auth_respond(_client,
                                              "",
                                              _credentials->user,
                                              strlen(_credentials->user),
                                              3u);
    }

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_auth_respond(_client,
                                              "",
                                              _credentials->secret,
                                              strlen(_credentials->secret),
                                              2u);
    }

    return d_internal_smtp_auth_result(result);
}

/**
 * @brief Computes CRAM-MD5's digest: the challenge's HMAC-MD5 keyed with the
 *        secret, in hex.
 *
 * @param[in]  _secret     the secret.
 * @param[in]  _challenge  the challenge, decoded.
 * @param[in]  _length     its length.
 * @param[out] _hex        the 32 lower-case hex digits, terminated.
 * @return D_SMTP_OK, or D_SMTP_ERROR_INVALID_ARGUMENT when the HMAC refuses its
 *         arguments.
 *
 * HMAC-MD5 of the challenge keyed with the secret, as 32 lower-case hex digits
 * (RFC 2195). The MAC is a secret's derivative until it is sent, so it is wiped
 * once rendered; d_net_hmac wipes its own copies of the key.
 */
static
enum dj_smtp_error
d_internal_smtp_cram_digest(
    const char* _secret,
    const char* _challenge,
    size_t      _length,
    char*       _hex
)
{
    const struct dj_pack_bytes key       = { _secret,
                                            strlen(_secret) };
    const struct dj_pack_bytes challenge = { _challenge,
                                            _length };
    uint8_t                   mac[D_NET_DIGEST_MD5_SIZE] = { 0 };
    const struct dj_pack_bytes octets    = { mac,
                                            sizeof(mac) };

    // the MAC, then its digits; each refuses only an argument that is missing
    const bool done = ( (d_net_hmac(D_NET_DIGEST_MD5,
                                    key,
                                    challenge,
                                    mac))                        &&
                        (d_net_hex_encode(octets,
                                          D_NET_HEX_LOWER,
                                          _hex,
                                          (2u * sizeof(mac)) + 1u,
                                          NULL) == D_NET_CODEC_OK) );

    d_net_wipe(mac,
               sizeof(mac));

    return (done) ? D_SMTP_OK
                  : D_SMTP_ERROR_INVALID_ARGUMENT;
}

/**
 * @brief Decodes the 334 challenge, and assembles "user digest".
 *
 * @param[in]  _client       the client, holding the challenge.
 * @param[in]  _credentials  the user and the secret.
 * @param[out] _answer       the answer.
 * @return D_SMTP_OK, or the decoding's, the digest's or the buffer's error.
 *
 * Decodes the 334 challenge and assembles "user digest" into `_answer`.
 */
static
enum dj_smtp_error
d_internal_smtp_cram_answer(
    const struct dj_smtp_client*      _client,
    const struct dj_smtp_credentials* _credentials,
    struct dj_smtp_buffer*            _answer
)
{
    char                 storage[D_SMTP_REPLY_TEXT_MAX] = { 0 };
    struct dj_smtp_buffer challenge = { .data     = storage,
                                       .capacity = sizeof(storage),
                                       .length   = 0 };
    char                 digest[33] = { 0 };
    size_t               length     = 0;
    const char*          text       = d_smtp_reply_line(&_client->reply,
                                                        0,
                                                        &length);
    enum dj_smtp_error    result     = (text)
                                      ? d_smtp_buffer_append_from_base64(
                                            &challenge,
                                            text,
                                            length)
                                      : D_SMTP_ERROR_PROTOCOL;

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_cram_digest(_credentials->secret,
                                             challenge.data,
                                             challenge.length,
                                             digest);
    }

    if (result == D_SMTP_OK)
    {
        const struct dj_pack_text parts[] =
        {
            { _credentials->user, strlen(_credentials->user) },
            { " ",                1 },
            { digest,             32 }
        };

        result = d_internal_smtp_compose(_answer,
                                         parts,
                                         3);
    }

    d_net_wipe(digest,
               sizeof(digest));

    return result;
}

/**
 * @brief Authenticates with CRAM-MD5.
 *
 * @param[in,out] _client       the client.
 * @param[in]     _credentials  the user and the secret.
 * @return D_SMTP_OK once authenticated; D_SMTP_ERROR_AUTH for refused
 *         credentials; or the exchange's error. An answer that cannot be
 *         computed cancels the exchange with "*".
 *
 * CRAM-MD5: the challenge is answered with the user and an HMAC-MD5 digest. An
 * answer that cannot be computed cancels the exchange with "*" (RFC 4954
 * section 4) so the session stays usable.
 */
static
enum dj_smtp_error
d_internal_smtp_auth_cram(
    struct dj_smtp_client*            _client,
    const struct dj_smtp_credentials* _credentials
)
{
    char                 storage[D_INTERNAL_SMTP_SASL_MAX] = { 0 };
    struct dj_smtp_buffer answer = { .data     = storage,
                                    .capacity = sizeof(storage),
                                    .length   = 0 };
    enum dj_smtp_error    result = d_internal_smtp_command(_client,
                                                           "AUTH CRAM-MD5\r\n",
                                                           3u);

    if (result != D_SMTP_OK)
    {
        return d_internal_smtp_auth_result(result);
    }

    result = d_internal_smtp_cram_answer(_client,
                                         _credentials,
                                         &answer);

    if (result != D_SMTP_OK)
    {
        (void)d_internal_smtp_command(_client,
                                      "*\r\n",
                                      5u);

        return result;
    }

    result = d_internal_smtp_auth_respond(_client,
                                          "",
                                          answer.data,
                                          answer.length,
                                          2u);
    d_net_wipe(storage,
               sizeof(storage));

    return d_internal_smtp_auth_result(result);
}

/**
 * @brief Authenticates with XOAUTH2, the token as the initial response.
 *
 * @param[in,out] _client       the client.
 * @param[in]     _credentials  the user and the secret.
 * @return D_SMTP_OK once authenticated; D_SMTP_ERROR_INVALID_ARGUMENT for a
 *         user or token the line cannot carry; D_SMTP_ERROR_AUTH for a refused
 *         token; or the exchange's error.
 *
 * XOAUTH2: "user=U^Aauth=Bearer T^A^A" as an initial response. A refused token
 * arrives as a 334 carrying an error report, which an empty line answers to
 * draw the final 5yz.
 */
static
enum dj_smtp_error
d_internal_smtp_auth_xoauth2(
    struct dj_smtp_client*            _client,
    const struct dj_smtp_credentials* _credentials
)
{
    const size_t user_length   = strlen(_credentials->user);
    const size_t secret_length = strlen(_credentials->secret);

    // ^A separates the fields, so neither value may contain one
    if ( (memchr(_credentials->user,
                 '\x01',
                 user_length)) ||
         (memchr(_credentials->secret,
                 '\x01',
                 secret_length)) )
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    char                              raw[D_INTERNAL_SMTP_SASL_MAX] = { 0 };
    struct dj_smtp_buffer              message = { .data     = raw,
                                                  .capacity = sizeof(raw),
                                                  .length   = 0 };
    const struct dj_pack_text parts[] =
    {
        { "user=",                5 },
        { _credentials->user,     user_length },
        { "\x01" "auth=Bearer ", 13 },
        { _credentials->secret,   secret_length },
        { "\x01\x01",             2 }
    };
    enum dj_smtp_error result = d_internal_smtp_compose(&message,
                                                        parts,
                                                        5);

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_auth_respond(_client,
                                              "AUTH XOAUTH2 ",
                                              message.data,
                                              message.length,
                                              2u);
    }

    // a server that sends its error as a challenge gets the empty reply XOAUTH2
    // asks for
    if ( (result == D_SMTP_ERROR_REJECTED) &&
         (_client->reply.code == 334u) )
    {
        result = d_internal_smtp_command(_client,
                                         "\r\n",
                                         2u);
    }

    d_net_wipe(raw,
               sizeof(raw));

    return d_internal_smtp_auth_result(result);
}

/**
 * @brief Chooses the SASL mechanism to use: the most preferred that is
 *        acceptable and offered.
 *
 * @param[in] _capabilities  what the server offered.
 * @param[in] _requested     the mechanisms asked for, as bits.
 * @return the mechanism; D_SMTP_AUTH_NONE if none fits.
 *
 * XOAUTH2 ranks first but is acceptable only on request.
 */
static
unsigned int
d_internal_smtp_choose(
    const struct dj_smtp_capabilities* _capabilities,
    unsigned int                       _requested
)
{
    static const unsigned int PREFERENCE[] =
    {
        D_SMTP_AUTH_XOAUTH2,
        D_SMTP_AUTH_PLAIN,
        D_SMTP_AUTH_LOGIN,
        D_SMTP_AUTH_CRAM_MD5
    };
    const unsigned int passwords  = D_SMTP_AUTH_PLAIN |
                                    D_SMTP_AUTH_LOGIN |
                                    D_SMTP_AUTH_CRAM_MD5;
    const unsigned int acceptable = (_requested != D_SMTP_AUTH_NONE)
                                    ? _requested
                                    : passwords;
    const unsigned int usable     = acceptable &
                                    _capabilities->auth;

    // the strongest mechanism both sides allow
    for (size_t i = 0; i < sizeof(PREFERENCE) / sizeof(PREFERENCE[0]); ++i)
    {
        if ((usable & PREFERENCE[i]) != 0u)
        {
            return PREFERENCE[i];
        }
    }

    return D_SMTP_AUTH_NONE;
}

/*
d_smtp_client_authenticate
  Refused before anything is sent on a plain channel unless the
caller allowed it. The mechanism is the most preferred one the server
offers and the credentials accept, XOAUTH2 only on request
(d_internal_smtp_choose); with no AUTH extension, or none in common,
D_SMTP_ERROR_UNSUPPORTED. Each mechanism has its own exchange.
*/
enum dj_smtp_error
d_smtp_client_authenticate(
    struct dj_smtp_client*            _client,
    const struct dj_smtp_credentials* _credentials
)
{
    // parameter validation first
    if ( (!_client)               ||
         (!_credentials)          ||
         (!_credentials->user)    ||
         (!_credentials->secret) )
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    if ( (_client->state != D_SMTP_CLIENT_READY) ||
         (_client->authenticated) )
    {
        return D_SMTP_ERROR_STATE;
    }

    // credentials never cross a plaintext channel unless the caller insists
    if ( (!_client->secure) &&
         (!_client->allow_insecure_auth) )
    {
        return D_SMTP_ERROR_INSECURE;
    }

    const unsigned int mechanism = ((_client->capabilities.extensions &
                                     D_SMTP_EXTENSION_AUTH) != 0u)
                                   ? d_internal_smtp_choose(
                                         &_client->capabilities,
                                         _credentials->mechanism)
                                   : D_SMTP_AUTH_NONE;
    enum dj_smtp_error  result    = D_SMTP_ERROR_UNSUPPORTED;

    // the mechanism chosen, each its own exchange
    switch (mechanism)
    {
        case D_SMTP_AUTH_PLAIN:
            result = d_internal_smtp_auth_plain(_client,
                                                _credentials);
            break;

        case D_SMTP_AUTH_LOGIN:
            result = d_internal_smtp_auth_login(_client,
                                                _credentials);
            break;

        case D_SMTP_AUTH_CRAM_MD5:
            result = d_internal_smtp_auth_cram(_client,
                                               _credentials);
            break;

        case D_SMTP_AUTH_XOAUTH2:
            result = d_internal_smtp_auth_xoauth2(_client,
                                                  _credentials);
            break;

        default:
            break;
    }

    _client->authenticated = (result == D_SMTP_OK);

    return result;
}

/**
 * @brief Appends MAIL's parameters and the line's end.
 *
 * @param[in]     _envelope  the envelope.
 * @param[in]     _sized     whether the server offered SIZE.
 * @param[in]     _size      the message's size.
 * @param[in,out] _line      the line being built.
 * @return D_SMTP_OK, or the buffer's error.
 *
 * What follows MAIL's path, and the line's end: SIZE when the server offered
 * it, then BODY=8BITMIME and SMTPUTF8 when the envelope needs them.
 */
static
enum dj_smtp_error
d_internal_smtp_mail_parameters(
    const struct dj_smtp_envelope* _envelope,
    bool                           _sized,
    size_t                         _size,
    struct dj_smtp_buffer*         _line
)
{
    enum dj_smtp_error result = D_SMTP_OK;

    // SIZE lets the server refuse before the data is sent (RFC 1870)
    if ( (_sized) &&
         (_size > 0) )
    {
        result = d_smtp_buffer_append_text(_line,
                                           " SIZE=");

        if (result == D_SMTP_OK)
        {
            result = d_smtp_buffer_append_number(_line,
                                                 _size);
        }
    }

    if ( (result == D_SMTP_OK) &&
         (_envelope->eight_bit) )
    {
        result = d_smtp_buffer_append_text(_line,
                                           " BODY=8BITMIME");
    }

    if ( (result == D_SMTP_OK) &&
         (_envelope->utf8) )
    {
        result = d_smtp_buffer_append_text(_line,
                                           " SMTPUTF8");
    }

    return (result == D_SMTP_OK) ? d_smtp_buffer_append_text(_line,
                                                             "\r\n")
                                 : result;
}

/**
 * @brief Builds "MAIL FROM:<sender>" and its parameters.
 *
 * @param[in]  _client    the client, with its capabilities.
 * @param[in]  _envelope  the envelope.
 * @param[in]  _size      the message's size.
 * @param[out] _line      the line.
 * @return D_SMTP_OK; D_SMTP_ERROR_INVALID_ARGUMENT for a sender a path cannot
 *         carry; D_SMTP_ERROR_UNSUPPORTED for an extension the envelope needs
 *         and the server lacks; D_SMTP_ERROR_LINE_TOO_LONG for a message above
 *         the server's SIZE; or the buffer's error.
 *
 * "MAIL FROM:<sender>" and its parameters. Extensions the envelope requires but
 * the server lacks cannot be dropped silently, and a message above the server's
 * declared SIZE is refused before anything is sent.
 */
static
enum dj_smtp_error
d_internal_smtp_build_mail(
    const struct dj_smtp_client*   _client,
    const struct dj_smtp_envelope* _envelope,
    size_t                         _size,
    struct dj_smtp_buffer*         _line
)
{
    const char*        sender  = (_envelope->sender) ? _envelope->sender : "";
    const size_t       length  = strlen(sender);
    const unsigned int offered = _client->capabilities.extensions;

    // the null reverse-path "<>" is legal; anything else must be a mailbox
    if ( (length > 0) &&
         (!d_smtp_address_is_valid(sender,
                                   length,
                                   _envelope->utf8)) )
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    if ( ( (_envelope->eight_bit) &&
           ((offered & D_SMTP_EXTENSION_8BITMIME) == 0u) ) ||
         ( (_envelope->utf8) &&
           ((offered & D_SMTP_EXTENSION_SMTPUTF8) == 0u) ) )
    {
        return D_SMTP_ERROR_UNSUPPORTED;
    }

    const bool sized = ((offered & D_SMTP_EXTENSION_SIZE) != 0u);

    // a message larger than SIZE allows is refused unsent
    if ( (sized)                                   &&
         (_client->capabilities.size_limit > 0)    &&
         (_size > _client->capabilities.size_limit) )
    {
        return D_SMTP_ERROR_LINE_TOO_LONG;
    }

    const struct dj_pack_text parts[] =
    {
        { "MAIL FROM:<", 11 },
        { sender,        length },
        { ">",           1 }
    };
    const enum dj_smtp_error result = d_internal_smtp_compose(_line,
                                                              parts,
                                                              3);

    return (result == D_SMTP_OK) ? d_internal_smtp_mail_parameters(_envelope,
                                                                   sized,
                                                                   _size,
                                                                   _line)
                                 : result;
}

/**
 * @brief Builds "RCPT TO:<recipient>".
 *
 * @param[in]  _recipient  the recipient.
 * @param[in]  _utf8       whether SMTPUTF8 allows it UTF-8.
 * @param[out] _line       the line.
 * @return D_SMTP_OK; D_SMTP_ERROR_INVALID_ARGUMENT for a recipient a path
 *         cannot carry; or the buffer's error.
 *
 * "RCPT TO:<recipient>", the recipient validated first.
 */
static
enum dj_smtp_error
d_internal_smtp_build_rcpt(
    const char*            _recipient,
    bool                   _utf8,
    struct dj_smtp_buffer* _line
)
{
    const size_t length = (_recipient) ? strlen(_recipient) : 0;

    // an address RFC 5321 accepts, as the session allows
    if (!d_smtp_address_is_valid(_recipient,
                                 length,
                                 _utf8))
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    const struct dj_pack_text parts[] =
    {
        { "RCPT TO:<", 9 },
        { _recipient,  length },
        { ">\r\n",     3 }
    };

    return d_internal_smtp_compose(_line,
                                   parts,
                                   3);
}

/*
d_smtp_client_mail
  Builds the MAIL FROM line, with its parameters, in a buffer of the
longest line the protocol allows, and sends it, expecting 2yz. The
envelope's SMTPUTF8 choice holds for the transaction.
*/
enum dj_smtp_error
d_smtp_client_mail(
    struct dj_smtp_client*         _client,
    const struct dj_smtp_envelope* _envelope,
    size_t                         _size
)
{
    // parameter validation first
    if ( (!_client) ||
         (!_envelope) )
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    if (_client->state != D_SMTP_CLIENT_READY)
    {
        return D_SMTP_ERROR_STATE;
    }

    char                    storage[D_SMTP_LINE_MAX] = { 0 };
    struct dj_smtp_buffer    line  = { .data     = storage,
                                      .capacity = sizeof(storage),
                                      .length   = 0 };
    const enum dj_smtp_error built = d_internal_smtp_build_mail(_client,
                                                                _envelope,
                                                                _size,
                                                                &line);

    if (built != D_SMTP_OK)
    {
        return built;
    }

    const enum dj_smtp_error result = d_internal_smtp_exchange(_client,
                                                               line.data,
                                                               line.length,
                                                               2u);

    // the server took the sender: a transaction is open
    if (result == D_SMTP_OK)
    {
        _client->state    = D_SMTP_CLIENT_MAIL;
        _client->utf8     = _envelope->utf8;
        _client->accepted = 0u;
    }

    return result;
}

/*
d_smtp_client_rcpt
  One RCPT TO line, built as MAIL's is, expecting 2yz; the
transaction's SMTPUTF8 choice decides whether the address may carry it.
Each recipient accepted is counted: LMTP answers the data once for each.
*/
enum dj_smtp_error
d_smtp_client_rcpt(
    struct dj_smtp_client* _client,
    const char*            _recipient
)
{
    // parameter validation first
    if ( (!_client) ||
         (!_recipient) )
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    if (_client->state != D_SMTP_CLIENT_MAIL)
    {
        return D_SMTP_ERROR_STATE;
    }

    char                    storage[D_SMTP_LINE_MAX] = { 0 };
    struct dj_smtp_buffer    line  = { .data     = storage,
                                      .capacity = sizeof(storage),
                                      .length   = 0 };
    const enum dj_smtp_error built = d_internal_smtp_build_rcpt(_recipient,
                                                                _client->utf8,
                                                                &line);

    if (built != D_SMTP_OK)
    {
        return built;
    }

    const enum dj_smtp_error result = d_internal_smtp_exchange(_client,
                                                               line.data,
                                                               line.length,
                                                               2u);

    _client->accepted += (result == D_SMTP_OK) ? 1u : 0u;

    return result;
}

/**
 * @brief Rejects a message with a line longer than RFC 5321 allows.
 *
 * @param[in] _message  the message.
 * @param[in] _length   its length.
 * @return D_SMTP_OK, or D_SMTP_ERROR_LINE_TOO_LONG.
 *
 * Rejects a message with a line longer than RFC 5321 allows; checked before
 * DATA, since a server may truncate or refuse such a line mid-message.
 */
static
enum dj_smtp_error
d_internal_smtp_check_lines(
    const char* _message,
    size_t      _length
)
{
    size_t run = 0;

    for (size_t i = 0; i < _length; ++i)
    {
        const bool ending = ( (_message[i] == '\r') ||
                              (_message[i] == '\n') );

        run = (ending) ? 0 : run + 1;

        // a line longer than RFC 5321 allows is refused unsent
        if (run > D_INTERNAL_SMTP_DATA_LINE)
        {
            return D_SMTP_ERROR_LINE_TOO_LONG;
        }
    }

    return D_SMTP_OK;
}

/**
 * @brief Sets one entry of a report's or a caller's replies from a reply.
 *
 * @param[out] _entry  the entry.
 * @param[in]  _reply  the reply.
 */
static
void
d_internal_smtp_entry(
    struct dj_smtp_recipient_status* _entry,
    const struct dj_smtp_reply*      _reply
)
{
    _entry->code   = _reply->code;
    _entry->status = _reply->status;

    return;
}

/**
 * @brief Keeps the session's last final reply in the entries it belongs to.
 *
 * @param[in]     _client  the client.
 * @param[in,out] _finals  the entries.
 *
 * In order, in the next entry; by marks, in the next awaited entry; or, in
 * SMTP, which has one reply for all, in every awaited entry.
 */
static
void
d_internal_smtp_final(
    const struct dj_smtp_client*    _client,
    struct dj_internal_smtp_finals* _finals
)
{
    const bool positive = ((_client->reply.code / 100u) == 2u);
    const bool each     = (_client->dialect == D_SMTP_DIALECT_LMTP);

    _finals->count    += 1u;
    _finals->positive += (positive) ? 1u : 0u;
    _finals->last      = _client->reply.code;

    // the first refusal is kept, for the report
    if (!positive)
    {
        _finals->refused = true;
        _finals->refusal = _client->reply;
    }

    // in order: the next entry, while there is room
    if ( (_finals->replies) &&
         (!_finals->marked) )
    {
        // replies past the record's room are counted, not kept
        if (_finals->next < _finals->capacity)
        {
            d_internal_smtp_entry(&_finals->replies[_finals->next],
                                  &_client->reply);
        }

        _finals->next      += 1u;
        _finals->delivered += (positive) ? 1u : 0u;

        return;
    }

    // by marks: the next awaited entry, or, for SMTP, every one
    for (size_t at = _finals->next;
         ( (_finals->replies) &&
           (at < _finals->capacity) );
         ++at)
    {
        // only entries awaiting a verdict take one
        if (_finals->replies[at].code != D_INTERNAL_SMTP_AWAITED)
        {
            continue;
        }

        d_internal_smtp_entry(&_finals->replies[at],
                              &_client->reply);
        _finals->delivered += (positive) ? 1u : 0u;
        _finals->next       = at + 1u;

        // LMTP gives one verdict a recipient; SMTP one for all
        if (each)
        {
            break;
        }
    }

    // without entries, the count is the dialect's
    if (!_finals->replies)
    {
        _finals->delivered += (!positive) ? 0u
                            : (each)      ? 1u
                                          : _client->accepted;
    }

    return;
}

/**
 * @brief Closes a report's entries still awaited when the replies stop: code 0.
 *
 * @param[in,out] _finals  the entries.
 *
 * RFC 2033, section 5 has a client take code 0 as a temporary failure.
 */
static
void
d_internal_smtp_unawaited(
    struct dj_internal_smtp_finals* _finals
)
{
    for (size_t at = 0u;
         ( (_finals->replies) &&
           (_finals->marked)  &&
           (at < _finals->capacity) );
         ++at)
    {
        // an entry still awaiting is cleared: no verdict came
        if (_finals->replies[at].code == D_INTERNAL_SMTP_AWAITED)
        {
            memset(&_finals->replies[at],
                   0,
                   sizeof(_finals->replies[at]));
        }
    }

    return;
}

/**
 * @brief Streams the message after a 354, then the end-of-data marker, and
 *        reads the final replies.
 *
 * @param[in,out] _client   the client.
 * @param[in]     _message  the message.
 * @param[in]     _length   its length.
 * @param[in,out] _finals   where each final reply is kept.
 * @return D_SMTP_OK when one final reply is 2yz; D_SMTP_ERROR_REJECTED
 *         otherwise, the last refusal in the client; or the stream's error.
 *
 * Streams the encoded message after a 354 in chunks, then the end-of-data
 * marker, and reads the final replies: SMTP's one, LMTP's one for each
 * recipient accepted, each kept as `_finals` says. The transaction is over once
 * they are read, whatever they say; it succeeds when one is 2yz, the last reply
 * read in the session, and is refused otherwise, the last refusal there.
 */
static
enum dj_smtp_error
d_internal_smtp_body(
    struct dj_smtp_client*          _client,
    const char*                     _message,
    size_t                          _length,
    struct dj_internal_smtp_finals* _finals
)
{
    char                       storage[D_INTERNAL_SMTP_CHUNK] = { 0 };
    struct dj_smtp_data_encoder encoder = { .line_start = true,
                                           .after_cr   = false };
    size_t                     offset  = 0;
    enum dj_smtp_error          result  = D_SMTP_OK;

    while ( (result == D_SMTP_OK) &&
            (offset < _length) )
    {
        struct dj_smtp_buffer chunk = { .data     = storage,
                                       .capacity = sizeof(storage),
                                       .length   = 0 };

        offset += d_smtp_data_encode(&encoder,
                                     _message + offset,
                                     _length - offset,
                                     &chunk);
        result  = d_internal_smtp_send(_client,
                                       chunk.data,
                                       chunk.length);
    }

    struct dj_smtp_buffer tail = { .data     = storage,
                                  .capacity = sizeof(storage),
                                  .length   = 0 };

    if (result == D_SMTP_OK)
    {
        result = d_smtp_data_finish(&encoder,
                                    &tail);
    }

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_send(_client,
                                      tail.data,
                                      tail.length);
    }

    const size_t expected = (_client->dialect == D_SMTP_DIALECT_LMTP)
                            ? _client->accepted
                            : 1u;

    // every final reply is read, as each comes (RFC 2033 section 5)
    for (size_t at = 0u;
         ( (result == D_SMTP_OK) &&
           (at < expected) );
         ++at)
    {
        result = d_internal_smtp_read_reply(_client);

        if (result == D_SMTP_OK)
        {
            d_internal_smtp_final(_client,
                                  _finals);
        }
    }

    d_internal_smtp_unawaited(_finals);

    if (result != D_SMTP_OK)
    {
        return result;
    }

    // the final replies end the transaction, whatever they said
    _client->state    = D_SMTP_CLIENT_READY;
    _client->utf8     = false;
    _client->accepted = 0u;

    // one recipient's delivery is the send's success
    if (_finals->positive > 0u)
    {
        return D_SMTP_OK;
    }

    _client->reply = _finals->refusal;

    return D_SMTP_ERROR_REJECTED;
}

/*
d_smtp_client_data
  d_smtp_client_data_replies(), keeping only the last reply.
*/
enum dj_smtp_error
d_smtp_client_data(
    struct dj_smtp_client* _client,
    const char*            _message,
    size_t                 _length
)
{
    return d_smtp_client_data_replies(_client,
                                      _message,
                                      _length,
                                      NULL,
                                      0u,
                                      NULL);
}

/*
d_smtp_client_data_replies
  Every line of the message is checked against RFC 5321's limit before
DATA goes out, since a server may truncate or refuse a long line partway
through; then DATA, expecting 3yz, and the dot-stuffed body, and its final
replies kept in order.
*/
enum dj_smtp_error
d_smtp_client_data_replies(
    struct dj_smtp_client*           _client,
    const char*                      _message,
    size_t                           _length,
    struct dj_smtp_recipient_status* _replies,
    size_t                           _capacity,
    size_t*                          _count
)
{
    struct dj_internal_smtp_finals finals = { .replies  = _replies,
                                             .capacity = (_replies)
                                                         ? _capacity
                                                         : 0u,
                                             .marked   = false };

    if (_count)
    {
        *_count = 0u;
    }

    // parameter validation first
    if ( (!_client) ||
         ( (!_message) &&
           (_length > 0) ) )
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    if (_client->state != D_SMTP_CLIENT_MAIL)
    {
        return D_SMTP_ERROR_STATE;
    }

    const enum dj_smtp_error checked = d_internal_smtp_check_lines(_message,
                                                                   _length);

    if (checked != D_SMTP_OK)
    {
        return checked;
    }

    const enum dj_smtp_error opened = d_internal_smtp_command(_client,
                                                              "DATA\r\n",
                                                              3u);

    if (opened != D_SMTP_OK)
    {
        return opened;
    }

    const enum dj_smtp_error result = d_internal_smtp_body(
                                         _client,
                                         (_message) ? _message : "",
                                         _length,
                                         &finals);

    if (_count)
    {
        *_count = finals.count;
    }

    return result;
}

/**
 * @brief Stores one RCPT outcome in a report and marks the recipient's
 *        delivery.
 *
 * @param[in,out] _report  the caller's report; NULL keeps none.
 * @param[in]     _index   the recipient.
 * @param[in]     _reply   RCPT's reply: awaited when accepted, 0 when refused.
 */
static
void
d_internal_smtp_record(
    struct dj_smtp_send_report* _report,
    size_t                      _index,
    const struct dj_smtp_reply* _reply
)
{
    // no report asked for
    if (!_report)
    {
        return;
    }

    // each recipient's reply, where the caller wants them
    if (_report->recipients)
    {
        _report->recipients[_index].code   = _reply->code;
        _report->recipients[_index].status = _reply->status;
    }

    // a delivery awaited for each recipient accepted
    if (_report->deliveries)
    {
        memset(&_report->deliveries[_index],
               0,
               sizeof(_report->deliveries[_index]));
        _report->deliveries[_index].code =
            (d_smtp_code_is_positive(_reply->code))
            ? D_INTERNAL_SMTP_AWAITED
            : 0u;
    }

    if (d_smtp_code_is_positive(_reply->code))
    {
        _report->accepted += 1;
    }

    return;
}

/**
 * @brief Ends a refused transaction with RSET, then restores the reply that
 *        refused it.
 *
 * @param[in,out] _client   the client.
 * @param[in]     _failure  the refusing reply.
 * @return D_SMTP_ERROR_REJECTED, or the RSET's stream error.
 *
 * Ends a refused transaction with RSET, then restores the reply that refused
 * it, which is what the caller needs to see.
 */
static
enum dj_smtp_error
d_internal_smtp_abandon(
    struct dj_smtp_client*      _client,
    const struct dj_smtp_reply* _failure
)
{
    _client->state = D_SMTP_CLIENT_MAIL;

    const enum dj_smtp_error reset = d_smtp_client_reset(_client);

    _client->reply = *_failure;

    return ( (reset == D_SMTP_OK) ||
             (reset == D_SMTP_ERROR_REJECTED) ) ? D_SMTP_ERROR_REJECTED
                                                : reset;
}

/**
 * @brief Sends MAIL, each RCPT, then DATA, one exchange at a time.
 *
 * @param[in,out] _client    the client.
 * @param[in]     _envelope  the envelope.
 * @param[in]     _size      the message's size.
 * @param[out]    _report    records each recipient's reply; may be NULL.
 * @return D_SMTP_OK at the 354; D_SMTP_ERROR_REJECTED, the transaction
 *         abandoned with RSET; or the stream's error.
 *
 * MAIL, each RCPT, then DATA, one exchange at a time.
 */
static
enum dj_smtp_error
d_internal_smtp_open_serial(
    struct dj_smtp_client*         _client,
    const struct dj_smtp_envelope* _envelope,
    size_t                         _size,
    struct dj_smtp_send_report*    _report
)
{
    struct dj_smtp_reply failure  = { .code = 0 };
    size_t              accepted = 0;
    enum dj_smtp_error   result   = d_smtp_client_mail(_client,
                                                       _envelope,
                                                       _size);

    if (result != D_SMTP_OK)
    {
        return result;
    }

    for (size_t i = 0; i < _envelope->recipient_count; ++i)
    {
        result = d_smtp_client_rcpt(_client,
                                    _envelope->recipients[i]);

        // a refused recipient is recorded; a broken session ends the send
        if ( (result != D_SMTP_OK) &&
             (result != D_SMTP_ERROR_REJECTED) )
        {
            return result;
        }

        d_internal_smtp_record(_report,
                               i,
                               &_client->reply);
        accepted += (result == D_SMTP_OK) ? 1u : 0u;

        // the last refusal is the cause, should all be refused
        if (result == D_SMTP_ERROR_REJECTED)
        {
            failure = _client->reply;
        }
    }

    // no recipient accepted: the transaction is abandoned
    if (accepted == 0)
    {
        return d_internal_smtp_abandon(_client,
                                       &failure);
    }

    result = d_internal_smtp_command(_client,
                                     "DATA\r\n",
                                     3u);

    return (result == D_SMTP_ERROR_REJECTED)
           ? d_internal_smtp_abandon(_client,
                                     &_client->reply)
           : result;
}

/**
 * @brief Adds a command to a pipelining batch, flushing the batch first when it
 *        would not fit.
 *
 * @param[in,out] _client  the client.
 * @param[in,out] _batch   the batch.
 * @param[in]     _line    the command line.
 * @return D_SMTP_OK, or the flush's or the buffer's error.
 *
 * Adds a complete command to a pipelining batch, flushing the batch first when
 * the command would not fit.
 */
static
enum dj_smtp_error
d_internal_smtp_queue(
    struct dj_smtp_client*       _client,
    struct dj_smtp_buffer*       _batch,
    const struct dj_smtp_buffer* _line
)
{
    // a full batch goes out before the next line joins it
    if (_line->length >= _batch->capacity - _batch->length)
    {
        const enum dj_smtp_error flushed = d_internal_smtp_send(
                                              _client,
                                              _batch->data,
                                              _batch->length);

        if (flushed != D_SMTP_OK)
        {
            return flushed;
        }

        _batch->length = 0;
    }

    return d_smtp_buffer_append(_batch,
                                _line->data,
                                _line->length);
}

/**
 * @brief Writes MAIL, every RCPT and DATA as one pipelined group (RFC 2920
 *        3.1).
 *
 * @param[in,out] _client    the client.
 * @param[in]     _envelope  the envelope.
 * @param[in]     _size      the message's size.
 * @return D_SMTP_OK, or the building's or the stream's error.
 *
 * Writes MAIL, every RCPT and DATA as one pipelined group (RFC 2920 3.1).
 */
static
enum dj_smtp_error
d_internal_smtp_send_batch(
    struct dj_smtp_client*         _client,
    const struct dj_smtp_envelope* _envelope,
    size_t                         _size
)
{
    char                 batch_storage[D_INTERNAL_SMTP_CHUNK] = { 0 };
    char                 line_storage[D_SMTP_LINE_MAX]        = { 0 };
    struct dj_smtp_buffer batch  = { .data     = batch_storage,
                                    .capacity = sizeof(batch_storage),
                                    .length   = 0 };
    struct dj_smtp_buffer line   = { .data     = line_storage,
                                    .capacity = sizeof(line_storage),
                                    .length   = 0 };
    enum dj_smtp_error    result = d_internal_smtp_build_mail(_client,
                                                              _envelope,
                                                              _size,
                                                              &line);

    for (size_t i = 0; i <= _envelope->recipient_count; ++i)
    {
        if (result == D_SMTP_OK)
        {
            result = d_internal_smtp_queue(_client,
                                           &batch,
                                           &line);
        }

        // the next command: a recipient, or DATA after the last one
        line.length = 0;

        if (result == D_SMTP_OK)
        {
            result = (i < _envelope->recipient_count)
                     ? d_internal_smtp_build_rcpt(_envelope->recipients[i],
                                                  _envelope->utf8,
                                                  &line)
                     : d_smtp_buffer_append_text(&line,
                                                 "DATA\r\n");
        }
    }

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_queue(_client,
                                       &batch,
                                       &line);
    }

    return (result == D_SMTP_OK)
           ? d_internal_smtp_send(_client,
                                  batch.data,
                                  batch.length)
           : result;
}

/**
 * @brief Reads every reply to a pipelined batch, in order.
 *
 * @param[in,out] _client  the client.
 * @param[in]     _count   the recipients.
 * @param[out]    _report  records each recipient's reply; may be NULL.
 * @param[out]    _tally   what was accepted, and the refusal to keep: MAIL's,
 *                         else the last recipient's.
 * @return D_SMTP_OK, refusals going to `_tally`; or the stream's error.
 *
 * Reads every reply to a pipelined batch, in order, as RFC 2920 requires even
 * after a refusal: MAIL's, then one per recipient, each recorded in the report,
 * then DATA's, which stays in the client's reply. The refusal kept for the
 * caller is MAIL's, else the last recipient's.
 */
static
enum dj_smtp_error
d_internal_smtp_read_pipelined(
    struct dj_smtp_client*            _client,
    size_t                            _count,
    struct dj_smtp_send_report*       _report,
    struct dj_internal_smtp_pipeline* _tally
)
{
    // MAIL's reply, one per recipient, then DATA's: all of them are read
    for (size_t i = 0; i < _count + 2u; ++i)
    {
        const enum dj_smtp_error result = d_internal_smtp_read_reply(_client);

        if (result != D_SMTP_OK)
        {
            return result;
        }

        const bool positive = d_smtp_code_is_positive(_client->reply.code);

        // the refusal kept for the caller: MAIL's, else the last recipient's
        if (i == 0)
        {
            _tally->mail_ok = positive;
            _tally->cause   = _client->reply;
        }
        else if (i <= _count)
        {
            d_internal_smtp_record(_report,
                                   i - 1u,
                                   &_client->reply);
            _tally->accepted += (positive) ? 1u : 0u;

            // a refused recipient, after a sender accepted, is the cause
            if ( (_tally->mail_ok) &&
                 (!positive) )
            {
                _tally->cause = _client->reply;
            }
        }
    }

    return D_SMTP_OK;
}

/**
 * @brief Sends the pipelined batch, then reads every reply in order.
 *
 * @param[in,out] _client    the client.
 * @param[in]     _envelope  the envelope.
 * @param[in]     _size      the message's size.
 * @param[out]    _report    records each recipient's reply; may be NULL.
 * @return D_SMTP_OK at the 354; D_SMTP_ERROR_REJECTED, the transaction
 *         abandoned; or the stream's error.
 *
 * Sends the batch, then reads every reply in order, as RFC 2920 requires even
 * after a refusal. A 354 that should not have come (no recipient accepted) is
 * answered with an empty message so the session stays in step.
 */
static
enum dj_smtp_error
d_internal_smtp_open_pipelined(
    struct dj_smtp_client*         _client,
    const struct dj_smtp_envelope* _envelope,
    size_t                         _size,
    struct dj_smtp_send_report*    _report
)
{
    struct dj_internal_smtp_pipeline tally  = { .mail_ok = false };
    enum dj_smtp_error               result = d_internal_smtp_send_batch(
                                                 _client,
                                                 _envelope,
                                                 _size);

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_read_pipelined(_client,
                                                _envelope->recipient_count,
                                                _report,
                                                &tally);
    }

    if (result != D_SMTP_OK)
    {
        return result;
    }

    const bool data_ok = (_client->reply.code == 354u);

    // a sender, a recipient and DATA all accepted: the body may go
    if ( (tally.mail_ok)      &&
         (tally.accepted > 0) &&
         (data_ok) )
    {
        _client->state    = D_SMTP_CLIENT_MAIL;
        _client->utf8     = _envelope->utf8;
        _client->accepted = tally.accepted;

        return D_SMTP_OK;
    }

    // with MAIL and a recipient accepted, DATA itself was refused
    if ( (tally.mail_ok) &&
         (tally.accepted > 0) )
    {
        tally.cause = _client->reply;
    }

    // a 354 must be answered before anything else can be said
    if (data_ok)
    {
        result = d_internal_smtp_command(_client,
                                         ".\r\n",
                                         2u);

        if ( (result != D_SMTP_OK) &&
             (result != D_SMTP_ERROR_REJECTED) )
        {
            return result;
        }
    }

    return d_internal_smtp_abandon(_client,
                                   &tally.cause);
}

/**
 * @brief Validates the whole envelope before a byte is sent.
 *
 * @param[in] _client    the client, with its capabilities.
 * @param[in] _envelope  the envelope.
 * @param[in] _size      the message's size.
 * @return D_SMTP_OK, or the error the MAIL or a RCPT line would meet.
 *
 * Validates the whole envelope before a byte is sent, so a pipelined batch
 * never has to be abandoned half-written because of a caller's mistake.
 */
static
enum dj_smtp_error
d_internal_smtp_check_envelope(
    const struct dj_smtp_client*   _client,
    const struct dj_smtp_envelope* _envelope,
    size_t                         _size
)
{
    char                 storage[D_SMTP_LINE_MAX] = { 0 };
    struct dj_smtp_buffer line   = { .data     = storage,
                                    .capacity = sizeof(storage),
                                    .length   = 0 };
    enum dj_smtp_error    result = d_internal_smtp_build_mail(_client,
                                                              _envelope,
                                                              _size,
                                                              &line);

    for (size_t i = 0;
         ( (result == D_SMTP_OK) &&
           (i < _envelope->recipient_count) );
         ++i)
    {
        line.length = 0;
        result      = d_internal_smtp_build_rcpt(_envelope->recipients[i],
                                                 _envelope->utf8,
                                                 &line);
    }

    return result;
}

/*
d_smtp_client_send
  Checks the envelope and the message's lines before anything is sent.
With PIPELINING, MAIL, every RCPT and DATA go out together and their
replies are read in order; without it, one command at a time. The body
follows, and the report records the accepted recipients and DATA's final
code.
  It runs past 100 lines because it is the send's one sequence - checks,
opening, body, report - each step already a helper of its own.
*/
enum dj_smtp_error
d_smtp_client_send(
    struct dj_smtp_client*         _client,
    const struct dj_smtp_envelope* _envelope,
    const char*                    _message,
    size_t                         _length,
    struct dj_smtp_send_report*    _report
)
{
    // parameter validation first
    if ( (!_client)                          ||
         (!_envelope)                        ||
         (!_envelope->recipients)            ||
         (_envelope->recipient_count == 0)   ||
         ( (!_message) &&
           (_length > 0) ) )
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    if (_client->state != D_SMTP_CLIENT_READY)
    {
        return D_SMTP_ERROR_STATE;
    }

    if (_report)
    {
        _report->accepted  = 0;
        _report->data_code = 0;
        _report->delivered = 0;
    }

    // each delivery is 0 until its recipient is accepted
    for (size_t i = 0;
         ( (_report)             &&
           (_report->deliveries) &&
           (i < _envelope->recipient_count) );
         ++i)
    {
        memset(&_report->deliveries[i],
               0,
               sizeof(_report->deliveries[i]));
    }

    enum dj_smtp_error result = d_internal_smtp_check_envelope(_client,
                                                               _envelope,
                                                               _length);

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_check_lines(_message,
                                             _length);
    }

    if (result != D_SMTP_OK)
    {
        return result;
    }

    const bool                     pipelined =
        ((_client->capabilities.extensions &
          D_SMTP_EXTENSION_PIPELINING) != 0u);
    struct dj_internal_smtp_finals finals    =
    {
        .replies  = (_report) ? _report->deliveries : NULL,
        .capacity = ( (_report) &&
                      (_report->deliveries) ) ? _envelope->recipient_count
                                              : 0u,
        .marked   = true
    };

    result = (pipelined) ? d_internal_smtp_open_pipelined(_client,
                                                          _envelope,
                                                          _length,
                                                          _report)
                         : d_internal_smtp_open_serial(_client,
                                                       _envelope,
                                                       _length,
                                                       _report);

    // no data went: no recipient is awaiting a reply to it
    if (result != D_SMTP_OK)
    {
        d_internal_smtp_unawaited(&finals);

        return result;
    }

    result = d_internal_smtp_body(_client,
                                  (_message) ? _message : "",
                                  _length,
                                  &finals);

    if ( (_report) &&
         (finals.count > 0u) )
    {
        // the reply last read, which a hang-up after it has since cleared
        _report->data_code = finals.last;
        _report->delivered = finals.delivered;
    }

    return result;
}

/*
d_smtp_client_reset
  RSET, expecting 2yz; a success ends any transaction, and its
SMTPUTF8 choice with it.
*/
enum dj_smtp_error
d_smtp_client_reset(
    struct dj_smtp_client* _client
)
{
    // parameter validation first
    if (!_client)
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    if ( (_client->state != D_SMTP_CLIENT_READY) &&
         (_client->state != D_SMTP_CLIENT_MAIL) )
    {
        return D_SMTP_ERROR_STATE;
    }

    const enum dj_smtp_error result = d_internal_smtp_command(_client,
                                                              "RSET\r\n",
                                                              2u);

    if (result == D_SMTP_OK)
    {
        _client->state    = D_SMTP_CLIENT_READY;
        _client->utf8     = false;
        _client->accepted = 0u;
    }

    return result;
}

/*
d_smtp_client_noop
  NOOP, expecting 2yz, in any state with a session to keep alive.
*/
enum dj_smtp_error
d_smtp_client_noop(
    struct dj_smtp_client* _client
)
{
    // parameter validation first
    if (!_client)
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    if ( (_client->state != D_SMTP_CLIENT_HELLO) &&
         (_client->state != D_SMTP_CLIENT_READY) &&
         (_client->state != D_SMTP_CLIENT_MAIL) )
    {
        return D_SMTP_ERROR_STATE;
    }

    return d_internal_smtp_command(_client,
                                   "NOOP\r\n",
                                   2u);
}

/*
d_smtp_client_quit
  QUIT, expecting 2yz. The client is QUIT whatever the reply, since
the session ends either way; close() releases it.
*/
enum dj_smtp_error
d_smtp_client_quit(
    struct dj_smtp_client* _client
)
{
    // parameter validation first
    if (!_client)
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    if ( (_client->state != D_SMTP_CLIENT_HELLO) &&
         (_client->state != D_SMTP_CLIENT_READY) &&
         (_client->state != D_SMTP_CLIENT_MAIL) )
    {
        return D_SMTP_ERROR_STATE;
    }

    const enum dj_smtp_error result = d_internal_smtp_command(_client,
                                                              "QUIT\r\n",
                                                              2u);

    _client->state = D_SMTP_CLIENT_QUIT;

    return result;
}

/*
d_smtp_client_close
  The TLS session goes first, sending close_notify where it still can; then
a connection connect() opened. What explains the session's end - the last
reply, the causes kept - survives for the caller.
*/
void
d_smtp_client_close(
    struct dj_smtp_client* _client
)
{
    // parameter validation first
    if (!_client)
    {
        return;
    }

    // the TLS session this client made, ended in an orderly way if it can be
    if (_client->has_tls)
    {
        (void)d_tls_session_shutdown(&_client->tls);
        d_tls_session_destroy(&_client->tls);
        _client->has_tls = false;
    }

    // a connection connect() opened; an attached one is its owner's
    if (_client->owns_tcp)
    {
        d_tcp_connection_close(&_client->tcp);
        _client->owns_tcp = false;
    }

    d_smtp_reader_discard(&_client->reader);
    d_smtp_capabilities_clear(&_client->capabilities);

    _client->reader.connection = NULL;
    _client->connection        = NULL;
    _client->state             = D_SMTP_CLIENT_CLOSED;
    _client->secure            = false;
    _client->authenticated     = false;
    _client->utf8              = false;

    return;
}

/*
d_smtp_client_tls_session
  Only a live session is offered: close releases it.
*/
const struct dj_tls_session*
d_smtp_client_tls_session(
    const struct dj_smtp_client* _client
)
{
    return ( (_client) &&
             (_client->has_tls) ) ? &_client->tls
                                  : NULL;
}

/**
 * @brief Appends the machine's name, when it is fully qualified and valid as
 *        EHLO's argument.
 *
 * @param[in,out] _buffer  appended to.
 * @return D_SMTP_OK; D_SMTP_ERROR_UNSUPPORTED for a name EHLO cannot use; or
 *         the buffer's error.
 *
 * The machine's name, when it is fully qualified and valid as EHLO's argument;
 * anything else leaves the caller to fall back to an address literal.
 */
static
enum dj_smtp_error
d_internal_smtp_host_name(
    struct dj_smtp_buffer* _buffer
)
{
    char name[D_SMTP_DOMAIN_MAX + 1u] = { 0 };

    if (d_tcp_host_name(name,
                        sizeof(name)) != D_NET_OK)
    {
        return D_SMTP_ERROR_UNSUPPORTED;
    }

    const size_t length = strlen(name);

    if ( (!strchr(name,
                  '.')) ||
         (!d_smtp_domain_is_valid(name,
                                  length,
                                  false)) )
    {
        return D_SMTP_ERROR_UNSUPPORTED;
    }

    return d_smtp_buffer_append(_buffer,
                                name,
                                length);
}

/**
 * @brief Appends the connection's own address as an address literal.
 *
 * @param[in]     _connection  the connection.
 * @param[in,out] _buffer      appended to.
 * @return D_SMTP_OK; D_SMTP_ERROR_UNSUPPORTED for a connection that knows no
 *         address, or not a valid one; or the buffer's error.
 *
 * "[a.b.c.d]" or "[IPv6:...]" for the connection's own address, which must make
 * a valid address literal: a connection that knows none, or reports something
 * else, leaves nothing to offer.
 */
static
enum dj_smtp_error
d_internal_smtp_local_literal(
    const struct dj_net_connection* _connection,
    struct dj_smtp_buffer*          _buffer
)
{
    struct dj_net_endpoint local                      = { .port = 0 };
    char                  text[D_NET_HOST_MAX + 16u] = { 0 };

    d_net_endpoint_init(&local);

    if ( (!d_net_connection_local_endpoint(_connection,
                                           &local)) ||
         (local.host[0] == '\0') )
    {
        return D_SMTP_ERROR_UNSUPPORTED;
    }

    const int written = snprintf(text,
                                 sizeof(text),
                                 (strchr(local.host,
                                         ':')) ? "[IPv6:%s]" : "[%s]",
                                 local.host);

    // only a literal EHLO would take
    if ( (written < 0)                     ||
         ((size_t)written >= sizeof(text)) ||
         (!d_smtp_domain_is_valid(text,
                                  (size_t)written,
                                  false)) )
    {
        return D_SMTP_ERROR_UNSUPPORTED;
    }

    return d_smtp_buffer_append(_buffer,
                                text,
                                (size_t)written);
}

/*
d_smtp_client_identity
  A fully qualified name is preferred over an address literal, as RFC 5321
section 4.1.4 asks.
*/
enum dj_smtp_error
d_smtp_client_identity(
    const struct dj_net_connection* _connection,
    struct dj_smtp_buffer*          _buffer
)
{
    // parameter validation first
    if ( (!_connection) ||
         (!_buffer) )
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    // a fully qualified host name is preferred over an address literal
    if (d_internal_smtp_host_name(_buffer) == D_SMTP_OK)
    {
        return D_SMTP_OK;
    }

    return d_internal_smtp_local_literal(_connection,
                                         _buffer);
}

/**
 * @brief Gives the name to check the server's certificate against.
 *
 * @param[in] _options  the options.
 * @return the name given, else the host connected to; never a unix-domain
 *         socket's path, which is no name.
 */
static
const char*
d_internal_smtp_name_for(
    const struct dj_smtp_client_options* _options
)
{
    return ( (_options->server_name) ||
             (_options->local) ) ? _options->server_name
                                 : _options->host;
}

/**
 * @brief Whether the options' context suits their security mode.
 *
 * @param[in] _options  the options.
 * @return true if it does: a mode that requires TLS needs a usable client
 *         context, STARTTLS_OPTIONAL one if any is given, and plaintext none;
 *         false otherwise.
 */
static
bool
d_internal_smtp_tls_fits(
    const struct dj_smtp_client_options* _options
)
{
    const bool required = ( (_options->security ==
                             D_SMTP_SECURITY_STARTTLS) ||
                            (_options->security == D_SMTP_SECURITY_TLS) );

    // plaintext, or an opportunistic upgrade with nothing to upgrade with
    if ( (_options->security == D_SMTP_SECURITY_NONE) ||
         ( (!required) &&
           (!_options->tls) ) )
    {
        return true;
    }

    return d_internal_smtp_tls_usable(_options->tls,
                                      d_internal_smtp_name_for(_options));
}

/**
 * @brief Gives the port to connect to.
 *
 * @param[in] _options  the options.
 * @return the port given; else 465 for implicit TLS, 587 for STARTTLS
 *         submission, 25 for plaintext relay. An LMTP session's is always
 *         given.
 */
static
unsigned int
d_internal_smtp_port(
    const struct dj_smtp_client_options* _options
)
{
    // a port asked for is the port
    if (_options->port != 0)
    {
        return _options->port;
    }

    // implicit TLS: submissions' port
    if (_options->security == D_SMTP_SECURITY_TLS)
    {
        return D_SMTP_PORT_SUBMISSIONS;
    }

    return (_options->security == D_SMTP_SECURITY_NONE)
           ? D_SMTP_PORT
           : D_SMTP_PORT_SUBMISSION;
}

/**
 * @brief Gives what a failure to open the connection is.
 *
 * @param[in] _error  tcp.h's error.
 * @return D_SMTP_ERROR_RESOLVE for a host not found, by name or by any route,
 *         or an address malformed or not this host's; D_SMTP_ERROR_CONNECT for
 *         a refusal or a failure on the way; a timeout, a lack of memory and a
 *         bad argument as their namesakes.
 */
static
enum dj_smtp_error
d_internal_smtp_connect_error(
    enum dj_net_error _error
)
{
    switch (_error)
    {
        case D_NET_OK:
            return D_SMTP_OK;
        case D_NET_ERROR_UNSUPPORTED:
            return D_SMTP_ERROR_UNSUPPORTED;
        case D_NET_ERROR_INVALID_ARGUMENT:
            return D_SMTP_ERROR_INVALID_ARGUMENT;
        case D_NET_ERROR_OUT_OF_MEMORY:
            return D_SMTP_ERROR_OUT_OF_MEMORY;
        case D_NET_ERROR_TIMED_OUT:
            return D_SMTP_ERROR_TIMED_OUT;
        case D_NET_ERROR_ADDRESS_INVALID:
        case D_NET_ERROR_ADDRESS_UNAVAILABLE:
        case D_NET_ERROR_HOST_UNREACHABLE:
        case D_NET_ERROR_HOST_NOT_FOUND:
            return D_SMTP_ERROR_RESOLVE;
        case D_NET_ERROR_CLOSED:
        case D_NET_ERROR_WOULD_BLOCK:
        case D_NET_ERROR_INTERRUPTED:
        case D_NET_ERROR_CONNECTION_RESET:
        case D_NET_ERROR_CONNECTION_REFUSED:
        case D_NET_ERROR_CONNECTION_ABORTED:
        case D_NET_ERROR_ADDRESS_IN_USE:
        case D_NET_ERROR_NETWORK_DOWN:
        case D_NET_ERROR_ACCESS_DENIED:
        case D_NET_ERROR_MESSAGE_TOO_LARGE:
        case D_NET_ERROR_TOO_MANY_OPEN_FILES:
        case D_NET_ERROR_UNKNOWN:
        case D_NET_ERROR_PROTOCOL:
            break;
    }

    return D_SMTP_ERROR_CONNECT;
}

/**
 * @brief Opens the connection the client owns, TCP or a unix-domain socket's,
 *        and adopts it.
 *
 * @param[in,out] _client   the client.
 * @param[in]     _options  the options.
 * @return D_SMTP_OK; D_SMTP_ERROR_UNSUPPORTED for a socket the build cannot
 *         open; the connection's error, as SMTP's; or the attachment's.
 *
 * Opens the connection the client owns - TCP, or a unix-domain socket's - and
 * adopts it.
 */
static
enum dj_smtp_error
d_internal_smtp_open(
    struct dj_smtp_client*               _client,
    const struct dj_smtp_client_options* _options
)
{
    struct dj_net_endpoint endpoint = { .port = 0 };
    struct dj_tcp_options  tcp      = { .connect_timeout_ms = 0 };
    const size_t          length   = strlen(_options->host);

    // without a socket backend there is nothing to connect with
    if (!d_tcp_available())
    {
        return D_SMTP_ERROR_UNSUPPORTED;
    }

    d_net_endpoint_init(&endpoint);
    d_tcp_options_init(&tcp);
    memcpy(endpoint.host,
           _options->host,
           length + 1u);
    endpoint.port          = (_options->local)
                             ? 0u
                             : (dj_net_port)d_internal_smtp_port(_options);
    endpoint.protocol      = (_options->local) ? D_NET_PROTOCOL_UNIX
                                               : D_NET_PROTOCOL_TCP;
    tcp.connect_timeout_ms = _options->connect_timeout_ms;
    tcp.io_timeout_ms      = _options->io_timeout_ms;

    const enum dj_net_error opened = d_tcp_connect(&_client->tcp,
                                                   &endpoint,
                                                   &tcp);

    if (opened != D_NET_OK)
    {
        _client->reader.net_error = opened;

        return d_internal_smtp_connect_error(opened);
    }

    _client->owns_tcp = true;

    return d_smtp_client_attach(_client,
                                &_client->tcp.base,
                                false);
}

/**
 * @brief Negotiates implicit TLS, then settles the EHLO identity.
 *
 * @param[in,out] _client   the client.
 * @param[in]     _options  the options.
 * @return D_SMTP_OK, or the TLS's or the identity's error.
 *
 * Negotiates implicit TLS, then settles the EHLO identity: the one given, or
 * this machine's - over a unix-domain socket, which has no address to name,
 * "localhost" where the machine has no fully qualified name.
 */
static
enum dj_smtp_error
d_internal_smtp_settle(
    struct dj_smtp_client*               _client,
    const struct dj_smtp_client_options* _options
)
{
    enum dj_smtp_error result = D_SMTP_OK;

    // implicit TLS negotiates before the server says a word (RFC 8314)
    if (_options->security == D_SMTP_SECURITY_TLS)
    {
        result = d_internal_smtp_secure(_client,
                                        _options->tls,
                                        d_internal_smtp_name_for(_options));
    }

    if (result != D_SMTP_OK)
    {
        return result;
    }

    _client->allow_insecure_auth = _options->allow_insecure_auth;

    // the caller's domain for EHLO, when given
    if (_options->helo_domain)
    {
        return d_internal_smtp_set_helo(_client,
                                        _options->helo_domain);
    }

    struct dj_smtp_buffer identity = { .data     = _client->helo,
                                      .capacity = sizeof(_client->helo),
                                      .length   = 0 };

    result = d_smtp_client_identity(&_client->tcp.base,
                                    &identity);

    return ( (result == D_SMTP_ERROR_UNSUPPORTED) &&
             (_options->local) )
           ? d_internal_smtp_set_helo(_client,
                                      "localhost")
           : result;
}

/**
 * @brief Reads the greeting, sends EHLO, then applies the STARTTLS policy.
 *
 * @param[in,out] _client   the client.
 * @param[in]     _options  the options.
 * @return D_SMTP_OK; D_SMTP_ERROR_UNSUPPORTED for a required upgrade not
 *         offered, which fails closed; or the exchange's or the upgrade's
 *         error.
 *
 * Greeting, EHLO, then the STARTTLS policy. A required upgrade that is not
 * offered fails closed: a missing STARTTLS is exactly what a downgrade attack
 * looks like. An optional one is made when offered and there is a context to
 * make it with.
 */
static
enum dj_smtp_error
d_internal_smtp_establish(
    struct dj_smtp_client*               _client,
    const struct dj_smtp_client_options* _options
)
{
    enum dj_smtp_error result = d_smtp_client_greeting(_client);

    if (result == D_SMTP_OK)
    {
        result = d_smtp_client_hello(_client,
                                     NULL);
    }

    if ( (result != D_SMTP_OK) ||
         (_client->secure) )
    {
        return result;
    }

    const bool offered = ((_client->capabilities.extensions &
                           D_SMTP_EXTENSION_STARTTLS) != 0u);

    // STARTTLS when required, or when optional, offered and possible
    if ( (_options->security == D_SMTP_SECURITY_STARTTLS) ||
         ( (_options->security == D_SMTP_SECURITY_STARTTLS_OPTIONAL) &&
           (offered)                                                 &&
           (_options->tls) ) )
    {
        return d_smtp_client_starttls(_client,
                                      _options->tls,
                                      d_internal_smtp_name_for(_options));
    }

    return D_SMTP_OK;
}

/*
d_smtp_client_connect
  Everything the options say is checked before a connection is opened. An
LMTP session over TCP names its port, and never 25 (RFC 2033 section 5).
*/
enum dj_smtp_error
d_smtp_client_connect(
    struct dj_smtp_client*               _client,
    const struct dj_smtp_client_options* _options
)
{
    // parameter validation first
    if ( (!_client)                                 ||
         (!_options)                                ||
         (!_options->host)                          ||
         (_options->host[0] == '\0')                ||
         (strlen(_options->host) > D_NET_HOST_MAX)  ||
         (_options->port > 65535u)                  ||
         (_options->security > D_SMTP_SECURITY_TLS) ||
         (_options->dialect > D_SMTP_DIALECT_LMTP)  ||
         ( (_options->dialect == D_SMTP_DIALECT_LMTP) &&
           (!_options->local)                         &&
           ( (_options->port == 0u) ||
             (_options->port == D_SMTP_PORT) ) )    ||
         (!d_internal_smtp_tls_fits(_options)) )
    {
        return D_SMTP_ERROR_INVALID_ARGUMENT;
    }

    if (_client->state != D_SMTP_CLIENT_CLOSED)
    {
        return D_SMTP_ERROR_STATE;
    }

    // what explained an earlier session's end is forgotten here, where a
    // new one starts, as attach forgets it
    d_smtp_reply_clear(&_client->reply);
    _client->reader.net_error = D_NET_OK;
    _client->tls_status       = D_TLS_OK;

    enum dj_smtp_error result = d_internal_smtp_open(_client,
                                                     _options);

    // the session speaks the options' dialect from its greeting on
    _client->dialect = _options->dialect;

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_settle(_client,
                                        _options);
    }

    if (result == D_SMTP_OK)
    {
        result = d_internal_smtp_establish(_client,
                                           _options);
    }

    // a failed opening leaves nothing behind but what explains it
    if (result != D_SMTP_OK)
    {
        d_smtp_client_close(_client);
    }

    return result;
}
