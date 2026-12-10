/*******************************************************************************
* djinterp [c][utility]                                                archive.h
*
* The C face of the archive kernel: tier 1a.
*   Ergonomics only, on the same terms as compress.h: every macro expands to a
* call into archive_common.h, and nothing here decides anything. If a change to
* this file would change an output byte, it belongs in the core.
*
*   The three-file split:
*     archive_common.h / .c   the kernel, compiled by both languages.
*     archive.h       (this)  the C face.
*     archive.hpp / .cpp      the C++ face.
*
*   C++ does not include this file. The C++ face wraps archive_common.h
* directly, and the #ifdef below enforces it.
*
*   The stated reason used to be compound literals, and is no longer true. The
* seven span builders in section 1 were casts over brace initialisers; they are
* now calls to sink_common.h's constructors, which C++ compiles. What remains
* C-only here is the _Generic in section 4, and that already degrades below C11.
* So the split is currently a policy, not a language constraint: do not
* re-justify it by the old reason. Whether to keep it is an open question and
* belongs with the same question about compress.h.
*
*   No archive.c: everything here is a macro or a D_INLINE (`static inline`)
* function, so this header exports no external symbol.
*
*   The problem this face solves. The core's entry model is a borrowed pointer
* pair, which is the right representation and a poor thing to type. Building a
* three-file archive by hand is fifteen assignments across three named locals,
* and the failure mode is silent - a forgotten `is_directory` or an
* uninitialised `mtime` produces a valid archive with wrong metadata, which no
* round-trip test catches because the round trip preserves the wrong value
* faithfully.
*
*   D_ARCHIVE_FILE and its siblings collapse each entry to one expression with
* every field accounted for, so an omission is a compile error rather than a
* wrong byte. That is the whole justification for the section; the rest of this
* header is the same four categories compress.h has.
*
*   Lifetime, stated once. An entry borrows. The builders below produce compound
* literals whose storage lasts to the end of the enclosing block, and the name
* and payload they point at must outlive the d_archive_create call, not merely
* the builder. Both conditions hold for the ordinary shape - a literal array of
* entries over string literals and caller buffers, passed to a create call in
* the same block. Storing an entry list beyond its block, or over a buffer that
* is then reused, is the one way to misuse this file, and no macro can catch it.
*
*   Tiering. As compress.h: _Generic is C11 and degrades to the enumerator
* spelling below it. Everything else is C99.
*
* HOW TO USE
* ----------
*   Include it from C. Build each entry with D_ARCHIVE_FILE, D_ARCHIVE_DIR or
* D_ARCHIVE_ENTRY_FULL, in a named array, and write the array with
* D_ARCHIVE_CREATE_LIST, which counts it, or with D_ARCHIVE_CREATE_INTO or
* D_ARCHIVE_CREATE_TO_ARRAY. Read in three steps, as section 6 shows:
* D_ARCHIVE_MEASURE_EXTRACT for the sizes, two regions of those sizes, then
* D_ARCHIVE_EXTRACT_INTO. Name a format with D_FORMAT; walk the formats this
* build has with D_FOR_EACH_WRITABLE_FORMAT and D_FOR_EACH_READABLE_FORMAT, and
* an extraction's entries with D_FOR_EACH_ENTRY.
*
* OPTIONS
* -------
*   The builders' arguments - d_archive_at_level's and
* d_archive_at_codec_level's levels, d_archive_encrypted_zip's password - and
* the option set the shorthand calls take; NULL there is the pristine set.
*
* CONFIGURATION
* -------------
*   None: this header reads no knob, and the kernel's are archive_common.h's.
*
*
* path:      /inc/djinterp/c/util/archive/archive.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.29
*                                                            revised: 2026.12.05
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SPAN BUILDERS
    -------------
2.  ENTRY BUILDERS
    --------------
3.  OPTION BUILDERS
    ---------------
4.  FORMAT NAMING
    -------------
5.  SHORTHAND CALLS
    ---------------
6.  EXTRACTION PATTERN
    ------------------
7.  ITERATION
    ---------
*/

#ifndef DJINTERP_C_UTIL_ARCHIVE_H
#define DJINTERP_C_UTIL_ARCHIVE_H 1

// std
// c
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../sink_common.h"        // dj_pack_text/bytes_from_* - section 1
#include "./archive_common.h"      // the kernel this is notation over
#include "../compress/compress.h"  // D_PACK_OK / D_PACK_TRY / D_CODEC
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t, int64_t, uint32_t


//==============================================================================
// 1.  SPAN BUILDERS
//==============================================================================
//   A dj_pack_text or dj_pack_bytes in two forms, and the distinction is not
// cosmetic - it is forced by C and getting it wrong is a compile error at
// every static call site.
//
//     *_INIT   a brace initialiser.  Valid wherever an initialiser is, which
//              includes an object with static storage duration.
//     (plain)  an expression.  Valid as a function argument or in an
//              assignment; not valid initialising a static, because C99
//              6.7.8p4 requires a constant expression there and a call is not
//              one.
//
//   So a file-scope entry table takes the _INIT forms and an inline argument
// takes the plain ones.
//
//   The plain forms are the kernel constructors, not compound literals.  They
// used to be `((struct dj_pack_text)D_TEXT_INIT(...))` and so on - seven casts
// over brace initialisers, which is a second spelling of
// d_pack_text_from_cstr / d_pack_text_from_span / d_pack_bytes_from_span, all
// three of which sink_common.h has exported the whole time.  Two spellings of
// one constructor is the defect this tree keeps finding, and a compound
// literal is also the one construct in this header C++ cannot compile, so the
// two problems had one fix.
//
//   They diverge on exactly one input, and it is worth knowing which.  The
// constructors normalise a null pointer to the empty span, so
// D_TEXT_SPAN(NULL, 5) is { NULL, 0 }; the brace form cannot call anything and
// D_TEXT_SPAN_INIT(NULL, 5) is { NULL, 5 }.  The constructors are right, and
// the case cannot arise in a static initialiser, which is the only place the
// _INIT forms belong.
//
//   The literal builders take their length from the literal rather than calling
// strlen, which matters twice: it is constant-folded, and it is correct for a
// literal containing an interior NUL, where strlen is not.  That rule lives in
// D_INTERNAL_PACK_LITERAL_LEN so the _INIT form and the plain form cannot
// disagree about it.

// D_INTERNAL_PACK_LITERAL_LEN
//   macro: the length of a string literal, excluding its terminator.  Named
// because both the _INIT forms and the plain forms need it and a second
// spelling of `sizeof(_lit) - 1u` is a place the two can disagree.
#define D_INTERNAL_PACK_LITERAL_LEN(_lit)   (sizeof(_lit) - 1u)

// D_TEXT_INIT
//   macro: brace initialiser for a dj_pack_text over the string literal _lit.
// Only valid for a literal - for a runtime pointer use D_TEXT_CSTR or
// D_TEXT_SPAN_INIT.
#define D_TEXT_INIT(_lit)           { (_lit),                                  \
                                      D_INTERNAL_PACK_LITERAL_LEN(_lit) }

// D_TEXT_SPAN_INIT
//   macro: brace initialiser for a dj_pack_text over an explicit pointer and
// length.
#define D_TEXT_SPAN_INIT(_p, _n)    { (_p), (size_t)(_n) }

// D_BYTES_INIT
//   macro: brace initialiser for a dj_pack_bytes over a pointer and size.
#define D_BYTES_INIT(_p, _n)        { (_p), (size_t)(_n) }

// D_BYTES_LITERAL_INIT
//   macro: brace initialiser for a dj_pack_bytes over a string literal's
// characters, excluding its terminator.
#define D_BYTES_LITERAL_INIT(_lit)  { (_lit),                                  \
                                      D_INTERNAL_PACK_LITERAL_LEN(_lit) }

// D_TEXT
//   macro: a dj_pack_text over the string literal _lit, as an expression.
#define D_TEXT(_lit)                                                           \
    d_pack_text_from_span((_lit),                                              \
                          D_INTERNAL_PACK_LITERAL_LEN(_lit))

// D_TEXT_SPAN
//   macro: a dj_pack_text over an explicit pointer and length, as an
// expression.
#define D_TEXT_SPAN(_p, _n)                                                    \
    d_pack_text_from_span((_p),                                                \
                          (size_t)(_n))

// D_TEXT_CSTR
//   macro: a dj_pack_text over a NUL-terminated runtime pointer, as an
// expression.  This is the only span builder that consults a terminator, and
// it has no _INIT form: strlen is not a constant expression, so it can never
// initialise a static.
#define D_TEXT_CSTR(_p)                                                        \
    d_pack_text_from_cstr(_p)

// D_BYTES
//   macro: a dj_pack_bytes over a pointer and size, as an expression.
#define D_BYTES(_p, _n)                                                        \
    d_pack_bytes_from_span((_p),                                               \
                           (size_t)(_n))

// D_BYTES_LITERAL
//   macro: a dj_pack_bytes over a string literal's characters, as an
// expression.
#define D_BYTES_LITERAL(_lit)                                                  \
    d_pack_bytes_from_span((_lit),                                             \
                           D_INTERNAL_PACK_LITERAL_LEN(_lit))

// D_BYTES_NONE
//   macro: the empty byte span as an expression.  The counterpart of
// sink_common.h's D_PACK_BYTES_NONE, which is the brace form.
#define D_BYTES_NONE                                                           \
    d_pack_bytes_from_span((const void*)0,                                     \
                           (size_t)0)

// D_BYTES_ARRAY
//   macro: a dj_pack_bytes over the whole of array _arr, size taken from its
// own declaration.  Passing a pointer where an array was meant is caught by
// D_ARRAY_STATIC_SIZE rather than silently yielding a size of 1.
#define D_BYTES_ARRAY(_arr)                                                    \
    d_pack_bytes_from_span((_arr),                                             \
                           D_ARRAY_STATIC_SIZE(_arr))


//==============================================================================
// 2.  ENTRY BUILDERS
//==============================================================================
//   One expression per entry, every field accounted for - and, as in section
// 1, an _INIT form for the static case.  A file-scope entry table is the normal
// shape for a fixture, so the _INIT forms are not an edge case.
//
//   Mode and mtime default to 0, which the core reads as "writer chooses" and
// resolves to D_ARCHIVE_MODE_FILE_DEFAULT / _DIR_DEFAULT and a pinned
// timestamp.  That is what makes the default output reproducible: a 0 here
// means a constant, never the process umask or the wall clock.

// D_ARCHIVE_FILE_INIT
//   macro: brace initialiser for a regular-file entry over a pointer and size,
// with the writer choosing mode and mtime.
#define D_ARCHIVE_FILE_INIT(_name, _data, _size)                               \
    {                                                                          \
        D_TEXT_INIT(_name), D_BYTES_INIT((_data),                              \
                                         (_size)),                             \
        0, (uint32_t)0, (int64_t)0                                             \
    }

// D_ARCHIVE_TEXT_INIT
//   macro: brace initialiser for a regular-file entry whose payload is the
// string literal _body, excluding its terminator.
#define D_ARCHIVE_TEXT_INIT(_name, _body)                                      \
    {                                                                          \
        D_TEXT_INIT(_name), D_BYTES_LITERAL_INIT(_body),                       \
        0, (uint32_t)0, (int64_t)0                                             \
    }

// D_ARCHIVE_DIR_INIT
//   macro: brace initialiser for a directory entry - no payload,
// is_directory raised.
#define D_ARCHIVE_DIR_INIT(_name)                                              \
    {                                                                          \
        D_TEXT_INIT(_name), D_PACK_BYTES_NONE,                                 \
        1, (uint32_t)0, (int64_t)0                                             \
    }

// D_ARCHIVE_ENTRY_FULL_INIT
//   macro: brace initialiser for the general entry - explicit mode and mtime.
// Use when reproducing a source tree's metadata rather than normalising it.
#define D_ARCHIVE_ENTRY_FULL_INIT(_name, _data, _size, _is_dir, _mode, _mtime) \
    {                                                                          \
        D_TEXT_INIT(_name), D_BYTES_INIT((_data),                              \
                                         (_size)),                             \
        (int32_t)(_is_dir), (uint32_t)(_mode), (int64_t)(_mtime)               \
    }

// D_ARCHIVE_FILE
//   macro: a regular-file entry over a pointer and size, as an expression.
#define D_ARCHIVE_FILE(_name, _data, _size)                                    \
    ((struct dj_archive_entry)D_ARCHIVE_FILE_INIT((_name),                     \
                                                  (_data),                     \
                                                  (_size)))

// D_ARCHIVE_TEXT
//   macro: a regular-file entry with a string-literal payload, as an
// expression.  The readable form for a test fixture.
#define D_ARCHIVE_TEXT(_name, _body)                                           \
    ((struct dj_archive_entry)D_ARCHIVE_TEXT_INIT((_name),                     \
                                                  (_body)))

// D_ARCHIVE_DIR
//   macro: a directory entry, as an expression.
#define D_ARCHIVE_DIR(_name)                                                   \
    ((struct dj_archive_entry)D_ARCHIVE_DIR_INIT(_name))

// D_ARCHIVE_ENTRY_FULL
//   macro: the general entry builder, as an expression.
#define D_ARCHIVE_ENTRY_FULL(_name, _data, _size, _is_dir, _mode, _mtime)      \
    ((struct dj_archive_entry)D_ARCHIVE_ENTRY_FULL_INIT((_name),               \
                                                        (_data),               \
                                                        (_size),               \
                                                        (_is_dir),             \
                                                        (_mode),               \
                                                        (_mtime)))

#if D_ENV_PP_HAS_VARIADIC_MACROS
D_ENV_PP_VARIADIC_QUIET_BEGIN

// D_ARCHIVE_ENTRIES
//   macro: an entry array as an expression, for passing a whole list inline:
//     d_archive_create(D_FORMAT_ID_ZIP,
//                      D_ARCHIVE_ENTRIES(D_ARCHIVE_TEXT("a.txt", "alpha"),
//                                        D_ARCHIVE_TEXT("b.txt", "beta")),
//                      2, NULL, buf, sizeof buf, &n);
//   The count must still be passed separately, because an array decays to a
// pointer as an argument and its length cannot survive the call.  Prefer a
// named array with the _INIT builders and D_ARCHIVE_CREATE_LIST below, which
// derives the count from the declaration and cannot drift.
#define D_ARCHIVE_ENTRIES(...)                                                 \
    ((const struct dj_archive_entry[]){ __VA_ARGS__ })

D_ENV_PP_VARIADIC_QUIET_END
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

//==============================================================================
// 3.  OPTION BUILDERS
//==============================================================================
//   As compress.h section 2, including the reason these are functions rather
// than compound literals with designated initialisers: C zero-initialises every
// member an initialiser does not name, so a macro form would quietly set the
// unnamed knobs to 0 instead of leaving them UNSET, and 0 is meaningful for
// most of them.  See that section for the full argument.
//
//   For tuning a knob with no named builder, declare and assign:
//       struct dj_archive_options opt = D_ARCHIVE_OPTIONS_INIT;
//       opt.zip.method = D_ZIP_METHOD_DEFLATE;

/**
 * @brief A pristine container option set, as an expression.
 *
 * @return a set with every knob UNSET, as D_ARCHIVE_OPTIONS_INIT makes it.
 *
 * Declares a set from D_ARCHIVE_OPTIONS_INIT and returns it.
 */
D_INLINE
struct dj_archive_options
d_archive_options_of(void)
{
    struct dj_archive_options opt = D_ARCHIVE_OPTIONS_INIT;

    return opt;
}

/**
 * @brief A pristine container option set with the container's own effort at
 *        _level.
 *
 * @note Distinct from the embedded codec's level: see the note on struct
 *       dj_archive_options.
 *
 * @param[in] _level  the effort, on the generic 0 to 9 scale.
 * @return the set.
 *
 * Declares a pristine set and assigns its level.
 */
D_INLINE
struct dj_archive_options
d_archive_at_level(
    int32_t _level
)
{
    struct dj_archive_options opt = D_ARCHIVE_OPTIONS_INIT;

    opt.level = _level;

    return opt;
}

/**
 * @brief A pristine container option set with the embedded codec's level set,
 *        and the container's own effort left UNSET.
 *
 * @note Pairs with d_archive_at_level to test which of the two a call site
 *       consults, as codec_level_options does on the C++ side.
 *
 * @param[in] _level  the codec's level, on the generic 0 to 9 scale.
 * @return the set.
 *
 * Declares a pristine set and assigns its codec block's level.
 */
D_INLINE
struct dj_archive_options
d_archive_at_codec_level(
    int32_t _level
)
{
    struct dj_archive_options opt = D_ARCHIVE_OPTIONS_INIT;

    opt.codec.level = _level;

    return opt;
}

/**
 * @brief A pristine container option set that stores every member uncompressed.
 *
 * @note The mode for payloads already compressed, and the one that works on a
 *       build with no codec at all.
 *
 * @return the set.
 *
 * Declares a pristine set and sets store_only.
 */
D_INLINE
struct dj_archive_options
d_archive_store_only(void)
{
    struct dj_archive_options opt = D_ARCHIVE_OPTIONS_INIT;

    opt.store_only = 1;

    return opt;
}

/**
 * @brief A pristine container option set tuned so that two runs over the same
 *        entries give the same bytes.
 *
 * @note A named builder because each of the five places a container takes in
 *       its environment is silent: the archive is valid either way, and only a
 *       byte comparison across two machines shows it.
 *
 * @return the set.
 *
 * Stops recording permissions and modification times, has tar write numeric
 * owners instead of names, and has gz drop its name and time and write the OS
 * byte 255, "unknown", whatever the build's default.
 */
D_INLINE
struct dj_archive_options
d_archive_reproducible(void)
{
    struct dj_archive_options opt = D_ARCHIVE_OPTIONS_INIT;

    opt.preserve_permissions = 0;
    opt.preserve_mtime       = 0;
    opt.tar.numeric_owner    = 1;
    opt.gz.store_name        = 0;
    opt.gz.store_mtime       = 0;
    opt.gz.os                = D_GZIP_OS_UNKNOWN;

    return opt;
}

/**
 * @brief A pristine container option set asking for AES-256 ZIP encryption with
 *        _password.
 *
 * @note Fixed at AES rather than taking the scheme, because the legacy PKWARE
 *       scheme is broken and should not be one edit away; a caller that needs
 *       it to read old archives sets zip.encryption itself.
 *
 * @param[in] _password  the password, NUL-terminated; borrowed, as every
 *                       dj_pack_text is, so it must outlive the create call,
 *                       not merely this builder.
 * @return the set.
 *
 * Declares a pristine set and sets the ZIP block's encryption and password, the
 * password a span over _password.
 */
D_INLINE
struct dj_archive_options
d_archive_encrypted_zip(
    const char* _password
)
{
    struct dj_archive_options opt = D_ARCHIVE_OPTIONS_INIT;

    opt.zip.encryption = D_ZIP_ENCRYPTION_AES_256;
    opt.zip.password   = d_pack_text_from_cstr(_password);

    return opt;
}


//==============================================================================
// 4.  FORMAT NAMING
//==============================================================================
//   One argument, two spellings, exactly as D_CODEC.  D_FORMAT(zip) is the
// enumerator; D_FORMAT("7z") is the string.  The string arm exists for the same
// reason: a format that arrives from a config file or a command line is text,
// and without it every such call site writes its own switch.

#if D_ENV_LANG_IS_C11_OR_HIGHER

/**
 * @brief The enumerator arm of D_FORMAT: the format it is given.
 *
 * @note There so both arms of the _Generic are calls and the macro has one
 *       shape.
 *
 * @param[in] _format  the format.
 * @return _format.
 *
 * the enumerator arm of D_FORMAT - the identity, so both arms are function
 * calls and the macro has one shape.
 */
D_INLINE
enum dj_format_id
d_internal_format_identity(
    enum dj_format_id _format
)
{
    return _format;
}

/**
 * @brief The string arm of D_FORMAT: a format's name resolved, zip when the
 *        name is unknown.
 *
 * @note A caller that must detect a bad name calls d_format_id_from_name, which
 *       reports it.
 *
 * @param[in] _name  the name, as d_format_id_from_name takes it.
 * @return the format, or D_FORMAT_ID_ZIP.
 *
 * d_format_id_from_name into a variable that starts as zip, which it leaves
 * alone when the name is unknown.
 */
D_INLINE
enum dj_format_id
d_internal_format_from_any(
    const char* _name
)
{
    enum dj_format_id format = D_FORMAT_ID_ZIP;

    (void)d_format_id_from_name(_name,
                                &format);

    return format;
}

// D_FORMAT
//   macro: an enum dj_format_id from either an enumerator or a format name.
#define D_FORMAT(_x)                                                           \
    _Generic((_x),                                                             \
             char*:       d_internal_format_from_any,                          \
             const char*: d_internal_format_from_any,                          \
             default:     d_internal_format_identity)(_x)

#else   // C99: no _Generic

// D_FORMAT
//   macro: degraded form - forwards an enumerator unchanged.  Call
// d_format_id_from_name for the string spelling below C11.
#define D_FORMAT(_x)    (_x)

#endif  // D_ENV_LANG_IS_C11_OR_HIGHER


//==============================================================================
// 5.  SHORTHAND CALLS
//==============================================================================
//   The core's transforms with the options argument omitted.  As in compress.h,
// a NULL options pointer means the core's pinned defaults, resolved in exactly
// one place; these are shorthands and not a second default policy.

// D_ARCHIVE_MEASURE
//   macro: the measure call for creation - sets *_out_size to the exact byte
// count the container would occupy.
#define D_ARCHIVE_MEASURE(_fmt, _entries, _count, _out_size)                   \
    d_archive_create(D_FORMAT(_fmt),                                           \
                     (_entries),                                               \
                     (_count),                                                 \
                     NULL,                                                     \
                     NULL,                                                     \
                     (size_t)0,                                                \
                     (_out_size))

// D_ARCHIVE_CREATE_INTO
//   macro: create into a caller-owned buffer with default tuning.
#define D_ARCHIVE_CREATE_INTO(_fmt, _entries, _count, _out, _cap, _out_size)   \
    d_archive_create(D_FORMAT(_fmt),                                           \
                     (_entries),                                               \
                     (_count),                                                 \
                     NULL,                                                     \
                     (_out),                                                   \
                     (_cap),                                                   \
                     (_out_size))

// D_ARCHIVE_CREATE_LIST
//   macro: create from a named entry array, deriving the count from the array's
// own declaration.  The preferred spelling: the count cannot drift out of step
// with the list, which is the mistake D_ARCHIVE_ENTRIES cannot prevent.
#define D_ARCHIVE_CREATE_LIST(_fmt, _list, _out, _cap, _out_size)              \
    d_archive_create(D_FORMAT(_fmt),                                           \
                     (_list),                                                  \
                     D_ARRAY_STATIC_SIZE(_list),                               \
                     NULL,                                                     \
                     (_out),                                                   \
                     (_cap),                                                   \
                     (_out_size))

// D_ARCHIVE_CREATE_TO_ARRAY
//   macro: create from a named entry array into a named output array, both
// capacities taken from their declarations.  The whole call in one line, with
// nothing for a call site to get out of step.
#define D_ARCHIVE_CREATE_TO_ARRAY(_fmt, _list, _arr, _out_size)                \
    d_archive_create(D_FORMAT(_fmt),                                           \
                     (_list),                                                  \
                     D_ARRAY_STATIC_SIZE(_list),                               \
                     NULL,                                                     \
                     (_arr),                                                   \
                     D_ARRAY_STATIC_SIZE(_arr),                                \
                     (_out_size))


//==============================================================================
// 6.  EXTRACTION PATTERN
//==============================================================================
//   Extraction is the three-step shape described in archive_common.h section
// 9: measure both regions, supply both, extract. A caller writing it by hand
// gets it wrong in one specific way - sizing the entry array from the arena
// size or the reverse - so the two regions are named separately here and never
// mixed.
//
//   These macros do not allocate.  D_ARCHIVE_EXTRACT_INTO takes both regions
// from the caller; D_ARCHIVE_EXTRACT_TO_ARRAYS takes them as named arrays and
// derives both capacities.  A caller with a heap grows its own regions between
// the measure and the extract.


// D_ARCHIVE_CREATE_TAR_GZ
//   macro: build a tarball into _out, staging the intermediate tar in _stage.
// Both are named arrays and both capacities come from their own declarations.
//
//   The staging buffer is explicit because a tarball is two transforms and the
// first one's output has to live somewhere.  Making the caller name that place
// is what lets the C face support tar_gz at all - the alternative was to have
// only the C++ face support it, which the parity oracle reports as a
// divergence between the two faces, because it is one.  A _stage shorter than
// D_ARCHIVE_MEASURE_TAR_GZ reports is D_PACK_STATUS_INVALID_ARGUMENT; a short
// _out is D_PACK_STATUS_BUFFER_TOO_SMALL with the requirement in *_out_size.
#define D_ARCHIVE_CREATE_TAR_GZ(_list, _stage, _out, _out_size)                \
    d_archive_create_staged(D_FORMAT_ID_TAR_GZ,                                \
                            (_list),                                           \
                            D_ARRAY_STATIC_SIZE(_list),                        \
                            NULL,                                              \
                            (_stage),                                          \
                            D_ARRAY_STATIC_SIZE(_stage),                       \
                            (_out),                                            \
                            D_ARRAY_STATIC_SIZE(_out),                         \
                            (_out_size))

// D_ARCHIVE_MEASURE_TAR_GZ
//   macro: how many bytes the intermediate tar will need, so a caller can size
// the staging buffer before committing to one.  Exact, and runs no codec.
#define D_ARCHIVE_MEASURE_TAR_GZ(_list, _out_size)                             \
    d_archive_stage_size(D_FORMAT_ID_TAR_GZ,                                   \
                         (_list),                                              \
                         D_ARRAY_STATIC_SIZE(_list),                           \
                         NULL,                                                 \
                         (_out_size))

// D_ARCHIVE_MEASURE_EXTRACT
//   macro: fill _layout with the entry count and arena size _in would require.
#define D_ARCHIVE_MEASURE_EXTRACT(_fmt, _in, _in_size, _layout)                \
    d_archive_measure(D_FORMAT(_fmt),                                          \
                      (_in),                                                   \
                      (_in_size),                                              \
                      NULL,                                                    \
                      (_layout))

// D_ARCHIVE_EXTRACT_INTO
//   macro: extract into caller-owned regions with default options.
#define D_ARCHIVE_EXTRACT_INTO(_fmt, _in, _in_size,                            \
                               _entries, _ecap, _arena, _acap, _used)          \
    d_archive_extract(D_FORMAT(_fmt),                                          \
                      (_in),                                                   \
                      (_in_size),                                              \
                      NULL,                                                    \
                      (_entries),                                              \
                      (_ecap),                                                 \
                      (_arena),                                                \
                      (_acap),                                                 \
                      (_used))

// D_ARCHIVE_EXTRACT_TO_ARRAYS
//   macro: extract into a named entry array and a named byte arena, both
// capacities taken from their declarations.  Yields
// D_PACK_STATUS_BUFFER_TOO_SMALL with *_used carrying both requirements when
// either region is short, so one retry suffices.
#define D_ARCHIVE_EXTRACT_TO_ARRAYS(_fmt, _in, _in_size,                       \
                                    _entry_arr, _arena_arr, _used)             \
    d_archive_extract(D_FORMAT(_fmt),                                          \
                      (_in),                                                   \
                      (_in_size),                                              \
                      NULL,                                                    \
                      (_entry_arr),                                            \
                      D_ARRAY_STATIC_SIZE(_entry_arr),                         \
                      (_arena_arr),                                            \
                      D_ARRAY_STATIC_SIZE(_arena_arr),                         \
                      (_used))

// D_ARCHIVE_READ_ONE
//   macro: pull a single member out by name without materialising the rest.
// The common case - reading one file from a container - and the one that
// needs no arena at all.
#define D_ARCHIVE_READ_ONE(_fmt, _in, _in_size, _name, _out, _cap, _out_size)  \
    d_archive_extract_entry(D_FORMAT(_fmt),                                    \
                            (_in),                                             \
                            (_in_size),                                        \
                            D_TEXT(_name),                                     \
                            NULL,                                              \
                            (_out),                                            \
                            (_cap),                                            \
                            (_out_size))


//==============================================================================
// 7.  ITERATION
//==============================================================================
//   The loops a capability banner, a listing, and a differential sweep all
// write.  D_FOR_EACH_FORMAT visits every format the framework names;
// D_FOR_EACH_WRITABLE_FORMAT visits only those this build can create.
//
//   The distinction is load-bearing here in a way it is not for codecs: RAR is
// readable by four backends and writable by none of them, so a sweep that
// iterated "supported" formats and tried to create each would report a formal
// failure for RAR on every correctly configured build.

// D_FOR_EACH_FORMAT
//   macro: iterate _var over every format the framework names.
#define D_FOR_EACH_FORMAT(_var)                                                \
    for (enum dj_format_id _var = D_FORMAT_ID_ZIP;                             \
         (int)_var < D_FORMAT_ID_COUNT;                                        \
         _var = (enum dj_format_id)((int)_var + 1))

// D_FOR_EACH_WRITABLE_FORMAT
//   macro: iterate _var over only the formats this build can create.
#define D_FOR_EACH_WRITABLE_FORMAT(_var)                                       \
    D_FOR_EACH_FORMAT(_var)                                                    \
        if (!d_format_is_writable(_var)) { continue; } else

// D_FOR_EACH_READABLE_FORMAT
//   macro: iterate _var over only the formats this build can read.
#define D_FOR_EACH_READABLE_FORMAT(_var)                                       \
    D_FOR_EACH_FORMAT(_var)                                                    \
        if (!d_format_is_readable(_var)) { continue; } else

// D_FOR_EACH_ENTRY
//   macro: iterate _var over an extracted entry list, given the layout the
// extract call filled in.  Reads the count from the layout rather than from a
// separate variable, which is where a hand-written loop drifts.
#define D_FOR_EACH_ENTRY(_var, _entries, _layout)                              \
    for (const struct dj_archive_entry* _var = (_entries);                     \
         _var < ((_entries) + (_layout)->entry_count);                         \
         ++_var)


#endif  // DJINTERP_C_UTIL_ARCHIVE_H
