/*******************************************************************************
* djinterp [tools]                                                     dtokens.c
*
* A file's tokens as the fixer reads them, and the fixer's two safety checks:
* definitions for dtokens.h.
*   The checks replace tools/same_tokens.py and tools/moved_lines.py, which
* lexed with Clang; they lex with parse's lexer instead, as dcheck's rules
* read, and the Clang cross-check (d_tokens_agree, and the test that runs
* it) keeps the second opinion as a test of the lexer (dawk's decision 45a).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/dtokens.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.19
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dtokens.h"  // corresponding header
// std
#include <ctype.h>   // isalpha, isspace, isupper, islower
#include <stdarg.h>  // va_list
#include <stdlib.h>  // malloc, realloc, free, strtoul
#include <string.h>  // memchr, memcmp, memcpy, strcmp, strlen, strncmp
// djinterp
#include "../../../../inc/djinterp/modules/parse/c/lang/c/lex_c.h"      // C
#include "../../../../inc/djinterp/modules/parse/c/lang/cpp/lex_cpp.h"  // C++
#include "../../../../inc/djinterp/modules/parse/c/lex/lex_scan.h"      // lexer
#include "../../../../inc/djinterp/tools/dawk/ext/check/dext_cpp.h"     // C++?
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  READING
//==============================================================================

/**
 * @brief Reads a whole file.
 *
 * @param[in]  _path    the path.
 * @param[out] _length  receives the file's length.
 * @return the text, for the caller to free; NULL when it cannot be read.
 */
static
char*
d_internal_tokens_slurp(
    const char* _path,
    size_t*     _length
)
{
    FILE* const in = fopen(_path,
                           "rb");

    // a file that will not open
    if (!in)
    {
        return NULL;
    }

    size_t used     = 0u;
    size_t capacity = 4096u;
    char*  text     = malloc(capacity);

    // chunk by chunk, to the end of the file
    while (text)
    {
        // a full buffer grows first
        if (used == capacity)
        {
            char* const grown = realloc(text,
                                        capacity * 2u);

            // no room to grow
            if (!grown)
            {
                free(text);
                text = NULL;

                break;
            }

            text      = grown;
            capacity *= 2u;
        }

        const size_t got = fread(text + used,
                                 1u,
                                 capacity - used,
                                 in);

        used += got;

        // the end of the file
        if (got == 0u)
        {
            break;
        }
    }

    (void)fclose(in);
    *_length = used;

    return text;
}

/*
d_tokens_read
  The fixer's extensions lex with keywords resolved and comments kept, at the
newest level of the language; so does this.
*/
bool
d_tokens_read(
    struct dj_tokens_file* _file,
    const char*            _path,
    FILE*                  _report
)
{
    memset(_file,
           0,
           sizeof(*_file));
    _file->path = _path;
    _file->cpp  = d_ext_cpp_accepts(_path);
    _file->text = d_internal_tokens_slurp(_path,
                                          &_file->length);

    // a file that cannot be read
    if (!_file->text)
    {
        if (_report)
        {
            (void)fprintf(_report,
                          "%s: cannot read\n",
                          _path);
        }

        return false;
    }

    d_source_init(&_file->source,
                  _file->text,
                  _file->length,
                  _path);
    (void)d_source_skip_bom(&_file->source);

    const struct dj_lex_dialect* const dialect  =
        (_file->cpp) ? d_lex_cpp_dialect(d_lex_cpp_default_level())
                     : d_lex_c_dialect(d_lex_c_default_level());
    struct dj_lexer* const             lexer    =
        d_lex_create(&_file->source,
                     dialect,
                     D_LEX_OPT_KEYWORDS | D_LEX_OPT_EMIT_COMMENTS);
    size_t                             capacity = 0u;
    bool                               ok       = (lexer != NULL);

    // token by token, to the end
    while (ok)
    {
        // a full array grows first
        if (_file->count == capacity)
        {
            const size_t           more  = (capacity) ? capacity * 2u : 1024u;
            struct dj_token* const grown =
                realloc(_file->tokens,
                        more * sizeof(struct dj_token));

            ok = (grown != NULL);

            if (!ok)
            {
                break;
            }

            _file->tokens = grown;
            capacity      = more;
        }

        // the lexer has given its last token
        if (!d_lex_next(lexer,
                        &_file->tokens[_file->count]))
        {
            break;
        }

        ++_file->count;
    }

    d_lex_destroy(lexer);

    // a failure is reported, when a report is wanted
    if ( (!ok)     &&
         (_report) )
    {
        (void)fprintf(_report,
                      "%s: out of memory\n",
                      _path);
    }

    // a failure leaves nothing behind
    if (!ok)
    {
        d_tokens_free(_file);
    }

    return ok;
}

/*
d_tokens_free
  Everything d_tokens_read made.
*/
void
d_tokens_free(
    struct dj_tokens_file* _file
)
{
    // no file, nothing to free
    if (!_file)
    {
        return;
    }

    free(_file->text);
    free(_file->tokens);
    memset(_file,
           0,
           sizeof(*_file));

    return;
}


//==============================================================================
// 2.  NAMES
//==============================================================================

// dj_internal_tokens_punctuators
//   table: each punctuator's primary spelling, and Clang's name for it.
static const struct
{
    const char* spelling;
    const char* name;
} dj_internal_tokens_punctuators[] =
{
    { "{",   "l_brace" },             { "}",   "r_brace" },
    { "[",   "l_square" },            { "]",   "r_square" },
    { "(",   "l_paren" },             { ")",   "r_paren" },
    { ";",   "semi" },                { ":",   "colon" },
    { "...", "ellipsis" },            { "?",   "question" },
    { ".",   "period" },              { "->",  "arrow" },
    { "~",   "tilde" },               { "!",   "exclaim" },
    { "+",   "plus" },                { "-",   "minus" },
    { "*",   "star" },                { "/",   "slash" },
    { "%",   "percent" },             { "^",   "caret" },
    { "&",   "amp" },                 { "|",   "pipe" },
    { "=",   "equal" },               { "+=",  "plusequal" },
    { "-=",  "minusequal" },          { "*=",  "starequal" },
    { "/=",  "slashequal" },          { "%=",  "percentequal" },
    { "^=",  "caretequal" },          { "&=",  "ampequal" },
    { "|=",  "pipeequal" },           { "==",  "equalequal" },
    { "!=",  "exclaimequal" },        { "<",   "less" },
    { ">",   "greater" },             { "<=",  "lessequal" },
    { ">=",  "greaterequal" },        { "&&",  "ampamp" },
    { "||",  "pipepipe" },            { "<<",  "lessless" },
    { ">>",  "greatergreater" },      { "<<=", "lesslessequal" },
    { ">>=", "greatergreaterequal" }, { "++",  "plusplus" },
    { "--",  "minusminus" },          { ",",   "comma" },
    { "#",   "hash" },                { "##",  "hashhash" },
    { "::",  "coloncolon" },          { ".*",  "periodstar" },
    { "->*", "arrowstar" },           { "<=>", "spaceship" }
};

/**
 * @brief A character or string literal's name, by its encoding prefix: L wide,
 *        u8 UTF-8, u UTF-16, U UTF-32; a raw string's R after the prefix
 *        changes nothing.
 *
 * @param[in] _text    the text.
 * @param[in] _string  whether it is a string literal; a character constant
 *                     otherwise.
 * @return the name, as Clang's dump spells it.
 */
static
const char*
d_internal_tokens_literal(
    const char* _text,
    bool        _string
)
{
    // the prefix names the literal's kind, as Clang does
    if (_text[0] == 'L')
    {
        return (_string) ? "wide_string_literal" : "wide_char_constant";
    }

    if ( (_text[0] == 'u') &&
         (_text[1] == '8') )
    {
        return (_string) ? "utf8_string_literal" : "utf8_char_constant";
    }

    if (_text[0] == 'u')
    {
        return (_string) ? "utf16_string_literal" : "utf16_char_constant";
    }

    if (_text[0] == 'U')
    {
        return (_string) ? "utf32_string_literal" : "utf32_char_constant";
    }

    return (_string) ? "string_literal" : "char_constant";
}

/*
d_tokens_clang_name
  Classes by their kind, keywords as identifiers (the raw lexer resolves
none), punctuators by their primary spelling: a digraph is the kind it
spells, as Clang's raw lexer has it. C++'s alternative tokens spelled in
letters (`and`, `not_eq`, ...) are identifiers to the raw lexer, which leaves
them to the preprocessor, and so are named here.
*/
const char*
d_tokens_clang_name(
    const struct dj_tokens_file* _file,
    const struct dj_token*       _token
)
{
    const int         kind = _token->kind;
    const char* const text = _file->source.text + _token->span.offset;

    // Clang's raw lexer calls identifiers and keywords alike raw_identifier
    if ( (kind == D_TOKEN_IDENTIFIER) ||
         (d_token_is_keyword(kind)) )
    {
        return "raw_identifier";
    }

    // the other kinds, by Clang's names
    switch (kind)
    {
        case D_TOKEN_NUMBER:
            return "numeric_constant";
        case D_TOKEN_CHARACTER:
            return d_internal_tokens_literal(text,
                                             false);
        case D_TOKEN_STRING:
        case D_TOKEN_RAW_STRING:
            return d_internal_tokens_literal(text,
                                             true);
        case D_TOKEN_HEADER_NAME:
            return (text[0] == '"') ? "string_literal" : "header_name";
        case D_TOKEN_COMMENT:
            return "comment";
        default:
            break;
    }

    const char* const spelling = d_token_spelling(kind);

    // an operator spelled in letters is an identifier to Clang
    if ( (d_token_is_punctuator(kind)) &&
         (isalpha((unsigned char)text[0])) )
    {
        return "raw_identifier";
    }

    // the punctuator's spelling, in Clang's table
    for (size_t at = 0u;
         ( (spelling)                                        &&
           (at < (sizeof(dj_internal_tokens_punctuators) /
                  sizeof(dj_internal_tokens_punctuators[0]))) );
         ++at)
    {
        if (strcmp(dj_internal_tokens_punctuators[at].spelling,
                   spelling) == 0)
        {
            return dj_internal_tokens_punctuators[at].name;
        }
    }

    return "unknown";
}

/**
 * @brief A token's spelling with its line splices taken out, into `_buffer`:
 *        what the compiler reads.
 *
 * @param[in]  _file    the file.
 * @param[in]  _token   the token.
 * @param[out] _buffer  receives the spelling, terminated.
 * @param[in]  _size    the size of `_buffer`.
 * @return `_buffer`.
 *
 * Cut short at the buffer's end, which only a spelling longer than any line
 * could reach.
 */
static
const char*
d_internal_tokens_text(
    const struct dj_tokens_file* _file,
    const struct dj_token*       _token,
    char*                        _buffer,
    size_t                       _size
)
{
    const char* const text   = _file->source.text + _token->span.offset;
    const size_t      length = _token->span.length;
    size_t            used   = 0u;

    // the token's text, its line splices taken out
    for (size_t at = 0u;
         ( (at < length)       &&
           (used + 1u < _size) );
         ++at)
    {
        // a backslash before a line end is a splice
        if (text[at] == '\\')
        {
            size_t next = at + 1u;

            // CR LF, as well as LF
            if ( (next < length)      &&
                 (text[next] == '\r') )
            {
                ++next;
            }

            if ( (next < length)      &&
                 (text[next] == '\n') )
            {
                at = next;

                continue;
            }
        }

        _buffer[used++] = text[at];
    }

    _buffer[used] = '\0';

    return _buffer;
}

/**
 * @brief Whether a token's spelling, its line splices taken out, is `_text`, of
 *        `_length` bytes: d_internal_tokens_text without a buffer to fill, for
 *        a spelling of any length.
 *
 * @param[in] _file    the file.
 * @param[in] _token   the token.
 * @param[in] _text    the text.
 * @param[in] _length  the length of `_text`, in bytes.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_tokens_text_is(
    const struct dj_tokens_file* _file,
    const struct dj_token*       _token,
    const char*                  _text,
    size_t                       _length
)
{
    const char* const text   = _file->source.text + _token->span.offset;
    const size_t      length = _token->span.length;
    size_t            used   = 0u;

    // the text against the spelling, splices aside
    for (size_t at = 0u; at < length; ++at)
    {
        if (text[at] == '\\')
        {
            size_t next = at + 1u;

            if ( (next < length)      &&
                 (text[next] == '\r') )
            {
                ++next;
            }

            if ( (next < length)      &&
                 (text[next] == '\n') )
            {
                at = next;

                continue;
            }
        }

        // a character that differs, or a spelling too short
        if ( (used == _length)         ||
             (_text[used] != text[at]) )
        {
            return false;
        }

        ++used;
    }

    return (used == _length);
}

/**
 * @brief Whether two tokens are spelled the same once their line splices are
 *        taken out, at any length.
 *
 * @param[in] _a_file  the one file.
 * @param[in] _a       its token.
 * @param[in] _b_file  the other file.
 * @param[in] _b       its token.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_tokens_same_text(
    const struct dj_tokens_file* _a_file,
    const struct dj_token*       _a,
    const struct dj_tokens_file* _b_file,
    const struct dj_token*       _b
)
{
    char* const clean = malloc((size_t)_b->span.length + 1u);

    // a text with splices compares by its clean form
    if (!clean)
    {
        return false;
    }

    (void)d_internal_tokens_text(_b_file,
                                 _b,
                                 clean,
                                 (size_t)_b->span.length + 1u);

    const bool same = d_internal_tokens_text_is(_a_file,
                                                _a,
                                                clean,
                                                strlen(clean));

    free(clean);

    return same;
}

/**
 * @brief A token's column counted in bytes, as Clang counts it; the lexer
 *        counts code points, as the style guide measures a line.
 *
 * @param[in] _file   the file.
 * @param[in] _token  the token.
 * @return the column, counted from 1.
 *
 * On the first line, a byte-order mark the source skipped counts too.
 */
static
uint32_t
d_internal_tokens_byte_column(
    const struct dj_tokens_file* _file,
    const struct dj_token*       _token
)
{
    size_t start = _token->span.offset;

    // back to the line's start
    while ( (start > 0u) &&
            (_file->source.text[start - 1u] != '\n') )
    {
        --start;
    }

    const size_t mark = (start == 0u)
                            ? (size_t)(_file->source.text - _file->text)
                            : 0u;

    return (uint32_t)(_token->span.offset - start + mark) + 1u;
}

// dj_internal_columns
//   struct: where the line of the token last asked about begins, so that the
// byte columns of tokens asked about in order cost one pass over the file,
// however long its lines.
struct dj_internal_columns
{
    size_t scanned;     // bytes looked at so far
    size_t line_start;  // where the line holding `scanned` begins
};

/**
 * @brief A token's byte column, as d_internal_tokens_byte_column gives it, for
 *        tokens asked about in the order they stand.
 *
 * @param[in,out] _columns  where the last line asked about began; moved
 *                          forward.
 * @param[in]     _file     the file.
 * @param[in]     _token    the token.
 * @return the column, counted from 1.
 */
static
uint32_t
d_internal_columns_of(
    struct dj_internal_columns*  _columns,
    const struct dj_tokens_file* _file,
    const struct dj_token*       _token
)
{
    const size_t offset = _token->span.offset;

    // an offset before the scan reads from its line's start
    if (offset < _columns->scanned)
    {
        return d_internal_tokens_byte_column(_file,
                                             _token);
    }

    // forward from where the scan stopped
    for (; _columns->scanned < offset; ++_columns->scanned)
    {
        // a line end starts a new line
        if (_file->source.text[_columns->scanned] == '\n')
        {
            _columns->line_start = _columns->scanned + 1u;
        }
    }

    const size_t mark = (_columns->line_start == 0u)
                            ? (size_t)(_file->source.text - _file->text)
                            : 0u;

    return (uint32_t)(offset - _columns->line_start + mark) + 1u;
}


//==============================================================================
// 3.  THE DUMP, AND CLANG'S
//==============================================================================

/*
d_tokens_dump
  One line a token: its name, its spelling and where it stands, line and
column (in bytes, as Clang's dump has it).
*/
int
d_tokens_dump(
    const char* _path,
    FILE*       _out,
    FILE*       _report
)
{
    struct dj_tokens_file file = {0};

    // a file that cannot be lexed
    if (!d_tokens_read(&file,
                       _path,
                       _report))
    {
        return 2;
    }

    struct dj_internal_columns columns = { 0u, 0u };

    // one line a token, as Clang dumps them
    for (size_t at = 0u; at < file.count; ++at)
    {
        const struct dj_token* const token = &file.tokens[at];

        (void)fprintf(_out,
                      "%s '%.*s'\t%u:%u\n",
                      d_tokens_clang_name(&file,
                                          token),
                      (int)token->span.length,
                      file.source.text + token->span.offset,
                      token->span.line,
                      d_internal_columns_of(&columns,
                                            &file,
                                            token));
    }

    d_tokens_free(&file);

    return 0;
}

// dj_internal_clang_token
//   struct: one record of Clang's dump: its name and spelling, pointing into
// the dump, and where the token stands.
struct dj_internal_clang_token
{
    const char* name;
    size_t      name_length;
    const char* spelling;
    size_t      spelling_length;
    uint32_t    line;
    uint32_t    column;
};

/**
 * @brief Whether a record is white space, which Clang's dump keeps as `unknown`
 *        and parse's lexer skips: blanks, line ends and the line splices among
 *        them.
 *
 * @param[in] _token  the token.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_clang_blank(
    const struct dj_internal_clang_token* _token
)
{
    // Clang's "unknown" tokens only
    if ( (_token->name_length != 7u) ||
         (memcmp(_token->name,
                 "unknown",
                 7u) != 0) )
    {
        return false;
    }

    // that are all spaces and splices
    for (size_t at = 0u; at < _token->spelling_length; ++at)
    {
        const char c = _token->spelling[at];

        if ( (!isspace((unsigned char)c)) &&
             (c != '\\') )
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Finds a run of bytes in the dump, as strstr would, reading no
 *        further than the dump's end.
 *
 * @param[in] _from    where to start.
 * @param[in] _end     the dump's end.
 * @param[in] _what    the run to find.
 * @param[in] _length  its length, at least one.
 * @return where the run starts; NULL if it is not there.
 *
 * strstr and strchr read to the dump's terminating NUL, and a checking
 * library, the address sanitizer's among them, measures all of it again on
 * every call: for each of a file's tokens, the rest of a dump that runs to
 * megabytes. This reads only as far as the run.
 */
static
const char*
d_internal_clang_find(
    const char* _from,
    const char* _end,
    const char* _what,
    size_t      _length
)
{
    const char* at = _from;

    // parameter validation first
    if ( (!_from)         ||
         (!_end)          ||
         (!_what)         ||
         (_length == 0u)  ||
         (_from > _end) )
    {
        return NULL;
    }

    // each place the run's first byte stands, while the run still fits
    while ((size_t)(_end - at) >= _length)
    {
        const char* const first = memchr(at,
                                         _what[0],
                                         (size_t)(_end - at) - _length + 1u);

        // no place left where the run could start
        if (!first)
        {
            return NULL;
        }

        if (memcmp(first,
                   _what,
                   _length) == 0)
        {
            return first;
        }

        at = first + 1;
    }

    return NULL;
}

/**
 * @brief Reads one record of Clang's token dump: `name 'spelling'`, a tab,
 *        flags, then `Loc=<path:line:column>` and the end of the line.
 *
 * @param[in,out] _at     where to read from; moved past the record.
 * @param[in]     _end    the dump's end.
 * @param[out]    _token  receives the record.
 * @return true for a record; false at the end of the dump.
 *
 * A spelling may hold line ends, quotes and a location's text; it ends at the
 * first quote before a tab, and the location is the one after it. It is the
 * spelling with its line splices taken out; the flags then hold the one with
 * them (`[UnClean='...']`). False at the dump's end.
 */
static
bool
d_internal_clang_next(
    const char**                    _at,
    const char*                     _end,
    struct dj_internal_clang_token* _token
)
{
    const char* const start = *_at;
    const char* const space = (start < _end) ? memchr(start,
                                                      ' ',
                                                      (size_t)(_end - start))
                                             : NULL;
    const char* const close = (space) ? d_internal_clang_find(space + 2,
                                                              _end,
                                                              "'\t",
                                                              2u)
                                      : NULL;
    const char* const loc   = (close) ? d_internal_clang_find(close,
                                                              _end,
                                                              "Loc=<",
                                                              5u)
                                      : NULL;

    // the location after the spelling: a spelling may hold `Loc=<` too
    if (!loc)
    {
        return false;
    }

    const char* const finish = memchr(loc,
                                      '>',
                                      (size_t)(_end - loc));
    const char*       number = finish;

    // a line with no token left
    if (!finish)
    {
        return false;
    }

    // the column after the last colon, the line after the one before it
    while ( (number > loc)         &&
            (*(number - 1) != ':') )
    {
        --number;
    }

    _token->column = (uint32_t)strtoul(number,
                                       NULL,
                                       10);
    --number;

    // back to the column's colon
    while ( (number > loc)         &&
            (*(number - 1) != ':') )
    {
        --number;
    }

    _token->line            = (uint32_t)strtoul(number,
                                                NULL,
                                                10);
    _token->name            = start;
    _token->name_length     = (size_t)(space - start);
    _token->spelling        = space + 2;
    _token->spelling_length = (size_t)(close - (space + 2));

    const char* const newline = memchr(finish,
                                       '\n',
                                       (size_t)(_end - finish));

    *_at = (newline) ? newline + 1 : _end;

    return true;
}

/**
 * @brief Reads the dump's next record that is not blank.
 *
 * @param[in,out] _at     where to read from; moved past the record.
 * @param[in]     _end    the dump's end.
 * @param[out]    _token  receives the record.
 * @return true for a record; false at the end of the dump.
 */
static
bool
d_internal_clang_advance(
    const char**                    _at,
    const char*                     _end,
    struct dj_internal_clang_token* _token
)
{
    bool more = false;

    // past each blank record to the first that is not
    do
    {
        more = d_internal_clang_next(_at,
                                     _end,
                                     _token);
    } while ( (more) &&
              (d_internal_clang_blank(_token)) );

    return more;
}

/**
 * @brief A disagreement, once: where, what parse's lexer read, what Clang did.
 *
 * @param[in,out] _report  the stream a difference is said on.
 * @param[in]     _file    the file.
 * @param[in]     _token   the token.
 * @param[in]     _clang   Clang's record.
 */
static
void
d_internal_clang_say(
    FILE*                                 _report,
    const struct dj_tokens_file*          _file,
    const struct dj_token*                _token,
    const struct dj_internal_clang_token* _clang
)
{
    // ours, when there is one
    if (_token)
    {
        (void)fprintf(_report,
                      "%s:%u:%u: parse's lexer reads %s '%.*s'",
                      _file->path,
                      _token->span.line,
                      d_internal_tokens_byte_column(_file,
                                                    _token),
                      d_tokens_clang_name(_file,
                                          _token),
                      (int)_token->span.length,
                      _file->source.text + _token->span.offset);
    }
    else
    {
        (void)fprintf(_report,
                      "%s: parse's lexer reads no more",
                      _file->path);
    }

    // and Clang's
    if (_clang)
    {
        (void)fprintf(_report,
                      ", and Clang %.*s '%.*s' at %u:%u\n",
                      (int)_clang->name_length,
                      _clang->name,
                      (int)_clang->spelling_length,
                      _clang->spelling,
                      _clang->line,
                      _clang->column);
    }
    else
    {
        (void)fprintf(_report,
                      ", and Clang no more\n");
    }

    return;
}

/**
 * @brief How many bytes of line splices begin a token, before its first
 *        character: each a backslash, a carriage return or none, and a newline.
 *
 * @param[in] _file   the file.
 * @param[in] _token  the token.
 * @return the count of bytes.
 */
static
size_t
d_internal_clang_lead(
    const struct dj_tokens_file* _file,
    const struct dj_token*       _token
)
{
    const char* const text   = _file->source.text + _token->span.offset;
    const size_t      length = _token->span.length;
    size_t            at     = 0u;

    // splices before the token, which Clang counts in it
    while ( (at < length)      &&
            (text[at] == '\\') )
    {
        size_t next = at + 1u;

        if ( (next < length)      &&
             (text[next] == '\r') )
        {
            ++next;
        }

        // a backslash with no line end after it is no splice
        if ( (next >= length)     ||
             (text[next] != '\n') )
        {
            break;
        }

        at = next + 1u;
    }

    return at;
}

/**
 * @brief Whether two spellings of a token as it is written, a comment or a raw
 *        string, agree, carriage returns aside.
 *
 * @param[in] _a         one spelling.
 * @param[in] _a_length  its length.
 * @param[in] _b         the other.
 * @param[in] _b_length  its length.
 * @return true when the two hold the same bytes once every carriage return is
 *         left out of each; false otherwise.
 *
 * A file checked out on Windows ends its lines CR LF. Parse's lexer keeps the
 * carriage returns of a token that runs over lines, a comment or a raw string,
 * as the file holds them; Clang's dump, as the Windows runner writes and reads
 * it, does not. Where such a token ends is the same either way, and so is
 * every line and column after it, so the two are held to the same text without
 * them.
 */
static
bool
d_internal_clang_same_written(
    const char* _a,
    size_t      _a_length,
    const char* _b,
    size_t      _b_length
)
{
    size_t at_a = 0u;
    size_t at_b = 0u;

    // byte for byte, each side's carriage returns passed over
    for (;;)
    {
        while ( (at_a < _a_length)  &&
                (_a[at_a] == '\r') )
        {
            ++at_a;
        }

        while ( (at_b < _b_length)  &&
                (_b[at_b] == '\r') )
        {
            ++at_b;
        }

        // one or both at its end: the same only if both are
        if ( (at_a == _a_length) ||
             (at_b == _b_length) )
        {
            return ( (at_a == _a_length) &&
                     (at_b == _b_length) );
        }

        // a byte that differs
        if (_a[at_a] != _b[at_b])
        {
            return false;
        }

        ++at_a;
        ++at_b;
    }
}

/**
 * @brief Whether a token and a record agree: name, spelling, line and column
 *        (the token's, in bytes, `_column`).
 *
 * @param[in] _file    the file.
 * @param[in] _token   the token.
 * @param[in] _column  the token's column, in bytes.
 * @param[in] _clang   Clang's record.
 * @return true if so; false otherwise.
 *
 * Clang spells a token without its line splices, as the compiler reads it, but
 * a comment and a raw string as they are written, from their first character:
 * the splices before that are left out, those inside kept, as a raw string's
 * text keeps them to the compiler too. Carriage returns are set aside in
 * those two (see d_internal_clang_same_written). Line and column are where
 * the token begins, at its first splice.
 */
static
bool
d_internal_clang_matches(
    const struct dj_tokens_file*          _file,
    const struct dj_token*                _token,
    uint32_t                              _column,
    const struct dj_internal_clang_token* _clang
)
{
    const char* const name    = d_tokens_clang_name(_file,
                                                    _token);
    const bool        written = ( (_token->kind == D_TOKEN_COMMENT)    ||
                                  (_token->kind == D_TOKEN_RAW_STRING) );
    const size_t      lead    = (written)
                                ? d_internal_clang_lead(_file,
                                                        _token)
                                : 0u;

    return ( (strlen(name) == _clang->name_length)                       &&
             (memcmp(name,
                     _clang->name,
                     _clang->name_length) == 0)                          &&
             ( (written)
                 ? d_internal_clang_same_written(_file->source.text
                                                     + _token->span.offset
                                                     + lead,
                                                 _token->span.length - lead,
                                                 _clang->spelling,
                                                 _clang->spelling_length)
                 : d_internal_tokens_text_is(_file,
                                             _token,
                                             _clang->spelling,
                                             _clang->spelling_length) )  &&
             (_token->span.line == _clang->line)                         &&
             (_column == _clang->column) );
}

/**
 * @brief Walks the two readings together, the blanks of Clang's left out.
 *
 * @param[in]     _file    the file.
 * @param[in]     _dump    Clang's dump.
 * @param[in]     _size    the dump's length.
 * @param[in,out] _report  the stream a difference is said on.
 * @return true when they agree throughout; false at the first disagreement,
 *         said.
 *
 * A header name in angle brackets is one token to parse's lexer and the tokens
 * it holds to Clang's raw lexer: those are the records that begin inside it.
 * Stops at the first disagreement.
 */
static
bool
d_internal_clang_compare(
    const struct dj_tokens_file* _file,
    const char*                  _dump,
    size_t                       _size,
    FILE*                        _report
)
{
    const char* const              end     = _dump + _size;
    const char*                    at      = _dump;
    struct dj_internal_clang_token next    = { NULL, 0u, NULL, 0u, 0u, 0u };
    struct dj_internal_columns     columns = { 0u, 0u };
    bool                           more    = false;
    size_t                         i       = 0u;

    more = d_internal_clang_advance(&at,
                                    end,
                                    &next);

    // ours, token by token, against Clang's
    for (; i < _file->count; ++i)
    {
        const struct dj_token* const token  = &_file->tokens[i];
        const uint32_t               column = d_internal_columns_of(&columns,
                                                                    _file,
                                                                    token);

        // <header> is one token to us and several to Clang
        if ( (more)                                           &&
             (token->kind == D_TOKEN_HEADER_NAME)             &&
             (_file->source.text[token->span.offset] == '<')  &&
             (next.line == token->span.line)                  &&
             (next.column == column) )
        {
            const uint32_t last = next.column + token->span.length;

            while ( (more)                           &&
                    (next.line == token->span.line)  &&
                    (next.column < last) )
            {
                more = d_internal_clang_advance(&at,
                                                end,
                                                &next);
            }

            continue;
        }

        // a token Clang does not have, or has elsewhere
        if ( (!more) ||
             (!d_internal_clang_matches(_file,
                                        token,
                                        column,
                                        &next)) )
        {
            d_internal_clang_say(_report,
                                 _file,
                                 token,
                                 (more) ? &next : NULL);

            return false;
        }

        more = d_internal_clang_advance(&at,
                                        end,
                                        &next);
    }

    // Clang has tokens that ours did not
    if (more)
    {
        d_internal_clang_say(_report,
                             _file,
                             NULL,
                             &next);

        return false;
    }

    return true;
}

/*
d_tokens_agree
  Clang's dump is read whole; Clang names its file as it was given, which
needn't be how it is given here, so only the line and column of a location
are read.
*/
int
d_tokens_agree(
    const char* _path,
    const char* _clang_dump,
    FILE*       _report
)
{
    struct dj_tokens_file file = {0};
    size_t                size = 0u;
    char* const           dump = d_internal_tokens_slurp(_clang_dump,
                                                         &size);

    // no Clang dump
    if (!dump)
    {
        (void)fprintf(_report,
                      "%s: cannot read\n",
                      _clang_dump);

        return 2;
    }

    char* const terminated = realloc(dump,
                                     size + 1u);

    if (!terminated)
    {
        free(dump);
        (void)fprintf(_report,
                      "%s: out of memory\n",
                      _clang_dump);

        return 2;
    }

    terminated[size] = '\0';

    // a file we cannot lex
    if (!d_tokens_read(&file,
                       _path,
                       _report))
    {
        free(terminated);

        return 2;
    }

    const bool agree = d_internal_clang_compare(&file,
                                                terminated,
                                                size,
                                                _report);

    d_tokens_free(&file);
    free(terminated);

    return (agree) ? 0 : 1;
}


//==============================================================================
// 4.  SAME TOKENS
//==============================================================================

// dj_internal_sig
//   struct: one thing the compiler reads, in order: a token (its index), or
// the end of a directive (`token` the directive's last). `space` is -1 where
// white space before the token means nothing, else whether there is any.
struct dj_internal_sig
{
    size_t token;
    bool   directive_end;
    int    space;
};

// dj_internal_sigs
//   struct: a file's sequence of dj_internal_sig.
struct dj_internal_sigs
{
    struct dj_internal_sig* items;
    size_t                  count;
    size_t                  capacity;
};

/**
 * @brief Appends an entry to a file as the compiler reads it.
 *
 * @param[in,out] _sigs           the entries.
 * @param[in]     _token          the token's index.
 * @param[in]     _directive_end  whether the entry is the end of a directive.
 * @param[in]     _space          whether white space before it means anything,
 *                                and if so whether there is any: -1, 0 or 1.
 * @return true when appended; false when memory runs out.
 */
static
bool
d_internal_sigs_push(
    struct dj_internal_sigs* _sigs,
    size_t                   _token,
    bool                     _directive_end,
    int                      _space
)
{
    // a full list grows first
    if (_sigs->count == _sigs->capacity)
    {
        const size_t more = (_sigs->capacity) ? _sigs->capacity * 2u : 256u;
        struct dj_internal_sig* const grown =
            realloc(_sigs->items,
                    more * sizeof(struct dj_internal_sig));

        if (!grown)
        {
            return false;
        }

        _sigs->items    = grown;
        _sigs->capacity = more;
    }

    _sigs->items[_sigs->count].token         = _token;
    _sigs->items[_sigs->count].directive_end = _directive_end;
    _sigs->items[_sigs->count].space         = _space;
    ++_sigs->count;

    return true;
}

/**
 * @brief Whether a token is the punctuator spelled `_spelling`.
 *
 * @param[in] _token     the token.
 * @param[in] _spelling  the spelling.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_tokens_is(
    const struct dj_token* _token,
    const char*            _spelling
)
{
    const char* const spelling = d_token_spelling(_token->kind);

    return ( (d_token_is_punctuator(_token->kind))  &&
             (spelling)                             &&
             (strcmp(spelling,
                     _spelling) == 0) );
}

/**
 * @brief Whether a token is the identifier or keyword spelled `_word`.
 *
 * @param[in] _file   the file.
 * @param[in] _token  the token.
 * @param[in] _word   the word.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_tokens_word(
    const struct dj_tokens_file* _file,
    const struct dj_token*       _token,
    const char*                  _word
)
{
    const size_t length = strlen(_word);

    return ( ( (_token->kind == D_TOKEN_IDENTIFIER) ||
               (d_token_is_keyword(_token->kind)) )  &&
             (_token->span.length == length)         &&
             (memcmp(_file->source.text + _token->span.offset,
                     _word,
                     length) == 0) );
}

/**
 * @brief Whether an identifier is spelled in capitals, digits and underscores,
 *        with a capital among them: a macro, by the style guide's naming.
 *
 * @param[in] _file   the file.
 * @param[in] _token  the token.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_tokens_capitals(
    const struct dj_tokens_file* _file,
    const struct dj_token*       _token
)
{
    const char* const text    = _file->source.text + _token->span.offset;
    bool              capital = false;

    // only identifiers
    if (_token->kind != D_TOKEN_IDENTIFIER)
    {
        return false;
    }

    // and those with no lower-case letter
    for (size_t at = 0u; at < _token->span.length; ++at)
    {
        const unsigned char c = (unsigned char)text[at];

        if (islower(c))
        {
            return false;
        }

        capital = ( (capital)    ||
                    (isupper(c)) );
    }

    return capital;
}

/**
 * @brief The next token from `_at` that isn't a comment, or `_file->count`.
 *
 * @param[in] _file  the file.
 * @param[in] _at    the index to look from.
 * @return the token's index; `_file->count` when there is none.
 */
static
size_t
d_internal_tokens_code(
    const struct dj_tokens_file* _file,
    size_t                       _at
)
{
    // comments aside
    while ( (_at < _file->count) &&
            (_file->tokens[_at].kind == D_TOKEN_COMMENT) )
    {
        ++_at;
    }

    return _at;
}

/**
 * @brief Whether the `#define` whose name is token `_name` turns a parameter
 *        into a string: a `#` (not `##`) in its replacement list, before an
 *        identifier.
 *
 * @param[in] _file  the file.
 * @param[in] _name  the name.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_tokens_stringifies(
    const struct dj_tokens_file* _file,
    size_t                       _name
)
{
    const uint32_t line = _file->tokens[_name].span.line;

    // the rest of the directive
    for (size_t at = _name + 1u; at + 1u < _file->count; ++at)
    {
        const struct dj_token* const token = &_file->tokens[at];

        // the directive ends at its line
        if ( (!(token->flags & D_TOKEN_FLAG_IN_DIRECTIVE)) ||
             ( (token->flags & D_TOKEN_FLAG_LINE_START)  &&
               (token->span.line != line)                &&
               (d_internal_tokens_is(token,
                                     "#")) ) )
        {
            return false;
        }

        // # before a parameter stringifies it
        if (d_internal_tokens_is(token,
                                 "#"))
        {
            const size_t next = d_internal_tokens_code(_file,
                                                       at + 1u);

            if ( (next < _file->count) &&
                 (_file->tokens[next].kind == D_TOKEN_IDENTIFIER) )
            {
                return true;
            }
        }
    }

    return false;
}

/**
 * @brief Whether a call of the identifier at `_callee` may turn its arguments
 *        into strings: `assert`, a macro in capitals, or one this file defines
 *        that does.
 *
 * @param[in] _file    the file.
 * @param[in] _callee  the identifier's index.
 * @return true when it may; false otherwise.
 */
static
bool
d_internal_tokens_stringifier(
    const struct dj_tokens_file* _file,
    size_t                       _callee
)
{
    const struct dj_token* const callee = &_file->tokens[_callee];

    // assert and macros in capitals may stringify what they are given
    if ( (d_internal_tokens_word(_file,
                                 callee,
                                 "assert")) ||
         (d_internal_tokens_capitals(_file,
                                     callee)) )
    {
        return true;
    }

    // or a macro this file defines
    for (size_t at = 0u; at < _file->count; ++at)
    {
        const struct dj_token* const token = &_file->tokens[at];

        if ( (token->flags & D_TOKEN_FLAG_MACRO_NAME)     &&
             (token->span.length == callee->span.length)  &&
             (memcmp(_file->source.text + token->span.offset,
                     _file->source.text + callee->span.offset,
                     callee->span.length) == 0)           &&
             (d_internal_tokens_stringifies(_file,
                                            at)) )
        {
            return true;
        }
    }

    return false;
}

// dj_internal_space_state
//   struct: what d_internal_tokens_space needs to remember between tokens:
// the directive it is in and where in a `#define` it stands, and the depth
// of the arguments of a call that may stringify.
struct dj_internal_space_state
{
    int    define_step;   // 0 none, 1 name next, 2 after the name, 3 body
    int    define_depth;  // parameters' parentheses still open
    bool   body_first;    // the replacement list's first token is next
    int    call_depth;    // stringifying call's parentheses still open
    size_t previous;      // the previous code token
};

/**
 * @brief Inside a `#define`: the `(` right after the name, whose white space
 *        makes the macro object-like, and the replacement list, between whose
 *        tokens white space is part of the definition.
 *
 * @param[in]     _file   the file.
 * @param[in]     _at     the token's index.
 * @param[in,out] _state  where the scan stands.
 * @return 1 or 0 when white space before the token means something, and there
 *         is some or none; -1 when it means nothing.
 */
static
int
d_internal_tokens_space_define(
    const struct dj_tokens_file*    _file,
    size_t                          _at,
    struct dj_internal_space_state* _state
)
{
    const struct dj_token* const token = &_file->tokens[_at];
    const bool spaced = ((token->flags & D_TOKEN_FLAG_LEADING_SPACE) != 0u);

    // #define's name: its space does not count
    if (_state->define_step == 1)
    {
        _state->define_step = 2;

        return -1;
    }

    // after the name, a ( with no space opens a parameter list
    if (_state->define_step == 2)
    {
        _state->define_step = 3;
        _state->body_first  = true;

        if ( (!spaced)                   &&
             (d_internal_tokens_is(token,
                                   "(")) )
        {
            _state->define_depth = 1;
            _state->body_first   = false;

            return 0;
        }

        _state->body_first = false;

        return (spaced) ? 1 : 0;
    }

    // inside the parameter list, spaces do not count
    if (_state->define_depth > 0)
    {
        _state->define_depth -= (d_internal_tokens_is(token,
                                                      ")")) ? 1 : 0;
        _state->body_first    = (_state->define_depth == 0);

        return -1;
    }

    // nor before the body's first token
    if (_state->body_first)
    {
        _state->body_first = false;

        return -1;
    }

    return (spaced) ? 1 : 0;
}

/**
 * @brief Inside the arguments of a call that may stringify: white space between
 *        two tokens of one argument becomes a space in the string; before an
 *        argument's first token, around a comma between arguments and before
 *        the closing `)`, it is dropped.
 *
 * @param[in]     _file   the file.
 * @param[in]     _at     the token's index.
 * @param[in,out] _state  where the scan stands.
 * @return 1 or 0 when white space before the token means something, and there
 *         is some or none; -1 when it means nothing.
 */
static
int
d_internal_tokens_space_call(
    const struct dj_tokens_file*    _file,
    size_t                          _at,
    struct dj_internal_space_state* _state
)
{
    const struct dj_token* const token    = &_file->tokens[_at];
    const struct dj_token* const previous = &_file->tokens[_state->previous];

    const bool spaced = ((token->flags & D_TOKEN_FLAG_LEADING_SPACE) != 0u);
    const bool outer  = (_state->call_depth == 1);
    int        space  = (spaced) ? 1 : 0;

    // spaces around a call's commas and parentheses do not count
    if ( (outer) &&
         ( (d_internal_tokens_is(previous,
                                 "("))  ||
           (d_internal_tokens_is(previous,
                                 ","))  ||
           (d_internal_tokens_is(token,
                                 ","))  ||
           (d_internal_tokens_is(token,
                                 ")")) ) )
    {
        space = -1;
    }

    // how deep in parentheses
    if (d_internal_tokens_is(token,
                             "("))
    {
        ++_state->call_depth;
    }
    else if (d_internal_tokens_is(token,
                                  ")"))
    {
        --_state->call_depth;
    }

    return space;
}

/**
 * @brief Whether white space before a code token means anything, and if so
 *        whether there is any: -1, 0 or 1.
 *
 * @param[in]     _file   the file.
 * @param[in]     _at     the token's index.
 * @param[in,out] _state  where the scan stands.
 * @return 1 or 0 when white space before the token means something, and there
 *         is some or none; -1 when it means nothing.
 */
static
int
d_internal_tokens_space(
    const struct dj_tokens_file*    _file,
    size_t                          _at,
    struct dj_internal_space_state* _state
)
{
    const struct dj_token* const token = &_file->tokens[_at];
    int                          space = -1;

    // within a directive, spaces may count
    if (token->flags & D_TOKEN_FLAG_IN_DIRECTIVE)
    {
        if (_state->define_step > 0)
        {
            space = d_internal_tokens_space_define(_file,
                                                   _at,
                                                   _state);
        }
        else if ( (token->flags & D_TOKEN_FLAG_DIRECTIVE_NAME) &&
                  (d_internal_tokens_word(_file,
                                          token,
                                          "define")) )
        {
            _state->define_step = 1;
        }
    }
    else if (_state->call_depth > 0)
    {
        space = d_internal_tokens_space_call(_file,
                                             _at,
                                             _state);
    }
    else if ( (d_internal_tokens_is(token,
                                    "("))                                   &&
              (_at > 0u)                                                    &&
              (_file->tokens[_state->previous].kind == D_TOKEN_IDENTIFIER)  &&
              (d_internal_tokens_stringifier(_file,
                                             _state->previous)) )
    {
        _state->call_depth = 1;
    }

    _state->previous = _at;

    return space;
}

/**
 * @brief A file as the compiler reads it: its code tokens in order, the end of
 *        each directive after its last, and white space where it means
 *        something.
 *
 * @param[in]  _file  the file.
 * @param[out] _sigs  receives the entries.
 * @return true when read; false when memory runs out.
 */
static
bool
d_internal_tokens_sigs(
    const struct dj_tokens_file* _file,
    struct dj_internal_sigs*     _sigs
)
{
    struct dj_internal_space_state state  = {0};
    bool                           inside = false;
    size_t                         last   = 0u;

    memset(&state,
           0,
           sizeof(state));

    // each token's signature: its spelling, and the space that counts
    for (size_t at = 0u; at < _file->count; ++at)
    {
        const struct dj_token* const token = &_file->tokens[at];
        const bool directive =
            ((token->flags & D_TOKEN_FLAG_IN_DIRECTIVE) != 0u);
        const bool opens = ( (directive)                               &&
                             (token->flags & D_TOKEN_FLAG_LINE_START)  &&
                             (d_internal_tokens_is(token,
                                                   "#")) );

        // comments and the end make no signature
        if ( (token->kind == D_TOKEN_COMMENT) ||
             (token->kind == D_TOKEN_END) )
        {
            continue;
        }

        // a directive's end is a signature too
        if ( (inside)     &&
             ( (!directive) ||
               (opens) )  &&
             (!d_internal_sigs_push(_sigs,
                                    last,
                                    true,
                                    -1)) )
        {
            return false;
        }

        // a new directive starts its spacing afresh
        if (opens)
        {
            state.define_step  = 0;
            state.define_depth = 0;
        }

        inside = directive;
        last   = at;

        if (!d_internal_sigs_push(_sigs,
                                  at,
                                  false,
                                  d_internal_tokens_space(_file,
                                                          at,
                                                          &state)))
        {
            return false;
        }
    }

    return ( (!inside) ||
             (d_internal_sigs_push(_sigs,
                                   last,
                                   true,
                                   -1)) );
}

/**
 * @brief One side of a difference: where, and what stands there.
 *
 * @param[in,out] _report  the stream a difference is said on.
 * @param[in]     _file    the file.
 * @param[in]     _sig     the entry.
 */
static
void
d_internal_tokens_say_sig(
    FILE*                         _report,
    const struct dj_tokens_file*  _file,
    const struct dj_internal_sig* _sig
)
{
    char buffer[256] = {0};

    // the end of the file, where there is no token
    if (!_sig)
    {
        (void)fprintf(_report,
                      "the end of %s",
                      _file->path);

        return;
    }

    const struct dj_token* const token = &_file->tokens[_sig->token];

    (void)fprintf(_report,
                  "%s:%u: %s%s '%s'%s",
                  _file->path,
                  token->span.line,
                  (_sig->directive_end) ? "the directive's end, after " : "",
                  d_tokens_clang_name(_file,
                                      token),
                  d_internal_tokens_text(_file,
                                         token,
                                         buffer,
                                         sizeof(buffer)),
                  (_sig->space == 1) ? ", with white space before it"
                  : (_sig->space == 0) ? ", with none before it" : "");

    return;
}

/**
 * @brief Whether two entries say the same to the compiler.
 *
 * @param[in] _before  the one file.
 * @param[in] _a       its entry.
 * @param[in] _after   the other file.
 * @param[in] _b       its entry.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_tokens_sig_equal(
    const struct dj_tokens_file*  _before,
    const struct dj_internal_sig* _a,
    const struct dj_tokens_file*  _after,
    const struct dj_internal_sig* _b
)
{
    // both a directive's end, or neither, and the same space
    if ( (_a->directive_end != _b->directive_end) ||
         (_a->space != _b->space) )
    {
        return false;
    }

    // two directive ends are the same
    if (_a->directive_end)
    {
        return true;
    }

    const struct dj_token* const x = &_before->tokens[_a->token];
    const struct dj_token* const y = &_after->tokens[_b->token];

    return ( (strcmp(d_tokens_clang_name(_before,
                                         x),
                     d_tokens_clang_name(_after,
                                         y)) == 0) &&
             (d_internal_tokens_same_text(_before,
                                          x,
                                          _after,
                                          y)) );
}

/**
 * @brief Compares two lexed files; says the first difference.
 *
 * @param[in]     _before  the one file.
 * @param[in]     _after   the other.
 * @param[in,out] _report  the stream a difference is said on.
 * @return true when they read the same to the compiler; false otherwise, the
 *         first difference said.
 */
static
bool
d_internal_tokens_same_files(
    const struct dj_tokens_file* _before,
    const struct dj_tokens_file* _after,
    FILE*                        _report
)
{
    struct dj_internal_sigs a    = { NULL, 0u, 0u };
    struct dj_internal_sigs b    = { NULL, 0u, 0u };
    bool                    same = ( (d_internal_tokens_sigs(_before,
                                                             &a)) &&
                                     (d_internal_tokens_sigs(_after,
                                                             &b)) );
    size_t                  at   = 0u;

    // signatures that cannot be made: not the same
    if (!same)
    {
        (void)fprintf(_report,
                      "%s: out of memory\n",
                      _after->path);
    }

    // signature by signature, until two differ
    for (;
         ( (same)          &&
           (at < a.count)  &&
           (at < b.count) );
         ++at)
    {
        same = d_internal_tokens_sig_equal(_before,
                                           &a.items[at],
                                           _after,
                                           &b.items[at]);
    }

    // one file has more
    if ( (same)               &&
         (a.count != b.count) )
    {
        same = false;
        ++at;
    }

    if ( (!same)    &&
         (a.items)  &&
         (b.items) )
    {
        --at;
        d_internal_tokens_say_sig(_report,
                                  _after,
                                  (at < b.count) ? &b.items[at] : NULL);
        (void)fprintf(_report,
                      " differs from ");
        d_internal_tokens_say_sig(_report,
                                  _before,
                                  (at < a.count) ? &a.items[at] : NULL);
        (void)fprintf(_report,
                      "\n");
    }

    free(a.items);
    free(b.items);

    return same;
}

/*
d_tokens_same
  Reads both files and compares them.
*/
int
d_tokens_same(
    const char* _before,
    const char* _after,
    FILE*       _report
)
{
    struct dj_tokens_file before = {0};
    struct dj_tokens_file after  = {0};

    // a file that cannot be lexed
    if (!d_tokens_read(&before,
                       _before,
                       _report))
    {
        return 2;
    }

    if (!d_tokens_read(&after,
                       _after,
                       _report))
    {
        d_tokens_free(&before);

        return 2;
    }

    const bool same = d_internal_tokens_same_files(&before,
                                                   &after,
                                                   _report);

    d_tokens_free(&before);
    d_tokens_free(&after);

    return (same) ? 0 : 1;
}


//==============================================================================
// 5.  MOVED LINES
//==============================================================================

// D_INTERNAL_MOVED_NONE
//   constant: no token.
#define D_INTERNAL_MOVED_NONE ((size_t)-1)

// dj_internal_side
//   struct: one file's code tokens (comments left out): each one's index
// among all the file's tokens, and per token, whether it begins its line and
// which token does.
struct dj_internal_side
{
    const struct dj_tokens_file* file;
    size_t*                      code;   // code index -> token index
    size_t*                      of;     // token index -> code index
    size_t*                      line;   // token index -> its line's first
    bool*                        first;  // token index -> begins its line
};

// dj_internal_moved
//   struct: the two sides, and the structure of their code, which is one
// structure, since the two hold the same code tokens: per code index, the
// matching opener of a closer, the innermost open bracket, the statement
// (labels ending one) and the head (labels not ending one) it belongs to,
// and whether it begins a label or ends one.
struct dj_internal_moved
{
    struct dj_internal_side before;
    struct dj_internal_side after;
    size_t                  count;
    size_t*                 opener;
    size_t*                 frame;
    size_t*                 stmt;
    size_t*                 head;
    bool*                   label;
    bool*                   label_end;
    FILE*                   report;
    bool                    clean;
};

/**
 * @brief Indexes a file's code tokens, and where its lines begin: a token
 *        begins its line when no earlier token reaches that line.
 *
 * @param[out] _side  receives the index.
 * @param[in]  _file  the file.
 * @return true when built; false when memory runs out.
 */
static
bool
d_internal_side_build(
    struct dj_internal_side*     _side,
    const struct dj_tokens_file* _file
)
{
    const size_t n = (_file->count) ? _file->count : 1u;

    _side->file  = _file;
    _side->code  = calloc(n,
                          sizeof(size_t));
    _side->of    = calloc(n,
                          sizeof(size_t));
    _side->line  = calloc(n,
                          sizeof(size_t));
    _side->first = calloc(n,
                          sizeof(bool));

    // no room for the side's tables
    if ( (!_side->code)  ||
         (!_side->of)    ||
         (!_side->line)  ||
         (!_side->first) )
    {
        return false;
    }

    size_t   count   = 0u;
    size_t   current = 0u;
    uint32_t reached = 0u;

    for (size_t at = 0u; at < _file->count; ++at)
    {
        const struct dj_token* const token = &_file->tokens[at];

        _side->first[at] = (token->span.line > reached);
        current          = (_side->first[at]) ? at : current;
        _side->line[at]  = current;
        _side->of[at]    = D_INTERNAL_MOVED_NONE;
        reached          = (token->end_line > reached) ? token->end_line
                                                       : reached;

        // code tokens get a number; comments do not
        if (token->kind != D_TOKEN_COMMENT)
        {
            _side->of[at]         = count;
            _side->code[count++] = at;
        }
    }

    return true;
}

/**
 * @brief Releases what d_internal_side_build made.
 *
 * @param[in,out] _side  the side.
 */
static
void
d_internal_side_free(
    struct dj_internal_side* _side
)
{
    free(_side->code);
    free(_side->of);
    free(_side->line);
    free(_side->first);

    return;
}

/**
 * @brief Code token `_c` of one side.
 *
 * @param[in] _side  the side.
 * @param[in] _c     the code token's index.
 * @return the token.
 */
static
const struct dj_token*
d_internal_moved_token(
    const struct dj_internal_side* _side,
    size_t                         _c
)
{
    return &_side->file->tokens[_side->code[_c]];
}

/**
 * @brief Whether code token `_c` stands in a directive, which the checks leave
 *        alone.
 *
 * @param[in] _moved  the moved lines.
 * @param[in] _c      the character.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_moved_directive(
    const struct dj_internal_moved* _moved,
    size_t                          _c
)
{
    return ((d_internal_moved_token(&_moved->before,
                                    _c)->flags &
             D_TOKEN_FLAG_IN_DIRECTIVE) != 0u);
}

// dj_internal_frame
//   struct: one open bracket while the structure is read: its opener (none
// for the file), its kind, and the statement and head being read in it.
struct dj_internal_frame
{
    size_t opener;
    char   kind;
    size_t stmt;
    size_t head;
    bool   label;
};

/**
 * @brief The bracket a closing punctuator closes, or 0.
 *
 * @param[in] _token  the token.
 * @return the bracket: '(', '[' or '{'; 0 for any other token.
 */
static
char
d_internal_moved_closes(
    const struct dj_token* _token
)
{
    return (d_internal_tokens_is(_token,
                                 ")")) ? '('
         : (d_internal_tokens_is(_token,
                                 "]")) ? '['
         : (d_internal_tokens_is(_token,
                                 "}")) ? '{'
                                                : '\0';
}

/**
 * @brief The bracket an opening punctuator opens, or 0.
 *
 * @param[in] _token  the token.
 * @return the bracket: '(', '[' or '{'; 0 for any other token.
 */
static
char
d_internal_moved_opens(
    const struct dj_token* _token
)
{
    return (d_internal_tokens_is(_token,
                                 "(")) ? '('
         : (d_internal_tokens_is(_token,
                                 "[")) ? '['
         : (d_internal_tokens_is(_token,
                                 "{")) ? '{'
                                                : '\0';
}

/**
 * @brief Whether a token beginning a statement begins a label: `case`,
 *        `default` before its colon, or a name right before a lone colon (a
 *        `goto` label, or `public:` and its kind).
 *
 * @param[in] _moved  the moved lines.
 * @param[in] _c      the character.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_moved_label_starts(
    const struct dj_internal_moved* _moved,
    size_t                          _c
)
{
    const struct dj_tokens_file* const file  = _moved->before.file;
    const struct dj_token* const       token =
        d_internal_moved_token(&_moved->before,
                               _c);
    const struct dj_token* const       next  =
        (_c + 1u < _moved->count)
            ? d_internal_moved_token(&_moved->before,
                                     _c + 1u)
            : NULL;

    if (d_internal_tokens_word(file,
                               token,
                               "case"))
    {
        return true;
    }

    return ( (next)                       &&
             (d_internal_tokens_is(next,
                                   ":"))  &&
             ( (token->kind == D_TOKEN_IDENTIFIER) ||
               (d_token_is_keyword(token->kind)) ) );
}

/**
 * @brief A closing bracket: it closes the innermost frame if that is its kind,
 *        and a `}` ends the statement it belonged to in the frame outside.
 *
 * @param[in,out] _moved  the moved lines.
 * @param[in,out] _stack  the frames.
 * @param[in,out] _depth  how many frames are open.
 * @param[in]     _c      the bracket's code index.
 * @param[in]     _kind   the bracket it closes.
 */
static
void
d_internal_moved_close(
    struct dj_internal_moved* _moved,
    struct dj_internal_frame* _stack,
    size_t*                   _depth,
    size_t                    _c,
    char                      _kind
)
{
    // a closer of the open bracket's kind closes it
    if ( (*_depth > 1u)                       &&
         (_stack[*_depth - 1u].kind == _kind) )
    {
        _moved->opener[_c] = _stack[*_depth - 1u].opener;
        --*_depth;
    }

    struct dj_internal_frame* const top = &_stack[*_depth - 1u];

    _moved->frame[_c] = top->opener;

    // within braces, or the file, a closer belongs to the statement
    if ( (top->kind == '{') ||
         (top->kind == 'f') )
    {
        _moved->stmt[_c] = (_kind == '{') ? D_INTERNAL_MOVED_NONE : top->stmt;
        _moved->head[_c] = (_kind == '{') ? D_INTERNAL_MOVED_NONE : top->head;

        if (_kind == '{')
        {
            top->stmt  = D_INTERNAL_MOVED_NONE;
            top->head  = D_INTERNAL_MOVED_NONE;
            top->label = false;
        }
    }

    return;
}

/**
 * @brief One code token outside a directive, read into the structure: the frame
 *        it stands in, and in a block or the file, the statement and head it
 *        belongs to; `;` ends both, a label's colon ends the statement.
 *
 * @param[in,out] _moved  the moved lines.
 * @param[in,out] _stack  the frames.
 * @param[in,out] _depth  how many frames are open.
 * @param[in]     _c      the token's code index.
 * @return true when read; false when the brackets go deeper than the stack.
 */
static
bool
d_internal_moved_step(
    struct dj_internal_moved* _moved,
    struct dj_internal_frame* _stack,
    size_t*                   _depth,
    size_t                    _c
)
{
    const struct dj_token* const    token =
        d_internal_moved_token(&_moved->before,
                               _c);
    struct dj_internal_frame* const top   = &_stack[*_depth - 1u];
    const char                      opens = d_internal_moved_opens(token);

    _moved->frame[_c] = top->opener;

    // within braces, or the file, tokens form statements
    if ( (top->kind == '{') ||
         (top->kind == 'f') )
    {
        // the statement's first token
        if (top->stmt == D_INTERNAL_MOVED_NONE)
        {
            top->stmt          = _c;
            top->label         = d_internal_moved_label_starts(_moved,
                                                               _c);
            _moved->label[_c]  = top->label;
        }

        top->head        = (top->head == D_INTERNAL_MOVED_NONE) ? _c
                                                                 : top->head;
        _moved->stmt[_c] = top->stmt;
        _moved->head[_c] = top->head;

        // ; ends the statement
        if (d_internal_tokens_is(token,
                                 ";"))
        {
            top->stmt  = D_INTERNAL_MOVED_NONE;
            top->head  = D_INTERNAL_MOVED_NONE;
            top->label = false;
        }
        else if ( (top->label)                &&
                  (d_internal_tokens_is(token,
                                        ":")) )
        {
            _moved->label_end[_c] = true;
            top->stmt             = D_INTERNAL_MOVED_NONE;
            top->label            = false;
        }
    }

    // an opener deepens the stack
    if (opens)
    {
        // no room left on the stack
        if (*_depth == _moved->count + 1u)
        {
            return false;
        }

        _stack[*_depth].opener = _c;
        _stack[*_depth].kind   = opens;
        _stack[*_depth].stmt   = D_INTERNAL_MOVED_NONE;
        _stack[*_depth].head   = D_INTERNAL_MOVED_NONE;
        _stack[*_depth].label  = false;
        ++*_depth;
    }

    return true;
}

/**
 * @brief Reads the code outside directives, bracket by bracket.
 *
 * @param[in,out] _moved  the moved lines.
 * @return true when read; false when the brackets go deeper than the stack, or
 *         memory runs out.
 */
static
bool
d_internal_moved_structure(
    struct dj_internal_moved* _moved
)
{
    const size_t n = _moved->count + 1u;

    _moved->opener    = malloc(n * sizeof(size_t));
    _moved->frame     = malloc(n * sizeof(size_t));
    _moved->stmt      = malloc(n * sizeof(size_t));
    _moved->head      = malloc(n * sizeof(size_t));
    _moved->label     = calloc(n,
                               sizeof(bool));
    _moved->label_end = calloc(n,
                               sizeof(bool));

    struct dj_internal_frame* const stack =
        malloc((n + 1u) * sizeof(struct dj_internal_frame));
    size_t                          depth = 1u;
    bool                            ok    = ( (_moved->opener)     &&
                                              (_moved->frame)      &&
                                              (_moved->stmt)       &&
                                              (_moved->head)       &&
                                              (_moved->label)      &&
                                              (_moved->label_end)  &&
                                              (stack) );

    for (size_t c = 0u;
         ( (ok)    &&
           (c < n) );
         ++c)
    {
        _moved->opener[c] = D_INTERNAL_MOVED_NONE;
        _moved->frame[c]  = D_INTERNAL_MOVED_NONE;
        _moved->stmt[c]   = D_INTERNAL_MOVED_NONE;
        _moved->head[c]   = D_INTERNAL_MOVED_NONE;
    }

    if (ok)
    {
        stack[0].opener = D_INTERNAL_MOVED_NONE;
        stack[0].kind   = 'f';
        stack[0].stmt   = D_INTERNAL_MOVED_NONE;
        stack[0].head   = D_INTERNAL_MOVED_NONE;
        stack[0].label  = false;
    }

    for (size_t c = 0u;
         ( (ok)                &&
           (c < _moved->count) );
         ++c)
    {
        const struct dj_token* const token =
            d_internal_moved_token(&_moved->before,
                                   c);
        const char closes = d_internal_moved_closes(token);

        // directives are left alone
        if (d_internal_moved_directive(_moved,
                                       c))
        {
            continue;
        }

        if (closes)
        {
            d_internal_moved_close(_moved,
                                   stack,
                                   &depth,
                                   c,
                                   closes);
        }
        else
        {
            ok = d_internal_moved_step(_moved,
                                       stack,
                                       &depth,
                                       c);
        }
    }

    free(stack);

    return ok;
}

/**
 * @brief Where code token `_c` stands on one side: its column, in code points.
 *
 * @param[in] _side  the side.
 * @param[in] _c     the code token's index.
 * @return the column, counted from 1.
 */
static
uint32_t
d_internal_moved_col(
    const struct dj_internal_side* _side,
    size_t                         _c
)
{
    return d_internal_moved_token(_side,
                                  _c)->span.column;
}

/**
 * @brief Whether code token `_c` begins its line on one side.
 *
 * @param[in] _side  the side.
 * @param[in] _c     the code token's index.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_moved_first(
    const struct dj_internal_side* _side,
    size_t                         _c
)
{
    return _side->first[_side->code[_c]];
}

/**
 * @brief The column the first token of code token `_c`'s line stands in, after.
 *
 * @param[in] _moved  the moved lines.
 * @param[in] _c      the code token's index.
 * @return the column, counted from 1.
 */
static
uint32_t
d_internal_moved_line_col(
    const struct dj_internal_moved* _moved,
    size_t                          _c
)
{
    const struct dj_internal_side* const after = &_moved->after;

    return after->file->tokens[after->line[after->code[_c]]].span.column;
}

/**
 * @brief How far the line code token `_c` was on moved: its first token's move,
 *        when that token is a code token beginning a line on both sides; false
 *        otherwise, when the line has no move of its own to compare with.
 *
 * @param[in]  _moved  the moved lines.
 * @param[in]  _c      the code token's index.
 * @param[out] _delta  receives how many columns it moved.
 * @param[out] _line   receives the line's number, after.
 * @return true when the line has a move of its own; false otherwise.
 */
static
bool
d_internal_moved_line_delta(
    const struct dj_internal_moved* _moved,
    size_t                          _c,
    int*                            _delta,
    uint32_t*                       _line
)
{
    const struct dj_internal_side* const before = &_moved->before;

    const size_t first = before->line[before->code[_c]];
    const size_t h     = before->of[first];

    if ( (h == D_INTERNAL_MOVED_NONE) ||
         (!d_internal_moved_first(&_moved->after,
                                  h)) )
    {
        return false;
    }

    *_delta = (int)d_internal_moved_col(&_moved->after,
                                        h) -
              (int)d_internal_moved_col(before,
                                        h);
    *_line  = d_internal_moved_token(&_moved->after,
                                     h)->span.line;

    return true;
}

/**
 * @brief One finding, as `after:line: what`.
 *
 * @param[in,out] _moved   the moved lines.
 * @param[in]     _line    the line's number, after.
 * @param[in]     _format  the format, as printf takes it, and its values.
 */
static
void
d_internal_moved_say(
    struct dj_internal_moved* _moved,
    uint32_t                  _line,
    const char*               _format,
    ...
)
{
    va_list args;

    va_start(args,
             _format);
    (void)fprintf(_moved->report,
                  "%s:%u: ",
                  _moved->after.file->path,
                  _line);
    (void)vfprintf(_moved->report,
                   _format,
                   args);
    (void)fprintf(_moved->report,
                  "\n");
    va_end(args);
    _moved->clean = false;

    return;
}

// dj_internal_expect
//   struct: where the layout puts a token given a line of its own, and the
// words that say what it stands under.
struct dj_internal_expect
{
    uint32_t    column;
    const char* under;
};

/**
 * @brief The code token before `_c` outside directives, or none.
 *
 * @param[in] _moved  the moved lines.
 * @param[in] _c      the code token's index.
 * @return the previous token's code index; D_INTERNAL_MOVED_NONE when there is
 *         none.
 */
static
size_t
d_internal_moved_previous(
    const struct dj_internal_moved* _moved,
    size_t                          _c
)
{
    // back past directives
    while (_c > 0u)
    {
        --_c;

        if (!d_internal_moved_directive(_moved,
                                        _c))
        {
            return _c;
        }
    }

    return D_INTERNAL_MOVED_NONE;
}

/**
 * @brief A token given a line inside a `(` or `[`: a level in from the line the
 *        bracket opens on, when its first token was given a line too; otherwise
 *        under that first token, beside the bracket.
 *
 * @param[in]  _moved   the moved lines.
 * @param[in]  _opener  the bracket's code index.
 * @param[out] _expect  receives where the token goes.
 */
static
void
d_internal_moved_expect_bracket(
    const struct dj_internal_moved* _moved,
    size_t                          _opener,
    struct dj_internal_expect*      _expect
)
{
    const size_t first = _opener + 1u;
    const bool   round =
        d_internal_tokens_is(d_internal_moved_token(&_moved->before,
                                                    _opener),
                             "(");

    if (d_internal_moved_first(&_moved->after,
                               first))
    {
        _expect->column = d_internal_moved_line_col(_moved,
                                                    _opener) + 4u;
        _expect->under  = "";

        return;
    }

    _expect->column = d_internal_moved_col(&_moved->after,
                                           first);
    _expect->under  = (round) ? " under the first token after its ("
                              : " under the first token after its [";

    return;
}

/**
 * @brief Where the layout puts code token `_c` on a line of its own, after:
 *        false where nothing says.
 *
 * @param[in]  _moved   the moved lines.
 * @param[in]  _c       the code token's index.
 * @param[out] _expect  receives where the token goes.
 * @return true when the layout says; false where nothing does.
 *
 * A closing bracket under the line its opener is on; a `{` under the line its
 * head begins on; `else`, `while` or `catch` under the `}` before it; inside a
 * `(` or `[`, as d_internal_moved_expect_bracket says; a statement a level in
 * from its block's line, or from its label's.
 *
 * Long as each place the layout gives a token is tried in turn, a few lines
 * each.
 */
static
bool
d_internal_moved_expect(
    const struct dj_internal_moved* _moved,
    size_t                          _c,
    struct dj_internal_expect*      _expect
)
{
    const struct dj_tokens_file* const file   = _moved->after.file;
    const struct dj_token* const       token  =
        d_internal_moved_token(&_moved->after,
                               _c);
    const size_t                       frame  = _moved->frame[_c];
    const size_t                       prev   =
        d_internal_moved_previous(_moved,
                                  _c);
    const struct dj_token* const       before =
        (prev != D_INTERNAL_MOVED_NONE)
            ? d_internal_moved_token(&_moved->after,
                                     prev)
            : NULL;
    const char                         kind   =
        (frame == D_INTERNAL_MOVED_NONE)
            ? 'f'
            : d_internal_moved_opens(d_internal_moved_token(&_moved->after,
                                                            frame));

    // a closer goes under its opener's line
    if ( (d_internal_moved_closes(token)) &&
         (_moved->opener[_c] != D_INTERNAL_MOVED_NONE) )
    {
        _expect->column = d_internal_moved_line_col(_moved,
                                                    _moved->opener[_c]);
        _expect->under  = " under the line its opener is on";

        return true;
    }

    // a { not first in its statement goes under its head
    if ( (d_internal_tokens_is(token,
                               "{"))  &&
         (kind != '(')                &&
         (kind != '[')                &&
         (_moved->head[_c] != _c)     &&
         (_moved->head[_c] != D_INTERNAL_MOVED_NONE) )
    {
        _expect->column = d_internal_moved_line_col(_moved,
                                                    _moved->head[_c]);
        _expect->under  = " under the line its head begins on";

        return true;
    }

    // else, while and catch go under the } before them
    if ( (before)                     &&
         (d_internal_tokens_is(before,
                               "}"))  &&
         ( (d_internal_tokens_word(file,
                                   token,
                                   "else"))   ||
           (d_internal_tokens_word(file,
                                   token,
                                   "while"))  ||
           (d_internal_tokens_word(file,
                                   token,
                                   "catch")) ) )
    {
        _expect->column = d_internal_moved_col(&_moved->after,
                                               prev);
        _expect->under  = " under the } before it";

        return true;
    }

    if ( (kind == '(') ||
         (kind == '[') )
    {
        d_internal_moved_expect_bracket(_moved,
                                        frame,
                                        _expect);

        return true;
    }

    // only a statement's first token has a place of its own
    if (_moved->stmt[_c] != _c)
    {
        return false;
    }

    _expect->under  = "";
    _expect->column =
        ( (prev != D_INTERNAL_MOVED_NONE) &&
          (_moved->label_end[prev]) )
            ? d_internal_moved_line_col(_moved,
                                        _moved->stmt[prev]) + 4u
        : (kind == 'f') ? 1u
                        : d_internal_moved_line_col(_moved,
                                                    frame) + 4u;

    return true;
}

/**
 * @brief A token given a line of its own: it stands where the layout puts it.
 *
 * @param[in] _moved  the moved lines.
 * @param[in] _c      the character.
 */
static
void
d_internal_moved_given(
    struct dj_internal_moved* _moved,
    size_t                    _c
)
{
    const struct dj_token* const token  = d_internal_moved_token(&_moved->after,
                                                                 _c);
    struct dj_internal_expect    expect = { 0u, "" };

    // a token not where it belongs
    if ( (d_internal_moved_expect(_moved,
                                  _c,
                                  &expect)) &&
         (token->span.column != expect.column) )
    {
        d_internal_moved_say(_moved,
                             token->span.line,
                             "%s '%.*s' was given a line and stands in "
                             "column %u, not in %u%s",
                             d_tokens_clang_name(_moved->after.file,
                                                 token),
                             (int)token->span.length,
                             _moved->after.file->source.text +
                                 token->span.offset,
                             token->span.column,
                             expect.column,
                             expect.under);
    }

    return;
}

/**
 * @brief A token that kept its line and must move as another line did:
 *        `_anchor`'s, named by `_what`.
 *
 * @param[in] _moved   the moved lines.
 * @param[in] _c       the token's code index.
 * @param[in] _anchor  the code index of the token it moves with.
 * @param[in] _what    what `_anchor` is, as a finding names it.
 *
 * Where the layout puts it is as good: a repair may bring a token to its place.
 */
static
void
d_internal_moved_follow(
    struct dj_internal_moved* _moved,
    size_t                    _c,
    size_t                    _anchor,
    const char*               _what
)
{
    const struct dj_token* const token  = d_internal_moved_token(&_moved->after,
                                                                 _c);
    const int                    moved  = (int)token->span.column -
                         (int)d_internal_moved_col(&_moved->before,
                                                   _c);
    struct dj_internal_expect    expect = { 0u, "" };
    int                          delta  = 0;
    uint32_t                     line   = 0u;

    if ( (!d_internal_moved_line_delta(_moved,
                                       _anchor,
                                       &delta,
                                       &line))  ||
         (moved == delta)                       ||
         ( (d_internal_moved_expect(_moved,
                                    _c,
                                    &expect)) &&
           (token->span.column == expect.column) ) )
    {
        return;
    }

    if (strcmp(_what,
               "statement") == 0)
    {
        d_internal_moved_say(_moved,
                             token->span.line,
                             "%s '%.*s' moved %+d, and the statement it "
                             "continues, on line %u, moved %+d",
                             d_tokens_clang_name(_moved->after.file,
                                                 token),
                             (int)token->span.length,
                             _moved->after.file->source.text +
                                 token->span.offset,
                             moved,
                             line,
                             delta);

        return;
    }

    d_internal_moved_say(_moved,
                         token->span.line,
                         "%s '%.*s' moved %+d, and %s moved %+d",
                         d_tokens_clang_name(_moved->after.file,
                                             token),
                         (int)token->span.length,
                         _moved->after.file->source.text + token->span.offset,
                         moved,
                         _what,
                         delta);

    return;
}

/**
 * @brief Whether code token `_a` stood on an earlier line than `_b`, before.
 *
 * @param[in] _moved  the moved lines.
 * @param[in] _a      the one token's code index.
 * @param[in] _b      the other's.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_moved_earlier(
    const struct dj_internal_moved* _moved,
    size_t                          _a,
    size_t                          _b
)
{
    return ( (_a != D_INTERNAL_MOVED_NONE) &&
             (d_internal_moved_token(&_moved->before,
                                     _a)->span.line <
              d_internal_moved_token(&_moved->before,
                                     _b)->span.line) );
}

/**
 * @brief A token that began its line before and after.
 *
 * @param[in] _moved  the moved lines.
 * @param[in] _c      the token's code index.
 * @return true when it moved as it belongs; false when it did not, said.
 *
 * A closing bracket moves as the line its opener is on; a token in a `(` or `[`
 * as the line the bracket opens on; a `{` as the line its head begins on; a
 * line continuing a statement as the statement's first line. True when none of
 * these holds it, and it begins a statement, for d_internal_moved_siblings.
 */
static
bool
d_internal_moved_kept(
    struct dj_internal_moved* _moved,
    size_t                    _c
)
{
    const struct dj_token* const token  =
        d_internal_moved_token(&_moved->before,
                               _c);
    const size_t                 frame  = _moved->frame[_c];
    const size_t                 opener = _moved->opener[_c];
    const char                   kind   =
        (frame == D_INTERNAL_MOVED_NONE)
            ? 'f'
            : d_internal_moved_opens(d_internal_moved_token(&_moved->before,
                                                            frame));

    if (d_internal_moved_closes(token))
    {
        if (d_internal_moved_earlier(_moved,
                                     opener,
                                     _c))
        {
            d_internal_moved_follow(_moved,
                                    _c,
                                    opener,
                                    "the line its opener is on");
        }

        return false;
    }

    if ( (kind == '(') ||
         (kind == '[') )
    {
        if (d_internal_moved_earlier(_moved,
                                     frame,
                                     _c))
        {
            d_internal_moved_follow(_moved,
                                    _c,
                                    frame,
                                    (kind == '(') ? "the line its ( is on"
                                                  : "the line its [ is on");
        }

        return false;
    }

    if ( (d_internal_tokens_is(token,
                               "{")) &&
         (_moved->head[_c] != _c) )
    {
        if (d_internal_moved_earlier(_moved,
                                     _moved->head[_c],
                                     _c))
        {
            d_internal_moved_follow(_moved,
                                    _c,
                                    _moved->head[_c],
                                    "the line its head begins on");
        }

        return false;
    }

    if (_moved->stmt[_c] != _c)
    {
        if (d_internal_moved_earlier(_moved,
                                     _moved->stmt[_c],
                                     _c))
        {
            d_internal_moved_follow(_moved,
                                    _c,
                                    _moved->stmt[_c],
                                    "statement");
        }

        return false;
    }

    return true;
}

/**
 * @brief Statements that stood in one column of one block stand in one column
 *        still: each against the first of them, labels apart from statements.
 *
 * @param[in] _moved  the moved lines.
 * @param[in] _heads  the statements' code indices, in order.
 * @param[in] _count  how many `_heads` holds.
 * @return true when they stand in one column; false when they do not, said.
 *
 * `_heads` holds the statements' code indices, in order.
 */
static
bool
d_internal_moved_siblings(
    struct dj_internal_moved* _moved,
    const size_t*             _heads,
    size_t                    _count
)
{
    size_t* const anchors = malloc(((_count) ? _count : 1u) * sizeof(size_t));
    size_t        groups  = 0u;

    if (!anchors)
    {
        return false;
    }

    for (size_t at = 0u; at < _count; ++at)
    {
        const size_t   c      = _heads[at];
        const uint32_t column = d_internal_moved_col(&_moved->before,
                                                     c);
        size_t         g      = 0u;

        while ( (g < groups) &&
                ( (_moved->frame[anchors[g]] != _moved->frame[c])  ||
                  (_moved->label[anchors[g]] != _moved->label[c])  ||
                  (d_internal_moved_col(&_moved->before,
                                        anchors[g]) !=
                   column) ) )
        {
            ++g;
        }

        // the first of its group is the anchor
        if (g == groups)
        {
            anchors[groups++] = c;

            continue;
        }

        const struct dj_token* const token =
            d_internal_moved_token(&_moved->after,
                                   c);
        const struct dj_token* const first =
            d_internal_moved_token(&_moved->after,
                                   anchors[g]);

        // siblings start in the same column
        if (token->span.column != first->span.column)
        {
            d_internal_moved_say(_moved,
                                 token->span.line,
                                 "%s '%.*s' stood in column %u with line %u "
                                 "and no longer does: %u and %u",
                                 d_tokens_clang_name(_moved->after.file,
                                                     token),
                                 (int)token->span.length,
                                 _moved->after.file->source.text +
                                     token->span.offset,
                                 column,
                                 first->span.line,
                                 token->span.column,
                                 first->span.column);
        }
    }

    free(anchors);

    return true;
}

/**
 * @brief How far a line moved whose first token, before, is token `_r`: a code
 *        token by its index, a comment by `_map`; false when it begins no line
 *        after.
 *
 * @param[in]  _moved  the moved lines.
 * @param[in]  _map    each comment's token index, by comment.
 * @param[in]  _r      the line's first token, before.
 * @param[out] _delta  receives how many columns it moved.
 * @param[out] _line   receives the line's number, after.
 * @return true when the line begins a line after; false otherwise.
 */
static
bool
d_internal_moved_ref(
    const struct dj_internal_moved* _moved,
    const size_t*                   _map,
    size_t                          _r,
    int*                            _delta,
    uint32_t*                       _line
)
{
    const struct dj_tokens_file* const before = _moved->before.file;
    const struct dj_tokens_file* const after  = _moved->after.file;
    const size_t                       c      = _moved->before.of[_r];

    const size_t a = (c != D_INTERNAL_MOVED_NONE) ? _moved->after.code[c]
                                                  : _map[_r];

    if ( (a == D_INTERNAL_MOVED_NONE) ||
         (!_moved->after.first[a]) )
    {
        return false;
    }

    *_delta = (int)after->tokens[a].span.column -
              (int)before->tokens[_r].span.column;
    *_line  = after->tokens[a].span.line;

    return true;
}

/**
 * @brief A comment on a line of its own, before and after: if it stood in the
 *        column of the line after it, it moves as that line did; if not, and it
 *        stood in the column of the line before it, as that one did.
 *
 * @param[in] _moved  the moved lines.
 * @param[in] _map    each comment's token index, by comment.
 * @param[in] _k      the comment's index.
 */
static
void
d_internal_moved_comment(
    struct dj_internal_moved* _moved,
    const size_t*             _map,
    size_t                    _k
)
{
    const struct dj_tokens_file* const before = _moved->before.file;
    const struct dj_token* const       k      = &before->tokens[_k];
    const struct dj_token* const       to     =
        &_moved->after.file->tokens[_map[_k]];

    const int moved = (int)to->span.column - (int)k->span.column;
    size_t    next  = _k + 1u;
    int       delta = 0;
    uint32_t  line  = 0u;

    while ( (next < before->count) &&
            (before->tokens[next].span.line <= k->end_line) )
    {
        ++next;
    }

    if ( (next < before->count)                                &&
         (before->tokens[next].span.column == k->span.column)  &&
         (d_internal_moved_ref(_moved,
                               _map,
                               next,
                               &delta,
                               &line)) )
    {
        // a comment must move with the code it sits by
        if (moved != delta)
        {
            d_internal_moved_say(_moved,
                                 to->span.line,
                                 "a comment stood in the column of the line "
                                 "after it, line %u, which moved %+d; it "
                                 "moved %+d",
                                 line,
                                 delta,
                                 moved);
        }

        return;
    }

    const size_t prev = (_k > 0u) ? _moved->before.line[_k - 1u]
                                  : D_INTERNAL_MOVED_NONE;

    if ( (prev != D_INTERNAL_MOVED_NONE)                       &&
         (before->tokens[prev].span.column == k->span.column)  &&
         (d_internal_moved_ref(_moved,
                               _map,
                               prev,
                               &delta,
                               &line))                         &&
         (moved != delta) )
    {
        d_internal_moved_say(_moved,
                             to->span.line,
                             "a comment stood in the column of the line "
                             "before it, line %u, which moved %+d; it moved "
                             "%+d",
                             line,
                             delta,
                             moved);
    }

    return;
}

/**
 * @brief Pairs the comments of the two files: between the same two code tokens,
 *        as many on each side, in order.
 *
 * @param[in] _moved  the moved lines.
 * @return true when every paired comment moved as it belongs; false otherwise,
 *         said.
 *
 * A repair that rewrote the comments between two tokens into more or fewer
 * leaves those unpaired, and unchecked. Then checks each paired comment that
 * has a line of its own on both sides.
 */
static
bool
d_internal_moved_comments(
    struct dj_internal_moved* _moved
)
{
    const struct dj_tokens_file* const before = _moved->before.file;
    const struct dj_tokens_file* const after  = _moved->after.file;

    size_t* const map = malloc(((before->count) ? before->count : 1u) *
                               sizeof(size_t));
    size_t        b   = 0u;
    size_t        a   = 0u;

    // no room for the map
    if (!map)
    {
        return false;
    }

    for (size_t at = 0u; at < before->count; ++at)
    {
        map[at] = D_INTERNAL_MOVED_NONE;
    }

    while ( (b <= before->count) &&
            (a <= after->count) )
    {
        size_t eb = b;
        size_t ea = a;

        // the comments between two code tokens, before
        while ( (eb < before->count) &&
                (before->tokens[eb].kind == D_TOKEN_COMMENT) )
        {
            ++eb;
        }

        // and after
        while ( (ea < after->count) &&
                (after->tokens[ea].kind == D_TOKEN_COMMENT) )
        {
            ++ea;
        }

        // paired one to one when there are as many
        for (size_t at = 0u;
             ( (eb - b == ea - a) &&
               (at < eb - b) );
             ++at)
        {
            map[b + at] = a + at;
        }

        b = eb + 1u;
        a = ea + 1u;
    }

    for (size_t at = 0u; at < before->count; ++at)
    {
        if ( (map[at] != D_INTERNAL_MOVED_NONE)  &&
             (_moved->before.first[at])          &&
             (_moved->after.first[map[at]]) )
        {
            d_internal_moved_comment(_moved,
                                     map,
                                     at);
        }
    }

    free(map);

    return true;
}

/**
 * @brief Whether the two files hold the same code tokens, which pairing them by
 *        their place in order needs.
 *
 * @param[in] _moved  the moved lines.
 * @return true if so; false otherwise.
 */
static
bool
d_internal_moved_same_code(
    const struct dj_internal_moved* _moved
)
{
    for (size_t c = 0u; c < _moved->count; ++c)
    {
        const struct dj_token* const x = d_internal_moved_token(&_moved->before,
                                                                c);
        const struct dj_token* const y = d_internal_moved_token(&_moved->after,
                                                                c);

        // a code token that is not the same
        if ( (x->kind != y->kind) ||
             (!d_internal_tokens_same_text(_moved->before.file,
                                           x,
                                           _moved->after.file,
                                           y)) )
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Every line's first token, after, held to what it belongs with; then
 *        the statements against their siblings, and the comments.
 *
 * @param[in] _moved  the moved lines.
 * @return true when every line moved as it belongs; false otherwise, each said.
 */
static
bool
d_internal_moved_lines(
    struct dj_internal_moved* _moved
)
{
    size_t* const heads = malloc(((_moved->count) ? _moved->count : 1u) *
                                 sizeof(size_t));
    size_t        count = 0u;

    if (!heads)
    {
        return false;
    }

    for (size_t c = 0u; c < _moved->count; ++c)
    {
        // only the first token on a line, outside directives
        if ( (d_internal_moved_directive(_moved,
                                         c)) ||
             (!d_internal_moved_first(&_moved->after,
                                      c)) )
        {
            continue;
        }

        // a token that newly starts a line
        if (!d_internal_moved_first(&_moved->before,
                                    c))
        {
            d_internal_moved_given(_moved,
                                   c);
        }
        else if (d_internal_moved_kept(_moved,
                                       c))
        {
            heads[count++] = c;
        }
    }

    const bool ok = ( (d_internal_moved_siblings(_moved,
                                                 heads,
                                                 count)) &&
                      (d_internal_moved_comments(_moved)) );

    free(heads);

    return ok;
}

/**
 * @brief What the check made.
 *
 * @param[in] _moved  the moved lines.
 */
static
void
d_internal_moved_free(
    struct dj_internal_moved* _moved
)
{
    d_internal_side_free(&_moved->before);
    d_internal_side_free(&_moved->after);
    free(_moved->opener);
    free(_moved->frame);
    free(_moved->stmt);
    free(_moved->head);
    free(_moved->label);
    free(_moved->label_end);

    return;
}

/**
 * @brief The check over two lexed files.
 *
 * @param[in]     _before  the one file.
 * @param[in]     _after   the other.
 * @param[in,out] _report  the stream a difference is said on.
 * @return 0 when it holds; 1 when it doesn't, having said where.
 */
static
int
d_internal_moved_files(
    const struct dj_tokens_file* _before,
    const struct dj_tokens_file* _after,
    FILE*                        _report
)
{
    struct dj_internal_moved moved  = {0};
    int                      result = 2;

    memset(&moved,
           0,
           sizeof(moved));
    moved.report = _report;
    moved.clean  = true;

    if ( (d_internal_side_build(&moved.before,
                                _before)) &&
         (d_internal_side_build(&moved.after,
                                _after)) )
    {
        size_t in_after = 0u;

        for (size_t at = 0u; at < _after->count; ++at)
        {
            in_after += (_after->tokens[at].kind != D_TOKEN_COMMENT) ? 1u : 0u;
        }

        for (size_t at = 0u; at < _before->count; ++at)
        {
            moved.count += (_before->tokens[at].kind != D_TOKEN_COMMENT) ? 1u
                                                                         : 0u;
        }

        // different code: the lines did not only move
        if ( (moved.count != in_after) ||
             (!d_internal_moved_same_code(&moved)) )
        {
            (void)fprintf(_report,
                          "%s: not the same tokens as %s, and only "
                          "files that are can be compared line by line\n",
                          _after->path,
                          _before->path);
            result = 1;
        }
        else if ( (d_internal_moved_structure(&moved)) &&
                  (d_internal_moved_lines(&moved)) )
        {
            result = (moved.clean) ? 0 : 1;
        }
    }

    if (result == 2)
    {
        (void)fprintf(_report,
                      "%s: out of memory\n",
                      _after->path);
    }

    d_internal_moved_free(&moved);

    return result;
}

/*
d_tokens_moved
  Reads both files and checks the second against the first.
*/
int
d_tokens_moved(
    const char* _before,
    const char* _after,
    FILE*       _report
)
{
    struct dj_tokens_file before = {0};
    struct dj_tokens_file after  = {0};

    // a file that cannot be lexed
    if (!d_tokens_read(&before,
                       _before,
                       _report))
    {
        return 2;
    }

    if (!d_tokens_read(&after,
                       _after,
                       _report))
    {
        d_tokens_free(&before);

        return 2;
    }

    const int result = d_internal_moved_files(&before,
                                              &after,
                                              _report);

    d_tokens_free(&before);
    d_tokens_free(&after);

    return result;
}
