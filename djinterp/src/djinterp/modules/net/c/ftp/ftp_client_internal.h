/*******************************************************************************
* djinterp [net]                                           ftp_client_internal.h
*
* Private helpers shared by the two halves of the FTP client.
*   ftp_client.c holds the session - connecting, securing, logging in, and
* the control connection's replies - and ftp_client_data.c the data
* connections and transfers. Both read and write connections, and exchange
* commands, through the helpers declared here, which ftp_client.c defines.
* Not installed, and not part of the public interface.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/net/c/ftp/ftp_client_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONNECTIONS
    -----------
    1.  Transfers
    2.  Lifetime
2.  CONTROL
    -------
    1.  Commands and replies
*/

#ifndef DJINTERP_NET_FTP_FTP_CLIENT_INTERNAL_H
#define DJINTERP_NET_FTP_FTP_CLIENT_INTERNAL_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_client.h"  // dj_ftp_client
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_command.h"  // dj_ftp_command
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_common.h"  // dj_ftp_error
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint16_t


// linkage: declared inside D_EXTERN_C_BEGIN / D_EXTERN_C_END so that C++
// translation units link against the C definitions in ftp_client.c.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONNECTIONS
//==============================================================================

// 1.1    Transfers
//------------------------------------------------------------------------------
// reads, writes and closes go through the client's security layer while it
// is in force on a connection and to its transport otherwise, both reported
// as dj_ftp_io: CLOSED at the end of the stream, and TRANSPORT for a
// transport failure. A write sends everything and flushes it; a plain
// connection has no close to send. The transport's last error is the
// connection's `failure` when plain, and the layer's record of its
// transport when secured; the layer's own status for a failure is kept in
// the client's `security_last`.
// d_ftp_internal_client_failure() turns a failed outcome of these calls into
// an FTP error, taking the transport's error into `failure` and `net_error`
// first: a timeout, `_lost` for a stream that ended or broke, or
// D_FTP_ERROR_TLS with the layer's status kept in `security_status` - a
// secured stream ending without its close counts as lost, not as TLS, on
// the control connection alone, whose replies frame themselves.
/**
 * @brief Reads from a connection, through the security layer while it is in
 *        force there.
 *
 * @param[in,out] _client      the client, which keeps a layer's failure for
 *                             d_ftp_internal_client_failure().
 * @param[in,out] _connection  the control or data connection.
 * @param[out]    _buffer      where the bytes go.
 * @param[in]     _capacity    the most to read.
 * @param[out]    _out_read    how many were read.
 * @return D_FTP_IO_OK; CLOSED at the end of the stream; TRANSPORT for a
 *         transport failure, or the security layer's status.
 */
enum dj_ftp_io
d_ftp_internal_client_read(
    struct dj_ftp_client*     _client,
    struct dj_ftp_connection* _connection,
    void*                     _buffer,
    size_t                    _capacity,
    size_t*                   _out_read
);

/**
 * @brief Writes everything to a connection and flushes it, through the security
 *        layer while it is in force there.
 *
 * @param[in,out] _client      the client, which keeps a layer's failure for
 *                             d_ftp_internal_client_failure().
 * @param[in,out] _connection  the control or data connection.
 * @param[in]     _data        the bytes.
 * @param[in]     _size        how many.
 * @return D_FTP_IO_OK; CLOSED at the end of the stream; TRANSPORT for a
 *         transport failure, or the security layer's status.
 */
enum dj_ftp_io
d_ftp_internal_client_write(
    struct dj_ftp_client*     _client,
    struct dj_ftp_connection* _connection,
    const void*               _data,
    size_t                    _size
);

/**
 * @brief Sends the security layer's close on a secured connection.
 *
 * @param[in,out] _client      the client.
 * @param[in,out] _connection  the connection.
 * @return D_FTP_IO_OK for a plain connection, which has none to send; the
 *         layer's answer otherwise.
 */
enum dj_ftp_io
d_ftp_internal_client_shutdown(
    struct dj_ftp_client*     _client,
    struct dj_ftp_connection* _connection
);

/**
 * @brief Turns a failed outcome of the connection calls into an FTP error.
 *
 * @note The transport's error goes into `failure` and `net_error` first. A
 *       secured stream ending without its close counts as lost, not TLS, on the
 *       control connection alone, whose replies frame themselves.
 *
 * @param[in,out] _client      the client.
 * @param[in,out] _connection  one of its connections.
 * @param[in]     _io          the failed outcome.
 * @param[in]     _lost        the error for a stream that ended or broke.
 * @return D_FTP_ERROR_TIMED_OUT; `_lost`; or D_FTP_ERROR_TLS, with the layer's
 *         status in `security_status`.
 */
enum dj_ftp_error
d_ftp_internal_client_failure(
    struct dj_ftp_client*     _client,
    struct dj_ftp_connection* _connection,
    enum dj_ftp_io            _io,
    enum dj_ftp_error         _lost
);

// 1.2    Lifetime
//------------------------------------------------------------------------------
// d_ftp_internal_client_dial() connects a closed connection to a host and
// port, bounded by the options' connect_timeout_ms, and on failure returns
// D_FTP_ERROR_RESOLVE, D_FTP_ERROR_TIMED_OUT, D_FTP_ERROR_OUT_OF_MEMORY, or
// `_lost`, the transport's error kept in `net_error`; it bounds what it
// connects as d_ftp_internal_client_bound() does.
// d_ftp_internal_client_bound() bounds a connection's reads and writes: the
// control connection's by response_timeout_ms, a data connection's by
// idle_timeout_ms, 0 being no limit; it returns the transport's error.
// d_ftp_internal_client_secure() secures a connection with the client's
// layer, as the mechanism's client naming the server's host, and leaves no
// security behind on failure: D_FTP_ERROR_TLS with the layer's status in
// `security_status`, or D_FTP_ERROR_TIMED_OUT. d_ftp_internal_client_drop()
// closes a connection, sending the layer's close first when `_orderly`.
/**
 * @brief Bounds a connection's reads and writes.
 *
 * @note The control connection is bounded by response_timeout_ms, a data
 *       connection by idle_timeout_ms; 0 is no limit.
 *
 * @param[in,out] _client      the client.
 * @param[in,out] _connection  one of its connections.
 * @return D_NET_OK, or the transport's error.
 */
enum dj_net_error
d_ftp_internal_client_bound(
    struct dj_ftp_client*     _client,
    struct dj_ftp_connection* _connection
);

/**
 * @brief Connects a closed connection to a host and port, bounded by
 *        connect_timeout_ms.
 *
 * @param[in,out] _client      the client.
 * @param[in,out] _connection  one of its connections.
 * @param[in]     _host        the host.
 * @param[in]     _port        the port.
 * @param[in]     _lost        the error for a host no route reaches.
 * @return D_FTP_OK; D_FTP_ERROR_RESOLVE; D_FTP_ERROR_TIMED_OUT;
 *         D_FTP_ERROR_OUT_OF_MEMORY; or `_lost`, the transport's error kept in
 *         `net_error`.
 */
enum dj_ftp_error
d_ftp_internal_client_dial(
    struct dj_ftp_client*     _client,
    struct dj_ftp_connection* _connection,
    const char*               _host,
    uint16_t                  _port,
    enum dj_ftp_error         _lost
);

/**
 * @brief Secures a connection with the client's layer, naming the server's
 *        host.
 *
 * @param[in,out] _client      the client.
 * @param[in,out] _connection  one of its connections.
 * @return D_FTP_OK; D_FTP_ERROR_TLS, with the layer's status in
 *         `security_status`; or D_FTP_ERROR_TIMED_OUT. A failure leaves no
 *         security behind.
 */
enum dj_ftp_error
d_ftp_internal_client_secure(
    struct dj_ftp_client*     _client,
    struct dj_ftp_connection* _connection
);

/**
 * @brief Releases a connection: its security layer, then its transport.
 *
 * @note The transport's kept error is forgotten with it.
 *
 * @param[in,out] _client      the client.
 * @param[in,out] _connection  the connection, closed after.
 * @param[in]     _orderly     whether the layer is closed in order first.
 */
void
d_ftp_internal_client_drop(
    struct dj_ftp_client*     _client,
    struct dj_ftp_connection* _connection,
    bool                      _orderly
);


//==============================================================================
// 2.  CONTROL
//==============================================================================

// 2.1    Commands and replies
//------------------------------------------------------------------------------
// d_ftp_internal_client_reply() reads the next whole reply into `reply`;
// d_ftp_internal_client_send() writes one command line;
// d_ftp_internal_client_exchange() does both, reading past preliminary
// replies, and leaves the final reply for the caller to judge - only a
// failure to send or read is an error there. d_ftp_internal_client_positive()
// reports whether the last reply was 2yz, and
// d_ftp_internal_client_refusal() the error for a reply that did not give
// what was asked: its own, or D_FTP_ERROR_UNEXPECTED_REPLY for the wrong
// positive one.
/**
 * @brief Reads the next whole reply into `reply`.
 *
 * @param[in,out] _client  the client.
 * @return D_FTP_OK, or the error of a read that failed or a reply that is
 *         malformed.
 */
enum dj_ftp_error
d_ftp_internal_client_reply(
    struct dj_ftp_client* _client
);

/**
 * @brief Writes one command line.
 *
 * @param[in,out] _client    the client.
 * @param[in]     _command   the command.
 * @param[in]     _argument  its argument, or NULL.
 * @return D_FTP_OK, or the error of a line that cannot be formatted or written.
 */
enum dj_ftp_error
d_ftp_internal_client_send(
    struct dj_ftp_client* _client,
    enum dj_ftp_command   _command,
    const char*           _argument
);

/**
 * @brief Sends a command and reads past preliminary replies to the final one,
 *        for the caller to judge.
 *
 * @param[in,out] _client    the client.
 * @param[in]     _command   the command.
 * @param[in]     _argument  its argument, or NULL.
 * @return D_FTP_OK whatever the reply; an error only when the send or a read
 *         fails.
 */
enum dj_ftp_error
d_ftp_internal_client_exchange(
    struct dj_ftp_client* _client,
    enum dj_ftp_command   _command,
    const char*           _argument
);

/**
 * @brief Whether the client's last reply was a positive completion, 2yz.
 *
 * @param[in] _client  the client.
 * @return true if it was; false otherwise.
 */
bool
d_ftp_internal_client_positive(
    const struct dj_ftp_client* _client
);

/**
 * @brief The error for a last reply that did not give what was asked.
 *
 * @param[in] _client  the client.
 * @return the reply's own error, or D_FTP_ERROR_UNEXPECTED_REPLY for the wrong
 *         positive one.
 */
enum dj_ftp_error
d_ftp_internal_client_refusal(
    const struct dj_ftp_client* _client
);

D_EXTERN_C_END


#endif  // DJINTERP_NET_FTP_FTP_CLIENT_INTERNAL_H
