/*******************************************************************************
* djinterp [c][tools]                                           desc_gen_write.c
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
#include <string.h>  // strcmp, strlen, strncmp, strrchr


/*
TABLE OF CONTENTS
=================
1.  THE BANNER
2.  C TEXT
3.  NAMES AND NUMBERS
4.  FILES
*/

//==============================================================================
// 1.  THE BANNER
//==============================================================================

// D_DESC_GEN_ME
//   constant: the generator, as the files it makes name it.
#ifndef D_DESC_GEN_ME
    #define D_DESC_GEN_ME      "desc_gen"
#endif  // D_DESC_GEN_ME

// D_DESC_GEN_CREATED, D_DESC_GEN_REVISED, D_DESC_GEN_AUTHOR
//   constants: the banner's dates, and its author.
#define D_DESC_GEN_CREATED     "2026.11.25"
#ifndef D_DESC_GEN_REVISED
    #define D_DESC_GEN_REVISED "2026.12.11"
#endif  // D_DESC_GEN_REVISED
#define D_DESC_GEN_AUTHOR      "Samuel 'teer' Neal-Blim"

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

    _line->lines = (kind == 0) || (kind == 5 && _line->size == 0u) ? 0u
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
    struct dj_internal_desc_gen_chunks chunks;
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

/**
 * @brief Puts djinterp's banner, as gen_desc.py made it, in a file's text:
 *        its tag and name, its paragraphs filled, its path, author and
 *        dates.
 *
 * @param[in,out] _gen         the run.
 * @param[in,out] _out         the file's text.
 * @param[in]     _path        the file's path under the root.
 * @param[in]     _paragraphs  the paragraphs.
 * @param[in]     _count       how many.
 * @return 0, or -1 for no memory, said.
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
    for (i = 0u; (held == 0) && (i < _count); ++i)
    {
        struct dj_desc_gen_array words;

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

/**
 * @brief The line a made file's banner says it was made by.
 *
 * @param[in,out] _gen      the run's memory.
 * @param[in]     _sources  what it was made from.
 * @return the text, or NULL for no memory, said.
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

/**
 * @brief A C string literal of UTF-8 text: ASCII, each other byte (and each
 *        byte below 32) a hex escape; a hex digit after one starts a new
 *        literal, which C joins.
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _text  the text.
 * @return the literal, quotes and all, or NULL for no memory, said.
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
    for (; (held == 0) && (*at != '\0'); ++at)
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

/**
 * @brief String literals, each followed by a comma, packed into lines of
 *        79 at most, each indented four spaces.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in,out] _out    the text the lines are put in.
 * @param[in]     _items  the texts (const char*).
 * @param[in]     _null   1 for a NULL after them.
 * @return 0, or -1 for no memory, said.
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
    for (i = 0u; (held == 0) && (i < all); ++i)
    {
        const char* const lit = (i < _items->count)
                                    ? d_desc_gen_c_string(_gen,
                                                          d_desc_gen_str(
                                                              _items,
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

/**
 * @brief A name made an identifier: each character but an ASCII letter or
 *        digit an "_", then in capitals or small letters as asked.
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _text  the name.
 * @param[in]     _case  1 for capitals, -1 for small letters, 0 as is.
 * @return the identifier, or NULL for no memory, said.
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

/**
 * @brief A name in capitals, for a constant's: refused where it holds a
 *        character outside ASCII, which Python's upper made a name C does
 *        not take.
 *
 * @param[in,out] _gen    the run.
 * @param[in]     _text   the name.
 * @param[in]     _where  what it names, for a fault.
 * @return the name, or NULL, said.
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
    for (; (c != NULL) && (*c != '\0'); ++c)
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

/**
 * @brief A C++ identifier for a name: its letters and digits in small
 *        letters, others "_", a keyword (case, and, new) with an "_" after.
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _text  the name.
 * @return the identifier, or NULL for no memory, said.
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
    for (i = 0u; (name != NULL) && (keywords[i] != NULL); ++i)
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

/**
 * @brief A feature constant: 32 bits as 0x...u, wider through UINT64_C,
 *        which only a build with a 64-bit feature word reaches.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in]     _value  the value.
 * @return the constant, or NULL for no memory, said.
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

/**
 * @brief Puts a section's heading: its rule, its title, its rule.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in,out] _out    the text.
 * @param[in]     _title  the title, "1.  THE DIMENSIONS".
 * @return 0, or -1 for no memory, said.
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
// 4.  FILES
//==============================================================================

/**
 * @brief Keeps a made file for the run's end.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _path  its path under the root.
 * @param[in]     _text  its text.
 * @return 0, or -1 for no memory, said.
 */
int
d_desc_gen_add_file(
    struct dj_desc_gen*            _gen,
    const char*                    _path,
    const struct dj_desc_gen_text* _text
)
{
    struct dj_desc_gen_file* const file =
        (struct dj_desc_gen_file*)d_desc_gen_push(_gen,
                                                  &_gen->files);

    // no memory: said
    if (file == NULL)
    {
        return -1;
    }

    file->path = _path;
    file->text = (_text->data != NULL) ? _text->data : "";
    file->size = _text->size;

    return 0;
}
