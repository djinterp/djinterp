/*******************************************************************************
* djinterp [net]                                              starttls_options.h
*
* How a STARTTLS session behaves.
*   The options of starttls.h's sessions, in a header of their own, so a
* protocol module that fills them need not take the session's interface: the
* role and the policy, the TLS context and the server name, the buffer, how
* leftover plaintext and bare line feeds are met, whether the session owns its
* connection, and the callback that forgets what was learned before the
* upgrade. starttls.h includes this header.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/starttls/starttls_options.h"
*     struct dj_starttls_options o =
*         d_starttls_options_default(D_STARTTLS_ROLE_CLIENT);
*     o.tls         = context;
*     o.server_name = "mail.example";
*   then hand them to d_starttls_init.
*
* OPTIONS
* -------
*   dj_starttls_options, with its enum dj_starttls_role and enum
* dj_starttls_policy and its fn_starttls_on_upgrade;
* d_starttls_options_default returns them for a role.
*
* CONFIGURATION
* -------------
*   cfg_starttls.h's D_CFG_STARTTLS_* knobs, the defaults
* d_starttls_options_default returns, which starttls.c defines.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/starttls/starttls_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Modes
         1.  dj_starttls_policy
         2.  dj_starttls_role
    2.  Options
         1.  fn_starttls_on_upgrade
         2.  dj_starttls_options
2.  OPERATIONS
    ----------
    1.  Defaults
         1.  d_starttls_options_default
*/

#ifndef DJINTERP_C_NET_STARTTLS_OPTIONS_H
#define DJINTERP_C_NET_STARTTLS_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../tls/tls.h"              // dj_tls_context


D_EXTERN_C_BEGIN

// forward declarations
struct dj_starttls_session;


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Modes
//------------------------------------------------------------------------------
// 1.1.1
// dj_starttls_policy
//   enum: what a session does when TLS cannot be had. The values equal the
// D_CFG_STARTTLS_POLICY_* sentinels, and 0 is deliberately none of them, so
// zero-initialized options are rejected rather than read as DISABLED.
enum dj_starttls_policy
{
    // never upgrade: the session stays plaintext by the caller's explicit
    // choice, and d_starttls_negotiate does nothing
    D_STARTTLS_POLICY_DISABLED      = 1,

    // upgrade when the peer offers it; continue in plaintext when it does
    // not, or refuses. Protects against passive eavesdropping only: an
    // active attacker can remove the offer
    D_STARTTLS_POLICY_OPPORTUNISTIC = 2,

    // upgrade or fail. The only policy that holds against an active attacker
    D_STARTTLS_POLICY_REQUIRED      = 3
};

// 1.1.2
// dj_starttls_role
//   enum: the side of the exchange a session plays.
enum dj_starttls_role
{
    // requests the upgrade and verifies the server
    D_STARTTLS_ROLE_CLIENT = 0,

    // grants the upgrade and presents a certificate
    D_STARTTLS_ROLE_SERVER = 1
};

// 1.2    Options
//------------------------------------------------------------------------------
// 1.2.1
// fn_starttls_on_upgrade
//   typedef: called once, after a successful upgrade and before the upgrade
// returns. Its job is to forget: every STARTTLS specification requires that
// what was learned from the peer before the handshake - its greeting, its
// capability or extension list - be discarded, because an attacker could
// have written it.
typedef void (*fn_starttls_on_upgrade)(struct dj_starttls_session* _session,
                                       void*                      _context);

// 1.2.2
// dj_starttls_options
//   struct: how a session behaves. Obtain one from d_starttls_options_default
// and change what differs; d_starttls_init reads every field once and keeps
// only `tls`, which must outlive the session.
//   `tls` is the TLS kernel context the upgrade makes its TLS session from -
// its engine, trust, identity, and version floor - for the session's own
// role. `server_name` is the name a client sends as SNI and requires the
// server's certificate to carry; it comes from the caller's configuration,
// never from the peer, and a server ignores it. `buffer_bytes` sizes the
// receive buffer, and so bounds the longest line the session accepts,
// terminator included. The session borrows its connection unless
// `owns_connection` is set: then closing the session closes the connection,
// and destroying the session destroys it.
struct dj_starttls_options
{
    enum dj_starttls_role        role;                // the side to play
    enum dj_starttls_policy      policy;              // when TLS is mandatory
    const struct dj_tls_context* tls;                 // TLS context; not owned
    const char*                  server_name;         // client: expected peer
    size_t                       buffer_bytes;        // receive buffer size
    bool                         owns_connection;     // closed with the session
    bool                         reject_leftover;     // fail, not discard
    bool                         strict_crlf;         // bare LF is an error
    fn_starttls_on_upgrade       on_upgrade;          // forget pre-TLS state
    void*                        on_upgrade_context;  // passed to on_upgrade
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Defaults
//------------------------------------------------------------------------------
// 2.1.1
// d_starttls_options_default
//   function: returns the default options for a session in a role: the
// secure ones, from cfg_starttls.h; `tls` and `server_name` must be supplied.
/**
 * @brief Returns the default options for a session in `_role`.
 *
 * @note the defaults are the secure ones: the policy is
 *       D_CFG_STARTTLS_POLICY (`REQUIRED` unless configured otherwise),
 *       plaintext left over at the upgrade fails it, and lines must end in
 *       CRLF. The connection is borrowed. `tls` and `server_name` are `NULL`
 *       and must be supplied.
 *
 * @param[in] _role  the side the session will play.
 * @return the options.
 */
struct dj_starttls_options
d_starttls_options_default(
    enum dj_starttls_role _role
);

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_STARTTLS_OPTIONS_H
