/*******************************************************************************
* djinterp [parse.syntax]                                   syntax_tests_lexer.c
*
* Parse's syntax suite, block "lexer": the C and C++ scanners at their levels
* - each dialect validated, the kinds a text lexes into, splices, recovery
* past an error, directive and macro names, comments' kinds and places, C++'s
* alternative tokens and raw strings, and the kinds the two languages share.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/syntax/syntax_tests_lexer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./syntax_tests.h"  // corresponding header


// D_INTERNAL_LEXER_TOKENS
//   constant: the most tokens a text here lexes into.
#define D_INTERNAL_LEXER_TOKENS  32u

// dj_internal_kinds
//   struct: a text, whether it is read as C++, the level it is lexed at with
// keywords resolved, and the kinds of the tokens it makes, in order.
struct dj_internal_kinds
{
    const char* text;
    bool        cpp;
    unsigned    level;
    size_t      count;
    int         kinds[5];
};

/**
 * @brief Lexes a text whole into an array.
 *
 * @param[in]  _text     the text, terminated.
 * @param[in]  _cpp      whether it is read as C++.
 * @param[in]  _level    a `D_LEX_C*` or `D_LEX_CPP*` level.
 * @param[in]  _options  `D_LEX_OPT_*` bits.
 * @param[out] _out      receives the tokens; room for
 *                       D_INTERNAL_LEXER_TOKENS.
 * @return how many tokens it received.
 */
static size_t
d_internal_lexer_tokens(
    const char*      _text,
    bool             _cpp,
    unsigned         _level,
    unsigned         _options,
    struct dj_token* _out
)
{
    struct dj_source source = {0};

    d_source_init(&source,
                  _text,
                  strlen(_text),
                  "t");

    struct dj_lexer* const lexer = (_cpp)
                                   ? d_lex_cpp_create(&source,
                                                      _level,
                                                      _options)
                                   : d_lex_c_create(&source,
                                                    _level,
                                                    _options);
    size_t                 count = 0u;

    // each token, while there is room
    while ( (lexer != NULL)                    &&
            (count < D_INTERNAL_LEXER_TOKENS)  &&
            (d_lex_next(lexer,
                        &_out[count])) )
    {
        count++;
    }

    d_lex_destroy(lexer);

    return count;
}

/**
 * @brief Holds each row of a table of kinds, naming in a note each row that
 *        does not hold.
 *
 * @param[in] _rows   the rows.
 * @param[in] _count  how many.
 * @return whether every row held.
 */
static bool
d_internal_lexer_kinds(
    const struct dj_internal_kinds* _rows,
    size_t                          _count
)
{
    bool ok = true;

    // each row, lexed and held to its kinds
    for (size_t at = 0u; at < _count; ++at)
    {
        const struct dj_internal_kinds* const row = &_rows[at];
        struct dj_token                       tokens[D_INTERNAL_LEXER_TOKENS];
        const size_t                          count =
            d_internal_lexer_tokens(row->text,
                                    row->cpp,
                                    row->level,
                                    D_LEX_OPT_KEYWORDS,
                                    tokens);
        bool                                  held  = (count == row->count);

        // each token's kind
        for (size_t token = 0u; ( (held) && (token < count) ); ++token)
        {
            held = ((int)tokens[token].kind == row->kinds[token]);
        }

        // a row that does not hold, named
        if (!held)
        {
            (void)D_TEST_NOTE("%s: %lu tokens, the first %s",
                              row->text,
                              (unsigned long)count,
                              (count > 0u)
                              ? d_token_kind_name(tokens[0].kind)
                              : "none");
        }

        ok = D_TEST_EXPECT(held) && ok;
    }

    return ok;
}

/**
 * @brief Counts the tokens of a text that carry every bit of a flag, and of
 *        them, those that are not identifiers.
 *
 * @param[in]  _text     the text, terminated, read as C23.
 * @param[in]  _options  `D_LEX_OPT_*` bits.
 * @param[in]  _flag     a `D_TOKEN_FLAG_*` bit.
 * @param[out] _others   receives how many flagged tokens are not
 *                       identifiers.
 * @return how many tokens carry the flag.
 */
static size_t
d_internal_lexer_flagged(
    const char* _text,
    unsigned    _options,
    uint32_t    _flag,
    size_t*     _others
)
{
    struct dj_token tokens[D_INTERNAL_LEXER_TOKENS];
    const size_t    count   = d_internal_lexer_tokens(_text,
                                                      false,
                                                      D_LEX_C23,
                                                      _options,
                                                      tokens);
    size_t          flagged = 0u;

    *_others = 0u;

    // each token, counted when it carries the flag
    for (size_t at = 0u; at < count; ++at)
    {
        // a token without the flag
        if ((tokens[at].flags & _flag) == 0u)
        {
            continue;
        }

        flagged++;
        *_others += (tokens[at].kind != D_TOKEN_IDENTIFIER) ? 1u : 0u;
    }

    return flagged;
}


//==============================================================================
// 1.  C
//==============================================================================

// dj_internal_c_kinds
//   constant: C texts and their kinds, by level.
static const struct dj_internal_kinds dj_internal_c_kinds[] =
{
    { "int x = 42;",        false, D_LEX_C23, 5u,
      { D_TOKEN_KW_INT, D_TOKEN_IDENTIFIER, D_TOKEN_ASSIGN, D_TOKEN_NUMBER,
        D_TOKEN_SEMICOLON } },
    { "restrict",           false, D_LEX_C99, 1u,
      { D_TOKEN_KW_RESTRICT } },
    { "restrict",           false, D_LEX_C89, 1u,
      { D_TOKEN_IDENTIFIER } },
    { "a>>=2",              false, D_LEX_C23, 3u,
      { D_TOKEN_IDENTIFIER, D_TOKEN_SHIFT_RIGHT_ASSIGN, D_TOKEN_NUMBER } },
    { "a...b",              false, D_LEX_C23, 3u,
      { D_TOKEN_IDENTIFIER, D_TOKEN_ELLIPSIS, D_TOKEN_IDENTIFIER } },
    { "0x1e+2",             false, D_LEX_C23, 1u,
      { D_TOKEN_NUMBER } },
    { "1'000'000",          false, D_LEX_C23, 1u,
      { D_TOKEN_NUMBER } },
    { "1'000'000",          false, D_LEX_C11, 3u,
      { D_TOKEN_NUMBER, D_TOKEN_CHARACTER, D_TOKEN_NUMBER } },
    { "<%%>",               false, D_LEX_C23, 2u,
      { D_TOKEN_BRACE_OPEN, D_TOKEN_BRACE_CLOSE } },
    { "u8\"hi\"",           false, D_LEX_C23, 1u,
      { D_TOKEN_STRING } },
    { "u8",                 false, D_LEX_C23, 1u,
      { D_TOKEN_IDENTIFIER } },
    { "L'x'",               false, D_LEX_C89, 1u,
      { D_TOKEN_CHARACTER } },
    { "#include <stdio.h>", false, D_LEX_C23, 3u,
      { D_TOKEN_HASH, D_TOKEN_IDENTIFIER, D_TOKEN_HEADER_NAME } },
    { "a < b > c",          false, D_LEX_C23, 5u,
      { D_TOKEN_IDENTIFIER, D_TOKEN_LESS, D_TOKEN_IDENTIFIER,
        D_TOKEN_GREATER, D_TOKEN_IDENTIFIER } },
    { "?\?=",               false, D_LEX_C17, 1u,
      { D_TOKEN_HASH } },
    { "?\?=",               false, D_LEX_C23, 3u,
      { D_TOKEN_QUESTION, D_TOKEN_QUESTION, D_TOKEN_ASSIGN } }
};

/*
d_tests_syntax_lexer_c_kinds
  C's texts, by level.
  Tests the following:
  - the C23 dialect validates
  - restrict a keyword from C99, a name before it
  - maximal munch: >>= and ...
  - a pp-number swallows what is not yet a literal; separators from C23, and
    before it `'000'` a character
  - digraphs carry the kind they spell; literal prefixes, and u8 alone a name
  - a header name only in an inclusion directive
  - a trigraph in C17, gone in C23
*/
bool
d_tests_syntax_lexer_c_kinds(void)
{
    const char* reason = NULL;

    D_TEST_REQUIRE(d_lex_dialect_validate(d_lex_c_dialect(D_LEX_C23),
                                          &reason));

    return d_internal_lexer_kinds(dj_internal_c_kinds,
                                  D_ARRAY_COUNT(dj_internal_c_kinds));
}

/*
d_tests_syntax_lexer_c_splice
  A line splice inside a keyword.
  Tests the following:
  - the spliced `int` is a keyword, flagged spliced
  - its spelling leaves the splice out
*/
bool
d_tests_syntax_lexer_c_splice(void)
{
    struct dj_token  tokens[D_INTERNAL_LEXER_TOKENS];
    struct dj_source source    = {0};
    char             spelt[16] = {0};
    const size_t     count     = d_internal_lexer_tokens("in\\\nt v;",
                                                         false,
                                                         D_LEX_C23,
                                                         D_LEX_OPT_KEYWORDS,
                                                         tokens);

    D_TEST_REQUIRE( (count == 3u)                       &&
                    (tokens[0].kind == D_TOKEN_KW_INT)  &&
                    ((tokens[0].flags & D_TOKEN_FLAG_SPLICED) != 0u) );

    d_source_init(&source,
                  "in\\\nt v;",
                  strlen("in\\\nt v;"),
                  "t");

    struct dj_lexer* const lexer = d_lex_c_create(&source,
                                                  D_LEX_C23,
                                                  D_LEX_OPT_KEYWORDS);

    D_TEST_REQUIRE(lexer != NULL);
    (void)d_token_spell(lexer,
                        &tokens[0],
                        spelt,
                        sizeof(spelt));
    d_lex_destroy(lexer);
    D_TEST_REQUIRE(strcmp(spelt,
                          "int") == 0);

    return true;
}

/*
d_tests_syntax_lexer_c_recovery
  An error does not stop the scan.
  Tests the following:
  - past an unterminated literal, the scan resumes and finds `int`
  - the error goes to the sink once, from the lexer, spanning the literal
*/
bool
d_tests_syntax_lexer_c_recovery(void)
{
    struct dj_source           source = {0};
    struct dj_parse_diagnostic items[4];
    struct dj_parse_diag_sink  sink;
    struct dj_token            token  = {0};
    bool                       found  = false;

    d_source_init(&source,
                  "\"open\nint y;",
                  strlen("\"open\nint y;"),
                  "t");
    d_parse_diag_sink_init(&sink,
                           items,
                           4u,
                           NULL,
                           0u);

    struct dj_lexer* const lexer = d_lex_c_create(&source,
                                                  D_LEX_C23,
                                                  D_LEX_OPT_KEYWORDS);

    D_TEST_REQUIRE(lexer != NULL);
    d_lex_set_diagnostics(lexer,
                          &sink);

    // each token, looking for the keyword past the error
    while (d_lex_next(lexer,
                      &token))
    {
        found = found || (token.kind == D_TOKEN_KW_INT);
    }

    d_lex_destroy(lexer);
    D_TEST_REQUIRE( (found)                                            &&
                    (sink.count == 1u)                                 &&
                    (items[0].code == D_LEX_ERR_UNTERMINATED_LITERAL)  &&
                    (items[0].domain == D_PARSE_DIAG_DOMAIN_LEX)       &&
                    (items[0].span.offset == 0u)                       &&
                    (items[0].span.length == 5u) );

    return true;
}

/*
d_tests_syntax_lexer_c_directives
  Directive names and the macros directives name.
  Tests the following:
  - three directive names flagged, none of them resolved to a keyword, and
    `if` outside a directive still a keyword
  - the macros a directive defines or tests flagged, however spelled: a
    macro named `inline` is not the keyword
  - manual header mode still tracks directives
  - a comment before `#` does not stop it opening a directive, whether
    comments are reported or skipped
*/
bool
d_tests_syntax_lexer_c_directives(void)
{
    struct dj_token tokens[D_INTERNAL_LEXER_TOKENS];
    size_t          others = 0u;
    size_t          names  = d_internal_lexer_flagged(
                                 "#if X\n#else\n#endif\nif",
                                 D_LEX_OPT_KEYWORDS,
                                 D_TOKEN_FLAG_DIRECTIVE_NAME,
                                 &others);
    const size_t    count  = d_internal_lexer_tokens(
                                 "#if X\n#else\n#endif\nif",
                                 false,
                                 D_LEX_C23,
                                 D_LEX_OPT_KEYWORDS,
                                 tokens);

    D_TEST_REQUIRE( (names == 3u)                               &&
                    (others == 0u)                              &&
                    (count > 0u)                                &&
                    (tokens[count - 1u].kind == D_TOKEN_KW_IF)  &&
                    ((tokens[count - 1u].flags &
                      D_TOKEN_FLAG_IN_DIRECTIVE) == 0u) );

    names = d_internal_lexer_flagged(
                "#define inline 1\n#if defined(A) && defined B\n#endif",
                D_LEX_OPT_KEYWORDS,
                D_TOKEN_FLAG_MACRO_NAME,
                &others);
    D_TEST_REQUIRE( (names == 3u)  &&
                    (others == 0u) );

    names = d_internal_lexer_flagged("/* note */ #define X 1",
                                     D_LEX_OPT_KEYWORDS,
                                     D_TOKEN_FLAG_MACRO_NAME,
                                     &others);
    D_TEST_REQUIRE(names == 1u);

    names = d_internal_lexer_flagged("/* note */ #define X 1",
                                     D_LEX_OPT_KEYWORDS |
                                     D_LEX_OPT_EMIT_COMMENTS,
                                     D_TOKEN_FLAG_MACRO_NAME,
                                     &others);
    D_TEST_REQUIRE(names == 1u);

    struct dj_source source = {0};
    struct dj_token  token  = {0};

    d_source_init(&source,
                  "#include x",
                  strlen("#include x"),
                  "t");

    struct dj_lexer* const lexer = d_lex_c_create(&source,
                                                  D_LEX_C23,
                                                  D_LEX_OPT_MANUAL_HEADER);

    D_TEST_REQUIRE(lexer != NULL);
    (void)d_lex_next(lexer,
                     &token);

    const bool inside = d_lex_in_directive(lexer);

    d_lex_destroy(lexer);
    D_TEST_REQUIRE(inside);

    return true;
}

/*
d_tests_syntax_lexer_c_comments
  Comments' kinds and places.
  Tests the following:
  - seven comments, each a line or a block comment, documentation or not:
    three slashes, and a block opened with two stars, document; four
    slashes, and a banner of stars, do not
  - a reported comment is placed where it begins, not where it ends
*/
bool
d_tests_syntax_lexer_c_comments(void)
{
    static const uint32_t want[7] =
    {
        D_TOKEN_FLAG_COMMENT_LINE,
        D_TOKEN_FLAG_COMMENT_LINE | D_TOKEN_FLAG_COMMENT_DOC,
        D_TOKEN_FLAG_COMMENT_LINE,
        0u,
        D_TOKEN_FLAG_COMMENT_DOC,
        0u,
        0u
    };
    const uint32_t  mask  = D_TOKEN_FLAG_COMMENT_LINE |
                            D_TOKEN_FLAG_COMMENT_DOC;
    struct dj_token tokens[D_INTERNAL_LEXER_TOKENS];
    size_t          count = d_internal_lexer_tokens(
                                "// a\n/// b\n//// c\n/* d */\n/** e */\n"
                                "/*****/\n/**/",
                                false,
                                D_LEX_C23,
                                D_LEX_OPT_EMIT_COMMENTS,
                                tokens);
    bool            kinds = (count == 7u);

    // each comment's kind
    for (size_t at = 0u; ( (kinds) && (at < count) ); ++at)
    {
        kinds = ((tokens[at].flags & mask) == want[at]);
    }

    D_TEST_REQUIRE(kinds);

    count = d_internal_lexer_tokens("int a;\n/** doc */\n  // tail",
                                    false,
                                    D_LEX_C23,
                                    D_LEX_OPT_EMIT_COMMENTS,
                                    tokens);
    D_TEST_REQUIRE( (count == 5u)                        &&
                    (tokens[3].kind == D_TOKEN_COMMENT)  &&
                    (tokens[3].span.line == 2u)          &&
                    (tokens[3].span.column == 1u)        &&
                    (tokens[4].kind == D_TOKEN_COMMENT)  &&
                    (tokens[4].span.line == 3u)          &&
                    (tokens[4].span.column == 3u) );

    return true;
}


//==============================================================================
// 2.  C++
//==============================================================================

// dj_internal_cpp_kinds
//   constant: C++ texts and their kinds, by level.
static const struct dj_internal_kinds dj_internal_cpp_kinds[] =
{
    { "std::cout",              true, D_LEX_CPP98, 3u,
      { D_TOKEN_CPP_IDENTIFIER, D_TOKEN_CPP_SCOPE,
        D_TOKEN_CPP_IDENTIFIER } },
    { "p->*m",                  true, D_LEX_CPP98, 3u,
      { D_TOKEN_IDENTIFIER, D_TOKEN_ARROW_STAR, D_TOKEN_IDENTIFIER } },
    { "a<=>b",                  true, D_LEX_CPP20, 3u,
      { D_TOKEN_IDENTIFIER, D_TOKEN_COMPARE, D_TOKEN_IDENTIFIER } },
    { "a<=>b",                  true, D_LEX_CPP17, 4u,
      { D_TOKEN_IDENTIFIER, D_TOKEN_LESS_EQUAL, D_TOKEN_GREATER,
        D_TOKEN_IDENTIFIER } },
    { "a and b",                true, D_LEX_CPP23, 3u,
      { D_TOKEN_IDENTIFIER, D_TOKEN_AND, D_TOKEN_IDENTIFIER } },
    { "R\"(a\"b)\"",            true, D_LEX_CPP11, 1u,
      { D_TOKEN_RAW_STRING } },
    { "R\"xy(a)xz(b)xy\"",      true, D_LEX_CPP11, 1u,
      { D_TOKEN_RAW_STRING } },
    { "u8R\"(hi)\"",            true, D_LEX_CPP11, 1u,
      { D_TOKEN_RAW_STRING } },
    { "R\"(a)\"",               true, D_LEX_CPP98, 2u,
      { D_TOKEN_IDENTIFIER, D_TOKEN_STRING } },
    { "A<::B>",                 true, D_LEX_CPP23, 5u,
      { D_TOKEN_IDENTIFIER, D_TOKEN_LESS, D_TOKEN_SCOPE,
        D_TOKEN_IDENTIFIER, D_TOKEN_GREATER } },
    { "A<:::>",                 true, D_LEX_CPP23, 4u,
      { D_TOKEN_IDENTIFIER, D_TOKEN_BRACKET_OPEN, D_TOKEN_SCOPE,
        D_TOKEN_GREATER } },
    { "1'000'000",              true, D_LEX_CPP14, 1u,
      { D_TOKEN_NUMBER } },
    { "\"s\"sv",                true, D_LEX_CPP11, 1u,
      { D_TOKEN_STRING } },
    { "1_km",                   true, D_LEX_CPP11, 1u,
      { D_TOKEN_NUMBER } },
    { "class T;",               true, D_LEX_CPP23, 3u,
      { D_TOKEN_CPP_KW_CLASS, D_TOKEN_IDENTIFIER, D_TOKEN_SEMICOLON } }
};

/*
d_tests_syntax_lexer_cpp_kinds
  C++'s texts, by level.
  Tests the following:
  - the C++23 dialect validates
  - C++'s own punctuators, :: and ->*; <=> from C++20, and before it <=
    then >
  - `and` the && it spells
  - raw strings from C++11, whatever their delimiters; before C++11, R a
    name and a string
  - the <:: rule, and <: still a bracket where : or > follows the ::
  - separators from C++14; a user-defined suffix rides on its literal
  - `class` a keyword
*/
bool
d_tests_syntax_lexer_cpp_kinds(void)
{
    const char* reason = NULL;

    D_TEST_REQUIRE(d_lex_dialect_validate(d_lex_cpp_dialect(D_LEX_CPP23),
                                          &reason));

    return d_internal_lexer_kinds(dj_internal_cpp_kinds,
                                  D_ARRAY_COUNT(dj_internal_cpp_kinds));
}

/*
d_tests_syntax_lexer_cpp_alternatives
  Alternative tokens, and raw strings across lines.
  Tests the following:
  - with keywords resolved, `and` is && and flagged as an alternative
    spelling
  - without, `and` is a name, as translation phase 3 has it
  - a raw string spans a line, a backslash-newline inside it its text
*/
bool
d_tests_syntax_lexer_cpp_alternatives(void)
{
    struct dj_token tokens[D_INTERNAL_LEXER_TOKENS];
    size_t          count = d_internal_lexer_tokens("a and b",
                                                    true,
                                                    D_LEX_CPP23,
                                                    D_LEX_OPT_KEYWORDS,
                                                    tokens);

    D_TEST_REQUIRE( (count == 3u)                    &&
                    (tokens[1].kind == D_TOKEN_AND)  &&
                    ((tokens[1].flags & D_TOKEN_FLAG_DIGRAPH) != 0u) );

    count = d_internal_lexer_tokens("a and b",
                                    true,
                                    D_LEX_CPP23,
                                    D_LEX_OPT_NONE,
                                    tokens);
    D_TEST_REQUIRE( (count == 3u)  &&
                    (tokens[1].kind == D_TOKEN_IDENTIFIER) );

    count = d_internal_lexer_tokens("R\"(a\\\nb)\"",
                                    true,
                                    D_LEX_CPP11,
                                    D_LEX_OPT_KEYWORDS,
                                    tokens);
    D_TEST_REQUIRE( (count == 1u)                           &&
                    (tokens[0].kind == D_TOKEN_RAW_STRING)  &&
                    (tokens[0].span.length == 9u) );

    return true;
}

/*
d_tests_syntax_lexer_shared
  The kinds C and C++ share, and those each has alone.
  Tests the following:
  - a shared kind is one value in both; private kinds differ
  - `class` is C++'s alone, `restrict` C's, `int` shared
  - the same text in both languages: `class` a keyword in C++ only
*/
bool
d_tests_syntax_lexer_shared(void)
{
    struct dj_token tokens[D_INTERNAL_LEXER_TOKENS];
    const size_t    count = d_internal_lexer_tokens("class T;",
                                                    false,
                                                    D_LEX_C23,
                                                    D_LEX_OPT_KEYWORDS,
                                                    tokens);

    D_TEST_REQUIRE( (D_TOKEN_C_IDENTIFIER == D_TOKEN_CPP_IDENTIFIER)  &&
                    (D_TOKEN_C_KW_RESTRICT != D_TOKEN_CPP_KW_CLASS)   &&
                    (d_token_is_cpp_only(D_TOKEN_CPP_KW_CLASS))       &&
                    (d_token_is_c_only(D_TOKEN_C_KW_RESTRICT))        &&
                    (d_token_is_shared(D_TOKEN_KW_INT))               &&
                    (count == 3u)                                     &&
                    (tokens[0].kind == D_TOKEN_IDENTIFIER) );

    return true;
}

/*
d_tests_syntax_lexer_position
  Where a scanner stands, and what a reset clears; no test called these before.
  Tests the following:
  - the offset starts at zero and stands past each token read
  - an inclusion directive's name makes the next `<` open a header name
  - under D_LEX_OPT_MANUAL_HEADER only the caller's setting does, and a
    reset to an offset clears it, lexing resuming there
  - a NULL scanner stands at zero, with no header expected
*/
bool
d_tests_syntax_lexer_position(void)
{
    struct dj_source source = {0};
    struct dj_token  token  = {0};

    d_source_init(&source,
                  "#include <a.h>",
                  strlen("#include <a.h>"),
                  "t");

    struct dj_lexer* lexer = d_lex_c_create(&source,
                                            D_LEX_C23,
                                            0u);

    D_TEST_REQUIRE( (lexer != NULL)                 &&
                    (d_lex_offset(lexer) == 0u)     &&
                    (!d_lex_header_context(lexer))  &&
                    (d_lex_next(lexer,
                                &token))            &&
                    (d_lex_offset(lexer) == 1u)     &&
                    (d_lex_next(lexer,
                                &token))            &&
                    (d_lex_offset(lexer) == 8u)     &&
                    (d_lex_header_context(lexer))   &&
                    (d_lex_next(lexer,
                                &token))            &&
                    (token.kind == D_TOKEN_HEADER_NAME) );

    d_lex_destroy(lexer);
    d_source_init(&source,
                  "<a.h>",
                  strlen("<a.h>"),
                  "t");

    lexer = d_lex_c_create(&source,
                           D_LEX_C23,
                           D_LEX_OPT_MANUAL_HEADER);

    D_TEST_REQUIRE( (lexer != NULL)               &&
                    (d_lex_next(lexer,
                                &token))          &&
                    (token.kind == D_TOKEN_LESS)  &&
                    (d_lex_offset(lexer) == 1u) );

    d_lex_reset(lexer,
                0u);
    d_lex_set_header_context(lexer,
                             true);

    const bool expected = d_lex_header_context(lexer);
    const bool header   = ( (d_lex_next(lexer,
                                        &token))                 &&
                            (token.kind == D_TOKEN_HEADER_NAME)  &&
                            (token.span.length == 5u) );

    d_lex_set_header_context(lexer,
                             true);
    d_lex_reset(lexer,
                0u);

    const bool cleared = ( (!d_lex_header_context(lexer))  &&
                           (d_lex_offset(lexer) == 0u)     &&
                           (d_lex_next(lexer,
                                       &token))            &&
                           (token.kind == D_TOKEN_LESS) );

    d_lex_destroy(lexer);
    d_lex_reset(NULL,
                0u);
    d_lex_set_header_context(NULL,
                             true);
    D_TEST_REQUIRE( (expected)                  &&
                    (header)                    &&
                    (cleared)                   &&
                    (d_lex_offset(NULL) == 0u)  &&
                    (!d_lex_header_context(NULL)) );

    return true;
}

/*
d_tests_syntax_lexer_labels
  What each kind's row says of it; no test read these before.
  Tests the following:
  - a punctuator and a keyword have their spellings, and a class none
  - a class has its label, and a punctuator none
  - the keyword predicate holds for a keyword of either language only
  - the literal predicate holds for the four literal classes, the raw string
    in C++'s range among them, and for nothing else
  - a kind no table has has neither spelling nor label
*/
bool
d_tests_syntax_lexer_labels(void)
{
    D_TEST_REQUIRE( (strcmp(d_token_spelling(D_TOKEN_ELLIPSIS),
                            "...") == 0)                            &&
                    (strcmp(d_token_spelling(D_TOKEN_KW_RETURN),
                            "return") == 0)                         &&
                    (strcmp(d_token_spelling(D_TOKEN_SCOPE),
                            "::") == 0)                             &&
                    (d_token_spelling(D_TOKEN_IDENTIFIER) == NULL)  &&
                    (strcmp(d_token_class_label(D_TOKEN_IDENTIFIER),
                            "identifier") == 0)                     &&
                    (strcmp(d_token_class_label(D_TOKEN_RAW_STRING),
                            "raw-string-literal") == 0)             &&
                    (d_token_class_label(D_TOKEN_ELLIPSIS) == NULL) );

    D_TEST_REQUIRE( (d_token_is_keyword(D_TOKEN_KW_RETURN))    &&
                    (d_token_is_keyword(D_TOKEN_KW_RESTRICT))  &&
                    (d_token_is_keyword(D_TOKEN_KW_CLASS))     &&
                    (!d_token_is_keyword(D_TOKEN_IDENTIFIER))  &&
                    (!d_token_is_keyword(D_TOKEN_SCOPE)) );

    D_TEST_REQUIRE( (d_token_is_literal(D_TOKEN_NUMBER))        &&
                    (d_token_is_literal(D_TOKEN_CHARACTER))     &&
                    (d_token_is_literal(D_TOKEN_STRING))        &&
                    (d_token_is_literal(D_TOKEN_RAW_STRING))    &&
                    (!d_token_is_literal(D_TOKEN_HEADER_NAME))  &&
                    (!d_token_is_literal(D_TOKEN_IDENTIFIER)) );

    D_TEST_REQUIRE( (d_token_spelling(-1) == NULL)                    &&
                    (d_token_class_label(-1) == NULL)                 &&
                    (d_token_spelling(D_TOKEN_SHARED_COUNT) == NULL)  &&
                    (!d_token_is_keyword(D_TOKEN_CPP_FIRST - 1)) );

    return true;
}
