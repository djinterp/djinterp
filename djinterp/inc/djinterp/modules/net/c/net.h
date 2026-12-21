/*******************************************************************************
* djinterp [net]                                                           net.h
*
* The net subframework's umbrella: including it includes every C module of
* net, with the foundation they share, net_common.h.
*   Each module's own header can be included alone instead; this one is for a
* program that wants them all. A header whose backend or floor is absent
* compiles to nothing, unless cfg_net.h's D_CFG_NET_REQUIRE_BACKENDS asks for
* an #error.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/net.h"
*   then any module, as its own header shows. A program that uses only a few
* includes their headers instead.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The run-time choices are
* each module's.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Each module's, under net/config/c/. A
* header whose backend or floor is absent compiles to nothing, unless
* cfg_net.h's D_CFG_NET_REQUIRE_BACKENDS asks for an #error.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/net.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.21
*******************************************************************************/
#ifndef DJINTERP_C_NET_H
#define DJINTERP_C_NET_H 1

// djinterp
#include "./net_common.h"         // errors, endpoints, connections, streams
#include "./net_memory.h"         // rings, pipes, memory streams
#include "./net_url.h"            // URLs, RFC 3986
#include "./codec/codec.h"        // ASCII, hex, base64, lines, digests
#include "./tcp/tcp.h"            // TCP connections and listeners
#include "./tls/tls.h"            // the TLS kernel
#include "./tls/tls_openssl.h"    // its OpenSSL-family engine
#include "./starttls/starttls.h"  // STARTTLS
#include "./http/http.h"          // HTTP's vocabulary
#include "./http/http1.h"         // HTTP/1.1's message syntax
#include "./ftp/ftp.h"            // FTP
#include "./ftps/ftps.h"          // FTPS
#include "./ssh/ssh.h"            // SSH
#include "./sftp/sftp.h"          // SFTP
#include "./smtp/smtp.h"          // SMTP
#include "./lmtp/lmtp.h"          // LMTP
#include "./pop/pop.h"            // POP3
#include "./imap/imap.h"          // IMAP
#include "./curl/curl.h"          // libcurl's transfers


#endif  // DJINTERP_C_NET_H
