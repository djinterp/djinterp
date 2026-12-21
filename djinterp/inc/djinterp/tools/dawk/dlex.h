/*******************************************************************************
* djinterp [tools]                                                        dlex.h
*
*   Tokeniser for POSIX awk.
*     Two rules here are not obvious from the grammar. A slash begins a regular
* expression where an operand is expected and divides where an operator is,
* which the scanner decides from the previous token rather than from context
* supplied by the parser. And a newline terminates a statement except after the
* tokens that cannot end one, which the scanner swallows so the parser never
* sees them.
*     A scan that stops says what stopped it, and whether the text ran out
* first (d_awk_lexer_fault): a string or a regular expression the text ends
* inside is one more text could finish, and one a newline ends is not.
*
* HOW TO USE
* ----------
*     struct dj_awk_lexer* lexer = d_awk_lexer_new(source, length, "prog");
*     struct dj_awk_token  token;
*
*     while (d_awk_lexer_next(lexer, &token))
*     {
*         ... token.kind, token.text and token.length, at token.line and
*             token.column ...
*     }
*
*     if (d_awk_lexer_error(lexer))
*     {
*         ... at d_awk_lexer_line and d_awk_lexer_column ...
*     }
*
*     d_awk_lexer_free(lexer);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It needs only the C library.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/dlex.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Token kinds
         1.  dj_awk_token_kind
    2.  Token and scanner
         1.  dj_awk_token
         2.  dj_awk_lexer
    3.  Errors
         1.  dj_awk_lex_error
2.  OPERATIONS
    ----------
    1.  Scanning
    2.  Diagnostics
    3.  String escapes
*/

#ifndef DJINTERP_TOOLS_DAWK_DLEX_H
#define DJINTERP_TOOLS_DAWK_DLEX_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t

#ifdef __cplusplus
extern "C"
{
#endif  // __cplusplus


//==============================================================================
// 1.  TYPES
//==============================================================================
// the token kinds, one token, and the scanner that produces them.

// 1.1    Token kinds
//------------------------------------------------------------------------------
// 1.1.1
// dj_awk_token_kind
//   enum: the lexical classes of POSIX awk.  Compound assignment and the
//   two-character operators are distinct kinds so the parser never re-reads
//   text.
enum dj_awk_token_kind
{
    D_AWK_TOK_EOF = 0,
    D_AWK_TOK_NEWLINE,
    D_AWK_TOK_NUMBER,
    D_AWK_TOK_STRING,
    D_AWK_TOK_ERE,
    D_AWK_TOK_NAME,
    D_AWK_TOK_FUNC_NAME,     // a NAME immediately followed by '('
    D_AWK_TOK_BUILTIN,
    // keywords
    D_AWK_TOK_BEGIN,
    D_AWK_TOK_END,
    D_AWK_TOK_FUNCTION,
    D_AWK_TOK_IF,
    D_AWK_TOK_ELSE,
    D_AWK_TOK_WHILE,
    D_AWK_TOK_FOR,
    D_AWK_TOK_DO,
    D_AWK_TOK_BREAK,
    D_AWK_TOK_CONTINUE,
    D_AWK_TOK_NEXT,
    D_AWK_TOK_NEXTFILE,
    D_AWK_TOK_EXIT,
    D_AWK_TOK_RETURN,
    D_AWK_TOK_DELETE,
    D_AWK_TOK_IN,
    D_AWK_TOK_PRINT,
    D_AWK_TOK_PRINTF,
    D_AWK_TOK_GETLINE,
    // punctuation
    D_AWK_TOK_LBRACE,
    D_AWK_TOK_RBRACE,
    D_AWK_TOK_LPAREN,
    D_AWK_TOK_RPAREN,
    D_AWK_TOK_LBRACKET,
    D_AWK_TOK_RBRACKET,
    D_AWK_TOK_SEMI,
    D_AWK_TOK_COMMA,
    D_AWK_TOK_QUESTION,
    D_AWK_TOK_COLON,
    D_AWK_TOK_DOLLAR,
    // operators
    D_AWK_TOK_ASSIGN,
    D_AWK_TOK_ADD_ASSIGN,
    D_AWK_TOK_SUB_ASSIGN,
    D_AWK_TOK_MUL_ASSIGN,
    D_AWK_TOK_DIV_ASSIGN,
    D_AWK_TOK_MOD_ASSIGN,
    D_AWK_TOK_POW_ASSIGN,
    D_AWK_TOK_OR,
    D_AWK_TOK_AND,
    D_AWK_TOK_NOT,
    D_AWK_TOK_MATCH,
    D_AWK_TOK_NOMATCH,
    D_AWK_TOK_EQ,
    D_AWK_TOK_NE,
    D_AWK_TOK_LT,
    D_AWK_TOK_LE,
    D_AWK_TOK_GT,
    D_AWK_TOK_GE,
    D_AWK_TOK_PLUS,
    D_AWK_TOK_MINUS,
    D_AWK_TOK_STAR,
    D_AWK_TOK_SLASH,
    D_AWK_TOK_PERCENT,
    D_AWK_TOK_CARET,
    D_AWK_TOK_INCR,
    D_AWK_TOK_DECR,
    D_AWK_TOK_APPEND,        // '>>'
    D_AWK_TOK_PIPE
};

// 1.2    Token and scanner
//------------------------------------------------------------------------------
// 1.2.1
// dj_awk_token
//   struct: one token.  `text` points into a buffer owned by the lexer for a
//   NAME, STRING or ERE, and is already unescaped for a STRING.
struct dj_awk_token
{
    enum dj_awk_token_kind kind;
    const char*            text;
    size_t                 length;
    double                 number;
    size_t                 line;
    size_t                 column;
};

// 1.2.2
// dj_awk_lexer
//   struct: scanner state.  Layout is private.
struct dj_awk_lexer;

// 1.3    Errors
//------------------------------------------------------------------------------
// 1.3.1
// dj_awk_lex_error
//   enum: what stopped a scan, as d_awk_lexer_fault gives it.
enum dj_awk_lex_error
{
    D_AWK_LEX_OK = 0,  // nothing: no diagnostic was recorded
    D_AWK_LEX_STRING,  // a string literal not closed
    D_AWK_LEX_REGEX,   // a regular expression not closed
    D_AWK_LEX_ESCAPE,  // a backslash with nothing after it, in either
    D_AWK_LEX_BYTE,    // a byte that begins no token
    D_AWK_LEX_MEMORY   // memory ran out
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Scanning
//------------------------------------------------------------------------------
/**
 * @brief Creates a scanner over a program's source text.
 *
 * @param[in] _source  the program text.
 * @param[in] _length  its length in bytes.
 * @param[in] _origin  the name used in diagnostics; may be NULL.
 * @return The scanner, or NULL on failure.
 */
struct dj_awk_lexer*
d_awk_lexer_new(
    const char* _source,
    size_t      _length,
    const char* _origin
);

/**
 * @brief Releases a scanner.
 *
 * @param[in,out] _lexer  the scanner to release; may be NULL.
 */
void
d_awk_lexer_free(
    struct dj_awk_lexer* _lexer
);

/**
 * @brief Produces the next token.
 *
 * @note A newline is suppressed after any token that cannot end a statement -
 *       an opening brace, a comma, `&&`, `||`, `do`, `else`, a semicolon and
 *       the statement-introducing keywords - so the parser never sees a
 *       terminator where the grammar does not allow one.
 *
 * @param[in,out] _lexer      the scanner.
 * @param[out]    _out_token  receives the token.
 * @return true if a token was produced; false at end of input or on error.
 */
bool
d_awk_lexer_next(
    struct dj_awk_lexer* _lexer,
    struct dj_awk_token* _out_token
);

// 2.2    Diagnostics
//------------------------------------------------------------------------------
/**
 * @brief The first diagnostic recorded, if any.
 *
 * @param[in] _lexer  the scanner.
 * @return The diagnostic, or NULL when none was recorded.
 */
const char*
d_awk_lexer_error(
    const struct dj_awk_lexer* _lexer
);

/**
 * @brief What stopped the scan, and whether the text ran out first.
 *
 * @note The text ran out first when it ends inside a string, a regular
 *       expression or an escape, or with a backslash that a newline after it
 *       would make a continuation: more text could let the scan go on. A
 *       string or a regular expression a newline ends is no such error, as
 *       awk has it, whatever follows; nor is any other.
 *
 * @param[in]  _lexer           the scanner.
 * @param[out] _out_incomplete  receives whether the text ran out first;
 *                              false when nothing was recorded. May be NULL.
 * @return what stopped the scan; D_AWK_LEX_OK when no diagnostic was
 *         recorded, the end of the text included.
 */
enum dj_awk_lex_error
d_awk_lexer_fault(
    const struct dj_awk_lexer* _lexer,
    bool*                      _out_incomplete
);

/**
 * @brief The current line number.
 *
 * @param[in] _lexer  the scanner.
 * @return The line number, counting from one.
 */
size_t
d_awk_lexer_line(
    const struct dj_awk_lexer* _lexer
);

/**
 * @brief The current column number.
 *
 * @param[in] _lexer  the scanner.
 * @return The column number, counting from one.
 */
size_t
d_awk_lexer_column(
    const struct dj_awk_lexer* _lexer
);

/**
 * @brief A stable name for a token kind, for diagnostics.
 *
 * @param[in] _kind  the kind to name.
 * @return The name, owned by the library.
 */
const char*
d_awk_token_name(
    enum dj_awk_token_kind _kind
);

// 2.3    String escapes
//------------------------------------------------------------------------------
/**
 * @brief Decodes awk's string escapes, as a STRING token's text is decoded.
 *
 * @note A backslash before a newline, or before a CR LF, is a line
 *       continuation and decodes to nothing; a backslash ending the text is
 *       kept as it is.
 *
 * @param[in]  _text    the text to decode; need not be terminated.
 * @param[in]  _length  the number of bytes of `_text` to decode.
 * @param[out] _out     receives the decoded bytes, unterminated; it must hold
 *                      `_length` bytes, since decoding never lengthens.
 * @return the number of bytes written to `_out`.
 */
size_t
d_awk_unescape(
    const char* _text,
    size_t      _length,
    char*       _out
);

#ifdef __cplusplus
}
#endif  // __cplusplus


#endif  // DJINTERP_TOOLS_DAWK_DLEX_H
