/*******************************************************************************
* djinterp [parse.syntax]                                 syntax_tests_literal.c
*
* Parse's syntax suite, block "literal": the literal decoder, as GCC 13 reads
* each literal - numbers' forms, bases, separators and suffixes, user-defined
* suffixes, escapes, character literals' widths, the values decoded, where a
* diagnostic falls, and the target's widths.
*   Each literal is lexed as C or C++ at a level and its first token decoded;
* a verdict is either no diagnostic at all, or a first diagnostic of a code,
* an error making the decoding fail and a warning leaving it whole.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/syntax/syntax_tests_literal.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./syntax_tests.h"  // corresponding header


// dj_internal_verdict
//   struct: one literal and what decoding it comes to: its text, whether it
// is read as C++, its level, the code of the diagnostic it gives - 0 for
// none - and what the row shows.
struct dj_internal_verdict
{
    const char* text;
    bool        cpp;
    unsigned    level;
    int         code;
    const char* what;
};

// dj_internal_decoded
//   struct: what decoding a text's first token came to: the literal, whether
// it decoded, how many tokens the text made (at most 2), how many
// diagnostics the decoding gave, and the first one's code, severity and
// place.
struct dj_internal_decoded
{
    struct dj_lex_literal literal;
    bool                  ok;
    unsigned              tokens;
    uint32_t              count;
    int                   code;
    int                   severity;
    uint32_t              offset;
    uint32_t              length;
    uint32_t              column;
};

/**
 * @brief Lexes a text, then decodes its first token as a literal into a sink
 *        of its own.
 *
 * @param[in]  _text    the text, terminated.
 * @param[in]  _cpp     whether it is read as C++.
 * @param[in]  _level   a `D_LEX_C*` or `D_LEX_CPP*` level.
 * @param[in]  _target  the target it is decoded for; NULL for the host's.
 * @param[out] _out     receives what the decoding came to.
 */
static void
d_internal_decode(
    const char*                 _text,
    bool                        _cpp,
    unsigned                    _level,
    const struct dj_lex_target* _target,
    struct dj_internal_decoded* _out
)
{
    struct dj_source source = {0};

    memset(_out,
           0,
           sizeof(*_out));
    d_source_init(&source,
                  _text,
                  strlen(_text),
                  "t");

    struct dj_lexer* const lexer = (_cpp)
                                   ? d_lex_cpp_create(&source,
                                                      _level,
                                                      0u)
                                   : d_lex_c_create(&source,
                                                    _level,
                                                    0u);

    // no scanner: nothing decoded
    if (lexer == NULL)
    {
        return;
    }

    struct dj_token token = {0};
    struct dj_token more  = {0};

    // the first token, and a second after it
    if (d_lex_next(lexer,
                   &token))
    {
        _out->tokens = (d_lex_next(lexer,
                                   &more))
                       ? 2u
                       : 1u;
    }

    struct dj_parse_diagnostic items[8];
    struct dj_parse_diag_sink  sink;

    d_parse_diag_sink_init(&sink,
                           items,
                           8u,
                           NULL,
                           0u);
    d_lex_set_diagnostics(lexer,
                          &sink);
    _out->ok    = d_lex_literal_decode_token(lexer,
                                             _target,
                                             &token,
                                             &sink,
                                             &_out->literal);
    _out->count = sink.count;

    // the first diagnostic, where there is one
    if (sink.count > 0u)
    {
        _out->code     = (int)items[0].code;
        _out->severity = (int)items[0].severity;
        _out->offset   = items[0].span.offset;
        _out->length   = items[0].span.length;
        _out->column   = items[0].span.column;
    }

    d_lex_destroy(lexer);

    return;
}

/**
 * @brief Holds each row of a table of verdicts, naming in a note each row that
 *        does not hold.
 *
 * @param[in] _rows    the rows.
 * @param[in] _count   how many.
 * @param[in] _target  the target they are decoded for; NULL for the host's.
 * @return whether every row held.
 */
static bool
d_internal_verdicts(
    const struct dj_internal_verdict* _rows,
    size_t                            _count,
    const struct dj_lex_target*       _target
)
{
    bool ok = true;

    // each row, decoded and held to its verdict
    for (size_t at = 0u; at < _count; ++at)
    {
        const struct dj_internal_verdict* const row = &_rows[at];
        struct dj_internal_decoded              decoded;

        d_internal_decode(row->text,
                          row->cpp,
                          row->level,
                          _target,
                          &decoded);

        const bool held =
            (row->code == 0)
            ? ( (decoded.ok)            &&
                (decoded.tokens == 1u)  &&
                (decoded.count == 0u) )
            : ( (decoded.code == row->code)                         &&
                ( (decoded.severity >= D_PARSE_SEVERITY_ERROR) ==
                  (!decoded.ok) ) );

        // a row that does not hold, named
        if (!held)
        {
            (void)D_TEST_NOTE("%s: %s",
                              row->text,
                              row->what);
        }

        ok = D_TEST_EXPECT(held) && ok;
    }

    return ok;
}


//==============================================================================
// 1.  NUMBERS
//==============================================================================

// dj_internal_numbers
//   constant: numbers' forms, bases and separators.
static const struct dj_internal_verdict dj_internal_numbers[] =
{
    { "0b1010",    false, D_LEX_C23,   0,
      "binary in C23" },
    { "0b1010",    false, D_LEX_C11,   D_LEX_ERR_NUMBER_SUFFIX,
      "binary before C23" },
    { "0b102",     false, D_LEX_C23,   D_LEX_ERR_NUMBER_DIGIT,
      "binary digit" },
    { "0789",      false, D_LEX_C23,   D_LEX_ERR_NUMBER_DIGIT,
      "octal digit" },
    { "0789.5",    false, D_LEX_C23,   0,
      "a leading zero does not make a float octal" },
    { "1'000'000", false, D_LEX_C23,   0,
      "separators in C23" },
    { "0x1'f",     true,  D_LEX_CPP17, 0,
      "a separator between hex digits" },
    { "1e+",       false, D_LEX_C23,   D_LEX_ERR_NUMBER_FORM,
      "an exponent without digits" },
    { "0x1.8",     false, D_LEX_C23,   D_LEX_ERR_NUMBER_FORM,
      "a hex float needs p" },
    { "0x1.8p1",   true,  D_LEX_CPP17, 0,
      "a hex float in C++17" },
    { "0x1.8p1",   true,  D_LEX_CPP14, D_LEX_ERR_NUMBER_FORM,
      "no hex float in C++14" },
    { "0x",        false, D_LEX_C23,   D_LEX_ERR_NUMBER_FORM,
      "a prefix with no digits" }
};

/*
d_tests_syntax_literal_numbers
  Numbers' forms, bases and separators.
  Tests the following:
  - binary from C23 only, and a digit its base does not have
  - a leading zero makes an integer octal, not a float
  - separators from C23 and C++14; before C23, `1'0'` is a number and a
    character
  - an exponent or a prefix with no digits, and hex floats from C++17
*/
bool
d_tests_syntax_literal_numbers(void)
{
    struct dj_internal_decoded decoded;

    d_internal_decode("1'0'",
                      false,
                      D_LEX_C11,
                      NULL,
                      &decoded);
    D_TEST_REQUIRE(decoded.tokens == 2u);

    return d_internal_verdicts(dj_internal_numbers,
                               D_ARRAY_COUNT(dj_internal_numbers),
                               NULL);
}


//==============================================================================
// 2.  SUFFIXES
//==============================================================================

// dj_internal_suffixes
//   constant: numbers' suffixes, the ranges they allow, and user-defined
// suffixes.
static const struct dj_internal_verdict dj_internal_suffixes[] =
{
    { "1wb",                              false, D_LEX_C23,   0,
      "wb in C23" },
    { "1uwb",                             false, D_LEX_C23,   0,
      "uwb in C23" },
    { "123456789012345678901234567890wb", false, D_LEX_C23,   0,
      "wb takes wide values" },
    { "1wb",                              false, D_LEX_C11,
      D_LEX_ERR_NUMBER_SUFFIX,
      "no wb before C23" },
    { "1.0df",                            false, D_LEX_C23,   0,
      "a decimal float suffix" },
    { "1.0df",                            true,  D_LEX_CPP23,
      D_LEX_ERR_RESERVED_SUFFIX,
      "in C++, df is a reserved ud-suffix" },
    { "1.0f16",                           true,  D_LEX_CPP23, 0,
      "f16 in C++23" },
    { "1.0bf16",                          true,  D_LEX_CPP23, 0,
      "bf16 in C++23" },
    { "1.0bf16",                          false, D_LEX_C23,
      D_LEX_ERR_NUMBER_SUFFIX,
      "no bf16 in C" },
    { "1.0f32x",                          false, D_LEX_C23,   0,
      "f32x in C23" },
    { "1uz",                              true,  D_LEX_CPP23, 0,
      "uz in C++23" },
    { "1lL",                              false, D_LEX_C23,
      D_LEX_ERR_NUMBER_SUFFIX,
      "lL is no suffix" },
    { "1.0u",                             false, D_LEX_C23,
      D_LEX_ERR_NUMBER_SUFFIX,
      "u on a float" },
    { "9223372036854775808",              false, D_LEX_C23,
      D_LEX_ERR_NUMBER_RANGE,
      "a decimal past long long, without u" },
    { "9223372036854775808u",             false, D_LEX_C23,   0,
      "the same with u" },
    { "0x8000000000000000",               false, D_LEX_C23,   0,
      "a hex number may be unsigned" },
    { "18446744073709551616u",            false, D_LEX_C23,
      D_LEX_ERR_NUMBER_RANGE,
      "past 64 bits" },
    { "10_km",                            true,  D_LEX_CPP20, 0,
      "a ud-suffix with an underscore" },
    { "10s",                              true,  D_LEX_CPP20, 0,
      "a library suffix" },
    { "\"x\"sv",                          true,  D_LEX_CPP20, 0,
      "sv on a string" },
    { "10km",                             true,  D_LEX_CPP20,
      D_LEX_ERR_RESERVED_SUFFIX,
      "a reserved ud-suffix" },
    { "10_km",                            false, D_LEX_C23,
      D_LEX_ERR_NUMBER_SUFFIX,
      "no ud-suffix in C" }
};

/*
d_tests_syntax_literal_suffixes
  Numbers' suffixes, the ranges they allow, and user-defined suffixes.
  Tests the following:
  - C23's wb and uwb, wide values among them, and the decimal floats
  - C++23's f16, bf16 and uz, and C's f32x
  - a decimal past long long needs u; a hex one may be unsigned; nothing
    passes 64 bits
  - C++'s ud-suffixes: an underscore's, the library's, and a reserved one;
    none in C
*/
bool
d_tests_syntax_literal_suffixes(void)
{
    return d_internal_verdicts(dj_internal_suffixes,
                               D_ARRAY_COUNT(dj_internal_suffixes),
                               NULL);
}


//==============================================================================
// 3.  ESCAPES
//==============================================================================

// dj_internal_escapes
//   constant: escapes, delimited, named and universal.
static const struct dj_internal_verdict dj_internal_escapes[] =
{
    { "'\\n'",                            false, D_LEX_C23,   0,
      "a simple escape" },
    { "'\\q'",                            false, D_LEX_C23,
      D_LEX_ERR_UNKNOWN_ESCAPE,
      "an unknown escape warns" },
    { "\"\\x\"",                          false, D_LEX_C23,
      D_LEX_ERR_ESCAPE_FORM,
      "\\x with no digit" },
    { "'\\x100'",                         false, D_LEX_C23,
      D_LEX_ERR_ESCAPE_RANGE,
      "a hex escape too wide" },
    { "u'\\x100'",                        false, D_LEX_C23,   0,
      "it fits a UTF-16 unit" },
    { "\"\\o{17}\\x{41}\\u{e9}\"",        true,  D_LEX_CPP23, 0,
      "delimited escapes in C++23" },
    { "\"\\x{41\"",                       true,  D_LEX_CPP23,
      D_LEX_ERR_ESCAPE_FORM,
      "an unclosed delimited escape" },
    { "\"\\N{LATIN SMALL LETTER A}\"",    true,  D_LEX_CPP23, 0,
      "a named escape, its shape only" },
    { "\"\\N{}\"",                        true,  D_LEX_CPP23,
      D_LEX_ERR_UNIVERSAL_NAME,
      "an empty named escape" },
    { "\"\\U0000D800\"",                  true,  D_LEX_CPP23,
      D_LEX_ERR_UNIVERSAL_NAME,
      "a surrogate's UCN" },
    { "\"\\u0041\"",                      false, D_LEX_C23,
      D_LEX_ERR_UNIVERSAL_NAME,
      "C: a UCN for a basic character" },
    { "\"\\u0041\"",                      true,  D_LEX_CPP20, 0,
      "C++: a UCN for a basic character in a literal" },
    { "\"\\u0024\"",                      false, D_LEX_C23,   0,
      "C: $ is allowed" }
};

/*
d_tests_syntax_literal_escapes
  Escapes, delimited, named and universal.
  Tests the following:
  - a simple escape; an unknown one warns
  - \x needs a digit and a width its literal's unit holds
  - C++23's delimited and named escapes, a named one held to its shape
  - a UCN may not name a surrogate; C's may not name a basic character but
    $, where C++'s may in a literal
*/
bool
d_tests_syntax_literal_escapes(void)
{
    return d_internal_verdicts(dj_internal_escapes,
                               D_ARRAY_COUNT(dj_internal_escapes),
                               NULL);
}


//==============================================================================
// 4.  CHARACTERS
//==============================================================================

// dj_internal_characters
//   constant: character literals' widths.
static const struct dj_internal_verdict dj_internal_characters[] =
{
    { "'ab'",           false, D_LEX_C23,   D_LEX_ERR_MULTICHARACTER,
      "a multicharacter literal warns" },
    { "u8'\\u00e9'",    true,  D_LEX_CPP20, D_LEX_ERR_CHARACTER_WIDTH,
      "u8 needs one unit" },
    { "u'\\U0001F600'", true,  D_LEX_CPP20, D_LEX_ERR_CHARACTER_WIDTH,
      "C++'s u needs one unit" },
    { "u'\\U0001F600'", false, D_LEX_C23,   D_LEX_ERR_WIDE_CHARACTER,
      "C's u warns" },
    { "'\\u20ac'",      true,  D_LEX_CPP20, D_LEX_ERR_MULTICHARACTER,
      "before C++23, a warning" },
    { "'\\u20ac'",      true,  D_LEX_CPP23, D_LEX_ERR_CHARACTER_WIDTH,
      "C++23, P1854" },
    { "L'ab'",          true,  D_LEX_CPP23, D_LEX_ERR_CHARACTER_WIDTH,
      "C++23, P2362" }
};

/*
d_tests_syntax_literal_characters
  Character literals' widths.
  Tests the following:
  - a multicharacter literal warns
  - u8 and C++'s u need one code unit; C's u warns where it takes two
  - a character two units wide warns before C++23 and is an error from it
    (P1854), and so is a wide multicharacter literal (P2362)
*/
bool
d_tests_syntax_literal_characters(void)
{
    return d_internal_verdicts(dj_internal_characters,
                               D_ARRAY_COUNT(dj_internal_characters),
                               NULL);
}


//==============================================================================
// 5.  VALUES AND PLACES
//==============================================================================

/*
d_tests_syntax_literal_values
  The values the decoder computes.
  Tests the following:
  - a multicharacter literal's value, and its two characters
  - a hex value with a separator and a suffix, the suffix's place in the
    spelling
  - an octal value, and a float's with its suffix
  - a raw string's body in characters, its encoding and its flag
  - a UTF-32 character's value
*/
bool
d_tests_syntax_literal_values(void)
{
    struct dj_internal_decoded decoded;

    d_internal_decode("'ab'",
                      false,
                      D_LEX_C23,
                      NULL,
                      &decoded);
    D_TEST_REQUIRE( (decoded.literal.integer == 0x6162u)  &&
                    (decoded.literal.characters == 2u) );

    d_internal_decode("0x1'ffu",
                      true,
                      D_LEX_CPP17,
                      NULL,
                      &decoded);
    D_TEST_REQUIRE( (decoded.literal.integer == 0x1FFu)                       &&
                    (decoded.literal.base == 16u)                             &&
                    ((decoded.literal.suffix & D_LEX_SUFFIX_UNSIGNED) != 0u)  &&
                    ((decoded.literal.flags &
                      D_LEX_LITERAL_FLAG_SEPARATOR) != 0u)                    &&
                    (decoded.literal.suffix_offset == 6u)                     &&
                    (decoded.literal.suffix_length == 1u) );

    d_internal_decode("017",
                      false,
                      D_LEX_C23,
                      NULL,
                      &decoded);
    D_TEST_REQUIRE( (decoded.literal.integer == 15u)  &&
                    (decoded.literal.base == 8u) );

    d_internal_decode("1.5e1f",
                      false,
                      D_LEX_C23,
                      NULL,
                      &decoded);
    D_TEST_REQUIRE( (decoded.literal.category == D_LEX_LITERAL_FLOATING)  &&
                    (decoded.literal.floating == 15.0)                    &&
                    ((decoded.literal.suffix & D_LEX_SUFFIX_FLOAT) != 0u) );

    d_internal_decode("u8R\"x(a\\b)x\"",
                      true,
                      D_LEX_CPP20,
                      NULL,
                      &decoded);
    D_TEST_REQUIRE( (decoded.ok)                                        &&
                    (decoded.literal.category == D_LEX_LITERAL_STRING)  &&
                    (decoded.literal.characters == 3u)                  &&
                    (decoded.literal.encoding == D_LEX_ENCODING_UTF8)   &&
                    ((decoded.literal.flags & D_LEX_LITERAL_FLAG_RAW) != 0u) );

    d_internal_decode("U'\\U0001F600'",
                      true,
                      D_LEX_CPP23,
                      NULL,
                      &decoded);
    D_TEST_REQUIRE( (decoded.ok)  &&
                    (decoded.literal.integer == 0x1F600u) );

    return true;
}

/*
d_tests_syntax_literal_places
  Where a diagnostic falls.
  Tests the following:
  - on the character, when the spelling is the source: an escape's two
    bytes, at its column
  - a spliced token is decoded from its spelling and reported whole
*/
bool
d_tests_syntax_literal_places(void)
{
    struct dj_internal_decoded decoded;

    d_internal_decode("\"ab\\qc\"",
                      false,
                      D_LEX_C23,
                      NULL,
                      &decoded);
    D_TEST_REQUIRE( (decoded.offset == 3u)  &&
                    (decoded.length == 2u)  &&
                    (decoded.column == 4u) );

    d_internal_decode("0\\\n9",
                      false,
                      D_LEX_C23,
                      NULL,
                      &decoded);
    D_TEST_REQUIRE( (decoded.code == D_LEX_ERR_NUMBER_DIGIT)  &&
                    (decoded.offset == 0u)                    &&
                    (decoded.length == 4u) );

    return true;
}


//==============================================================================
// 6.  TARGETS
//==============================================================================

// dj_internal_windows
//   constant: wide literals where wchar_t is UTF-16.
static const struct dj_internal_verdict dj_internal_windows[] =
{
    { "L'\\U0001F600'", false, D_LEX_C23,   D_LEX_ERR_WIDE_CHARACTER,
      "a wide pair in C warns" },
    { "L'\\U0001F600'", true,  D_LEX_CPP23, D_LEX_ERR_CHARACTER_WIDTH,
      "a wide pair in C++23" },
    { "L'\\x10000'",    false, D_LEX_C23,   D_LEX_ERR_ESCAPE_RANGE,
      "a wide escape past 16 bits" },
    { "L'\\xFFFF'",     false, D_LEX_C23,   0,
      "a wide escape within 16 bits" }
};

// dj_internal_posix
//   constant: wide literals where wchar_t is UTF-32.
static const struct dj_internal_verdict dj_internal_posix[] =
{
    { "L'\\U0001F600'", true,  D_LEX_CPP23, 0,
      "one wide unit" },
    { "L'\\x10000'",    false, D_LEX_C23,   0,
      "a wide escape within 32 bits" }
};

// dj_internal_narrow
//   constant: numbers where long long is 32 bits.
static const struct dj_internal_verdict dj_internal_narrow[] =
{
    { "2147483648",  false, D_LEX_C23, D_LEX_ERR_NUMBER_RANGE,
      "the signed limit" },
    { "4294967296u", false, D_LEX_C23, D_LEX_ERR_NUMBER_RANGE,
      "the unsigned limit" },
    { "4294967295u", false, D_LEX_C23, 0,
      "the unsigned maximum" }
};

/*
d_tests_syntax_literal_targets
  The target's widths: wchar_t UTF-16 on Windows and UTF-32 elsewhere, and
a long long of a target filled by hand.
  Tests the following:
  - Windows: a wide pair warns in C and is an error in C++23, an escape
    past 16 bits too; the pair's value keeps the low surrogate
  - elsewhere: one wide unit, an escape within 32 bits, the code point's
    value
  - a 32-bit long long's signed and unsigned limits
  - the presets: the host's 8-bit char, and none for an unknown preset
*/
bool
d_tests_syntax_literal_targets(void)
{
    static const struct dj_lex_target narrow = { 8u, 32u, 32u };
    const struct dj_lex_target* const windows =
        d_lex_target_preset(D_LEX_TARGET_WINDOWS);
    const struct dj_lex_target* const posix   =
        d_lex_target_preset(D_LEX_TARGET_UNIX);
    const struct dj_lex_target* const host    =
        d_lex_target_preset(D_LEX_TARGET_HOST);
    struct dj_internal_decoded        decoded;

    D_TEST_REQUIRE( (windows != NULL)        &&
                    (posix != NULL)          &&
                    (host != NULL)           &&
                    (host->char_bits == 8u)  &&
                    (d_lex_target_preset(99) == NULL) );

    d_internal_decode("L'\\U0001F600'",
                      false,
                      D_LEX_C23,
                      windows,
                      &decoded);
    D_TEST_REQUIRE(decoded.literal.integer == 0xDE00u);

    d_internal_decode("L'\\U0001F600'",
                      false,
                      D_LEX_C23,
                      posix,
                      &decoded);
    D_TEST_REQUIRE(decoded.literal.integer == 0x1F600u);

    bool ok = d_internal_verdicts(dj_internal_windows,
                                  D_ARRAY_COUNT(dj_internal_windows),
                                  windows);

    ok = d_internal_verdicts(dj_internal_posix,
                             D_ARRAY_COUNT(dj_internal_posix),
                             posix) && ok;
    ok = d_internal_verdicts(dj_internal_narrow,
                             D_ARRAY_COUNT(dj_internal_narrow),
                             &narrow) && ok;

    return ok;
}
