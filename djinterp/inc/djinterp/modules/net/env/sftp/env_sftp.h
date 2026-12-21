/*******************************************************************************
* djinterp [env]                                                      env_sftp.h
*
* SFTP environment detection.
*   What the SFTP client needs to reach a server: SFTP rides the "sftp"
* subsystem of an SSH channel, so it needs an SSH connection, which env_ssh.h
* judges - a usable SSH library and a TCP transport. The codec and client
* contain no OS code of their own, and over any other net.h connection
* (d_sftp_client_open_connection) they need nothing from here at all.
*   Include it after the framework root.
*
* HOW TO USE
* ----------
*   Nothing to call: include it after the framework root, or take it through a
* net header that does, and read its flags with #if. D_ENV_SFTP_CAN_CLIENT says
* whether the SFTP client can reach a server over SSH, and D_ENV_SFTP_HAS_SSH
* whether an SSH connection can be made. Over any other net.h connection the
* client needs nothing from it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Define any flag before this header is read, with -D or in a prefix header,
* and it is taken as given; otherwise each is detected from env_ssh.h's answers.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/env/sftp/env_sftp.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PREREQUISITES
    -------------
    1.  Layers
         1.  D_ENV_SFTP_HAS_SSH
2.  CAPABILITIES
    ------------
    1.  Summaries
         1.  D_ENV_SFTP_CAN_CLIENT
*/

#ifndef DJINTERP_ENV_NET_SFTP_ENV_SFTP_H
#define DJINTERP_ENV_NET_SFTP_ENV_SFTP_H 1

// djinterp
#include "../ssh/env_ssh.h"  // D_ENV_SSH_AVAILABLE


//==============================================================================
// 1.  PREREQUISITES
//==============================================================================
// each is #ifndef-guarded, so a value defined earlier wins.

// 1.1    Layers
//------------------------------------------------------------------------------
// 1.1.1
// D_ENV_SFTP_HAS_SSH
//   flag: 1 when an SSH connection can be made here, as env_ssh.h judges it:
// a usable library - libssh2, libssh, or wolfSSH - and a TCP transport.
#ifndef D_ENV_SFTP_HAS_SSH
    #if D_ENV_SSH_AVAILABLE
        #define D_ENV_SFTP_HAS_SSH 1
    #else
        #define D_ENV_SFTP_HAS_SSH 0
    #endif
#endif  // D_ENV_SFTP_HAS_SSH


//==============================================================================
// 2.  CAPABILITIES
//==============================================================================
// what the prerequisites add up to. Each is #ifndef-guarded.

// 2.1    Summaries
//------------------------------------------------------------------------------
// 2.1.1
// D_ENV_SFTP_CAN_CLIENT
//   flag: 1 when the SFTP client can reach a server here over SSH.
#ifndef D_ENV_SFTP_CAN_CLIENT
    #define D_ENV_SFTP_CAN_CLIENT D_ENV_SFTP_HAS_SSH
#endif  // D_ENV_SFTP_CAN_CLIENT


#endif  // DJINTERP_ENV_NET_SFTP_ENV_SFTP_H
