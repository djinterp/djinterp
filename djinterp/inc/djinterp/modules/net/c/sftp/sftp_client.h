/*******************************************************************************
* djinterp [net]                                                   sftp_client.h
*
* An SFTP client: files and directories on an SSH server.
*   The client speaks SFTP version 3 over the "sftp" subsystem of a channel on
* an authenticated dj_ssh_session, so host-key checking and authentication
* stay with the SSH module and no file request ever reaches an unverified
* server. It reads and writes that channel as net.h's connection, and runs
* just as well over any other: OpenSSH's sftp-server on a socket, or an
* in-process server, can stand in for SSH.
*   d_sftp_client_get() and d_sftp_client_put() keep D_SFTP_CLIENT_PIPELINE
* requests in flight: waiting out a round trip per request would move one
* chunk per round trip. Replies are matched to requests by id, so a server
* that answers out of order, or returns less than was asked, still yields
* the file whole and in order. Chunk sizes follow the server's
* limits@openssh.com reply where it sends one.
*   Every call blocks. A client allocates its receive buffer on opening and
* frees it on closing; the SSH session's deadline bounds each wait.
*
*   Where D_INTERNAL_NET_HAS_INT64 is 0, with no 64-bit integer type, it
* compiles to nothing, unless D_CFG_NET_REQUIRE_BACKENDS asks for an #error
* (decision 101 of the register).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/sftp/sftp_client.h"
*     struct dj_sftp_client c;
*     d_sftp_client_init(&c);
*     if (d_sftp_client_open(&c, &session) == D_SFTP_OK)
*         d_sftp_client_get(&c, "/srv/file", sink, context);
*     d_sftp_client_close(&c);
*   over an authenticated dj_ssh_session, or d_sftp_client_open_connection over
* any other net.h connection to an SFTP server. Opening allocates the receive
* buffer; closing frees it. Every call blocks.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The server's
* limits@openssh.com reply, where it sends one, sets the chunk size, and the SSH
* session's options govern the rest.
*
* CONFIGURATION
* -------------
*   cfg_sftp.h's: D_CFG_SFTP_PIPELINE requests in flight, and the packet and
* chunk sizes sftp_common.h republishes. Where D_INTERNAL_NET_HAS_INT64 is 0,
* with no 64-bit integer type, it compiles to nothing, unless
* D_CFG_NET_REQUIRE_BACKENDS asks for an #error (decision 101 of the register).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/sftp/sftp_client.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.27
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Client sizes
         1.  D_SFTP_CLIENT_PIPELINE
         2.  D_SFTP_CLIENT_BUFFER_SIZE
2.  TYPES
    -----
    1.  Callbacks
         1.  dj_sftp_sink_fn
         2.  dj_sftp_source_fn
         3.  dj_sftp_entry_fn
    2.  Clients
         1.  dj_sftp_client
3.  CLIENT
    ------
    1.  Lifetime
    2.  Paths and attributes
    3.  Directories
    4.  Open files
    5.  Whole files
*/

#ifndef DJINTERP_C_NET_SFTP_CLIENT_H
#define DJINTERP_C_NET_SFTP_CLIENT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../net_common.h"           // dj_net_connection, dj_net_error
#include "../ssh/ssh_channel.h"      // dj_ssh_channel
#include "../ssh/ssh_common.h"       // dj_ssh_error
#include "../ssh/ssh_session.h"      // dj_ssh_session
#include "../ssh/ssh_wire.h"         // dj_ssh_writer
#include "./sftp_common.h"           // dj_sftp_error, dj_sftp_attributes
#include "../../config/c/cfg_net.h"  // D_INTERNAL_NET_REQUIRE_BACKENDS
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


// 64-bit floor: this header needs a 64-bit integer type, and compiles to
// nothing where the build has none - ISO strict C++98 wherever int64_t is
// `long long`: a 32-bit target, 64-bit Windows or macOS (the owner's ruling of
// 2026.10.03 on round 3's question 1, (a)). The answer is net_common.h's, taken
// once per translation unit, so that net's gated headers agree.
#if (D_INTERNAL_NET_HAS_INT64 == 1)

// linkage: declared inside D_EXTERN_C_BEGIN / D_EXTERN_C_END so that C++
// translation units link against the C definitions in sftp_client.c.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    Client sizes
//------------------------------------------------------------------------------
// 1.1.1
// D_SFTP_CLIENT_PIPELINE
//   constant: the most READ or WRITE requests a transfer keeps in flight:
// 16, unless D_CFG_SFTP_PIPELINE says otherwise.
#define D_SFTP_CLIENT_PIPELINE    ((size_t)D_INTERNAL_SFTP_PIPELINE)

// 1.1.2
// D_SFTP_CLIENT_BUFFER_SIZE
//   constant: bytes allocated for received data: the largest packet, its
// length field, and room to read ahead.
#define D_SFTP_CLIENT_BUFFER_SIZE (D_SFTP_PACKET_MAX + 16384u)


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    Callbacks
//------------------------------------------------------------------------------
// 2.1.1
// dj_sftp_sink_fn
//   function pointer: takes the next `_size` (at least 1) bytes of a
// download. Returns D_SFTP_OK to go on, or any error to abandon the transfer,
// which then returns that error.
typedef enum dj_sftp_error (*dj_sftp_sink_fn)(void*       _context,
                                              const void* _data,
                                              size_t      _size);

// 2.1.2
// dj_sftp_source_fn
//   function pointer: supplies up to `_capacity` bytes of an upload in
// `_buffer`, storing the count in `*_out_size`; 0 ends the file. Returns
// D_SFTP_OK, or any error to abandon the transfer.
typedef enum dj_sftp_error (*dj_sftp_source_fn)(void*   _context,
                                                void*   _buffer,
                                                size_t  _capacity,
                                                size_t* _out_size);

// 2.1.3
// dj_sftp_entry_fn
//   function pointer: takes one directory entry, whose texts are valid only
// for the call. Returns D_SFTP_OK to go on, or any error to stop the
// listing, which then returns that error.
typedef enum dj_sftp_error (*dj_sftp_entry_fn)(
                             void*                      _context,
                             const struct dj_sftp_name* _entry);

// 2.2    Clients
//------------------------------------------------------------------------------
// 2.2.1
// dj_sftp_client
//   struct: one SFTP session. `extensions`, `read_size`, `write_size`, and
// the four diagnostics - `net_error` behind D_SFTP_ERROR_TRANSPORT and
// D_SFTP_ERROR_CONNECTION_LOST, `ssh_status` behind it over the client's own
// channel, and the code and message of the last status the server sent -
// may be read freely; the other fields are the client's own. A failed
// stream is d_sftp_error_from_net of `net_error`. A stream that ends before
// a reply does has ended too soon - D_NET_ERROR_CLOSED, as net.h has it,
// over D_SSH_ERROR_CLOSED on a channel - and so is CONNECTION_LOST. Do not
// copy a client once it is open: its connection may be its own channel's.
struct dj_sftp_client
{
    struct dj_net_connection* connection;    // the stream; borrowed
    struct dj_ssh_channel     channel;       // when opened on a session
    bool                      owns_channel;  // the channel is ours to close
    bool                      open;          // the version exchange is done
    uint32_t                  version;       // the version spoken, 3
    uint32_t                  extensions;    // D_SFTP_EXT_* announced
    uint32_t                  next_id;       // the next request id
    uint32_t                  read_size;     // bytes per READ
    uint32_t                  write_size;    // bytes per WRITE
    unsigned char*            buffer;        // received bytes; owned
    size_t                    buffer_start;  // first byte not parsed
    size_t                    buffer_end;    // end of the bytes received
    struct dj_ssh_writer      writer;        // builds requests
    enum dj_net_error         net_error;     // the connection's, on failure
    enum dj_ssh_error         ssh_status;    // the channel's, beneath it
    uint32_t                  status_code;   // the last status received
    char                      status_message[D_SFTP_MESSAGE_SIZE];
};


//==============================================================================
// 3.  CLIENT
//==============================================================================

// 3.1    Lifetime
//------------------------------------------------------------------------------
// d_sftp_client_init() prepares a closed client, and must come first; NULL
// is ignored. d_sftp_client_close() sends EOF on a channel the client
// opened and closes it, frees the client's memory, and leaves it closed and
// reusable, its diagnostics kept; a caller's connection it leaves open, to
// its owner. Closing twice, or a client never opened, is harmless.
/**
 * @brief Prepares a closed client; it must come first.
 *
 * @param[out] _client  the client; NULL is ignored.
 */
void
d_sftp_client_init(
    struct dj_sftp_client* _client
);

/**
 * @brief Closes the client: EOF on a channel it opened, which it closes; its
 *        memory freed.
 *
 * @note A caller's connection is left open, to its owner.
 *
 * @param[in,out] _client  the client; left closed and reusable, its diagnostics
 *                         kept. NULL is ignored, and closing twice is harmless.
 */
void
d_sftp_client_close(
    struct dj_sftp_client* _client
);

/**
 * @brief Opens a channel on a session, starts the "sftp" subsystem, and
 *        agrees on the protocol version.
 *
 * @param[in,out] _client  a closed client.
 * @param[in,out] _session an authenticated session; it must outlive the
 *                         client's use of it.
 * @post   On success the client is open over a channel it owns, through
 *         the channel's connection view. On failure it is closed, with the
 *         channel released.
 * @return D_SFTP_OK; D_SFTP_ERROR_UNSUPPORTED if the server refused the
 *         subsystem; D_SFTP_ERROR_TRANSPORT for any other channel failure,
 *         with the SSH status in `ssh_status`; a failure of
 *         d_sftp_client_open_connection(); D_SFTP_ERROR_STATE for a
 *         client already open; or D_SFTP_ERROR_INVALID_ARGUMENT for NULL
 *         arguments.
 */
enum dj_sftp_error
d_sftp_client_open(
    struct dj_sftp_client* _client,
    struct dj_ssh_session* _session
);

/**
 * @brief Agrees on the protocol version over a connection the caller
 *        provides.
 *
 * Sends INIT for version 3 and reads VERSION; a server offering less than
 * 3 is refused. Where the server announces limits@openssh.com, its limits
 * set the chunk sizes, capped at D_SFTP_CHUNK_MAX.
 *
 * @param[in,out] _client      a closed client.
 * @param[in]     _connection  the stream, with net.h's four required
 *                             operations; borrowed for as long as the
 *                             client is open.
 * @return D_SFTP_OK; D_SFTP_ERROR_VERSION; D_SFTP_ERROR_PROTOCOL for a
 *         reply that is not a well-formed VERSION; D_SFTP_ERROR_OUT_OF_MEMORY;
 *         D_SFTP_ERROR_TRANSPORT or D_SFTP_ERROR_CONNECTION_LOST for a
 *         failed stream; D_SFTP_ERROR_STATE for a client already open;
 *         or D_SFTP_ERROR_INVALID_ARGUMENT for a NULL client or an
 *         incomplete connection.
 */
enum dj_sftp_error
d_sftp_client_open_connection(
    struct dj_sftp_client*    _client,
    struct dj_net_connection* _connection
);

// 3.2    Paths and attributes
//------------------------------------------------------------------------------
// each needs an open client and returns D_SFTP_OK or the first failure: the
// server's status (D_SFTP_ERROR_NO_SUCH_FILE, _PERMISSION_DENIED, _FAILURE, and
// the rest, with `status_code` and `status_message` kept);
// D_SFTP_ERROR_PROTOCOL for a reply of the wrong kind or shape;
// D_SFTP_ERROR_TRANSPORT or _CONNECTION_LOST for a failed stream;
// D_SFTP_ERROR_MESSAGE_TOO_LARGE for a path beyond the packet limit, or a
// result beyond `_capacity`; D_SFTP_ERROR_STATE for a closed client; or
// D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments, or attributes with flags
// version 3 cannot send. Results that are paths are NUL-terminated.
//   d_sftp_client_stat() follows symbolic links and d_sftp_client_lstat()
// does not. d_sftp_client_rename() with `_replace` replaces an existing
// target atomically through posix-rename@openssh.com, and returns
// D_SFTP_ERROR_UNSUPPORTED where the server lacks it; without, version 3's
// RENAME refuses to replace. d_sftp_client_symlink() sends its paths in the
// order OpenSSH's server reads them - target, then link - which is the
// reverse of draft 02's and what every deployed server expects.
/**
 * @brief Asks for a path's canonical absolute form.
 *
 * @param[in,out] _client    the client, open.
 * @param[in]     _path      the path.
 * @param[out]    _out       the result, terminated.
 * @param[in]     _capacity  its room.
 * @return D_SFTP_OK, or the first failure: the server's status, with
 *         `status_code` and `status_message` kept; D_SFTP_ERROR_PROTOCOL for a
 *         reply of the wrong kind or shape; D_SFTP_ERROR_TRANSPORT or
 *         D_SFTP_ERROR_CONNECTION_LOST for a failed stream;
 *         D_SFTP_ERROR_MESSAGE_TOO_LARGE for a path beyond the packet limit, or
 *         a result beyond `_capacity`; D_SFTP_ERROR_STATE for a closed client;
 *         or D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_client_realpath(
    struct dj_sftp_client* _client,
    const char*            _path,
    char*                  _out,
    size_t                 _capacity
);

/**
 * @brief Reads a path's attributes, following a final symbolic link.
 *
 * @param[in,out] _client  the client, open.
 * @param[in]     _path    the path.
 * @param[out]    _out     the attributes.
 * @return D_SFTP_OK, or the first failure: the server's status, with
 *         `status_code` and `status_message` kept; D_SFTP_ERROR_PROTOCOL for a
 *         reply of the wrong kind or shape; D_SFTP_ERROR_TRANSPORT or
 *         D_SFTP_ERROR_CONNECTION_LOST for a failed stream;
 *         D_SFTP_ERROR_MESSAGE_TOO_LARGE for a path beyond the packet limit;
 *         D_SFTP_ERROR_STATE for a closed client; or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_client_stat(
    struct dj_sftp_client*     _client,
    const char*                _path,
    struct dj_sftp_attributes* _out
);

/**
 * @brief Reads a path's attributes, not following a final symbolic link.
 *
 * @param[in,out] _client  the client, open.
 * @param[in]     _path    the path.
 * @param[out]    _out     the attributes.
 * @return D_SFTP_OK, or the first failure: the server's status, with
 *         `status_code` and `status_message` kept; D_SFTP_ERROR_PROTOCOL for a
 *         reply of the wrong kind or shape; D_SFTP_ERROR_TRANSPORT or
 *         D_SFTP_ERROR_CONNECTION_LOST for a failed stream;
 *         D_SFTP_ERROR_MESSAGE_TOO_LARGE for a path beyond the packet limit;
 *         D_SFTP_ERROR_STATE for a closed client; or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_client_lstat(
    struct dj_sftp_client*     _client,
    const char*                _path,
    struct dj_sftp_attributes* _out
);

/**
 * @brief Sets a path's attributes.
 *
 * @param[in,out] _client      the client, open.
 * @param[in]     _path        the path.
 * @param[in]     _attributes  the attributes to set.
 * @return D_SFTP_OK, or the first failure: the server's status, with
 *         `status_code` and `status_message` kept; D_SFTP_ERROR_PROTOCOL for a
 *         reply of the wrong kind or shape; D_SFTP_ERROR_TRANSPORT or
 *         D_SFTP_ERROR_CONNECTION_LOST for a failed stream;
 *         D_SFTP_ERROR_MESSAGE_TOO_LARGE for a path beyond the packet limit;
 *         D_SFTP_ERROR_STATE for a closed client; or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments, or attributes with
 *         flags version 3 cannot send.
 */
enum dj_sftp_error
d_sftp_client_setstat(
    struct dj_sftp_client*           _client,
    const char*                      _path,
    const struct dj_sftp_attributes* _attributes
);

/**
 * @brief Removes a file.
 *
 * @param[in,out] _client  the client, open.
 * @param[in]     _path    the path.
 * @return D_SFTP_OK, or the first failure: the server's status, with
 *         `status_code` and `status_message` kept; D_SFTP_ERROR_PROTOCOL for a
 *         reply of the wrong kind or shape; D_SFTP_ERROR_TRANSPORT or
 *         D_SFTP_ERROR_CONNECTION_LOST for a failed stream;
 *         D_SFTP_ERROR_MESSAGE_TOO_LARGE for a path beyond the packet limit;
 *         D_SFTP_ERROR_STATE for a closed client; or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_client_remove(
    struct dj_sftp_client* _client,
    const char*            _path
);

/**
 * @brief Renames a path.
 *
 * @param[in,out] _client   the client, open.
 * @param[in]     _from     the path.
 * @param[in]     _to       its new path.
 * @param[in]     _replace  whether to replace an existing target, atomically,
 *                          through posix-rename@openssh.com.
 * @return D_SFTP_OK, or the first failure: the server's status, with
 *         `status_code` and `status_message` kept; D_SFTP_ERROR_PROTOCOL for a
 *         reply of the wrong kind or shape; D_SFTP_ERROR_TRANSPORT or
 *         D_SFTP_ERROR_CONNECTION_LOST for a failed stream;
 *         D_SFTP_ERROR_MESSAGE_TOO_LARGE for a path beyond the packet limit;
 *         D_SFTP_ERROR_STATE for a closed client; or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 *         D_SFTP_ERROR_UNSUPPORTED when `_replace` is asked of a server without
 *         the extension; without `_replace`, version 3's RENAME refuses to
 *         replace.
 */
enum dj_sftp_error
d_sftp_client_rename(
    struct dj_sftp_client* _client,
    const char*            _from,
    const char*            _to,
    bool                   _replace
);

/**
 * @brief Reads a symbolic link's target.
 *
 * @param[in,out] _client    the client, open.
 * @param[in]     _path      the path.
 * @param[out]    _out       the target, terminated.
 * @param[in]     _capacity  its room.
 * @return D_SFTP_OK, or the first failure: the server's status, with
 *         `status_code` and `status_message` kept; D_SFTP_ERROR_PROTOCOL for a
 *         reply of the wrong kind or shape; D_SFTP_ERROR_TRANSPORT or
 *         D_SFTP_ERROR_CONNECTION_LOST for a failed stream;
 *         D_SFTP_ERROR_MESSAGE_TOO_LARGE for a path beyond the packet limit, or
 *         a result beyond `_capacity`; D_SFTP_ERROR_STATE for a closed client;
 *         or D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_client_readlink(
    struct dj_sftp_client* _client,
    const char*            _path,
    char*                  _out,
    size_t                 _capacity
);

/**
 * @brief Makes a symbolic link.
 *
 * @note The paths go in the order OpenSSH's server reads them - target, then
 *       link - the reverse of draft 02's, and what every deployed server
 *       expects.
 *
 * @param[in,out] _client  the client, open.
 * @param[in]     _target  the link's target.
 * @param[in]     _link    the link's path.
 * @return D_SFTP_OK, or the first failure: the server's status, with
 *         `status_code` and `status_message` kept; D_SFTP_ERROR_PROTOCOL for a
 *         reply of the wrong kind or shape; D_SFTP_ERROR_TRANSPORT or
 *         D_SFTP_ERROR_CONNECTION_LOST for a failed stream;
 *         D_SFTP_ERROR_MESSAGE_TOO_LARGE for a path beyond the packet limit;
 *         D_SFTP_ERROR_STATE for a closed client; or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_client_symlink(
    struct dj_sftp_client* _client,
    const char*            _target,
    const char*            _link
);

// 3.3    Directories
//------------------------------------------------------------------------------
// these return as the functions of 3.2 do. d_sftp_client_mkdir() takes the
// new directory's attributes, or NULL for the server's defaults.
// d_sftp_client_list() passes each entry to `_callback`, "." and ".."
// included where the server sends them, and returns D_SFTP_OK once the
// server reports the directory's end; a callback's error stops it, and is
// returned, after the directory is closed.
/**
 * @brief Makes a directory.
 *
 * @param[in,out] _client      the client, open.
 * @param[in]     _path        the path.
 * @param[in]     _attributes  its attributes, or NULL for the server's
 *                             defaults.
 * @return D_SFTP_OK, or the first failure: the server's status, with
 *         `status_code` and `status_message` kept; D_SFTP_ERROR_PROTOCOL for a
 *         reply of the wrong kind or shape; D_SFTP_ERROR_TRANSPORT or
 *         D_SFTP_ERROR_CONNECTION_LOST for a failed stream;
 *         D_SFTP_ERROR_MESSAGE_TOO_LARGE for a path beyond the packet limit;
 *         D_SFTP_ERROR_STATE for a closed client; or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_client_mkdir(
    struct dj_sftp_client*           _client,
    const char*                      _path,
    const struct dj_sftp_attributes* _attributes
);

/**
 * @brief Removes a directory.
 *
 * @param[in,out] _client  the client, open.
 * @param[in]     _path    the path.
 * @return D_SFTP_OK, or the first failure: the server's status, with
 *         `status_code` and `status_message` kept; D_SFTP_ERROR_PROTOCOL for a
 *         reply of the wrong kind or shape; D_SFTP_ERROR_TRANSPORT or
 *         D_SFTP_ERROR_CONNECTION_LOST for a failed stream;
 *         D_SFTP_ERROR_MESSAGE_TOO_LARGE for a path beyond the packet limit;
 *         D_SFTP_ERROR_STATE for a closed client; or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_client_rmdir(
    struct dj_sftp_client* _client,
    const char*            _path
);

/**
 * @brief Lists a directory, each entry passed to the callback.
 *
 * @param[in,out] _client    the client, open.
 * @param[in]     _path      the path.
 * @param[in]     _callback  takes each entry, "." and ".." included where the
 *                           server sends them.
 * @param[in]     _context   the callback's context.
 * @return D_SFTP_OK once the server reports the directory's end; a callback's
 *         error, which stops it and is returned after the directory is closed;
 *         or a failure as for the operations on paths.
 */
enum dj_sftp_error
d_sftp_client_list(
    struct dj_sftp_client* _client,
    const char*            _path,
    dj_sftp_entry_fn       _callback,
    void*                  _context
);

// 3.4    Open files
//------------------------------------------------------------------------------
// these return as the functions of 3.2 do. d_sftp_client_open_file() takes
// D_SFTP_OPEN_* flags and, for a file it creates, attributes or NULL; the
// handle it fills must be closed with d_sftp_client_close_file(), whose
// status is where some servers report a failed write. d_sftp_client_read()
// makes one request of at most `read_size` bytes and returns
// D_SFTP_ERROR_EOF at the end of the file; it may return fewer bytes than
// asked. d_sftp_client_write() writes all of `_data`, pipelined in chunks
// of `write_size`. d_sftp_client_fsync() needs fsync@openssh.com and
// returns D_SFTP_ERROR_UNSUPPORTED without it.
/**
 * @brief Opens a file.
 *
 * @param[in,out] _client      the client, open.
 * @param[in]     _path        the path.
 * @param[in]     _flags       D_SFTP_OPEN_* flags.
 * @param[in]     _attributes  for a file it creates, its attributes, or NULL.
 * @param[out]    _out         the handle, which d_sftp_client_close_file must
 *                             close.
 * @return D_SFTP_OK, or the first failure: the server's status, with
 *         `status_code` and `status_message` kept; D_SFTP_ERROR_PROTOCOL for a
 *         reply of the wrong kind or shape; D_SFTP_ERROR_TRANSPORT or
 *         D_SFTP_ERROR_CONNECTION_LOST for a failed stream;
 *         D_SFTP_ERROR_MESSAGE_TOO_LARGE for a path beyond the packet limit;
 *         D_SFTP_ERROR_STATE for a closed client; or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_client_open_file(
    struct dj_sftp_client*           _client,
    const char*                      _path,
    uint32_t                         _flags,
    const struct dj_sftp_attributes* _attributes,
    struct dj_sftp_handle*           _out
);

/**
 * @brief Closes an open file's handle.
 *
 * @param[in,out] _client  the client, open.
 * @param[in]     _handle  the handle.
 * @return D_SFTP_OK, or the first failure: the server's status, with
 *         `status_code` and `status_message` kept; D_SFTP_ERROR_PROTOCOL for a
 *         reply of the wrong kind or shape; D_SFTP_ERROR_TRANSPORT or
 *         D_SFTP_ERROR_CONNECTION_LOST for a failed stream;
 *         D_SFTP_ERROR_MESSAGE_TOO_LARGE for a path beyond the packet limit;
 *         D_SFTP_ERROR_STATE for a closed client; or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments. The status is where
 *         some servers report a failed write.
 */
enum dj_sftp_error
d_sftp_client_close_file(
    struct dj_sftp_client*       _client,
    const struct dj_sftp_handle* _handle
);

/**
 * @brief Reads from an open file, in one request of at most `read_size` bytes.
 *
 * @param[in,out] _client    the client, open.
 * @param[in]     _handle    the handle.
 * @param[in]     _offset    where to read.
 * @param[out]    _buffer    where the bytes go.
 * @param[in]     _capacity  its room.
 * @param[out]    _out_read  how many came, which may be fewer than asked.
 * @return D_SFTP_OK; D_SFTP_ERROR_EOF at the end of the file; or a failure as
 *         for the operations on paths.
 */
enum dj_sftp_error
d_sftp_client_read(
    struct dj_sftp_client*       _client,
    const struct dj_sftp_handle* _handle,
    uint64_t                     _offset,
    void*                        _buffer,
    size_t                       _capacity,
    size_t*                      _out_read
);

/**
 * @brief Writes all of `_data` to an open file, pipelined in chunks of
 *        `write_size`.
 *
 * @param[in,out] _client  the client, open.
 * @param[in]     _handle  the handle.
 * @param[in]     _offset  where to write.
 * @param[in]     _data    the bytes.
 * @param[in]     _size    how many.
 * @return D_SFTP_OK, or the first failure: the server's status, with
 *         `status_code` and `status_message` kept; D_SFTP_ERROR_PROTOCOL for a
 *         reply of the wrong kind or shape; D_SFTP_ERROR_TRANSPORT or
 *         D_SFTP_ERROR_CONNECTION_LOST for a failed stream;
 *         D_SFTP_ERROR_MESSAGE_TOO_LARGE for a path beyond the packet limit;
 *         D_SFTP_ERROR_STATE for a closed client; or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_client_write(
    struct dj_sftp_client*       _client,
    const struct dj_sftp_handle* _handle,
    uint64_t                     _offset,
    const void*                  _data,
    size_t                       _size
);

/**
 * @brief Reads an open file's attributes.
 *
 * @param[in,out] _client  the client, open.
 * @param[in]     _handle  the handle.
 * @param[out]    _out     the attributes.
 * @return D_SFTP_OK, or the first failure: the server's status, with
 *         `status_code` and `status_message` kept; D_SFTP_ERROR_PROTOCOL for a
 *         reply of the wrong kind or shape; D_SFTP_ERROR_TRANSPORT or
 *         D_SFTP_ERROR_CONNECTION_LOST for a failed stream;
 *         D_SFTP_ERROR_MESSAGE_TOO_LARGE for a path beyond the packet limit;
 *         D_SFTP_ERROR_STATE for a closed client; or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_client_fstat(
    struct dj_sftp_client*       _client,
    const struct dj_sftp_handle* _handle,
    struct dj_sftp_attributes*   _out
);

/**
 * @brief Asks the server to flush an open file to storage, through
 *        fsync@openssh.com.
 *
 * @param[in,out] _client  the client, open.
 * @param[in]     _handle  the handle.
 * @return D_SFTP_OK, or the first failure: the server's status, with
 *         `status_code` and `status_message` kept; D_SFTP_ERROR_PROTOCOL for a
 *         reply of the wrong kind or shape; D_SFTP_ERROR_TRANSPORT or
 *         D_SFTP_ERROR_CONNECTION_LOST for a failed stream;
 *         D_SFTP_ERROR_MESSAGE_TOO_LARGE for a path beyond the packet limit;
 *         D_SFTP_ERROR_STATE for a closed client; or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 *         D_SFTP_ERROR_UNSUPPORTED without the extension.
 */
enum dj_sftp_error
d_sftp_client_fsync(
    struct dj_sftp_client*       _client,
    const struct dj_sftp_handle* _handle
);

// 3.5    Whole files
//------------------------------------------------------------------------------
/**
 * @brief Downloads a file into a sink, D_SFTP_CLIENT_PIPELINE reads at a
 *        time.
 *
 * Data reaches the sink in file order however the server orders its
 * replies, and a short read is completed with a further request. The file
 * ends at the first offset the server reports EOF for.
 *
 * @param[in,out] _client  an open client.
 * @param[in]     _path    the file.
 * @param[in]     _sink    takes the data.
 * @param[in]     _context passed to `_sink`.
 * @return D_SFTP_OK once the whole file has reached the sink and the handle
 *         has closed; the sink's error; D_SFTP_ERROR_OUT_OF_MEMORY if a reply
 *         arriving out of order could not be held; or as the functions of
 *         3.2 do.
 */
enum dj_sftp_error
d_sftp_client_get(
    struct dj_sftp_client* _client,
    const char*            _path,
    dj_sftp_sink_fn        _sink,
    void*                  _context
);

/**
 * @brief Uploads a file from a source, creating or truncating it,
 *        D_SFTP_CLIENT_PIPELINE writes at a time.
 *
 * @param[in,out] _client     an open client.
 * @param[in]     _path       the file.
 * @param[in]     _attributes for a file created, its attributes, such as
 *                            permissions; NULL for the server's defaults.
 * @param[in]     _source     supplies the data.
 * @param[in]     _context    passed to `_source`.
 * @return D_SFTP_OK once every write is acknowledged and the handle has
 *         closed; the source's error; D_SFTP_ERROR_INVALID_ARGUMENT for a
 *         source that overfilled its buffer; or as the functions of 3.2 do.
 */
enum dj_sftp_error
d_sftp_client_put(
    struct dj_sftp_client*           _client,
    const char*                      _path,
    const struct dj_sftp_attributes* _attributes,
    dj_sftp_source_fn                _source,
    void*                            _context
);

D_EXTERN_C_END

#elif (D_INTERNAL_NET_REQUIRE_BACKENDS == 1)
    #error "sftp_client.h: no 64-bit integer type (D_INTERNAL_NET_HAS_INT64)"
#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_C_NET_SFTP_CLIENT_H
