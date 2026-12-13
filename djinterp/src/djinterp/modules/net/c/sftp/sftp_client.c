/*******************************************************************************
* djinterp [net]                                                   sftp_client.c
*
* Implementation of the SFTP client declared in sftp_client.h.
*   Received bytes collect in one buffer sized for the largest packet; a
* whole packet is parsed where it lies, and what follows it stays for the
* next. Requests are built in one reusable writer. This file holds the
* session and every single-request operation; sftp_transfer.c holds the
* pipelined transfers, through the helpers sftp_client_internal.h shares.
*
*
* path:      /src/djinterp/modules/net/c/sftp/sftp_client.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.27
*                                                            revised: 2026.12.10
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/net/c/sftp/sftp_client.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // malloc, free
#include <string.h>   // memcpy, memmove, memset
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_bytes
#include "../../../../../../inc/djinterp/modules/net/c/sftp/sftp_common.h"  // codec
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_channel.h"  // dj_ssh_channel
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_common.h"  // dj_ssh_error
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_engine.h"  // dj_ssh_stream
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_session.h"  // dj_ssh_session
#include "../../../../../../inc/djinterp/modules/net/c/ssh/ssh_wire.h"  // dj_ssh_writer
#include "./sftp_client_internal.h"  // shared helpers
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t,
                                                             // uint32_t,
                                                             // uint64_t,
                                                             // UINT32_MAX


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// PACKET_ROOM
//   constant: bytes a READ reply or a WRITE request carries besides its data
// - header, id, handle, offset, and length - rounded up generously; a
// chunk plus this must fit the server's packet limit.
static const uint64_t PACKET_ROOM = 1024u;


//==============================================================================
// 3.  CLIENT
//==============================================================================

/**
 * @brief Records a stream failure, and returns its error.
 *
 * @param[in,out] _client  the client; keeps the connection's error and, over
 *                         its own channel, the SSH status beneath it.
 * @param[in]     _error   the connection's error; D_NET_OK for a read of
 *                         nothing, the stream's end.
 * @return D_SFTP_ERROR_CONNECTION_LOST for an ended or lost stream, else the
 *         error as SFTP's.
 *
 * File-local: records a stream failure - the connection's error and, over the
 * client's own channel, the SSH status beneath it - and returns its error. A
 * read of nothing with no error is the stream's end, before the reply's:
 * D_NET_ERROR_CLOSED, the stream ended too soon, as d_net_read_exactly would
 * say, and the channel's output ended beneath it.
 */
D_STATIC
enum dj_sftp_error
d_sftp_internal_client_failed(
    struct dj_sftp_client* _client,
    enum dj_net_error      _error
)
{
    // the stream ended too soon
    if (_error == D_NET_OK)
    {
        _client->net_error  = D_NET_ERROR_CLOSED;
        _client->ssh_status = (_client->owns_channel) ? D_SSH_ERROR_CLOSED
                                                      : D_SSH_OK;

        return D_SFTP_ERROR_CONNECTION_LOST;
    }

    _client->net_error  = _error;
    _client->ssh_status = (_client->owns_channel) ? _client->channel.failure
                                                  : D_SSH_OK;

    return d_sftp_error_from_net(_error);
}

/*
d_sftp_internal_client_receive
  Reads the next whole packet. Before reading more, a partial
packet moves to the front of the buffer, which - sized for the largest
packet plus room - then always has space for the rest of it. The packet's
reader borrows the buffer until the next call.
*/
enum dj_sftp_error
d_sftp_internal_client_receive(
    struct dj_sftp_client* _client,
    struct dj_sftp_packet* _out
)
{
    // until a whole packet is buffered
    for (;;)
    {
        const unsigned char* const pending = _client->buffer +
                                             _client->buffer_start;
        const size_t               size    = _client->buffer_end -
                                             _client->buffer_start;
        size_t                     total   = 0u;
        const enum dj_sftp_frame   frame   = d_sftp_packet_frame(pending,
                                                                 size,
                                                                 &total);

        // a length no packet may have
        if (frame == D_SFTP_FRAME_MALFORMED)
        {
            return D_SFTP_ERROR_PROTOCOL;
        }

        // a whole packet: step past it, and parse it where it lies
        if (frame == D_SFTP_FRAME_COMPLETE)
        {
            _client->buffer_start += total;

            return d_sftp_packet_parse(pending + 4u,
                                       total - 4u,
                                       _out);
        }

        // the partial packet moves to the front
        if (_client->buffer_start > 0u)
        {
            memmove(_client->buffer,
                    pending,
                    size);

            _client->buffer_start = 0u;
            _client->buffer_end   = size;
        }

        const struct dj_net_io_result result =
            d_net_connection_read(_client->connection,
                                  _client->buffer + _client->buffer_end,
                                  D_SFTP_CLIENT_BUFFER_SIZE -
                                  _client->buffer_end);

        // nothing arrived: the stream's end, or its failure
        if (result.count == 0u)
        {
            return d_sftp_internal_client_failed(_client,
                                                 result.error);
        }

        _client->buffer_end += result.count;
    }
}

/*
d_sftp_internal_client_begin
  File-local: starts a request in the emptied writer, under the next id.
Ids run from 1 and wrap back to 1, so a reply can never be mistaken for one
to a request long gone: no more than a pipeline's worth are outstanding.
*/
D_STATIC
bool
d_sftp_internal_client_begin(
    struct dj_sftp_client* _client,
    uint8_t                _type,
    uint32_t*              _out_id,
    size_t*                _out_mark
)
{
    const uint32_t id = _client->next_id;

    _client->next_id       = (id == UINT32_MAX) ? 1u : (id + 1u);
    _client->writer.size   = 0u;
    _client->writer.failed = false;
    *_out_id               = id;

    return d_sftp_packet_begin(&_client->writer,
                               _type,
                               id,
                               _out_mark);
}

/**
 * @brief Finishes the request in the writer, and writes it.
 *
 * @param[in,out] _client  the client.
 * @param[in]     _built   whether the request was built.
 * @param[in]     _mark    where the request starts in the writer.
 * @return D_SFTP_OK; D_SFTP_ERROR_MESSAGE_TOO_LARGE or
 *         D_SFTP_ERROR_OUT_OF_MEMORY for a request that could not be built; or
 *         the stream's error.
 *
 * File-local: finishes the request in the writer and writes it. Arguments are
 * validated before building, so a request that could not be built was too long
 * for a packet, or ran out of memory.
 */
D_STATIC
enum dj_sftp_error
d_sftp_internal_client_send(
    struct dj_sftp_client* _client,
    bool                   _built,
    size_t                 _mark
)
{
    // a failed build, or a packet past the limit
    if ( (!_built) ||
         (!d_sftp_packet_end(&_client->writer,
                             _mark)) )
    {
        return ((_client->writer.size - _mark) > D_SFTP_PACKET_MAX)
               ? D_SFTP_ERROR_MESSAGE_TOO_LARGE
               : D_SFTP_ERROR_OUT_OF_MEMORY;
    }

    const enum dj_net_error written = d_net_write_all(_client->connection,
                                                      _client->writer.data,
                                                      _client->writer.size,
                                                      NULL);

    return (written == D_NET_OK) ? D_SFTP_OK
                                 : d_sftp_internal_client_failed(_client,
                                                                 written);
}

/**
 * @brief Reads the reply to the one request outstanding.
 *
 * @param[in,out] _client  the client.
 * @param[in]     _id      the request's id.
 * @param[out]    _out     the reply.
 * @return D_SFTP_OK; D_SFTP_ERROR_PROTOCOL for a reply with another id; or the
 *         stream's error.
 *
 * File-local: reads the reply to the one request outstanding. A packet with any
 * other id breaks the protocol.
 */
D_STATIC
enum dj_sftp_error
d_sftp_internal_client_reply(
    struct dj_sftp_client* _client,
    uint32_t               _id,
    struct dj_sftp_packet* _out
)
{
    const enum dj_sftp_error error = d_sftp_internal_client_receive(_client,
                                                                    _out);

    // a failure, or the reply awaited
    if ( (error != D_SFTP_OK) ||
         (_out->id == _id) )
    {
        return error;
    }

    return D_SFTP_ERROR_PROTOCOL;
}

/*
d_sftp_internal_client_status
  Reads a STATUS reply, keeping its code and message - the
message truncated to fit, and NUL-terminated - and returns the error it
means. A packet that is not a well-formed STATUS breaks the protocol.
*/
enum dj_sftp_error
d_sftp_internal_client_status(
    struct dj_sftp_client* _client,
    struct dj_sftp_packet* _packet
)
{
    uint32_t            code    = 0u;
    struct dj_pack_text message = { NULL, 0u };

    // a status of the right shape
    if ( (_packet->type != D_SFTP_FXP_STATUS) ||
         (d_sftp_read_status(&_packet->body,
                             &code,
                             &message) != D_SFTP_OK) )
    {
        return D_SFTP_ERROR_PROTOCOL;
    }

    const size_t length = (message.length < sizeof(_client->status_message))
                          ? message.length
                          : (sizeof(_client->status_message) - 1u);

    // memcpy wants a valid source even for zero bytes
    if (length > 0u)
    {
        memcpy(_client->status_message,
               message.data,
               length);
    }

    _client->status_message[length] = '\0';
    _client->status_code            = code;

    return d_sftp_error_from_status(code);
}

/**
 * @brief Awaits a request that STATUS alone answers, and returns what it means.
 *
 * @param[in,out] _client  the client.
 * @param[in]     _id      the request's id.
 * @return D_SFTP_OK; the server's refusal, as an SFTP error; or the stream's
 *         error.
 *
 * File-local: awaits a request that STATUS alone answers - REMOVE, MKDIR,
 * CLOSE, and the like - and returns what it means.
 */
D_STATIC
enum dj_sftp_error
d_sftp_internal_client_done(
    struct dj_sftp_client* _client,
    uint32_t               _id
)
{
    struct dj_sftp_packet    packet = { 0u, 0u, { NULL, 0u, 0u, false } };
    const enum dj_sftp_error error  = d_sftp_internal_client_reply(_client,
                                                                   _id,
                                                                   &packet);

    return (error != D_SFTP_OK) ? error
                                : d_sftp_internal_client_status(_client,
                                                                &packet);
}

/**
 * @brief Awaits a reply of `_type`.
 *
 * @param[in,out] _client  the client.
 * @param[in]     _id      the request's id.
 * @param[in]     _type    the reply wanted.
 * @param[out]    _out     the reply.
 * @return D_SFTP_OK; the server's refusal; D_SFTP_ERROR_PROTOCOL for a STATUS
 *         claiming success, or a reply of another type; or the stream's error.
 *
 * File-local: awaits a reply of `_type`. A STATUS instead carries the server's
 * refusal - or, if it claims success, breaks the protocol, since it answered
 * without the result asked for.
 */
D_STATIC
enum dj_sftp_error
d_sftp_internal_client_answer(
    struct dj_sftp_client* _client,
    uint32_t               _id,
    uint8_t                _type,
    struct dj_sftp_packet* _out
)
{
    enum dj_sftp_error error = d_sftp_internal_client_reply(_client,
                                                            _id,
                                                            _out);

    // a failure, or the reply asked for
    if ( (error != D_SFTP_OK) ||
         (_out->type == _type) )
    {
        return error;
    }

    error = d_sftp_internal_client_status(_client,
                                          _out);

    return (error != D_SFTP_OK) ? error : D_SFTP_ERROR_PROTOCOL;
}

/**
 * @brief Sends a request whose body is one path.
 *
 * @param[in,out] _client  the client.
 * @param[in]     _type    STAT, LSTAT, REMOVE, RMDIR, REALPATH, READLINK or
 *                         OPENDIR.
 * @param[in]     _path    the path.
 * @param[out]    _out_id  the request's id.
 * @return D_SFTP_OK; D_SFTP_ERROR_MESSAGE_TOO_LARGE or
 *         D_SFTP_ERROR_OUT_OF_MEMORY for a request that could not be built; or
 *         the stream's error.
 *
 * File-local: sends a request whose body is one path: STAT, LSTAT, REMOVE,
 * RMDIR, REALPATH, READLINK, or OPENDIR.
 */
D_STATIC
enum dj_sftp_error
d_sftp_internal_client_path(
    struct dj_sftp_client* _client,
    uint8_t                _type,
    const char*            _path,
    uint32_t*              _out_id
)
{
    size_t     mark  = 0u;
    const bool built = ( (d_sftp_internal_client_begin(_client,
                                                       _type,
                                                       _out_id,
                                                       &mark)) &&
                         (d_ssh_write_cstring(&_client->writer,
                                              _path)) );

    return d_sftp_internal_client_send(_client,
                                       built,
                                       mark);
}

/**
 * @brief Sends a request whose body is a path and an attribute record.
 *
 * @param[in,out] _client      the client.
 * @param[in]     _type        MKDIR or SETSTAT.
 * @param[in]     _path        the path.
 * @param[in]     _attributes  the record.
 * @param[out]    _out_id      the request's id.
 * @return D_SFTP_OK; D_SFTP_ERROR_MESSAGE_TOO_LARGE or
 *         D_SFTP_ERROR_OUT_OF_MEMORY for a request that could not be built; or
 *         the stream's error.
 *
 * File-local: sends a request whose body is a path and an attribute record:
 * MKDIR or SETSTAT.
 */
D_STATIC
enum dj_sftp_error
d_sftp_internal_client_path_attributes(
    struct dj_sftp_client*           _client,
    uint8_t                          _type,
    const char*                      _path,
    const struct dj_sftp_attributes* _attributes,
    uint32_t*                        _out_id
)
{
    size_t     mark  = 0u;
    const bool built = ( (d_sftp_internal_client_begin(_client,
                                                       _type,
                                                       _out_id,
                                                       &mark))       &&
                         (d_ssh_write_cstring(&_client->writer,
                                              _path))                &&
                         (d_sftp_write_attributes(&_client->writer,
                                                  _attributes)) );

    return d_sftp_internal_client_send(_client,
                                       built,
                                       mark);
}

/**
 * @brief Sends a request whose body is a handle, or an EXTENDED request naming
 *        its extension first.
 *
 * @param[in,out] _client     the client.
 * @param[in]     _type       CLOSE, FSTAT, READDIR, or EXTENDED.
 * @param[in]     _extension  the extension's name, for EXTENDED; else NULL.
 * @param[in]     _handle     the handle.
 * @param[out]    _out_id     the request's id.
 * @return D_SFTP_OK; D_SFTP_ERROR_MESSAGE_TOO_LARGE or
 *         D_SFTP_ERROR_OUT_OF_MEMORY for a request that could not be built; or
 *         the stream's error.
 *
 * File-local: sends a request whose body is a handle - CLOSE, FSTAT, READDIR -
 * or, with `_extension`, an EXTENDED request naming it first.
 */
D_STATIC
enum dj_sftp_error
d_sftp_internal_client_handle_request(
    struct dj_sftp_client*       _client,
    uint8_t                      _type,
    const char*                  _extension,
    const struct dj_sftp_handle* _handle,
    uint32_t*                    _out_id
)
{
    size_t     mark  = 0u;
    const bool built = ( (d_sftp_internal_client_begin(_client,
                                                       _type,
                                                       _out_id,
                                                       &mark))         &&
                         ( (!_extension) ||
                           (d_ssh_write_cstring(&_client->writer,
                                                _extension)) )         &&
                         (d_ssh_write_string(&_client->writer,
                                             _handle->bytes,
                                             _handle->length)) );

    return d_sftp_internal_client_send(_client,
                                       built,
                                       mark);
}

/*
d_sftp_internal_client_read_request
  Sends a READ for `_length` bytes at `_offset`.
*/
enum dj_sftp_error
d_sftp_internal_client_read_request(
    struct dj_sftp_client*       _client,
    const struct dj_sftp_handle* _handle,
    uint64_t                     _offset,
    uint32_t                     _length,
    uint32_t*                    _out_id
)
{
    size_t     mark  = 0u;
    const bool built = ( (d_sftp_internal_client_begin(_client,
                                                       D_SFTP_FXP_READ,
                                                       _out_id,
                                                       &mark))      &&
                         (d_ssh_write_string(&_client->writer,
                                             _handle->bytes,
                                             _handle->length))      &&
                         (d_ssh_write_uint64(&_client->writer,
                                             _offset))              &&
                         (d_ssh_write_uint32(&_client->writer,
                                             _length)) );

    return d_sftp_internal_client_send(_client,
                                       built,
                                       mark);
}

/*
d_sftp_internal_client_write_request
  Sends a WRITE of `_data` at `_offset`.
*/
enum dj_sftp_error
d_sftp_internal_client_write_request(
    struct dj_sftp_client*       _client,
    const struct dj_sftp_handle* _handle,
    uint64_t                     _offset,
    struct dj_pack_bytes         _data,
    uint32_t*                    _out_id
)
{
    size_t     mark  = 0u;
    const bool built = ( (d_sftp_internal_client_begin(_client,
                                                       D_SFTP_FXP_WRITE,
                                                       _out_id,
                                                       &mark))      &&
                         (d_ssh_write_string(&_client->writer,
                                             _handle->bytes,
                                             _handle->length))      &&
                         (d_ssh_write_uint64(&_client->writer,
                                             _offset))              &&
                         (d_ssh_write_string(&_client->writer,
                                             _data.data,
                                             _data.size)) );

    return d_sftp_internal_client_send(_client,
                                       built,
                                       mark);
}

/**
 * @brief Awaits a HANDLE reply, and copies the handle out.
 *
 * @param[in,out] _client  the client.
 * @param[in]     _id      the request's id.
 * @param[out]    _out     the handle.
 * @return D_SFTP_OK; D_SFTP_ERROR_PROTOCOL for a malformed handle; the server's
 *         refusal, as an SFTP error; or the stream's error.
 *
 * File-local: awaits a HANDLE reply, copying the handle out.
 */
D_STATIC
enum dj_sftp_error
d_sftp_internal_client_handle(
    struct dj_sftp_client* _client,
    uint32_t               _id,
    struct dj_sftp_handle* _out
)
{
    struct dj_sftp_packet    packet = { 0u, 0u, { NULL, 0u, 0u, false } };
    const enum dj_sftp_error error  =
        d_sftp_internal_client_answer(_client,
                                      _id,
                                      D_SFTP_FXP_HANDLE,
                                      &packet);

    return (error != D_SFTP_OK) ? error
                                : d_sftp_read_handle(&packet.body,
                                                     _out);
}

/**
 * @brief Awaits an ATTRS reply, and reads the record out.
 *
 * @param[in,out] _client  the client.
 * @param[in]     _id      the request's id.
 * @param[out]    _out     the record.
 * @return D_SFTP_OK; D_SFTP_ERROR_PROTOCOL for a malformed record; the server's
 *         refusal, as an SFTP error; or the stream's error.
 *
 * File-local: awaits an ATTRS reply, reading the record out.
 */
D_STATIC
enum dj_sftp_error
d_sftp_internal_client_attributes(
    struct dj_sftp_client*     _client,
    uint32_t                   _id,
    struct dj_sftp_attributes* _out
)
{
    struct dj_sftp_packet packet = { 0u, 0u, { NULL, 0u, 0u, false } };
    enum dj_sftp_error    error  = d_sftp_internal_client_answer(
                                       _client,
                                       _id,
                                       D_SFTP_FXP_ATTRS,
                                       &packet);

    // one record, and nothing after it
    if ( (error == D_SFTP_OK) &&
         ( (!d_sftp_read_attributes(&packet.body,
                                    _out)) ||
           (!d_ssh_reader_done(&packet.body)) ) )
    {
        error = D_SFTP_ERROR_PROTOCOL;
    }

    return error;
}

/**
 * @brief Awaits a NAME reply of exactly one entry, and copies its name out,
 *        terminated.
 *
 * @param[in,out] _client    the client.
 * @param[in]     _id        the request's id.
 * @param[out]    _out       the name.
 * @param[in]     _capacity  its room.
 * @return D_SFTP_OK; D_SFTP_ERROR_MESSAGE_TOO_LARGE for a name past
 *         `_capacity`; D_SFTP_ERROR_PROTOCOL for any other count; the server's
 *         refusal; or the stream's error.
 *
 * File-local: awaits a NAME reply holding exactly one entry, as REALPATH and
 * READLINK return, and copies its name out, NUL-terminated.
 */
D_STATIC
enum dj_sftp_error
d_sftp_internal_client_single_name(
    struct dj_sftp_client* _client,
    uint32_t               _id,
    char*                  _out,
    size_t                 _capacity
)
{
    struct dj_sftp_packet packet = { 0u, 0u, { NULL, 0u, 0u, false } };
    struct dj_sftp_name   name   = { 0 };
    uint32_t              count  = 0u;
    enum dj_sftp_error    error  = d_sftp_internal_client_answer(
                                       _client,
                                       _id,
                                       D_SFTP_FXP_NAME,
                                       &packet);

    memset(&name,
           0,
           sizeof(name));

    // exactly one entry, and nothing after it
    if ( (error == D_SFTP_OK) &&
         ( (!d_ssh_read_uint32(&packet.body,
                               &count))                      ||
           (count != 1u)                                     ||
           (d_sftp_read_name(&packet.body,
                             &name) != D_SFTP_OK)            ||
           (!d_ssh_reader_done(&packet.body)) ) )
    {
        error = D_SFTP_ERROR_PROTOCOL;
    }

    // the name and its terminator must fit
    if ( (error == D_SFTP_OK) &&
         (name.filename.length >= _capacity) )
    {
        error = D_SFTP_ERROR_MESSAGE_TOO_LARGE;
    }

    if (error != D_SFTP_OK)
    {
        return error;
    }

    // memcpy wants a valid source even for zero bytes
    if (name.filename.length > 0u)
    {
        memcpy(_out,
               name.filename.data,
               name.filename.length);
    }

    _out[name.filename.length] = '\0';

    return D_SFTP_OK;
}

/*
d_sftp_internal_client_ready
  The checks every operation starts with: a client, the
pointers it needs, and the client open.
*/
enum dj_sftp_error
d_sftp_internal_client_ready(
    const struct dj_sftp_client* _client,
    const void*                  _first,
    const void*                  _second
)
{
    // parameter validation
    if ( (!_client) ||
         (!_first)  ||
         (!_second) )
    {
        return D_SFTP_ERROR_INVALID_ARGUMENT;
    }

    return (_client->open) ? D_SFTP_OK : D_SFTP_ERROR_STATE;
}

/*
d_sftp_internal_attributes_ok
  File-local: reports whether attributes can be sent: none at all, or a
record flagging only fields version 3 defines.
*/
D_STATIC
bool
d_sftp_internal_attributes_ok(
    const struct dj_sftp_attributes* _attributes
)
{
    const uint32_t fields = D_SFTP_ATTR_SIZE        |
                            D_SFTP_ATTR_UIDGID      |
                            D_SFTP_ATTR_PERMISSIONS |
                            D_SFTP_ATTR_ACMODTIME;

    return ( (!_attributes) ||
             ((_attributes->flags & ~fields) == 0u) );
}

/*
d_sftp_internal_chunk
  File-local: the chunk size a stated limit allows: the limit, capped at
D_SFTP_CHUNK_MAX; D_SFTP_CHUNK_SIZE where the server states none.
*/
D_STATIC
uint32_t
d_sftp_internal_chunk(
    uint64_t _limit
)
{
    // no limit stated
    if (_limit == 0u)
    {
        return D_SFTP_CHUNK_SIZE;
    }

    return (_limit < D_SFTP_CHUNK_MAX) ? (uint32_t)_limit : D_SFTP_CHUNK_MAX;
}

/*
d_sftp_internal_packet_cap
  File-local: tightens a data limit so a chunk and PACKET_ROOM fit the
server's packet limit, where it states one.
*/
D_STATIC
uint64_t
d_sftp_internal_packet_cap(
    uint64_t _data_limit,
    uint64_t _packet_limit
)
{
    // no packet limit, or one too small to tighten anything by
    if (_packet_limit <= PACKET_ROOM)
    {
        return _data_limit;
    }

    const uint64_t room = _packet_limit - PACKET_ROOM;

    return ( (_data_limit == 0u) ||
             (_data_limit > room) ) ? room : _data_limit;
}

/**
 * @brief Asks for limits@openssh.com's limits, and sizes chunks by them.
 *
 * @param[in,out] _client  the client.
 * @return D_SFTP_OK, a refusal leaving the defaults; or the stream's error.
 *
 * File-local: asks for limits@openssh.com's limits and sizes chunks by them.
 * The extension is a courtesy: a server that refuses the request leaves the
 * defaults in place; only a broken stream fails the opening.
 */
D_STATIC
enum dj_sftp_error
d_sftp_internal_client_limits(
    struct dj_sftp_client* _client
)
{
    struct dj_sftp_packet packet = { 0u, 0u, { NULL, 0u, 0u, false } };
    struct dj_sftp_limits limits = { 0u, 0u, 0u, 0u };
    uint32_t              id     = 0u;
    size_t                mark   = 0u;
    const bool            built  =
        ( (d_sftp_internal_client_begin(_client,
                                        D_SFTP_FXP_EXTENDED,
                                        &id,
                                        &mark)) &&
          (d_ssh_write_cstring(&_client->writer,
                               "limits@openssh.com")) );
    enum dj_sftp_error    error  = d_sftp_internal_client_send(_client,
                                                               built,
                                                               mark);

    // the reply, and the limits in it
    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_answer(_client,
                                              id,
                                              D_SFTP_FXP_EXTENDED_REPLY,
                                              &packet);
    }

    if (error == D_SFTP_OK)
    {
        error = d_sftp_read_limits(&packet.body,
                                   &limits);
    }

    // a refusal leaves the defaults
    if ( (error >= D_SFTP_ERROR_EOF) &&
         (error <= D_SFTP_ERROR_UNSUPPORTED) )
    {
        return D_SFTP_OK;
    }

    // a broken stream, or limits to apply
    if (error != D_SFTP_OK)
    {
        return error;
    }

    _client->read_size  = d_sftp_internal_chunk(
                              d_sftp_internal_packet_cap(limits.read_length,
                                                         limits.packet_length));
    _client->write_size = d_sftp_internal_chunk(
                              d_sftp_internal_packet_cap(limits.write_length,
                                                         limits.packet_length));

    return D_SFTP_OK;
}

/**
 * @brief Sends INIT, then reads VERSION.
 *
 * @param[in,out] _client  the client.
 * @return D_SFTP_OK; D_SFTP_ERROR_VERSION for a server below version 3;
 *         D_SFTP_ERROR_PROTOCOL for a reply that is not VERSION; or the
 *         stream's error.
 *
 * File-local: INIT, which carries the version where other packets carry an id,
 * then VERSION. A server may answer with a version above 3 only by breaking
 * draft 02, which bids it answer with the lower of the two; such a server is
 * spoken to in version 3 all the same.
 */
D_STATIC
enum dj_sftp_error
d_sftp_internal_client_handshake(
    struct dj_sftp_client* _client
)
{
    struct dj_sftp_packet packet = { 0u, 0u, { NULL, 0u, 0u, false } };
    size_t                mark   = 0u;

    _client->writer.size   = 0u;
    _client->writer.failed = false;

    const bool         built = d_sftp_packet_begin(&_client->writer,
                                                   D_SFTP_FXP_INIT,
                                                   D_SFTP_VERSION,
                                                   &mark);
    enum dj_sftp_error error = d_sftp_internal_client_send(_client,
                                                           built,
                                                           mark);

    // the server's VERSION
    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_receive(_client,
                                               &packet);
    }

    if ( (error == D_SFTP_OK) &&
         (packet.type != D_SFTP_FXP_VERSION) )
    {
        error = D_SFTP_ERROR_PROTOCOL;
    }

    // a version this client can speak
    if ( (error == D_SFTP_OK) &&
         (packet.id < D_SFTP_VERSION) )
    {
        error = D_SFTP_ERROR_VERSION;
    }

    // the extensions it announces
    if (error == D_SFTP_OK)
    {
        error = d_sftp_read_extensions(&packet.body,
                                       &_client->extensions);
    }

    // its limits, where it states them
    if ( (error == D_SFTP_OK) &&
         ((_client->extensions & D_SFTP_EXT_LIMITS) != 0u) )
    {
        error = d_sftp_internal_client_limits(_client);
    }

    _client->version = D_SFTP_VERSION;

    return error;
}

/*
d_sftp_client_init
  Zeroes the client, then sets what zero does not mean: an empty writer,
the first request id, and the default chunk sizes. A zeroed channel is a
closed one.
*/
void
d_sftp_client_init(
    struct dj_sftp_client* _client
)
{
    // parameter validation
    if (!_client)
    {
        return;
    }

    memset(_client,
           0,
           sizeof(*_client));
    d_ssh_writer_init(&_client->writer);

    _client->next_id    = 1u;
    _client->read_size  = D_SFTP_CHUNK_SIZE;
    _client->write_size = D_SFTP_CHUNK_SIZE;
    _client->net_error  = D_NET_OK;
    _client->ssh_status = D_SSH_OK;

    return;
}

/*
d_sftp_client_close
  The server's sftp-server exits at EOF, and the channel closes after it:
closing the channel's view says both. A caller's connection is the
caller's. The diagnostics survive, for a caller inspecting why an open
failed.
*/
void
d_sftp_client_close(
    struct dj_sftp_client* _client
)
{
    // parameter validation
    if (!_client)
    {
        return;
    }

    // a channel this client opened is this client's to close
    if (_client->owns_channel)
    {
        d_net_connection_close(&_client->channel.base);
        d_ssh_channel_free(&_client->channel);
        _client->owns_channel = false;
    }

    free(_client->buffer);
    d_ssh_writer_free(&_client->writer);
    d_ssh_writer_init(&_client->writer);

    _client->buffer       = NULL;
    _client->buffer_start = 0u;
    _client->buffer_end   = 0u;
    _client->connection   = NULL;
    _client->open         = false;
    _client->version      = 0u;
    _client->extensions   = 0u;

    return;
}

/*
d_sftp_client_open_connection
  The buffer is allocated before the first byte is sent, so a client that
cannot hold a reply never asks for one.
*/
enum dj_sftp_error
d_sftp_client_open_connection(
    struct dj_sftp_client*    _client,
    struct dj_net_connection* _connection
)
{
    // parameter validation
    if ( (!_client) ||
         (!d_net_connection_is_complete(_connection)) )
    {
        return D_SFTP_ERROR_INVALID_ARGUMENT;
    }

    // one session at a time
    if ( (_client->open) ||
         (_client->buffer) )
    {
        return D_SFTP_ERROR_STATE;
    }

    _client->buffer = malloc(D_SFTP_CLIENT_BUFFER_SIZE);

    // no room for replies, no requests
    if (!_client->buffer)
    {
        return D_SFTP_ERROR_OUT_OF_MEMORY;
    }

    _client->connection        = _connection;
    _client->buffer_start      = 0u;
    _client->buffer_end        = 0u;
    _client->next_id           = 1u;
    _client->read_size         = D_SFTP_CHUNK_SIZE;
    _client->write_size        = D_SFTP_CHUNK_SIZE;
    _client->extensions        = 0u;
    _client->status_code       = 0u;
    _client->status_message[0] = '\0';
    _client->net_error         = D_NET_OK;
    _client->ssh_status        = D_SSH_OK;

    const enum dj_sftp_error error = d_sftp_internal_client_handshake(_client);

    // a failed exchange leaves the client closed; the channel is the
    // caller's to release, or d_sftp_client_open()'s
    if (error != D_SFTP_OK)
    {
        free(_client->buffer);

        _client->buffer     = NULL;
        _client->connection = NULL;

        return error;
    }

    _client->open = true;

    return D_SFTP_OK;
}

/*
d_sftp_client_open
  The channel is released on any failure, so a failed open owns nothing.
Once the subsystem runs, the client speaks over the channel's view.
*/
enum dj_sftp_error
d_sftp_client_open(
    struct dj_sftp_client* _client,
    struct dj_ssh_session* _session
)
{
    // parameter validation
    if ( (!_client) ||
         (!_session) )
    {
        return D_SFTP_ERROR_INVALID_ARGUMENT;
    }

    // one session at a time
    if ( (_client->open) ||
         (_client->owns_channel) )
    {
        return D_SFTP_ERROR_STATE;
    }

    _client->net_error  = D_NET_OK;
    _client->ssh_status = D_SSH_OK;

    enum dj_ssh_error status = d_ssh_channel_open(_session,
                                                  &_client->channel);

    // the channel, then the subsystem on it
    if (status == D_SSH_OK)
    {
        _client->owns_channel = true;
        status                = d_ssh_channel_subsystem(&_client->channel,
                                                        "sftp");
    }

    // a refused subsystem means no SFTP here
    if (status != D_SSH_OK)
    {
        _client->ssh_status = status;
        d_sftp_client_close(_client);

        return (status == D_SSH_ERROR_CHANNEL) ? D_SFTP_ERROR_UNSUPPORTED
                                             : D_SFTP_ERROR_TRANSPORT;
    }

    const enum dj_sftp_error error =
        d_sftp_client_open_connection(_client,
                                      &_client->channel.base);

    // a failed exchange releases the channel too
    if (error != D_SFTP_OK)
    {
        d_sftp_client_close(_client);
    }

    return error;
}

/*
d_sftp_client_realpath
  REALPATH answers with a single NAME, the canonical path.
*/
enum dj_sftp_error
d_sftp_client_realpath(
    struct dj_sftp_client* _client,
    const char*            _path,
    char*                  _out,
    size_t                 _capacity
)
{
    uint32_t           id    = 0u;
    enum dj_sftp_error error = d_sftp_internal_client_ready(_client,
                                                            _path,
                                                            _out);

    // room for at least the terminator
    if ( (error == D_SFTP_OK) &&
         (_capacity == 0u) )
    {
        error = D_SFTP_ERROR_INVALID_ARGUMENT;
    }

    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_path(_client,
                                            D_SFTP_FXP_REALPATH,
                                            _path,
                                            &id);
    }

    return (error != D_SFTP_OK) ? error
                                : d_sftp_internal_client_single_name(_client,
                                                                     id,
                                                                     _out,
                                                                     _capacity);
}

/*
d_sftp_client_stat
  STAT follows symbolic links.
*/
enum dj_sftp_error
d_sftp_client_stat(
    struct dj_sftp_client*     _client,
    const char*                _path,
    struct dj_sftp_attributes* _out
)
{
    uint32_t           id    = 0u;
    enum dj_sftp_error error = d_sftp_internal_client_ready(_client,
                                                            _path,
                                                            _out);

    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_path(_client,
                                            D_SFTP_FXP_STAT,
                                            _path,
                                            &id);
    }

    return (error != D_SFTP_OK) ? error
                                : d_sftp_internal_client_attributes(_client,
                                                                    id,
                                                                    _out);
}

/*
d_sftp_client_lstat
  LSTAT describes a symbolic link itself.
*/
enum dj_sftp_error
d_sftp_client_lstat(
    struct dj_sftp_client*     _client,
    const char*                _path,
    struct dj_sftp_attributes* _out
)
{
    uint32_t           id    = 0u;
    enum dj_sftp_error error = d_sftp_internal_client_ready(_client,
                                                            _path,
                                                            _out);

    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_path(_client,
                                            D_SFTP_FXP_LSTAT,
                                            _path,
                                            &id);
    }

    return (error != D_SFTP_OK) ? error
                                : d_sftp_internal_client_attributes(_client,
                                                                    id,
                                                                    _out);
}

/*
d_sftp_client_setstat
  The attributes are checked before building, so a record version 3 cannot
express is the caller's error, not a failed write.
*/
enum dj_sftp_error
d_sftp_client_setstat(
    struct dj_sftp_client*           _client,
    const char*                      _path,
    const struct dj_sftp_attributes* _attributes
)
{
    uint32_t           id    = 0u;
    enum dj_sftp_error error = d_sftp_internal_client_ready(_client,
                                                            _path,
                                                            _attributes);

    // a record this version can send
    if ( (error == D_SFTP_OK) &&
         (!d_sftp_internal_attributes_ok(_attributes)) )
    {
        error = D_SFTP_ERROR_INVALID_ARGUMENT;
    }

    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_path_attributes(_client,
                                                       D_SFTP_FXP_SETSTAT,
                                                       _path,
                                                       _attributes,
                                                       &id);
    }

    return (error != D_SFTP_OK) ? error
                                : d_sftp_internal_client_done(_client,
                                                              id);
}

/*
d_sftp_client_remove
  REMOVE deletes a file; directories take RMDIR.
*/
enum dj_sftp_error
d_sftp_client_remove(
    struct dj_sftp_client* _client,
    const char*            _path
)
{
    uint32_t           id    = 0u;
    enum dj_sftp_error error = d_sftp_internal_client_ready(_client,
                                                            _path,
                                                            _path);

    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_path(_client,
                                            D_SFTP_FXP_REMOVE,
                                            _path,
                                            &id);
    }

    return (error != D_SFTP_OK) ? error
                                : d_sftp_internal_client_done(_client,
                                                              id);
}

/*
d_sftp_client_rename
  posix-rename@openssh.com takes the same two paths as RENAME, after its
name; it replaces the target as rename(2) does, atomically.
*/
enum dj_sftp_error
d_sftp_client_rename(
    struct dj_sftp_client* _client,
    const char*            _from,
    const char*            _to,
    bool                   _replace
)
{
    uint32_t           id    = 0u;
    size_t             mark  = 0u;
    enum dj_sftp_error error = d_sftp_internal_client_ready(_client,
                                                            _from,
                                                            _to);

    // replacing needs the extension; version 3's RENAME refuses to
    if ( (error == D_SFTP_OK) &&
         (_replace)           &&
         ((_client->extensions & D_SFTP_EXT_POSIX_RENAME) == 0u) )
    {
        error = D_SFTP_ERROR_UNSUPPORTED;
    }

    if (error == D_SFTP_OK)
    {
        const uint8_t type  = (_replace) ? D_SFTP_FXP_EXTENDED
                                         : D_SFTP_FXP_RENAME;
        const bool    built =
            ( (d_sftp_internal_client_begin(_client,
                                            type,
                                            &id,
                                            &mark))                       &&
              ( (!_replace) ||
                (d_ssh_write_cstring(&_client->writer,
                                     "posix-rename@openssh.com")) )       &&
              (d_ssh_write_cstring(&_client->writer,
                                   _from))                                &&
              (d_ssh_write_cstring(&_client->writer,
                                   _to)) );

        error = d_sftp_internal_client_send(_client,
                                            built,
                                            mark);
    }

    return (error != D_SFTP_OK) ? error
                                : d_sftp_internal_client_done(_client,
                                                              id);
}

/*
d_sftp_client_readlink
  READLINK answers with a single NAME, the link's target.
*/
enum dj_sftp_error
d_sftp_client_readlink(
    struct dj_sftp_client* _client,
    const char*            _path,
    char*                  _out,
    size_t                 _capacity
)
{
    uint32_t           id    = 0u;
    enum dj_sftp_error error = d_sftp_internal_client_ready(_client,
                                                            _path,
                                                            _out);

    // room for at least the terminator
    if ( (error == D_SFTP_OK) &&
         (_capacity == 0u) )
    {
        error = D_SFTP_ERROR_INVALID_ARGUMENT;
    }

    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_path(_client,
                                            D_SFTP_FXP_READLINK,
                                            _path,
                                            &id);
    }

    return (error != D_SFTP_OK) ? error
                                : d_sftp_internal_client_single_name(_client,
                                                                     id,
                                                                     _out,
                                                                     _capacity);
}

/*
d_sftp_client_symlink
  Target first, then the link: OpenSSH's order, the reverse of draft 02's,
which the OpenSSH PROTOCOL file records and every deployed server follows.
*/
enum dj_sftp_error
d_sftp_client_symlink(
    struct dj_sftp_client* _client,
    const char*            _target,
    const char*            _link
)
{
    uint32_t           id    = 0u;
    size_t             mark  = 0u;
    enum dj_sftp_error error = d_sftp_internal_client_ready(_client,
                                                            _target,
                                                            _link);

    if (error == D_SFTP_OK)
    {
        const bool built = ( (d_sftp_internal_client_begin(_client,
                                                           D_SFTP_FXP_SYMLINK,
                                                           &id,
                                                           &mark))   &&
                             (d_ssh_write_cstring(&_client->writer,
                                                  _target))          &&
                             (d_ssh_write_cstring(&_client->writer,
                                                  _link)) );

        error = d_sftp_internal_client_send(_client,
                                            built,
                                            mark);
    }

    return (error != D_SFTP_OK) ? error
                                : d_sftp_internal_client_done(_client,
                                                              id);
}

/*
d_sftp_client_mkdir
  NULL attributes send an empty record: the server's defaults.
*/
enum dj_sftp_error
d_sftp_client_mkdir(
    struct dj_sftp_client*           _client,
    const char*                      _path,
    const struct dj_sftp_attributes* _attributes
)
{
    uint32_t           id    = 0u;
    enum dj_sftp_error error = d_sftp_internal_client_ready(_client,
                                                            _path,
                                                            _path);

    // a record this version can send
    if ( (error == D_SFTP_OK) &&
         (!d_sftp_internal_attributes_ok(_attributes)) )
    {
        error = D_SFTP_ERROR_INVALID_ARGUMENT;
    }

    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_path_attributes(_client,
                                                       D_SFTP_FXP_MKDIR,
                                                       _path,
                                                       _attributes,
                                                       &id);
    }

    return (error != D_SFTP_OK) ? error
                                : d_sftp_internal_client_done(_client,
                                                              id);
}

/*
d_sftp_client_rmdir
  RMDIR removes an empty directory.
*/
enum dj_sftp_error
d_sftp_client_rmdir(
    struct dj_sftp_client* _client,
    const char*            _path
)
{
    uint32_t           id    = 0u;
    enum dj_sftp_error error = d_sftp_internal_client_ready(_client,
                                                            _path,
                                                            _path);

    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_path(_client,
                                            D_SFTP_FXP_RMDIR,
                                            _path,
                                            &id);
    }

    return (error != D_SFTP_OK) ? error
                                : d_sftp_internal_client_done(_client,
                                                              id);
}

/**
 * @brief Sends one READDIR, and passes its entries on in order.
 *
 * @param[in,out] _client    the client.
 * @param[in]     _handle    the directory's handle.
 * @param[in]     _callback  takes each entry.
 * @param[in]     _context   the callback's context.
 * @return D_SFTP_OK; D_SFTP_ERROR_EOF once the directory is exhausted; the
 *         callback's error; the server's refusal; or the stream's error.
 *
 * File-local: one READDIR, its entries passed on in order. Returns
 * D_SFTP_ERROR_EOF once the directory is exhausted.
 */
D_STATIC
enum dj_sftp_error
d_sftp_internal_client_entries(
    struct dj_sftp_client*       _client,
    const struct dj_sftp_handle* _handle,
    dj_sftp_entry_fn             _callback,
    void*                        _context
)
{
    struct dj_sftp_packet packet = { 0u, 0u, { NULL, 0u, 0u, false } };
    uint32_t              id     = 0u;
    uint32_t              count  = 0u;
    enum dj_sftp_error    error  = d_sftp_internal_client_handle_request(
                                       _client,
                                       D_SFTP_FXP_READDIR,
                                       NULL,
                                       _handle,
                                       &id);

    // a NAME, or the directory's end
    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_answer(_client,
                                              id,
                                              D_SFTP_FXP_NAME,
                                              &packet);
    }

    if ( (error == D_SFTP_OK) &&
         (!d_ssh_read_uint32(&packet.body,
                             &count)) )
    {
        error = D_SFTP_ERROR_PROTOCOL;
    }

    // each entry in turn, until the callback declines
    for (uint32_t index = 0u;
         ( (error == D_SFTP_OK) &&
           (index < count) );
         index++)
    {
        struct dj_sftp_name entry = { 0 };

        memset(&entry,
               0,
               sizeof(entry));

        error = d_sftp_read_name(&packet.body,
                                 &entry);

        if (error == D_SFTP_OK)
        {
            error = _callback(_context,
                              &entry);
        }
    }

    // the packet ends with its last entry
    if ( (error == D_SFTP_OK) &&
         (!d_ssh_reader_done(&packet.body)) )
    {
        error = D_SFTP_ERROR_PROTOCOL;
    }

    return error;
}

/*
d_sftp_client_list
  OPENDIR, READDIR until EOF, CLOSE. The handle is closed whatever ended the
listing, so a callback that stops early leaks nothing on the server.
*/
enum dj_sftp_error
d_sftp_client_list(
    struct dj_sftp_client* _client,
    const char*            _path,
    dj_sftp_entry_fn       _callback,
    void*                  _context
)
{
    struct dj_sftp_handle handle = { 0 };
    uint32_t              id     = 0u;
    enum dj_sftp_error    error  = d_sftp_internal_client_ready(_client,
                                                                _path,
                                                                _path);

    // the callback is checked apart, since ISO C forbids viewing it as
    // data; a missing argument outranks a closed client, as everywhere
    if (!_callback)
    {
        error = D_SFTP_ERROR_INVALID_ARGUMENT;
    }

    memset(&handle,
           0,
           sizeof(handle));

    // the directory's handle
    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_path(_client,
                                            D_SFTP_FXP_OPENDIR,
                                            _path,
                                            &id);
    }

    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_handle(_client,
                                              id,
                                              &handle);
    }

    if (error != D_SFTP_OK)
    {
        return error;
    }

    // READDIR until the server reports the end
    do
    {
        error = d_sftp_internal_client_entries(_client,
                                               &handle,
                                               _callback,
                                               _context);
    } while (error == D_SFTP_OK);

    const enum dj_sftp_error closing = d_sftp_client_close_file(_client,
                                                                &handle);

    // the directory's end is the listing's success
    error = (error == D_SFTP_ERROR_EOF) ? D_SFTP_OK : error;

    return (error != D_SFTP_OK) ? error : closing;
}

/*
d_sftp_client_open_file
  Flags beyond the six version 3 defines are refused before anything is
sent.
*/
enum dj_sftp_error
d_sftp_client_open_file(
    struct dj_sftp_client*           _client,
    const char*                      _path,
    uint32_t                         _flags,
    const struct dj_sftp_attributes* _attributes,
    struct dj_sftp_handle*           _out
)
{
    const uint32_t     known = D_SFTP_OPEN_READ     |
                               D_SFTP_OPEN_WRITE    |
                               D_SFTP_OPEN_APPEND   |
                               D_SFTP_OPEN_CREATE   |
                               D_SFTP_OPEN_TRUNCATE |
                               D_SFTP_OPEN_EXCLUSIVE;
    uint32_t           id    = 0u;
    size_t             mark  = 0u;
    enum dj_sftp_error error = d_sftp_internal_client_ready(_client,
                                                            _path,
                                                            _out);

    // flags and attributes this version can send
    if ( (error == D_SFTP_OK)                              &&
         ( ((_flags & ~known) != 0u) ||
           (!d_sftp_internal_attributes_ok(_attributes)) ) )
    {
        error = D_SFTP_ERROR_INVALID_ARGUMENT;
    }

    if (error == D_SFTP_OK)
    {
        const bool built = ( (d_sftp_internal_client_begin(_client,
                                                           D_SFTP_FXP_OPEN,
                                                           &id,
                                                           &mark))       &&
                             (d_ssh_write_cstring(&_client->writer,
                                                  _path))                &&
                             (d_ssh_write_uint32(&_client->writer,
                                                 _flags))                &&
                             (d_sftp_write_attributes(&_client->writer,
                                                      _attributes)) );

        error = d_sftp_internal_client_send(_client,
                                            built,
                                            mark);
    }

    return (error != D_SFTP_OK) ? error
                                : d_sftp_internal_client_handle(_client,
                                                                id,
                                                                _out);
}

/*
d_sftp_client_close_file
  CLOSE is where some servers report a failed write, so its status matters.
*/
enum dj_sftp_error
d_sftp_client_close_file(
    struct dj_sftp_client*       _client,
    const struct dj_sftp_handle* _handle
)
{
    uint32_t           id    = 0u;
    enum dj_sftp_error error = d_sftp_internal_client_ready(_client,
                                                            _handle,
                                                            _handle);

    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_handle_request(_client,
                                                      D_SFTP_FXP_CLOSE,
                                                      NULL,
                                                      _handle,
                                                      &id);
    }

    return (error != D_SFTP_OK) ? error
                                : d_sftp_internal_client_done(_client,
                                                              id);
}

/*
d_sftp_client_read
  One request, no more than `read_size` bytes; a reply longer than asked
breaks the protocol.
*/
enum dj_sftp_error
d_sftp_client_read(
    struct dj_sftp_client*       _client,
    const struct dj_sftp_handle* _handle,
    uint64_t                     _offset,
    void*                        _buffer,
    size_t                       _capacity,
    size_t*                      _out_read
)
{
    struct dj_sftp_packet packet = { 0u, 0u, { NULL, 0u, 0u, false } };
    struct dj_pack_bytes  data   = { NULL, 0u };
    uint32_t              id     = 0u;
    enum dj_sftp_error    error  = d_sftp_internal_client_ready(_client,
                                                                _handle,
                                                                _buffer);

    // somewhere to put the count, and room for a byte
    if ( (error == D_SFTP_OK) &&
         ( (!_out_read) ||
           (_capacity == 0u) ) )
    {
        error = D_SFTP_ERROR_INVALID_ARGUMENT;
    }

    if (error != D_SFTP_OK)
    {
        return error;
    }

    const uint32_t length = (_capacity < (size_t)_client->read_size)
                            ? (uint32_t)_capacity
                            : _client->read_size;

    *_out_read = 0u;
    error      = d_sftp_internal_client_read_request(_client,
                                                     _handle,
                                                     _offset,
                                                     length,
                                                     &id);

    // DATA, or a status: EOF at the end of the file
    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_answer(_client,
                                              id,
                                              D_SFTP_FXP_DATA,
                                              &packet);
    }

    if ( (error == D_SFTP_OK) &&
         ( (d_sftp_read_data(&packet.body,
                             &data) != D_SFTP_OK) ||
           (data.size > length) ) )
    {
        error = D_SFTP_ERROR_PROTOCOL;
    }

    // the bytes, however few
    if ( (error == D_SFTP_OK) &&
         (data.size > 0u) )
    {
        memcpy(_buffer,
               data.data,
               data.size);

        *_out_read = data.size;
    }

    return error;
}

/*
d_sftp_client_fstat
  FSTAT describes an open file.
*/
enum dj_sftp_error
d_sftp_client_fstat(
    struct dj_sftp_client*       _client,
    const struct dj_sftp_handle* _handle,
    struct dj_sftp_attributes*   _out
)
{
    uint32_t           id    = 0u;
    enum dj_sftp_error error = d_sftp_internal_client_ready(_client,
                                                            _handle,
                                                            _out);

    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_handle_request(_client,
                                                      D_SFTP_FXP_FSTAT,
                                                      NULL,
                                                      _handle,
                                                      &id);
    }

    return (error != D_SFTP_OK) ? error
                                : d_sftp_internal_client_attributes(_client,
                                                                    id,
                                                                    _out);
}

/*
d_sftp_client_fsync
  fsync@openssh.com takes the handle alone, after its name.
*/
enum dj_sftp_error
d_sftp_client_fsync(
    struct dj_sftp_client*       _client,
    const struct dj_sftp_handle* _handle
)
{
    uint32_t           id    = 0u;
    enum dj_sftp_error error = d_sftp_internal_client_ready(_client,
                                                            _handle,
                                                            _handle);

    // the server must offer it
    if ( (error == D_SFTP_OK) &&
         ((_client->extensions & D_SFTP_EXT_FSYNC) == 0u) )
    {
        error = D_SFTP_ERROR_UNSUPPORTED;
    }

    if (error == D_SFTP_OK)
    {
        error = d_sftp_internal_client_handle_request(_client,
                                                      D_SFTP_FXP_EXTENDED,
                                                      "fsync@openssh.com",
                                                      _handle,
                                                      &id);
    }

    return (error != D_SFTP_OK) ? error
                                : d_sftp_internal_client_done(_client,
                                                              id);
}
