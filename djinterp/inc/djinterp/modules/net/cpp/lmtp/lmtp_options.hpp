/*******************************************************************************
* djinterp [net]                                                lmtp_options.hpp
*
* How a C++ LMTP client connects and a server listens.
*   The options of lmtp.hpp's clients and servers, in a header of their own:
* smtp_options.hpp's DClientOptions, DAttachOptions and DServerOptions,
* derived with LMTP's defaults. lmtp.hpp includes this header.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/lmtp/lmtp_options.hpp"
*     djinterp::net::lmtp::DClientOptions o;
*     o.host  = "/var/run/lmtp";
*     o.local = true;
*   then hand them to lmtp.hpp's DClient::open.
*
* OPTIONS
* -------
*   DClientOptions, DAttachOptions and DServerOptions, smtp_options.hpp's with
* LMTP's dialect; a client's has no port, so TCP needs one, and STARTTLS where
* the server offers it.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Where D_INTERNAL_NET_HAS_INT64 is 0,
* with no 64-bit integer type, it compiles to nothing, as lmtp.hpp does.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/lmtp/lmtp_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  Client
         1.  DClientOptions
         2.  DAttachOptions
    2.  Server
         1.  DServerOptions
*/

#ifndef DJINTERP_NET_LMTP_OPTIONS_HPP
#define DJINTERP_NET_LMTP_OPTIONS_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../smtp/smtp_options.hpp"      // smtp::DClientOptions, its kin

// 64-bit floor: smtp_options.hpp's, whose options these derive from
#if (D_INTERNAL_NET_HAS_INT64 == 1)


NS_DJINTERP
NS_NET
D_NAMESPACE(lmtp)


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    Client
//------------------------------------------------------------------------------
// 1.1.1
// DClientOptions
//   struct: smtp::DClientOptions with LMTP's defaults: LMTP's dialect, no
// port, and STARTTLS where the server offers it. A port must be given for
// TCP; for a unix-domain socket, `local` and its path in `host`.
struct DClientOptions : public smtp::DClientOptions
{
    /**
     * @brief Makes SMTP's client options in LMTP's dialect: no port of its own,
     *        STARTTLS where the server offers it.
     */
    DClientOptions()
        : smtp::DClientOptions()
    {
        dialect = smtp::DDialect::lmtp;
        port    = 0u;
        mode    = smtp::DSecurity::starttls_optional;
    }
};

// 1.1.2
// DAttachOptions
//   struct: smtp::DAttachOptions in LMTP's dialect.
struct DAttachOptions : public smtp::DAttachOptions
{
    /**
     * @brief Makes SMTP's attach options in LMTP's dialect.
     */
    DAttachOptions()
        : smtp::DAttachOptions()
    {
        dialect = smtp::DDialect::lmtp;
    }
};

// 1.2    Server
//------------------------------------------------------------------------------
// 1.2.1
// DServerOptions
//   struct: smtp::DServerOptions in LMTP's dialect.
struct DServerOptions : public smtp::DServerOptions
{
    /**
     * @brief Makes SMTP's server options in LMTP's dialect.
     */
    DServerOptions()
        : smtp::DServerOptions()
    {
        dialect = smtp::DDialect::lmtp;
    }
};

NS_END  // lmtp
NS_END  // net
NS_END  // djinterp

#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_NET_LMTP_OPTIONS_HPP
