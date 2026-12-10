/*******************************************************************************
* djinterp [c][utility]                                         archive_common.h
*
* The shared archive kernel: tier 0.
*   One definition of every container format, every entry, every container
* option, and the two transforms (create, extract), compiled by both C and C++.
* archive.h and archive.hpp are notation over this file.
*
*   The three-file split:
*     archive_common.h / .c   this kernel, compiled by both languages.
*     archive.h               the C face      - entry/option builders, macros.
*     archive.hpp / .cpp      the C++ face    - entry, entry_list, try_archive.
*   A header that must compile in both languages includes this file.
*
*   Layered on compression, as the env headers already are. env_archive.h
* includes env_compress.h because a container is a directory plus a codec. This
* header follows the same direction: it includes compress_common.h and reuses
* dj_pack_status, dj_pack_sink, and dj_compress_options wholesale rather than
* restating any of them. A container option set embeds a codec option set; it
* does not parallel one.
*
*   An entry borrows. struct dj_archive_entry holds a name and a payload it does
* not own. This is the transient-value case the decision log carves out -
* payload bytes use offsets rather than pointers where a record must be
* relocatable, and an entry handed to a writer is not such a record: it lives
* for the duration of one call. So an entry is a pointer pair, it allocates
* nothing, and building an entry list is filling a stack array.
*
*   Every string is a struct dj_pack_text - pointer plus length, never a bare
* const char*. A ZIP comment may contain a NUL, and test_compress.hpp already
* records the round-trip requirement that the payload path never treat a buffer
* as a C string; a length-carrying text type is the same discipline applied to
* metadata.
*
*   An mtime is an int64_t, not a long. The C++ face takes `long _mtime`. `long`
* is 32 bits on LLP64 (Windows) and 64 bits on LP64, so one declaration would
* give the two platforms different representations and put the 2038 boundary
* inside the framework. The core pins int64_t; the C++ face's `long` parameter
* widens on the way in, which is lossless in both directions for every
* representable timestamp.
*
*   The asymmetry between create and extract. Creation writes one byte stream,
* so it uses the same two-call buffer protocol as compression. Extraction
* produces a variable number of entries whose names and payloads must live
* somewhere, so it takes two caller-owned regions - an entry array and a byte
* arena that the entries point into - and d_archive_measure reports the size of
* both before the fact. Still no allocation anywhere in tier 0.
*
*   A malformed request is malformed on every build. Every call checks its
* request whole - the arguments, the format, the options, gz's single valid
* member, the stage - before it asks whether this build has the codec the format
* needs. The same bad call gets the same answer everywhere, and
* D_PACK_STATUS_UNAVAILABLE says only that a call this build would otherwise run
* needs a codec it was compiled without.
*
*   What is not here. `entry_list` (a std::vector), the format tag types, and
* try_archive<> are C++ notation. The archive-format ordering is not notation
* and is pinned below: test_packaging.hpp records that DTest's own format enum
* orders `gz` and `tar_gz` differently from this one, which is exactly why the
* bridge between them must stay a switch and never become a cast.
*
*   Portability. C99 / C++11 and upward. No third-party header is included and
* no link dependency is added. Backend detection is env_archive.h's, which a
* file that reads D_ENV_ARCHIVE_* includes itself (decision 2 of the register).
*
* HOW TO USE
* ----------
*   Include this header where C and C++ must agree; C code includes archive.h,
* C++ archive.hpp. Write a container with d_archive_create into a caller's
* buffer, measured first by passing none, or d_archive_create_to_sink into any
* sink; tar.gz, and ZIP in one pass per entry, take a stage of
* d_archive_stage_size bytes through d_archive_create_staged or
* d_archive_create_staged_to_sink. Read one with d_archive_measure, then
* d_archive_extract into an entry array and a byte arena of the sizes it
* reported, or d_archive_extract_entry for one member.
*
* OPTIONS
* -------
*   Each call's struct dj_archive_options, pristine from D_ARCHIVE_OPTIONS_INIT
* or d_archive_options_init: the container's level and store-only switch, the
* ZIP, tar, gz and 7z blocks, the comment, and the embedded codec set. A knob
* left UNSET resolves through d_archive_options_resolve;
* d_archive_options_validate says whether a set can be written.
*
* CONFIGURATION
* -------------
*   D_CFG_ARCHIVE_ALL and the D_CFG_ARCHIVE_FORMAT_* knobs, which formats are
* compiled in; D_CFG_ARCHIVE_PREFER_BUILTIN, the built-in writers over a
* library; D_CFG_ARCHIVE_REPRODUCIBLE and D_CFG_ARCHIVE_EPOCH, what an entry
* with no time records; D_CFG_ARCHIVE_CHECK_ENTRY_NAMES,
* D_CFG_ARCHIVE_TAR_GZ_STAGING, and D_CFG_ARCHIVE_STORE_ONLY,
* D_CFG_ARCHIVE_LEVEL, D_CFG_ARCHIVE_ZIP_METHOD and
* D_CFG_ARCHIVE_SEVENZIP_METHOD, the defaults entries are written with. All are
* in config/c/util/archive/cfg_archive.h.
*
*
* path:      /inc/djinterp/c/util/archive/archive_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.29
*                                                            revised: 2026.12.05
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FORMAT IDENTITY
    ---------------
2.  KNOB CONSTANT SETS
    ------------------
3.  OPTION LAYOUT
    -------------
4.  THE ENTRY
    ---------
5.  LAYOUT ASSERTIONS
    -----------------
    1.  dj_zip_options: 4 dense numeric knobs, then password
    2.  dj_tar_options: 2 dense numeric knobs, no text
    3.  dj_gz_options: 2 dense numeric knobs, then original_name
    4.  dj_sevenzip_options: 5 dense numeric knobs, then password
    5.  dj_rar_options: 3 dense numeric knobs, then password
    6.  dj_archive_options: 4 dense knobs, then comment, then codec
    7.  dj_archive_entry
6.  OPTION OPERATIONS
    -----------------
7.  CAPABILITY
    ----------
8.  CONTAINER SIGNATURES
    --------------------
9.  TRANSFORM LEAVES
    ----------------
10. LOG CODES
    ---------
*/

#ifndef DJINTERP_C_UTIL_ARCHIVE_COMMON_H
#define DJINTERP_C_UTIL_ARCHIVE_COMMON_H 1

// std
// c
#include <stddef.h>  // size_t, offsetof
// djinterp
#include "../../djinterp.h"  // framework root
#include "../compress/compress_common.h"  // status, sink, dj_compress_options
#include "../../../config/c/util/archive/cfg_archive.h"  // D_INTERNAL_ARCHIVE_*
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t, int64_t, uint32_t


//   cfg_qualifiers.h lets a project take ownership of the D_EXTERN_C family by
// setting D_CFG_DEFINE_EXTERN_C to 0.  This header needs it - every
// declaration below must carry C linkage so one compiled object serves both
// languages - so say so in one sentence rather than failing as a cascade of
// syntax errors fifty lines further down.
#if !defined(D_EXTERN_C_BEGIN)
    #error "archive_common.h needs D_EXTERN_C_BEGIN; \
define it or set D_CFG_DEFINE_EXTERN_C to 1"
#endif

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FORMAT IDENTITY
//==============================================================================


//   Values are pinned explicitly and must not be reordered.  This ordering -
// zip, tar, gz, tar_gz, sevenzip, rar - is the one output_packaging and
// document_bundle already pass by value, and it deliberately differs from
// DTest's DTestArchiveFormat, which orders tar_gz before gz.  A static_cast
// between the two produces the wrong container silently; the bridge is three
// switches for that reason and must stay so.

// dj_format_id
//   enum: the container formats this framework names.  `gz` is a single
// compressed stream rather than a directory of members, and `tar_gz` is a tar
// container inside one, which is why both appear here alongside the true
// multi-member containers.
enum dj_format_id
{
    D_FORMAT_ID_ZIP         = 0,
    D_FORMAT_ID_TAR         = 1,
    D_FORMAT_ID_GZ          = 2,
    D_FORMAT_ID_TAR_GZ      = 3,
    D_FORMAT_ID_SEVENZIP    = 4,
    D_FORMAT_ID_RAR         = 5
};

// D_FORMAT_ID_COUNT
//   constant: the number of enumerators in dj_format_id.
#define D_FORMAT_ID_COUNT   6

// D_FORMAT_ID_IS_VALID
//   macro: 1 when _f names a format this framework knows.  Says nothing about
// whether the build can read or write it.
#define D_FORMAT_ID_IS_VALID(_f)                                               \
    ( ((int)(_f) >= 0) &&                                                      \
      ((int)(_f) < D_FORMAT_ID_COUNT) )

// D_FORMAT_ID_IS_SINGLE_STREAM
//   macro: 1 for a format that carries exactly one member and no directory.
// `gz` is the only such format; a create call naming it with more than one
// entry is a formal error, not a truncation.
#define D_FORMAT_ID_IS_SINGLE_STREAM(_f)                                       \
    ( (int)(_f) == (int)D_FORMAT_ID_GZ )


/**
 * @brief The format's canonical name.
 *
 * @param[in] _format  the format to name.
 * @return a static, NUL-terminated name, or "unknown".
 */
const char*
d_format_id_name(
    enum dj_format_id _format
);

/**
 * @brief The conventional file suffix, leading dot included.
 *
 * @param[in] _format  the format to describe.
 * @return a static, NUL-terminated suffix.
 */
const char*
d_format_suffix(
    enum dj_format_id _format
);

/**
 * @brief Resolve a format name, accepting the canonical spelling and the
 *        aliases a command line is likely to carry.
 *
 * @param[in]  _name        the name; may be null, which never matches.
 * @param[out] _out_format  receives the format on success; untouched on
 *                          failure.
 * @return 1 when the name resolved, 0 otherwise.
 */
int
d_format_id_from_name(
    const char*        _name,
    enum dj_format_id* _out_format
);

/**
 * @brief Infer a format from a path's extension.
 *
 * @param[in]  _path        the path to inspect; may be null, which never
 *                          matches.
 * @param[out] _out_format  receives the format on success; untouched on
 *                          failure.
 * @return 1 when a suffix was recognised, 0 otherwise.
 */
int
d_format_id_from_suffix(
    const char*        _path,
    enum dj_format_id* _out_format
);

/**
 * @brief The codec a format uses for its members when nothing else is
 *        requested.
 *
 * @param[in] _format  the format to query.
 * @return the codec. tar is store because tar itself does not compress -
 *         compression is the outer layer, which is precisely what distinguishes
 *         tar from tar_gz.
 */
enum dj_codec_id
d_format_default_codec(
    enum dj_format_id _format
);


//==============================================================================
// 2.  KNOB CONSTANT SETS
//==============================================================================


//   As in compress_common.h, these are named constant sets and not member
// types: every numeric option member below is an int32_t, because a struct
// member declared with an enum type has an implementation-defined size that C
// and C++ may resolve differently for one declaration.

// dj_zip_method
//   enum: the per-entry ZIP compression method; values are the method codes
// the ZIP specification puts in the local header, so the mapping to the wire
// is the identity.  `lzma` is named so a reader can report it, but neither the
// writer nor the reader handles it (D_PACK_STATUS_UNSUPPORTED): ZIP's LZMA is
// a raw LZMA1 stream, which the codec set does not make.
enum dj_zip_method
{
    D_ZIP_METHOD_STORE   = 0,
    D_ZIP_METHOD_DEFLATE = 8,
    D_ZIP_METHOD_BZIP2   = 12,
    D_ZIP_METHOD_LZMA    = 14,
    D_ZIP_METHOD_ZSTD    = 93,
    D_ZIP_METHOD_XZ      = 95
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
// sentinel compress_common.h uses, for the same reason and resolved the same
// way - by the core, never by the backend.
#define D_ARCHIVE_KNOB_UNSET    D_COMPRESS_KNOB_UNSET


//==============================================================================
// 3.  OPTION LAYOUT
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
    struct dj_pack_text  password;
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
    struct dj_pack_text  original_name;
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
    struct dj_pack_text  password;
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
    struct dj_pack_text  password;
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
    struct dj_pack_text          comment;
    struct dj_compress_options   codec;
    struct dj_zip_options        zip;
    struct dj_tar_options        tar;
    struct dj_gz_options         gz;
    struct dj_sevenzip_options   sevenzip;
    struct dj_rar_options        rar;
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
// 4.  THE ENTRY
//==============================================================================


//   One member of a container.  Borrowed throughout: `name` and `data` point
// at memory the caller owns for the duration of the call, and an entry list is
// a plain array of these.
//
//   The same type serves creation and extraction.  On the way in the caller
// fills the spans; on the way out d_archive_extract fills them to point into
// the arena the caller supplied.  One type, two directions - a second
// "extracted entry" type would be a second definition of one object.

// dj_archive_entry
//   struct: a container member - its path, its bytes, and the metadata a
// writer records.  A directory member carries an empty payload; `mode` and
// `mtime` of 0 mean "let the writer choose", which is how a reproducible
// archive is requested.
struct dj_archive_entry
{
    struct dj_pack_text      name;
    struct dj_pack_bytes     data;
    int32_t                 is_directory;
    uint32_t                mode;
    int64_t                 mtime;
};

// D_ARCHIVE_ENTRY_INIT
//   macro: an empty entry - no name, no payload, not a directory, and both
// metadata fields left for the writer to choose.
#define D_ARCHIVE_ENTRY_INIT                                                   \
{                                                                              \
    D_PACK_TEXT_NONE,                                                          \
    D_PACK_BYTES_NONE,                                                         \
    0,                                                                         \
    (uint32_t)0,                                                               \
    (int64_t)0                                                                 \
}

// D_ARCHIVE_MODE_FILE_DEFAULT
//   constant: the permission bits a writer records for a regular file when
// `mode` is 0 - 0644.  Pinned rather than taken from the process umask, which
// would make the output depend on the environment and break parity.
#define D_ARCHIVE_MODE_FILE_DEFAULT     0644u

// D_ARCHIVE_MODE_DIR_DEFAULT
//   constant: the permission bits a writer records for a directory when `mode`
// is 0 - 0755.  Pinned for the same reason.
#define D_ARCHIVE_MODE_DIR_DEFAULT      0755u

// dj_archive_layout
//   struct: the two region sizes an extraction needs - how many entries the
// container holds, and how many bytes their names and payloads occupy in
// total.  Returned by d_archive_measure and, filled in, by d_archive_extract.
struct dj_archive_layout
{
    size_t  entry_count;
    size_t  arena_size;
};


//==============================================================================
// 5.  LAYOUT ASSERTIONS
//==============================================================================


//   The Layout law, with one difference from compress_common.h that is worth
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

D_STATIC_ASSERT(sizeof(struct dj_pack_text) == sizeof(struct dj_pack_bytes),
                "dj_pack_text / dj_pack_bytes: spans must share a shape");

D_STATIC_ASSERT(offsetof(struct dj_pack_text,
                         data) == 0,
                "dj_pack_text: field drift at data");

D_STATIC_ASSERT(offsetof(struct dj_pack_bytes,
                         data) == 0,
                "dj_pack_bytes: field drift at data");

// 5.1    dj_zip_options: 4 dense numeric knobs, then password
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

// 5.2    dj_tar_options: 2 dense numeric knobs, no text
//------------------------------------------------------------------------------
D_STATIC_ASSERT(sizeof(struct dj_tar_options) == (2 * sizeof(int32_t)),
                "dj_tar_options: layout drift");

D_STATIC_ASSERT(offsetof(struct dj_tar_options,
                         numeric_owner) ==
                (1 * sizeof(int32_t)),
                "dj_tar_options: field drift at numeric_owner");

// 5.3    dj_gz_options: 2 dense numeric knobs, then original_name
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_gz_options,
                         store_mtime) ==
                (1 * sizeof(int32_t)),
                "dj_gz_options: field drift at store_mtime");

D_STATIC_ASSERT(offsetof(struct dj_gz_options,
                         original_name) >=
                (2 * sizeof(int32_t)),
                "dj_gz_options: original_name must follow the numeric prefix");

// 5.4    dj_sevenzip_options: 5 dense numeric knobs, then password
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

// 5.5    dj_rar_options: 3 dense numeric knobs, then password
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

// 5.6    dj_archive_options: 4 dense knobs, then comment, then codec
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

// 5.7    dj_archive_entry
//------------------------------------------------------------------------------
D_STATIC_ASSERT(offsetof(struct dj_archive_entry,
                         name) == 0,
                "dj_archive_entry: field drift at name");

D_STATIC_ASSERT(offsetof(struct dj_archive_entry,
                         data) ==
                sizeof(struct dj_pack_text),
                "dj_archive_entry: field drift at data");

D_STATIC_ASSERT(sizeof(struct dj_archive_layout) == (2 * sizeof(size_t)),
                "dj_archive_layout: layout drift");


//==============================================================================
// 6.  OPTION OPERATIONS
//==============================================================================


//   The archive counterparts of compress_common.h's option operations, and the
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

/**
 * @brief Produce a fully specified container option set.
 *
 * @param[in]  _format  the format the set is being resolved for.
 * @param[in]  _in      the set to resolve; may be null, which resolves as
 *                      pristine.
 * @param[out] _out     receives the resolved set; must not be null and may
 *                      alias _in.
 * @return D_PACK_STATUS_OK, or D_PACK_STATUS_INVALID_ARGUMENT.
 */
enum dj_pack_status
d_archive_options_resolve(
    enum dj_format_id                _format,
    const struct dj_archive_options* _in,
    struct dj_archive_options*       _out
);

/**
 * @brief Whether the knobs relevant to a format are coherent.
 *
 * @param[in]  _format        the format whose rules apply.
 * @param[in]  _options       the set to check; may be null, which is trivially
 *                            valid.
 * @param[out] _out_offender  receives the first offending knob; may be null.
 * @return D_PACK_STATUS_OK, or a formal status naming the offender.
 */
enum dj_pack_status
d_archive_options_validate(
    enum dj_format_id                _format,
    const struct dj_archive_options* _options,
    enum dj_archive_knob*            _out_offender
);


//==============================================================================
// 7.  CAPABILITY
//==============================================================================


//   Read and write capability are separate questions and must stay so: RAR is
// readable by four backends and writable by none of them, and 7z write support
// depends on the backend rather than on the format.  Collapsing the two into
// one "supported" predicate is what makes a writer report a formal failure as
// though the format were unknown.
//
//   d_archive_entry_name_is_valid is here rather than in a writer because the
// rule is a property of the container vocabulary: a name is rejected for
// absolute paths, for `..` traversal, and for a directory entry whose payload
// is non-empty.  A caller that sanitises before building an entry list gets
// the same answer as the writer would, which is what lets a test assert the
// rule without invoking a backend.

/**
 * @brief Whether this build can read a format.
 *
 * @param[in] _format  the format to query.
 * @return 1 when readable, 0 otherwise.
 */
int
d_format_is_readable(
    enum dj_format_id _format
);

/**
 * @brief Whether this build can create a format.
 *
 * @param[in] _format  the format to query.
 * @return 1 when writable, 0 otherwise.
 */
int
d_format_is_writable(
    enum dj_format_id _format
);

/**
 * @brief Whether a format can carry members encoded with a codec.
 *
 * @param[in] _format  the container format.
 * @param[in] _codec   the codec in question.
 * @return 1 when the pairing is legal and this build can perform the codec.
 */
int
d_format_supports_codec(
    enum dj_format_id _format,
    enum dj_codec_id  _codec
);

/**
 * @brief Whether a format defines member or header encryption at all.
 *
 * @param[in] _format  the format to query.
 * @return 1 when the format defines encryption, 0 otherwise.
 */
int
d_format_supports_encryption(
    enum dj_format_id _format
);

/**
 * @brief Which backend serves a format on this build.
 *
 * @param[in] _format  the format to query.
 * @return a D_ENV_ARCHIVE_BACKEND_* constant. tar and zip report
 *         BACKEND_BUILTIN when no library was detected, which is now a true
 *         statement rather than an aspiration.
 */
int
d_format_backend_id(
    enum dj_format_id _format
);

/**
 * @brief The name of the backend serving a format.
 *
 * @param[in] _format  the format to query.
 * @return a static, NUL-terminated backend name.
 */
const char*
d_format_backend_name(
    enum dj_format_id _format
);

/**
 * @brief The formats this build can create, in enumeration order.
 *
 * @param[out] _out_formats   receives the formats; may be null to count only.
 * @param[in]  _out_capacity  how many entries _out_formats holds.
 * @return the total number writable, which may exceed _out_capacity.
 */
size_t
d_format_writable_list(
    enum dj_format_id* _out_formats,
    size_t             _out_capacity
);

/**
 * @brief Whether an entry name is safe to write and safe to extract.
 *
 * @param[in] _name  the name to check.
 * @return 1 when the name is acceptable, 0 otherwise.
 */
int
d_archive_entry_name_is_valid(
    struct dj_pack_text _name
);

/**
 * @brief Whether an entry is internally coherent.
 *
 * @param[in] _entry  the entry to check; may be null, which is not valid.
 * @return 1 when the name passes and a directory carries no payload, 0
 *         otherwise.
 */
int
d_archive_entry_is_valid(
    const struct dj_archive_entry* _entry
);


//==============================================================================
// 8.  CONTAINER SIGNATURES
//==============================================================================


//   Container recognition, the archive counterpart of d_codec_signature_matches
// and the core home for the checks test_archive.hpp currently performs by
// hand against emitted bytes (the ZIP end-of-central-directory scan, the ustar
// magic at offset 257).
//
//   tar has no magic at offset 0 - `ustar` sits at byte 257 - so recognising
// a tar requires at least a full 512-byte record, and d_format_signature_length
// reports that rather than a nominal small number.

/**
 * @brief Whether a buffer opens with a container's signature.
 *
 * @param[in] _format  the container to test for.
 * @param[in] _data    the buffer; may be null, which never matches.
 * @param[in] _size    the buffer's length.
 * @return 1 when the buffer opens with that container, 0 otherwise.
 */
int
d_format_signature_matches(
    enum dj_format_id _format,
    const void*       _data,
    size_t            _size
);

/**
 * @brief How many leading bytes are needed to recognise a container.
 *
 * @param[in] _format  the format to query.
 * @return the byte count needed.
 */
int
d_format_signature_length(
    enum dj_format_id _format
);

/**
 * @brief Identify a container from its opening bytes.
 *
 * @param[in]  _data        the buffer to inspect.
 * @param[in]  _size        its length.
 * @param[out] _out_format  receives the format on success; untouched on
 *                          failure.
 * @return 1 when a container was recognised, 0 otherwise.
 */
int
d_format_detect(
    const void*        _data,
    size_t             _size,
    enum dj_format_id* _out_format
);


//==============================================================================
// 9.  TRANSFORM LEAVES
//==============================================================================


//   Create follows compress_common.h's two-call buffer protocol exactly:
// _out == NULL with _out_capacity == 0 measures, a too-small buffer returns
// D_PACK_STATUS_BUFFER_TOO_SMALL with *_out_size set to the requirement.  The
// sink form streams and pays one pass.
//
//   An empty entry list is legal for every multi-member format and produces a
// valid empty container; it is a formal error only for gz, which has no
// directory to be empty.  Passing count 0 with a null entry base is therefore
// the normal way to ask for an empty archive, and document_bundle already
// relies on that - it passes a null base rather than indexing an empty
// vector.
//
//   Extract is the two-region form described in the header banner:
//     1. d_archive_measure reports entry_count and arena_size.
//     2. The caller supplies an entry array of at least entry_count and an
//        arena of at least arena_size.
//     3. d_archive_extract fills both, and each entry's name and data spans
//        point into the arena.  The entries are valid for exactly as long as
//        the arena is.
//   Either region being too small yields D_PACK_STATUS_BUFFER_TOO_SMALL with
// *_out_used carrying both requirements, so one retry suffices.
//
//   d_archive_extract_entry pulls a single member by name without materialising
// the rest, for the common case of reading one file out of a container.
//
//   Staged create is the third region, for the writes that need scratch
// memory the kernel does not allocate:
//     1. d_archive_stage_size reports how big a stage these members need.
//        tar.gz needs its tar's size: the tar is written there, then
//        compressed from there.  ZIP can use a stage to compress each member
//        once instead of three times.  Every other format reports 0.
//     2. d_archive_create_staged (buffer) or d_archive_create_staged_to_sink
//        (sink) writes the container, using the stage.
//   A stage shorter than the size reported is D_PACK_STATUS_INVALID_ARGUMENT,
// so D_PACK_STATUS_BUFFER_TOO_SMALL keeps its one meaning: the output.  The
// unstaged create calls report tar.gz as D_PACK_STATUS_UNSUPPORTED.  Reading
// needs no stage in any format: a tar.gz is inflated straight through the
// tar reader.

/**
 * @brief An upper bound on the size of a container built from these entries.
 *
 * @param[in]  _format       the container format.
 * @param[in]  _entries      the members; may be null when _entry_count is 0.
 * @param[in]  _entry_count  how many.
 * @param[in]  _options      the tuning; may be null.
 * @param[out] _out_bound    receives the bound.
 * @return D_PACK_STATUS_OK, or D_PACK_STATUS_INVALID_ARGUMENT.
 */
enum dj_pack_status
d_archive_bound(
    enum dj_format_id                _format,
    const struct dj_archive_entry*   _entries,
    size_t                           _entry_count,
    const struct dj_archive_options* _options,
    size_t*                          _out_bound
);

/**
 * @brief Write a container into a caller-owned buffer under the two-call
 *        protocol.
 *
 * @param[in]  _format        the container format.
 * @param[in]  _entries       the members; may be null when _entry_count is 0.
 * @param[in]  _entry_count   how many.
 * @param[in]  _options       the tuning; null requests the core's pinned
 *                            defaults.
 * @param[out] _out           the destination; null with _out_capacity 0
 *                            measures.
 * @param[in]  _out_capacity  how many bytes _out holds.
 * @param[out] _out_size      receives the produced or required size.
 * @return D_PACK_STATUS_OK, D_PACK_STATUS_BUFFER_TOO_SMALL with the requirement
 *         in *_out_size, or a status describing the failure.
 */
enum dj_pack_status
d_archive_create(
    enum dj_format_id                _format,
    const struct dj_archive_entry*   _entries,
    size_t                           _entry_count,
    const struct dj_archive_options* _options,
    void*                            _out,
    size_t                           _out_capacity,
    size_t*                          _out_size
);

/**
 * @brief Write a container to a sink.
 *
 * @param[in]  _format       the container format.
 * @param[in]  _entries      the members, in order; may be null when
 *                           _entry_count is 0.
 * @param[in]  _entry_count  how many.
 * @param[in]  _options      the tuning; null requests the core's pinned
 *                           defaults.
 * @param[in]  _sink         the destination.
 * @param[out] _out_size     receives the number of bytes produced; may be null.
 * @return D_PACK_STATUS_OK, or a status describing the failure.
 */
enum dj_pack_status
d_archive_create_to_sink(
    enum dj_format_id                _format,
    const struct dj_archive_entry*   _entries,
    size_t                           _entry_count,
    const struct dj_archive_options* _options,
    struct dj_pack_sink              _sink,
    size_t*                          _out_size
);

/**
 * @brief How big a stage the staged create calls need for these members.
 *
 * @param[in]  _format          the container format.
 * @param[in]  _entries         the members; may be null when _entry_count is 0.
 * @param[in]  _entry_count     how many.
 * @param[in]  _options         the tuning; null requests the core's pinned
 *                              defaults.
 * @param[out] _out_stage_size  receives the size.
 * @return D_PACK_STATUS_OK, or a status describing the failure.
 */
enum dj_pack_status
d_archive_stage_size(
    enum dj_format_id                _format,
    const struct dj_archive_entry*   _entries,
    size_t                           _entry_count,
    const struct dj_archive_options* _options,
    size_t*                          _out_stage_size
);

/**
 * @brief Write a container into a caller-owned buffer, using a caller's stage.
 *
 * @param[in]     _format          the container format.
 * @param[in]     _entries         the members; may be null when _entry_count is
 *                                 0.
 * @param[in]     _entry_count     how many.
 * @param[in]     _options         the tuning; null requests the core's pinned
 *                                 defaults.
 * @param[in,out] _stage           the stage; may be null when its size is 0.
 * @param[in]     _stage_capacity  its size.
 * @param[out]    _out             the destination; null with _out_capacity 0
 *                                 measures.
 * @param[in]     _out_capacity    how many bytes _out holds.
 * @param[out]    _out_size        receives the produced or required size.
 * @return As d_archive_create, and D_PACK_STATUS_INVALID_ARGUMENT for a short
 *         stage.
 */
enum dj_pack_status
d_archive_create_staged(
    enum dj_format_id                _format,
    const struct dj_archive_entry*   _entries,
    size_t                           _entry_count,
    const struct dj_archive_options* _options,
    void*                            _stage,
    size_t                           _stage_capacity,
    void*                            _out,
    size_t                           _out_capacity,
    size_t*                          _out_size
);

/**
 * @brief Write a container to a sink, using a caller's stage: the call for
 *        tar.gz, and for a ZIP that compresses each member once.
 *
 * @param[in]     _format          the container format.
 * @param[in]     _entries         the members, in order; may be null when
 *                                 _entry_count is 0.
 * @param[in]     _entry_count     how many.
 * @param[in]     _options         the tuning; null requests the core's pinned
 *                                 defaults.
 * @param[in,out] _stage           at least d_archive_stage_size bytes; may be
 *                                 null when that is 0.
 * @param[in]     _stage_capacity  its size.
 * @param[in]     _sink            the destination.
 * @param[out]    _out_size        receives the number of bytes produced; may be
 *                                 null.
 * @return D_PACK_STATUS_OK, D_PACK_STATUS_INVALID_ARGUMENT for a stage that is
 *         too small, or a status describing the failure.
 */
enum dj_pack_status
d_archive_create_staged_to_sink(
    enum dj_format_id                _format,
    const struct dj_archive_entry*   _entries,
    size_t                           _entry_count,
    const struct dj_archive_options* _options,
    void*                            _stage,
    size_t                           _stage_capacity,
    struct dj_pack_sink              _sink,
    size_t*                          _out_size
);

/**
 * @brief Report the two region sizes an extraction of this container needs.
 *
 * @param[in]  _format      the container format.
 * @param[in]  _in          the archive bytes.
 * @param[in]  _in_size     how many.
 * @param[in]  _options     the tuning; may be null.
 * @param[out] _out_layout  receives the entry count and arena size; must not be
 *                          null.
 * @return D_PACK_STATUS_OK, or a formal status when the archive is malformed.
 */
enum dj_pack_status
d_archive_measure(
    enum dj_format_id                _format,
    const void*                      _in,
    size_t                           _in_size,
    const struct dj_archive_options* _options,
    struct dj_archive_layout*        _out_layout
);

/**
 * @brief Read a container's members into caller-owned regions.
 *
 * @param[in]  _format      the container format.
 * @param[in]  _in          the archive bytes.
 * @param[in]  _in_size     how many.
 * @param[in]  _options     the tuning; may be null.
 * @param[out] _entries     receives the members.
 * @param[in]  _entry_cap   how many entries _entries holds.
 * @param[out] _arena       receives names and payloads.
 * @param[in]  _arena_size  how many bytes _arena holds.
 * @param[out] _out_used    receives the required entry count and arena size.
 * @return D_PACK_STATUS_OK, D_PACK_STATUS_BUFFER_TOO_SMALL, or a formal status.
 */
enum dj_pack_status
d_archive_extract(
    enum dj_format_id                _format,
    const void*                      _in,
    size_t                           _in_size,
    const struct dj_archive_options* _options,
    struct dj_archive_entry*         _entries,
    size_t                           _entry_cap,
    void*                            _arena,
    size_t                           _arena_size,
    struct dj_archive_layout*        _out_used
);

/**
 * @brief Pull one member out by name without materialising the rest.
 *
 * @param[in]  _format        the container format.
 * @param[in]  _in            the archive bytes.
 * @param[in]  _in_size       how many.
 * @param[in]  _name          the member's name, compared byte for byte;
 *                            nonempty.
 * @param[in]  _options       the tuning; may be null.
 * @param[out] _out           the destination; null with _out_capacity 0
 *                            measures.
 * @param[in]  _out_capacity  how many bytes _out holds.
 * @param[out] _out_size      receives the produced or required size.
 * @return D_PACK_STATUS_OK, D_PACK_STATUS_BUFFER_TOO_SMALL, or a formal status.
 *         D_PACK_STATUS_INVALID_ARGUMENT when no member carries that name.
 */
enum dj_pack_status
d_archive_extract_entry(
    enum dj_format_id                _format,
    const void*                      _in,
    size_t                           _in_size,
    struct dj_pack_text              _name,
    const struct dj_archive_options* _options,
    void*                            _out,
    size_t                           _out_capacity,
    size_t*                          _out_size
);


//==============================================================================
// 10. LOG CODES
//==============================================================================


// D_ARCHIVE_LOG_CODES
//   table: archive's codes for the log, the module "archive", numbered as
// dj_pack_status numbers them, in archive's own words; D_PACK_STATUS_OK has
// no row. Each row is a number, a name, a class, a grade, a template and the
// facts it names (log.h, 2.4). archive is below the log and never logs (the
// log's decision 67): these are only the rows, which include nothing of the
// log's, and the log declares and registers the table itself (log_codes.h).
//   Facts: `format`, its name ("tar_gz", d_format_id_name); `member`, the entry
// the failure is about; `needed`, the bytes a result or a stage needs;
// `native`, the backend's own code. Grades as compress's: rejected for a
// request refused before any byte was made; failed for one that ran and
// could not finish.
#define D_ARCHIVE_LOG_CODES(X, m)                                              \
    X(m, 1, unavailable, OPERATION_UNSUPPORTED, REJECTED,                      \
      "{?format}{format}: {/}this build was compiled without the format or "   \
      "its codec", (format))                                                   \
    X(m, 2, unsupported, FORMAT_UNSUPPORTED, REJECTED,                         \
      "{?format}{format}: {/}the format cannot hold that"                      \
      "{?member}: {member}{/}", (format, member))                              \
    X(m, 3, invalid_argument, ARGUMENT_INVALID, REJECTED,                      \
      "{?format}{format}: {/}the request is malformed"                         \
      "{?member}: {member}{/}", (format, member))                              \
    X(m, 4, corrupt_input, FORMAT_MALFORMED, FAILED,                           \
      "{?format}{format}: {/}the input is not a valid archive"                 \
      "{?member} at {member}{/}", (format, member))                            \
    X(m, 5, truncated_input, FORMAT_TRUNCATED, FAILED,                         \
      "{?format}{format}: {/}the input ends before the archive does"           \
      "{?member} in {member}{/}", (format, member))                            \
    X(m, 6, wrong_password, ACCESS_UNAUTHENTICATED, FAILED,                    \
      "{?format}{format}: {/}the passphrase does not decrypt "                 \
      "{?member}{member}{:}it{/}", (format, member))                           \
    X(m, 256, buffer_too_small, QUANTITY_SIZE, FAILED,                         \
      "{?format}{format}: {/}the output or its stage is smaller than the "     \
      "result{?needed}, which needs {needed} bytes{/}", (format, needed))      \
    X(m, 257, no_memory, RESOURCE_MEMORY, FAILED,                              \
      "{?format}{format}: {/}the backend could not allocate", (format))        \
    X(m, 258, sink_error, IO_FAILED, FAILED,                                   \
      "{?format}{format}: {/}the sink refused bytes", (format))                \
    X(m, 259, backend_error, GENERIC_CALLEE, FAILED,                           \
      "{?format}{format}: {/}the codec's library failed"                       \
      "{?native} (its code {native}){/}", (format, native))


D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_ARCHIVE_COMMON_H
