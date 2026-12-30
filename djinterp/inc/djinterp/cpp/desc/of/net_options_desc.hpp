/*******************************************************************************
* djinterp [desc]                                           net_options_desc.hpp
*
*   The C++ face of desc's describers of net's protocols' options
* (desc/of/net_options_desc.h): units<T> and type_name<T> for an SMTP
* client's options and its attach options, an IMAP client's options, an FTP
* client's options and curl's options, so describe(options) is the options'
* description. What it shows of a password, a token or a proxy's
* credentials is the C describers' to say (D_CFG_DESC_OF_NET_SECRETS). Built
* where the C describers are (D_CFG_DESC_OF_NET_OPTIONS); from C++98.
*
* HOW TO USE
* ----------
*   djinterp::desc::describe(options) is an FTP client's options at
* desc.ring; describe(options, D_DESC_RING_DETAILED) is them in detail.
*
* OPTIONS
* -------
*   desc's own, as for the C describers.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_OF, D_CFG_DESC_OF_NET, D_CFG_DESC_OF_NET_OPTIONS and
* D_CFG_DESC_OF_NET_SECRETS (cfg_desc_of.h).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/of/net_options_desc.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  UNITS
    -----
    1.  Mail
         1.  units<dj_smtp_client_options>
         2.  units<dj_smtp_client_attach_options>
         3.  units<dj_imap_options>
    2.  Files and transfers
         1.  units<dj_ftp_options>
         2.  units<dj_curl_options>
*/

#ifndef DJINTERP_DESC_OF_NET_OPTIONS_DESC_HPP
#define DJINTERP_DESC_OF_NET_OPTIONS_DESC_HPP 1

// djinterp
#include "./desc_of.hpp"                          // D_DESC_OF_UNITS
#include "../../../c/desc/of/net_options_desc.h"  // the describers

#if D_INTERNAL_DESC_OF_NET_OPTIONS


NS_DJINTERP
D_NAMESPACE(desc)


//==============================================================================
// 1.  UNITS
//==============================================================================

// 1.1    Mail
//------------------------------------------------------------------------------
// 1.1.1
// units<dj_smtp_client_options>
//   trait: an SMTP client's options' units and name, from their C
// description.
D_DESC_OF_UNITS(dj_smtp_client_options);

// 1.1.2
// units<dj_smtp_client_attach_options>
//   trait: an SMTP client's attach options' units and name, from their C
// description.
D_DESC_OF_UNITS(dj_smtp_client_attach_options);

#if D_INTERNAL_DESC_OF_NET_IMAP
// 1.1.3
// units<dj_imap_options>
//   trait: an IMAP client's options' units and name, from their C
// description.
D_DESC_OF_UNITS(dj_imap_options);
#endif  // D_INTERNAL_DESC_OF_NET_IMAP

// 1.2    Files and transfers
//------------------------------------------------------------------------------
// 1.2.1
// units<dj_ftp_options>
//   trait: an FTP client's options' units and name, from their C
// description.
D_DESC_OF_UNITS(dj_ftp_options);

// 1.2.2
// units<dj_curl_options>
//   trait: curl's options' units and name, from their C description.
D_DESC_OF_UNITS(dj_curl_options);

NS_END  // desc
NS_END  // djinterp

#endif  // D_INTERNAL_DESC_OF_NET_OPTIONS


#endif  // DJINTERP_DESC_OF_NET_OPTIONS_DESC_HPP
