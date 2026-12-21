/*******************************************************************************
* djinterp [net]                                                  ftp_security.h
*
* FTP security settings (RFC 2228, RFC 4217).
*   How TLS protects the control connection - not at all, explicitly after
* AUTH TLS, or implicitly from the first byte - and the PROT levels that
* protect the data connection.
*
* HOW TO USE
* ----------
*   Included by ftp_options.h and the client, for dj_ftp_security and
* dj_ftp_protection; d_ftp_protection_from_code reads a PROT argument.
*
* OPTIONS
* -------
*   The values a dj_ftp_options takes: D_FTP_SECURITY_NONE, EXPLICIT or
* IMPLICIT, and D_FTP_PROTECTION_CLEAR, SAFE, CONFIDENTIAL or PRIVATE.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/ftp/ftp_security.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Security
         1.  dj_ftp_security
         2.  dj_ftp_protection
2.  SECURITY
    --------
    1.  Parameter codes
*/

#ifndef DJINTERP_C_NET_FTP_SECURITY_H
#define DJINTERP_C_NET_FTP_SECURITY_H 1

// std
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "./ftp_security_codes.h"    // its enums' values


// linkage: declared inside D_EXTERN_C_BEGIN / D_EXTERN_C_END so that C++
// translation units link against the C definitions in ftp_security.c.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Security
//------------------------------------------------------------------------------
// 1.1.1
// dj_ftp_security
//   enum: whether and how the control connection is protected by TLS.
enum dj_ftp_security
{
    D_FTP_SECURITY_NONE = 0,  // plain FTP: credentials travel in the clear
    D_FTP_SECURITY_EXPLICIT,  // AUTH TLS on the control port (RFC 4217)
    D_FTP_SECURITY_IMPLICIT   // TLS from the first byte, on port 990
};

// 1.1.2
// dj_ftp_protection
//   enum: the data-channel protection level named by PROT (RFC 2228); the
// values are the codes. Over TLS only CLEAR and PRIVATE are defined
// (RFC 4217 9). Values: ftp_security_codes.h, 1.
enum dj_ftp_protection
{
    D_FTP_PROTECTION_CLEAR        = D_FTP_PROTECTION_CLEAR_V,
    D_FTP_PROTECTION_SAFE         = D_FTP_PROTECTION_SAFE_V,
    D_FTP_PROTECTION_CONFIDENTIAL = D_FTP_PROTECTION_CONFIDENTIAL_V,
    D_FTP_PROTECTION_PRIVATE      = D_FTP_PROTECTION_PRIVATE_V
};


//==============================================================================
// 2.  SECURITY
//==============================================================================

// 2.1    Parameter codes
//------------------------------------------------------------------------------
// A single-letter PROT argument, read case-insensitively; returns false,
// leaving `_out` untouched, for an unknown code.
/**
 * @brief Reads a PROT argument, in any case.
 *
 * @param[in]  _code  the single-letter code.
 * @param[out] _out   the protection level, written only on success.
 * @return true if the code is known; false, leaving `_out` untouched,
 *         otherwise.
 */
bool
d_ftp_protection_from_code(
    char                    _code,
    enum dj_ftp_protection* _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_FTP_SECURITY_H
