/*******************************************************************************
* djinterp [net]                                            codec_base64_codes.h
*
* The values of codec_base64.h's dj_net_base64_flag, as #defines. Each value is
* defined and commented here and nowhere else: codec_base64.h's enum takes its
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/codec/codec_base64_codes.h"
*     if (value == D_NET_BASE64_STANDARD_V)
*         ...
*   or include codec_base64.h, which includes this file.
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
* path:      /inc/djinterp/modules/net/c/codec/codec_base64_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.30
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_net_base64_flag
    ------------------
    1.  D_NET_BASE64_STANDARD_V
    2.  D_NET_BASE64_UNPADDED_V
    3.  D_NET_BASE64_BLANKS_V
    4.  D_NET_BASE64_CANONICAL_V
    5.  D_NET_BASE64_MODIFIED_V
*/

#ifndef DJINTERP_C_NET_CODEC_BASE64_CODES_H
#define DJINTERP_C_NET_CODEC_BASE64_CODES_H 1


//==============================================================================
// 1.  dj_net_base64_flag
//==============================================================================
// dj_net_base64_flag's values (codec_base64.h, 1.1.1).

// 1.1
// D_NET_BASE64_STANDARD_V
//   value: the strict, padded default.
#define D_NET_BASE64_STANDARD_V   0x00u

// 1.2
// D_NET_BASE64_UNPADDED_V
//   value: encode no '='; decode with or without.
#define D_NET_BASE64_UNPADDED_V   0x01u

// 1.3
// D_NET_BASE64_BLANKS_V
//   value: decode: skip space, tab, CR and LF.
#define D_NET_BASE64_BLANKS_V     0x02u

// 1.4
// D_NET_BASE64_CANONICAL_V
//   value: decode: unused bits must be zero.
#define D_NET_BASE64_CANONICAL_V  0x04u

// 1.5
// D_NET_BASE64_MODIFIED_V
//   value: RFC 3501's alphabet: ',' for '/'.
#define D_NET_BASE64_MODIFIED_V   0x08u


#endif  // DJINTERP_C_NET_CODEC_BASE64_CODES_H
