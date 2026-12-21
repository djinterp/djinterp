/*******************************************************************************
* djinterp [utility]                                pdf_builtin_writer_options.h
*
* The built-in PDF backend's options: how one backend writes its streams,
* which a caller fills in from their defaults and hands to d_pdf_builtin_init
* (pdf_builtin_writer.h).
*   COMPRESSION. A stream is written with FlateDecode, where the build has
* zlib, or raw; BY_DEFAULT leaves it to D_CFG_PDF_COMPRESS. The values are
* the C++ DPdfCompression's, in the same order, so a suite holds the two
* writers to one file.
*   THE LEVEL. zlib's, 1 to 9; 0 takes D_CFG_PDF_COMPRESS_LEVEL's. A zeroed
* set of options, as d_pdf_builtin_options_init's, follows the knobs.
*
* HOW TO USE
* ----------
*     struct dj_pdf_builtin_options options;
*     options             = d_pdf_builtin_options_init();
*     options.compression = D_PDF_COMPRESSION_NONE;
*   then hand them to d_pdf_builtin_init; d_pdf_builtin_options_valid says
* whether a set read from elsewhere is one the backend takes.
*
* OPTIONS
* -------
*   struct dj_pdf_builtin_options: compression, an enum dj_pdf_compression,
* and level. d_pdf_builtin_set_compression changes both later; through the
* facade, d_pdf_document_set_compression and _level change one each.
*
* CONFIGURATION
* -------------
*   D_CFG_PDF_COMPRESS, whether streams are compressed by default, and
* D_CFG_PDF_COMPRESS_LEVEL, how hard; both are in config/c/util/pdf/cfg_pdf.h.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/pdf/pdf_builtin_writer_options.h
* link(s):   ch-pdf.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  dj_pdf_compression
2.  TYPES
    -----
    1.  dj_pdf_builtin_options
3.  OPTIONS
    -------
    1.  d_pdf_builtin_options_init
    2.  d_pdf_builtin_options_valid
4.  LAYOUT ASSERTIONS
    -----------------
*/

#ifndef DJINTERP_C_UTIL_PDF_BUILTIN_WRITER_OPTIONS_H
#define DJINTERP_C_UTIL_PDF_BUILTIN_WRITER_OPTIONS_H 1

// djinterp
#include "../../djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    dj_pdf_compression
//------------------------------------------------------------------------------
// dj_pdf_compression
//   enum: how the backend writes its streams. Values are the C++ enum's,
// DPdfCompression, in the same order. BY_DEFAULT follows D_CFG_PDF_COMPRESS;
// FLATE writes each stream with FlateDecode, where the build has zlib; NONE
// writes each raw, as for a diff.
enum dj_pdf_compression
{
    D_PDF_COMPRESSION_BY_DEFAULT = 0,
    D_PDF_COMPRESSION_FLATE      = 1,
    D_PDF_COMPRESSION_NONE       = 2,

    D_PDF_COMPRESSION_COUNT      = 3
};


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    dj_pdf_builtin_options
//------------------------------------------------------------------------------
// dj_pdf_builtin_options
//   struct: one backend's settings. A zeroed struct, or
// d_pdf_builtin_options_init's, follows the knobs.
struct dj_pdf_builtin_options
{
    int32_t compression;            // enum dj_pdf_compression
    int32_t level;                  // Flate's, 1 to 9; 0 takes the knob's
};


//==============================================================================
// 3.  OPTIONS
//==============================================================================

// 3.1    d_pdf_builtin_options_init
//------------------------------------------------------------------------------
/**
 * @brief The built-in writer's default options: the build's compression, at the
 *        default level.
 *
 * @return the options.
 */
struct dj_pdf_builtin_options
d_pdf_builtin_options_init(void);

// 3.2    d_pdf_builtin_options_valid
//------------------------------------------------------------------------------
/**
 * @brief Checks a set of options: a compression of the enum, and a level of
 *        0 to 9.
 * @param[in] _options  the options; NULL is the default set, and valid.
 * @return 1 when valid, else 0.
 */
int32_t
d_pdf_builtin_options_valid(
    const struct dj_pdf_builtin_options* _options
);


//==============================================================================
// 4.  LAYOUT ASSERTIONS
//==============================================================================

D_STATIC_ASSERT(D_PDF_COMPRESSION_BY_DEFAULT == 0,
                "a zeroed set of options must follow the knobs");

D_STATIC_ASSERT(D_PDF_COMPRESSION_COUNT == 3,
                "a compression was added - extend d_pdf_builtin_compressing "
                "and the C++ DPdfCompression");

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_PDF_BUILTIN_WRITER_OPTIONS_H
