/*******************************************************************************
* djinterp [c][net]                                                       sftp.h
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
*   None of its own: the SSH session's (ssh.h).
*
* CONFIGURATION
* -------------
*   None of its own: cfg_sftp.h's reach sftp_common.h, and both modules compile
* to nothing where D_INTERNAL_NET_HAS_INT64 is 0.
*
*
* path:      /inc/djinterp/modules/net/c/sftp/sftp.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.27
*                                                            revised: 2026.12.05
*******************************************************************************/

#ifndef DJINTERP_C_NET_SFTP_H
#define DJINTERP_C_NET_SFTP_H 1

// djinterp
#include "./sftp_common.h"  // codec, attributes, errors
#include "./sftp_client.h"  // the client


#endif  // DJINTERP_C_NET_SFTP_H
