/*******************************************************************************
* djinterp [tools]                                              desc_gen_write.c
*
*   desc_gen's pieces of writing, as gen_desc.py wrote them: djinterp's banner,
* its paragraphs filled as Python's textwrap fills them; a C string literal
* of UTF-8 text, and string literals packed into lines; a name made a C
* identifier; a feature constant in hex; and a file made, kept for the run's
* end.
*
*
* path:      /src/djinterp/tools/desc_gen/desc_gen_write.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.11
*******************************************************************************/
#include "../../../../inc/djinterp/tools/desc_gen/desc_gen.h"  // corresponding header

// std
#include <string.h>  // memcmp, memcpy, strchr, strcmp, strlen, strncmp, strrchr


/*
TABLE OF CONTENTS
=================
1.  THE BANNER
2.  C TEXT
3.  NAMES AND NUMBERS
4.  EMPTY LINES
5.  FILES
*/


//==============================================================================
// 1.  THE BANNER
//==============================================================================

// D_DESC_GEN_ME
//   constant: the generator, as the files it makes name it.
#ifndef D_DESC_GEN_ME
    #define D_DESC_GEN_ME "desc_gen"
#endif  // D_DESC_GEN_ME

// D_DESC_GEN_CREATED
//   constant: the made files' banners' created date.
#define D_DESC_GEN_CREATED "2026.11.25"

// D_DESC_GEN_REVISED
//   constant: the made files' banners' revised date.
#ifndef D_DESC_GEN_REVISED
    #define D_DESC_GEN_REVISED "2026.12.11"
#endif  // D_DESC_GEN_REVISED

// D_DESC_GEN_AUTHOR
//   constant: the made files' banners' author.
#define D_DESC_GEN_AUTHOR "Samuel 'teer' Neal-Blim"

// D_INTERNAL_DESC_GEN_WIDTH
//   constant: the width a banner's paragraph is filled to, its "*" aside.
#define D_INTERNAL_DESC_GEN_WIDTH 78u

/**
 * @brief A made file's tag in its banner, "[c][desc]", from its path: its
 *        language by its extension or its folder, and its first folder past
 *        djinterp/ and c/ or cpp/.
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _path  the file's path under the root.
 * @return the tag, or NULL for no memory, said.
 */
static
const char*
d_internal_desc_gen_tag(
    struct dj_desc_gen* _gen,
    const char*         _path
)
{
    struct dj_desc_gen_text tag   = { NULL, 0u, 0u, 0u };
    const char*             last  = strrchr(_path,
                                            '/');
    const char*             at    = strchr(_path,
                                           '/');
    const size_t            size  = strlen(_path);
    const char*             lang  = ( (size > 2u) &&
                                      ( (strcmp(_path + size - 2u,
                                                ".h") == 0) ||
                                        (strcmp(_path + size - 2u,
                                                ".c") == 0) ) ) ? "c"
                                                                : "cpp";
    size_t                  first = 0u;

    // past the top folder: djinterp/, then c/ or cpp/
    at = (at != NULL) ? (at + 1) : _path;

    if ( (at < last) &&
         (strncmp(at,
                  "djinterp/",
                  9u) == 0) )
    {
        at += 9;
    }

    if ( (at < last) &&
         ( (strncmp(at,
                    "c/",
                    2u) == 0) ||
           (strncmp(at,
                    "cpp/",
                    4u) == 0) ) )
    {
        lang = (at[1] == '/') ? "c" : "cpp";
        at  += (at[1] == '/') ? 2 : 4;
    }

    first = (at < last) ? (size_t)(strchr(at,
                                          '/') - at)
                        : 0u;

    return (d_desc_gen_format(_gen,
                              &tag,
                              (at < last) ? "[%s][%.*s]" : "[%s]",
                              lang,
                              (int)first,
                              at) == 0) ? tag.data : NULL;
}

// dj_internal_desc_gen_chunks
//   struct: a paragraph as textwrap's chunks: its words, a space between
// each two; the chunk next, and the bytes of it already put.
struct dj_internal_desc_gen_chunks
{
    const struct dj_desc_gen_array* words;
    size_t                          total;
    size_t                          next;
    size_t                          cut;
};

/**
 * @brief The characters left of a chunk: a word's past its cut, or a
 *        space's one.
 *
 * @param[in] _chunks  the chunks.
 * @param[in] _at      the chunk, below their total.
 * @return the characters.
 */
static
size_t
d_internal_desc_gen_chunk_chars(
    const struct dj_internal_desc_gen_chunks* _chunks,
    size_t                                    _at
)
{
    const char* word = NULL;

    // a space
    if ( (_at % 2u) != 0u)
    {
        return 1u;
    }

    word = d_desc_gen_str(_chunks->words,
                          _at / 2u) + ( (_at == _chunks->next) ? _chunks->cut
                                                               : 0u);

    return d_desc_gen_chars(word,
                            strlen(word));
}

/**
 * @brief Fills one line as Python's textwrap fills it: the chunks that fit
 *        the width; then, where the next is longer than the width, as much
 *        of it as the room left; then the last chunk dropped where it is
 *        white space or empty.
 *
 * @param[in,out] _gen     the run's memory.
 * @param[in,out] _chunks  the chunks; past those put.
 * @param[in]     _width   the line's width.
 * @param[out]    _line    the line's text, past its indent.
 * @return 0, or -1 for no memory, said.
 */
static
int
d_internal_desc_gen_fill_line(
    struct dj_desc_gen*                 _gen,
    struct dj_internal_desc_gen_chunks* _chunks,
    size_t                              _width,
    struct dj_desc_gen_text*            _line
)
{
    size_t used = 0u;
    size_t last = 0u;
    int    kind = 0;
    int    held = d_desc_gen_put(_gen,
                                 _line,
                                 "",
                                 0u);

    // each chunk that fits
    while ( (held == 0) &&
            (_chunks->next < _chunks->total) &&
            (used + d_internal_desc_gen_chunk_chars(_chunks,
                                                    _chunks->next) <=
             _width) )
    {
        const int   space = ( (_chunks->next % 2u) != 0u);
        const char* text  = space ? " "
                                  : (d_desc_gen_str(_chunks->words,
                                                    _chunks->next / 2u) +
                                     _chunks->cut);

        used          += d_internal_desc_gen_chunk_chars(_chunks,
                                                         _chunks->next);
        last           = strlen(text);
        kind           = space ? 2 : 1;
        held           = d_desc_gen_put(_gen,
                                        _line,
                                        text,
                                        last);
        _chunks->cut   = 0u;
        _chunks->next += 1u;
    }

    // a chunk longer than the width: as much as the room left
    if ( (held == 0) &&
         (_chunks->next < _chunks->total) &&
         (d_internal_desc_gen_chunk_chars(_chunks,
                                          _chunks->next) > _width) )
    {
        const char* const word  = d_desc_gen_str(_chunks->words,
                                                 _chunks->next / 2u) +
                                  _chunks->cut;
        const size_t      room  = _width - used;
        size_t            bytes = 0u;
        size_t            count = 0u;

        // its first characters, as many as the room
        for (count = 0u; count < room; ++count)
        {
            bytes += d_desc_gen_char_size(word,
                                          strlen(word),
                                          bytes);
        }

        last          = bytes;
        kind          = (bytes > 0u) ? 1 : 3;
        held          = d_desc_gen_put(_gen,
                                       _line,
                                       word,
                                       bytes);
        _chunks->cut += bytes;
    }

    // the last chunk dropped where it is a space or empty
    if ( (kind == 2) ||
         (kind == 3) )
    {
        _line->size             -= last;
        _line->data[_line->size] = '\0';
        kind                     = (kind == 2) ? 4 : 5;
    }

    _line->lines = (kind == 0) ||
                   (kind == 5 &&
                    _line->size == 0u) ? 0u
                                                                   : 1u;

    return held;
}

/**
 * @brief Fills a paragraph's words into lines as Python's
 *        textwrap.wrap(text, 78, initial_indent="   ",
 *        break_on_hyphens=False) did, and puts each line in the banner,
 *        "*" before the first and "* " before the rest.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in,out] _out    the banner.
 * @param[in]     _words  the paragraph's words (const char*).
 * @return 0, or -1 for no memory, said.
 */
static
int
d_internal_desc_gen_fill(
    struct dj_desc_gen*             _gen,
    struct dj_desc_gen_text*        _out,
    const struct dj_desc_gen_array* _words
)
{
    struct dj_internal_desc_gen_chunks chunks;  // filled before it is read
    size_t                             lines = 0u;
    int                                held  = 0;

    chunks.words = _words;
    chunks.total = (_words->count > 0u) ? ((_words->count * 2u) - 1u) : 0u;
    chunks.next  = 0u;
    chunks.cut   = 0u;

    // each line, while a chunk is left
    while ( (held == 0) &&
            (chunks.next < chunks.total) )
    {
        struct dj_desc_gen_text line = { NULL, 0u, 0u, 0u };

        // a space at a line's start, but the first's, dropped
        if ( (lines > 0u) &&
             ( (chunks.next % 2u) != 0u) )
        {
            chunks.next += 1u;
        }

        held = d_internal_desc_gen_fill_line(
            _gen,
            &chunks,
            D_INTERNAL_DESC_GEN_WIDTH - ( (lines == 0u) ? 3u : 0u),
            &line);

        // a line made: put
        if ( (held == 0) &&
             (line.lines != 0u) )
        {
            held = d_desc_gen_line(_gen,
                                   _out,
                                   (lines == 0u) ? "*   %s" : "* %s",
                                   line.data);
            ++lines;
        }
    }

    return held;
}

/*
d_desc_gen_banner
  Puts djinterp's banner, as gen_desc.py made it, in a file's text: its tag and
name, its paragraphs filled, its path, author and dates.
*/
int
d_desc_gen_banner(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _out,
    const char*              _path,
    const char* const*       _paragraphs,
    size_t                   _count
)
{
    const char* const tag   = d_internal_desc_gen_tag(_gen,
                                                      _path);
    const char* const slash = strrchr(_path,
                                      '/');
    const char* const name  = (slash != NULL) ? (slash + 1) : _path;
    const int         head  = (tag != NULL) ? (int)(11u + strlen(tag) + 1u)
                                            : 0;
    size_t            i     = 0u;
    int               held  = (tag != NULL) ? 0 : -1;

    held = (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "/%s",
                                         "*************************************"
                                         "*************************************"
                                         "*****")
                       : -1;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "* djinterp %s %*s",
                                         tag,
                                         80 - head,
                                         name)
                       : -1;
    held = (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "*")
                       : -1;

    // each paragraph, a "*" line between two
    for (i = 0u;
         ( (held == 0) &&
           (i < _count) );
         ++i)
    {
        struct dj_desc_gen_array words;  // filled before it is read

        d_desc_gen_array_init(&words,
                              sizeof(const char*));
        held = (i > 0u) ? d_desc_gen_line(_gen,
                                          _out,
                                          "*")
                        : 0;
        held = (held == 0) ? d_desc_gen_split(_gen,
                                              _paragraphs[i],
                                              &words)
                           : -1;
        held = (held == 0) ? d_internal_desc_gen_fill(_gen,
                                                      _out,
                                                      &words)
                           : -1;
    }

    held = (held == 0)
               ? d_desc_gen_line(_gen,
                                 _out,
                                 "*\n*\n* path:      /%s\n* link(s):   TBA\n"
                                 "* author(s): %s%*s\n*%79s\n%s/",
                                 _path,
                                 D_DESC_GEN_AUTHOR,
                                 (int)(80u - 13u -
                                       (sizeof(D_DESC_GEN_AUTHOR) - 1u)),
                                 "created: " D_DESC_GEN_CREATED,
                                 "revised: " D_DESC_GEN_REVISED,
                                 "*************************************"
                                 "*************************************"
                                 "*****")
               : -1;

    _out->lines += (held == 0) ? 6u : 0u;

    return held;
}

/*
d_desc_gen_generated
  The line a made file's banner says it was made by.
*/
const char*
d_desc_gen_generated(
    struct dj_desc_gen* _gen,
    const char*         _sources
)
{
    struct dj_desc_gen_text text = { NULL, 0u, 0u, 0u };

    return (d_desc_gen_format(_gen,
                              &text,
                              "GENERATED by %s from %s: edit those and run "
                              "it again, not this file.",
                              D_DESC_GEN_ME,
                              _sources) == 0) ? text.data : NULL;
}


//==============================================================================
// 2.  C TEXT
//==============================================================================

/*
d_desc_gen_c_string
  A C string literal of UTF-8 text: ASCII, each other byte (and each byte below
32) a hex escape; a hex digit after one starts a new literal, which C joins.
*/
const char*
d_desc_gen_c_string(
    struct dj_desc_gen* _gen,
    const char*         _text
)
{
    struct dj_desc_gen_text out       = { NULL, 0u, 0u, 0u };
    const unsigned char*    at        = (const unsigned char*)_text;
    int                     after_hex = 0;
    int                     held      = d_desc_gen_put(_gen,
                                                       &out,
                                                       "\"",
                                                       1u);

    // each byte
    for (;
         ( (held == 0) &&
           (*at != '\0') );
         ++at)
    {
        const unsigned char c = *at;

        // outside printable ASCII: a hex escape
        if ( (c >= 127u) ||
             (c < 32u) )
        {
            held      = d_desc_gen_format(_gen,
                                          &out,
                                          "\\x%02X",
                                          (unsigned)c);
            after_hex = 1;
            continue;
        }

        // a hex digit after an escape: a new literal
        if ( (after_hex != 0) &&
             ( ( (c >= '0') &&
                 (c <= '9') ) ||
               ( (c >= 'a') &&
                 (c <= 'f') ) ||
               ( (c >= 'A') &&
                 (c <= 'F') ) ) )
        {
            held = d_desc_gen_put(_gen,
                                  &out,
                                  "\" \"",
                                  3u);
        }

        after_hex = 0;
        held      = (held == 0)
                        ? ( ( (c == '\\') ||
                              (c == '"') )
                                ? d_desc_gen_format(_gen,
                                                    &out,
                                                    "\\%c",
                                                    c)
                                : d_desc_gen_put(_gen,
                                                 &out,
                                                 (const char*)at,
                                                 1u) )
                        : -1;
    }

    held = (held == 0) ? d_desc_gen_put(_gen,
                                        &out,
                                        "\"",
                                        1u)
                       : -1;

    return (held == 0) ? out.data : NULL;
}

/*
d_desc_gen_c_strings
  String literals, each followed by a comma, packed into lines of 79 at most,
each indented four spaces.
*/
int
d_desc_gen_c_strings(
    struct dj_desc_gen*             _gen,
    struct dj_desc_gen_text*        _out,
    const struct dj_desc_gen_array* _items,
    int                             _null
)
{
    struct dj_desc_gen_text line = { NULL, 0u, 0u, 0u };
    const size_t            all  = _items->count + ( (_null != 0) ? 1u : 0u);
    size_t                  i    = 0u;
    int                     held = d_desc_gen_put(_gen,
                                                  &line,
                                                  "    ",
                                                  4u);

    // each literal: on the line, or a new one where it passes 79
    for (i = 0u;
         ( (held == 0) &&
           (i < all) );
         ++i)
    {
        const char* const lit = (i < _items->count)
                                    ? d_desc_gen_c_string(_gen,
                                                          d_desc_gen_str(_items,
                                                                         i))
                                    : "NULL";
        const size_t      size = (lit != NULL) ? (strlen(lit) + 1u) : 0u;

        held = (lit != NULL) ? 0 : -1;

        // past 79 on a line that holds one: the line put, a new one
        if ( (held == 0) &&
             (line.size + size + 1u > 79u) &&
             (line.size > 4u) )
        {
            line.data[--line.size] = '\0';
            held                   = d_desc_gen_line(_gen,
                                                     _out,
                                                     "%s",
                                                     line.data);
            line.size              = 4u;
            line.data[4]           = '\0';
        }

        held = (held == 0) ? d_desc_gen_format(_gen,
                                               &line,
                                               "%s, ",
                                               lit)
                           : -1;
    }

    // the last line, where it holds one
    if ( (held == 0) &&
         (line.size > 4u) )
    {
        line.data[--line.size] = '\0';
        held                   = d_desc_gen_line(_gen,
                                                 _out,
                                                 "%s",
                                                 line.data);
    }

    return held;
}


//==============================================================================
// 3.  NAMES AND NUMBERS
//==============================================================================

/*
d_desc_gen_ident
  A name made an identifier: each character but an ASCII letter or digit an "_",
then in capitals or small letters as asked.
*/
const char*
d_desc_gen_ident(
    struct dj_desc_gen* _gen,
    const char*         _text,
    int                 _case
)
{
    struct dj_desc_gen_text out  = { NULL, 0u, 0u, 0u };
    const size_t            size = strlen(_text);
    size_t                  at   = 0u;
    int                     held = d_desc_gen_put(_gen,
                                                  &out,
                                                  "",
                                                  0u);

    // each character
    while ( (held == 0) &&
            (at < size) )
    {
        char c = _text[at];

        // a letter in the case asked, a digit, or "_" for the rest
        if ( (c >= 'a') &&
             (c <= 'z') )
        {
            c = (_case > 0) ? (char)(c - 'a' + 'A') : c;
        }
        else if ( (c >= 'A') &&
                  (c <= 'Z') )
        {
            c = (_case < 0) ? (char)(c - 'A' + 'a') : c;
        }
        else if ( (c < '0') ||
                  (c > '9') )
        {
            c = '_';
        }

        held = d_desc_gen_put(_gen,
                              &out,
                              &c,
                              1u);
        at  += d_desc_gen_char_size(_text,
                                    size,
                                    at);
    }

    return (held == 0) ? out.data : NULL;
}

/*
d_desc_gen_upper
  A name in capitals, for a constant's: refused where it holds a character
outside ASCII, which Python's upper made a name C does not take.
*/
const char*
d_desc_gen_upper(
    struct dj_desc_gen* _gen,
    const char*         _text,
    const char*         _where
)
{
    char* const out = d_desc_gen_copy(_gen,
                                      _text,
                                      strlen(_text));
    char*       c   = out;

    // each byte
    for (;
         ( (c != NULL) &&
           (*c != '\0') );
         ++c)
    {
        // outside ASCII: refused
        if ((unsigned char)*c >= 0x80u)
        {
            (void)d_desc_gen_fail(_gen,
                                  "%s: \"%s\" is outside ASCII, and a C "
                                  "constant's name is not",
                                  _where,
                                  _text);

            return NULL;
        }

        // a small letter: a capital
        if ( (*c >= 'a') &&
             (*c <= 'z') )
        {
            *c = (char)(*c - 'a' + 'A');
        }
    }

    return out;
}

/*
d_desc_gen_cpp_name
  A C++ identifier for a name: its letters and digits in small letters, others
"_", a keyword (case, and, new) with an "_" after.
*/
const char*
d_desc_gen_cpp_name(
    struct dj_desc_gen* _gen,
    const char*         _text
)
{
    static const char* const keywords[] =
    {
        "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand",
        "bitor", "bool", "break", "case", "catch", "char", "char8_t",
        "char16_t", "char32_t", "class", "compl", "concept", "const",
        "consteval", "constexpr", "constinit", "const_cast", "continue",
        "co_await", "co_return", "co_yield", "decltype", "default",
        "delete", "do", "double", "dynamic_cast", "else", "enum",
        "explicit", "export", "extern", "false", "float", "for", "friend",
        "goto", "if", "inline", "int", "long", "mutable", "namespace",
        "new", "noexcept", "not", "not_eq", "nullptr", "operator", "or",
        "or_eq", "private", "protected", "public", "register",
        "reinterpret_cast", "requires", "return", "short", "signed",
        "sizeof", "static", "static_assert", "static_cast", "struct",
        "switch", "template", "this", "thread_local", "throw", "true",
        "try", "typedef", "typeid", "typename", "union", "unsigned",
        "using", "virtual", "void", "volatile", "wchar_t", "while", "xor",
        "xor_eq", NULL
    };
    const char* const name = d_desc_gen_ident(_gen,
                                              _text,
                                              -1);
    size_t            i    = 0u;

    // a keyword: an "_" after it
    for (i = 0u;
         ( (name != NULL) &&
           (keywords[i] != NULL) );
         ++i)
    {
        // this one
        if (strcmp(name,
                   keywords[i]) == 0)
        {
            struct dj_desc_gen_text out = { NULL, 0u, 0u, 0u };

            return (d_desc_gen_format(_gen,
                                      &out,
                                      "%s_",
                                      name) == 0) ? out.data : NULL;
        }
    }

    return name;
}

/*
d_desc_gen_hexu
  A feature constant: 32 bits as 0x...u, wider through UINT64_C, which only a
build with a 64-bit feature word reaches.
*/
const char*
d_desc_gen_hexu(
    struct dj_desc_gen* _gen,
    uint64_t            _value
)
{
    struct dj_desc_gen_text out = { NULL, 0u, 0u, 0u };

    return (d_desc_gen_format(_gen,
                              &out,
                              (_value > 0xFFFFFFFFu) ? "UINT64_C(0x%016llX)"
                                                     : "0x%08llXu",
                              (unsigned long long)_value) == 0) ? out.data
                                                                : NULL;
}

/*
d_desc_gen_rule_line
  Puts a section's heading: its rule, its title, its rule.
*/
int
d_desc_gen_rule_line(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _out,
    const char*              _title
)
{
    static const char rule[] =
        "//=============================================================="
        "================";
    int held = d_desc_gen_line(_gen,
                               _out,
                               "%s",
                               rule);

    held = (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "// %s",
                                         _title)
                       : -1;

    return (held == 0) ? d_desc_gen_line(_gen,
                                         _out,
                                         "%s",
                                         rule)
                       : -1;
}


//==============================================================================
// 4.  EMPTY LINES
//==============================================================================

// D_INTERNAL_DESC_GEN_NONE
//   constant: no line.
#define D_INTERNAL_DESC_GEN_NONE ((size_t)-1)

// D_INTERNAL_DESC_GEN_CLOSE
//   constant: the room a raw string's closing text takes, at most: ")",
// 16 characters of 4 bytes, '"' and the end.
#define D_INTERNAL_DESC_GEN_CLOSE 67u

// dj_internal_desc_gen_row
//   struct: a line of a made file, as the empty-line rule reads it.
struct dj_internal_desc_gen_row
{
    const char* at;   // its first byte
    size_t      n;    // its bytes, its '\n' left out
    int         raw;  // inside a raw string: never touched
};

/**
 * @brief Whether a line is empty, or white space only, as Python's strip
 *        reads it.
 *
 * @param[in] _row  the line.
 * @return 1 or 0.
 */
static
int
d_internal_desc_gen_blank(
    const struct dj_internal_desc_gen_row* _row
)
{
    size_t i    = 0u;
    size_t step = 0u;

    // each character, while it is white space
    for (i = 0u; i < _row->n; i += step)
    {
        step = d_desc_gen_space(_row->at,
                                _row->n,
                                i);

        // a character that is not: not empty
        if (step == 0u)
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Where a line's text starts and ends, its white space left out.
 *
 * @param[in]  _row    the line.
 * @param[out] _first  its first byte not white space.
 * @return the byte past its last that is not white space.
 */
static
size_t
d_internal_desc_gen_trim(
    const struct dj_internal_desc_gen_row* _row,
    size_t*                                _first
)
{
    size_t first = 0u;
    size_t last  = _row->n;
    size_t step  = 0u;

    // the white space before it
    while ( (first < _row->n) &&
            ( (step = d_desc_gen_space(_row->at,
                                       _row->n,
                                       first)) > 0u) )
    {
        first += step;
    }

    // and after it
    while ( (last > first) &&
            ( (step = d_desc_gen_space_before(_row->at,
                                              last)) > 0u) )
    {
        last -= step;
    }

    *_first = first;

    return last;
}

/**
 * @brief Whether a line is a banner's empty line: "*", white space aside.
 *
 * @param[in] _row  the line.
 * @return 1 or 0.
 */
static
int
d_internal_desc_gen_star(
    const struct dj_internal_desc_gen_row* _row
)
{
    size_t       first = 0u;
    const size_t last  = d_internal_desc_gen_trim(_row,
                                                  &first);

    return ( (last == first + 1u) &&
             (_row->at[first] == '*') ) ? 1 : 0;
}

/**
 * @brief Whether a line starts with a text, byte for byte.
 *
 * @param[in] _row     the line.
 * @param[in] _prefix  the text.
 * @return 1 or 0.
 */
static
int
d_internal_desc_gen_starts(
    const struct dj_internal_desc_gen_row* _row,
    const char*                            _prefix
)
{
    const size_t n = strlen(_prefix);

    return ( (_row->n >= n) &&
             (strncmp(_row->at,
                      _prefix,
                      n) == 0) ) ? 1 : 0;
}

/**
 * @brief Whether a line is a section's delimiter: "//" and 70 or more "=",
 *        nothing after.
 *
 * @param[in] _row  the line.
 * @return 1 or 0.
 */
static
int
d_internal_desc_gen_section(
    const struct dj_internal_desc_gen_row* _row
)
{
    size_t i = 2u;

    // "//", then its "=" to the end
    if (d_internal_desc_gen_starts(_row,
                                   "//") == 0)
    {
        return 0;
    }

    while ( (i < _row->n) &&
            (_row->at[i] == '=') )
    {
        ++i;
    }

    return ( (i == _row->n) &&
             (_row->n >= 72u) ) ? 1 : 0;
}

/**
 * @brief Whether a byte may be part of a word, as a regular expression's \b
 *        reads it: a letter, a digit, '_', or a byte of another script.
 *
 * @param[in] _byte  the byte; 0 for none.
 * @return 1 or 0.
 */
static
int
d_internal_desc_gen_word(
    unsigned char _byte
)
{
    return ( ( (_byte >= 'a') &&
               (_byte <= 'z') ) ||
             ( (_byte >= 'A') &&
               (_byte <= 'Z') ) ||
             ( (_byte >= '0') &&
               (_byte <= '9') ) ||
             (_byte == '_') ||
             (_byte >= 0x80u) ) ? 1 : 0;
}

/**
 * @brief Whether a line is a preprocessor line naming one of some
 *        directives: white space, "#", white space, the name, and no word
 *        character after it.
 *
 * @param[in] _row    the line.
 * @param[in] _names  the directives' names, NULL after the last.
 * @return 1 or 0.
 */
static
int
d_internal_desc_gen_directive(
    const struct dj_internal_desc_gen_row* _row,
    const char* const*                     _names
)
{
    size_t at   = 0u;
    size_t step = 0u;
    size_t k    = 0u;

    // white space, "#", white space
    while ( (at < _row->n) &&
            ( (step = d_desc_gen_space(_row->at,
                                       _row->n,
                                       at)) > 0u) )
    {
        at += step;
    }

    if ( (at >= _row->n) ||
         (_row->at[at] != '#') )
    {
        return 0;
    }

    for (at += 1u;
         ( (at < _row->n) &&
           ( (step = d_desc_gen_space(_row->at,
                                      _row->n,
                                      at)) > 0u) );
         at += step)
    {
    }

    // each name, a whole word
    for (k = 0u; _names[k] != NULL; ++k)
    {
        const size_t        n    = strlen(_names[k]);
        const unsigned char next = (at + n < _row->n)
                                       ? (unsigned char)_row->at[at + n]
                                       : 0u;

        // the name, and no letter, digit, '_' or other script after it
        if ( (at + n <= _row->n) &&
             (strncmp(_row->at + at,
                      _names[k],
                      n) == 0) &&
             (d_internal_desc_gen_word(next) == 0) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether a text is in a line from a place on.
 *
 * @param[in] _row   the line.
 * @param[in] _from  the place.
 * @param[in] _text  the text.
 * @return 1 or 0.
 */
static
int
d_internal_desc_gen_find(
    const struct dj_internal_desc_gen_row* _row,
    size_t                                 _from,
    const char*                            _text
)
{
    const size_t n = strlen(_text);
    size_t       i = 0u;

    // each place it could start
    for (i = _from; i + n <= _row->n; ++i)
    {
        // there: found
        if (memcmp(_row->at + i,
                   _text,
                   n) == 0)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Where a raw string that a line opens and leaves open closes: its
 *        closing ")DELIM\"", for R"DELIM( (its prefix aside; DELIM 16
 *        characters at most, none of them "(", ")", "\" or white space).
 *        Each R" is read in turn, from past the last one's "(".
 *
 * @param[in]  _row    the line.
 * @param[out] _close  the closing text: room for D_INTERNAL_DESC_GEN_CLOSE
 *                     bytes.
 * @return 1 where the line opens one it does not close; else 0.
 */
static
int
d_internal_desc_gen_raw_open(
    const struct dj_internal_desc_gen_row* _row,
    char*                                  _close
)
{
    size_t p = 0u;

    // each R" in turn
    for (p = 0u; p + 1u < _row->n; ++p)
    {
        size_t d     = p + 2u;
        size_t chars = 0u;

        // not R": on
        if ( (_row->at[p] != 'R') ||
             (_row->at[p + 1u] != '"') )
        {
            continue;
        }

        // its delimiter, to its "(", 16 characters at most
        while ( (d < _row->n) &&
                (chars < 16u) &&
                (strchr("()\\",
                        _row->at[d]) == NULL) &&
                (d_desc_gen_space(_row->at,
                                  _row->n,
                                  d) == 0u) )
        {
            d     += d_desc_gen_char_size(_row->at,
                                          _row->n,
                                          d);
            chars += 1u;
        }

        // no "(" after it: not a raw string's start
        if ( (d >= _row->n) ||
             (_row->at[d] != '(') )
        {
            continue;
        }

        _close[0] = ')';
        memcpy(_close + 1,
               _row->at + p + 2u,
               d - (p + 2u));
        _close[d - p - 1u] = '"';
        _close[d - p]      = '\0';

        // left open: this one
        if (d_internal_desc_gen_find(_row,
                                     d + 1u,
                                     _close) == 0)
        {
            return 1;
        }

        p = d;
    }

    return 0;
}

/**
 * @brief A made file's lines, and which of them are inside a raw string,
 *        its first and last left out.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _text   the file.
 * @param[in]     _size   its bytes.
 * @param[out]    _rows   its lines, initialized.
 * @param[out]    _final  1 where it ends with '\n'.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_rows(
    struct dj_desc_gen*       _gen,
    const char*               _text,
    size_t                    _size,
    struct dj_desc_gen_array* _rows,
    int*                      _final
)
{
    char   close[D_INTERNAL_DESC_GEN_CLOSE] = { 0 };
    size_t start                            = 0u;
    size_t i                                = 0u;

    // each line, to each '\n' and the end: Python's split
    for (i = 0u; i <= _size; ++i)
    {
        struct dj_internal_desc_gen_row* row = NULL;

        // not a line's end: on
        if ( (i < _size) &&
             (_text[i] != '\n') )
        {
            continue;
        }

        row = (struct dj_internal_desc_gen_row*)d_desc_gen_push(_gen,
                                                                _rows);

        // no memory: said
        if (row == NULL)
        {
            return -1;
        }

        row->at  = _text + start;
        row->n   = i - start;
        row->raw = 0;
        start    = i + 1u;
    }

    // a last line that is empty: the file's last '\n'
    *_final = ( ((const struct dj_internal_desc_gen_row*)d_desc_gen_at(
                    _rows,
                    _rows->count - 1u))->n == 0u) ? 1 : 0;
    _rows->count -= (*_final != 0) ? 1u : 0u;

    // each raw string left open: the lines to its close are its
    for (i = 0u; i < _rows->count; ++i)
    {
        size_t j = i + 1u;

        // none opened here: on
        if (d_internal_desc_gen_raw_open(d_desc_gen_at(_rows,
                                                       i),
                                         close) == 0)
        {
            continue;
        }

        // the lines before the one that holds its close
        while ( (j < _rows->count) &&
                (d_internal_desc_gen_find(d_desc_gen_at(_rows,
                                                        j),
                                          0u,
                                          close) == 0) )
        {
            ((struct dj_internal_desc_gen_row*)d_desc_gen_at(_rows,
                                                             j))->raw = 1;
            ++j;
        }

        i = j;
    }

    return 0;
}

/**
 * @brief Where a made file's banner closes: the line, among the first 80,
 *        that starts with five "*" and ends with "/", where the file starts
 *        with "/" and five "*".
 *
 * @param[in] _rows  the file's lines.
 * @return the line, or D_INTERNAL_DESC_GEN_NONE.
 */
static
size_t
d_internal_desc_gen_banner_close(
    const struct dj_desc_gen_array* _rows
)
{
    size_t i = 0u;

    // no banner: none
    if ( (_rows->count == 0u) ||
         (d_internal_desc_gen_starts(d_desc_gen_at(_rows,
                                                   0u),
                                     "/*****") == 0) )
    {
        return D_INTERNAL_DESC_GEN_NONE;
    }

    // each of the first 80 lines
    for (i = 0u;
         ( (i < _rows->count) &&
           (i < 80u) );
         ++i)
    {
        const struct dj_internal_desc_gen_row* const row =
            (const struct dj_internal_desc_gen_row*)d_desc_gen_at(_rows,
                                                                  i);

        // "*****" to "/": its close
        if ( (d_internal_desc_gen_starts(row,
                                         "*****") != 0) &&
             (row->at[row->n - 1u] == '/') )
        {
            return i;
        }
    }

    return D_INTERNAL_DESC_GEN_NONE;
}

/**
 * @brief Whether the first line after a comment that is not empty is a
 *        preprocessor line: the comment heads a group of includes.
 *
 * @param[in] _rows  the file's lines.
 * @param[in] _at    the comment's line.
 * @return 1 or 0.
 */
static
int
d_internal_desc_gen_heads(
    const struct dj_desc_gen_array* _rows,
    size_t                          _at
)
{
    static const char* const any[] = { "if", "ifdef", "ifndef", "elif",
                                       "else", "endif", "define", "undef",
                                       "pragma", "error", "warning",
                                       "include", NULL };
    size_t                   k     = 0u;

    // the next line not empty
    for (k = _at + 1u; k < _rows->count; ++k)
    {
        const struct dj_internal_desc_gen_row* const row =
            (const struct dj_internal_desc_gen_row*)d_desc_gen_at(_rows,
                                                                  k);

        // found: a directive, or not
        if (d_internal_desc_gen_blank(row) == 0)
        {
            return d_internal_desc_gen_directive(row,
                                                 any);
        }
    }

    return 0;
}

/**
 * @brief Where a made file's include section ends: the first run of
 *        preprocessor lines and comments, with empty lines, that holds an
 *        #include; a conditional include's #if, #else and #endif are its.
 *
 * @param[in] _rows  the file's lines.
 * @return its last line, or D_INTERNAL_DESC_GEN_NONE.
 */
static
size_t
d_internal_desc_gen_include_end(
    const struct dj_desc_gen_array* _rows
)
{
    static const char* const include[] = { "include", NULL };
    static const char* const branch[]  = { "if", "ifdef", "ifndef", "elif",
                                           "else", "endif", NULL };
    static const char* const other[]   = { "define", "undef", "pragma",
                                           "error", "warning", NULL };
    size_t                   last      = D_INTERNAL_DESC_GEN_NONE;
    size_t                   i         = 0u;

    // each line, to the section's end
    for (i = 0u; i < _rows->count; ++i)
    {
        const struct dj_internal_desc_gen_row* const row =
            (const struct dj_internal_desc_gen_row*)d_desc_gen_at(_rows,
                                                                  i);
        size_t                                       first = 0u;
        const size_t                                 end   =
            d_internal_desc_gen_trim(row,
                                     &first);

        // an #include, or, after one, a conditional's line: the section's
        if ( (d_internal_desc_gen_directive(row,
                                            include) != 0) ||
             ( (last != D_INTERNAL_DESC_GEN_NONE) &&
               (d_internal_desc_gen_directive(row,
                                              branch) != 0) ) )
        {
            last = i;
        }
        // before the first #include, or an empty line: on
        else if ( (last == D_INTERNAL_DESC_GEN_NONE) ||
                  (end == first) )
        {
            continue;
        }
        // a comment heading more of them: on; anything else: its end
        else if ( (d_internal_desc_gen_directive(row,
                                                 other) != 0) ||
                  (end < first + 2u) ||
                  (strncmp(row->at + first,
                           "//",
                           2u) != 0) ||
                  (d_internal_desc_gen_heads(_rows,
                                             i) == 0) )
        {
            break;
        }
    }

    return last;
}

/**
 * @brief How many empty lines a run of them keeps: none at a file's start
 *        or end; two before a section's opening delimiter and after the
 *        include section; one elsewhere.
 *
 * @param[in] _rows  the file's lines.
 * @param[in] _from  the run's first line.
 * @param[in] _to    the line past its last.
 * @param[in] _inc   the include section's last line, or
 *                   D_INTERNAL_DESC_GEN_NONE.
 * @return 0, 1 or 2.
 */
static
size_t
d_internal_desc_gen_want(
    const struct dj_desc_gen_array* _rows,
    size_t                          _from,
    size_t                          _to,
    size_t                          _inc
)
{
    size_t want = 1u;

    // at the start or the end: none
    if ( (_to >= _rows->count) ||
         (_from == 0u) )
    {
        want = 0u;
    }
    // before a section's opening delimiter, or after the includes: two
    else if ( ( (d_internal_desc_gen_section(d_desc_gen_at(_rows,
                                                           _to)) != 0) &&
                (_to + 2u < _rows->count) &&
                (d_internal_desc_gen_section(d_desc_gen_at(_rows,
                                                           _to + 2u)) != 0) ) ||
              ( (_inc != D_INTERNAL_DESC_GEN_NONE) &&
                (_from == _inc + 1u) ) )
    {
        want = 2u;
    }

    return want;
}

/**
 * @brief Puts a text a number of times.
 *
 * @param[in,out] _gen    the run.
 * @param[in,out] _out    the text put to.
 * @param[in]     _text   the text.
 * @param[in]     _times  how many times.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_put_times(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_text* _out,
    const char*              _text,
    size_t                   _times
)
{
    size_t k    = 0u;
    int    held = 0;

    // each time
    for (k = 0u;
         ( (held == 0) &&
           (k < _times) );
         ++k)
    {
        held = d_desc_gen_put(_gen,
                              _out,
                              _text,
                              strlen(_text));
    }

    return held;
}

/**
 * @brief Where a run of lines ends: the banner's empty "*" lines before
 *        its close, or a run of empty lines outside a raw string.
 *
 * @param[in] _rows   the file's lines.
 * @param[in] _from   the run's first line.
 * @param[in] _close  the banner's close: the run of "*" lines; or
 *                    D_INTERNAL_DESC_GEN_NONE: the run of empty ones.
 * @return the line past the run's last.
 */
static
size_t
d_internal_desc_gen_run_to(
    const struct dj_desc_gen_array* _rows,
    size_t                          _from,
    size_t                          _close
)
{
    size_t j = _from;

    // each line of the run
    while (j < _rows->count)
    {
        const struct dj_internal_desc_gen_row* const row =
            (const struct dj_internal_desc_gen_row*)d_desc_gen_at(_rows,
                                                                  j);

        // past the run: its end
        if ( ( (_close != D_INTERNAL_DESC_GEN_NONE) &&
               ( (j >= _close) ||
                 (d_internal_desc_gen_star(row) == 0) ) ) ||
             ( (_close == D_INTERNAL_DESC_GEN_NONE) &&
               ( (d_internal_desc_gen_blank(row) == 0) ||
                 (row->raw != 0) ) ) )
        {
            break;
        }

        ++j;
    }

    return j;
}

/**
 * @brief A made file with its empty lines as the guides have them (ruled
 *        2026.12.10), as scripts/ci/blank_lines.py --fix makes them: two
 *        together only before the banner's path: line, after the include
 *        section and before a section's opening delimiter; one elsewhere;
 *        none at the start or the end. A raw string's lines are left.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _text  the file as made.
 * @param[in]     _size  its bytes.
 * @param[out]    _out   the file as kept, initialized empty.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_empty_lines(
    struct dj_desc_gen*      _gen,
    const char*              _text,
    size_t                   _size,
    struct dj_desc_gen_text* _out
)
{
    struct dj_desc_gen_array rows;  // filled before it is read
    size_t                   close = D_INTERNAL_DESC_GEN_NONE;
    size_t                   inc   = D_INTERNAL_DESC_GEN_NONE;
    size_t                   i     = 0u;
    size_t                   j     = 0u;
    size_t                   want  = 0u;
    int                      final = 0;
    int                      held  = 0;

    d_desc_gen_array_init(&rows,
                          sizeof(struct dj_internal_desc_gen_row));
    held  = d_internal_desc_gen_rows(_gen,
                                     _text,
                                     _size,
                                     &rows,
                                     &final);
    close = d_internal_desc_gen_banner_close(&rows);
    inc   = d_internal_desc_gen_include_end(&rows);

    // each line, or each run of lines
    for (i = 0u;
         ( (held == 0) &&
           (i < rows.count) );
         i = j)
    {
        const struct dj_internal_desc_gen_row* const row =
            (const struct dj_internal_desc_gen_row*)d_desc_gen_at(&rows,
                                                                  i);

        // the banner's empty "*" lines: two before its path: line, else one
        if ( (close != D_INTERNAL_DESC_GEN_NONE) &&
             (i > 0u) &&
             (i < close) &&
             (d_internal_desc_gen_star(row) != 0) )
        {
            j    = d_internal_desc_gen_run_to(&rows,
                                              i,
                                              close);
            want = (d_internal_desc_gen_starts(d_desc_gen_at(&rows,
                                                             j),
                                               "* path:") != 0) ? 2u : 1u;
            held = d_internal_desc_gen_put_times(_gen,
                                                 _out,
                                                 "*\n",
                                                 want);
        }
        // a line that is not empty, or a raw string's: as it is
        else if ( (d_internal_desc_gen_blank(row) == 0) ||
                  (row->raw != 0) )
        {
            j    = i + 1u;
            held = d_desc_gen_put(_gen,
                                  _out,
                                  row->at,
                                  row->n);
            held = (held == 0) ? d_desc_gen_put(_gen,
                                                _out,
                                                "\n",
                                                1u)
                               : held;
        }
        // a run of empty lines: as many as its place keeps
        else
        {
            j    = d_internal_desc_gen_run_to(&rows,
                                              i,
                                              D_INTERNAL_DESC_GEN_NONE);
            want = d_internal_desc_gen_want(&rows,
                                            i,
                                            j,
                                            inc);
            held = d_internal_desc_gen_put_times(_gen,
                                                 _out,
                                                 "\n",
                                                 want);
        }
    }

    // its last '\n' where the file had one, and no other
    if ( (held == 0) &&
         (final == 0) &&
         (_out->size > 0u) )
    {
        _out->size             -= 1u;
        _out->data[_out->size]  = '\0';
    }
    else if ( (held == 0) &&
              (final != 0) &&
              (_out->size == 0u) )
    {
        held = d_desc_gen_put(_gen,
                              _out,
                              "\n",
                              1u);
    }

    return held;
}


//==============================================================================
// 5.  FILES
//==============================================================================

/*
d_desc_gen_add_file
  Keeps a made file for the run's end, its empty lines as the guides have
them.
*/
int
d_desc_gen_add_file(
    struct dj_desc_gen*            _gen,
    const char*                    _path,
    const struct dj_desc_gen_text* _text
)
{
    struct dj_desc_gen_text        kept = { NULL, 0u, 0u, 0u };
    struct dj_desc_gen_file* const file =
        (struct dj_desc_gen_file*)d_desc_gen_push(_gen,
                                                  &_gen->files);

    // no memory: said
    if ( (file == NULL) ||
         (d_internal_desc_gen_empty_lines(_gen,
                                          (_text->data != NULL)
                                              ? _text->data
                                              : "",
                                          _text->size,
                                          &kept) != 0) )
    {
        return -1;
    }

    file->path = _path;
    file->text = kept.data;
    file->size = kept.size;

    return 0;
}
