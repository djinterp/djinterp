/*******************************************************************************
* djinterp [net]                                            ftp_security_codes.h
*
* The values of ftp_security.h's enums, as #defines: dj_ftp_protection. Each
* value is defined and commented here and nowhere else: ftp_security.h's enums
* take their values from these names. This file includes nothing and defines
* nothing but these names, each ending in _V, so a program can take every value
* without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ftp/ftp_security_codes.h"
*     if (value == D_FTP_PROTECTION_CLEAR_V)
*         ...
*   or include ftp_security.h, which includes this file.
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
* path:      /inc/djinterp/modules/net/c/ftp/ftp_security_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.12
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_ftp_protection
    -----------------
    1.  D_FTP_PROTECTION_CLEAR_V
    2.  D_FTP_PROTECTION_SAFE_V
    3.  D_FTP_PROTECTION_CONFIDENTIAL_V
    4.  D_FTP_PROTECTION_PRIVATE_V
*/

#ifndef DJINTERP_C_NET_FTP_SECURITY_CODES_H
#define DJINTERP_C_NET_FTP_SECURITY_CODES_H 1


//==============================================================================
// 1.  dj_ftp_protection
//==============================================================================
// dj_ftp_protection's values (ftp_security.h, 1.1.2).

// 1.1
// D_FTP_PROTECTION_CLEAR_V
//   value: PROT C, Clear: no protection (RFC 2228).
#define D_FTP_PROTECTION_CLEAR_V         'C'

// 1.2
// D_FTP_PROTECTION_SAFE_V
//   value: PROT S, Safe: integrity only (RFC 2228).
#define D_FTP_PROTECTION_SAFE_V          'S'

// 1.3
// D_FTP_PROTECTION_CONFIDENTIAL_V
//   value: PROT E, Confidential: confidentiality only (RFC 2228).
#define D_FTP_PROTECTION_CONFIDENTIAL_V  'E'

// 1.4
// D_FTP_PROTECTION_PRIVATE_V
//   value: PROT P, Private: integrity and confidentiality (RFC 2228).
#define D_FTP_PROTECTION_PRIVATE_V       'P'

#endif  // DJINTERP_C_NET_FTP_SECURITY_CODES_H
