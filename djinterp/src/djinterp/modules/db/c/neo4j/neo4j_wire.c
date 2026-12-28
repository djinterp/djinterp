/*******************************************************************************
* djinterp [db]                                                     neo4j_wire.c
*
* Implementation of neo4j_internal.h's sections 5 and 6: failures, the
* connection and all that is said while it is made, and messages in chunks.
*   A connection opens with Bolt's handshake, which is older than its messages:
* a preamble, and four proposals of a version. The first asks for the manifest,
* by which a server of Neo4j 5.26 or later lists what it speaks and the client
* chooses; the second is for the servers before it. Then HELLO says who this
* side is, LOGON who the user is, and, for neo4j://, ROUTE asks where the
* servers of the cluster are.
*   A message is cut into chunks, each after its size in two bytes, and ends
* with a size of zero. A chunk's size is all the wire ever says, so a message is
* gathered as it comes and refused once it passes D_CFG_NEO4J_MESSAGE_MAX. Zeros
* between messages are the server showing it is still there.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/neo4j/neo4j_wire.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./neo4j_internal.h"  // corresponding header
// std
#include <stdarg.h>  // va_end, va_list, va_start
#include <stdio.h>   // vsnprintf
#include <stdlib.h>  // free, malloc
#include <string.h>  // memcpy, strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/c/dtime.h"  // d_monotonic_time_ms
#include "../../../../../../inc/djinterp/c/dversion.h"  // D_VERSION_STRING
#include "../../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_text
#include "../../../../../../inc/djinterp/modules/db/c/db_common.h"  // D_DB_*
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_common.h"  // the results
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_value.h"  // d_neo4j_value_find
#include "../../../../../../inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_common.h"  // D_INTERNAL_NEO4J*
#include "../../../../../../inc/djinterp/modules/net/c/codec/codec_digest.h"  // d_net_wipe
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // d_net_write_all
#include "../../../../../../inc/djinterp/modules/net/c/tcp/tcp.h"  // d_tcp_connect
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls.h"  // d_tls_session_*
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls_openssl.h"  // d_tls_engine_openssl
#include "../db_internal.h"  // dj_internal_db_buffer, dj_internal_db_names
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t

#if (D_INTERNAL_NEO4J == 1)


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// CHUNK_MAX
//   constant: the most bytes one chunk holds, its size being two bytes wide.
static const size_t CHUNK_MAX = 65535u;

// BUFFER_KEPT
//   constant: the largest buffer a handle keeps from one message to the next,
// so that one large message does not cost its room for good.
static const size_t BUFFER_KEPT = 1048576u;

// MANIFEST
//   constant: the reply of a server that will list the versions it speaks.
static const uint32_t MANIFEST = 0x000001FFu;

// MANIFEST_MAX
//   constant: the most entries such a list may have; servers send under ten.
static const uint64_t MANIFEST_MAX = 256u;

// REPLY_HTTP
//   constant: "HTTP", what a web server answers the handshake with.
static const uint32_t REPLY_HTTP = 0x48545450u;

// dj_internal_neo4j_handshake
//   table: what opens a connection: the preamble; the manifest asked for; 5.8
// or any minor version below it; and two proposals of nothing.
static const unsigned char dj_internal_neo4j_handshake[] =
{
    0x60u, 0x60u, 0xB0u, 0x17u,
    0x00u, 0x00u, 0x01u, 0xFFu,
    0x00u, 0x08u, 0x08u, 0x05u,
    0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u
};

// dj_internal_neo4j_goodbye
//   table: a GOODBYE as it goes over the wire, one chunk and the end of it.
static const unsigned char dj_internal_neo4j_goodbye[] =
{
    0x00u, 0x02u, 0xB0u, 0x02u, 0x00u, 0x00u
};

// dj_internal_neo4j_versions
//   table: the versions of Bolt the layer speaks, MAJOR*100 + MINOR, the best
// first. There is no 5.5: it was never released.
static const unsigned dj_internal_neo4j_versions[] =
{
    601u, 600u, 508u, 507u, 506u, 504u, 503u, 502u, 501u, 500u
};


//==============================================================================
// 5.  FAILURES
//==============================================================================

// 5.1    Recording
//------------------------------------------------------------------------------
/**
 * @brief Copies a text into one of the handle's own, cut to what fits.
 *
 * @param[out] _to        receives the text, NUL-terminated.
 * @param[in]  _capacity  its size, at least 1.
 * @param[in]  _text      the text; `NULL` reads as "".
 */
static
void
d_internal_copy_text(
    char*       _to,
    size_t      _capacity,
    const char* _text
)
{
    const size_t size = (_text) ? strlen(_text)
                                : 0u;
    const size_t kept = (size < _capacity) ? size
                                           : (_capacity - 1u);

    // memcpy takes no NULL, even for nothing
    if (kept > 0u)
    {
        memcpy(_to,
               _text,
               kept);
    }

    _to[kept] = '\0';

    return;
}

/**
 * @brief Records a failure in place of the one before it.
 *
 * @param[in,out] _failure  where.
 * @param[in]     _result   the failure.
 * @param[in]     _text     its message; may be `NULL` when `_size` is 0.
 * @param[in]     _size     the message's length.
 * @param[in]     _name     the server's code; `NULL` for none.
 * @param[in]     _status   its GQLSTATUS; `NULL` for none.
 *
 * A message there is no memory for is left empty, and d_neo4j_error_message
 * then gives the result's own words. A NUL in one, which a name it quotes may
 * hold, would hide the rest, and becomes a space.
 */
static
void
d_internal_record(
    struct dj_internal_neo4j_failure* _failure,
    int                               _result,
    const char*                       _text,
    size_t                            _size,
    const char*                       _name,
    const char*                       _status
)
{
    _failure->result      = _result;
    _failure->text.length = 0u;
    d_internal_copy_text(_failure->name,
                         sizeof(_failure->name),
                         _name);
    d_internal_copy_text(_failure->gql,
                         sizeof(_failure->gql),
                         _status);

    // the message, and a NUL after it
    if ( (!d_internal_db_buffer_append(&_failure->text,
                                       _text,
                                       _size)) ||
         (!d_internal_db_buffer_append(&_failure->text,
                                       "",
                                       1u)) )
    {
        _failure->text.length = 0u;
    }

    for (size_t i = 0u; (i + 1u) < _failure->text.length; ++i)
    {
        if (_failure->text.data[i] == '\0')
        {
            _failure->text.data[i] = ' ';
        }
    }

    return;
}

/*
d_neo4j_internal_set_failure
  The layer's own failures have no code of the server's.
*/
void
d_neo4j_internal_set_failure(
    struct dj_internal_neo4j_failure* _failure,
    int                               _result,
    const char*                       _words
)
{
    d_internal_record(_failure,
                      _result,
                      _words,
                      strlen(_words),
                      NULL,
                      NULL);

    return;
}

/*
d_neo4j_internal_copy_failure
  The text's length counts the NUL after it, which is written anew.
*/
void
d_neo4j_internal_copy_failure(
    struct dj_internal_neo4j_failure*       _to,
    const struct dj_internal_neo4j_failure* _from
)
{
    const size_t size = (_from->text.length > 0u) ? (_from->text.length - 1u)
                                                  : 0u;

    d_internal_record(_to,
                      _from->result,
                      _from->text.data,
                      size,
                      _from->name,
                      _from->gql);

    return;
}

/*
d_neo4j_internal_fail
  The words are made in a buffer that holds a host's name and a sentence around
it, and are cut there where a name is longer still.
*/
int
d_neo4j_internal_fail(
    struct dj_neo4j* _db,
    int              _result,
    const char*      _format,
    ...
)
{
    char    text[D_NET_HOST_MAX + 512u];  // filled before it is read
    va_list args;                         // filled before it is read

    va_start(args,
             _format);
    (void)vsnprintf(text,
                    sizeof(text),
                    _format,
                    args);
    va_end(args);

    // one that came before is still the one to tell of
    if (!_db->quiet)
    {
        d_internal_record(&_db->last,
                          _result,
                          text,
                          strlen(text),
                          NULL,
                          NULL);
    }

    return _result;
}

/*
d_neo4j_internal_fail_net
  What a stream holds after a failure is unknown, so the connection goes with
it.
*/
int
d_neo4j_internal_fail_net(
    struct dj_neo4j*  _db,
    enum dj_net_error _error,
    const char*       _doing
)
{
    const int result = D_NEO4J_LAYER_NET + (int)_error;

    (void)d_neo4j_internal_fail(_db,
                                result,
                                "%s %s: %s",
                                _doing,
                                _db->address,
                                d_net_error_string(_error));
    d_neo4j_internal_shut(_db,
                          false,
                          result);

    return result;
}

/*
d_neo4j_internal_fail_reply
  The code is `neo4j_code` from Bolt 5.7 on, and `code` before it. A failure
whose code is of no shape the layer knows is still a failure, and is taken for
the server's own; one without a message is told by its code.
*/
int
d_neo4j_internal_fail_reply(
    struct dj_neo4j*             _db,
    const struct dj_neo4j_value* _metadata
)
{
    const struct dj_neo4j_value* const later = d_neo4j_value_find(_metadata,
                                                                  "neo4j_code");
    const struct dj_neo4j_value* const code =
        (later) ? later
                : d_neo4j_value_find(_metadata,
                                     "code");
    const struct dj_neo4j_value* const message = d_neo4j_value_find(_metadata,
                                                                    "message");
    const struct dj_neo4j_value* const status =
        d_neo4j_value_find(_metadata,
                           "gql_status");
    const char* name = "";
    const char* gql  = "";
    const char* text = "";

    // each is there, and is a text, or is left empty
    (void)d_neo4j_value_to_text(code,
                                &name);
    (void)d_neo4j_value_to_text(status,
                                &gql);

    size_t    size = (d_neo4j_value_to_text(message,
                                            &text) == 0) ? message->size
                                                         : 0u;
    const int read = d_neo4j_result_from_name(name);
    const int  result = (d_neo4j_result_is_server(read))
                            ? read
                            : (int)D_NEO4J_ERROR_DATABASE_OTHER;

    if (size == 0u)
    {
        text = (name[0] != '\0') ? name
                                 : "the server gave neither a code nor a "
                                   "message";
        size = strlen(text);
    }

    if (!_db->quiet)
    {
        d_internal_record(&_db->last,
                          result,
                          text,
                          size,
                          name,
                          gql);
    }

    return result;
}

/*
d_neo4j_internal_broken
  Nothing that follows on the connection can be trusted.
*/
int
d_neo4j_internal_broken(
    struct dj_neo4j* _db,
    const char*      _how
)
{
    (void)d_neo4j_internal_fail(_db,
                                D_NEO4J_LAYER_PROTOCOL,
                                "%s broke Bolt's protocol: %s",
                                _db->address,
                                _how);
    d_neo4j_internal_shut(_db,
                          false,
                          D_NEO4J_LAYER_PROTOCOL);

    return D_NEO4J_LAYER_PROTOCOL;
}

/**
 * @brief Records that memory ran out where the connection cannot go on without
 *        it, and closes the connection.
 *
 * @param[in,out] _db  the handle.
 * @return D_NEO4J_LAYER_NO_MEMORY.
 */
static
int
d_internal_exhausted(
    struct dj_neo4j* _db
)
{
    (void)d_neo4j_internal_fail(_db,
                                D_NEO4J_LAYER_NO_MEMORY,
                                "out of memory, talking to %s",
                                _db->address);
    d_neo4j_internal_shut(_db,
                          false,
                          D_NEO4J_LAYER_NO_MEMORY);

    return D_NEO4J_LAYER_NO_MEMORY;
}


//==============================================================================
// 6.  THE WIRE
//==============================================================================

// 6.1    The connection
//------------------------------------------------------------------------------
/**
 * @brief Reads exactly as many bytes as are asked for, waiting for them.
 *
 * @param[in,out] _db    the handle.
 * @param[out]    _out   receives the bytes.
 * @param[in]     _size  how many.
 * @return 0, or the connection's failure, recorded.
 *
 * Bytes come through the handle's own buffer, so that a run of small records
 * takes few reads; but a large part of a chunk goes straight to its place.
 */
static
int
d_internal_take(
    struct dj_neo4j* _db,
    void*            _out,
    size_t           _size
)
{
    unsigned char* to   = (unsigned char*)_out;
    size_t         left = _size;

    while (left > 0u)
    {
        const size_t held = _db->input_end - _db->input_at;

        // what has come already
        if (held > 0u)
        {
            const size_t part = (held < left) ? held
                                              : left;

            memcpy(to,
                   _db->input + _db->input_at,
                   part);
            _db->input_at += part;
            to            += part;
            left          -= part;

            continue;
        }

        const bool   direct = (left >= sizeof(_db->input));
        void* const  place  = (direct) ? (void*)to
                                       : (void*)_db->input;
        const size_t room   = (direct) ? left
                                       : sizeof(_db->input);
        const struct dj_net_io_result read =
            d_net_connection_read(_db->transport,
                                  place,
                                  room);

        // the stream's end, too, is one before its time
        if (read.count == 0u)
        {
            return d_neo4j_internal_fail_net(
                       _db,
                       (read.error == D_NET_OK) ? D_NET_ERROR_CLOSED
                                                : read.error,
                       "reading from");
        }

        if (direct)
        {
            to   += read.count;
            left -= read.count;
        }
        else
        {
            _db->input_at  = 0u;
            _db->input_end = read.count;
        }
    }

    return 0;
}

/**
 * @brief Records a failure of TLS's, or, where the connection beneath it
 *        failed, of that.
 *
 * @param[in,out] _db      the handle.
 * @param[in]     _status  the failure.
 * @return D_NEO4J_LAYER_TLS and the failure, or as d_neo4j_internal_fail_net;
 *         the connection is the caller's to close.
 */
static
int
d_internal_fail_tls(
    struct dj_neo4j*  _db,
    enum dj_tls_error _status
)
{
    const enum dj_net_error cause = d_tls_session_transport_error(_db->tls);
    const int               result = D_NEO4J_LAYER_TLS + (int)_status;
    const char* const       name   = d_tls_error_name(_status);
    struct dj_tls_info      info;            // filled before it is read
    char                    why[160] = "";
    size_t                  size     = 0u;

    // the connection's own failure is the cause
    if ( (_status == D_TLS_ERROR_TRANSPORT) ||
         (_status == D_TLS_ERROR_TRUNCATED) )
    {
        return d_neo4j_internal_fail_net(
                   _db,
                   (cause == D_NET_OK) ? D_NET_ERROR_CLOSED
                                       : cause,
                   "making TLS with");
    }

    // what was wrong with the certificate
    if ( (_status == D_TLS_ERROR_VERIFY) &&
         (d_tls_session_info(_db->tls,
                             &info)) )
    {
        (void)d_tls_verify_describe(info.verify,
                                    why,
                                    sizeof(why),
                                    &size);
    }

    return d_neo4j_internal_fail(_db,
                                 result,
                                 "making TLS with %s: %s%s%s",
                                 _db->address,
                                 (name) ? name
                                        : "failed",
                                 (why[0] != '\0') ? ", "
                                                  : "",
                                 why);
}

/**
 * @brief Makes TLS over a connection, as the handle's plan has it.
 *
 * @param[in,out] _db     the handle; its transport is TLS's on success.
 * @param[in]     _plain  the connection beneath.
 * @param[in]     _host   the name the certificate must have; `NULL` where the
 *                        program made the connection, and only it knows.
 * @return 0; D_DB_UNSUPPORTED in a build without a TLS library; or a failure,
 *         recorded.
 */
static
int
d_internal_secure(
    struct dj_neo4j*          _db,
    struct dj_net_connection* _plain,
    const char*               _host
)
{
    const struct dj_internal_neo4j_plan* const plan   = &_db->plan;
    const struct dj_tls_engine* const          engine = d_tls_engine_openssl();
    // filled before it is read
    struct dj_tls_config config;

    if (!engine)
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_UNSUPPORTED,
                                     "TLS is asked for, and this build of "
                                     "djinterp has no TLS library");
    }

    d_tls_config_init(&config,
                      D_TLS_ROLE_CLIENT);
    config.ca_file          = plan->ca_file;
    config.use_system_trust = (plan->ca_file == NULL);
    config.certificate_file = plan->certificate;
    config.private_key_file = (plan->key) ? plan->key
                                          : plan->certificate;
    config.verify_hostname  = (_host != NULL);

    // whoever it is, under whatever name
    if (plan->tls == D_NEO4J_TLS_ANY_CERTIFICATE)
    {
        config.verify = D_TLS_VERIFY_NONE;
    }

    enum dj_tls_error status = d_tls_context_init(&_db->tls_context,
                                                  engine,
                                                  &config);

    if (status != D_TLS_OK)
    {
        return d_internal_fail_tls(_db,
                                   status);
    }

    _db->tls = (struct dj_tls_session*)malloc(sizeof(*_db->tls));

    if (!_db->tls)
    {
        d_tls_context_destroy(&_db->tls_context);

        return d_internal_exhausted(_db);
    }

    status = d_tls_session_init(_db->tls,
                                &_db->tls_context,
                                _plain,
                                d_pack_text_from_cstr((_host) ? _host
                                                              : ""));

    if (status == D_TLS_OK)
    {
        status = d_tls_session_handshake(_db->tls);
    }

    if (status != D_TLS_OK)
    {
        return d_internal_fail_tls(_db,
                                   status);
    }

    _db->transport = &_db->tls->base;

    return 0;
}

/**
 * @brief Reads a number of the handshake's: seven bits a byte, the low ones
 *        first, the eighth saying that more follow.
 *
 * @param[in,out] _db      the handle.
 * @param[out]    _number  receives the number.
 * @return 0, or a failure, recorded.
 */
static
int
d_internal_take_varint(
    struct dj_neo4j* _db,
    uint64_t*        _number
)
{
    uint64_t      number = 0u;
    unsigned char byte   = 0x80u;

    for (unsigned shift = 0u; (byte & 0x80u) != 0u; shift += 7u)
    {
        // ten bytes hold 64 bits
        if (shift > 63u)
        {
            return d_neo4j_internal_broken(_db,
                                           "a number of its handshake does "
                                           "not end");
        }

        const int result = d_internal_take(_db,
                                           &byte,
                                           1u);

        if (result != 0)
        {
            return result;
        }

        number |= (uint64_t)(byte & 0x7Fu) << shift;
    }

    *_number = number;

    return 0;
}

/**
 * @brief Finds the best version the layer speaks in a range a server speaks.
 *
 * @param[in] _range  the range as the handshake writes one: a zero, how many
 *                    minor versions below it are in it too, the minor version
 *                    and the major.
 * @return the version, MAJOR*100 + MINOR; 0 for none.
 */
static
unsigned
d_internal_best_version(
    const unsigned char _range[4]
)
{
    const size_t   count = sizeof(dj_internal_neo4j_versions) /
                           sizeof(dj_internal_neo4j_versions[0]);
    const unsigned major = _range[3];
    const unsigned minor = _range[2];
    const unsigned least = (_range[1] < minor) ? (minor - _range[1])
                                               : 0u;

    for (size_t i = 0u; i < count; ++i)
    {
        const unsigned version = dj_internal_neo4j_versions[i];

        if ( ((version / 100u) == major)  &&
             ((version % 100u) <= minor)  &&
             ((version % 100u) >= least) )
        {
            return version;
        }
    }

    return 0u;
}

/**
 * @brief Reads the versions a server lists, and answers with the best of them.
 *
 * @param[in,out] _db  the handle; its version is set, to 0 where none will do.
 * @return 0, or a failure, recorded.
 */
static
int
d_internal_choose_version(
    struct dj_neo4j* _db
)
{
    uint64_t count  = 0u;
    uint64_t extras = 0u;
    int      result = d_internal_take_varint(_db,
                                             &count);

    if (result != 0)
    {
        return result;
    }

    if (count > MANIFEST_MAX)
    {
        return d_neo4j_internal_broken(_db,
                                       "it lists more versions than there "
                                       "are");
    }

    for (uint64_t i = 0u; i < count; ++i)
    {
        unsigned char range[4] = { 0u, 0u, 0u, 0u };

        result = d_internal_take(_db,
                                 range,
                                 sizeof(range));

        if (result != 0)
        {
            return result;
        }

        const unsigned version = d_internal_best_version(range);

        _db->bolt = (version > _db->bolt) ? version
                                          : _db->bolt;
    }

    // what else it could do, of which the layer asks for nothing
    result = d_internal_take_varint(_db,
                                    &extras);

    if ( (result != 0) ||
         (_db->bolt == 0u) )
    {
        return result;
    }

    const unsigned char answer[5] =
    {
        0u, 0u, (unsigned char)(_db->bolt % 100u),
        (unsigned char)(_db->bolt / 100u), 0u
    };
    const enum dj_net_error error = d_net_write_all(_db->transport,
                                                    answer,
                                                    sizeof(answer),
                                                    NULL);

    return (error == D_NET_OK) ? 0
                               : d_neo4j_internal_fail_net(_db,
                                                           error,
                                                           "writing to");
}

/**
 * @brief Agrees with the server on a version of Bolt.
 *
 * @param[in,out] _db  the handle, its transport open; its version is set.
 * @return 0; D_NEO4J_LAYER_VERSION where there is none in common; or a failure,
 *         recorded.
 */
static
int
d_internal_agree(
    struct dj_neo4j* _db
)
{
    unsigned char           reply[4] = { 0u, 0u, 0u, 0u };
    const enum dj_net_error error    =
        d_net_write_all(_db->transport,
                        dj_internal_neo4j_handshake,
                        sizeof(dj_internal_neo4j_handshake),
                        NULL);

    _db->bolt = 0u;

    if (error != D_NET_OK)
    {
        return d_neo4j_internal_fail_net(_db,
                                         error,
                                         "writing to");
    }

    int            result = d_internal_take(_db,
                                            reply,
                                            sizeof(reply));
    const uint32_t answer = ((uint32_t)reply[0] << 24) |
                            ((uint32_t)reply[1] << 16) |
                            ((uint32_t)reply[2] << 8)  |
                            (uint32_t)reply[3];

    // a server that wants TLS hangs up on plain text without a word
    if ( (result == (D_NEO4J_LAYER_NET + (int)D_NET_ERROR_CLOSED)) ||
         (result == (D_NEO4J_LAYER_NET + (int)D_NET_ERROR_CONNECTION_RESET)) )
    {
        return d_neo4j_internal_fail(_db,
                                     result,
                                     "%s closed the connection before it said "
                                     "which version of Bolt it speaks%s",
                                     _db->address,
                                     (_db->plan.tls == D_NEO4J_TLS_OFF)
                                         ? ", as one that takes TLS alone does"
                                         : "");
    }

    if (result != 0)
    {
        return result;
    }

    if (answer == MANIFEST)
    {
        result = d_internal_choose_version(_db);
    }
    else if (reply[0] == 0u)
    {
        // one version alone: the second byte counts none below it
        reply[1]  = 0u;
        _db->bolt = d_internal_best_version(reply);
    }

    if ( (result != 0) ||
         (_db->bolt != 0u) )
    {
        return result;
    }

    d_neo4j_internal_shut(_db,
                          false,
                          D_NEO4J_LAYER_VERSION);

    return d_neo4j_internal_fail(
               _db,
               D_NEO4J_LAYER_VERSION,
               (answer == REPLY_HTTP)
                   ? "%s speaks HTTP: Bolt has a port of its "
                     "own, 7687 by default"
                   : "%s speaks no version of Bolt from 5.0 to "
                     "6.1, as Neo4j 5 and later do",
               _db->address);
}

/**
 * @brief Writes the routing context as a map: the pairs of the plan's text, and
 *        the address this side knows the server by.
 *
 * @param[in]     _db      the handle.
 * @param[in,out] _writer  the writer.
 *
 * A server alone gives that address back as the whole of its routing table, so
 * that a client that reaches it by another name than its own can go on.
 */
static
void
d_internal_write_context(
    const struct dj_neo4j*           _db,
    struct dj_internal_neo4j_writer* _writer
)
{
    const struct dj_internal_neo4j_plan* const plan = &_db->plan;
    char address[D_NET_ENDPOINT_TEXT_MAX + 1u] = "";

    (void)d_net_endpoint_format_parts(d_pack_text_from_cstr(plan->host),
                                      (dj_net_port)plan->port,
                                      D_NET_PROTOCOL_TCP,
                                      address,
                                      sizeof(address));
    d_neo4j_internal_write_map(_writer,
                               plan->context_count + 1u);
    d_neo4j_internal_write_text(_writer,
                                "address");
    d_neo4j_internal_write_text(_writer,
                                address);

    for (size_t i = 0u; i < plan->context_count; ++i)
    {
        d_neo4j_internal_write_text(_writer,
                                    plan->context[i].key);
        d_neo4j_internal_write_value(_writer,
                                     &plan->context[i].value,
                                     1u);
    }

    return;
}

/**
 * @brief Counts the entries that say who the user is, and writes them.
 *
 * @param[in]     _plan    the plan.
 * @param[in,out] _writer  the writer, in the map they go in; `NULL` only
 *                         counts them.
 * @return how many there are.
 *
 * A basic sign-in must have a password, if only an empty one.
 */
static
size_t
d_internal_write_sign_in(
    const struct dj_internal_neo4j_plan* _plan,
    struct dj_internal_neo4j_writer*     _writer
)
{
    const bool        basic    = (strcmp(_plan->scheme,
                                         "basic") == 0);
    const char* const password = (_plan->password) ? _plan->password
                                 : (basic)         ? ""
                                                   : NULL;
    const char* const pairs[4][2] =
    {
        { "scheme",      _plan->scheme },
        { "principal",   _plan->user   },
        { "credentials", password      },
        { "realm",       _plan->realm  }
    };
    size_t count = 0u;

    for (size_t i = 0u; i < 4u; ++i)
    {
        // what the plan does not say is left out
        if (!pairs[i][1])
        {
            continue;
        }

        ++count;

        if (_writer)
        {
            d_neo4j_internal_write_text(_writer,
                                        pairs[i][0]);
            d_neo4j_internal_write_text(_writer,
                                        pairs[i][1]);
        }
    }

    return count;
}

/**
 * @brief Queues HELLO, and the sign-in: in it for Bolt 5.0, and in a LOGON of
 *        its own since.
 *
 * @param[in,out] _db  the handle.
 * @return 0, or the writer's failure, recorded.
 */
static
int
d_internal_queue_hello(
    struct dj_neo4j* _db
)
{
    const struct dj_internal_neo4j_plan* const plan = &_db->plan;
    const bool   early = (_db->bolt < 501u);
    const bool   agent = (_db->bolt >= 503u);
    const size_t count = 1u + ((agent) ? 1u : 0u)        +
                         ((plan->notify) ? 1u : 0u)      +
                         ((plan->routed) ? 1u : 0u)      +
                         ((early) ? d_internal_write_sign_in(plan,
                                                             NULL) : 0u);
    struct dj_internal_neo4j_writer writer =
        d_neo4j_internal_request(_db,
                                 D_INTERNAL_NEO4J_REQUEST_HELLO,
                                 1u);

    d_neo4j_internal_write_map(&writer,
                               count);
    d_neo4j_internal_write_text(&writer,
                                "user_agent");
    d_neo4j_internal_write_text(&writer,
                                plan->agent);

    // the library, beside the program's name for itself
    if (agent)
    {
        d_neo4j_internal_write_text(&writer,
                                    "bolt_agent");
        d_neo4j_internal_write_map(&writer,
                                   2u);
        d_neo4j_internal_write_text(&writer,
                                    "product");
        d_neo4j_internal_write_text(&writer,
                                    "djinterp/" D_VERSION_STRING);
        d_neo4j_internal_write_text(&writer,
                                    "language");
        d_neo4j_internal_write_text(&writer,
                                    "C");
    }

    if (plan->notify)
    {
        d_neo4j_internal_write_text(&writer,
                                    "notifications_minimum_severity");
        d_neo4j_internal_write_text(&writer,
                                    plan->notify);
    }

    if (plan->routed)
    {
        d_neo4j_internal_write_text(&writer,
                                    "routing");
        d_internal_write_context(_db,
                                 &writer);
    }

    if (early)
    {
        (void)d_internal_write_sign_in(plan,
                                       &writer);

        return d_neo4j_internal_queue(_db,
                                      &writer);
    }

    const int result = d_neo4j_internal_queue(_db,
                                              &writer);

    if (result != 0)
    {
        return result;
    }

    writer = d_neo4j_internal_request(_db,
                                      D_INTERNAL_NEO4J_REQUEST_LOGON,
                                      1u);
    d_neo4j_internal_write_map(&writer,
                               d_internal_write_sign_in(plan,
                                                        NULL));
    (void)d_internal_write_sign_in(plan,
                                   &writer);

    return d_neo4j_internal_queue(_db,
                                  &writer);
}

/**
 * @brief Keeps what the server says of itself and of the connection.
 *
 * @param[in,out] _db        the handle.
 * @param[in]     _metadata  the map HELLO's SUCCESS has.
 *
 * The server may say how long a silence means that it is gone; it breaks a
 * longer wait with empty chunks. The layer's own socket takes that as its limit
 * where the program gave none.
 */
static
void
d_internal_keep_hello(
    struct dj_neo4j*             _db,
    const struct dj_neo4j_value* _metadata
)
{
    const struct dj_neo4j_value* const hints = d_neo4j_value_find(_metadata,
                                                                  "hints");
    const char* agent      = "";
    const char* connection = "";
    int64_t     seconds    = 0;

    (void)d_neo4j_value_to_text(d_neo4j_value_find(_metadata,
                                                   "server"),
                                &agent);
    (void)d_neo4j_value_to_text(d_neo4j_value_find(_metadata,
                                                   "connection_id"),
                                &connection);
    (void)d_neo4j_value_to_int64(d_neo4j_value_find(
                                     hints,
                                     "connection.recv_timeout_seconds"),
                                 &seconds);
    d_internal_copy_text(_db->agent,
                         sizeof(_db->agent),
                         agent);
    d_internal_copy_text(_db->connection_id,
                         sizeof(_db->connection_id),
                         connection);

    if ( (_db->plan.io_ms == 0l)  &&
         (!_db->given)            &&
         (seconds > 0)            &&
         (seconds <= 86400) )
    {
        (void)d_tcp_connection_set_timeout(&_db->tcp,
                                           (long)seconds * 1000l);
    }

    return;
}

/**
 * @brief Says who this side is, and signs in.
 *
 * @param[in,out] _db  the handle, its version agreed.
 * @return 0, or a failure, recorded: the server's for a sign-in it refused.
 *
 * Both requests go at once. The server hangs up after a FAILURE to either, so
 * the second is not waited for where the first fails.
 */
static
int
d_internal_greet(
    struct dj_neo4j* _db
)
{
    struct dj_neo4j_value metadata = d_neo4j_value_null();

    // a server too old for the setting would not say so
    if ( (_db->plan.notify) &&
         (_db->bolt < 502u) )
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_UNSUPPORTED,
                                     "choosing the notifications to send needs "
                                     "Bolt 5.2, and %s speaks 5.%u",
                                     _db->address,
                                     _db->bolt % 100u);
    }

    int result = d_internal_queue_hello(_db);

    if (result == 0)
    {
        result = d_neo4j_internal_send(_db);
    }

    // the password was in both
    d_net_wipe(_db->request.data,
               _db->request.capacity);
    d_net_wipe(_db->output.data,
               _db->output.capacity);

    if (result == 0)
    {
        result = d_neo4j_internal_answer(_db,
                                         &metadata);
    }

    if (result != 0)
    {
        return result;
    }

    d_internal_keep_hello(_db,
                          &metadata);

    return (_db->bolt < 501u) ? 0
                              : d_neo4j_internal_answer(_db,
                                                        &metadata);
}

/**
 * @brief Makes the connection to one server: the socket, TLS, Bolt, the
 *        sign-in.
 *
 * @param[in,out] _db    the handle, without a connection.
 * @param[in]     _host  the server's host; what the program's own connection
 *                       reaches needs none.
 * @param[in]     _port  its port.
 * @return 0, or the failure, recorded, the connection closed.
 */
static
int
d_internal_dial(
    struct dj_neo4j* _db,
    const char*      _host,
    dj_net_port      _port
)
{
    struct dj_net_connection* plain  = _db->given;
    int                       result = 0;

    if (!plain)
    {
        struct dj_net_endpoint endpoint;  // filled before it is read
        struct dj_tcp_options  options;   // filled before it is read

        d_net_endpoint_init(&endpoint);
        d_tcp_options_init(&options);
        options.connect_timeout_ms = _db->plan.connect_ms;
        options.io_timeout_ms      = _db->plan.io_ms;
        options.no_delay           = true;

        (void)d_net_endpoint_format_parts(d_pack_text_from_cstr(_host),
                                          _port,
                                          D_NET_PROTOCOL_TCP,
                                          _db->address,
                                          sizeof(_db->address));

        enum dj_net_error error =
            d_net_endpoint_set(&endpoint,
                               d_pack_text_from_cstr(_host),
                               _port,
                               D_NET_PROTOCOL_TCP);

        if (error == D_NET_OK)
        {
            error = d_tcp_connect(&_db->tcp,
                                  &endpoint,
                                  &options);
        }

        if (error != D_NET_OK)
        {
            return d_neo4j_internal_fail_net(_db,
                                             error,
                                             "connecting to");
        }

        plain = &_db->tcp.base;
    }

    _db->transport = plain;

    // each step after the last
    if (_db->plan.tls != D_NEO4J_TLS_OFF)
    {
        result = d_internal_secure(_db,
                                   plain,
                                   (_db->given) ? NULL
                                                : _host);
    }

    result = (result == 0) ? d_internal_agree(_db)
                           : result;
    result = (result == 0) ? d_internal_greet(_db)
                           : result;

    if (result != 0)
    {
        d_neo4j_internal_shut(_db,
                              false,
                              result);
    }

    return result;
}

/**
 * @brief Finds the servers of one role in a routing table.
 *
 * @param[in]     _metadata  the map ROUTE's SUCCESS has: in it `rt`, and in
 *                           that `servers`, an entry a role.
 * @param[in]     _role      "READ" or "WRITE".
 * @param[in,out] _names     takes their addresses.
 * @return `true`, or `false` when memory ran out.
 */
static
bool
d_internal_keep_servers(
    const struct dj_neo4j_value* _metadata,
    const char*                  _role,
    struct dj_internal_db_names* _names
)
{
    const struct dj_neo4j_value* const table = d_neo4j_value_find(_metadata,
                                                                  "rt");
    const struct dj_neo4j_value* const servers = d_neo4j_value_find(table,
                                                                    "servers");
    const size_t count = ( (servers) &&
                           (servers->type == D_NEO4J_TYPE_LIST) )
                             ? servers->size
                             : 0u;

    for (size_t i = 0u; i < count; ++i)
    {
        const struct dj_neo4j_value* const entry     = &servers->as.items[i];
        const struct dj_neo4j_value* const addresses =
            d_neo4j_value_find(entry,
                               "addresses");
        const char* role = "";

        (void)d_neo4j_value_to_text(d_neo4j_value_find(entry,
                                                       "role"),
                                    &role);

        if ( (!addresses)                            ||
             (addresses->type != D_NEO4J_TYPE_LIST)  ||
             (strcmp(role,
                     _role) != 0) )
        {
            continue;
        }

        // each of the role's servers
        for (size_t j = 0u; j < addresses->size; ++j)
        {
            const char* address = "";

            (void)d_neo4j_value_to_text(&addresses->as.items[j],
                                        &address);

            if (!d_internal_db_names_add(_names,
                                         address))
            {
                return false;
            }
        }
    }

    return true;
}

/**
 * @brief Asks the server connected to for the cluster's servers of one role.
 *
 * @param[in,out] _db     the handle.
 * @param[in]     _role   "READ" or "WRITE".
 * @param[out]    _hosts  receives their addresses, "host:port"; empty where
 *                        there are none. Released by the caller on success.
 * @return 0, or a failure, recorded.
 */
static
int
d_internal_ask_route(
    struct dj_neo4j*        _db,
    const char*             _role,
    struct dj_db_name_list* _hosts
)
{
    const struct dj_internal_neo4j_plan* const plan = &_db->plan;
    struct dj_neo4j_value           metadata = d_neo4j_value_null();
    struct dj_internal_db_names     names    = { { NULL, 0u, 0u },
                                                 { NULL, 0u, 0u }, 0u };
    struct dj_internal_neo4j_writer writer   =
        d_neo4j_internal_request(_db,
                                 D_INTERNAL_NEO4J_REQUEST_ROUTE,
                                 3u);

    // where from, after which writes, and for whom in which database
    d_internal_write_context(_db,
                             &writer);
    d_neo4j_internal_write_bookmarks(_db,
                                     &writer);
    d_neo4j_internal_write_map(&writer,
                               ((_db->database) ? 1u : 0u) +
                               ((plan->impersonated) ? 1u : 0u));

    if (_db->database)
    {
        d_neo4j_internal_write_text(&writer,
                                    "db");
        d_neo4j_internal_write_text(&writer,
                                    _db->database);
    }

    if (plan->impersonated)
    {
        d_neo4j_internal_write_text(&writer,
                                    "imp_user");
        d_neo4j_internal_write_text(&writer,
                                    plan->impersonated);
    }

    int result = d_neo4j_internal_queue(_db,
                                        &writer);

    result = (result == 0) ? d_neo4j_internal_send(_db)
                           : result;
    result = (result == 0) ? d_neo4j_internal_answer(_db,
                                                     &metadata)
                           : result;

    if (result != 0)
    {
        return result;
    }

    if ( (!d_internal_keep_servers(&metadata,
                                   _role,
                                   &names)) ||
         (!d_internal_db_names_finish(&names,
                                      _hosts)) )
    {
        d_internal_db_names_release(&names);

        return d_internal_exhausted(_db);
    }

    return 0;
}

/**
 * @brief Goes on from the server connected to, to one of the cluster's that is
 *        fit for what the connection is for.
 *
 * @param[in,out] _db  the handle, connected to any server of the cluster.
 * @return 0; D_NEO4J_LAYER_NO_ROUTE where there is none fit; the last one's
 *         failure where none answers; or another. Each is recorded, and the
 *         connection closed.
 *
 * The server asked is stayed with where it is fit itself, as one alone always
 * is. Otherwise the others are tried from one of them on that differs from
 * handle to handle, so that they share the work.
 */
static
int
d_internal_route(
    struct dj_neo4j* _db
)
{
    const bool             reads = (_db->plan.access == D_NEO4J_ACCESS_READ);
    struct dj_db_name_list hosts = { 0u, NULL };
    int                    result = d_internal_ask_route(_db,
                                                         (reads) ? "READ"
                                                                 : "WRITE",
                                                         &hosts);

    if (result != 0)
    {
        d_neo4j_internal_shut(_db,
                              true,
                              result);

        return result;
    }

    for (size_t i = 0u; i < hosts.count; ++i)
    {
        if (strcmp(hosts.names[i],
                   _db->address) == 0)
        {
            d_db_name_list_free(&hosts);

            return 0;
        }
    }

    d_neo4j_internal_shut(_db,
                          true,
                          D_NEO4J_LAYER_NO_ROUTE);

    const size_t first = (hosts.count == 0u)
                             ? 0u
                             : (((size_t)_db >> 6) +
                                (size_t)d_monotonic_time_ms()) % hosts.count;

    result = D_NEO4J_LAYER_NO_ROUTE;

    // each, until one takes the connection
    for (size_t i = 0u; (i < hosts.count) && (result != 0); ++i)
    {
        const char* const   name = hosts.names[(first + i) % hosts.count];
        struct dj_pack_text host = { NULL, 0u };
        dj_net_port         port = 0u;

        // an address that is none is passed over
        if ( (d_net_endpoint_parse_parts(d_pack_text_from_cstr(name),
                                         &host,
                                         &port) != D_NET_OK) ||
             (host.length > D_NET_HOST_MAX) )
        {
            continue;
        }

        // filled before it is read
        char text[D_NET_HOST_MAX + 1u];

        memcpy(text,
               host.data,
               host.length);
        text[host.length] = '\0';
        result            = d_internal_dial(_db,
                                            text,
                                            port);
    }

    if (result == D_NEO4J_LAYER_NO_ROUTE)
    {
        (void)d_neo4j_internal_fail(_db,
                                    result,
                                    "%s:%u knows of no server of its cluster "
                                    "that %s",
                                    _db->plan.host,
                                    _db->plan.port,
                                    (reads) ? "reads"
                                            : "writes");
    }

    d_db_name_list_free(&hosts);

    return result;
}

/*
d_neo4j_internal_open
  To the server the plan names, and, for neo4j://, on to the one it points at.
*/
int
d_neo4j_internal_open(
    struct dj_neo4j* _db
)
{
    const int result = d_internal_dial(_db,
                                       _db->plan.host,
                                       (dj_net_port)_db->plan.port);

    return ( (result == 0) &&
             (_db->plan.routed) ) ? d_internal_route(_db)
                                  : result;
}

/*
d_neo4j_internal_shut
  Every step can be taken twice, so a failure may close what another has. A
goodbye that cannot be said is not a failure: the server learns from the
closing. The program's own connection stays open; d_neo4j_close closes it where
it was given for good.
*/
void
d_neo4j_internal_shut(
    struct dj_neo4j* _db,
    bool             _politely,
    int              _result
)
{
    if ( (_politely) &&
         (_db->transport) )
    {
        (void)d_net_write_all(_db->transport,
                              dj_internal_neo4j_goodbye,
                              sizeof(dj_internal_neo4j_goodbye),
                              NULL);

        if (_db->tls)
        {
            (void)d_tls_session_shutdown(_db->tls);
        }
    }

    if (_db->tls)
    {
        d_tls_session_destroy(_db->tls);
        free(_db->tls);
        d_tls_context_destroy(&_db->tls_context);
    }

    d_net_connection_close(&_db->tcp.base);
    _db->tls           = NULL;
    _db->transport     = NULL;
    _db->input_at      = 0u;
    _db->input_end     = 0u;
    _db->output.length = 0u;
    _db->transaction   = false;
    _db->failed        = false;
    // the cursors answer in the same words as the call that closed it
    d_neo4j_internal_end_cursors(
        _db,
        _result,
        ( (_db->last.result == _result) &&
          (_db->last.text.length > 0u) )
            ? _db->last.text.data
            : "the connection was closed before the rest of the "
              "records came",
        _politely);

    return;
}

// 6.2    Requests and replies
//------------------------------------------------------------------------------
/*
d_neo4j_internal_request
  A message is a structure whose tag says what it asks.
*/
struct dj_internal_neo4j_writer
d_neo4j_internal_request(
    struct dj_neo4j* _db,
    unsigned         _tag,
    unsigned         _fields
)
{
    struct dj_internal_neo4j_writer writer = { &_db->request, _db->bolt, 0 };

    _db->request.length = 0u;
    d_neo4j_internal_write_structure(&writer,
                                     _tag,
                                     _fields);

    return writer;
}

/**
 * @brief Records why a request could not be written.
 *
 * @param[in,out] _db      the handle.
 * @param[in]     _result  the writer's failure.
 * @return `_result`.
 */
static
int
d_internal_refuse(
    struct dj_neo4j* _db,
    int              _result
)
{
    switch (_result)
    {
        case D_NEO4J_LAYER_TOO_LARGE:
            return d_neo4j_internal_fail(
                       _db,
                       _result,
                       "the statement and its parameters take "
                       "more than %lu bytes "
                       "(D_CFG_NEO4J_MESSAGE_MAX)",
                       (unsigned long)
                           D_INTERNAL_NEO4J_MESSAGE_MAX);
        case D_NEO4J_LAYER_TOO_DEEP:
            return d_neo4j_internal_fail(_db,
                                         _result,
                                         "a parameter nests deeper than %u "
                                         "levels (D_CFG_NEO4J_DEPTH_MAX)",
                                         D_INTERNAL_NEO4J_DEPTH_MAX);
        case D_DB_UNSUPPORTED:
            return d_neo4j_internal_fail(_db,
                                         _result,
                                         "a parameter is of a type newer than "
                                         "Bolt %u.%u, which %s speaks",
                                         _db->bolt / 100u,
                                         _db->bolt % 100u,
                                         _db->address);
        case D_DB_INVALID_ARGUMENT:
            return d_neo4j_internal_fail(_db,
                                         _result,
                                         "a parameter without a name, or of a "
                                         "type a server only returns");
        default:
            return d_neo4j_internal_fail(_db,
                                         _result,
                                         "out of memory for a request");
    }
}

/*
d_neo4j_internal_queue
  The room for every chunk's size and for the zero after the last is made at
once, so nothing is left half queued. A message always holds its tag, so none is
empty, which would read as no message.
*/
int
d_neo4j_internal_queue(
    struct dj_neo4j*                       _db,
    const struct dj_internal_neo4j_writer* _writer
)
{
    struct dj_internal_db_buffer* const out   = &_db->output;
    const size_t                        size  = _db->request.length;
    const size_t                        heads = (size / CHUNK_MAX) + 2u;

    if (_writer->result != 0)
    {
        return d_internal_refuse(_db,
                                 _writer->result);
    }

    if (!d_internal_db_buffer_reserve(out,
                                      size + (2u * heads)))
    {
        return d_internal_refuse(_db,
                                 D_NEO4J_LAYER_NO_MEMORY);
    }

    // each part of the message after its size
    for (size_t at = 0u; at < size; )
    {
        const size_t        left    = size - at;
        const size_t        part    = (left < CHUNK_MAX) ? left
                                                         : CHUNK_MAX;
        const unsigned char head[2] = { (unsigned char)(part >> 8),
                                        (unsigned char)(part & 0xFFu) };

        (void)d_internal_db_buffer_append(out,
                                          head,
                                          sizeof(head));
        (void)d_internal_db_buffer_append(out,
                                          _db->request.data + at,
                                          part);
        at += part;
    }

    (void)d_internal_db_buffer_append(out,
                                      "\0",
                                      2u);

    return 0;
}

/**
 * @brief Empties a buffer for its next use, and lets its room go where it is
 *        more than is worth keeping.
 *
 * @param[in,out] _buffer  the buffer.
 */
static
void
d_internal_empty(
    struct dj_internal_db_buffer* _buffer
)
{
    _buffer->length = 0u;

    if (_buffer->capacity > BUFFER_KEPT)
    {
        d_internal_db_buffer_release(_buffer);
    }

    return;
}

/*
d_neo4j_internal_send
  Requests queued one after another leave in one write, and so mostly in one
packet.
*/
int
d_neo4j_internal_send(
    struct dj_neo4j* _db
)
{
    const enum dj_net_error error = d_net_write_all(_db->transport,
                                                    _db->output.data,
                                                    _db->output.length,
                                                    NULL);

    d_internal_empty(&_db->output);
    d_internal_empty(&_db->request);

    return (error == D_NET_OK) ? 0
                               : d_neo4j_internal_fail_net(_db,
                                                           error,
                                                           "writing to");
}

/**
 * @brief Gathers the next message whole, into the handle's `reply`.
 *
 * @param[in,out] _db  the handle.
 * @return 0, or a failure, recorded, the connection closed.
 */
static
int
d_internal_gather(
    struct dj_neo4j* _db
)
{
    struct dj_internal_db_buffer* const reply = &_db->reply;

    d_internal_empty(reply);

    for (;;)
    {
        unsigned char head[2] = { 0u, 0u };
        int           result  = d_internal_take(_db,
                                                head,
                                                sizeof(head));

        if (result != 0)
        {
            return result;
        }

        const size_t size = ((size_t)head[0] << 8) | head[1];

        // the message's end, or, before one, a sign of life
        if (size == 0u)
        {
            if (reply->length > 0u)
            {
                return 0;
            }

            continue;
        }

        if (size > (D_INTERNAL_NEO4J_MESSAGE_MAX - reply->length))
        {
            (void)d_neo4j_internal_fail(_db,
                                        D_NEO4J_LAYER_TOO_LARGE,
                                        "%s sent a record of more than %lu "
                                        "bytes (D_CFG_NEO4J_MESSAGE_MAX)",
                                        _db->address,
                                        (unsigned long)
                                            D_INTERNAL_NEO4J_MESSAGE_MAX);
            d_neo4j_internal_shut(_db,
                                  false,
                                  D_NEO4J_LAYER_TOO_LARGE);

            return D_NEO4J_LAYER_TOO_LARGE;
        }

        if (!d_internal_db_buffer_reserve(reply,
                                          size))
        {
            return d_internal_exhausted(_db);
        }

        result = d_internal_take(_db,
                                 reply->data + reply->length,
                                 size);

        if (result != 0)
        {
            return result;
        }

        reply->length += size;
    }
}

/*
d_neo4j_internal_receive
  The four messages a server sends have one field each, but for IGNORED, which
has none.
*/
int
d_neo4j_internal_receive(
    struct dj_neo4j*                 _db,
    unsigned*                        _tag,
    struct dj_internal_neo4j_reader* _reader
)
{
    unsigned  fields = 0u;
    const int result = d_internal_gather(_db);

    if (result != 0)
    {
        return result;
    }

    const unsigned char* const bytes = (const unsigned char*)_db->reply.data;

    d_neo4j_internal_arena_reset(&_db->scratch);
    _reader->at    = bytes;
    _reader->end   = bytes + _db->reply.length;
    _reader->arena = &_db->scratch;
    _reader->cuts  = false;

    if (d_neo4j_internal_read_structure(_reader,
                                        _tag,
                                        &fields) != 0)
    {
        return d_neo4j_internal_broken(_db,
                                       "what it sent is no message");
    }

    const bool known = ( (*_tag == D_INTERNAL_NEO4J_REPLY_SUCCESS)  ||
                         (*_tag == D_INTERNAL_NEO4J_REPLY_RECORD)   ||
                         (*_tag == D_INTERNAL_NEO4J_REPLY_FAILURE) );

    if ( (*_tag == D_INTERNAL_NEO4J_REPLY_IGNORED) ||
         ( (known) &&
           (fields == 1u) ) )
    {
        return 0;
    }

    return d_neo4j_internal_broken(_db,
                                   "it sent a message that is none of a "
                                   "server's");
}

/*
d_neo4j_internal_metadata
  What is too deep in it is cut, so that a plan of a hundred operators does not
cost the statement its answer. The message ends where the map does.
*/
int
d_neo4j_internal_metadata(
    struct dj_neo4j*                 _db,
    struct dj_internal_neo4j_reader* _reader,
    struct dj_neo4j_value*           _metadata
)
{
    _reader->cuts = true;

    const int result = d_neo4j_internal_read_value(_reader,
                                                   0u,
                                                   _metadata);

    if (result == D_NEO4J_LAYER_NO_MEMORY)
    {
        return d_internal_exhausted(_db);
    }

    if ( (result != 0)                          ||
         (_metadata->type != D_NEO4J_TYPE_MAP)  ||
         (_reader->at != _reader->end) )
    {
        return d_neo4j_internal_broken(_db,
                                       "an answer of its is no map");
    }

    return 0;
}

/*
d_neo4j_internal_answer
  A FAILURE is all that ever makes the server ignore a request, and what is sent
after one is read by d_neo4j_internal_recover, so an IGNORED here is as wrong as
a record.
*/
int
d_neo4j_internal_answer(
    struct dj_neo4j*       _db,
    struct dj_neo4j_value* _metadata
)
{
    struct dj_internal_neo4j_reader reader;  // filled before it is read
    unsigned                        tag    = 0u;
    int                             result = d_neo4j_internal_receive(_db,
                                                                      &tag,
                                                                      &reader);

    if (result != 0)
    {
        return result;
    }

    if ( (tag == D_INTERNAL_NEO4J_REPLY_RECORD) ||
         (tag == D_INTERNAL_NEO4J_REPLY_IGNORED) )
    {
        return d_neo4j_internal_broken(_db,
                                       "it sent something else where an "
                                       "answer was due");
    }

    result = d_neo4j_internal_metadata(_db,
                                       &reader,
                                       _metadata);

    if (result != 0)
    {
        return result;
    }

    return (tag == D_INTERNAL_NEO4J_REPLY_FAILURE)
               ? d_neo4j_internal_fail_reply(_db,
                                             _metadata)
               : 0;
}


#endif  // D_INTERNAL_NEO4J == 1
