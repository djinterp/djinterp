/*******************************************************************************
* djinterp [net]                                                    net_common.h
*
* The net foundation: what every networking module shares; net.h is the
* subframework's umbrella, and includes it.
*   Library-agnostic C, with no OS or socket code of its own. Transports live
* in the modules built on it: a socket backend, a TLS layer, or a test double
* each implements the connection interface declared here, and everything
* above them is written against that interface alone. It supplies
*     - the version, and the sizes cfg_net.h fixes                          [1]
*     - the error taxonomy every backend maps its native codes onto, the
*       transport vocabulary, endpoints, and connections, as types       [2, 3]
*     - ports and endpoints: records, parsing, and formatting              [4]
*     - the calls that dispatch through a connection's operations          [5]
*     - stream algorithms over any connection                              [6]
*     - length-prefixed framing, and the codec its C and C++ forms share   [7]
*   Nothing here allocates or blocks on its own: parsers return spans into
* caller memory, writers fill caller buffers, and every byte moves through a
* connection the caller supplies.
*   URLs, as RFC 3986 defines them, are in net/net_url.h, which builds on this
* header.
*   The C++ layer, net/net.hpp, is built on this header rather than beside it:
* its errors, results, and endpoint text handling are these, and its generic
* algorithms share the framing codec. Text spans are dj_pack_text and sinks
* dj_pack_sink, from sink_common.h. Build configuration comes from cfg_net.h;
* environment detection for the backends from env/net/env_net.h.
*   Every declaration has C linkage. C99 or later, with no extensions. bool
* comes from the framework root, which includes <stdbool.h> only where C needs
* it: in C++ that header defines a _Bool macro.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/net_common.h"
*     struct dj_net_endpoint e;
*     if (d_net_endpoint_parse(d_pack_text_from_cstr("example.com:443"),
*                              D_NET_PROTOCOL_TCP, &e) == D_NET_OK)
*         ...
*     // over any transport's connection
*     d_net_write_all(connection, data, size, &written);
*     d_net_read_all(connection, sink, &total);
*   A transport embeds dj_net_connection first and fills its operations;
* everything above calls through d_net_connection_* and the stream algorithms.
*
* OPTIONS
* -------
*   None: a connection is chosen by whoever makes it, and each call takes its
* own limits; D_NET_FRAME_MAX is the framing ceiling a call passes when it has
* none of its own.
*
* CONFIGURATION
* -------------
*   cfg_net.h's: D_CFG_NET_HOST_MAX sizes an endpoint's host, D_CFG_NET_IO_CHUNK
* the stream algorithms' buffer, and D_CFG_NET_FRAME_MAX the default framing
* ceiling. D_INTERNAL_NET_HAS_INT64, which the 64-bit-floor headers read, is
* re_std's RE_STD_HAS_INT64 unless a build pre-defines it (decision 132 of the
* register).
*
*
* path:      /inc/djinterp/modules/net/c/net_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.27
*                                                            revised: 2026.12.07
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Version
         1.  D_NET_VERSION_MAJOR
         2.  D_NET_VERSION_MINOR
         3.  D_NET_VERSION_PATCH
         4.  D_NET_VERSION_STRING
    2.  Addresses
         1.  D_NET_HOST_MAX
         2.  D_NET_PORT_TEXT_MAX
         3.  D_NET_ENDPOINT_TEXT_MAX
    3.  Transfers
         1.  D_NET_IO_CHUNK
    4.  Framing
         1.  D_NET_FRAME_HEADER_SIZE
         2.  D_NET_FRAME_LENGTH_MAX
         3.  D_NET_FRAME_MAX
    5.  The 64-bit floor
         1.  D_INTERNAL_NET_HAS_INT64
2.  VOCABULARY
    ----------
    1.  Scalars
         1.  dj_net_port
    2.  Errors
         1.  dj_net_error
         2.  D_NET_LOG_CODES
    3.  Transport vocabulary
         1.  dj_net_shutdown
         2.  dj_net_protocol
    4.  Results
         1.  dj_net_io_result
    5.  Endpoints
         1.  dj_net_endpoint
3.  CONNECTIONS
    -----------
    1.  Operations
         1.  dj_net_connection_read_fn
         2.  dj_net_connection_write_fn
         3.  dj_net_connection_is_open_fn
         4.  dj_net_connection_close_fn
         5.  dj_net_connection_shutdown_fn
         6.  dj_net_connection_endpoint_fn
         7.  dj_net_connection_destroy_fn
         8.  dj_net_connection_available_fn
    2.  The connection
         1.  dj_net_connection_vtable
         2.  dj_net_connection
4.  ERRORS, RESULTS, AND ADDRESSES
    ------------------------------
    1.  Errors
    2.  Results
    3.  Ports
    4.  Endpoint records
    5.  Endpoint text
5.  CONNECTION OPERATIONS
    ---------------------
    1.  Setup
    2.  Transfers
    3.  State and lifetime
6.  STREAM ALGORITHMS
    -----------------
    1.  Exact transfers
    2.  Bulk transfers
7.  FRAMING
    -------
    1.  The frame header
    2.  Framed transfers
8.  CHARACTERS
    ----------
    1.  Classes
         1.  d_net_ascii_is_digit
         2.  d_net_ascii_is_alpha
         3.  d_net_ascii_is_alnum
         4.  d_net_ascii_is_blank
         5.  d_net_ascii_is_space
    2.  Case
         1.  d_net_ascii_lower
    3.  Hex digits
         1.  dj_net_hex_flag
         2.  d_net_hex_value
         3.  d_net_hex_is_digit
         4.  d_net_hex_digit
9.  SPANS
    -----
    1.  Comparison
    2.  Trimming
*/

#ifndef DJINTERP_C_NET_COMMON_H
#define DJINTERP_C_NET_COMMON_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"          // framework root
#include "../../../c/util/sink_common.h"  // dj_pack_text, dj_pack_sink
#include "../config/c/cfg_net.h"          // D_INTERNAL_NET_*
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint16_t, uint32_t,
                                                   // RE_STD_HAS_INT64


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================
// the version, and the sizes cfg_net.h resolves, republished as size_t
// constants. A caller sizes its own buffers with these.

// 1.1    Version
//------------------------------------------------------------------------------
// 1.1.1
// D_NET_VERSION_MAJOR
//   constant: the major version of the net subframework.
#define D_NET_VERSION_MAJOR     0

// 1.1.2
// D_NET_VERSION_MINOR
//   constant: the minor version; 0.2 adds the C foundation beneath net.hpp.
#define D_NET_VERSION_MINOR     3

// 1.1.3
// D_NET_VERSION_PATCH
//   constant: the patch version.
#define D_NET_VERSION_PATCH     0

// 1.1.4
// D_NET_VERSION_STRING
//   constant: the version as text.
#define D_NET_VERSION_STRING    "0.3.0"

// 1.2    Addresses
//------------------------------------------------------------------------------
// 1.2.1
// D_NET_HOST_MAX
//   constant: the longest host a dj_net_endpoint holds, terminator excluded
// (cfg_net.h).
#define D_NET_HOST_MAX          ((size_t)D_INTERNAL_NET_HOST_MAX)

// 1.2.2
// D_NET_PORT_TEXT_MAX
//   constant: the most digits a port takes in decimal: 65535.
#define D_NET_PORT_TEXT_MAX     ((size_t)5u)

// 1.2.3
// D_NET_ENDPOINT_TEXT_MAX
//   constant: the longest text d_net_endpoint_format writes, terminator
// excluded: a bracketed host, a colon, and a port.
#define D_NET_ENDPOINT_TEXT_MAX (D_NET_HOST_MAX + (size_t)8u)

// 1.3    Transfers
//------------------------------------------------------------------------------
// 1.3.1
// D_NET_IO_CHUNK
//   constant: the size of the stack buffer the stream algorithms move data
// through, and the most one of their reads asks for (cfg_net.h).
#define D_NET_IO_CHUNK          ((size_t)D_INTERNAL_NET_IO_CHUNK)

// 1.4    Framing
//------------------------------------------------------------------------------
// 1.4.1
// D_NET_FRAME_HEADER_SIZE
//   constant: the size of a frame header, a big-endian 32-bit length.
#define D_NET_FRAME_HEADER_SIZE ((size_t)4u)

// 1.4.2
// D_NET_FRAME_LENGTH_MAX
//   constant: the longest payload a frame header can declare, 2^32 - 1.
#define D_NET_FRAME_LENGTH_MAX  0xFFFFFFFFul

// 1.4.3
// D_NET_FRAME_MAX
//   constant: the default ceiling on a framed payload (cfg_net.h).
#define D_NET_FRAME_MAX         ((size_t)D_INTERNAL_NET_FRAME_MAX)

// 1.5    The 64-bit floor
//------------------------------------------------------------------------------
// 1.5.1
// D_INTERNAL_NET_HAS_INT64
//   macro: 1 where net's 64-bit-floor headers compile in this translation
// unit, 0 where they compile to nothing: re_std's RE_STD_HAS_INT64, which is
// fixed when dstdint.h is first included, so they agree with one another and
// with the rest of the framework (decision 132 of the register). A build may
// pre-define it.
#ifndef D_INTERNAL_NET_HAS_INT64
    #define D_INTERNAL_NET_HAS_INT64 RE_STD_HAS_INT64
#endif  // D_INTERNAL_NET_HAS_INT64


//==============================================================================
// 2.  VOCABULARY
//==============================================================================
// plain data with nothing to destroy. Every enumeration's values are pinned:
// the C++ layer defines its own enumerators as these, and backends store
// them.

// 2.1    Scalars
//------------------------------------------------------------------------------
// 2.1.1
// dj_net_port
//   typedef: a TCP or UDP port number, in host byte order.
typedef uint16_t dj_net_port;

// 2.2    Errors
//------------------------------------------------------------------------------
// 2.2.1
// dj_net_error
//   enum: the library-neutral classification of transport failures. Every
// backend maps its native codes - errno, WSAGetLastError, a TLS library's
// errors - onto it, so the layers above reason about failure portably.
// D_NET_OK is success, and D_NET_ERROR_WOULD_BLOCK serves non-blocking
// backends. Values are pinned, so a new one comes last.
//   Every net module with errors of its own maps them onto this enum with
// d_<module>_error_to_net, so code that drives several modules can reason
// about all their failures in one vocabulary. Every module maps by the same
// rules:
//     - OK is D_NET_OK, and nothing else is; a condition this enum has too
//       is its namesake.
//     - The caller's misuse - a call out of order, a buffer too small, a
//       configuration, key or file that cannot be used - is
//       INVALID_ARGUMENT.
//     - Data that breaks the protocol, sent or received, and two ends that
//       cannot agree on it, are PROTOCOL; a line or message over its limit
//       is MESSAGE_TOO_LARGE; input that stops short of a whole item, more
//       being due, is WOULD_BLOCK; text that does not parse as an address
//       - a host, a port, a path too long - is ADDRESS_INVALID.
//     - A name that does not resolve is HOST_NOT_FOUND, and a well-formed
//       address this host does not have ADDRESS_UNAVAILABLE, as d_tcp maps
//       them; a connection that cannot be made is CONNECTION_REFUSED, and
//       one the peer lost CONNECTION_RESET; a stream or connection that has
//       ended, early or by the peer's goodbye, is CLOSED.
//     - A refusal on security grounds - credentials, a certificate, a host
//       key, a policy - is ACCESS_DENIED.
//     - A facility this build or platform does not have - no socket
//       backend, so the stubs answer; an address family, local sockets
//       under Winsock - is UNSUPPORTED: no retry can help.
//     - Everything else is UNKNOWN: a negative reply, a request the peer
//       does not support, a transfer the caller ended, a failure beneath the
//       module whose cause it no longer holds.
//   The other way, a module that reads or writes through a connection takes
// what the connection reports into its own errors with
// d_<module>_error_from_net, again by the same rules in every module:
//     - D_NET_OK is the module's OK, and a condition the module has too is
//       its namesake.
//     - A stream that ended or a connection that was lost - CLOSED,
//       CONNECTION_RESET, CONNECTION_ABORTED - is the module's closed
//       connection: its CLOSED, or its own word for one.
//     - Everything else, a value outside this enum included, is the
//       module's transport failure. A module object that reads or writes
//       the connection keeps the connection's error beside it, so the cause
//       is not lost.
//   The TLS kernel is the exception: its CLOSED means the peer's
// close_notify, and how a transport's stream ended decides the rest, so
// tls.h states its own rules.
enum dj_net_error
{
    D_NET_OK                        = 0,   // success
    D_NET_ERROR_CLOSED              = 1,   // the stream ended too soon
    D_NET_ERROR_WOULD_BLOCK         = 2,   // a non-blocking call cannot proceed
    D_NET_ERROR_TIMED_OUT           = 3,   // an operation outlived its deadline
    D_NET_ERROR_INTERRUPTED         = 4,   // a signal interrupted the call
    D_NET_ERROR_CONNECTION_RESET    = 5,   // the peer reset the connection
    D_NET_ERROR_CONNECTION_REFUSED  = 6,   // nothing listens at the target
    D_NET_ERROR_CONNECTION_ABORTED  = 7,   // aborted on this side
    D_NET_ERROR_ADDRESS_IN_USE      = 8,   // the bind address is taken
    D_NET_ERROR_ADDRESS_INVALID     = 9,   // an address is malformed
    D_NET_ERROR_HOST_UNREACHABLE    = 10,  // no route to the host
    D_NET_ERROR_NETWORK_DOWN        = 11,  // the local network is down
    D_NET_ERROR_ACCESS_DENIED       = 12,  // permission was refused
    D_NET_ERROR_INVALID_ARGUMENT    = 13,  // the caller misused the call
    D_NET_ERROR_MESSAGE_TOO_LARGE   = 14,  // a message exceeds its ceiling
    D_NET_ERROR_TOO_MANY_OPEN_FILES = 15,  // a descriptor limit was reached
    D_NET_ERROR_OUT_OF_MEMORY       = 16,  // an allocation failed
    D_NET_ERROR_UNKNOWN             = 17,  // anything else
    D_NET_ERROR_PROTOCOL            = 18,  // the exchange broke the protocol
    D_NET_ERROR_UNSUPPORTED         = 19,  // this build has no backend for it
    D_NET_ERROR_ADDRESS_UNAVAILABLE = 20,  // a well-formed address this host
                                           // does not have
    D_NET_ERROR_HOST_NOT_FOUND      = 21   // a name that does not resolve
};

// 2.2.2
// D_NET_LOG_CODES
//   table: net's codes for the log, "net" (the log's decisions 75 to 77),
// numbered as dj_net_error numbers them; D_NET_OK has no row. Each row is a
// number, a name, a class, a grade, a template and the facts it names
// (log.h 2.4). Text the preprocessor holds until net_log.h declares the
// table and net_log.c defines it; this header needs no log. Grades follow
// what the failure did: refused before anything was sent or changed is
// rejected; a call that cannot proceed yet, soft; the rest, failed.
#define D_NET_LOG_CODES(X, m)                                                  \
    X(m, 1, closed, FORMAT_TRUNCATED, FAILED,                                  \
      "{?peer}{peer}: {/}the stream ended too soon", (peer))                   \
    X(m, 2, would_block, IO_WOULD_BLOCK, SOFT,                                 \
      "{?peer}{peer}: {/}the call cannot proceed without blocking", (peer))    \
    X(m, 3, timed_out, IO_TIMED_OUT, FAILED,                                   \
      "{?peer}{peer}: {/}timed out{?timeout_ms} after {timeout_ms} ms{/}",     \
      (peer, timeout_ms))                                                      \
    X(m, 4, interrupted, IO_INTERRUPTED, SOFT,                                 \
      "{?operation}{operation}: {/}a signal interrupted the call",             \
      (operation))                                                             \
    X(m, 5, connection_reset, IO_RESET, FAILED,                                \
      "{?peer}{peer}: {/}the peer reset the connection", (peer))               \
    X(m, 6, connection_refused, IO_REFUSED, FAILED,                            \
      "{?peer}{peer}: {/}nothing listens there", (peer))                       \
    X(m, 7, connection_aborted, IO_FAILED, FAILED,                             \
      "{?peer}{peer}: {/}the connection was aborted on this side", (peer))     \
    X(m, 8, address_in_use, RESOURCE_IN_USE, FAILED,                           \
      "{?address}{address}: {/}the address is taken", (address))               \
    X(m, 9, address_invalid, FORMAT_MALFORMED, REJECTED,                       \
      "{?address}{address}: {/}not an address", (address))                     \
    X(m, 10, host_unreachable, IO_UNREACHABLE, FAILED,                         \
      "{?host}{host}: {/}no route reaches the host", (host))                   \
    X(m, 11, network_down, IO_UNREACHABLE, FAILED,                             \
      "the local network is down", ())                                         \
    X(m, 12, access_denied, ACCESS_DENIED, FAILED,                             \
      "{?peer}{peer}: {/}permission was refused", (peer))                      \
    X(m, 13, invalid_argument, ARGUMENT_INVALID, REJECTED,                     \
      "{?operation}{operation}: {/}an argument cannot be right", (operation))  \
    X(m, 14, message_too_large, QUANTITY_SIZE, REJECTED,                       \
      "the message exceeds its limit{?limit} of {limit} bytes{/}", (limit))    \
    X(m, 15, too_many_open_files, RESOURCE_BUDGET, FAILED,                     \
      "no descriptor is left to open", ())                                     \
    X(m, 16, out_of_memory, RESOURCE_MEMORY, FAILED,                           \
      "out of memory", ())                                                     \
    X(m, 17, unknown, GENERIC_CALLEE, FAILED,                                  \
      "{?operation}{operation}: {/}failed"                                     \
      "{?native} (native error {native}){/}", (operation, native))             \
    X(m, 18, protocol, FORMAT_MALFORMED, FAILED,                               \
      "{?peer}{peer}: {/}the exchange broke the protocol", (peer))             \
    X(m, 19, unsupported, OPERATION_UNSUPPORTED, REJECTED,                     \
      "{?operation}{operation}: {/}this build cannot do this", (operation))    \
    X(m, 20, address_unavailable, LOOKUP_NOT_FOUND, FAILED,                    \
      "{?address}{address}: {/}not an address of this host", (address))        \
    X(m, 21, host_not_found, LOOKUP_NOT_FOUND, FAILED,                         \
      "{?host}{host}: {/}the name does not resolve", (host))

// 2.3    Transport vocabulary
//------------------------------------------------------------------------------
// 2.3.1
// dj_net_shutdown
//   enum: which direction of a duplex connection a shutdown closes.
enum dj_net_shutdown
{
    D_NET_SHUTDOWN_READ  = 0,
    D_NET_SHUTDOWN_WRITE = 1,
    D_NET_SHUTDOWN_BOTH  = 2
};

// 2.3.2
// dj_net_protocol
//   enum: the transport an endpoint or connection uses.
enum dj_net_protocol
{
    D_NET_PROTOCOL_TCP  = 0,
    D_NET_PROTOCOL_UDP  = 1,
    D_NET_PROTOCOL_UNIX = 2   // a unix-domain stream socket
};

// 2.4    Results
//------------------------------------------------------------------------------
// 2.4.1
// dj_net_io_result
//   struct: the outcome of one read or write: how many bytes moved, and any
// error. A count of 0 with D_NET_OK is a clean end of stream. A
// nonzero count may accompany an error, when bytes moved before it struck.
struct dj_net_io_result
{
    size_t            count;  // bytes transferred
    enum dj_net_error error;  // D_NET_OK on success
};

// 2.5    Endpoints
//------------------------------------------------------------------------------
// 2.5.1
// dj_net_endpoint
//   struct: a transport address that owns its text: a host, a port, and a
// protocol. `host` is a name or a numeric literal, resolved by a backend,
// never here; for D_NET_PROTOCOL_UNIX it is a filesystem path and `port` is
// 0. Build one with d_net_endpoint_set or d_net_endpoint_parse, which keep
// `host` NUL-terminated.
struct dj_net_endpoint
{
    char                 host[D_NET_HOST_MAX + 1];  // NUL-terminated
    dj_net_port          port;                      // host byte order
    enum dj_net_protocol protocol;                  // the transport
};


//==============================================================================
// 3.  CONNECTIONS
//==============================================================================
// the live, polymorphic I/O object every backend produces. A backend defines
// a struct whose first member is a struct dj_net_connection, and a table of
// operations that struct's functions fill in; a pointer to the backend's
// struct then converts to a pointer to its first member and back. Callers
// reach a connection only through section 5, which checks arguments, fills
// in the optional operations' defaults, and so gives every backend the same
// edges.
//   Required: read, write, is_open, close. Optional, and NULL for the
// default: shutdown (does nothing, and succeeds), the two endpoint queries
// (report the address unknown), destroy (the storage belongs to someone
// else), and available (reports the count unknown).

// 3.1    Operations
//------------------------------------------------------------------------------
// each operation receives the connection it belongs to, defined in 3.2.2
struct dj_net_connection;

// 3.1.1
// dj_net_connection_read_fn
//   function pointer: reads up to _size (at least 1) bytes into _buffer. A
// blocking backend waits until at least one byte arrives, the stream ends,
// or an error strikes. A count of 0 with D_NET_OK is the end of the
// stream; the count may never exceed _size.
typedef struct dj_net_io_result (*dj_net_connection_read_fn)(
                                   struct dj_net_connection* _connection,
                                   void*                    _buffer,
                                   size_t                   _size);

// 3.1.2
// dj_net_connection_write_fn
//   function pointer: writes up to _size (at least 1) bytes from _data. A
// short count is not an error; d_net_write_all insists on the whole buffer.
typedef struct dj_net_io_result (*dj_net_connection_write_fn)(
                                   struct dj_net_connection* _connection,
                                   const void*              _data,
                                   size_t                   _size);

// 3.1.3
// dj_net_connection_is_open_fn
//   function pointer: whether the connection is still usable.
typedef bool (*dj_net_connection_is_open_fn)(
                 const struct dj_net_connection* _connection);

// 3.1.4
// dj_net_connection_close_fn
//   function pointer: releases the underlying resource. Must be idempotent.
typedef void (*dj_net_connection_close_fn)(
                 struct dj_net_connection* _connection);

// 3.1.5
// dj_net_connection_shutdown_fn
//   function pointer: closes one or both directions while leaving the
// resource open - a half-close.
typedef enum dj_net_error (*dj_net_connection_shutdown_fn)(
                             struct dj_net_connection* _connection,
                             enum dj_net_shutdown      _mode);

// 3.1.6
// dj_net_connection_endpoint_fn
//   function pointer: fills _out with the remote or local address and
// returns true, or returns false when the address is unknown.
typedef bool (*dj_net_connection_endpoint_fn)(
                 const struct dj_net_connection* _connection,
                 struct dj_net_endpoint*         _out);

// 3.1.7
// dj_net_connection_destroy_fn
//   function pointer: releases the connection's own storage, after it has
// been closed. Only a backend that allocated the connection supplies one.
typedef void (*dj_net_connection_destroy_fn)(
                 struct dj_net_connection* _connection);

// 3.1.8
// dj_net_connection_available_fn
//   function pointer: stores in *_out_count how many bytes a read would
// return at once, without waiting, and returns true; returns false when the
// backend cannot tell. A count of 0 says nothing is waiting, not that the
// stream has ended.
typedef bool (*dj_net_connection_available_fn)(
                 const struct dj_net_connection* _connection,
                 size_t*                        _out_count);

// 3.2    The connection
//------------------------------------------------------------------------------
// 3.2.1
// dj_net_connection_vtable
//   struct: a backend's operations. A backend defines one, usually static
// and const, and every connection it produces points at it.
struct dj_net_connection_vtable
{
    dj_net_connection_read_fn      read;             // required
    dj_net_connection_write_fn     write;            // required
    dj_net_connection_is_open_fn   is_open;          // required
    dj_net_connection_close_fn     close;            // required
    dj_net_connection_shutdown_fn  shutdown;         // optional
    dj_net_connection_endpoint_fn  remote_endpoint;  // optional
    dj_net_connection_endpoint_fn  local_endpoint;   // optional
    dj_net_connection_destroy_fn   destroy;          // optional
    dj_net_connection_available_fn available;        // optional
};

// 3.2.2
// dj_net_connection
//   struct: the head of every connection: its table of operations. It must
// be the first member of the backend's own struct.
struct dj_net_connection
{
    const struct dj_net_connection_vtable* vtable;
};


//==============================================================================
// 4.  ERRORS, RESULTS, AND ADDRESSES
//==============================================================================
// pure functions over the vocabulary: none performs I/O. The endpoint text
// functions come in two forms. The record forms read and fill a
// dj_net_endpoint; the _parts forms work on spans, so the C++ layer parses and
// formats its std::string endpoints through the same code without copying.

// 4.1    Errors
//------------------------------------------------------------------------------
/**
 * @brief Describes an error in a short, static, English phrase.
 *
 * @param[in] _error  the error.
 * @return the phrase, such as "connection reset"; "unknown error" for a
 *         value outside the enum. Never NULL.
 */
const char*
d_net_error_string(
    enum dj_net_error _error
);

// 4.2    Results
//------------------------------------------------------------------------------
/**
 * @brief Builds a result from its two fields.
 *
 * @param[in] _count  the bytes transferred.
 * @param[in] _error  the error, or D_NET_OK.
 * @return the result.
 */
D_STATIC_INLINE
struct dj_net_io_result
d_net_io_result_make(
    size_t            _count,
    enum dj_net_error _error
)
{
    const struct dj_net_io_result result = { _count, _error };

    return result;
}

/**
 * @brief Tells whether a result carries no error; end of stream is none.
 *
 * @param[in] _result  the result.
 * @return true if `_result.error` is D_NET_OK.
 */
D_STATIC_INLINE
bool
d_net_io_result_ok(
    struct dj_net_io_result _result
)
{
    return (_result.error == D_NET_OK);
}

/**
 * @brief Tells whether a result is a clean end of stream.
 *
 * @param[in] _result  the result.
 * @return true if nothing moved and nothing failed.
 */
D_STATIC_INLINE
bool
d_net_io_result_eof(
    struct dj_net_io_result _result
)
{
    return ( (_result.count == 0u) &&
             (_result.error == D_NET_OK) );
}

// 4.3    Ports
//------------------------------------------------------------------------------
/**
 * @brief Parses a decimal port number.
 *
 * Only ASCII digits are accepted - no sign, space, or prefix - and leading
 * zeros are allowed. The value may be 0, which asks a backend for an
 * ephemeral port; d_net_endpoint_parse_parts, which needs a port to reach,
 * refuses it.
 *
 * @param[in]  _text      the digits.
 * @param[out] _out_port  receives the port; unchanged on failure.
 * @return D_NET_OK; D_NET_ERROR_ADDRESS_INVALID for an empty text, a
 *         non-digit, or a value above 65535; or
 *         D_NET_ERROR_INVALID_ARGUMENT for a NULL `_out_port`, or a NULL
 *         text with a nonzero length.
 */
enum dj_net_error
d_net_port_parse(
    struct dj_pack_text _text,
    dj_net_port*        _out_port
);

/**
 * @brief Writes a port in decimal.
 *
 * The write is all or nothing: the digits and a terminator when they fit,
 * and otherwise an empty string, when there is room for one.
 *
 * @param[in]  _port      the port.
 * @param[out] _buffer    receives the text; may be NULL to measure.
 * @param[in]  _capacity  the size of `_buffer` in bytes.
 * @return the length of the text, terminator excluded, whether or not it
 *         was written; it fit if the value is below `_capacity`.
 */
size_t
d_net_port_format(
    dj_net_port _port,
    char*       _buffer,
    size_t      _capacity
);

// 4.4    Endpoint records
//------------------------------------------------------------------------------
// d_net_endpoint_init empties an endpoint: no host, port 0, TCP; a NULL
// endpoint is ignored. d_net_endpoint_host returns a span over the stored
// host, and an empty span for NULL. d_net_endpoint_is_unix tells whether the
// protocol is D_NET_PROTOCOL_UNIX; d_net_endpoint_equal compares all three
// fields, and is true of two NULLs.
/**
 * @brief Empties an endpoint: no host, port 0, TCP.
 *
 * @param[out] _endpoint  the endpoint; NULL is ignored.
 */
void
d_net_endpoint_init(
    struct dj_net_endpoint* _endpoint
);

/**
 * @brief Gives a span over an endpoint's host.
 *
 * @param[in] _endpoint  the endpoint.
 * @return the span, inside the endpoint's storage; empty for NULL.
 */
struct dj_pack_text
d_net_endpoint_host(
    const struct dj_net_endpoint* _endpoint
);

/**
 * @brief Whether an endpoint's protocol is D_NET_PROTOCOL_UNIX.
 *
 * @param[in] _endpoint  the endpoint.
 * @return true if it is; false otherwise, and for NULL.
 */
bool
d_net_endpoint_is_unix(
    const struct dj_net_endpoint* _endpoint
);

/**
 * @brief Whether two endpoints have the same host, port and protocol.
 *
 * @param[in] _a  one endpoint.
 * @param[in] _b  the other.
 * @return true if they do, and for two NULLs; false otherwise.
 */
bool
d_net_endpoint_equal(
    const struct dj_net_endpoint* _a,
    const struct dj_net_endpoint* _b
);

/**
 * @brief Stores a host, a port, and a protocol in an endpoint.
 *
 * The host is copied and terminated. It may be empty, which a backend reads
 * as the wildcard address when binding.
 *
 * @param[out] _endpoint  the endpoint; unchanged on failure.
 * @param[in]  _host      the host: a name, a literal, or a path.
 * @param[in]  _port      the port; 0 for a unix-domain socket.
 * @param[in]  _protocol  the transport.
 * @return D_NET_OK; D_NET_ERROR_ADDRESS_INVALID for a host longer
 *         than D_NET_HOST_MAX or holding a NUL; or
 *         D_NET_ERROR_INVALID_ARGUMENT for a NULL `_endpoint`, a NULL host
 *         with a nonzero length, or an unknown protocol.
 */
enum dj_net_error
d_net_endpoint_set(
    struct dj_net_endpoint* _endpoint,
    struct dj_pack_text     _host,
    dj_net_port             _port,
    enum dj_net_protocol    _protocol
);

/**
 * @brief Stores a unix-domain socket path in an endpoint.
 *
 * @param[out] _endpoint  the endpoint; unchanged on failure.
 * @param[in]  _path      the filesystem path; not empty.
 * @return what d_net_endpoint_set returns for the path, port 0, and
 *         D_NET_PROTOCOL_UNIX, except that an empty path is
 *         D_NET_ERROR_ADDRESS_INVALID.
 */
enum dj_net_error
d_net_endpoint_set_local(
    struct dj_net_endpoint* _endpoint,
    struct dj_pack_text     _path
);

// 4.5    Endpoint text
//------------------------------------------------------------------------------
/**
 * @brief Splits "host:port" or "[host]:port" into its parts, without copying.
 *
 * A host containing a colon - an IPv6 literal - must be bracketed, and the
 * port must follow the closing bracket directly. An unbracketed host splits
 * at its only colon. Neither form may leave the host empty or give port 0.
 * Unix-domain endpoints have no text form; build them with
 * d_net_endpoint_set_local.
 *
 * @param[in]  _text      the text.
 * @param[out] _out_host  receives the host, pointing into `_text`, brackets
 *                        excluded; unchanged on failure.
 * @param[out] _out_port  receives the port; unchanged on failure.
 * @return D_NET_OK; D_NET_ERROR_ADDRESS_INVALID for text of neither
 *         form, an empty host, a NUL in the host, or a port that
 *         d_net_port_parse refuses or that is 0; or
 *         D_NET_ERROR_INVALID_ARGUMENT for a NULL output, or a NULL text
 *         with a nonzero length.
 */
enum dj_net_error
d_net_endpoint_parse_parts(
    struct dj_pack_text  _text,
    struct dj_pack_text* _out_host,
    dj_net_port*         _out_port
);

/**
 * @brief Parses "host:port" or "[host]:port" into an endpoint.
 *
 * @param[in]  _text      the text, as d_net_endpoint_parse_parts reads it.
 * @param[in]  _protocol  the protocol to record; not D_NET_PROTOCOL_UNIX.
 * @param[out] _out       the endpoint; unchanged on failure.
 * @return what d_net_endpoint_parse_parts returns, or then what
 *         d_net_endpoint_set returns; or D_NET_ERROR_INVALID_ARGUMENT for
 *         D_NET_PROTOCOL_UNIX.
 */
enum dj_net_error
d_net_endpoint_parse(
    struct dj_pack_text     _text,
    enum dj_net_protocol    _protocol,
    struct dj_net_endpoint* _out
);

/**
 * @brief Writes an endpoint's parts as text.
 *
 * A unix-domain endpoint is written as its path. Any other is written as
 * "host:port", or as "[host]:port" when the host contains a colon, so that
 * the text parses back to the same parts. The write is all or nothing, as
 * d_net_port_format's is.
 *
 * @param[in]  _host      the host; a NULL span counts as empty.
 * @param[in]  _port      the port; ignored for a unix-domain endpoint.
 * @param[in]  _protocol  the protocol.
 * @param[out] _buffer    receives the text; may be NULL to measure.
 * @param[in]  _capacity  the size of `_buffer` in bytes.
 * @return the length of the text, terminator excluded, whether or not it
 *         was written; SIZE_MAX for a host too long to measure.
 */
size_t
d_net_endpoint_format_parts(
    struct dj_pack_text  _host,
    dj_net_port          _port,
    enum dj_net_protocol _protocol,
    char*                _buffer,
    size_t               _capacity
);

/**
 * @brief Writes an endpoint as text, as d_net_endpoint_format_parts does.
 *
 * A buffer of D_NET_ENDPOINT_TEXT_MAX + 1 bytes always suffices.
 *
 * @param[in]  _endpoint  the endpoint; NULL writes an empty string.
 * @param[out] _buffer    receives the text; may be NULL to measure.
 * @param[in]  _capacity  the size of `_buffer` in bytes.
 * @return the length of the text, terminator excluded.
 */
size_t
d_net_endpoint_format(
    const struct dj_net_endpoint* _endpoint,
    char*                         _buffer,
    size_t                        _capacity
);


//==============================================================================
// 5.  CONNECTION OPERATIONS
//==============================================================================
// how callers reach a connection. Every call accepts NULL, and a connection
// whose table lacks a required operation: they fail the way a closed
// connection would, never by crashing.

// 5.1    Setup
//------------------------------------------------------------------------------
/**
 * @brief Points a connection at its table of operations.
 *
 * @param[out] _connection  the connection's head, inside the backend's
 *                          struct.
 * @param[in]  _vtable      the table; it must outlive the connection.
 * @return true if `_vtable` supplies the four required operations; false,
 *         leaving the connection's table NULL, if it does not or either
 *         argument is NULL.
 */
bool
d_net_connection_init(
    struct dj_net_connection*              _connection,
    const struct dj_net_connection_vtable* _vtable
);

/**
 * @brief Whether a connection's table supplies the four required operations.
 *
 * @note A module handed a connection checks it with this before keeping it.
 *
 * @param[in] _connection  the connection.
 * @return true if it does; false otherwise, and for NULL.
 */
bool
d_net_connection_is_complete(
    const struct dj_net_connection* _connection
);

// 5.2    Transfers
//------------------------------------------------------------------------------
/**
 * @brief Reads up to `_size` bytes from a connection.
 *
 * A request for zero bytes returns a count of 0 and D_NET_OK without
 * reaching the backend - the shape of an end of stream - so ask for at
 * least one byte whenever the end of the stream matters.
 *
 * @param[in,out] _connection  the connection.
 * @param[out]    _buffer      receives the bytes.
 * @param[in]     _size        its size in bytes.
 * @return the bytes read and any error; D_NET_ERROR_INVALID_ARGUMENT for a
 *         NULL or incomplete connection, or a NULL `_buffer` with a nonzero
 *         `_size`; D_NET_ERROR_UNKNOWN if the backend claims more bytes
 *         than it had room for.
 */
struct dj_net_io_result
d_net_connection_read(
    struct dj_net_connection* _connection,
    void*                     _buffer,
    size_t                    _size
);

/**
 * @brief Writes up to `_size` bytes to a connection.
 *
 * A short count is not an error; see d_net_write_all. Writing zero bytes
 * succeeds without reaching the backend.
 *
 * @param[in,out] _connection  the connection.
 * @param[in]     _data        the bytes.
 * @param[in]     _size        how many.
 * @return the bytes written and any error, with the failures of
 *         d_net_connection_read.
 */
struct dj_net_io_result
d_net_connection_write(
    struct dj_net_connection* _connection,
    const void*               _data,
    size_t                    _size
);

// 5.3    State and lifetime
//------------------------------------------------------------------------------
// d_net_connection_is_open is false for NULL and for an incomplete
// connection. d_net_connection_close releases the resource, and does
// nothing for NULL or an incomplete connection; it may be called again.
/**
 * @brief Whether a connection is open.
 *
 * @param[in] _connection  the connection.
 * @return true if it is; false otherwise, for NULL and for an incomplete one.
 */
bool
d_net_connection_is_open(
    const struct dj_net_connection* _connection
);

/**
 * @brief Releases the connection's resource.
 *
 * @param[in,out] _connection  the connection; NULL, or an incomplete
 *                             connection, is left alone, and a closed one may
 *                             be closed again.
 */
void
d_net_connection_close(
    struct dj_net_connection* _connection
);

/**
 * @brief Closes one or both directions of a connection.
 *
 * @param[in,out] _connection  the connection.
 * @param[in]     _mode        the direction or directions.
 * @return the backend's result, or D_NET_OK when it has no shutdown
 *         operation; D_NET_ERROR_INVALID_ARGUMENT for a NULL or incomplete
 *         connection, or an unknown mode.
 */
enum dj_net_error
d_net_connection_shutdown(
    struct dj_net_connection* _connection,
    enum dj_net_shutdown      _mode
);

/**
 * @brief Reports the address of a connection's peer.
 *
 * @param[in]  _connection  the connection.
 * @param[out] _out         receives the address; emptied, as
 *                          d_net_endpoint_init empties it, when unknown.
 * @return true if the address is known; false if it is not, or an argument
 *         is NULL.
 */
bool
d_net_connection_remote_endpoint(
    const struct dj_net_connection* _connection,
    struct dj_net_endpoint*         _out
);

/**
 * @brief Reports the local address of a connection.
 *
 * @param[in]  _connection  the connection.
 * @param[out] _out         receives the address; emptied when unknown.
 * @return true if the address is known; false otherwise.
 */
bool
d_net_connection_local_endpoint(
    const struct dj_net_connection* _connection,
    struct dj_net_endpoint*         _out
);

/**
 * @brief Reports how many bytes a read would return at once, without
 *        waiting.
 *
 * @param[in]  _connection  the connection.
 * @param[out] _out_count   receives the count; 0 when it is unknown.
 * @return true if the count is known; false if the backend cannot tell, or
 *         an argument is NULL.
 */
bool
d_net_connection_available(
    const struct dj_net_connection* _connection,
    size_t*                         _out_count
);

/**
 * @brief Closes a connection, then releases its storage.
 *
 * The storage is released only by a backend that supplies a destroy
 * operation; otherwise it belongs to whoever declared it, and this call
 * only closes.
 *
 * @param[in] _connection  the connection; may be NULL.
 * @post `_connection` must not be used again when its backend released it.
 */
void
d_net_connection_destroy(
    struct dj_net_connection* _connection
);


//==============================================================================
// 6.  STREAM ALGORITHMS
//==============================================================================
// loops over the section 5 calls, so they work on every backend. Each takes
// an optional counter reporting how far it got, in bytes, so that a caller
// whose connection is non-blocking can resume after D_NET_ERROR_WOULD_BLOCK.
// Scratch space is a stack buffer of D_NET_IO_CHUNK bytes; nothing
// allocates.

// 6.1    Exact transfers
//------------------------------------------------------------------------------
/**
 * @brief Reads exactly `_size` bytes, looping over short reads.
 *
 * @param[in,out] _connection  the connection.
 * @param[out]    _buffer      receives the bytes.
 * @param[in]     _size        how many to read.
 * @param[out]    _out_read    receives how many were read; may be NULL.
 * @return D_NET_OK once all are read; D_NET_ERROR_CLOSED if the
 *         stream ends first; otherwise the connection's error, or
 *         D_NET_ERROR_INVALID_ARGUMENT for a NULL connection, or a NULL
 *         `_buffer` with a nonzero `_size`.
 */
enum dj_net_error
d_net_read_exactly(
    struct dj_net_connection* _connection,
    void*                     _buffer,
    size_t                    _size,
    size_t*                   _out_read
);

/**
 * @brief Writes all of `_data`, looping over short writes.
 *
 * @param[in,out] _connection   the connection.
 * @param[in]     _data         the bytes.
 * @param[in]     _size         how many.
 * @param[out]    _out_written  receives how many were written; may be NULL.
 * @return D_NET_OK once all are written; D_NET_ERROR_CLOSED if the
 *         connection accepts nothing without an error; otherwise the
 *         failures of d_net_read_exactly.
 */
enum dj_net_error
d_net_write_all(
    struct dj_net_connection* _connection,
    const void*               _data,
    size_t                    _size,
    size_t*                   _out_written
);

// 6.2    Bulk transfers
//------------------------------------------------------------------------------
/**
 * @brief Reads a connection to the end of its stream, into a sink.
 *
 * @param[in,out] _connection  the connection.
 * @param[in]     _sink        receives every byte, a chunk at a time.
 * @param[out]    _out_total   receives how many bytes the sink took; may
 *                             be NULL.
 * @return D_NET_OK at a clean end of stream; the connection's error;
 *         D_NET_ERROR_MESSAGE_TOO_LARGE when the sink takes fewer bytes than
 *         it is given, being full or unable to grow; or
 *         D_NET_ERROR_INVALID_ARGUMENT for a NULL connection, or a sink
 *         without a write function.
 */
enum dj_net_error
d_net_read_all(
    struct dj_net_connection* _connection,
    struct dj_pack_sink       _sink,
    size_t*                   _out_total
);

/**
 * @brief Copies one connection's stream into another until it ends.
 *
 * Useful for proxying.
 *
 * @param[in,out] _source     the connection read from.
 * @param[in,out] _sink       the connection written to.
 * @param[out]    _out_total  receives how many bytes reached `_sink`; may
 *                            be NULL.
 * @return D_NET_OK when `_source` ends cleanly; otherwise the first
 *         error from either connection, or D_NET_ERROR_INVALID_ARGUMENT for
 *         a NULL connection.
 */
enum dj_net_error
d_net_pump(
    struct dj_net_connection* _source,
    struct dj_net_connection* _sink,
    size_t*                   _out_total
);


//==============================================================================
// 7.  FRAMING
//==============================================================================
// A frame is a 4-byte big-endian length followed by that many payload bytes:
// it turns a byte stream into discrete messages. Every frame reader refuses a
// declared length above its ceiling before reading the payload, which leaves
// the stream mid-frame: after D_NET_ERROR_MESSAGE_TOO_LARGE from a read, the
// connection should be closed. The header codec is inline and pure, and the
// C++ framing templates call it too, so the two languages cannot disagree
// about the wire.

// 7.1    The frame header
//------------------------------------------------------------------------------
/**
 * @brief Checks a payload size against a ceiling and the header's range.
 *
 * @param[in] _size  the payload size.
 * @param[in] _max   the ceiling.
 * @return D_NET_OK, or D_NET_ERROR_MESSAGE_TOO_LARGE if `_size`
 *         exceeds `_max` or D_NET_FRAME_LENGTH_MAX.
 */
D_STATIC_INLINE
enum dj_net_error
d_net_frame_check(
    size_t _size,
    size_t _max
)
{
    // the header is 32 bits wide, whatever the ceiling allows: a size above
    // 2^32 - 1 has a bit set past the 32nd, which two shifts of 16 find
    // without a 64-bit type - one shift of 32 is undefined where size_t is
    // 32 bits wide, and a 32-bit size never exceeds the header's range
    if ( (((_size >> 16) >> 16) != 0u) ||
         (_size > _max) )
    {
        return D_NET_ERROR_MESSAGE_TOO_LARGE;
    }

    return D_NET_OK;
}

/**
 * @brief Writes a frame header: `_length` as four big-endian bytes.
 *
 * @param[in]  _length  the payload length.
 * @param[out] _header  receives D_NET_FRAME_HEADER_SIZE bytes; NULL is
 *                      ignored.
 */
D_STATIC_INLINE
void
d_net_frame_header_encode(
    uint32_t       _length,
    unsigned char* _header
)
{
    // parameter validation
    if (!_header)
    {
        return;
    }

    _header[0] = (unsigned char)((_length >> 24) & 0xFFu);
    _header[1] = (unsigned char)((_length >> 16) & 0xFFu);
    _header[2] = (unsigned char)((_length >> 8) & 0xFFu);
    _header[3] = (unsigned char)(_length & 0xFFu);

    return;
}

/**
 * @brief Reads the payload length from a frame header.
 *
 * @param[in] _header  D_NET_FRAME_HEADER_SIZE bytes.
 * @return the declared length; 0 for a NULL header.
 */
D_STATIC_INLINE
uint32_t
d_net_frame_header_decode(
    const unsigned char* _header
)
{
    // parameter validation
    if (!_header)
    {
        return 0u;
    }

    return ( ((uint32_t)_header[0] << 24) |
             ((uint32_t)_header[1] << 16) |
             ((uint32_t)_header[2] << 8)  |
             ((uint32_t)_header[3]) );
}

// 7.2    Framed transfers
//------------------------------------------------------------------------------
/**
 * @brief Writes one frame: a header, then the payload.
 *
 * A frame no larger than D_NET_IO_CHUNK goes out in a single write, so its
 * header and payload never straddle a Nagle delay.
 *
 * @param[in,out] _connection  the connection.
 * @param[in]     _data        the payload; may be NULL when `_size` is 0.
 * @param[in]     _size        its length.
 * @param[in]     _max         the ceiling, usually D_NET_FRAME_MAX.
 * @return D_NET_OK; D_NET_ERROR_MESSAGE_TOO_LARGE, with nothing
 *         written, when d_net_frame_check refuses `_size`; or the failures
 *         of d_net_write_all.
 */
enum dj_net_error
d_net_write_frame(
    struct dj_net_connection* _connection,
    const void*               _data,
    size_t                    _size,
    size_t                    _max
);

/**
 * @brief Reads one frame's payload into a buffer.
 *
 * The buffer's capacity is the ceiling: a longer frame is refused before its
 * payload is read.
 *
 * @param[in,out] _connection  the connection.
 * @param[out]    _buffer      receives the payload.
 * @param[in]     _capacity    its size in bytes.
 * @param[out]    _out_length  receives the length the header declared, or
 *                             0 if no header was read; may be NULL.
 * @return D_NET_OK; D_NET_ERROR_MESSAGE_TOO_LARGE for a frame longer
 *         than `_capacity`; D_NET_ERROR_CLOSED if the stream ends within the
 *         frame; otherwise the failures of d_net_read_exactly.
 */
enum dj_net_error
d_net_read_frame(
    struct dj_net_connection* _connection,
    void*                     _buffer,
    size_t                    _capacity,
    size_t*                   _out_length
);

/**
 * @brief Reads one frame's payload into a sink, a chunk at a time.
 *
 * If the stream fails partway, the sink keeps what it was already given.
 *
 * @param[in,out] _connection  the connection.
 * @param[in]     _sink        receives the payload.
 * @param[in]     _max         the ceiling, usually D_NET_FRAME_MAX.
 * @param[out]    _out_length  receives the length the header declared, or
 *                             0 if no header was read; may be NULL.
 * @return the results of d_net_read_frame, with `_max` as the ceiling; also
 *         D_NET_ERROR_MESSAGE_TOO_LARGE when the sink takes fewer bytes than
 *         it is given, and D_NET_ERROR_INVALID_ARGUMENT for a sink without a
 *         write function.
 */
enum dj_net_error
d_net_read_frame_sink(
    struct dj_net_connection* _connection,
    struct dj_pack_sink       _sink,
    size_t                    _max,
    size_t*                   _out_length
);


//==============================================================================
// 8.  CHARACTERS
//==============================================================================
// each takes a char as the protocols' text holds it, signed or not; an octet
// past 0x7F is in no class, and folds to itself.

// 8.1    Classes
//------------------------------------------------------------------------------
// 8.1.1
// d_net_ascii_is_digit
/**
 * @brief Whether a character is a decimal digit, 0 to 9.
 *
 * @param[in] _c  the character.
 * @return true if it is; false otherwise.
 */
D_INLINE
bool
d_net_ascii_is_digit(
    char _c
)
{
    return ( (_c >= '0') &&
             (_c <= '9') );
}

// 8.1.2
// d_net_ascii_is_alpha
/**
 * @brief Whether a character is a letter, A to Z or a to z.
 *
 * @param[in] _c  the character.
 * @return true if it is; false otherwise.
 */
D_INLINE
bool
d_net_ascii_is_alpha(
    char _c
)
{
    return ( ( (_c >= 'a') &&
               (_c <= 'z') ) ||
             ( (_c >= 'A') &&
               (_c <= 'Z') ) );
}

// 8.1.3
// d_net_ascii_is_alnum
/**
 * @brief Whether a character is a letter or a digit.
 *
 * @param[in] _c  the character.
 * @return true if it is; false otherwise.
 */
D_INLINE
bool
d_net_ascii_is_alnum(
    char _c
)
{
    return ( (d_net_ascii_is_alpha(_c)) ||
             (d_net_ascii_is_digit(_c)) );
}

// 8.1.4
// d_net_ascii_is_blank
/**
 * @brief Whether a character is a space or a horizontal tab, RFC 5234's WSP.
 *
 * @param[in] _c  the character.
 * @return true if it is; false otherwise.
 */
D_INLINE
bool
d_net_ascii_is_blank(
    char _c
)
{
    return ( (_c == ' ') ||
             (_c == '\t') );
}

// 8.1.5
// d_net_ascii_is_space
/**
 * @brief Whether a character is a space, a horizontal tab, a carriage return or
 *        a line feed.
 *
 * @param[in] _c  the character.
 * @return true if it is; false otherwise, the vertical tab and the form feed
 *         included.
 */
D_INLINE
bool
d_net_ascii_is_space(
    char _c
)
{
    return ( (d_net_ascii_is_blank(_c)) ||
             (_c == '\r')               ||
             (_c == '\n') );
}

// 8.2    Case
//------------------------------------------------------------------------------
// 8.2.1
// d_net_ascii_lower
/**
 * @brief Folds a character to lower case if it is one of the 26 capitals.
 *
 * @param[in] _c  the character.
 * @return the folded character, or `_c` unchanged.
 */
D_INLINE
char
d_net_ascii_lower(
    char _c
)
{
    return ( (_c >= 'A') &&
             (_c <= 'Z') ) ? (char)(_c - 'A' + 'a')
                           : _c;
}

// 8.3    Hex digits
//------------------------------------------------------------------------------
// 8.3.1
// dj_net_hex_flag
//   enum: the case an encoder writes its letters in; decoding reads both.
enum dj_net_hex_flag
{
    D_NET_HEX_LOWER = 0x00u,  // a to f, as digests are written
    D_NET_HEX_UPPER = 0x01u   // A to F, as percent-escapes and pins are
};

// 8.3.2
// d_net_hex_value
/**
 * @brief Gives a hexadecimal digit's value, of either case.
 *
 * @param[in] _c  the character.
 * @return the value, 0 to 15, or -1 for any other character.
 */
D_INLINE
int
d_net_hex_value(
    char _c
)
{
    // the decimal digits, then each case of the letters
    if ( (_c >= '0') &&
         (_c <= '9') )
    {
        return _c - '0';
    }

    if ( (_c >= 'a') &&
         (_c <= 'f') )
    {
        return _c - 'a' + 10;
    }

    return ( (_c >= 'A') &&
             (_c <= 'F') ) ? (_c - 'A' + 10)
                           : -1;
}

// 8.3.3
// d_net_hex_is_digit
/**
 * @brief Whether a character is a hexadecimal digit, of either case.
 *
 * @param[in] _c  the character.
 * @return true if it is; false otherwise.
 */
D_INLINE
bool
d_net_hex_is_digit(
    char _c
)
{
    return (d_net_hex_value(_c) >= 0);
}

// 8.3.4
// d_net_hex_digit
/**
 * @brief Gives the digit for a value, in the case the flags ask for.
 *
 * @param[in] _value  the value, 0 to 15.
 * @param[in] _flags  the hex flags; D_NET_HEX_UPPER asks for capitals.
 * @return the digit, or '\0' for a value past 15.
 */
D_INLINE
char
d_net_hex_digit(
    unsigned int _value,
    unsigned int _flags
)
{
    // a value past one digit has none
    if (_value > 15u)
    {
        return '\0';
    }

    const char ten = ((_flags & D_NET_HEX_UPPER) != 0u) ? 'A'
                                                        : 'a';

    return (_value < 10u) ? (char)('0' + (int)_value)
                          : (char)(ten + (int)(_value - 10u));
}


//==============================================================================
// 9.  SPANS
//==============================================================================

// 9.1    Comparison
//------------------------------------------------------------------------------
// comparison, ignoring ASCII case - defined in codec_ascii.c; none fails.
//   d_net_ascii_ieq tells whether two spans are equal; d_net_ascii_ieq_cstr
// whether a span equals a NUL-terminated string, as protocol keywords are
// written; d_net_ascii_istarts whether a span begins with one. A span that
// is NULL but not empty, or a NULL string, is equal to nothing and begins
// with nothing.
/**
 * @brief Whether two spans are equal, ASCII case ignored.
 *
 * @param[in] _a  one span.
 * @param[in] _b  the other.
 * @return true if they are; false otherwise, and for a span that is NULL but
 *         not empty.
 */
D_NODISCARD
bool
d_net_ascii_ieq(
    struct dj_pack_text _a,
    struct dj_pack_text _b
);

/**
 * @brief Whether a span equals a NUL-terminated string, ASCII case ignored, as
 *        protocol keywords are written.
 *
 * @param[in] _text  the span; a NUL in it never matches.
 * @param[in] _cstr  the string.
 * @return true if they are equal; false otherwise, and for a NULL string or a
 *         span that is NULL but not empty.
 */
D_NODISCARD
bool
d_net_ascii_ieq_cstr(
    struct dj_pack_text _text,
    const char*         _cstr
);

/**
 * @brief Whether a span begins with a NUL-terminated string, ASCII case
 *        ignored.
 *
 * @param[in] _text    the span.
 * @param[in] _prefix  the string.
 * @return true if it does; false otherwise, and for a NULL string or a span
 *         that is NULL but not empty.
 */
D_NODISCARD
bool
d_net_ascii_istarts(
    struct dj_pack_text _text,
    const char*         _prefix
);

// 9.2    Trimming
//------------------------------------------------------------------------------
// trimming - defined in codec_ascii.c; the span narrows, and its characters
// are not touched.
//   d_net_ascii_trim drops blanks (d_net_ascii_is_blank) from both ends, as
// HTTP trims a field value; d_net_ascii_trim_space drops spaces
// (d_net_ascii_is_space), line breaks included, as pasted text needs. A span
// that is NULL comes back as it went; one that is nothing but such characters
// narrows to the empty span at its end.
/**
 * @brief Narrows a span past the blanks at both ends, as HTTP trims a field
 *        value.
 *
 * @param[in] _text  the span; its characters are not touched.
 * @return the narrowed span; a NULL span as it came.
 */
D_NODISCARD
struct dj_pack_text
d_net_ascii_trim(
    struct dj_pack_text _text
);

/**
 * @brief Narrows a span past the spaces and line breaks at both ends, as pasted
 *        text needs.
 *
 * @param[in] _text  the span; its characters are not touched.
 * @return the narrowed span; a NULL span as it came.
 */
D_NODISCARD
struct dj_pack_text
d_net_ascii_trim_space(
    struct dj_pack_text _text
);

D_EXTERN_C_END

#endif  // DJINTERP_C_NET_COMMON_H
