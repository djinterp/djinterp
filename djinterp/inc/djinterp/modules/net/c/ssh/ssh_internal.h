/*******************************************************************************
* djinterp [net]                                                  ssh_internal.h
*
* SSH module internals: what the module's source files share.
*   No public symbols. Only the sources under src/djinterp/modules/net/c/ssh/
* include this header, and ssh.h does not; its contents may change in
* any revision.
*
* HOW TO USE
* ----------
*   Not for callers: only the sources under src/djinterp/modules/net/c/ssh/
* include it, ssh.h does not, and its contents may change in any revision.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/ssh/ssh_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES AND CONSTANTS
    -------------------
    1.  Sizes
         1.  D_SSH_INTERNAL_*
    2.  Known hosts
         1.  dj_ssh_internal_scan
2.  FUNCTIONS
    ---------
    1.  Bytes and text
    2.  Status
    3.  Known hosts
    4.  Sessions
    5.  Engines
*/

#ifndef DJINTERP_C_NET_SSH_INTERNAL_H
#define DJINTERP_C_NET_SSH_INTERNAL_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "./ssh_common.h"            // dj_ssh_error
#include "./ssh_known_hosts.h"       // dj_ssh_host_match
#include "./ssh_session.h"           // dj_ssh_session
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES AND CONSTANTS
//==============================================================================

// 1.1    Sizes
//------------------------------------------------------------------------------
// 1.1.1
// D_SSH_INTERNAL_*
//   enum: sizes more than one source file relies on.
enum
{
    D_SSH_INTERNAL_HOST_MAX  = 272,  // "[host]:port" and its NUL
    D_SSH_INTERNAL_TYPES_MAX = 256   // key types recorded for a host
};

// 1.2    Known hosts
//------------------------------------------------------------------------------
// 1.2.1
// dj_ssh_internal_scan
//   struct: what reading known_hosts files has learned about one host and,
// once its key has arrived, about that key.
struct dj_ssh_internal_scan
{
    const char*          name;      // the host as known_hosts records it
    const unsigned char* key;       // the presented key, or NULL
    size_t               key_size;  // its length
    char*                line;      // the line buffer
    unsigned char*       blob;      // the decoded key buffer
    bool                 recorded;  // a plain line names the host
    bool                 found;     // ... with the presented key
    bool                 revoked;   // a @revoked line names the key
    char                 types[D_SSH_INTERNAL_TYPES_MAX];  // types recorded
};


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

// 2.1    Bytes and text
//------------------------------------------------------------------------------
// bytes and text - defined in ssh_common.c.
//   The loads and stores are big-endian; d_ssh_internal_name_list_valid
// reports whether `_length` bytes form an RFC 4251 name-list. ASCII case
// folding is net's (net_common.h).
/**
 * @brief Reads a big-endian uint32.
 *
 * @param[in] _bytes  the four bytes.
 * @return the value.
 */
D_NODISCARD
uint32_t
d_ssh_internal_load32(
    const unsigned char* _bytes
);

/**
 * @brief Writes a big-endian uint32.
 *
 * @param[out] _bytes  where the four bytes go.
 * @param[in]  _value  the value.
 */
void
d_ssh_internal_store32(
    unsigned char* _bytes,
    uint32_t       _value
);

/**
 * @brief Writes a big-endian uint64.
 *
 * @param[out] _bytes  where the eight bytes go.
 * @param[in]  _value  the value.
 */
void
d_ssh_internal_store64(
    unsigned char* _bytes,
    uint64_t       _value
);

/**
 * @brief Whether bytes form an RFC 4251 name-list.
 *
 * @param[in] _list    the bytes.
 * @param[in] _length  how many.
 * @return true if they are empty, or non-empty names of printable US-ASCII
 *         separated by single commas; false otherwise.
 */
D_NODISCARD
bool
d_ssh_internal_name_list_valid(
    const char* _list,
    size_t      _length
);

// 2.2    Status
//------------------------------------------------------------------------------
// status - defined in ssh_common.c.
//   Whether a status leaves a session unusable; only these move a session
// to D_SSH_STATE_FAILED.
/**
 * @brief Whether a status leaves a session unusable.
 *
 * @param[in] _status  the status.
 * @return true if it does: only these move a session to D_SSH_STATE_FAILED;
 *         false otherwise.
 */
D_NODISCARD
bool
d_ssh_internal_is_fatal(
    enum dj_ssh_error _status
);

// 2.3    Known hosts
//------------------------------------------------------------------------------
// known hosts - defined in ssh_known_hosts.c.
//   d_ssh_internal_host_valid tells whether a host can be recorded, and
// d_ssh_internal_host_string writes the lowercase name it is recorded
// under. A scan reads any number of files for one host and, when `_key` is
// set, that key: init, then file for each file, then verdict, then free,
// which is also safe after a failed init.
/**
 * @brief Whether a host can stand in a known_hosts file.
 *
 * @param[in] _host  the host.
 * @return true for 1 to 255 printable characters, not starting with '@', none
 *         of them whitespace or one of ",*?![]|#"; false otherwise.
 */
D_NODISCARD
bool
d_ssh_internal_host_valid(
    const char* _host
);

/**
 * @brief Writes the lowercase name known_hosts records a host under: the host
 *        on port 22, "[host]:port" on any other.
 *
 * @param[in]  _host      the host.
 * @param[in]  _port      the port.
 * @param[out] _name      takes the name, terminated.
 * @param[in]  _capacity  the name's room.
 * @return D_SSH_OK, or D_SSH_ERROR_MALFORMED for a host that cannot be
 *         recorded, or a name that does not fit.
 */
D_NODISCARD
enum dj_ssh_error
d_ssh_internal_host_string(
    const char*  _host,
    unsigned int _port,
    char*        _name,
    size_t       _capacity
);

/**
 * @brief Starts a scan for a host and, when it has arrived, its key.
 *
 * @param[out] _scan      the scan; free it with d_ssh_internal_scan_free, even
 *                        after a failure.
 * @param[in]  _name      the name the host is recorded under.
 * @param[in]  _key       the host's key blob, or NULL.
 * @param[in]  _key_size  the blob's size.
 * @return D_SSH_OK, or D_SSH_ERROR_OUT_OF_MEMORY.
 */
D_NODISCARD
enum dj_ssh_error
d_ssh_internal_scan_init(
    struct dj_ssh_internal_scan* _scan,
    const char*                  _name,
    const unsigned char*         _key,
    size_t                       _key_size
);

/**
 * @brief Applies every line of a known_hosts file to a scan.
 *
 * @param[in,out] _scan  the scan.
 * @param[in]     _path  the file's path.
 * @return D_SSH_OK, a missing file included; or D_SSH_ERROR_KNOWN_HOSTS for a
 *         file that cannot be read, or a line too long to hold.
 */
D_NODISCARD
enum dj_ssh_error
d_ssh_internal_scan_file(
    struct dj_ssh_internal_scan* _scan,
    const char*                  _path
);

/**
 * @brief Gives a scan's verdict on its host.
 *
 * @param[in] _scan  the scan.
 * @return D_SSH_HOST_REVOKED if a revocation named it, else D_SSH_HOST_KNOWN on
 *         a match, else D_SSH_HOST_CHANGED if another key was recorded, else
 *         D_SSH_HOST_UNKNOWN.
 */
D_NODISCARD
enum dj_ssh_host_match
d_ssh_internal_scan_verdict(
    const struct dj_ssh_internal_scan* _scan
);

/**
 * @brief Releases a scan's buffers.
 *
 * @param[in,out] _scan  the scan; safe after a failed init.
 */
void
d_ssh_internal_scan_free(
    struct dj_ssh_internal_scan* _scan
);

// 2.4    Sessions
//------------------------------------------------------------------------------
// sessions - defined in ssh_session.c.
//   d_ssh_internal_note records why the last call failed: `_detail`, or
// else the engine's description, copied. d_ssh_internal_fail ends the
// session with `_status`. d_ssh_internal_settle applies an engine result:
// a fatal one fails the session, any other failure is described.
/**
 * @brief Records why a session's last call failed.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _detail   the reason, when this module decided; NULL takes the
 *                          engine's description, copied so it outlives the
 *                          engine.
 */
void
d_ssh_internal_note(
    struct dj_ssh_session* _session,
    const char*            _detail
);

/**
 * @brief Ends the session with a status, recording why.
 *
 * @param[in,out] _session  the session; failed after.
 * @param[in]     _status   the status.
 * @param[in]     _detail   why, or NULL for the engine's description.
 * @return `_status`.
 */
enum dj_ssh_error
d_ssh_internal_fail(
    struct dj_ssh_session* _session,
    enum dj_ssh_error      _status,
    const char*            _detail
);

/**
 * @brief Applies an engine result to the session.
 *
 * @param[in,out] _session  the session: failed by a fatal result, its last
 *                          failure described by any other.
 * @param[in]     _status   the engine's result.
 * @return `_status`.
 */
enum dj_ssh_error
d_ssh_internal_settle(
    struct dj_ssh_session* _session,
    enum dj_ssh_error      _status
);

// 2.5    Engines
//------------------------------------------------------------------------------
// engines - defined in ssh_libssh2.c.
//   Acquire and release libssh2's global state; both do nothing where
// libssh2 is not compiled.
/**
 * @brief Acquires libssh2's global state.
 *
 * @return D_SSH_OK, or D_SSH_ERROR_UNSUPPORTED when libssh2 cannot start;
 *         D_SSH_OK where libssh2 is not compiled.
 */
D_NODISCARD
enum dj_ssh_error
d_ssh_internal_libssh2_startup(void);

/**
 * @brief Releases libssh2's global state, balancing one startup.
 *
 * @note It does nothing where libssh2 is not compiled.
 */
void
d_ssh_internal_libssh2_shutdown(void);

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_SSH_INTERNAL_H
