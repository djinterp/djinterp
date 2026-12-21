/*******************************************************************************
* djinterp [net]                                                          sftp.h
*
* Umbrella header for SFTP, the SSH File Transfer Protocol.
*   Includes both SFTP modules: sftp_common.h, the version 3 vocabulary and
* codec, and sftp_client.h, the client that speaks it over the "sftp"
* subsystem of an SSH channel. Sessions, host keys, and authentication
* belong to the SSH module (net/ssh/ssh.h), which this builds on.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/sftp/sftp.h"
*   for both SFTP modules; the SSH session they run over is ssh.h's.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The run-time choices are
* the SSH session's (ssh.h).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. cfg_sftp.h's reach sftp_common.h, and
* both modules compile to nothing where D_INTERNAL_NET_HAS_INT64 is 0.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/sftp/sftp.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.27
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_NET_SFTP_H
#define DJINTERP_C_NET_SFTP_H 1

// djinterp
#include "./sftp_common.h"  // codec, attributes, errors
#include "./sftp_client.h"  // the client


#endif  // DJINTERP_C_NET_SFTP_H
