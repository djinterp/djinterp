/*******************************************************************************
* djinterp [parse.syntax]                                     syntax_tests_lex.c
*
* Parse's syntax suite, block "lex": three readings of the scanner the items
* stand on, each as Clang reads the text: C23's `::`; a comment that a line
* splice comes before; and a raw string's line endings, each one newline in
* the literal, whatever the checkout.
*
*
* path:      /tests/djinterp/modules/parse/c/syntax/syntax_tests_lex.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.18
*******************************************************************************/
#include "./syntax_tests.h"  // corresponding header


// D_TESTS_SYNTAX_LEX_MOST
//   constant: the most tokens a text here lexes into.
#define D_TESTS_SYNTAX_LEX_MOST  32u

/**
 * @brief Lexes a text as C at a level, comments kept, into an array; the count.
 *
 * @param[in]  _text   the text, terminated.
 * @param[in]  _level  a `D_LEX_C*` level; zero selects the newest.
 * @param[out] _out    receives the tokens; room for as many as the text can
 *                     make.
 * @return how many tokens it received.
 */
static size_t
d_tests_syntax_lex_kinds(
    const char*      _text,
    unsigned         _level,
    struct dj_token* _out
)
{
    struct dj_source source = {0};

    d_source_init(&source,
                  _text,
                  strlen(_text),
                  "t.c");

    struct dj_lexer* lexer = d_lex_c_create(&source,
                                            _level,
                                            D_LEX_OPT_EMIT_COMMENTS |
                                            D_LEX_OPT_KEYWORDS);

    const size_t count = (lexer) ? d_lex_tokenize(lexer,
                                                  _out,
                                                  D_TESTS_SYNTAX_LEX_MOST)
                                 : 0u;
    d_lex_destroy(lexer);

    return count;
}

/**
 * @brief Lexes a text as C++ at the newest level and decodes its first raw
 *        string literal.
 *
 * @param[in]  _text  the text, terminated.
 * @param[out] _out   receives the decoded literal.
 * @return true where the text held a raw string, decoded.
 */
static
bool
d_internal_raw_literal(
    const char*            _text,
    struct dj_lex_literal* _out
)
{
    struct dj_source source = {0};

    d_source_init(&source,
                  _text,
                  strlen(_text),
                  "t.cpp");

    struct dj_lexer* const lexer = d_lex_cpp_create(&source,
                                                    0u,
                                                    0u);

    // no scanner: nothing to decode
    if (lexer == NULL)
    {
        return false;
    }

    struct dj_token token = {0};
    bool            found = false;

    // each token, to the first raw string
    while ( (!found)  &&
            (d_lex_next(lexer,
                        &token)) )
    {
        // the raw string, decoded
        if (token.kind == D_TOKEN_RAW_STRING)
        {
            found = d_lex_literal_decode_token(lexer,
                                               NULL,
                                               &token,
                                               NULL,
                                               _out);
        }
    }

    d_lex_destroy(lexer);

    return found;
}

/*
d_tests_syntax_lex_scope
  C23's `::`, a punctuator for an attribute's prefix.
  Tests the following:
  - from C23, `[[gnu::unused]]` holds one `::`, the kind C++ reads it as
  - before C23, the same text holds two colons
  - `<::` before C23 is a digraph `<:` and a colon, and C23 keeps that
*/
bool
d_tests_syntax_lex_scope(void)
{
    struct dj_token tokens[D_TESTS_SYNTAX_LEX_MOST] = {0};

    size_t n = d_tests_syntax_lex_kinds("[[gnu::unused]] int a;",
                                        D_LEX_C23,
                                        tokens);
    D_TEST_REQUIRE( (n == 10u)                         &&
                    (tokens[3].kind == D_TOKEN_SCOPE)  &&
                    (tokens[3].span.offset == 5u)      &&
                    (tokens[3].span.length == 2u)      &&
                    (tokens[4].kind == D_TOKEN_IDENTIFIER) );

    n = d_tests_syntax_lex_kinds("[[gnu::unused]] int a;",
                                 D_LEX_C17,
                                 tokens);
    D_TEST_REQUIRE( (n == 11u)                         &&
                    (tokens[3].kind == D_TOKEN_COLON)  &&
                    (tokens[4].kind == D_TOKEN_COLON)  &&
                    (tokens[4].span.offset == 6u) );

    n = d_tests_syntax_lex_kinds("a<::b",
                                 D_LEX_C23,
                                 tokens);
    D_TEST_REQUIRE( (n == 4u)                                 &&
                    (tokens[1].kind == D_TOKEN_BRACKET_OPEN)  &&
                    (tokens[2].kind == D_TOKEN_COLON) );

    return true;
}

/*
d_tests_syntax_lex_splice
  A comment that a line splice comes before, or holds.
  Tests the following:
  - the comment begins where the splice does, as Clang's raw lexer reads it,
    and is flagged spliced, so a reader of its bytes takes the splice out
  - a comment with a splice inside it is flagged too; one with none is not
  - the token after such a comment begins at its own first character
*/
bool
d_tests_syntax_lex_splice(void)
{
    struct dj_token tokens[D_TESTS_SYNTAX_LEX_MOST] = {0};

    size_t n = d_tests_syntax_lex_kinds("int a;\n  \\\n/* c */ int b;",
                                        0u,
                                        tokens);
    D_TEST_REQUIRE( (n == 7u)                                         &&
                    (tokens[3].kind == D_TOKEN_COMMENT)               &&
                    (tokens[3].span.offset == 9u)                     &&
                    (tokens[3].span.line == 2u)                       &&
                    (tokens[3].span.column == 3u)                     &&
                    ((tokens[3].flags & D_TOKEN_FLAG_SPLICED) != 0u)  &&
                    (tokens[4].kind == D_TOKEN_KW_INT)                &&
                    (tokens[4].span.offset == 19u)                    &&
                    ((tokens[4].flags & D_TOKEN_FLAG_SPLICED) == 0u) );

    n = d_tests_syntax_lex_kinds("/* x \\\ny */ /* z */ \\\n// w\n",
                                 0u,
                                 tokens);
    D_TEST_REQUIRE( (n == 3u)                                         &&
                    ((tokens[0].flags & D_TOKEN_FLAG_SPLICED) != 0u)  &&
                    ((tokens[1].flags & D_TOKEN_FLAG_SPLICED) == 0u)  &&
                    (tokens[2].kind == D_TOKEN_COMMENT)               &&
                    (tokens[2].span.offset == 20u)                    &&
                    ((tokens[2].flags & D_TOKEN_FLAG_SPLICED) != 0u) );

    return true;
}

/*
d_tests_syntax_lex_raw
  A raw string's line endings, as its literal holds them.
  Tests the following:
  - a raw string whose lines end LF, CR LF or CR holds as many characters
    each way: a line ending is one newline in the literal ([lex.string]), as
    Clang reads it, so a Windows checkout counts what a Unix one does
  - a line splice inside one stays, its backslash a character and its line
    ending one newline, either ending
*/
bool
d_tests_syntax_lex_raw(void)
{
    struct dj_lex_literal lf   = {0};
    struct dj_lex_literal crlf = {0};
    struct dj_lex_literal cr   = {0};

    D_TEST_REQUIRE(d_internal_raw_literal("a = R\"j({\n  1\n})j\";\n",
                                          &lf));
    D_TEST_REQUIRE(d_internal_raw_literal("a = R\"j({\r\n  1\r\n})j\";\r\n",
                                          &crlf));
    D_TEST_REQUIRE(d_internal_raw_literal("a = R\"j({\r  1\r})j\";\r",
                                          &cr));
    D_TEST_REQUIRE( (lf.characters == 7u)    &&
                    (crlf.characters == 7u)  &&
                    (cr.characters == 7u)    &&
                    ((crlf.flags & D_LEX_LITERAL_FLAG_RAW) != 0u) );

    // a splice inside: kept, its line ending one newline
    D_TEST_REQUIRE(d_internal_raw_literal("b = R\"x(a\\\nb)x\";\n",
                                          &lf));
    D_TEST_REQUIRE(d_internal_raw_literal("b = R\"x(a\\\r\nb)x\";\r\n",
                                          &crlf));
    D_TEST_REQUIRE( (lf.characters == 4u)  &&
                    (crlf.characters == 4u) );

    return true;
}
