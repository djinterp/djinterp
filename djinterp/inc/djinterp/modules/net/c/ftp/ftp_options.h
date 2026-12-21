/*******************************************************************************
* djinterp [net]                                                   ftp_options.h
*
* FTP client options.
*   Backend-neutral settings for a client session - credentials, security,
* data-connection mode, representation type, verification, and timeouts -
* with defaults that favor safety.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ftp/ftp_options.h"
*     struct dj_ftp_options o;
*     d_ftp_options_init(&o);
*   then change what differs and hand them to d_ftp_client_init or another
* backend.
*
* OPTIONS
* -------
*   dj_ftp_options: user, password and account; security, require_security,
* data_protection and clear_control; data_mode and ignore_pasv_address; type;
* verify_peer and verify_host; use_utf8 and create_directories;
* connect_timeout_ms, response_timeout_ms and idle_timeout_ms.
* d_ftp_options_init favors safety: no TLS but no silent fallback when it is
* asked for, PROT P, passive mode, binary transfers and verification on.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/ftp/ftp_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Options
         1.  dj_ftp_options
2.  CLIENT OPTIONS
    --------------
    1.  Defaults
*/

#ifndef DJINTERP_C_NET_FTP_OPTIONS_H
#define DJINTERP_C_NET_FTP_OPTIONS_H 1

// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "./ftp_transfer.h"          // dj_ftp_type
#include "./ftp_endpoint.h"          // dj_ftp_data_mode
#include "./ftp_security.h"          // dj_ftp_security, dj_ftp_protection
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


// linkage: declared inside D_EXTERN_C_BEGIN / D_EXTERN_C_END so that C++
// translation units link against the C definitions in ftp_options.c.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Options
//------------------------------------------------------------------------------
// 1.1.1
// dj_ftp_options
//   struct: backend-neutral client settings. Each backend honors what its
// library can express; one that cannot honor a security-relevant setting must
// refuse to connect rather than silently weaken it.
struct dj_ftp_options
{
    const char*            user;                 // NULL: "anonymous"
    const char*            password;             // NULL: backend default
    const char*            account;              // ACCT, if 332 asks for it
    enum dj_ftp_security   security;             // TLS on the control link
    bool                   require_security;     // no fallback to plain FTP
    enum dj_ftp_protection data_protection;      // PROT level under TLS
    bool                   clear_control;        // CCC after logging in
    enum dj_ftp_data_mode  data_mode;            // passive or active
    struct dj_ftp_type     type;                 // representation type
    bool                   ignore_pasv_address;  // use the control peer
    bool                   verify_peer;          // check the certificate
    bool                   verify_host;          // check the host name
    bool                   use_utf8;             // OPTS UTF8 ON if offered
    bool                   create_directories;   // MKD missing parents
    uint32_t               connect_timeout_ms;   // 0: no limit
    uint32_t               response_timeout_ms;  // 0: no limit
    uint32_t               idle_timeout_ms;      // 0: no limit
};


//==============================================================================
// 2.  CLIENT OPTIONS
//==============================================================================

// 2.1    Defaults
//------------------------------------------------------------------------------
/**
 * @brief Fills options with safe defaults: anonymous login, no TLS but no
 *        silent fallback when TLS is requested, PROT P, extended passive mode
 *        with PASV fallback, binary (TYPE I) transfers, the PASV address
 *        ignored, certificates and host names verified, UTF-8 when offered,
 *        a 30-second connect timeout, and a 60-second response timeout.
 *
 * @param[out] _options the options to fill.
 */
void
d_ftp_options_init(
    struct dj_ftp_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_FTP_OPTIONS_H
