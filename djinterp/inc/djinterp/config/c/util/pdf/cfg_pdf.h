/*******************************************************************************
* djinterp [utility]                                                   cfg_pdf.h
*
* Build-time defaults for the PDF writer's built-in backend, in both tiers:
* whether it compresses its streams, and how hard.
*   Each is a default only: a document's own setting overrides it for that
* document.
*
*   targets:  c/util/pdf/pdf_builtin_writer.h
*             cpp/util/pdf/pdf_builtin_backend.hpp
*             -> D_INTERNAL_PDF_COMPRESS, D_INTERNAL_PDF_COMPRESS_LEVEL
*   requires: cfg_common.h
*
*   One knob for both tiers. The C++ header config/cpp/util/pdf/cfg_pdf.h
* includes this one, so a build that sets D_CFG_PDF_COMPRESS sets it for the C
* writer and the C++ writer at once, and the two write the same file.
*
* HOW TO USE
* ----------
*   Define a knob before the first djinterp header, or on the compiler's command
* line, for the whole program: -DD_CFG_PDF_COMPRESS=0 writes every PDF's streams
* raw unless a document asks otherwise.
*
* OPTIONS
* -------
*   A document's own setting wins over the knob. In C, struct
* dj_pdf_builtin_options's compression and level, at d_pdf_builtin_init or
* through d_pdf_builtin_set_compression. In C++, DPdfDocument's set_compression
* and set_compression_level, DPdfTemplate's compression and compression_level,
* and DPdfOptions' compression and compression_level. A compression is
* by_default, flate or none; a level is 1 to 9, or 0 for the knob's.
*
* CONFIGURATION
* -------------
*   D_CFG_PDF_COMPRESS, 0 or 1 (1); D_CFG_PDF_COMPRESS_LEVEL, 1 to 9 (9).
* FlateDecode also needs zlib in the build, as the compress kernel finds it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/c/util/pdf/cfg_pdf.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  Defaults
         1.  D_CFG_PDF_COMPRESS
         2.  D_CFG_PDF_COMPRESS_LEVEL
2.  VALIDATION
    ----------
    1.  Literals and ranges
3.  RESOLVED VALUES
    ---------------
    1.  Effective values
         1.  D_INTERNAL_PDF_COMPRESS
         2.  D_INTERNAL_PDF_COMPRESS_LEVEL
*/

#ifndef DJINTERP_CONFIG_C_UTIL_PDF_CFG_PDF_H
#define DJINTERP_CONFIG_C_UTIL_PDF_CFG_PDF_H 1

// djinterp
#include "../../../cfg_common.h"  // the root, first: D_CFG_IS_ON, D_CFG_NORM


//==============================================================================
// 1.  KNOBS
//==============================================================================

// 1.1    Defaults
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_PDF_COMPRESS
//   knob: 1 (the default) writes every stream with FlateDecode: a page's
// content as it is, an image's samples after PNG's predictors, a filter
// chosen for each row. 0 writes every stream raw, as the backend did before
// it compressed. Where the build has no zlib, streams are raw whatever this
// says, and the backend's capabilities say so.
#ifndef D_CFG_PDF_COMPRESS
    #define D_CFG_PDF_COMPRESS D_CFG_ON
#endif  // D_CFG_PDF_COMPRESS

// 1.1.2
// D_CFG_PDF_COMPRESS_LEVEL
//   knob: Flate's level for the streams, 1 (fastest) to 9 (smallest). 9 is
// the default: a document's streams are small, and written once.
#ifndef D_CFG_PDF_COMPRESS_LEVEL
    #define D_CFG_PDF_COMPRESS_LEVEL 9
#endif  // D_CFG_PDF_COMPRESS_LEVEL


//==============================================================================
// 2.  VALIDATION
//==============================================================================

// 2.1    Literals and ranges
//------------------------------------------------------------------------------
#if ( (D_CFG_NORM(D_CFG_PDF_COMPRESS) != 0) &&                                \
      (D_CFG_NORM(D_CFG_PDF_COMPRESS) != 1) )
    #error "D_CFG_PDF_COMPRESS must be 0 or 1"
#endif

#if ( (D_CFG_NORM(D_CFG_PDF_COMPRESS_LEVEL) < 1) ||                           \
      (D_CFG_NORM(D_CFG_PDF_COMPRESS_LEVEL) > 9) )
    #error "D_CFG_PDF_COMPRESS_LEVEL must be 1 to 9"
#endif


//==============================================================================
// 3.  RESOLVED VALUES
//==============================================================================

// 3.1    Effective values
//------------------------------------------------------------------------------
// 3.1.1
// D_INTERNAL_PDF_COMPRESS
//   resolved: 1 when a document that names no compression of its own asks for
// FlateDecode.
#define D_INTERNAL_PDF_COMPRESS                                               \
    D_CFG_IS_ON(D_CFG_PDF_COMPRESS)

// 3.1.2
// D_INTERNAL_PDF_COMPRESS_LEVEL
//   resolved: the level as the integer the compress kernel takes.
#define D_INTERNAL_PDF_COMPRESS_LEVEL                                         \
    D_CFG_NORM(D_CFG_PDF_COMPRESS_LEVEL)


#endif  // DJINTERP_CONFIG_C_UTIL_PDF_CFG_PDF_H
