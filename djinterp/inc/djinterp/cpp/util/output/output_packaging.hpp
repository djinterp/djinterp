/*******************************************************************************
* djinterp [utility]                                        output_packaging.hpp
*
* The runtime packaging vocabulary the document-output stack consumes:
* document_bundle collects a run's documents and drives them through this
* header's DOutputConfig to a sink. Content production (state -> byte_blob) and
* assembly (bytes -> files / archive) are the two composing halves of the
* pipeline; this header owns the configuration and destination vocabulary that
* sits between them:
*
*     DTest state
*        -> [ binding_env + format skeleton ]   one byte_blob per document
*        -> [ document_bundle: collate + name ]
*        -> [ output_packaging: pack_mode + DOutputConfig + sink ]   this layer
*        -> sink (disk or in-memory buffer)
*
*   What this header owns (and what it does not). It defines pack_mode (none /
* compress / archive), DOutputConfig (the whole packaging decision), the
* DOutputSink hierarchy, and the naming / suffix helpers. It does not define
* DCodecId / format_id or the dispatch leaves - those are the compression and
* archive facades' vocabulary; this header pulls them in from compress.hpp /
* archive.hpp and re-uses them, so there is exactly one definition of each and
* no risk of a redefinition when a translation unit includes both this header
* and a facade. (The facades own DCodecId / format_id precisely because
* compress.cpp / archive.cpp - which are C++98 - dispatch on them; keeping them
* there is what lets the facades stay below the C++11 floor while this header
* stays at C++17.)
*
*   The mappings are not casts. DCodecId / format_id here are the facades' own;
* the test layer's DTestCompressor / DTestArchiveFormat map into them by value
* (see DTest's output/test_packaging.hpp), never by static_cast - tar_gz / gz
* sit at different ordinals in the two enums.
*
*   Portability. C++17 (DOutputConfig's naming policy is std::function,
* pack_mode is a scoped enum); self-suppresses below the floor, exactly as
* document_bundle does, so a pre-C++17 translation unit that reaches this header
* contributes nothing rather than failing to compile.
*
* HOW TO USE
* ----------
*   Fill a DOutputConfig and hand it, with a sink, to document_bundle.hpp's
* write(); DDiskOutputSink and DBufferOutputSink are the two sinks, and a
* caller may derive its own from DOutputSink:
*
*     DOutputConfig cfg;
*
*     cfg.pack = pack_mode::archive;
*     cfg.format = format_id_zip;
*
* OPTIONS
* -------
*   The DOutputConfig: the pack mode, the codec, the container format, their
* options, the naming policy and the archive's name.
*
* CONFIGURATION
* -------------
*   D_CFG_OUTPUT_PACK, D_CFG_OUTPUT_CODEC and D_CFG_OUTPUT_FORMAT
* (config/cpp/util/output/cfg_output_packaging.h): the pack mode, codec and
* container format a default-constructed DOutputConfig starts with.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/output/output_packaging.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.27
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PACK MODE
    ---------
2.  NAMING & SUFFIX HELPERS
    -----------------------
3.  OUTPUT CONFIG
    -------------
4.  OUTPUT SINKS
    ------------
*/

#ifndef DJINTERP_UTIL_OUTPUT_PACKAGING_HPP
#define DJINTERP_UTIL_OUTPUT_PACKAGING_HPP 1

// std
#include <cstddef>     // std::size_t
#include <fstream>     // std::ofstream
#include <functional>  // std::function
#include <ios>         // std::ios
#include <sstream>     // std::ostringstream
#include <string>      // std::string
// djinterp
#include "../../djinterp.hpp"                // framework root
#include "../compress/compress.hpp"          // byte_blob, DPackStatus,
                                             // DCodecId, leaves
#include "../archive/archive.hpp"            // DArchiveEntry, entry_list,
                                             // format_id, leaves
#include "../compress/compress_options.hpp"  // DCompressOptions
#include "../archive/archive_options.hpp"    // DArchiveOptions
#include "../../../config/cpp/util/output/cfg_output_packaging.h"  // D_INTERNAL_OUTPUT_*: the defaults


// output_packaging is the C++17 configuration face over the C++98 facades;
// below the floor it contributes nothing rather than failing to compile.
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

NS_DJINTERP


//==============================================================================
// 1.  PACK MODE
//==============================================================================

// pack_mode
//   enum: how a run's documents are packaged on the way to the sink.  A scoped
// enum so none / compress / archive do NOT leak into djinterp:: (an unscoped
// `none` would collide with other enumerators in the namespace).
enum class pack_mode
{
    none,       // emit each document verbatim
    compress,   // compress each document with DOutputConfig::codec
    archive     // bundle the documents into one DOutputConfig::format container
};


//==============================================================================
// 2.  NAMING & SUFFIX HELPERS
//==============================================================================

/**
 * @brief Gives the file-name suffix of a document compressed in compress mode:
 *        the on-disk suffix, not the facade's codec_id_label.
 *
 * @param[in] _c  the codec.
 * @return the conventional extension, such as ".gz"; empty for store.
 */
D_NODISCARD inline
std::string
codec_suffix(
    DCodecId _c
)
{
    switch (_c)
    {
        case codec_id_store:
        {
            return std::string();
        }
        case codec_id_deflate:
        {
            return ".deflate";
        }
        case codec_id_zlib:
        {
            return ".zz";
        }
        case codec_id_gzip:
        {
            return ".gz";
        }
        case codec_id_bzip2:
        {
            return ".bz2";
        }
        case codec_id_xz:
        {
            return ".xz";
        }
        case codec_id_zstd:
        {
            return ".zst";
        }
        case codec_id_lz4:
        {
            return ".lz4";
        }
        case codec_id_brotli:
        {
            return ".br";
        }
        default:
        {
            return std::string();
        }
    }
}

/**
 * @brief Gives the on-disk extension of an archive container, which names
 *        archive mode's single write.
 *
 * @param[in] _f  the format.
 * @return the extension, such as ".zip".
 */
D_NODISCARD
inline
std::string
format_extension(
    format_id _f
)
{
    switch (_f)
    {
        case format_id_zip:
        {
            return ".zip";
        }
        case format_id_tar:
        {
            return ".tar";
        }
        case format_id_gz:
        {
            return ".gz";
        }
        case format_id_tar_gz:
        {
            return ".tar.gz";
        }
        case format_id_sevenzip:
        {
            return ".7z";
        }
        case format_id_rar:
        {
            return ".rar";
        }
        default:
        {
            return std::string();
        }
    }
}

/**
 * @brief Names one document when DOutputConfig has no naming policy.
 *
 * @param[in] _name   the document's name.
 * @param[in] _ext    its extension.
 * @param[in] _index  its index in the run, from 0.
 * @param[in] _total  how many documents the run writes.
 * @return <name><ext> for a lone document; <name>_<index><ext> where there are
 *         several, so the writes do not collide.
 */
D_NODISCARD inline
std::string
default_base_name(
    const std::string& _name,
    const std::string& _ext,
    std::size_t        _index,
    std::size_t        _total
)
{
    if (_total <= std::size_t(1))
    {
        return _name + _ext;
    }

    {
        std::ostringstream _oss;

        _oss << _name << "_" << _index << _ext;

        return _oss.str();
    }
}


//==============================================================================
// 3.  OUTPUT CONFIG
//==============================================================================

// DOutputConfig
//   struct: the complete packaging decision document_bundle::write() consumes.
// pack selects the mode; codec / compress_opts tune `compress` mode; format /
// archive_opts tune `archive` mode; naming overrides the per-document filename
// policy (unset => default_base_name); archive_name is the container's base
// name in `archive` mode (format_extension supplies its extension).
struct DOutputConfig
{
    // naming_fn
    //   type: the per-document filename policy - (logical name, extension,
    // 0-based index, document count) -> filename.  A std::function for parity
    // with the rest of the document stack; an empty policy selects
    // default_base_name.
    typedef std::function<std::string(const std::string&,
                                      const std::string&,
                                      std::size_t,
                                      std::size_t)> naming_fn;

    // pack: none / compress / archive.
    pack_mode         pack;

    // codec: the codec used in `compress` mode.
    DCodecId          codec;

    // format: the container used in `archive` mode.
    format_id         format;

    // compress_opts: codec tuning for `compress` mode.
    DCompressOptions  compress_opts;

    // archive_opts: container tuning for `archive` mode.
    DArchiveOptions   archive_opts;

    // naming: per-document filename policy; empty => default_base_name.
    naming_fn         naming;

    // archive_name: the container's base name in `archive` mode.
    std::string       archive_name;

    /**
     * @brief Constructs the build's defaults, from cfg_output_packaging.h: no
     *        packaging, with gzip and zip ready for when a caller sets pack to
     *        compress or archive, unless the build chose otherwise.
     */
    DOutputConfig()
        : pack(static_cast<pack_mode>(D_INTERNAL_OUTPUT_PACK)),
          codec(static_cast<DCodecId>(D_INTERNAL_OUTPUT_CODEC)),
          format(static_cast<format_id>(D_INTERNAL_OUTPUT_FORMAT)),
          archive_name("archive")
    {}
};


//==============================================================================
// 4.  OUTPUT SINKS
//==============================================================================

// DOutputSink
//   class: the destination write() hands packaged bytes to.  A single virtual,
// write_item(name, bytes) -> true on success; a custom destination is a
// subclass (that is the whole extension surface document_bundle documents as
// DTEST-agnostic).
class DOutputSink
{
public:
    /**
     * @brief Destroys the sink; virtual, so a subclass is destroyed through the
     *        base.
     */
    virtual
    ~DOutputSink()
    {}

    /**
     * @brief Takes one named payload: once a document in none or compress mode,
     *        once with the lone container in archive mode.
     *
     * @param[in] _name   the payload's name.
     * @param[in] _bytes  its bytes.
     * @return true if it was written.
     */
    D_NODISCARD virtual
    bool write_item(
        const std::string& _name,
        const byte_blob&   _bytes
    ) = 0;
};

// DDiskOutputSink
//   class: writes each payload to a file whose path is chosen by a caller-
// supplied policy (filename -> destination path).  The bytes are written binary
// and the file is truncated; a failure to open or write is reported as false so
// write() can abort the run.
class DDiskOutputSink : public DOutputSink
{
public:
    // path_fn
    //   type: maps a payload's filename to the destination path on disk.
    typedef std::function<std::string(const std::string&)> path_fn;

    /**
     * @brief Constructs a sink that writes files through a path policy.
     *
     * @param[in] _path  the policy, from a name to a path; empty, the name is
     *                   the path.
     */
    explicit
    DDiskOutputSink(
        path_fn _path
    )
        : m_path(static_cast<path_fn&&>(_path))
    {}

    /**
     * @brief Writes a payload to the path its name maps to, opened binary and
     *        truncated.
     *
     * @param[in] _name   the payload's name.
     * @param[in] _bytes  its bytes.
     * @return false if the file would not open or the write fell short.
     */
    bool write_item(
        const std::string& _name,
        const byte_blob&   _bytes
    ) D_OVERRIDE
    {
        const std::string _dest = m_path ? m_path(_name) : _name;

        std::ofstream _os(_dest.c_str(),
                          std::ios::out | std::ios::binary | std::ios::trunc);

        if (!_os.is_open())
        {
            return false;
        }

        if (!_bytes.empty())
        {
            _os.write(_bytes.data(),
                      static_cast<std::streamsize>(_bytes.size()));
        }

        return static_cast<bool>(_os);
    }

private:
    path_fn m_path;
};

// DBufferOutputSink
//   class: concatenates every payload into one in-memory byte_blob, placing
// an optional separator between successive payloads (relevant only in `none` /
// `compress` mode; `archive` mode delivers a single payload).  Names are
// ignored.  Always succeeds.
class DBufferOutputSink : public DOutputSink
{
public:
    /**
     * @brief Constructs a sink that appends payloads to a buffer.
     *
     * @param[in,out] _out        the buffer; must outlive the sink.
     * @param[in]     _separator  what goes between payloads; empty for nothing.
     */
    DBufferOutputSink(
        byte_blob&         _out,
        const std::string& _separator = std::string()
    )
        : m_out(_out),
          m_separator(_separator),
          m_count(0)
    {}

    /**
     * @brief Appends a payload to the buffer, after the separator from the
     *        second on; the name is not used.
     *
     * @param[in] _name   the payload's name, unused.
     * @param[in] _bytes  its bytes.
     * @return true; it never fails.
     */
    bool write_item(
        const std::string& _name,
        const byte_blob&   _bytes
    ) D_OVERRIDE
    {
        (void)_name;

        if ( (m_count != std::size_t(0)) &&
             (!m_separator.empty()) )
        {
            m_out += m_separator;
        }

        m_out += _bytes;
        ++m_count;

        return true;
    }

private:
    byte_blob&      m_out;
    const std::string m_separator;
    std::size_t       m_count;
};

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_UTIL_OUTPUT_PACKAGING_HPP
