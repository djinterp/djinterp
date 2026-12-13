/*******************************************************************************
* djinterp [net]                                               ftp_client_data.c
*
* Implementation of the FTP and FTPS client declared in ftp_client.h: data
* connections and transfers.
*   A passive data connection is dialed to the control connection's peer, as
* TCP recorded it, and an active one is accepted on the control connection's
* own local address, from that peer alone. While PROT P is in force, TLS
* runs over every data connection with the client as the TLS client. Data
* ends at close_notify over TLS, or at the end of a plain stream.
*
*
* path:      /src/djinterp/modules/net/c/ftp/ftp_client_data.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.10
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_client.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <string.h>   // memchr, memcpy, strchr, strcmp, strcspn, strlen
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_text
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_command.h"  // commands
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_common.h"  // dj_ftp_buffer
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_endpoint.h"  // dj_ftp_endpoint
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_feature.h"  // MLST feature
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_listing.h"  // listing formats
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_options.h"  // data modes
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_reply.h"  // replies
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_security.h"  // PROT levels
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_transfer.h"  // TYPE, ASCII
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // dj_net_endpoint
#include "../../../../../../inc/djinterp/modules/net/c/tcp/tcp.h"  // dj_tcp_listener
#include "./ftp_client_internal.h"  // shared helpers
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint16_t


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// dj_ftp_internal_transfer
//   struct: one transfer's request: its command and argument, the callback
// that takes or supplies the data, and whether ASCII conversion applies.
struct dj_ftp_internal_transfer
{
    enum dj_ftp_command command;   // RETR, STOR, LIST, or MLSD
    const char*         argument;  // the path, or NULL
    dj_ftp_sink_fn      sink;      // downloads: takes the data
    dj_ftp_source_fn    source;    // uploads: supplies the data
    void*               context;   // passed to the callback
    bool                convert;   // ASCII type: convert line ends
};


//==============================================================================
// 3.  CLIENT
//==============================================================================

/**
 * @brief Sends TYPE once per session, for the options' representation type.
 *
 * @param[in,out] _client  the client.
 * @return D_FTP_OK, or the reply's refusal, or the exchange's error.
 *
 * File-local: sends TYPE once per session, for the options' representation
 * type.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_type(
    struct dj_ftp_client* _client
)
{
    // once per session is enough
    if (_client->type_sent)
    {
        return D_FTP_OK;
    }

    char                 text[D_FTP_TYPE_ARGUMENT_SIZE] = { 0 };
    struct dj_ftp_buffer argument                       = { NULL, 0u, 0u };

    d_ftp_buffer_init(&argument,
                      text,
                      sizeof(text));

    enum dj_ftp_error error = d_ftp_type_format(&_client->options.type,
                                                &argument);

    // the argument, then the command, then its verdict
    if (error == D_FTP_OK)
    {
        error = d_ftp_internal_client_exchange(_client,
                                               D_FTP_COMMAND_TYPE,
                                               text);
    }

    if (error == D_FTP_OK)
    {
        error = d_ftp_error_from_reply(_client->reply.code);
    }

    _client->type_sent = (error == D_FTP_OK);

    return error;
}

/**
 * @brief Asks for an extended passive port.
 *
 * @param[in,out] _client    the client.
 * @param[out]    _out_port  the port; 0 after a refusal in automatic mode,
 *                           which is remembered.
 * @return D_FTP_OK, after a refusal in automatic mode too; the reply's refusal;
 *         D_FTP_ERROR_UNEXPECTED_REPLY for a 229 without a port; or the
 *         exchange's error.
 *
 * File-local: asks for an extended passive port. A refusal in automatic mode is
 * remembered, so later transfers go straight to PASV, and leaves `_out_port` at
 * 0.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_epsv(
    struct dj_ftp_client* _client,
    uint16_t*             _out_port
)
{
    struct dj_ftp_endpoint  offered = { .family = D_FTP_FAMILY_NONE };
    const enum dj_ftp_error error   =
        d_ftp_internal_client_exchange(_client,
                                       D_FTP_COMMAND_EPSV,
                                       NULL);

    // the exchange itself failed
    if (error != D_FTP_OK)
    {
        return error;
    }

    // refused: PASV may stand in, in automatic mode only
    if (_client->reply.code != D_FTP_REPLY_EXTENDED_PASSIVE)
    {
        if (_client->options.data_mode != D_FTP_DATA_PASSIVE_AUTO)
        {
            return d_ftp_internal_client_refusal(_client);
        }

        _client->extended_refused = true;

        return D_FTP_OK;
    }

    // a 229 without a port is no answer
    if (d_ftp_parse_epsv(_client->reply.text.data,
                         _client->reply.text.length,
                         &offered) != D_FTP_OK)
    {
        return D_FTP_ERROR_UNEXPECTED_REPLY;
    }

    *_out_port = offered.port;

    return D_FTP_OK;
}

/**
 * @brief Asks for a passive port with PASV.
 *
 * @param[in,out] _client  the client.
 * @param[out]    _target  the port, and the address only when the options trust
 *                         PASV's; its family NONE otherwise.
 * @return D_FTP_OK; the reply's refusal; D_FTP_ERROR_UNEXPECTED_REPLY for a 227
 *         without an endpoint; or the exchange's error.
 *
 * File-local: asks for a passive port with PASV. The port always lands in
 * `_target`; the address does only when the options trust PASV addresses,
 * leaving `_target`'s family NONE otherwise.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_pasv(
    struct dj_ftp_client*   _client,
    struct dj_ftp_endpoint* _target
)
{
    struct dj_ftp_endpoint  offered = { .family = D_FTP_FAMILY_NONE };
    const enum dj_ftp_error error   =
        d_ftp_internal_client_exchange(_client,
                                       D_FTP_COMMAND_PASV,
                                       NULL);

    // the exchange failed, or PASV was refused
    if ( (error != D_FTP_OK) ||
         (_client->reply.code != D_FTP_REPLY_PASSIVE) )
    {
        return (error != D_FTP_OK) ? error
                                   : d_ftp_internal_client_refusal(_client);
    }

    // a 227 without an address and port is no answer
    if (d_ftp_parse_pasv(_client->reply.text.data,
                         _client->reply.text.length,
                         &offered) != D_FTP_OK)
    {
        return D_FTP_ERROR_UNEXPECTED_REPLY;
    }

    // the whole endpoint when trusted, otherwise its port alone
    if (!_client->options.ignore_pasv_address)
    {
        *_target = offered;
    }
    else
    {
        _target->port = offered.port;
    }

    return D_FTP_OK;
}

/**
 * @brief Opens a passive data connection: EPSV, or PASV where EPSV is refused
 *        or not wanted.
 *
 * @param[in,out] _client  the client.
 * @return D_FTP_OK; D_FTP_ERROR_DATA_CONNECTION for no peer to reach; or the
 *         request's or the dial's error.
 *
 * File-local: opens a passive data connection: EPSV, or PASV where EPSV is
 * refused or not wanted. The connection goes to the control connection's peer:
 * EPSV names no address, and a PASV address counts only when the options trust
 * it, since servers often send private ones and a hostile server can aim a
 * client anywhere.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_passive(
    struct dj_ftp_client* _client
)
{
    const enum dj_ftp_data_mode mode   = _client->options.data_mode;
    struct dj_ftp_endpoint      target = { .family = D_FTP_FAMILY_NONE };
    struct dj_net_endpoint      peer   = { 0 };
    enum dj_ftp_error           error  = D_FTP_OK;

    d_net_endpoint_init(&peer);

    // the server's own address, as the control connection recorded it
    if (!d_tcp_connection_remote_endpoint(&_client->control.tcp,
                                          &peer))
    {
        return D_FTP_ERROR_DATA_CONNECTION;
    }

    // EPSV where wanted, and not yet refused
    if ( (mode == D_FTP_DATA_EXTENDED_PASSIVE) ||
         ( (mode == D_FTP_DATA_PASSIVE_AUTO) &&
           (!_client->extended_refused) ) )
    {
        error = d_ftp_internal_client_epsv(_client,
                                           &target.port);
    }

    // PASV where EPSV was not used, or was refused
    if ( (error == D_FTP_OK) &&
         (target.port == 0u) )
    {
        error = d_ftp_internal_client_pasv(_client,
                                           &target);
    }

    // connect only once a port is known
    if (error != D_FTP_OK)
    {
        return error;
    }

    return d_ftp_internal_client_dial(
               _client,
               &_client->data,
               (target.family != D_FTP_FAMILY_NONE) ? target.address
                                                    : peer.host,
               target.port,
               D_FTP_ERROR_DATA_CONNECTION);
}

/*
d_ftp_internal_client_endpoint
  File-local: converts a transport endpoint into the FTP foundation's, for
EPRT and PORT: an IPv6 literal, holding a colon, or IPv4. An IPv4-mapped
IPv6 address (::ffff:a.b.c.d) reads as the IPv4 address it carries, which
PORT needs; a scope suffix (%eth0) is dropped, since EPRT cannot carry one.
*/
D_STATIC
bool
d_ftp_internal_client_endpoint(
    const struct dj_net_endpoint* _from,
    struct dj_ftp_endpoint*       _out
)
{
    const char* host = _from->host;

    // a mapped address carries IPv4 after its prefix
    if ( (strncmp(host,
                  "::ffff:",
                  7u) == 0) &&
         (strchr(host + 7,
                 '.')) )
    {
        host += 7;
    }

    const size_t length = strcspn(host,
                                  "%");

    // an address that fits the record, NUL included
    if ( (length == 0u) ||
         (length >= sizeof(_out->address)) )
    {
        return false;
    }

    memcpy(_out->address,
           host,
           length);

    _out->address[length] = '\0';
    _out->family          = (memchr(host,
                                    ':',
                                    length)) ? D_FTP_FAMILY_IPV6
                                             : D_FTP_FAMILY_IPV4;
    _out->port            = _from->port;

    return true;
}

/**
 * @brief Listens on an ephemeral port of the control connection's own local
 *        address.
 *
 * @param[in,out] _client     the client.
 * @param[out]    _listener   the listener.
 * @param[out]    _out_local  where it listens, as EPRT and PORT name it.
 * @return D_FTP_OK, or D_FTP_ERROR_DATA_CONNECTION.
 *
 * File-local: listens on an ephemeral port of the control connection's own
 * local address - the one the server already reaches - and reports where, as
 * EPRT and PORT will name it.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_listen(
    struct dj_ftp_client*   _client,
    struct dj_tcp_listener* _listener,
    struct dj_ftp_endpoint* _out_local
)
{
    struct dj_net_endpoint local = { 0 };
    struct dj_net_endpoint bound = { 0 };
    struct dj_net_endpoint where = { 0 };

    d_net_endpoint_init(&local);
    d_net_endpoint_init(&bound);
    d_net_endpoint_init(&where);

    // this end's address, as the control connection recorded it
    if (!d_tcp_connection_local_endpoint(&_client->control.tcp,
                                         &local))
    {
        return D_FTP_ERROR_DATA_CONNECTION;
    }

    const struct dj_pack_text host  = { local.host, strlen(local.host) };
    enum dj_net_error         error = d_net_endpoint_set(&where,
                                                         host,
                                                         0u,
                                                         D_NET_PROTOCOL_TCP);

    // a listener on it, at a port the system picks
    if (error == D_NET_OK)
    {
        error = d_tcp_listen(_listener,
                             &where,
                             NULL);
    }

    _client->net_error = error;

    // the port it picked, as the commands name it
    if ( (error != D_NET_OK)                                        ||
         (!d_tcp_listener_local_endpoint(_listener,
                                         &bound))                   ||
         (!d_ftp_internal_client_endpoint(&bound,
                                          _out_local)) )
    {
        return D_FTP_ERROR_DATA_CONNECTION;
    }

    return D_FTP_OK;
}

/**
 * @brief Tells the server where to connect, with EPRT or PORT, the reply left
 *        for the caller.
 *
 * @param[in,out] _client   the client.
 * @param[in]     _command  EPRT or PORT.
 * @param[in]     _local    where the client listens.
 * @return D_FTP_OK whatever the reply; D_FTP_ERROR_DATA_CONNECTION for an
 *         endpoint the command cannot carry; or the exchange's error.
 *
 * File-local: tells the server where to connect, with EPRT or PORT, leaving the
 * reply for the caller to judge.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_announce(
    struct dj_ftp_client*         _client,
    enum dj_ftp_command           _command,
    const struct dj_ftp_endpoint* _local
)
{
    char                 text[D_FTP_EPRT_ARGUMENT_SIZE] = { 0 };
    struct dj_ftp_buffer argument                       = { NULL, 0u, 0u };

    d_ftp_buffer_init(&argument,
                      text,
                      sizeof(text));

    const enum dj_ftp_error format =
        (_command == D_FTP_COMMAND_EPRT)
        ? d_ftp_format_eprt(_local,
                            &argument)
        : d_ftp_format_port(_local,
                            &argument);

    // an address the command cannot carry
    if (format != D_FTP_OK)
    {
        return D_FTP_ERROR_DATA_CONNECTION;
    }

    return d_ftp_internal_client_exchange(_client,
                                          _command,
                                          text);
}

/**
 * @brief Listens, then names the port with EPRT, or PORT where EPRT is refused
 *        or not wanted.
 *
 * @param[in,out] _client    the client.
 * @param[out]    _listener  the listener.
 * @return D_FTP_OK; the reply's refusal; or the listen's or the exchange's
 *         error.
 *
 * File-local: listens, then names the port with EPRT, or with PORT where EPRT
 * is refused or not wanted. PORT cannot carry IPv6, so an IPv6 connection uses
 * EPRT alone.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_active(
    struct dj_ftp_client*   _client,
    struct dj_tcp_listener* _listener
)
{
    const enum dj_ftp_data_mode mode  = _client->options.data_mode;
    struct dj_ftp_endpoint      local = { .family = D_FTP_FAMILY_NONE };
    enum dj_ftp_error           error = d_ftp_internal_client_listen(_client,
                                                                     _listener,
                                                                     &local);

    // EPRT where wanted, where not yet refused, or where PORT cannot serve
    if ( (error == D_FTP_OK)                           &&
         ( (local.family == D_FTP_FAMILY_IPV6)    ||
           (mode == D_FTP_DATA_EXTENDED_ACTIVE)   ||
           ( (mode == D_FTP_DATA_ACTIVE_AUTO) &&
             (!_client->extended_refused) ) ) )
    {
        error = d_ftp_internal_client_announce(_client,
                                               D_FTP_COMMAND_EPRT,
                                               &local);

        // a failure, or agreement
        if ( (error != D_FTP_OK) ||
             (d_ftp_internal_client_positive(_client)) )
        {
            return error;
        }

        // PORT stands in only in automatic mode, and only for IPv4
        if ( (mode != D_FTP_DATA_ACTIVE_AUTO) ||
             (local.family != D_FTP_FAMILY_IPV4) )
        {
            return d_ftp_internal_client_refusal(_client);
        }

        _client->extended_refused = true;
    }

    // PORT, when EPRT was not the answer
    if (error == D_FTP_OK)
    {
        error = d_ftp_internal_client_announce(_client,
                                               D_FTP_COMMAND_PORT,
                                               &local);
    }

    return ( (error != D_FTP_OK) ||
             (d_ftp_internal_client_positive(_client)) )
           ? error
           : d_ftp_internal_client_refusal(_client);
}

/**
 * @brief Accepts the server's active-mode connection, from the control
 *        connection's peer alone.
 *
 * @param[in,out] _client    the client.
 * @param[in,out] _listener  the listener.
 * @return D_FTP_OK, or D_FTP_ERROR_DATA_CONNECTION for a failed accept, or a
 *         connection from any other address.
 *
 * File-local: accepts the server's active-mode connection. Anyone can connect
 * to a listening port, so a connection from any address but the control
 * connection's peer is refused: without TLS it could be another host stealing
 * the transfer or feeding it. TCP records both peers the same way, as numeric
 * addresses, so the texts compare exactly.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_accept(
    struct dj_ftp_client*   _client,
    struct dj_tcp_listener* _listener
)
{
    struct dj_net_endpoint expected = { 0 };
    struct dj_net_endpoint actual   = { 0 };
    enum dj_net_error      error    = d_tcp_accept(_listener,
                                                   &_client->data.tcp);

    d_net_endpoint_init(&expected);
    d_net_endpoint_init(&actual);

    // the connection must come from the server
    if ( (error == D_NET_OK)                                  &&
         ( (!d_tcp_connection_remote_endpoint(&_client->control.tcp,
                                              &expected))           ||
           (!d_tcp_connection_remote_endpoint(&_client->data.tcp,
                                              &actual))             ||
           (strcmp(expected.host,
                   actual.host) != 0) ) )
    {
        error = D_NET_ERROR_ACCESS_DENIED;
    }

    // a transfer's reads and writes are bounded as a dialled one's are
    if (error == D_NET_OK)
    {
        error = d_ftp_internal_client_bound(_client,
                                            &_client->data);
    }

    _client->net_error = error;

    // anything else closes it
    if (error != D_NET_OK)
    {
        d_tcp_connection_close(&_client->data.tcp);

        return D_FTP_ERROR_DATA_CONNECTION;
    }

    return D_FTP_OK;
}

/**
 * @brief Sends a transfer command, and reads its preliminary reply.
 *
 * @param[in,out] _client    the client.
 * @param[in]     _transfer  the transfer: its command, its path, and its sink
 *                           or source.
 * @return D_FTP_OK on 125 or 150; the refusal of a final reply; or the
 *         exchange's error.
 *
 * File-local: sends a transfer command and reads its first reply, which must be
 * preliminary - 125 or 150, the data connection opening. A final reply here
 * refuses the transfer.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_request(
    struct dj_ftp_client*                  _client,
    const struct dj_ftp_internal_transfer* _transfer
)
{
    enum dj_ftp_error error = d_ftp_internal_client_send(_client,
                                                         _transfer->command,
                                                         _transfer->argument);

    // the first reply
    if (error == D_FTP_OK)
    {
        error = d_ftp_internal_client_reply(_client);
    }

    // which must be preliminary
    if ( (error == D_FTP_OK) &&
         (d_ftp_reply_class_of(_client->reply.code) !=
          D_FTP_REPLY_CLASS_PRELIMINARY) )
    {
        error = d_ftp_internal_client_refusal(_client);
    }

    return error;
}

/**
 * @brief Starts a transfer: TYPE, the data connection or its port, the command
 *        and its preliminary reply, then TLS while PROT P is in force.
 *
 * @param[in,out] _client       the client.
 * @param[in]     _transfer     the transfer: its command, its path, and its
 *                              sink or source.
 * @param[out]    _out_started  whether the preliminary reply came, after which
 *                              a final reply is owed.
 * @return D_FTP_OK, or the first step's error.
 *
 * File-local: starts a transfer: TYPE, the data connection or the port it will
 * come to, the command and its preliminary reply, then TLS over the data
 * connection while PROT P is in force. RFC 4217 makes the FTP client the TLS
 * client of every data connection, active ones included. `*_out_started`
 * reports whether the server answered with that preliminary reply, after which
 * a final reply is owed whatever else fails.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_begin(
    struct dj_ftp_client*                  _client,
    const struct dj_ftp_internal_transfer* _transfer,
    bool*                                  _out_started
)
{
    const enum dj_ftp_data_mode mode     = _client->options.data_mode;
    const bool                  active   =
        ( (mode == D_FTP_DATA_ACTIVE_AUTO) ||
          (mode == D_FTP_DATA_ACTIVE)      ||
          (mode == D_FTP_DATA_EXTENDED_ACTIVE) );
    struct dj_tcp_listener      listener = { 0 };

    d_tcp_listener_init(&listener);

    enum dj_ftp_error error = d_ftp_internal_client_type(_client);

    // the data connection, or the port it will come to
    if (error == D_FTP_OK)
    {
        error = (active) ? d_ftp_internal_client_active(_client,
                                                        &listener)
                         : d_ftp_internal_client_passive(_client);
    }

    // the command, answered first with a preliminary reply
    if (error == D_FTP_OK)
    {
        error = d_ftp_internal_client_request(_client,
                                              _transfer);
    }

    *_out_started = (error == D_FTP_OK);

    // an active connection arrives now
    if ( (error == D_FTP_OK) &&
         (active) )
    {
        error = d_ftp_internal_client_accept(_client,
                                             &listener);
    }

    d_tcp_listener_close(&listener);

    // TLS on the data connection while PROT P is in force
    if ( (error == D_FTP_OK) &&
         (_client->protection == D_FTP_PROTECTION_PRIVATE) )
    {
        error = d_ftp_internal_client_secure(_client,
                                             &_client->data);
    }

    // a transfer that cannot start leaves no data connection
    if (error != D_FTP_OK)
    {
        d_ftp_internal_client_drop(_client,
                                   &_client->data,
                                   false);
    }

    return error;
}

/**
 * @brief Reads a started transfer's final reply, even after its data failed.
 *
 * @param[in,out] _client  the client.
 * @return D_FTP_OK on 2yz; the reply's refusal; or the read's error.
 *
 * File-local: reads a started transfer's final reply, even after its data
 * failed, so that the next command's reply is not mistaken for this one's.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_settle(
    struct dj_ftp_client* _client
)
{
    enum dj_ftp_error error = D_FTP_OK;

    // read past any further preliminary reply
    do
    {
        error = d_ftp_internal_client_reply(_client);
    } while ( (error == D_FTP_OK) &&
              (d_ftp_reply_class_of(_client->reply.code) ==
               D_FTP_REPLY_CLASS_PRELIMINARY) );

    return (error != D_FTP_OK) ? error
                               : d_ftp_error_from_reply(_client->reply.code);
}

/**
 * @brief Hands received data to the sink, converting CR LF to LF for an ASCII
 *        type.
 *
 * @param[in]     _transfer  the transfer: its command, its path, and its sink
 *                           or source.
 * @param[in,out] _ascii     the ASCII conversion's state, or NULL for a binary
 *                           type.
 * @param[in]     _data      the data.
 * @param[in]     _size      how many.
 * @return D_FTP_OK, or the sink's or the conversion's error.
 *
 * File-local: hands received data to the sink, converting CR LF to LF for an
 * ASCII type. Conversion never grows the data, but a full buffer can stop it
 * early, so it runs in rounds; a CR held back can leave a round with nothing.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_deliver(
    const struct dj_ftp_internal_transfer* _transfer,
    struct dj_ftp_ascii_state*             _ascii,
    const char*                            _data,
    size_t                                 _size
)
{
    // binary data passes straight through
    if (!_ascii)
    {
        return _transfer->sink(_transfer->context,
                               _data,
                               _size);
    }

    char   text[D_FTP_CLIENT_CHUNK_SIZE] = { 0 };
    size_t offset                        = 0u;

    // convert, then deliver, until every byte is taken
    while (offset < _size)
    {
        struct dj_ftp_buffer out  = { NULL, 0u, 0u };
        size_t               used = 0u;

        d_ftp_buffer_init(&out,
                          text,
                          sizeof(text));

        enum dj_ftp_error error = d_ftp_ascii_from_network(_ascii,
                                                           _data + offset,
                                                           _size - offset,
                                                           &used,
                                                           &out);

        offset += used;

        // a round may have produced nothing to deliver
        if ( (error == D_FTP_OK) &&
             (out.length > 0u) )
        {
            error = _transfer->sink(_transfer->context,
                                    text,
                                    out.length);
        }

        if (error != D_FTP_OK)
        {
            return error;
        }
    }

    return D_FTP_OK;
}

/**
 * @brief Delivers the CR an ASCII transfer ended on, if it did.
 *
 * @param[in]     _transfer  the transfer: its command, its path, and its sink
 *                           or source.
 * @param[in,out] _ascii     the ASCII conversion's state.
 * @return D_FTP_OK, or the sink's error.
 *
 * File-local: delivers the CR an ASCII transfer ended on, if it did.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_flush(
    const struct dj_ftp_internal_transfer* _transfer,
    struct dj_ftp_ascii_state*             _ascii
)
{
    char                 text[4] = { 0 };
    struct dj_ftp_buffer out     = { NULL, 0u, 0u };

    d_ftp_buffer_init(&out,
                      text,
                      sizeof(text));

    enum dj_ftp_error error = d_ftp_ascii_finish(_ascii,
                                                 &out);

    // a final CR is data too
    if ( (error == D_FTP_OK) &&
         (out.length > 0u) )
    {
        error = _transfer->sink(_transfer->context,
                                text,
                                out.length);
    }

    return error;
}

/**
 * @brief Reads the data connection to its end.
 *
 * @param[in,out] _client    the client.
 * @param[in]     _transfer  the transfer: its command, its path, and its sink
 *                           or source.
 * @return D_FTP_OK at the server's close, or close_notify over TLS; the sink's
 *         error; or the connection's, a TLS stream that simply stops being a
 *         TLS failure.
 *
 * File-local: reads the data connection to its end. A plain stream ends when
 * the server closes it; a TLS stream only at close_notify - one that simply
 * stops was cut short, and is a TLS failure rather than a complete file.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_receive(
    struct dj_ftp_client*                  _client,
    const struct dj_ftp_internal_transfer* _transfer
)
{
    char                      chunk[D_FTP_CLIENT_CHUNK_SIZE] = { 0 };
    struct dj_ftp_ascii_state ascii                          = { false };

    struct dj_ftp_ascii_state* const state = (_transfer->convert) ? &ascii
                                                                 : NULL;

    // until the data ends
    for (;;)
    {
        size_t               received = 0u;
        const enum dj_ftp_io io       =
            d_ftp_internal_client_read(_client,
                                       &_client->data,
                                       chunk,
                                       sizeof(chunk),
                                       &received);

        // the layer's close, or a plain stream's end: the data is complete
        if (io == D_FTP_IO_CLOSED)
        {
            break;
        }

        // anything else failed, a secured stream ending without its close
        // included
        if (io != D_FTP_IO_OK)
        {
            return d_ftp_internal_client_failure(_client,
                                                 &_client->data,
                                                 io,
                                                 D_FTP_ERROR_DATA_CONNECTION);
        }

        const enum dj_ftp_error error =
            d_ftp_internal_client_deliver(_transfer,
                                          state,
                                          chunk,
                                          received);

        // the sink abandons the transfer
        if (error != D_FTP_OK)
        {
            return error;
        }
    }

    return (state) ? d_ftp_internal_client_flush(_transfer,
                                                 state)
                   : D_FTP_OK;
}

/**
 * @brief Writes bytes to the data connection.
 *
 * @param[in,out] _client  the client.
 * @param[in]     _data    the bytes.
 * @param[in]     _size    how many.
 * @return D_FTP_OK, or the connection's failure, as FTP's.
 *
 * File-local: writes bytes to the data connection.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_write_data(
    struct dj_ftp_client* _client,
    const char*           _data,
    size_t                _size
)
{
    // a round that produced nothing sends nothing
    if (_size == 0u)
    {
        return D_FTP_OK;
    }

    const enum dj_ftp_io io =
        d_ftp_internal_client_write(_client,
                                    &_client->data,
                                    _data,
                                    _size);

    return (io == D_FTP_IO_OK)
           ? D_FTP_OK
           : d_ftp_internal_client_failure(_client,
                                           &_client->data,
                                           io,
                                           D_FTP_ERROR_DATA_CONNECTION);
}

/**
 * @brief Sends source data, converting LF to CR LF for an ASCII type.
 *
 * @param[in,out] _client  the client.
 * @param[in,out] _ascii   the ASCII conversion's state, or NULL for a binary
 *                         type.
 * @param[in]     _data    the data.
 * @param[in]     _size    how many.
 * @return D_FTP_OK, or the conversion's or the write's error.
 *
 * File-local: sends source data, converting LF to CR LF for an ASCII type.
 * Conversion can double the data, so it runs in rounds of a buffer's worth.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_transmit(
    struct dj_ftp_client*      _client,
    struct dj_ftp_ascii_state* _ascii,
    const char*                _data,
    size_t                     _size
)
{
    // binary data goes as it is
    if (!_ascii)
    {
        return d_ftp_internal_client_write_data(_client,
                                                _data,
                                                _size);
    }

    char   text[D_FTP_CLIENT_CHUNK_SIZE] = { 0 };
    size_t offset                        = 0u;

    // convert, then send, until every byte is taken
    while (offset < _size)
    {
        struct dj_ftp_buffer out  = { NULL, 0u, 0u };
        size_t               used = 0u;

        d_ftp_buffer_init(&out,
                          text,
                          sizeof(text));

        enum dj_ftp_error error = d_ftp_ascii_to_network(_ascii,
                                                         _data + offset,
                                                         _size - offset,
                                                         &used,
                                                         &out);

        offset += used;

        // the converted round goes out before the next
        if (error == D_FTP_OK)
        {
            error = d_ftp_internal_client_write_data(_client,
                                                     text,
                                                     out.length);
        }

        if (error != D_FTP_OK)
        {
            return error;
        }
    }

    return D_FTP_OK;
}

/**
 * @brief Moves the source's data onto the data connection until the source
 *        reports the end.
 *
 * @param[in,out] _client    the client.
 * @param[in]     _transfer  the transfer: its command, its path, and its sink
 *                           or source.
 * @return D_FTP_OK; the source's error; D_FTP_ERROR_INVALID_ARGUMENT for a
 *         source that overfills its buffer; or the send's error.
 *
 * File-local: moves the source's data onto the data connection until the source
 * reports the end of the file.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_pump(
    struct dj_ftp_client*                  _client,
    const struct dj_ftp_internal_transfer* _transfer
)
{
    char                      chunk[D_FTP_CLIENT_CHUNK_SIZE] = { 0 };
    struct dj_ftp_ascii_state ascii                          = { false };

    struct dj_ftp_ascii_state* const state = (_transfer->convert) ? &ascii
                                                                 : NULL;

    // until the source runs dry
    for (;;)
    {
        size_t            size  = 0u;
        enum dj_ftp_error error = _transfer->source(_transfer->context,
                                                    chunk,
                                                    sizeof(chunk),
                                                    &size);

        // the source failed, or the file is done
        if ( (error != D_FTP_OK) ||
             (size == 0u) )
        {
            return error;
        }

        // a source that overfilled its buffer cannot be trusted
        if (size > sizeof(chunk))
        {
            return D_FTP_ERROR_INVALID_ARGUMENT;
        }

        error = d_ftp_internal_client_transmit(_client,
                                               state,
                                               chunk,
                                               size);

        if (error != D_FTP_OK)
        {
            return error;
        }
    }
}

/**
 * @brief Runs a transfer whose data flows to the client.
 *
 * @param[in,out] _client    the client.
 * @param[in]     _transfer  the transfer: its command, its path, and its sink
 *                           or source.
 * @return D_FTP_OK, or the transfer's first error.
 *
 * File-local: runs a transfer whose data flows to the client. After the
 * server's close_notify this end answers with its own; after a failure the
 * connection just closes, and a server still sending sees the transfer
 * abandoned.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_download(
    struct dj_ftp_client*                  _client,
    const struct dj_ftp_internal_transfer* _transfer
)
{
    bool              started = false;
    enum dj_ftp_error error   = d_ftp_internal_client_begin(_client,
                                                            _transfer,
                                                            &started);

    // the data, to its end
    if (error == D_FTP_OK)
    {
        error = d_ftp_internal_client_receive(_client,
                                              _transfer);
    }

    d_ftp_internal_client_drop(_client,
                               &_client->data,
                               (error == D_FTP_OK));

    // once started, the final reply is owed whatever happened
    if (started)
    {
        const enum dj_ftp_error final = d_ftp_internal_client_settle(_client);

        error = (error != D_FTP_OK) ? error : final;
    }

    return error;
}

/**
 * @brief Ends an upload's secured stream both ways: this end's close_notify,
 *        then the server's.
 *
 * @param[in,out] _client  the client.
 * @return D_FTP_OK however the wait ends, or the failure of sending this end's
 *         close.
 *
 * File-local: ends an upload's secured stream both ways: this end's close
 * (TLS's close_notify), then the server's in reply, before the connection
 * closes. Servers such as vsftpd answer close_notify with their own and count a
 * connection gone before theirs is written as a failed transfer. Once this
 * end's close is on the wire the upload is complete, and the server's final
 * reply is the verdict, so however the wait ends - its close, the end of the
 * stream, or a failure - is no error; anything else the server sends is
 * discarded, up to one chunk.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_close_upload(
    struct dj_ftp_client* _client
)
{
    char           scratch[256] = { 0 };
    enum dj_ftp_io io           =
        d_ftp_internal_client_shutdown(_client,
                                       &_client->data);

    // without its close the server cannot tell the upload is complete
    if (io != D_FTP_IO_OK)
    {
        return d_ftp_internal_client_failure(_client,
                                             &_client->data,
                                             io,
                                             D_FTP_ERROR_DATA_CONNECTION);
    }

    // then the server's close, or the end of the stream
    for (size_t discarded = 0u;
         ( (io == D_FTP_IO_OK)                    &&
           (discarded <= D_FTP_CLIENT_CHUNK_SIZE) ); )
    {
        size_t received = 0u;

        io         = d_ftp_internal_client_read(_client,
                                                &_client->data,
                                                scratch,
                                                sizeof(scratch),
                                                &received);
        discarded += received;
    }

    return D_FTP_OK;
}

/**
 * @brief Runs a transfer whose data flows to the server.
 *
 * @param[in,out] _client    the client.
 * @param[in]     _transfer  the transfer: its command, its path, and its sink
 *                           or source.
 * @return D_FTP_OK, or the transfer's first error.
 *
 * File-local: runs a transfer whose data flows to the server. Over TLS the data
 * ends with close_notify, and only then does the connection close, so the
 * server can tell a complete upload from one cut short.
 */
D_STATIC
enum dj_ftp_error
d_ftp_internal_client_upload(
    struct dj_ftp_client*                  _client,
    const struct dj_ftp_internal_transfer* _transfer
)
{
    bool              started = false;
    enum dj_ftp_error error   = d_ftp_internal_client_begin(_client,
                                                            _transfer,
                                                            &started);

    // the data, to the source's end
    if (error == D_FTP_OK)
    {
        error = d_ftp_internal_client_pump(_client,
                                           _transfer);
    }

    // close_notify marks the end of a complete upload
    if ( (error == D_FTP_OK) &&
         (_client->data.secured) )
    {
        error = d_ftp_internal_client_close_upload(_client);
    }

    d_ftp_internal_client_drop(_client,
                               &_client->data,
                               false);

    // once started, the final reply is owed whatever happened
    if (started)
    {
        const enum dj_ftp_error final = d_ftp_internal_client_settle(_client);

        error = (error != D_FTP_OK) ? error : final;
    }

    return error;
}

/*
d_ftp_client_retrieve
  RETR, converted when the representation type is ASCII.
*/
enum dj_ftp_error
d_ftp_client_retrieve(
    struct dj_ftp_client* _client,
    const char*           _path,
    dj_ftp_sink_fn        _sink,
    void*                 _context
)
{
    // parameter validation
    if ( (!_client)         ||
         (!_path)           ||
         (_path[0] == '\0') ||
         (!_sink) )
    {
        return D_FTP_ERROR_INVALID_ARGUMENT;
    }

    // transfers need a session
    if (!_client->logged_in)
    {
        return D_FTP_ERROR_BAD_SEQUENCE;
    }

    const struct dj_ftp_internal_transfer transfer =
    {
        D_FTP_COMMAND_RETR,
        _path,
        _sink,
        NULL,
        _context,
        (_client->options.type.data_type == D_FTP_TYPE_ASCII)
    };

    return d_ftp_internal_client_download(_client,
                                          &transfer);
}

/*
d_ftp_client_store
  STOR, converted when the representation type is ASCII.
*/
enum dj_ftp_error
d_ftp_client_store(
    struct dj_ftp_client* _client,
    const char*           _path,
    dj_ftp_source_fn      _source,
    void*                 _context
)
{
    // parameter validation
    if ( (!_client)         ||
         (!_path)           ||
         (_path[0] == '\0') ||
         (!_source) )
    {
        return D_FTP_ERROR_INVALID_ARGUMENT;
    }

    // transfers need a session
    if (!_client->logged_in)
    {
        return D_FTP_ERROR_BAD_SEQUENCE;
    }

    const struct dj_ftp_internal_transfer transfer =
    {
        D_FTP_COMMAND_STOR,
        _path,
        NULL,
        _source,
        _context,
        (_client->options.type.data_type == D_FTP_TYPE_ASCII)
    };

    return d_ftp_internal_client_upload(_client,
                                        &transfer);
}

/*
d_ftp_client_list
  MLSD when FEAT listed MLST or MLSD, since its facts parse exactly; LIST
otherwise. A listing passes through unconverted: the listing parser takes
CR LF as it comes.
*/
enum dj_ftp_error
d_ftp_client_list(
    struct dj_ftp_client*       _client,
    const char*                 _path,
    dj_ftp_sink_fn              _sink,
    void*                       _context,
    enum dj_ftp_listing_format* _out_format
)
{
    // parameter validation
    if ( (!_client) ||
         (!_sink) )
    {
        return D_FTP_ERROR_INVALID_ARGUMENT;
    }

    // transfers need a session
    if (!_client->logged_in)
    {
        return D_FTP_ERROR_BAD_SEQUENCE;
    }

    const bool                            machine  =
        ( (_client->features & D_FTP_FEATURE_MLST) != 0u );
    const struct dj_ftp_internal_transfer transfer =
    {
        (machine) ? D_FTP_COMMAND_MLSD : D_FTP_COMMAND_LIST,
        _path,
        _sink,
        NULL,
        _context,
        false
    };

    // the dialect the caller will parse
    if (_out_format)
    {
        *_out_format = (machine) ? D_FTP_LISTING_MLSX : D_FTP_LISTING_AUTO;
    }

    return d_ftp_internal_client_download(_client,
                                          &transfer);
}
