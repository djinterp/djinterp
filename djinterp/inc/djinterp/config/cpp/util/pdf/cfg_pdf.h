/*******************************************************************************
* djinterp [cpp][utility]                                              cfg_pdf.h
*
*   Build-time defaults for the C++ PDF writer's built-in backend: whether it
* compresses its streams, and how hard. The knobs are the C writer's, in
* config/c/util/pdf/cfg_pdf.h, which this header includes: one knob for both
* tiers, so that the two write the same file. Each is a default only: a
* document's compression setting (DPdfCompression, through
* DPdfDocument::compression or pdf_options::compression) overrides it for
* that document.
*
*   targets:  cpp/util/pdf/pdf_builtin_backend.hpp
*             -> D_INTERNAL_PDF_COMPRESS, D_INTERNAL_PDF_COMPRESS_LEVEL
*   requires: config/c/util/pdf/cfg_pdf.h
*
* HOW TO USE
* ----------
*   Define a knob before the first djinterp header, or on the compiler's
* command line, for the whole program: -DD_CFG_PDF_COMPRESS=0 writes every
* PDF's streams raw, in C and C++, unless a document asks otherwise.
*
* CONFIGURATION
* -------------
*   D_CFG_PDF_COMPRESS, 0 or 1 (1); D_CFG_PDF_COMPRESS_LEVEL, 1 to 9 (9): see
* config/c/util/pdf/cfg_pdf.h.
*
*
* path:      /inc/djinterp/config/cpp/util/pdf/cfg_pdf.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.02
*******************************************************************************/

#ifndef DJINTERP_CONFIG_CPP_UTIL_PDF_CFG_PDF_H
#define DJINTERP_CONFIG_CPP_UTIL_PDF_CFG_PDF_H 1

// djinterp
#include "../../../c/util/pdf/cfg_pdf.h"  // D_CFG_PDF_COMPRESS, _LEVEL and
                                          // D_INTERNAL_PDF_COMPRESS, _LEVEL


#endif  // DJINTERP_CONFIG_CPP_UTIL_PDF_CFG_PDF_H
