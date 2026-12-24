/*******************************************************************************
* djinterp [test.output]                                        test_packaging.h
*
* DTest's packaging, on the framework's packaging vocabulary, for C.
*   The C face of test_packaging.hpp: the one path a run's documents take to
* a sink, through a document bundle (document_bundle.h) and output packaging
* (output_packaging.h), loose, compressed or in one container.
*
*   No bridge, on purpose. The C++ face keeps typed enums of its own for
* packing, codecs and containers, as part of its option set, and switches
* each to the facades' ids, as DTestArchiveFormat orders `tar_gz` and `gz`
* the other way round from format_id. The C face has no such enums: it takes
* the library's own values, enum dj_pack_mode, enum dj_codec_id and enum
* dj_format_id, so there is nothing to convert and nothing to drift. DTest's
* knobs (cfg_test_output.h) speak the same numbers, and
* d_test_report_packaging_init reads them.
*
*   The producers are the caller's: d_test_report_render_pdf_table for PDF,
* or any dj_doc_producer_fn. Keeping them out of this header keeps the
* packaging off the PDF engine.
*
* HOW TO USE
* ----------
*     struct dj_test_report_document_source docs[1];
*     docs[0].format  = D_DOC_FORMAT_PDF;
*     docs[0].produce = &my_pdf_producer;
*     docs[0].context = &report;
*     d_test_report_emit_to_disk("report", docs, 1u,
*                                D_PACK_MODE_ARCHIVE, D_CODEC_ID_GZIP,
*                                D_FORMAT_ID_ZIP, NULL, NULL);
*
* OPTIONS
* -------
*   How to pack, the codec and the container, each call's.
*
* CONFIGURATION
* -------------
*   modules/test/config/c/cfg_test_output.h: d_test_report_packaging_init's
* defaults (D_CFG_TEST_OUTPUT_PACK, _CODEC, _FORMAT, _STORE_ONLY, _LEVEL).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/output/test_packaging.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE DEFAULTS
    ------------
2.  A RUN'S DOCUMENTS
    -----------------
    1.  dj_test_report_document_source
    2.  d_test_report_bundle
3.  EMITTING A REPORT
    -----------------
*/

#ifndef DJINTERP_C_TEST_OUTPUT_TEST_PACKAGING_H
#define DJINTERP_C_TEST_OUTPUT_TEST_PACKAGING_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../../../../c/dstring.h"   // dj_string
#include "../../../../c/util/document/document_bundle.h"   // dj_doc_bundle
#include "../../../../c/util/output/output_packaging.h"    // dj_output_config
#include "../../../../c/util/archive/archive_common.h"  // dj_format_id
#include "../../../../c/util/compress/compress_common.h"  // dj_codec_id
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE DEFAULTS
//==============================================================================

/**
 * @brief Gives the packaging a DTest report takes by default: the library's
 *        configuration, with DTest's knobs over it, the container named
 *        "report".
 *
 * @return the configuration.
 */
struct dj_output_config
d_test_report_packaging_init(
    void
);


//==============================================================================
// 2.  A RUN'S DOCUMENTS
//==============================================================================

// 2.1    dj_test_report_document_source
//------------------------------------------------------------------------------
// dj_test_report_document_source
//   struct: one of a run's documents: its format, an enum dj_doc_format, and
// what makes its bytes, with what that is given. They are made lazily, so a
// set may hold every format a run might write and only those packed are
// ever rendered.
struct dj_test_report_document_source
{
    int32_t            format;   // an enum dj_doc_format
    dj_doc_producer_fn produce;  // makes its bytes
    void*              context;  // what produce is given
};

// 2.2    d_test_report_bundle
//------------------------------------------------------------------------------
/**
 * @brief Gathers a run's documents into a bundle: each entry takes the
 *        documents' name and its format's extension, so a bundle and a bare
 *        write agree on what a file is called.
 *
 * @warning Allocates.
 *
 * @param[in]  _base_name  the documents' name; `NULL` is "".
 * @param[in]  _documents  the documents; may be `NULL` when `_count` is 0.
 * @param[in]  _count      how many.
 * @param[out] _bundle     the bundle, started here; the caller frees it.
 * @return `false` when `_bundle` is `NULL`, a document has no producer, or
 *         memory could not be had; the bundle then holds what was added.
 */
bool
d_test_report_bundle(
    const char*                                  _base_name,
    const struct dj_test_report_document_source* _documents,
    size_t                                       _count,
    struct dj_doc_bundle*                        _bundle
);


//==============================================================================
// 3.  EMITTING A REPORT
//==============================================================================

/**
 * @brief Gathers a run's documents, packs them as asked, and writes them
 *        where `_path` says.
 *
 * @warning Allocates.
 *
 * @param[in] _base_name  the documents' name, and the container's.
 * @param[in] _documents  the documents.
 * @param[in] _count      how many.
 * @param[in] _pack       how to pack: an enum dj_pack_mode.
 * @param[in] _codec      the codec, for compress.
 * @param[in] _format     the container, for archive.
 * @param[in] _path       turns each file's name into its path; `NULL` for
 *                        the name itself.
 * @param[in] _context    what `_path` is given.
 * @return `true` when every file was written.
 */
bool
d_test_report_emit_to_disk(
    const char*                                  _base_name,
    const struct dj_test_report_document_source* _documents,
    size_t                                       _count,
    int32_t                                      _pack,
    enum dj_codec_id                             _codec,
    enum dj_format_id                            _format,
    dj_output_path_fn                            _path,
    void*                                        _context
);

/**
 * @brief Gathers a run's documents, packs them as asked, and appends every
 *        packed payload to `_out`: what a test of the emit path wants, and
 *        what an embedder sending the report elsewhere than a file wants.
 *
 * @warning Allocates.
 *
 * @param[in]     _base_name  the documents' name, and the container's.
 * @param[in]     _documents  the documents.
 * @param[in]     _count      how many.
 * @param[in]     _pack       how to pack: an enum dj_pack_mode.
 * @param[in]     _codec      the codec, for compress.
 * @param[in]     _format     the container, for archive.
 * @param[in,out] _out        the payloads, appended.
 * @return `true` when every payload was written.
 */
bool
d_test_report_emit_to_buffer(
    const char*                                  _base_name,
    const struct dj_test_report_document_source* _documents,
    size_t                                       _count,
    int32_t                                      _pack,
    enum dj_codec_id                             _codec,
    enum dj_format_id                            _format,
    struct dj_string*                            _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_OUTPUT_TEST_PACKAGING_H
