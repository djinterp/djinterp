/*******************************************************************************
* djinterp [utility]                                                compress.hpp
*
* The portable compression facade: one interface, from C++98 to C++23 and on
* every OS, for compressing and decompressing buffers.
*   The user selects a codec with a tag type and the call dispatches, at
* runtime, to whichever backend env_compress.h detected for this build.
*
*   Tag dispatch (rather than an enum class) keeps the public surface identical
* across every C++ standard. Thin template entry points forward to non-template
* leaves defined in compress.cpp, so backend code is compiled once.
*
*   Codecs: store, deflate, zlib, gzip, bzip2, xz, zstd, lz4, brotli
*
*   Availability: each codec maps to a D_ENV_COMPRESSION_* capability flag.
* Unavailable codecs compile fine and return status_unavailable at runtime;
* query at compile time with codec_traits<Codec>::is_available.
*
*   Re-based onto the shared kernel (2026-07-30). The public surface above is
* unchanged. What changed is where the definitions come from. This header used
* to declare its status type, `DCodecId` and the option set itself, in parallel
* with the C fork's own copies - two definitions of one formal object, so parity
* was a coincidence rather than a construction. All three now come from
* compress_common.h, which both languages compile.
*
*   The C++ spellings are preserved as aliases plus named constants, not as
* fresh enums: `status_ok`, `codec_id_gzip` and `deflate_strategy_rle` still
* work, over one underlying declaration.
*
*   The backend code is gone from compress.cpp. What remains there is three
* adapter functions that lower a DByteBlob to the kernel's sink and call in.
*
*   Three things a caller may notice:
*     1. The status type gained members and its numeric values moved. The
*        kernel distinguishes failures the request caused (unavailable, corrupt
*        input, wrong password) from failures the machinery hit (buffer too
*        small, out of memory), and puts them in disjoint numeric ranges so a
*        caller can ask "is this retryable?" by range instead of by enumerating
*        cases. Every previous enumerator still exists and still means what it
*        did. Code that compares against the names is unaffected; code that
*        persisted or transmitted the integer value is not. Nothing in this
*        facade or in archive.hpp did that - both only ever compare against
*        status_ok - but an external caller might have.
*
*     2. A default-constructed DCompressOptions is pristine, not zero. See
*        compress_options.hpp; the short version is that 0 is a meaningful value
*        for most of these knobs, so a zero-filled set is a fully-specified
*        request wearing the costume of an untouched one.
*
*     3. The status type is DPackStatus, from 0.9.0-rc.1; it was `status`, the
*        name filesys's snapshot call has, so a unit could not include both.
*        The status_* constants keep their names.
*
* HOW TO USE
* ----------
*   Name a codec by its tag and compress or decompress a buffer. Each call
* returns a status, status_ok or why it failed, and writes its bytes to the
* buffer it is given:
*
*     using namespace djinterp::codecs;
*
*     DByteBlob   packed;
*     DByteBlob   back;
*     DPackStatus s = try_compress<gzip>(data, packed);
*
*     if (s == status_ok)
*     {
*         s = try_decompress<gzip>(packed, back);
*     }
*
* OPTIONS
* -------
*   The codec, a tag at compile time; the DCompressOptions
* (compress_options.hpp) given to each call.
*
* CONFIGURATION
* -------------
*   The compression kernel's D_CFG_COMPRESS_* knobs
* (config/c/util/compress/cfg_compress.h) reach it through compress_common.h:
* which codecs are compiled in, determinism, sizes and defaults, and the range
* checks.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/util/compress/compress.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.23
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SHARED TYPES
    ------------
2.  CODEC TAGS AND IDENTIFIERS
    --------------------------
3.  CODEC TRAITS
    ------------
4.  OPTIONS
    -------
5.  DISPATCH LEAVES (defined in compress.cpp)
    -----------------------------------------
6.  GZIP'S HEADER
    -------------
7.  NON-THROWING TEMPLATE API
    -------------------------
*/

#ifndef DJINTERP_UTIL_COMPRESS_HPP
#define DJINTERP_UTIL_COMPRESS_HPP 1

// A test build that defines DTEST_PACK_USE_FACADE_DOUBLE gets the recording
// double instead of this facade, wherever this header is reached, so a unit
// never holds both (the owner's ruling of 2026.10.02, lane 4's Q4). The
// double keeps its own path-derived guard: the guard rule has no exceptions.
#ifdef DTEST_PACK_USE_FACADE_DOUBLE
    // djinterp
    #include "../../../modules/test/cpp/pack_facade/compress.hpp"  // the double
#else

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../djinterp.hpp"                          // framework root
#include "../../../env/util/compress/env_compress.h"  // D_ENV_COMPRESSION_*,
                                                      // for this facade's users
#include "../../../c/util/compress/compress_common.h"  // statuses, DCodecId,
                                                       // the transforms
#include "./compress_options.hpp"  // DCompressOptions (full, codec-aware)


NS_DJINTERP


//==============================================================================
// 1.  SHARED TYPES
//==============================================================================

// DByteBlob
//   type: binary blob container. std::string is used because it is available
// in every C++ standard, tracks its own length (so embedded NULs are safe),
// and exposes contiguous data() / size() access.
typedef std::string DByteBlob;

// DPackStatus
//   type: result code returned by every non-throwing operation.  An ALIAS of
// the kernel's enum, not a second declaration - so a status crossing the
// language boundary needs no translation and cannot be translated wrongly.
typedef enum dj_pack_status DPackStatus;

//   The original six enumerators, preserved.  A caller writing `status_ok` or
// `status_unavailable` is unaffected by the re-basing.
D_CONSTEXPR_INLINE_VAR DPackStatus status_ok               =
    D_PACK_STATUS_OK;
D_CONSTEXPR_INLINE_VAR DPackStatus status_unavailable      =
    D_PACK_STATUS_UNAVAILABLE;
D_CONSTEXPR_INLINE_VAR DPackStatus status_invalid_argument =
    D_PACK_STATUS_INVALID_ARGUMENT;
D_CONSTEXPR_INLINE_VAR DPackStatus status_unsupported      =
    D_PACK_STATUS_UNSUPPORTED;
D_CONSTEXPR_INLINE_VAR DPackStatus status_backend_error    =
    D_PACK_STATUS_BACKEND_ERROR;
//   status_buffer_error was documented as "allocation or size-overflow
// failure", which the kernel now splits in two because they call for different
// responses: a buffer that is merely too small can be grown and retried, and
// an allocation that failed cannot.  The old name keeps the retryable meaning.
D_CONSTEXPR_INLINE_VAR DPackStatus status_buffer_error     =
    D_PACK_STATUS_BUFFER_TOO_SMALL;

//   New, from the kernel: distinctions a facade over real backends needs and
// could not previously express.
D_CONSTEXPR_INLINE_VAR DPackStatus status_corrupt_input    =
    D_PACK_STATUS_CORRUPT_INPUT;
D_CONSTEXPR_INLINE_VAR DPackStatus status_truncated_input  =
    D_PACK_STATUS_TRUNCATED_INPUT;
D_CONSTEXPR_INLINE_VAR DPackStatus status_wrong_password   =
    D_PACK_STATUS_WRONG_PASSWORD;
D_CONSTEXPR_INLINE_VAR DPackStatus status_no_memory        =
    D_PACK_STATUS_NO_MEMORY;

/**
 * @brief Describes a status code.
 *
 * @param[in] _s  the status.
 * @return a static, human-readable description.
 */
inline
const char*
status_message(
    DPackStatus _s
)
{
    return d_pack_status_message(_s);
}

/**
 * @brief Tells whether a status says the request was sound and only the
 *        machinery ran short, so growing a buffer and calling again may
 *        succeed.
 *
 * @note A formal failure is never retryable, which is why the two kinds occupy
 *       ranges that do not meet.
 *
 * @param[in] _s  the status.
 * @return true for status_buffer_error.
 */
inline
bool
status_is_retryable(
    DPackStatus _s
)
{
    return (_s == status_buffer_error);
}


//==============================================================================
// 2.  CODEC TAGS AND IDENTIFIERS
//==============================================================================

namespace codecs
{
    // store
    //   tag: no compression; bytes are copied verbatim.
    struct store
    {};

    // deflate
    //   tag: raw DEFLATE stream (RFC 1951), no header or trailer.
    struct deflate
    {};

    // zlib
    //   tag: zlib-wrapped DEFLATE (RFC 1950).
    struct zlib
    {};

    // gzip
    //   tag: gzip-wrapped DEFLATE (RFC 1952).
    struct gzip
    {};

    // bzip2
    //   tag: bzip2 (.bz2) stream.
    struct bzip2
    {};

    // xz
    //   tag: xz / lzma stream (liblzma).
    struct xz
    {};

    // zstd
    //   tag: Zstandard stream.
    struct zstd
    {};

    // lz4
    //   tag: LZ4 frame stream.
    struct lz4
    {};

    // brotli
    //   tag: Brotli stream.
    struct brotli
    {};
}  // namespace codecs

// DCodecId
//   type: stable runtime identifier for a codec, used by the dispatch leaves.
// An ALIAS of the kernel's enum.  The values are unchanged from the previous
// declaration (store = 0 through brotli = 8) and are pinned explicitly in the
// kernel, because test_packaging.hpp's bridge passes them by value and an
// implicit ordering is one insertion away from selecting the wrong codec.
typedef enum dj_codec_id DCodecId;

D_CONSTEXPR_INLINE_VAR DCodecId codec_id_store   = D_CODEC_ID_STORE;
D_CONSTEXPR_INLINE_VAR DCodecId codec_id_deflate = D_CODEC_ID_DEFLATE;
D_CONSTEXPR_INLINE_VAR DCodecId codec_id_zlib    = D_CODEC_ID_ZLIB;
D_CONSTEXPR_INLINE_VAR DCodecId codec_id_gzip    = D_CODEC_ID_GZIP;
D_CONSTEXPR_INLINE_VAR DCodecId codec_id_bzip2   = D_CODEC_ID_BZIP2;
D_CONSTEXPR_INLINE_VAR DCodecId codec_id_xz      = D_CODEC_ID_XZ;
D_CONSTEXPR_INLINE_VAR DCodecId codec_id_zstd    = D_CODEC_ID_ZSTD;
D_CONSTEXPR_INLINE_VAR DCodecId codec_id_lz4     = D_CODEC_ID_LZ4;
D_CONSTEXPR_INLINE_VAR DCodecId codec_id_brotli  = D_CODEC_ID_BROTLI;


//==============================================================================
// 3.  CODEC TRAITS
//==============================================================================

// codec_traits
//   trait: maps a codec tag to its runtime id, availability, and name. The
// primary template is intentionally left undefined so that an unknown tag is a
// compile error. is_available is a compile-time constant (0/1) drawn from the
// env_compress.h capability flags.
template<typename Codec>
struct codec_traits;

// codec_traits<codecs::store>
//   trait: store is always available - the kernel implements it
// unconditionally, which is what keeps a build with no third-party codec a
// working build rather than a degraded one.
template<>
struct codec_traits<codecs::store>
{
    enum
    {
        is_available = 1
    };

    /**
     * @brief Gives the codec's id.
     *
     * @return codec_id_store.
     */
    static
    DCodecId id()
    {
        return codec_id_store;
    }

    /**
     * @brief Gives the codec's name, for messages.
     *
     * @return "store".
     */
    static
    const char* name()
    {
        return "store";
    }
};

// codec_traits<codecs::deflate>
//   trait: raw DEFLATE, available from any DEFLATE provider.
template<>
struct codec_traits<codecs::deflate>
{
    enum
    {
        is_available = (D_INTERNAL_COMPRESS_DEFLATE != 0)
    };

    /**
     * @brief Gives the codec's id.
     *
     * @return codec_id_deflate.
     */
    static
    DCodecId id()
    {
        return codec_id_deflate;
    }

    /**
     * @brief Gives the codec's name, for messages.
     *
     * @return "deflate".
     */
    static
    const char* name()
    {
        return "deflate";
    }
};

// codec_traits<codecs::zlib>
//   trait: zlib-wrapped DEFLATE.
template<>
struct codec_traits<codecs::zlib>
{
    enum
    {
        is_available = (D_INTERNAL_COMPRESS_ZLIB_WRAP != 0)
    };

    /**
     * @brief Gives the codec's id.
     *
     * @return codec_id_zlib.
     */
    static
    DCodecId id()
    {
        return codec_id_zlib;
    }

    /**
     * @brief Gives the codec's name, for messages.
     *
     * @return "zlib".
     */
    static
    const char* name()
    {
        return "zlib";
    }
};

// codec_traits<codecs::gzip>
//   trait: gzip-wrapped DEFLATE (any gzip-container provider).
template<>
struct codec_traits<codecs::gzip>
{
    enum
    {
        is_available = (D_INTERNAL_COMPRESS_GZIP_WRAP != 0)
    };

    /**
     * @brief Gives the codec's id.
     *
     * @return codec_id_gzip.
     */
    static
    DCodecId id()
    {
        return codec_id_gzip;
    }

    /**
     * @brief Gives the codec's name, for messages.
     *
     * @return "gzip".
     */
    static
    const char* name()
    {
        return "gzip";
    }
};

// codec_traits<codecs::bzip2>
//   trait: bzip2.
template<>
struct codec_traits<codecs::bzip2>
{
    enum
    {
        is_available = (D_INTERNAL_COMPRESS_BZIP2 != 0)
    };

    /**
     * @brief Gives the codec's id.
     *
     * @return codec_id_bzip2.
     */
    static
    DCodecId id()
    {
        return codec_id_bzip2;
    }

    /**
     * @brief Gives the codec's name, for messages.
     *
     * @return "bzip2".
     */
    static
    const char* name()
    {
        return "bzip2";
    }
};

// codec_traits<codecs::xz>
//   trait: xz / lzma.
template<>
struct codec_traits<codecs::xz>
{
    enum
    {
        is_available = (D_INTERNAL_COMPRESS_LZMA != 0)
    };

    /**
     * @brief Gives the codec's id.
     *
     * @return codec_id_xz.
     */
    static
    DCodecId id()
    {
        return codec_id_xz;
    }

    /**
     * @brief Gives the codec's name, for messages.
     *
     * @return "xz".
     */
    static
    const char* name()
    {
        return "xz";
    }
};

// codec_traits<codecs::zstd>
//   trait: Zstandard.
template<>
struct codec_traits<codecs::zstd>
{
    enum
    {
        is_available = (D_INTERNAL_COMPRESS_ZSTD != 0)
    };

    /**
     * @brief Gives the codec's id.
     *
     * @return codec_id_zstd.
     */
    static
    DCodecId id()
    {
        return codec_id_zstd;
    }

    /**
     * @brief Gives the codec's name, for messages.
     *
     * @return "zstd".
     */
    static
    const char* name()
    {
        return "zstd";
    }
};

// codec_traits<codecs::lz4>
//   trait: LZ4 frame.
template<>
struct codec_traits<codecs::lz4>
{
    enum
    {
        is_available = (D_INTERNAL_COMPRESS_LZ4 != 0)
    };

    /**
     * @brief Gives the codec's id.
     *
     * @return codec_id_lz4.
     */
    static
    DCodecId id()
    {
        return codec_id_lz4;
    }

    /**
     * @brief Gives the codec's name, for messages.
     *
     * @return "lz4".
     */
    static
    const char* name()
    {
        return "lz4";
    }
};

// codec_traits<codecs::brotli>
//   trait: Brotli (requires both encoder and decoder).
template<>
struct codec_traits<codecs::brotli>
{
    enum
    {
        is_available = (D_INTERNAL_COMPRESS_BROTLI != 0)
    };

    /**
     * @brief Gives the codec's id.
     *
     * @return codec_id_brotli.
     */
    static
    DCodecId id()
    {
        return codec_id_brotli;
    }

    /**
     * @brief Gives the codec's name, for messages.
     *
     * @return "brotli".
     */
    static
    const char* name()
    {
        return "brotli";
    }
};


//==============================================================================
// 4.  OPTIONS
//==============================================================================

// DCompressOptions
//   struct: tuning knobs passed to a compression call.  Defined in
// compress_options.hpp, which now DERIVES it from the kernel's
// dj_compress_options at zero cost rather than declaring a parallel copy.  The
// dispatch leaves read `level` plus whichever per-codec block matches the
// selected codec - and the kernel resolves any knob left UNSET from its own
// pinned default table, so C and C++ hand a backend identical parameters.


//==============================================================================
// 5.  DISPATCH LEAVES (defined in compress.cpp)
//==============================================================================
//   These are now ADAPTERS, not implementations.  Each lowers a DByteBlob to a
// dj_pack_sink and calls the kernel; there is no backend code left in
// compress.cpp.  They remain non-template and out-of-line so the template
// entry points below stay thin and the kernel is called from one place.

namespace internal
{
    /**
     * @brief Compresses a range of bytes.
     *
     * @param[in]  _id   the codec.
     * @param[in]  _in   the first byte.
     * @param[in]  _n    how many bytes.
     * @param[in]  _opt  the options.
     * @param[out] _out  the compressed bytes.
     * @return status_ok, or why it failed.
     */
    DPackStatus
    compress_buffer(
        DCodecId                _id,
        const char*             _in,
        std::size_t             _n,
        const DCompressOptions& _opt,
        DByteBlob&              _out
    );

    /**
     * @brief Decompresses a range of bytes.
     *
     * @param[in]  _id   the codec.
     * @param[in]  _in   the first byte.
     * @param[in]  _n    how many bytes.
     * @param[out] _out  the decompressed bytes.
     * @return status_ok, or why it failed.
     */
    DPackStatus
    decompress_buffer(
        DCodecId    _id,
        const char* _in,
        std::size_t _n,
        DByteBlob&  _out
    );

    /**
     * @brief Tells whether this build has a codec.
     *
     * @param[in] _id  the codec.
     * @return true if it has.
     */
    bool
    codec_available(
        DCodecId _id
    );
}  // namespace internal


//==============================================================================
// 6.  GZIP'S HEADER
//==============================================================================
//   RFC 1952 lets a gzip stream carry the original file's name (FNAME), its
// modification time (MTIME) and the system that wrote it (OS). codecs::gzip
// writes no name and no time, and reads past all three, so its output is the
// same on every machine; the gzip pair below writes and reads them, through
// the kernel's d_compress_gzip_to_sink and d_decompress_gzip_to_sink. With a
// default DGzipHeader, writing gives codecs::gzip's bytes exactly.

// gzip_name_max
//   constant: the longest name read back whole, in bytes. A longer one is cut
// to it, and the header says name_truncated.
D_CONSTEXPR_INLINE_VAR std::size_t gzip_name_max = 65536u;

// DGzipHeader
//   struct: the parts of a gzip header a caller chooses and reads back.
// `name` is FNAME, empty for none; it is written as the bytes given, and
// can't hold a NUL, since the field ends at one. `mtime` is MTIME, seconds
// since 1970-01-01 UTC, 0 for none. `os` is the OS byte, 0 to 255; writing,
// it may be gzip_os_default (the options' gzip.os) or gzip_os_zlib.
// `name_truncated` is set by reading, for a name past gzip_name_max.
struct DGzipHeader
{
    std::string name;
    uint32_t    mtime;
    int32_t     os;
    bool        name_truncated;

    /**
     * @brief Constructs an empty gzip header: no name, mtime 0, and the OS byte
     *        left to the options' gzip.os.
     */
    DGzipHeader()
        : name(),
          mtime(0u),
          os(D_GZIP_OS_DEFAULT),
          name_truncated(false)
    {}
};

namespace internal
{
    /**
     * @brief Compresses a range of bytes as gzip, with a header.
     *
     * @param[in]  _in      the first byte.
     * @param[in]  _n       how many bytes.
     * @param[in]  _opt     the options.
     * @param[in]  _header  the header's name, time and OS byte.
     * @param[out] _out     the gzip stream.
     * @return status_ok, or why it failed.
     */
    DPackStatus
    compress_gzip_buffer(
        const char*             _in,
        std::size_t             _n,
        const DCompressOptions& _opt,
        const DGzipHeader&      _header,
        DByteBlob&              _out
    );

    /**
     * @brief Decompresses a gzip stream's first member, reading its header.
     *
     * @param[in]  _in      the first byte.
     * @param[in]  _n       how many bytes.
     * @param[out] _header  the member's header.
     * @param[out] _out     the decompressed bytes.
     * @return status_ok, or why it failed.
     */
    DPackStatus
    decompress_gzip_buffer(
        const char*  _in,
        std::size_t  _n,
        DGzipHeader& _header,
        DByteBlob&   _out
    );
}  // namespace internal


//==============================================================================
// 7.  NON-THROWING TEMPLATE API
//==============================================================================

/**
 * @brief Compresses bytes, without throwing.
 *
 * @tparam     Codec  the codec's tag.
 * @param[in]  _in    the bytes.
 * @param[out] _out   the compressed bytes.
 * @param[in]  _opt   the options.
 * @return status_ok, or why it failed.
 */
template<typename Codec>
DPackStatus
try_compress(
    const DByteBlob&        _in,
    DByteBlob&              _out,
    const DCompressOptions& _opt = DCompressOptions()
)
{
    return internal::compress_buffer(codec_traits<Codec>::id(),
                                     _in.data(),
                                     _in.size(),
                                     _opt,
                                     _out);
}

/**
 * @brief Decompresses bytes, without throwing.
 *
 * @tparam     Codec  the codec's tag.
 * @param[in]  _in    the compressed bytes.
 * @param[out] _out   the bytes.
 * @return status_ok, or why it failed.
 */
template<typename Codec>
DPackStatus
try_decompress(
    const DByteBlob& _in,
    DByteBlob&       _out
)
{
    return internal::decompress_buffer(codec_traits<Codec>::id(),
                                       _in.data(),
                                       _in.size(),
                                       _out);
}

/**
 * @brief Tells whether this build has a codec.
 *
 * @tparam Codec  the codec's tag.
 * @return true if it has.
 */
template<typename Codec>
bool
codec_is_available()
{
    return internal::codec_available(codec_traits<Codec>::id());
}

/**
 * @brief Compresses bytes as gzip, writing a header's name, time and OS byte,
 *        without throwing.
 *
 * @param[in]  _in      the bytes.
 * @param[out] _out     the gzip stream.
 * @param[in]  _header  the header.
 * @param[in]  _opt     the options.
 * @return status_ok, or why it failed; status_invalid_argument for a name
 *         holding a NUL.
 */
inline
DPackStatus
try_compress_gzip(
    const DByteBlob&        _in,
    DByteBlob&              _out,
    const DGzipHeader&      _header,
    const DCompressOptions& _opt = DCompressOptions()
)
{
    return internal::compress_gzip_buffer(_in.data(),
                                          _in.size(),
                                          _opt,
                                          _header,
                                          _out);
}

/**
 * @brief Decompresses a gzip stream's first member, reading its name, time and
 *        OS byte, without throwing.
 *
 * @param[in]  _in      the gzip stream.
 * @param[out] _out     the bytes.
 * @param[out] _header  the member's header; a default header on failure.
 * @return status_ok, or why it failed.
 */
inline
DPackStatus
try_decompress_gzip(
    const DByteBlob& _in,
    DByteBlob&       _out,
    DGzipHeader&     _header
)
{
    return internal::decompress_gzip_buffer(_in.data(),
                                            _in.size(),
                                            _header,
                                            _out);
}

NS_END  // djinterp

#endif  // DTEST_PACK_USE_FACADE_DOUBLE


#endif  // DJINTERP_UTIL_COMPRESS_HPP
