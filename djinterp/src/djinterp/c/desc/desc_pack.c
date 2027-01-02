/*******************************************************************************
* djinterp [desc]                                                    desc_pack.c
*
*   Packs (desc_pack.h): a pack's text held to its specs by readers made from
* them, its header and parts read, its words, messages, corpus and what its
* sentences mean (desc_logic.c) kept, its grammar given to the session to
* compose (d_desc_internal_compose), and the set it makes with the rest checked
* - or trusted, when its "checked" digest names that set. A load that fails
* leaves the session as it was: the pack taken out, and the session composed
* again.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_pack.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.07
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_pack.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <stdlib.h>  // calloc, malloc, free, strtoul
#include <string.h>  // memcpy, memset, strcmp, strlen, strncmp
// djinterp
#include "./desc_internal.h"                                      // the engine
#include "./desc_specs_data.h"                                    // the specs
#include "../../../../inc/djinterp/c/desc/desc_lr.h"              // checking
#include "../../../../inc/djinterp/modules/parse/c/diagnostic.h"  // sinks
#include "../../../../inc/djinterp/modules/parsegen/c/abnf.h"     // readers
#include "../../../../inc/djinterp/modules/parsegen/c/grammar.h"  // grammars
#include "../../../../inc/djinterp/modules/parsegen/c/lr.h"       // names
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t,
                                                       // uint64_t


//==============================================================================
// 1.  A PACK
//==============================================================================

// D_INTERNAL_DESC_PACK_HEAP
//   constant: 1 when parsegen's grammars and parse's sinks may allocate, as
// making the specs' readers needs; with 0, a pack's text is read only when
// it is the program's own (D_DESC_PACK_TRUSTED).
#if ( (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1) &&                              \
      (D_INTERNAL_PARSE_DIAG_HEAP == 1) )
    #define D_INTERNAL_DESC_PACK_HEAP 1
#else
    #define D_INTERNAL_DESC_PACK_HEAP 0
#endif

// D_INTERNAL_DESC_PACK_NAME
//   constant: a name's room, its NUL among its bytes.
#define D_INTERNAL_DESC_PACK_NAME      128u

// D_INTERNAL_DESC_PACK_TAG
//   constant: a language tag's room.
#define D_INTERNAL_DESC_PACK_TAG       36u

// D_INTERNAL_DESC_PACK_LIST
//   constant: a category list's room.
#define D_INTERNAL_DESC_PACK_LIST      512u

// D_INTERNAL_DESC_PART_*
//   constants: the parts, in the order a pack's header names them.

// D_INTERNAL_DESC_PART_LEXICON
//   constant: its words.
#define D_INTERNAL_DESC_PART_LEXICON   0u

// D_INTERNAL_DESC_PART_GRAMMAR
//   constant: its grammar.
#define D_INTERNAL_DESC_PART_GRAMMAR   1u

// D_INTERNAL_DESC_PART_MESSAGES
//   constant: its messages.
#define D_INTERNAL_DESC_PART_MESSAGES  2u

// D_INTERNAL_DESC_PART_CORPUS
//   constant: its corpus.
#define D_INTERNAL_DESC_PART_CORPUS    3u

// D_INTERNAL_DESC_PART_LOGIC
//   constant: what its sentences mean (desc_logic.h; DS99 A).
#define D_INTERNAL_DESC_PART_LOGIC     4u

// D_INTERNAL_DESC_PARTS
//   constant: how many parts a pack has.
#define D_INTERNAL_DESC_PARTS          5u

// D_INTERNAL_DESC_FIELD_*
//   constants: the header's fields, a bit each, as they come.

// D_INTERNAL_DESC_FIELD_VERSION
//   constant: version.
#define D_INTERNAL_DESC_FIELD_VERSION  0x01u

// D_INTERNAL_DESC_FIELD_LANGUAGE
//   constant: language.
#define D_INTERNAL_DESC_FIELD_LANGUAGE 0x02u

// D_INTERNAL_DESC_FIELD_IR
//   constant: ir.
#define D_INTERNAL_DESC_FIELD_IR       0x04u

// D_INTERNAL_DESC_FIELD_RECEIVER
//   constant: receiver.
#define D_INTERNAL_DESC_FIELD_RECEIVER 0x08u

// D_INTERNAL_DESC_FIELD_EXTENDS
//   constant: extends.
#define D_INTERNAL_DESC_FIELD_EXTENDS  0x10u

// D_INTERNAL_DESC_FIELD_DEFINES
//   constant: defines.
#define D_INTERNAL_DESC_FIELD_DEFINES  0x20u

// D_INTERNAL_DESC_FIELD_CHECKED
//   constant: checked.
#define D_INTERNAL_DESC_FIELD_CHECKED  0x40u

// D_INTERNAL_DESC_IR
//   constant: the version of the meaning this engine reads and writes
// (desc_session.h).
#define D_INTERNAL_DESC_IR             0ul

// dj_internal_desc_part_names
//   constant: each part's name in a pack's text.
static const char* const dj_internal_desc_part_names[D_INTERNAL_DESC_PARTS] =
{
    "lexicon", "grammar", "messages", "corpus", "logic"
};

// dj_internal_desc_part_formats
//   constant: each part's format: its spec's, in dj_internal_desc_specs.
static const char* const dj_internal_desc_part_formats[D_INTERNAL_DESC_PARTS] =
{
    "lex", "gram", "msg", "corpus", "logic"
};

// dj_internal_desc_part
//   struct: a part, as a pack's text holds it.
struct dj_internal_desc_part
{
    size_t     at;           // where its lines are in the pack's text
    size_t     size;         // their size in bytes
    unsigned   line;         // the line it begins at
    uint8_t    held;         // its lines are in the pack
    uint8_t    named;        // its file is named, not held (pack-source)
    uint8_t    reserved[2];  // 0
};

// dj_internal_desc_say
//   struct: a message.
struct dj_internal_desc_say
{
    const char*   key;   // its key
    const char*   text;  // its text
};

// dj_desc_pack
//   struct: a pack loaded: its text, its header and parts, its words, its
// messages and what its sentences mean.
struct dj_desc_pack
{
    struct dj_desc_object           object;     // its root
    char*                           text;       // its own copy, NUL-ended
    size_t                          size;       // its size in bytes
    char                            name[D_INTERNAL_DESC_PACK_NAME];
    char                            language[D_INTERNAL_DESC_PACK_TAG];
    char                            receiver[D_INTERNAL_DESC_PACK_NAME];
    char                            extends[D_INTERNAL_DESC_PACK_LIST];
    char                            defines[D_INTERNAL_DESC_PACK_LIST];
                                                // the header's fields
    unsigned long                   version;    // its version
    unsigned long                   ir;         // the meaning's version
    uint64_t                        checked;    // the set it was checked in
    unsigned                        fields;     // D_INTERNAL_DESC_FIELD_*
    unsigned                        lines;      // its text's lines
    unsigned                        holds;      // loads not yet unloaded
    uint8_t                         trusted;    // its digest spared a check
    uint8_t                         reserved[3];
    struct dj_internal_desc_part    parts[D_INTERNAL_DESC_PARTS];
    struct dj_desc_lexicon*         words;      // its lexicon, or none
    char*                           block;      // the messages' keys, texts
    struct dj_internal_desc_say*    says;       // its messages
    size_t                          say_count;  // how many
    struct dj_desc_logic*           logic;      // what its sentences mean, or
                                                // none (desc_logic.h)
};

/**
 * @brief What a load says when it refuses: why, into the caller's room.
 *
 * @param[out] _why       the reason; `NULL` writes none.
 * @param[in]  _capacity  its size in bytes.
 * @param[in]  _status    the status to answer.
 * @param[in]  _format    the reason's format, with two %s.
 * @param[in]  _a         the first.
 * @param[in]  _b         the second; `NULL` is "".
 * @return _status.
 */
static int
d_internal_desc_pack_why(
    char*       _why,
    size_t      _capacity,
    int         _status,
    const char* _format,
    const char* _a,
    const char* _b
)
{
    // why, where there is a buffer for it
    if ( (_why != NULL) &&
         (_capacity != 0u) )
    {
        snprintf(_why,
                 _capacity,
                 _format,
                 _a,
                 (_b != NULL) ? _b : "");
    }

    return _status;
}

/**
 * @brief A pack's lexicon, logic, messages and text, then the pack.
 *
 * @param[in,out] _pack  the pack; `NULL` is left alone.
 */
static void
d_internal_desc_pack_free(
    struct dj_desc_pack* _pack
)
{
    // nothing to free
    if (_pack == NULL)
    {
        return;
    }

    d_desc_lexicon_free(_pack->words);
    d_desc_internal_logic_free(_pack->logic);
    free(_pack->block);
    free(_pack->says);
    free(_pack->text);
    free(_pack);

    return;
}

/*
d_desc_pack_limits_default
  Each limit its knob's: D_CFG_DESC_PACK_BYTES, _LINES, _ENTRIES,
_CONSTRUCTIONS, _MESSAGES and _SENTENCES. `NULL` is left alone.
*/
void
d_desc_pack_limits_default(
    struct dj_desc_pack_limits* _limits
)
{
    // no place for the limits
    if (_limits == NULL)
    {
        return;
    }

    _limits->bytes         = (size_t)D_CFG_DESC_PACK_BYTES;
    _limits->lines         = (size_t)D_CFG_DESC_PACK_LINES;
    _limits->entries       = (size_t)D_CFG_DESC_PACK_ENTRIES;
    _limits->constructions = (size_t)D_CFG_DESC_PACK_CONSTRUCTIONS;
    _limits->messages      = (size_t)D_CFG_DESC_PACK_MESSAGES;
    _limits->sentences     = (size_t)D_CFG_DESC_PACK_SENTENCES;
    _limits->frame_phrases = (size_t)D_CFG_DESC_FRAME_PHRASES;

    return;
}


//==============================================================================
// 2.  THE SPECS' READERS
//==============================================================================

// D_INTERNAL_DESC_SPECS
//   constant: the formats a pack is read by, as dj_internal_desc_specs lists
// them.
#define D_INTERNAL_DESC_SPECS 6u

// dj_desc_specs
//   struct: a session's readers of the specs, each made the first time.
struct dj_desc_specs
{
    struct dj_arena                  arena;      // the readers'
    struct dj_arena                  reading;    // one reading's
    struct dj_parsegen_abnf_reader   readers[D_INTERNAL_DESC_SPECS];
                                                 // by format
    uint8_t                          made[D_INTERNAL_DESC_SPECS];
                                                 // 0 not tried, 1 made,
                                                 // 2 could not be
};

/**
 * @brief The index of a format among the specs.
 *
 * @param[in] _format  the format's name.
 * @return its index, or -1.
 */
static int
d_internal_desc_spec_index(
    const char* _format
)
{
    // each spec, for the format named
    for (int i = 0;
         ( (i < (int)D_INTERNAL_DESC_SPECS) &&
           (dj_internal_desc_specs[i].format != NULL) );
         ++i)
    {
        if (strcmp(dj_internal_desc_specs[i].format,
                   _format) == 0)
        {
            return i;
        }
    }

    return -1;
}

#if (D_INTERNAL_DESC_PACK_HEAP == 1)

/**
 * @brief A format's reader, made from its spec alone - each of desc's specs
 *        stands on its own - in the specs' arena.
 *
 * @param[in,out] _specs  the session's specs.
 * @param[in]     _index  the format's index.
 * @return 0, or -1 when the spec does not make one, which no build of desc's
 *         tree does (scripts/ci/check_desc_abnf.py), or there is no memory.
 */
static int
d_internal_desc_spec_make(
    struct dj_desc_specs* _specs,
    int                   _index
)
{
    const struct dj_internal_desc_spec* spec = &dj_internal_desc_specs[_index];
    struct dj_parsegen_grammar          grammar = { 0 };
    struct dj_parsegen_grammar          lowered = { 0 };
    struct dj_parse_diag_sink           sink = { 0 };
    size_t                              size = 0;
    int                                 status = -1;

    char* text = d_desc_internal_join_lines(spec->lines,
                                            &size);

    // no memory for the spec's text or its sink
    if ( (text == NULL) ||
         (d_parse_diag_sink_init_heap(&sink,
                                      16u,
                                      1u << 12) != 0) )
    {
        free(text);

        return -1;
    }

    // the spec's grammar and its lowering
    if ( (d_parsegen_grammar_init_heap(&grammar,
                                       0u,
                                       0u) == 0) &&
         (d_parsegen_grammar_init_heap(&lowered,
                                       0u,
                                       0u) == 0) )
    {
        // a spec that reads, finishes and lowers is made
        if ( (d_parsegen_abnf_read(&grammar,
                                   text,
                                   size,
                                   spec->format,
                                   NULL,
                                   &sink) == 0)    &&
             (d_parsegen_abnf_finish(&grammar,
                                     NULL,
                                     NULL,
                                     &sink) == 0)  &&
             (d_parsegen_abnf_reader_build(&grammar,
                                           &lowered,
                                           &spec->start,
                                           1u,
                                           NULL,
                                           0u,
                                           &_specs->arena,
                                           &_specs->readers[_index],
                                           &sink) == 0) )
        {
            status = 0;
        }

        d_parsegen_grammar_release(&lowered);
        d_parsegen_grammar_release(&grammar);
    }

    d_parse_diag_sink_release(&sink);
    free(text);

    return status;
}

#endif  // D_INTERNAL_DESC_PACK_HEAP

/**
 * @brief The specs' arenas, then the specs.
 *
 * @param[in,out] _specs  the specs; `NULL` is left alone.
 */
static void
d_internal_desc_specs_free(
    struct dj_desc_specs* _specs
)
{
    // nothing to free
    if (_specs == NULL)
    {
        return;
    }

    d_arena_release(&_specs->reading);
    d_arena_release(&_specs->arena);
    free(_specs);

    return;
}

/**
 * @brief The session's reader of a format, made the first time; a reader that
 *        could not be made is not tried again.
 *
 * @param[in,out] _session  the session: its specs, made the first time.
 * @param[in]     _format   the format's name.
 * @return the reader, or `NULL` when it cannot be made (no heap for it, or no
 *         memory), or the format is no spec's.
 */
static const struct dj_parsegen_abnf_reader*
d_internal_desc_spec_reader(
    struct dj_desc* _session,
    const char*     _format
)
{
    const int index = d_internal_desc_spec_index(_format);

    // no such format
    if (index < 0)
    {
        return NULL;
    }

    // the session's specs, made the first time one is needed
    if (_session->specs == NULL)
    {
        _session->specs = (struct dj_desc_specs*)calloc(1u,
                                                        sizeof(struct
                                                               dj_desc_specs));

        // no memory for them
        if ( (_session->specs == NULL)         ||
             (d_arena_init(&_session->specs->arena,
                           NULL) != D_MEM_OK)  ||
             (d_arena_init(&_session->specs->reading,
                           NULL) != D_MEM_OK) )
        {
            free(_session->specs);
            _session->specs = NULL;

            return NULL;
        }
    }

#if (D_INTERNAL_DESC_PACK_HEAP == 1)
    // each spec's reader made once
    if (_session->specs->made[index] == 0u)
    {
        _session->specs->made[index] =
            (d_internal_desc_spec_make(_session->specs,
                                       index) == 0) ? 1u : 2u;
    }
#endif

    return (_session->specs->made[index] == 1u)
               ? &_session->specs->readers[index] : NULL;
}

/**
 * @brief A byte's line and column, from 1.
 *
 * @param[in]  _text        the text.
 * @param[in]  _at          the byte.
 * @param[in]  _line        the text's first line's number.
 * @param[out] _out_line    its line.
 * @param[out] _out_column  its column, in bytes.
 */
static void
d_internal_desc_where(
    const char* _text,
    size_t      _at,
    unsigned    _line,
    unsigned*   _out_line,
    unsigned*   _out_column
)
{
    size_t start = 0;

    *_out_line = _line;

    // the lines before the place
    for (size_t i = 0; i < _at; ++i)
    {
        if (_text[i] == '\n')
        {
            ++*_out_line;
            start = i + 1u;
        }
    }

    *_out_column = (unsigned)(_at - start + 1u);

    return;
}

/**
 * @brief Text held to a format's spec, whole and one way.
 *
 * @param[in,out] _session       the session: its reader and its reading's
 *                               arena.
 * @param[in]     _format        the format's name.
 * @param[in]     _text          the text.
 * @param[in]     _size          its size in bytes.
 * @param[in]     _line          the line of the pack the text begins at.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return D_DESC_OK; D_DESC_BAD_TEXT with where it stops matching, as a line of
 *         the pack, and what could have come there; D_DESC_TOO_LONG when the
 *         reading reached a cap; D_DESC_REFUSED when this build has no reader
 *         to hold it to; D_DESC_NO_MEMORY.
 */
static int
d_internal_desc_spec_read(
    struct dj_desc* _session,
    const char*     _format,
    const char*     _text,
    size_t          _size,
    unsigned        _line,
    char*           _why,
    size_t          _why_capacity
)
{
    struct dj_parsegen_abnf_result result = { 0 };
    char                           where[96] = { 0 };
    char                           expected[192] = { 0 };
    uint32_t                       member = 0u;
    unsigned                       line = 0u;
    unsigned                       column = 0u;
    size_t                         n = 0;

    const struct dj_parsegen_abnf_reader* reader =
        d_internal_desc_spec_reader(_session,
                                    _format);

    // no reader for the format
    if (reader == NULL)
    {
        return d_internal_desc_pack_why(_why,
                                        _why_capacity,
                                        D_DESC_REFUSED,
                                        "this build cannot hold a pack's text "
                                        "to its specs (%s)%s",
                                        _format,
                                        NULL);
    }

    d_arena_reset(&_session->specs->reading);

    // no memory to parse
    if (d_parsegen_abnf_parse(reader,
                              _text,
                              _size,
                              0u,
                              NULL,
                              &_session->specs->reading,
                              &result,
                              NULL) != 0)
    {
        return D_DESC_NO_MEMORY;
    }

    // the text matches its format
    if (result.status == (uint32_t)D_PARSEGEN_ABNF_MATCHED)
    {
        return D_DESC_OK;
    }

    // past the parser's limits
    if (result.status == (uint32_t)D_PARSEGEN_ABNF_LIMIT)
    {
        return d_internal_desc_pack_why(_why,
                                        _why_capacity,
                                        D_DESC_TOO_LONG,
                                        "a part read past the reader's caps "
                                        "(%s)%s",
                                        _format,
                                        NULL);
    }

    d_internal_desc_where(_text,
                          result.at,
                          _line,
                          &line,
                          &column);
    snprintf(where,
             sizeof(where),
             "line %u, column %u",
             line,
             column);
    expected[0] = '\0';

    // the terminals it expected, while there is room
    for (member = d_parsegen_termset_next(&result.expected,
                                          0u);
         ( (member != D_PARSEGEN_TERMSET_NONE) &&
           (n + 24u < sizeof(expected)) );
         member = d_parsegen_termset_next(&result.expected,
                                          member + 1u))
    {
        n += (size_t)snprintf(expected + n,
                              sizeof(expected) - n,
                              "%s%s",
                              (n != 0u) ? " " : "; it could have taken ",
                              d_parsegen_tables_symbol_name(reader->tables,
                                                            member));
    }

    return d_internal_desc_pack_why(_why,
                                    _why_capacity,
                                    D_DESC_BAD_TEXT,
                                    (result.status ==
                                     (uint32_t)D_PARSEGEN_ABNF_AMBIGUOUS)
                                        ? "%s: the spec reads it two ways%s"
                                        : "%s: not what the spec allows%s",
                                    where,
                                    expected);
}


//==============================================================================
// 3.  READING A PACK'S TEXT
//==============================================================================

/**
 * @brief The end of a line from _at: its newline, or the text's end.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its size in bytes.
 * @param[in] _at    where the line starts.
 * @return where it ends.
 */
static size_t
d_internal_desc_line_end(
    const char* _text,
    size_t      _size,
    size_t      _at
)
{
    // up to the line's end
    while ( (_at < _size) &&
            (_text[_at] != '\n') )
    {
        ++_at;
    }

    return _at;
}

/**
 * @brief A line's words: its text up to a comment (a # at its start or after
 *        white space, outside quotes, in which \" is a quote) or its end, white
 *        space dropped at both ends.
 *
 * @param[in]  _text      the text.
 * @param[in]  _from      where the line starts.
 * @param[in]  _to        where it ends.
 * @param[out] _out       its words, terminated.
 * @param[in]  _capacity  _out's size in bytes.
 * @return how long they are, or (size_t)-1 when they do not fit.
 */
static size_t
d_internal_desc_line_words(
    const char* _text,
    size_t      _from,
    size_t      _to,
    char*       _out,
    size_t      _capacity
)
{
    size_t i = 0u;
    int    quoted = 0;

    // the line's words, up to a # outside quotes
    for (i = _from; i < _to; ++i)
    {
        // a backslash in quotes keeps the next byte
        if ((quoted)            &&
            (_text[i] == '\\')  &&
            (i + 1u < _to))
        {
            ++i;
        }
        else if (_text[i] == '"')
        {
            quoted = !quoted;
        }
        else if ( (!quoted)          &&
                  (_text[i] == '#')  &&
                  ( (i == _from)           ||
                    (_text[i - 1] == ' ')  ||
                    (_text[i - 1] == '\t') ) )
        {
            break;
        }
    }

    _to = i;

    // the spaces before
    while ( (_from < _to) &&
            ( (_text[_from] == ' ') ||
              (_text[_from] == '\t') ) )
    {
        ++_from;
    }

    // the spaces and carriage return after
    while ( (_to > _from) &&
            ( (_text[_to - 1] == ' ')   ||
              (_text[_to - 1] == '\t')  ||
              (_text[_to - 1] == '\r') ) )
    {
        --_to;
    }

    // no room for the words
    if ( (_to - _from) + 1u > _capacity )
    {
        return (size_t)-1;
    }

    memcpy(_out,
           _text + _from,
           _to - _from);
    _out[_to - _from] = '\0';
    size_t n = _to - _from;

    return n;
}

/**
 * @brief A part's index by its name.
 *
 * @param[in] _name  the name.
 * @return its index, or -1.
 */
static int
d_internal_desc_part_index(
    const char* _name
)
{
    // each part's name, for the one named
    for (int i = 0; i < (int)D_INTERNAL_DESC_PARTS; ++i)
    {
        if (strcmp(dj_internal_desc_part_names[i],
                   _name) == 0)
        {
            return i;
        }
    }

    return -1;
}

/**
 * @brief A digest written as 16 lower-case hex digits.
 *
 * @param[in]  _value  the text.
 * @param[out] _out    the digest.
 * @return 0, or -1 for a value that is not one.
 */
static int
d_internal_desc_hex16(
    const char* _value,
    uint64_t*   _out
)
{
    const char* at = NULL;

    *_out = (uint64_t)0u;

    // the hex digits, four bits each
    for (at = _value;
         ( ( (*at >= '0') &&
             (*at <= '9') ) ||
           ( (*at >= 'a') &&
             (*at <= 'f') ) );
         ++at)
    {
        *_out = (*_out << 4) |
                (uint64_t)( (*at <= '9') ? (*at - '0') : (*at - 'a' + 10) );
    }

    return ( (*at == '\0') &&
             (at - _value == 16) ) ? 0 : -1;
}

/**
 * @brief A header field's value, its key known, into the pack: version a
 *        whole number from 1, ir a whole number, checked a digest; language,
 *        receiver, extends and defines kept as they are written, as long as
 *        their room allows.
 *
 * @param[in,out] _pack          the pack.
 * @param[in]     _bit           the field's bit.
 * @param[in]     _value         its value.
 * @param[in]     _key           its key, for why.
 * @param[in]     _where         its line, for why.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0, or D_DESC_BAD_TEXT with why for a value it cannot be.
 */
static int
d_internal_desc_field_value(
    struct dj_desc_pack* _pack,
    unsigned             _bit,
    const char*          _value,
    const char*          _key,
    const char*          _where,
    char*                _why,
    size_t               _why_capacity
)
{
    char*    end = NULL;
    char*    out = NULL;
    size_t   room = 0u;

    // the field: version, language, ir, extends or defines
    switch (_bit)
    {
        case D_INTERNAL_DESC_FIELD_VERSION:
            _pack->version = strtoul(_value,
                                     &end,
                                     10);

            return ( (*end == '\0') &&
                     (_pack->version >= 1ul) )
                       ? 0
                       : d_internal_desc_pack_why(_why,
                                                  _why_capacity,
                                                  D_DESC_BAD_TEXT,
                                                  "%s: a version is a "
                                                  "whole number, at least "
                                                  "1%s",
                                                  _where,
                                                  NULL);

        case D_INTERNAL_DESC_FIELD_IR:
            _pack->ir = strtoul(_value,
                                &end,
                                10);

            return (*end == '\0')
                       ? 0
                       : d_internal_desc_pack_why(_why,
                                                  _why_capacity,
                                                  D_DESC_BAD_TEXT,
                                                  "%s: ir is a "
                                                  "whole number%s",
                                                  _where,
                                                  NULL);

        case D_INTERNAL_DESC_FIELD_CHECKED:
            return (d_internal_desc_hex16(_value,
                                          &_pack->checked) == 0)
                       ? 0
                       : d_internal_desc_pack_why(_why,
                                                  _why_capacity,
                                                  D_DESC_BAD_TEXT,
                                                  "%s: checked "
                                                  "is 16 hex digits%s",
                                                  _where,
                                                  NULL);

        case D_INTERNAL_DESC_FIELD_LANGUAGE:
            out  = _pack->language;
            room = sizeof(_pack->language);
            break;

        case D_INTERNAL_DESC_FIELD_RECEIVER:
            out  = _pack->receiver;
            room = sizeof(_pack->receiver);
            break;

        case D_INTERNAL_DESC_FIELD_EXTENDS:
            out  = _pack->extends;
            room = sizeof(_pack->extends);
            break;

        default:
            out  = _pack->defines;
            room = sizeof(_pack->extends);
            break;
    }

    const size_t k = strlen(_value);

    // no room for the value
    if (k >= room)
    {
        return d_internal_desc_pack_why(_why,
                                        _why_capacity,
                                        D_DESC_BAD_TEXT,
                                        "%s: a value longer than the header "
                                        "keeps: '%s'",
                                        _where,
                                        _key);
    }

    memcpy(out,
           _value,
           k + 1u);

    return 0;
}

/**
 * @brief One header line, "KEY VALUE...", into the pack: its key, once, and
 *        its value (d_internal_desc_field_value).
 *
 * @param[in,out] _pack          the pack.
 * @param[in,out] _words         the line's words, comment gone; its key is cut
 *                               off at its first space.
 * @param[in]     _line          the line's number.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0, or D_DESC_BAD_TEXT with why for a key that is no field's or comes
 *         twice, or a value it cannot be.
 */
static int
d_internal_desc_field(
    struct dj_desc_pack* _pack,
    char*                _words,
    unsigned             _line,
    char*                _why,
    size_t               _why_capacity
)
{
    static const char* const keys[] =
    {
        "version", "language", "ir", "receiver", "extends", "defines",
        "checked", NULL
    };
    char*      value = _words;
    char       where[32];  // filled before it is read
    size_t     k = 0u;

    // the key, up to a space
    while ( (*value != '\0')  &&
            (*value != ' ')   &&
            (*value != '\t') )
    {
        ++value;
    }

    // the key ended
    if (*value != '\0')
    {
        *value++ = '\0';
    }

    // the spaces before the value
    while ( (*value == ' ') ||
            (*value == '\t') )
    {
        ++value;
    }

    (void)snprintf(where,
                   sizeof(where),
                   "line %u",
                   _line);

    // the field's key, among the keys known
    for (k = 0;
         ( (keys[k] != NULL) &&
           (strcmp(keys[k],
                   _words) != 0) );
         ++k)
    {
    }

    unsigned bit = (keys[k] != NULL) ? (1u << k) : 0u;

    // no such key, a key twice, or no value
    if ( (bit == 0u)            ||
         (_pack->fields & bit)  ||
         (*value == '\0') )
    {
        return d_internal_desc_pack_why(_why,
                                        _why_capacity,
                                        D_DESC_BAD_TEXT,
                                        "%s: a field the header has not, or "
                                        "has twice, or with no value: '%s'",
                                        where,
                                        _words);
    }

    _pack->fields |= bit;

    return d_internal_desc_field_value(_pack,
                                       bit,
                                       value,
                                       _words,
                                       where,
                                       _why,
                                       _why_capacity);
}

/**
 * @brief A part's line - "== what" (held) or "what NAME.kind" (named) - into
 *        the pack, the part beginning on the next line.
 *
 * @param[in,out] _pack   the pack.
 * @param[in,out] _words  the line's words; put back as they were when the line
 *                        is a field's.
 * @param[in]     _next   where the next line starts.
 * @param[in]     _line   the line's number.
 * @param[out]    _open   the part held lines are added to now, or `NULL` for a
 *                        named one.
 * @return 1 when the line is one, 0 when it is not, or -D_DESC_BAD_TEXT for a
 *         part twice or of no name.
 */
static int
d_internal_desc_part_line(
    struct dj_desc_pack*           _pack,
    char*                          _words,
    size_t                         _next,
    unsigned                       _line,
    struct dj_internal_desc_part** _open
)
{
    char*   what = _words;
    int     held = 0;
    size_t  n = 0u;

    // "==" opens a part
    if ( (_words[0] == '=') &&
         (_words[1] == '=') )
    {
        held = 1;
        what = _words + 2;

        while ( (*what == ' ') ||
                (*what == '\t') )
        {
            ++what;
        }
    }

    // the part's name
    for (n = 0;
         ( (what[n] != '\0')  &&
           (what[n] != ' ')   &&
           (what[n] != '\t') );
         ++n)
    {
    }

    // one word, no ==: a field's key, not a part's
    if ( (!held) &&
         (what[n] == '\0') )
    {
        return 0;   // a field's key, not a part's
    }

    const char c = what[n];
    what[n] = '\0';
    const int index = d_internal_desc_part_index(what);

    // no part of the name
    if (index < 0)
    {
        what[n] = c;   // a field's line, as it was

        return held ? -D_DESC_BAD_TEXT : 0;
    }

    // a part twice
    if ((_pack->parts[index].held) ||
        (_pack->parts[index].named))
    {
        return -D_DESC_BAD_TEXT;
    }

    _pack->parts[index].held  = (uint8_t)held;
    _pack->parts[index].named = (uint8_t)!held;
    _pack->parts[index].at    = _next;
    _pack->parts[index].line  = _line + 1u;
    *_open                    = held ? &_pack->parts[index] : NULL;

    return 1;
}

/**
 * @brief One line of a pack's header: nothing; its name, first, "pack NAME";
 *        a part's line; or a field, before the parts begin.
 *
 * @param[in,out] _pack          the pack.
 * @param[in,out] _words         the line's words, comment gone.
 * @param[in]     _next          where the next line begins.
 * @param[in]     _line          the line's number.
 * @param[in,out] _open          the held part open, or `NULL`.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return D_DESC_OK, or D_DESC_BAD_TEXT with why.
 */
static int
d_internal_desc_pack_line(
    struct dj_desc_pack*           _pack,
    char*                          _words,
    size_t                         _next,
    unsigned                       _line,
    struct dj_internal_desc_part** _open,
    char*                          _why,
    size_t                         _why_capacity
)
{
    char   where[32] = { 0 };

    (void)snprintf(where,
                   sizeof(where),
                   "line %u",
                   _line);

    // an empty line
    if (_words[0] == '\0')
    {
        return D_DESC_OK;
    }

    // before the name: the pack line
    if (_pack->name[0] == '\0')
    {
        // a first line that is no pack line
        if ( (strncmp(_words,
                      "pack",
                      4) != 0) ||
             ( (_words[4] != ' ') &&
               (_words[4] != '\t') ) )
        {
            return d_internal_desc_pack_why(_why,
                                            _why_capacity,
                                            D_DESC_BAD_TEXT,
                                            "%s: a pack begins with its "
                                            "name: pack NAME%s",
                                            where,
                                            NULL);
        }

        (void)snprintf(_pack->name,
                       sizeof(_pack->name),
                       "%s",
                       _words + 5 + strspn(_words + 5,
                                           " \t"));

        return D_DESC_OK;
    }

    const int named = d_internal_desc_part_line(_pack,
                                                _words,
                                                _next,
                                                _line,
                                                _open);

    // a part's line, or a part twice or of no name
    if (named != 0)
    {
        return (named > 0)
                   ? D_DESC_OK
                   : d_internal_desc_pack_why(_why,
                                              _why_capacity,
                                              -named,
                                              "%s: a part of no name, or "
                                              "one twice%s",
                                              where,
                                              NULL);
    }

    // a field after the parts began
    if ( (_pack->parts[0].at | _pack->parts[1].at |
          _pack->parts[2].at | _pack->parts[3].at) != 0u )
    {
        return d_internal_desc_pack_why(_why,
                                        _why_capacity,
                                        D_DESC_BAD_TEXT,
                                        "%s: a field after the parts "
                                        "began%s",
                                        where,
                                        NULL);
    }

    return d_internal_desc_field(_pack,
                                 _words,
                                 _line,
                                 _why,
                                 _why_capacity);
}

/**
 * @brief A pack's header and the spans of its parts, from its text, a line at
 *        a time (d_internal_desc_pack_line); a held part's lines run to the
 *        next "==" line. The specs' readers have held an untrusted text to
 *        desc_pack.abnf before this reads it; a trusted one is read as
 *        strictly as this reads.
 *
 * @param[in,out] _pack          the pack, its text set.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return D_DESC_OK, or D_DESC_BAD_TEXT with why.
 */
static int
d_internal_desc_pack_read(
    struct dj_desc_pack* _pack,
    char*                _why,
    size_t               _why_capacity
)
{
    struct dj_internal_desc_part*   open = NULL;
    char                            words[D_CFG_DESC_LINE] = { 0 };
    char                            where[32] = { 0 };
    const char*                     text = _pack->text;
    size_t                          at   = 0;
    size_t                          end = 0u;
    unsigned                        line = 0;

    // each line
    for (; at < _pack->size; at = end + 1u)
    {
        end = d_internal_desc_line_end(text,
                                       _pack->size,
                                       at);
        ++line;

        // inside a part: its text, up to the next ==
        if ( (open != NULL) &&
             (!( (text[at] == '=')  &&
                 (at + 1u < end)    &&
                 (text[at + 1] == '=') )) )
        {
            open->size = end + ((end < _pack->size) ? 1u : 0u) - open->at;

            continue;
        }

        // a line too long
        if (d_internal_desc_line_words(text,
                                       at,
                                       end,
                                       words,
                                       sizeof(words)) == (size_t)-1)
        {
            (void)snprintf(where,
                           sizeof(where),
                           "line %u",
                           line);

            return d_internal_desc_pack_why(_why,
                                            _why_capacity,
                                            D_DESC_BAD_TEXT,
                                            "%s: a line longer than a line "
                                            "may be%s",
                                            where,
                                            NULL);
        }

        const int status = d_internal_desc_pack_line(_pack,
                                                     words,
                                                     end + 1u,
                                                     line,
                                                     &open,
                                                     _why,
                                                     _why_capacity);

        // a line refused stops the read
        if (status != D_DESC_OK)
        {
            return status;
        }
    }

    _pack->lines = line;

    return D_DESC_OK;
}

/**
 * @brief Copies a message's key into the block: the words before its "=",
 *        without the spaces after them.
 *
 * @param[in]  _words  the line's words.
 * @param[in]  _eq     its "=".
 * @param[out] _out    where in the block it goes.
 * @return the block past the key and its NUL.
 */
static char*
d_internal_desc_say_key(
    const char* _words,
    const char* _eq,
    char*       _out
)
{
    size_t k = 0u;

    // the key, without the spaces before =
    for (k = (size_t)(_eq - _words);
         ( (k > 0u) &&
           (_words[k - 1] == ' ') );
         --k)
    {
    }

    memcpy(_out,
           _words,
           k);
    _out[k] = '\0';

    return _out + k + 1u;
}

/**
 * @brief Copies a message's text into the block: a text in quotes without
 *        them, \" and \\ read as the quote and the backslash; any other as it
 *        is.
 *
 * @param[in]  _text  the text, after "=" and the space after it; terminated.
 * @param[out] _out   where in the block it goes.
 * @return the block past the text and its NUL.
 */
static char*
d_internal_desc_say_text(
    const char* _text,
    char*       _out
)
{
    const size_t   n = strlen(_text);

    // a quoted text: its escapes undone
    if ( (n >= 2u)          &&
         (_text[0] == '"')  &&
         (_text[n - 1] == '"') )
    {
        for (size_t k = 1; k + 1u < n; ++k)
        {
            *_out++ = ( (_text[k] == '\\') &&
                        (k + 2u < n) ) ? _text[++k] : _text[k];
        }

        *_out++ = '\0';

        return _out;
    }

    memcpy(_out,
           _text,
           n + 1u);

    return _out + n + 1u;
}

/**
 * @brief The messages part's lines, "key = text", kept: each key once, at most
 *        _most of them. A text may be empty (d_internal_desc_say_text).
 *
 * @param[in,out] _pack          the pack: its messages and their block.
 * @param[in]     _most          the most messages it may have.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return D_DESC_OK, D_DESC_BAD_TEXT with why, D_DESC_TOO_LONG, or
 *         D_DESC_NO_MEMORY.
 */
static int
d_internal_desc_says(
    struct dj_desc_pack* _pack,
    size_t               _most,
    char*                _why,
    size_t               _why_capacity
)
{
    const struct dj_internal_desc_part*   p =
        &_pack->parts[D_INTERNAL_DESC_PART_MESSAGES];
    const char*                           text = _pack->text + p->at;
    char                                  words[D_CFG_DESC_LINE] = { 0 };
    size_t                                at = 0;

    _pack->block = (char*)malloc(p->size + 1u);
    _pack->says  = (struct dj_internal_desc_say*)calloc(_most + 1u,
                                                        sizeof(*_pack->says));

    // no memory for the messages
    if ( (_pack->block == NULL) ||
         (_pack->says == NULL) )
    {
        return D_DESC_NO_MEMORY;
    }

    char* out = _pack->block;

    // each line of the messages
    while (at < p->size)
    {
        const size_t end = d_internal_desc_line_end(text,
                                                    p->size,
                                                    at);
        const size_t n = d_internal_desc_line_words(text,
                                                    at,
                                                    end,
                                                    words,
                                                    sizeof(words));
        at  = end + 1u;

        // an empty line, or one too long
        if ( (n == 0u) ||
             (n == (size_t)-1) )
        {
            continue;
        }

        char* eq = strchr(words,
                          '=');

        // a line with no =, or too many messages
        if ( (eq == NULL) ||
             (_pack->say_count >= _most) )
        {
            return d_internal_desc_pack_why(_why,
                                            _why_capacity,
                                            (eq == NULL) ? D_DESC_BAD_TEXT
                                                         : D_DESC_TOO_LONG,
                                            "messages: not key = text, or "
                                            "more than the limit: '%s'%s",
                                            words,
                                            NULL);
        }

        _pack->says[_pack->say_count].key  = out;
        out                                = d_internal_desc_say_key(words,
                                                                     eq,
                                                                     out);
        _pack->says[_pack->say_count].text = out;
        out                                =
            d_internal_desc_say_text(eq + 1 + strspn(eq + 1,
                                                     " \t"),
                                     out);

        // each message before, for the same key
        for (size_t k = 0; k < _pack->say_count; ++k)
        {
            if (strcmp(_pack->says[k].key,
                       _pack->says[_pack->say_count].key) == 0)
            {
                return d_internal_desc_pack_why(_why,
                                                _why_capacity,
                                                D_DESC_BAD_TEXT,
                                                "messages: the key '%s' "
                                                "twice%s",
                                                _pack->says[k].key,
                                                NULL);
            }
        }

        ++_pack->say_count;
    }

    return D_DESC_OK;
}

/**
 * @brief A part's logical lines that say something: not blank, not a comment,
 *        and for a grammar not a line that carries on the one before it.
 *
 * @param[in] _pack     the pack.
 * @param[in] _part     the part, D_INTERNAL_DESC_PART_*.
 * @param[in] _grammar  1 for a grammar's lines, which a line that starts with
 *                      white space carries on, else 0.
 * @return the count.
 */
static size_t
d_internal_desc_part_count(
    const struct dj_desc_pack* _pack,
    unsigned                   _part,
    int                        _grammar
)
{
    const struct dj_internal_desc_part*   p    = &_pack->parts[_part];
    const char*                           text = _pack->text + p->at;
    size_t                                at   = 0;
    size_t                                first = 0u;
    size_t                                count = 0;

    // each line of the part
    while (at < p->size)
    {
        const size_t end = d_internal_desc_line_end(text,
                                                    p->size,
                                                    at);

        // the spaces before its first word
        for (first = at;
             ( (first < end) &&
               ( (text[first] == ' ') ||
                 (text[first] == '\t') ) );
             ++first)
        {
        }

        // a line with words; in the grammar, only one that is not indented
        if ( (first < end)          &&
             (text[first] != '#')   &&
             (text[first] != '\r')  &&
             ( (!_grammar) ||
               (first == at) ) )
        {
            ++count;
        }

        at = end + 1u;
    }

    return count;
}

/**
 * @brief A pack's lexicon, empty, its frames held to the limits' phrases
 *        before any line is read (DS67 A): the knob's where they say 0, or
 *        more than it.
 *
 * @param[in]     _session  the session, for its language.
 * @param[in,out] _pack     the pack: its words made.
 * @param[in]     _limits   the limits: frame_phrases.
 * @return 0, or -1 for no memory.
 */
static int
d_internal_desc_pack_lexicon(
    const struct dj_desc*             _session,
    struct dj_desc_pack*              _pack,
    const struct dj_desc_pack_limits* _limits
)
{
    const size_t phrases = _limits->frame_phrases;

    _pack->words = d_desc_lexicon_new(_session->language,
                                      _pack->name);

    // a lexicon, which while empty takes any limit the knob lets
    return ( (_pack->words != NULL) &&
             (d_desc_lexicon_set_frame_phrases(
                  _pack->words,
                  (phrases <= (size_t)D_CFG_DESC_FRAME_PHRASES)
                      ? (unsigned)phrases
                      : 0u) == 0) ) ? 0 : -1;
}

/**
 * @brief The pack's lexicon, from its lexicon part, or none: every entry of its
 *        domain, the pack's name - an "@domain" line naming another is refused
 *        - at most as many as the limits' entries, and no frame listing more
 *        phrases than their frame_phrases (DS67 A).
 *
 * @param[in,out] _session       the session, for its language.
 * @param[in,out] _pack          the pack: its words.
 * @param[in]     _limits        the limits: entries and frame_phrases.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return D_DESC_OK, D_DESC_BAD_TEXT or D_DESC_REFUSED with why,
 *         D_DESC_TOO_LONG, or D_DESC_NO_MEMORY.
 */
static int
d_internal_desc_pack_words(
    struct dj_desc*                   _session,
    struct dj_desc_pack*              _pack,
    const struct dj_desc_pack_limits* _limits,
    char*                             _why,
    size_t                            _why_capacity
)
{
    const struct dj_internal_desc_part* p =
        &_pack->parts[D_INTERNAL_DESC_PART_LEXICON];
    const char*   text = _pack->text + p->at;
    char          words[D_CFG_DESC_LINE] = { 0 };
    size_t        at   = 0;

    // no memory for the words
    if (d_internal_desc_pack_lexicon(_session,
                                     _pack,
                                     _limits) != 0)
    {
        return D_DESC_NO_MEMORY;
    }

    // each line of the words, for a @domain the pack may not set
    while ((p->held) &&
           (at < p->size))
    {
        const size_t end = d_internal_desc_line_end(text,
                                                    p->size,
                                                    at);

        // a @domain other than the pack's
        if ( (d_internal_desc_line_words(text,
                                         at,
                                         end,
                                         words,
                                         sizeof(words)) != (size_t)-1)  &&
             (strncmp(words,
                      "@domain",
                      7) == 0)                                          &&
             (strcmp(words + 7 + strspn(words + 7,
                                        " \t"),
                     _pack->name) != 0) )
        {
            return d_internal_desc_pack_why(_why,
                                            _why_capacity,
                                            D_DESC_REFUSED,
                                            "its lexicon "
                                            "names a domain other than the "
                                            "pack's: '%s'%s",
                                            words,
                                            NULL);
        }

        at = end + 1u;
    }

    // no words part
    if (!p->held)
    {
        return D_DESC_OK;
    }

    // its domain first, so that every entry is the pack's
    const size_t head = strlen(_pack->name) + 9u;
    char* joined = (char*)malloc(head + p->size + 1u);

    // no memory for the joined text
    if (joined == NULL)
    {
        return D_DESC_NO_MEMORY;
    }

    snprintf(joined,
             head + 1u,
             "@domain %s\n",
             _pack->name);
    memcpy(joined + head,
           text,
           p->size);
    joined[head + p->size] = '\0';
    const int line = d_desc_lexicon_load(_pack->words,
                                         joined,
                                         head + p->size,
                                         _why,
                                         _why_capacity);
    free(joined);

    // a line the lexicon refused
    if (line != 0)
    {
        return D_DESC_BAD_TEXT;
    }

    return (d_desc_lexicon_count(_pack->words) <= _limits->entries)
               ? D_DESC_OK
               : d_internal_desc_pack_why(_why,
                                          _why_capacity,
                                          D_DESC_TOO_LONG,
                                          "its lexicon has "
                                          "more entries than the limit%s%s",
                                          "",
                                          NULL);
}

/**
 * @brief A pack's parts kept: its words, its messages and what its sentences
 *        mean, its grammar's and corpus's lines counted against their limits.
 *
 * @param[in,out] _session       the session.
 * @param[in,out] _pack          the pack.
 * @param[in]     _limits        the limits.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return D_DESC_OK, or a status with why.
 */
static int
d_internal_desc_pack_parts(
    struct dj_desc*                   _session,
    struct dj_desc_pack*              _pack,
    const struct dj_desc_pack_limits* _limits,
    char*                             _why,
    size_t                            _why_capacity
)
{
    int status = d_internal_desc_pack_words(_session,
                                            _pack,
                                            _limits,
                                            _why,
                                            _why_capacity);

    // the messages, where they are
    if ( (status == D_DESC_OK) &&
         (_pack->parts[D_INTERNAL_DESC_PART_MESSAGES].held) )
    {
        status = d_internal_desc_says(_pack,
                                      _limits->messages,
                                      _why,
                                      _why_capacity);
    }

    // what its sentences mean, with the messages it refuses others by
    if ( (status == D_DESC_OK) &&
         (_pack->parts[D_INTERNAL_DESC_PART_LOGIC].held) )
    {
        const struct dj_internal_desc_part* p =
            &_pack->parts[D_INTERNAL_DESC_PART_LOGIC];

        _pack->logic = d_desc_internal_logic_new(_pack,
                                                 _pack->text + p->at,
                                                 p->size,
                                                 p->line,
                                                 _why,
                                                 _why_capacity,
                                                 &status);
    }

    // more constructions or corpus sentences than the limits
    if ( (status == D_DESC_OK) &&
         ( (d_internal_desc_part_count(_pack,
                                       D_INTERNAL_DESC_PART_GRAMMAR,
                                       1) > _limits->constructions) ||
           (d_internal_desc_part_count(_pack,
                                       D_INTERNAL_DESC_PART_CORPUS,
                                       0) > _limits->sentences) ) )
    {
        status = d_internal_desc_pack_why(_why,
                                          _why_capacity,
                                          D_DESC_TOO_LONG,
                                          "more "
                                          "constructions or corpus sentences "
                                          "than the limits%s%s",
                                          "",
                                          NULL);
    }

    return status;
}

/**
 * @brief A pack's text read: held to its specs, whole and each part (unless the
 *        program's own), its header and parts found, its fields there that must
 *        be, its limits kept, its words, messages and logic read.
 *
 * @note A part named rather than held is refused: a pack is loaded with its
 *       parts in it (desc_gen).
 *
 * @param[in,out] _session       the session.
 * @param[in,out] _pack          the pack, its text set.
 * @param[in]     _flags         D_DESC_PACK_TRUSTED for the program's own, or
 *                               0.
 * @param[in]     _limits        the limits.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return D_DESC_OK, or a status with why.
 */
static int
d_internal_desc_pack_text(
    struct dj_desc*                   _session,
    struct dj_desc_pack*              _pack,
    unsigned                          _flags,
    const struct dj_desc_pack_limits* _limits,
    char*                             _why,
    size_t                            _why_capacity
)
{
    const unsigned need = D_INTERNAL_DESC_FIELD_VERSION |
                          D_INTERNAL_DESC_FIELD_LANGUAGE |
                          D_INTERNAL_DESC_FIELD_IR;
    int                                   status = D_DESC_OK;

    // an untrusted pack is checked against its format first
    if (!(_flags & D_DESC_PACK_TRUSTED))
    {
        status = d_internal_desc_spec_read(_session,
                                           "pack",
                                           _pack->text,
                                           _pack->size,
                                           1u,
                                           _why,
                                           _why_capacity);
    }

    // then read
    if (status == D_DESC_OK)
    {
        status = d_internal_desc_pack_read(_pack,
                                           _why,
                                           _why_capacity);
    }

    // no name, or a field it needs missing
    if ( (status == D_DESC_OK) &&
         ( (_pack->name[0] == '\0') ||
           ((_pack->fields & need) != need) ) )
    {
        status = d_internal_desc_pack_why(_why,
                                          _why_capacity,
                                          D_DESC_BAD_TEXT,
                                          "its header must "
                                          "say its name, version, language "
                                          "and ir%s%s",
                                          "",
                                          NULL);
    }

    // more lines than the limits
    if ( (status == D_DESC_OK) &&
         (_pack->lines > _limits->lines) )
    {
        status = d_internal_desc_pack_why(_why,
                                          _why_capacity,
                                          D_DESC_TOO_LONG,
                                          "more lines than "
                                          "the limit%s%s",
                                          "",
                                          NULL);
    }

    // each part
    for (unsigned i = 0;
         ( (status == D_DESC_OK) &&
           (i < D_INTERNAL_DESC_PARTS) );
         ++i)
    {
        const struct dj_internal_desc_part* p = &_pack->parts[i];

        // a part named but not held
        if (p->named)
        {
            status = d_internal_desc_pack_why(_why,
                                              _why_capacity,
                                              D_DESC_REFUSED,
                                              "its %s is "
                                              "named, not held: a pack is "
                                              "loaded with its parts in it "
                                              "(desc_gen)%s",
                                              dj_internal_desc_part_names[i],
                                              NULL);
        }
        else if ( (p->held) &&
                  (!(_flags & D_DESC_PACK_TRUSTED)) )
        {
            status = d_internal_desc_spec_read(_session,
                                               dj_internal_desc_part_formats[i],
                                               _pack->text + p->at,
                                               p->size,
                                               p->line,
                                               _why,
                                               _why_capacity);
        }
    }

    return (status != D_DESC_OK)
               ? status : d_internal_desc_pack_parts(_session,
                                                     _pack,
                                                     _limits,
                                                     _why,
                                                     _why_capacity);
}


//==============================================================================
// 4.  A PACK IN A SESSION
//==============================================================================

/**
 * @brief The set's conflicts and expect lines, as desc's step 4 gate holds the
 *        tree's grammars to them: IELR(1) tables (L17 A), every conflict
 *        declared, every expect line's word on one, every name and word a line
 *        gives something, every construction usable.
 *
 * @param[in,out] _session       the session.
 * @param[out]    _why           why it fails: the first finding that does.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return D_DESC_OK, or D_DESC_REFUSED with the first that fails;
 *         D_DESC_NO_MEMORY.
 */
static int
d_internal_desc_conflicts(
    struct dj_desc* _session,
    char*           _why,
    size_t          _why_capacity
);

/**
 * @brief The next name of a list of names, one space or more apart; one longer
 *        than _out is cut.
 *
 * @param[in]  _list      where the list goes on.
 * @param[out] _out       the name, terminated.
 * @param[in]  _capacity  _out's size in bytes.
 * @return where the list goes on after it, or `NULL` at its end.
 */
static const char*
d_internal_desc_next_name(
    const char* _list,
    char*       _out,
    size_t      _capacity
)
{
    _list += strspn(_list,
                    " \t");

    // the list's end
    if (*_list == '\0')
    {
        return NULL;
    }

    const size_t n = strcspn(_list,
                             " \t");
    snprintf(_out,
             _capacity,
             "%.*s",
             (int)((n < _capacity) ? n
                                   : _capacity - 1u),
             _list);

    return _list + n;
}

/*
d_desc_internal_pack_scope
  The pack's scope: its prefix its name, its base the categories before it. Each
category it extends must be one of those, and open; each it defines must be new
to the grammar, D_DESC_CATEGORIES_MOST at most. The first that is not answers 1
with why.
*/
int
d_desc_internal_pack_scope(
    struct dj_desc*            _session,
    const struct dj_desc_pack* _pack,
    size_t                     _base,
    struct dj_desc_scope*      _scope,
    char*                      _why,
    size_t                     _why_capacity
)
{
    const struct dj_desc_grammar*   g = &_session->grammar;
    const char*                     list = NULL;
    char                            name[64] = { 0 };
    uint32_t                        symbol = 0u;
    size_t                          i = 0u;

    memset(_scope,
           0,
           sizeof(*_scope));
    _scope->prefix = _pack->name;
    _scope->base   = _base;

    // each category the pack extends
    for (list = d_internal_desc_next_name(_pack->extends,
                                          name,
                                          sizeof(name));
         list != NULL;
         list = d_internal_desc_next_name(list,
                                          name,
                                          sizeof(name)))
    {
        symbol = d_desc_symbol(_session,
                               name,
                               strlen(name));

        // the category among the base's
        for (i = 0;
             ( (i < _base) &&
               (g->categories[i] != symbol) );
             ++i)
        {
        }

        // not a base category, or one that is not open
        if ( (i == _base) ||
             (!d_desc_internal_category_in(&g->open,
                                           i)) )
        {
            return d_internal_desc_pack_why(_why,
                                            _why_capacity,
                                            1,
                                            "the pack %s extends %s, which "
                                            "the core does not open",
                                            _pack->name,
                                            name);
        }

        _scope->extends |= (uint64_t)1u << (unsigned)i;
    }

    // each category the pack defines
    for (list = d_internal_desc_next_name(_pack->defines,
                                          name,
                                          sizeof(name));
         list != NULL;
         list = d_internal_desc_next_name(list,
                                          name,
                                          sizeof(name)))
    {
        symbol = d_desc_symbol(_session,
                               name,
                               strlen(name));

        // the category among all the grammar's
        for (i = 0;
             ( (i < g->category_count) &&
               (g->categories[i] != symbol) );
             ++i)
        {
        }

        // one defined before, or too many
        if ( (i != g->category_count) ||
             (_scope->define_count >= D_DESC_CATEGORIES_MOST) )
        {
            return d_internal_desc_pack_why(_why,
                                            _why_capacity,
                                            1,
                                            "the pack %s defines %s, which "
                                            "the core, the program or "
                                            "another pack has",
                                            _pack->name,
                                            name);
        }

        _scope->defines[_scope->define_count++] = symbol;
    }

    return 0;
}

/*
d_desc_internal_pack_lexicon
  The pack's words, or `NULL` when it has none.
*/
struct dj_desc_lexicon*
d_desc_internal_pack_lexicon(
    const struct dj_desc_pack* _pack
)
{
    return _pack->words;
}

/*
d_desc_internal_pack_grammar
  The grammar part's lines and their size; `NULL` when the pack holds no
grammar.
*/
const char*
d_desc_internal_pack_grammar(
    const struct dj_desc_pack* _pack,
    size_t*                    _size
)
{
    const struct dj_internal_desc_part* p =
        &_pack->parts[D_INTERNAL_DESC_PART_GRAMMAR];

    *_size = p->size;

    return p->held ? _pack->text + p->at : NULL;
}

/**
 * @brief A session's pack taken out of its list, the rest kept in order.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _pack     the pack.
 */
static void
d_internal_desc_pack_out(
    struct dj_desc*      _session,
    struct dj_desc_pack* _pack
)
{
    size_t k = 0;

    // each pack but this one, kept
    for (size_t i = 0; i < _session->pack_count; ++i)
    {
        if (_session->packs[i] != _pack)
        {
            _session->packs[k++] = _session->packs[i];
        }
    }

    _session->pack_count = k;

    return;
}

/**
 * @brief Whether a pack's word reads every form as the core's entry for it
 *        does.
 *
 * @param[in] _mine       the pack's lexicon.
 * @param[in] _word       its word.
 * @param[in] _core       the core's lexicon.
 * @param[in] _core_word  the core's entry.
 * @return 1 when every form is the same, else 0.
 */
static int
d_internal_desc_same_forms(
    const struct dj_desc_lexicon* _mine,
    const struct dj_desc_entry*   _word,
    const struct dj_desc_lexicon* _core,
    const struct dj_desc_entry*   _core_word
)
{
    char     a[128] = { 0 };
    char     b[128] = { 0 };

    // each form, for one the two spell differently
    for (unsigned form = 0; form < D_DESC_FORMS; ++form)
    {
        const size_t m = d_desc_lexicon_form(_mine,
                                             _word,
                                             form,
                                             a,
                                             sizeof(a));
        const size_t n = d_desc_lexicon_form(_core,
                                             _core_word,
                                             form,
                                             b,
                                             sizeof(b));

        // the forms differ
        if ( (m != n) ||
             ( (m != 0u) &&
               (strcmp(a,
                       b) != 0) ) )
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Whether each of a pack's words the core has - its lemma and category -
 *        is read as the core reads it: the same features, class, flags and
 *        forms. A pack gives such a word its own sense (L21 A), and nothing
 *        more: a word read another way would read the core's sentences another
 *        way, for receivers that never asked for the pack.
 *
 * @param[in]  _session       the session: its core lexicon.
 * @param[in]  _pack          the pack.
 * @param[out] _why           the first word that is not.
 * @param[in]  _why_capacity  _why's size in bytes.
 * @return D_DESC_OK, or D_DESC_REFUSED with the first word that is not.
 */
static int
d_internal_desc_pack_agrees(
    const struct dj_desc*      _session,
    const struct dj_desc_pack* _pack,
    char*                      _why,
    size_t                     _why_capacity
)
{
    const struct dj_desc_entry*   core = NULL;
    size_t                        count = d_desc_lexicon_count(_pack->words);

    // each word of the pack
    for (size_t i = 0;
         ( (_pack->words != NULL) &&
           (i < count) );
         ++i)
    {
        const struct dj_desc_entry* mine = d_desc_lexicon_entry(_pack->words,
                                                                i);
        core = (mine != NULL)
                   ? d_desc_lexicon_find(_session->core,
                                         mine->lemma,
                                         mine->category)
                   : NULL;

        // a word the core has, with other features or forms
        if ( (core != NULL) &&
             ( (mine->features != core->features)      ||
               (mine->inflection != core->inflection)  ||
               (mine->flags != core->flags)            ||
               (!d_internal_desc_same_forms(_pack->words,
                                            mine,
                                            _session->core,
                                            core)) ) )
        {
            return d_internal_desc_pack_why(_why,
                                            _why_capacity,
                                            D_DESC_REFUSED,
                                            "its word '%s' "
                                            "is the core's, read another "
                                            "way: a pack may give a word of "
                                            "the core's its own sense, and "
                                            "no other form or feature%s",
                                            mine->lemma,
                                            NULL);
        }
    }

    return D_DESC_OK;
}

/**
 * @brief Whether a session may hold a pack at all: one of its language (its
 *        tag, or the tag's primary subtag, as "en" serves "en-GB"), of the
 *        meaning's version it reads, whose words the core has read as the core
 *        reads them, of a name it holds no pack by, with room for one more.
 *
 * @param[in]  _session       the session.
 * @param[in]  _pack          the pack.
 * @param[out] _why           why it may not.
 * @param[in]  _why_capacity  _why's size in bytes.
 * @return D_DESC_OK, or D_DESC_REFUSED with why.
 */
static int
d_internal_desc_pack_fits(
    const struct dj_desc*      _session,
    const struct dj_desc_pack* _pack,
    char*                      _why,
    size_t                     _why_capacity
)
{
    const char*   tag = _session->language->tag;
    const size_t  n   = strlen(_pack->language);

    // a pack of another language
    if ( (strcmp(tag,
                 _pack->language) != 0) &&
         ( (strncmp(tag,
                    _pack->language,
                    n) != 0) ||
           (tag[n] != '-') ) )
    {
        return d_internal_desc_pack_why(_why,
                                        _why_capacity,
                                        D_DESC_REFUSED,
                                        "a pack for %s, in a session of %s",
                                        _pack->language,
                                        tag);
    }

    // a pack of another version of the meanings
    if (_pack->ir != D_INTERNAL_DESC_IR)
    {
        return d_internal_desc_pack_why(_why,
                                        _why_capacity,
                                        D_DESC_REFUSED,
                                        "a pack of the meaning's version "
                                        "%s; this engine reads 0%s",
                                        (_pack->ir == 1ul) ? "1" : "past 0",
                                        NULL);
    }

    // a pack whose words the core disagrees with
    if (d_internal_desc_pack_agrees(_session,
                                    _pack,
                                    _why,
                                    _why_capacity) != D_DESC_OK)
    {
        return D_DESC_REFUSED;
    }

    // each pack held, for one of the same name
    for (size_t i = 0; i < _session->pack_count; ++i)
    {
        if (strcmp(_session->packs[i]->name,
                   _pack->name) == 0)
        {
            return d_internal_desc_pack_why(_why,
                                            _why_capacity,
                                            D_DESC_REFUSED,
                                            "the session "
                                            "holds another pack %s already%s",
                                            _pack->name,
                                            NULL);
        }
    }

    return ( (_session->pack_count < (size_t)D_CFG_DESC_PACKS) &&
             (_session->layer_count < (size_t)D_CFG_DESC_LEXICONS) )
               ? D_DESC_OK
               : d_internal_desc_pack_why(_why,
                                          _why_capacity,
                                          D_DESC_REFUSED,
                                          "the session holds "
                                          "as many packs and lexicons as it "
                                          "may (D_CFG_DESC_PACKS, "
                                          "D_CFG_DESC_LEXICONS)%s%s",
                                          "",
                                          NULL);
}

/**
 * @brief A pack put among the session's, by name, and the session composed
 *        again: then trusted, when its digest names the set the session now
 *        holds, or the set's conflicts and expect lines checked.
 *
 * @note Its corpus is read when it is built (desc_pack), and by d_desc_check,
 *       not here: a session's language may write a sentence otherwise than the
 *       pack's own does - its number words, a variant's spelling - and that
 *       says nothing against the pack.
 *
 * @param[in,out] _session       the session.
 * @param[in,out] _pack          the pack; trusted, when its digest names the
 *                               set.
 * @param[out]    _why           why it is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return D_DESC_OK; or, the pack taken out and the session composed as it was,
 *         D_DESC_REFUSED with why, or D_DESC_NO_MEMORY.
 */
static int
d_internal_desc_pack_join(
    struct dj_desc*      _session,
    struct dj_desc_pack* _pack,
    char*                _why,
    size_t               _why_capacity
)
{
    char     why[D_DESC_REPORT_TEXT] = { 0 };
    size_t   i = 0u;
    int      status = D_DESC_OK;

    // the packs moved up, to keep them by name
    for (i = _session->pack_count;
         ( (i > 0u) &&
           (strcmp(_session->packs[i - 1u]->name,
                   _pack->name) > 0) );
         --i)
    {
        _session->packs[i] = _session->packs[i - 1u];
    }

    _session->packs[i] = _pack;
    ++_session->pack_count;
    why[0]             = '\0';
    const int line = d_desc_internal_compose(_session,
                                             why,
                                             sizeof(why));

    // a pack whose words the lexicon refused
    if (line != 0)
    {
        status = (line < 0) ? D_DESC_NO_MEMORY
                 : d_internal_desc_pack_why(_why,
                                            _why_capacity,
                                            D_DESC_REFUSED,
                                            "its grammar: %s"
                                            "%s",
                                            why,
                                            NULL);
    }
    else if ( (_pack->fields & D_INTERNAL_DESC_FIELD_CHECKED) &&
              (_pack->checked == d_desc_digest(_session)) )
    {
        _pack->trusted = 1u;
    }
    else
    {
        status = d_internal_desc_conflicts(_session,
                                           _why,
                                           _why_capacity);
    }

    // a pack refused leaves the session as it was
    if (status != D_DESC_OK)
    {
        d_internal_desc_pack_out(_session,
                                 _pack);
        (void)d_desc_internal_compose(_session,
                                      NULL,
                                      0u);
    }

    return status;
}

/**
 * @brief The pack a session holds already that is the same as a pack read:
 *        its name, its size and its text.
 *
 * @param[in] _session  the session.
 * @param[in] _pack     the pack read.
 * @return the pack held, or `NULL` for none.
 */
static struct dj_desc_pack*
d_internal_desc_pack_held(
    const struct dj_desc*      _session,
    const struct dj_desc_pack* _pack
)
{
    // each pack held, for this one
    for (size_t i = 0; i < _session->pack_count; ++i)
    {
        // the same name and the same text
        if ( (strcmp(_session->packs[i]->name,
                     _pack->name) == 0)                 &&
             (_session->packs[i]->size == _pack->size)  &&
             (memcmp(_session->packs[i]->text,
                     _pack->text,
                     _pack->size) == 0) )
        {
            return _session->packs[i];
        }
    }

    return NULL;
}

/**
 * @brief A new pack holding a copy of a text, held once.
 *
 * @param[in] _text  the text.
 * @param[in] _size  its size in bytes.
 * @return the pack, or `NULL` when memory cannot be had.
 */
static struct dj_desc_pack*
d_internal_desc_pack_new(
    const char* _text,
    size_t      _size
)
{
    struct dj_desc_pack* pack = (struct dj_desc_pack*)calloc(1u,
                                                             sizeof(*pack));

    // no memory for the pack or its text
    if ( (pack == NULL) ||
         ( (pack->text = (char*)malloc(_size + 1u)) == NULL ) )
    {
        free(pack);

        return NULL;
    }

    memcpy(pack->text,
           _text,
           _size);
    pack->object.meta = &dj_desc_pack_meta;
    pack->text[_size] = '\0';
    pack->size        = _size;
    pack->holds       = 1u;

    return pack;
}

/*
d_desc_pack_load
  The text is copied (d_internal_desc_pack_new) and read
(d_internal_desc_pack_text); the same pack again, as a module made twice loads
it, is held once more instead (d_internal_desc_pack_held). Otherwise it must fit
the session (d_internal_desc_pack_fits) and join it (d_internal_desc_pack_join).
A pack refused is freed, and the session is as it was.
*/
int
d_desc_pack_load(
    struct dj_desc*                   _session,
    const char*                       _text,
    size_t                            _size,
    unsigned                          _flags,
    const struct dj_desc_pack_limits* _limits,
    struct dj_desc_pack**             _pack,
    char*                             _why,
    size_t                            _why_capacity
)
{
    struct dj_desc_pack_limits limits = { 0 };

    // nothing loaded yet
    if (_pack != NULL)
    {
        *_pack = NULL;
    }

    // an empty reason first
    if ( (_why != NULL) &&
         (_why_capacity != 0u) )
    {
        _why[0] = '\0';
    }

    // a session and a text
    if ( (_session == NULL) ||
         (_text == NULL) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    // the limits given, or the defaults
    if (_limits != NULL)
    {
        limits = *_limits;
    }
    else
    {
        d_desc_pack_limits_default(&limits);
    }

    // a text past the limit's bytes
    if (_size > limits.bytes)
    {
        return d_internal_desc_pack_why(_why,
                                        _why_capacity,
                                        D_DESC_TOO_LONG,
                                        "a pack longer than the limit%s%s",
                                        "",
                                        NULL);
    }

    struct dj_desc_pack* pack = d_internal_desc_pack_new(_text,
                                                         _size);

    // no memory for the pack
    if (pack == NULL)
    {
        return D_DESC_NO_MEMORY;
    }

    int status = d_internal_desc_pack_text(_session,
                                           pack,
                                           _flags,
                                           &limits,
                                           _why,
                                           _why_capacity);
    struct dj_desc_pack* held =
        (status == D_DESC_OK) ? d_internal_desc_pack_held(_session,
                                                          pack)
                              : NULL;

    // the same pack again, as a module made twice loads it: held once more
    if (held != NULL)
    {
        d_internal_desc_pack_free(pack);
        ++held->holds;
        pack = held;
    }
    else if (status == D_DESC_OK)
    {
        status = d_internal_desc_pack_fits(_session,
                                           pack,
                                           _why,
                                           _why_capacity);
        status = (status == D_DESC_OK)
                     ? d_internal_desc_pack_join(_session,
                                                 pack,
                                                 _why,
                                                 _why_capacity)
                     : status;
    }

    if (status != D_DESC_OK)
    {
        d_internal_desc_pack_free(pack);

        return status;
    }

    if (_pack != NULL)
    {
        *_pack = pack;
    }

    return D_DESC_OK;
}

/*
d_desc_pack_unload
  One hold of the pack given up; at the last, it is taken out, the session
composed again, and the pack freed. A pack the session does not hold:
D_DESC_BAD_ARGUMENT.
*/
int
d_desc_pack_unload(
    struct dj_desc*      _session,
    struct dj_desc_pack* _pack
)
{
    // each pack held, for this one
    for (size_t i = 0;
         ( (_session != NULL) &&
           (i < _session->pack_count) );
         ++i)
    {
        if (_session->packs[i] == _pack)
        {
            // the last hold: the pack leaves the session
            if (--_pack->holds == 0u)
            {
                d_internal_desc_pack_out(_session,
                                         _pack);
                (void)d_desc_internal_compose(_session,
                                              NULL,
                                              0u);
                d_internal_desc_pack_free(_pack);
            }

            return D_DESC_OK;
        }
    }

    return D_DESC_BAD_ARGUMENT;
}

/*
d_desc_internal_packs_free
  Every pack the session holds, last first, whatever its holds, then the specs'
readers.
*/
void
d_desc_internal_packs_free(
    struct dj_desc* _session
)
{
    // each pack, freed
    while (_session->pack_count != 0u)
    {
        d_internal_desc_pack_free(_session->packs[--_session->pack_count]);
    }

    d_internal_desc_specs_free(_session->specs);
    _session->specs = NULL;

    return;
}


//==============================================================================
// 5.  WHAT A PACK HOLDS
//==============================================================================

/*
d_desc_pack_name
  The pack's name; `NULL` with no pack.
*/
const char*
d_desc_pack_name(
    const struct dj_desc_pack* _pack
)
{
    return (_pack != NULL) ? _pack->name : NULL;
}

/*
d_desc_pack_version
  The pack's version; 0 with no pack.
*/
unsigned long
d_desc_pack_version(
    const struct dj_desc_pack* _pack
)
{
    return (_pack != NULL) ? _pack->version : 0ul;
}

/*
d_desc_pack_receiver
  The receiver the pack's header names; `NULL` when it names none, and with no
pack.
*/
const char*
d_desc_pack_receiver(
    const struct dj_desc_pack* _pack
)
{
    return ( (_pack != NULL) &&
             (_pack->receiver[0] != '\0') )
               ? _pack->receiver : NULL;
}

/*
d_desc_pack_say
  The message the key names, searched in order; `NULL` for none.
*/
const char*
d_desc_pack_say(
    const struct dj_desc_pack* _pack,
    const char*                _key
)
{
    // each message, for the key
    for (size_t i = 0;
         ( (_pack != NULL)  &&
           (_key != NULL)   &&
           (i < _pack->say_count) );
         ++i)
    {
        if (strcmp(_pack->says[i].key,
                   _key) == 0)
        {
            return _pack->says[i].text;
        }
    }

    return NULL;
}

// dj_internal_desc_pack_ways
//   constant: each address's name, by its D_DESC_ADDRESS_*, as a message's
// line for it is keyed: "push-what.familiar" (DS140 B).
static const char* const dj_internal_desc_pack_ways[D_DESC_ADDRESSES] =
{
    "formal", "familiar", "infinitive"
};

/*
d_desc_pack_say_as
  The key's line for the style's address, "KEY.ADDRESS", where the pack has
one; else its plain line. A key too long to name with its address has its
plain line.
*/
const char*
d_desc_pack_say_as(
    const struct dj_desc_pack*  _pack,
    const char*                 _key,
    const struct dj_desc_style* _style
)
{
    char           key[D_CFG_DESC_LINE] = { 0 };
    const unsigned address = (_style != NULL)
                                 ? _style->address
                                 : (unsigned)D_CFG_DESC_STYLE_ADDRESS;
    const char*    text = NULL;

    // the address's own line, where it is named and the pack has it
    if ( (_key != NULL)                &&
         (address < D_DESC_ADDRESSES)  &&
         (strlen(_key) + 12u < sizeof(key)) )
    {
        (void)snprintf(key,
                       sizeof(key),
                       "%s.%s",
                       _key,
                       dj_internal_desc_pack_ways[address]);
        text = d_desc_pack_say(_pack,
                               key);
    }

    return (text != NULL) ? text : d_desc_pack_say(_pack,
                                                   _key);
}

/*
d_desc_pack_logic
  What the pack's sentences mean; `NULL` with no pack or none.
*/
struct dj_desc_logic*
d_desc_pack_logic(
    const struct dj_desc_pack* _pack
)
{
    return (_pack != NULL) ? _pack->logic : NULL;
}

/*
d_desc_pack_words
  The pack's lexicon, which may be changed; `NULL` with no pack or none.
*/
struct dj_desc_lexicon*
d_desc_pack_words(
    struct dj_desc_pack* _pack
)
{
    return (_pack != NULL) ? _pack->words : NULL;
}

/*
d_desc_pack_trusted
  1 when the pack's digest spared it a check, else 0.
*/
int
d_desc_pack_trusted(
    const struct dj_desc_pack* _pack
)
{
    return (_pack != NULL) ? (int)_pack->trusted : 0;
}

/*
d_desc_packs
  The session's packs, in their order (by name), as many as fit; it answers how
many it holds.
*/
size_t
d_desc_packs(
    const struct dj_desc*       _session,
    const struct dj_desc_pack** _packs,
    size_t                      _capacity
)
{
    // no session: no packs
    if (_session == NULL)
    {
        return 0u;
    }

    // each pack, while there is room
    for (size_t i = 0;
         ( (_packs != NULL)  &&
           (i < _capacity)   &&
           (i < _session->pack_count) );
         ++i)
    {
        _packs[i] = _session->packs[i];
    }

    return _session->pack_count;
}


//==============================================================================
// 6.  THE SET A SESSION HOLDS
//==============================================================================

/*
d_desc_internal_grammar_digest
  The digest of what the session's grammar is made of: the core's text, the
program's texts and each pack's name and grammar, in the order they are
composed, which makes the same grammar each time; kept until the set changes. A
language's variant that shares its grammar ("en-GB", "en") has its digest. The
parsers a session keeps are kept by it, since tables are made of the grammar
alone. Never 0.
*/
uint64_t
d_desc_internal_grammar_digest(
    struct dj_desc* _session
)
{
    size_t        size = 0u;

    // the digest, made once
    if (_session->digest != 0u)
    {
        return _session->digest;
    }

    uint64_t hash = d_hash_fnv1a64_bytes(D_HASH_FNV1A64_BASIS,
                                         _session->core_text,
                                         _session->core_size);

    // each grammar text of the program
    for (size_t i = 0; i < _session->text_count; ++i)
    {
        hash = d_hash_fnv1a64_u64(hash,
                                  (uint64_t)_session->texts[i].size);
        hash = d_hash_fnv1a64_bytes(hash,
                                    _session->texts[i].text,
                                    _session->texts[i].size);
    }

    // and each pack's grammar
    for (size_t i = 0; i < _session->pack_count; ++i)
    {
        const char* text = d_desc_internal_pack_grammar(_session->packs[i],
                                                        &size);
        hash = d_hash_fnv1a64_bytes(hash,
                                    _session->packs[i]->name,
                                    strlen(_session->packs[i]->name) + 1u);
        hash = d_hash_fnv1a64_u64(hash,
                                  (uint64_t)size);
        hash = (text != NULL) ? d_hash_fnv1a64_bytes(hash,
                                                     text,
                                                     size) : hash;
    }

    _session->digest = (hash != 0u) ? hash : 1u;

    return _session->digest;
}

/*
d_desc_digest
  d_desc_internal_grammar_digest; 0 with no session.
*/
uint64_t
d_desc_digest(
    struct dj_desc* _session
)
{
    return (_session != NULL) ? d_desc_internal_grammar_digest(_session) : 0u;
}

/**
 * @brief The name of the text a finding's line is in: the core's, the
 *        program's, or a pack's grammar.
 *
 * @param[in] _session  the session.
 * @param[in] _text     the text's number: 0 the core's, then the program's,
 *                      then the packs'.
 * @return the name.
 */
static const char*
d_internal_desc_text_name(
    const struct dj_desc* _session,
    unsigned              _text
)
{
    // text 0: the core's
    if (_text == 0u)
    {
        return "the core's grammar";
    }

    // then the program's
    if (_text <= _session->text_count)
    {
        return "the program's grammar";
    }

    return ( (size_t)_text - 1u - _session->text_count < _session->pack_count )
               ? _session->packs[_text - 1u - _session->text_count]->name
               : "a grammar";
}

/**
 * @brief One finding that fails, said: an undeclared conflict with its
 *        sentence and its makers, a line's finding with its text and line.
 *
 * @param[in]  _session   the session: its texts' names.
 * @param[in]  _f         the finding.
 * @param[out] _out       where to write it.
 * @param[in]  _capacity  _out's size in bytes, not 0.
 */
static void
d_internal_desc_finding_text(
    const struct dj_desc*            _session,
    const struct dj_desc_lr_finding* _f,
    char*                            _out,
    size_t                           _capacity
)
{
    // an undeclared conflict: why
    if (_f->kind == D_DESC_LR_UNDECLARED)
    {
        snprintf(_out,
                 _capacity,
                 "\"%s\" reads two ways - %s, or %s, on "
                 "%s - and no expect line declares it",
                 (_f->example != NULL) ? _f->example : "?",
                 (_f->first != NULL) ? _f->first : "?",
                 (_f->second != NULL) ? _f->second : "?",
                 (_f->words != NULL) ? _f->words : "?");

        return;
    }

    snprintf(_out,
             _capacity,
             "%s, line %u: %s %s",
             d_internal_desc_text_name(_session,
                                       _f->text),
             _f->line,
             (_f->kind == D_DESC_LR_UNREAD)
                 ? "a construction no reading can use:"
                 : (_f->kind == D_DESC_LR_STALE)
                     ? "an expect line's word with no conflict on it:"
                     : "an expect line names nothing:",
             (_f->first != NULL) ? _f->first : "");

    return;
}

/*
d_desc_internal_findings_say
  Each finding that fails, the declared conflicts passed by (and every other
but an undeclared conflict where _undeclared asks), said "; " between two:
the first as far as it fits, each after it where it fits whole, else counted;
then how many more. The first alone where the session asks for it. It answers
how many there are, said or not.
*/
size_t
d_desc_internal_findings_say(
    const struct dj_desc*    _session,
    const struct dj_desc_lr* _lr,
    int                      _undeclared,
    char*                    _why,
    size_t                   _why_capacity
)
{
    const struct dj_desc_lr_finding* f    = NULL;
    const size_t                     n    = d_desc_lr_findings(_lr,
                                                               &f);
    char                             one[4096] = { 0 };
    size_t                           at   = 0u;
    size_t                           said = 0u;
    size_t                           more = 0u;
    size_t                           total = 0u;

    // an empty text first
    if ( (_why != NULL) &&
         (_why_capacity != 0u) )
    {
        _why[0] = '\0';
    }

    // each finding that fails, the declared conflicts passed by
    for (size_t i = 0; i < n; ++i)
    {
        // declared, or not one asked for
        if ( (f[i].kind == D_DESC_LR_DECLARED) ||
             ( (_undeclared) &&
               (f[i].kind != D_DESC_LR_UNDECLARED) ) )
        {
            continue;
        }

        ++total;

        // past the first, where the first alone is said
        if ( (said + more != 0u) &&
             (_session->check_all == 0u) )
        {
            continue;
        }

        d_internal_desc_finding_text(_session,
                                     &f[i],
                                     one,
                                     sizeof(one));

        // the first said as far as it fits, each after it where it fits
        // whole, else counted
        if ( (_why != NULL)         &&
             (_why_capacity != 0u)  &&
             ( (said == 0u) ||
               (at + strlen(one) + 40u < _why_capacity) ) )
        {
            const int k = snprintf(_why + at,
                                   _why_capacity - at,
                                   "%s%s",
                                   (said != 0u) ? "; " : "",
                                   one);

            at = (k > 0) ? at + (size_t)k : at;
            at = (at < _why_capacity) ? at : _why_capacity - 1u;
            ++said;
        }
        else
        {
            ++more;
        }
    }

    // how many more there are, where there is room
    if ( (more != 0u)    &&
         (_why != NULL)  &&
         (at + 24u < _why_capacity) )
    {
        (void)snprintf(_why + at,
                       _why_capacity - at,
                       "%s%lu more",
                       (said != 0u) ? "; and " : "",
                       (unsigned long)more);
    }

    return total;
}

/*
d_internal_desc_conflicts
  The set's LR tables are built (d_desc_lr_build) and their findings read:
each that fails is said, "; " between two (DS154 C), as many as fit and how
many more; the first alone where the session asks for it (d_desc_set_check_all).
*/
static int
d_internal_desc_conflicts(
    struct dj_desc* _session,
    char*           _why,
    size_t          _why_capacity
)
{
    struct dj_desc_lr* lr = NULL;

    int status = d_desc_lr_build(_session,
                                 D_DESC_LR_IELR,
                                 &lr);

    // a build that failed, or no conflict that fails
    if ( (status != D_DESC_OK) ||
         (d_desc_lr_failing(lr) == 0u) )
    {
        // a failed build: why
        if ( (status != D_DESC_OK) &&
             (lr != NULL) )
        {
            (void)d_desc_lr_report(lr,
                                   NULL,
                                   0u,
                                   0,
                                   _why,
                                   _why_capacity);
            status = D_DESC_REFUSED;
        }

        d_desc_lr_free(lr);

        return status;
    }

    (void)d_desc_internal_findings_say(_session,
                                       lr,
                                       0,
                                       _why,
                                       _why_capacity);
    d_desc_lr_free(lr);

    return D_DESC_REFUSED;
}

/*
d_desc_set_check_all
  Whether a check says each finding that fails or the first; any but 0 or 1
refused.
*/
int
d_desc_set_check_all(
    struct dj_desc* _session,
    unsigned        _all
)
{
    // no session, or neither
    if ( (_session == NULL) ||
         (_all > 1u) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    _session->check_all = (uint8_t)_all;

    return D_DESC_OK;
}

/*
d_desc_check_all
  The session's setting; 0 with no session.
*/
unsigned
d_desc_check_all(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? _session->check_all : 0u;
}

/**
 * @brief A sentence's words for comparing: its first letter lower case, its
 *        outer white space and its last mark gone.
 *
 * @param[in]  _in        the sentence.
 * @param[out] _out       its words.
 * @param[in]  _capacity  _out's size in bytes.
 */
static void
d_internal_desc_bare(
    const char* _in,
    char*       _out,
    size_t      _capacity
)
{
    snprintf(_out,
             _capacity,
             "%s",
             _in);
    size_t n = strlen(_out);

    // the spaces and line breaks after
    while ( (n != 0u) &&
            ( (_out[n - 1] == ' ') ||
              (_out[n - 1] == '\n') ) )
    {
        _out[--n] = '\0';
    }

    // the sentence's mark
    if ( (n != 0u) &&
         ( (_out[n - 1] == '.')  ||
           (_out[n - 1] == '?')  ||
           (_out[n - 1] == '!') ) )
    {
        _out[--n] = '\0';
    }

    // its first letter lowered
    if ( (_out[0] >= 'A') &&
         (_out[0] <= 'Z') )
    {
        _out[0] = (char)(_out[0] - 'A' + 'a');
    }

    return;
}

/**
 * @brief How many meanings a report reads at its best cost and first rank.
 *
 * @param[in] _report  the report.
 * @return 0, 1, or 2 for two or more.
 */
static unsigned
d_internal_desc_meanings(
    const struct dj_desc_report* _report
)
{
    const struct dj_desc_reading*   r = _report->readings;

    // each reading after the first
    for (unsigned i = 1; i < _report->count; ++i)
    {
        // one at a worse cost or rank ends the count
        if ( ( (unsigned)r[i].penalty + r[i].left_out !=
               (unsigned)r[0].penalty + r[0].left_out ) ||
             (r[i].rank != 0u) )
        {
            break;
        }

        // another meaning
        if (!d_desc_term_equal(r[i].meaning,
                               r[0].meaning))
        {
            return 2u;
        }
    }

    return (_report->count != 0u) ? 1u : 0u;
}

// dj_internal_desc_trial
//   struct: room a corpus line is checked in.
struct dj_internal_desc_trial
{
    struct dj_desc_report   report;                 // a reading's
    char                    text[D_CFG_DESC_LINE];  // the line
    char                    want[D_CFG_DESC_LINE];  // what it should write
                                                    // back as
    char                    said[D_CFG_DESC_LINE];  // what it did
    char                    a[D_CFG_DESC_LINE];     // said, bare
    char                    b[D_CFG_DESC_LINE];     // want, bare
    char                    meaning[2048];          // its meaning, read
    char                    again[2048];            // and read again
};

/**
 * @brief A corpus line of a pack with a logic part, "TEXT == SENTENCE": what
 *        TEXT means, its logic form, is said as SENTENCE (DS99 A), which reads
 *        back to the same form.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _logic    what the pack's sentences mean, or `NULL`.
 * @param[in,out] _t        the line, and room to check it in; the form's one
 *                          sentence, or why there is none, is put in again.
 * @param[in,out] _marks    where the line's " == " is.
 * @return 1 when it means and says that, 0 when not.
 */
static int
d_internal_desc_paraphrase(
    struct dj_desc*                _session,
    struct dj_desc_logic*          _logic,
    struct dj_internal_desc_trial* _t,
    char*                          _marks
)
{
    const char* const texts[2] = { _t->text, _marks + 4 };

    *_marks = '\0';
    d_internal_desc_bare(texts[1],
                         _t->b,
                         sizeof(_t->b));

    // the text, then the sentence itself: each read, and its form said
    for (size_t i = 0; i < 2u; ++i)
    {
        struct dj_desc_reply       reply = { 0 };
        const struct dj_desc_term* form  = NULL;

        _t->again[0] = '\0';
        (void)d_desc_read(_session,
                          texts[i],
                          strlen(texts[i]),
                          &_t->report);

        // the first reading that has a form, as a receiver takes them
        for (size_t k = 0;
             ( (form == NULL) &&
               (k < _t->report.count) );
             ++k)
        {
            (void)d_desc_logic_form(_session,
                                    _logic,
                                    _t->report.readings[k].meaning,
                                    &form,
                                    &reply);
        }

        (void)snprintf(_t->again,
                       sizeof(_t->again),
                       "%s",
                       (_t->report.count == 0u) ? _t->report.message
                                                : reply.why);

        // no form, or no reading: why; else its one sentence
        if ( (form == NULL) ||
             (d_desc_logic_say(_session,
                               _logic,
                               form,
                               NULL,
                               _t->again,
                               sizeof(_t->again)) == 0u) )
        {
            return 0;
        }

        d_internal_desc_bare(_t->again,
                             _t->a,
                             sizeof(_t->a));

        // it means another thing
        if (strcmp(_t->a,
                   _t->b) != 0)
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief A corpus line of a sentence that does not read one way: "x " one that
 *        does not read, or reads only at a penalty; "~ " one that reads two
 *        ways.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _t        the line, and room to read it in.
 * @return 1 when it is as its line says, 0 when not.
 */
static int
d_internal_desc_marked(
    struct dj_desc*                _session,
    struct dj_internal_desc_trial* _t
)
{
    struct dj_desc_report* r      = &_t->report;
    const int              status = d_desc_read(_session,
                                                _t->text + 2,
                                                strlen(_t->text + 2),
                                                r);

    // "~ ": two ways
    if (_t->text[0] == '~')
    {
        return (d_internal_desc_meanings(r) >= 2u);
    }

    return ( ( (status != D_DESC_OK) &&
               (r->count == 0u) ) ||
             (r->readings[0].penalty > 0u) );
}

/**
 * @brief One corpus line, as desc_corpus.abnf says it is read: "x " a sentence
 *        that does not read, or reads only at a penalty; "~ " one that reads
 *        two ways; one with " == " a paraphrase (d_internal_desc_paraphrase);
 *        else one that reads one way and writes back as itself, or as what
 *        follows " => ", its meaning read again the same.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _logic    what the pack's sentences mean, or `NULL`.
 * @param[in,out] _t        the line, and room to check it in; what it read is
 *                          put in again.
 * @return 1 when it reads as its line says, 0 when not.
 */
static int
d_internal_desc_sentence(
    struct dj_desc*                _session,
    struct dj_desc_logic*          _logic,
    struct dj_internal_desc_trial* _t
)
{
    struct dj_desc_report*   r = &_t->report;
    const char*              text = _t->text;

    _t->again[0] = '\0';

    // "x ", "~ ": a sentence that does not read one way
    if ( ( (text[0] == 'x') ||
           (text[0] == '~') ) &&
         (text[1] == ' ') )
    {
        return d_internal_desc_marked(_session,
                                      _t);
    }

    char* arrow = strstr(_t->text,
                         " == ");

    // "TEXT == SENTENCE": what it means
    if (arrow != NULL)
    {
        return d_internal_desc_paraphrase(_session,
                                          _logic,
                                          _t,
                                          arrow);
    }

    arrow = strstr(_t->text,
                   " => ");
    snprintf(_t->want,
             sizeof(_t->want),
             "%s",
             (arrow != NULL) ? arrow + 4
                             : _t->text);

    // "=>": the line's sentence ends there
    if (arrow != NULL)
    {
        *arrow = '\0';
    }

    (void)d_desc_read(_session,
                      text,
                      strlen(text),
                      r);

    // a sentence that reads not one way
    if (d_internal_desc_meanings(r) != 1u)
    {
        return 0;
    }

    (void)d_desc_term_write(_session,
                            r->readings[0].meaning,
                            _t->meaning,
                            sizeof(_t->meaning));
    (void)d_desc_say(_session,
                     r->readings[0].meaning,
                     NULL,
                     _t->said,
                     sizeof(_t->said));
    d_internal_desc_bare(_t->said,
                         _t->a,
                         sizeof(_t->a));
    d_internal_desc_bare(_t->want,
                         _t->b,
                         sizeof(_t->b));
    (void)d_desc_read(_session,
                      _t->said,
                      strlen(_t->said),
                      r);

    // its meaning written, to read again
    if (d_internal_desc_meanings(r) == 1u)
    {
        (void)d_desc_term_write(_session,
                                r->readings[0].meaning,
                                _t->again,
                                sizeof(_t->again));
    }

    return ( (strcmp(_t->a,
                     _t->b) == 0) &&
             (strcmp(_t->meaning,
                     _t->again) == 0) );
}

/**
 * @brief A pack's corpus, every line read as it says; a blank line or a comment
 *        is passed by.
 *
 * @param[in,out] _session       the session.
 * @param[in]     _pack          the pack.
 * @param[out]    _why           why it fails: the line, where it is, and what
 *                               it read.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return D_DESC_OK, or D_DESC_REFUSED with the line, where it is, and what it
 *         read; D_DESC_NO_MEMORY.
 */
static int
d_internal_desc_corpus(
    struct dj_desc*            _session,
    const struct dj_desc_pack* _pack,
    char*                      _why,
    size_t                     _why_capacity
)
{
    const struct dj_internal_desc_part* p =
        &_pack->parts[D_INTERNAL_DESC_PART_CORPUS];
    const char*                      text = _pack->text + p->at;
    size_t                           at   = 0;
    unsigned                         line = p->line;
    int                              status = D_DESC_OK;

    // no corpus part
    if (!p->held)
    {
        return D_DESC_OK;
    }

    struct dj_internal_desc_trial* t =
        (struct dj_internal_desc_trial*)malloc(sizeof(*t));

    // no memory to check it
    if (t == NULL)
    {
        return D_DESC_NO_MEMORY;
    }

    // each line of the corpus
    while ( (status == D_DESC_OK) &&
            (at < p->size) )
    {
        const size_t end = d_internal_desc_line_end(text,
                                                    p->size,
                                                    at);
        size_t n = end - at;

        // the spaces and carriage return after
        while ( (n != 0u) &&
                ( (text[at + n - 1] == ' ') ||
                  (text[at + n - 1] == '\r') ) )
        {
            --n;
        }

        // a line with words that is not a comment
        if ( (n != 0u)              &&
             (n < sizeof(t->text))  &&
             (text[at] != '#') )
        {
            memcpy(t->text,
                   text + at,
                   n);
            t->text[n] = '\0';

            // a sentence that does not read as its line says
            if (!d_internal_desc_sentence(_session,
                                          _pack->logic,
                                          t))
            {
                if ( (_why != NULL) &&
                     (_why_capacity != 0u) )
                {
                    snprintf(_why,
                             _why_capacity,
                             "the pack %s's corpus, "
                             "line %u: \"%.*s\" does not read as its line "
                             "says%s%s",
                             _pack->name,
                             line,
                             (int)n,
                             text + at,
                             (t->again[0] != '\0') ? "; it read "
                                                    : "",
                             t->again);
                }

                status = D_DESC_REFUSED;
            }
        }

        at = end + 1u;
        ++line;
    }

    free(t);

    return status;
}

/*
d_desc_check
  The set's conflicts and expect lines (d_internal_desc_conflicts), then, for
each pack, what its sentences mean (d_desc_logic_check) and its corpus. The
corpus read leaves the session's conversation as it was: what it has heard is
what echo and the tie rule "heard" read.
*/
int
d_desc_check(
    struct dj_desc* _session,
    char*           _why,
    size_t          _why_capacity
)
{
    // no session
    if (_session == NULL)
    {
        return D_DESC_BAD_ARGUMENT;
    }

    int status = d_internal_desc_conflicts(_session,
                                           _why,
                                           _why_capacity);

    // the corpus read leaves the session's conversation as it was: what it
    // has heard is what echo and the tie rule "heard" read
    struct dj_desc_evidence heard = _session->heard;

    // each pack's declarations and corpus
    for (size_t i = 0;
         ( (status == D_DESC_OK) &&
           (i < _session->pack_count) );
         ++i)
    {
        // what its sentences mean, where it says
        if (_session->packs[i]->logic != NULL)
        {
            status = d_desc_logic_check(_session,
                                        _session->packs[i]->logic,
                                        _why,
                                        _why_capacity);
        }

        // declarations that say something else: refused, with why
        status = (status == D_DESC_BAD_TEXT) ? D_DESC_REFUSED : status;
        status = (status == D_DESC_OK)
                     ? d_internal_desc_corpus(_session,
                                              _session->packs[i],
                                              _why,
                                              _why_capacity)
                     : status;
    }

    _session->heard = heard;

    return status;
}
