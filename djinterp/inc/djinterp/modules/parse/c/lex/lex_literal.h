/*******************************************************************************
* djinterp [parse.lex]                                             lex_literal.h
*
* Phase 7 for literals: classify a numeric, character or string literal, check
* it against its dialect, and compute its value.
*   The scanner stops at phase 3, where a pp-number is any run of number
* characters and a character literal is anything between quotes.  Whether
* `09` is an octal literal with a bad digit, or `'\q'` an escape nobody
* defined, is only decided for a token that reaches phase 7, since a token in
* a skipped group or a stringized argument never does.  This decides it, on
* request, and reports what it finds into the same sink and domain the
* scanner uses, D_PARSE_DIAG_DOMAIN_LEX.
*   Some facts are not the language's but the target's: how wide `char`,
* `wchar_t` and `long long` are.  A dj_lex_target carries them, beside the
* dialect, so a wide literal is checked as the target will store it - 16-bit
* UTF-16 on Windows, 32-bit UTF-32 elsewhere.  The execution character set is
* taken to be UTF-8, the one both major compilers default to.
*
* HOW TO USE
* ----------
*   Fill a dj_lex_target with d_lex_target_preset, then decode a literal with
* d_lex_literal_decode, or a scanned token's with d_lex_literal_decode_token;
* read its category, encoding, suffixes, flags and value from the
* dj_lex_literal. Problems go to the sink given, in the domain
* D_PARSE_DIAG_DOMAIN_LEX.
*
* OPTIONS
* -------
*   The target: the host's, a Unix one's or a Windows one's
* (D_LEX_TARGET_HOST, _UNIX, _WINDOWS), or one filled by hand.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/lex/lex_literal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.22
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES AND CONSTANTS
    -------------------
    1.  Constants
         1.  Categories
         2.  Encodings
         3.  Suffixes
         4.  Literal flags
         5.  Target presets
    2.  Types
         1.  dj_lex_target
         2.  dj_lex_literal_context
         3.  dj_lex_literal
2.  OPERATIONS
    ----------
    1.  Targets
    2.  Decoding
*/

#ifndef DJINTERP_C_PARSE_LEX_LITERAL_H
#define DJINTERP_C_PARSE_LEX_LITERAL_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../diagnostic.h"  // dj_parse_diag_sink
#include "./lex_dialect.h"  // dj_lex_dialect
#include "./lex_scan.h"     // dj_lexer
#include "./lex_token.h"    // dj_token
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if defined(INT64_MAX)


//==============================================================================
// 1.  TYPES AND CONSTANTS
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// Categories
//   constant: what a literal is.  NONE is the answer for a token that is not
// a literal at all, and for an error token, which the scanner has reported.
// D_LEX_LITERAL_NONE
//   constant: not a literal, or an error token.
#define D_LEX_LITERAL_NONE       0
// D_LEX_LITERAL_INTEGER
//   constant: an integer literal.
#define D_LEX_LITERAL_INTEGER    1
// D_LEX_LITERAL_FLOATING
//   constant: a floating literal.
#define D_LEX_LITERAL_FLOATING   2
// D_LEX_LITERAL_CHARACTER
//   constant: a character literal.
#define D_LEX_LITERAL_CHARACTER  3
// D_LEX_LITERAL_STRING
//   constant: a string literal.
#define D_LEX_LITERAL_STRING     4

// 1.1.2
// Encodings
//   constant: a character or string literal's encoding prefix.
// D_LEX_ENCODING_ORDINARY
//   constant: no prefix.
#define D_LEX_ENCODING_ORDINARY  0
// D_LEX_ENCODING_WIDE
//   constant: the `L` prefix.
#define D_LEX_ENCODING_WIDE      1
// D_LEX_ENCODING_UTF8
//   constant: the `u8` prefix.
#define D_LEX_ENCODING_UTF8      2
// D_LEX_ENCODING_UTF16
//   constant: the `u` prefix.
#define D_LEX_ENCODING_UTF16     3
// D_LEX_ENCODING_UTF32
//   constant: the `U` prefix.
#define D_LEX_ENCODING_UTF32     4

// 1.1.3
// Suffixes
//   constant: the standard suffixes, as bits.  A suffix the standard does not
// define is either a user-defined suffix, where the dialect has them, or an
// error.  EXTENDED carries its width in `float_width`; BFLOAT is `bf16`.
// D_LEX_SUFFIX_NONE
//   constant: no suffix.
#define D_LEX_SUFFIX_NONE         0x0000u
// D_LEX_SUFFIX_UNSIGNED
//   constant: the `u` suffix.
#define D_LEX_SUFFIX_UNSIGNED     0x0001u
// D_LEX_SUFFIX_LONG
//   constant: the `l` suffix.
#define D_LEX_SUFFIX_LONG         0x0002u
// D_LEX_SUFFIX_LONG_LONG
//   constant: the `ll` suffix.
#define D_LEX_SUFFIX_LONG_LONG    0x0004u
// D_LEX_SUFFIX_SIZE
//   constant: the `z` suffix.
#define D_LEX_SUFFIX_SIZE         0x0008u
// D_LEX_SUFFIX_BIT_PRECISE
//   constant: the `wb` suffix.
#define D_LEX_SUFFIX_BIT_PRECISE  0x0010u
// D_LEX_SUFFIX_FLOAT
//   constant: the `f` suffix.
#define D_LEX_SUFFIX_FLOAT        0x0020u
// D_LEX_SUFFIX_LONG_DOUBLE
//   constant: the `l` suffix on a floating literal.
#define D_LEX_SUFFIX_LONG_DOUBLE  0x0040u
// D_LEX_SUFFIX_DECIMAL
//   constant: a decimal floating suffix: `df`, `dd`, `dl`, `d32` and the rest.
#define D_LEX_SUFFIX_DECIMAL      0x0080u
// D_LEX_SUFFIX_EXTENDED
//   constant: an extended floating suffix: `f16`, `f32x` and the rest.
#define D_LEX_SUFFIX_EXTENDED     0x0100u
// D_LEX_SUFFIX_BFLOAT
//   constant: the `bf16` suffix.
#define D_LEX_SUFFIX_BFLOAT       0x0200u
// D_LEX_SUFFIX_USER
//   constant: a user-defined suffix.
#define D_LEX_SUFFIX_USER         0x0400u

// 1.1.4
// Literal flags
//   constant: facts about how a literal was written, for rules that care
// about spelling rather than value - an octal literal, a separator, an escape.
// D_LEX_LITERAL_FLAG_NONE
//   constant: no literal flag.
#define D_LEX_LITERAL_FLAG_NONE       0x0000u
// D_LEX_LITERAL_FLAG_SEPARATOR
//   constant: contains a digit separator.
#define D_LEX_LITERAL_FLAG_SEPARATOR  0x0001u
// D_LEX_LITERAL_FLAG_OVERFLOW
//   constant: integer exceeds 64 bits.
#define D_LEX_LITERAL_FLAG_OVERFLOW   0x0002u
// D_LEX_LITERAL_FLAG_RAW
//   constant: a raw string.
#define D_LEX_LITERAL_FLAG_RAW        0x0004u
// D_LEX_LITERAL_FLAG_OCTAL_ESC
//   constant: an octal escape.
#define D_LEX_LITERAL_FLAG_OCTAL_ESC  0x0008u
// D_LEX_LITERAL_FLAG_HEX_ESC
//   constant: a hexadecimal escape.
#define D_LEX_LITERAL_FLAG_HEX_ESC    0x0010u
// D_LEX_LITERAL_FLAG_UCN
//   constant: a universal character name.
#define D_LEX_LITERAL_FLAG_UCN        0x0020u
// D_LEX_LITERAL_FLAG_MULTICHAR
//   constant: more than one character.
#define D_LEX_LITERAL_FLAG_MULTICHAR  0x0040u
// D_LEX_LITERAL_FLAG_NO_VALUE
//   constant: value not computed.
#define D_LEX_LITERAL_FLAG_NO_VALUE   0x0080u

// 1.1.5
// Target presets
//   constant: the arguments d_lex_target_preset accepts.  HOST is the machine
// the decoder was compiled for, read from <limits.h> and <wchar.h>; UNIX is
// LP64 with a 32-bit `wchar_t`; WINDOWS is LLP64 with a 16-bit one.
// D_LEX_TARGET_HOST
//   constant: the machine the decoder was compiled for.
#define D_LEX_TARGET_HOST     0
// D_LEX_TARGET_UNIX
//   constant: LP64, with a 32-bit `wchar_t`.
#define D_LEX_TARGET_UNIX     1
// D_LEX_TARGET_WINDOWS
//   constant: LLP64, with a 16-bit `wchar_t`.
#define D_LEX_TARGET_WINDOWS  2

// 1.2    Types
//------------------------------------------------------------------------------
// 1.2.1
// dj_lex_target
//   struct: what the target stores a literal in.  Widths are in bits: a code
//   unit of an ordinary or `u8` literal is `char_bits` wide, of an `L`
//   literal `wchar_bits` wide - 16 means UTF-16, with surrogate pairs, and
//   32 means UTF-32 - and "too large for any signed type" is measured
//   against `long_long_bits`.
struct dj_lex_target
{
    unsigned  char_bits;       // 8 on every hosted target
    unsigned  wchar_bits;      // 16 or 32
    unsigned  long_long_bits;  // 64 on every current target
};

// 1.2.2
// dj_lex_literal_context
//   struct: what a decode reads by and reports to.  `dialect` is required;
//   `target` NULL means the host's; `sink` NULL means diagnostics are only
//   counted, in dj_lex_literal's `errors`.
struct dj_lex_literal_context
{
    const struct dj_lex_dialect* dialect;
    const struct dj_lex_target*  target;
    struct dj_parse_diag_sink*   sink;
};

// 1.2.3
// dj_lex_literal
//   struct: a decoded literal.  `integer` holds an integer literal's value,
//   or a character literal's: the code unit or code point of a single
//   character, or for an ordinary multicharacter literal the value gcc and
//   clang compute, each code unit shifted in from the right.  An ordinary
//   character's value is the unsigned code unit; the int it converts to
//   depends on the target's `char` signedness.  `floating` is the nearest
//   double to a floating literal, whatever its suffix.  `characters` counts
//   the c-chars or s-chars of a character or string literal, an escape being
//   one.  Offsets are into the spelling that was decoded.
struct dj_lex_literal
{
    int      category;        // a D_LEX_LITERAL_* category
    int      encoding;        // a D_LEX_ENCODING_*, for the quoted kinds
    unsigned base;            // 2, 8, 10 or 16, for the numeric kinds
    unsigned suffix;          // D_LEX_SUFFIX_* bits
    unsigned float_width;     // 16, 32, 64 or 128 with an extended suffix
    uint32_t flags;           // D_LEX_LITERAL_FLAG_* bits
    uint32_t suffix_offset;   // where the suffix begins in the spelling
    uint32_t suffix_length;   // zero when there is none
    uint64_t integer;
    double   floating;
    uint32_t characters;
    uint32_t errors;          // error-severity diagnostics raised
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 2.1    Targets
//------------------------------------------------------------------------------
/**
 * @brief One of the D_LEX_TARGET_* presets.
 *
 * @param[in] _which  the D_LEX_TARGET_* value.
 * @return the preset, statically allocated; NULL for an unknown one.
 */
const struct dj_lex_target*
d_lex_target_preset(
    int _which
);

// 2.2    Decoding
//------------------------------------------------------------------------------
/**
 * @brief Classifies a literal's spelling, checks it, and computes its value.
 *
 * @note The spelling is the phase-3 one: splices and trigraphs resolved, as
 *       d_token_spell writes it.  When the token carries neither rewriting
 *       flag its byte range is its spelling, and every diagnostic is placed
 *       on the offending characters; otherwise diagnostics cover the token.
 *
 * @param[in]  _context   the dialect, target and sink; see
 *                        dj_lex_literal_context.
 * @param[in]  _token     the token, for its kind, flags and span.
 * @param[in]  _spelling  the token's phase-3 spelling.
 * @param[in]  _length    the spelling's length in bytes.
 * @param[out] _out       receives the decoded literal.
 * @return `true` if the literal is well-formed, `false` if an error-severity
 *         diagnostic was raised, the token is not a literal, or the context
 *         names no dialect.
 */
bool
d_lex_literal_decode(
    const struct dj_lex_literal_context* _context,
    const struct dj_token*               _token,
    const char*                          _spelling,
    size_t                               _length,
    struct dj_lex_literal*               _out
);

/**
 * @brief Decodes a literal token as a scanner produced it, in that scanner's
 *        dialect.
 *
 * @note Obtains the spelling itself: the source bytes when the token was not
 *       rewritten, otherwise a heap copy from d_token_spell, released before
 *       returning.
 *
 * @param[in]     _lexer   the scanner the token came from.
 * @param[in]     _target  the target; `NULL` for the host's.
 * @param[in]     _token   the token.
 * @param[in,out] _sink    receives the diagnostics; may be `NULL`.
 * @param[out]    _out     receives the decoded literal.
 * @return as d_lex_literal_decode, and `false` if the spelling could not be
 *         allocated.
 */
bool
d_lex_literal_decode_token(
    const struct dj_lexer*      _lexer,
    const struct dj_lex_target* _target,
    const struct dj_token*      _token,
    struct dj_parse_diag_sink*  _sink,
    struct dj_lex_literal*      _out
);

#endif  // defined(INT64_MAX)

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_LEX_LITERAL_H
