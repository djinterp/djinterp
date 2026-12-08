/*******************************************************************************
* djinterp [c][desc]                                                 desc_pack.c
*
*   Packs (desc_pack.h): a pack's text held to its specs by readers made from
* them, its header and parts read, its words, messages and corpus kept, its
* grammar given to the session to compose (d_desc_compose), and the set it
* makes with the rest checked - or trusted, when its "checked" digest names
* that set. A load that fails leaves the session as it was: the pack taken
* out, and the session composed again.
*
*
* path:      /src/djinterp/c/desc/desc_pack.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.07
*                                                            revised: 2026.12.08
*******************************************************************************/
#include "./desc_internal.h"                               // the engine
#include "../../../../inc/djinterp/c/desc/desc_pack.h"     // its API
#include "./desc_specs_data.h"                             // the specs
#include "../../../../inc/djinterp/c/desc/desc_lr.h"       // checking
// djinterp
#include "../../../../inc/djinterp/modules/parse/c/diagnostic.h"  // sinks
#include "../../../../inc/djinterp/modules/parsegen/c/abnf.h"     // readers
#include "../../../../inc/djinterp/modules/parsegen/c/grammar.h"  // grammars
#include "../../../../inc/djinterp/modules/parsegen/c/lr.h"       // names
// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // calloc, malloc, free, strtoul
#include <string.h>  // memcpy, memset, strcmp, strlen, strncmp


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

// a name's room, a language tag's, and a category list's
#define D_INTERNAL_DESC_PACK_NAME      128u
#define D_INTERNAL_DESC_PACK_TAG       36u
#define D_INTERNAL_DESC_PACK_LIST      512u

// the parts, in the order a pack's header names them
#define D_INTERNAL_DESC_PART_LEXICON   0u
#define D_INTERNAL_DESC_PART_GRAMMAR   1u
#define D_INTERNAL_DESC_PART_MESSAGES  2u
#define D_INTERNAL_DESC_PART_CORPUS    3u
#define D_INTERNAL_DESC_PARTS          4u

// the fields, a bit each, as they come
#define D_INTERNAL_DESC_FIELD_VERSION  0x01u
#define D_INTERNAL_DESC_FIELD_LANGUAGE 0x02u
#define D_INTERNAL_DESC_FIELD_IR       0x04u
#define D_INTERNAL_DESC_FIELD_RECEIVER 0x08u
#define D_INTERNAL_DESC_FIELD_EXTENDS  0x10u
#define D_INTERNAL_DESC_FIELD_DEFINES  0x20u
#define D_INTERNAL_DESC_FIELD_CHECKED  0x40u

// the version of the meaning this engine reads and writes (desc_session.h)
#define D_INTERNAL_DESC_IR             0ul

static const char* const d_internal_desc_part_names[D_INTERNAL_DESC_PARTS] =
{
    "lexicon", "grammar", "messages", "corpus"
};

// each part's format: its spec's, in d_internal_desc_specs
static const char* const d_internal_desc_part_formats[D_INTERNAL_DESC_PARTS] =
{
    "lex", "gram", "msg", "corpus"
};

// a part: where its lines are in the pack's text, and the line it begins at
struct dj_internal_desc_part
{
    size_t     at;
    size_t     size;
    unsigned   line;
    uint8_t    held;     // its lines are in the pack
    uint8_t    named;    // its file is named, not held (pack-source)
    uint8_t    reserved[2];
};

// a message: its key and its text
struct dj_internal_desc_say
{
    const char*   key;
    const char*   text;
};

struct dj_desc_pack
{
    char*                           text;      // its own copy, NUL-ended
    size_t                          size;
    char                            name[D_INTERNAL_DESC_PACK_NAME];
    char                            language[D_INTERNAL_DESC_PACK_TAG];
    char                            receiver[D_INTERNAL_DESC_PACK_NAME];
    char                            extends[D_INTERNAL_DESC_PACK_LIST];
    char                            defines[D_INTERNAL_DESC_PACK_LIST];
    unsigned long                   version;
    unsigned long                   ir;
    uint64_t                        checked;
    unsigned                        fields;    // D_INTERNAL_DESC_FIELD_*
    unsigned                        lines;
    unsigned                        holds;     // loads not yet unloaded
    uint8_t                         trusted;   // its digest spared a check
    uint8_t                         reserved[3];
    struct dj_internal_desc_part    parts[D_INTERNAL_DESC_PARTS];
    struct dj_desc_lexicon*         words;
    char*                           block;     // the messages' keys, texts
    struct dj_internal_desc_say*    says;
    size_t                          say_count;
};

// what a load says when it refuses: why, into the caller's room
static int
d_internal_desc_pack_why(
    char*         _why,
    size_t        _capacity,
    int           _status,
    const char*   _format,
    const char*   _a,
    const char*   _b
)
{
    if ( (_why != NULL) && (_capacity != 0u) )
    {
        snprintf(_why, _capacity, _format, _a, (_b != NULL) ? _b : "");
    }

    return _status;
}

static void
d_internal_desc_pack_free(
    struct dj_desc_pack* _pack
)
{
    if (_pack == NULL)
    {
        return;
    }

    d_desc_lexicon_free(_pack->words);
    free(_pack->block);
    free(_pack->says);
    free(_pack->text);
    free(_pack);

    return;
}

void
d_desc_pack_limits_default(
    struct dj_desc_pack_limits* _limits
)
{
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

    return;
}


//==============================================================================
// 2.  THE SPECS' READERS
//==============================================================================

// the formats a pack is read by, as d_internal_desc_specs lists them
#define D_INTERNAL_DESC_SPECS 5u

struct dj_desc_specs
{
    struct dj_arena                  arena;      // the readers'
    struct dj_arena                  reading;    // one reading's
    struct dj_parsegen_abnf_reader   readers[D_INTERNAL_DESC_SPECS];
    uint8_t                          made[D_INTERNAL_DESC_SPECS];  // 1 made,
                                                                   // 2 not
};

// the index of a format among the specs, or -1
static int
d_internal_desc_spec_index(
    const char* _format
)
{
    int i;

    for (i = 0; (i < (int)D_INTERNAL_DESC_SPECS) &&
                (d_internal_desc_specs[i].format != NULL); ++i)
    {
        if (strcmp(d_internal_desc_specs[i].format, _format) == 0)
        {
            return i;
        }
    }

    return -1;
}

#if (D_INTERNAL_DESC_PACK_HEAP == 1)

/*
d_internal_desc_spec_make
  A format's reader, made from its spec alone - each of desc's specs stands
on its own - in the specs' arena: 0, or -1 when the spec does not make one,
which no build of desc's tree does (scripts/ci/check_desc_abnf.py).
*/
static int
d_internal_desc_spec_make(
    struct dj_desc_specs*   _specs,
    int                     _index
)
{
    const struct dj_internal_desc_spec*   spec = &d_internal_desc_specs[_index];
    struct dj_parsegen_grammar            grammar;
    struct dj_parsegen_grammar            lowered;
    struct dj_parse_diag_sink             sink;
    char*                                 text;
    size_t                                size = 0;
    int                                   status = -1;

    text = d_desc_join_lines(spec->lines, &size);

    if ( (text == NULL) ||
         (d_parse_diag_sink_init_heap(&sink, 16u, 1u << 12) != 0) )
    {
        free(text);

        return -1;
    }

    if ( (d_parsegen_grammar_init_heap(&grammar, 0u, 0u) == 0) &&
         (d_parsegen_grammar_init_heap(&lowered, 0u, 0u) == 0) )
    {
        if ( (d_parsegen_abnf_read(&grammar, text, size, spec->format, NULL,
                                   &sink) == 0) &&
             (d_parsegen_abnf_finish(&grammar, NULL, NULL, &sink) == 0) &&
             (d_parsegen_abnf_reader_build(&grammar, &lowered, &spec->start,
                                           1u, NULL, 0u, &_specs->arena,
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

static void
d_internal_desc_specs_free(
    struct dj_desc_specs* _specs
)
{
    if (_specs == NULL)
    {
        return;
    }

    d_arena_release(&_specs->reading);
    d_arena_release(&_specs->arena);
    free(_specs);

    return;
}

// the session's reader of a format, made the first time: NULL when it cannot
// be made (no heap for it, or no memory)
static const struct dj_parsegen_abnf_reader*
d_internal_desc_spec_reader(
    struct dj_desc*   _session,
    const char*       _format
)
{
    const int index = d_internal_desc_spec_index(_format);

    if (index < 0)
    {
        return NULL;
    }

    if (_session->specs == NULL)
    {
        _session->specs = (struct dj_desc_specs*)calloc(1u,
                                                        sizeof(struct
                                                               dj_desc_specs));

        if ( (_session->specs == NULL) ||
             (d_arena_init(&_session->specs->arena, NULL) != D_MEM_OK) ||
             (d_arena_init(&_session->specs->reading, NULL) != D_MEM_OK) )
        {
            free(_session->specs);
            _session->specs = NULL;

            return NULL;
        }
    }

#if (D_INTERNAL_DESC_PACK_HEAP == 1)
    if (_session->specs->made[index] == 0u)
    {
        _session->specs->made[index] =
            (d_internal_desc_spec_make(_session->specs, index) == 0) ? 1u : 2u;
    }
#endif

    return (_session->specs->made[index] == 1u)
               ? &_session->specs->readers[index] : NULL;
}

// a byte span's line and column, from 1, its first line _line
static void
d_internal_desc_where(
    const char*   _text,
    size_t        _at,
    unsigned      _line,
    unsigned*     _out_line,
    unsigned*     _out_column
)
{
    size_t i;
    size_t start = 0;

    *_out_line = _line;

    for (i = 0; i < _at; ++i)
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

/*
d_internal_desc_spec_read
  Text held to a format's spec, whole and one way: D_DESC_OK; D_DESC_BAD_TEXT
with where it stops matching, as a line of the pack (the text's first line
being _line), and what could have come there; D_DESC_TOO_LONG when the
reading reached a cap; D_DESC_REFUSED when this build has no reader to hold
it to.
*/
static int
d_internal_desc_spec_read(
    struct dj_desc*   _session,
    const char*       _format,
    const char*       _text,
    size_t            _size,
    unsigned          _line,
    char*             _why,
    size_t            _why_capacity
)
{
    const struct dj_parsegen_abnf_reader*   reader;
    struct dj_parsegen_abnf_result          result;
    char                                    where[96];
    char                                    expected[192];
    uint32_t                                member;
    unsigned                                line;
    unsigned                                column;
    size_t                                  n = 0;

    reader = d_internal_desc_spec_reader(_session, _format);

    if (reader == NULL)
    {
        return d_internal_desc_pack_why(_why, _why_capacity, D_DESC_REFUSED,
                                        "this build cannot hold a pack's text "
                                        "to its specs (%s)%s", _format, NULL);
    }

    d_arena_reset(&_session->specs->reading);

    if (d_parsegen_abnf_parse(reader, _text, _size, 0u, NULL,
                              &_session->specs->reading, &result, NULL) != 0)
    {
        return D_DESC_NO_MEMORY;
    }

    if (result.status == (uint32_t)D_PARSEGEN_ABNF_MATCHED)
    {
        return D_DESC_OK;
    }

    if (result.status == (uint32_t)D_PARSEGEN_ABNF_LIMIT)
    {
        return d_internal_desc_pack_why(_why, _why_capacity, D_DESC_TOO_LONG,
                                        "a part read past the reader's caps "
                                        "(%s)%s", _format, NULL);
    }

    d_internal_desc_where(_text, result.at, _line, &line, &column);
    snprintf(where, sizeof(where), "line %u, column %u", line, column);
    expected[0] = '\0';

    for (member = d_parsegen_termset_next(&result.expected, 0u);
         (member != D_PARSEGEN_TERMSET_NONE) && (n + 24u < sizeof(expected));
         member = d_parsegen_termset_next(&result.expected, member + 1u))
    {
        n += (size_t)snprintf(expected + n, sizeof(expected) - n, "%s%s",
                              (n != 0u) ? " " : "; it could have taken ",
                              d_parsegen_tables_symbol_name(reader->tables,
                                                            member));
    }

    return d_internal_desc_pack_why(_why, _why_capacity, D_DESC_BAD_TEXT,
                                    (result.status ==
                                     (uint32_t)D_PARSEGEN_ABNF_AMBIGUOUS)
                                        ? "%s: the spec reads it two ways%s"
                                        : "%s: not what the spec allows%s",
                                    where, expected);
}


//==============================================================================
// 3.  READING A PACK'S TEXT
//==============================================================================

// the end of a line from _at: its newline, or the text's end
static size_t
d_internal_desc_line_end(
    const char*   _text,
    size_t        _size,
    size_t        _at
)
{
    while ( (_at < _size) && (_text[_at] != '\n') )
    {
        ++_at;
    }

    return _at;
}

// a line's words: its text up to a comment (a # at its start or after
// white space, outside quotes, in which \" is a quote) or its end, white
// space dropped at both ends, into _out; how long it is, or (size_t)-1 when
// it does not fit
static size_t
d_internal_desc_line_words(
    const char*   _text,
    size_t        _from,
    size_t        _to,
    char*         _out,
    size_t        _capacity
)
{
    size_t i;
    size_t n      = 0;
    int    quoted = 0;

    for (i = _from; i < _to; ++i)
    {
        if (quoted && (_text[i] == '\\') && (i + 1u < _to))
        {
            ++i;
        }
        else if (_text[i] == '"')
        {
            quoted = !quoted;
        }
        else if ( !quoted && (_text[i] == '#') &&
                  ( (i == _from) || (_text[i - 1] == ' ') ||
                    (_text[i - 1] == '\t') ) )
        {
            break;
        }
    }

    _to = i;

    while ( (_from < _to) && ( (_text[_from] == ' ') ||
                               (_text[_from] == '\t') ) )
    {
        ++_from;
    }

    while ( (_to > _from) && ( (_text[_to - 1] == ' ') ||
                               (_text[_to - 1] == '\t') ||
                               (_text[_to - 1] == '\r') ) )
    {
        --_to;
    }

    if ( (_to - _from) + 1u > _capacity )
    {
        return (size_t)-1;
    }

    memcpy(_out, _text + _from, _to - _from);
    _out[_to - _from] = '\0';
    n                 = _to - _from;

    return n;
}

// a part's index by its name, or -1
static int
d_internal_desc_part_index(
    const char* _name
)
{
    int i;

    for (i = 0; i < (int)D_INTERNAL_DESC_PARTS; ++i)
    {
        if (strcmp(d_internal_desc_part_names[i], _name) == 0)
        {
            return i;
        }
    }

    return -1;
}

// a digest written as 16 lower-case hex digits, into *_out: 0, or -1 for
// a value that is not one
static int
d_internal_desc_hex16(
    const char*   _value,
    uint64_t*     _out
)
{
    const char* at;

    *_out = (uint64_t)0u;

    for (at = _value; ( (*at >= '0') && (*at <= '9') ) ||
                      ( (*at >= 'a') && (*at <= 'f') ); ++at)
    {
        *_out = (*_out << 4) |
                (uint64_t)( (*at <= '9') ? (*at - '0') : (*at - 'a' + 10) );
    }

    return ( (*at == '\0') && (at - _value == 16) ) ? 0 : -1;
}

/*
d_internal_desc_field
  One header line, "KEY VALUE...", into the pack: 0, or D_DESC_BAD_TEXT with
why for a key that is no field's or comes twice, or a value it cannot be.
_words is the line's, comment gone.
*/
static int
d_internal_desc_field(
    struct dj_desc_pack*   _pack,
    char*                  _words,
    unsigned               _line,
    char*                  _why,
    size_t                 _why_capacity
)
{
    static const char* const keys[] =
    {
        "version", "language", "ir", "receiver", "extends", "defines",
        "checked", NULL
    };
    char*      value = _words;
    char*      end;
    char*      out;
    char       where[32];
    unsigned   bit;
    size_t     room;
    size_t     k;

    while ( (*value != '\0') && (*value != ' ') && (*value != '\t') )
    {
        ++value;
    }

    if (*value != '\0')
    {
        *value++ = '\0';
    }

    while ( (*value == ' ') || (*value == '\t') )
    {
        ++value;
    }

    snprintf(where, sizeof(where), "line %u", _line);

    for (k = 0; (keys[k] != NULL) && (strcmp(keys[k], _words) != 0); ++k)
    {
    }

    bit = (keys[k] != NULL) ? (1u << k) : 0u;

    if ( (bit == 0u) || (_pack->fields & bit) || (*value == '\0') )
    {
        return d_internal_desc_pack_why(_why, _why_capacity, D_DESC_BAD_TEXT,
                                        "%s: a field the header has not, or "
                                        "has twice, or with no value: '%s'",
                                        where, _words);
    }

    _pack->fields |= bit;

    switch (bit)
    {
        case D_INTERNAL_DESC_FIELD_VERSION:
            _pack->version = strtoul(value, &end, 10);
            return ( (*end == '\0') && (_pack->version >= 1ul) ) ? 0
                   : d_internal_desc_pack_why(_why, _why_capacity,
                                              D_DESC_BAD_TEXT, "%s: a version "
                                              "is a whole number, at least 1"
                                              "%s", where, NULL);
        case D_INTERNAL_DESC_FIELD_IR:
            _pack->ir = strtoul(value, &end, 10);
            return (*end == '\0') ? 0
                   : d_internal_desc_pack_why(_why, _why_capacity,
                                              D_DESC_BAD_TEXT, "%s: ir is a "
                                              "whole number%s", where, NULL);
        case D_INTERNAL_DESC_FIELD_CHECKED:
            return (d_internal_desc_hex16(value, &_pack->checked) == 0) ? 0
                   : d_internal_desc_pack_why(_why, _why_capacity,
                                              D_DESC_BAD_TEXT, "%s: checked "
                                              "is 16 hex digits%s", where,
                                              NULL);
        default:
            break;
    }

    out  = (bit == D_INTERNAL_DESC_FIELD_LANGUAGE) ? _pack->language
           : (bit == D_INTERNAL_DESC_FIELD_RECEIVER) ? _pack->receiver
           : (bit == D_INTERNAL_DESC_FIELD_EXTENDS) ? _pack->extends
                                                     : _pack->defines;
    room = (bit == D_INTERNAL_DESC_FIELD_LANGUAGE) ? sizeof(_pack->language)
           : (bit == D_INTERNAL_DESC_FIELD_RECEIVER) ? sizeof(_pack->receiver)
                                                      : sizeof(_pack->extends);
    k    = strlen(value);

    if (k >= room)
    {
        return d_internal_desc_pack_why(_why, _why_capacity, D_DESC_BAD_TEXT,
                                        "%s: a value longer than the header "
                                        "keeps: '%s'", where, _words);
    }

    memcpy(out, value, k + 1u);

    return 0;
}

/*
d_internal_desc_part_line
  A part's line - "== what" (held) or "what NAME.kind" (named) - into the
pack, the part beginning on the next line: 1 when the line is one, 0 when it
is not, or D_DESC_BAD_TEXT (negated) for a part twice or of no name.
*/
static int
d_internal_desc_part_line(
    struct dj_desc_pack*   _pack,
    char*                  _words,
    size_t                 _next,
    unsigned               _line,
    struct dj_internal_desc_part** _open
)
{
    char*   what = _words;
    char    c;
    int     held = 0;
    int     index;
    size_t  n;

    if ( (_words[0] == '=') && (_words[1] == '=') )
    {
        held = 1;
        what = _words + 2;

        while ( (*what == ' ') || (*what == '\t') )
        {
            ++what;
        }
    }

    for (n = 0; (what[n] != '\0') && (what[n] != ' ') && (what[n] != '\t');
         ++n)
    {
    }

    if ( !held && (what[n] == '\0') )
    {
        return 0;   // a field's key, not a part's
    }

    c       = what[n];
    what[n] = '\0';
    index   = d_internal_desc_part_index(what);

    if (index < 0)
    {
        what[n] = c;   // a field's line, as it was

        return held ? -D_DESC_BAD_TEXT : 0;
    }

    if (_pack->parts[index].held || _pack->parts[index].named)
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

/*
d_internal_desc_pack_read
  A pack's header and the spans of its parts, from its text: D_DESC_OK, or
D_DESC_BAD_TEXT with why. The specs' readers have held an untrusted text to
desc_pack.abnf before this reads it; a trusted one is read as strictly as
this reads.
*/
static int
d_internal_desc_pack_read(
    struct dj_desc_pack*   _pack,
    char*                  _why,
    size_t                 _why_capacity
)
{
    struct dj_internal_desc_part*   open = NULL;
    char                            words[D_CFG_DESC_LINE];
    char                            where[32];
    const char*                     text = _pack->text;
    size_t                          at   = 0;
    size_t                          end;
    unsigned                        line = 0;
    int                             named;
    int                             status;

    while (at < _pack->size)
    {
        end = d_internal_desc_line_end(text, _pack->size, at);
        ++line;
        snprintf(where, sizeof(where), "line %u", line);

        if ( (open != NULL) && !( (text[at] == '=') && (at + 1u < end) &&
                                  (text[at + 1] == '=') ) )
        {
            open->size = end + ((end < _pack->size) ? 1u : 0u) - open->at;
        }
        else if (d_internal_desc_line_words(text, at, end, words,
                                            sizeof(words)) == (size_t)-1)
        {
            return d_internal_desc_pack_why(_why, _why_capacity,
                                            D_DESC_BAD_TEXT, "%s: a line "
                                            "longer than a line may be%s",
                                            where, NULL);
        }
        else if (words[0] == '\0')
        {
        }
        else if (_pack->name[0] == '\0')
        {
            if ( (strncmp(words, "pack", 4) != 0) ||
                 ( (words[4] != ' ') && (words[4] != '\t') ) )
            {
                return d_internal_desc_pack_why(_why, _why_capacity,
                                                D_DESC_BAD_TEXT, "%s: a pack "
                                                "begins with its name: pack "
                                                "NAME%s", where, NULL);
            }

            snprintf(_pack->name, sizeof(_pack->name), "%s",
                     words + 5 + strspn(words + 5, " \t"));
        }
        else if ( (named = d_internal_desc_part_line(_pack, words,
                                                     end + 1u, line,
                                                     &open)) != 0 )
        {
            if (named < 0)
            {
                return d_internal_desc_pack_why(_why, _why_capacity,
                                                -named, "%s: a part of no "
                                                "name, or one twice%s",
                                                where, NULL);
            }
        }
        else if ( (_pack->parts[0].at | _pack->parts[1].at |
                   _pack->parts[2].at | _pack->parts[3].at) != 0u )
        {
            return d_internal_desc_pack_why(_why, _why_capacity,
                                            D_DESC_BAD_TEXT, "%s: a field "
                                            "after the parts began%s", where,
                                            NULL);
        }
        else if ( (status = d_internal_desc_field(_pack, words, line, _why,
                                                  _why_capacity)) != 0 )
        {
            return status;
        }

        at = end + 1u;
    }

    _pack->lines = line;

    return D_DESC_OK;
}

/*
d_internal_desc_says
  The messages part's lines, "key = text", kept: each key once, at most
_most of them. A text in quotes is kept without them, \" and \\ read as the
quote and the backslash; a text may be empty. D_DESC_OK, D_DESC_BAD_TEXT
with why, D_DESC_TOO_LONG, or D_DESC_NO_MEMORY.
*/
static int
d_internal_desc_says(
    struct dj_desc_pack*   _pack,
    size_t                 _most,
    char*                  _why,
    size_t                 _why_capacity
)
{
    const struct dj_internal_desc_part* p =
        &_pack->parts[D_INTERNAL_DESC_PART_MESSAGES];
    const char*   text = _pack->text + p->at;
    char*         out;
    char          words[D_CFG_DESC_LINE];
    char*         eq;
    size_t        at = 0;
    size_t        end;
    size_t        n;
    size_t        k;

    _pack->block = (char*)malloc(p->size + 1u);
    _pack->says  = (struct dj_internal_desc_say*)calloc(_most + 1u,
                                                        sizeof(*_pack->says));

    if ( (_pack->block == NULL) || (_pack->says == NULL) )
    {
        return D_DESC_NO_MEMORY;
    }

    out = _pack->block;

    while (at < p->size)
    {
        end = d_internal_desc_line_end(text, p->size, at);
        n   = d_internal_desc_line_words(text, at, end, words, sizeof(words));
        at  = end + 1u;

        if ( (n == 0u) || (n == (size_t)-1) )
        {
            continue;
        }

        eq = strchr(words, '=');

        if ( (eq == NULL) || (_pack->say_count >= _most) )
        {
            return d_internal_desc_pack_why(_why, _why_capacity,
                                            (eq == NULL) ? D_DESC_BAD_TEXT
                                                         : D_DESC_TOO_LONG,
                                            "messages: not key = text, or "
                                            "more than the limit: '%s'%s",
                                            words, NULL);
        }

        for (k = (size_t)(eq - words); (k > 0u) && (words[k - 1] == ' ');
             --k)
        {
        }

        _pack->says[_pack->say_count].key = out;
        memcpy(out, words, k);
        out[k] = '\0';
        out   += k + 1u;

        for (++eq; (*eq == ' ') || (*eq == '\t'); ++eq)
        {
        }

        n                                  = strlen(eq);
        _pack->says[_pack->say_count].text = out;

        if ( (n >= 2u) && (eq[0] == '"') && (eq[n - 1] == '"') )
        {
            for (k = 1; k + 1u < n; ++k)
            {
                *out++ = ( (eq[k] == '\\') && (k + 2u < n) ) ? eq[++k]
                                                               : eq[k];
            }

            *out++ = '\0';
        }
        else
        {
            memcpy(out, eq, n + 1u);
            out += n + 1u;
        }

        for (k = 0; k < _pack->say_count; ++k)
        {
            if (strcmp(_pack->says[k].key,
                       _pack->says[_pack->say_count].key) == 0)
            {
                return d_internal_desc_pack_why(_why, _why_capacity,
                                                D_DESC_BAD_TEXT, "messages: "
                                                "the key '%s' twice%s",
                                                _pack->says[k].key, NULL);
            }
        }

        ++_pack->say_count;
    }

    return D_DESC_OK;
}

// a part's logical lines that say something: not blank, not a comment, and
// for a grammar not a line that carries on the one before it
static size_t
d_internal_desc_part_count(
    const struct dj_desc_pack*   _pack,
    unsigned                     _part,
    int                          _grammar
)
{
    const struct dj_internal_desc_part*   p    = &_pack->parts[_part];
    const char*                           text = _pack->text + p->at;
    size_t                                at   = 0;
    size_t                                first;
    size_t                                end;
    size_t                                count = 0;

    while (at < p->size)
    {
        end = d_internal_desc_line_end(text, p->size, at);

        for (first = at; (first < end) && ( (text[first] == ' ') ||
                                            (text[first] == '\t') ); ++first)
        {
        }

        if ( (first < end) && (text[first] != '#') && (text[first] != '\r') &&
             ( !_grammar || (first == at) ) )
        {
            ++count;
        }

        at = end + 1u;
    }

    return count;
}

/*
d_internal_desc_pack_words
  The pack's lexicon, from its lexicon part, or none: every entry of its
domain, the pack's name - an "@domain" line naming another is refused - and
at most _most of them. D_DESC_OK, D_DESC_BAD_TEXT or D_DESC_REFUSED with why,
D_DESC_TOO_LONG, or D_DESC_NO_MEMORY.
*/
static int
d_internal_desc_pack_words(
    struct dj_desc*        _session,
    struct dj_desc_pack*   _pack,
    size_t                 _most,
    char*                  _why,
    size_t                 _why_capacity
)
{
    const struct dj_internal_desc_part* p =
        &_pack->parts[D_INTERNAL_DESC_PART_LEXICON];
    const char*   text = _pack->text + p->at;
    char          words[D_CFG_DESC_LINE];
    char*         joined;
    size_t        head;
    size_t        at   = 0;
    size_t        end;
    int           line;

    _pack->words = d_desc_lexicon_new(_session->language, _pack->name);

    if (_pack->words == NULL)
    {
        return D_DESC_NO_MEMORY;
    }

    while (p->held && (at < p->size))
    {
        end = d_internal_desc_line_end(text, p->size, at);

        if ( (d_internal_desc_line_words(text, at, end, words,
                                         sizeof(words)) != (size_t)-1) &&
             (strncmp(words, "@domain", 7) == 0) &&
             (strcmp(words + 7 + strspn(words + 7, " \t"), _pack->name) != 0) )
        {
            return d_internal_desc_pack_why(_why, _why_capacity,
                                            D_DESC_REFUSED, "its lexicon "
                                            "names a domain other than the "
                                            "pack's: '%s'%s", words, NULL);
        }

        at = end + 1u;
    }

    if (!p->held)
    {
        return D_DESC_OK;
    }

    // its domain first, so that every entry is the pack's
    head   = strlen(_pack->name) + 9u;
    joined = (char*)malloc(head + p->size + 1u);

    if (joined == NULL)
    {
        return D_DESC_NO_MEMORY;
    }

    snprintf(joined, head + 1u, "@domain %s\n", _pack->name);
    memcpy(joined + head, text, p->size);
    joined[head + p->size] = '\0';
    line = d_desc_lexicon_load(_pack->words, joined, head + p->size, _why,
                               _why_capacity);
    free(joined);

    if (line != 0)
    {
        return D_DESC_BAD_TEXT;
    }

    return (d_desc_lexicon_count(_pack->words) <= _most)
               ? D_DESC_OK
               : d_internal_desc_pack_why(_why, _why_capacity,
                                          D_DESC_TOO_LONG, "its lexicon has "
                                          "more entries than the limit%s%s",
                                          "", NULL);
}

// a pack's parts kept: its words and messages, its grammar's and corpus's
// lines counted against their limits
static int
d_internal_desc_pack_parts(
    struct dj_desc*                     _session,
    struct dj_desc_pack*                _pack,
    const struct dj_desc_pack_limits*   _limits,
    char*                               _why,
    size_t                              _why_capacity
)
{
    int status = d_internal_desc_pack_words(_session, _pack, _limits->entries,
                                            _why, _why_capacity);

    if ( (status == D_DESC_OK) &&
         _pack->parts[D_INTERNAL_DESC_PART_MESSAGES].held )
    {
        status = d_internal_desc_says(_pack, _limits->messages, _why,
                                      _why_capacity);
    }

    if ( (status == D_DESC_OK) &&
         ( (d_internal_desc_part_count(_pack, D_INTERNAL_DESC_PART_GRAMMAR,
                                       1) > _limits->constructions) ||
           (d_internal_desc_part_count(_pack, D_INTERNAL_DESC_PART_CORPUS,
                                       0) > _limits->sentences) ) )
    {
        status = d_internal_desc_pack_why(_why, _why_capacity,
                                          D_DESC_TOO_LONG, "more "
                                          "constructions or corpus sentences "
                                          "than the limits%s%s", "", NULL);
    }

    return status;
}

/*
d_internal_desc_pack_text
  A pack's text read: held to its specs, whole and each part (unless the
program's own), its header and parts found, its fields there that must be,
its limits kept, its words and messages read. D_DESC_OK, or a status with
why.
*/
static int
d_internal_desc_pack_text(
    struct dj_desc*                     _session,
    struct dj_desc_pack*                _pack,
    unsigned                            _flags,
    const struct dj_desc_pack_limits*   _limits,
    char*                               _why,
    size_t                              _why_capacity
)
{
    const unsigned need = D_INTERNAL_DESC_FIELD_VERSION |
                          D_INTERNAL_DESC_FIELD_LANGUAGE |
                          D_INTERNAL_DESC_FIELD_IR;
    const struct dj_internal_desc_part*   p;
    unsigned                              i;
    int                                   status = D_DESC_OK;

    if (!(_flags & D_DESC_PACK_TRUSTED))
    {
        status = d_internal_desc_spec_read(_session, "pack", _pack->text,
                                           _pack->size, 1u, _why,
                                           _why_capacity);
    }

    if (status == D_DESC_OK)
    {
        status = d_internal_desc_pack_read(_pack, _why, _why_capacity);
    }

    if ( (status == D_DESC_OK) &&
         ( (_pack->name[0] == '\0') || ((_pack->fields & need) != need) ) )
    {
        status = d_internal_desc_pack_why(_why, _why_capacity,
                                          D_DESC_BAD_TEXT, "its header must "
                                          "say its name, version, language "
                                          "and ir%s%s", "", NULL);
    }

    if ( (status == D_DESC_OK) && (_pack->lines > _limits->lines) )
    {
        status = d_internal_desc_pack_why(_why, _why_capacity,
                                          D_DESC_TOO_LONG, "more lines than "
                                          "the limit%s%s", "", NULL);
    }

    for (i = 0; (status == D_DESC_OK) && (i < D_INTERNAL_DESC_PARTS); ++i)
    {
        p = &_pack->parts[i];

        if (p->named)
        {
            status = d_internal_desc_pack_why(_why, _why_capacity,
                                              D_DESC_REFUSED, "its %s is "
                                              "named, not held: a pack is "
                                              "loaded with its parts in it "
                                              "(scripts/gen_desc.py)%s",
                                              d_internal_desc_part_names[i],
                                              NULL);
        }
        else if ( p->held && !(_flags & D_DESC_PACK_TRUSTED) )
        {
            status = d_internal_desc_spec_read(_session,
                                               d_internal_desc_part_formats[i],
                                               _pack->text + p->at, p->size,
                                               p->line, _why, _why_capacity);
        }
    }

    return (status != D_DESC_OK)
               ? status : d_internal_desc_pack_parts(_session, _pack, _limits,
                                                     _why, _why_capacity);
}


//==============================================================================
// 4.  A PACK IN A SESSION
//==============================================================================

// the set's conflicts and expect lines checked (section 6)
static int d_internal_desc_conflicts(struct dj_desc*   _session,
                                     char*             _why,
                                     size_t            _why_capacity);

// the next name of a list of names, one space or more apart, into _out;
// where the list goes on, or NULL at its end
static const char*
d_internal_desc_next_name(
    const char*   _list,
    char*         _out,
    size_t        _capacity
)
{
    size_t n;

    _list += strspn(_list, " \t");

    if (*_list == '\0')
    {
        return NULL;
    }

    n = strcspn(_list, " \t");
    snprintf(_out, _capacity, "%.*s", (int)((n < _capacity) ? n
                                                            : _capacity - 1u),
             _list);

    return _list + n;
}

int
d_desc_pack_scope(
    struct dj_desc*               _session,
    const struct dj_desc_pack*    _pack,
    size_t                        _base,
    struct dj_desc_scope*         _scope,
    char*                         _why,
    size_t                        _why_capacity
)
{
    const struct dj_desc_grammar*   g = &_session->grammar;
    const char*                     list;
    char                            name[64];
    uint32_t                        symbol;
    size_t                          i;

    memset(_scope, 0, sizeof(*_scope));
    _scope->prefix = _pack->name;
    _scope->base   = _base;

    for (list = d_internal_desc_next_name(_pack->extends, name, sizeof(name));
         list != NULL;
         list = d_internal_desc_next_name(list, name, sizeof(name)))
    {
        symbol = d_desc_symbol(_session, name, strlen(name));

        for (i = 0; (i < _base) && (g->categories[i] != symbol); ++i)
        {
        }

        if ( (i == _base) || !(g->open & ((uint64_t)1u << (unsigned)i)) )
        {
            return d_internal_desc_pack_why(_why, _why_capacity, 1,
                                            "the pack %s extends %s, which "
                                            "the core does not open",
                                            _pack->name, name);
        }

        _scope->extends |= (uint64_t)1u << (unsigned)i;
    }

    for (list = d_internal_desc_next_name(_pack->defines, name, sizeof(name));
         list != NULL;
         list = d_internal_desc_next_name(list, name, sizeof(name)))
    {
        symbol = d_desc_symbol(_session, name, strlen(name));

        for (i = 0; (i < g->category_count) && (g->categories[i] != symbol);
             ++i)
        {
        }

        if ( (i != g->category_count) ||
             (_scope->define_count >= D_DESC_CATEGORIES_MOST) )
        {
            return d_internal_desc_pack_why(_why, _why_capacity, 1,
                                            "the pack %s defines %s, which "
                                            "the core, the program or "
                                            "another pack has", _pack->name,
                                            name);
        }

        _scope->defines[_scope->define_count++] = symbol;
    }

    return 0;
}

struct dj_desc_lexicon*
d_desc_pack_lexicon(
    const struct dj_desc_pack* _pack
)
{
    return _pack->words;
}

const char*
d_desc_pack_grammar(
    const struct dj_desc_pack*   _pack,
    size_t*                      _size
)
{
    const struct dj_internal_desc_part* p =
        &_pack->parts[D_INTERNAL_DESC_PART_GRAMMAR];

    *_size = p->size;

    return p->held ? _pack->text + p->at : NULL;
}

// a session's pack taken out of its list, the rest kept in order
static void
d_internal_desc_pack_out(
    struct dj_desc*        _session,
    struct dj_desc_pack*   _pack
)
{
    size_t i;
    size_t k = 0;

    for (i = 0; i < _session->pack_count; ++i)
    {
        if (_session->packs[i] != _pack)
        {
            _session->packs[k++] = _session->packs[i];
        }
    }

    _session->pack_count = k;

    return;
}

// whether a pack's word reads every form as the core's entry for it does
static int
d_internal_desc_same_forms(
    const struct dj_desc_lexicon*   _mine,
    const struct dj_desc_entry*     _word,
    const struct dj_desc_lexicon*   _core,
    const struct dj_desc_entry*     _core_word
)
{
    char     a[128];
    char     b[128];
    size_t   m;
    size_t   n;
    unsigned form;

    for (form = 0; form < D_DESC_FORMS; ++form)
    {
        m = d_desc_lexicon_form(_mine, _word, form, a, sizeof(a));
        n = d_desc_lexicon_form(_core, _core_word, form, b, sizeof(b));

        if ( (m != n) || ( (m != 0u) && (strcmp(a, b) != 0) ) )
        {
            return 0;
        }
    }

    return 1;
}

/*
d_internal_desc_pack_agrees
  Whether each of a pack's words the core has - its lemma and category - is
read as the core reads it: the same features, class, flags and forms. A
pack gives such a word its own sense (L21 A), and nothing more: a word read
another way would read the core's sentences another way, for receivers that
never asked for the pack. D_DESC_OK, or D_DESC_REFUSED with the first word
that is not.
*/
static int
d_internal_desc_pack_agrees(
    const struct dj_desc*        _session,
    const struct dj_desc_pack*   _pack,
    char*                        _why,
    size_t                       _why_capacity
)
{
    const struct dj_desc_entry*   mine;
    const struct dj_desc_entry*   core;
    size_t                        count = d_desc_lexicon_count(_pack->words);
    size_t                        i;

    for (i = 0; (_pack->words != NULL) && (i < count); ++i)
    {
        mine = d_desc_lexicon_entry(_pack->words, i);
        core = (mine != NULL)
                   ? d_desc_lexicon_find(_session->core, mine->lemma,
                                         mine->category)
                   : NULL;

        if ( (core != NULL) &&
             ( (mine->features != core->features) ||
               (mine->inflection != core->inflection) ||
               (mine->flags != core->flags) ||
               !d_internal_desc_same_forms(_pack->words, mine,
                                           _session->core, core) ) )
        {
            return d_internal_desc_pack_why(_why, _why_capacity,
                                            D_DESC_REFUSED, "its word '%s' "
                                            "is the core's, read another "
                                            "way: a pack may give a word of "
                                            "the core's its own sense, and "
                                            "no other form or feature%s",
                                            mine->lemma, NULL);
        }
    }

    return D_DESC_OK;
}

/*
d_internal_desc_pack_fits
  Whether a session may hold a pack at all: one of its language (its tag, or
the tag's primary subtag, as "en" serves "en-GB"), of the meaning's version
it reads, whose words the core has read as the core reads them, of a name
it holds no pack by, with room for one more. D_DESC_OK, or D_DESC_REFUSED
with why.
*/
static int
d_internal_desc_pack_fits(
    const struct dj_desc*        _session,
    const struct dj_desc_pack*   _pack,
    char*                        _why,
    size_t                       _why_capacity
)
{
    const char*   tag = _session->language->tag;
    const size_t  n   = strlen(_pack->language);
    size_t        i;

    if ( (strcmp(tag, _pack->language) != 0) &&
         ( (strncmp(tag, _pack->language, n) != 0) || (tag[n] != '-') ) )
    {
        return d_internal_desc_pack_why(_why, _why_capacity, D_DESC_REFUSED,
                                        "a pack for %s, in a session of %s",
                                        _pack->language, tag);
    }

    if (_pack->ir != D_INTERNAL_DESC_IR)
    {
        return d_internal_desc_pack_why(_why, _why_capacity, D_DESC_REFUSED,
                                        "a pack of the meaning's version "
                                        "%s; this engine reads 0%s",
                                        (_pack->ir == 1ul) ? "1" : "past 0",
                                        NULL);
    }

    if (d_internal_desc_pack_agrees(_session, _pack, _why, _why_capacity) !=
        D_DESC_OK)
    {
        return D_DESC_REFUSED;
    }

    for (i = 0; i < _session->pack_count; ++i)
    {
        if (strcmp(_session->packs[i]->name, _pack->name) == 0)
        {
            return d_internal_desc_pack_why(_why, _why_capacity,
                                            D_DESC_REFUSED, "the session "
                                            "holds another pack %s already%s",
                                            _pack->name, NULL);
        }
    }

    return ( (_session->pack_count < (size_t)D_CFG_DESC_PACKS) &&
             (_session->layer_count < (size_t)D_CFG_DESC_LEXICONS) )
               ? D_DESC_OK
               : d_internal_desc_pack_why(_why, _why_capacity,
                                          D_DESC_REFUSED, "the session holds "
                                          "as many packs and lexicons as it "
                                          "may (D_CFG_DESC_PACKS, "
                                          "D_CFG_DESC_LEXICONS)%s%s", "",
                                          NULL);
}

/*
d_internal_desc_pack_join
  A pack put among the session's, by name, and the session composed again:
then trusted, when its digest names the set the session now holds, or the
set's conflicts and expect lines checked. Its corpus is read when it is built
(desc_pack), and by d_desc_check, not here: a session's language may write a
sentence otherwise than the pack's own does - its number words, a variant's
spelling - and that says nothing against the pack. D_DESC_OK; or, the pack
taken out and the session composed as it was, D_DESC_REFUSED with why, or
D_DESC_NO_MEMORY.
*/
static int
d_internal_desc_pack_join(
    struct dj_desc*        _session,
    struct dj_desc_pack*   _pack,
    char*                  _why,
    size_t                 _why_capacity
)
{
    char     why[D_DESC_REPORT_TEXT];
    size_t   i;
    int      line;
    int      status = D_DESC_OK;

    for (i = _session->pack_count;
         (i > 0u) && (strcmp(_session->packs[i - 1u]->name, _pack->name) > 0);
         --i)
    {
        _session->packs[i] = _session->packs[i - 1u];
    }

    _session->packs[i] = _pack;
    ++_session->pack_count;
    why[0]             = '\0';
    line               = d_desc_compose(_session, why, sizeof(why));

    if (line != 0)
    {
        status = (line < 0) ? D_DESC_NO_MEMORY
                 : d_internal_desc_pack_why(_why, _why_capacity,
                                            D_DESC_REFUSED, "its grammar: %s"
                                            "%s", why, NULL);
    }
    else if ( (_pack->fields & D_INTERNAL_DESC_FIELD_CHECKED) &&
              (_pack->checked == d_desc_digest(_session)) )
    {
        _pack->trusted = 1u;
    }
    else
    {
        status = d_internal_desc_conflicts(_session, _why, _why_capacity);
    }

    if (status != D_DESC_OK)
    {
        d_internal_desc_pack_out(_session, _pack);
        (void)d_desc_compose(_session, NULL, 0u);
    }

    return status;
}

int
d_desc_pack_load(
    struct dj_desc*                     _session,
    const char*                         _text,
    size_t                              _size,
    unsigned                            _flags,
    const struct dj_desc_pack_limits*   _limits,
    struct dj_desc_pack**               _pack,
    char*                               _why,
    size_t                              _why_capacity
)
{
    struct dj_desc_pack_limits   limits;
    struct dj_desc_pack*         pack;
    size_t                       i;
    int                          status;

    if (_pack != NULL)
    {
        *_pack = NULL;
    }

    if ( (_why != NULL) && (_why_capacity != 0u) )
    {
        _why[0] = '\0';
    }

    if ( (_session == NULL) || (_text == NULL) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    if (_limits != NULL)
    {
        limits = *_limits;
    }
    else
    {
        d_desc_pack_limits_default(&limits);
    }

    if (_size > limits.bytes)
    {
        return d_internal_desc_pack_why(_why, _why_capacity, D_DESC_TOO_LONG,
                                        "a pack longer than the limit%s%s",
                                        "", NULL);
    }

    pack = (struct dj_desc_pack*)calloc(1u, sizeof(*pack));

    if ( (pack == NULL) ||
         ( (pack->text = (char*)malloc(_size + 1u)) == NULL ) )
    {
        free(pack);

        return D_DESC_NO_MEMORY;
    }

    memcpy(pack->text, _text, _size);
    pack->text[_size] = '\0';
    pack->size        = _size;
    pack->holds       = 1u;
    status            = d_internal_desc_pack_text(_session, pack, _flags,
                                                  &limits, _why,
                                                  _why_capacity);

    // the same pack again, as a module made twice loads it: held once more
    for (i = 0; (status == D_DESC_OK) && (i < _session->pack_count); ++i)
    {
        if ( (strcmp(_session->packs[i]->name, pack->name) == 0) &&
             (_session->packs[i]->size == pack->size) &&
             (memcmp(_session->packs[i]->text, pack->text, pack->size) == 0) )
        {
            d_internal_desc_pack_free(pack);
            ++_session->packs[i]->holds;

            if (_pack != NULL)
            {
                *_pack = _session->packs[i];
            }

            return D_DESC_OK;
        }
    }

    if (status == D_DESC_OK)
    {
        status = d_internal_desc_pack_fits(_session, pack, _why,
                                           _why_capacity);
    }

    if (status == D_DESC_OK)
    {
        status = d_internal_desc_pack_join(_session, pack, _why,
                                           _why_capacity);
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

int
d_desc_pack_unload(
    struct dj_desc*        _session,
    struct dj_desc_pack*   _pack
)
{
    size_t i;

    for (i = 0; (_session != NULL) && (i < _session->pack_count); ++i)
    {
        if (_session->packs[i] == _pack)
        {
            if (--_pack->holds == 0u)
            {
                d_internal_desc_pack_out(_session, _pack);
                (void)d_desc_compose(_session, NULL, 0u);
                d_internal_desc_pack_free(_pack);
            }

            return D_DESC_OK;
        }
    }

    return D_DESC_BAD_ARGUMENT;
}

void
d_desc_packs_free(
    struct dj_desc* _session
)
{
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

const char*
d_desc_pack_name(
    const struct dj_desc_pack* _pack
)
{
    return (_pack != NULL) ? _pack->name : NULL;
}

unsigned long
d_desc_pack_version(
    const struct dj_desc_pack* _pack
)
{
    return (_pack != NULL) ? _pack->version : 0ul;
}

const char*
d_desc_pack_receiver(
    const struct dj_desc_pack* _pack
)
{
    return ( (_pack != NULL) && (_pack->receiver[0] != '\0') )
               ? _pack->receiver : NULL;
}

const char*
d_desc_pack_say(
    const struct dj_desc_pack*   _pack,
    const char*                  _key
)
{
    size_t i;

    for (i = 0; (_pack != NULL) && (_key != NULL) && (i < _pack->say_count);
         ++i)
    {
        if (strcmp(_pack->says[i].key, _key) == 0)
        {
            return _pack->says[i].text;
        }
    }

    return NULL;
}

struct dj_desc_lexicon*
d_desc_pack_words(
    struct dj_desc_pack* _pack
)
{
    return (_pack != NULL) ? _pack->words : NULL;
}

int
d_desc_pack_trusted(
    const struct dj_desc_pack* _pack
)
{
    return (_pack != NULL) ? (int)_pack->trusted : 0;
}

size_t
d_desc_packs(
    const struct dj_desc*          _session,
    const struct dj_desc_pack**    _packs,
    size_t                         _capacity
)
{
    size_t i;

    if (_session == NULL)
    {
        return 0u;
    }

    for (i = 0; (_packs != NULL) && (i < _capacity) &&
                (i < _session->pack_count); ++i)
    {
        _packs[i] = _session->packs[i];
    }

    return _session->pack_count;
}


//==============================================================================
// 6.  THE SET A SESSION HOLDS
//==============================================================================

// a number mixed into a digest, its eight bytes in order
static uint64_t
d_internal_desc_mix(
    uint64_t   _hash,
    uint64_t   _value
)
{
    char     bytes[8];
    unsigned i;

    for (i = 0; i < 8u; ++i)
    {
        bytes[i] = (char)(unsigned char)(_value >> (8u * i));
    }

    return d_desc_fnv(bytes, 8u, _hash);
}

/*
d_desc_grammar_digest
  The digest of what the session's grammar is made of: the core's text, the
program's texts and each pack's name and grammar, in the order they are
composed, which makes the same grammar each time; kept until the set
changes. A language's variant that shares its grammar ("en-GB", "en") has
its digest. The parsers a session keeps are kept by it, since tables are
made of the grammar alone. Never 0.
*/
uint64_t
d_desc_grammar_digest(
    struct dj_desc* _session
)
{
    uint64_t      hash;
    const char*   text;
    size_t        size;
    size_t        i;

    if (_session->digest != 0u)
    {
        return _session->digest;
    }

    hash = d_desc_fnv(_session->core_text, _session->core_size,
                      D_DESC_FNV_OFFSET);

    for (i = 0; i < _session->text_count; ++i)
    {
        hash = d_internal_desc_mix(hash, (uint64_t)_session->texts[i].size);
        hash = d_desc_fnv(_session->texts[i].text, _session->texts[i].size,
                          hash);
    }

    for (i = 0; i < _session->pack_count; ++i)
    {
        text = d_desc_pack_grammar(_session->packs[i], &size);
        hash = d_desc_fnv(_session->packs[i]->name,
                          strlen(_session->packs[i]->name) + 1u, hash);
        hash = d_internal_desc_mix(hash, (uint64_t)size);
        hash = (text != NULL) ? d_desc_fnv(text, size, hash) : hash;
    }

    _session->digest = (hash != 0u) ? hash : 1u;

    return _session->digest;
}

uint64_t
d_desc_digest(
    struct dj_desc* _session
)
{
    return (_session != NULL) ? d_desc_grammar_digest(_session) : 0u;
}

// the name of the text a finding's line is in: the core's, the program's,
// or a pack's grammar
static const char*
d_internal_desc_text_name(
    const struct dj_desc*   _session,
    unsigned                _text
)
{
    if (_text == 0u)
    {
        return "the core's grammar";
    }

    if (_text <= _session->text_count)
    {
        return "the program's grammar";
    }

    return ( (size_t)_text - 1u - _session->text_count < _session->pack_count )
               ? _session->packs[_text - 1u - _session->text_count]->name
               : "a grammar";
}

/*
d_internal_desc_conflicts
  The set's conflicts and expect lines, as desc's step 4 gate holds the tree's
grammars to them: IELR(1) tables (L17 A), every conflict declared, every
expect line's word on one, every name and word a line gives something,
every construction usable. D_DESC_OK, or D_DESC_REFUSED with the first that
fails; D_DESC_NO_MEMORY.
*/
static int
d_internal_desc_conflicts(
    struct dj_desc*   _session,
    char*             _why,
    size_t            _why_capacity
)
{
    const struct dj_desc_lr_finding*   f = NULL;
    struct dj_desc_lr*                 lr = NULL;
    size_t                             n;
    size_t                             i;
    int                                status;

    status = d_desc_lr_build(_session, D_DESC_LR_IELR, &lr);

    if ( (status != D_DESC_OK) || (d_desc_lr_failing(lr) == 0u) )
    {
        if ( (status != D_DESC_OK) && (lr != NULL) )
        {
            (void)d_desc_lr_report(lr, NULL, 0u, 0, _why, _why_capacity);
            status = D_DESC_REFUSED;
        }

        d_desc_lr_free(lr);

        return status;
    }

    n = d_desc_lr_findings(lr, &f);

    for (i = 0; (i < n) && (f[i].kind == D_DESC_LR_DECLARED); ++i)
    {
    }

    if ( (i < n) && (f[i].kind == D_DESC_LR_UNDECLARED) &&
         (_why != NULL) && (_why_capacity != 0u) )
    {
        snprintf(_why, _why_capacity, "\"%s\" reads two ways - %s, or %s, on "
                 "%s - and no expect line declares it",
                 (f[i].example != NULL) ? f[i].example : "?",
                 (f[i].first != NULL) ? f[i].first : "?",
                 (f[i].second != NULL) ? f[i].second : "?",
                 (f[i].words != NULL) ? f[i].words : "?");
    }
    else if ( (i < n) && (_why != NULL) && (_why_capacity != 0u) )
    {
        snprintf(_why, _why_capacity, "%s, line %u: %s %s",
                 d_internal_desc_text_name(_session, f[i].text), f[i].line,
                 (f[i].kind == D_DESC_LR_UNREAD)
                     ? "a construction no reading can use:"
                     : (f[i].kind == D_DESC_LR_STALE)
                         ? "an expect line's word with no conflict on it:"
                         : "an expect line names nothing:",
                 (f[i].first != NULL) ? f[i].first : "");
    }

    d_desc_lr_free(lr);

    return D_DESC_REFUSED;
}

// a sentence's words for comparing: its first letter lower case, its outer
// white space and its last mark gone
static void
d_internal_desc_bare(
    const char*   _in,
    char*         _out,
    size_t        _capacity
)
{
    size_t n;

    snprintf(_out, _capacity, "%s", _in);
    n = strlen(_out);

    while ( (n != 0u) && ( (_out[n - 1] == ' ') || (_out[n - 1] == '\n') ) )
    {
        _out[--n] = '\0';
    }

    if ( (n != 0u) && ( (_out[n - 1] == '.') || (_out[n - 1] == '?') ||
                        (_out[n - 1] == '!') ) )
    {
        _out[--n] = '\0';
    }

    if ( (_out[0] >= 'A') && (_out[0] <= 'Z') )
    {
        _out[0] = (char)(_out[0] - 'A' + 'a');
    }

    return;
}

// how many meanings a report reads at its best cost and first rank: 0, 1,
// or 2 for two or more
static unsigned
d_internal_desc_meanings(
    const struct dj_desc_report* _report
)
{
    const struct dj_desc_reading*   r = _report->readings;
    unsigned                        i;

    for (i = 1; i < _report->count; ++i)
    {
        if ( ( (unsigned)r[i].penalty + r[i].left_out !=
               (unsigned)r[0].penalty + r[0].left_out ) ||
             (r[i].rank != 0u) )
        {
            break;
        }

        if (!d_desc_term_equal(r[i].meaning, r[0].meaning))
        {
            return 2u;
        }
    }

    return (_report->count != 0u) ? 1u : 0u;
}

// room a corpus line is checked in: the line, what it should write back as,
// what it did, and its meaning, read and read again
struct dj_internal_desc_trial
{
    struct dj_desc_report   report;
    char                    text[D_CFG_DESC_LINE];
    char                    want[D_CFG_DESC_LINE];
    char                    said[D_CFG_DESC_LINE];
    char                    a[D_CFG_DESC_LINE];
    char                    b[D_CFG_DESC_LINE];
    char                    meaning[2048];
    char                    again[2048];
};

/*
d_internal_desc_sentence
  One corpus line, as desc_corpus.abnf says it is read: 1 when it reads as
its line says, 0 when not, what it read put in _t->again.
*/
static int
d_internal_desc_sentence(
    struct dj_desc*                    _session,
    struct dj_internal_desc_trial*     _t
)
{
    struct dj_desc_report*   r = &_t->report;
    const char*              text = _t->text;
    char*                    arrow;
    int                      status;

    _t->again[0] = '\0';

    if ( (text[0] == 'x') && (text[1] == ' ') )
    {
        status = d_desc_read(_session, text + 2, strlen(text + 2), r);

        return ( ( (status != D_DESC_OK) && (r->count == 0u) ) ||
                 (r->readings[0].penalty > 0u) );
    }

    if ( (text[0] == '~') && (text[1] == ' ') )
    {
        (void)d_desc_read(_session, text + 2, strlen(text + 2), r);

        return (d_internal_desc_meanings(r) >= 2u);
    }

    arrow = strstr(_t->text, " => ");
    snprintf(_t->want, sizeof(_t->want), "%s", (arrow != NULL) ? arrow + 4
                                                               : _t->text);

    if (arrow != NULL)
    {
        *arrow = '\0';
    }

    (void)d_desc_read(_session, text, strlen(text), r);

    if (d_internal_desc_meanings(r) != 1u)
    {
        return 0;
    }

    (void)d_desc_term_write(_session, r->readings[0].meaning, _t->meaning,
                            sizeof(_t->meaning));
    (void)d_desc_say(_session, r->readings[0].meaning, NULL, _t->said,
                     sizeof(_t->said));
    d_internal_desc_bare(_t->said, _t->a, sizeof(_t->a));
    d_internal_desc_bare(_t->want, _t->b, sizeof(_t->b));
    (void)d_desc_read(_session, _t->said, strlen(_t->said), r);

    if (d_internal_desc_meanings(r) == 1u)
    {
        (void)d_desc_term_write(_session, r->readings[0].meaning, _t->again,
                                sizeof(_t->again));
    }

    return (strcmp(_t->a, _t->b) == 0) &&
           (strcmp(_t->meaning, _t->again) == 0);
}

/*
d_internal_desc_corpus
  A pack's corpus, every line read as it says: D_DESC_OK, or D_DESC_REFUSED
with the line, where it is, and what it read; D_DESC_NO_MEMORY.
*/
static int
d_internal_desc_corpus(
    struct dj_desc*              _session,
    const struct dj_desc_pack*   _pack,
    char*                        _why,
    size_t                       _why_capacity
)
{
    const struct dj_internal_desc_part* p =
        &_pack->parts[D_INTERNAL_DESC_PART_CORPUS];
    struct dj_internal_desc_trial*   t;
    const char*                      text = _pack->text + p->at;
    size_t                           at   = 0;
    size_t                           end;
    size_t                           n;
    unsigned                         line = p->line;
    int                              status = D_DESC_OK;

    if (!p->held)
    {
        return D_DESC_OK;
    }

    t = (struct dj_internal_desc_trial*)malloc(sizeof(*t));

    if (t == NULL)
    {
        return D_DESC_NO_MEMORY;
    }

    while ( (status == D_DESC_OK) && (at < p->size) )
    {
        end = d_internal_desc_line_end(text, p->size, at);
        n   = end - at;

        while ( (n != 0u) && ( (text[at + n - 1] == ' ') ||
                               (text[at + n - 1] == '\r') ) )
        {
            --n;
        }

        if ( (n != 0u) && (n < sizeof(t->text)) && (text[at] != '#') )
        {
            memcpy(t->text, text + at, n);
            t->text[n] = '\0';

            if (!d_internal_desc_sentence(_session, t))
            {
                if ( (_why != NULL) && (_why_capacity != 0u) )
                {
                    snprintf(_why, _why_capacity, "the pack %s's corpus, "
                             "line %u: \"%.*s\" does not read as its line "
                             "says%s%s", _pack->name, line, (int)n,
                             text + at, (t->again[0] != '\0') ? "; it read "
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

int
d_desc_check(
    struct dj_desc*   _session,
    char*             _why,
    size_t            _why_capacity
)
{
    struct dj_desc_evidence   heard;
    size_t                    i;
    int                       status;

    if (_session == NULL)
    {
        return D_DESC_BAD_ARGUMENT;
    }

    status = d_internal_desc_conflicts(_session, _why, _why_capacity);

    // the corpus read leaves the session's conversation as it was: what it
    // has heard is what echo and the tie rule "heard" read
    heard = _session->heard;

    for (i = 0; (status == D_DESC_OK) && (i < _session->pack_count); ++i)
    {
        status = d_internal_desc_corpus(_session, _session->packs[i], _why,
                                        _why_capacity);
    }

    _session->heard = heard;

    return status;
}
