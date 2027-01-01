/*******************************************************************************
* djinterp [net]                                             smtp_common_codes.h
*
* The values of smtp_common.h's enums, as #defines: dj_smtp_extension,
* dj_smtp_auth. Each value is defined and commented here and nowhere else:
* smtp_common.h's enums take their values from these names. This file includes
* nothing and defines nothing but these names, each ending in _V, so a program
* can take every value without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/smtp/smtp_common_codes.h"
*     if (value == D_SMTP_EXTENSION_NONE_V)
*         ...
*   or include smtp_common.h, which includes this file.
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
* path:      /inc/djinterp/modules/net/c/smtp/smtp_common_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.30
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_smtp_extension
    -----------------
    1.  D_SMTP_EXTENSION_NONE_V
    2.  D_SMTP_EXTENSION_PIPELINING_V
    3.  D_SMTP_EXTENSION_SIZE_V
    4.  D_SMTP_EXTENSION_8BITMIME_V
    5.  D_SMTP_EXTENSION_STARTTLS_V
    6.  D_SMTP_EXTENSION_AUTH_V
    7.  D_SMTP_EXTENSION_ENHANCEDSTATUSCODES_V
    8.  D_SMTP_EXTENSION_SMTPUTF8_V
    9.  D_SMTP_EXTENSION_CHUNKING_V
    10. D_SMTP_EXTENSION_DSN_V
2.  dj_smtp_auth
    ------------
    1.  D_SMTP_AUTH_NONE_V
    2.  D_SMTP_AUTH_PLAIN_V
    3.  D_SMTP_AUTH_LOGIN_V
    4.  D_SMTP_AUTH_CRAM_MD5_V
    5.  D_SMTP_AUTH_XOAUTH2_V
*/

#ifndef DJINTERP_C_NET_SMTP_COMMON_CODES_H
#define DJINTERP_C_NET_SMTP_COMMON_CODES_H 1


//==============================================================================
// 1.  dj_smtp_extension
//==============================================================================
// dj_smtp_extension's values (smtp_common.h, 4.1.1).

// 1.1
// D_SMTP_EXTENSION_NONE_V
//   value: no extension the module knows.
#define D_SMTP_EXTENSION_NONE_V                 0x0000u

// 1.2
// D_SMTP_EXTENSION_PIPELINING_V
//   value: PIPELINING: commands sent without waiting (RFC 2920).
#define D_SMTP_EXTENSION_PIPELINING_V           0x0001u

// 1.3
// D_SMTP_EXTENSION_SIZE_V
//   value: SIZE: a message's size, declared (RFC 1870).
#define D_SMTP_EXTENSION_SIZE_V                 0x0002u

// 1.4
// D_SMTP_EXTENSION_8BITMIME_V
//   value: 8BITMIME: eight-bit message bodies (RFC 6152).
#define D_SMTP_EXTENSION_8BITMIME_V             0x0004u

// 1.5
// D_SMTP_EXTENSION_STARTTLS_V
//   value: STARTTLS: TLS begun by a command (RFC 3207).
#define D_SMTP_EXTENSION_STARTTLS_V             0x0008u

// 1.6
// D_SMTP_EXTENSION_AUTH_V
//   value: AUTH: authentication by SASL (RFC 4954).
#define D_SMTP_EXTENSION_AUTH_V                 0x0010u

// 1.7
// D_SMTP_EXTENSION_ENHANCEDSTATUSCODES_V
//   value: ENHANCEDSTATUSCODES: a class, a subject and a detail in each reply
// (RFC 2034).
#define D_SMTP_EXTENSION_ENHANCEDSTATUSCODES_V  0x0020u

// 1.8
// D_SMTP_EXTENSION_SMTPUTF8_V
//   value: SMTPUTF8: addresses and headers in UTF-8 (RFC 6531).
#define D_SMTP_EXTENSION_SMTPUTF8_V             0x0040u

// 1.9
// D_SMTP_EXTENSION_CHUNKING_V
//   value: CHUNKING: messages sent in counted pieces by BDAT (RFC 3030).
#define D_SMTP_EXTENSION_CHUNKING_V             0x0080u

// 1.10
// D_SMTP_EXTENSION_DSN_V
//   value: DSN: delivery status notifications asked for (RFC 3461).
#define D_SMTP_EXTENSION_DSN_V                  0x0100u


//==============================================================================
// 2.  dj_smtp_auth
//==============================================================================
// dj_smtp_auth's values (smtp_common.h, 4.1.2).

// 2.1
// D_SMTP_AUTH_NONE_V
//   value: no mechanism; where one is requested, the best one offered.
#define D_SMTP_AUTH_NONE_V      0x00u

// 2.2
// D_SMTP_AUTH_PLAIN_V
//   value: PLAIN (RFC 4616).
#define D_SMTP_AUTH_PLAIN_V     0x01u

// 2.3
// D_SMTP_AUTH_LOGIN_V
//   value: LOGIN (draft-murchison-sasl-login).
#define D_SMTP_AUTH_LOGIN_V     0x02u

// 2.4
// D_SMTP_AUTH_CRAM_MD5_V
//   value: CRAM-MD5 (RFC 2195).
#define D_SMTP_AUTH_CRAM_MD5_V  0x04u

// 2.5
// D_SMTP_AUTH_XOAUTH2_V
//   value: XOAUTH2: an OAuth 2.0 bearer token.
#define D_SMTP_AUTH_XOAUTH2_V   0x08u


#endif  // DJINTERP_C_NET_SMTP_COMMON_CODES_H
