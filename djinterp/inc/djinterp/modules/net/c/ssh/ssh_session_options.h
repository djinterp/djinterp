/*******************************************************************************
* djinterp [net]                                           ssh_session_options.h
*
* How an SSH session is set up and how its host key is judged.
*   The options of ssh_session.h's sessions, in a header of their own, so a
* unit that fills them need not take the session's interface: the engine, the
* host and port, the host-key policy and the callback that decides new hosts,
* the known_hosts files, the algorithms and the deadline. ssh_session.h
* includes this header.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ssh/ssh_session_options.h"
*     struct dj_ssh_options o = d_ssh_options_default();
*     o.host = "git.example";
*   then hand them to d_ssh_init.
*
* OPTIONS
* -------
*   dj_ssh_options, judged by enum dj_ssh_host_key_policy and, under
* D_SSH_HOST_KEY_CALLBACK, a fn_ssh_host_key_decision; d_ssh_options_default
* returns them filled with the defaults.
*
* CONFIGURATION
* -------------
*   cfg_ssh.h's: the defaults d_ssh_options_default returns, which
* ssh_session.c defines.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/ssh/ssh_session_options.h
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
         1.  dj_ssh_host_key_policy
    2.  Setup
         1.  fn_ssh_host_key_decision
         2.  dj_ssh_options
2.  OPERATIONS
    ----------
    1.  Defaults
         1.  d_ssh_options_default
*/

#ifndef DJINTERP_C_NET_SSH_SESSION_OPTIONS_H
#define DJINTERP_C_NET_SSH_SESSION_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "./ssh_engine.h"            // dj_ssh_engine_vtable, dj_ssh_algorithms


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Modes
//------------------------------------------------------------------------------
// 1.1.1
// dj_ssh_host_key_policy
//   enum: how a host key is judged. Whatever the policy, a key that differs
// from every key recorded for the host, or one marked @revoked, fails the
// connection - except under INSECURE_ACCEPT_ANY, which consults nothing.
// Numbering starts at 1 so that a zero-initialized options struct is rejected
// rather than read as a policy.
enum dj_ssh_host_key_policy
{
    D_SSH_HOST_KEY_STRICT              = 1,  // only recorded keys
    D_SSH_HOST_KEY_ACCEPT_NEW          = 2,  // record unrecorded hosts
    D_SSH_HOST_KEY_CALLBACK            = 3,  // the program decides new hosts
    D_SSH_HOST_KEY_INSECURE_ACCEPT_ANY = 4   // accept anything: tests only
};

// 1.2    Setup
//------------------------------------------------------------------------------
// 1.2.1
// fn_ssh_host_key_decision
//   typedef: decides a host no known_hosts file records, under
// D_SSH_HOST_KEY_CALLBACK. It receives the host and port being verified, the
// key's type, and its fingerprint in OpenSSH's form, to be compared with one
// obtained out of band. Returns true to accept the key - setting *_remember
// to true to record it in the user's known_hosts - or false to refuse it.
typedef bool (*fn_ssh_host_key_decision)(void*        _context,
                                         const char*  _host,
                                         unsigned int _port,
                                         const char*  _key_type,
                                         const char*  _fingerprint,
                                         bool*        _remember);

// 1.2.2
// dj_ssh_options
//   struct: how to set up a session; start from d_ssh_options_default and set
// `host`. `host` is the name the caller connected to and the name keys are
// recorded under; it is never resolved. `known_hosts` NULL means the user's
// .ssh/known_hosts under $HOME (%USERPROFILE% on Windows), the file new keys
// are recorded in; `system_known_hosts` is only read, and NULL skips it.
// d_ssh_init copies every string, so none needs to outlive the call.
struct dj_ssh_options
{
    const struct dj_ssh_engine_vtable* engine;              // not owned
    const char*                        host;                // name to verify
    unsigned int                       port;                // 1 to 65535
    enum dj_ssh_host_key_policy        host_key_policy;     // trust rule
    const char*                        known_hosts;         // user file
    const char*                        system_known_hosts;  // read-only file
    bool                               hash_known_hosts;    // record hashed
    fn_ssh_host_key_decision           decide;              // CALLBACK only
    void*                              decide_context;      // passed to decide
    struct dj_ssh_algorithms           algorithms;          // NULL: defaults
    unsigned int                       timeout_ms;          // 0: no deadline
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Defaults
//------------------------------------------------------------------------------
// 2.1.1
// d_ssh_options_default
//   function: returns options holding cfg_ssh.h's defaults; `host` is NULL
// and must be set.
/**
 * @brief Returns options holding the configured defaults (cfg_ssh.h): the
 *        default engine, port 22, the configured host-key policy, recording
 *        and system-file settings, default algorithms, and deadline.
 *
 * @return the options; `host` is `NULL` and must be set.
 */
D_NODISCARD
struct dj_ssh_options
d_ssh_options_default(void);

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_SSH_SESSION_OPTIONS_H
