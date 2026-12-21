/*******************************************************************************
* djinterp [net]                                            ftp_transfer_codes.h
*
* The values of ftp_transfer.h's enums, as #defines: dj_ftp_data_type,
* dj_ftp_format_control, dj_ftp_structure, dj_ftp_transfer_mode. Each value is
* defined and commented here and nowhere else: ftp_transfer.h's enums take their
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ftp/ftp_transfer_codes.h"
*     if (value == D_FTP_TYPE_ASCII_V)
*         ...
*   or include ftp_transfer.h, which includes this file.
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
* path:      /inc/djinterp/modules/net/c/ftp/ftp_transfer_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_ftp_data_type
    ----------------
    1.  D_FTP_TYPE_ASCII_V
    2.  D_FTP_TYPE_EBCDIC_V
    3.  D_FTP_TYPE_IMAGE_V
    4.  D_FTP_TYPE_LOCAL_V
2.  dj_ftp_format_control
    ---------------------
    1.  D_FTP_FORMAT_NONE_V
    2.  D_FTP_FORMAT_NON_PRINT_V
    3.  D_FTP_FORMAT_TELNET_V
    4.  D_FTP_FORMAT_CARRIAGE_CONTROL_V
3.  dj_ftp_structure
    ----------------
    1.  D_FTP_STRUCTURE_FILE_V
    2.  D_FTP_STRUCTURE_RECORD_V
    3.  D_FTP_STRUCTURE_PAGE_V
4.  dj_ftp_transfer_mode
    --------------------
    1.  D_FTP_MODE_STREAM_V
    2.  D_FTP_MODE_BLOCK_V
    3.  D_FTP_MODE_COMPRESSED_V
    4.  D_FTP_MODE_DEFLATE_V
*/

#ifndef DJINTERP_C_NET_FTP_TRANSFER_CODES_H
#define DJINTERP_C_NET_FTP_TRANSFER_CODES_H 1


//==============================================================================
// 1.  dj_ftp_data_type
//==============================================================================
// dj_ftp_data_type's values (ftp_transfer.h, 2.1.1).

// 1.1
// D_FTP_TYPE_ASCII_V
//   value: TYPE A: NVT-ASCII text, CR LF line endings.
#define D_FTP_TYPE_ASCII_V   'A'

// 1.2
// D_FTP_TYPE_EBCDIC_V
//   value: TYPE E: EBCDIC text.
#define D_FTP_TYPE_EBCDIC_V  'E'

// 1.3
// D_FTP_TYPE_IMAGE_V
//   value: TYPE I: binary, byte for byte.
#define D_FTP_TYPE_IMAGE_V   'I'

// 1.4
// D_FTP_TYPE_LOCAL_V
//   value: TYPE L: binary with a stated logical byte size.
#define D_FTP_TYPE_LOCAL_V   'L'


//==============================================================================
// 2.  dj_ftp_format_control
//==============================================================================
// dj_ftp_format_control's values (ftp_transfer.h, 2.1.2).

// 2.1
// D_FTP_FORMAT_NONE_V
//   value: omitted: the server's default.
#define D_FTP_FORMAT_NONE_V              0

// 2.2
// D_FTP_FORMAT_NON_PRINT_V
//   value: N, after TYPE A or E: no vertical format control.
#define D_FTP_FORMAT_NON_PRINT_V         'N'

// 2.3
// D_FTP_FORMAT_TELNET_V
//   value: T, after TYPE A or E: Telnet format effectors.
#define D_FTP_FORMAT_TELNET_V            'T'

// 2.4
// D_FTP_FORMAT_CARRIAGE_CONTROL_V
//   value: C, after TYPE A or E: ASA (FORTRAN) carriage control.
#define D_FTP_FORMAT_CARRIAGE_CONTROL_V  'C'


//==============================================================================
// 3.  dj_ftp_structure
//==============================================================================
// dj_ftp_structure's values (ftp_transfer.h, 2.1.4).

// 3.1
// D_FTP_STRUCTURE_FILE_V
//   value: STRU F: a continuous byte sequence.
#define D_FTP_STRUCTURE_FILE_V    'F'

// 3.2
// D_FTP_STRUCTURE_RECORD_V
//   value: STRU R: a sequence of records.
#define D_FTP_STRUCTURE_RECORD_V  'R'

// 3.3
// D_FTP_STRUCTURE_PAGE_V
//   value: STRU P: indexed pages (TOPS-20).
#define D_FTP_STRUCTURE_PAGE_V    'P'


//==============================================================================
// 4.  dj_ftp_transfer_mode
//==============================================================================
// dj_ftp_transfer_mode's values (ftp_transfer.h, 2.1.5).

// 4.1
// D_FTP_MODE_STREAM_V
//   value: MODE S: bytes as they are; EOF by closing.
#define D_FTP_MODE_STREAM_V      'S'

// 4.2
// D_FTP_MODE_BLOCK_V
//   value: MODE B: headed blocks, with restart markers.
#define D_FTP_MODE_BLOCK_V       'B'

// 4.3
// D_FTP_MODE_COMPRESSED_V
//   value: MODE C: run-length compressed blocks.
#define D_FTP_MODE_COMPRESSED_V  'C'

// 4.4
// D_FTP_MODE_DEFLATE_V
//   value: MODE Z: zlib deflate (a draft, widely deployed).
#define D_FTP_MODE_DEFLATE_V     'Z'


#endif  // DJINTERP_C_NET_FTP_TRANSFER_CODES_H
