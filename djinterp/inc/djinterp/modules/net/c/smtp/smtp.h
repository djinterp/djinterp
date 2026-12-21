/*******************************************************************************
* djinterp [net]                                                          smtp.h
*
* djinterp SMTP kernel.
*   Umbrella header for the C SMTP kernel: environment detection, protocol
* vocabulary, the line reader, the client, and the server. Include the
* individual headers instead to take less.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/smtp/smtp.h"
*   for the whole SMTP kernel, or one of its headers for less.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The run-time choices are
* the client's dj_smtp_client_options and the server's dj_smtp_server_config.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The vocabulary and the client compile
* to nothing where D_INTERNAL_NET_HAS_INT64 is 0.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/smtp/smtp.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_NET_SMTP_H
#define DJINTERP_C_NET_SMTP_H 1

// djinterp
#include "../../../../c/djinterp.h"   // framework root
#include "../../env/smtp/env_smtp.h"  // D_ENV_SMTP_* detection
#include "./smtp_common.h"            // protocol vocabulary
#include "./smtp_reader.h"            // the line reader
#include "./smtp_client.h"            // client sessions
#include "./smtp_server.h"            // server sessions


#endif  // DJINTERP_C_NET_SMTP_H
