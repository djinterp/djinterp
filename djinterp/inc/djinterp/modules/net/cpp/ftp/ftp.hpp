/*******************************************************************************
* djinterp [net]                                                         ftp.hpp
*
* Umbrella for the FTP module, in C++; FTPS is ftps.hpp's.
*   Includes ftp.h, the C foundation and client, and ftp_client.hpp, the
* tiered C++ client over it: C++98 and up, with enum classes, deleted
* copies, and noexcept from C++11.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/ftp/ftp.hpp"
*   for the C FTP modules and the C++ client; FTPS is ftps.hpp's.
*
* OPTIONS
* -------
*   None of its own: ftp::DOptions.
*
* CONFIGURATION
* -------------
*   None of its own: cfg_ftp.h's, through ftp.h, and the client compiles to
* nothing where D_INTERNAL_NET_HAS_INT64 is 0.
*
*
* path:      /inc/djinterp/modules/net/cpp/ftp/ftp.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.05
*******************************************************************************/

#ifndef DJINTERP_NET_FTP_HPP
#define DJINTERP_NET_FTP_HPP 1

// djinterp
#include "../../c/ftp/ftp.h"  // the C foundation and client
#include "./ftp_client.hpp"   // the C++ client

#endif  // DJINTERP_NET_FTP_HPP
