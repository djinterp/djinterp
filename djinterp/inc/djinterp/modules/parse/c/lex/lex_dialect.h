/*******************************************************************************
* djinterp [parse.lex]                                             lex_dialect.h
*
* The description of a language that the scanner is driven by.
*   A dialect is data.  It names the standard level to scan at, a feature
* mask, and three tables - keywords, operators, literal prefixes - and the
* scanner in lex_scan.h consults nothing else about the language.  This is
* what keeps C and C++ from duplicating a scanner: there is one engine and two
* descriptors, and the descriptors are built from the list files in this
* directory rather than written out.
*   Every table row carries the standard that introduced it, compared
* against the dialect's own level, so one table serves every level of a
* language.  Scanning C99 and C23 is the same table with a different integer,
* not two tables.
*   One construct resists description by table: the raw string literal,
* whose closing sequence depends on text read at its opening.  It is reached
* through a feature bit rather than a table row and is the only place in the
* engine where a branch is taken on a language-shaped fact.  A second branch
* would be the point at which to introduce a hook instead.
*
* HOW TO USE
* ----------
*   Take a descriptor from a language's header (lex_c.h, lex_cpp.h) and give
* it to d_lex_create. Ask one with d_lex_dialect_has, d_lex_dialect_keyword,
* d_lex_dialect_operator and d_lex_dialect_prefix; check one assembled by
* hand with d_lex_dialect_validate before scanning with it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A descriptor is data,
* and its D_LEX_FEATURE_ bits are facts about the language rather than choices;
* a caller's choices are lex_scan.h's D_LEX_OPT_ flags.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/lex/lex_dialect.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES AND CONSTANTS
    -------------------
    1.  Constants
         1.  Feature flags
         2.  Table row flags
         3.  D_LEX_RAW_DELIMITER_MAX
    2.  Types
         1.  dj_lex_keyword
         2.  dj_lex_operator
         3.  dj_lex_prefix
         4.  dj_lex_dialect
2.  OPERATIONS
    ----------
    1.  Validation
    2.  Lookup
*/

#ifndef DJINTERP_C_PARSE_LEX_DIALECT_H
#define DJINTERP_C_PARSE_LEX_DIALECT_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t

// djinterp
#include "./lex_token.h"    // dj_token_kind, standard levels
#include "./lex_unicode.h"  // D_LEX_IDSET_*


//==============================================================================
// 1.  TYPES AND CONSTANTS
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// Feature flags
//   constant: lexical behaviour a dialect either has or does not.  These are
// facts about the language, fixed when the descriptor is built; behaviour the
// caller chooses instead - whether to emit comments, whether to resolve
// keywords - belongs to the option mask in lex_scan.h and is not here.
// D_LEX_FEATURE_NONE
//   constant: no feature.
#define D_LEX_FEATURE_NONE             0x000000u
// D_LEX_FEATURE_LINE_COMMENT
//   constant: line comments: `//` ends at the newline.
#define D_LEX_FEATURE_LINE_COMMENT     0x000001u
// D_LEX_FEATURE_TRIGRAPH
//   constant: trigraphs, `??=` and the rest.
#define D_LEX_FEATURE_TRIGRAPH         0x000002u
// D_LEX_FEATURE_DIGRAPH
//   constant: digraphs: `<%` `%>` `<:` `:>` `%:`.
#define D_LEX_FEATURE_DIGRAPH          0x000004u
// D_LEX_FEATURE_ALT_TOKEN
//   constant: alternative tokens: `and`, `bitor`, `not_eq`.
#define D_LEX_FEATURE_ALT_TOKEN        0x000008u
// D_LEX_FEATURE_RAW_STRING
//   constant: raw strings, `R"delim( ... )delim"`.
#define D_LEX_FEATURE_RAW_STRING       0x000010u
// D_LEX_FEATURE_DIGIT_SEPARATOR
//   constant: digit separators, `1'000` in a pp-number.
#define D_LEX_FEATURE_DIGIT_SEPARATOR  0x000020u
// D_LEX_FEATURE_USER_SUFFIX
//   constant: user-defined suffixes, `1_km`, `"s"sv`.
#define D_LEX_FEATURE_USER_SUFFIX      0x000040u
// D_LEX_FEATURE_UCN
//   constant: universal character names, `\u` and `\U`, in a name.
#define D_LEX_FEATURE_UCN              0x000080u
// D_LEX_FEATURE_UTF8_IDENTIFIER
//   constant: non-ASCII UTF-8 in a name.
#define D_LEX_FEATURE_UTF8_IDENTIFIER  0x000100u
// D_LEX_FEATURE_BINARY_LITERAL
//   constant: binary literals, `0b1010`.
#define D_LEX_FEATURE_BINARY_LITERAL   0x000200u
// D_LEX_FEATURE_DOLLAR
//   constant: `$` is an identifier byte.
#define D_LEX_FEATURE_DOLLAR           0x000400u
// D_LEX_FEATURE_HEADER_NAME
//   constant: header names, `<...>` after an inclusion.
#define D_LEX_FEATURE_HEADER_NAME      0x000800u
// D_LEX_FEATURE_HEX_FLOAT
//   constant: hexadecimal floating literals, `0x1.8p3`.
#define D_LEX_FEATURE_HEX_FLOAT        0x001000u
// D_LEX_FEATURE_LONG_LONG
//   constant: `ll` and `ull` suffixes.
#define D_LEX_FEATURE_LONG_LONG        0x002000u
// D_LEX_FEATURE_DELIMITED_ESCAPE
//   constant: delimited escapes: `\u{}` `\x{}` `\o{}`.
#define D_LEX_FEATURE_DELIMITED_ESCAPE 0x004000u
// D_LEX_FEATURE_NAMED_ESCAPE
//   constant: named escapes, `\N{LATIN SMALL LETTER A}`.
#define D_LEX_FEATURE_NAMED_ESCAPE     0x008000u
// D_LEX_FEATURE_SIZE_SUFFIX
//   constant: `z` and `uz` suffixes.
#define D_LEX_FEATURE_SIZE_SUFFIX      0x010000u
// D_LEX_FEATURE_BIT_PRECISE
//   constant: `wb` and `uwb` suffixes.
#define D_LEX_FEATURE_BIT_PRECISE      0x020000u
// D_LEX_FEATURE_DECIMAL_FLOAT
//   constant: `df`, `dd`, `dl` suffixes.
#define D_LEX_FEATURE_DECIMAL_FLOAT    0x040000u
// D_LEX_FEATURE_EXTENDED_FLOAT
//   constant: extended floating suffixes: `f16`, `f32`, `bf16` and the rest.
#define D_LEX_FEATURE_EXTENDED_FLOAT   0x080000u
// D_LEX_FEATURE_UCN_ANY_LITERAL
//   constant: a universal character name in any literal: `"\u0041"`.
#define D_LEX_FEATURE_UCN_ANY_LITERAL  0x100000u
// D_LEX_FEATURE_IDENTIFIER_NFC
//   constant: a name must be in NFC.
#define D_LEX_FEATURE_IDENTIFIER_NFC   0x200000u
// D_LEX_FEATURE_LESS_SCOPE
//   constant: `<::` is `<` `::`, as C++11 reads it.
#define D_LEX_FEATURE_LESS_SCOPE       0x400000u

// 1.1.2
// Table row flags
//   constant: what is unusual about one row.  DIGRAPH and ALT_TOKEN mark an
// operator row that is a second spelling of a kind some other row already
// carries, so a consumer that wants each kind once filters on them.  RAW marks
// a prefix row that opens a raw string.
// D_LEX_ROW_NONE
//   constant: no row flag.
#define D_LEX_ROW_NONE        0x0000u
// D_LEX_ROW_DIGRAPH
//   constant: `<%` for `{`, and the rest.
#define D_LEX_ROW_DIGRAPH     0x0001u
// D_LEX_ROW_ALT_TOKEN
//   constant: `and` for `&&`, and the rest.
#define D_LEX_ROW_ALT_TOKEN   0x0002u
// D_LEX_ROW_RAW
//   constant: the prefix opens a raw string.
#define D_LEX_ROW_RAW         0x0004u
// D_LEX_ROW_CHARACTER
//   constant: the prefix is valid on a character.
#define D_LEX_ROW_CHARACTER   0x0008u
// D_LEX_ROW_STRING
//   constant: the prefix is valid on a string.
#define D_LEX_ROW_STRING      0x0010u

// 1.1.3
// D_LEX_RAW_DELIMITER_MAX
//   constant: the longest raw string delimiter the standard permits between
// `R"` and the opening parenthesis.  The scanner must know the bound in order
// to recognize a closing sequence without unbounded lookahead.
#define D_LEX_RAW_DELIMITER_MAX 16

// 1.2    Types
//------------------------------------------------------------------------------
// 1.2.1
// dj_lex_keyword
//   struct: one row of a keyword table.  `since` is the standard level that
//   introduced the spelling; a row whose level exceeds the dialect's is not
//   matched, and the spelling lexes as an ordinary identifier, which is the
//   correct behaviour rather than an approximation of it.
struct dj_lex_keyword
{
    const char* text;
    int         kind;
    unsigned    since;
};

// 1.2.2
// dj_lex_operator
//   struct: one row of an operator table.  The matcher makes one pass and
//   keeps the longest row that matches, so the table needs no ordering and a
//   row may be appended anywhere.  Requiring descending length would be
//   faster by a little and would fail silently when the order slipped, which
//   is the wrong trade for a table that is generated rather than written.
struct dj_lex_operator
{
    const char* text;
    int         kind;
    unsigned    since;
    unsigned    flags;
};

// 1.2.3
// dj_lex_prefix
//   struct: one row of a literal-prefix table - the empty prefix, `L`, `u`,
//   `U`, `u8`, and in C++ the `R` forms.  A prefix is not a token; it is part
//   of the literal it introduces, and the row exists so that the scanner knows
//   which identifiers may abut a quote without becoming one.
struct dj_lex_prefix
{
    const char* text;
    unsigned    since;
    unsigned    flags;
};

// 1.2.4
// dj_lex_dialect
//   struct: a complete language description.  A descriptor is constant data
//   with static storage duration, shared by every scanner using that language,
//   so it carries no state and needs no lifetime management.
//     `language` and `name` are kept apart because a consumer selecting by
//   language - a style sheet scoped to C - must not have to parse a
//   standard's name to find it.
struct dj_lex_dialect
{
    const char*                   language;        // "c", "c++"
    const char*                   name;            // "c23", "c++17"
    unsigned                      level;           // a D_LEX_C* or D_LEX_CPP*
    unsigned                      features;        // D_LEX_FEATURE_* bits
    unsigned                      identifiers;     // a D_LEX_IDSET_* value

    const struct dj_lex_keyword*  keywords;
    size_t                        keyword_count;
    const struct dj_lex_operator* operators;
    size_t                        operator_count;
    const struct dj_lex_prefix*   prefixes;
    size_t                        prefix_count;
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 2.1    Validation
//------------------------------------------------------------------------------
// d_lex_dialect_validate checks the invariants the scanner relies on and
// cannot check at every step: every table is present and non-empty, no
// operator row is empty or longer than the matcher's window, and every kind
// names a row in lex_token.h.  A descriptor built by the generators in lang/
// always passes; the call exists for one assembled by hand.
/**
 * @brief Checks the invariants a scanner relies on and cannot check itself.
 *
 * @param[in]  _dialect     the descriptor to check.
 * @param[out] _out_reason  receives the first failure; may be `NULL`.
 * @return `true` if the descriptor is usable, `false` otherwise.
 */
bool
d_lex_dialect_validate(
    const struct dj_lex_dialect* _dialect,
    const char**                 _out_reason
);

// 2.2    Lookup
//------------------------------------------------------------------------------
/**
 * @brief The keyword kind of a spelling at the dialect's level.
 *
 * @param[in] _dialect  the dialect.
 * @param[in] _text     the spelling, not terminated.
 * @param[in] _length   its length.
 * @return the keyword's kind, or D_TOKEN_IDENTIFIER where the spelling is no
 *         keyword at that level.
 */
int
d_lex_dialect_keyword(
    const struct dj_lex_dialect* _dialect,
    const char*                  _text,
    size_t                       _length
);

/**
 * @brief The operator row matching a run of characters exactly.
 *
 * @param[in] _dialect  the dialect.
 * @param[in] _text     the run, not terminated.
 * @param[in] _length   its length.
 * @return the row, or NULL where no operator is spelled so; the caller munches
 *         maximally by offering the longest run first.
 */
const struct dj_lex_operator*
d_lex_dialect_operator(
    const struct dj_lex_dialect* _dialect,
    const char*                  _text,
    size_t                       _length
);

/**
 * @brief The literal-prefix row of a spelling at the dialect's level.
 *
 * @param[in] _dialect  the dialect.
 * @param[in] _text     the spelling, not terminated.
 * @param[in] _length   its length.
 * @return the latest row at or below the level, or NULL where the spelling
 *         prefixes nothing there.
 */
const struct dj_lex_prefix*
d_lex_dialect_prefix(
    const struct dj_lex_dialect* _dialect,
    const char*                  _text,
    size_t                       _length
);

/**
 * @brief Whether a dialect carries a feature.
 *
 * @param[in] _dialect  the dialect; NULL carries none.
 * @param[in] _feature  one or more D_LEX_FEATURE_* bits.
 * @return `true` if the dialect has any of the bits, `false` otherwise.
 */
bool
d_lex_dialect_has(
    const struct dj_lex_dialect* _dialect,
    unsigned                     _feature
);

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_LEX_DIALECT_H
