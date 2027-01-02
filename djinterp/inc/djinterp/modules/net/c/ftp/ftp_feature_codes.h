/*******************************************************************************
* djinterp [net]                                             ftp_feature_codes.h
*
* The values of ftp_feature.h's dj_ftp_feature, as #defines. Each value is
* defined and commented here and nowhere else: ftp_feature.h's enum takes its
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ftp/ftp_feature_codes.h"
*     if (value == D_FTP_FEATURE_NONE_V)
*         ...
*   or include ftp_feature.h, which includes this file.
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
* path:      /inc/djinterp/modules/net/c/ftp/ftp_feature_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.30
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_ftp_feature
    --------------
    1.  D_FTP_FEATURE_NONE_V
    2.  D_FTP_FEATURE_EPRT_V
    3.  D_FTP_FEATURE_EPSV_V
    4.  D_FTP_FEATURE_MDTM_V
    5.  D_FTP_FEATURE_SIZE_V
    6.  D_FTP_FEATURE_REST_STREAM_V
    7.  D_FTP_FEATURE_MLST_V
    8.  D_FTP_FEATURE_TVFS_V
    9.  D_FTP_FEATURE_UTF8_V
    10. D_FTP_FEATURE_LANG_V
    11. D_FTP_FEATURE_AUTH_TLS_V
    12. D_FTP_FEATURE_AUTH_SSL_V
    13. D_FTP_FEATURE_PBSZ_V
    14. D_FTP_FEATURE_PROT_V
    15. D_FTP_FEATURE_CCC_V
    16. D_FTP_FEATURE_HOST_V
    17. D_FTP_FEATURE_MFMT_V
    18. D_FTP_FEATURE_PRET_V
    19. D_FTP_FEATURE_CLNT_V
    20. D_FTP_FEATURE_MODE_Z_V
*/

#ifndef DJINTERP_C_NET_FTP_FEATURE_CODES_H
#define DJINTERP_C_NET_FTP_FEATURE_CODES_H 1


//==============================================================================
// 1.  dj_ftp_feature
//==============================================================================
// dj_ftp_feature's values (ftp_feature.h, 1.1.1).

// 1.1
// D_FTP_FEATURE_NONE_V
//   value: no feature the module knows.
#define D_FTP_FEATURE_NONE_V         0

// 1.2
// D_FTP_FEATURE_EPRT_V
//   value: EPRT: an extended data port (RFC 2428, 2).
#define D_FTP_FEATURE_EPRT_V         0x00001

// 1.3
// D_FTP_FEATURE_EPSV_V
//   value: EPSV: extended passive mode (RFC 2428, 3).
#define D_FTP_FEATURE_EPSV_V         0x00002

// 1.4
// D_FTP_FEATURE_MDTM_V
//   value: MDTM: a file's last modification time (RFC 3659, 3).
#define D_FTP_FEATURE_MDTM_V         0x00004

// 1.5
// D_FTP_FEATURE_SIZE_V
//   value: SIZE: a file's size (RFC 3659, 4).
#define D_FTP_FEATURE_SIZE_V         0x00008

// 1.6
// D_FTP_FEATURE_REST_STREAM_V
//   value: REST in stream mode: a transfer restarted (RFC 3659, 5).
#define D_FTP_FEATURE_REST_STREAM_V  0x00010

// 1.7
// D_FTP_FEATURE_MLST_V
//   value: MLST and MLSD: listings for machines to read (RFC 3659, 7).
#define D_FTP_FEATURE_MLST_V         0x00020

// 1.8
// D_FTP_FEATURE_TVFS_V
//   value: TVFS: '/'-separated paths (RFC 3659, 6).
#define D_FTP_FEATURE_TVFS_V         0x00040

// 1.9
// D_FTP_FEATURE_UTF8_V
//   value: UTF8: path names in UTF-8 (RFC 2640, 2.2).
#define D_FTP_FEATURE_UTF8_V         0x00080

// 1.10
// D_FTP_FEATURE_LANG_V
//   value: LANG: the language of the replies (RFC 2640, 4.1).
#define D_FTP_FEATURE_LANG_V         0x00100

// 1.11
// D_FTP_FEATURE_AUTH_TLS_V
//   value: AUTH TLS: the control connection over TLS (RFC 4217, 4).
#define D_FTP_FEATURE_AUTH_TLS_V     0x00200

// 1.12
// D_FTP_FEATURE_AUTH_SSL_V
//   value: AUTH SSL: as AUTH TLS, by servers older than RFC 4217.
#define D_FTP_FEATURE_AUTH_SSL_V     0x00400

// 1.13
// D_FTP_FEATURE_PBSZ_V
//   value: PBSZ: the protection buffer size (RFC 2228, 3).
#define D_FTP_FEATURE_PBSZ_V         0x00800

// 1.14
// D_FTP_FEATURE_PROT_V
//   value: PROT: the data channel's protection level (RFC 2228, 3).
#define D_FTP_FEATURE_PROT_V         0x01000

// 1.15
// D_FTP_FEATURE_CCC_V
//   value: CCC: the control connection cleared again (RFC 2228, 3).
#define D_FTP_FEATURE_CCC_V          0x02000

// 1.16
// D_FTP_FEATURE_HOST_V
//   value: HOST: the virtual host a client asks for (RFC 7151, 3).
#define D_FTP_FEATURE_HOST_V         0x04000

// 1.17
// D_FTP_FEATURE_MFMT_V
//   value: MFMT: sets a file's modification time (draft-somers-ftp-mfxx).
#define D_FTP_FEATURE_MFMT_V         0x08000

// 1.18
// D_FTP_FEATURE_PRET_V
//   value: PRET: the transfer to come, told before PASV; no standard names it.
#define D_FTP_FEATURE_PRET_V         0x10000

// 1.19
// D_FTP_FEATURE_CLNT_V
//   value: CLNT: the client's name; no standard names it.
#define D_FTP_FEATURE_CLNT_V         0x20000

// 1.20
// D_FTP_FEATURE_MODE_Z_V
//   value: MODE Z: deflated transfers (draft-preston-ftpext-deflate).
#define D_FTP_FEATURE_MODE_Z_V       0x40000


#endif  // DJINTERP_C_NET_FTP_FEATURE_CODES_H
