/*******************************************************************************
* djinterp [net]                                            ftps_tests_support.c
*
* FTPS test support: a deterministic TLS engine and a threaded FTP and FTPS
* server over the TCP transport, shared by the C suite's block loopback
* (ftps_tests_loopback.c) and the C++ suite (ftp_client_tests.cpp).
*   The engine ("toy") frames every message as a TLS record, so the kernel's
* sniffing, pumping, and identity checks all run for real; its "encryption"
* is the identity. Its client contexts cache one session per host and offer
* it again, which is how a real engine resumes the control session on FTPS
* data connections.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/ftps/ftps_tests_support.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.29
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./ftps_tests_support.h"  // corresponding header
// std
#include <stdbool.h>  // bool, true, false
#include <stdio.h>    // printf, snprintf
#include <stdlib.h>   // calloc, free
#include <string.h>   // memcpy, memset, strcmp, strncmp, strlen, strchr
#include <time.h>     // nanosleep, struct timespec
// POSIX
#include <pthread.h>     // pthread_create, pthread_join
#include <sys/socket.h>  // recv, MSG_PEEK, MSG_DONTWAIT
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint16_t,
                                                             // uint32_t


// the toy engine
struct dj_tests_ftps_toy_settings g_toy = { 1, "localhost", 0u };

// dj_tests_ftps_toy_context
//   struct: the toy engine's context: the side it serves, whether a client
// keeps a session to resume, the one it keeps and for which host, and the
// session ids a server has issued.
struct dj_tests_ftps_toy_context
{
    int      server;
    int      cache;
    char     cached_host[256];
    uint32_t cached_id;
    uint32_t next_id;
    uint32_t issued[256];
    size_t   issued_n;
};

// dj_tests_ftps_toy_session
//   struct: one toy session: its context and side, the handshake's state,
// whether it resumed, the close_notify each way, the host, the session ids
// offered and in force, and its records in and out.
struct dj_tests_ftps_toy_session
{
    struct dj_tests_ftps_toy_context* ctx;
    int                               server;
    int                               state;
    int                               resumed;
    int                               peer_closed;
    int                               sent_close;
    char                              host[256];
    uint32_t                          offered;
    uint32_t                          id;
    size_t                            in_len;
    size_t                            out_len;
    size_t                            app_off;
    unsigned char                     in[1 << 17];
    unsigned char                     out[1 << 17];
};

/**
 * @brief Reads a big-endian 32-bit integer from four octets.
 *
 * @param[in] _p  the four octets.
 * @return the integer.
 */
static
uint32_t
be32(
    const unsigned char* _p
)
{
    return ((uint32_t)_p[0] << 24) | ((uint32_t)_p[1] << 16) |
           ((uint32_t)_p[2] << 8) | _p[3];
}

/**
 * @brief Appends one toy record - a five-octet header with the payload's
 *        length, then the payload - to the session's outgoing octets; 0 when it
 *        does not fit.
 *
 * @param[in,out] _s      the toy session.
 * @param[in]     _type   the record's type.
 * @param[in]     _p      the payload.
 * @param[in]     _n      the payload's length.
 * @param[in]     _minor  the record's minor version.
 * @return 1 when queued; 0 when it does not fit.
 */
static
int
toy_queue(
    struct dj_tests_ftps_toy_session* _s,
    unsigned char                     _type,
    const void*                       _p,
    size_t                            _n,
    unsigned char                     _minor
)
{
    // a record the output has no room for is refused whole
    if (_s->out_len + 5 + _n > sizeof _s->out)
    {
        return 0;
    }

    unsigned char* o = _s->out + _s->out_len;
    o[0]             = _type;
    o[1]             = 3;
    o[2]             = _minor;
    o[3]             = (unsigned char)(_n >> 8);
    o[4]             = (unsigned char)_n;
    memcpy(o + 5,
           _p,
           _n);
    _s->out_len += 5 + _n;

    return 1;
}

/**
 * @brief Whether a whole record has arrived: the header's length against the
 *        octets buffered.
 *
 * @param[in]  _s     the toy session.
 * @param[out] _type  receives the record's type.
 * @param[out] _p     receives where its payload starts.
 * @param[out] _n     receives the payload's length.
 * @return 1 when a whole record has arrived; 0 otherwise.
 */
static
int
toy_peek(
    struct dj_tests_ftps_toy_session* _s,
    unsigned char*                    _type,
    const unsigned char**             _p,
    size_t*                           _n
)
{
    // not even a record's header yet
    if (_s->in_len < 5)
    {
        return 0;
    }

    const size_t len = ((size_t)_s->in[3] << 8) | _s->in[4];

    // nor all of its body
    if (_s->in_len < 5 + len)
    {
        return 0;
    }

    *_type = _s->in[0];
    *_p    = _s->in + 5;
    *_n    = len;

    return 1;
}

/**
 * @brief Drops the record at the front of the incoming octets.
 *
 * @param[in,out] _s  the toy session.
 */
static
void
toy_pop(
    struct dj_tests_ftps_toy_session* _s
)
{
    const size_t len = 5 + (((size_t)_s->in[3] << 8) | _s->in[4]);
    memmove(_s->in,
            _s->in + len,
            _s->in_len - len);
    _s->in_len -= len;
    _s->app_off = 0;

    return;
}

/**
 * @brief A context of the toy engine: its role, and the session cache a client
 *        context keeps.
 *
 * @param[in]  _c     the configuration.
 * @param[in]  _plan  the kernel's plan.
 * @param[out] _out   receives the context.
 * @return D_TLS_OK; D_TLS_ERROR_OUT_OF_MEMORY otherwise.
 */
static
enum dj_tls_error
toy_context_create(
    const struct dj_tls_config* _c,
    const struct dj_tls_plan*   _plan,
    void**                      _out
)
{
    struct dj_tests_ftps_toy_context* x = calloc(1,
                                                 sizeof *x);
    (void)_c;
    if (!x)
    {
        return D_TLS_ERROR_OUT_OF_MEMORY;
    }

    x->server  = (_plan->role == D_TLS_ROLE_SERVER);
    x->cache   = g_toy.client_cache;
    x->next_id = 1000;
    *_out       = x;

    return D_TLS_OK;
}

/**
 * @brief Frees a context.
 *
 * @param[in,out] _x  the context; freed.
 */
static
void
toy_context_destroy(
    void* _x
)
{
    free(_x);

    return;
}

/**
 * @brief A session over a context, at the start of its handshake.
 *
 * @param[in]  _ctx   the context.
 * @param[in]  _host  the host checked.
 * @param[in]  _sni   the name sent; NULL for none.
 * @param[out] _out   receives the session.
 * @return D_TLS_OK; D_TLS_ERROR_OUT_OF_MEMORY otherwise.
 */
static
enum dj_tls_error
toy_session_create(
    void*       _ctx,
    const char* _host,
    const char* _sni,
    void**      _out
)
{
    struct dj_tests_ftps_toy_session* s = calloc(1,
                                                 sizeof *s);
    (void)_sni;
    if (!s)
    {
        return D_TLS_ERROR_OUT_OF_MEMORY;
    }

    s->ctx    = _ctx;
    s->server = s->ctx->server;

    // the name a client checks, kept to find its cached session
    if (_host)
    {
        snprintf(s->host,
                 sizeof s->host,
                 "%s",
                 _host);
    }

    *_out = s;

    return D_TLS_OK;
}

/**
 * @brief Frees a session.
 *
 * @param[in,out] _s  the session; freed.
 */
static
void
toy_session_destroy(
    void* _s
)
{
    free(_s);

    return;
}

/**
 * @brief Takes octets the kernel read from the transport into the session's
 *        incoming buffer.
 *
 * @param[in,out] _v  the toy session, as the kernel holds it.
 * @param[in]     _d  the octets.
 * @param[in]     _n  how many.
 * @return D_TLS_OK; D_TLS_ERROR_OUT_OF_MEMORY otherwise.
 */
static
enum dj_tls_error
toy_feed(
    void*       _v,
    const void* _d,
    size_t      _n
)
{
    struct dj_tests_ftps_toy_session* s = _v;

    // input past the buffer is refused
    if (s->in_len + _n > sizeof s->in)
    {
        return D_TLS_ERROR_OUT_OF_MEMORY;
    }

    memcpy(s->in + s->in_len,
           _d,
           _n);
    s->in_len += _n;

    return D_TLS_OK;
}

/**
 * @brief Hands the kernel the octets the session has queued for the transport.
 *
 * @param[in,out] _v    the toy session, as the kernel holds it.
 * @param[out]    _b    receives the octets.
 * @param[in]     _cap  the size of `_b`.
 * @param[out]    _out  receives how many.
 * @return D_TLS_OK, always.
 */
static
enum dj_tls_error
toy_drain(
    void*   _v,
    void*   _b,
    size_t  _cap,
    size_t* _out
)
{
    struct dj_tests_ftps_toy_session* s = _v;
    const size_t                      n = s->out_len < _cap ? s->out_len : _cap;
    memcpy(_b,
           s->out,
           n);
    memmove(s->out,
            s->out + n,
            s->out_len - n);
    s->out_len -= n;
    *_out = n;

    return D_TLS_OK;
}

/**
 * @brief The handshake, as a small state machine over toy records; a client
 *        context offers the session it cached for the host, which is how
 *        resumption is seen.
 *
 * @param[in,out] _v  the toy session, as the kernel holds it.
 * @return D_TLS_OK when done; D_TLS_ERROR_WANT_READ while it waits;
 *         D_TLS_ERROR_HANDSHAKE for a record out of place.
 */
static
enum dj_tls_error
toy_handshake(
    void* _v
)
{
    struct dj_tests_ftps_toy_session* s = _v;
    unsigned char                     t = 0;
    const unsigned char*              p = NULL;
    size_t                            n = 0;

    // a finished handshake is done again as nothing
    if (s->state == 2)
    {
        return D_TLS_OK;
    }

    // the client's side: hello out, then the server's awaited
    if (!s->server)
    {
        // its hello offers the session cached for this host, if any
        if (s->state == 0)
        {
            uint32_t      id   = ( (s->ctx->cache)      &&
                                   (s->ctx->cached_id)  &&
                                   (!strcmp(s->ctx->cached_host,
                                            s->host)) )
                                     ? s->ctx->cached_id
                                     : 0u;
            unsigned char m[6] = { 'C',
                                   'H',
                                   (unsigned char)(id >> 24),
                                   (unsigned char)(id >> 16),
                                   (unsigned char)(id >> 8),
                                   (unsigned char)id };
            s->offered         = id;
            toy_queue(s,
                      22,
                      m,
                      6,
                      1);
            s->state = 1;

            return D_TLS_ERROR_WANT_READ;
        }

        // the server's hello not here yet
        if (!toy_peek(s,
                      &t,
                      &p,
                      &n))
        {
            return D_TLS_ERROR_WANT_READ;
        }

        // anything but the server's hello breaks the handshake
        if ( (t != 22)      ||
             (n != 6)       ||
             (p[0] != 'S')  ||
             (p[1] != 'H') )
        {
            return D_TLS_ERROR_HANDSHAKE;
        }

        s->id      = be32(p + 2);
        s->resumed = ( (s->offered)          &&
                       (s->offered == s->id) );
        toy_pop(s);

        // a caching context remembers this host's session
        if (s->ctx->cache)
        {
            snprintf(s->ctx->cached_host,
                     sizeof s->ctx->cached_host,
                     "%s",
                     s->host);
            s->ctx->cached_id = s->id;
        }

        s->state = 2;

        return D_TLS_OK;
    }

    // the server's side: the client's hello not here yet
    if (!toy_peek(s,
                  &t,
                  &p,
                  &n))
    {
        return D_TLS_ERROR_WANT_READ;
    }

    // anything but the client's hello breaks the handshake
    if ( (t != 22)      ||
         (n != 6)       ||
         (p[0] != 'C')  ||
         (p[1] != 'H') )
    {
        return D_TLS_ERROR_HANDSHAKE;
    }

    const uint32_t offered = be32(p + 2);
    int            known   = 0;
    toy_pop(s);

    // whether the offered session is one this context issued
    for (size_t i = 0; i < s->ctx->issued_n; i++)
    {
        known |= (s->ctx->issued[i] == offered);
    }

    s->resumed = ( (offered) &&
                   (known) );
    s->id      = s->resumed ? offered : ++s->ctx->next_id;

    // a fresh session is issued, while the record has room
    if ( (!s->resumed)            &&
         (s->ctx->issued_n < 256) )
    {
        s->ctx->issued[s->ctx->issued_n++] = s->id;
    }

    unsigned char m[6] = { 'S',
                           'H',
                           (unsigned char)(s->id >> 24),
                           (unsigned char)(s->id >> 16),
                           (unsigned char)(s->id >> 8),
                           (unsigned char)s->id };
    toy_queue(s,
              22,
              m,
              6,
              3);
    s->state = 2;

    return D_TLS_OK;
}

/**
 * @brief Opens the next application record into the caller's buffer.
 *
 * @param[in,out] _v    the toy session, as the kernel holds it.
 * @param[out]    _b    receives the plaintext.
 * @param[in]     _cap  the size of `_b`.
 * @param[out]    _out  receives how many octets.
 * @return D_TLS_OK; D_TLS_ERROR_WANT_READ while a record is incomplete;
 *         D_TLS_ERROR_CLOSED after a close notify; D_TLS_ERROR_PROTOCOL for a
 *         record out of place.
 */
static
enum dj_tls_error
toy_read(
    void*   _v,
    void*   _b,
    size_t  _cap,
    size_t* _out
)
{
    struct dj_tests_ftps_toy_session* s = _v;
    unsigned char                     t = 0;
    const unsigned char*              p = NULL;
    size_t                            n = 0;
    *_out = 0;

    // record by record, until data or the end
    for (;;)
    {
        // after the peer's close_notify, only the end
        if (s->peer_closed)
        {
            return D_TLS_ERROR_CLOSED;
        }

        if (!toy_peek(s,
                      &t,
                      &p,
                      &n))
        {
            return D_TLS_ERROR_WANT_READ;
        }

        // application data: as much as the caller has room for
        if (t == 23)
        {
            size_t k = n - s->app_off;
            if (k > _cap)
            {
                k = _cap;
            }

            memcpy(_b,
                   p + s->app_off,
                   k);
            s->app_off += k;

            // a record read through is dropped
            if (s->app_off == n)
            {
                toy_pop(s);
            }

            // an empty record gives nothing; read on
            if (k)
            {
                *_out = k;

                return D_TLS_OK;
            }

            continue;
        }

        // an alert is the peer's close_notify
        if (t == 21)
        {
            toy_pop(s);
            s->peer_closed = 1;

            return D_TLS_ERROR_CLOSED;
        }

        // a stray handshake record is passed over
        if (t == 22)
        {
            toy_pop(s);
            continue;
        }

        return D_TLS_ERROR_PROTOCOL;
    }
}

/**
 * @brief Queues up to 16384 octets as one application record.
 *
 * @param[in,out] _v    the toy session, as the kernel holds it.
 * @param[in]     _d    the plaintext.
 * @param[in]     _n    how many octets.
 * @param[out]    _out  receives how many were taken.
 * @return D_TLS_OK; D_TLS_ERROR_WANT_READ when the record does not fit what is
 *         queued.
 */
static
enum dj_tls_error
toy_write(
    void*       _v,
    const void* _d,
    size_t      _n,
    size_t*     _out
)
{
    struct dj_tests_ftps_toy_session* s = _v;
    const size_t                      k = _n > 16384 ? 16384 : _n;

    // no room for the record: the caller must wait
    if (!toy_queue(s,
                   23,
                   _d,
                   k,
                   3))
    {
        return D_TLS_ERROR_WANT_READ;
    }

    *_out = k;

    return D_TLS_OK;
}

/**
 * @brief Queues a close notify, so the peer sees an orderly end.
 *
 * @param[in,out] _v  the toy session, as the kernel holds it.
 * @return D_TLS_OK, always.
 */
static
enum dj_tls_error
toy_close(
    void* _v
)
{
    struct dj_tests_ftps_toy_session* s    = _v;
    unsigned char                     a[2] = { 1, 0 };

    // close_notify goes once
    if (!s->sent_close)
    {
        toy_queue(s,
                  21,
                  a,
                  2,
                  3);
        s->sent_close = 1;
    }

    return D_TLS_OK;
}

/**
 * @brief The session's protocol and suite, once the handshake is done.
 *
 * @param[in,out] _v  the toy session, as the kernel holds it.
 * @param[out]    _i  receives the protocol and suite.
 */
static
void
toy_describe(
    void*               _v,
    struct dj_tls_info* _i
)
{
    struct dj_tests_ftps_toy_session* s = _v;

    // no facts before the handshake is done
    if (s->state != 2)
    {
        return;
    }

    _i->version   = D_TLS_VERSION_TLS1_3;
    _i->cipher_id = 0x1301;
    snprintf(_i->cipher,
             sizeof _i->cipher,
             "TLS_AES_128_GCM_SHA256");
    _i->verify  = s->server ? (uint32_t)D_TLS_VERIFY_FLAG_NOT_PERFORMED
                           : g_toy.chain_verdict;
    _i->resumed = (s->resumed != 0);

    return;
}

/**
 * @brief The name in the server's certificate, for a client, once the handshake
 *        is done.
 *
 * @param[in,out] _v      the toy session, as the kernel holds it.
 * @param[in]     _index  the name's index; only 0 is there.
 * @param[out]    _out    receives the name.
 * @return true when there is one; false otherwise.
 */
static
bool
toy_peer_name(
    void*                    _v,
    size_t                   _index,
    struct dj_tls_peer_name* _out
)
{
    struct dj_tests_ftps_toy_session* s = _v;
    if ( (s->server)   ||
         (_index > 0)  ||
         (s->state != 2) )
    {
        return false;
    }

    _out->kind       = D_TLS_NAME_DNS;
    _out->value.data = g_toy.cert_name;
    _out->value.size = strlen(g_toy.cert_name);

    return true;
}

/**
 * @brief A fixed five-octet DER value, so the kernel has a certificate to
 *        fingerprint.
 *
 * @param[in,out] _v    the toy session, as the kernel holds it.
 * @param[out]    _der  receives the DER value.
 * @return true for a client whose handshake is done; false otherwise.
 */
static
bool
toy_peer_certificate(
    void*                 _v,
    struct dj_pack_bytes* _der
)
{
    static const unsigned char        cert[] = { 0x30, 0x03, 0x02, 0x01, 0x01 };
    struct dj_tests_ftps_toy_session* s      = _v;
    if ( (s->server)     ||
         (s->state != 2) )
    {
        return false;
    }

    _der->data = cert;
    _der->size = sizeof cert;

    return true;
}
const struct dj_tls_engine TOY        = { "toy",
                                         D_TLS_BACKEND_OTHER,
                                         D_TLS_ENGINE_TLS1_3       |
                                         D_TLS_ENGINE_SYSTEM_TRUST |
                                         D_TLS_ENGINE_MEMORY_PEM,
                                         toy_context_create,
                                         toy_context_destroy,
                                         toy_session_create,
                                         toy_session_destroy,
                                         toy_feed,
                                         toy_drain,
                                         toy_handshake,
                                         toy_read,
                                         toy_write,
                                         toy_close,
                                         toy_describe,
                                         toy_peer_name,
                                         toy_peer_certificate,
                                         NULL };
static const char          dj_internal_cert_pem[] =
    "-----BEGIN CERTIFICATE-----\nMAMCAQE=\n-----END CERTIFICATE-----\n";
static const char          dj_internal_key_pem[]  =
    "-----BEGIN PRIVATE KEY-----\nMAMCAQE=\n-----END PRIVATE KEY-----\n";

// dj_tests_ftps_connection
//   struct: one of the test server's connections: TCP, the TLS session over it
// once secured, and the bytes read and not yet consumed, [start, end) of buf.
struct dj_tests_ftps_connection
{
    struct dj_tcp_connection tcp;
    struct dj_tls_session    tls;
    int                      secured;
    char                     buf[4096];
    size_t                   start;
    size_t                   end;
};

char       g_big[200000];
const char HELLO[] = "Hello, FTPS!\r\nLine two\r\n";

/**
 * @brief The server's plain reads, over net.h, in the TLS statuses its TLS
 *        reads give; a TLS session reads and writes the same connection itself.
 *
 * @param[in,out] _c    the server's connection.
 * @param[out]    _b    receives the octets.
 * @param[in]     _cap  the size of `_b`.
 * @param[out]    _n    receives how many.
 * @return D_TLS_OK; D_TLS_ERROR_CLOSED at the end; D_TLS_ERROR_TRANSPORT on an
 *         error.
 */
static
enum dj_tls_error
sc_tread(
    struct dj_tests_ftps_connection* _c,
    void*                            _b,
    size_t                           _cap,
    size_t*                          _n
)
{
    struct dj_net_io_result r = d_net_connection_read(&_c->tcp.base,
                                                      _b,
                                                      _cap);
    *_n                       = r.count;

    // the link's failure, whatever it was, is TLS's transport's
    if (r.error != D_NET_OK)
    {
        return D_TLS_ERROR_TRANSPORT;
    }

    return r.count ? D_TLS_OK : D_TLS_ERROR_CLOSED;
}

/**
 * @brief A read on the server's connection: TLS's when it is secured, plain
 *        otherwise.
 *
 * @param[in,out] _c    the server's connection.
 * @param[out]    _b    receives the octets.
 * @param[in]     _cap  the size of `_b`.
 * @param[out]    _n    receives how many.
 * @return the read's status.
 */
static
enum dj_tls_error
sc_read(
    struct dj_tests_ftps_connection* _c,
    void*                            _b,
    size_t                           _cap,
    size_t*                          _n
)
{
    // under TLS once secured; plain TCP before
    if (_c->secured)
    {
        return d_tls_session_read(&_c->tls,
                                  _b,
                                  _cap,
                                  _n);
    }

    return sc_tread(_c,
                    _b,
                    _cap,
                    _n);
}

/**
 * @brief Writes the whole buffer, through TLS when the connection is secured.
 *
 * @param[in,out] _c  the server's connection.
 * @param[in]     _d  the octets.
 * @param[in]     _n  how many.
 * @return 1 when every octet was written; 0 otherwise.
 */
static
int
sc_write(
    struct dj_tests_ftps_connection* _c,
    const char*                      _d,
    size_t                           _n
)
{
    size_t w = 0;

    // under TLS once secured; plain TCP before
    if (_c->secured)
    {
        return d_tls_session_write_all(&_c->tls,
                                       _d,
                                       _n,
                                       &w) == D_TLS_OK;
    }

    return d_net_write_all(&_c->tcp.base,
                           _d,
                           _n,
                           NULL) == D_NET_OK;
}

/**
 * @brief Writes one reply line.
 *
 * @param[in,out] _c     the server's connection.
 * @param[in]     _text  the line, its CRLF among it.
 * @return 1 when written; 0 otherwise.
 */
static
int
sc_say(
    struct dj_tests_ftps_connection* _c,
    const char*                      _text
)
{
    return sc_write(_c,
                    _text,
                    strlen(_text));
}

/**
 * @brief Reads one command line, up to its CRLF.
 *
 * @param[in,out] _c     the server's connection.
 * @param[out]    _line  receives the line, without its CRLF, terminated.
 * @param[in]     _cap   the size of `_line`.
 * @return 1 when a line was read; 0 otherwise.
 */
static
int
sc_line(
    struct dj_tests_ftps_connection* _c,
    char*                            _line,
    size_t                           _cap
)
{
    size_t len = 0;

    // a line at a time, refilling the buffer as it runs dry
    for (;;)
    {
        while (_c->start < _c->end)
        {
            const char ch = _c->buf[_c->start++];

            // a line ends at LF, a CR before it dropped
            if (ch == '\n')
            {
                if ( (len)                    &&
                     (_line[len - 1] == '\r') )
                {
                    len--;
                }

                _line[len] = 0;

                return 1;
            }

            // what will not fit is dropped; the line still ends
            if (len + 1 < _cap)
            {
                _line[len++] = ch;
            }
        }

        size_t n = 0;

        // the end, or a failure, before the line ended
        if (sc_read(_c,
                    _c->buf,
                    sizeof _c->buf,
                    &n) != D_TLS_OK)
        {
            return 0;
        }

        _c->start = 0;
        _c->end   = n;
    }
}

/**
 * @brief Secures a server connection with the server's toy context.
 *
 * @param[in,out] _s  the server.
 * @param[in,out] _c  the server's connection.
 * @return 1 when secured; 0 otherwise.
 */
static
int
sc_secure(
    struct dj_tests_ftps_server*     _s,
    struct dj_tests_ftps_connection* _c
)
{
    struct dj_pack_text none = { "", 0 };
    if (d_tls_session_init(&_c->tls,
                           &_s->tls,
                           &_c->tcp.base,
                           none) != D_TLS_OK)
    {
        return 0;
    }

    // a failed handshake leaves the connection plain
    if (d_tls_session_handshake(&_c->tls) != D_TLS_OK)
    {
        d_tls_session_destroy(&_c->tls);

        return 0;
    }

    _c->secured = 1;

    return 1;
}

/**
 * @brief Closes a server connection, with a close notify first when it is
 *        secured and the end is orderly.
 *
 * @param[in,out] _c        the server's connection.
 * @param[in]     _orderly  whether the end is orderly.
 */
static
void
sc_close(
    struct dj_tests_ftps_connection* _c,
    int                              _orderly
)
{
    // a secured connection ends its TLS first
    if (_c->secured)
    {
        // with close_notify, unless the test truncates it
        if (_orderly)
        {
            (void)d_tls_session_shutdown(&_c->tls);
        }

        d_tls_session_destroy(&_c->tls);
        _c->secured = 0;
    }

    d_tcp_connection_close(&_c->tcp);

    return;
}

/**
 * @brief Opens the data connection a transfer command needs; 0 on failure, 2
 *        when TLS did not resume and the configuration requires it.
 *
 * @param[in,out] _s       the server.
 * @param[out]    _d       the data connection.
 * @param[in,out] _pl      the passive listener, when one is open.
 * @param[in,out] _target  the client's address, for an active connection.
 * @param[in]     _prot    the protection asked: 'P' private, 'C' clear.
 * @return 1 when open; 0 on failure; 2 when TLS did not resume and the
 *         configuration requires it.
 */
static
int
srv_data(
    struct dj_tests_ftps_server*     _s,
    struct dj_tests_ftps_connection* _d,
    struct dj_tcp_listener*          _pl,
    struct dj_ftp_endpoint*          _target,
    char                             _prot
)
{
    int ok = 0;
    memset(_d,
           0,
           sizeof *_d);
    d_tcp_connection_init(&_d->tcp);

    // active mode: the server connects to the client's port
    if (_target->family != D_FTP_FAMILY_NONE)
    {
        struct dj_net_endpoint e = { 0 };
        struct dj_pack_text    h = { _target->address,
                                    strlen(_target->address) };
        d_net_endpoint_init(&e);
        ok = ( (d_net_endpoint_set(&e,
                                   h,
                                   _target->port,
                                   D_NET_PROTOCOL_TCP) ==
                    D_NET_OK)                    &&
               (d_tcp_connect(&_d->tcp,
                              &e,
                              NULL) == D_NET_OK) );
        _target->family = D_FTP_FAMILY_NONE;
    }
    else
    {
        ok = d_tcp_accept(_pl,
                          &_d->tcp) == D_NET_OK;
        d_tcp_listener_close(_pl);
    }

    // no data connection: 425
    if (!ok)
    {
        return 0;
    }

    // PROT C: the data stays plain
    if (_prot != 'P')
    {
        _s->data_plain++;

        return 1;
    }

    if (!sc_secure(_s,
                   _d))
    {
        sc_close(_d,
                 0);

        return 0;
    }

    struct dj_tls_info info = { 0 };
    d_tls_session_info(&_d->tls,
                       &info);

    // how many data sessions resumed the control's, and how many did not
    if (info.resumed)
    {
        _s->data_resumed++;
    }
    else
    {
        _s->data_fresh++;
    }

    // a server that requires reuse refuses a fresh session: 522
    if ( (_s->cfg.require_reuse) &&
         (!info.resumed) )
    {
        sc_close(_d,
                 0);

        return 2;
    }

    _s->data_tls++;

    return 1;
}

/**
 * @brief Listens on an ephemeral port of 127.0.0.1 for a passive data
 *        connection, giving the port; 0 on failure.
 *
 * @param[out] _pl    the listener.
 * @param[out] _port  receives the port.
 * @return 1 when listening; 0 otherwise.
 */
static
int
srv_listen_pasv(
    struct dj_tcp_listener* _pl,
    uint16_t*               _port
)
{
    struct dj_net_endpoint e = { 0 };
    struct dj_pack_text    h = { "127.0.0.1", 9 };
    d_net_endpoint_init(&e);
    d_tcp_listener_close(_pl);
    if ( (d_net_endpoint_set(&e,
                             h,
                             0,
                             D_NET_PROTOCOL_TCP) != D_NET_OK)  ||
         (d_tcp_listen(_pl,
                       &e,
                       NULL) != D_NET_OK)                      ||
         (!d_tcp_listener_local_endpoint(_pl,
                                         &e)) )
    {
        return 0;
    }

    *_port = e.port;

    return 1;
}

/**
 * @brief Sends hello.txt or big.bin over the data connection.
 *
 * @param[in,out] _s     the server.
 * @param[in]     _ctl   the control connection.
 * @param[in,out] _d     the data connection.
 * @param[in]     _name  the file's name.
 */
static
void
srv_send_file(
    struct dj_tests_ftps_server*     _s,
    struct dj_tests_ftps_connection* _ctl,
    struct dj_tests_ftps_connection* _d,
    const char*                      _name
)
{
    if (!strcmp(_name,
                "big.bin"))
    {
        sc_write(_d,
                 g_big,
                 sizeof g_big);
    }
    else
    {
        sc_write(_d,
                 HELLO,
                 strlen(HELLO));
    }

    sc_close(_d,
             !_s->cfg.truncate);
    sc_say(_ctl,
           "226 Transfer complete\r\n");

    return;
}

/**
 * @brief Receives an upload, keeping as much of it as fits in the server's
 *        record.
 *
 * @param[in,out] _s    the server.
 * @param[in]     _ctl  the control connection.
 * @param[in,out] _d    the data connection.
 */
static
void
srv_receive_file(
    struct dj_tests_ftps_server*     _s,
    struct dj_tests_ftps_connection* _ctl,
    struct dj_tests_ftps_connection* _d
)
{
    char              b[1024];  // filled before it is read
    size_t            n       = 0;
    enum dj_tls_error st      = D_TLS_OK;
    _s->stored_len = 0;

    // the upload, until its end
    while ((st = sc_read(_d,
                         b,
                         sizeof b,
                         &n)) == D_TLS_OK)
    {
        if (_s->stored_len + n <= sizeof _s->stored)
        {
            memcpy(_s->stored + _s->stored_len,
                   b,
                   n);
            _s->stored_len += n;
        }
    }

    _s->upload_clean = (st == D_TLS_ERROR_CLOSED);
    // like vsftpd, answer close_notify with close_notify - after a pause that
    // shows whether the client waited for it: one that closed at once has left
    // an end of stream to peek at by now
    if ( (_d->secured)      &&
         (_s->upload_clean) )
    {
        struct timespec pause = { 0, 100000000L };
        char            peek  = 0;
        nanosleep(&pause,
                  NULL);
        _s->upload_waited = (recv((int)d_tcp_connection_native(&_d->tcp),
                                  &peek,
                                  1,
                                  MSG_PEEK | MSG_DONTWAIT) != 0);
    }

    sc_close(_d,
             1);
    sc_say(_ctl,
           _s->upload_clean ? "226 Stored\r\n" : "426 Upload truncated\r\n");

    return;
}

/**
 * @brief The session, on its own thread: the greeting, then one command after
 *        another until QUIT, answered as the configuration says.
 *
 * @param[in,out] _arg  the server, as the thread was given it.
 * @return NULL, always.
 */
static
void*
srv_main(
    void* _arg
)
{
    struct dj_tests_ftps_server*    s      = _arg;
    struct dj_tests_ftps_connection ctl    = { 0 };
    struct dj_tests_ftps_connection d      = { 0 };
    struct dj_tcp_listener          pl     = { 0 };
    struct dj_ftp_endpoint          target = { .family = D_FTP_FAMILY_NONE };

    char     line[1024];  // filled before it is read
    char     out[256];  // filled before it is read
    char     prot       = 'C';
    uint16_t port       = 0;
    memset(&ctl,
           0,
           sizeof ctl);
    d_tcp_connection_init(&ctl.tcp);
    d_tcp_listener_init(&pl);

    // no client came
    if (d_tcp_accept(&s->listener,
                     &ctl.tcp) != D_NET_OK)
    {
        return NULL;
    }

    if ( (s->cfg.implicit)  &&
         (!sc_secure(s,
                     &ctl)) )
    {
        sc_close(&ctl,
                 0);

        return NULL;
    }

    sc_say(&ctl,
           "220 Test FTPS server ready\r\n");

    // one command at a time, until the client goes
    while (sc_line(&ctl,
                   line,
                   sizeof line))
    {
        const char* arg1 = strchr(line,
                                  ' ');
        arg1             = arg1 ? arg1 + 1 : "";
        if (!strncmp(line,
                     "USER ",
                     5))
        {
            if (!ctl.secured)
            {
                s->saw_user_in_clear = 1;
            }

            sc_say(&ctl,
                   "331 Password required\r\n");
        }
        else if (!strncmp(line,
                          "PASS ",
                          5))
        {
            const int ok = ( (!strcmp(arg1,
                                      "secret"))     ||
                             (!strcmp(arg1,
                                      "anonymous@")) );
            s->logins += ok;
            sc_say(&ctl,
                   ok ? "230 Logged in\r\n" : "530 Login incorrect\r\n");
        }
        else if (!strcmp(line,
                         "AUTH TLS"))
        {
            if (s->cfg.refuse_auth)
            {
                sc_say(&ctl,
                       "504 AUTH not supported\r\n");
                continue;
            }

            sc_say(&ctl,
                   s->cfg.inject ? "234 Proceed\r\n230 Injected login\r\n"
                   : "234 Proceed\r\n");
            if (!sc_secure(s,
                           &ctl))
            {
                break;
            }
        }
        else if (!strcmp(line,
                         "PBSZ 0"))
        {
            sc_say(&ctl,
                   "200 PBSZ=0\r\n");
        }
        else if (!strncmp(line,
                          "PROT ",
                          5))
        {
            prot = arg1[0];
            sc_say(&ctl,
                   "200 Protection level set\r\n");
        }
        else if (!strcmp(line,
                         "FEAT"))
        {
            sc_say(&ctl,
                   "211-Features:\r\n EPSV\r\n PASV\r\n");
            if (!s->cfg.no_mlst)
            {
                sc_say(&ctl,
                       " MLST type*;size*;modify*;\r\n");
            }

            sc_say(&ctl,
                   " UTF8\r\n AUTH TLS\r\n PBSZ\r\n PROT\r\n211 End\r\n");
        }
        else if (!strcmp(line,
                         "OPTS UTF8 ON"))
        {
            sc_say(&ctl,
                   "200 UTF8 on\r\n");
        }
        else if (!strncmp(line,
                          "TYPE ",
                          5))
        {
            s->type = arg1[0];
            sc_say(&ctl,
                   "200 Type set\r\n");
        }
        else if (!strcmp(line,
                         "EPSV"))
        {
            s->epsv_count++;
            if ( (s->cfg.refuse_epsv)      ||
                 (!srv_listen_pasv(&pl,
                                   &port)) )
            {
                sc_say(&ctl,
                       "500 EPSV not understood\r\n");
                continue;
            }

            snprintf(out,
                     sizeof out,
                     "229 Entering Extended Passive Mode (|||%u|)\r\n",
                     port);
            sc_say(&ctl,
                   out);
        }
        else if (!strcmp(line,
                         "PASV"))
        {
            if (!srv_listen_pasv(&pl,
                                 &port))
            {
                sc_say(&ctl,
                       "425 No port\r\n");
                continue;
            }

            snprintf(out,
                     sizeof out,
                     "227 Entering Passive Mode (%s,%u,%u).\r\n",
                     s->cfg.bogus_pasv ? "10,255,255,1" : "127,0,0,1",
                     port >> 8,
                     port & 0xFF);
            sc_say(&ctl,
                   out);
        }
        else if (!strncmp(line,
                          "EPRT ",
                          5))
        {
            sc_say(&ctl,
                   d_ftp_parse_eprt(arg1,
                                    strlen(arg1),
                                    &target) == D_FTP_OK
                   ? "200 EPRT ok\r\n"
                   : "501 Bad EPRT\r\n");
        }
        else if (!strncmp(line,
                          "PORT ",
                          5))
        {
            sc_say(&ctl,
                   d_ftp_parse_port(arg1,
                                    strlen(arg1),
                                    &target) == D_FTP_OK
                   ? "200 PORT ok\r\n"
                   : "501 Bad PORT\r\n");
        }
        else if ( (!strncmp(line,
                            "RETR ",
                            5))      ||
                  (!strncmp(line,
                            "STOR ",
                            5))      ||
                  (!strcmp(line,
                           "MLSD"))  ||
                  (!strcmp(line,
                           "LIST")) )
        {
            sc_say(&ctl,
                   "150 Opening data connection\r\n");
            const int r = srv_data(s,
                                   &d,
                                   &pl,
                                   &target,
                                   prot);
            if (r == 2)
            {
                sc_say(&ctl,
                       "522 SSL connection failed: session reuse required\r\n");
                continue;
            }

            if (r == 0)
            {
                sc_say(&ctl,
                       "425 Cannot open data connection\r\n");
                continue;
            }

            if (line[0] == 'R')
            {
                srv_send_file(s,
                              &ctl,
                              &d,
                              arg1);
            }
            else if (line[0] == 'S')
            {
                srv_receive_file(s,
                                 &ctl,
                                 &d);
            }
            else
            {
                sc_say(
                    &d,
                    line[0] == 'M'
                        ? "type=file;size=24;modify=20260925123456; "
                          "hello.txt\r\ntype=dir;modify=20260101000000; pub\r\n"
                        : "-rw-r--r-- 1 u g 24 Sep 25 12:34 hello.txt\r\n");
                sc_close(&d,
                         1);
                sc_say(&ctl,
                       "226 Listing sent\r\n");
            }
        }
        else if (!strncmp(line,
                          "SIZE ",
                          5))
        {
            sc_say(&ctl,
                   "213 24\r\n");
        }
        else if (!strcmp(line,
                         "CCC"))
        {
            char   b[16];  // filled before it is read
            size_t n = 0;
            // the client's close_notify first: it sends nothing more until ours
            // arrives, so no plaintext can be read ahead with it
            sc_say(&ctl,
                   "200 CCC ok\r\n");
            s->ccc_done = (d_tls_session_read(&ctl.tls,
                                              b,
                                              sizeof b,
                                              &n) ==
                           D_TLS_ERROR_CLOSED);
            (void)d_tls_session_shutdown(&ctl.tls);
            d_tls_session_destroy(&ctl.tls);
            ctl.secured = 0;
        }
        else if (!strcmp(line,
                         "QUIT"))
        {
            sc_say(&ctl,
                   "221 Goodbye\r\n");
            break;
        }
        else
        {
            sc_say(&ctl,
                   "502 Command not implemented\r\n");
        }
    }

    sc_close(&ctl,
             1);
    d_tcp_listener_close(&pl);

    return NULL;
}

/*
d_tests_ftps_server_start
  Opens the listener on an ephemeral port of 127.0.0.1, secures it with the
toy engine's server context, and serves one session on its own thread.
*/
int
d_tests_ftps_server_start(
    struct dj_tests_ftps_server*       _s,
    struct dj_tests_ftps_server_config _cfg
)
{
    struct dj_tls_config   c = { 0 };
    struct dj_ftp_endpoint e = { .family = D_FTP_FAMILY_IPV4 };
    memset(_s,
           0,
           sizeof *_s);
    _s->cfg = _cfg;
    d_tls_config_init(&c,
                      D_TLS_ROLE_SERVER);
    c.certificate_pem.data   = dj_internal_cert_pem;
    c.certificate_pem.length = strlen(dj_internal_cert_pem);
    c.private_key_pem.data   = dj_internal_key_pem;
    c.private_key_pem.length = strlen(dj_internal_key_pem);
    const enum dj_tls_error st = d_tls_context_init(&_s->tls,
                                                    &TOY,
                                                    &c);
    if (st != D_TLS_OK)
    {
        printf("server context: %s\n",
               d_tls_error_name(st));

        return 0;
    }

    {
        struct dj_net_endpoint ne = { 0 };
        struct dj_pack_text    h  = { "127.0.0.1", 9 };
        d_net_endpoint_init(&ne);
        d_tcp_listener_init(&_s->listener);
        if ( (d_net_endpoint_set(&ne,
                                 h,
                                 0,
                                 D_NET_PROTOCOL_TCP) != D_NET_OK)  ||
             (d_tcp_listen(&_s->listener,
                           &ne,
                           NULL) != D_NET_OK)                      ||
             (!d_tcp_listener_local_endpoint(&_s->listener,
                                             &ne)) )
        {
            return 0;
        }

        _s->port = ne.port;
        (void)e;
    }

    return pthread_create(&_s->thread,
                          NULL,
                          srv_main,
                          _s) == 0;
}

/*
d_tests_ftps_server_stop
  Joins the session's thread, then releases the listener and the context.
*/
void
d_tests_ftps_server_stop(
    struct dj_tests_ftps_server* _s
)
{
    pthread_join(_s->thread,
                 NULL);
    d_tcp_listener_close(&_s->listener);
    d_tls_context_destroy(&_s->tls);

    return;
}
