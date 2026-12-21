/*******************************************************************************
* djinterp [test.output]                                      test_packaging.hpp
*
* DTest's packaging knobs, on the framework's packaging vocabulary.
*   The one place DTest's packaging knobs meet the framework's packaging
* vocabulary, and the one path a run's documents take to a sink.
*
*   What it replaced. Three paths rendered, named, compressed or archived, and
* wrote: DDocumentBundle with output_packaging (the designed one, reached only
* from the test_output.hpp since deleted); test_pack.hpp (a hop from an enum to
* a tag, straight into the compress and archive facades); and
* write_archived_report with test_zip_store (the runner's own, with a stored
* ZIP of no dependency to fall back on). The first is the one with a naming
* policy, a sink abstraction and both ways of packing; this header moves the
* live path onto it, so the other two have nothing left to do.
*
*   Switches, not casts, on purpose and for good. output_packaging.hpp says it
* outright: DTestArchiveFormat and format_id order `tar_gz` and `gz`
* differently, so a static_cast quietly makes the wrong container. The facades
* own DCodecId and format_id, as compress.cpp and archive.cpp are C++98 and
* dispatch on them; DTest owns its typed enums, as they are part of an option
* set. Neither can move, so the bridge is real work, and being three explicit
* switches is what keeps it right when either side gains a member. One enum did
* fold: the document format (test_doc_type, doc_format and DDocumentFormat are
* one type now), so that arm of the old bridge is gone, and only the packaging
* is left here.
*
*   Its floor is output_packaging's, C++17 (output_config carries a
* std::function naming policy); below it the header is empty, as
* DDocumentBundle is.
*
* HOW TO USE
* ----------
*   Nothing to call directly: a run's documents reach their sink through it,
* packaged as the options say.
*
* OPTIONS
* -------
*   The packaging slots of a DTestOptionSet (pack, compressor, archive_format
* and their options).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/output/test_packaging.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.24
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE BRIDGE
    ----------
    1.  to_pack_mode
    2.  to_codec_id
    3.  to_format_id
    4.  to_output_config
2.  EMITTING A REPORT
    -----------------
*/

#ifndef DJINTERP_TEST_OUTPUT_TEST_PACKAGING_HPP
#define DJINTERP_TEST_OUTPUT_TEST_PACKAGING_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <string>      // std::string
#include <utility>     // std::pair
#include <vector>      // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"                       // framework root
#include "../../../../cpp/util/output/output_packaging.hpp"   // DOutputConfig
#include "../../../../cpp/util/document/document_bundle.hpp"  // DDocumentBundle
#include "../../../../cpp/util/document/document_format.hpp"  // DDocumentFormat
#include "../../../../cpp/util/archive/archive.hpp"           // format_id
#include "../../../../cpp/util/compress/compress.hpp"         // DCodecId
#include "../test_options.hpp"  // DTest's packaging enums

// the floor of what follows: output_packaging's C++17
#if D_ENV_LANG_IS_CPP17_OR_HIGHER


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE BRIDGE
//==============================================================================

// 1.1    to_pack_mode
//------------------------------------------------------------------------------

/**
 * @brief Gives DTest's choice of packing in the packaging vocabulary's terms.
 *
 * @param[in] _pack  DTest's choice.
 * @return the packaging's mode.
 *
 * The two agree member for member today; the switch is what keeps it so when
 * one side gains a mode.
 */
D_NODISCARD inline
pack_mode
to_pack_mode(
    DTestOutputPack _pack
) D_NOEXCEPT
{
    switch (_pack)
    {
        case DTestOutputPack::compress:
        {
            return pack_mode::compress;
        }

        case DTestOutputPack::archive:
        {
            return pack_mode::archive;
        }

        case DTestOutputPack::none:
        {
            return pack_mode::none;
        }
    }

    return pack_mode::none;
}

// 1.2    to_codec_id
//------------------------------------------------------------------------------

/**
 * @brief Gives DTest's choice of codec as the compression facade's id.
 *
 * @param[in] _codec  DTest's choice.
 * @return the facade's id; gzip's for one not known.
 *
 * The two happen to share an order; the switch does not lean on it.
 */
D_NODISCARD inline
DCodecId
to_codec_id(
    DTestCompressor _codec
) D_NOEXCEPT
{
    switch (_codec)
    {
        case DTestCompressor::store:
        {
            return codec_id_store;
        }

        case DTestCompressor::deflate:
        {
            return codec_id_deflate;
        }

        case DTestCompressor::zlib:
        {
            return codec_id_zlib;
        }

        case DTestCompressor::gzip:
        {
            return codec_id_gzip;
        }

        case DTestCompressor::bzip2:
        {
            return codec_id_bzip2;
        }

        case DTestCompressor::xz:
        {
            return codec_id_xz;
        }

        case DTestCompressor::zstd:
        {
            return codec_id_zstd;
        }

        case DTestCompressor::lz4:
        {
            return codec_id_lz4;
        }

        case DTestCompressor::brotli:
        {
            return codec_id_brotli;
        }
    }

    return codec_id_gzip;
}

// 1.3    to_format_id
//------------------------------------------------------------------------------

/**
 * @brief Gives DTest's choice of container as the archive facade's id.
 *
 * @param[in] _format  DTest's choice.
 * @return the facade's id; zip's for one not known.
 *
 * This is the one that cannot be a cast: DTestArchiveFormat orders zip, tar,
 * tar_gz, gz and the rest, and format_id zip, tar, gz, tar_gz and the rest,
 * `tar_gz` and `gz` swapped. A static_cast between them compiles cleanly and
 * writes the wrong container.
 */
D_NODISCARD
inline
format_id
to_format_id(
    DTestArchiveFormat _format
) D_NOEXCEPT
{
    switch (_format)
    {
        case DTestArchiveFormat::zip:
        {
            return format_id_zip;
        }

        case DTestArchiveFormat::tar:
        {
            return format_id_tar;
        }

        case DTestArchiveFormat::tar_gz:
        {
            return format_id_tar_gz;
        }

        case DTestArchiveFormat::gz:
        {
            return format_id_gz;
        }

        case DTestArchiveFormat::sevenzip:
        {
            return format_id_sevenzip;
        }

        case DTestArchiveFormat::rar:
        {
            return format_id_rar;
        }
    }

    return format_id_zip;
}

// 1.4    to_output_config
//------------------------------------------------------------------------------

/**
 * @brief Gives the four packaging knobs as the one decision
 *        DDocumentBundle::write takes.
 *
 * @warning Allocates.
 *
 * @param[in] _pack          how to pack.
 * @param[in] _codec         the codec, for compress.
 * @param[in] _format        the container, for archive.
 * @param[in] _archive_name  the container's name.
 * @return the decision.
 *
 * It takes values, not an option set, so this header need not know the
 * accessors' spellings: a caller reads them from its own options and passes
 * them on.
 */
D_NODISCARD inline
DOutputConfig
to_output_config(
    DTestOutputPack    _pack,
    DTestCompressor    _codec,
    DTestArchiveFormat _format,
    const std::string& _archive_name = std::string("report")
)
{
    DOutputConfig cfg{};

    cfg.pack         = to_pack_mode(_pack);
    cfg.codec        = to_codec_id(_codec);
    cfg.format       = to_format_id(_format);
    cfg.archive_name = _archive_name;

    return cfg;
}


//==============================================================================
// 2.  EMITTING A REPORT
//==============================================================================

// DReportDocumentProducer
//   type: what makes one rendered document's bytes. They are made lazily, so a
// bundle can hold every format a run might write and only those chosen are
// ever rendered.
using DReportDocumentProducer = std::function<byte_blob()>;

// DReportDocuments
//   type: a run's documents: each format with what makes it.
using DReportDocuments =
    std::vector<std::pair<DDocumentFormat,
                          DReportDocumentProducer> >;

/**
 * @brief Gathers a run's documents into a bundle: each entry names the
 *        document and its format, and the extension comes from
 *        document_format.hpp's one table, so a bundle and a bare write agree
 *        on what a file is called.
 *
 * @warning Allocates.
 *
 * @param[in] _base_name  the documents' name.
 * @param[in] _documents  each format with what makes it.
 * @return the bundle.
 *
 * The producers are the caller's: render_report_pdf_bytes_table for PDF,
 * render_table_model_to_string or a document_template's render for the string
 * formats. Keeping them out of this header is what keeps the packaging layer
 * off the PDF engine.
 */
D_NODISCARD inline
DDocumentBundle
bundle_report(
    const std::string&      _base_name,
    const DReportDocuments& _documents
)
{
    DDocumentBundle bundle{};

    // each document, named with its format's extension
    for (std::size_t i = 0; i < _documents.size(); ++i)
    {
        bundle.add(_base_name,
                   std::string(format_extension(_documents[i].first)),
                   _documents[i].second);
    }

    return bundle;
}

/**
 * @brief Gathers a run's documents, packs them as the knobs say, and writes
 *        them where `_path` says.
 *
 * @warning Allocates.
 *
 * @param[in] _base_name  the documents' name.
 * @param[in] _documents  each format with what makes it.
 * @param[in] _pack       how to pack.
 * @param[in] _codec      the codec, for compress.
 * @param[in] _format     the container, for archive.
 * @param[in] _path       names each file written; moved in.
 * @return `true` when every file was written.
 *
 * It is all that write_archived_report and test_zip_store did by hand, with a
 * naming policy, both ways of packing and a sink abstraction they had not.
 */
D_NODISCARD inline
bool
emit_report_to_disk(
    const std::string&        _base_name,
    const DReportDocuments&   _documents,
    DTestOutputPack           _pack,
    DTestCompressor           _codec,
    DTestArchiveFormat        _format,
    DDiskOutputSink::path_fn  _path
)
{
    const DDocumentBundle bundle = bundle_report(_base_name,
                                                 _documents);
    const DOutputConfig   cfg    = to_output_config(_pack,
                                                    _codec,
                                                    _format,
                                                    _base_name);

    return write_to_disk(bundle,
                         cfg,
                         static_cast<DDiskOutputSink::path_fn&&>(_path));
}

/**
 * @brief Gathers a run's documents, packs them as the knobs say, and appends
 *        every packed payload to `_out`: what a test of the emit path wants,
 *        and what an embedder sending the report elsewhere than a file wants.
 *
 * @warning Allocates.
 *
 * @param[in]     _base_name  the documents' name.
 * @param[in]     _documents  each format with what makes it.
 * @param[in]     _pack       how to pack.
 * @param[in]     _codec      the codec, for compress.
 * @param[in]     _format     the container, for archive.
 * @param[in,out] _out        the payloads, appended.
 * @return `true` when every payload was written.
 */
D_NODISCARD inline
bool
emit_report_to_buffer(
    const std::string&      _base_name,
    const DReportDocuments& _documents,
    DTestOutputPack         _pack,
    DTestCompressor         _codec,
    DTestArchiveFormat      _format,
    byte_blob&              _out
)
{
    const DDocumentBundle bundle = bundle_report(_base_name,
                                                 _documents);
    const DOutputConfig   cfg    = to_output_config(_pack,
                                                    _codec,
                                                    _format,
                                                    _base_name);
    DBufferOutputSink    sink(_out);

    return write(bundle,
                 cfg,
                 sink);
}

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_OUTPUT_TEST_PACKAGING_HPP
