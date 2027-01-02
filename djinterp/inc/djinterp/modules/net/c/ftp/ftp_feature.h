/*******************************************************************************
* djinterp [net]                                                   ftp_feature.h
*
* FTP feature negotiation (RFC 2389).
*   Reads a FEAT reply into capability flags, including the parameters that
* AUTH, REST, MODE, MLST, and LANG carry.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ftp/ftp_feature.h"
*     struct dj_ftp_features f;
*     d_ftp_features_parse(reply.text.data, reply.text.length, &f);
*   then test its flags before using an extension.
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
* path:      /inc/djinterp/modules/net/c/ftp/ftp_feature.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Features
         1.  dj_ftp_feature
         2.  dj_ftp_features
2.  FEATURES
    --------
    1.  Parsing
*/

#ifndef DJINTERP_C_NET_FTP_FEATURE_H
#define DJINTERP_C_NET_FTP_FEATURE_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"          // framework root
#include "../../../../c/util/sink_common.h"  // dj_pack_text
#include "./ftp_common.h"                    // dj_ftp_error
#include "./ftp_feature_codes.h"             // its enum's values
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


// linkage: declared inside D_EXTERN_C_BEGIN / D_EXTERN_C_END so that C++
// translation units link against the C definitions in ftp_feature.c.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Features
//------------------------------------------------------------------------------
// 1.1.1
// dj_ftp_feature
//   enum: bit flags for the FEAT capabilities this module recognizes.
// Values: ftp_feature_codes.h, 1.
enum dj_ftp_feature
{
    D_FTP_FEATURE_NONE        = D_FTP_FEATURE_NONE_V,
    D_FTP_FEATURE_EPRT        = D_FTP_FEATURE_EPRT_V,
    D_FTP_FEATURE_EPSV        = D_FTP_FEATURE_EPSV_V,
    D_FTP_FEATURE_MDTM        = D_FTP_FEATURE_MDTM_V,
    D_FTP_FEATURE_SIZE        = D_FTP_FEATURE_SIZE_V,
    D_FTP_FEATURE_REST_STREAM = D_FTP_FEATURE_REST_STREAM_V,
    D_FTP_FEATURE_MLST        = D_FTP_FEATURE_MLST_V,
    D_FTP_FEATURE_TVFS        = D_FTP_FEATURE_TVFS_V,
    D_FTP_FEATURE_UTF8        = D_FTP_FEATURE_UTF8_V,
    D_FTP_FEATURE_LANG        = D_FTP_FEATURE_LANG_V,
    D_FTP_FEATURE_AUTH_TLS    = D_FTP_FEATURE_AUTH_TLS_V,
    D_FTP_FEATURE_AUTH_SSL    = D_FTP_FEATURE_AUTH_SSL_V,
    D_FTP_FEATURE_PBSZ        = D_FTP_FEATURE_PBSZ_V,
    D_FTP_FEATURE_PROT        = D_FTP_FEATURE_PROT_V,
    D_FTP_FEATURE_CCC         = D_FTP_FEATURE_CCC_V,
    D_FTP_FEATURE_HOST        = D_FTP_FEATURE_HOST_V,
    D_FTP_FEATURE_MFMT        = D_FTP_FEATURE_MFMT_V,
    D_FTP_FEATURE_PRET        = D_FTP_FEATURE_PRET_V,
    D_FTP_FEATURE_CLNT        = D_FTP_FEATURE_CLNT_V,
    D_FTP_FEATURE_MODE_Z      = D_FTP_FEATURE_MODE_Z_V
};

// 1.1.2
// dj_ftp_features
//   struct: a parsed FEAT reply. The spans point into the parsed text.
struct dj_ftp_features
{
    uint32_t            flags;       // D_FTP_FEATURE_* bits
    struct dj_pack_text mlst_facts;  // the MLST argument, e.g. "type*;size*;"
    struct dj_pack_text languages;   // the LANG argument, e.g. "EN*;FR"
};


//==============================================================================
// 2.  FEATURES
//==============================================================================

// 2.1    Parsing
//------------------------------------------------------------------------------
/**
 * @brief Reads the capabilities from the text of a 211 reply to FEAT.
 *
 * Feature names match case-insensitively; lines that name no known feature,
 * including "Features:" and "End", are ignored, as unknown features must be
 * (RFC 2389 3.2).
 *
 * @param[in]  _text   the reply text, as d_ftp_reply_parser_feed() gives it.
 * @param[in]  _length its length in bytes.
 * @param[out] _out    the capabilities; its spans point into `_text`.
 * @return D_FTP_OK or D_FTP_ERROR_INVALID_ARGUMENT.
 */
enum dj_ftp_error
d_ftp_features_parse(
    const char*             _text,
    size_t                  _length,
    struct dj_ftp_features* _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_FTP_FEATURE_H
