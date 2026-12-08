/*******************************************************************************
* djinterp [c][desc]                                              desc_session.c
*
*   desc's session: its pack, its layers, its grammar, and what it does with
* a sentence. d_desc_read reads one sentence with step 5's parser
* (desc_glr.c), which leaves out filler words ("please") as it reads, each
* at a cost, and says why when nothing reads (DS8 A) - or, told to, with
* the chart reader (desc_read.c), kept as the parser's oracle, which reads
* again without them when nothing reads it - and then, when nothing does,
* with a word it did not know replaced by the nearest one it does, to
* suggest. Readings of one cost are ranked by the session's ties
* (desc_ties.c); a reading that saw past a slip is said back as it would be
* written (L22 A). d_desc_offer offers the readings to a receiver, best
* first, as dry runs, and tells it the one it accepts; d_desc_converse does
* both for every sentence of a text and writes the replies.
*
*
* path:      /src/djinterp/c/desc/desc_session.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.08
*******************************************************************************/
#include "./desc_internal.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // calloc, free
#include <string.h>  // memcpy, memset, strchr, strlen, strcmp


//==============================================================================
// 0.  MESSAGES
//==============================================================================

/*
d_desc_message
  One of the engine's sentences, in the session's language; "" for one its
pack does not give.
*/
const char*
d_desc_message(
    const struct dj_desc*   _session,
    unsigned                _message
)
{
    const char* text;

    if ( (_session == NULL) || (_session->language->messages == NULL) ||
         (_message >= D_DESC_MESSAGES) )
    {
        return "";
    }

    text = _session->language->messages[_message];

    return (text != NULL) ? text : "";
}

/*
d_internal_desc_quote
  Writes _text at *_at a whole character at a time while one fits, a byte
that is not UTF-8 as U+FFFD; returns 0 once one does not fit.
*/
static int
d_internal_desc_quote(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _text,
    size_t      _size
)
{
    static const char replacement[] = "\xEF\xBF\xBD";  // U+FFFD
    const char*       piece;
    uint32_t          code = 0;
    size_t            i    = 0;
    size_t            n;
    size_t            m;

    while (i < _size)
    {
        n     = d_desc_char_at(_text, _size, i, &code);
        piece = ( (n == 1u) && (code == D_DESC_NOT_UTF8) )
                    ? replacement : _text + i;
        m     = (piece == replacement) ? sizeof(replacement) - 1u : n;

        if (*_at + m >= _capacity)
        {
            return 0;
        }

        memcpy(_out + *_at, piece, m);
        *_at += m;
        i    += n;
    }

    return 1;
}

/*
d_desc_message_fill
  A sentence with its %s, or its %lu, filled by _word: the pack's text is
data, so it is filled here rather than given to printf as a format. What does
not fit is left out a whole character at a time, and a byte of _word that is
not UTF-8 is written U+FFFD, so the sentence is always UTF-8.
*/
void
d_desc_message_fill(
    const struct dj_desc*   _session,
    unsigned                _message,
    const char*             _word,
    size_t                  _word_size,
    char*                   _out,
    size_t                  _capacity
)
{
    const char* text = d_desc_message(_session, _message);
    size_t      left = strlen(text);
    size_t      at   = 0;
    size_t      skip;
    int         room = 1;

    if (_capacity == 0u)
    {
        return;
    }

    while ( (left != 0u) && room )
    {
        skip = (strncmp(text, "%s", 2) == 0) ? 2u
             : (strncmp(text, "%lu", 3) == 0) ? 3u : 0u;

        if (skip != 0u)
        {
            room = (_word == NULL) ||
                   d_internal_desc_quote(_out, _capacity, &at, _word,
                                         _word_size);
        }
        else
        {
            skip = d_desc_char_at(text, left, 0, NULL);
            room = d_internal_desc_quote(_out, _capacity, &at, text, skip);
        }

        text += skip;
        left -= skip;
    }

    _out[at] = '\0';

    return;
}


//==============================================================================
// 1.  MAKING AND FREEING
//==============================================================================

/*
d_internal_desc_budgeted
  Prepares an arena a reading allocates from: djinterp's, whose regions
together hold at most D_CFG_DESC_BUDGET bytes (0, no bound); a request
past them gives NULL, and the reading stops with D_DESC_BUDGET.
*/
static enum dj_mem_status
d_internal_desc_budgeted(
    struct dj_arena* _arena
)
{
    struct dj_arena_config config = d_arena_config_default();

    config.max_bytes = (dj_mem_size)D_CFG_DESC_BUDGET;

    return d_arena_init(_arena, &config);
}

// a pack's lines joined into one text, each ended by a newline
static const char*
d_internal_desc_join(
    struct dj_arena*   _arena,
    const char* const* _lines,
    size_t*            _size
)
{
    char*  text;
    size_t total = 0;
    size_t at    = 0;
    size_t n;
    size_t i;

    if (_lines == NULL)
    {
        return NULL;
    }

    for (i = 0; _lines[i] != NULL; ++i)
    {
        total += strlen(_lines[i]) + 1u;
    }

    text = (char*)d_desc_arena_get(_arena, total + 1u);

    if (text == NULL)
    {
        return NULL;
    }

    for (i = 0; _lines[i] != NULL; ++i)
    {
        n = strlen(_lines[i]);
        memcpy(text + at, _lines[i], n);
        at += n;
        text[at++] = '\n';
    }

    text[at] = '\0';
    *_size   = at;

    return text;
}

struct dj_desc*
d_desc_new(
    const struct dj_desc_language* _language
)
{
    struct dj_desc*   session;
    const char*       text;
    size_t            size;
    char              why[256];

    // a pack says where its features sit; the engine reads none without
    if ( (_language == NULL) || (_language->layout == NULL) )
    {
        return NULL;
    }

    session = (struct dj_desc*)calloc(1, sizeof(*session));

    if (session == NULL)
    {
        return NULL;
    }

    session->language = _language;
    session->names    = d_text_intern_new();
    session->scratch  = &session->reading;
    (void)d_arena_init(&session->keep, NULL);
    (void)d_internal_desc_budgeted(&session->reading);
    (void)d_internal_desc_budgeted(&session->trial);
    session->own  = d_desc_lexicon_new(_language, "own");
    session->core = d_desc_lexicon_new(_language, "core");
    // the knobs' ties; a chain the build names wrongly is near alone
    (void)d_desc_ties_default(&session->ties);
    session->reader    = (uint8_t)D_DESC_READER_GLR;
    session->read_with = session->reader;

    if ( (session->names == NULL) || (session->own == NULL) ||
         (session->core == NULL) )
    {
        d_desc_free(session);

        return NULL;
    }

    // symbol 0 is the empty name, so no real name is 0
    (void)d_desc_symbol(session, "", 0);
    (void)d_desc_grammar_category(session, "S", 1);
    (void)d_desc_grammar_category(session, "Q", 1);
    session->grammar.sentence = 0;
    session->grammar.question = 1;

    text = d_internal_desc_join(&session->keep, _language->lexicon, &size);

    if ( (text == NULL) ||
         (d_desc_lexicon_load(session->core, text, size, why,
                              sizeof(why)) != 0) )
    {
        d_desc_free(session);

        return NULL;
    }

    session->layers[0]   = session->own;
    session->layers[1]   = session->core;
    session->layer_count = 2;

    text = d_internal_desc_join(&session->keep, _language->grammar, &size);

    if ( (text == NULL) ||
         (d_desc_grammar_scoped(session, text, size, NULL, why,
                                sizeof(why)) != 0) )
    {
        d_desc_free(session);

        return NULL;
    }

    session->core_text = text;
    session->core_size = size;

    return session;
}

void
d_desc_free(
    struct dj_desc* _session
)
{
    if (_session == NULL)
    {
        return;
    }

    d_desc_packs_free(_session);
    d_desc_parsers_free(_session);
    d_desc_calc_free(_session);

    while (_session->text_count != 0u)
    {
        free(_session->texts[--_session->text_count].text);
    }

    free(_session->texts);
    d_desc_lexicon_free(_session->own);
    d_desc_lexicon_free(_session->core);
    free(_session->grammar.elems);
    free(_session->grammar.constructions);
    free(_session->grammar.expects);
    free(_session->grammar.expect_words);
    d_arena_release(&_session->keep);
    d_arena_release(&_session->reading);
    d_arena_release(&_session->trial);

    if (_session->names != NULL)
    {
        d_text_intern_free(_session->names);
    }

    free(_session);

    return;
}

const struct dj_desc_language*
d_desc_language(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? _session->language : NULL;
}


//==============================================================================
// 2.  WORDS
//==============================================================================

/*
d_internal_desc_layers
  The lexicons a session reads through, in order: its own words; those it
uses (d_desc_use), each above those used before it; its packs', by name; and
its language's core. An entry of a higher layer hides one of a lower with
its lemma and category, but a pack's hides none and none hides a pack's:
each pack's sense is its domain's (L21 A, d_desc_spot).
*/
static void
d_internal_desc_layers(
    struct dj_desc* _session
)
{
    size_t n = 0;
    size_t i;

    _session->layers[n++] = _session->own;

    for (i = _session->use_count; i > 0u; --i)
    {
        _session->layers[n++] = _session->uses[i - 1u];
    }

    _session->pack_layer = n;

    for (i = 0; i < _session->pack_count; ++i)
    {
        _session->layers[n++] = d_desc_pack_lexicon(_session->packs[i]);
    }

    _session->layers[n++] = _session->core;
    _session->layer_count = n;

    return;
}

/*
d_internal_desc_reset
  The session's grammar emptied for composing again: its constructions,
elements, expect lines, categories and open categories gone, S and Q its
first two categories again, as a new session's are.
*/
static void
d_internal_desc_reset(
    struct dj_desc* _session
)
{
    struct dj_desc_grammar* g = &_session->grammar;

    g->count             = 0;
    g->elem_count        = 0;
    g->expect_count      = 0;
    g->expect_word_count = 0;
    g->category_count    = 0;
    g->texts             = 0;
    g->left              = 0;
    g->open              = 0;
    (void)d_desc_grammar_category(_session, "S", 1);
    (void)d_desc_grammar_category(_session, "Q", 1);

    return;
}

int
d_desc_compose(
    struct dj_desc*   _session,
    char*             _why,
    size_t            _why_capacity
)
{
    struct dj_desc_scope   scope;
    const char*            text;
    size_t                 size;
    size_t                 base;
    size_t                 i;
    int                    line;

    d_internal_desc_reset(_session);
    _session->digest = 0;
    line = d_desc_grammar_scoped(_session, _session->core_text,
                                 _session->core_size, NULL, _why,
                                 _why_capacity);

    for (i = 0; (line == 0) && (i < _session->text_count); ++i)
    {
        line = d_desc_grammar_scoped(_session, _session->texts[i].text,
                                     _session->texts[i].size, NULL, _why,
                                     _why_capacity);
    }

    // each pack's, by name, in its own scope: the categories the core's and
    // the program's grammars made, and its own
    base = _session->grammar.category_count;

    for (i = 0; (line == 0) && (i < _session->pack_count); ++i)
    {
        text = d_desc_pack_grammar(_session->packs[i], &size);
        line = d_desc_pack_scope(_session, _session->packs[i], base, &scope,
                                 _why, _why_capacity);

        if ( (line == 0) && (text != NULL) )
        {
            line = d_desc_grammar_scoped(_session, text, size, &scope, _why,
                                         _why_capacity);
        }
    }

    d_internal_desc_layers(_session);

    return line;
}

int
d_desc_use(
    struct dj_desc*                 _session,
    const struct dj_desc_lexicon*   _lexicon
)
{
    size_t i;

    if ( (_session == NULL) || (_lexicon == NULL) ||
         (_lexicon->language != _session->language) ||
         (_session->layer_count >= D_CFG_DESC_LEXICONS) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    // used once: a module made twice uses its lexicon once
    for (i = 0; i < _session->use_count; ++i)
    {
        if (_session->uses[i] == _lexicon)
        {
            return D_DESC_OK;
        }
    }

    // below the session's own words, above every layer used before
    _session->uses[_session->use_count++] = _lexicon;
    d_internal_desc_layers(_session);

    return D_DESC_OK;
}

int
d_desc_unuse(
    struct dj_desc*                 _session,
    const struct dj_desc_lexicon*   _lexicon
)
{
    size_t i;
    size_t k;

    for (i = 0; (_session != NULL) && (i < _session->use_count); ++i)
    {
        if (_session->uses[i] == _lexicon)
        {
            for (k = i + 1u; k < _session->use_count; ++k)
            {
                _session->uses[k - 1u] = _session->uses[k];
            }

            --_session->use_count;
            d_internal_desc_layers(_session);

            return D_DESC_OK;
        }
    }

    return D_DESC_BAD_ARGUMENT;
}

struct dj_desc_lexicon*
d_desc_words(
    struct dj_desc* _session
)
{
    return (_session != NULL) ? _session->own : NULL;
}

/*
d_internal_desc_add_text
  A grammar the program gives, kept to compose again and added where it goes:
after the core's and the program's before it, before any pack's, so with
packs held the session's grammar is composed again around it. _text is kept
as given, a copy the session frees; _lines, if not NULL, names it. 0, the
first bad line's number with why (the text then not kept), or -1 with no
memory.
*/
static int
d_internal_desc_add_text(
    struct dj_desc*      _session,
    const char* const*   _lines,
    char*                _text,
    size_t               _size,
    char*                _why,
    size_t               _why_capacity
)
{
    struct dj_desc_text*   grown;
    size_t                 capacity;
    int                    line;

    if (_session->text_count == _session->text_capacity)
    {
        capacity = (_session->text_capacity == 0u)
                       ? 4u : _session->text_capacity * 2u;
        grown    = (struct dj_desc_text*)realloc(_session->texts,
                                                 sizeof(*grown) * capacity);

        if (grown == NULL)
        {
            free(_text);

            return -1;
        }

        _session->texts         = grown;
        _session->text_capacity = capacity;
    }

    _session->texts[_session->text_count].lines = _lines;
    _session->texts[_session->text_count].text  = _text;
    _session->texts[_session->text_count].size  = _size;
    ++_session->text_count;
    _session->digest = 0;

    // no pack held: the end of the grammar is where it goes
    line = (_session->pack_count == 0u)
               ? d_desc_grammar_scoped(_session, _text, _size, NULL, _why,
                                       _why_capacity)
               : d_desc_compose(_session, _why, _why_capacity);

    if (line != 0)
    {
        free(_session->texts[--_session->text_count].text);

        if (_session->pack_count != 0u)
        {
            (void)d_desc_compose(_session, NULL, 0u);
        }
    }

    return line;
}

int
d_desc_grammar(
    struct dj_desc*   _session,
    const char*       _text,
    size_t            _size,
    char*             _why,
    size_t            _why_capacity
)
{
    char* copy;

    if ( (_session == NULL) || (_text == NULL) )
    {
        return -1;
    }

    copy = (char*)malloc(_size + 1u);

    if (copy == NULL)
    {
        return -1;
    }

    memcpy(copy, _text, _size);
    copy[_size] = '\0';

    return d_internal_desc_add_text(_session, NULL, copy, _size, _why,
                                    _why_capacity);
}

int
d_desc_grammar_lines(
    struct dj_desc*    _session,
    const char* const* _lines,
    char*              _why,
    size_t             _why_capacity
)
{
    char*  text;
    size_t size = 0;
    size_t i;

    if ( (_session == NULL) || (_lines == NULL) )
    {
        return -1;
    }

    // the same lines once: a module made twice adds its grammar once
    for (i = 0; i < _session->text_count; ++i)
    {
        if (_session->texts[i].lines == _lines)
        {
            return 0;
        }
    }

    if (_session->text_count >= D_CFG_DESC_LEXICONS)
    {
        return -1;
    }

    text = d_desc_join_lines(_lines, &size);

    if (text == NULL)
    {
        return -1;
    }

    return d_internal_desc_add_text(_session, _lines, text, size, _why,
                                    _why_capacity);
}

int
d_desc_known(
    const struct dj_desc*   _session,
    const char*             _text,
    size_t                  _size
)
{
    struct dj_desc_analysis   some[1];
    size_t                    l;

    for (l = 0; (_session != NULL) && (l < _session->layer_count); ++l)
    {
        if (d_desc_lexicon_analyse(_session->layers[l], _text, _size, some,
                                   1) != 0u)
        {
            return 1;
        }
    }

    return 0;
}

/*
d_desc_find_word
  The entry a word names in a category, through the layers in order: by
lemma first, then by sense, so a writer finds "keeper" from its sense.
*/
const struct dj_desc_entry*
d_desc_find_word(
    const struct dj_desc*            _session,
    const char*                      _word,
    unsigned                         _category,
    const struct dj_desc_lexicon**   _lexicon
)
{
    const struct dj_desc_entry*   entry;
    size_t                        l;
    size_t                        i;

    for (l = 0; l < _session->layer_count; ++l)
    {
        entry = d_desc_lexicon_find(_session->layers[l], _word, _category);

        if (entry != NULL)
        {
            *_lexicon = _session->layers[l];

            return entry;
        }
    }

    for (l = 0; l < _session->layer_count; ++l)
    {
        for (i = 0; (entry = d_desc_lexicon_entry(_session->layers[l], i))
                    != NULL; ++i)
        {
            if ( ((_category == 0u) || (entry->category == _category)) &&
                 (entry->sense != NULL) &&
                 (strcmp(entry->sense, _word) == 0) )
            {
                *_lexicon = _session->layers[l];

                return entry;
            }
        }
    }

    return NULL;
}


//==============================================================================
// 3.  READING
//==============================================================================

static void
d_internal_desc_evidence(
    const struct dj_desc_trace*   _trace,
    struct dj_desc_evidence*      _seen
)
{
    size_t i;

    if (_trace == NULL)
    {
        return;
    }

    if (_trace->name != 0u)
    {
        for (i = 0; i < _seen->used; ++i)
        {
            if (_seen->names[i] == _trace->name)
            {
                break;
            }
        }

        if ( (i == _seen->used) && (_seen->used < D_DESC_EVIDENCE_USED) )
        {
            _seen->names[_seen->used]   = _trace->name;
            _seen->choices[_seen->used] = _trace->choices;
            ++_seen->used;
        }
    }

    for (i = 0; i < _trace->count; ++i)
    {
        d_internal_desc_evidence(_trace->kids[i], _seen);
    }

    return;
}

// what reading expected where it stopped, after _out's text: each word
// quoted as the pack quotes one, each slot by its pack's name ("a noun"), the
// last after the pack's "or" and its serial comma
static void
d_internal_desc_expected(
    const struct dj_desc*         _session,
    const struct dj_desc_chart*   _chart,
    char*                         _out,
    size_t                        _capacity
)
{
    size_t      at = strlen(_out);
    size_t      i;
    const char* what;
    const char* before;
    char        quoted[D_DESC_REPORT_TEXT];
    char        serial[64];
    size_t      order[D_DESC_EXPECTED];
    size_t      n;
    size_t      k;
    unsigned    pass;

    // the last two, with the pack's serial comma when there are three
    (void)snprintf(serial, sizeof(serial), ",%s",
                   d_desc_message(_session, D_DESC_MESSAGE_OR));

    // the names first, then the words
    for (n = 0, pass = 0; pass < 2; ++pass)
    {
        for (k = 0; k < _chart->expected_count; ++k)
        {
            if (_chart->expected_word[k] == pass)
            {
                order[n++] = k;
            }
        }
    }

    for (i = 0; (i < n) && (at + 1u < _capacity); ++i)
    {
        what   = d_desc_symbol_text(_session, _chart->expected[order[i]]);
        before = (i == 0u) ? ""
                 : (i + 1u == n)
                       ? ( ( (i >= 2u) &&
                             _session->language->profile.serial_comma )
                               ? serial
                               : d_desc_message(_session,
                                                D_DESC_MESSAGE_OR) )
                       : ", ";

        if (_chart->expected_word[order[i]])
        {
            d_desc_message_fill(_session, D_DESC_MESSAGE_WORD, what,
                                strlen(what), quoted, sizeof(quoted));
            what = quoted;
        }

        at += (size_t)snprintf(_out + at, _capacity - at, "%s%s", before,
                               what);
    }

    if (at >= _capacity)
    {
        _out[_capacity - 1u] = '\0';
    }

    return;
}

/*
d_internal_desc_first_unknown
  The first of the tokens before _upto that is a word no lexicon has, that is
no number word of the language and no word a construction says itself; _upto
for none.
*/
static size_t
d_internal_desc_first_unknown(
    struct dj_desc*               _session,
    struct dj_desc_chart*         _chart,
    const struct dj_desc_token*   _tokens,
    size_t                        _upto
)
{
    const struct dj_desc_grammar*   g = &_session->grammar;
    const char*                     word;
    struct dj_desc_number           value;
    size_t                          size;
    size_t                          i;
    size_t                          k;

    for (i = 0; i < _upto; ++i)
    {
        if ( (_tokens[i].kind != D_DESC_TOKEN_WORD) ||
             d_desc_spot(_session, _chart, i)->known )
        {
            continue;
        }

        word = _tokens[i].text;
        size = _tokens[i].length;

        if ( (_session->language->number_read != NULL) &&
             (_session->language->number_read(_session->language, &word,
                                               &size, 1u, &value) != 0u) )
        {
            continue;
        }

        for (k = 0; k < g->elem_count; ++k)
        {
            if ( (g->elems[k].type == D_DESC_ELEM_LIT) &&
                 (g->elems[k].symbol == _tokens[i].symbol) )
            {
                break;
            }
        }

        if (k == g->elem_count)
        {
            return i;
        }
    }

    return _upto;
}

/*
d_internal_desc_unread
  What is said when nothing read the tokens: of where reading stopped, in the
chart that read furthest, and what was wanted there. Returns
D_DESC_NO_READING.
*/
static int
d_internal_desc_unread(
    struct dj_desc*               _session,
    const struct dj_desc_chart*   _farthest,
    const struct dj_desc_token*   _tokens,
    size_t                        _count,
    struct dj_desc_report*        _report
)
{
    struct dj_desc_chart  chart = *_farthest;
    size_t                at;
    size_t                unknown;
    size_t                upto;

    // where reading stopped, and what was wanted there
    upto    = (chart.far < _count) ? chart.far + 1u : _count;
    unknown = d_internal_desc_first_unknown(_session, &chart, _tokens,
                                            upto);

    // a word no lexicon has, read only as a new one, before reading
    // stopped: the likelier fault ("impne 5", impne a new noun)
    if (unknown < upto)
    {
        d_desc_message_fill(_session, D_DESC_MESSAGE_UNKNOWN_WORD,
                            _tokens[unknown].text,
                            _tokens[unknown].length, _report->message,
                            sizeof(_report->message));
    }
    else if (chart.far < _count)
    {
        const struct dj_desc_spot* spot = d_desc_spot(_session, &chart,
                                                      chart.far);

        d_desc_message_fill(
            _session, ( !spot->known &&
                        (_tokens[chart.far].kind == D_DESC_TOKEN_WORD) )
                          ? D_DESC_MESSAGE_UNKNOWN_WORD
                          : D_DESC_MESSAGE_STOPPED,
            _tokens[chart.far].text, _tokens[chart.far].length,
            _report->message, sizeof(_report->message));
    }
    else
    {
        d_desc_message_fill(_session, D_DESC_MESSAGE_ENDED, NULL, 0,
                            _report->message, sizeof(_report->message));
    }

    if ( (_report->message[strlen(_report->message) - 1u] != '.') &&
         (chart.expected_count != 0u) )
    {
        at = strlen(_report->message);
        snprintf(_report->message + at, sizeof(_report->message) - at,
                 "%s", d_desc_message(_session,
                                      D_DESC_MESSAGE_EXPECTED));
        d_internal_desc_expected(_session, &chart, _report->message,
                                 sizeof(_report->message));
    }

    at = strlen(_report->message);

    if ( (at != 0u) && (_report->message[at - 1u] != '.') )
    {
        snprintf(_report->message + at, sizeof(_report->message) - at,
                 ".");
    }

    _report->stop = (chart.far < _count) ? _tokens[chart.far].start
                                         : _report->size;

    return D_DESC_NO_READING;
}

/*
d_internal_desc_keep
  Keeps the readings found, best first: by cost - the penalty and the filler
words left out, each 1 (DS6 A) - then as found. A meaning read twice, by two
ways to the same term ("name" a noun and a verb, {=name} either), is one
reading, at the better cost of the two. Past D_CFG_DESC_READINGS, one better
than the last kept takes its place. The result that read each kept reading
is put in _from, in step.
*/
#define D_INTERNAL_DESC_COST(_r) ((unsigned)(_r)->penalty + (_r)->left_out)

static void
d_internal_desc_keep(
    struct dj_desc_report*          _report,
    const struct dj_desc_result*    _found,
    const struct dj_desc_result**   _from
)
{
    const struct dj_desc_result*  r;
    size_t                        k;
    size_t                        n;
    unsigned                      cost;

    for (r = _found; r != NULL; r = r->next)
    {
        cost = (unsigned)r->penalty + r->ignored;

        for (k = 0; (k < _report->count) &&
                    !d_desc_term_equal(_report->readings[k].meaning, r->term);
             ++k)
        {
        }

        if (k < _report->count)
        {
            if (D_INTERNAL_DESC_COST(&_report->readings[k]) <= cost)
            {
                continue;
            }

            for (; k + 1u < _report->count; ++k)
            {
                _report->readings[k] = _report->readings[k + 1u];
                _from[k]             = _from[k + 1u];
            }

            --_report->count;
            --_report->found;
        }

        ++_report->found;

        // after every reading as good; a full report's last falls off
        for (k = _report->count;
             (k > 0u) &&
             (D_INTERNAL_DESC_COST(&_report->readings[k - 1u]) > cost); --k)
        {
        }

        if (k >= (size_t)D_CFG_DESC_READINGS)
        {
            continue;
        }

        n = (_report->count < (size_t)D_CFG_DESC_READINGS)
                ? _report->count : (size_t)D_CFG_DESC_READINGS - 1u;

        for (; n > k; --n)
        {
            _report->readings[n] = _report->readings[n - 1u];
            _from[n]             = _from[n - 1u];
        }

        memset(&_report->readings[k], 0, sizeof(_report->readings[k]));
        _report->readings[k].meaning = r->term;
        _report->readings[k].name    = (r->trace != NULL) ? r->trace->name
                                                          : 0u;
        _report->readings[k].penalty  = r->penalty;
        _report->readings[k].left_out = r->ignored;
        _from[k]                      = r;
        _report->count = (uint16_t)( (_report->count <
                                      (size_t)D_CFG_DESC_READINGS)
                                         ? _report->count + 1u
                                         : _report->count );
    }

    return;
}

/*
d_internal_desc_reading_of
  A kept reading's parts, and how its sentence was written as it reads it,
from the result that read it, in the session's scratch: 0, or D_DESC_BUDGET
when the scratch is spent.
*/
static int
d_internal_desc_reading_of(
    struct dj_desc*                 _session,
    const struct dj_desc_result*    _from,
    uint8_t                         _mark,
    struct dj_desc_reading*         _reading
)
{
    struct dj_desc_seen* kept;

    if (d_desc_reading_parts(_session, _from->trace, &_reading->parts,
                             &_reading->part_count) != 0)
    {
        return D_DESC_BUDGET;
    }

    kept = (struct dj_desc_seen*)d_desc_arena_get(_session->scratch,
                                                  sizeof(*kept));

    if (kept == NULL)
    {
        return D_DESC_BUDGET;
    }

    memset(kept, 0, sizeof(*kept));
    kept->evidence.mark     = _mark;
    kept->evidence.serial   = _from->serial;
    kept->evidence.grouping = _from->grouping;
    kept->evidence.values   = _from->values;
    kept->evidence.counts   = _from->counts;
    kept->ignored           = _from->skipped;
    d_internal_desc_evidence(_from->trace, &kept->evidence);
    _reading->seen = &kept->evidence;

    return 0;
}

/*
d_internal_desc_chart_tokens
  The chart reader's readings of tokens, for a session told to read with it,
as the parser's oracle: as one category, then the other, a question's first;
when nothing reads them, what is said of where reading stopped (_say 1) is
of the category that read further, the first on a tie. It reads no grammar
whose category can begin with itself: D_DESC_BAD_ARGUMENT.
*/
static int
d_internal_desc_chart_tokens(
    struct dj_desc*               _session,
    const struct dj_desc_token*   _tokens,
    size_t                        _count,
    const uint32_t*               _order,
    struct dj_desc_report*        _report,
    int                           _say,
    struct dj_desc_result**       _found
)
{
    struct dj_desc_chart  chart;
    struct dj_desc_chart  farthest;
    int                   round;

    _session->read_with = (uint8_t)D_DESC_READER_CHART;

    if (_session->grammar.left != 0u)
    {
        return D_DESC_BAD_ARGUMENT;
    }

    memset(&farthest, 0, sizeof(farthest));

    for (round = 0; (round < 2) && (*_found == NULL); ++round)
    {
        if (d_desc_chart_open(_session, &chart, _tokens, _count) != 0)
        {
            return D_DESC_BUDGET;
        }

        *_found = d_desc_chart_read(_session, &chart, _order[round]);

        if (chart.spent)
        {
            return D_DESC_BUDGET;
        }

        if ( (round == 0) || (chart.far > farthest.far) )
        {
            farthest = chart;
        }
    }

    if (*_found != NULL)
    {
        return D_DESC_OK;
    }

    return _say ? d_internal_desc_unread(_session, &farthest, _tokens, _count,
                                         _report)
                : D_DESC_NO_READING;
}

/*
d_internal_desc_read_tokens
  Reads tokens as one category, then the other: a question's first. Step 5's
parser reads both in one parse, every grammar desc loads; when nothing reads
them, what is said of where reading stopped (_say 1) is from the parse's own
failure report, its furthest token and what could have come there (DS8 A).
The chart reader reads only for a session told to read with it, as the
parser's oracle. Each reading kept has its parts and how it saw the sentence
written; the report's evidence is the first's until the readings are ranked.
*/
static int
d_internal_desc_read_tokens(
    struct dj_desc*               _session,
    const struct dj_desc_token*   _tokens,
    size_t                        _count,
    struct dj_desc_report*        _report,
    int                           _say
)
{
    const struct dj_desc_result*  from[D_CFG_DESC_READINGS];
    struct dj_desc_chart          chart;
    struct dj_desc_stop           stop;
    struct dj_desc_result*        found = NULL;
    uint32_t                      order[2];
    size_t                        k;
    int                           status;
#if (D_INTERNAL_ARENA_MARKS == 1)
    struct dj_arena_mark          mark = d_arena_mark_get(_session->scratch);
#endif

    order[0] = (_report->seen.mark == '?') ? _session->grammar.question
                                           : _session->grammar.sentence;
    order[1] = (_report->seen.mark == '?') ? _session->grammar.sentence
                                           : _session->grammar.question;

    if (_session->reader == D_DESC_READER_CHART)
    {
        status = d_internal_desc_chart_tokens(_session, _tokens, _count, order,
                                              _report, _say, &found);
    }
    else
    {
        _session->read_with = (uint8_t)D_DESC_READER_GLR;
        status              = d_desc_glr_read(_session, _tokens, _count,
                                              order[0], order[1], &found,
                                              &stop);

        if ( (status == D_DESC_NO_READING) && _say )
        {
#if (D_INTERNAL_ARENA_MARKS == 1)
            // what the parser made of tokens it could not read goes back to
            // the scratch, before the message is written
            (void)d_arena_rewind(_session->scratch, mark);
#endif

            if (d_desc_chart_open(_session, &chart, _tokens, _count) != 0)
            {
                return D_DESC_BUDGET;
            }

            chart.far            = stop.far;
            chart.expected_count = stop.expected_count;
            memcpy(chart.expected, stop.expected,
                   sizeof(stop.expected[0]) * stop.expected_count);
            memcpy(chart.expected_word, stop.expected_word,
                   sizeof(stop.expected_word[0]) * stop.expected_count);

            return d_internal_desc_unread(_session, &chart, _tokens, _count,
                                          _report);
        }
    }

    if (status != D_DESC_OK)
    {
        return status;
    }

    d_internal_desc_keep(_report, found, from);

    for (k = 0; k < _report->count; ++k)
    {
        if (d_internal_desc_reading_of(_session, from[k], _report->seen.mark,
                                       &_report->readings[k]) != 0)
        {
            return D_DESC_BUDGET;
        }
    }

    _report->seen = *_report->readings[0].seen;

    return D_DESC_OK;
}

// the nearest candidates so far: at most two, nearest first
struct dj_internal_desc_near
{
    const char** out;
    size_t       capacity;
    size_t       n;
    unsigned     distance[2];
    unsigned     most;
};

// one candidate weighed against the word, kept when it is among the two
// nearest
static void
d_internal_desc_consider(
    struct dj_internal_desc_near*   _near,
    const char*                     _word,
    size_t                          _size,
    const char*                     _candidate
)
{
    size_t   size = strlen(_candidate);
    unsigned d;
    size_t   k;

    if ( (size == _size) && (memcmp(_candidate, _word, size) == 0) )
    {
        return;
    }

    d = d_desc_distance(_word, _size, _candidate, size, _near->most);

    // too far, unless the typed word begins it: "keep", "keeper"
    if (d > _near->most)
    {
        if ( (_size < 3u) || (size <= _size) || (size - _size > 3u) ||
             (memcmp(_candidate, _word, _size) != 0) )
        {
            return;
        }

        d = (unsigned)(size - _size);
    }

    for (k = 0; k < _near->n; ++k)
    {
        if (strcmp(_near->out[k], _candidate) == 0)
        {
            return;
        }
    }

    // keep the two nearest, the earlier on a tie
    if ( (_near->n < _near->capacity) && (_near->n < 2u) )
    {
        _near->out[_near->n]      = _candidate;
        _near->distance[_near->n] = d;
        ++_near->n;
    }
    else if ( (_near->n != 0u) && (d < _near->distance[_near->n - 1u]) )
    {
        _near->out[_near->n - 1u]      = _candidate;
        _near->distance[_near->n - 1u] = d;
    }
    else
    {
        return;
    }

    if ( (_near->n == 2u) && (_near->distance[1] < _near->distance[0]) )
    {
        const char* t = _near->out[0];

        _near->out[0]      = _near->out[1];
        _near->out[1]      = t;
        d                  = _near->distance[0];
        _near->distance[0] = _near->distance[1];
        _near->distance[1] = d;
    }

    return;
}

static size_t
d_internal_desc_nearest(
    const struct dj_desc*   _session,
    const char*             _word,
    size_t                  _size,
    const char**            _out,
    size_t                  _capacity
)
{
    struct dj_internal_desc_near    near;
    const struct dj_desc_lexicon*   lexicon;
    const struct dj_desc_entry*     entry;
    size_t                          l;
    size_t                          i;

    near.out         = _out;
    near.capacity    = _capacity;
    near.n           = 0;
    near.distance[0] = 99u;
    near.distance[1] = 99u;
    near.most        = (unsigned)(_size / 3u);

    if (near.most < 1u)
    {
        near.most = 1u;
    }

    if (near.most > D_CFG_DESC_SUGGEST_DISTANCE)
    {
        near.most = D_CFG_DESC_SUGGEST_DISTANCE;
    }

    for (l = 0; l < _session->layer_count; ++l)
    {
        lexicon = _session->layers[l];

        for (i = 0; i < lexicon->item_count; ++i)
        {
            if ( (lexicon->items[i].words == 1u) &&
                 !lexicon->dead[lexicon->items[i].entry] )
            {
                d_internal_desc_consider(&near, _word, _size,
                                         lexicon->items[i].key);
            }
        }

        // a source's words, as it stands: its lemmas of one word
        for (i = 0; (lexicon->source != NULL) &&
                    (lexicon->source->entry != NULL) &&
                    ( (entry = lexicon->source->entry(
                                   lexicon->source->context, i)) != NULL );
             ++i)
        {
            if ( (entry->lemma != NULL) &&
                 (strchr(entry->lemma, ' ') == NULL) )
            {
                d_internal_desc_consider(&near, _word, _size, entry->lemma);
            }
        }
    }

    for (i = 0; i < _session->grammar.elem_count; ++i)
    {
        if (_session->grammar.elems[i].type == D_DESC_ELEM_LIT)
        {
            d_internal_desc_consider(
                &near, _word, _size,
                d_desc_symbol_text(_session,
                                   _session->grammar.elems[i].symbol));
        }
    }

    return near.n;
}

// the first word no lexicon had, anywhere in a term
static const struct dj_desc_term*
d_internal_desc_first_new(
    const struct dj_desc_term* _term
)
{
    const struct dj_desc_term*   found;
    size_t                       i;

    if (_term == NULL)
    {
        return NULL;
    }

    if ( (_term->kind == D_DESC_TERM_SYMBOL) &&
         (_term->flags & D_DESC_TERM_FLAG_NEW) )
    {
        return _term;
    }

    if (_term->kind == D_DESC_TERM_LIST)
    {
        for (i = 0; i < _term->count; ++i)
        {
            found = d_internal_desc_first_new(_term->items[i]);

            if (found != NULL)
            {
                return found;
            }
        }
    }

    return NULL;
}

static int d_internal_desc_read(struct dj_desc* _session,
                                const char* _text, size_t _size,
                                struct dj_desc_report* _report,
                                int _suggest);

/*
d_internal_desc_join_ways
  Joins another way's readings to a report (L30 B): a meaning it has
already counts once; the rest go in by cost, best first, the worst
falling off past D_CFG_DESC_READINGS. A report with none takes the other
whole; the evidence is the best reading's.
*/
static void
d_internal_desc_join_ways(
    struct dj_desc_report*         _into,
    const struct dj_desc_report*   _from
)
{
    uint32_t size = _into->size;
    size_t   i;
    size_t   k;
    size_t   n;

    if (_into->count == 0u)
    {
        *_into      = *_from;
        _into->size = size;

        return;
    }

    // how the sentence was written is the first reading's, once ranked
    _into->found = (uint16_t)(_into->found + (_from->found - _from->count));

    for (i = 0; i < _from->count; ++i)
    {
        for (k = 0; (k < _into->count) &&
                    !d_desc_term_equal(_into->readings[k].meaning,
                                       _from->readings[i].meaning); ++k)
        {
        }

        if (k < _into->count)
        {
            continue;
        }

        ++_into->found;

        for (k = _into->count;
             (k > 0u) && (D_INTERNAL_DESC_COST(&_into->readings[k - 1u]) >
                          D_INTERNAL_DESC_COST(&_from->readings[i])); --k)
        {
        }

        if (k >= (size_t)D_CFG_DESC_READINGS)
        {
            continue;
        }

        n = (_into->count < (size_t)D_CFG_DESC_READINGS)
                ? _into->count : (size_t)D_CFG_DESC_READINGS - 1u;
        memmove(&_into->readings[k + 1u], &_into->readings[k],
                (n - k) * sizeof(_into->readings[0]));
        _into->readings[k] = _from->readings[i];
        _into->count       = (uint16_t)(n + 1u);
    }

    return;
}

/*
d_internal_desc_other_ways
  A sentence with contractions read more than one way ("it's": it is or it
has) is read every other way, the first D_CFG_DESC_CONTRACTIONS of them
each way, and what each way reads joins the report
(d_internal_desc_join_ways): the grammar chooses. A way costs as many as
the places of the ways it takes (the language lists the commoner first), so
where two ways read, the commoner is the better reading, not an ambiguity
("what's on top?" is what is, not what has). Returns the report's status.
*/
static int
d_internal_desc_other_ways(
    struct dj_desc*          _session,
    const char*              _text,
    size_t                   _size,
    struct dj_desc_report*   _report,
    int                      _status
)
{
    struct dj_desc_report other;
    struct dj_desc_token*   tokens;
    uint8_t                 ways[D_CFG_DESC_CONTRACTIONS + 1];
    size_t                  seen   = _session->ambiguous;
    size_t                  combos = 1;
    size_t                  count;
    size_t                  c;
    size_t                  k;
    size_t                  rest;
    unsigned                cost;

    seen = (seen < (size_t)D_CFG_DESC_CONTRACTIONS)
               ? seen : (size_t)D_CFG_DESC_CONTRACTIONS;

    for (k = 0; k < seen; ++k)
    {
        ways[k]  = _session->ways[k];
        combos  *= ways[k];
    }

    tokens = (struct dj_desc_token*)d_desc_arena_get(
                 _session->scratch,
                 sizeof(*tokens) * (D_CFG_DESC_TOKENS + 1u));

    for (c = 1; (c < combos) && (tokens != NULL); ++c)
    {
        for (k = 0, rest = c, cost = 0; k < seen; ++k)
        {
            _session->way[k]  = (uint8_t)(rest % ways[k]);
            cost             += _session->way[k];
            rest             /= ways[k];
        }

        count = d_desc_tokenize(_session, _text, _size, tokens,
                                D_CFG_DESC_TOKENS);

        if ( (count == 0u) || (count > D_CFG_DESC_TOKENS) )
        {
            continue;
        }

        // its mark, as the first way's was, is not read
        count -= (_report->seen.mark != 0u) &&
                 (tokens[count - 1u].kind == D_DESC_TOKEN_PUNCT);

        memset(&other, 0, sizeof(other));
        other.size      = _report->size;
        other.seen.mark = _report->seen.mark;

        if (d_internal_desc_read_tokens(_session, tokens, count, &other,
                                        0) == D_DESC_OK)
        {
            for (k = 0; k < other.count; ++k)
            {
                other.readings[k].penalty =
                    (uint16_t)(other.readings[k].penalty + cost);
            }

            d_internal_desc_join_ways(_report, &other);
            _status = D_DESC_OK;
        }
    }

    memset(_session->way, 0, sizeof(_session->way));

    return _status;
}

// how much of a receiver's domain a domain names, when the receiver's is
// within it - the domain itself, or a part of it: "container.stack" is
// within "container" - and 0 when it is not
static size_t
d_internal_desc_within(
    const char* _receiver,
    const char* _domain
)
{
    size_t n = strlen(_domain);

    return ( (n != 0u) && (strncmp(_receiver, _domain, n) == 0) &&
             ( (_receiver[n] == '\0') || (_receiver[n] == '.') ) ) ? n : 0u;
}

// the sense a word with senses in other domains has in a domain: the
// nearest domain's that the domain is within, or the word's own
static uint32_t
d_internal_desc_sense_in(
    struct dj_desc*                _session,
    const struct dj_desc_term*     _word,
    const char*                    _domain
)
{
    uint32_t sense = _word->symbol;
    size_t   most  = 0;
    size_t   n;
    size_t   i;

    for (i = 0; (_domain != NULL) && (i + 1u < _word->count); i += 2u)
    {
        n = d_internal_desc_within(
                _domain, d_desc_symbol_text(_session,
                                            _word->items[i]->symbol));

        if (n > most)
        {
            most  = n;
            sense = _word->items[i + 1u]->symbol;
        }
    }

    return sense;
}

// a term as a domain takes it: copied where a word in it has senses, and
// itself where none does; NULL with *_spent set when the scratch is spent
static const struct dj_desc_term*
d_internal_desc_scope_term(
    struct dj_desc*                _session,
    const struct dj_desc_term*     _term,
    const char*                    _domain,
    int*                           _spent
)
{
    struct dj_desc_term*          copy;
    const struct dj_desc_term**   items = NULL;
    const struct dj_desc_term*    item;
    size_t                        i;
    size_t                        j;

    if ( (_term == NULL) ||
         ( !(_term->flags & D_DESC_TERM_FLAG_SENSES) &&
           (_term->kind != D_DESC_TERM_LIST) ) )
    {
        return _term;
    }

    for (i = 0; (_term->kind == D_DESC_TERM_LIST) && (i < _term->count); ++i)
    {
        item = d_internal_desc_scope_term(_session, _term->items[i], _domain,
                                          _spent);

        if ( (item != _term->items[i]) && (items == NULL) && !*_spent )
        {
            items = (const struct dj_desc_term**)d_desc_arena_get(
                        _session->scratch, sizeof(*items) * _term->count);
            *_spent = (items == NULL);

            for (j = 0; (items != NULL) && (j < i); ++j)
            {
                items[j] = _term->items[j];
            }
        }

        if (*_spent)
        {
            return NULL;
        }

        if (items != NULL)
        {
            items[i] = item;
        }
    }

    if ( (items == NULL) && !(_term->flags & D_DESC_TERM_FLAG_SENSES) )
    {
        return _term;
    }

    copy    = d_desc_term_new(_session->scratch, _term->kind);
    *_spent = (copy == NULL);

    if (copy == NULL)
    {
        return NULL;
    }

    *copy = *_term;

    if (_term->flags & D_DESC_TERM_FLAG_SENSES)
    {
        copy->symbol = d_internal_desc_sense_in(_session, _term, _domain);
        copy->flags  = (uint8_t)(copy->flags & ~D_DESC_TERM_FLAG_SENSES);
        copy->items  = NULL;
        copy->count  = 0;
    }
    else
    {
        copy->items = items;
    }

    return copy;
}

/*
d_desc_scope_meaning
  A meaning as a receiver of a domain takes it (L21 A): each word with
senses in other domains in the sense of the nearest domain the receiver's
is within, or in its own; the meaning itself when it holds no senses.
NULL when the scratch is spent.
*/
const struct dj_desc_term*
d_desc_scope_meaning(
    struct dj_desc*                _session,
    const struct dj_desc_term*     _meaning,
    const char*                    _domain
)
{
    const struct dj_desc_term* scoped;
    int                        spent = 0;

    if (_session == NULL)
    {
        return NULL;
    }

    scoped = d_internal_desc_scope_term(_session, _meaning, _domain, &spent);

    return spent ? NULL : scoped;
}

// a receiver's operation, given the meaning as its domain takes it
static int
d_internal_desc_accept(
    struct dj_desc*                  _session,
    const struct dj_desc_receiver*   _receiver,
    const struct dj_desc_term*       _meaning,
    int                              _dry,
    struct dj_desc_reply*            _reply
)
{
    const struct dj_desc_term* meaning;

    meaning = d_desc_scope_meaning(_session, _meaning, _receiver->domain);

    if ( (meaning == NULL) && (_meaning != NULL) )
    {
        return D_DESC_NO_MEMORY;
    }

    return _receiver->accept(_receiver->context, _session, meaning, _dry,
                             _reply);
}

/*
d_internal_desc_dry_runs
  d_desc_offer's dry runs: the readings, best first, while they are as
good as the best - of its cost and rank - each as the receiver's domain
takes it. One the tie's rules set aside is offered only when the session's
ties say so. Two readings never become one in a domain: a word's senses
are of one lexeme, and two lexemes of one word differ in more than sense
(d_desc_spot). Returns how many the receiver would accept, the first of
them in *_best, and the first it refuses, with its reply, in *_refused and
*_refusal.
*/
static size_t
d_internal_desc_dry_runs(
    struct dj_desc*                  _session,
    const struct dj_desc_receiver*   _receiver,
    const struct dj_desc_report*     _report,
    size_t*                          _best,
    long*                            _refused,
    struct dj_desc_reply*            _refusal
)
{
    struct dj_desc_reply   trial;
    size_t                 accepted = 0;
    size_t                 i;
    int                    r;

    for (i = 0; i < _report->count; ++i)
    {
        if ( (_report->readings[i].rank != 0u) &&
             (_session->ties.offer == 0u) )
        {
            continue;
        }

        if ( (accepted != 0u) &&
             ( (D_INTERNAL_DESC_COST(&_report->readings[i]) >
                D_INTERNAL_DESC_COST(&_report->readings[*_best])) ||
               (_report->readings[i].rank > _report->readings[*_best].rank) ) )
        {
            break;
        }

        memset(&trial, 0, sizeof(trial));
        r = d_internal_desc_accept(_session, _receiver,
                                   _report->readings[i].meaning, 1, &trial);

        if (r == D_DESC_OK)
        {
            *_best = (accepted++ == 0u) ? i : *_best;
        }
        else if ( (r == D_DESC_REFUSED) && (*_refused < 0) )
        {
            *_refused = (long)i;
            *_refusal = trial;
        }
    }

    return accepted;
}

/*
d_internal_desc_retry
  Reads a sentence with one span replaced by a word, in a scratch of its
own, so the report being written keeps its readings. The new sentence is
left in _out. Without a receiver, returns 2 when it reads. With one,
returns 2 when the receiver would accept a reading, and 1 when it would
only refuse one that has no new word left in it: the sentence is then
understood, and only cannot be done now (pop 2 numbers, from a stack of
one), which still makes it the sentence meant. Otherwise returns 0.
*/
static int
d_internal_desc_retry(
    struct dj_desc*                  _session,
    const char*                      _text,
    size_t                           _size,
    size_t                           _start,
    size_t                           _span,
    const char*                      _word,
    const struct dj_desc_receiver*   _receiver,
    char*                            _out,
    size_t                           _capacity
)
{
    const char*             saved_text = _session->text;
    size_t                  saved_size = _session->size;
    struct dj_desc_report   report;
    struct dj_desc_reply    reply;
    size_t                  word = strlen(_word);
    size_t                  i;
    int                     status;
    int                     ok = 0;

    // a trial reading is never another's: its own suggests nothing
    if ( (_start + _span > _size) || (_session->scratch == &_session->trial) )
    {
        return 0;
    }

    if ( (_start + word + (_size - _start - _span) + 1u) > _capacity )
    {
        return 0;
    }

    memcpy(_out, _text, _start);
    memcpy(_out + _start, _word, word);
    memcpy(_out + _start + word, _text + _start + _span,
           _size - _start - _span);
    _out[_start + word + _size - _start - _span] = '\0';

    d_arena_trim(&_session->trial);
    _session->scratch = &_session->trial;

    if (d_internal_desc_read(_session, _out, strlen(_out), &report, 0) ==
        D_DESC_OK)
    {
        ok = (_receiver == NULL) ? 2 : 0;

        for (i = 0; (i < report.count) && (ok < 2); ++i)
        {
            memset(&reply, 0, sizeof(reply));
            status = d_internal_desc_accept(_session, _receiver,
                                            report.readings[i].meaning, 1,
                                            &reply);

            if (status == D_DESC_OK)
            {
                ok = 2;
            }
            else if ( (status == D_DESC_REFUSED) &&
                      (d_internal_desc_first_new(
                           report.readings[i].meaning) == NULL) )
            {
                ok = 1;
            }
        }
    }

    d_arena_trim(&_session->trial);
    _session->scratch = &_session->reading;
    _session->text    = saved_text;
    _session->size    = saved_size;

    return ok;
}

/*
d_internal_desc_fillers
  The chart reader's second reading: when nothing read a sentence, it reads
it again without its filler words of one token, at no cost, and the report
says which it left out. Step 5's parser leaves them out as it reads, each at
a cost (DS6 A). Returns the report's status.
*/
static int
d_internal_desc_fillers(
    struct dj_desc*               _session,
    const struct dj_desc_token*   _tokens,
    size_t                        _count,
    struct dj_desc_report*        _report
)
{
    struct dj_desc_token    kept[D_CFG_DESC_TOKENS];
    struct dj_desc_report   again;
    struct dj_desc_chart    chart;
    const struct dj_desc_spot* spot;
    size_t                  trimmed = 0;
    size_t                  at;
    size_t                  i;
    size_t                  k;
    size_t                  n;

    if (d_desc_chart_open(_session, &chart, _tokens, _count) != 0)
    {
        return D_DESC_NO_READING;
    }

    for (i = 0, k = 0; i < _count; ++i)
    {
        spot = d_desc_spot(_session, &chart, i);

        for (n = 0; (n < spot->count) &&
                    ( (spot->lexemes[n].analysis.entry->category !=
                       D_DESC_CATEGORY_FILLER) ||
                      (spot->lexemes[n].analysis.words != 1u) ); ++n)
        {
        }

        if (n == spot->count)
        {
            kept[k++] = _tokens[i];

            continue;
        }

        at = strlen(_report->ignored);
        snprintf(_report->ignored + at, sizeof(_report->ignored) - at,
                 "%s'%s'", (at != 0u) ? ", " : "", _tokens[i].text);
        ++trimmed;
    }

    if (trimmed == 0u)
    {
        return D_DESC_NO_READING;
    }

    again            = *_report;
    again.found      = 0;
    again.count      = 0;
    again.message[0] = '\0';

    if (d_internal_desc_read_tokens(_session, kept, k, &again, 1) ==
        D_DESC_OK)
    {
        *_report = again;

        return D_DESC_OK;
    }

    _report->ignored[0] = '\0';

    return D_DESC_NO_READING;
}

#if D_CFG_DESC_SUGGEST
// a word not known, or where reading stopped, replaced by a near one: the
// first such sentence that reads is the report's suggestion
static void
d_internal_desc_suggest(
    struct dj_desc*               _session,
    const char*                   _text,
    size_t                        _size,
    const struct dj_desc_token*   _tokens,
    size_t                        _count,
    struct dj_desc_report*        _report
)
{
    struct dj_desc_token   targets[3];
    struct dj_desc_chart   chart;
    const char*            near[2];
    char                   retried[D_DESC_REPORT_TEXT];
    size_t                 t = 0;
    size_t                 i;
    size_t                 k;
    size_t                 n;

    if (d_desc_chart_open(_session, &chart, _tokens, _count) == 0)
    {
        for (i = 0; (i < _count) && (t < 3u); ++i)
        {
            if ( (_tokens[i].kind == D_DESC_TOKEN_WORD) &&
                 ( !d_desc_spot(_session, &chart, i)->known ||
                   (_tokens[i].start == _report->stop) ) )
            {
                targets[t++] = _tokens[i];
            }
        }
    }

    for (i = 0; (i < t) && (_report->suggestion[0] == '\0'); ++i)
    {
        n = d_internal_desc_nearest(_session, targets[i].text,
                                    targets[i].length, near, 2);

        for (k = 0; k < n; ++k)
        {
            if (d_internal_desc_retry(_session, _text, _size,
                                      targets[i].start, targets[i].size,
                                      near[k], NULL, retried,
                                      sizeof(retried)))
            {
                snprintf(_report->suggestion, sizeof(_report->suggestion),
                         "%s", retried);

                break;
            }
        }
    }

    return;
}
#endif

/*
d_internal_desc_ranked
  Readings of one cost ranked by the session's ties; how the sentence was
written, as the first reads it; and, as step 5's parser read it, the words
the first left out.
*/
static void
d_internal_desc_ranked(
    struct dj_desc*          _session,
    struct dj_desc_report*   _report
)
{
    const struct dj_desc_seen*   kept;
    uint8_t                      mark = _report->seen.mark;

    d_desc_rank_readings(_session, _report);

    if (_report->readings[0].seen != NULL)
    {
        _report->seen      = *_report->readings[0].seen;
        _report->seen.mark = mark;
    }

    if (_session->read_with == D_DESC_READER_GLR)
    {
        kept = (const struct dj_desc_seen*)_report->readings[0].seen;
        (void)snprintf(_report->ignored, sizeof(_report->ignored), "%s",
                       ( (kept != NULL) && (kept->ignored != NULL) )
                           ? kept->ignored : "");
    }

    return;
}

static int
d_internal_desc_read(
    struct dj_desc*          _session,
    const char*              _text,
    size_t                   _size,
    struct dj_desc_report*   _report,
    int                      _suggest
)
{
    struct dj_desc_token*   tokens = _session->tokens;
    size_t                  count;
    int                     status;

    memset(_report, 0, sizeof(*_report));
    _report->size  = (uint32_t)_size;
    _session->text = _text;
    _session->size = _size;

    count = d_desc_tokenize(_session, _text, _size, tokens,
                            D_CFG_DESC_TOKENS);

    if (count > D_CFG_DESC_TOKENS)
    {
        _report->status = D_DESC_TOO_LONG;

        return _report->status;
    }

    // the sentence's mark is not read, only remembered
    if ( (count != 0u) && (tokens[count - 1u].kind == D_DESC_TOKEN_PUNCT) &&
         (tokens[count - 1u].length == 1u) &&
         (strchr(".?!", tokens[count - 1u].text[0]) != NULL) )
    {
        _report->seen.mark = (uint8_t)tokens[count - 1u].text[0];
        --count;
    }

    // a trial reading's report says nothing of why it did not read
    status = d_internal_desc_read_tokens(_session, tokens, count, _report,
                                         _session->scratch !=
                                             &_session->trial);

    // a contraction read more than one way: every way, the grammar choosing
    if (_session->ambiguous != 0u)
    {
        status          = d_internal_desc_other_ways(_session, _text, _size,
                                                     _report, status);
        _report->status = status;
    }

    if ( (status == D_DESC_NO_READING) &&
         (_session->read_with == D_DESC_READER_CHART) )
    {
        status = d_internal_desc_fillers(_session, tokens, count, _report);
    }

#if D_CFG_DESC_SUGGEST
    if ( (status == D_DESC_NO_READING) && _suggest )
    {
        d_internal_desc_suggest(_session, _text, _size, tokens, count,
                                _report);
    }
#else
    (void)_suggest;
#endif

    if ( (status == D_DESC_OK) && (_report->count != 0u) )
    {
        d_internal_desc_ranked(_session, _report);
    }

    _report->status = status;

    return status;
}

int
d_desc_read(
    struct dj_desc*          _session,
    const char*              _text,
    size_t                   _size,
    struct dj_desc_report*   _report
)
{
    char* copy;
    int   status;

    if ( (_session == NULL) || (_text == NULL) || (_report == NULL) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    // a reading's terms last until the next reading, and so does the copy
    // of its text they are read from and d_desc_source quotes
    d_arena_trim(&_session->reading);
    copy = d_desc_arena_text(&_session->reading, _text, _size);

    if (copy == NULL)
    {
        memset(_report, 0, sizeof(*_report));
        _report->status = D_DESC_BUDGET;

        return D_DESC_BUDGET;
    }

    status = d_internal_desc_read(_session, copy, _size, _report, 1);

    // how the sentence was written, for a reply that echoes the
    // conversation; and the first reading said back, if it saw past a slip
    if (status == D_DESC_OK)
    {
        d_desc_evidence_fold(&_session->heard, &_report->seen);
        (void)d_desc_read_as(_session, _report, 0u, _report->read_as,
                             sizeof(_report->read_as));
    }

    return status;
}

size_t
d_desc_read_as(
    struct dj_desc*                 _session,
    const struct dj_desc_report*    _report,
    size_t                          _reading,
    char*                           _out,
    size_t                          _capacity
)
{
    const struct dj_desc_reading*   r;
    struct dj_desc_report           again;
    struct dj_desc_style            style;
    char                            said[D_DESC_REPORT_TEXT];
    const char*                     saved_text;
    size_t                          saved_size;
    size_t                          n;
    int                             cheaper;

    if ( (_out == NULL) || (_capacity == 0u) )
    {
        return 0;
    }

    _out[0] = '\0';

    // nothing to say back of a reading at no cost, nor inside a trial
    if ( (_session == NULL) || (_report == NULL) ||
         (_reading >= _report->count) ||
         (_report->readings[_reading].penalty == 0u) ||
         (_session->scratch == &_session->trial) )
    {
        return 0;
    }

    r = &_report->readings[_reading];
    d_desc_style_default(_session, &style);
    d_desc_style_echo(&style, r->seen);
    n = d_desc_say(_session, r->meaning, &style, said, sizeof(said));

    if ( (n == 0u) || (n >= sizeof(said)) )
    {
        return 0;
    }

    // what it would be written as, read apart: its terms go to the trial
    // scratch, so the report's last until the session's next reading
    saved_text        = _session->text;
    saved_size        = _session->size;
    d_arena_trim(&_session->trial);
    _session->scratch = &_session->trial;
    cheaper           = (d_internal_desc_read(_session, said, n, &again, 0) ==
                         D_DESC_OK) &&
                        (again.count != 0u) &&
                        d_desc_term_equal(again.readings[0].meaning,
                                          r->meaning) &&
                        (again.readings[0].penalty < r->penalty);
    d_arena_trim(&_session->trial);
    _session->scratch = &_session->reading;
    _session->text    = saved_text;
    _session->size    = saved_size;

    if (!cheaper)
    {
        return 0;
    }

    d_desc_message_fill(_session, D_DESC_MESSAGE_READ_AS, said, n, _out,
                        _capacity);

    return strlen(_out);
}

const struct dj_desc_evidence*
d_desc_heard(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? &_session->heard : NULL;
}

int
d_desc_set_reader(
    struct dj_desc*   _session,
    unsigned          _reader
)
{
    // the chart reader reads no grammar whose category begins with itself
    if ( (_session == NULL) ||
         ( (_reader != D_DESC_READER_CHART) &&
           (_reader != D_DESC_READER_GLR) ) ||
         ( (_reader == D_DESC_READER_CHART) &&
           (_session->grammar.left != 0u) ) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    _session->reader    = (uint8_t)_reader;
    _session->read_with = (uint8_t)_reader;

    return D_DESC_OK;
}

unsigned
d_desc_reader(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? _session->read_with : D_DESC_READER_CHART;
}


size_t
d_desc_source(
    const struct dj_desc*        _session,
    const struct dj_desc_term*   _term,
    char*                        _out,
    size_t                       _capacity
)
{
    size_t size;

    if ( (_session == NULL) || (_term == NULL) || (_out == NULL) ||
         (_capacity == 0u) )
    {
        return 0;
    }

    _out[0] = '\0';

    if ( (_session->text == NULL) || (_term->size == 0u) ||
         ((size_t)_term->start + _term->size > _session->size) )
    {
        return 0;
    }

    size = (_term->size < _capacity) ? _term->size : _capacity - 1u;
    memcpy(_out, _session->text + _term->start, size);
    _out[size] = '\0';

    return _term->size;
}


//==============================================================================
// 4.  OFFERING
//==============================================================================

int
d_desc_offer(
    struct dj_desc*                  _session,
    const char*                      _text,
    size_t                           _size,
    const struct dj_desc_receiver*   _receiver,
    struct dj_desc_report*           _report,
    struct dj_desc_reply*            _reply
)
{
    struct dj_desc_reply         refusal;
    const struct dj_desc_term*   unknown;
    const char*                  near[2];
    char                         retried[D_DESC_REPORT_TEXT];
    size_t                       i;
    size_t                       k;
    size_t                       n;
    size_t                       best     = 0;
    size_t                       accepted = 0;
    long                         refused  = -1;
    int                          r;
    int                          graded;

    if ( (_session == NULL) || (_receiver == NULL) || (_report == NULL) ||
         (_reply == NULL) || (_receiver->accept == NULL) )
    {
        // the report says so too, where there is one to say it
        if (_report != NULL)
        {
            _report->status = D_DESC_BAD_ARGUMENT;
            d_desc_message_fill(_session, D_DESC_MESSAGE_NO_RECEIVER,
                                NULL, 0, _report->message,
                                sizeof(_report->message));
        }

        return D_DESC_BAD_ARGUMENT;
    }

    memset(_reply, 0, sizeof(*_reply));
    memset(&refusal, 0, sizeof(refusal));

    if (_report->status != D_DESC_OK)
    {
        return _report->status;
    }

    accepted = d_internal_desc_dry_runs(_session, _receiver, _report, &best,
                                        &refused, &refusal);

    if (accepted == 1u)
    {
        // the reading taken said back, before it is acted on (L22 A)
        (void)d_desc_read_as(_session, _report, best, _report->read_as,
                             sizeof(_report->read_as));

        _report->status = d_internal_desc_accept(
                              _session, _receiver,
                              _report->readings[best].meaning, 0, _reply);

        // a receiver may still refuse as it acts (what it acted on failed):
        // its why is the report's message, as for a refusal in a dry run
        if (_report->status != D_DESC_OK)
        {
            snprintf(_report->message, sizeof(_report->message), "%s",
                     (_reply->why[0] != '\0')
                         ? _reply->why
                         : d_desc_message(_session,
                                          D_DESC_MESSAGE_COULD_NOT));
        }

        return _report->status;
    }

    if (accepted > 1u)
    {
        {
            char count[24];

            snprintf(count, sizeof(count), "%lu", (unsigned long)accepted);
            d_desc_message_fill(_session, D_DESC_MESSAGE_AMBIGUOUS, count,
                                strlen(count), _report->message,
                                sizeof(_report->message));
        }
        _report->status = D_DESC_AMBIGUOUS;

        return _report->status;
    }

    if (refused < 0)
    {
        d_desc_message_fill(_session, D_DESC_MESSAGE_NOT_FOR,
                            (_receiver->name != NULL)   ? _receiver->name
                                                        : "receiver",
                              (_receiver->name != NULL)
                                  ? strlen(_receiver->name) : 8u,
                              _report->message, sizeof(_report->message));
        _report->status = D_DESC_NOT_MINE;

        return _report->status;
    }

    *_reply = refusal;
    snprintf(_report->message, sizeof(_report->message), "%s", refusal.why);
    _report->status = D_DESC_REFUSED;

#if D_CFG_DESC_SUGGEST
    // a word no lexicon had, replaced by a near one: one the receiver would
    // take first, else one it would understand and only refuse now
    unknown = d_internal_desc_first_new(_report->readings[refused].meaning);

    if ( (unknown != NULL) && (_text != NULL) && (unknown->size != 0u) )
    {
        char word[64];

        // as much of the word as fits, whole characters, lower-cased
        for (k = 0; k < unknown->size; k += i)
        {
            i = d_desc_char_at(_text + unknown->start, unknown->size, k,
                               NULL);

            if (k + i >= sizeof(word))
            {
                break;
            }
        }

        d_desc_fold(_text + unknown->start, k, word);
        word[k] = '\0';
        n = d_internal_desc_nearest(_session, word, k, near, 2);

        for (i = 0, graded = 0; (i < n) && (graded < 2); ++i)
        {
            r = d_internal_desc_retry(_session, _text, _size,
                                      unknown->start, unknown->size,
                                      near[i], _receiver, retried,
                                      sizeof(retried));

            if (r > graded)
            {
                graded = r;
                snprintf(_report->suggestion, sizeof(_report->suggestion),
                         "%s", retried);
            }
        }
    }
#else
    (void)unknown;
    (void)near;
    (void)retried;
    (void)graded;
    (void)k;
    (void)n;
#endif

    return _report->status;
}


//==============================================================================
// 5.  RUNNING A TEXT
//==============================================================================

static int
d_internal_desc_put_line(
    fn_desc_put   _put,
    void*         _context,
    const char*   _a,
    const char*   _b,
    const char*   _c
)
{
    char   line[D_DESC_REPORT_TEXT * 2];
    size_t size;
    size_t b = strlen(_b);
    size_t j;

    // a sentence put inside another ends with the outer's mark alone, and
    // no space of its own before it: "Did you mean: is it empty?"
    if ( (_c[0] != '\0') && (b != 0u) &&
         ((_b[b - 1u] == '.') || (_b[b - 1u] == '?') || (_b[b - 1u] == '!')) )
    {
        --b;

        while (b != 0u)
        {
            j = d_desc_char_before(_b, b);

            if (d_desc_space_at(_b, b, j, NULL) != b - j)
            {
                break;
            }

            b = j;
        }
    }

    size = (size_t)snprintf(line, sizeof(line), "%s%.*s%s", _a, (int)b, _b,
                            _c);

    return _put(_context, line, (size < sizeof(line)) ? size
                                                      : sizeof(line) - 1u);
}

/*
d_internal_desc_sentence_end
  Where the sentence beginning at _at ends: after its mark - a '.', '?' or
'!' that is not inside quotes or between two digits, and that ends the line
or has a space after it - or at the line's end.
*/
static size_t
d_internal_desc_sentence_end(
    const char* _text,
    size_t      _end,
    size_t      _at
)
{
    int quoted = 0;

    for (; _at < _end; ++_at)
    {
        if (_text[_at] == '"')
        {
            quoted = !quoted;

            continue;
        }

        if ( !quoted && (strchr(".?!", _text[_at]) != NULL) &&
             ( (_at + 1u >= _end) || (_text[_at + 1] == ' ') ||
               (_text[_at + 1] == '\t') ) )
        {
            return _at + 1u;
        }
    }

    return _end;
}

int
d_desc_converse(
    struct dj_desc*                  _session,
    const char*                      _text,
    size_t                           _size,
    const struct dj_desc_receiver*   _receiver,
    const struct dj_desc_style*      _style,
    fn_desc_put                      _put,
    void*                            _context
)
{
    struct dj_desc_report   report;
    struct dj_desc_reply    reply;
    struct dj_desc_style    style;
    char                    said[D_DESC_REPORT_TEXT * 2];
    size_t                  line;
    size_t                  end;
    size_t                  at;
    size_t                  stop;
    size_t                  i;
    int                     failed = 0;
    int                     status;

    if ( (_session == NULL) || (_text == NULL) || (_receiver == NULL) ||
         (_put == NULL) )
    {
        return -1;
    }

    for (line = 0; line < _size; line = end + 1u)
    {
        for (end = line; (end < _size) && (_text[end] != '\n'); ++end)
        {
        }

        for (at = line; (at < end) && ((_text[at] == ' ') ||
                                       (_text[at] == '\t')); ++at)
        {
        }

        if ( (at >= end) || (_text[at] == '#') )
        {
            continue;
        }

        for (; at < end; at = stop)
        {
            while ( (at < end) && ((_text[at] == ' ') || (_text[at] == '\t') ||
                                   (_text[at] == '\r')) )
            {
                ++at;
            }

            if (at >= end)
            {
                break;
            }

            stop   = d_internal_desc_sentence_end(_text, end, at);
            status = d_desc_read(_session, _text + at, stop - at, &report);

            if (status == D_DESC_OK)
            {
                status = d_desc_offer(_session, _text + at, stop - at,
                                      _receiver, &report, &reply);
            }

            if (status != D_DESC_OK)
            {
                ++failed;

                if (d_internal_desc_put_line(_put, _context, report.message,
                                             "", ""))
                {
                    return failed;
                }

                if ( (report.suggestion[0] != '\0') &&
                     d_internal_desc_put_line(
                         _put, _context,
                         d_desc_message(_session,
                                        D_DESC_MESSAGE_DID_YOU_MEAN),
                         report.suggestion,
                         d_desc_message(_session,
                                        D_DESC_MESSAGE_QUESTION)) )
                {
                    return failed;
                }

                continue;
            }

            if (_style != NULL)
            {
                style = *_style;
            }
            else
            {
                d_desc_style_default(_session, &style);
            }

            if (style.echo)
            {
                d_desc_style_echo(&style, &_session->heard);
            }

            // what was understood, where it saw past a slip (L22 A)
            if ( (report.read_as[0] != '\0') &&
                 d_internal_desc_put_line(_put, _context, report.read_as, "",
                                          "") )
            {
                return failed;
            }

            for (i = 0; i < reply.count; ++i)
            {
                if ( (d_desc_say(_session, reply.say[i], &style, said,
                                 sizeof(said)) != 0u) &&
                     d_internal_desc_put_line(_put, _context, said, "", "") )
                {
                    return failed;
                }
            }
        }
    }

    return failed;
}
