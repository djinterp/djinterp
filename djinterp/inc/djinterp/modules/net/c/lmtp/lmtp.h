/*******************************************************************************
* djinterp [net]                                                          lmtp.h
*
* djinterp LMTP (RFC 2033).
*   Umbrella header for LMTP, the Local Mail Transfer Protocol, by which a
* mail system hands messages to a local delivery agent: the client
* (lmtp_client.h) and the server (lmtp_server.h). Both are the SMTP kernel's
* (net/smtp) in its LMTP dialect, so its environment detection, vocabulary
* and errors are SMTP's. Include the individual headers instead to take
* less.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/lmtp/lmtp.h"
*   then the client, as lmtp_client.h shows, or the server, as
* lmtp_server.h does.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The run-time choices are
* the client's and the server's, each the SMTP kernel's in LMTP's dialect
* (lmtp_client.h, lmtp_server.h).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The knobs that reach it are the SMTP
* kernel's, and through it tcp.h's (cfg_tcp.h) and the TLS kernel's (cfg_tls.h).
* Where D_INTERNAL_NET_HAS_INT64 is 0, with no 64-bit integer type, it compiles
* to nothing, unless D_CFG_NET_REQUIRE_BACKENDS asks for an #error (decision 101
* of the register).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/lmtp/lmtp.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_NET_LMTP_H
#define DJINTERP_C_NET_LMTP_H 1

// djinterp
#include "../../../../c/djinterp.h"   // framework root
#include "../../env/smtp/env_smtp.h"  // D_ENV_SMTP_* detection
#include "./lmtp_client.h"            // client sessions
#include "./lmtp_server.h"            // server sessions


#endif  // DJINTERP_C_NET_LMTP_H
