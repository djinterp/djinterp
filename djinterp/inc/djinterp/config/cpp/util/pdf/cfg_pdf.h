/*******************************************************************************
* djinterp [utility]                                                   cfg_pdf.h
*
*   Build-time defaults for the C++ PDF writer's built-in backend: whether it
* compresses its streams, and how hard. The knobs are the C writer's, in
* config/c/util/pdf/cfg_pdf.h, which this header includes: one knob for both
* tiers, so that the two write the same file. Each is a default only: a
* document's compression setting (DPdfCompression, through
* DPdfDocument::compression or DPdfOptions::compression) overrides it for that
* document.
*
*   targets:  cpp/util/pdf/pdf_backend.hpp, pdf_builtin_backend.hpp,
*             pdf_document.hpp
*             -> D_INTERNAL_PDF_COMPRESS, D_INTERNAL_PDF_COMPRESS_LEVEL,
*                D_INTERNAL_PDF_COMPRESS_VIRTUAL
*   requires: config/c/util/pdf/cfg_pdf.h
*
*   One knob is the C++ writer's own: D_CFG_PDF_COMPRESS_VIRTUAL, whether
* DPdfBackend declares set_compression and set_compression_level virtual, so
* that every backend hears them. Off, neither is in the interface and costs
* no virtual call: a document still sets both, at run time, on the built-in
* backend it owns, and a backend it borrows writes as it would.
*
* HOW TO USE
* ----------
*   Define a knob before the first djinterp header, or on the compiler's
* command line, for the whole program: -DD_CFG_PDF_COMPRESS=0 writes every
* PDF's streams raw, in C and C++, unless a document asks otherwise;
* -DD_CFG_PDF_COMPRESS_VIRTUAL=0 takes the two setters out of DPdfBackend.
*
* OPTIONS
* -------
*   DPdfDocument's set_compression and set_compression_level, per document;
* DPdfTemplate's and DPdfOptions' compression and compression_level carry them
* to the document they make. Whether the setters are virtual is fixed when the
* program compiles.
*
* CONFIGURATION
* -------------
*   D_CFG_PDF_COMPRESS, 0 or 1 (1); D_CFG_PDF_COMPRESS_LEVEL, 1 to 9 (9): see
* config/c/util/pdf/cfg_pdf.h. D_CFG_PDF_COMPRESS_VIRTUAL, 0 or 1 (1).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/cpp/util/pdf/cfg_pdf.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  The backend interface
         1.  D_CFG_PDF_COMPRESS_VIRTUAL
2.  VALIDATION
    ----------
    1.  Literals
3.  RESOLVED VALUES
    ---------------
    1.  Effective values
         1.  D_INTERNAL_PDF_COMPRESS_VIRTUAL
*/

#ifndef DJINTERP_CONFIG_CPP_UTIL_PDF_CFG_PDF_H
#define DJINTERP_CONFIG_CPP_UTIL_PDF_CFG_PDF_H 1

// djinterp
#include "../../../c/util/pdf/cfg_pdf.h"  // D_CFG_PDF_COMPRESS, _LEVEL and
                                          // D_INTERNAL_PDF_COMPRESS, _LEVEL


//==============================================================================
// 1.  KNOBS
//==============================================================================

// 1.1    The backend interface
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_PDF_COMPRESS_VIRTUAL
//   knob: 1 (the default) declares DPdfBackend's set_compression and
// set_compression_level virtual, so a document passes both to whatever
// backend it draws through, an adapter's too. 0 leaves both out of the
// interface, for a program that sets them only on the built-in backend: no
// virtual call and no slot for either. A document that owns its built-in
// backend still sets both at run time, by a direct call; on a borrowed
// backend set_compression does nothing and set_compression_level returns
// false. The built-in backend keeps both as members of its own.
#ifndef D_CFG_PDF_COMPRESS_VIRTUAL
    #define D_CFG_PDF_COMPRESS_VIRTUAL D_CFG_ON
#endif  // D_CFG_PDF_COMPRESS_VIRTUAL


//==============================================================================
// 2.  VALIDATION
//==============================================================================

// 2.1    Literals
//------------------------------------------------------------------------------
#if ( (D_CFG_NORM(D_CFG_PDF_COMPRESS_VIRTUAL) != 0) &&                        \
      (D_CFG_NORM(D_CFG_PDF_COMPRESS_VIRTUAL) != 1) )
    #error "D_CFG_PDF_COMPRESS_VIRTUAL must be 0 or 1"
#endif


//==============================================================================
// 3.  RESOLVED VALUES
//==============================================================================

// 3.1    Effective values
//------------------------------------------------------------------------------
// 3.1.1
// D_INTERNAL_PDF_COMPRESS_VIRTUAL
//   resolved: 1 when DPdfBackend declares the two setters virtual.
#define D_INTERNAL_PDF_COMPRESS_VIRTUAL                                       \
    D_CFG_IS_ON(D_CFG_PDF_COMPRESS_VIRTUAL)


#endif  // DJINTERP_CONFIG_CPP_UTIL_PDF_CFG_PDF_H
