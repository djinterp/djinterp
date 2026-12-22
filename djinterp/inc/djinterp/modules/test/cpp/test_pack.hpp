/*******************************************************************************
* djinterp [test]                                                  test_pack.hpp
*
* Packing a report: DTest's options, turned into a compression or archive call.
*   test_options.hpp lets a configuration ask that the report file be
* compressed or put in an archive (the pack, compressor and archive_format
* knobs, and the compress_options and archive_options in the set); this
* header turns that run-time request into the right facade call and gives
* back the packed bytes.
*
*   The dispatch. The facades (compress.hpp, archive.hpp) choose a codec or a
* format with a tag type at compile time (codecs::gzip, formats::zip); the
* configuration chooses with a run-time enum (DTestCompressor,
* DTestArchiveFormat), as a DTestOptionSet is a run-time value. So this
* header's one job is the hop from run time to compile time: a switch over
* the enum that instantiates the matching try_compress<Tag> or
* try_archive<Tag>. The real work is behind the facades' non-template leaves,
* compiled once in compress.cpp and archive.cpp.
*
*   Reading the options. Values are read through test_options.hpp's free
* accessors (pack(_o), compressor(_o), document(_o), output_path(_o) and the
* rest), the surface the whole framework reads with. A DTestOptionSet has one
* shape at every level; the accessors once also hid a C++20 option_set<>.
*
*   What it makes. pack_report packs the report's bytes into `_out` as the
* options say and returns a djinterp::status. It touches no file (the caller,
* DTestRunner, writes `_out` to output_path), so the transform stays pure and
* testable. A codec or format that is not available gives status_unavailable,
* as the facades describe, and the caller can write the report unpacked
* instead.
*
*   The facades' options. Including test_options.hpp and the facades in one
* translation unit needs the facades to take their option structs from
* compress_options.hpp and archive_options.hpp (compress.hpp and archive.hpp
* include those headers and define no compress_options or archive_options of
* their own); otherwise djinterp::compress_options is defined twice. It is the
* integration those headers were written for.
*
*   The facades by their paths. The facades are included by their paths in the
* tree. A test build that defines DTEST_PACK_USE_FACADE_DOUBLE gets the
* recording doubles in test/pack_facade/ instead: each production facade
* includes its double in place of itself when the switch is on, so the double
* is in force wherever the facade is reached, and no unit holds both. The
* double gives the same surface, recorded: byte_blob, status (status_ok,
* status_unavailable, status_invalid_argument), compress_options,
* archive_options, entry, entry_list, the codecs:: and formats:: tags, and
* try_compress<>, try_archive<>, codec_is_available<> and
* format_is_writable<>.
*
*   C++11 or later, the framework's floor; below it this header is empty. It
* adds only a switch over the run-time enums to the facades, which are C++98
* to C++23.
*
* HOW TO USE
* ----------
*     byte_blob    packed{};
*     const status result = pack_report(options,
*                                       report,
*                                       packed);
*
*   Nothing to call directly: the runner packs a finished report through it
* when the options ask for compression or an archive.
*
* OPTIONS
* -------
*   The pack, compressor and archive_format slots of a DTestOptionSet, and its
* compress_options and archive_options.
*
* CONFIGURATION
* -------------
*   DTEST_PACK_USE_FACADE_DOUBLE, set by the test_pack suite, swaps in
* pack_facade/'s recording doubles. No D_CFG_* knob reaches this header.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_pack.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.25
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE DISPATCH
    ------------
    1.  pack_compress_helper
    2.  pack_archive_helper
    3.  pack_doc_ext_helper
    4.  pack_entry_name_helper
2.  AVAILABILITY
    ------------
    1.  pack_enabled
    2.  report_codec_available
    3.  report_format_available
3.  PACKING A REPORT
    ----------------
    1.  pack_report
*/

#ifndef DJINTERP_TEST_PACK_HPP
#define DJINTERP_TEST_PACK_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>  // std::string
// djinterp
#include "../../../cpp/djinterp.hpp"                // framework root
#include "../../../cpp/util/archive/archive.hpp"    // entry_list, formats::
#include "../../../cpp/util/compress/compress.hpp"  // byte_blob, codecs::
#include "../../../cpp/util/archive/archive_options.hpp"  // DArchiveOptions
#include "../../../cpp/util/compress/compress_options.hpp"  // DCompressOptions
#include "../../../cpp/util/document/document_format.hpp"  // format_extension
#include "./test_options.hpp"                       // DTestOptionSet


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE DISPATCH
//==============================================================================
//   the hop from the options' run-time enums to the facades' compile-time
// tags, and the name the report takes in an archive. The tags are qualified
// (codecs::, formats::), not brought in by a using-directive: a suite that
// also includes functional's views sees djinterp's zip adapter, and there an
// unqualified zip names that template instead of the archive format.

// 1.1    pack_compress_helper
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief Compresses `_in` into `_out` with the codec `_codec` chooses.
     *
     * @param[in]  _codec  the codec.
     * @param[in]  _in     the bytes.
     * @param[in]  _opt    the codec's knobs.
     * @param[out] _out    the compressed bytes.
     * @return what try_compress gives; status_invalid_argument for an
     *         enumerator no well-formed DTestOptionSet holds.
     */
    D_INLINE
    DPackStatus
    pack_compress_helper(
        DTestCompressor         _codec,
        const byte_blob&        _in,
        const DCompressOptions& _opt,
        byte_blob&              _out
    )
    {
        switch (_codec)
        {
            case DTestCompressor::store:
                return try_compress<codecs::store>(_in,
                                                   _out,
                                                   _opt);
            case DTestCompressor::deflate:
                return try_compress<codecs::deflate>(_in,
                                                     _out,
                                                     _opt);
            case DTestCompressor::zlib:
                return try_compress<codecs::zlib>(_in,
                                                  _out,
                                                  _opt);
            case DTestCompressor::gzip:
                return try_compress<codecs::gzip>(_in,
                                                  _out,
                                                  _opt);
            case DTestCompressor::bzip2:
                return try_compress<codecs::bzip2>(_in,
                                                   _out,
                                                   _opt);
            case DTestCompressor::xz:
                return try_compress<codecs::xz>(_in,
                                                _out,
                                                _opt);
            case DTestCompressor::zstd:
                return try_compress<codecs::zstd>(_in,
                                                  _out,
                                                  _opt);
            case DTestCompressor::lz4:
                return try_compress<codecs::lz4>(_in,
                                                 _out,
                                                 _opt);
            case DTestCompressor::brotli:
                return try_compress<codecs::brotli>(_in,
                                                    _out,
                                                    _opt);
        }

        return status_invalid_argument;
    }

// 1.2    pack_archive_helper
//------------------------------------------------------------------------------

    /**
     * @brief Archives `_items` into `_out` in the format `_format` chooses.
     *
     * @param[in]  _format  the format.
     * @param[in]  _items   the entries.
     * @param[in]  _opt     the format's knobs.
     * @param[out] _out     the archive's bytes.
     * @return what try_archive gives; status_invalid_argument for an
     *         enumerator no well-formed DTestOptionSet holds.
     */
    D_INLINE
    DPackStatus
    pack_archive_helper(
        DTestArchiveFormat     _format,
        const entry_list&      _items,
        const DArchiveOptions& _opt,
        byte_blob&             _out
    )
    {
        switch (_format)
        {
            case DTestArchiveFormat::zip:
                return try_archive<formats::zip>(_items,
                                                 _out,
                                                 _opt);
            case DTestArchiveFormat::tar:
                return try_archive<formats::tar>(_items,
                                                 _out,
                                                 _opt);
            case DTestArchiveFormat::tar_gz:
                return try_archive<formats::tar_gz>(_items,
                                                    _out,
                                                    _opt);
            case DTestArchiveFormat::gz:
                return try_archive<formats::gz>(_items,
                                                _out,
                                                _opt);
            case DTestArchiveFormat::sevenzip:
                return try_archive<formats::sevenzip>(_items,
                                                      _out,
                                                      _opt);
            case DTestArchiveFormat::rar:
                return try_archive<formats::rar>(_items,
                                                 _out,
                                                 _opt);
        }

        return status_invalid_argument;
    }

// 1.3    pack_doc_ext_helper
//------------------------------------------------------------------------------

    /**
     * @brief Gives the file extension of a document format, without its dot,
     *        to name the entry in an archive.
     *
     * @param[in] _doc  the document format.
     * @return the extension ("txt", "html"); empty when the format has none.
     *
     * The spelling is document_format.hpp's format_extension, not a switch of
     * its own, so a format added there is named here with no edit; the dot
     * goes, as an entry's name adds its own.
     */
    D_INLINE
    std::string
    pack_doc_ext_helper(
        test_doc_type _doc
    )
    {
        const std::string ext = ::djinterp::format_extension(_doc);

        // format_extension gives ".txt"; an entry's name wants "txt"
        if ( (!ext.empty()) &&
             (ext[0] == '.') )
        {
            return ext.substr(1);
        }

        return ext;
    }

// 1.4    pack_entry_name_helper
//------------------------------------------------------------------------------

    /**
     * @brief Gives the name the report takes as the one entry of an archive,
     *        from the output path.
     *
     * @param[in] _path  the output path.
     * @param[in] _doc   the document format.
     * @return the entry's name: "out/r.zip" with an html document is
     *         "r.html"; "report" stands in for an empty name.
     *
     * The directory goes, then one container extension (and the ".tar" a
     * ".tar.gz" leaves), and the document's extension is added.
     */
    D_INLINE
    std::string
    pack_entry_name_helper(
        const std::string& _path,
        test_doc_type      _doc
    )
    {
        std::string            name  = _path;
        std::string::size_type slash = name.find_last_of("/\\");

        // the base name: the directory goes
        if (slash != std::string::npos)
        {
            name = name.substr(slash + 1);
        }

        // an empty name takes a stand-in
        if (name.empty())
        {
            name = "report";
        }

        std::string::size_type dot = name.find_last_of('.');

        // a container extension goes, and the ".tar" a ".tar.<codec>" leaves
        if ( (dot != std::string::npos) &&
             (dot != 0) )
        {
            name.erase(dot);

            // the ".tar" left behind
            if ( (name.size() >= 4) &&
                 (name.compare(name.size() - 4,
                               4,
                               ".tar") == 0) )
            {
                name.erase(name.size() - 4);
            }
        }

        return name + "." + pack_doc_ext_helper(_doc);
    }

NS_END  // internal


//==============================================================================
// 2.  AVAILABILITY
//==============================================================================

// 2.1    pack_enabled
//------------------------------------------------------------------------------

/**
 * @brief Says whether the options ask for any packing, so the caller knows
 *        to buffer the report and pack it, or to stream it raw.
 *
 * @param[in] _opts  the options.
 * @return `true` when pack is not none.
 */
D_NODISCARD D_INLINE
bool
pack_enabled(
    const DTestOptionSet& _opts
)
{
    return (pack(_opts) != DTestOutputPack::none);
}

// 2.2    report_codec_available
//------------------------------------------------------------------------------

/**
 * @brief Says whether the codec `_codec` chooses was built into this binary,
 *        so the caller can warn and fall back before compressing.
 *
 * @param[in] _codec  the codec.
 * @return `true` when it is available.
 */
D_NODISCARD D_INLINE
bool
report_codec_available(
    DTestCompressor _codec
)
{
    switch (_codec)
    {
        case DTestCompressor::store:
            return codec_is_available<codecs::store>();
        case DTestCompressor::deflate:
            return codec_is_available<codecs::deflate>();
        case DTestCompressor::zlib:
            return codec_is_available<codecs::zlib>();
        case DTestCompressor::gzip:
            return codec_is_available<codecs::gzip>();
        case DTestCompressor::bzip2:
            return codec_is_available<codecs::bzip2>();
        case DTestCompressor::xz:
            return codec_is_available<codecs::xz>();
        case DTestCompressor::zstd:
            return codec_is_available<codecs::zstd>();
        case DTestCompressor::lz4:
            return codec_is_available<codecs::lz4>();
        case DTestCompressor::brotli:
            return codec_is_available<codecs::brotli>();
    }

    return false;
}

// 2.3    report_format_available
//------------------------------------------------------------------------------

/**
 * @brief Says whether the archive format `_format` chooses can be written by
 *        this binary.
 *
 * @param[in] _format  the format.
 * @return `true` when it can.
 */
D_NODISCARD D_INLINE
bool
report_format_available(
    DTestArchiveFormat _format
)
{
    switch (_format)
    {
        case DTestArchiveFormat::zip:
            return format_is_writable<formats::zip>();
        case DTestArchiveFormat::tar:
            return format_is_writable<formats::tar>();
        case DTestArchiveFormat::tar_gz:
            return format_is_writable<formats::tar_gz>();
        case DTestArchiveFormat::gz:
            return format_is_writable<formats::gz>();
        case DTestArchiveFormat::sevenzip:
            return format_is_writable<formats::sevenzip>();
        case DTestArchiveFormat::rar:
            return format_is_writable<formats::rar>();
    }

    return false;
}


//==============================================================================
// 3.  PACKING A REPORT
//==============================================================================

// 3.1    pack_report
//------------------------------------------------------------------------------

/**
 * @brief Packs the report's bytes `_report` into `_out` as the options say.
 *
 * @note With pack none, `_report` is copied into `_out` (the caller usually
 *       streams the report raw instead). With compress, it is try_compress
 *       with the chosen codec and compress_opts(_opts). With archive, it is
 *       try_archive of one entry, the report, named from output_path and the
 *       document format, with the chosen format and archive_opts(_opts).
 *
 * @param[in]  _opts    the resolved options: the pack mode, the choices, their
 *                      knobs and the path.
 * @param[in]  _report  the report's bytes, whole.
 * @param[out] _out     the packed bytes.
 * @post On any status but status_ok, `_out` is empty, and the caller may write
 *       `_report` unpacked so it is never lost.
 * @return status_ok; otherwise the facade's status (status_unavailable, say).
 *
 * It does no file I/O.
 */
D_NODISCARD D_INLINE
DPackStatus
pack_report(
    const DTestOptionSet& _opts,
    const byte_blob&      _report,
    byte_blob&            _out
)
{
    _out.clear();

    switch (pack(_opts))
    {
        case DTestOutputPack::none:
        {
            _out = _report;

            return status_ok;
        }

        case DTestOutputPack::compress:
        {
            return internal::pack_compress_helper(compressor(_opts),
                                                  _report,
                                                  compress_opts(_opts),
                                                  _out);
        }

        case DTestOutputPack::archive:
        {
            DArchiveEntry item{};

            item.name = internal::pack_entry_name_helper(output_path(_opts),
                                                         document(_opts));
            item.data         = _report;
            item.is_directory = false;

            entry_list items{};

            items.push_back(item);

            return internal::pack_archive_helper(archive_format(_opts),
                                                 items,
                                                 archive_opts(_opts),
                                                 _out);
        }
    }

    return status_invalid_argument;
}

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_PACK_HPP
