/*******************************************************************************
* djinterp [net]                                                           ftp.h
*
* Umbrella header for the FTP protocol foundation.
*   Includes every net/ftp/ module; include one module instead to take only
* what a translation unit uses. The protocol modules are library-agnostic
* C99; ftp_client adds the wire: the TCP transport (net/tcp/tcp.h), and RFC
* 2228's security commands over a layer it is given. FTPS, TLS through the
* TLS kernel with whatever engine a caller plugs in, is module ftps's
* (net/ftps/ftps.h); nothing here links TLS. Other backends can share the
* protocol modules alone.
*   Environment detection - which transports and libraries exist - lives in
* env/net/ftp/env_ftp.h and, for FTPS, env/net/ftps/env_ftps.h; nothing under
* net/ftp/ needs it.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ftp/ftp.h"
*   for every FTP module, or one module's header for only what a translation
* unit uses. FTPS is ftps.h's.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The run-time choices are
* ftp_options.h's, for the client.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. cfg_ftp.h's sizes reach ftp_client.h,
* and the 64-bit-floor modules compile to nothing where D_INTERNAL_NET_HAS_INT64
* is 0.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/ftp/ftp.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_NET_FTP_H
#define DJINTERP_C_NET_FTP_H 1

// djinterp
#include "./ftp_common.h"    // ports, spans, buffers, errors
#include "./ftp_reply.h"     // reply codes, parsing, formatting
#include "./ftp_command.h"   // command vocabulary and lines
#include "./ftp_transfer.h"  // TYPE, STRU, MODE; ASCII conversion
#include "./ftp_endpoint.h"  // PORT, PASV, EPRT, EPSV
#include "./ftp_security.h"  // security modes and PROT levels
#include "./ftp_path.h"      // pathname quoting and resolution
#include "./ftp_fact.h"      // timestamps and sizes
#include "./ftp_feature.h"   // FEAT negotiation
#include "./ftp_listing.h"   // directory listings
#include "./ftp_url.h"       // URLs and percent-encoding
#include "./ftp_options.h"   // client options
#include "./ftp_client.h"    // the client, and its security layer


#endif  // DJINTERP_C_NET_FTP_H
