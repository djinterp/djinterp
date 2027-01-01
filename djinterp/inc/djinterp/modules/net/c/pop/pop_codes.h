/*******************************************************************************
* djinterp [net]                                                     pop_codes.h
*
* The values of pop.h's enums, as #defines: dj_pop_error, dj_pop_capability,
* dj_pop_feature. Each value is defined and commented here and nowhere else:
* pop.h's enums take their values from these names. This file includes nothing
* and defines nothing but these names, each ending in _V, so a program can take
* every value without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/pop/pop_codes.h"
*     if (value == D_POP_OK_V)
*         ...
*   or include pop.h, which includes this file.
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
* path:      /inc/djinterp/modules/net/c/pop/pop_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.30
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_pop_error
    ------------
    1.  D_POP_OK_V
    2.  D_POP_ERROR_INVALID_ARGUMENT_V
    3.  D_POP_ERROR_MALFORMED_V
    4.  D_POP_ERROR_UNKNOWN_COMMAND_V
    5.  D_POP_ERROR_STATE_V
    6.  D_POP_ERROR_UNSUPPORTED_V
    7.  D_POP_ERROR_LINE_TOO_LONG_V
    8.  D_POP_ERROR_BUFFER_TOO_SMALL_V
    9.  D_POP_ERROR_WOULD_BLOCK_V
    10. D_POP_ERROR_TRANSPORT_V
    11. D_POP_ERROR_CLOSED_V
    12. D_POP_ERROR_SINK_V
2.  dj_pop_capability
    -----------------
    1.  D_POP_CAPABILITY_TOP_V
    2.  D_POP_CAPABILITY_USER_V
    3.  D_POP_CAPABILITY_SASL_V
    4.  D_POP_CAPABILITY_RESP_CODES_V
    5.  D_POP_CAPABILITY_LOGIN_DELAY_V
    6.  D_POP_CAPABILITY_PIPELINING_V
    7.  D_POP_CAPABILITY_EXPIRE_V
    8.  D_POP_CAPABILITY_UIDL_V
    9.  D_POP_CAPABILITY_IMPLEMENTATION_V
    10. D_POP_CAPABILITY_STLS_V
    11. D_POP_CAPABILITY_UTF8_V
    12. D_POP_CAPABILITY_LANG_V
    13. D_POP_CAPABILITY_AUTH_RESP_CODE_V
3.  dj_pop_feature
    --------------
    1.  D_POP_FEATURE_TCP_V
    2.  D_POP_FEATURE_TLS_V
    3.  D_POP_FEATURE_CURL_V
    4.  D_POP_FEATURE_SASL_V
    5.  D_POP_FEATURE_APOP_V
*/

#ifndef DJINTERP_C_NET_POP_CODES_H
#define DJINTERP_C_NET_POP_CODES_H 1


//==============================================================================
// 1.  dj_pop_error
//==============================================================================
// dj_pop_error's values (pop.h, 2.1.1).

// 1.1
// D_POP_OK_V
//   value: success.
#define D_POP_OK_V                      0

// 1.2
// D_POP_ERROR_INVALID_ARGUMENT_V
//   value: an argument is unusable.
#define D_POP_ERROR_INVALID_ARGUMENT_V  0x001

// 1.3
// D_POP_ERROR_MALFORMED_V
//   value: a line that is not valid POP3.
#define D_POP_ERROR_MALFORMED_V         0x002

// 1.4
// D_POP_ERROR_UNKNOWN_COMMAND_V
//   value: a command keyword the module does not know.
#define D_POP_ERROR_UNKNOWN_COMMAND_V   0x003

// 1.5
// D_POP_ERROR_STATE_V
//   value: a command the session's state does not allow (RFC 1939, 3).
#define D_POP_ERROR_STATE_V             0x004

// 1.6
// D_POP_ERROR_UNSUPPORTED_V
//   value: the peer, or this build, cannot do it.
#define D_POP_ERROR_UNSUPPORTED_V       0x005

// 1.7
// D_POP_ERROR_LINE_TOO_LONG_V
//   value: a line past the length the protocol allows.
#define D_POP_ERROR_LINE_TOO_LONG_V     0x006

// 1.8
// D_POP_ERROR_BUFFER_TOO_SMALL_V
//   value: the buffer given cannot hold the result.
#define D_POP_ERROR_BUFFER_TOO_SMALL_V  0x100

// 1.9
// D_POP_ERROR_WOULD_BLOCK_V
//   value: the transport is not ready: call again when it is.
#define D_POP_ERROR_WOULD_BLOCK_V       0x101

// 1.10
// D_POP_ERROR_TRANSPORT_V
//   value: the transport failed.
#define D_POP_ERROR_TRANSPORT_V         0x102

// 1.11
// D_POP_ERROR_CLOSED_V
//   value: the peer closed the connection.
#define D_POP_ERROR_CLOSED_V            0x103

// 1.12
// D_POP_ERROR_SINK_V
//   value: the caller's sink refused what it was given.
#define D_POP_ERROR_SINK_V              0x104


//==============================================================================
// 2.  dj_pop_capability
//==============================================================================
// dj_pop_capability's values (pop.h, 4.2.1).

// 2.1
// D_POP_CAPABILITY_TOP_V
//   value: TOP: the TOP command (RFC 2449, 6.1).
#define D_POP_CAPABILITY_TOP_V             0x0001

// 2.2
// D_POP_CAPABILITY_USER_V
//   value: USER: the USER and PASS commands (RFC 2449, 6.2).
#define D_POP_CAPABILITY_USER_V            0x0002

// 2.3
// D_POP_CAPABILITY_SASL_V
//   value: SASL: the mechanisms AUTH takes (RFC 2449, 6.3).
#define D_POP_CAPABILITY_SASL_V            0x0004

// 2.4
// D_POP_CAPABILITY_RESP_CODES_V
//   value: RESP-CODES: extended response codes (RFC 2449, 6.4).
#define D_POP_CAPABILITY_RESP_CODES_V      0x0008

// 2.5
// D_POP_CAPABILITY_LOGIN_DELAY_V
//   value: LOGIN-DELAY: the least time between logins (RFC 2449, 6.5).
#define D_POP_CAPABILITY_LOGIN_DELAY_V     0x0010

// 2.6
// D_POP_CAPABILITY_PIPELINING_V
//   value: PIPELINING: commands sent without waiting (RFC 2449, 6.6).
#define D_POP_CAPABILITY_PIPELINING_V      0x0020

// 2.7
// D_POP_CAPABILITY_EXPIRE_V
//   value: EXPIRE: how long the server keeps mail (RFC 2449, 6.7).
#define D_POP_CAPABILITY_EXPIRE_V          0x0040

// 2.8
// D_POP_CAPABILITY_UIDL_V
//   value: UIDL: the UIDL command (RFC 2449, 6.8).
#define D_POP_CAPABILITY_UIDL_V            0x0080

// 2.9
// D_POP_CAPABILITY_IMPLEMENTATION_V
//   value: IMPLEMENTATION: the server's name (RFC 2449, 6.9).
#define D_POP_CAPABILITY_IMPLEMENTATION_V  0x0100

// 2.10
// D_POP_CAPABILITY_STLS_V
//   value: STLS: TLS begun by a command (RFC 2595, 4).
#define D_POP_CAPABILITY_STLS_V            0x0200

// 2.11
// D_POP_CAPABILITY_UTF8_V
//   value: UTF8: the UTF8 command (RFC 6856, 2).
#define D_POP_CAPABILITY_UTF8_V            0x0400

// 2.12
// D_POP_CAPABILITY_LANG_V
//   value: LANG: the LANG command (RFC 6856, 3).
#define D_POP_CAPABILITY_LANG_V            0x0800

// 2.13
// D_POP_CAPABILITY_AUTH_RESP_CODE_V
//   value: AUTH-RESP-CODE: the AUTH response code (RFC 3206, 6).
#define D_POP_CAPABILITY_AUTH_RESP_CODE_V  0x1000


//==============================================================================
// 3.  dj_pop_feature
//==============================================================================
// dj_pop_feature's values (pop.h, 4.4.1).

// 3.1
// D_POP_FEATURE_TCP_V
//   value: a TCP transport.
#define D_POP_FEATURE_TCP_V   0x01

// 3.2
// D_POP_FEATURE_TLS_V
//   value: TLS, so STLS and POP3S.
#define D_POP_FEATURE_TLS_V   0x02

// 3.3
// D_POP_FEATURE_CURL_V
//   value: the client over libcurl.
#define D_POP_FEATURE_CURL_V  0x04

// 3.4
// D_POP_FEATURE_SASL_V
//   value: AUTH and its SASL mechanisms.
#define D_POP_FEATURE_SASL_V  0x08

// 3.5
// D_POP_FEATURE_APOP_V
//   value: APOP, and the MD5 digest it needs.
#define D_POP_FEATURE_APOP_V  0x10


#endif  // DJINTERP_C_NET_POP_CODES_H
