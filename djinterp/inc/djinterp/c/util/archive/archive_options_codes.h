/*******************************************************************************
* djinterp [utility]                                     archive_options_codes.h
*
* The values of archive_options.h's enum, as #defines: dj_zip_method. Each value
* is defined and commented here and nowhere else: archive_options.h's enum takes
* its values from these names. This file includes nothing and defines nothing
* but these names, each ending in _V, so a program can take every value without
* the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/c/util/archive/archive_options_codes.h"
*
*     if (method == D_ZIP_METHOD_DEFLATE_V)
*     {
*         ...
*     }
*
*   or include archive_options.h, which includes this file.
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
* path:      /inc/djinterp/c/util/archive/archive_options_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_zip_method
    -------------
    1.  D_ZIP_METHOD_STORE_V
    2.  D_ZIP_METHOD_DEFLATE_V
    3.  D_ZIP_METHOD_BZIP2_V
    4.  D_ZIP_METHOD_LZMA_V
    5.  D_ZIP_METHOD_ZSTD_V
    6.  D_ZIP_METHOD_XZ_V
*/

#ifndef DJINTERP_C_UTIL_ARCHIVE_OPTIONS_CODES_H
#define DJINTERP_C_UTIL_ARCHIVE_OPTIONS_CODES_H 1


//==============================================================================
// 1.  dj_zip_method
//==============================================================================
// dj_zip_method's values (archive_options.h, 1). The ZIP specification's
// compression methods (PKWARE's APPNOTE.TXT, 4.4.5), as a local header carries
// them.

// 1.1
// D_ZIP_METHOD_STORE_V
//   value: stored, no compression (APPNOTE.TXT, 4.4.5).
#define D_ZIP_METHOD_STORE_V    0

// 1.2
// D_ZIP_METHOD_DEFLATE_V
//   value: Deflated (APPNOTE.TXT, 4.4.5; RFC 1951).
#define D_ZIP_METHOD_DEFLATE_V  8

// 1.3
// D_ZIP_METHOD_BZIP2_V
//   value: BZIP2 (APPNOTE.TXT, 4.4.5).
#define D_ZIP_METHOD_BZIP2_V    12

// 1.4
// D_ZIP_METHOD_LZMA_V
//   value: LZMA (APPNOTE.TXT, 4.4.5): named to be reported; neither the writer
// nor the reader handles it.
#define D_ZIP_METHOD_LZMA_V     14

// 1.5
// D_ZIP_METHOD_ZSTD_V
//   value: Zstandard (APPNOTE.TXT, 4.4.5; RFC 8878).
#define D_ZIP_METHOD_ZSTD_V     93

// 1.6
// D_ZIP_METHOD_XZ_V
//   value: XZ (APPNOTE.TXT, 4.4.5).
#define D_ZIP_METHOD_XZ_V       95


#endif  // DJINTERP_C_UTIL_ARCHIVE_OPTIONS_CODES_H
