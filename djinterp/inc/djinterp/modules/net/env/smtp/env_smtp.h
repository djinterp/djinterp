/*******************************************************************************
* djinterp [env]                                                      env_smtp.h
*
* djinterp SMTP environment detection.
*   Compile-time detection of what the SMTP modules can do here, expressed
* through the D_ENV_SMTP_* interface. The engines in net/smtp need nothing
* from the platform: they run over any net.h connection, connect through
* tcp.h, and take their TLS from the SSL kernel, so what a build can do is
* what tcp.c and the SSL engines can, which env_tcp.h and env_ssl.h answer.
* These restate those answers under SMTP's names, so the C engines, their
* C++ facade (smtp.hpp) and their tests read one family. It covers:
*     - rolled-up capabilities: connecting, serving, and TLS            [1]
*   Like env_ssl.h, it answers "is this present to call?", never "will the
* peer agree?": whether a server offers STARTTLS is a runtime fact, and so
* is whether an engine was compiled in, which d_tls_engine_openssl reports.
*   Naming: D_ENV_SMTP_CAN_<ACTION> is 1 if the action can run here, 0
* otherwise.
*   Every flag is #ifndef-guarded, so a project may pre-define any
* D_ENV_SMTP_* macro before inclusion to override detection, to describe a
* cross-compilation target, say.
*   It requires env_tcp.h and env_ssl.h, and includes them itself. It is an
* opt-in module and may be included directly.
*
* HOW TO USE
* ----------
*   Nothing to call: include it after the framework root, or take it through a
* net header that does, and read its flags with #if. D_ENV_SMTP_CAN_CONNECT,
* D_ENV_SMTP_CAN_SERVE and D_ENV_SMTP_CAN_TLS say what the SMTP engines can do
* here.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Whether a server offers
* STARTTLS, or an engine was compiled in, is a run-time fact;
* d_tls_engine_openssl reports the latter.
*
* CONFIGURATION
* -------------
*   Define any flag before this header is read, with -D or in a prefix header,
* and it is taken as given; otherwise each is detected from env_tcp.h's and
* env_ssl.h's answers.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/env/smtp/env_smtp.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CAPABILITIES
    ------------
    1.  Rolled-up capabilities
         1.  D_ENV_SMTP_CAN_CONNECT
         2.  D_ENV_SMTP_CAN_SERVE
         3.  D_ENV_SMTP_CAN_TLS
*/

#ifndef DJINTERP_ENV_NET_SMTP_ENV_SMTP_H
#define DJINTERP_ENV_NET_SMTP_ENV_SMTP_H 1

// djinterp
#include "../ssl/env_ssl.h"  // D_ENV_SSL_AVAILABLE
#include "../tcp/env_tcp.h"  // D_ENV_TCP_AVAILABLE


//==============================================================================
// 1.  CAPABILITIES
//==============================================================================
// what a build can do beyond running a session over a connection it is
// given, which every build can.

// 1.1    Rolled-up capabilities
//------------------------------------------------------------------------------
// 1.1.1
// D_ENV_SMTP_CAN_CONNECT
//   capability: d_smtp_client_connect can open its own connection: tcp.c
// has a socket backend here.
#ifndef D_ENV_SMTP_CAN_CONNECT
    #define D_ENV_SMTP_CAN_CONNECT D_ENV_TCP_AVAILABLE
#endif  // D_ENV_SMTP_CAN_CONNECT

// 1.1.2
// D_ENV_SMTP_CAN_SERVE
//   capability: connections can be accepted for the server engine, through
// tcp.h's listeners, as smtp.hpp's server does.
#ifndef D_ENV_SMTP_CAN_SERVE
    #define D_ENV_SMTP_CAN_SERVE D_ENV_TCP_AVAILABLE
#endif  // D_ENV_SMTP_CAN_SERVE

// 1.1.3
// D_ENV_SMTP_CAN_TLS
//   capability: STARTTLS and implicit TLS can run here, as a client and as
// a server: an SSL engine can be built, and a TCP transport carries it -
// exactly D_ENV_SSL_AVAILABLE.
#ifndef D_ENV_SMTP_CAN_TLS
    #define D_ENV_SMTP_CAN_TLS D_ENV_SSL_AVAILABLE
#endif  // D_ENV_SMTP_CAN_TLS


#endif  // DJINTERP_ENV_NET_SMTP_ENV_SMTP_H
