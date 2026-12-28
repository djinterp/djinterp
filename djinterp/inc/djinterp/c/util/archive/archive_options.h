/*******************************************************************************
* djinterp [utility]                                           archive_options.h
*
* The archive kernel's options: one layout of every container format's
* knobs, compiled by both C and C++, with the knob table over it and the
* operations that need no format (archive_common.h).
*   A CONTAINER OPTION SET EMBEDS A CODEC OPTION SET. struct
* dj_archive_options carries the container's level and store-only switch, a
* block for each format - ZIP, tar, gz, 7z and RAR - the archive comment, and
* a struct dj_compress_options (compress_options.h) for the codec, which it
* embeds rather than parallels. The C++ face's DArchiveOptions lowers onto it
* (cpp/util/archive/archive_options.hpp).
*   EVERY NUMERIC KNOB IS AN INT32_T, and the knob constant sets are named
* values for them, as in compress_options.h. Every string is a struct
* dj_pack_text, pointer plus length, so a ZIP comment may hold a NUL; text
* members follow their block's numeric prefix, and section 3 says why only
* that order is asserted, not the padding.
*   PRISTINE MEANS UNSET. Every numeric knob starts at D_ARCHIVE_KNOB_UNSET,
* compression's sentinel, and the core resolves it, never the backend.
*   What is not here. Resolving a set for a format and validating it against
* a format's rules need the kernel's format identity, so they are in
* archive_common.h, which includes this file.
*
* HOW TO USE
* ----------
*     struct dj_archive_options options = D_ARCHIVE_OPTIONS_INIT;
*     options.zip.method  = D_ZIP_METHOD_DEFLATE;
*     options.codec.level = D_COMPRESS_LEVEL_BEST;
*   then hand them to d_archive_create; d_archive_options_diff says what two
* sets do not share, the codec counted once.
*
* OPTIONS
* -------
*   struct dj_archive_options: the container's level and store-only switch,
* what an entry keeps of its permissions and time, the comment, the codec
* set, and a block for each format, dj_zip_options to dj_rar_options
* (section 2). A knob left UNSET resolves through d_archive_options_resolve.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The defaults an UNSET knob resolves
* to are archive_common.h's, from config/c/util/archive/cfg_archive.h.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/archive/archive_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOB CONSTANT SETS
    ------------------
2.  OPTION LAYOUT
    -------------
3.  LAYOUT ASSERTIONS
    -----------------
    1.  dj_zip_options: 4 dense numeric knobs, then password
    2.  dj_tar_options: 2 dense numeric knobs, no text
    3.  dj_gz_options: 2 dense numeric knobs, then original_name
    4.  dj_sevenzip_options: 5 dense numeric knobs, then password
    5.  dj_rar_options: 3 dense numeric knobs, then password
    6.  dj_archive_options: 4 dense knobs, then comment, then codec
4.  OPTION OPERATIONS
    -----------------
*/

#ifndef DJINTERP_C_UTIL_ARCHIVE_OPTIONS_H
#define DJINTERP_C_UTIL_ARCHIVE_OPTIONS_H 1

// std
#include <stddef.h>  // size_t, offsetof
// djinterp
#include "../../djinterp.h"                  // framework root
#include "../compress/compress_options.h"  // dj_compress_options,
                                           // D_COMPRESS_KNOB_UNSET
#include "../sink_common.h"                // dj_pack_text
#include "./archive_options_codes.h"       // its enums' values
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


//   cfg_qualifiers.h lets a project take ownership of the D_EXTERN_C family by
// setting D_CFG_DEFINE_EXTERN_C to 0.  This header needs it - every
// declaration below must carry C linkage so one compiled object serves both
// languages - so say so in one sentence rather than failing as a cascade of
// syntax errors fifty lines further down.
#if !defined(D_EXTERN_C_BEGIN)
    #error "archive_options.h needs D_EXTERN_C_BEGIN; \
define it or set D_CFG_DEFINE_EXTERN_C to 1"
#endif

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  KNOB CONSTANT SETS
//==============================================================================

//   As in compress_options.h, these are named constant sets and not member
// types: every numeric option member below is an int32_t, because a struct
// member declared with an enum type has an implementation-defined size that C
// and C++ may resolve differently for one declaration.

// dj_zip_method
//   enum: the per-entry ZIP compression method; values are the method codes the
// ZIP specification puts in the local header, so the mapping to the wire is the
// identity. `lzma` is named so a reader can report it, but neither the writer
// nor the reader handles it (D_PACK_STATUS_UNSUPPORTED): ZIP's LZMA is a raw
// LZMA1 stream, which the codec set does not make. Values:
// archive_options_codes.h, 1.
enum dj_zip_method
{
    D_ZIP_METHOD_STORE   = D_ZIP_METHOD_STORE_V,
    D_ZIP_METHOD_DEFLATE = D_ZIP_METHOD_DEFLATE_V,
    D_ZIP_METHOD_BZIP2   = D_ZIP_METHOD_BZIP2_V,
    D_ZIP_METHOD_LZMA    = D_ZIP_METHOD_LZMA_V,
    D_ZIP_METHOD_ZSTD    = D_ZIP_METHOD_ZSTD_V,
    D_ZIP_METHOD_XZ      = D_ZIP_METHOD_XZ_V
};

// dj_zip_encryption
//   enum: the ZIP encryption scheme.  `legacy` is PKWARE ZipCrypto, which is
// broken and is offered only for reading compatibility; a writer should
// prefer aes_256.
enum dj_zip_encryption
{
    D_ZIP_ENCRYPTION_NONE    = 0,
    D_ZIP_ENCRYPTION_LEGACY  = 1,
    D_ZIP_ENCRYPTION_AES_128 = 2,
    D_ZIP_ENCRYPTION_AES_192 = 3,
    D_ZIP_ENCRYPTION_AES_256 = 4
};

// dj_tar_format
//   enum: the tar flavour a writer emits.  `pax`, the default, is ustar with a
// pax extended header for each member whose name, size or timestamp ustar
// cannot hold, and none for the rest; `ustar` is strict, and refuses such a
// member with D_PACK_STATUS_UNSUPPORTED.  The built-in writer does not write
// `gnu` or `v7` (D_PACK_STATUS_UNSUPPORTED); the reader reads all four,
// GNU long names included.
enum dj_tar_format
{
    D_TAR_FORMAT_USTAR = 0,
    D_TAR_FORMAT_GNU   = 1,
    D_TAR_FORMAT_PAX   = 2,
    D_TAR_FORMAT_V7    = 3
};

// dj_sevenzip_method
//   enum: the 7z stream method.
enum dj_sevenzip_method
{
    D_SEVENZIP_METHOD_LZMA2   = 0,
    D_SEVENZIP_METHOD_LZMA    = 1,
    D_SEVENZIP_METHOD_BZIP2   = 2,
    D_SEVENZIP_METHOD_DEFLATE = 3,
    D_SEVENZIP_METHOD_ZSTD    = 4,
    D_SEVENZIP_METHOD_COPY    = 5
};

// D_ARCHIVE_KNOB_UNSET
//   constant: the pristine value of every numeric container knob.  The same
// sentinel compress_options.h uses, for the same reason and resolved the same
// way - by the core, never by the backend.
#define D_ARCHIVE_KNOB_UNSET    D_COMPRESS_KNOB_UNSET


//==============================================================================
// 2.  OPTION LAYOUT
//==============================================================================

//   Declaration order is normative and matches the C++ face member for member,
// so that a diff report names the same knob in the same position in both
// languages.
//
//   Text knobs are grouped last within each block.  A block whose numeric
// knobs come first has its numeric prefix densely packed regardless of pointer
// width, which keeps the numeric offset table simple on every data model.

// dj_zip_options
//   struct: the ZIP container block.  `method` takes a dj_zip_method value and
// `encryption` a dj_zip_encryption; `zip64` and `utf8_names` are flags.
struct dj_zip_options
{
    int32_t             method;
    int32_t             encryption;
    int32_t             zip64;
    int32_t             utf8_names;
    struct dj_pack_text password;
};

// dj_tar_options
//   struct: the tar container block.  `format` takes a dj_tar_format value;
// `numeric_owner` is a flag that suppresses owner names in favour of ids,
// which is what makes a tar reproducible across machines.
struct dj_tar_options
{
    int32_t     format;
    int32_t     numeric_owner;
};

// dj_gz_options
//   struct: the gzip header block, for a .gz and a .tar.gz's stream.
// `store_name` and `store_mtime` are flags, both clear by default, which keeps
// the output byte-reproducible.  Set, a .gz records its entry's name (its last
// component) and time, and a .tar.gz its newest member's time; a set
// `original_name` is the name recorded instead, and the only name a .tar.gz
// records.  A time RFC 1952 can't hold (before 1970, after 2106) is recorded
// as none.  Reading a .gz gives its entry the name and time it carries.
// `os` is the header's OS byte, as the codec block's gzip.os (0 to 255, or a
// D_GZIP_OS_* choice); unset, it is the codec block's, which is 255
// ("unknown") unless that or the build changes it.
struct dj_gz_options
{
    int32_t             store_name;
    int32_t             store_mtime;
    int32_t             os;
    struct dj_pack_text original_name;
};

// dj_sevenzip_options
//   struct: the 7z container block.  `method` takes a dj_sevenzip_method value;
// `solid`, `header_compression` and `header_encryption` are flags.
struct dj_sevenzip_options
{
    int32_t             method;
    int32_t             solid;
    int32_t             header_compression;
    int32_t             header_encryption;
    int32_t             threads;
    struct dj_pack_text password;
};

// dj_rar_options
//   struct: the RAR creation block.  Present for completeness of the option
// vocabulary; no library can create RAR, so a create call naming this format
// resolves to D_PACK_STATUS_UNAVAILABLE unless the proprietary tool backend is
// present.  `solid` and `recovery_record` are flags.
struct dj_rar_options
{
    int32_t             level;
    int32_t             solid;
    int32_t             recovery_record;
    struct dj_pack_text password;
};

// dj_archive_options
//   struct: the whole container surface - the archive-level knobs, the
// embedded codec tuning, and one block per format.  `codec` is a full
// dj_compress_options: a container's stream tuning is codec tuning, and
// embedding it rather than restating it is what keeps one definition of the
// fifty-one codec knobs.
//
//   `level` and `codec.level` are deliberately distinct.  The archive-level
// value is the container's effort; the codec-level value tunes the stream
// inside it.  A call site that consults one and not the other is testable
// precisely because they are separate knobs.
struct dj_archive_options
{
    int32_t                     level;
    int32_t                     store_only;
    int32_t                     preserve_permissions;
    int32_t                     preserve_mtime;
    struct dj_pack_text         comment;
    struct dj_compress_options  codec;
    struct dj_zip_options       zip;
    struct dj_tar_options       tar;
    struct dj_gz_options        gz;
    struct dj_sevenzip_options  sevenzip;
    struct dj_rar_options       rar;
};

// D_ARCHIVE_OPTIONS_INIT
//   macro: the pristine initialiser - every numeric knob UNSET and every text
// knob empty.  The `codec` member expands D_COMPRESS_OPTIONS_INIT, so the two
// vocabularies cannot drift out of step.
#define D_ARCHIVE_OPTIONS_INIT                                                 \
{                                                                              \
    D_ARCHIVE_KNOB_UNSET,                                                      \
    D_ARCHIVE_KNOB_UNSET,                                                      \
    D_ARCHIVE_KNOB_UNSET,                                                      \
    D_ARCHIVE_KNOB_UNSET,                                                      \
    D_PACK_TEXT_NONE,                                                          \
    D_COMPRESS_OPTIONS_INIT,                                                   \
    { D_ARCHIVE_KNOB_UNSET, D_ARCHIVE_KNOB_UNSET, D_ARCHIVE_KNOB_UNSET,        \
      D_ARCHIVE_KNOB_UNSET, D_PACK_TEXT_NONE },                                \
    { D_ARCHIVE_KNOB_UNSET, D_ARCHIVE_KNOB_UNSET },                            \
    { D_ARCHIVE_KNOB_UNSET, D_ARCHIVE_KNOB_UNSET, D_ARCHIVE_KNOB_UNSET,        \
      D_PACK_TEXT_NONE },                                                      \
    { D_ARCHIVE_KNOB_UNSET, D_ARCHIVE_KNOB_UNSET, D_ARCHIVE_KNOB_UNSET,        \
      D_ARCHIVE_KNOB_UNSET, D_ARCHIVE_KNOB_UNSET, D_PACK_TEXT_NONE },          \
    { D_ARCHIVE_KNOB_UNSET, D_ARCHIVE_KNOB_UNSET, D_ARCHIVE_KNOB_UNSET,        \
      D_PACK_TEXT_NONE }                                                       \
}


//==============================================================================
// 3.  LAYOUT ASSERTIONS
//==============================================================================

//   The Layout law, with one difference from compress_options.h that is worth
// stating because getting it wrong is the obvious mistake here.
//
//   dj_archive_options cannot be densely packed and must not be asserted as
// though it were.  It mixes int32_t knobs with pointer-bearing text spans, and
// a span's alignment is the pointer's: a block of five int32_t followed by a
// dj_pack_text puts the span at offset 24 on LP64, not 20, because four bytes
// of padding are inserted to align it.  An assertion that pinned the span to 20
// would hold on no data model at all, and one that pinned it to 24 would hold
// on LP64 and fail on ILP32 - a per-tier assertion is not an invariant.
//
//   So the assertions below pin exactly what the code depends on and nothing
// more.  The numeric prefix of each block is dense, because int32_t is four
// bytes on every data model and nothing may be interleaved with it - that
// density is what lets the numeric knob table be an offset table.  Each text
// member is asserted only to follow its block's numeric prefix, which is an
// ordering fact rather than a padding fact.  Where the padding lands is not
// asserted because nothing reads it: knob access goes through an offset table
// and memcpy, which is indifferent to it.

// 3.1    dj_zip_options: 4 dense numeric knobs, then password
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_zip_options,
                         method) == 0,
                "dj_zip_options: field drift at method");

D_STATIC_ASSERT(offsetof(struct dj_zip_options,
                         encryption) ==
                (1 * sizeof(int32_t)),
                "dj_zip_options: field drift at encryption");

D_STATIC_ASSERT(offsetof(struct dj_zip_options,
                         zip64) ==
                (2 * sizeof(int32_t)),
                "dj_zip_options: field drift at zip64");

D_STATIC_ASSERT(offsetof(struct dj_zip_options,
                         utf8_names) ==
                (3 * sizeof(int32_t)),
                "dj_zip_options: field drift at utf8_names");

D_STATIC_ASSERT(offsetof(struct dj_zip_options,
                         password) >=
                (4 * sizeof(int32_t)),
                "dj_zip_options: password must follow the numeric prefix");

// 3.2    dj_tar_options: 2 dense numeric knobs, no text
//------------------------------------------------------------------------------
D_STATIC_ASSERT(sizeof(struct dj_tar_options) == (2 * sizeof(int32_t)),
                "dj_tar_options: layout drift");

D_STATIC_ASSERT(offsetof(struct dj_tar_options,
                         numeric_owner) ==
                (1 * sizeof(int32_t)),
                "dj_tar_options: field drift at numeric_owner");

// 3.3    dj_gz_options: 2 dense numeric knobs, then original_name
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_gz_options,
                         store_mtime) ==
                (1 * sizeof(int32_t)),
                "dj_gz_options: field drift at store_mtime");

D_STATIC_ASSERT(offsetof(struct dj_gz_options,
                         original_name) >=
                (2 * sizeof(int32_t)),
                "dj_gz_options: original_name must follow the numeric prefix");

// 3.4    dj_sevenzip_options: 5 dense numeric knobs, then password
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_sevenzip_options,
                         solid) ==
                (1 * sizeof(int32_t)),
                "dj_sevenzip_options: field drift at solid");

D_STATIC_ASSERT(offsetof(struct dj_sevenzip_options,
                         header_compression) ==
                (2 * sizeof(int32_t)),
                "dj_sevenzip_options: field drift at header_compression");

D_STATIC_ASSERT(offsetof(struct dj_sevenzip_options,
                         header_encryption) ==
                (3 * sizeof(int32_t)),
                "dj_sevenzip_options: field drift at header_encryption");

D_STATIC_ASSERT(offsetof(struct dj_sevenzip_options,
                         threads) ==
                (4 * sizeof(int32_t)),
                "dj_sevenzip_options: field drift at threads");

D_STATIC_ASSERT(offsetof(struct dj_sevenzip_options,
                         password) >=
                (5 * sizeof(int32_t)),
                "dj_sevenzip_options: password must follow the numeric prefix");

// 3.5    dj_rar_options: 3 dense numeric knobs, then password
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_rar_options,
                         solid) ==
                (1 * sizeof(int32_t)),
                "dj_rar_options: field drift at solid");

D_STATIC_ASSERT(offsetof(struct dj_rar_options,
                         recovery_record) ==
                (2 * sizeof(int32_t)),
                "dj_rar_options: field drift at recovery_record");

D_STATIC_ASSERT(offsetof(struct dj_rar_options,
                         password) >=
                (3 * sizeof(int32_t)),
                "dj_rar_options: password must follow the numeric prefix");

// 3.6    dj_archive_options: 4 dense knobs, then comment, then codec
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_archive_options,
                         level) == 0,
                "dj_archive_options: field drift at level");

D_STATIC_ASSERT(offsetof(struct dj_archive_options,
                         store_only) ==
                (1 * sizeof(int32_t)),
                "dj_archive_options: field drift at store_only");

D_STATIC_ASSERT(offsetof(struct dj_archive_options,
                         preserve_permissions) ==
                (2 * sizeof(int32_t)),
                "dj_archive_options: field drift at preserve_permissions");

D_STATIC_ASSERT(offsetof(struct dj_archive_options,
                         preserve_mtime) ==
                (3 * sizeof(int32_t)),
                "dj_archive_options: field drift at preserve_mtime");

D_STATIC_ASSERT(offsetof(struct dj_archive_options,
                         comment) >=
                (4 * sizeof(int32_t)),
                "dj_archive_options: comment must follow the numeric prefix");

D_STATIC_ASSERT(offsetof(struct dj_archive_options,
                         codec) >
                offsetof(struct dj_archive_options,
                         comment),
                "dj_archive_options: codec must follow comment");


//==============================================================================
// 4.  OPTION OPERATIONS
//==============================================================================

//   The archive counterparts of compress_options.h's option operations, and the
// same division of labour: the core reports, the caller presents.
//
//   The diff is coarse on the codec, on purpose.  d_archive_options_diff
// reports the embedded codec block as a single difference
// (D_ARCHIVE_KNOB_CODEC) rather than expanding it into fifty-one codec knobs.
// A call site tuning a container rarely cares which of nineteen zstd knobs
// moved, and a caller that does care passes _a->codec and _b->codec to
// d_compress_options_diff directly.  Two granularities, one for each question,
// neither reimplementing the other.

// dj_archive_knob
//   enum: a dense index over the numeric and text knobs of a
// dj_archive_options.  The embedded codec occupies one index; the per-format
// blocks follow in declaration order.
enum dj_archive_knob
{
    D_ARCHIVE_KNOB_LEVEL                    = 0,
    D_ARCHIVE_KNOB_STORE_ONLY               = 1,
    D_ARCHIVE_KNOB_PRESERVE_PERMISSIONS     = 2,
    D_ARCHIVE_KNOB_PRESERVE_MTIME           = 3,
    D_ARCHIVE_KNOB_COMMENT                  = 4,
    D_ARCHIVE_KNOB_CODEC                    = 5,

    D_ARCHIVE_KNOB_ZIP_METHOD               = 6,
    D_ARCHIVE_KNOB_ZIP_ENCRYPTION           = 7,
    D_ARCHIVE_KNOB_ZIP_ZIP64                = 8,
    D_ARCHIVE_KNOB_ZIP_UTF8_NAMES           = 9,
    D_ARCHIVE_KNOB_ZIP_PASSWORD             = 10,

    D_ARCHIVE_KNOB_TAR_FORMAT               = 11,
    D_ARCHIVE_KNOB_TAR_NUMERIC_OWNER        = 12,

    D_ARCHIVE_KNOB_GZ_STORE_NAME            = 13,
    D_ARCHIVE_KNOB_GZ_STORE_MTIME           = 14,
    D_ARCHIVE_KNOB_GZ_OS                    = 15,
    D_ARCHIVE_KNOB_GZ_ORIGINAL_NAME         = 16,

    D_ARCHIVE_KNOB_SEVENZIP_METHOD          = 17,
    D_ARCHIVE_KNOB_SEVENZIP_SOLID           = 18,
    D_ARCHIVE_KNOB_SEVENZIP_HEADER_COMP     = 19,
    D_ARCHIVE_KNOB_SEVENZIP_HEADER_ENCRYPT  = 20,
    D_ARCHIVE_KNOB_SEVENZIP_THREADS         = 21,
    D_ARCHIVE_KNOB_SEVENZIP_PASSWORD        = 22,

    D_ARCHIVE_KNOB_RAR_LEVEL                = 23,
    D_ARCHIVE_KNOB_RAR_SOLID                = 24,
    D_ARCHIVE_KNOB_RAR_RECOVERY_RECORD      = 25,
    D_ARCHIVE_KNOB_RAR_PASSWORD             = 26
};

// D_ARCHIVE_KNOB_COUNT
//   constant: the number of knobs in a dj_archive_options, counting the
// embedded codec as one.
#define D_ARCHIVE_KNOB_COUNT    27

D_STATIC_ASSERT((D_ARCHIVE_KNOB_RAR_PASSWORD + 1) == D_ARCHIVE_KNOB_COUNT,
                "dj_archive_knob: index set is not dense");

/**
 * @brief The knob's qualified name.
 *
 * @param[in] _knob  the knob to name.
 * @return a static, NUL-terminated name, or "unknown".
 */
const char*
d_archive_knob_name(
    enum dj_archive_knob _knob
);

/**
 * @brief Whether a knob carries a text span rather than a number.
 *
 * @param[in] _knob  the knob to classify.
 * @return 1 for a text knob, 0 for a numeric one or the embedded codec.
 */
int
d_archive_knob_is_text(
    enum dj_archive_knob _knob
);

/**
 * @brief Set every numeric knob to UNSET, every text knob empty, and the
 *        embedded codec block to pristine.
 *
 * @param[out] _options  the set to reset; may be null, which does nothing.
 */
void
d_archive_options_init(
    struct dj_archive_options* _options
);

/**
 * @brief Whether two sets are knob-for-knob identical, embedded codec included.
 *
 * @param[in] _a  the first set; may be null.
 * @param[in] _b  the second set; may be null.
 * @return 1 when both are null or every knob matches, 0 otherwise.
 */
int
d_archive_options_equal(
    const struct dj_archive_options* _a,
    const struct dj_archive_options* _b
);

/**
 * @brief Whether nothing anywhere in the set, codec included, has been touched.
 *
 * @param[in] _options  the set to inspect; may be null, which is not pristine.
 * @return 1 when the set is pristine, 0 otherwise.
 */
int
d_archive_options_are_default(
    const struct dj_archive_options* _options
);

/**
 * @brief Whether only the embedded codec block is pristine.
 *
 * @param[in] _options  the set to inspect; may be null, which is not pristine.
 * @return 1 when the codec block is untouched, 0 otherwise.
 */
int
d_archive_options_codec_is_default(
    const struct dj_archive_options* _options
);

/**
 * @brief The container knobs that differ between two sets.
 *
 * @param[in]  _a             the first set.
 * @param[in]  _b             the second set.
 * @param[out] _out_knobs     receives the differing indices; may be null to
 *                            count only.
 * @param[in]  _out_capacity  how many indices _out_knobs holds.
 * @return the total number of differing knobs, which may exceed _out_capacity.
 */
size_t
d_archive_options_diff(
    const struct dj_archive_options* _a,
    const struct dj_archive_options* _b,
    enum dj_archive_knob*            _out_knobs,
    size_t                           _out_capacity
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_ARCHIVE_OPTIONS_H
