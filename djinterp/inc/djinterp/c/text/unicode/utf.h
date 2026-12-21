/*******************************************************************************
* djinterp [text]                                                          utf.h
*
* UTF-8 and UTF-16: decoding, encoding, checking, counting and transcoding.
*   One codec for the framework, where some forty functions across its modules
* each decoded, checked or encoded UTF-8 or UTF-16 by hand. Decoding is
* strict by default: well-formed means Table 3-7 of the Unicode Standard, with
* no overlong form, no surrogate, nothing above U+10FFFF, and every
* continuation byte present - the test C++23 names for a source file, which
* parse's reader applied first.
*   Two flags widen it where a format asks. D_UTF_ALLOW_SURROGATES accepts a
* lone surrogate as a code point of its own, as WTF-8 does for a Windows path
* holding unpaired UTF-16, and as JSON's escapes may. D_UTF_REPLACE turns every
* ill-formed sequence into U+FFFD instead of a failure, one replacement for
* each maximal subpart, as the Unicode Standard recommends (section 3.9) and
* the WHATWG's encoders do, so that output never stops at bad input.
*   Transcoding writes UTF-8 through a struct dj_pack_sink, so a caller
* counts, fills its own buffer or streams with the same call; UTF-16 and
* wchar_t text is written to the caller's array, measured first when it
* passes none.
*
* HOW TO USE
* ----------
*   Walk text a code point at a time:
*         uint32_t     code_point = 0;
*         const size_t used       = d_utf8_decode(text, length, &code_point);
*         if (used == 0) { ... not well-formed here ... }
* Check a whole span with d_utf8_is_valid, count its code points with
* d_utf8_count, or write one with d_utf8_encode. A file's byte-order mark is
* found with d_utf_bom_detect, and UTF-16 bytes after it read with
* d_utf8_from_utf16_bytes.
*
* OPTIONS
* -------
*   The flags each call takes: D_UTF_ALLOW_SURROGATES and D_UTF_REPLACE, above;
* 0 is strict.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/unicode/utf.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS AND TYPES
    -------------------
    1.  Code points
    2.  Flags
    3.  Results
         1.  dj_utf_status
         2.  dj_utf_bom
2.  CODE POINTS
    -----------
3.  UTF-8
    -----
    1.  Decoding
    2.  Encoding
    3.  Whole spans
4.  UTF-16
    ------
    1.  Decoding and encoding
    2.  Transcoding
5.  BYTE-ORDER MARKS
    ----------------
*/

#ifndef DJINTERP_C_TEXT_UNICODE_UTF_H
#define DJINTERP_C_TEXT_UNICODE_UTF_H 1

// std
#include <stddef.h>  // size_t, wchar_t
// djinterp
#include "../../djinterp.h"           // framework root
#include "../../util/sink_common.h"  // dj_pack_sink
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint16_t, uint32_t


//==============================================================================
// 1.  CONSTANTS AND TYPES
//==============================================================================

// 1.1    Code points
//------------------------------------------------------------------------------
// D_UTF_REPLACEMENT_CHARACTER
//   constant: U+FFFD, which stands for what could not be decoded.
#define D_UTF_REPLACEMENT_CHARACTER  0xFFFDu

// D_UTF_MAX_CODE_POINT
//   constant: U+10FFFF, the last code point.
#define D_UTF_MAX_CODE_POINT         0x10FFFFu

// D_UTF8_MAX_BYTES
//   constant: the most bytes one code point takes in UTF-8.
#define D_UTF8_MAX_BYTES             4u

// D_UTF_NPOS
//   constant: the count a measure gives for text that is not well-formed.
#define D_UTF_NPOS                   ((size_t)-1)

// 1.2    Flags
//------------------------------------------------------------------------------
// D_UTF_ALLOW_SURROGATES
//   flag: a lone surrogate, U+D800 to U+DFFF, is a code point of its own: in
// UTF-8 the three bytes ED A0 80 to ED BF BF, as WTF-8 writes it; in UTF-16 a
// unit with no partner.
#define D_UTF_ALLOW_SURROGATES       0x1u

// D_UTF_REPLACE
//   flag: what is not well-formed becomes U+FFFD, one for each maximal
// subpart, instead of a failure.
#define D_UTF_REPLACE                0x2u

D_EXTERN_C_BEGIN

// 1.3    Results
//------------------------------------------------------------------------------
// 1.3.1
// dj_utf_status
//   enum: what a transcoding call did.
enum dj_utf_status
{
    // every unit was transcoded
    D_UTF_OK          = 0,
    // text that is not well-formed, where D_UTF_REPLACE was not given
    D_UTF_ILL_FORMED  = 1,
    // the sink took fewer bytes than it was given
    D_UTF_SINK_FAILED = 2
};

// 1.3.2
// dj_utf_bom
//   enum: the byte-order mark a text begins with.
enum dj_utf_bom
{
    // none
    D_UTF_BOM_NONE     = 0,
    // EF BB BF
    D_UTF_BOM_UTF8     = 1,
    // FF FE
    D_UTF_BOM_UTF16_LE = 2,
    // FE FF
    D_UTF_BOM_UTF16_BE = 3
};


//==============================================================================
// 2.  CODE POINTS
//==============================================================================

/**
 * @brief Whether a value is a surrogate, U+D800 to U+DFFF.
 *
 * @param[in] _code_point  the value.
 * @return true when it is one.
 */
bool
d_utf_is_surrogate(
    uint32_t _code_point
);

/**
 * @brief Whether a value is a Unicode scalar value: a code point that is no
 *        surrogate.
 *
 * @param[in] _code_point  the value.
 * @return true for U+0000 to U+D7FF and U+E000 to U+10FFFF.
 */
bool
d_utf_is_scalar(
    uint32_t _code_point
);


//==============================================================================
// 3.  UTF-8
//==============================================================================

// 3.1    Decoding
//------------------------------------------------------------------------------
/**
 * @brief Decodes one UTF-8 sequence, refusing every ill-formed one.
 *
 * @param[in]  _text            the first byte of the sequence.
 * @param[in]  _length          the bytes available from `_text`.
 * @param[out] _out_code_point  receives the code point; untouched on failure.
 * @return the sequence's length, 1 to 4; 0 when the bytes at `_text` do not
 *         begin a well-formed sequence, there are none, or a pointer is NULL.
 */
size_t
d_utf8_decode(
    const char* _text,
    size_t      _length,
    uint32_t*   _out_code_point
);

/**
 * @brief Decodes one UTF-8 sequence, as the flags allow.
 *
 * @param[in]  _text            the first byte of the sequence.
 * @param[in]  _length          the bytes available from `_text`.
 * @param[in]  _flags           D_UTF_ALLOW_SURROGATES, D_UTF_REPLACE, or 0.
 * @param[out] _out_code_point  receives the code point; U+FFFD for what
 *                              D_UTF_REPLACE replaced.
 * @return the bytes used, 1 to 4. Under D_UTF_REPLACE, never 0 while a byte
 *         is left: what is not well-formed uses its maximal subpart, at least
 *         one byte. Otherwise 0 when the bytes are not well-formed.
 */
size_t
d_utf8_decode_ex(
    const char* _text,
    size_t      _length,
    unsigned    _flags,
    uint32_t*   _out_code_point
);

// 3.2    Encoding
//------------------------------------------------------------------------------
/**
 * @brief How many bytes a code point takes in UTF-8.
 *
 * @param[in] _code_point  the code point.
 * @return 1 to 4; 0 for a surrogate or a value past U+10FFFF.
 */
size_t
d_utf8_encoded_length(
    uint32_t _code_point
);

/**
 * @brief Encodes a scalar value as UTF-8.
 *
 * @param[in]  _code_point  the value.
 * @param[out] _out         receives one to four bytes; not NULL.
 * @return how many it received; 0, and nothing written, for a surrogate or a
 *         value past U+10FFFF.
 */
size_t
d_utf8_encode(
    uint32_t _code_point,
    char     _out[D_UTF8_MAX_BYTES]
);

/**
 * @brief Encodes a code point as UTF-8, as the flags allow.
 *
 * @param[in]  _code_point  the value.
 * @param[in]  _flags       D_UTF_ALLOW_SURROGATES writes a surrogate in three
 *                          bytes; D_UTF_REPLACE writes U+FFFD for what is no
 *                          code point; 0 is d_utf8_encode.
 * @param[out] _out         receives one to four bytes; not NULL.
 * @return how many it received; 0 for what the flags do not allow.
 */
size_t
d_utf8_encode_ex(
    uint32_t _code_point,
    unsigned _flags,
    char     _out[D_UTF8_MAX_BYTES]
);

/**
 * @brief Writes a code point's UTF-8 through a sink.
 *
 * @param[in] _sink        the sink.
 * @param[in] _code_point  the code point.
 * @param[in] _flags       as d_utf8_encode_ex takes them.
 * @return D_UTF_OK; D_UTF_ILL_FORMED for what the flags do not allow, nothing
 *         written; or D_UTF_SINK_FAILED.
 */
int
d_utf8_write(
    struct dj_pack_sink _sink,
    uint32_t            _code_point,
    unsigned            _flags
);

// 3.3    Whole spans
//------------------------------------------------------------------------------
/**
 * @brief Whether a span is well-formed UTF-8 throughout.
 *
 * @param[in] _text    the span; may be NULL when `_length` is 0.
 * @param[in] _length  its length.
 * @return true when it is; an empty span is.
 */
bool
d_utf8_is_valid(
    const char* _text,
    size_t      _length
);

/**
 * @brief The length of a span's longest well-formed prefix.
 *
 * @param[in] _text    the span; may be NULL when `_length` is 0.
 * @param[in] _length  its length.
 * @return the bytes up to the first that does not begin a well-formed
 *         sequence, or that begins one the span cuts short; `_length` when
 *         it is all well-formed.
 */
size_t
d_utf8_valid_length(
    const char* _text,
    size_t      _length
);

/**
 * @brief Counts the code points of a span.
 *
 * @param[in] _text    the span; may be NULL when `_length` is 0.
 * @param[in] _length  its length.
 * @param[in] _flags   D_UTF_ALLOW_SURROGATES, D_UTF_REPLACE, or 0.
 * @return the code points; D_UTF_NPOS when it is not well-formed and
 *         D_UTF_REPLACE was not given.
 */
size_t
d_utf8_count(
    const char* _text,
    size_t      _length,
    unsigned    _flags
);


//==============================================================================
// 4.  UTF-16
//==============================================================================

// 4.1    Decoding and encoding
//------------------------------------------------------------------------------
/**
 * @brief Decodes one code point from UTF-16 units.
 *
 * @param[in]  _units           the units.
 * @param[in]  _count           how many are available.
 * @param[in]  _flags           D_UTF_ALLOW_SURROGATES gives an unpaired
 *                              surrogate as itself, D_UTF_REPLACE as U+FFFD;
 *                              0 refuses it.
 * @param[out] _out_code_point  receives the code point.
 * @return the units used, 1 or 2; 0 for none available, a NULL pointer, or an
 *         unpaired surrogate the flags do not allow.
 */
size_t
d_utf16_decode(
    const uint16_t* _units,
    size_t          _count,
    unsigned        _flags,
    uint32_t*       _out_code_point
);

/**
 * @brief Encodes a scalar value as UTF-16.
 *
 * @param[in]  _code_point  the value.
 * @param[out] _out         receives one unit, or a surrogate pair; not NULL.
 * @return how many units it received; 0 for a surrogate or a value past
 *         U+10FFFF.
 */
size_t
d_utf16_encode(
    uint32_t _code_point,
    uint16_t _out[2]
);

// 4.2    Transcoding
//------------------------------------------------------------------------------
/**
 * @brief Writes UTF-16 units as UTF-8 through a sink.
 *
 * @param[in] _units  the units; may be NULL when `_count` is 0.
 * @param[in] _count  how many.
 * @param[in] _flags  D_UTF_ALLOW_SURROGATES writes an unpaired surrogate as
 *                    WTF-8 does; D_UTF_REPLACE writes U+FFFD for it; 0 fails
 *                    on it.
 * @param[in] _sink   the sink.
 * @return D_UTF_OK; D_UTF_ILL_FORMED, what came before it written; or
 *         D_UTF_SINK_FAILED.
 */
int
d_utf8_from_utf16(
    const uint16_t*     _units,
    size_t              _count,
    unsigned            _flags,
    struct dj_pack_sink _sink
);

/**
 * @brief Writes UTF-16 held as bytes, in either order, as UTF-8 through a
 *        sink.
 *
 * @param[in] _bytes       the bytes, two to a unit; may be NULL when `_size`
 *                         is 0.
 * @param[in] _size        how many.
 * @param[in] _big_endian  whether each unit's high byte comes first.
 * @param[in] _flags       as d_utf8_from_utf16 takes them; a byte left over
 *                         at the end is ill-formed as an unpaired surrogate
 *                         is.
 * @param[in] _sink        the sink.
 * @return as d_utf8_from_utf16.
 */
int
d_utf8_from_utf16_bytes(
    const void*         _bytes,
    size_t              _size,
    bool                _big_endian,
    unsigned            _flags,
    struct dj_pack_sink _sink
);

/**
 * @brief Transcodes UTF-8 to UTF-16 units, or measures how many it takes.
 *
 * @param[in]  _text      the UTF-8; may be NULL when `_length` is 0.
 * @param[in]  _length    its length.
 * @param[in]  _flags     D_UTF_ALLOW_SURROGATES, D_UTF_REPLACE, or 0, as
 *                        d_utf8_decode_ex takes them.
 * @param[out] _out       receives the units, at most `_capacity`; NULL to
 *                        measure.
 * @param[in]  _capacity  the room at `_out`.
 * @return the units the whole text takes, whatever `_capacity` is;
 *         D_UTF_NPOS when it is not well-formed and the flags do not allow
 *         it.
 */
size_t
d_utf8_to_utf16(
    const char* _text,
    size_t      _length,
    unsigned    _flags,
    uint16_t*   _out,
    size_t      _capacity
);

/**
 * @brief Transcodes UTF-8 to wchar_t units, or measures how many it takes:
 *        UTF-16 where wchar_t has 16 bits, one code point a unit where it
 *        has more.
 *
 * @param[in]  _text      the UTF-8; may be NULL when `_length` is 0.
 * @param[in]  _length    its length.
 * @param[in]  _flags     as d_utf8_to_utf16 takes them.
 * @param[out] _out       receives the units, at most `_capacity`; NULL to
 *                        measure.
 * @param[in]  _capacity  the room at `_out`.
 * @return as d_utf8_to_utf16, in wchar_t units.
 */
size_t
d_utf8_to_wide(
    const char* _text,
    size_t      _length,
    unsigned    _flags,
    wchar_t*    _out,
    size_t      _capacity
);


//==============================================================================
// 5.  BYTE-ORDER MARKS
//==============================================================================

/**
 * @brief Finds the byte-order mark a text begins with.
 *
 * @param[in]  _bytes     the text's first bytes; may be NULL when `_size` is
 *                        0.
 * @param[in]  _size      how many.
 * @param[out] _out_kind  receives which mark; D_UTF_BOM_NONE for none. May be
 *                        NULL.
 * @return the mark's length: 3 for UTF-8's, 2 for UTF-16's, 0 for none.
 */
size_t
d_utf_bom_detect(
    const void*      _bytes,
    size_t           _size,
    enum dj_utf_bom* _out_kind
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEXT_UNICODE_UTF_H
