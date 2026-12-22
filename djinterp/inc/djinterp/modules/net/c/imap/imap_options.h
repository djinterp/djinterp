/*******************************************************************************
* djinterp [net]                                                  imap_options.h
*
* The connection parameters every IMAP backend accepts.
*   The option block of imap.h's connections, in a header of their own, so
* that one block configures any backend identically: the host and port, the
* security mode, the credentials and mechanisms, the D_IMAP_OPTION_* flags,
* the timeouts and the line and literal limits. Zero is the default for every
* field, and the defaults are secure. imap.h includes this header, and holds
* the operations that check and read a filled block.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/imap/imap.h"
*     struct dj_imap_options o;
*     d_imap_options_init(&o);
*     o.host = d_pack_text_from_cstr("imap.example");
*   then check the block with imap.h's d_imap_options_validate before
* connecting.
*
* OPTIONS
* -------
*   dj_imap_options and its D_IMAP_OPTION_* flags; d_imap_options_init resets
* a block to the defaults.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Where D_INTERNAL_NET_HAS_INT64 is 0,
* with no 64-bit integer type, it compiles to nothing, as imap.h does.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/imap/imap_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Option flags
         1.  D_IMAP_OPTION_NO_VERIFY_PEER
         2.  D_IMAP_OPTION_NO_VERIFY_HOST
         3.  D_IMAP_OPTION_ALLOW_CLEARTEXT_AUTH
2.  TYPES
    -----
    1.  Option block
         1.  dj_imap_options
3.  OPERATIONS
    ----------
    1.  Initialization
         1.  d_imap_options_init
*/

#ifndef DJINTERP_C_NET_IMAP_OPTIONS_H
#define DJINTERP_C_NET_IMAP_OPTIONS_H 1

// djinterp
#include "../../../../c/djinterp.h"          // framework root
#include "../../../../c/util/sink_common.h"  // dj_pack_text
#include "../net_common.h"                   // D_INTERNAL_NET_HAS_INT64
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // int32_t, uint32_t,
                                                      // uint64_t


// 64-bit floor: the block holds a 64-bit integer, so this header compiles
// to nothing where imap.h does, by net_common.h's answer.
#if (D_INTERNAL_NET_HAS_INT64 == 1)

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    Option flags
//------------------------------------------------------------------------------
// 1.1.1
// D_IMAP_OPTION_NO_VERIFY_PEER
//   constant: skip certificate-chain verification; for test servers with
// self-signed certificates only.
#define D_IMAP_OPTION_NO_VERIFY_PEER       ((uint32_t)1 << 0)

// 1.1.2
// D_IMAP_OPTION_NO_VERIFY_HOST
//   constant: skip matching the certificate against the host name.
#define D_IMAP_OPTION_NO_VERIFY_HOST       ((uint32_t)1 << 1)

// 1.1.3
// D_IMAP_OPTION_ALLOW_CLEARTEXT_AUTH
//   constant: permit the mechanisms that expose the password or token (the
// LOGIN command, PLAIN, LOGIN, XOAUTH2, OAUTHBEARER) on a connection without
// TLS.
#define D_IMAP_OPTION_ALLOW_CLEARTEXT_AUTH ((uint32_t)1 << 2)


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    Option block
//------------------------------------------------------------------------------
// 2.1.1
// dj_imap_options
//   struct: one connection's parameters. The option block borrows its text
// and owns nothing, so it must not outlive the strings it points at. The
// password serves the password mechanisms and the token the OAuth ones; the
// authzid, usually empty, asks to act as another identity.
struct dj_imap_options
{
    uint64_t            literal_limit;       // 0: D_IMAP_LITERAL_LIMIT_DEFAULT
    uint32_t            port;                // 0: the security mode's default
    int32_t             security;            // enum dj_imap_security
    uint32_t            auth_mechanisms;     // 0: D_IMAP_AUTH_DEFAULT_SET
    uint32_t            flags;               // D_IMAP_OPTION_* bits
    uint32_t            connect_timeout_ms;  // 0: the backend's default
    uint32_t            io_timeout_ms;       // 0: the backend's default
    uint32_t            line_limit;          // 0: the default line bound
    struct dj_pack_text host;                // server name or address
    struct dj_pack_text username;            // authentication identity
    struct dj_pack_text password;            // password mechanisms' secret
    struct dj_pack_text token;               // OAuth 2.0 bearer token
    struct dj_pack_text authzid;             // authorization identity
};


//==============================================================================
// 3.  OPERATIONS
//==============================================================================

// 3.1    Initialization
//------------------------------------------------------------------------------
// 3.1.1
// d_imap_options_init
//   function: resets every field of an option block to its default, which is
// zero; a NULL block is ignored.
/**
 * @brief Resets every field to its default, which is zero.
 *
 * @param[out] _options  the block to reset; `NULL` does nothing.
 */
void
d_imap_options_init(
    struct dj_imap_options* _options
);

D_EXTERN_C_END

#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_C_NET_IMAP_OPTIONS_H
