/*******************************************************************************
* djinterp [test.output]                                        test_packaging.c
*
* DTest's packaging, for C: test_packaging.h's defaults, bundle and emitters,
* each the C++'s test_packaging.hpp call for call, over the library's own
* values.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/output/test_packaging.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../../inc/djinterp/modules/test/c/output/test_packaging.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/c/util/document/document_format.h"  // d_doc_format_extension
#include "../../../../../../inc/djinterp/c/util/archive/archive_common.h"  // dj_format_id
#include "../../../../../../inc/djinterp/modules/test/config/c/cfg_test_output.h"  // D_INTERNAL_TEST_OUTPUT_*
#include "../../../../../../inc/djinterp/c/util/compress/compress_common.h"  // dj_codec_id
#include "../../../../../../inc/djinterp/c/util/document/document_bundle.h"  // dj_doc_bundle
#include "../../../../../../inc/djinterp/c/dstring.h"  // dj_string
#include "../../../../../../inc/djinterp/c/util/output/output_packaging.h"  // dj_output_config
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL HELPERS
//==============================================================================

/**
 * @brief Gives the configuration a call packs with: the library's own, with
 *        the three choices given and the container named for the documents.
 *
 * @param[in] _base_name  the documents' name.
 * @param[in] _pack       how to pack.
 * @param[in] _codec      the codec.
 * @param[in] _format     the container.
 * @return the configuration.
 */
static
struct dj_output_config
d_internal_test_packaging_config(
    const char*       _base_name,
    int32_t           _pack,
    enum dj_codec_id  _codec,
    enum dj_format_id _format
)
{
    struct dj_output_config config = d_output_config_init();

    config.pack         = _pack;
    config.codec        = _codec;
    config.format       = _format;
    config.archive_name = (_base_name != NULL) ? _base_name : "";

    return config;
}


//==============================================================================
// 2.  THE DEFAULTS
//==============================================================================

/*
d_test_report_packaging_init
  Gives the packaging a DTest report takes by default.
*/
struct dj_output_config
d_test_report_packaging_init(
    void
)
{
    struct dj_output_config config = d_output_config_init();

    config.pack         = (int32_t)D_INTERNAL_TEST_OUTPUT_PACK;
    config.codec        = (enum dj_codec_id)D_INTERNAL_TEST_OUTPUT_CODEC;
    config.format       = (enum dj_format_id)D_INTERNAL_TEST_OUTPUT_FORMAT_ID;
    config.archive_name = "report";

    // a build that chose stored or compressed entries for DTest's container
    // sets the knob; -1 leaves it to the archive's default
#if ( D_INTERNAL_TEST_OUTPUT_STORE_ONLY >= 0 )
    config.archive_options.store_only =
        (int32_t)D_INTERNAL_TEST_OUTPUT_STORE_ONLY;
#endif  // D_INTERNAL_TEST_OUTPUT_STORE_ONLY >= 0

    // so too the container's effort
#if ( D_INTERNAL_TEST_OUTPUT_LEVEL >= 0 )
    config.archive_options.level = (int32_t)D_INTERNAL_TEST_OUTPUT_LEVEL;
#endif  // D_INTERNAL_TEST_OUTPUT_LEVEL >= 0

    return config;
}


//==============================================================================
// 3.  A RUN'S DOCUMENTS
//==============================================================================

/*
d_test_report_bundle
  Gathers a run's documents into a bundle.
*/
bool
d_test_report_bundle(
    const char*                                  _base_name,
    const struct dj_test_report_document_source* _documents,
    size_t                                       _count,
    struct dj_doc_bundle*                        _bundle
)
{
    size_t i = 0;

    // parameter validation
    if (_bundle == NULL)
    {
        return false;
    }

    d_doc_bundle_init(_bundle);

    // no documents where some were promised
    if ( (_documents == NULL) &&
         (_count != 0u) )
    {
        return false;
    }

    // each document, named with its format's extension
    for (i = 0; i < _count; ++i)
    {
        // added, or the bundle stops where it is
        if (d_doc_bundle_add(_bundle,
                             _base_name,
                             d_doc_format_extension(_documents[i].format),
                             _documents[i].produce,
                             _documents[i].context) == 0)
        {
            return false;
        }
    }

    return true;
}


//==============================================================================
// 4.  EMITTING A REPORT
//==============================================================================

/*
d_test_report_emit_to_disk
  Gathers a run's documents, packs them, and writes them.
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
)
{
    struct dj_doc_bundle          bundle = {0};
    const struct dj_output_config config =
        d_internal_test_packaging_config(_base_name,
                                         _pack,
                                         _codec,
                                         _format);
    bool                          ok     = false;

    ok = d_test_report_bundle(_base_name,
                              _documents,
                              _count,
                              &bundle);
    ok = (ok) &&
         (d_doc_bundle_write_to_disk(&bundle,
                                     &config,
                                     _path,
                                     _context) != 0);

    d_doc_bundle_free(&bundle);

    return ok;
}

/*
d_test_report_emit_to_buffer
  Gathers a run's documents, packs them, and appends the payloads.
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
)
{
    struct dj_doc_bundle          bundle = {0};
    const struct dj_output_config config =
        d_internal_test_packaging_config(_base_name,
                                         _pack,
                                         _codec,
                                         _format);
    bool                          ok     = false;

    // parameter validation
    if (_out == NULL)
    {
        return false;
    }

    ok = d_test_report_bundle(_base_name,
                              _documents,
                              _count,
                              &bundle);
    ok = (ok) &&
         (d_doc_bundle_write_to_buffer(&bundle,
                                       &config,
                                       _out,
                                       NULL) != 0);

    d_doc_bundle_free(&bundle);

    return ok;
}
