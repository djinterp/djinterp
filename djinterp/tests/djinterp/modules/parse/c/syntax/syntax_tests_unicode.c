/*******************************************************************************
* djinterp [parse.syntax]                                 syntax_tests_unicode.c
*
* Parse's syntax suite, block "unicode": the scanner's Unicode - the UTF-8
* decoder against one written from the Unicode standard's Table 3-7, the
* identifier sets each standard names, NFC, names and UCNs in the scanner,
* ill-formed UTF-8, where a token spanning lines ends, and the scanner's
* diagnostic channel.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/syntax/syntax_tests_unicode.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./syntax_tests.h"  // corresponding header


// D_INTERNAL_SCAN_TOKENS
//   constant: the most tokens a scan here keeps.
#define D_INTERNAL_SCAN_TOKENS  64u

// D_INTERNAL_SCAN_ITEMS
//   constant: the most diagnostics a scan here keeps.
#define D_INTERNAL_SCAN_ITEMS   32u

// dj_internal_scan
//   struct: a text scanned whole: its tokens and how many, and the
// diagnostics its sink kept, with their messages' storage.
struct dj_internal_scan
{
    struct dj_token            tokens[D_INTERNAL_SCAN_TOKENS];
    size_t                     count;
    struct dj_parse_diagnostic items[D_INTERNAL_SCAN_ITEMS];
    char                       text[4096];
    struct dj_parse_diag_sink  sink;
};

// dj_internal_utf8_row
//   struct: one row of Table 3-7: the lead bytes it covers, the range the
// second byte must fall in, and the sequence's length.
struct dj_internal_utf8_row
{
    unsigned char lead_low;
    unsigned char lead_high;
    unsigned char second_low;
    unsigned char second_high;
    size_t        length;
};

// dj_internal_utf8_rows
//   constant: Table 3-7's well-formed sequences of more than one byte.
static const struct dj_internal_utf8_row dj_internal_utf8_rows[] =
{
    { 0xC2u, 0xDFu, 0x80u, 0xBFu, 2u },
    { 0xE0u, 0xE0u, 0xA0u, 0xBFu, 3u },
    { 0xE1u, 0xECu, 0x80u, 0xBFu, 3u },
    { 0xEDu, 0xEDu, 0x80u, 0x9Fu, 3u },
    { 0xEEu, 0xEFu, 0x80u, 0xBFu, 3u },
    { 0xF0u, 0xF0u, 0x90u, 0xBFu, 4u },
    { 0xF1u, 0xF3u, 0x80u, 0xBFu, 4u },
    { 0xF4u, 0xF4u, 0x80u, 0x8Fu, 4u }
};

/**
 * @brief Decodes one UTF-8 sequence straight from Table 3-7, to hold the
 *        decoder to.
 *
 * @param[in]  _bytes   the bytes.
 * @param[in]  _length  how many.
 * @param[out] _point   receives the code point, when the sequence is
 *                      well-formed.
 * @return the sequence's length; 0 when it is ill-formed.
 */
static size_t
d_internal_utf8_reference(
    const unsigned char* _bytes,
    size_t               _length,
    uint32_t*            _point
)
{
    // nothing, or one byte of ASCII
    if ( (_length == 0u)       ||
         (_bytes[0] < 0x80u) )
    {
        *_point = (_length > 0u) ? _bytes[0] : 0u;

        return (_length > 0u) ? 1u : 0u;
    }

    // the row whose leads hold the first byte
    for (size_t at = 0u; at < D_ARRAY_COUNT(dj_internal_utf8_rows); ++at)
    {
        const struct dj_internal_utf8_row* const row =
            &dj_internal_utf8_rows[at];

        // a lead outside the row's
        if ( (_bytes[0] < row->lead_low)  ||
             (_bytes[0] > row->lead_high) )
        {
            continue;
        }

        // too short, or a second byte outside the row's range
        if ( (_length < row->length)        ||
             (_bytes[1] < row->second_low)  ||
             (_bytes[1] > row->second_high) )
        {
            return 0u;
        }

        uint32_t value = _bytes[0] & ( (row->length == 2u) ? 0x1Fu
                                     : (row->length == 3u) ? 0x0Fu
                                                           : 0x07u );

        // each continuation byte
        for (size_t next = 1u; next < row->length; ++next)
        {
            // not a continuation byte
            if ((_bytes[next] & 0xC0u) != 0x80u)
            {
                return 0u;
            }

            value = (value << 6) | (uint32_t)(_bytes[next] & 0x3Fu);
        }

        *_point = value;

        return row->length;
    }

    return 0u;
}

/**
 * @brief Whether the decoder and the reference agree on a sequence: its
 *        length, and its code point where it is well-formed.
 *
 * @param[in] _bytes   the bytes.
 * @param[in] _length  how many.
 * @return whether they agree.
 */
static bool
d_internal_utf8_agree(
    const unsigned char* _bytes,
    size_t               _length
)
{
    uint32_t     decoded   = 0u;
    uint32_t     reference = 0u;
    const size_t got       = d_source_utf8_decode((const char*)_bytes,
                                                  _length,
                                                  &decoded);
    const size_t want      = d_internal_utf8_reference(_bytes,
                                                       _length,
                                                       &reference);

    return ( (got == want)        &&
             ( (got == 0u)        ||
               (decoded == reference) ) );
}

/**
 * @brief Scans a text whole into a scan's tokens, its diagnostics into the
 *        scan's sink.
 *
 * @param[out] _scan     receives the tokens and diagnostics.
 * @param[in]  _text     the text, terminated.
 * @param[in]  _cpp      whether it is read as C++.
 * @param[in]  _level    a `D_LEX_C*` or `D_LEX_CPP*` level.
 * @param[in]  _options  `D_LEX_OPT_*` bits.
 */
static void
d_internal_scan(
    struct dj_internal_scan* _scan,
    const char*              _text,
    bool                     _cpp,
    unsigned                 _level,
    unsigned                 _options
)
{
    struct dj_source source = {0};

    _scan->count = 0u;
    d_source_init(&source,
                  _text,
                  strlen(_text),
                  "t");
    d_parse_diag_sink_init(&_scan->sink,
                           _scan->items,
                           D_INTERNAL_SCAN_ITEMS,
                           _scan->text,
                           (uint32_t)sizeof(_scan->text));

    struct dj_lexer* const lexer = (_cpp)
                                   ? d_lex_cpp_create(&source,
                                                      _level,
                                                      _options)
                                   : d_lex_c_create(&source,
                                                    _level,
                                                    _options);

    // no scanner: no tokens
    if (lexer == NULL)
    {
        return;
    }

    d_lex_set_diagnostics(lexer,
                          &_scan->sink);

    // each token, while there is room
    while ( (_scan->count < D_INTERNAL_SCAN_TOKENS)               &&
            (d_lex_next(lexer,
                        &_scan->tokens[_scan->count])) )
    {
        _scan->count++;
    }

    d_lex_destroy(lexer);

    return;
}

/**
 * @brief Whether a scan's sink holds a lexer diagnostic of a code.
 *
 * @param[in] _scan  the scan.
 * @param[in] _code  a `D_LEX_ERR_*` code.
 * @return whether it does.
 */
static bool
d_internal_has(
    const struct dj_internal_scan* _scan,
    int                            _code
)
{
    // each diagnostic kept
    for (uint32_t at = 0u; at < _scan->sink.count; ++at)
    {
        // the code, from the lexer
        if ( ((int)_scan->items[at].code == _code)                     &&
             (_scan->items[at].domain == D_PARSE_DIAG_DOMAIN_LEX) )
        {
            return true;
        }
    }

    return false;
}


//==============================================================================
// 1.  THE DECODER, SETS AND NFC
//==============================================================================

/*
d_tests_syntax_unicode_decoder
  The UTF-8 decoder against Table 3-7.
  Tests the following:
  - every input of three bytes, whatever its first: the length and the code
    point agree
  - one input in seven of four bytes whose first is a four-byte lead, the
    last byte a continuation
*/
bool
d_tests_syntax_unicode_decoder(void)
{
    unsigned char bytes[4] = {0};
    uint32_t      wrong    = 0u;

    // every three bytes
    for (uint32_t value = 0u; value < 0x1000000u; ++value)
    {
        bytes[0] = (unsigned char)(value >> 16);
        bytes[1] = (unsigned char)(value >> 8);
        bytes[2] = (unsigned char)value;
        wrong   += (d_internal_utf8_agree(bytes,
                                          3u)) ? 0u : 1u;
    }

    // four bytes behind a four-byte lead, one in seven
    for (uint32_t value = 0u; value < 0x1000000u; value += 7u)
    {
        bytes[0] = (unsigned char)(0xF0u | ((value >> 22) & 7u));
        bytes[1] = (unsigned char)(value >> 14);
        bytes[2] = (unsigned char)(value >> 6);
        bytes[3] = (unsigned char)(0x80u | (value & 0x3Fu));
        wrong   += (d_internal_utf8_agree(bytes,
                                          4u)) ? 0u : 1u;
    }

    D_TEST_REQUIRE(wrong == 0u);

    return true;
}

/*
d_tests_syntax_unicode_sets
  The identifier sets each standard names.
  Tests the following:
  - XID: e-acute starts a name; a combining acute continues one but does
    not start it; the multiplication sign and an emoji do neither
  - C11's Annex D: an emoji starts a name; D.2's characters only continue
  - C99's: an Arabic-Indic digit only continues
  - ASCII is the scanner's own, not the sets'
*/
bool
d_tests_syntax_unicode_sets(void)
{
    D_TEST_REQUIRE( (d_lex_unicode_is_id_start(D_LEX_IDSET_XID,
                                               0x00E9u))      &&
                    (!d_lex_unicode_is_id_start(D_LEX_IDSET_XID,
                                                0x0301u))     &&
                    (d_lex_unicode_is_id_continue(D_LEX_IDSET_XID,
                                                  0x0301u))   &&
                    (!d_lex_unicode_is_id_continue(D_LEX_IDSET_XID,
                                                   0x00D7u))  &&
                    (!d_lex_unicode_is_id_continue(D_LEX_IDSET_XID,
                                                   0x1F600u)) );

    D_TEST_REQUIRE( (d_lex_unicode_is_id_start(D_LEX_IDSET_C11,
                                               0x1F600u))    &&
                    (!d_lex_unicode_is_id_start(D_LEX_IDSET_C11,
                                                0x0301u))    &&
                    (d_lex_unicode_is_id_continue(D_LEX_IDSET_C11,
                                                  0x0301u))  &&
                    (!d_lex_unicode_is_id_start(D_LEX_IDSET_C99,
                                                0x0660u))    &&
                    (d_lex_unicode_is_id_continue(D_LEX_IDSET_C99,
                                                  0x0660u))  &&
                    (!d_lex_unicode_is_id_start(D_LEX_IDSET_XID,
                                                'a')) );

    return true;
}

/*
d_tests_syntax_unicode_nfc
  NFC, whole and partial.
  Tests the following:
  - a precomposed name is NFC, a decomposed one is not
  - the partial check never invents a failure
  - conjoining jamo compose, so the pair is not NFC
  - marks out of canonical order are not NFC
*/
bool
d_tests_syntax_unicode_nfc(void)
{
    static const uint32_t precomposed[4] = { 'c', 'a', 'f', 0xE9u };
    static const uint32_t decomposed[5]  = { 'c', 'a', 'f', 'e', 0x301u };
    static const uint32_t jamo[2]        = { 0x1100u, 0x1161u };
    static const uint32_t disordered[3]  = { 'a', 0x301u, 0x323u };

    D_TEST_REQUIRE( (d_lex_unicode_is_nfc(precomposed,
                                          4u,
                                          true))   &&
                    (!d_lex_unicode_is_nfc(decomposed,
                                           5u,
                                           true))  &&
                    (d_lex_unicode_is_nfc(decomposed,
                                          5u,
                                          false))  &&
                    (!d_lex_unicode_is_nfc(jamo,
                                           2u,
                                           true))  &&
                    (!d_lex_unicode_is_nfc(disordered,
                                           3u,
                                           true)) );

    return true;
}


//==============================================================================
// 2.  THE SCANNER
//==============================================================================

/*
d_tests_syntax_unicode_names
  Names and UCNs in the scanner.
  Tests the following:
  - a UTF-8 name is one token, flagged extended, with no diagnostic, and the
    column after it counts code points
  - a character outside XID ends the name and is one stray token
  - a name not in NFC is reported in C++, and not in C11
  - a UCN that may not start a name is reported on the UCN itself; one that
    names a basic character is reported; a malformed one leaves its
    backslash, reported as a UCN
  - C++23's delimited UCN in a name, which C++20 does not take, and a named
    one, held to its shape
*/
bool
d_tests_syntax_unicode_names(void)
{
    static struct dj_internal_scan scan;

    d_internal_scan(&scan,
                    "int caf\xC3\xA9 = 1;",
                    false,
                    D_LEX_C23,
                    D_LEX_OPT_KEYWORDS);
    D_TEST_REQUIRE( (scan.count == 5u)                                      &&
                    (scan.tokens[1].span.length == 5u)                      &&
                    (scan.sink.count == 0u)                                 &&
                    ((scan.tokens[1].flags & D_TOKEN_FLAG_EXTENDED) != 0u)  &&
                    (scan.tokens[2].span.column == 10u) );

    d_internal_scan(&scan,
                    "a\xC3\x97" "b",
                    false,
                    D_LEX_C23,
                    0u);
    D_TEST_REQUIRE( (scan.count == 3u)                      &&
                    (scan.tokens[1].kind == D_TOKEN_OTHER)  &&
                    (scan.tokens[1].span.length == 2u)      &&
                    (d_internal_has(&scan,
                                    D_LEX_ERR_STRAY_CHARACTER)) );

    d_internal_scan(&scan,
                    "cafe\xCC\x81",
                    true,
                    D_LEX_CPP23,
                    0u);
    D_TEST_REQUIRE( (scan.count == 1u)                  &&
                    (d_internal_has(&scan,
                                    D_LEX_ERR_NOT_NFC)) );

    d_internal_scan(&scan,
                    "cafe\xCC\x81",
                    false,
                    D_LEX_C11,
                    0u);
    D_TEST_REQUIRE( (scan.count == 1u)                   &&
                    (!d_internal_has(&scan,
                                     D_LEX_ERR_NOT_NFC)) );

    d_internal_scan(&scan,
                    "a\\u00e9b \\u0301x",
                    true,
                    D_LEX_CPP20,
                    0u);
    D_TEST_REQUIRE( (scan.count == 2u)                          &&
                    (scan.sink.count == 1u)                     &&
                    (d_internal_has(&scan,
                                    D_LEX_ERR_UNIVERSAL_NAME))  &&
                    (scan.items[0].span.offset == 9u)           &&
                    (scan.items[0].span.length == 6u) );

    d_internal_scan(&scan,
                    "a\\u0041",
                    false,
                    D_LEX_C23,
                    0u);
    D_TEST_REQUIRE( (scan.count == 1u)                          &&
                    (d_internal_has(&scan,
                                    D_LEX_ERR_UNIVERSAL_NAME)) );

    d_internal_scan(&scan,
                    "\\u12x",
                    false,
                    D_LEX_C23,
                    0u);
    D_TEST_REQUIRE( (scan.count == 2u)                      &&
                    (scan.tokens[0].kind == D_TOKEN_OTHER)  &&
                    (d_internal_has(&scan,
                                    D_LEX_ERR_UNIVERSAL_NAME)) );

    d_internal_scan(&scan,
                    "a\\u{e9}b",
                    true,
                    D_LEX_CPP23,
                    0u);
    D_TEST_REQUIRE( (scan.count == 1u)  &&
                    (scan.sink.count == 0u) );

    d_internal_scan(&scan,
                    "a\\u{e9}b",
                    true,
                    D_LEX_CPP20,
                    0u);
    D_TEST_REQUIRE(scan.count > 1u);

    d_internal_scan(&scan,
                    "a\\N{LATIN SMALL LETTER E WITH ACUTE}",
                    true,
                    D_LEX_CPP23,
                    0u);
    D_TEST_REQUIRE( (scan.count == 1u)  &&
                    (scan.sink.count == 0u) );

    return true;
}

/*
d_tests_syntax_unicode_encoding
  Ill-formed UTF-8.
  Tests the following:
  - in a comment and in a literal, reported once each, where it is
  - D_LEX_OPT_RAW_BYTES turns the check off
  - a byte order mark in the middle of a file is a stray character
*/
bool
d_tests_syntax_unicode_encoding(void)
{
    static struct dj_internal_scan scan;

    d_internal_scan(&scan,
                    "/* \xFF */ x \"\xC3\" y",
                    false,
                    D_LEX_C23,
                    0u);
    D_TEST_REQUIRE( (scan.sink.count == 2u)                     &&
                    (scan.items[0].code == D_LEX_ERR_ENCODING)  &&
                    (scan.items[0].span.offset == 3u)           &&
                    (scan.items[1].span.offset == 11u) );

    d_internal_scan(&scan,
                    "/* \xFF */ x",
                    false,
                    D_LEX_C23,
                    D_LEX_OPT_RAW_BYTES);
    D_TEST_REQUIRE(scan.sink.count == 0u);

    d_internal_scan(&scan,
                    "a\xEF\xBB\xBF" "b",
                    false,
                    D_LEX_C23,
                    0u);
    D_TEST_REQUIRE( (scan.count == 3u)                           &&
                    (d_internal_has(&scan,
                                    D_LEX_ERR_STRAY_CHARACTER)) );

    return true;
}

/*
d_tests_syntax_unicode_ends
  Where a token ends, across lines.
  Tests the following:
  - a block comment ends where it closes, on its last line
  - a token's end is half-open: one past its last character
  - a raw string's end, two lines down
  - a spliced keyword ends on the line after the splice
*/
bool
d_tests_syntax_unicode_ends(void)
{
    static struct dj_internal_scan scan;

    d_internal_scan(&scan,
                    "x /* a\n b */ y",
                    false,
                    D_LEX_C23,
                    D_LEX_OPT_EMIT_COMMENTS);
    D_TEST_REQUIRE( (scan.count == 3u)                 &&
                    (scan.tokens[1].span.line == 1u)   &&
                    (scan.tokens[1].end_line == 2u)    &&
                    (scan.tokens[1].end_column == 6u)  &&
                    (scan.tokens[0].end_line == 1u)    &&
                    (scan.tokens[0].end_column == 2u) );

    d_internal_scan(&scan,
                    "R\"d(\n\n)d\"",
                    true,
                    D_LEX_CPP23,
                    0u);
    D_TEST_REQUIRE( (scan.count == 1u)               &&
                    (scan.tokens[0].end_line == 3u)  &&
                    (scan.tokens[0].end_column == 4u) );

    d_internal_scan(&scan,
                    "in\\\nt",
                    false,
                    D_LEX_C23,
                    D_LEX_OPT_KEYWORDS);
    D_TEST_REQUIRE( (scan.count == 1u)                       &&
                    (scan.tokens[0].kind == D_TOKEN_KW_INT)  &&
                    (scan.tokens[0].end_line == 2u) );

    return true;
}

/*
d_tests_syntax_unicode_channel
  The scanner's diagnostic channel.
  Tests the following:
  - an empty character literal is an error token, reported
  - a peek reports nothing; the token, once taken, does
  - a sink with no storage still counts, and fails
  - the codes' texts and severities, and the tables' Unicode version
*/
bool
d_tests_syntax_unicode_channel(void)
{
    static struct dj_internal_scan scan;
    struct dj_source               source = {0};
    struct dj_parse_diag_sink      sink;
    struct dj_token                token  = {0};

    d_internal_scan(&scan,
                    "''",
                    false,
                    D_LEX_C23,
                    0u);
    D_TEST_REQUIRE( (scan.count == 1u)                      &&
                    (scan.tokens[0].kind == D_TOKEN_ERROR)  &&
                    (d_internal_has(&scan,
                                    D_LEX_ERR_EMPTY_CHARACTER)) );

    d_source_init(&source,
                  "\"x",
                  2u,
                  "t");
    d_parse_diag_sink_init(&sink,
                           NULL,
                           0u,
                           NULL,
                           0u);

    struct dj_lexer* const lexer = d_lex_c_create(&source,
                                                  D_LEX_C23,
                                                  0u);

    D_TEST_REQUIRE(lexer != NULL);
    d_lex_set_diagnostics(lexer,
                          &sink);
    (void)d_lex_peek(lexer,
                     0u,
                     &token);
    (void)d_lex_peek(lexer,
                     0u,
                     &token);

    const uint32_t peeked = d_parse_diag_tally(&sink,
                                               D_PARSE_SEVERITY_ERROR);

    (void)d_lex_next(lexer,
                     &token);

    const uint32_t taken  = d_parse_diag_tally(&sink,
                                               D_PARSE_SEVERITY_ERROR);
    const bool     failed = d_parse_diag_failed(&sink);

    d_lex_destroy(lexer);
    D_TEST_REQUIRE( (peeked == 0u)  &&
                    (taken == 1u)   &&
                    (failed) );

    D_TEST_REQUIRE( (strcmp(d_lex_error_text(D_LEX_ERR_ENCODING),
                            "source is not well-formed UTF-8") == 0)  &&
                    (strcmp(d_lex_error_text(0),
                            "unrecognized code") == 0)                &&
                    (d_lex_error_severity(D_LEX_ERR_MULTICHARACTER) ==
                     D_PARSE_SEVERITY_WARNING)                        &&
                    (d_lex_error_severity(D_LEX_ERR_NUMBER_DIGIT) ==
                     D_PARSE_SEVERITY_ERROR)                          &&
                    (strcmp(d_lex_unicode_version(),
                            "18.0.0") == 0) );

    return true;
}
