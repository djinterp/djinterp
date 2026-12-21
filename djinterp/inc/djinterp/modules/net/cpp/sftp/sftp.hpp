/*******************************************************************************
* djinterp [net]                                                        sftp.hpp
*
* Umbrella for the SFTP module, in C++.
*   Includes sftp.h, the C codec and client, and sftp_client.hpp, the
* tiered C++ client over it: C++98 and up, with enum classes, deleted
* copies, and noexcept from C++11.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/sftp/sftp.hpp"
*   for the C SFTP modules and the C++ client.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The run-time choices are
* the SSH session's.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. cfg_sftp.h's, through sftp.h, and the
* client compiles to nothing where D_INTERNAL_NET_HAS_INT64 is 0.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/sftp/sftp.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_NET_SFTP_HPP
#define DJINTERP_NET_SFTP_HPP 1

// djinterp
#include "../../c/sftp/sftp.h"  // the C codec and client
#include "./sftp_client.hpp"    // the C++ client


#endif  // DJINTERP_NET_SFTP_HPP
