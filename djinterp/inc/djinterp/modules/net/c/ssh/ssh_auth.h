/*******************************************************************************
* djinterp [net]                                                      ssh_auth.h
*
* SSH user authentication.
*   Methods are tried in OpenSSH's order, each only if the server offers
* it and the credentials allow it: publickey (the agent's keys, then a
* key file), keyboard-interactive, then password. A refusal leaves the
* session verified, so another attempt can follow.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ssh/ssh_auth.h"
*     struct dj_ssh_credentials c = d_ssh_credentials_default();
*     c.user     = "anna";
*     c.password = secret;
*     d_ssh_authenticate(&session, &c);
*   after d_ssh_connect has verified the host. A refusal leaves the session
* usable for another attempt.
*
* OPTIONS
* -------
*   Each attempt's dj_ssh_credentials: user, use_agent, private_key, public_key
* and passphrase, password, and a keyboard-interactive prompt callback with its
* context.
*
* CONFIGURATION
* -------------
*   cfg_ssh.h's D_CFG_SSH_AUTH_AGENT, which d_ssh_credentials_default turns into
* use_agent.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/ssh/ssh_auth.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Credentials
         1.  dj_ssh_credentials
2.  AUTHENTICATION
    --------------
    1.  Defaults
    2.  Authenticating
*/

#ifndef DJINTERP_C_NET_SSH_AUTH_H
#define DJINTERP_C_NET_SSH_AUTH_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "./ssh_common.h"            // dj_ssh_error
#include "./ssh_engine.h"            // fn_ssh_prompt
#include "./ssh_session.h"           // dj_ssh_session


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Credentials
//------------------------------------------------------------------------------
// 1.1.1
// dj_ssh_credentials
//   struct: what d_ssh_authenticate may offer, all borrowed for the call.
// Methods are tried in OpenSSH's order, each only if the server offers it and
// the credentials allow it: publickey (the agent's keys, then `private_key`),
// keyboard-interactive (answered by `prompt`, or else with `password` for
// prompts that hide their input), then password.
struct dj_ssh_credentials
{
    const char*   user;            // the account to log in as
    bool          use_agent;       // offer the agent's keys
    const char*   private_key;     // key file, or NULL
    const char*   public_key;      // its public half, or NULL to derive it
    const char*   passphrase;      // for private_key, or NULL
    const char*   password;        // password, or NULL
    fn_ssh_prompt prompt;          // keyboard-interactive, or NULL
    void*         prompt_context;  // passed to prompt
};


//==============================================================================
// 2.  AUTHENTICATION
//==============================================================================

// 2.1    Defaults
//------------------------------------------------------------------------------
/**
 * @brief Returns credentials that offer only the agent's keys, where
 *        D_CFG_SSH_AUTH_AGENT is on and an agent can be reached.
 *
 * @return the credentials; `user` is `NULL` and must be set.
 */
D_NODISCARD
struct dj_ssh_credentials
d_ssh_credentials_default(void);

// 2.2    Authenticating
//------------------------------------------------------------------------------
/**
 * @brief Authenticates the user with whatever the credentials and the
 *        server's offered methods have in common.
 *
 * @note a failed attempt that is not fatal leaves the session
 *       D_SSH_STATE_VERIFIED, so other credentials can be tried - within the
 *       server's limit on attempts, past which it disconnects.
 *
 * @param[in,out] _session      a D_SSH_STATE_VERIFIED session.
 * @param[in]     _credentials  the credentials; `user` is required.
 * @return `D_SSH_OK`, leaving the session D_SSH_STATE_AUTHENTICATED;
 *         `D_SSH_ERROR_AUTH` if the server refused what was offered;
 *         `D_SSH_ERROR_KEY` if the only failure was a key file that could not
 *         be loaded; `D_SSH_ERROR_NO_AUTH_METHOD` if nothing could be offered;
 *         a FATAL status; or `D_SSH_ERROR_STATE` or
 *         `D_SSH_ERROR_INVALID_ARGUMENT`.
 */
D_NODISCARD
enum dj_ssh_error
d_ssh_authenticate(
    struct dj_ssh_session*           _session,
    const struct dj_ssh_credentials* _credentials
);

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_SSH_AUTH_H
