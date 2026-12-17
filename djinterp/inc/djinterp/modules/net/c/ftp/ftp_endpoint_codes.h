/*******************************************************************************
* djinterp [net]                                            ftp_endpoint_codes.h
*
* The values of ftp_endpoint.h's enums, as #defines: dj_ftp_address_family. Each
* value is defined and commented here and nowhere else: ftp_endpoint.h's enums
* take their values from these names. This file includes nothing and defines
* nothing but these names, each ending in _V, so a program can take every value
* without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ftp/ftp_endpoint_codes.h"
*     if (value == D_FTP_FAMILY_NONE_V)
*         ...
*   or include ftp_endpoint.h, which includes this file.
*
* OPTIONS
* -------
*   None: nothing in this file is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this file.
*
*
* path:      /inc/djinterp/modules/net/c/ftp/ftp_endpoint_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.13
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_ftp_address_family
    ---------------------
    1.  D_FTP_FAMILY_NONE_V
    2.  D_FTP_FAMILY_IPV4_V
    3.  D_FTP_FAMILY_IPV6_V
*/

#ifndef DJINTERP_C_NET_FTP_ENDPOINT_CODES_H
#define DJINTERP_C_NET_FTP_ENDPOINT_CODES_H 1


//==============================================================================
// 1.  dj_ftp_address_family
//==============================================================================
// dj_ftp_address_family's values (ftp_endpoint.h, 2.1.2).

// 1.1
// D_FTP_FAMILY_NONE_V
//   value: no address: use the control connection's peer.
#define D_FTP_FAMILY_NONE_V  0

// 1.2
// D_FTP_FAMILY_IPV4_V
//   value: an IPv4 address.
#define D_FTP_FAMILY_IPV4_V  1

// 1.3
// D_FTP_FAMILY_IPV6_V
//   value: an IPv6 address.
#define D_FTP_FAMILY_IPV6_V  2

#endif  // DJINTERP_C_NET_FTP_ENDPOINT_CODES_H
