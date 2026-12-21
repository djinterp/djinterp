/*******************************************************************************
* djinterp [net]                                          sftp_client_internal.h
*
* Private helpers shared by the two halves of the SFTP client.
*   sftp_client.c holds the session and every single-request operation, and
* sftp_transfer.c the pipelined transfers. The transfers receive packets,
* read statuses, and send READ and WRITE requests through the helpers
* declared here, which sftp_client.c defines. Not installed, and not part of
* the public interface.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/net/c/sftp/sftp_client_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PACKETS
    -------
    1.  Receiving
    2.  Requests
2.  OPERATIONS
    ----------
    1.  Preconditions
*/

#ifndef DJINTERP_NET_SFTP_SFTP_CLIENT_INTERNAL_H
#define DJINTERP_NET_SFTP_SFTP_CLIENT_INTERNAL_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_bytes
#include "../../../../../../inc/djinterp/modules/net/c/sftp/sftp_client.h"  // dj_sftp_client
#include "../../../../../../inc/djinterp/modules/net/c/sftp/sftp_common.h"  // dj_sftp_packet
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t,
                                                             // uint64_t


// linkage: declared inside D_EXTERN_C_BEGIN / D_EXTERN_C_END so that C++
// translation units link against the C definitions in sftp_client.c.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PACKETS
//==============================================================================

// 1.1    Receiving
//------------------------------------------------------------------------------
// d_sftp_internal_client_receive() reads the next whole packet, whose reader
// borrows the client's buffer until the next call; a length past the limit
// is D_SFTP_ERROR_PROTOCOL, and a failed stream D_SFTP_ERROR_TRANSPORT or
// D_SFTP_ERROR_CONNECTION_LOST. d_sftp_internal_client_status() reads a
// STATUS reply, keeping its code and message, and returns the error it
// means; a packet that is no well-formed STATUS is D_SFTP_ERROR_PROTOCOL.
/**
 * @brief Reads the next whole packet.
 *
 * @param[in,out] _client  the client; its buffer holds the packet.
 * @param[out]    _out     the packet, whose reader borrows the client's buffer
 *                         until the next call.
 * @return D_SFTP_OK; D_SFTP_ERROR_PROTOCOL for a length past the limit; or
 *         D_SFTP_ERROR_TRANSPORT or D_SFTP_ERROR_CONNECTION_LOST for a failed
 *         stream.
 */
enum dj_sftp_error
d_sftp_internal_client_receive(
    struct dj_sftp_client* _client,
    struct dj_sftp_packet* _out
);

/**
 * @brief Reads a STATUS reply, keeping its code and message, and returns the
 *        error it means.
 *
 * @param[in,out] _client  the client; keeps the code and the message.
 * @param[in,out] _packet  the packet, which should be a STATUS.
 * @return the error the status means, D_SFTP_OK for OK; or
 *         D_SFTP_ERROR_PROTOCOL for a packet that is no well-formed STATUS.
 */
enum dj_sftp_error
d_sftp_internal_client_status(
    struct dj_sftp_client* _client,
    struct dj_sftp_packet* _packet
);

// 1.2    Requests
//------------------------------------------------------------------------------
// each sends one request under the next id, stored in `*_out_id`: a READ of
// `_length` bytes at `_offset`, or a WRITE of `_data` there. A request past
// the packet limit is D_SFTP_ERROR_MESSAGE_TOO_LARGE, one the writer could not
// build D_SFTP_ERROR_OUT_OF_MEMORY, and a failed stream as for receiving.
/**
 * @brief Sends a READ of `_length` bytes at `_offset`, under the next id.
 *
 * @param[in,out] _client  the client.
 * @param[in]     _handle  the file's handle.
 * @param[in]     _offset  where to read.
 * @param[in]     _length  how many bytes.
 * @param[out]    _out_id  the request's id.
 * @return D_SFTP_OK; D_SFTP_ERROR_MESSAGE_TOO_LARGE for a request past the
 *         packet limit; D_SFTP_ERROR_OUT_OF_MEMORY for one the writer could not
 *         build; or D_SFTP_ERROR_TRANSPORT or D_SFTP_ERROR_CONNECTION_LOST for
 *         a failed stream.
 */
enum dj_sftp_error
d_sftp_internal_client_read_request(
    struct dj_sftp_client*       _client,
    const struct dj_sftp_handle* _handle,
    uint64_t                     _offset,
    uint32_t                     _length,
    uint32_t*                    _out_id
);

/**
 * @brief Sends a WRITE of `_data` at `_offset`, under the next id.
 *
 * @param[in,out] _client  the client.
 * @param[in]     _handle  the file's handle.
 * @param[in]     _offset  where to write.
 * @param[in]     _data    the bytes.
 * @param[out]    _out_id  the request's id.
 * @return D_SFTP_OK; D_SFTP_ERROR_MESSAGE_TOO_LARGE for a request past the
 *         packet limit; D_SFTP_ERROR_OUT_OF_MEMORY for one the writer could not
 *         build; or D_SFTP_ERROR_TRANSPORT or D_SFTP_ERROR_CONNECTION_LOST for
 *         a failed stream.
 */
enum dj_sftp_error
d_sftp_internal_client_write_request(
    struct dj_sftp_client*       _client,
    const struct dj_sftp_handle* _handle,
    uint64_t                     _offset,
    struct dj_pack_bytes         _data,
    uint32_t*                    _out_id
);


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Preconditions
//------------------------------------------------------------------------------
// d_sftp_internal_client_ready() is the check every operation starts with:
// D_SFTP_ERROR_INVALID_ARGUMENT for a NULL client or pointer, then
// D_SFTP_ERROR_STATE for a client not open.
/**
 * @brief The check every operation starts with.
 *
 * @param[in] _client  the client.
 * @param[in] _first   an operation's pointer that may not be NULL; pass the
 *                     client when there is none.
 * @param[in] _second  another; likewise.
 * @return D_SFTP_OK; D_SFTP_ERROR_INVALID_ARGUMENT for a NULL client or
 *         pointer; then D_SFTP_ERROR_STATE for a client not open.
 */
enum dj_sftp_error
d_sftp_internal_client_ready(
    const struct dj_sftp_client* _client,
    const void*                  _first,
    const void*                  _second
);

D_EXTERN_C_END


#endif  // DJINTERP_NET_SFTP_SFTP_CLIENT_INTERNAL_H
