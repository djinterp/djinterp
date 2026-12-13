/*******************************************************************************
* djinterp [utility]                                                 archive.hpp
*
* The portable archive facade: one interface, from C++98 to C++23 and on every
* OS, for creating and extracting archives.
*   The user selects a format with a tag type and the call dispatches, at
* runtime, to whichever backend env_archive.h detected for this build (with
* built-in, dependency-free writers for tar / zip / gz so the common formats
* work anywhere zlib is present).
*
*   As with compress.hpp, tag dispatch keeps the public surface identical across
* every C++ standard, and thin template entry points forward to non-template
* leaves defined in archive.cpp.
*
*   Formats: zip, tar, gz, tar_gz, sevenzip (7z), rar
*
*   Availability: each format maps to D_INTERNAL_ARCHIVE_CAN_{READ,WRITE}_*,
* cfg_archive.h's capability flags: env's detection ANDed with the format knobs.
*   Unavailable operations compile fine and return status_unavailable at
* runtime; query at compile time with format_traits<Format>::can_{read,write}.
*   Note: Rar creation requires the proprietary rar/WinRAR tool; no library can
* write rar.
*
*   Re-based onto the shared kernel (2026-07-30). The public surface is
* unchanged. `format_id`, the entry model and the container options now come
* from archive_common.h, which both languages compile, instead of being declared
* here in parallel with the C fork's copies. format_id's values are identical to
* before (zip = 0 through rar = 5) and are now pinned explicitly in the kernel -
* test_packaging.hpp records that DTest's own format enum orders gz and tar_gz
* differently, so the bridge between them must stay a switch and must never
* become a cast.
*
*   archive.cpp no longer contains backend code. What remains is four adapter
* functions over the kernel, which also carries dependency-free ustar and ZIP
* writers and readers - so tar and zip now work on a build with no third-party
* archive library at all, rather than depending on which headers happen to be
* installed.
*
*   One behavioural change a caller will see. `DArchiveEntry::mtime == 0` used
* to mean "now". It now means a pinned epoch (1980-01-01, the earliest instant
* both tar and zip represent). Reading the clock makes two runs over identical
* entries produce different bytes, which defeats the differential test that
* compares a C archive against a C++ one - the reason this facade was re-based
* in the first place. A caller who wants the current time now passes it
* explicitly, which is also the only way to say so unambiguously.
*
* HOW TO USE
* ----------
*   Name a format by its tag and archive a list of entries, or extract one; the
* try_ forms return a status instead of throwing:
*
*     using namespace djinterp::formats;
*
*     byte_blob  blob  = archive<zip>(entries);              // throwing
*     status     s     = try_archive<tar_gz>(entries, out);  // non-throwing
*     entry_list items = extract<zip>(blob);
*
* OPTIONS
* -------
*   The format, a tag at compile time; the DArchiveOptions (archive_options.hpp)
* given to each call.
*
* CONFIGURATION
* -------------
*   The archive kernel's knobs (config/c/util/archive/cfg_archive.h) reach it
* through archive_common.h: D_CFG_ARCHIVE_ALL and the D_CFG_ARCHIVE_FORMAT_*
* knobs, which formats are compiled in; D_CFG_ARCHIVE_PREFER_BUILTIN,
* D_CFG_ARCHIVE_REPRODUCIBLE, D_CFG_ARCHIVE_EPOCH,
* D_CFG_ARCHIVE_CHECK_ENTRY_NAMES and D_CFG_ARCHIVE_TAR_GZ_STAGING; and
* D_CFG_ARCHIVE_STORE_ONLY, D_CFG_ARCHIVE_LEVEL, D_CFG_ARCHIVE_ZIP_METHOD and
* D_CFG_ARCHIVE_SEVENZIP_METHOD, the defaults entries are written with.
*
*
* path:      /inc/djinterp/cpp/util/archive/archive.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.23
*                                                            revised: 2026.12.12
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ARCHIVE ENTRY MODEL
    -------------------
2.  FORMAT TAGS AND IDENTIFIERS
    ---------------------------
3.  FORMAT TRAITS
    -------------
4.  OPTIONS
    -------
5.  DISPATCH LEAVES (defined in archive.cpp)
    ----------------------------------------
6.  NON-THROWING TEMPLATE API
    -------------------------
7.  THROWING CONVENIENCE API
    ------------------------
*/

#ifndef DJINTERP_UTIL_ARCHIVE_HPP
#define DJINTERP_UTIL_ARCHIVE_HPP 1

// A test build that defines DTEST_PACK_USE_FACADE_DOUBLE gets the recording
// double instead of this facade, wherever this header is reached, so a unit
// never holds both (the owner's ruling of 2026.10.02, lane 4's Q4). The
// double keeps its own path-derived guard: the guard rule has no exceptions.
#ifdef DTEST_PACK_USE_FACADE_DOUBLE
    // djinterp
    #include "../../../modules/test/cpp/pack_facade/archive.hpp"  // the double
#else

// std
#include <cstddef>    // std::size_t
#include <stdexcept>  // std::runtime_error
#include <string>     // std::string
#include <vector>     // std::vector
// djinterp
#include "../../djinterp.hpp"                         // framework root
#include "../../../env/util/archive/env_archive.h"    // D_ENV_ARCHIVE_*,
                                                      // for this facade's users
#include "../../../env/util/compress/env_compress.h"  // D_ENV_COMPRESSION_*
#include "../../../c/util/archive/archive_common.h"   // format_id,
                                                      // the entry model,
                                                      // transforms
#include "./archive_options.hpp"  // DArchiveOptions (full, format-aware)
#include "../compress/compress.hpp"                   // byte_blob, mtime,
                                                      // status_message


NS_DJINTERP


//==============================================================================
// 1.  ARCHIVE ENTRY MODEL
//==============================================================================

// DArchiveEntry
//   struct: a single member of an archive. For creation, populate name and
// data (or set is_directory). For extraction, these fields are filled in.
struct DArchiveEntry
{
    // name: path within the archive; use '/' as the separator on all OSes.
    std::string  name;

    // data: file contents (ignored when is_directory is true).
    byte_blob  data;

    // is_directory: true for a directory member with no data.
    bool         is_directory;

    // mode: unix permission bits (e.g. 0644). 0 selects a sensible default.
    unsigned int mode;

    // mtime: modification time as a unix epoch in seconds. 0 selects a pinned
    // epoch (1980-01-01), NOT the current time - see the banner. Pass an
    // explicit value to record a real timestamp.
    //   Widened to int64_t on the way into the kernel: `long` is 32 bits on
    // LLP64, which would put the 2038 boundary inside the framework and give
    // two platforms different representations of one declaration.
    long         mtime;

    /**
     * @brief Constructs an empty file entry: no name, no data, mode 0 and mtime
     *        0, which select a default mode and the pinned epoch.
     */
    DArchiveEntry()
        : is_directory(false),
          mode(0),
          mtime(0)
    {}
};

// entry_list
//   type: an ordered collection of archive entries.
typedef std::vector<DArchiveEntry> entry_list;


//==============================================================================
// 2.  FORMAT TAGS AND IDENTIFIERS
//==============================================================================

namespace formats
{
    // zip
    //   tag: the ZIP container (store or deflate).
    struct zip
    {};

    // tar
    //   tag: uncompressed POSIX ustar.
    struct tar
    {};

    // gz
    //   tag: a single gzip stream. Holds exactly one logical file.
    struct gz
    {};

    // tar_gz
    //   tag: a tar stream wrapped in gzip (a.k.a. .tgz).
    struct tar_gz
    {};

    // sevenzip
    //   tag: the 7z container. Named sevenzip because 7z is not a valid
    // identifier.
    struct sevenzip
    {};

    // rar
    //   tag: the RAR container. Read-capable via several backends; creation
    // requires the proprietary rar/WinRAR tool.
    struct rar
    {};
}  // namespace formats

// format_id
//   type: stable runtime identifier for an archive format.  An ALIAS of the
// kernel's enum, not a second declaration - so a format crossing the language
// boundary needs no translation and cannot be translated wrongly.  Values are
// unchanged: zip = 0, tar = 1, gz = 2, tar_gz = 3, sevenzip = 4, rar = 5.
typedef enum dj_format_id format_id;

D_STATIC const format_id format_id_zip      = D_FORMAT_ID_ZIP;
D_STATIC const format_id format_id_tar      = D_FORMAT_ID_TAR;
D_STATIC const format_id format_id_gz       = D_FORMAT_ID_GZ;
D_STATIC const format_id format_id_tar_gz   = D_FORMAT_ID_TAR_GZ;
D_STATIC const format_id format_id_sevenzip = D_FORMAT_ID_SEVENZIP;
D_STATIC const format_id format_id_rar      = D_FORMAT_ID_RAR;


//==============================================================================
// 3.  FORMAT TRAITS
//==============================================================================

// format_traits
//   trait: maps a format tag to its runtime id, read/write availability, and
// name. The primary template is left undefined so an unknown tag is a compile
// error. can_read / can_write are compile-time constants from env_archive.h.
template<typename Format>
struct format_traits;

// format_traits<formats::zip>
//   trait: ZIP. A built-in writer/reader guarantees availability.
template<>
struct format_traits<formats::zip>
{
    enum { can_read  = (D_INTERNAL_ARCHIVE_CAN_READ_ZIP  != 0) };
    enum { can_write = (D_INTERNAL_ARCHIVE_CAN_WRITE_ZIP != 0) };

    /**
     * @brief Gives the format's id.
     *
     * @return format_id_zip.
     */
    static
    format_id id()
    {
        return format_id_zip;
    }

    /**
     * @brief Gives the format's name, for messages.
     *
     * @return "zip".
     */
    static
    const char* name()
    {
        return "zip";
    }
};

// format_traits<formats::tar>
//   trait: ustar.
template<>
struct format_traits<formats::tar>
{
    enum { can_read  = (D_INTERNAL_ARCHIVE_CAN_READ_TAR  != 0) };
    enum { can_write = (D_INTERNAL_ARCHIVE_CAN_WRITE_TAR != 0) };

    /**
     * @brief Gives the format's id.
     *
     * @return format_id_tar.
     */
    static
    format_id id()
    {
        return format_id_tar;
    }

    /**
     * @brief Gives the format's name, for messages.
     *
     * @return "tar".
     */
    static
    const char* name()
    {
        return "tar";
    }
};

// format_traits<formats::gz>
//   trait: single gzip stream.
template<>
struct format_traits<formats::gz>
{
    enum { can_read  = (D_INTERNAL_ARCHIVE_CAN_READ_GZ  != 0) };
    enum { can_write = (D_INTERNAL_ARCHIVE_CAN_WRITE_GZ != 0) };

    /**
     * @brief Gives the format's id.
     *
     * @return format_id_gz.
     */
    static
    format_id id()
    {
        return format_id_gz;
    }

    /**
     * @brief Gives the format's name, for messages.
     *
     * @return "gz".
     */
    static
    const char* name()
    {
        return "gz";
    }
};

// format_traits<formats::tar_gz>
//   trait: gzip-wrapped tar.
template<>
struct format_traits<formats::tar_gz>
{
    enum { can_read  = (D_INTERNAL_ARCHIVE_CAN_READ_GZ   != 0) };
    enum { can_write = (D_INTERNAL_ARCHIVE_CAN_WRITE_TGZ != 0) };

    /**
     * @brief Gives the format's id.
     *
     * @return format_id_tar_gz.
     */
    static
    format_id id()
    {
        return format_id_tar_gz;
    }

    /**
     * @brief Gives the format's name, for messages.
     *
     * @return "tar.gz".
     */
    static
    const char* name()
    {
        return "tar.gz";
    }
};

// format_traits<formats::sevenzip>
//   trait: 7z.
template<>
struct format_traits<formats::sevenzip>
{
    enum { can_read  = (D_INTERNAL_ARCHIVE_CAN_READ_7Z  != 0) };
    enum { can_write = (D_INTERNAL_ARCHIVE_CAN_WRITE_7Z != 0) };

    /**
     * @brief Gives the format's id.
     *
     * @return format_id_sevenzip.
     */
    static
    format_id id()
    {
        return format_id_sevenzip;
    }

    /**
     * @brief Gives the format's name, for messages.
     *
     * @return "7z".
     */
    static
    const char* name()
    {
        return "7z";
    }
};

// format_traits<formats::rar>
//   trait: RAR. write requires the rar/WinRAR tool.
template<>
struct format_traits<formats::rar>
{
    enum { can_read  = (D_INTERNAL_ARCHIVE_CAN_READ_RAR  != 0) };
    enum { can_write = (D_INTERNAL_ARCHIVE_CAN_WRITE_RAR != 0) };

    /**
     * @brief Gives the format's id.
     *
     * @return format_id_rar.
     */
    static
    format_id id()
    {
        return format_id_rar;
    }

    /**
     * @brief Gives the format's name, for messages.
     *
     * @return "rar".
     */
    static
    const char* name()
    {
        return "rar";
    }
};


//==============================================================================
// 4.  OPTIONS
//==============================================================================

// DArchiveOptions
//   struct: tuning knobs passed to a creation call.  The full, format-aware
// definition lives in archive_options.hpp, included above.
//
//   Unlike DCompressOptions - which now DERIVES from its kernel struct at zero
// cost - DArchiveOptions is a parallel shape with an explicit lowering, because
// five of its knobs are text and the C++ vocabulary for text is std::string
// while the kernel's is a borrowed span.  That asymmetry is deliberate and its
// cost is recorded in archive_options.hpp; read that note before editing either
// field list.


//==============================================================================
// 5.  DISPATCH LEAVES (defined in archive.cpp)
//==============================================================================

//   These are now ADAPTERS, not implementations: each lowers the C++ types to
// the kernel's borrowed forms and calls in.  No format knowledge remains in
// archive.cpp.
NS_INTERNAL
    /**
     * @brief Builds an archive of a range of entries.
     *
     * @param[in]  _fmt    the format.
     * @param[in]  _items  the first entry; null with a non-zero `_count` is
     *                     refused.
     * @param[in]  _count  how many entries.
     * @param[in]  _opt    the options.
     * @param[out] _out    the archive's bytes.
     * @return status_ok, or why it failed.
     */
    status
    archive_create(
        format_id              _fmt,
        const DArchiveEntry*   _items,
        std::size_t            _count,
        const DArchiveOptions& _opt,
        byte_blob&             _out
    );

    /**
     * @brief Extracts an archive's members.
     *
     * @param[in]  _fmt  the format.
     * @param[in]  _in   the archive's first byte.
     * @param[in]  _n    how many bytes.
     * @param[out] _out  the members.
     * @return status_ok, or why it failed.
     */
    status
    archive_extract(
        format_id   _fmt,
        const char* _in,
        std::size_t _n,
        entry_list& _out
    );

    /**
     * @brief Tells whether this build can write a format.
     *
     * @param[in] _fmt  the format.
     * @return true if it can.
     */
    bool
    format_can_write(
        format_id _fmt
    );

    /**
     * @brief Tells whether this build can read a format.
     *
     * @param[in] _fmt  the format.
     * @return true if it can.
     */
    bool
    format_can_read(
        format_id _fmt
    );
NS_END  // namespace internal


//==============================================================================
// 6.  NON-THROWING TEMPLATE API
//==============================================================================

/**
 * @brief Builds an archive of entries, without throwing.
 *
 * @tparam     Format  the format's tag.
 * @param[in]  _items  the entries.
 * @param[out] _out    the archive's bytes.
 * @param[in]  _opt    the options.
 * @return status_ok, or why it failed.
 */
template<typename Format>
status
try_archive(
    const entry_list&      _items,
    byte_blob&             _out,
    const DArchiveOptions& _opt = DArchiveOptions()
)
{
    const DArchiveEntry* first;

    // an empty vector must not be indexed; pass a null base with count 0
    first = _items.empty() ? (const DArchiveEntry*)0 : &_items[0];

    return internal::archive_create(format_traits<Format>::id(),
                                    first,
                                    _items.size(),
                                    _opt,
                                    _out);
}

/**
 * @brief Extracts an archive's members, without throwing.
 *
 * @tparam     Format  the format's tag.
 * @param[in]  _in     the archive's bytes.
 * @param[out] _out    the members.
 * @return status_ok, or why it failed.
 */
template<typename Format>
status
try_extract(
    const byte_blob& _in,
    entry_list&      _out
)
{
    return internal::archive_extract(format_traits<Format>::id(),
                                     _in.data(),
                                     _in.size(),
                                     _out);
}

/**
 * @brief Tells whether this build can write a format.
 *
 * @tparam Format  the format's tag.
 * @return true if it can.
 */
template<typename Format>
bool
format_is_writable()
{
    return internal::format_can_write(format_traits<Format>::id());
}

/**
 * @brief Tells whether this build can read a format.
 *
 * @tparam Format  the format's tag.
 * @return true if it can.
 */
template<typename Format>
bool
format_is_readable()
{
    return internal::format_can_read(format_traits<Format>::id());
}


//==============================================================================
// 7.  THROWING CONVENIENCE API
//==============================================================================

#if D_INTERNAL_COMPRESS_EXCEPTIONS

// DArchiveError
//   class: exception thrown by the convenience API on failure.
class DArchiveError : public std::runtime_error
{
public:
    /**
     * @brief Constructs the error archive() and extract() throw.
     *
     * @param[in] _what  the message: the call, the format and the status.
     */
    explicit
    DArchiveError(
        const std::string& _what
    )
        : std::runtime_error(_what)
    {}
};

/**
 * @brief Builds an archive of entries.
 *
 * @tparam    Format  the format's tag.
 * @param[in] _items  the entries.
 * @param[in] _opt    the options.
 * @return the archive's bytes.
 */
template<typename Format>
byte_blob
archive(
    const entry_list&      _items,
    const DArchiveOptions& _opt = DArchiveOptions()
)
{
    byte_blob out;
    status      s;

    s = try_archive<Format>(_items,
                            out,
                            _opt);

    // raise on any non-success status
    if (s != status_ok)
    {
        throw DArchiveError(std::string("archive<")
                            + format_traits<Format>::name()
                            + ">: "
                            + status_message(s));
    }

    return out;
}

/**
 * @brief Extracts an archive's members.
 *
 * @tparam    Format  the format's tag.
 * @param[in] _in     the archive's bytes.
 * @return the members.
 */
template<typename Format>
entry_list
extract(
    const byte_blob& _in
)
{
    entry_list out;
    status     s;

    s = try_extract<Format>(_in,
                            out);

    // raise on any non-success status
    if (s != status_ok)
    {
        throw DArchiveError(std::string("extract<")
                            + format_traits<Format>::name()
                            + ">: "
                            + status_message(s));
    }

    return out;
}

#endif  // D_INTERNAL_COMPRESS_EXCEPTIONS

NS_END  // djinterp

#endif  // DTEST_PACK_USE_FACADE_DOUBLE

#endif  // DJINTERP_UTIL_ARCHIVE_HPP
