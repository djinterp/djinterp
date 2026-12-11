/*******************************************************************************
* djinterp [cpp][utility]                                    archive_options.hpp
*
* Container tuning knobs for the C++ facade - re-based onto the shared kernel,
* but not the same way DCompressOptions was, and the difference is worth
* understanding before editing either.
*
*   The asymmetry. DCompressOptions derives from dj_compress_options at zero
* cost, because every one of its fifty knobs is numeric. DArchiveOptions cannot:
* five of its knobs are text - the archive comment, three passwords, and the
* gzip original filename - and the C++ vocabulary for text is std::string while
* the kernel's is a borrowed span (pointer plus length, owning nothing). A type
* holding std::string cannot also be a type holding dj_pack_text.
*
*   So this one is a parallel shape with an explicit lowering. That is a real
* cost - a second field list that can drift from the kernel's, and a copy at
* every dispatch - and it is accepted because the alternative is worse: making
* the C++ facade speak borrowed spans would push lifetime management onto every
* caller of a convenience API, to save one struct copy per archive. Goals §4
* permits a cost demanded by another goal; it forbids an unnecessary one. This
* is the former, and recording which is the point of this paragraph.
*
*   Lifetime, stated once. lower() returns a dj_archive_options whose text spans
* point into this object. It is valid for exactly as long as this object lives
* unmodified. Every use in archive.cpp takes the lowering as a local, uses it
* within one call, and discards it - which is the only pattern that is obviously
* correct, and the only one this header endorses.
*
*   What is shared anyway. The embedded codec block is a DCompressOptions, which
* is a dj_compress_options, so the fifty codec knobs have one definition even
* here. Only the container layer is duplicated, and only because of the five
* strings.
*
*   Portability. Target floor is C++98. The effective floor today is C++11, and
* not because of anything in this header - djinterp.hpp gates below it outright
* ("djinterp requires C++11 or later"), so no header that includes it can
* compile at C++98 regardless of what it uses. Nothing here needs C++11 in its
* own right, so this returns to the target floor the day the gate moves.
* Verified building at C++11, C++17 and C++20.
*
* HOW TO USE
* ----------
*   Start from a preset or a default-constructed set, change what matters, and
* pass it to archive():
*
*     DArchiveOptions opt = level_options(9);
*
*     opt.comment = "nightly";
*     byte_blob blob = archive<formats::zip>(entries, opt);
*
*   describe_diff_from_default says what a set changes.
*
* OPTIONS
* -------
*   Every field of DArchiveOptions and its blocks, at run time; a knob left
* unset resolves to the kernel's default.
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
* path:      /inc/djinterp/cpp/util/archive/archive_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.23
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOB CONSTANT SETS
    ------------------
2.  PER-FORMAT BLOCKS
    -----------------
3.  THE OPTION SET
    --------------
4.  COMPARISON
    ----------
5.  PER-FORMAT BLOCK COMPARISON
    ---------------------------
6.  PRISTINE-DEFAULT PREDICATES
    ---------------------------
7.  DIFF DESCRIPTION
    ----------------
8.  OPTION BUILDERS
    ---------------
*/

#ifndef DJINTERP_UTIL_ARCHIVE_OPTIONS_HPP
#define DJINTERP_UTIL_ARCHIVE_OPTIONS_HPP 1

// std
#include <cstring>  // std::strchr, std::strlen
#include <string>   // std::string
// djinterp
#include "../../djinterp.hpp"                        // framework root
#include "../../../c/util/archive/archive_common.h"  // dj_zip_method
#include "../compress/compress_options.hpp"          // DCompressOptions


NS_DJINTERP


//==============================================================================
// 1.  KNOB CONSTANT SETS
//==============================================================================
//   Aliases of the kernel's enums plus named constants, exactly as
// compress_options.hpp does: one declaration, two vocabularies.

// zip_method
//   type: the kernel's dj_zip_method, with its constants below.
typedef enum dj_zip_method zip_method;
D_STATIC const zip_method zip_method_store   = D_ZIP_METHOD_STORE;
D_STATIC const zip_method zip_method_deflate = D_ZIP_METHOD_DEFLATE;
D_STATIC const zip_method zip_method_bzip2   = D_ZIP_METHOD_BZIP2;
D_STATIC const zip_method zip_method_lzma    = D_ZIP_METHOD_LZMA;
D_STATIC const zip_method zip_method_zstd    = D_ZIP_METHOD_ZSTD;
D_STATIC const zip_method zip_method_xz      = D_ZIP_METHOD_XZ;

// zip_encryption
//   type: the kernel's dj_zip_encryption, with its constants below.
typedef enum dj_zip_encryption zip_encryption;
D_STATIC const zip_encryption zip_encryption_none    = D_ZIP_ENCRYPTION_NONE;
D_STATIC const zip_encryption zip_encryption_legacy  = D_ZIP_ENCRYPTION_LEGACY;
D_STATIC const zip_encryption zip_encryption_aes_128 = D_ZIP_ENCRYPTION_AES_128;
D_STATIC const zip_encryption zip_encryption_aes_192 = D_ZIP_ENCRYPTION_AES_192;
D_STATIC const zip_encryption zip_encryption_aes_256 = D_ZIP_ENCRYPTION_AES_256;

// tar_format
//   type: the kernel's dj_tar_format, with its constants below.
typedef enum dj_tar_format tar_format;
D_STATIC const tar_format tar_format_ustar = D_TAR_FORMAT_USTAR;
D_STATIC const tar_format tar_format_gnu   = D_TAR_FORMAT_GNU;
D_STATIC const tar_format tar_format_pax   = D_TAR_FORMAT_PAX;
D_STATIC const tar_format tar_format_v7    = D_TAR_FORMAT_V7;

// sevenzip_method
//   type: the kernel's dj_sevenzip_method, with its constants below.
typedef enum dj_sevenzip_method sevenzip_method;
D_STATIC const sevenzip_method sevenzip_method_lzma2   =
    D_SEVENZIP_METHOD_LZMA2;
D_STATIC const sevenzip_method sevenzip_method_lzma    =
    D_SEVENZIP_METHOD_LZMA;
D_STATIC const sevenzip_method sevenzip_method_bzip2   =
    D_SEVENZIP_METHOD_BZIP2;
D_STATIC const sevenzip_method sevenzip_method_deflate =
    D_SEVENZIP_METHOD_DEFLATE;
D_STATIC const sevenzip_method sevenzip_method_zstd    =
    D_SEVENZIP_METHOD_ZSTD;
D_STATIC const sevenzip_method sevenzip_method_copy    =
    D_SEVENZIP_METHOD_COPY;

// archive_knob_unset
//   constant: the pristine value of a numeric container knob, re-exported so a
// C++ caller can test "was this touched?" without naming a D_ prefixed macro.
// Aliases D_ARCHIVE_KNOB_UNSET.
D_STATIC const int archive_knob_unset = D_ARCHIVE_KNOB_UNSET;


//==============================================================================
// 2.  PER-FORMAT BLOCKS
//==============================================================================
//   Declaration order MIRRORS the kernel's, member for member, so a reader can
// diff the two field lists.  The numeric members are int rather than the
// kernel's int32_t only where C++ callers already wrote int; lower() performs
// the (lossless, range-checked-by-construction) narrowing.

// DZipOptions
//   struct: the ZIP container block.
struct DZipOptions
{
    int          method;        // a zip_method value
    int          encryption;    // a zip_encryption value
    int          zip64;
    int          utf8_names;
    std::string  password;

    /**
     * @brief Constructs a zip block with every knob unset, so the build's
     *        defaults apply.
     */
    DZipOptions()
        : method(D_ARCHIVE_KNOB_UNSET),
          encryption(D_ARCHIVE_KNOB_UNSET),
          zip64(D_ARCHIVE_KNOB_UNSET),
          utf8_names(D_ARCHIVE_KNOB_UNSET)
    {}
};

// DTarOptions
//   struct: the tar container block.
struct DTarOptions
{
    int  format;                // a tar_format value
    int  numeric_owner;

    /**
     * @brief Constructs a tar block with every knob unset, so the build's
     *        defaults apply.
     */
    DTarOptions()
        : format(D_ARCHIVE_KNOB_UNSET),
          numeric_owner(D_ARCHIVE_KNOB_UNSET)
    {}
};

// DGzOptions
//   struct: the gzip header block.  Clearing store_name and store_mtime is
// what produces a byte-reproducible .gz, since RFC 1952 otherwise records the
// source filename and the current time.  `os` is the header's OS byte, 0 to
// 255 or a gzip_os_* choice; unset, it is the codec block's gzip.os, 255
// ("unknown") unless that or the build changes it.
struct DGzOptions
{
    int          store_name;
    int          store_mtime;
    int          os;
    std::string  original_name;

    /**
     * @brief Constructs a gz block with every knob unset, so the build's
     *        defaults apply.
     */
    DGzOptions()
        : store_name(D_ARCHIVE_KNOB_UNSET),
          store_mtime(D_ARCHIVE_KNOB_UNSET),
          os(D_ARCHIVE_KNOB_UNSET)
    {}
};

// DSevenzipOptions
//   struct: the 7z container block.
struct DSevenzipOptions
{
    int          method;        // a sevenzip_method value
    int          solid;
    int          header_compression;
    int          header_encryption;
    int          threads;
    std::string  password;

    /**
     * @brief Constructs a 7z block with every knob unset, so the build's
     *        defaults apply.
     */
    DSevenzipOptions()
        : method(D_ARCHIVE_KNOB_UNSET),
          solid(D_ARCHIVE_KNOB_UNSET),
          header_compression(D_ARCHIVE_KNOB_UNSET),
          header_encryption(D_ARCHIVE_KNOB_UNSET),
          threads(D_ARCHIVE_KNOB_UNSET)
    {}
};

// DRarOptions
//   struct: the RAR creation block.  Present for completeness of the option
// vocabulary; no library can create RAR, so a create call naming that format
// resolves to status_unavailable unless the proprietary tool backend is there.
struct DRarOptions
{
    int          level;
    int          solid;
    int          recovery_record;
    std::string  password;

    /**
     * @brief Constructs a rar block with every knob unset, so the build's
     *        defaults apply.
     */
    DRarOptions()
        : level(D_ARCHIVE_KNOB_UNSET),
          solid(D_ARCHIVE_KNOB_UNSET),
          recovery_record(D_ARCHIVE_KNOB_UNSET)
    {}
};


//==============================================================================
// 3.  THE OPTION SET
//==============================================================================

// DArchiveOptions
//   struct: the whole container surface - the archive-level knobs, the
// embedded codec tuning, and one block per format.
//
//   `level` and `codec.level` are deliberately distinct: the first is the
// container's effort, the second tunes the stream inside it.  A call site that
// consults one and not the other is testable precisely because they are
// separate knobs.
struct DArchiveOptions
{
    int                level;
    int                store_only;
    int                preserve_permissions;
    int                preserve_mtime;
    std::string        comment;
    DCompressOptions   codec;
    DZipOptions        zip;
    DTarOptions        tar;
    DGzOptions         gz;
    DSevenzipOptions   sevenzip;
    DRarOptions        rar;

    /**
     * @brief Constructs a pristine option set: every archive knob unset, the
     *        embedded codec's and every format block's too.
     */
    DArchiveOptions()
        : level(D_ARCHIVE_KNOB_UNSET),
          store_only(D_ARCHIVE_KNOB_UNSET),
          preserve_permissions(D_ARCHIVE_KNOB_UNSET),
          preserve_mtime(D_ARCHIVE_KNOB_UNSET)
    {}

    /**
     * @brief Gives the kernel's view of this option set.
     *
     * @note Its text spans borrow from this object and hold only while it lives
     *       unchanged; use the result within one call and discard it. The
     *       banner says more.
     *
     * @return the C option set.
     */
    dj_archive_options lower() const
    {
        dj_archive_options out;

        d_archive_options_init(&out);

        out.level                = (int32_t)level;
        out.store_only           = (int32_t)store_only;
        out.preserve_permissions = (int32_t)preserve_permissions;
        out.preserve_mtime       = (int32_t)preserve_mtime;
        out.comment              = span(comment);

        // the codec block IS a dj_compress_options; this is a base-class copy,
        // not a field-by-field translation, so it cannot drift.
        out.codec = codec;

        out.zip.method             = (int32_t)zip.method;
        out.zip.encryption         = (int32_t)zip.encryption;
        out.zip.zip64              = (int32_t)zip.zip64;
        out.zip.utf8_names         = (int32_t)zip.utf8_names;
        out.zip.password           = span(zip.password);

        out.tar.format             = (int32_t)tar.format;
        out.tar.numeric_owner      = (int32_t)tar.numeric_owner;

        out.gz.store_name          = (int32_t)gz.store_name;
        out.gz.store_mtime         = (int32_t)gz.store_mtime;
        out.gz.os                  = (int32_t)gz.os;
        out.gz.original_name       = span(gz.original_name);

        out.sevenzip.method             = (int32_t)sevenzip.method;
        out.sevenzip.solid              = (int32_t)sevenzip.solid;
        out.sevenzip.header_compression = (int32_t)sevenzip.header_compression;
        out.sevenzip.header_encryption  = (int32_t)sevenzip.header_encryption;
        out.sevenzip.threads            = (int32_t)sevenzip.threads;
        out.sevenzip.password           = span(sevenzip.password);

        out.rar.level              = (int32_t)rar.level;
        out.rar.solid              = (int32_t)rar.solid;
        out.rar.recovery_record    = (int32_t)rar.recovery_record;
        out.rar.password           = span(rar.password);

        return out;
    }

private:
    /**
     * @brief Gives a borrowed view of a string.
     *
     * @param[in] _s  the string; must outlive the view.
     * @return the view; the null span for an empty string, so unset and set to
     *         empty are the same answer, as the kernel's knob comparison
     *         expects.
     */
    static
    dj_pack_text span(
        const std::string& _s
    )
    {
        dj_pack_text t;

        t.data   = _s.empty() ? (const char*)0 : _s.data();
        t.length = _s.size();

        return t;
    }
};


//==============================================================================
// 4.  COMPARISON
//==============================================================================
//   Forwards to the kernel's knob walk over the lowered forms, so "equal"
// means the same thing in both languages.  The lowerings are locals and die at
// the end of the expression, which is exactly the endorsed lifetime.

/**
 * @brief Compares two option sets knob by knob, through the kernel.
 *
 * @param[in] _a  one set.
 * @param[in] _b  the other.
 * @return true if every knob, archive, codec and format alike, holds the same
 *         value.
 */
inline
bool
operator==(
    const DArchiveOptions& _a,
    const DArchiveOptions& _b
)
{
    dj_archive_options la = _a.lower();
    dj_archive_options lb = _b.lower();

    return (d_archive_options_equal(&la,
                                    &lb) != 0);
}

/**
 * @brief Compares two option sets for inequality: the negation of operator==.
 *
 * @param[in] _a  one set.
 * @param[in] _b  the other.
 * @return true if any knob differs.
 */
inline
bool
operator!=(
    const DArchiveOptions& _a,
    const DArchiveOptions& _b
)
{
    return !(_a == _b);
}


//==============================================================================
// 5.  PER-FORMAT BLOCK COMPARISON
//==============================================================================
//   One comparator per format block, for a caller that wants to prove a single
// block moved (or did not) rather than asking about the whole aggregate.
//
//   Each embeds the two blocks in otherwise-pristine option sets and asks the
// kernel, so there is still exactly ONE knob walk in the codebase and a knob
// added to dj_archive_options is covered here the day it lands.  It also means
// the text knobs (passwords, gz.original_name) compare by span rather than by
// pointer, which a hand-written field chain gets wrong quietly.
//
//   These do not partition the knob table by format, and there is no kernel
// function that would let them.  dj_format_id has no "belongs to no format"
// enumerator, so any knob-to-format map has to put the six archive-level knobs
// (level, store_only, preserve_permissions, preserve_mtime, comment, codec)
// somewhere untrue.  d_archive_knob_format used to answer ZIP for them and was
// deleted for that reason - it had no callers, and its one plausible use was
// the wrong one.  Embedding sidesteps the question entirely.

/**
 * @brief Tells whether two zip blocks carry the same knob values.
 *
 * @param[in] _a  one block.
 * @param[in] _b  the other.
 * @return true if they do.
 */
inline
bool
zip_options_equal(
    const DZipOptions& _a,
    const DZipOptions& _b
)
{
    DArchiveOptions   oa;
    DArchiveOptions   ob;

    oa.zip = _a;
    ob.zip = _b;

    dj_archive_options la = oa.lower();
    dj_archive_options lb = ob.lower();

    return (d_archive_options_equal(&la,
                                    &lb) != 0);
}

/**
 * @brief Tells whether two tar blocks carry the same knob values.
 *
 * @param[in] _a  one block.
 * @param[in] _b  the other.
 * @return true if they do.
 */
inline
bool
tar_options_equal(
    const DTarOptions& _a,
    const DTarOptions& _b
)
{
    DArchiveOptions   oa;
    DArchiveOptions   ob;

    oa.tar = _a;
    ob.tar = _b;

    dj_archive_options la = oa.lower();
    dj_archive_options lb = ob.lower();

    return (d_archive_options_equal(&la,
                                    &lb) != 0);
}

/**
 * @brief Tells whether two gz blocks carry the same knob values.
 *
 * @param[in] _a  one block.
 * @param[in] _b  the other.
 * @return true if they do.
 */
inline
bool
gz_options_equal(
    const DGzOptions& _a,
    const DGzOptions& _b
)
{
    DArchiveOptions   oa;
    DArchiveOptions   ob;

    oa.gz = _a;
    ob.gz = _b;

    dj_archive_options la = oa.lower();
    dj_archive_options lb = ob.lower();

    return (d_archive_options_equal(&la,
                                    &lb) != 0);
}

/**
 * @brief Tells whether two 7z blocks carry the same knob values.
 *
 * @param[in] _a  one block.
 * @param[in] _b  the other.
 * @return true if they do.
 */
inline
bool
sevenzip_options_equal(
    const DSevenzipOptions& _a,
    const DSevenzipOptions& _b
)
{
    DArchiveOptions   oa;
    DArchiveOptions   ob;

    oa.sevenzip = _a;
    ob.sevenzip = _b;

    dj_archive_options la = oa.lower();
    dj_archive_options lb = ob.lower();

    return (d_archive_options_equal(&la,
                                    &lb) != 0);
}

/**
 * @brief Tells whether two rar blocks carry the same knob values.
 *
 * @param[in] _a  one block.
 * @param[in] _b  the other.
 * @return true if they do.
 */
inline
bool
rar_options_equal(
    const DRarOptions& _a,
    const DRarOptions& _b
)
{
    DArchiveOptions   oa;
    DArchiveOptions   ob;

    oa.rar = _a;
    ob.rar = _b;

    dj_archive_options la = oa.lower();
    dj_archive_options lb = ob.lower();

    return (d_archive_options_equal(&la,
                                    &lb) != 0);
}

/**
 * @brief Compares two option sets: operator== by name, kept so a chain of block
 *        comparisons reads the same way for the whole set.
 *
 * @param[in] _a  one set.
 * @param[in] _b  the other.
 * @return true if every knob holds the same value.
 */
inline
bool
archive_options_equal(
    const DArchiveOptions& _a,
    const DArchiveOptions& _b
)
{
    return (_a == _b);
}


//==============================================================================
// 6.  PRISTINE-DEFAULT PREDICATES
//==============================================================================
//   "Did this call leave the tuning alone?"  Both forward to the kernel, which
// owns the pristine value of every knob, rather than comparing against a
// locally constructed baseline.

/**
 * @brief Makes a pristine option set; named, so "compare against pristine"
 *        reads as one expression.
 *
 * @return the set.
 */
inline
DArchiveOptions
default_archive_options()
{
    return DArchiveOptions();
}

/**
 * @brief Tells whether nothing anywhere, archive knob, embedded codec or format
 *        block, has been touched.
 *
 * @param[in] _opt  the option set.
 * @return true if it is pristine.
 */
inline
bool
options_are_default(
    const DArchiveOptions& _opt
)
{
    dj_archive_options lowered = _opt.lower();

    return (d_archive_options_are_default(&lowered) != 0);
}

/**
 * @brief Tells whether the embedded codec alone is pristine, saying nothing of
 *        the archive or format knobs: what a caller asks to prove a container
 *        knob moved without disturbing the stream's tuning inside it.
 *
 * @param[in] _opt  the option set.
 * @return true if the codec's knobs are all unset.
 */
inline
bool
codec_is_default(
    const DArchiveOptions& _opt
)
{
    dj_archive_options lowered = _opt.lower();

    return (d_archive_options_codec_is_default(&lowered) != 0);
}


//==============================================================================
// 7.  DIFF DESCRIPTION
//==============================================================================
//   The kernel answers WHICH knobs moved as a dense index list; naming them is
// d_archive_knob_name's job and formatting is the caller's.  This is that
// caller.
//
//   THE CODEC IS REPORTED COARSELY, ON PURPOSE.  Archive-level and per-format
// knobs are named individually, because those are the knobs call sites
// actually set.  The embedded codec is reported at BLOCK granularity
// ("codec.zstd") with codec.level called out by name - naming all fifty codec
// fields would bury the signal for a caller tuning a container.  When the
// individual knob matters, call describe_compress_option_diff on the .codec
// member, which names every field.
//
//   A block is named as its knobs are, so the coarse name is always the
// prefix of the fine ones: the lzma.* knobs xz takes report as "codec.lzma",
// the member they live in, not as the codec "xz".

NS_INTERNAL

    /**
     * @brief Appends, comma-separated, the codec blocks that differ between two
     *        codec option sets, codec.level by name.
     *
     * @note The blocks are walked in knob order and named once each, so a codec
     *       whose knobs spread across the table is still named once.
     *
     * @param[in]     _a    one set.
     * @param[in]     _b    the other.
     * @param[in,out] _out  the list so far.
     */
    inline
    void
    describe_codec_blocks_helper(
        const DCompressOptions& _a,
        const DCompressOptions& _b,
        std::string&            _out
    )
    {
        enum dj_compress_knob cmoved[D_COMPRESS_KNOB_COUNT];
        size_t                cn;
        size_t                j;
        int                   seen[D_CODEC_ID_COUNT];
        int                   k;
        int                   level_named = 0;

        for (k = 0; k < D_CODEC_ID_COUNT; ++k)
        {
            seen[k] = 0;
        }

        cn = d_compress_options_diff(&_a,
                                     &_b,
                                     cmoved,
                                     (size_t)D_COMPRESS_KNOB_COUNT);

        for (j = 0; j < cn; ++j)
        {
            if (cmoved[j] == D_COMPRESS_KNOB_LEVEL)
            {
                if (level_named)
                {
                    continue;
                }

                level_named = 1;

                if (!_out.empty())
                {
                    _out += ", ";
                }

                _out += "codec.level";

                continue;
            }

            {
                enum dj_codec_id c = d_compress_knob_codec(cmoved[j]);

                if ( (!D_CODEC_ID_IS_VALID(c)) ||
                     (seen[(int)c]) )
                {
                    continue;
                }

                seen[(int)c] = 1;

                if (!_out.empty())
                {
                    _out += ", ";
                }

                // the block's own name: the knob name up to its dot
                {
                    const char* name = d_compress_knob_name(cmoved[j]);
                    const char* dot  = std::strchr(name,
                                                   '.');

                    _out += "codec.";
                    _out.append(name,
                                (dot != NULL) ?
                                    (size_t)(dot - name) :
                                    std::strlen(name));
                }
            }
        }

        return;
    }

NS_END  // internal

/**
 * @brief Lists every knob that differs between two option sets.
 *
 * @param[in] _a  one set.
 * @param[in] _b  the other.
 * @return the knobs, comma-separated; empty if the sets are identical.
 */
inline
std::string
describe_option_diff(
    const DArchiveOptions& _a,
    const DArchiveOptions& _b
)
{
    enum dj_archive_knob moved[D_ARCHIVE_KNOB_COUNT];
    dj_archive_options   la = _a.lower();
    dj_archive_options   lb = _b.lower();
    std::string          out;
    size_t               n;
    size_t               i;

    n = d_archive_options_diff(&la,
                               &lb,
                               moved,
                               (size_t)D_ARCHIVE_KNOB_COUNT);

    for (i = 0; i < n; ++i)
    {
        if (moved[i] != D_ARCHIVE_KNOB_CODEC)
        {
            if (!out.empty())
            {
                out += ", ";
            }

            out += d_archive_knob_name(moved[i]);

            continue;
        }

        // the codec block: expand to block granularity, level by name
        internal::describe_codec_blocks_helper(_a.codec,
                                               _b.codec,
                                               out);
    }

    return out;
}

/**
 * @brief Lists every knob an option set has changed from pristine.
 *
 * @param[in] _opt  the option set.
 * @return the knobs, comma-separated; empty if it is pristine.
 */
inline
std::string
describe_diff_from_default(
    const DArchiveOptions& _opt
)
{
    const DArchiveOptions fresh;

    return describe_option_diff(_opt,
                                fresh);
}


//==============================================================================
// 8.  OPTION BUILDERS
//==============================================================================
//   Small presets.  Each starts from a pristine set and moves exactly one
// thing, so a caller can assert both the intended change and that nothing else
// drifted.

/**
 * @brief Makes a pristine option set that asks for no compression at all.
 *
 * @return the set, store_only on.
 */
inline
DArchiveOptions
store_only_options()
{
    DArchiveOptions opt;

    opt.store_only = 1;

    return opt;
}

/**
 * @brief Makes a pristine option set with the container's effort set, the
 *        embedded codec's own level untouched.
 *
 * @param[in] _level  the effort.
 * @return the set.
 */
inline
DArchiveOptions
level_options(
    int _level
)
{
    DArchiveOptions opt;

    opt.level = _level;

    return opt;
}

/**
 * @brief Makes a pristine option set with the embedded codec's level set, the
 *        container's effort untouched; with level_options, it tests which of
 *        the two a call site reads.
 *
 * @param[in] _level  the codec's level.
 * @return the set.
 */
inline
DArchiveOptions
codec_level_options(
    int _level
)
{
    DArchiveOptions opt;

    opt.codec.level = _level;

    return opt;
}

/**
 * @brief Makes a pristine option set with the zip block's method chosen.
 *
 * @param[in] _method  the method.
 * @return the set.
 */
inline
DArchiveOptions
zip_method_options(
    zip_method _method
)
{
    DArchiveOptions opt;

    opt.zip.method = _method;

    return opt;
}

/**
 * @brief Makes a pristine option set with the zip block's encryption scheme and
 *        password, set together, as neither means anything alone.
 *
 * @param[in] _scheme    the scheme.
 * @param[in] _password  the password.
 * @return the set.
 */
inline
DArchiveOptions
zip_encrypted_options(
    zip_encryption     _scheme,
    const std::string& _password
)
{
    DArchiveOptions opt;

    opt.zip.encryption = _scheme;
    opt.zip.password   = _password;

    return opt;
}

NS_END  // djinterp

#endif  // DJINTERP_UTIL_ARCHIVE_OPTIONS_HPP
