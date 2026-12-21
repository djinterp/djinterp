/*******************************************************************************
* djinterp [net]                                                   sftp_common.h
*
* The SSH File Transfer Protocol, version 3: vocabulary and codec.
*   Version 3 (draft-ietf-secsh-filexfer-02) is the version OpenSSH speaks and
* the one every server accepts. A packet is a uint32 length, a type byte, a
* uint32 request id - the protocol version in INIT and VERSION - and a body
* in RFC 4251 encoding, so packets are built with dj_ssh_writer and read with
* dj_ssh_reader from ssh_wire.h. This header adds what SFTP puts inside them:
* status codes, open and attribute flags, the attribute record, handles,
* directory entries, the version exchange, and the OpenSSH extensions the
* client uses.
*   Nothing here performs I/O. Parsers return views into the packet they
* read; builders append to a writer. sftp_client.h runs the protocol over an
* SSH channel.
*
*   Where D_INTERNAL_NET_HAS_INT64 is 0, with no 64-bit integer type, it
* compiles to nothing, unless D_CFG_NET_REQUIRE_BACKENDS asks for an #error
* (decision 101 of the register).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/sftp/sftp_common.h"
*     d_sftp_packet_begin(&writer, D_SFTP_FXP_OPEN, id, &mark);
*     ...  // the body, through ssh_wire.h's writer
*     d_sftp_packet_end(&writer, mark);
*   and d_sftp_packet_parse to read one, then the d_sftp_read_* calls for its
* body. Nothing here performs I/O; parsers return views into the packet.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   cfg_sftp.h's D_CFG_SFTP_PACKET_MAX, _MESSAGE_SIZE, _CHUNK_SIZE and
* _CHUNK_MAX, republished as D_SFTP_*. Where D_INTERNAL_NET_HAS_INT64 is 0, with
* no 64-bit integer type, it compiles to nothing, unless
* D_CFG_NET_REQUIRE_BACKENDS asks for an #error (decision 101 of the register).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/sftp/sftp_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.27
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Protocol limits
         1.  D_SFTP_VERSION
         2.  D_SFTP_PACKET_MAX
         3.  D_SFTP_HANDLE_MAX
    2.  Transfer sizes
         1.  D_SFTP_CHUNK_SIZE
         2.  D_SFTP_CHUNK_MAX
         3.  D_SFTP_MESSAGE_SIZE
    3.  Attribute flags
         1.  D_SFTP_ATTR_SIZE
         2.  D_SFTP_ATTR_UIDGID
         3.  D_SFTP_ATTR_PERMISSIONS
         4.  D_SFTP_ATTR_ACMODTIME
         5.  D_SFTP_ATTR_EXTENDED
2.  TYPES
    -----
    1.  Protocol vocabulary
         1.  dj_sftp_packet_type
         2.  dj_sftp_status_code
         3.  dj_sftp_open_flag
         4.  dj_sftp_extension
    2.  Errors
         1.  dj_sftp_error
    3.  Records
         1.  dj_sftp_attributes
         2.  dj_sftp_handle
         3.  dj_sftp_name
         4.  dj_sftp_limits
    4.  Packets
         1.  dj_sftp_frame
         2.  dj_sftp_packet
3.  ERRORS
    ------
    1.  Error operations
4.  ATTRIBUTES
    ----------
    1.  Encoding
    2.  File types
5.  PACKETS
    -------
    1.  Building
    2.  Framing and parsing
6.  RESPONSES
    ---------
    1.  Replies
    2.  Version and extensions
*/

#ifndef DJINTERP_C_NET_SFTP_COMMON_H
#define DJINTERP_C_NET_SFTP_COMMON_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"          // framework root
#include "../../../../c/util/sink_common.h"  // dj_pack_text, dj_pack_bytes
#include "../../config/c/sftp/cfg_sftp.h"    // D_INTERNAL_SFTP_*
#include "../ssh/ssh_wire.h"                 // dj_ssh_reader, dj_ssh_writer
#include "../net_common.h"                   // dj_net_error
#include "../../config/c/cfg_net.h"          // D_INTERNAL_NET_REQUIRE_BACKENDS
#include "./sftp_common_codes.h"             // its enums' values
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t,
                                                      // uint64_t


// 64-bit floor: this header needs a 64-bit integer type, and compiles to
// nothing where the build has none - ISO strict C++98 wherever int64_t is
// `long long`: a 32-bit target, 64-bit Windows or macOS (the owner's ruling of
// 2026.10.03 on round 3's question 1, (a)). The answer is net_common.h's, taken
// once per translation unit, so that net's gated headers agree.
#if (D_INTERNAL_NET_HAS_INT64 == 1)

// linkage: declared inside D_EXTERN_C_BEGIN / D_EXTERN_C_END so that C++
// translation units link against the C definitions in sftp_common.c.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    Protocol limits
//------------------------------------------------------------------------------
// 1.1.1
// D_SFTP_VERSION
//   constant: the protocol version spoken, 3.
#define D_SFTP_VERSION    3u

// 1.1.2
// D_SFTP_PACKET_MAX
//   constant: the longest packet accepted or built, its length field
// excluded: 256 KiB, OpenSSH's own limit, unless D_CFG_SFTP_PACKET_MAX says
// otherwise. A peer announcing more is refused before anything is allocated
// for it.
#define D_SFTP_PACKET_MAX ((uint32_t)D_INTERNAL_SFTP_PACKET_MAX)

// 1.1.3
// D_SFTP_HANDLE_MAX
//   constant: the longest handle a server may return (draft 02, section 6.2).
#define D_SFTP_HANDLE_MAX 256u

// 1.2    Transfer sizes
//------------------------------------------------------------------------------
// 1.2.1
// D_SFTP_CHUNK_SIZE
//   constant: bytes per READ or WRITE when the server states no limits:
// 32 KiB, which every server accepts, unless D_CFG_SFTP_CHUNK_SIZE says
// otherwise.
#define D_SFTP_CHUNK_SIZE   ((uint32_t)D_INTERNAL_SFTP_CHUNK_SIZE)

// 1.2.2
// D_SFTP_CHUNK_MAX
//   constant: the most one READ or WRITE moves, however high the server's
// limits@openssh.com reply goes: 64 KiB, unless D_CFG_SFTP_CHUNK_MAX says
// otherwise.
#define D_SFTP_CHUNK_MAX    ((uint32_t)D_INTERNAL_SFTP_CHUNK_MAX)

// 1.2.3
// D_SFTP_MESSAGE_SIZE
//   constant: bytes kept of a status message, its terminator included: 256,
// unless D_CFG_SFTP_MESSAGE_SIZE says otherwise.
#define D_SFTP_MESSAGE_SIZE ((uint32_t)D_INTERNAL_SFTP_MESSAGE_SIZE)

// 1.3    Attribute flags
//------------------------------------------------------------------------------
// the bits of an attribute record's flags, each naming the fields present.
// They are constants rather than an enumeration because
// D_SFTP_ATTR_EXTENDED does not fit in an int.

// 1.3.1
// D_SFTP_ATTR_SIZE
//   constant: the record carries `size`.
#define D_SFTP_ATTR_SIZE        0x00000001u

// 1.3.2
// D_SFTP_ATTR_UIDGID
//   constant: the record carries `uid` and `gid`.
#define D_SFTP_ATTR_UIDGID      0x00000002u

// 1.3.3
// D_SFTP_ATTR_PERMISSIONS
//   constant: the record carries `permissions`.
#define D_SFTP_ATTR_PERMISSIONS 0x00000004u

// 1.3.4
// D_SFTP_ATTR_ACMODTIME
//   constant: the record carries `atime` and `mtime`.
#define D_SFTP_ATTR_ACMODTIME   0x00000008u

// 1.3.5
// D_SFTP_ATTR_EXTENDED
//   constant: name/value pairs follow the other fields.
#define D_SFTP_ATTR_EXTENDED    0x80000000u


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    Protocol vocabulary
//------------------------------------------------------------------------------
// 2.1.1
// dj_sftp_packet_type
//   enum: the packet types of version 3, requests then responses.
// Values: sftp_common_codes.h, 1.
enum dj_sftp_packet_type
{
    D_SFTP_FXP_INIT           = D_SFTP_FXP_INIT_V,
    D_SFTP_FXP_VERSION        = D_SFTP_FXP_VERSION_V,
    D_SFTP_FXP_OPEN           = D_SFTP_FXP_OPEN_V,
    D_SFTP_FXP_CLOSE          = D_SFTP_FXP_CLOSE_V,
    D_SFTP_FXP_READ           = D_SFTP_FXP_READ_V,
    D_SFTP_FXP_WRITE          = D_SFTP_FXP_WRITE_V,
    D_SFTP_FXP_LSTAT          = D_SFTP_FXP_LSTAT_V,
    D_SFTP_FXP_FSTAT          = D_SFTP_FXP_FSTAT_V,
    D_SFTP_FXP_SETSTAT        = D_SFTP_FXP_SETSTAT_V,
    D_SFTP_FXP_FSETSTAT       = D_SFTP_FXP_FSETSTAT_V,
    D_SFTP_FXP_OPENDIR        = D_SFTP_FXP_OPENDIR_V,
    D_SFTP_FXP_READDIR        = D_SFTP_FXP_READDIR_V,
    D_SFTP_FXP_REMOVE         = D_SFTP_FXP_REMOVE_V,
    D_SFTP_FXP_MKDIR          = D_SFTP_FXP_MKDIR_V,
    D_SFTP_FXP_RMDIR          = D_SFTP_FXP_RMDIR_V,
    D_SFTP_FXP_REALPATH       = D_SFTP_FXP_REALPATH_V,
    D_SFTP_FXP_STAT           = D_SFTP_FXP_STAT_V,
    D_SFTP_FXP_RENAME         = D_SFTP_FXP_RENAME_V,
    D_SFTP_FXP_READLINK       = D_SFTP_FXP_READLINK_V,
    D_SFTP_FXP_SYMLINK        = D_SFTP_FXP_SYMLINK_V,
    D_SFTP_FXP_STATUS         = D_SFTP_FXP_STATUS_V,
    D_SFTP_FXP_HANDLE         = D_SFTP_FXP_HANDLE_V,
    D_SFTP_FXP_DATA           = D_SFTP_FXP_DATA_V,
    D_SFTP_FXP_NAME           = D_SFTP_FXP_NAME_V,
    D_SFTP_FXP_ATTRS          = D_SFTP_FXP_ATTRS_V,
    D_SFTP_FXP_EXTENDED       = D_SFTP_FXP_EXTENDED_V,
    D_SFTP_FXP_EXTENDED_REPLY = D_SFTP_FXP_EXTENDED_REPLY_V
};

// 2.1.2
// dj_sftp_status_code
//   enum: the status codes of version 3. Later drafts add more, which
// servers occasionally send anyway; they read as D_SFTP_ERROR_FAILURE.
// Values: sftp_common_codes.h, 2.
enum dj_sftp_status_code
{
    D_SFTP_FX_OK                = D_SFTP_FX_OK_V,
    D_SFTP_FX_EOF               = D_SFTP_FX_EOF_V,
    D_SFTP_FX_NO_SUCH_FILE      = D_SFTP_FX_NO_SUCH_FILE_V,
    D_SFTP_FX_PERMISSION_DENIED = D_SFTP_FX_PERMISSION_DENIED_V,
    D_SFTP_FX_FAILURE           = D_SFTP_FX_FAILURE_V,
    D_SFTP_FX_BAD_MESSAGE       = D_SFTP_FX_BAD_MESSAGE_V,
    D_SFTP_FX_NO_CONNECTION     = D_SFTP_FX_NO_CONNECTION_V,
    D_SFTP_FX_CONNECTION_LOST   = D_SFTP_FX_CONNECTION_LOST_V,
    D_SFTP_FX_OP_UNSUPPORTED    = D_SFTP_FX_OP_UNSUPPORTED_V
};

// 2.1.3
// dj_sftp_open_flag
//   enum: the bits of SSH_FXP_OPEN's pflags. Values: sftp_common_codes.h, 3.
enum dj_sftp_open_flag
{
    D_SFTP_OPEN_READ      = D_SFTP_OPEN_READ_V,
    D_SFTP_OPEN_WRITE     = D_SFTP_OPEN_WRITE_V,
    D_SFTP_OPEN_APPEND    = D_SFTP_OPEN_APPEND_V,
    D_SFTP_OPEN_CREATE    = D_SFTP_OPEN_CREATE_V,
    D_SFTP_OPEN_TRUNCATE  = D_SFTP_OPEN_TRUNCATE_V,
    D_SFTP_OPEN_EXCLUSIVE = D_SFTP_OPEN_EXCLUSIVE_V
};

// 2.1.4
// dj_sftp_extension
//   enum: the OpenSSH extensions a server's VERSION packet may announce, as
// bits of dj_sftp_client's `extensions`.
enum dj_sftp_extension
{
    D_SFTP_EXT_POSIX_RENAME = 0x0001,  // posix-rename@openssh.com
    D_SFTP_EXT_STATVFS      = 0x0002,  // statvfs@openssh.com
    D_SFTP_EXT_FSTATVFS     = 0x0004,  // fstatvfs@openssh.com
    D_SFTP_EXT_HARDLINK     = 0x0008,  // hardlink@openssh.com
    D_SFTP_EXT_FSYNC        = 0x0010,  // fsync@openssh.com
    D_SFTP_EXT_LSETSTAT     = 0x0020,  // lsetstat@openssh.com
    D_SFTP_EXT_LIMITS       = 0x0040,  // limits@openssh.com
    D_SFTP_EXT_EXPAND_PATH  = 0x0080   // expand-path@openssh.com
};

// 2.2    Errors
//------------------------------------------------------------------------------
// 2.2.1
// dj_sftp_error
//   enum: an operation's outcome. The server's statuses keep their protocol
// numbers, so a status maps onto an error without a table; the client's own
// failures start at 0x100.
enum dj_sftp_error
{
    D_SFTP_OK                      = 0,
    D_SFTP_ERROR_EOF               = 1,      // end of file or directory
    D_SFTP_ERROR_NO_SUCH_FILE      = 2,      // the path does not exist
    D_SFTP_ERROR_PERMISSION_DENIED = 3,      // the server refused access
    D_SFTP_ERROR_FAILURE           = 4,      // the server's catch-all
    D_SFTP_ERROR_BAD_MESSAGE       = 5,      // the server misread a request
    D_SFTP_ERROR_NO_CONNECTION     = 6,      // the server has no connection
    D_SFTP_ERROR_CONNECTION_LOST   = 7,      // the connection ended
    D_SFTP_ERROR_UNSUPPORTED       = 8,      // the server or client cannot
    D_SFTP_ERROR_INVALID_ARGUMENT  = 0x100,  // an argument is unusable
    D_SFTP_ERROR_OUT_OF_MEMORY     = 0x101,  // an allocation failed
    D_SFTP_ERROR_PROTOCOL          = 0x102,  // a malformed or stray packet
    D_SFTP_ERROR_VERSION           = 0x103,  // the server is older than 3
    D_SFTP_ERROR_TRANSPORT         = 0x104,  // the stream failed
    D_SFTP_ERROR_STATE             = 0x105,  // not open, or already open
    D_SFTP_ERROR_MESSAGE_TOO_LARGE = 0x106   // beyond a packet or buffer
};

// 2.3    Records
//------------------------------------------------------------------------------
// 2.3.1
// dj_sftp_attributes
//   struct: a file's attributes. `flags` holds the D_SFTP_ATTR_* bits naming
// the fields that carry values; the others are zero. Times are seconds since
// the Unix epoch, as version 3 sends them.
struct dj_sftp_attributes
{
    uint32_t flags;        // D_SFTP_ATTR_* present
    uint64_t size;         // bytes
    uint32_t uid;          // owner
    uint32_t gid;          // group
    uint32_t permissions;  // mode bits, file type included
    uint32_t atime;        // last access
    uint32_t mtime;        // last modification
};

// 2.3.2
// dj_sftp_handle
//   struct: an open file or directory, as the server names it: opaque bytes,
// copied out of the packet that returned them.
struct dj_sftp_handle
{
    uint32_t      length;                    // bytes used
    unsigned char bytes[D_SFTP_HANDLE_MAX];  // the handle
};

// 2.3.3
// dj_sftp_name
//   struct: one directory entry or resolved path: the name, the server's
// `ls -l` style line for display (empty from some servers), and attributes.
// Both texts are views into the packet, valid while it is.
struct dj_sftp_name
{
    struct dj_pack_text       filename;    // the name
    struct dj_pack_text       longname;    // for display only
    struct dj_sftp_attributes attributes;  // what the server sent
};

// 2.3.4
// dj_sftp_limits
//   struct: a limits@openssh.com reply; 0 means "no limit stated".
struct dj_sftp_limits
{
    uint64_t packet_length;  // longest packet
    uint64_t read_length;    // longest READ reply
    uint64_t write_length;   // longest WRITE
    uint64_t open_handles;   // most handles open at once
};

// 2.4    Packets
//------------------------------------------------------------------------------
// 2.4.1
// dj_sftp_frame
//   enum: whether bytes received hold a whole packet yet.
enum dj_sftp_frame
{
    D_SFTP_FRAME_INCOMPLETE = 0,  // more bytes are needed
    D_SFTP_FRAME_COMPLETE   = 1,  // a whole packet is present
    D_SFTP_FRAME_MALFORMED  = 2   // its length is 0 or past the limit
};

// 2.4.2
// dj_sftp_packet
//   struct: a packet parsed to its body: its type, its request id (the
// protocol version, for INIT and VERSION), and a reader positioned at the
// body, over the bytes it was parsed from.
struct dj_sftp_packet
{
    uint8_t              type;  // D_SFTP_FXP_*
    uint32_t             id;    // request id, or the version
    struct dj_ssh_reader body;  // what follows the id
};


//==============================================================================
// 3.  ERRORS
//==============================================================================

// 3.1    Error operations
//------------------------------------------------------------------------------
// d_sftp_error_string() describes an error in a short static English phrase,
// never NULL. d_sftp_error_from_status() maps a status code onto its error:
// D_SFTP_OK for OK, the same number for codes 1 to 8, and
// D_SFTP_ERROR_FAILURE for any code a later draft added.
// d_sftp_error_to_net() gives the dj_net_error an error maps to, by the
// rules net.h gives with it; an unknown value is D_NET_ERROR_UNKNOWN.
// d_sftp_error_from_net() is what a connection's failure means to SFTP: one
// closed, reset or aborted is D_SFTP_ERROR_CONNECTION_LOST, a want of memory
// is D_SFTP_ERROR_OUT_OF_MEMORY, and any other failure, an unknown value
// among them, is D_SFTP_ERROR_TRANSPORT; D_NET_OK is D_SFTP_OK.
/**
 * @brief Describes an error in a short English phrase.
 *
 * @param[in] _error  the error.
 * @return the phrase, static; never NULL.
 */
const char*
d_sftp_error_string(
    enum dj_sftp_error _error
);

/**
 * @brief Maps an SFTP status code to its error.
 *
 * @param[in] _code  the status code.
 * @return D_SFTP_OK for OK, the same number for codes 1 to 8, and
 *         D_SFTP_ERROR_FAILURE for any code a later draft added.
 */
enum dj_sftp_error
d_sftp_error_from_status(
    uint32_t _code
);

/**
 * @brief Maps an error to the dj_net_error net.h's rules give it.
 *
 * @param[in] _error  the error.
 * @return the error; D_NET_ERROR_UNKNOWN for a value outside the enum.
 */
enum dj_net_error
d_sftp_error_to_net(
    enum dj_sftp_error _error
);

/**
 * @brief Gives the error a connection's dj_net_error is here.
 *
 * @param[in] _error  the connection's error.
 * @return D_SFTP_OK for D_NET_OK, D_SFTP_ERROR_CONNECTION_LOST for a connection
 *         that ended, D_SFTP_ERROR_OUT_OF_MEMORY for memory, and
 *         D_SFTP_ERROR_TRANSPORT for the rest and a value outside the enum.
 */
enum dj_sftp_error
d_sftp_error_from_net(
    enum dj_net_error _error
);


//==============================================================================
// 4.  ATTRIBUTES
//==============================================================================

// 4.1    Encoding
//------------------------------------------------------------------------------
// d_sftp_attributes_init() empties a record: no flags, every field zero.
/**
 * @brief Empties an attribute record: no flags, every field zero.
 *
 * @param[out] _attributes  the record.
 */
void
d_sftp_attributes_init(
    struct dj_sftp_attributes* _attributes
);

/**
 * @brief Reads an attribute record, skipping any extended pairs.
 *
 * @param[in,out] _reader     the reader, at the record.
 * @param[out]    _attributes the record; its unflagged fields are zeroed.
 * @return true; or false, marking the reader failed, for a truncated record
 *         or one with flag bits version 3 does not define, whose fields could
 *         not be skipped.
 */
bool
d_sftp_read_attributes(
    struct dj_ssh_reader*      _reader,
    struct dj_sftp_attributes* _attributes
);

/**
 * @brief Appends an attribute record: the flagged fields only, never
 *        extended pairs.
 *
 * @param[in,out] _writer     the writer.
 * @param[in]     _attributes the record; NULL writes an empty one.
 * @return true; or false, marking the writer failed, for flags version 3
 *         does not define or a failed write.
 */
bool
d_sftp_write_attributes(
    struct dj_ssh_writer*            _writer,
    const struct dj_sftp_attributes* _attributes
);

// 4.2    File types
//------------------------------------------------------------------------------
// each reports whether a record's permissions name that file type; a record
// without D_SFTP_ATTR_PERMISSIONS names none.
/**
 * @brief Whether a record's permissions name a directory.
 *
 * @param[in] _record  the record.
 * @return true if they do; false otherwise, and for a record without
 *         D_SFTP_ATTR_PERMISSIONS.
 */
bool
d_sftp_attributes_is_directory(
    const struct dj_sftp_attributes* _record
);

/**
 * @brief Whether a record's permissions name a regular file.
 *
 * @param[in] _record  the record.
 * @return true if they do; false otherwise, and for a record without
 *         D_SFTP_ATTR_PERMISSIONS.
 */
bool
d_sftp_attributes_is_regular(
    const struct dj_sftp_attributes* _record
);

/**
 * @brief Whether a record's permissions name a symbolic link.
 *
 * @param[in] _record  the record.
 * @return true if they do; false otherwise, and for a record without
 *         D_SFTP_ATTR_PERMISSIONS.
 */
bool
d_sftp_attributes_is_symlink(
    const struct dj_sftp_attributes* _record
);


//==============================================================================
// 5.  PACKETS
//==============================================================================

// 5.1    Building
//------------------------------------------------------------------------------
/**
 * @brief Starts a packet: a placeholder length, the type, and the id.
 *
 * @param[in,out] _writer   the writer; the packet is appended to it.
 * @param[in]     _type     the packet type.
 * @param[in]     _id       the request id; the version for INIT.
 * @param[out]    _out_mark where the packet starts, for
 *                          d_sftp_packet_end().
 * @return true; or false, marking the writer failed.
 */
bool
d_sftp_packet_begin(
    struct dj_ssh_writer* _writer,
    uint8_t               _type,
    uint32_t              _id,
    size_t*               _out_mark
);

/**
 * @brief Finishes a packet by filling in its length.
 *
 * @param[in,out] _writer the writer holding the packet.
 * @param[in]     _mark   what d_sftp_packet_begin() returned.
 * @return true; or false, marking the writer failed, if the writer already
 *         failed, `_mark` is not a packet's start, or the packet is longer
 *         than D_SFTP_PACKET_MAX.
 */
bool
d_sftp_packet_end(
    struct dj_ssh_writer* _writer,
    size_t                _mark
);

// 5.2    Framing and parsing
//------------------------------------------------------------------------------
/**
 * @brief Reports whether received bytes begin with a whole packet.
 *
 * @param[in]  _data     the bytes, starting at a length field.
 * @param[in]  _size     how many there are.
 * @param[out] _out_size the packet's size with its length field, when
 *                       complete.
 * @return D_SFTP_FRAME_COMPLETE, D_SFTP_FRAME_INCOMPLETE, or
 *         D_SFTP_FRAME_MALFORMED for a length of 0 or beyond
 *         D_SFTP_PACKET_MAX, which is known from the first four bytes.
 */
enum dj_sftp_frame
d_sftp_packet_frame(
    const void* _data,
    size_t      _size,
    size_t*     _out_size
);

/**
 * @brief Parses a packet's type and id, leaving a reader at its body.
 *
 * @param[in]  _data the packet after its length field; borrowed by the
 *                   reader.
 * @param[in]  _size its length.
 * @param[out] _out  the packet.
 * @return D_SFTP_OK; D_SFTP_ERROR_PROTOCOL for a packet too short to hold
 *         a type and an id; or D_SFTP_ERROR_INVALID_ARGUMENT for NULL
 *         arguments.
 */
enum dj_sftp_error
d_sftp_packet_parse(
    const void*            _data,
    size_t                 _size,
    struct dj_sftp_packet* _out
);


//==============================================================================
// 6.  RESPONSES
//==============================================================================

// 6.1    Replies
//------------------------------------------------------------------------------
// each reads one reply body from a packet's reader and returns D_SFTP_OK, or
// D_SFTP_ERROR_PROTOCOL for a malformed body (or trailing bytes, where the
// reply is complete), or D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
// A status's message and language are optional, as some servers omit them;
// the message view borrows the packet. A handle longer than
// D_SFTP_HANDLE_MAX is malformed. A NAME reply is read as its count, then
// one d_sftp_read_name() per entry.
/**
 * @brief Reads a STATUS reply's body.
 *
 * @param[in,out] _reader       the packet's reader.
 * @param[out]    _out_code     the status code.
 * @param[out]    _out_message  the message, empty when the server omits it; it
 *                              borrows the packet.
 * @return D_SFTP_OK; D_SFTP_ERROR_PROTOCOL for a malformed body, or trailing
 *         bytes; or D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_read_status(
    struct dj_ssh_reader* _reader,
    uint32_t*             _out_code,
    struct dj_pack_text*  _out_message
);

/**
 * @brief Reads a HANDLE reply's body.
 *
 * @param[in,out] _reader  the packet's reader.
 * @param[out]    _out     the handle.
 * @return D_SFTP_OK; D_SFTP_ERROR_PROTOCOL for a malformed body, trailing
 *         bytes, or a handle longer than D_SFTP_HANDLE_MAX; or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_read_handle(
    struct dj_ssh_reader*  _reader,
    struct dj_sftp_handle* _out
);

/**
 * @brief Reads a DATA reply's body.
 *
 * @param[in,out] _reader  the packet's reader.
 * @param[out]    _out     the data; it borrows the packet.
 * @return D_SFTP_OK; D_SFTP_ERROR_PROTOCOL for a malformed body, or trailing
 *         bytes; or D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_read_data(
    struct dj_ssh_reader* _reader,
    struct dj_pack_bytes* _out
);

/**
 * @brief Reads one entry of a NAME reply, after its count.
 *
 * @param[in,out] _reader  the packet's reader, at the entry.
 * @param[out]    _out     the entry; its names borrow the packet.
 * @return D_SFTP_OK; D_SFTP_ERROR_PROTOCOL for a malformed body; or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_read_name(
    struct dj_ssh_reader* _reader,
    struct dj_sftp_name*  _out
);

// 6.2    Version and extensions
//------------------------------------------------------------------------------
/**
 * @brief Reads a VERSION packet's extension pairs into D_SFTP_EXT_* bits.
 *
 * Names this client does not use are skipped; the version itself is the
 * packet's id.
 *
 * @param[in,out] _reader         the VERSION packet's body.
 * @param[out]    _out_extensions the bits of the extensions announced.
 * @return D_SFTP_OK, D_SFTP_ERROR_PROTOCOL for a malformed pair, or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_read_extensions(
    struct dj_ssh_reader* _reader,
    uint32_t*             _out_extensions
);

/**
 * @brief Reads a limits@openssh.com reply's body.
 *
 * @param[in,out] _reader the EXTENDED_REPLY packet's body.
 * @param[out]    _out    the limits.
 * @return D_SFTP_OK, D_SFTP_ERROR_PROTOCOL, or
 *         D_SFTP_ERROR_INVALID_ARGUMENT for NULL arguments.
 */
enum dj_sftp_error
d_sftp_read_limits(
    struct dj_ssh_reader*  _reader,
    struct dj_sftp_limits* _out
);

D_EXTERN_C_END

#elif (D_INTERNAL_NET_REQUIRE_BACKENDS == 1)
    #error "sftp_common.h: no 64-bit integer type (D_INTERNAL_NET_HAS_INT64)"
#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_C_NET_SFTP_COMMON_H
