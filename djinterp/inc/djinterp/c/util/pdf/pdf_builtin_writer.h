/*******************************************************************************
* djinterp [utility]                                        pdf_builtin_writer.h
*
* The built-in PDF backend: a struct dj_pdf_backend that writes PDF 1.4 with the
* standard-14 fonts, through the facade or on its own.
*   It is the C++ DBuiltinPdfBackend in C, and writes the same file. Text,
* lines, rectangles, paths, graphics state, raster images (gray, RGB, and RGBA
* composited over white) and the information dictionary; no embedded fonts,
* outlines, annotations or encryption, which its capabilities say. The objects,
* their order and their bytes are the C++ writer's, call for call, and a suite
* compares the two, raw and compressed, with the creation date, the one field
* that is the clock's, masked.
*
*   The caller owns the context. d_pdf_builtin_init fills a table over a struct
* dj_pdf_builtin the caller holds, on the stack or anywhere; the backend
* allocates only what a document records, and d_pdf_builtin_dispose frees that.
* The table's destroy slot calls d_pdf_builtin_dispose, and the facade calls it
* only where the caller sets owns_context. The members are the backend's: a
* caller reads none of them.
*
*   What is drawn is copied. Text, a path's segments and an image's samples are
* copied when they are drawn, as the C++ writer copies its strings and images,
* so a caller's arrays need live only for the call. A copy that cannot be
* allocated fails the call, and the document keeps what it held.
*
*   Streams are flatedecode unless told otherwise. A page's content is
* compressed as it is; an image's samples go through PNG's predictors, a filter
* chosen for each row, then Flate. The knobs, D_CFG_PDF_COMPRESS and
* D_CFG_PDF_COMPRESS_LEVEL (config/c/util/pdf/cfg_pdf.h, which the C++ writer's
* knob header includes), are the defaults; struct dj_pdf_builtin_options says
* otherwise for one backend, at init or through d_pdf_builtin_set_compression,
* and the table's set_compression and set_compression_level slots, which the
* facade's d_pdf_document_set_compression and _level call, change it as the
* C++ writer's do: a compression it does not know is raw, and a level outside
* 0 to 9 is refused. A build without zlib writes every stream raw, and
* d_pdf_builtin_compressing says so.
*
*   The document is written whole. save, save_to and d_pdf_builtin_write each
* build the file in memory, as the C++ writer does, and then write it: to a path
* through c/filesys, to a struct dj_ostream, or to the caller.
*
* HOW TO USE
* ----------
*   Keep a struct dj_pdf_builtin and a struct dj_pdf_backend for as long as the
* document, and fill both with d_pdf_builtin_init; then draw through the facade,
* d_pdf_document_init over the table. Save with d_pdf_document_save or
* d_pdf_document_save_to, or take the bytes with d_pdf_builtin_write, and
* release the writer with d_pdf_builtin_dispose.
*
* OPTIONS
* -------
*   struct dj_pdf_builtin_options, from d_pdf_builtin_options_init: the
* compression, D_PDF_COMPRESSION_BY_DEFAULT, D_PDF_COMPRESSION_FLATE or
* D_PDF_COMPRESSION_NONE, and the zlib level, 0 for the build's.
* d_pdf_builtin_set_compression changes both later; through the facade,
* d_pdf_document_set_compression and _level change one each.
*
* CONFIGURATION
* -------------
*   D_CFG_PDF_COMPRESS, whether streams are compressed by default, and
* D_CFG_PDF_COMPRESS_LEVEL, how hard; both are in config/c/util/pdf/cfg_pdf.h.
*
*
* path:      /inc/djinterp/c/util/pdf/pdf_builtin_writer.h
* link(s):   ch-pdf.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
2.  LIFECYCLE
    ---------
3.  COMPRESSION
    -----------
4.  OUTPUT
    ------
5.  LAYOUT ASSERTIONS
    -----------------
*/

#ifndef DJINTERP_C_UTIL_PDF_BUILTIN_WRITER_H
#define DJINTERP_C_UTIL_PDF_BUILTIN_WRITER_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"                      // framework root
#include "../../../config/c/util/pdf/cfg_pdf.h"  // D_CFG_PDF_COMPRESS,
                                                 // _LEVEL
#include "./pdf_document.h"                      // dj_pdf_backend
#include "./pdf_primitives.h"                    // dj_pdf_size
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN

// dj_pdf_compression
//   type: how the backend writes its streams. Values are the C++ enum's,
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

// dj_pdf_builtin_options
//   type: one backend's settings. A zeroed struct, or
// d_pdf_builtin_options_init's, follows the knobs.
struct dj_pdf_builtin_options
{
    int32_t compression;            // enum dj_pdf_compression
    int32_t level;                  // Flate's, 1 to 9; 0 takes the knob's
};

// dj_pdf_builtin_page
//   struct: a page's size and its operations, in order. Its layout is
// private to the backend.
struct dj_pdf_builtin_page;

// dj_pdf_builtin_meta
//   struct: one information key and its value. Its layout is private to the
// backend.
struct dj_pdf_builtin_meta;

// dj_pdf_builtin_image
//   struct: an image as drawn, its samples copied. Its layout is private to
// the backend.
struct dj_pdf_builtin_image;

// dj_pdf_builtin
//   type: the backend's context: its settings and the document it records.
// The caller owns the struct; the backend owns what its members point at.
struct dj_pdf_builtin
{
    struct dj_pdf_builtin_options options;
    struct dj_pdf_builtin_page*   pages;
    size_t                        page_count;
    size_t                        page_capacity;
    struct dj_pdf_builtin_meta*   meta;
    size_t                        meta_count;
    size_t                        meta_capacity;
    struct dj_pdf_builtin_image*  images;
    size_t                        image_count;
    size_t                        image_capacity;
    int32_t                       open;
    int32_t                       page_open;
};


//==============================================================================
// 1.  OPTIONS
//==============================================================================

/**
 * @brief The built-in writer's default options: the build's compression, at the
 *        default level.
 *
 * @return the options.
 */
struct dj_pdf_builtin_options
d_pdf_builtin_options_init(void);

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
// 2.  LIFECYCLE
//==============================================================================

/**
 * @brief Makes _context an empty backend with _options, and fills _backend
 *        with its table: every slot, size set, owns_context 0.
 * @param[out] _backend  the table to fill; not NULL.
 * @param[out] _context  the context; not NULL. Its previous contents are
 *                       not read.
 * @param[in]  _options  the settings; NULL for the knobs'.
 * @return 1 on success; 0, filling nothing, for a NULL argument or options
 *         d_pdf_builtin_options_valid refuses.
 */
int32_t
d_pdf_builtin_init(
    struct dj_pdf_backend*               _backend,
    struct dj_pdf_builtin*               _context,
    const struct dj_pdf_builtin_options* _options
);

/**
 * @brief Frees what the context's document holds and leaves it empty, with
 *        its options; the struct itself is the caller's. The table's destroy
 *        slot calls this.
 * @param[in,out] _context  the context; NULL does nothing.
 */
void
d_pdf_builtin_dispose(
    struct dj_pdf_builtin* _context
);


//==============================================================================
// 3.  COMPRESSION
//==============================================================================

/**
 * @brief Sets how the next document written is compressed.
 * @param[in,out] _context      the context.
 * @param[in]     _compression  an enum dj_pdf_compression.
 * @param[in]     _level        1 to 9; 0 takes D_CFG_PDF_COMPRESS_LEVEL.
 * @return 1 on success; 0, changing nothing, for a NULL context or a value
 *         out of range.
 */
int32_t
d_pdf_builtin_set_compression(
    struct dj_pdf_builtin* _context,
    int32_t                _compression,
    int32_t                _level
);

/**
 * @brief Whether the document's streams are written with FlateDecode.
 *
 * @param[in] _context  the context; NULL is allowed.
 * @return 1 when the options ask for it, or leave it to the knob and the knob
 *         does, and the build has zlib; else 0.
 */
int32_t
d_pdf_builtin_compressing(
    const struct dj_pdf_builtin* _context
);

/**
 * @brief The Flate level the document's streams are written at.
 *
 * @param[in] _context  the context; NULL is allowed.
 * @return the options' level, or D_CFG_PDF_COMPRESS_LEVEL's where they give 0
 *         or there are none.
 */
int32_t
d_pdf_builtin_level(
    const struct dj_pdf_builtin* _context
);


//==============================================================================
// 4.  OUTPUT
//==============================================================================

/**
 * @brief The document's bytes, as save writes them: the C++ serialize.
 * @param[in]  _context  the context.
 * @param[out] _out      receives the bytes, terminated past the last for a
 *                       caller that prints them; the caller frees them.
 * @param[out] _length   receives their count, without the terminator.
 * @return 1 on success; 0, with *_out NULL, for a NULL argument or no
 *         memory.
 */
int32_t
d_pdf_builtin_write(
    const struct dj_pdf_builtin* _context,
    char**                       _out,
    size_t*                      _length
);


//==============================================================================
// 5.  LAYOUT ASSERTIONS
//==============================================================================

D_STATIC_ASSERT(D_PDF_COMPRESSION_BY_DEFAULT == 0,
                "a zeroed set of options must follow the knobs");

D_STATIC_ASSERT(D_PDF_COMPRESSION_COUNT == 3,
                "a compression was added - extend d_pdf_builtin_compressing "
                "and the C++ DPdfCompression");

D_EXTERN_C_END

#endif  // DJINTERP_C_UTIL_PDF_BUILTIN_WRITER_H
