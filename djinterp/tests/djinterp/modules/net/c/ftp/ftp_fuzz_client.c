/*******************************************************************************
* djinterp [net]                                               ftp_fuzz_client.c
*
* A fuzz harness for the FTP client: the input is all that a server says, on
* the control connection and on the data connections.
*   The client makes its connections itself, so this file stands in for net's
* TCP, as the library's tests may: the harness links without tcp.c, and no
* socket is opened. The first connection made is the control's, and every other
* one a data connection, each over its own part of the input: the options, the
* piece a read gives, and a third byte that says how much of it is data.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/net/c/ftp/ftp_fuzz_client.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// std
#include <stddef.h>  // size_t
#include <stdlib.h>  // free
#include <string.h>  // memcpy, memset
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp.h"  // under test
#include "../../../../../../inc/djinterp/modules/net/c/ftp/ftp_client.h"  // under test
#include "../../../../../../inc/djinterp/modules/net/c/tcp/tcp.h"  // what is stood in for
#include "../net_fuzz.h"  // the input, the checks
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


// D_FUZZ_FTP_CONTROL
//   constant: the socket of the control connection, as this file numbers them.
#define D_FUZZ_FTP_CONTROL 1

// D_FUZZ_FTP_DATA
//   constant: the socket of a data connection, and of a listener for one.
#define D_FUZZ_FTP_DATA 2

// D_FUZZ_FTP_LISTED
//   constant: a folder's two entries and a file's 26 bytes: 60 bytes of data,
// which a seed's third byte gives in fours.
#define D_FUZZ_FTP_LISTED                                                     \
    "type=file;size=1; a\r\ntype=dir; b\r\nxxxxxxxxxxxxxxxxxxxxxxxxxx"

// D_FUZZ_FTP_SESSION
//   constant: a server's answers to all that the harness asks, over extended
// passive connections.
#define D_FUZZ_FTP_SESSION                                                    \
    "211-F\r\n EPSV\r\n MLSD\r\n UTF8\r\n211 E\r\n200 utf\r\n200 type\r\n"    \
    "229 x (|||5000|)\r\n150 ok\r\n226 done\r\n200 t\r\n"                     \
    "229 y (|||5001|)\r\n150 ok\r\n226 ok\r\n257 made\r\n"                    \
    "229 z (|||5002|)\r\n150 ok\r\n226 ok\r\n257 \"/\"\r\n221 bye\r\n"

const struct dj_fuzz_net_seed dj_fuzz_net_seeds[] =
{
    D_FUZZ_NET_SEED("\x00\xFF\x0F" D_FUZZ_FTP_LISTED
                    "220 hi\r\n331 pw\r\n230 in\r\n" D_FUZZ_FTP_SESSION),
    D_FUZZ_NET_SEED("\x07\x03\x0F" D_FUZZ_FTP_LISTED
                    "220 hi\r\n331 pw\r\n332 acct\r\n230 in\r\n"
                    D_FUZZ_FTP_SESSION),
    D_FUZZ_NET_SEED("\x04\x64\x0F" D_FUZZ_FTP_LISTED
                    "220 hi\r\n331 pw\r\n230 in\r\n211 none\r\n200 type\r\n"
                    "500 no\r\n227 (192,0,2,1,9,9)\r\n150 ok\r\n226 done\r\n"
                    "200 t\r\n227 (192,0,2,1,9,9)\r\n150 ok\r\n226 ok\r\n"),
    D_FUZZ_NET_SEED("\x0C\xFF\x0F" D_FUZZ_FTP_LISTED
                    "220 hi\r\n331 pw\r\n230 in\r\n211 none\r\n200 type\r\n"
                    "200 port\r\n150 ok\r\n226 done\r\n200 t\r\n200 port\r\n"
                    "150 ok\r\n226 ok\r\n"),
    D_FUZZ_NET_SEED("\x12\x00\x0F" D_FUZZ_FTP_LISTED
                    "120 wait\r\n220-hi\r\n220 hi\r\n230 in\r\n"
                    D_FUZZ_FTP_SESSION),
    D_FUZZ_NET_SEED("\x00\xFF\x00" "421 full\r\n")
};

const size_t dj_fuzz_net_seed_count =
    sizeof(dj_fuzz_net_seeds) / sizeof(dj_fuzz_net_seeds[0]);

// dj_fuzz_ftp_server
//   struct: what the server says: on the control connection, and on the data
// connections one after another; how much of each is read; and how many
// connections there have been.
struct dj_fuzz_ftp_server
{
    struct dj_pack_text control;
    struct dj_pack_text data;
    size_t              control_at;
    size_t              data_at;
    size_t              piece;        // the most a read gives
    bool                ipv6;         // the server's address is one
    int                 connections;
};

// dj_internal_server
//   variable: the one server there is. The client reaches it through the
// functions below, which take no context.
static struct dj_fuzz_ftp_server dj_internal_server;


//==============================================================================
// 1.  IN TCP'S PLACE
//==============================================================================

/**
 * @brief A connection's read: a piece of what its server has left to say.
 *
 * @param[in,out] _connection  the connection.
 * @param[out]    _buffer      receives the bytes.
 * @param[in]     _size        its size.
 * @return the count, and D_NET_OK.
 */
static
struct dj_net_io_result
d_fuzz_ftp_read(
    struct dj_net_connection* _connection,
    void*                     _buffer,
    size_t                    _size
)
{
    const struct dj_tcp_connection* const connection =
        (const struct dj_tcp_connection*)_connection;
    struct dj_fuzz_ftp_server* const      server     = &dj_internal_server;
    const bool                            control    =
        (connection->socket == D_FUZZ_FTP_CONTROL);
    const struct dj_pack_text             says       =
        (control) ? server->control : server->data;
    size_t* const                         at         =
        (control) ? &server->control_at : &server->data_at;
    size_t                                take       = says.length - *at;

    take = (take < _size) ? take : _size;
    take = (take < server->piece) ? take : server->piece;

    if (take > 0u)
    {
        memcpy(_buffer,
               says.data + *at,
               take);
        *at += take;
    }

    return d_net_io_result_make(take,
                                D_NET_OK);
}

/**
 * @brief A connection's write: takes all of it, each byte read.
 *
 * @param[in,out] _connection  the connection.
 * @param[in]     _data        the bytes.
 * @param[in]     _size        how many.
 * @return all of them, and D_NET_OK.
 */
static
struct dj_net_io_result
d_fuzz_ftp_write(
    struct dj_net_connection* _connection,
    const void*               _data,
    size_t                    _size
)
{
    (void)_connection;
    d_fuzz_net_read(_data,
                    _size);

    return d_net_io_result_make(_size,
                                D_NET_OK);
}

/**
 * @brief Whether a connection is open.
 *
 * @param[in] _connection  the connection.
 * @return true until it is closed; false after.
 */
static
bool
d_fuzz_ftp_is_open(
    const struct dj_net_connection* _connection
)
{
    const struct dj_tcp_connection* const connection =
        (const struct dj_tcp_connection*)_connection;

    return (connection->socket != D_TCP_SOCKET_INVALID);
}

/**
 * @brief Closes a connection.
 *
 * @param[in,out] _connection  the connection.
 */
static
void
d_fuzz_ftp_close(
    struct dj_net_connection* _connection
)
{
    ((struct dj_tcp_connection*)_connection)->socket = D_TCP_SOCKET_INVALID;

    return;
}

/*
d_tcp_connection_init
  As TCP's, with the functions above for its table.
*/
void
d_tcp_connection_init(
    struct dj_tcp_connection* _connection
)
{
    static const struct dj_net_connection_vtable vtable =
    {
        .read    = d_fuzz_ftp_read,
        .write   = d_fuzz_ftp_write,
        .is_open = d_fuzz_ftp_is_open,
        .close   = d_fuzz_ftp_close
    };

    memset(_connection,
           0,
           sizeof(*_connection));
    d_fuzz_net_expect(d_net_connection_init(&_connection->base,
                                            &vtable),
                      "a connection takes its table");
    _connection->socket = D_TCP_SOCKET_INVALID;

    return;
}

/*
d_tcp_connect
  The first is the control connection; whatever host is asked for is there.
*/
enum dj_net_error
d_tcp_connect(
    struct dj_tcp_connection*     _connection,
    const struct dj_net_endpoint* _endpoint,
    const struct dj_tcp_options*  _options
)
{
    (void)_endpoint;
    (void)_options;
    d_tcp_connection_init(_connection);
    _connection->socket = (dj_internal_server.connections == 0)
                              ? D_FUZZ_FTP_CONTROL
                              : D_FUZZ_FTP_DATA;
    ++dj_internal_server.connections;

    return D_NET_OK;
}

/*
d_tcp_connection_close
  Closing twice is allowed, as of TCP's.
*/
void
d_tcp_connection_close(
    struct dj_tcp_connection* _connection
)
{
    if (_connection)
    {
        _connection->socket = D_TCP_SOCKET_INVALID;
    }

    return;
}

/*
d_tcp_connection_remote_endpoint
  An address kept for documents, of the family the options choose.
*/
bool
d_tcp_connection_remote_endpoint(
    const struct dj_tcp_connection* _connection,
    struct dj_net_endpoint*         _out
)
{
    const char* const host =
        (dj_internal_server.ipv6) ? "2001:db8::1" : "192.0.2.1";

    (void)_connection;

    return (d_net_endpoint_set(_out,
                               d_pack_text_from_cstr(host),
                               21u,
                               D_NET_PROTOCOL_TCP) == D_NET_OK);
}

/*
d_tcp_connection_local_endpoint
  The same one: the client writes it in a PORT, and nothing connects to it.
*/
bool
d_tcp_connection_local_endpoint(
    const struct dj_tcp_connection* _connection,
    struct dj_net_endpoint*         _out
)
{
    return d_tcp_connection_remote_endpoint(_connection,
                                            _out);
}

/*
d_tcp_connection_set_timeout
  Nothing here waits.
*/
enum dj_net_error
d_tcp_connection_set_timeout(
    struct dj_tcp_connection* _connection,
    long                      _timeout_ms
)
{
    _connection->timeout_ms = _timeout_ms;

    return D_NET_OK;
}

/*
d_tcp_options_init
  No option changes anything here.
*/
void
d_tcp_options_init(
    struct dj_tcp_options* _options
)
{
    memset(_options,
           0,
           sizeof(*_options));

    return;
}

/*
d_tcp_listener_init
  As TCP's.
*/
void
d_tcp_listener_init(
    struct dj_tcp_listener* _listener
)
{
    memset(_listener,
           0,
           sizeof(*_listener));
    _listener->socket = D_TCP_SOCKET_INVALID;

    return;
}

/*
d_tcp_listen
  At the address asked for, and a port of its own.
*/
enum dj_net_error
d_tcp_listen(
    struct dj_tcp_listener*       _listener,
    const struct dj_net_endpoint* _endpoint,
    const struct dj_tcp_options*  _options
)
{
    (void)_options;
    _listener->local      = *_endpoint;
    _listener->local.port = 40000u;
    _listener->socket     = D_FUZZ_FTP_DATA;

    return D_NET_OK;
}

/*
d_tcp_listener_local_endpoint
  Where d_tcp_listen put it.
*/
bool
d_tcp_listener_local_endpoint(
    const struct dj_tcp_listener* _listener,
    struct dj_net_endpoint*       _out
)
{
    *_out = _listener->local;

    return true;
}

/*
d_tcp_accept
  The server connects at once.
*/
enum dj_net_error
d_tcp_accept(
    struct dj_tcp_listener*   _listener,
    struct dj_tcp_connection* _connection
)
{
    (void)_listener;
    d_tcp_connection_init(_connection);
    _connection->socket = D_FUZZ_FTP_DATA;

    return D_NET_OK;
}

/*
d_tcp_listener_close
  Closing twice is allowed, as of TCP's.
*/
void
d_tcp_listener_close(
    struct dj_tcp_listener* _listener
)
{
    if (_listener)
    {
        _listener->socket = D_TCP_SOCKET_INVALID;
    }

    return;
}


//==============================================================================
// 2.  THE HARNESS
//==============================================================================

/**
 * @brief Takes what is downloaded or listed.
 *
 * @param[in,out] _context  how much so far.
 * @param[in]     _data     the bytes.
 * @param[in]     _size     how many.
 * @return D_FTP_OK.
 */
static
enum dj_ftp_error
d_fuzz_ftp_sink(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    size_t* const total = _context;

    d_fuzz_net_read(_data,
                    _size);
    *total += _size;

    return D_FTP_OK;
}

/**
 * @brief Gives what is uploaded: line feeds, which ASCII's type makes two bytes
 *        of.
 *
 * @param[in,out] _context   how much is left.
 * @param[out]    _buffer    receives it.
 * @param[in]     _capacity  its size.
 * @param[out]    _out_size  receives how much there is.
 * @return D_FTP_OK.
 */
static
enum dj_ftp_error
d_fuzz_ftp_source(
    void*   _context,
    void*   _buffer,
    size_t  _capacity,
    size_t* _out_size
)
{
    size_t* const left = _context;
    const size_t  give = (*left < _capacity) ? *left : _capacity;

    memset(_buffer,
           '\n',
           give);
    *left     -= give;
    *_out_size = give;

    return D_FTP_OK;
}

/**
 * @brief A client's whole session: a folder listed, a file fetched and one
 *        sent, a command, and another folder.
 *
 * @param[in,out] _client  the client, which has its options.
 * @param[in]     _folder  the first folder, or `NULL` for where it is.
 */
static
void
d_fuzz_ftp_session(
    struct dj_ftp_client* _client,
    const char*           _folder
)
{
    enum dj_ftp_listing_format format = {0};
    size_t                     total  = 0u;
    size_t                     left   = 700u;

    if ( (d_ftp_client_connect(_client,
                               "h",
                               21u) == D_FTP_OK) &&
         (d_ftp_client_login(_client) == D_FTP_OK) )
    {
        (void)d_ftp_client_list(_client,
                                _folder,
                                d_fuzz_ftp_sink,
                                &total,
                                &format);
        (void)d_ftp_client_retrieve(_client,
                                    "/a/b",
                                    d_fuzz_ftp_sink,
                                    &total);
        (void)d_ftp_client_store(_client,
                                 "/a/b/c",
                                 d_fuzz_ftp_source,
                                 &left);
        (void)d_ftp_client_command(_client,
                                   D_FTP_COMMAND_PWD,
                                   NULL);
        (void)d_ftp_client_list(_client,
                                "/d",
                                d_fuzz_ftp_sink,
                                &total,
                                &format);
    }

    (void)d_ftp_client_quit(_client);
    d_ftp_client_close(_client);

    return;
}

/*
LLVMFuzzerTestOneInput
  The data comes first: how much of it there is is said in fours.
*/
int
LLVMFuzzerTestOneInput(
    const uint8_t* _data,
    size_t         _size
)
{
    struct dj_fuzz_net_input input   = {0};
    struct dj_ftp_options    options = {0};

    // the third byte, and something after it
    if ( (_size < 4u) ||
         (!d_fuzz_net_input_init(&input,
                                 _data,
                                 _size,
                                 SIZE_MAX)) )
    {
        return 0;
    }

    const size_t                want    = 4u * (size_t)input.bytes[0];
    const size_t                size    = input.size - 1u;
    const size_t                data    = (want < size) ? want : size;
    uint8_t* const              said    = d_fuzz_net_copy(input.bytes + 1,
                                                          data);
    uint8_t* const              replies =
        d_fuzz_net_copy(input.bytes + 1 + data,
                        size - data);
    struct dj_ftp_client* const client  = d_fuzz_net_room(sizeof(*client));

    memset(&dj_internal_server,
           0,
           sizeof(dj_internal_server));
    dj_internal_server.data    = d_fuzz_net_text(said,
                                                 data);
    dj_internal_server.control = d_fuzz_net_text(replies,
                                                 size - data);
    dj_internal_server.piece   = input.room + 1u;
    dj_internal_server.ipv6    = ((input.options & 2u) != 0u);
    d_ftp_options_init(&options);
    options.user                = "anonymous";
    options.password            = "a@b";
    options.account             = ((input.options & 1u) != 0u) ? "acct" : NULL;
    options.data_mode           =
        (enum dj_ftp_data_mode)((input.options >> 2) % 6u);
    options.ignore_pasv_address = ((input.options & 1u) != 0u);
    options.create_directories  = ((input.options & 2u) != 0u);
    d_ftp_client_init(client,
                      &options);
    d_fuzz_ftp_session(client,
                       ((input.options & 1u) != 0u) ? "/d" : NULL);
    free(client);
    free(replies);
    free(said);
    d_fuzz_net_input_free(&input);

    return 0;
}
