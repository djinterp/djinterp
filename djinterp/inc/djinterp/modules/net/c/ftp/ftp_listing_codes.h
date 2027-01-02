/*******************************************************************************
* djinterp [net]                                             ftp_listing_codes.h
*
* The values of ftp_listing.h's dj_ftp_entry_known, as #defines. Each value is
* defined and commented here and nowhere else: ftp_listing.h's enum takes its
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ftp/ftp_listing_codes.h"
*     if (value == D_FTP_ENTRY_KNOWN_NONE_V)
*         ...
*   or include ftp_listing.h, which includes this file.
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
* path:      /inc/djinterp/modules/net/c/ftp/ftp_listing_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.30
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_ftp_entry_known
    ------------------
    1.  D_FTP_ENTRY_KNOWN_NONE_V
    2.  D_FTP_ENTRY_KNOWN_SIZE_V
    3.  D_FTP_ENTRY_KNOWN_MODIFIED_V
    4.  D_FTP_ENTRY_KNOWN_TIME_V
    5.  D_FTP_ENTRY_KNOWN_UTC_V
    6.  D_FTP_ENTRY_KNOWN_MODE_V
    7.  D_FTP_ENTRY_KNOWN_OWNER_V
    8.  D_FTP_ENTRY_KNOWN_GROUP_V
    9.  D_FTP_ENTRY_KNOWN_UNIQUE_V
    10. D_FTP_ENTRY_KNOWN_PERMISSIONS_V
    11. D_FTP_ENTRY_KNOWN_LINK_TARGET_V
*/

#ifndef DJINTERP_C_NET_FTP_LISTING_CODES_H
#define DJINTERP_C_NET_FTP_LISTING_CODES_H 1


//==============================================================================
// 1.  dj_ftp_entry_known
//==============================================================================
// dj_ftp_entry_known's values (ftp_listing.h, 1.1.2).

// 1.1
// D_FTP_ENTRY_KNOWN_NONE_V
//   value: the line supplied no field.
#define D_FTP_ENTRY_KNOWN_NONE_V         0

// 1.2
// D_FTP_ENTRY_KNOWN_SIZE_V
//   value: size.
#define D_FTP_ENTRY_KNOWN_SIZE_V         0x0001

// 1.3
// D_FTP_ENTRY_KNOWN_MODIFIED_V
//   value: modified: its date.
#define D_FTP_ENTRY_KNOWN_MODIFIED_V     0x0002

// 1.4
// D_FTP_ENTRY_KNOWN_TIME_V
//   value: modified: its time of day.
#define D_FTP_ENTRY_KNOWN_TIME_V         0x0004

// 1.5
// D_FTP_ENTRY_KNOWN_UTC_V
//   value: modified is UTC, not local.
#define D_FTP_ENTRY_KNOWN_UTC_V          0x0008

// 1.6
// D_FTP_ENTRY_KNOWN_MODE_V
//   value: mode.
#define D_FTP_ENTRY_KNOWN_MODE_V         0x0010

// 1.7
// D_FTP_ENTRY_KNOWN_OWNER_V
//   value: owner.
#define D_FTP_ENTRY_KNOWN_OWNER_V        0x0020

// 1.8
// D_FTP_ENTRY_KNOWN_GROUP_V
//   value: group.
#define D_FTP_ENTRY_KNOWN_GROUP_V        0x0040

// 1.9
// D_FTP_ENTRY_KNOWN_UNIQUE_V
//   value: unique.
#define D_FTP_ENTRY_KNOWN_UNIQUE_V       0x0080

// 1.10
// D_FTP_ENTRY_KNOWN_PERMISSIONS_V
//   value: permissions.
#define D_FTP_ENTRY_KNOWN_PERMISSIONS_V  0x0100

// 1.11
// D_FTP_ENTRY_KNOWN_LINK_TARGET_V
//   value: link_target.
#define D_FTP_ENTRY_KNOWN_LINK_TARGET_V  0x0200


#endif  // DJINTERP_C_NET_FTP_LISTING_CODES_H
