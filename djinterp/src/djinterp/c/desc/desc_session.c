/*******************************************************************************
* djinterp [desc]                                                 desc_session.c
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
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_session.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./desc_internal.h"                          // corresponding header
#include "../../../../inc/djinterp/c/desc/desc_lr.h"  // findings
// std
#include <ctype.h>   // toupper
#include <stdarg.h>  // va_list, va_start, va_arg, va_end
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <stdlib.h>  // calloc, free
#include <string.h>  // memcpy, memset, strchr, strlen, strcmp
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint16_t,
                                                       // uint32_t


//==============================================================================
// 0.  MESSAGES
//==============================================================================

/*
d_desc_message
  One of the engine's sentences, in the session's language; "" for one its pack
does not give, past D_DESC_MESSAGES, and with no session. Its line for the
address of the style the session replies in, where the language has one
(DS140 B): with no such style, the knob's address.
*/
const char*
d_desc_message(
    const struct dj_desc* _session,
    unsigned              _message
)
{
    // no session, no messages, or no such message
    if ( (_session == NULL)                      ||
         (_session->language->messages == NULL)  ||
         (_message >= D_DESC_MESSAGES) )
    {
        return "";
    }

    const char*        text = _session->language->messages[_message];
    const char* const* ways = _session->language->message_ways;
    const unsigned     address = (_session->replying != NULL)
                                     ? _session->replying->address
                                     : (unsigned)D_CFG_DESC_STYLE_ADDRESS;

    // the reply's address's own line, where the language has one
    if ( (ways != NULL)                &&
         (address < D_DESC_ADDRESSES)  &&
         (ways[address * D_DESC_MESSAGES +
               _message] != NULL) )
    {
        text = ways[address * D_DESC_MESSAGES + _message];
    }

    return (text != NULL) ? text : "";
}

/*
d_desc_replying
  The style the session replies in now, set by d_desc_internal_converse.
*/
const struct dj_desc_style*
d_desc_replying(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? _session->replying : NULL;
}

/**
 * @brief Writes _text at *_at a whole character at a time while one fits, a
 *        byte that is not UTF-8 as U+FFFD.
 *
 * @param[out]    _out       the buffer; one byte is kept for the NUL, which is
 *                           not written here.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes written so far.
 * @param[in]     _text      the text.
 * @param[in]     _size      its size in bytes.
 * @return 1 when all of it fit, 0 once a character did not.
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
    const char*       piece = NULL;
    uint32_t          code = 0;
    size_t            i    = 0;
    size_t            n = 0u;
    size_t            m = 0u;

    // each character of the word, quoted
    while (i < _size)
    {
        n     = d_desc_internal_char_at(_text,
                                        _size,
                                        i,
                                        &code);
        piece = ( (n == 1u) &&
                  (code == D_DESC_NOT_UTF8) )
                    ? replacement : _text + i;
        m     = (piece == replacement) ? sizeof(replacement) - 1u : n;

        // no room for it
        if (*_at + m >= _capacity)
        {
            return 0;
        }

        memcpy(_out + *_at,
               piece,
               m);
        *_at += m;
        i    += n;
    }

    return 1;
}

/*
d_desc_message_fill
  A sentence with its %s, or its %lu, filled by _word: the pack's text is data,
so it is filled here rather than given to printf as a format. What does not fit
is left out a whole character at a time, and a byte of _word that is not UTF-8
is written U+FFFD, so the sentence is always UTF-8. A buffer of 0 bytes is not
written.
*/
void
d_desc_message_fill(
    const struct dj_desc* _session,
    unsigned              _message,
    const char*           _word,
    size_t                _word_size,
    char*                 _out,
    size_t                _capacity
)
{
    const char* text = d_desc_message(_session,
                                      _message);
    size_t      left = strlen(text);
    size_t      at   = 0;
    int         room = 1;

    // a buffer of no bytes is not written
    if (_capacity == 0u)
    {
        return;
    }

    // the sentence, while there is room
    while ( (left != 0u) &&
            (room) )
    {
        size_t skip = (strncmp(text,
                               "%s",
                               2) == 0) ? 2u
                    : (strncmp(text,
                               "%lu",
                               3) == 0) ? 3u : 0u;

        // a %s or %lu: the word, quoted
        if (skip != 0u)
        {
            room = ( (_word == NULL) ||
                     (d_internal_desc_quote(_out,
                                            _capacity,
                                            &at,
                                            _word,
                                            _word_size)) );
        }
        else
        {
            skip = d_desc_internal_char_at(text,
                                           left,
                                           0,
                                           NULL);
            room = d_internal_desc_quote(_out,
                                         _capacity,
                                         &at,
                                         text,
                                         skip);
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

/**
 * @brief Prepares an arena a reading allocates from: djinterp's, whose regions
 *        together hold at most D_CFG_DESC_BUDGET bytes (0, no bound); a request
 *        past them gives `NULL`, and the reading stops with D_DESC_BUDGET.
 *
 * @param[out] _arena  the arena.
 * @return the arena's status, D_MEM_OK when made.
 */
static enum dj_mem_status
d_internal_desc_budgeted(
    struct dj_arena* _arena
)
{
    struct dj_arena_config config = d_arena_config_default();

    config.max_bytes = (dj_mem_size)D_CFG_DESC_BUDGET;

    return d_arena_init(_arena,
                        &config);
}

/**
 * @brief A pack's lines joined into one text, each ended by a newline, in an
 *        arena.
 *
 * @param[in,out] _arena  the arena.
 * @param[in]     _lines  the lines, `NULL` after the last; `NULL` is none.
 * @param[out]    _size   the text's size in bytes.
 * @return the text, or `NULL` for no lines or a spent arena.
 */
static const char*
d_internal_desc_join(
    struct dj_arena*   _arena,
    const char* const* _lines,
    size_t*            _size
)
{
    size_t total = 0;
    size_t at    = 0;

    // no lines: no text
    if (_lines == NULL)
    {
        return NULL;
    }

    // the lines' length, a newline each
    for (size_t i = 0; _lines[i] != NULL; ++i)
    {
        total += strlen(_lines[i]) + 1u;
    }

    char* text = (char*)d_desc_internal_arena_get(_arena,
                                                  total + 1u);

    // no memory: no text
    if (text == NULL)
    {
        return NULL;
    }

    // each line, and its newline
    for (size_t i = 0; _lines[i] != NULL; ++i)
    {
        const size_t n = strlen(_lines[i]);
        memcpy(text + at,
               _lines[i],
               n);
        at += n;
        text[at++] = '\n';
    }

    text[at] = '\0';
    *_size   = at;

    return text;
}

/**
 * @brief A new session's ties, reader and asking, as the knobs say: the ties
 *        the build names (a chain it names wrongly is near alone), the GLR
 *        reader, and the asking of DS92 A, with no question held.
 *
 * @param[in,out] _session  the new session.
 */
static void
d_internal_desc_knobs(
    struct dj_desc* _session
)
{
    (void)d_desc_ties_default(&_session->ties);
    _session->reader       = (uint8_t)D_DESC_READER_GLR;
    _session->read_with    = _session->reader;
    _session->clarify      = (uint8_t)D_CFG_DESC_CLARIFY;
    _session->clarify_list = (uint8_t)D_CFG_DESC_CLARIFY_LIST;
    _session->fold         = (uint8_t)D_CFG_DESC_FOLD;
    _session->noun_is      = (uint8_t)D_CFG_DESC_NOUN_IS;
    _session->meant        = (uint8_t)D_CFG_DESC_MEANT;
    _session->check_all    = (uint8_t)D_CFG_DESC_CHECK_ALL;
    _session->lr_exact       = (uint8_t)D_CFG_DESC_LR_EXACT;
    _session->grammar_strict = (uint8_t)D_CFG_DESC_GRAMMAR_STRICT;
    _session->lr_budget      = (uint32_t)D_CFG_DESC_LR_BUDGET;
    _session->replying     = NULL;

    return;
}

/**
 * @brief Makes the symbols the engine knows a session's by: symbol 0, the empty
 *        name, so that no real name is 0; and what heads a clause with its gap
 *        filled, or with a part more (DS222 A).
 *
 * @param[in,out] _session  the session.
 */
static void
d_internal_desc_symbols(
    struct dj_desc* _session
)
{
    (void)d_desc_symbol(_session,
                        "",
                        0);
    _session->sym.fill = d_desc_symbol(_session,
                                       D_INTERNAL_DESC_FILL,
                                       sizeof(D_INTERNAL_DESC_FILL) - 1u);
    _session->sym.add  = d_desc_symbol(_session,
                                       D_INTERNAL_DESC_ADD,
                                       sizeof(D_INTERNAL_DESC_ADD) - 1u);

    return;
}

/*
d_desc_new
  A language with no layout is refused: the engine reads no features without
one. The session's names, its keep, its two budgeted scratches, its own lexicon
and its core's, the knobs' ties, reader and asking; symbol 0 the empty name, S
and Q its first two categories; then the language's core lexicon and grammar
loaded. Anything that fails frees what was made: `NULL`.
Long as it makes each of those parts in turn, with its check.
*/
struct dj_desc*
d_desc_new(
    const struct dj_desc_language* _language
)
{
    size_t size = 0u;
    char   why[256] = { 0 };

    // a pack says where its features sit; the engine reads none without
    if ( (_language == NULL) ||
         (_language->layout == NULL) )
    {
        return NULL;
    }

    struct dj_desc* session = (struct dj_desc*)calloc(1,
                                                      sizeof(*session));

    if (session == NULL)
    {
        return NULL;
    }

    session->object.meta = &dj_desc_session_meta;
    session->language    = _language;
    session->names       = d_text_intern_new();
    session->scratch  = &session->reading;
    (void)d_arena_init(&session->keep,
                       NULL);
    (void)d_internal_desc_budgeted(&session->reading);
    (void)d_internal_desc_budgeted(&session->trial);
    session->own  = d_desc_lexicon_new(_language,
                                       "own");
    session->core = d_desc_lexicon_new(_language,
                                       "core");
    // the knobs' ties, reader and asking
    d_internal_desc_knobs(session);

    if ( (session->names == NULL)  ||
         (session->own == NULL)    ||
         (session->core == NULL) )
    {
        d_desc_free(session);

        return NULL;
    }

    d_internal_desc_symbols(session);
    (void)d_desc_internal_grammar_category(session,
                                           "S",
                                           1);
    (void)d_desc_internal_grammar_category(session,
                                           "Q",
                                           1);
    session->grammar.sentence = 0;
    session->grammar.question = 1;

    const char* text = d_internal_desc_join(&session->keep,
                                            _language->lexicon,
                                            &size);

    if ( (text == NULL) ||
         (d_desc_lexicon_load(session->core,
                              text,
                              size,
                              why,
                              sizeof(why)) != 0) )
    {
        d_desc_free(session);

        return NULL;
    }

    session->layers[0]   = session->own;
    session->layers[1]   = session->core;
    session->layer_count = 2;

    text = d_internal_desc_join(&session->keep,
                                _language->grammar,
                                &size);

    if ( (text == NULL) ||
         (d_desc_internal_grammar_scoped(session,
                                         text,
                                         size,
                                         NULL,
                                         why,
                                         sizeof(why)) != 0) )
    {
        d_desc_free(session);

        return NULL;
    }

    session->core_text = text;
    session->core_size = size;

    return session;
}

/*
d_desc_free
  Its packs, its parsers and its sum's signature, the program's grammar texts,
its lexicons and grammar, its arenas and names, then the session. `NULL` is left
alone.
*/
void
d_desc_free(
    struct dj_desc* _session
)
{
    // nothing to free
    if (_session == NULL)
    {
        return;
    }

    d_desc_internal_packs_free(_session);
    d_desc_internal_parsers_free(_session);
    d_desc_internal_calc_free(_session);

    // each grammar text the session holds
    while (_session->text_count != 0u)
    {
        free(_session->texts[--_session->text_count].text);
    }

    free(_session->texts);
    free(_session->fold_text);
    d_desc_lexicon_free(_session->own);
    d_desc_lexicon_free(_session->core);
    free(_session->grammar.elems);
    free(_session->grammar.constructions);
    free(_session->grammar.expects);
    free(_session->grammar.expect_words);
    free(_session->grammar.adjuncts);
    free(_session->grammar.folds);
    free(_session->grammar.named);
    free(_session->grammar.lines);
    d_arena_release(&_session->keep);
    d_arena_release(&_session->reading);
    d_arena_release(&_session->trial);

    // the names, where they were made
    if (_session->names != NULL)
    {
        d_text_intern_free(_session->names);
    }

    free(_session);

    return;
}

/*
d_desc_language
  The session's language; `NULL` with no session.
*/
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

/**
 * @brief The lexicons a session reads through, in order: its own words; those
 *        it uses (d_desc_use), each above those used before it; its packs', by
 *        name; and its language's core. An entry of a higher layer hides one of
 *        a lower with its lemma and category, but a pack's hides none and none
 *        hides a pack's: each pack's sense is its domain's (L21 A,
 *        d_desc_internal_spot). The lookups its frames kept are dropped: a
 *        lexicon no longer used may be freed, and another made at its address,
 *        so the layers' stamp alone cannot tell them apart.
 *
 * @param[in,out] _session  the session: its layers and where its packs' begin;
 *                          its kept lookups emptied.
 */
static void
d_internal_desc_layers(
    struct dj_desc* _session
)
{
    size_t n = 0;

    memset(_session->seen,
           0,
           sizeof(_session->seen));
    _session->seen_stamp = 0u;

    _session->layers[n++] = _session->own;

    // the lexicons in use, the latest first
    for (size_t i = _session->use_count; i > 0u; --i)
    {
        _session->layers[n++] = _session->uses[i - 1u];
    }

    _session->pack_layer = n;

    // then each pack's
    for (size_t i = 0; i < _session->pack_count; ++i)
    {
        _session->layers[n++] =
            d_desc_internal_pack_lexicon(_session->packs[i]);
    }

    _session->layers[n++] = _session->core;
    _session->layer_count = n;

    return;
}

/**
 * @brief The session's grammar emptied for composing again: its constructions,
 *        elements, expect lines, adjunct lines, fold lines, categories and open
 *        categories gone, S and Q
 *        its first two categories again, as a new session's are.
 *
 * @param[in,out] _session  the session.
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
    g->adjunct_count     = 0;
    g->fold_count        = 0;
    g->category_count    = 0;
    g->texts             = 0;
    g->left              = 0;
    memset(&g->open,
           0,
           sizeof(g->open));
    (void)d_desc_internal_grammar_category(_session,
                                           "S",
                                           1);
    (void)d_desc_internal_grammar_category(_session,
                                           "Q",
                                           1);

    return;
}

/*
d_desc_internal_compose
  The grammar emptied (d_internal_desc_reset) and its digest forgotten, then the
core's text, the program's texts, and each pack's, by name, in its own scope:
the categories the core's and the program's grammars made, and its own; then
the folds a host added. The layers follow its packs. It answers the first text's
bad line, or 0.
*/
int
d_desc_internal_compose(
    struct dj_desc* _session,
    char*           _why,
    size_t          _why_capacity
)
{
    struct dj_desc_scope   scope = { 0 };
    size_t                 size = 0u;

    d_internal_desc_reset(_session);
    _session->digest = 0;
    int line = d_desc_internal_grammar_scoped(_session,
                                              _session->core_text,
                                              _session->core_size,
                                              NULL,
                                              _why,
                                              _why_capacity);

    // each grammar text, in turn, while each loads
    for (size_t i = 0;
         ( (line == 0) &&
           (i < _session->text_count) );
         ++i)
    {
        line = d_desc_internal_grammar_scoped(_session,
                                              _session->texts[i].text,
                                              _session->texts[i].size,
                                              NULL,
                                              _why,
                                              _why_capacity);
    }

    // each pack's, by name, in its own scope: the categories the core's and
    // the program's grammars made, and its own
    const size_t base = _session->grammar.category_count;

    // then each pack's grammar
    for (size_t i = 0;
         ( (line == 0) &&
           (i < _session->pack_count) );
         ++i)
    {
        const char* text = d_desc_internal_pack_grammar(_session->packs[i],
                                                        &size);
        line = d_desc_internal_pack_scope(_session,
                                          _session->packs[i],
                                          base,
                                          &scope,
                                          _why,
                                          _why_capacity);

        // a pack with a grammar
        if ( (line == 0) &&
             (text != NULL) )
        {
            line = d_desc_internal_grammar_scoped(_session,
                                                  text,
                                                  size,
                                                  &scope,
                                                  _why,
                                                  _why_capacity);
        }
    }

    // and the folds a host added (DS145 C)
    if ( (line == 0) &&
         (_session->fold_size != 0u) )
    {
        line = d_desc_internal_grammar_scoped(_session,
                                              _session->fold_text,
                                              _session->fold_size,
                                              NULL,
                                              _why,
                                              _why_capacity);
    }

    d_internal_desc_layers(_session);

    return line;
}

/*
d_desc_use
  A lexicon of the session's language, used once - a module made twice uses its
lexicon once - below the session's own words and above every layer used before.
Past D_CFG_DESC_LEXICONS layers: D_DESC_BAD_ARGUMENT.
*/
int
d_desc_use(
    struct dj_desc*               _session,
    const struct dj_desc_lexicon* _lexicon
)
{
    // a session, a lexicon of its language, and room for one more
    if ( (_session == NULL)                          ||
         (_lexicon == NULL)                          ||
         (_lexicon->language != _session->language)  ||
         (_session->layer_count >= D_CFG_DESC_LEXICONS) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    // used once: a module made twice uses its lexicon once
    for (size_t i = 0; i < _session->use_count; ++i)
    {
        // a lexicon in use already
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

/*
d_desc_unuse
  The lexicon taken out of those used, the rest kept in order; one not used:
D_DESC_BAD_ARGUMENT.
*/
int
d_desc_unuse(
    struct dj_desc*               _session,
    const struct dj_desc_lexicon* _lexicon
)
{
    // each lexicon in use, for this one
    for (size_t i = 0;
         ( (_session != NULL) &&
           (i < _session->use_count) );
         ++i)
    {
        // found: those after it move down
        if (_session->uses[i] == _lexicon)
        {
            for (size_t k = i + 1u; k < _session->use_count; ++k)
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

/*
d_desc_words
  The session's own lexicon, which a program adds words to; `NULL` with no
session.
*/
struct dj_desc_lexicon*
d_desc_words(
    struct dj_desc* _session
)
{
    return (_session != NULL) ? _session->own : NULL;
}

/**
 * @brief A grammar the program gives, kept to compose again and added where it
 *        goes: after the core's and the program's before it, before any pack's,
 *        so with packs held the session's grammar is composed again around it.
 *
 * @param[in,out] _session       the session.
 * @param[in]     _lines         the lines that made it, or `NULL`; they name
 *                               it, so the same lines are added once.
 * @param[in,out] _text          the text, a copy the session frees from now on,
 *                               also when it is refused.
 * @param[in]     _size          its size in bytes.
 * @param[out]    _why           why a line is refused.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0, the first bad line's number with why (the text then not kept), or
 *         -1 with no memory.
 */
static int
d_internal_desc_add_text(
    struct dj_desc*    _session,
    const char* const* _lines,
    char*              _text,
    size_t             _size,
    char*              _why,
    size_t             _why_capacity
)
{
    struct dj_desc_text*   grown = NULL;

    // the texts full: their room doubled
    if (_session->text_count == _session->text_capacity)
    {
        const size_t capacity = (_session->text_capacity == 0u)
                                    ? 4u : _session->text_capacity * 2u;
        grown    = (struct dj_desc_text*)realloc(_session->texts,
                                                 sizeof(*grown) * capacity);

        // no memory: the text freed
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
    const int line = (_session->pack_count == 0u)
                         ? d_desc_internal_grammar_scoped(_session,
                                                          _text,
                                                          _size,
                                                          NULL,
                                                          _why,
                                                          _why_capacity)
                         : d_desc_internal_compose(_session,
                                                   _why,
                                                   _why_capacity);

    // a text that does not load is taken back
    if (line != 0)
    {
        free(_session->texts[--_session->text_count].text);

        // with packs, the grammar composed again
        if (_session->pack_count != 0u)
        {
            (void)d_desc_internal_compose(_session,
                                          NULL,
                                          0u);
        }
    }

    return line;
}

/**
 * @brief A text just added refused where its lines make a conflict no line
 *        declares, as a pack's load refuses one (DS142 C): IELR(1) tables
 *        built, as its check builds them, their undeclared conflicts said,
 *        and the text taken back, the grammar composed again.
 *
 * @param[in,out] _session       the session: its last text.
 * @param[out]    _why           where to say them; may be `NULL`.
 * @param[in]     _why_capacity  _why's size in bytes.
 * @return 0 when there is none; -2 when there is, said.
 */
static int
d_internal_desc_grammar_strict(
    struct dj_desc* _session,
    char*           _why,
    size_t          _why_capacity
)
{
    struct dj_desc_lr* lr = NULL;

    // tables made, and none undeclared: taken
    if ( (d_desc_lr_build(_session,
                          D_DESC_LR_IELR,
                          &lr) != D_DESC_OK) ||
         (d_desc_internal_findings_say(_session,
                                       lr,
                                       1,
                                       _why,
                                       _why_capacity) == 0u) )
    {
        d_desc_lr_free(lr);

        return 0;
    }

    d_desc_lr_free(lr);
    free(_session->texts[--_session->text_count].text);
    (void)d_desc_internal_compose(_session,
                                  NULL,
                                  0u);

    return -2;
}

/*
d_desc_grammar
  The text copied, and added by d_internal_desc_add_text; where the session is
strict, refused for a conflict no line declares
(d_internal_desc_grammar_strict).
*/
int
d_desc_grammar(
    struct dj_desc* _session,
    const char*     _text,
    size_t          _size,
    char*           _why,
    size_t          _why_capacity
)
{
    // a session and a text
    if ( (_session == NULL) ||
         (_text == NULL) )
    {
        return -1;
    }

    char* copy = (char*)malloc(_size + 1u);

    // no memory for the copy
    if (copy == NULL)
    {
        return -1;
    }

    memcpy(copy,
           _text,
           _size);
    copy[_size] = '\0';

    const int line = d_internal_desc_add_text(_session,
                                              NULL,
                                              copy,
                                              _size,
                                              _why,
                                              _why_capacity);

    // taken, where the session takes a conflict no line declares; else
    // refused for one, saying it (DS142 C)
    return ( (line != 0) ||
             (_session->grammar_strict == 0u) )
               ? line
               : d_internal_desc_grammar_strict(_session,
                                                _why,
                                                _why_capacity);
}

/*
d_desc_grammar_lines
  The lines joined and added by d_internal_desc_add_text; the same lines again -
a module made twice - are added once. Past D_CFG_DESC_LEXICONS texts, or with no
memory: -1.
*/
int
d_desc_grammar_lines(
    struct dj_desc*    _session,
    const char* const* _lines,
    char*              _why,
    size_t             _why_capacity
)
{
    size_t size = 0;

    // a session and the lines
    if ( (_session == NULL) ||
         (_lines == NULL) )
    {
        return -1;
    }

    // the same lines once: a module made twice adds its grammar once
    for (size_t i = 0; i < _session->text_count; ++i)
    {
        // these lines loaded already
        if (_session->texts[i].lines == _lines)
        {
            return 0;
        }
    }

    // no room for another text
    if (_session->text_count >= D_CFG_DESC_LEXICONS)
    {
        return -1;
    }

    char* text = d_desc_internal_join_lines(_lines,
                                            &size);

    // no memory for the text
    if (text == NULL)
    {
        return -1;
    }

    return d_internal_desc_add_text(_session,
                                    _lines,
                                    text,
                                    size,
                                    _why,
                                    _why_capacity);
}

/*
d_desc_known
  Whether any of the session's layers has the word, as a form of any entry.
*/
int
d_desc_known(
    const struct dj_desc* _session,
    const char*           _text,
    size_t                _size
)
{
    struct dj_desc_analysis   some[1] = { 0 };

    // each lexicon, for the word
    for (size_t l = 0;
         ( (_session != NULL) &&
           (l < _session->layer_count) );
         ++l)
    {
        if (d_desc_lexicon_analyse(_session->layers[l],
                                   _text,
                                   _size,
                                   some,
                                   1) != 0u)
        {
            return 1;
        }
    }

    return 0;
}

/*
d_desc_word_of
  The entry d_desc_internal_find_word finds for the lemma, and its lemma; the
lemma itself where there is none.
*/
const char*
d_desc_word_of(
    const struct dj_desc* _session,
    const char*           _lemma,
    unsigned              _category
)
{
    const struct dj_desc_lexicon* lexicon = NULL;
    const struct dj_desc_entry*   entry   = NULL;

    // no session or no lemma: the lemma as it is
    if ( (_session == NULL) ||
         (_lemma == NULL) )
    {
        return _lemma;
    }

    entry = d_desc_internal_written_word(
                _session,
                d_desc_internal_find_word(_session,
                                          _lemma,
                                          _category,
                                          &lexicon),
                &lexicon);

    return (entry != NULL) ? entry->lemma : _lemma;
}

/*
d_desc_internal_written_word
  An entry flagged read is never written (DS148 A): the first other entry of
its category and sense, through the layers in order, not flagged read; the
entry itself where there is none, or for any other entry.
*/
const struct dj_desc_entry*
d_desc_internal_written_word(
    const struct dj_desc*          _session,
    const struct dj_desc_entry*    _entry,
    const struct dj_desc_lexicon** _lexicon
)
{
    const struct dj_desc_entry* other = NULL;

    // no entry, or one that is written
    if ( (_entry == NULL) ||
         ((_entry->flags & D_DESC_FLAG_READ) == 0u) )
    {
        return _entry;
    }

    const char* const sense = (_entry->sense != NULL) ? _entry->sense
                                                      : _entry->lemma;

    // each lexicon, for another entry of its category and sense
    for (size_t l = 0; l < _session->layer_count; ++l)
    {
        for (size_t i = 0;
             (other = d_desc_lexicon_entry(_session->layers[l],
                                           i)) != NULL;
             ++i)
        {
            // written, of the category and the sense
            if ( (other != _entry)                          &&
                 ((other->flags & D_DESC_FLAG_READ) == 0u)  &&
                 (other->category == _entry->category)      &&
                 (strcmp((other->sense != NULL) ? other->sense
                                                : other->lemma,
                         sense) == 0) )
            {
                *_lexicon = _session->layers[l];

                return other;
            }
        }
    }

    return _entry;
}

/*
d_desc_internal_find_word
  The entry a word names in a category, through the layers in order: by lemma
first, where the entry means itself; then by sense, so a writer finds "keeper"
from its sense; then by lemma again, an entry that means another thing (the
grammar's {=le}, whose sense is "the"). So French's "file", a queue, is not
English's file, which is "fichier" (DS120). The layer it is in is put in
*_lexicon; `NULL` for none.
*/
const struct dj_desc_entry*
d_desc_internal_find_word(
    const struct dj_desc*          _session,
    const char*                    _word,
    unsigned                       _category,
    const struct dj_desc_lexicon** _lexicon
)
{
    const struct dj_desc_entry*   entry = NULL;
    const struct dj_desc_entry*   other = NULL;
    const struct dj_desc_lexicon* other_in = NULL;

    // each lexicon, for the word by its lemma
    for (size_t l = 0; l < _session->layer_count; ++l)
    {
        entry = d_desc_lexicon_find(_session->layers[l],
                                    _word,
                                    _category);

        // found, meaning itself: its lexicon too
        if ( (entry != NULL) &&
             ( (entry->sense == NULL) ||
               (strcmp(entry->sense,
                       _word) == 0) ) )
        {
            *_lexicon = _session->layers[l];

            return entry;
        }

        // found, meaning another thing: kept, should no sense be it
        if ( (entry != NULL) &&
             (other == NULL) )
        {
            other    = entry;
            other_in = _session->layers[l];
        }
    }

    // else each lexicon, for an entry of that sense
    for (size_t l = 0; l < _session->layer_count; ++l)
    {
        for (size_t i = 0;
             (entry = d_desc_lexicon_entry(_session->layers[l],
                                           i))
             != NULL;
             ++i)
        {
            // of the category asked, with the sense asked
            if ( ((_category == 0u) ||
                  (entry->category == _category))  &&
                 (entry->sense != NULL)            &&
                 (strcmp(entry->sense,
                         _word) == 0) )
            {
                *_lexicon = _session->layers[l];

                return entry;
            }
        }
    }

    // else the one by lemma that means another thing
    if (other != NULL)
    {
        *_lexicon = other_in;
    }

    return other;
}

/*
d_desc_internal_receiver_word
  The noun a receiver's name is the lemma or sense of, through the layers
(d_desc_internal_find_word), so that a message names it in the session's
language; else the name itself.
*/
const char*
d_desc_internal_receiver_word(
    const struct dj_desc* _session,
    const char*           _name
)
{
    const struct dj_desc_lexicon* lexicon = NULL;
    const struct dj_desc_entry*   noun    = NULL;

    // no name
    if (_name == NULL)
    {
        return "";
    }

    noun = d_desc_internal_find_word(_session,
                                     _name,
                                     D_DESC_CATEGORY_NOUN,
                                     &lexicon);

    return (noun != NULL) ? noun->lemma : _name;
}


//==============================================================================
// 3.  READING
//==============================================================================

/**
 * @brief The constructions a reading's trace used, and the options each used,
 *        kept as what it saw; each construction once, D_DESC_EVIDENCE_USED at
 *        most.
 *
 * @param[in]     _trace  the trace, or `NULL`.
 * @param[in,out] _seen   what the reading saw.
 */
static void
d_internal_desc_evidence(
    const struct dj_desc_trace* _trace,
    struct dj_desc_evidence*    _seen
)
{
    size_t i = 0u;

    // no trace: nothing seen
    if (_trace == NULL)
    {
        return;
    }

    // a construction's options, kept once
    if (_trace->name != 0u)
    {
        // the construction, if it was seen
        for (i = 0; i < _seen->used; ++i)
        {
            if (_seen->names[i] == _trace->name)
            {
                break;
            }
        }

        // a construction not seen yet, while there is room
        if ( (i == _seen->used) &&
             (_seen->used < D_DESC_EVIDENCE_USED) )
        {
            _seen->names[_seen->used]   = _trace->name;
            _seen->choices[_seen->used] = _trace->choices;
            ++_seen->used;
        }
    }

    // each kid's options
    for (i = 0; i < _trace->count; ++i)
    {
        d_internal_desc_evidence(_trace->kids[i],
                                 _seen);
    }

    return;
}

/**
 * @brief What goes before the i-th of n things a message lists: nothing before
 *        the first, ", " between, and the language's "or" before the last,
 *        after its serial comma when there are three or more.
 *
 * @param[in]  _session  the session: its language.
 * @param[in]  _i        the thing's index.
 * @param[in]  _n        how many there are.
 * @param[out] _serial   room for the serial comma and "or", 64 bytes.
 * @return the text to put before it.
 */
static const char*
d_internal_desc_before(
    const struct dj_desc* _session,
    size_t                _i,
    size_t                _n,
    char*                 _serial
)
{
    // the first: nothing before
    if (_i == 0u)
    {
        return "";
    }

    // between two: a comma
    if (_i + 1u < _n)
    {
        return ", ";
    }

    // before the last of two, or with no serial comma: the word for "or"
    if ( (_i < 2u) ||
         (!_session->language->profile.serial_comma) )
    {
        return d_desc_message(_session,
                              D_DESC_MESSAGE_OR);
    }

    // the last of three or more, after the language's serial comma
    (void)snprintf(_serial,
                   64u,
                   ",%s",
                   d_desc_message(_session,
                                  D_DESC_MESSAGE_OR));

    return _serial;
}

/**
 * @brief What reading expected where it stopped, after _out's text: each word
 *        quoted as the language quotes one, each slot by its language's name
 *        ("a noun"), the last after the language's "or" and its serial
 *        comma.
 *
 * @param[in]     _session   the session.
 * @param[in]     _chart     the chart, with what was expected where it stopped.
 * @param[in,out] _out       the message so far, terminated.
 * @param[in]     _capacity  its size in bytes.
 */
static void
d_internal_desc_expected(
    const struct dj_desc*       _session,
    const struct dj_desc_chart* _chart,
    char*                       _out,
    size_t                      _capacity
)
{
    size_t      at = strlen(_out);
    const char* before = NULL;
    char        quoted[D_DESC_REPORT_TEXT] = { 0 };
    char        serial[64] = { 0 };
    size_t      order[D_DESC_EXPECTED] = { 0 };
    size_t      n = 0u;
    unsigned    pass = 0u;

    // the names first, then the words
    for (n = 0, pass = 0; pass < 2; ++pass)
    {
        // the expected things of this pass, words or not
        for (size_t k = 0; k < _chart->expected_count; ++k)
        {
            if (_chart->expected_word[k] == pass)
            {
                order[n++] = k;
            }
        }
    }

    // each, while there is room
    for (size_t i = 0;
         ( (i < n) &&
           (at + 1u < _capacity) );
         ++i)
    {
        const char* what = d_desc_symbol_text(_session,
                                              _chart->expected[order[i]]);
        before = d_internal_desc_before(_session,
                                        i,
                                        n,
                                        serial);

        // a word, quoted
        if (_chart->expected_word[order[i]])
        {
            d_desc_message_fill(_session,
                                D_DESC_MESSAGE_WORD,
                                what,
                                strlen(what),
                                quoted,
                                sizeof(quoted));
            what = quoted;
        }

        at += (size_t)snprintf(_out + at,
                               _capacity - at,
                               "%s%s",
                               before,
                               what);
    }

    // a text cut where the buffer ends
    if (at >= _capacity)
    {
        _out[_capacity - 1u] = '\0';
    }

    return;
}

/**
 * @brief The first of the tokens before _upto that is a word no lexicon has,
 *        that is no number word of the language and no word a construction says
 *        itself.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _chart    the chart, whose spots are read.
 * @param[in]     _tokens   the tokens.
 * @param[in]     _upto     the token to stop before.
 * @return its index, or _upto for none.
 */
static size_t
d_internal_desc_first_unknown(
    struct dj_desc*             _session,
    struct dj_desc_chart*       _chart,
    const struct dj_desc_token* _tokens,
    size_t                      _upto
)
{
    const struct dj_desc_grammar*   g = &_session->grammar;
    const char*                     word = NULL;
    struct dj_desc_number           value = { 0 };
    size_t                          size = 0u;
    size_t                          k = 0u;

    // each token before the stop
    for (size_t i = 0; i < _upto; ++i)
    {
        // not a word, or a word known
        if ( (_tokens[i].kind != D_DESC_TOKEN_WORD) ||
             (d_desc_internal_spot(_session,
                                   _chart,
                                   i)->known) )
        {
            continue;
        }

        word = _tokens[i].text;
        size = _tokens[i].length;

        // a number word
        if ( (_session->language->number_read != NULL) &&
             (_session->language->number_read(_session->language,
                                              &word,
                                              &size,
                                              1u,
                                              &value) != 0u) )
        {
            continue;
        }

        // a word a construction says itself
        for (k = 0; k < g->elem_count; ++k)
        {
            if ( (g->elems[k].type == D_DESC_ELEM_LIT) &&
                 (g->elems[k].symbol == _tokens[i].symbol) )
            {
                break;
            }
        }

        // none of those: unknown
        if (k == g->elem_count)
        {
            return i;
        }
    }

    return _upto;
}

/**
 * @brief A frame's preposition, quoted, in the session's language: a frame
 *        names a phrase by the English role it means ("on", DS126), so French
 *        says the preposition whose sense it is ("sur"); one no preposition
 *        means is said as it is.
 *
 * @param[in]  _session   the session.
 * @param[in]  _marker    the preposition.
 * @param[in]  _size      its size in bytes.
 * @param[out] _out       the quoted word.
 * @param[in]  _capacity  _out's size.
 */
static void
d_internal_desc_marker_said(
    const struct dj_desc* _session,
    const char*           _marker,
    size_t                _size,
    char*                 _out,
    size_t                _capacity
)
{
    const struct dj_desc_lexicon* lexicon = NULL;
    const struct dj_desc_entry*   prep    = NULL;
    char                          word[D_DESC_FRAME_TEXT + 1u] = { 0 };

    // the marker as text, where it fits, and the preposition it is
    if (_size < sizeof(word))
    {
        memcpy(word,
               _marker,
               _size);
        prep = d_desc_internal_find_word(_session,
                                         word,
                                         D_DESC_CATEGORY_PREP,
                                         &lexicon);
    }

    d_desc_message_fill(_session,
                        D_DESC_MESSAGE_WORD,
                        (prep != NULL) ? prep->lemma : _marker,
                        (prep != NULL) ? strlen(prep->lemma) : _size,
                        _out,
                        _capacity);

    return;
}

/**
 * @brief Whether the session's language has a preposition a frame's marker
 *        means: French has none for "into" or "onto", which a frame copied
 *        from English's may list beside the one it has ("in>into", dans;
 *        DS129 B).
 *
 * @param[in] _session  the session.
 * @param[in] _marker   the preposition.
 * @param[in] _size     its size in bytes.
 * @return 1 when it has, else 0.
 */
static int
d_internal_desc_marker_has(
    const struct dj_desc* _session,
    const char*           _marker,
    size_t                _size
)
{
    const struct dj_desc_lexicon* lexicon = NULL;
    char                          word[D_DESC_FRAME_TEXT + 1u] = { 0 };

    // a marker too long to be a word
    if (_size >= sizeof(word))
    {
        return 0;
    }

    memcpy(word,
           _marker,
           _size);

    return (d_desc_internal_find_word(_session,
                                      word,
                                      D_DESC_CATEGORY_PREP,
                                      &lexicon) != NULL);
}

/**
 * @brief Whether a phrase's preposition is the first of its spelling in a
 *        verb's frames: no phrase of a frame before it, or before it in its
 *        own, is marked by the same.
 *
 * @param[in] _frames  the verb's frames, "|" between.
 * @param[in] _marker  the preposition, a part of _frames.
 * @param[in] _size    its size in bytes.
 * @return 1 when it is the first, else 0.
 */
static int
d_internal_desc_refused_first(
    const char* _frames,
    const char* _marker,
    size_t      _size
)
{
    const char* at = _frames;

    // each item before the preposition's, for one marked by the same
    while ( (at < _marker) &&
            (*at != '\0') )
    {
        const size_t item = strcspn(at,
                                    " |");

        // an item that is that preposition's phrase
        if ( (item > _size)      &&
             (at[_size] == '>')  &&
             (memcmp(at,
                     _marker,
                     _size) == 0) )
        {
            return 0;
        }

        at += item + ((at[item] != '\0') ? 1u : 0u);
    }

    return 1;
}

/**
 * @brief The prepositions a verb's frames list, each once, in order: counted,
 *        or written after _out's text as a message lists them
 *        (d_internal_desc_before), all of them however many.
 *
 * @param[in]     _session   the session: its language.
 * @param[in]     _frames    the verb's frames, "|" between.
 * @param[in]     _total     how many there are, to write them; 0 to count.
 * @param[in,out] _out       the message so far, terminated; written only when
 *                           _total is not 0.
 * @param[in]     _capacity  its size in bytes.
 * @return how many it counted or wrote.
 */
static size_t
d_internal_desc_refused_list(
    const struct dj_desc* _session,
    const char*           _frames,
    size_t                _total,
    char*                 _out,
    size_t                _capacity
)
{
    struct dj_desc_frame   frame;  // filled before it is read
    size_t                 n = 0u;
    char                   word[D_DESC_REPORT_TEXT] = { 0 };
    char                   serial[64] = { 0 };

    // each frame of the verb
    for (const char* at = _frames; at != NULL; )
    {
        const char*    bar    = strchr(at,
                                       '|');
        const size_t   span   = (bar != NULL) ? (size_t)(bar - at)
                                              : strlen(at);
        const unsigned listed = (d_desc_internal_frame_read(at,
                                                            span,
                                                            &frame) == 0)
                                    ? frame.count
                                    : 0u;

        // each marker the frame lists, if it reads: the first of each
        // spelling counted, and written where asked; one the language has
        // no preposition for, none
        for (unsigned m = 0; m < listed; ++m)
        {
            if ( (!d_internal_desc_refused_first(_frames,
                                                 frame.marks[m].marker,
                                                 frame.marks[m].marker_size)) ||
                 (!d_internal_desc_marker_has(_session,
                                              frame.marks[m].marker,
                                              frame.marks[m].marker_size)) )
            {
                continue;
            }

            // written, where the count is known
            if (_total != 0u)
            {
                const size_t end = strlen(_out);

                d_internal_desc_marker_said(_session,
                                            frame.marks[m].marker,
                                            frame.marks[m].marker_size,
                                            word,
                                            sizeof(word));
                (void)snprintf(_out + end,
                               _capacity - end,
                               "%s%s",
                               d_internal_desc_before(_session,
                                                      n,
                                                      _total,
                                                      serial),
                               word);
            }

            ++n;
        }

        at = (bar != NULL) ? bar + 1 : NULL;
    }

    return n;
}

/**
 * @brief The prepositions a verb's frames list, each once, in order, after
 *        _out's text, as a message lists them (d_internal_desc_before): every
 *        one, however many the frames list (DS67 A).
 *
 * @param[in]     _session   the session: its language.
 * @param[in]     _frames    the verb's frames, "|" between.
 * @param[in,out] _out       the message so far, terminated.
 * @param[in]     _capacity  its size in bytes.
 * @return how many it listed.
 */
static size_t
d_internal_desc_refused_marks(
    const struct dj_desc* _session,
    const char*           _frames,
    char*                 _out,
    size_t                _capacity
)
{
    const size_t total = d_internal_desc_refused_list(_session,
                                                      _frames,
                                                      0u,
                                                      _out,
                                                      _capacity);

    // each written, now that there are known to be so many
    return (total != 0u) ? d_internal_desc_refused_list(_session,
                                                        _frames,
                                                        total,
                                                        _out,
                                                        _capacity)
                         : 0u;
}

/**
 * @brief The message that names a frame's complement by its bit's place: an
 *        object, a that-clause, "to" and a verb, a name with as (FRAME_OBJ
 *        on), and an adjective (DS207 A) and an -ing form (DS206 A), numbered
 *        last.
 *
 * @param[in] _k  the bit's place, 0 to 5.
 * @return D_DESC_MESSAGE_FRAME_OBJ to D_DESC_MESSAGE_FRAME_AS, or
 *         D_DESC_MESSAGE_FRAME_COMP or D_DESC_MESSAGE_FRAME_ING.
 */
static unsigned
d_internal_desc_complement_message(
    unsigned _k
)
{
    return (_k < 4u) ? (D_DESC_MESSAGE_FRAME_OBJ + _k)
                     : (D_DESC_MESSAGE_FRAME_COMP + (_k - 4u));
}

/**
 * @brief What a refusal names, as the language says it: two objects, for a
 *        receiver said first that no frame lets (DS109 C); the phrase not
 *        taken; else, where a frame lacks a phrase it needs (DS79 A), the
 *        complements the other frames lack and that phrase, " or " between;
 *        else the complement not taken, or needed.
 *
 * @param[in]  _session   the session: its language and symbols.
 * @param[in]  _r         the refusal.
 * @param[out] _out       the words, after what it holds; empty at first.
 * @param[in]  _capacity  its size in bytes.
 */
static void
d_internal_desc_refused_part(
    const struct dj_desc*         _session,
    const struct dj_desc_refusal* _r,
    char*                         _out,
    size_t                        _capacity
)
{
    char word[D_DESC_REPORT_TEXT] = { 0 };

    // a receiver said first that no frame lets: two objects
    if (_r->dative)
    {
        (void)snprintf(_out,
                       _capacity,
                       "%s",
                       d_desc_message(_session,
                                      D_DESC_MESSAGE_FRAME_TWO));

        return;
    }

    // a phrase not taken: its preposition
    if (_r->marker != 0u)
    {
        const char* marker = d_desc_symbol_text(_session,
                                                _r->marker);

        d_internal_desc_marker_said(_session,
                                    marker,
                                    strlen(marker),
                                    _out,
                                    _capacity);

        return;
    }

    // a phrase a frame needs: the complements the others lack, then it
    if (_r->lacking != NULL)
    {
        size_t at = 0u;

        // each complement lacked, lowest first, " or " between
        for (unsigned k = 0u; k < 6u; ++k)
        {
            // one no frame lacks
            if (!(_r->needs & (1u << k)))
            {
                continue;
            }

            at = strlen(_out);
            (void)snprintf(_out + at,
                           _capacity - at,
                           "%s%s",
                           (at != 0u) ? d_desc_message(_session,
                                                       D_DESC_MESSAGE_OR)
                                      : "",
                           d_desc_message(
                               _session,
                               d_internal_desc_complement_message(k)));
        }

        d_desc_message_fill(_session,
                            D_DESC_MESSAGE_WORD,
                            _r->lacking,
                            _r->lacking_size,
                            word,
                            sizeof(word));
        at = strlen(_out);
        (void)snprintf(_out + at,
                       _capacity - at,
                       "%s%s",
                       (at != 0u) ? d_desc_message(_session,
                                                   D_DESC_MESSAGE_OR)
                                  : "",
                       word);

        return;
    }

    const unsigned bit = (_r->extra != 0u) ? _r->extra : _r->needs;
    unsigned       k = 0u;

    // the complement's message, by its bit's place
    while ( (k < 5u) &&
            (!(bit & (1u << k))) )
    {
        ++k;
    }

    (void)snprintf(_out,
                   _capacity,
                   "%s",
                   d_desc_message(_session,
                                  d_internal_desc_complement_message(k)));

    return;
}

/**
 * @brief Why an infinitive said after another word than its verb's is not read
 *        (DS196 A), as the language says it: the word the verb does not take
 *        and the one it takes, "« essayer » ne prend pas « à » ; il prend
 *        « de »."; or, where none was said, the one it needs.
 *
 * @note A verb's to= may be a name its grammar gives, not a word (bare): only a
 *       preposition the lexicons have is said.
 *
 * @param[in]  _session   the session: its language and words.
 * @param[in]  _r         the refusal.
 * @param[out] _out       the message.
 * @param[in]  _capacity  its size in bytes.
 * @return 1 when it is why, else 0 and _out as it was.
 */
static int
d_internal_desc_refused_led(
    const struct dj_desc*         _session,
    const struct dj_desc_refusal* _r,
    char*                         _out,
    size_t                        _capacity
)
{
    const struct dj_desc_lexicon* layer = NULL;
    char                          said[D_DESC_REPORT_TEXT] = { 0 };
    char                          want[D_DESC_REPORT_TEXT] = { 0 };

    // the word said, where it is one
    if ( (_r->word != NULL) &&
         (d_desc_internal_find_word(_session,
                                    _r->word,
                                    D_DESC_CATEGORY_PREP,
                                    &layer) != NULL) )
    {
        d_desc_message_fill(_session,
                            D_DESC_MESSAGE_WORD,
                            _r->word,
                            strlen(_r->word),
                            said,
                            sizeof(said));
    }

    // the verb's, where it is one
    if ( (_r->to != NULL) &&
         (d_desc_internal_find_word(_session,
                                    _r->to,
                                    D_DESC_CATEGORY_PREP,
                                    &layer) != NULL) )
    {
        d_desc_message_fill(_session,
                            D_DESC_MESSAGE_WORD,
                            _r->to,
                            strlen(_r->to),
                            want,
                            sizeof(want));
    }

    // neither a word: another message says where reading stopped
    if ( (said[0] == '\0') &&
         (want[0] == '\0') )
    {
        return 0;
    }

    d_desc_message_fill(_session,
                        (said[0] != '\0') ? D_DESC_MESSAGE_FRAME_NOT
                                          : D_DESC_MESSAGE_FRAME_NEEDS,
                        _r->verb,
                        strlen(_r->verb),
                        _out,
                        _capacity);

    const size_t at = strlen(_out);

    (void)snprintf(_out + at,
                   _capacity - at,
                   "%s%s%s.",
                   said,
                   ( (said[0] != '\0') &&
                     (want[0] != '\0') )
                       ? d_desc_message(_session,
                                        D_DESC_MESSAGE_FRAME_TAKES)
                       : "",
                   want);

    return 1;
}

/**
 * @brief Why a sentence nothing reads did not, when a verb's frames refused a
 *        clause that ended where reading stopped: what the verb does not take
 *        and what it takes, or what it needs, as the language says it; or an
 *        infinitive said after another word than its verb's
 *        (d_internal_desc_refused_led).
 *
 * @param[in]  _session   the session: its language.
 * @param[in]  _chart     the chart: where reading stopped, and what was
 *                        refused.
 * @param[in]  _count     how many tokens there are.
 * @param[out] _out       the message.
 * @param[in]  _capacity  its size in bytes.
 * @return 1 when it is why, else 0 and _out as it was.
 */
static int
d_internal_desc_refused(
    const struct dj_desc*       _session,
    const struct dj_desc_chart* _chart,
    size_t                      _count,
    char*                       _out,
    size_t                      _capacity
)
{
    const struct dj_desc_refusal* r = &_chart->refused;
    char                          part[D_DESC_REPORT_TEXT] = { 0 };

    // a clause refused that ended where reading stopped, or at the end
    if ( (r->verb == NULL) ||
         ( (r->end != _chart->far) &&
           ( (_chart->far < _count) ||
             (r->end < _count) ) ) )
    {
        return 0;
    }

    // an infinitive after another word than its verb's
    if (r->led != 0u)
    {
        return d_internal_desc_refused_led(_session,
                                           r,
                                           _out,
                                           _capacity);
    }

    d_internal_desc_refused_part(_session,
                                 r,
                                 part,
                                 sizeof(part));
    d_desc_message_fill(_session,
                        ( (r->marker == 0u)  &&
                          (r->extra == 0u)   &&
                          (!r->dative) ) ? D_DESC_MESSAGE_FRAME_NEEDS
                                         : D_DESC_MESSAGE_FRAME_NOT,
                        r->verb,
                        strlen(r->verb),
                        _out,
                        _capacity);

    size_t at = strlen(_out);
    (void)snprintf(_out + at,
                   _capacity - at,
                   "%s",
                   part);

    // a phrase not taken: those it takes
    if (r->marker != 0u)
    {
        char         takes[D_DESC_REPORT_TEXT] = { 0 };
        const size_t n = d_internal_desc_refused_marks(_session,
                                                       r->frames,
                                                       takes,
                                                       sizeof(takes));

        at = strlen(_out);

        // the markers, where there are any
        if (n != 0u)
        {
            (void)snprintf(_out + at,
                           _capacity - at,
                           "%s%s",
                           d_desc_message(_session,
                                          D_DESC_MESSAGE_FRAME_TAKES),
                           takes);
        }
    }

    at = strlen(_out);
    (void)snprintf(_out + at,
                   _capacity - at,
                   ".");

    return 1;
}

/**
 * @brief What is said when nothing read the tokens: of where reading stopped,
 *        in the chart that read furthest, and what was wanted there.
 *
 * @note A word no lexicon has before reading stopped is the likelier fault, and
 *       is said first ("impne 5", impne a new noun).
 *
 * @param[in,out] _session   the session.
 * @param[in]     _farthest  the chart that read furthest.
 * @param[in]     _tokens    the tokens.
 * @param[in]     _count     how many.
 * @param[in,out] _report    the report: its message and where reading stopped.
 * @return D_DESC_NO_READING.
 */
static int
d_internal_desc_unread(
    struct dj_desc*             _session,
    const struct dj_desc_chart* _farthest,
    const struct dj_desc_token* _tokens,
    size_t                      _count,
    struct dj_desc_report*      _report
)
{
    struct dj_desc_chart  chart = *_farthest;
    size_t                at = 0u;

    // where reading stopped, and what was wanted there
    const size_t upto = (chart.far < _count) ? chart.far + 1u : _count;
    const size_t unknown = d_internal_desc_first_unknown(_session,
                                                         &chart,
                                                         _tokens,
                                                         upto);

    // a word no lexicon has, read only as a new one, before reading
    // stopped: the likelier fault ("impne 5", impne a new noun)
    if (unknown < upto)
    {
        d_desc_message_fill(_session,
                            D_DESC_MESSAGE_UNKNOWN_WORD,
                            _tokens[unknown].text,
                            _tokens[unknown].length,
                            _report->message,
                            sizeof(_report->message));
    }
    // a clause a verb's frames refused where reading stopped (DS26 A), or
    // else where it stopped, or that it ended too soon
    else if (!d_internal_desc_refused(_session,
                                      &chart,
                                      _count,
                                      _report->message,
                                      sizeof(_report->message)))
    {
        // a token reached: what was there, a word known, or it was said above
        if (chart.far < _count)
        {
            d_desc_message_fill(_session,
                                D_DESC_MESSAGE_STOPPED,
                                _tokens[chart.far].text,
                                _tokens[chart.far].length,
                                _report->message,
                                sizeof(_report->message));
        }
        else
        {
            d_desc_message_fill(_session,
                                D_DESC_MESSAGE_ENDED,
                                NULL,
                                0,
                                _report->message,
                                sizeof(_report->message));
        }
    }

    if ( (_report->message[strlen(_report->message) - 1u] != '.') &&
         (chart.expected_count != 0u) )
    {
        at = strlen(_report->message);
        snprintf(_report->message + at,
                 sizeof(_report->message) - at,
                 "%s",
                 d_desc_message(_session,
                                D_DESC_MESSAGE_EXPECTED));
        d_internal_desc_expected(_session,
                                 &chart,
                                 _report->message,
                                 sizeof(_report->message));
    }

    at = strlen(_report->message);

    // a sentence ended with a full stop
    if ( (at != 0u) &&
         (_report->message[at - 1u] != '.') )
    {
        snprintf(_report->message + at,
                 sizeof(_report->message) - at,
                 ".");
    }

    _report->stop = (chart.far < _count) ? _tokens[chart.far].start
                                         : _report->size;

    return D_DESC_NO_READING;
}

// D_INTERNAL_DESC_COST
//   macro: a reading's cost: its penalty and the filler words it left out.
// A macro, so that it reads the cost of any reading that has a penalty and a
// left_out.
#define D_INTERNAL_DESC_COST(_r) ((unsigned)(_r)->penalty + (_r)->left_out)

// D_INTERNAL_DESC_POLITE_PARTS
//   constant: the most parts a clause asked politely may have to be made a
// command (DS98 A); a longer one is left as it is.
#define D_INTERNAL_DESC_POLITE_PARTS 32u

// D_INTERNAL_DESC_FOLD_ITEMS
//   constant: the most items a list folded or made by a fold has; a longer
// one is left as it is.
#define D_INTERNAL_DESC_FOLD_ITEMS 64u

// D_INTERNAL_DESC_FOLD_ROUNDS
//   constant: how many folds apply to one term in turn at most, so that two
// that undo each other end.
#define D_INTERNAL_DESC_FOLD_ROUNDS 8u

/**
 * @brief Whether a term fits a fold's variant: a slot binds it, or must equal
 *        what it bound; a splice, last in a list, binds the list's other
 *        items, as a list; a list fits item by item; anything else equals it.
 *
 * @param[in,out] _session  the session: the scratch a splice's list is made in.
 * @param[in]     _variant  the variant's meaning, or a part of it.
 * @param[in]     _term     the term, or a part of it.
 * @param[in,out] _bound    each slot's term, NULL where none is bound.
 * @return 1 when it fits, else 0.
 */
static int
d_internal_desc_fold_fit(
    struct dj_desc*             _session,
    const struct dj_desc_term*  _variant,
    const struct dj_desc_term*  _term,
    const struct dj_desc_term** _bound
);

/**
 * @brief Whether a term is a field: a list whose head is a word, (subj X),
 *        (on X), (not).
 *
 * @param[in] _term  the term.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_fold_field(
    const struct dj_desc_term* _term
)
{
    return ( (_term->kind == D_DESC_TERM_LIST)  &&
             (_term->count >= 1u)               &&
             (_term->items[0]->kind == D_DESC_TERM_SYMBOL) );
}

/**
 * @brief The first unused item of a list that a fold's item fits (DS144 A):
 *        a field the first unused field of its tag that fits; any other item
 *        the first unused item alone; used where it fits, the slots bound as
 *        they were where none does.
 *
 * @param[in,out] _session  the session: its scratch.
 * @param[in]     _part     the variant's item.
 * @param[in]     _term     the list.
 * @param[in,out] _used     each of the list's items, 1 where used.
 * @param[in,out] _bound    each slot's term.
 * @return 1 when one fits, else 0.
 */
static int
d_internal_desc_fold_take(
    struct dj_desc*             _session,
    const struct dj_desc_term*  _part,
    const struct dj_desc_term*  _term,
    uint8_t*                    _used,
    const struct dj_desc_term** _bound
)
{
    const int                  field = d_internal_desc_fold_field(_part);
    const struct dj_desc_term* before[D_CFG_DESC_SLOTS];

    // each unused item
    for (size_t j = 0; j < _term->count; ++j)
    {
        const struct dj_desc_term* item = _term->items[j];

        // used, or not a field of the tag
        if ( (_used[j]) ||
             ( (field) &&
               ( (!d_internal_desc_fold_field(item)) ||
                 (item->items[0]->symbol != _part->items[0]->symbol) ) ) )
        {
            continue;
        }

        memcpy((void*)before,
               (const void*)_bound,
               sizeof(before));

        // it fits: used
        if (d_internal_desc_fold_fit(_session,
                                     _part,
                                     item,
                                     _bound))
        {
            _used[j] = 1u;

            return 1;
        }

        memcpy((void*)_bound,
               (const void*)before,
               sizeof(before));

        // not a field: the first unused alone
        if (!field)
        {
            return 0;
        }
    }

    return 0;
}

/**
 * @brief Whether a list fits a fold's variant with its fields matched by
 *        their tags, in any order (DS144 A): each item of the variant the
 *        first unused item it fits (d_internal_desc_fold_take), its head
 *        first; a splice the unused items, in order; every item used.
 *
 * @param[in,out] _session  the session: its scratch.
 * @param[in]     _variant  the variant, a list.
 * @param[in]     _term     the term, a list.
 * @param[in,out] _bound    each slot's term; as it was where it does not fit.
 * @return 1 when it fits, else 0.
 */
static int
d_internal_desc_fold_fields(
    struct dj_desc*             _session,
    const struct dj_desc_term*  _variant,
    const struct dj_desc_term*  _term,
    const struct dj_desc_term** _bound
)
{
    const struct dj_desc_term* was[D_CFG_DESC_SLOTS];
    const struct dj_desc_term* rest[D_INTERNAL_DESC_FOLD_ITEMS];
    uint8_t                    used[D_INTERNAL_DESC_FOLD_ITEMS] = { 0 };
    size_t                     n  = 0u;
    int                        ok = (_term->count <=
                                     D_INTERNAL_DESC_FOLD_ITEMS);

    memcpy((void*)was,
           (const void*)_bound,
           sizeof(was));

    // each of the variant's items, while each fits
    for (size_t i = 0;
         ( (ok) &&
           (i < _variant->count) );
         ++i)
    {
        const struct dj_desc_term* part = _variant->items[i];

        // a splice: the unused items, in order
        if ( (part->kind == D_DESC_TERM_SLOT) &&
             ((part->flags & D_DESC_TERM_FLAG_SPLICE) != 0u) )
        {
            // each unused item
            for (size_t j = 0; j < _term->count; ++j)
            {
                // unused: taken
                if (!used[j])
                {
                    rest[n++] = _term->items[j];
                    used[j]   = 1u;
                }
            }

            const struct dj_desc_term* list = d_desc_term_list(_session,
                                                               rest,
                                                               n);

            ok = (list != NULL) &&
                 (d_internal_desc_fold_fit(_session,
                                           part,
                                           list,
                                           _bound));

            continue;
        }

        ok = d_internal_desc_fold_take(_session,
                                       part,
                                       _term,
                                       used,
                                       _bound);
    }

    // each item used
    for (size_t j = 0;
         ( (ok) &&
           (j < _term->count) );
         ++j)
    {
        ok = (used[j] != 0u);
    }

    // no fit: the slots as they were
    if (!ok)
    {
        memcpy((void*)_bound,
               (const void*)was,
               sizeof(was));
    }

    return ok;
}

/**
 * @brief Whether a term fits a fold's variant item by item, in order.
 *
 * @param[in,out] _session  the session: its scratch.
 * @param[in]     _variant  the variant's meaning, or a part of it.
 * @param[in]     _term     the term, or a part of it.
 * @param[in,out] _bound    each slot's term.
 * @return 1 when it fits, else 0.
 */
static int
d_internal_desc_fold_ordered(
    struct dj_desc*             _session,
    const struct dj_desc_term*  _variant,
    const struct dj_desc_term*  _term,
    const struct dj_desc_term** _bound
);

/*
d_internal_desc_fold_fit
  In order (d_internal_desc_fold_ordered); else, for a list, by its fields'
tags (d_internal_desc_fold_fields), the slots bound as they were before.
*/
static int
d_internal_desc_fold_fit(
    struct dj_desc*             _session,
    const struct dj_desc_term*  _variant,
    const struct dj_desc_term*  _term,
    const struct dj_desc_term** _bound
)
{
    const struct dj_desc_term* was[D_CFG_DESC_SLOTS];

    memcpy((void*)was,
           (const void*)_bound,
           sizeof(was));

    // in order
    if (d_internal_desc_fold_ordered(_session,
                                     _variant,
                                     _term,
                                     _bound))
    {
        return 1;
    }

    memcpy((void*)_bound,
           (const void*)was,
           sizeof(was));

    return ( (_variant->kind == D_DESC_TERM_LIST) &&
             (_term->kind == D_DESC_TERM_LIST) )
               ? d_internal_desc_fold_fields(_session,
                                             _variant,
                                             _term,
                                             _bound)
               : 0;
}

/**
 * @brief Whether a term is of a fold slot's class (DS145 C), "noun.kind": a
 *        symbol that some layer has a word of the category for, by its lemma
 *        or its sense, with the flag named, or of the domain named or one
 *        under it; any such word for a class that names neither.
 *
 * @param[in] _session  the session: its layers.
 * @param[in] _class    the class, a symbol.
 * @param[in] _term     the term the slot would bind.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_fold_classed(
    const struct dj_desc*      _session,
    uint32_t                   _class,
    const struct dj_desc_term* _term
)
{
    const char*        text = d_desc_symbol_text(_session,
                                                 _class);
    const char*        dot  = strchr(text,
                                     '.');
    const unsigned     cat  = d_desc_internal_category_find(
                                  text,
                                  (dot != NULL) ? (size_t)(dot - text)
                                                : strlen(text));
    const char*        mark = (dot != NULL) ? dot + 1 : "";
    const size_t       size = strlen(mark);
    const unsigned     flag = d_desc_internal_flag_find(mark,
                                                        size);
    const char*        word = (_term->kind == D_DESC_TERM_SYMBOL)
                                  ? d_desc_symbol_text(_session,
                                                       _term->symbol)
                                  : NULL;

    // each layer's words, while none is of the class
    for (size_t l = 0;
         ( (word != NULL) &&
           (l < _session->layer_count) );
         ++l)
    {
        const struct dj_desc_entry* e = NULL;

        // each word of the category, by its lemma or its sense
        for (size_t i = 0;
             (e = d_desc_lexicon_entry(_session->layers[l],
                                       i)) != NULL;
             ++i)
        {
            // of the class: the category, the word, and its mark
            if ( (e->category == cat)         &&
                 ( (strcmp(e->lemma,
                           word) == 0) ||
                   ( (e->sense != NULL) &&
                     (strcmp(e->sense,
                             word) == 0) ) )  &&
                 ( (size == 0u)                   ||
                   ( (flag != 0u) &&
                     ((e->flags & flag) != 0u) )  ||
                   ( (e->domain != NULL)   &&
                     (strncmp(e->domain,
                              mark,
                              size) == 0)  &&
                     ( (e->domain[size] == '\0') ||
                       (e->domain[size] == '.') ) ) ) )
            {
                return 1;
            }
        }
    }

    return 0;
}

/**
 * @brief Whether a term fits a fold's variant item by item, in order: a slot
 *        binds it, or must equal what it bound; a splice, last in a list,
 *        binds the list's other items, as a list; a list fits item by item;
 *        anything else equals it.
 *
 * @param[in,out] _session  the session: the scratch a splice's list is made in.
 * @param[in]     _variant  the variant's meaning, or a part of it.
 * @param[in]     _term     the term, or a part of it.
 * @param[in,out] _bound    each slot's term, NULL where none is bound.
 * @return 1 when it fits, else 0.
 */
static int
d_internal_desc_fold_ordered(
    struct dj_desc*             _session,
    const struct dj_desc_term*  _variant,
    const struct dj_desc_term*  _term,
    const struct dj_desc_term** _bound
)
{
    // a slot: binds, or is what it bound
    if (_variant->kind == D_DESC_TERM_SLOT)
    {
        // bound before: the same again
        if (_bound[_variant->symbol] != NULL)
        {
            return d_desc_term_equal(_bound[_variant->symbol],
                                     _term);
        }

        const uint32_t klass = (_session->folding != NULL)
                                   ? _session->folding->classes[
                                         _variant->symbol]
                                   : 0u;

        // not of the slot's class (DS145 C)
        if ( (klass != 0u) &&
             (!d_internal_desc_fold_classed(_session,
                                            klass,
                                            _term)) )
        {
            return 0;
        }

        _bound[_variant->symbol] = _term;

        return 1;
    }

    // a word with senses in other domains: its own word, as a fold names it
    // (French's contenir, contain, which the stack's lexicon says is hold)
    if ( (_variant->kind == D_DESC_TERM_SYMBOL)  &&
         (_term->kind == D_DESC_TERM_SYMBOL)     &&
         ((_term->flags & D_DESC_TERM_FLAG_SENSES) != 0u) )
    {
        return (_variant->symbol == _term->symbol);
    }

    // a symbol, a number or a text: equal
    if (_variant->kind != D_DESC_TERM_LIST)
    {
        return d_desc_term_equal(_variant,
                                 _term);
    }

    // a list against anything else
    if (_term->kind != D_DESC_TERM_LIST)
    {
        return 0;
    }

    // each of the variant's items
    for (size_t i = 0; i < _variant->count; ++i)
    {
        const struct dj_desc_term* part = _variant->items[i];

        // a splice: the term's other items, as a list
        if ( (part->kind == D_DESC_TERM_SLOT) &&
             ((part->flags & D_DESC_TERM_FLAG_SPLICE) != 0u) )
        {
            const struct dj_desc_term* rest =
                d_desc_term_list(_session,
                                 _term->items + i,
                                 (_term->count > i) ? _term->count - i : 0u);

            return (rest != NULL) &&
                   (d_internal_desc_fold_fit(_session,
                                             part,
                                             rest,
                                             _bound) != 0);
        }

        // too few items, or one that does not fit
        if ( (i >= _term->count) ||
             (!d_internal_desc_fold_fit(_session,
                                        part,
                                        _term->items[i],
                                        _bound)) )
        {
            return 0;
        }
    }

    return (_variant->count == _term->count);
}

// dj_internal_desc_fold_order
//   constant: a clause's fields in the grammar's order (the core grammars'
// head: subj, obj, comp, wh, freq, tense, modal, aspect, voice, the roles,
// not), each a rank; a role, any tag not here, ranks between voice and not.
static const char* const dj_internal_desc_fold_order[] =
{
    "subj", "obj", "comp", "wh", "freq", "tense", "modal", "aspect", "voice",
    NULL
};

/**
 * @brief A clause's field's rank in the grammar's order: its tag's place in
 *        dj_internal_desc_fold_order; a role's after those; "not" last.
 *
 * @param[in] _session  the session: its symbols.
 * @param[in] _item     the item.
 * @return the rank.
 */
static unsigned
d_internal_desc_fold_rank(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _item
)
{
    unsigned k = 0u;

    // not a field: kept where it is, first
    if (!d_internal_desc_fold_field(_item))
    {
        return 0u;
    }

    const char* tag = d_desc_symbol_text(_session,
                                         _item->items[0]->symbol);

    // where the noun a clause is about is, (where (gap)), as what is asked
    if (strcmp(tag,
               "where") == 0)
    {
        tag = "wh";
    }

    // each tag of the order
    for (k = 0u; dj_internal_desc_fold_order[k] != NULL; ++k)
    {
        // this one
        if (strcmp(tag,
                   dj_internal_desc_fold_order[k]) == 0)
        {
            return k + 1u;
        }
    }

    return (strcmp(tag,
                   "not") == 0) ? k + 2u : k + 1u;
}

/**
 * @brief A clause made by a fold put in the grammar's order (DS144 A): its
 *        fields after its verb sorted by their rank, each rank's in the order
 *        they came; any other list as it is.
 *
 * @param[in]     _session  the session: its symbols.
 * @param[in,out] _items    the list's items.
 * @param[in]     _n        how many.
 */
static void
d_internal_desc_fold_sort(
    const struct dj_desc*       _session,
    const struct dj_desc_term** _items,
    size_t                      _n
)
{
    // not a clause, or too short to sort
    if ( (_n < 4u)                                ||
         (_items[0]->kind != D_DESC_TERM_SYMBOL)  ||
         (strcmp(d_desc_symbol_text(_session,
                                    _items[0]->symbol),
                 "clause") != 0) )
    {
        return;
    }

    // each field after the verb, by insertion: stable
    for (size_t i = 3u; i < _n; ++i)
    {
        const struct dj_desc_term* item = _items[i];
        const unsigned             rank = d_internal_desc_fold_rank(_session,
                                                                    item);
        size_t                     k    = i;

        // after each that ranks higher
        while ( (k > 2u) &&
                (d_internal_desc_fold_rank(_session,
                                           _items[k - 1u]) > rank) )
        {
            _items[k] = _items[k - 1u];
            --k;
        }

        _items[k] = item;
    }

    return;
}

/*
d_desc_internal_clause_order
  A clause's fields as a fold's are put.
*/
void
d_desc_internal_clause_order(
    const struct dj_desc*       _session,
    const struct dj_desc_term** _items,
    size_t                      _count
)
{
    d_internal_desc_fold_sort(_session,
                              _items,
                              _count);

    return;
}

/**
 * @brief A fold's fact made of what its variant's slots bound: a slot its
 *        term, a splice its list's items in its place, a list each item made,
 *        anything else itself; a clause in the grammar's order (DS144 A).
 *
 * @param[in,out] _session  the session: its scratch.
 * @param[in]     _fact     the fact's meaning, or a part of it.
 * @param[in]     _bound    each slot's term.
 * @return the term, or NULL for a spent scratch or a list too long.
 */
static const struct dj_desc_term*
d_internal_desc_fold_make(
    struct dj_desc*                   _session,
    const struct dj_desc_term*        _fact,
    const struct dj_desc_term* const* _bound
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_FOLD_ITEMS];
    size_t                     n = 0u;

    // a slot: what it bound; anything but a list: itself
    if ( (_fact->kind == D_DESC_TERM_SLOT) ||
         (_fact->kind != D_DESC_TERM_LIST) )
    {
        return (_fact->kind == D_DESC_TERM_SLOT) ? _bound[_fact->symbol]
                                                 : _fact;
    }

    // each item, a splice's items in its place
    for (size_t i = 0; i < _fact->count; ++i)
    {
        const struct dj_desc_term* part = _fact->items[i];
        const int                  splice =
            (part->kind == D_DESC_TERM_SLOT) &&
            ((part->flags & D_DESC_TERM_FLAG_SPLICE) != 0u);
        const struct dj_desc_term* made = (splice)
            ? _bound[part->symbol]
            : d_internal_desc_fold_make(_session,
                                        part,
                                        _bound);
        const size_t               more = (splice && (made != NULL))
                                              ? made->count : 1u;

        // nothing made, or no room for it
        if ( (made == NULL) ||
             (n + more > D_INTERNAL_DESC_FOLD_ITEMS) )
        {
            return NULL;
        }

        // a splice's items, or the item
        for (size_t k = 0; k < more; ++k)
        {
            items[n++] = (splice) ? made->items[k] : made;
        }
    }

    d_internal_desc_fold_sort(_session,
                              items,
                              n);

    return d_desc_term_list(_session,
                            items,
                            n);
}

/**
 * @brief Whether a fold is one the caller leaves out: its name among them, or
 *        "*" among them.
 *
 * @param[in] _session  the session: its symbols.
 * @param[in] _name     the fold's name.
 * @param[in] _left     the names left out, NULL-ended; NULL none.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_fold_left(
    const struct dj_desc* _session,
    uint32_t              _name,
    const char* const*    _left
)
{
    const char* name = d_desc_symbol_text(_session,
                                          _name);

    // each name left out
    for (size_t i = 0;
         ( (_left != NULL) &&
           (_left[i] != NULL) );
         ++i)
    {
        // the fold's, or every fold's
        if ( (strcmp(_left[i],
                     "*") == 0) ||
             (strcmp(_left[i],
                     name) == 0) )
        {
            return 1;
        }
    }

    return 0;
}

// D_INTERNAL_DESC_FOLD_DEPTH
//   constant: the most heads a fold's place keeps, the outermost first.
#define D_INTERNAL_DESC_FOLD_DEPTH 32u

// dj_internal_desc_fold_place
//   struct: where a term stands, for a fold's scope (DS146 A): the heads of
// the terms it is within, the outermost first, as far as they are kept; and
// the symbols of the heads whose clause is "at top".
struct dj_internal_desc_fold_place
{
    uint32_t heads[D_INTERNAL_DESC_FOLD_DEPTH];
    size_t   count;     // how many it is within
    uint32_t top[3];    // statement, question, command
};

/**
 * @brief Whether a fold applies where a term stands (DS146 A): everywhere;
 *        at top, the term the root or an item of a statement, question or
 *        command; under HEAD, a term within one headed HEAD.
 *
 * @param[in] _fold   the fold.
 * @param[in] _place  where the term stands.
 * @return 1 when it applies, else 0.
 */
static int
d_internal_desc_fold_here(
    const struct dj_desc_fold*                _fold,
    const struct dj_internal_desc_fold_place* _place
)
{
    const size_t kept = (_place->count < D_INTERNAL_DESC_FOLD_DEPTH)
                            ? _place->count : D_INTERNAL_DESC_FOLD_DEPTH;

    // at top: the root, or an item of a sentence's head
    if (_fold->scope == D_DESC_FOLD_TOP)
    {
        const uint32_t parent = (_place->count != 0u)
                                    ? _place->heads[kept - 1u] : 0u;

        return ( (_place->count == 0u) ||
                 ( (_place->count == 1u) &&
                   ( (parent == _place->top[0])  ||
                     (parent == _place->top[1])  ||
                     (parent == _place->top[2]) ) ) );
    }

    // under HEAD: one of the heads it is within
    for (size_t i = 0;
         ( (_fold->scope == D_DESC_FOLD_UNDER) &&
           (i < kept) );
         ++i)
    {
        // this one
        if (_place->heads[i] == _fold->under)
        {
            return 1;
        }
    }

    return (_fold->scope == D_DESC_FOLD_EVERYWHERE);
}

/**
 * @brief A term's own fold, the first that fits it, is not left out and
 *        applies where it stands, again while one applies.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _term     the term, its items folded.
 * @param[in]     _left     the folds' names left out.
 * @param[in]     _place    where it stands.
 * @return the term folded, or as it was.
 */
static const struct dj_desc_term*
d_internal_desc_fold_own(
    struct dj_desc*                          _session,
    const struct dj_desc_term*               _term,
    const char* const*                       _left,
    const struct dj_internal_desc_fold_place* _place
)
{
    const struct dj_desc_grammar* g = &_session->grammar;
    const struct dj_desc_term*    bound[D_CFG_DESC_SLOTS];
    unsigned                      round = 0u;
    size_t                        k = 0u;

    // a fold that fits, in turn, a few at most
    for (round = 0u; round < D_INTERNAL_DESC_FOLD_ROUNDS; ++round)
    {
        // each fold, for the first that fits
        for (k = 0u; k < g->fold_count; ++k)
        {
            memset((void*)bound,
                   0,
                   sizeof(bound));
            _session->folding = &g->folds[k];

            // left out, not for this place, or does not fit
            if ( (d_internal_desc_fold_left(_session,
                                            g->folds[k].name,
                                            _left))    ||
                 (!d_internal_desc_fold_here(&g->folds[k],
                                             _place))  ||
                 (!d_internal_desc_fold_fit(_session,
                                            g->folds[k].variant,
                                            _term,
                                            bound)) )
            {
                _session->folding = NULL;

                continue;
            }

            _session->folding = NULL;

            const struct dj_desc_term* made =
                d_internal_desc_fold_make(_session,
                                          g->folds[k].fact,
                                          bound);

            // made: the term the next round folds
            if (made != NULL)
            {
                _term = made;

                break;
            }
        }

        // none applied
        if (k == g->fold_count)
        {
            break;
        }
    }

    return _term;
}

/**
 * @brief A list's items folded first, each where it stands, then the term's
 *        own folds (d_internal_desc_fold_own); a list too long, or a scratch
 *        spent, is left as it was.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _term     the term.
 * @param[in]     _left     the folds' names left out.
 * @param[in,out] _place    where it stands: its head added for its items,
 *                          and taken off again.
 * @return the term folded, or as it was.
 */
static const struct dj_desc_term*
d_internal_desc_fold_at(
    struct dj_desc*                     _session,
    const struct dj_desc_term*          _term,
    const char* const*                  _left,
    struct dj_internal_desc_fold_place* _place
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_FOLD_ITEMS];
    int                        changed = 0;
    const int                  list = (_term->kind == D_DESC_TERM_LIST) &&
                                      (_term->count >= 1u);

    // its head, for its items
    if (list)
    {
        // kept, where there is room
        if (_place->count < D_INTERNAL_DESC_FOLD_DEPTH)
        {
            _place->heads[_place->count] =
                (_term->items[0]->kind == D_DESC_TERM_SYMBOL)
                    ? _term->items[0]->symbol : 0u;
        }

        ++_place->count;
    }

    // a list's items, each folded
    for (size_t i = 0;
         ( (list)                                        &&
           (_term->count <= D_INTERNAL_DESC_FOLD_ITEMS)  &&
           (i < _term->count) );
         ++i)
    {
        items[i] = d_internal_desc_fold_at(_session,
                                           _term->items[i],
                                           _left,
                                           _place);
        changed |= (items[i] != _term->items[i]);
    }

    // its head taken off
    if (list)
    {
        --_place->count;
    }

    // a part folded: the list made again
    if (changed)
    {
        const struct dj_desc_term* made = d_desc_term_list(_session,
                                                           items,
                                                           _term->count);

        _term = (made != NULL) ? made : _term;
    }

    return d_internal_desc_fold_own(_session,
                                    _term,
                                    _left,
                                    _place);
}

/*
d_desc_internal_fold_facts
  d_internal_desc_fold_at from the term itself, at the top.
*/
const struct dj_desc_term*
d_desc_internal_fold_facts(
    struct dj_desc*            _session,
    const struct dj_desc_term* _term,
    const char* const*         _left
)
{
    struct dj_internal_desc_fold_place place;

    // no session, no term or no folds: as it is
    if ( (_session == NULL)  ||
         (_term == NULL)     ||
         (_session->grammar.fold_count == 0u) )
    {
        return _term;
    }

    place.count  = 0u;
    place.top[0] = d_desc_symbol(_session,
                                 "statement",
                                 9u);
    place.top[1] = d_desc_symbol(_session,
                                 "question",
                                 8u);
    place.top[2] = d_desc_symbol(_session,
                                 "command",
                                 7u);

    return d_internal_desc_fold_at(_session,
                                   _term,
                                   _left,
                                   &place);
}

/*
d_desc_set_fold
  The session's folding set; any but 0 or 1 refused.
*/
int
d_desc_set_fold(
    struct dj_desc* _session,
    unsigned        _on
)
{
    // no session, or neither off nor on
    if ( (_session == NULL) ||
         (_on > 1u) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    _session->fold = (uint8_t)_on;

    return D_DESC_OK;
}

/*
d_desc_set_noun_is
  Whether a word's 's reads as "is" too; any but 0 or 1 refused.
*/
int
d_desc_set_noun_is(
    struct dj_desc* _session,
    unsigned        _on
)
{
    // no session, or neither off nor on
    if ( (_session == NULL) ||
         (_on > 1u) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    _session->noun_is = (uint8_t)_on;

    return D_DESC_OK;
}

/*
d_desc_set_meant
  Whether a sentence is said back as its logic form's one sentence; any but 0 or
1 refused.
*/
int
d_desc_set_meant(
    struct dj_desc* _session,
    unsigned        _on
)
{
    // no session, or neither off nor on
    if ( (_session == NULL) ||
         (_on > 1u) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    _session->meant = (uint8_t)_on;

    return D_DESC_OK;
}

/*
d_desc_meant
  The session's setting; 0 with no session.
*/
unsigned
d_desc_meant(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? _session->meant : 0u;
}

/*
d_desc_set_lr_exact
  Whether the reader's tables are built with the exact pass; any but 0 or 1
refused. The tables are the same either way, so those made stay.
*/
int
d_desc_set_lr_exact(
    struct dj_desc* _session,
    unsigned        _on
)
{
    // no session, or neither off nor on
    if ( (_session == NULL) ||
         (_on > 1u) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    _session->lr_exact = (uint8_t)_on;

    return D_DESC_OK;
}

/*
d_desc_set_lr_budget
  The most items the reader's tables may hold; the readers kept are dropped, so
that each is made again within it.
*/
int
d_desc_set_lr_budget(
    struct dj_desc* _session,
    uint32_t        _items
)
{
    // no session
    if (_session == NULL)
    {
        return D_DESC_BAD_ARGUMENT;
    }

    _session->lr_budget = _items;
    d_desc_internal_parsers_free(_session);

    return D_DESC_OK;
}

/*
d_desc_set_grammar_strict
  Whether d_desc_grammar refuses a text that makes a conflict no line declares;
any but 0 or 1 refused.
*/
int
d_desc_set_grammar_strict(
    struct dj_desc* _session,
    unsigned        _strict
)
{
    // no session, or neither
    if ( (_session == NULL) ||
         (_strict > 1u) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    _session->grammar_strict = (uint8_t)_strict;

    return D_DESC_OK;
}

/*
d_desc_lr_exact
  The session's setting; 0 with no session.
*/
unsigned
d_desc_lr_exact(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? _session->lr_exact : 0u;
}

/*
d_desc_lr_budget
  The session's budget; 0 with no session.
*/
uint32_t
d_desc_lr_budget(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? _session->lr_budget : 0u;
}

/*
d_desc_grammar_strict
  The session's setting; 0 with no session.
*/
unsigned
d_desc_grammar_strict(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? _session->grammar_strict : 0u;
}

/*
d_desc_undeclared
  The reader's tables for the grammar as it is (d_desc_internal_glr_lr), and
their undeclared conflicts said (d_desc_internal_findings_say).
*/
int
d_desc_undeclared(
    struct dj_desc* _session,
    char*           _why,
    size_t          _why_capacity
)
{
    const struct dj_desc_lr* lr = NULL;

    // an empty text first
    if ( (_why != NULL) &&
         (_why_capacity != 0u) )
    {
        _why[0] = '\0';
    }

    // no session, or no tables
    if ( (_session == NULL) ||
         (d_desc_internal_glr_lr(_session,
                                 &lr) != D_DESC_OK) )
    {
        return -1;
    }

    return (int)d_desc_internal_findings_say(_session,
                                             lr,
                                             1,
                                             _why,
                                             _why_capacity);
}

/*
d_desc_noun_is
  The session's setting; 0 with no session.
*/
unsigned
d_desc_noun_is(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? _session->noun_is : 0u;
}

/*
d_desc_fact
  The term with every fold applied (d_desc_internal_fold_facts).
*/
const struct dj_desc_term*
d_desc_fact(
    struct dj_desc*            _session,
    const struct dj_desc_term* _term
)
{
    return d_desc_internal_fold_facts(_session,
                                      _term,
                                      NULL);
}

/**
 * @brief The first line of a text that is neither a fold line nor blank nor
 *        a comment, nor carries one on (DS145 C).
 *
 * @param[in] _lines  the text.
 * @param[in] _size   its size in bytes.
 * @return its number, or 0 for none.
 */
static int
d_internal_desc_fold_only(
    const char* _lines,
    size_t      _size
)
{
    int    number = 1;
    size_t at     = 0u;

    // each line
    while (at < _size)
    {
        const char*  end  = (const char*)memchr(_lines + at,
                                                '\n',
                                                _size - at);
        const size_t stop = (end != NULL) ? (size_t)(end - _lines) : _size;
        size_t       i    = at;

        // past its spaces
        while ( (i < stop) &&
                ( (_lines[i] == ' ')   ||
                  (_lines[i] == '\t')  ||
                  (_lines[i] == '\r') ) )
        {
            ++i;
        }

        // not blank, a comment, a line carried on, or a fold line
        if ( (i < stop)          &&
             (_lines[i] != '#')  &&
             (i == at)           &&
             ( (stop - i < 5u) ||
               (memcmp(_lines + i,
                       "fold ",
                       5) != 0) ) )
        {
            return number;
        }

        at = stop + 1u;
        ++number;
    }

    return 0;
}

/*
d_desc_fold_add
  The text checked to hold fold lines alone (d_internal_desc_fold_only), read
into the grammar (d_desc_internal_grammar_scoped), and kept on the session's
fold text, which d_desc_internal_compose reads after every grammar.
*/
int
d_desc_fold_add(
    struct dj_desc* _session,
    const char*     _lines,
    size_t          _size,
    char*           _why,
    size_t          _why_capacity
)
{
    // an empty text first
    if ( (_why != NULL) &&
         (_why_capacity != 0u) )
    {
        _why[0] = '\0';
    }

    // no session, or no text
    if ( (_session == NULL) ||
         (_lines == NULL) )
    {
        return -1;
    }

    const int other = d_internal_desc_fold_only(_lines,
                                                _size);

    // a line that is no fold line
    if (other != 0)
    {
        if ( (_why != NULL) &&
             (_why_capacity != 0u) )
        {
            (void)snprintf(_why,
                           _why_capacity,
                           "line %d: d_desc_fold_add takes fold lines alone",
                           other);
        }

        return other;
    }

    char* grown = (char*)realloc(_session->fold_text,
                                 _session->fold_size + _size + 2u);

    // no memory for it
    if (grown == NULL)
    {
        return -1;
    }

    _session->fold_text = grown;
    memcpy(grown + _session->fold_size,
           _lines,
           _size);
    grown[_session->fold_size + _size]      = '\n';
    grown[_session->fold_size + _size + 1u] = '\0';

    const int line = d_desc_internal_grammar_scoped(_session,
                                                    grown +
                                                        _session->fold_size,
                                                    _size + 1u,
                                                    NULL,
                                                    _why,
                                                    _why_capacity);

    // kept, where it loads
    _session->fold_size += (line == 0) ? _size + 1u : 0u;

    return line;
}

/*
d_desc_fold
  Whether the session folds; 0 with no session.
*/
unsigned
d_desc_fold(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? (unsigned)_session->fold : 0u;
}

/**
 * @brief Keeps the readings found, best first: by cost - the penalty and the
 *        filler words left out, each 1 (DS6 A) - then as found. A meaning read
 *        twice, by two ways to the same term ("name" a noun and a verb, {=name}
 *        either), is one reading, at the better cost of the two. Past
 *        D_CFG_DESC_READINGS, one better than the last kept takes its place.
 *        Where the session folds, each meaning is its fact's first (DS137 C),
 *        so two variants of a fact are one reading; each keeps what it said.
 *
 * @param[in,out] _session  the session: its folds.
 * @param[in,out] _report   the report: its readings and the count found.
 * @param[in]     _found    the results, a list.
 * @param[out]    _from     the result that read each kept reading, in step.
 */
static void
d_internal_desc_keep(
    struct dj_desc*               _session,
    struct dj_desc_report*        _report,
    const struct dj_desc_result*  _found,
    const struct dj_desc_result** _from
)
{
    size_t                        k = 0u;

    // each result
    for (const struct dj_desc_result* r = _found; r != NULL; r = r->next)
    {
        const unsigned             cost = (unsigned)r->penalty + r->ignored;
        const struct dj_desc_term* meaning = (_session->fold != 0u)
            ? d_desc_internal_fold_facts(_session,
                                         r->term,
                                         NULL)
            : r->term;

        // a meaning read already
        for (k = 0;
             ( (k < _report->count) &&
               (!d_desc_term_equal(_report->readings[k].meaning,
                                   meaning)) );
             ++k)
        {
        }

        // the same meaning: the better cost kept
        if (k < _report->count)
        {
            // the one kept was as good
            if (D_INTERNAL_DESC_COST(&_report->readings[k]) <= cost)
            {
                continue;
            }

            // else the one kept is taken out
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
             ( (k > 0u) &&
               (D_INTERNAL_DESC_COST(&_report->readings[k - 1u]) > cost) );
             --k)
        {
        }

        // a full report: worse than all its readings
        if (k >= (size_t)D_CFG_DESC_READINGS)
        {
            continue;
        }

        size_t n = (_report->count < (size_t)D_CFG_DESC_READINGS)
                       ? _report->count : (size_t)D_CFG_DESC_READINGS - 1u;

        // those after it move down
        for (; n > k; --n)
        {
            _report->readings[n] = _report->readings[n - 1u];
            _from[n]             = _from[n - 1u];
        }

        memset(&_report->readings[k],
               0,
               sizeof(_report->readings[k]));
        _report->readings[k].meaning = meaning;
        _report->readings[k].said    = r->term;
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

/**
 * @brief A kept reading's parts, and how its sentence was written as it reads
 *        it, from the result that read it, in the session's scratch.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _from     the result.
 * @param[in]     _mark     the sentence's mark, or 0.
 * @param[out]    _reading  the reading: its parts and what it saw.
 * @return 0, or D_DESC_BUDGET when the scratch is spent.
 */
static int
d_internal_desc_reading_of(
    struct dj_desc*              _session,
    const struct dj_desc_result* _from,
    uint8_t                      _mark,
    struct dj_desc_reading*      _reading
)
{
    // no memory for its parts
    if (d_desc_internal_reading_parts(_session,
                                      _from->trace,
                                      &_reading->parts,
                                      &_reading->part_count) != 0)
    {
        return D_DESC_BUDGET;
    }

    struct dj_desc_seen* kept =
        (struct dj_desc_seen*)d_desc_internal_arena_get(_session->scratch,
                                                        sizeof(*kept));

    // no memory for the reading
    if (kept == NULL)
    {
        return D_DESC_BUDGET;
    }

    memset(kept,
           0,
           sizeof(*kept));
    kept->evidence.mark     = _mark;
    kept->evidence.serial   = _from->serial;
    kept->evidence.grouping = _from->grouping;
    kept->evidence.values   = _from->values;
    kept->evidence.counts   = _from->counts;
    kept->ignored           = _from->skipped;
    d_internal_desc_evidence(_from->trace,
                             &kept->evidence);
    _reading->seen = &kept->evidence;

    return 0;
}

/**
 * @brief The chart reader's readings of tokens, for a session told to read with
 *        it, as the parser's oracle: as one category, then the other, a
 *        question's first; when nothing reads them, what is said of where
 *        reading stopped (_say 1) is of the category that read further, the
 *        first on a tie.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _tokens   the tokens.
 * @param[in]     _count    how many.
 * @param[in]     _order    the two categories, in the order to read them.
 * @param[in,out] _report   the report: its message when nothing reads.
 * @param[in]     _say      1 to say why nothing read, else 0.
 * @param[out]    _found    the results.
 * @return D_DESC_OK; D_DESC_NO_READING; D_DESC_BUDGET; or D_DESC_BAD_ARGUMENT
 *         for a grammar whose category can begin with itself, which the chart
 *         reader does not read.
 */
static int
d_internal_desc_chart_tokens(
    struct dj_desc*             _session,
    const struct dj_desc_token* _tokens,
    size_t                      _count,
    const uint32_t*             _order,
    struct dj_desc_report*      _report,
    int                         _say,
    struct dj_desc_result**     _found
)
{
    struct dj_desc_chart  chart = { 0 };
    struct dj_desc_chart  farthest = { 0 };

    _session->read_with = (uint8_t)D_DESC_READER_CHART;

    // a grammar whose category can begin with itself
    if (_session->grammar.left != 0u)
    {
        return D_DESC_BAD_ARGUMENT;
    }

    memset(&farthest,
           0,
           sizeof(farthest));

    // the start the mark asks for, then the other
    for (int round = 0;
         ( (round < 2) &&
           (*_found == NULL) );
         ++round)
    {
        // no memory for the chart
        if (d_desc_internal_chart_open(_session,
                                       &chart,
                                       _tokens,
                                       _count) != 0)
        {
            return D_DESC_BUDGET;
        }

        *_found = d_desc_internal_chart_read(_session,
                                             &chart,
                                             _order[round]);

        // a chart past the budget
        if (chart.spent)
        {
            return D_DESC_BUDGET;
        }

        // the chart that read furthest is the one kept
        if ( (round == 0) ||
             (chart.far > farthest.far) )
        {
            farthest = chart;
        }
    }

    // a reading found
    if (*_found != NULL)
    {
        return D_DESC_OK;
    }

    return _say ? d_internal_desc_unread(_session,
                                         &farthest,
                                         _tokens,
                                         _count,
                                         _report)
                : D_DESC_NO_READING;
}

/**
 * @brief Tokens read with the GLR parser, its tables' conflicts no line
 *        declares counted in the report (DS142 C); where its tables could not
 *        be made, past their budget, with the chart reader, the report saying
 *        so (fallback).
 *
 * @param[in,out] _session  the session.
 * @param[in]     _tokens   the tokens.
 * @param[in]     _count    how many.
 * @param[in]     _order    the two categories, in the order to read them.
 * @param[in,out] _report   the report: undeclared and fallback.
 * @param[in]     _say      1 to say why nothing read, else 0.
 * @param[out]    _found    the results.
 * @param[out]    _stop     where the parser stopped.
 * @return as d_desc_internal_glr_read, or d_internal_desc_chart_tokens.
 */
static int
d_internal_desc_glr_or_chart(
    struct dj_desc*             _session,
    const struct dj_desc_token* _tokens,
    size_t                      _count,
    const uint32_t*             _order,
    struct dj_desc_report*      _report,
    int                         _say,
    struct dj_desc_result**     _found,
    struct dj_desc_stop*        _stop
)
{
    const struct dj_desc_lr_finding* f  = NULL;
    const struct dj_desc_lr*         lr = NULL;

    // no tables: the chart reader
    if (d_desc_internal_glr_lr(_session,
                               &lr) != D_DESC_OK)
    {
        _report->fallback   = 1u;
        _session->read_with = (uint8_t)D_DESC_READER_CHART;

        return d_internal_desc_chart_tokens(_session,
                                            _tokens,
                                            _count,
                                            _order,
                                            _report,
                                            _say,
                                            _found);
    }

    const size_t n = d_desc_lr_findings(lr,
                                        &f);

    // each conflict no line declares, counted
    for (size_t i = 0; i < n; ++i)
    {
        // one, while the count holds it
        if ( (f[i].kind == D_DESC_LR_UNDECLARED) &&
             (_report->undeclared < 0xFFFFu) )
        {
            ++_report->undeclared;
        }
    }

    return d_desc_internal_glr_read(_session,
                                    _tokens,
                                    _count,
                                    _order[0],
                                    _order[1],
                                    _found,
                                    _stop);
}

/**
 * @brief Reads tokens as one category, then the other: a question's first. Step
 *        5's parser reads both in one parse, every grammar desc loads; when
 *        nothing reads them, what is said of where reading stopped (_say 1) is
 *        from the parse's own failure report, its furthest token and what could
 *        have come there (DS8 A). The chart reader reads only for a session
 *        told to read with it, as the parser's oracle.
 *
 * @note Each reading kept has its parts and how it saw the sentence written;
 *       the report's evidence is the first's until the readings are ranked.
 *       What the parser made of tokens it could not read goes back to the
 *       scratch before the message is written.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _tokens   the tokens.
 * @param[in]     _count    how many.
 * @param[in,out] _report   the report.
 * @param[in]     _say      1 to say why nothing read, else 0.
 * @return D_DESC_OK, D_DESC_NO_READING, D_DESC_BUDGET, or what the reader
 *         answered.
 */
static int
d_internal_desc_read_tokens(
    struct dj_desc*             _session,
    const struct dj_desc_token* _tokens,
    size_t                      _count,
    struct dj_desc_report*      _report,
    int                         _say
)
{
    const struct dj_desc_result*  from[D_CFG_DESC_READINGS] = { 0 };
    struct dj_desc_chart          chart = { 0 };
    struct dj_desc_stop           stop = { 0 };
    struct dj_desc_result*        found = NULL;
    uint32_t                      order[2] = { 0 };
    int                           status = 0;
#if (D_INTERNAL_ARENA_MARKS == 1)
    struct dj_arena_mark          mark = d_arena_mark_get(_session->scratch);
#endif

    order[0] = (_report->seen.mark == '?') ? _session->grammar.question
                                           : _session->grammar.sentence;
    order[1] = (_report->seen.mark == '?') ? _session->grammar.sentence
                                           : _session->grammar.question;

    // the chart reader, or the GLR parser
    if (_session->reader == D_DESC_READER_CHART)
    {
        status = d_internal_desc_chart_tokens(_session,
                                              _tokens,
                                              _count,
                                              order,
                                              _report,
                                              _say,
                                              &found);
    }
    else
    {
        _session->read_with = (uint8_t)D_DESC_READER_GLR;
        status              = d_internal_desc_glr_or_chart(_session,
                                                           _tokens,
                                                           _count,
                                                           order,
                                                           _report,
                                                           _say,
                                                           &found,
                                                           &stop);

        // the parser read nothing: the chart explains why
        if ( (status == D_DESC_NO_READING) &&
             (_say) )
        {
#if (D_INTERNAL_ARENA_MARKS == 1)
            // what the parser made of tokens it could not read goes back to
            // the scratch, before the message is written
            (void)d_arena_rewind(_session->scratch,
                                 mark);
#endif

            if (d_desc_internal_chart_open(_session,
                                           &chart,
                                           _tokens,
                                           _count) != 0)
            {
                return D_DESC_BUDGET;
            }

            chart.far            = stop.far;
            chart.refused        = stop.refused;
            chart.expected_count = stop.expected_count;
            memcpy(chart.expected,
                   stop.expected,
                   sizeof(stop.expected[0]) * stop.expected_count);
            memcpy(chart.expected_word,
                   stop.expected_word,
                   sizeof(stop.expected_word[0]) * stop.expected_count);

            return d_internal_desc_unread(_session,
                                          &chart,
                                          _tokens,
                                          _count,
                                          _report);
        }
    }

    if (status != D_DESC_OK)
    {
        return status;
    }

    d_internal_desc_keep(_session,
                         _report,
                         found,
                         from);

    // each reading kept, made whole
    for (size_t k = 0; k < _report->count; ++k)
    {
        if (d_internal_desc_reading_of(_session,
                                       from[k],
                                       _report->seen.mark,
                                       &_report->readings[k]) != 0)
        {
            return D_DESC_BUDGET;
        }
    }

    _report->seen = *_report->readings[0].seen;

    return D_DESC_OK;
}

// dj_internal_desc_near
//   struct: the nearest candidates so far: at most two, nearest first.
struct dj_internal_desc_near
{
    const char** out;          // the candidates
    size_t       capacity;     // how many out holds
    size_t       n;            // how many it holds
    unsigned     distance[2];  // each one's distance from the word
    unsigned     most;         // the farthest a candidate may be
};

#if D_CFG_DESC_SUGGEST

/**
 * @brief One candidate weighed against the word, kept when it is among the two
 *        nearest, the earlier on a tie.
 *
 * @note A candidate too far is still kept when the typed word, three letters or
 *       more, begins it, and it is at most three letters longer: "keep",
 *       "keeper".
 *
 * @param[in,out] _near       the nearest so far.
 * @param[in]     _word       the word typed.
 * @param[in]     _size       its size in bytes.
 * @param[in]     _candidate  the candidate; the word itself is passed by.
 */
static void
d_internal_desc_consider(
    struct dj_internal_desc_near* _near,
    const char*                   _word,
    size_t                        _size,
    const char*                   _candidate
)
{
    size_t   size = strlen(_candidate);

    // the word itself is passed by
    if ( (size == _size) &&
         (memcmp(_candidate,
                 _word,
                 size) == 0) )
    {
        return;
    }

    unsigned d = d_desc_internal_distance(_word,
                                          _size,
                                          _candidate,
                                          size,
                                          _near->most);

    // too far, unless the typed word begins it: "keep", "keeper"
    if (d > _near->most)
    {
        // too far, and not a word the typed one begins
        if ( (_size < 3u)         ||
             (size <= _size)      ||
             (size - _size > 3u)  ||
             (memcmp(_candidate,
                     _word,
                     _size) != 0) )
        {
            return;
        }

        d = (unsigned)(size - _size);
    }

    // each candidate kept, for this one
    for (size_t k = 0; k < _near->n; ++k)
    {
        if (strcmp(_near->out[k],
                   _candidate) == 0)
        {
            return;
        }
    }

    // keep the two nearest, the earlier on a tie
    if ( (_near->n < _near->capacity) &&
         (_near->n < 2u) )
    {
        _near->out[_near->n]      = _candidate;
        _near->distance[_near->n] = d;
        ++_near->n;
    }
    else if ( (_near->n != 0u) &&
              (d < _near->distance[_near->n - 1u]) )
    {
        _near->out[_near->n - 1u]      = _candidate;
        _near->distance[_near->n - 1u] = d;
    }
    else
    {
        return;
    }

    if ( (_near->n == 2u) &&
         (_near->distance[1] < _near->distance[0]) )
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

/**
 * @brief The words nearest a word: every one-word key of every layer, each
 *        source's lemmas of one word, and every word a construction says
 *        itself; the farthest a third of the word's length, 1 at least and
 *        D_CFG_DESC_SUGGEST_DISTANCE at most.
 *
 * @param[in]  _session   the session.
 * @param[in]  _word      the word.
 * @param[in]  _size      its size in bytes.
 * @param[out] _out       the nearest, nearest first.
 * @param[in]  _capacity  how many _out holds.
 * @return how many, two at most.
 */
static size_t
d_internal_desc_nearest(
    const struct dj_desc* _session,
    const char*           _word,
    size_t                _size,
    const char**          _out,
    size_t                _capacity
)
{
    struct dj_internal_desc_near    near = { 0 };
    const struct dj_desc_entry*     entry = NULL;

    near.out         = _out;
    near.capacity    = _capacity;
    near.n           = 0;
    near.distance[0] = 99u;
    near.distance[1] = 99u;
    near.most        = (unsigned)(_size / 3u);

    // at least one letter's distance
    if (near.most < 1u)
    {
        near.most = 1u;
    }

    // at most the configured distance
    if (near.most > D_CFG_DESC_SUGGEST_DISTANCE)
    {
        near.most = D_CFG_DESC_SUGGEST_DISTANCE;
    }

    // each lexicon's words of one word
    for (size_t l = 0; l < _session->layer_count; ++l)
    {
        const struct dj_desc_lexicon* lexicon = _session->layers[l];

        for (size_t i = 0; i < lexicon->item_count; ++i)
        {
            // a word whose entry is not dead
            if ( (lexicon->items[i].words == 1u) &&
                 (!lexicon->dead[lexicon->items[i].entry]) )
            {
                d_internal_desc_consider(&near,
                                         _word,
                                         _size,
                                         lexicon->items[i].key);
            }
        }

        // a source's words, as it stands: its lemmas of one word
        for (size_t i = 0;
             ( (lexicon->source != NULL)         &&
               (lexicon->source->entry != NULL)  &&
               ( (entry = lexicon->source->entry(lexicon->source->context,
                                                 i)) != NULL ) );
             ++i)
        {
            // and its lemma, if it is one word
            if ( (entry->lemma != NULL) &&
                 (strchr(entry->lemma,
                         ' ') == NULL) )
            {
                d_internal_desc_consider(&near,
                                         _word,
                                         _size,
                                         entry->lemma);
            }
        }
    }

    // each word a construction says itself
    for (size_t i = 0; i < _session->grammar.elem_count; ++i)
    {
        if (_session->grammar.elems[i].type == D_DESC_ELEM_LIT)
        {
            d_internal_desc_consider(&near,
                                     _word,
                                     _size,
                                     d_desc_symbol_text(
                                         _session,
                                         _session->grammar.elems[i].symbol));
        }
    }

    return near.n;
}

/**
 * @brief The first word no lexicon had, anywhere in a term, depth first.
 *
 * @param[in] _term  the term, or `NULL`.
 * @return the symbol marked new, or `NULL` for none.
 */
static const struct dj_desc_term*
d_internal_desc_first_new(
    const struct dj_desc_term* _term
)
{
    const struct dj_desc_term*   found = NULL;

    // no term holds no new word
    if (_term == NULL)
    {
        return NULL;
    }

    // a word no lexicon had
    if ( (_term->kind == D_DESC_TERM_SYMBOL) &&
         (_term->flags & D_DESC_TERM_FLAG_NEW) )
    {
        return _term;
    }

    // else the first in a list
    if (_term->kind == D_DESC_TERM_LIST)
    {
        for (size_t i = 0; i < _term->count; ++i)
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

#endif  // D_CFG_DESC_SUGGEST

/**
 * @brief Reads a sentence: tokenized, its mark remembered and not read, its
 *        tokens read (d_internal_desc_read_tokens); every other way of its
 *        contractions; the chart reader's reading without fillers; a suggestion
 *        where nothing read and _suggest asks; and the readings ranked.
 *
 * @param[in,out] _session  the session: its text is the sentence's.
 * @param[in]     _text     the sentence.
 * @param[in]     _size     its size in bytes.
 * @param[out]    _report   the report, zeroed first.
 * @param[in]     _suggest  1 to suggest a sentence where nothing reads, else 0.
 * @return the report's status.
 */
static int
d_internal_desc_read(
    struct dj_desc*        _session,
    const char*            _text,
    size_t                 _size,
    struct dj_desc_report* _report,
    int                    _suggest
);

/**
 * @brief Joins another way's readings to a report (L30 B): a meaning it has
 *        already counts once; the rest go in by cost, best first, the worst
 *        falling off past D_CFG_DESC_READINGS. A report with none takes the
 *        other whole; the evidence is the best reading's.
 *
 * @param[in,out] _into  the report.
 * @param[in]     _from  the other way's.
 */
static void
d_internal_desc_join_ways(
    struct dj_desc_report*       _into,
    const struct dj_desc_report* _from
)
{
    uint32_t size = _into->size;
    size_t   k = 0u;

    // no readings yet: these
    if (_into->count == 0u)
    {
        *_into      = *_from;
        _into->size = size;

        return;
    }

    // how the sentence was written is the first reading's, once ranked
    _into->found = (uint16_t)(_into->found + (_from->found - _from->count));

    // each reading of the other way
    for (size_t i = 0; i < _from->count; ++i)
    {
        for (k = 0;
             ( (k < _into->count) &&
               (!d_desc_term_equal(_into->readings[k].meaning,
                                   _from->readings[i].meaning)) );
             ++k)
        {
        }

        // a meaning read already
        if (k < _into->count)
        {
            continue;
        }

        ++_into->found;

        // after every reading as good
        for (k = _into->count;
             ( (k > 0u) &&
               (D_INTERNAL_DESC_COST(&_into->readings[k - 1u]) >
                D_INTERNAL_DESC_COST(&_from->readings[i])) );
             --k)
        {
        }

        // a full report: worse than all its readings
        if (k >= (size_t)D_CFG_DESC_READINGS)
        {
            continue;
        }

        const size_t n = (_into->count < (size_t)D_CFG_DESC_READINGS)
                             ? _into->count : (size_t)D_CFG_DESC_READINGS - 1u;
        memmove(&_into->readings[k + 1u],
                &_into->readings[k],
                (n - k) * sizeof(_into->readings[0]));
        _into->readings[k] = _from->readings[i];
        _into->count       = (uint16_t)(n + 1u);
    }

    return;
}

/**
 * @brief The readings of a sentence whose first way read nothing, each the
 *        cheapest way's cost less (DS149 A's mend): a way's cost ranks it
 *        against a commoner way that reads too, so where none of those
 *        reads, the cheapest way that reads costs nothing more than its
 *        readings do ("the stack's size", the possessive alone, as before a
 *        word's 's read as "is" too).
 *
 * @param[in,out] _report  the report: its readings, the other ways'.
 * @param[in]     _least   the cheapest way's cost: 0 where the first way
 *                         read, ~0u where no way did, each for nothing.
 */
static void
d_internal_desc_ways_least(
    struct dj_desc_report* _report,
    unsigned               _least
)
{
    size_t k = 0u;

    // each reading, the cheapest way's cost less, none below 0
    for (k = 0;
         ( (_least != ~0u) &&
           (k < _report->count) );
         ++k)
    {
        _report->readings[k].penalty =
            (uint16_t)( (_report->readings[k].penalty > _least)
                            ? (_report->readings[k].penalty - _least)
                            : 0u );
    }

    return;
}

/**
 * @brief A sentence with contractions read more than one way ("it's": it is or
 *        it has) is read every other way, the first D_CFG_DESC_CONTRACTIONS of
 *        them each way, and what each way reads joins the report
 *        (d_internal_desc_join_ways): the grammar chooses. A way costs as many
 *        as the places of the ways it takes (the language lists the commoner
 *        first), so where two ways read, the commoner is the better reading,
 *        not an ambiguity ("what's on top?" is what is, not what has); where
 *        the first reads nothing, the cheapest way that reads costs nothing
 *        (d_internal_desc_ways_least).
 *
 * @param[in,out] _session  the session: its ways, back to the first after.
 * @param[in]     _text     the sentence.
 * @param[in]     _size     its size in bytes.
 * @param[in,out] _report   the report.
 * @param[in]     _status   the first way's status.
 * @return the report's status: D_DESC_OK once any way reads.
 */
static int
d_internal_desc_other_ways(
    struct dj_desc*        _session,
    const char*            _text,
    size_t                 _size,
    struct dj_desc_report* _report,
    int                    _status
)
{
    struct dj_desc_report other = { 0 };
    uint8_t                 ways[D_CFG_DESC_CONTRACTIONS + 1] = { 0 };
    size_t                  seen   = _session->ambiguous;
    size_t                  combos = 1;
    size_t                  k = 0u;
    size_t                  rest = 0u;
    unsigned                cost = 0u;
    unsigned                least = (_status == D_DESC_OK) ? 0u : ~0u;

    seen = (seen < (size_t)D_CFG_DESC_CONTRACTIONS)
               ? seen : (size_t)D_CFG_DESC_CONTRACTIONS;

    // the ways each ambiguous form reads
    for (k = 0; k < seen; ++k)
    {
        ways[k]  = _session->ways[k];
        combos  *= ways[k];
    }

    struct dj_desc_token* tokens =
        (struct dj_desc_token*)d_desc_internal_arena_get(
            _session->scratch,
            sizeof(*tokens) * (D_CFG_DESC_TOKENS + 1u));

    // each other way of reading them, its cost the ways' sum
    for (size_t c = 1;
         ( (c < combos) &&
           (tokens != NULL) );
         ++c)
    {
        // this way's choice for each form
        for (k = 0, rest = c, cost = 0; k < seen; ++k)
        {
            _session->way[k]  = (uint8_t)(rest % ways[k]);
            cost             += _session->way[k];
            rest             /= ways[k];
        }

        size_t count = d_desc_internal_tokenize(_session,
                                                _text,
                                                _size,
                                                tokens,
                                                D_CFG_DESC_TOKENS);

        // no tokens, or too many
        if ( (count == 0u) ||
             (count > D_CFG_DESC_TOKENS) )
        {
            continue;
        }

        // its mark, as the first way's was, is not read
        count -= ( (_report->seen.mark != 0u) &&
                   (tokens[count - 1u].kind == D_DESC_TOKEN_PUNCT) );

        memset(&other,
               0,
               sizeof(other));
        other.size      = _report->size;
        other.seen.mark = _report->seen.mark;

        // this way reads: its readings at their cost
        if (d_internal_desc_read_tokens(_session,
                                        tokens,
                                        count,
                                        &other,
                                        0) == D_DESC_OK)
        {
            for (k = 0; k < other.count; ++k)
            {
                other.readings[k].penalty =
                    (uint16_t)(other.readings[k].penalty + cost);
            }

            d_internal_desc_join_ways(_report,
                                      &other);
            _status = D_DESC_OK;
            least   = (cost < least) ? cost : least;
        }
    }

    // the first way read nothing: the cheapest that read costs nothing more
    d_internal_desc_ways_least(_report,
                               least);

    memset(_session->way,
           0,
           sizeof(_session->way));

    return _status;
}

/**
 * @brief How much of a receiver's domain a domain names, when the receiver's is
 *        within it - the domain itself, or a part of it: "container.stack" is
 *        within "container".
 *
 * @param[in] _receiver  the receiver's domain.
 * @param[in] _domain    the domain.
 * @return the domain's length, or 0 when it is not within it.
 */
static size_t
d_internal_desc_within(
    const char* _receiver,
    const char* _domain
)
{
    size_t n = strlen(_domain);

    return ( (n != 0u)          &&
             (strncmp(_receiver,
                      _domain,
                      n) == 0)  &&
             ( (_receiver[n] == '\0') ||
               (_receiver[n] == '.') ) ) ? n : 0u;
}

/**
 * @brief The sense a word with senses in other domains has in a domain: the
 *        nearest domain's that the domain is within, or the word's own.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _word     the word: its symbol, and its items, domain and
 *                          sense in pairs.
 * @param[in]     _domain   the receiver's domain, or `NULL`.
 * @return the sense's symbol.
 */
static uint32_t
d_internal_desc_sense_in(
    struct dj_desc*            _session,
    const struct dj_desc_term* _word,
    const char*                _domain
)
{
    uint32_t sense = _word->symbol;
    size_t   most  = 0;
    size_t   n = 0u;

    // each sense, for the one most within the domain
    for (size_t i = 0;
         ( (_domain != NULL) &&
           (i + 1u < _word->count) );
         i += 2u)
    {
        n = d_internal_desc_within(_domain,
                                   d_desc_symbol_text(_session,
                                                      _word->items[i]->symbol));

        if (n > most)
        {
            most  = n;
            sense = _word->items[i + 1u]->symbol;
        }
    }

    return sense;
}

/**
 * @brief A term as a domain takes it: copied where a word in it has senses, and
 *        itself where none does.
 *
 * @param[in,out] _session  the session, for its scratch.
 * @param[in]     _term     the term, or `NULL`.
 * @param[in]     _domain   the receiver's domain.
 * @param[in,out] _spent    set to 1 when the scratch is spent.
 * @return the term, or `NULL` with *_spent set.
 */
static const struct dj_desc_term*
d_internal_desc_scope_term(
    struct dj_desc*            _session,
    const struct dj_desc_term* _term,
    const char*                _domain,
    int*                       _spent
)
{
    const struct dj_desc_term**   items = NULL;
    const struct dj_desc_term*    item = NULL;

    // a term with no senses below it
    if ( (_term == NULL) ||
         ( (!(_term->flags & D_DESC_TERM_FLAG_SENSES)) &&
           (_term->kind != D_DESC_TERM_LIST) ) )
    {
        return _term;
    }

    // each item, scoped
    for (size_t i = 0;
         ( (_term->kind == D_DESC_TERM_LIST) &&
           (i < _term->count) );
         ++i)
    {
        item = d_internal_desc_scope_term(_session,
                                          _term->items[i],
                                          _domain,
                                          _spent);

        // the first item changed: the items copied
        if ( (item != _term->items[i])  &&
             (items == NULL)            &&
             (!*_spent) )
        {
            items = (const struct dj_desc_term**)d_desc_internal_arena_get(
                        _session->scratch,
                        sizeof(*items) * _term->count);
            *_spent = (items == NULL);

            for (size_t j = 0;
                 ( (items != NULL) &&
                   (j < i) );
                 ++j)
            {
                items[j] = _term->items[j];
            }
        }

        // no memory
        if (*_spent)
        {
            return NULL;
        }

        if (items != NULL)
        {
            items[i] = item;
        }
    }

    // nothing changed
    if ( (items == NULL) &&
         (!(_term->flags & D_DESC_TERM_FLAG_SENSES)) )
    {
        return _term;
    }

    struct dj_desc_term* copy = d_desc_internal_term_new(_session->scratch,
                                                         _term->kind);
    *_spent = (copy == NULL);

    // no memory for the copy
    if (copy == NULL)
    {
        return NULL;
    }

    *copy = *_term;

    // a word of senses: the sense the domain chose
    if (_term->flags & D_DESC_TERM_FLAG_SENSES)
    {
        copy->symbol = d_internal_desc_sense_in(_session,
                                                _term,
                                                _domain);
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
  A meaning as a receiver of a domain takes it (L21 A): each word with senses in
other domains in the sense of the nearest domain the receiver's is within, or in
its own; the meaning itself when it holds no senses. `NULL` when the scratch is
spent.
*/
const struct dj_desc_term*
d_desc_scope_meaning(
    struct dj_desc*            _session,
    const struct dj_desc_term* _meaning,
    const char*                _domain
)
{
    int                        spent = 0;

    // no session
    if (_session == NULL)
    {
        return NULL;
    }

    const struct dj_desc_term* scoped = d_internal_desc_scope_term(_session,
                                                                   _meaning,
                                                                   _domain,
                                                                   &spent);

    return spent ? NULL : scoped;
}

/**
 * @brief Whether a term is (NAME WORD), WORD one of _words: (pronoun you),
 *        (modal can).
 *
 * @param[in] _session  the session.
 * @param[in] _term     the term, or `NULL`.
 * @param[in] _name     the part's name.
 * @param[in] _words    the words it may hold, `NULL` after the last.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_polite_is(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    const char*                _name,
    const char* const*         _words
)
{
    const struct dj_desc_term* word = d_desc_term_item(_term,
                                                       1);

    // not (NAME WORD)
    if ( !d_desc_term_is(_session,
                         _term,
                         _name)  ||
         (_term->count != 2u)    ||
         (word == NULL)          ||
         (word->kind != D_DESC_TERM_SYMBOL) )
    {
        return 0;
    }

    // WORD, one of them
    for (size_t i = 0; _words[i] != NULL; ++i)
    {
        if (strcmp(d_desc_symbol_text(_session,
                                      word->symbol),
                   _words[i]) == 0)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether a part holds (pronoun WORD), WORD one of _words: (subj
 *        (pronoun you)), (obj (pronoun you)).
 *
 * @param[in] _session  the session.
 * @param[in] _part     the part, or `NULL`.
 * @param[in] _words    the words, `NULL` after the last.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_polite_who(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _part,
    const char* const*         _words
)
{
    return ( (_part != NULL)       &&
             (_part->count == 2u)  &&
             d_internal_desc_polite_is(_session,
                                       d_desc_term_item(_part,
                                                        1),
                                       "pronoun",
                                       _words) ) ? 1 : 0;
}

/**
 * @brief "can you push 5?", and "could you", "will you" and "would you": the
 *        clause without "you" and its modal, as a command's (DS98 A).
 *
 * @param[in,out] _session  the session: the clause is made in its scratch.
 * @param[in]     _clause   the question's clause.
 * @return the command's clause, or `NULL` when it is no such request.
 */
static const struct dj_desc_term*
d_internal_desc_polite_asked(
    struct dj_desc*            _session,
    const struct dj_desc_term* _clause
)
{
    static const char* const   you[]    = { "you", NULL };
    static const char* const   asking[] = { "can", "could", "will", "would",
                                            NULL };
    static const char* const   future[] = { "future", NULL };
    const struct dj_desc_term* kept[D_INTERNAL_DESC_POLITE_PARTS];
    const struct dj_desc_term* subj  = d_desc_term_part(_session,
                                                        _clause,
                                                        "subj");
    const struct dj_desc_term* modal = d_desc_term_part(_session,
                                                        _clause,
                                                        "modal");
    size_t                     n     = 0u;

    // "will you", which says (tense future) where a modal would stand (L26
    // B), asks as "would you" does
    if (modal == NULL)
    {
        modal = d_desc_term_part(_session,
                                 _clause,
                                 "tense");
    }

    // "you" and a modal of asking, or the future
    if ( !d_internal_desc_polite_who(_session,
                                     subj,
                                     you) ||
         ( !d_internal_desc_polite_is(_session,
                                      modal,
                                      "modal",
                                      asking) &&
           !d_internal_desc_polite_is(_session,
                                      modal,
                                      "tense",
                                      future) ) )
    {
        return NULL;
    }

    // each part but those two
    for (size_t i = 0; i < _clause->count; ++i)
    {
        if ( (_clause->items[i] != subj) &&
             (_clause->items[i] != modal) )
        {
            kept[n++] = _clause->items[i];
        }
    }

    return d_desc_term_list(_session,
                            kept,
                            n);
}

/**
 * @brief "I want to push 5", "I want you to push 5" and "I would like to push
 *        5": the clause wanted, as a command's (DS98 A); and so "I need to
 *        push 5", "I need you to push 5" and "you have to push 5" (DS217 A).
 *
 * @param[in] _session  the session.
 * @param[in] _clause   the statement's clause.
 * @return the command's clause, or `NULL` when it is no such request.
 */
static const struct dj_desc_term*
d_internal_desc_polite_said(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _clause
)
{
    static const char* const   you[]   = { "you", NULL };
    static const char* const   me[]    = { "I", NULL };
    static const char* const   would[] = { "would", NULL };
    const struct dj_desc_term* verb    = d_desc_term_item(_clause,
                                                          1);
    const struct dj_desc_term* subj    = d_desc_term_part(_session,
                                                          _clause,
                                                          "subj");
    const struct dj_desc_term* modal   = d_desc_term_part(_session,
                                                          _clause,
                                                          "modal");
    const struct dj_desc_term* obj     = d_desc_term_part(_session,
                                                          _clause,
                                                          "obj");
    const struct dj_desc_term* to      = d_desc_term_part(_session,
                                                          _clause,
                                                          "to");
    const struct dj_desc_term* wanted  = d_desc_term_item(to,
                                                          1);
    const char*                said    =
        ( (verb != NULL) &&
          (verb->kind == D_DESC_TERM_SYMBOL) ) ? d_desc_symbol_text(
                                                     _session,
                                                     verb->symbol)
                                               : "";
    const int                  wants   = ( (modal == NULL) &&
                                           ( (strcmp(said,
                                                     "want") == 0) ||
                                             (strcmp(said,
                                                     "need") == 0) ) ) ? 1 : 0;
    const int                  has     = ( (modal == NULL)  &&
                                           (obj == NULL)    &&
                                           (strcmp(said,
                                                   "have") == 0) ) ? 1 : 0;
    const int                  likes   = ( (obj == NULL)  &&
                                           d_internal_desc_polite_is(
                                               _session,
                                               modal,
                                               "modal",
                                               would)     &&
                                           (strcmp(said,
                                                   "like") == 0) ) ? 1 : 0;

    // I, or you who have to, to a clause of no subject, and "you" or nothing
    // besides
    return ( (wants || likes || has)               &&
             d_internal_desc_polite_who(_session,
                                        subj,
                                        has ? you
                                            : me)  &&
             (to != NULL)                          &&
             (to->count == 2u)                     &&
             d_desc_term_is(_session,
                            wanted,
                            "clause")              &&
             (d_desc_term_part(_session,
                               wanted,
                               "subj") == NULL)    &&
             ( (obj == NULL) ||
               d_internal_desc_polite_who(_session,
                                          obj,
                                          you) )   &&
             ( _clause->count ==
               4u + ( (modal != NULL) ? 1u : 0u ) +
               ( (obj != NULL) ? 1u : 0u ) ) ) ? wanted : NULL;
}

/**
 * @brief Whether a term is a symbol, one of _words.
 *
 * @param[in] _session  the session.
 * @param[in] _term     the term, or `NULL`.
 * @param[in] _words    the words, `NULL` after the last.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_word_is(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    const char* const*         _words
)
{
    // not a symbol
    if ( (_term == NULL) ||
         (_term->kind != D_DESC_TERM_SYMBOL) )
    {
        return 0;
    }

    // one of them
    for (size_t i = 0; _words[i] != NULL; ++i)
    {
        if (strcmp(d_desc_symbol_text(_session,
                                      _term->symbol),
                   _words[i]) == 0)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief A question said under a verb of telling or knowing, as the question
 *        it asks, for every receiver (DS110 C). "tell me how big the stack
 *        is" and "show me what the stack holds" mean (command (clause tell|show
 *        (obj (pronoun I)) (that (question ...)))); "do you know what is on
 *        top?", (question (clause know (subj (pronoun you)) (that (question
 *        ...)))); "I want to know what is on top", which DS98 A makes
 *        (command (clause know (that (question ...)))); and "I wonder what is
 *        on top", (statement (clause wonder (subj (pronoun I)) (that (question
 *        ...)))). Each is handed on as (question ...); the meaning read stays
 *        as it was said. "not", a tense, a modal, anything else said, or
 *        another verb leaves it as it is.
 *
 * @param[in] _session  the session.
 * @param[in] _meaning  the meaning, a request asked politely already its
 *                      command (d_internal_desc_polite).
 * @return the question; _meaning when it is no such request.
 */
static const struct dj_desc_term*
d_internal_desc_asked(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _meaning
)
{
    static const char* const   told[]     = { "tell", "show", NULL };
    static const char* const   known[]    = { "know", NULL };
    static const char* const   wondered[] = { "wonder", NULL };
    static const char* const   you[]      = { "you", NULL };
    static const char* const   me[]       = { "I", NULL };
    const struct dj_desc_term* clause  = d_desc_term_item(_meaning,
                                                          1);
    const struct dj_desc_term* verb    = d_desc_term_item(clause,
                                                          1);
    const struct dj_desc_term* that    = d_desc_term_part(_session,
                                                          clause,
                                                          "that");
    const struct dj_desc_term* asked   = d_desc_term_item(that,
                                                          1);
    const struct dj_desc_term* obj     = d_desc_term_part(_session,
                                                          clause,
                                                          "obj");
    const struct dj_desc_term* subj    = d_desc_term_part(_session,
                                                          clause,
                                                          "subj");
    const int                  command = d_desc_term_is(_session,
                                                        _meaning,
                                                        "command");
    const int                  question = d_desc_term_is(_session,
                                                         _meaning,
                                                         "question");
    const int                  stated   = d_desc_term_is(_session,
                                                         _meaning,
                                                         "statement");

    // (command CLAUSE), (question CLAUSE) or (statement CLAUSE), what it says
    // under its verb a question
    if ( (_meaning == NULL)                  ||
         (_meaning->count != 2u)             ||
         ( (!command)   &&
           (!question)  &&
           (!stated) )                       ||
         (!d_desc_term_is(_session,
                          clause,
                          "clause"))         ||
         (verb == NULL)                      ||
         (verb->kind != D_DESC_TERM_SYMBOL)  ||
         (that == NULL)                      ||
         (that->count != 2u)                 ||
         (!d_desc_term_is(_session,
                          asked,
                          "question")) )
    {
        return _meaning;
    }

    // tell me, show me: the verb, "me" its object, and the question alone
    if ( command                         &&
         (subj == NULL)                  &&
         (clause->count == 4u)           &&
         d_internal_desc_polite_who(_session,
                                    obj,
                                    me)  &&
         d_internal_desc_word_is(_session,
                                 verb,
                                 told) )
    {
        return asked;
    }

    // I wonder: the verb, "I", and the question alone
    if (stated)
    {
        return ( d_internal_desc_word_is(_session,
                                         verb,
                                         wondered)  &&
                 d_internal_desc_polite_who(_session,
                                            subj,
                                            me)     &&
                 (clause->count == 4u) ) ? asked : _meaning;
    }

    // do you know, I want to know: know and the question, with "you" asked
    // or nothing commanded
    return ( d_internal_desc_word_is(_session,
                                     verb,
                                     known)  &&
             (obj == NULL)                   &&
             ( ( command         &&
                 (subj == NULL)  &&
                 (clause->count == 3u) ) ||
               ( question                         &&
                 d_internal_desc_polite_who(_session,
                                            subj,
                                            you)  &&
                 (clause->count == 4u) ) ) ) ? asked : _meaning;
}

/**
 * @brief A request asked politely, as the command it is, for every receiver
 *        (DS98 A). "can you push 5?", and "could you", "will you" and "would
 *        you", ask (question (clause V (subj (pronoun you)) ... (modal M))):
 *        (command (clause V ...)). "I want to push 5", "I want you to push 5"
 *        and "I would like to push 5" say (statement (clause want (subj
 *        (pronoun I)) (to (clause V ...)))): (command (clause V ...)); and so
 *        do "I need to push 5" and "you have to push 5" (DS217 A).
 *        "please" reads as a command already. "not", a tense, an aspect, the
 *        passive, how often, or anything else said with them leaves the
 *        meaning as it is.
 *
 * @param[in,out] _session  the session: the command is made in its scratch.
 * @param[in]     _meaning  the meaning, as the receiver's domain takes it.
 * @return the command; _meaning when it is no such request, or the scratch
 *         is spent.
 */
static const struct dj_desc_term*
d_internal_desc_polite(
    struct dj_desc*            _session,
    const struct dj_desc_term* _meaning
)
{
    static const char* const   timed[]    = { "not", "tense", "aspect",
                                              "voice", "freq", NULL };
    static const char* const   future[]   = { "future", NULL };
    const struct dj_desc_term* clause     = d_desc_term_item(_meaning,
                                                             1);
    const struct dj_desc_term* command[2] = { NULL, NULL };

    // (question CLAUSE) or (statement CLAUSE)
    if ( (_meaning == NULL)         ||
         (_meaning->count != 2u)    ||
         !d_desc_term_is(_session,
                         clause,
                         "clause")  ||
         (clause->count < 2u)       ||
         (clause->count > D_INTERNAL_DESC_POLITE_PARTS) )
    {
        return _meaning;
    }

    // "not" or a time: as it is; but the future asked, which "will you"
    // says (L26 B)
    for (size_t i = 0; timed[i] != NULL; ++i)
    {
        const struct dj_desc_term* part = d_desc_term_part(_session,
                                                           clause,
                                                           timed[i]);

        if ( (part != NULL) &&
             !( (i == 1u)                   &&
                d_desc_term_is(_session,
                               _meaning,
                               "question")  &&
                d_internal_desc_polite_is(_session,
                                          part,
                                          "tense",
                                          future) ) )
        {
            return _meaning;
        }
    }

    command[1] = d_desc_term_is(_session,
                                _meaning,
                                "question")
                     ? d_internal_desc_polite_asked(_session,
                                                    clause)
                 : d_desc_term_is(_session,
                                  _meaning,
                                  "statement")
                     ? d_internal_desc_polite_said(_session,
                                                   clause)
                     : NULL;

    // no such request
    if (command[1] == NULL)
    {
        return _meaning;
    }

    command[0] = d_desc_term_symbol(_session,
                                    "command");

    const struct dj_desc_term* made =
        (command[0] != NULL) ? d_desc_term_list(_session,
                                                command,
                                                2u)
                             : NULL;

    return (made != NULL) ? made : _meaning;
}

/*
d_desc_internal_given
  A request asked politely, as its command (DS98 A), and a question said under a
verb of telling or knowing, as that question (DS110 C).
*/
const struct dj_desc_term*
d_desc_internal_given(
    struct dj_desc*            _session,
    const struct dj_desc_term* _meaning
)
{
    return d_internal_desc_asked(_session,
                                 d_internal_desc_polite(_session,
                                                        _meaning));
}

/**
 * @brief Whether the question in a meaning is asked with a not: each clause it
 *        asks has one of its own, as it was said, "isn't 5 on the stack?"
 *        (DS218 A). One asked under a verb, "tell me whether 5 is not on the
 *        stack", is that question.
 *
 * @param[in] _session  the session.
 * @param[in] _term     the meaning, or a part of it.
 * @param[in] _asked    1 for what a question asks, else 0.
 * @return 1 when it is, 0 when not, -1 for a part that asks nothing.
 */
static int
d_internal_desc_asked_not(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    int                        _asked
)
{
    const int clause = d_desc_term_is(_session,
                                      _term,
                                      "clause");
    const int within = ( (!clause) &&
                         ( (_asked) ||
                           (d_desc_term_is(_session,
                                           _term,
                                           "question")) ) ) ? 1 : 0;
    int       found  = -1;

    // a word or a number asks nothing
    if ( (_term == NULL) ||
         (_term->kind != D_DESC_TERM_LIST) )
    {
        return -1;
    }

    // what each part asks: one asked without a not, and the whole is
    for (size_t i = 1u; i < _term->count; ++i)
    {
        const int part = d_internal_desc_asked_not(_session,
                                                   _term->items[i],
                                                   within);

        found = ( (found < 0) ||
                  (part == 0) ) ? part : found;
    }

    // a clause asked, with no question of its own within
    if ( (found < 0)  &&
         (_asked)     &&
         (clause) )
    {
        found = (d_desc_term_part(_session,
                                  _term,
                                  "not") != NULL) ? 1 : 0;
    }

    return found;
}

/**
 * @brief A receiver's operation, given the meaning as its domain takes it, a
 *        request asked politely as its command; one of logic forms, given the
 *        meaning's form, or refused as its declarations refuse it (DS99 A).
 *
 * @param[in,out] _session   the session.
 * @param[in]     _receiver  the receiver.
 * @param[in]     _meaning   the meaning.
 * @param[in]     _dry       1 for a dry run, 0 to act.
 * @param[out]    _reply     the receiver's reply.
 * @return what the receiver answers, or D_DESC_NO_MEMORY when the scratch is
 *         spent.
 */
static int
d_internal_desc_accept(
    struct dj_desc*                _session,
    const struct dj_desc_receiver* _receiver,
    const struct dj_desc_term*     _meaning,
    int                            _dry,
    struct dj_desc_reply*          _reply
)
{
    const struct dj_desc_term* meaning = NULL;
    const uint8_t              outer   = _session->asks_not;
    int                        status  = D_DESC_OK;

    // one of logic forms: the form, or why there is none
    if (_receiver->logic != NULL)
    {
        status = d_desc_logic_form(_session,
                                   _receiver->logic,
                                   _meaning,
                                   &meaning,
                                   _reply);

        // no form: another's, or refused, with why
        if (status != D_DESC_OK)
        {
            return ( (status == D_DESC_NOT_MINE) ||
                     (status == D_DESC_NO_MEMORY) ) ? status : D_DESC_REFUSED;
        }
    }
    else
    {
        meaning = d_desc_scope_meaning(_session,
                                       _meaning,
                                       _receiver->domain);

        // no memory for the scoped meaning
        if ( (meaning == NULL) &&
             (_meaning != NULL) )
        {
            return D_DESC_NO_MEMORY;
        }

        meaning = d_desc_internal_given(_session,
                                        meaning);
    }

    // while it answers, whether it is asked with a not
    _session->asks_not = (d_internal_desc_asked_not(_session,
                                                    _meaning,
                                                    0) > 0) ? 1u : 0u;
    status             = _receiver->accept(_receiver->context,
                                           _session,
                                           meaning,
                                           _dry,
                                           _reply);
    _session->asks_not = outer;

    return status;
}

/**
 * @brief d_desc_offer's dry runs: the readings, best first, while they are as
 *        good as the best - of its cost and rank - each as the receiver's
 *        domain takes it. One the tie's rules set aside is offered only when
 *        the session's ties say so. Two readings never become one in a domain:
 *        a word's senses are of one lexeme, and two lexemes of one word differ
 *        in more than sense (d_desc_internal_spot).
 *
 * @param[in,out] _session   the session.
 * @param[in]     _receiver  the receiver.
 * @param[in]     _report    the report.
 * @param[out]    _best      the first reading it would accept.
 * @param[in,out] _refused   the first it refuses, or -1 for none so far.
 * @param[out]    _refusal   that one's reply.
 * @return how many the receiver would accept.
 */
static size_t
d_internal_desc_dry_runs(
    struct dj_desc*                _session,
    const struct dj_desc_receiver* _receiver,
    const struct dj_desc_report*   _report,
    size_t*                        _best,
    long*                          _refused,
    struct dj_desc_reply*          _refusal
)
{
    struct dj_desc_reply   trial = { 0 };
    size_t                 accepted = 0;

    // each reading the receiver may be offered
    for (size_t i = 0; i < _report->count; ++i)
    {
        // a reading ranked below the first, where ties are not offered
        if ( (_report->readings[i].rank != 0u) &&
             (_session->ties.offer == 0u) )
        {
            continue;
        }

        // one costlier than the best accepted ends the trial
        if ( (accepted != 0u) &&
             ( (D_INTERNAL_DESC_COST(&_report->readings[i]) >
                D_INTERNAL_DESC_COST(&_report->readings[*_best])) ||
               (_report->readings[i].rank > _report->readings[*_best].rank) ) )
        {
            break;
        }

        memset(&trial,
               0,
               sizeof(trial));
        const int r = d_internal_desc_accept(_session,
                                             _receiver,
                                             _report->readings[i].meaning,
                                             1,
                                             &trial);

        // one accepted: the first is the best
        if (r == D_DESC_OK)
        {
            *_best = (accepted++ == 0u) ? i : *_best;
        }
        else if ( (r == D_DESC_REFUSED) &&
                  (*_refused < 0) )
        {
            *_refused = (long)i;
            *_refusal = trial;
        }
    }

    return accepted;
}

#if D_CFG_DESC_SUGGEST

/**
 * @brief Reads a sentence with one span replaced by a word, in a scratch of its
 *        own, so the report being written keeps its readings. The new sentence
 *        is left in _out.
 *
 * @note A trial reading is never another's: its own suggests nothing.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _text      the sentence.
 * @param[in]     _size      its size in bytes.
 * @param[in]     _start     where the span starts.
 * @param[in]     _span      its size in bytes.
 * @param[in]     _word      the word that replaces it.
 * @param[in]     _receiver  the receiver, or `NULL`.
 * @param[out]    _out       the new sentence.
 * @param[in]     _capacity  its size in bytes.
 * @return without a receiver, 2 when it reads, but not as an answer alone
 *         while the session asks nothing (DS97 A: "ad 4" is not "a 4"). With
 *         one, 2 when the receiver would accept a reading, and 1 when it would
 *         only refuse one that has no new word left in it: the sentence is
 *         then understood, and only cannot be done now (pop 2 numbers, from a
 *         stack of one), which still makes it the sentence meant. Otherwise
 *         0.
 */
static int
d_internal_desc_retry(
    struct dj_desc*                _session,
    const char*                    _text,
    size_t                         _size,
    size_t                         _start,
    size_t                         _span,
    const char*                    _word,
    const struct dj_desc_receiver* _receiver,
    char*                          _out,
    size_t                         _capacity
)
{
    const char*             saved_text = _session->text;
    size_t                  saved_size = _session->size;
    struct dj_desc_report   report = { 0 };
    struct dj_desc_reply    reply = { 0 };
    size_t                  word = strlen(_word);
    int                     status = 0;
    int                     ok = 0;

    // a trial reading is never another's: its own suggests nothing
    if ( (_start + _span > _size) ||
         (_session->scratch == &_session->trial) )
    {
        return 0;
    }

    if ( (_start + word + (_size - _start - _span) + 1u) > _capacity )
    {
        return 0;
    }

    memcpy(_out,
           _text,
           _start);
    memcpy(_out + _start,
           _word,
           word);
    memcpy(_out + _start + word,
           _text + _start + _span,
           _size - _start - _span);
    _out[_start + word + _size - _start - _span] = '\0';

    d_arena_trim(&_session->trial);
    _session->scratch = &_session->trial;

    // the sentence with the word put in reads
    if (d_internal_desc_read(_session,
                             _out,
                             strlen(_out),
                             &report,
                             0) == D_DESC_OK)
    {
        ok = (_receiver == NULL) ? 2 : 0;

        // without a receiver, a sentence that reads only as an answer, where
        // nothing is asked, is no sentence meant (DS97 A)
        if ( (_receiver == NULL) &&
             (_session->asked == D_INTERNAL_DESC_ASKED_NONE) )
        {
            size_t answers = 0u;

            // the readings that are answers, counted
            for (size_t i = 0; i < report.count; ++i)
            {
                answers += d_desc_term_is(_session,
                                          report.readings[i].meaning,
                                          "answer") ? 1u : 0u;
            }

            ok = (answers == report.count) ? 0 : 2;
        }

        // each reading, until one is accepted, where there is a receiver
        for (size_t i = 0;
             ( (_receiver != NULL)  &&
               (i < report.count)   &&
               (ok < 2) );
             ++i)
        {
            memset(&reply,
                   0,
                   sizeof(reply));
            status = d_internal_desc_accept(_session,
                                            _receiver,
                                            report.readings[i].meaning,
                                            1,
                                            &reply);

            // accepted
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

#endif  // D_CFG_DESC_SUGGEST

/**
 * @brief The chart reader's second reading: when nothing read a sentence, it
 *        reads it again without its filler words of one token, at no cost, and
 *        the report says which it left out. Step 5's parser leaves them out as
 *        it reads, each at a cost (DS6 A).
 *
 * @param[in,out] _session  the session.
 * @param[in]     _tokens   the tokens.
 * @param[in]     _count    how many.
 * @param[in,out] _report   the report: its readings, or its fillers' list
 *                          cleared again.
 * @return the report's status.
 */
static int
d_internal_desc_fillers(
    struct dj_desc*             _session,
    const struct dj_desc_token* _tokens,
    size_t                      _count,
    struct dj_desc_report*      _report
)
{
    struct dj_desc_token    kept[D_CFG_DESC_TOKENS] = { 0 };
    struct dj_desc_chart    chart = { 0 };
    size_t                  trimmed = 0;
    size_t                  i = 0u;
    size_t                  k = 0u;
    size_t                  n = 0u;

    // no memory for the chart
    if (d_desc_internal_chart_open(_session,
                                   &chart,
                                   _tokens,
                                   _count) != 0)
    {
        return D_DESC_NO_READING;
    }

    // each token: kept, or a filler left out
    for (i = 0, k = 0; i < _count; ++i)
    {
        const struct dj_desc_spot* spot = d_desc_internal_spot(_session,
                                                               &chart,
                                                               i);

        // a filler of one word
        for (n = 0;
             ( (n < spot->count) &&
               ( (spot->lexemes[n].analysis.entry->category !=
                  D_DESC_CATEGORY_FILLER) ||
                 (spot->lexemes[n].analysis.words != 1u) ) );
             ++n)
        {
        }

        // not one: kept
        if (n == spot->count)
        {
            kept[k++] = _tokens[i];

            continue;
        }

        const size_t at = strlen(_report->ignored);
        snprintf(_report->ignored + at,
                 sizeof(_report->ignored) - at,
                 "%s'%s'",
                 (at != 0u) ? ", " : "",
                 _tokens[i].text);
        ++trimmed;
    }

    // no filler left out: nothing new to read
    if (trimmed == 0u)
    {
        return D_DESC_NO_READING;
    }

    struct dj_desc_report again = *_report;
    again.found      = 0;
    again.count      = 0;
    again.message[0] = '\0';

    // read without the fillers
    if (d_internal_desc_read_tokens(_session,
                                    kept,
                                    k,
                                    &again,
                                    1) == D_DESC_OK)
    {
        *_report = again;

        return D_DESC_OK;
    }

    _report->ignored[0] = '\0';

    return D_DESC_NO_READING;
}

#if D_CFG_DESC_SUGGEST
/**
 * @brief A word not known, or where reading stopped, replaced by a near one:
 *        the first such sentence that reads is the report's suggestion. Three
 *        words at most are tried, two near ones each.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _text     the sentence.
 * @param[in]     _size     its size in bytes.
 * @param[in]     _tokens   its tokens.
 * @param[in]     _count    how many.
 * @param[in,out] _report   the report: its suggestion.
 */
static void
d_internal_desc_suggest(
    struct dj_desc*             _session,
    const char*                 _text,
    size_t                      _size,
    const struct dj_desc_token* _tokens,
    size_t                      _count,
    struct dj_desc_report*      _report
)
{
    struct dj_desc_token   targets[3] = { 0 };
    struct dj_desc_chart   chart = { 0 };
    const char*            near[2] = { 0 };
    char                   retried[D_DESC_REPORT_TEXT] = { 0 };
    size_t                 t = 0;

    // the words to suggest for: unknown, or where it stopped
    if (d_desc_internal_chart_open(_session,
                                   &chart,
                                   _tokens,
                                   _count) == 0)
    {
        for (size_t i = 0;
             ( (i < _count) &&
               (t < 3u) );
             ++i)
        {
            // a word unknown, or the one it stopped at
            if ( (_tokens[i].kind == D_DESC_TOKEN_WORD) &&
                 ( (!d_desc_internal_spot(_session,
                                          &chart,
                                          i)->known) ||
                   (_tokens[i].start == _report->stop) ) )
            {
                targets[t++] = _tokens[i];
            }
        }
    }

    // each, until one suggestion reads
    for (size_t i = 0;
         ( (i < t) &&
           (_report->suggestion[0] == '\0') );
         ++i)
    {
        const size_t n = d_internal_desc_nearest(_session,
                                                 targets[i].text,
                                                 targets[i].length,
                                                 near,
                                                 2);

        // each word near it
        for (size_t k = 0; k < n; ++k)
        {
            // the sentence with it put in reads: suggested
            if (d_internal_desc_retry(_session,
                                      _text,
                                      _size,
                                      targets[i].start,
                                      targets[i].size,
                                      near[k],
                                      NULL,
                                      retried,
                                      sizeof(retried)))
            {
                snprintf(_report->suggestion,
                         sizeof(_report->suggestion),
                         "%s",
                         retried);

                break;
            }
        }
    }

    return;
}
#endif

/**
 * @brief Readings of one cost ranked by the session's ties; how the sentence
 *        was written, as the first reads it; and, as step 5's parser read it,
 *        the words the first left out.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _report   the report.
 */
static void
d_internal_desc_ranked(
    struct dj_desc*        _session,
    struct dj_desc_report* _report
)
{
    const struct dj_desc_seen*   kept = NULL;
    uint8_t                      mark = _report->seen.mark;

    d_desc_internal_rank_readings(_session,
                                  _report);

    // what the first reading saw is the report's
    if (_report->readings[0].seen != NULL)
    {
        _report->seen      = *_report->readings[0].seen;
        _report->seen.mark = mark;
    }

    // the parser's: the fillers it left out
    if (_session->read_with == D_DESC_READER_GLR)
    {
        kept = (const struct dj_desc_seen*)_report->readings[0].seen;
        (void)snprintf(_report->ignored,
                       sizeof(_report->ignored),
                       "%s",
                       ( (kept != NULL) &&
                         (kept->ignored != NULL) )
                           ? kept->ignored : "");
    }

    return;
}

/**
 * @brief A sentence whose question is asked inverted, read with its inversion
 *        taken back (d_desc_internal_uninvert; DS193 A): its pronoun before its
 *        verb, then left out, as a noun's is. The report is left the reading
 *        that costs the least: what it read as it was written, unless one of
 *        these costs less, or as little where its mark says it asks.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _tokens   the tokens, as they were written.
 * @param[in]     _count    how many.
 * @param[in]     _status   how they read so: D_DESC_OK, or D_DESC_NO_READING.
 * @param[in,out] _report   the report of that; where nothing reads, for _say,
 *                          the one that read on the furthest.
 * @param[in]     _say      1 to say why nothing read, else 0.
 * @return D_DESC_OK once anything reads, else D_DESC_NO_READING.
 */
static int
d_internal_desc_read_uninverted(
    struct dj_desc*             _session,
    const struct dj_desc_token* _tokens,
    size_t                      _count,
    int                         _status,
    struct dj_desc_report*      _report,
    int                         _say
)
{
    struct dj_desc_report other   = { 0 };
    struct dj_desc_token* turned  = NULL;
    size_t                hyphens = 0u;
    size_t                n       = 0u;
    uint32_t              further = 0u;
    // what its reading as it was written costs, one more where its mark asks
    unsigned              cost    = (_status == D_DESC_OK)
                                        ? _report->readings[0].penalty +
                                              ( (_report->seen.mark == '?')
                                                    ? 1u : 0u )
                                        : ~0u;
    int                   without = 0;

    // its hyphens, where the language puts a pronoun after one
    for (size_t i = 0u;
         ( (_session->language->orthography.inversion != NULL) &&
           (i < _count) );
         ++i)
    {
        hyphens += (strcmp(_tokens[i].text,
                           "-") == 0) ? 1u : 0u;
    }

    turned = (hyphens != 0u)
                 ? (struct dj_desc_token*)d_desc_internal_arena_get(
                       _session->scratch,
                       sizeof(*turned) * _count)
                 : NULL;

#if (D_INTERNAL_ARENA_MARKS == 1)
    // what a reading that failed made goes back to the scratch
    struct dj_arena_mark mark = d_arena_mark_get(_session->scratch);
#endif

    // the pronoun before its verb, then left out, while either may cost less
    for (without = 0;
         ( (turned != NULL)  &&
           (without < 2)     &&
           (cost != 0u) );
         ++without)
    {
        n = d_desc_internal_uninvert(_session,
                                     _tokens,
                                     _count,
                                     without,
                                     turned);
        memset(&other,
               0,
               sizeof(other));
        other.size      = _report->size;
        other.seen.mark = _report->seen.mark;

        // none, or no reading, which may have read on further
        if ( (n == 0u) ||
             (d_internal_desc_read_tokens(_session,
                                          turned,
                                          n,
                                          &other,
                                          _say) != D_DESC_OK) )
        {
            // one that read on, as far as the sentence as it was written did:
            // what it says of why
            if ( (_say)                  &&
                 (_status != D_DESC_OK)  &&
                 (n != 0u)               &&
                 (other.stop != 0u)      &&
                 (other.stop >= _report->stop + further) )
            {
                *_report = other;
                further  = 1u;
            }

#if (D_INTERNAL_ARENA_MARKS == 1)
            // but not once one read, whose terms are there
            if (_status != D_DESC_OK)
            {
                (void)d_arena_rewind(_session->scratch,
                                     mark);
            }
#endif

            continue;
        }

        // one that costs less
        if (other.readings[0].penalty < cost)
        {
            *_report = other;
            _status  = D_DESC_OK;
            cost     = other.readings[0].penalty;
        }
    }

    return _status;
}

/**
 * @brief A sentence's words read as they were written, then with a question's
 *        inversion taken back (d_internal_desc_read_uninverted; DS193 A).
 *
 * @param[in,out] _session  the session.
 * @param[in]     _tokens   the tokens.
 * @param[in]     _count    how many.
 * @param[in,out] _report   the report.
 * @param[in]     _say      1 to say why nothing read, else 0.
 * @return as d_internal_desc_read_tokens.
 */
static int
d_internal_desc_read_words(
    struct dj_desc*             _session,
    const struct dj_desc_token* _tokens,
    size_t                      _count,
    struct dj_desc_report*      _report,
    int                         _say
)
{
#if (D_INTERNAL_ARENA_MARKS == 1)
    // what a reading that failed made goes back to the scratch
    struct dj_arena_mark mark = d_arena_mark_get(_session->scratch);
#endif
    const int status = d_internal_desc_read_tokens(_session,
                                                   _tokens,
                                                   _count,
                                                   _report,
                                                   _say);

    // past its budget, or no parser
    if ( (status != D_DESC_OK) &&
         (status != D_DESC_NO_READING) )
    {
        return status;
    }

#if (D_INTERNAL_ARENA_MARKS == 1)
    if (status == D_DESC_NO_READING)
    {
        (void)d_arena_rewind(_session->scratch,
                             mark);
    }
#endif

    return d_internal_desc_read_uninverted(_session,
                                           _tokens,
                                           _count,
                                           status,
                                           _report,
                                           _say);
}

/*
d_internal_desc_read
  The tokens past D_CFG_DESC_TOKENS are too long; a sentence's mark is
remembered and not read. A question asked inverted is read with its inversion
taken back too, where that costs less. A trial reading's report says nothing of
why it did not read.
*/
static int
d_internal_desc_read(
    struct dj_desc*        _session,
    const char*            _text,
    size_t                 _size,
    struct dj_desc_report* _report,
    int                    _suggest
)
{
    struct dj_desc_token*   tokens = _session->tokens;
    int                     status = 0;

    memset(_report,
           0,
           sizeof(*_report));
    _report->size  = (uint32_t)_size;
    _session->text = _text;
    _session->size = _size;

    size_t count = d_desc_internal_tokenize(_session,
                                            _text,
                                            _size,
                                            tokens,
                                            D_CFG_DESC_TOKENS);

    // too many tokens
    if (count > D_CFG_DESC_TOKENS)
    {
        _report->status = D_DESC_TOO_LONG;

        return _report->status;
    }

    // the sentence's mark is not read, only remembered
    if ( (count != 0u)                                    &&
         (tokens[count - 1u].kind == D_DESC_TOKEN_PUNCT)  &&
         (tokens[count - 1u].length == 1u)                &&
         (strchr(".?!",
                 tokens[count - 1u].text[0]) != NULL) )
    {
        _report->seen.mark = (uint8_t)tokens[count - 1u].text[0];
        --count;
    }

    // a trial reading's report says nothing of why it did not read
    status = d_internal_desc_read_words(_session,
                                        tokens,
                                        count,
                                        _report,
                                        _session->scratch != &_session->trial);

    // a contraction read more than one way: every way, the grammar choosing
    if (_session->ambiguous != 0u)
    {
        status          = d_internal_desc_other_ways(_session,
                                                     _text,
                                                     _size,
                                                     _report,
                                                     status);
        _report->status = status;
    }

    if ( (status == D_DESC_NO_READING) &&
         (_session->read_with == D_DESC_READER_CHART) )
    {
        status = d_internal_desc_fillers(_session,
                                         tokens,
                                         count,
                                         _report);
    }

#if D_CFG_DESC_SUGGEST
    // nothing read: a suggestion
    if ( (status == D_DESC_NO_READING) &&
         (_suggest) )
    {
        d_internal_desc_suggest(_session,
                                _text,
                                _size,
                                tokens,
                                count,
                                _report);
    }
#else
    (void)_suggest;
#endif

    // readings: ranked
    if ( (status == D_DESC_OK) &&
         (_report->count != 0u) )
    {
        d_internal_desc_ranked(_session,
                               _report);
    }

    _report->status = status;

    return status;
}

/*
d_desc_internal_read_apart
  The session's last reading put by, the arena its scratch meanwhile.
*/
int
d_desc_internal_read_apart(
    struct dj_desc*        _session,
    struct dj_arena*       _arena,
    const char*            _text,
    size_t                 _size,
    struct dj_desc_report* _report
)
{
    struct dj_arena* const scratch   = _session->scratch;
    const char* const      text      = _session->text;
    const size_t           size      = _session->size;
    const uint8_t          read_with = _session->read_with;

    _session->scratch = _arena;
    const int status = d_internal_desc_read(_session,
                                            _text,
                                            _size,
                                            _report,
                                            0);
    _session->scratch   = scratch;
    _session->text      = text;
    _session->size      = size;
    _session->read_with = read_with;

    return status;
}

/*
d_desc_scratch_clear
  The reading scratch trimmed, as d_desc_read trims it before it reads; a
trial's scratch is its own reading's, which puts it back itself.
*/
int
d_desc_scratch_clear(
    struct dj_desc* _session
)
{
    // no session
    if (_session == NULL)
    {
        return D_DESC_BAD_ARGUMENT;
    }

    d_arena_trim(&_session->reading);

    return D_DESC_OK;
}

/*
d_desc_read
  A reading's terms last until the next reading, and so does the copy of its
text they are read from and d_desc_source quotes: the reading scratch is
trimmed, and the text copied into it. A sentence that reads is folded into what
the session has heard, and its first reading said back where it saw past a slip.
*/
int
d_desc_read(
    struct dj_desc*        _session,
    const char*            _text,
    size_t                 _size,
    struct dj_desc_report* _report
)
{
    // a session, a text and a report
    if ( (_session == NULL)  ||
         (_text == NULL)     ||
         (_report == NULL) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    // a reading's terms last until the next reading, and so does the copy
    // of its text they are read from and d_desc_source quotes
    d_arena_trim(&_session->reading);
    char* copy = d_desc_internal_arena_text(&_session->reading,
                                            _text,
                                            _size);

    // no memory for the copy
    if (copy == NULL)
    {
        memset(_report,
               0,
               sizeof(*_report));
        _report->status = D_DESC_BUDGET;

        return D_DESC_BUDGET;
    }

    const int status = d_internal_desc_read(_session,
                                            copy,
                                            _size,
                                            _report,
                                            1);

    // how the sentence was written, for a reply that echoes the
    // conversation; and the first reading said back, if it saw past a slip
    if (status == D_DESC_OK)
    {
        d_desc_evidence_fold(&_session->heard,
                             &_report->seen);
        (void)d_desc_read_as(_session,
                             _report,
                             0u,
                             _report->read_as,
                             sizeof(_report->read_as));
    }

    return status;
}

/**
 * @brief Whether a sentence, as it would be written, reads back as cheaply
 *        as the reading it was written from (L22 A): read apart, in the trial
 *        scratch, its best reading's meaning as read is the same, at a lower
 *        penalty.
 *
 * @param[in,out] _session  the session: its trial scratch, put back after.
 * @param[in]     _said     the sentence written.
 * @param[in]     _size     its size in bytes.
 * @param[in]     _as_read  the reading's meaning as read, before a fold.
 * @param[in]     _penalty  the reading's penalty.
 * @return 1 when it reads back more cheaply, else 0.
 */
static int
d_internal_desc_read_as_cheaper(
    struct dj_desc*            _session,
    const char*                _said,
    size_t                     _size,
    const struct dj_desc_term* _as_read,
    unsigned                   _penalty
)
{
    struct dj_desc_report again = { 0 };
    const char*           saved_text = _session->text;
    const size_t          saved_size = _session->size;

    // its terms go to the trial scratch, so the report's last until the
    // session's next reading
    d_arena_trim(&_session->trial);
    _session->scratch = &_session->trial;
    const int cheaper = ( (d_internal_desc_read(_session,
                                                _said,
                                                _size,
                                                &again,
                                                0) == D_DESC_OK)  &&
                          (again.count != 0u)                     &&
                          (d_desc_term_equal(
                               (again.readings[0].said != NULL)
                                   ? again.readings[0].said
                                   : again.readings[0].meaning,
                               _as_read))                         &&
                          (again.readings[0].penalty < _penalty) );
    d_arena_trim(&_session->trial);
    _session->scratch = &_session->reading;
    _session->text    = saved_text;
    _session->size    = saved_size;

    return cheaper;
}

/*
d_desc_read_as
  A reading that saw past a slip, said back as it would be written (L22 A): its
meaning as read, before a fold, said in the style the reading saw with no fold,
then read apart (d_internal_desc_read_as_cheaper); said back only when it reads
the same at a lower penalty, and then as the style says its meaning, its fact's
one sentence (DS137 C). Nothing for a reading at no cost, inside a trial, or
with nothing to write into. It answers the text's length.
*/
size_t
d_desc_read_as(
    struct dj_desc*              _session,
    const struct dj_desc_report* _report,
    size_t                       _reading,
    char*                        _out,
    size_t                       _capacity
)
{
    static const char* const        every[] = { "*", NULL };
    struct dj_desc_style            style = { 0 };
    char                            said[D_DESC_REPORT_TEXT] = { 0 };

    // no buffer
    if ( (_out == NULL) ||
         (_capacity == 0u) )
    {
        return 0;
    }

    _out[0] = '\0';

    // nothing to say back of a reading at no cost, nor inside a trial
    if ( (_session == NULL)                           ||
         (_report == NULL)                            ||
         (_reading >= _report->count)                 ||
         (_report->readings[_reading].penalty == 0u)  ||
         (_session->scratch == &_session->trial) )
    {
        return 0;
    }

    const struct dj_desc_reading* r = &_report->readings[_reading];
    const struct dj_desc_term*    as_read = (r->said != NULL) ? r->said
                                                              : r->meaning;
    d_desc_internal_style_default(_session,
                                  &style);
    d_desc_style_echo(&style,
                      r->seen);
    const char* const* unfold = style.unfold;
    style.unfold = every;
    size_t n = d_desc_say(_session,
                          as_read,
                          &style,
                          said,
                          sizeof(said));
    style.unfold = unfold;

    // said, not too long, and reading back more cheaply: its one sentence
    n = ( (n != 0u)           &&
          (n < sizeof(said))  &&
          (d_internal_desc_read_as_cheaper(_session,
                                           said,
                                           n,
                                           as_read,
                                           r->penalty)) )
        ? d_desc_say(_session,
                     r->meaning,
                     &style,
                     said,
                     sizeof(said))
        : 0u;

    // none said, or too long
    if ( (n == 0u) ||
         (n >= sizeof(said)) )
    {
        return 0;
    }

    d_desc_message_fill(_session,
                        D_DESC_MESSAGE_READ_AS,
                        said,
                        n,
                        _out,
                        _capacity);

    return strlen(_out);
}

/*
d_desc_heard
  What the session has heard so far: the evidence its readings fold; `NULL` with
no session.
*/
const struct dj_desc_evidence*
d_desc_heard(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? &_session->heard : NULL;
}

/*
d_desc_set_reader
  D_DESC_READER_CHART or D_DESC_READER_GLR; the chart reader reads no grammar
whose category begins with itself.
*/
int
d_desc_set_reader(
    struct dj_desc* _session,
    unsigned        _reader
)
{
    // the chart reader reads no grammar whose category begins with itself
    if ( (_session == NULL)                  ||
         ( (_reader != D_DESC_READER_CHART) &&
           (_reader != D_DESC_READER_GLR) )  ||
         ( (_reader == D_DESC_READER_CHART) &&
           (_session->grammar.left != 0u) ) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    _session->reader    = (uint8_t)_reader;
    _session->read_with = (uint8_t)_reader;

    return D_DESC_OK;
}

/*
d_desc_reader
  The reader the session last read with; the chart reader with no session.
*/
unsigned
d_desc_reader(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? _session->read_with : D_DESC_READER_CHART;
}

/*
d_desc_source
  The text a term was read from, quoted from the session's last sentence, cut to
fit; 0 for a term that was not read from it.
*/
size_t
d_desc_source(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    char*                      _out,
    size_t                     _capacity
)
{
    size_t size = 0u;

    // a session, a term and a buffer
    if ( (_session == NULL)  ||
         (_term == NULL)     ||
         (_out == NULL)      ||
         (_capacity == 0u) )
    {
        return 0;
    }

    _out[0] = '\0';

    // no text, or a term outside it
    if ( (_session->text == NULL)  ||
         (_term->size == 0u)       ||
         ((size_t)_term->start + _term->size > _session->size) )
    {
        return 0;
    }

    size = (_term->size < _capacity) ? _term->size : _capacity - 1u;
    memcpy(_out,
           _session->text + _term->start,
           size);
    _out[size] = '\0';

    return _term->size;
}


//==============================================================================
// 4.  OFFERING
//==============================================================================

/**
 * @brief A reading said back as its logic form's one sentence (DS99 A), where
 *        it was said otherwise, a word its domain takes for another among it:
 *        nothing for a sentence said as it.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _receiver  the receiver, of logic forms.
 * @param[in]     _meaning   the reading's meaning.
 * @param[out]    _out       what is said back, "" for nothing.
 * @param[in]     _capacity  _out's size in bytes.
 */
static void
d_internal_desc_say_meant(
    struct dj_desc*                _session,
    const struct dj_desc_receiver* _receiver,
    const struct dj_desc_term*     _meaning,
    char*                          _out,
    size_t                         _capacity
)
{
    char                       said[D_DESC_REPORT_TEXT] = { 0 };
    const struct dj_desc_term* form  = NULL;
    const struct dj_desc_term* meant = NULL;
    size_t                     n     = 0u;

    // its form's one sentence, a meaning
    if (d_desc_logic_form(_session,
                          _receiver->logic,
                          _meaning,
                          &form,
                          NULL) == D_DESC_OK)
    {
        meant = d_desc_logic_meaning(_session,
                                     _receiver->logic,
                                     form);
    }

    // none, or as it was said
    if ( (meant == NULL) ||
         (d_desc_term_equal(meant,
                            _meaning)) )
    {
        return;
    }

    n = d_desc_say(_session,
                   meant,
                   NULL,
                   said,
                   sizeof(said));

    // said, and not too long
    if ( (n != 0u) &&
         (n < sizeof(said)) )
    {
        d_desc_message_fill(_session,
                            D_DESC_MESSAGE_READ_AS,
                            said,
                            n,
                            _out,
                            _capacity);
    }

    return;
}

/**
 * @brief The one reading accepted in its dry run: said back, before it is
 *        acted on (L22 A), where it saw past a slip, or, where the session
 *        asks, as what it was taken to mean (d_desc_set_meant); then acted on;
 *        a receiver that still refuses as it acts has its why as the report's
 *        message, as for a refusal in a dry run.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _receiver  the receiver.
 * @param[in,out] _report    the report: its read_as, status and message.
 * @param[in]     _best      the reading accepted.
 * @param[out]    _reply     the receiver's reply.
 * @return the report's status.
 */
static int
d_internal_desc_offer_one(
    struct dj_desc*                _session,
    const struct dj_desc_receiver* _receiver,
    struct dj_desc_report*         _report,
    size_t                         _best,
    struct dj_desc_reply*          _reply
)
{
    (void)d_desc_read_as(_session,
                         _report,
                         _best,
                         _report->read_as,
                         sizeof(_report->read_as));

    // what it was taken to mean, where the session says so (DS99 A)
    if ( (_session->meant != 0u)     &&
         (_receiver->logic != NULL)  &&
         (_report->read_as[0] == '\0') )
    {
        d_internal_desc_say_meant(_session,
                                  _receiver,
                                  _report->readings[_best].meaning,
                                  _report->read_as,
                                  sizeof(_report->read_as));
    }

    _report->status = d_internal_desc_accept(_session,
                                             _receiver,
                                             _report->readings[_best].meaning,
                                             0,
                                             _reply);

    // a reading the receiver refused: why
    if (_report->status != D_DESC_OK)
    {
        (void)snprintf(_report->message,
                       sizeof(_report->message),
                       "%s",
                       (_reply->why[0] != '\0')
                           ? _reply->why
                           : d_desc_message(_session,
                                            D_DESC_MESSAGE_COULD_NOT));
    }

    return _report->status;
}

/**
 * @brief No one reading accepted, and none refused, or more than one
 *        accepted: ambiguous, with how many, or not the receiver's, with its
 *        name.
 *
 * @param[in,out] _session   the session: its messages.
 * @param[in]     _receiver  the receiver.
 * @param[in,out] _report    the report: its message and status.
 * @param[in]     _accepted  how many readings were accepted.
 * @return the report's status: D_DESC_AMBIGUOUS or D_DESC_NOT_MINE.
 */
static int
d_internal_desc_offer_none(
    struct dj_desc*                _session,
    const struct dj_desc_receiver* _receiver,
    struct dj_desc_report*         _report,
    size_t                         _accepted
)
{
    char count[24] = { 0 };

    // more than one accepted: how many
    if (_accepted > 1u)
    {
        (void)snprintf(count,
                       sizeof(count),
                       "%lu",
                       (unsigned long)_accepted);
        d_desc_message_fill(_session,
                            D_DESC_MESSAGE_AMBIGUOUS,
                            count,
                            strlen(count),
                            _report->message,
                            sizeof(_report->message));
        _report->status = D_DESC_AMBIGUOUS;

        return _report->status;
    }

    // the receiver's name in the session's language (DS120)
    const char* const name = (_receiver->name != NULL)
                                 ? d_desc_internal_receiver_word(
                                       _session,
                                       _receiver->name)
                                 : "receiver";

    d_desc_message_fill(_session,
                        D_DESC_MESSAGE_NOT_FOR,
                        name,
                        strlen(name),
                        _report->message,
                        sizeof(_report->message));
    _report->status = D_DESC_NOT_MINE;

    return _report->status;
}

#if D_CFG_DESC_SUGGEST

/**
 * @brief The report's suggestion, for a refused reading with a word no
 *        lexicon had: the text with that word replaced by a near one - one the
 *        receiver would take first, else one it would understand and only
 *        refuse now.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _text      the sentence.
 * @param[in]     _size      its size in bytes.
 * @param[in]     _receiver  the receiver.
 * @param[in,out] _report    the report: its suggestion.
 * @param[in]     _refused   the reading refused first.
 */
static void
d_internal_desc_suggest_near(
    struct dj_desc*                _session,
    const char*                    _text,
    size_t                         _size,
    const struct dj_desc_receiver* _receiver,
    struct dj_desc_report*         _report,
    size_t                         _refused
)
{
    const char*                  near[2] = { 0 };
    char                         retried[D_DESC_REPORT_TEXT] = { 0 };
    char                         word[64] = { 0 };
    size_t                       i = 0u;
    size_t                       k = 0u;
    int                          graded = 0;

    const struct dj_desc_term* unknown =
        d_internal_desc_first_new(_report->readings[_refused].meaning);

    // no new word, no text, or a word of no size
    if ( (unknown == NULL)  ||
         (_text == NULL)    ||
         (unknown->size == 0u) )
    {
        return;
    }

    // as much of the word as fits, whole characters, lower-cased
    for (k = 0; k < unknown->size; k += i)
    {
        i = d_desc_internal_char_at(_text + unknown->start,
                                    unknown->size,
                                    k,
                                    NULL);

        // no room for the next character
        if (k + i >= sizeof(word))
        {
            break;
        }
    }

    d_desc_internal_fold(_text + unknown->start,
                         k,
                         word);
    word[k] = '\0';
    const size_t n = d_internal_desc_nearest(_session,
                                             word,
                                             k,
                                             near,
                                             2);

    // each word near it, until one is accepted
    for (i = 0, graded = 0;
         ( (i < n) &&
           (graded < 2) );
         ++i)
    {
        const int r = d_internal_desc_retry(_session,
                                            _text,
                                            _size,
                                            unknown->start,
                                            unknown->size,
                                            near[i],
                                            _receiver,
                                            retried,
                                            sizeof(retried));

        // the best grade so far
        if (r > graded)
        {
            graded = r;
            (void)snprintf(_report->suggestion,
                           sizeof(_report->suggestion),
                           "%s",
                           retried);
        }
    }

    return;
}

#endif  // D_CFG_DESC_SUGGEST

/*
d_desc_offer
  The readings offered as dry runs (d_internal_desc_dry_runs). One accepted is
said back where it saw past a slip and acted on (d_internal_desc_offer_one).
Two or more accepted are ambiguous; none and none refused, not the receiver's;
else the first refusal, and, where suggestions are built, a near word for one
no lexicon had (d_internal_desc_suggest_near).
*/
int
d_desc_offer(
    struct dj_desc*                _session,
    const char*                    _text,
    size_t                         _size,
    const struct dj_desc_receiver* _receiver,
    struct dj_desc_report*         _report,
    struct dj_desc_reply*          _reply
)
{
    struct dj_desc_reply   refusal = { 0 };
    size_t                 best     = 0;
    long                   refused  = -1;

    if ( (_session == NULL)   ||
         (_receiver == NULL)  ||
         (_report == NULL)    ||
         (_reply == NULL)     ||
         (_receiver->accept == NULL) )
    {
        // the report says so too, where there is one to say it
        if (_report != NULL)
        {
            _report->status = D_DESC_BAD_ARGUMENT;
            d_desc_message_fill(_session,
                                D_DESC_MESSAGE_NO_RECEIVER,
                                NULL,
                                0,
                                _report->message,
                                sizeof(_report->message));
        }

        return D_DESC_BAD_ARGUMENT;
    }

    memset(_reply,
           0,
           sizeof(*_reply));
    memset(&refusal,
           0,
           sizeof(refusal));

    // a report of no reading
    if (_report->status != D_DESC_OK)
    {
        return _report->status;
    }

    size_t accepted = d_internal_desc_dry_runs(_session,
                                               _receiver,
                                               _report,
                                               &best,
                                               &refused,
                                               &refusal);

    // one reading accepted: offered
    if (accepted == 1u)
    {
        return d_internal_desc_offer_one(_session,
                                         _receiver,
                                         _report,
                                         best,
                                         _reply);
    }

    // more than one, or one refused
    if ( (accepted > 1u) ||
         (refused < 0) )
    {
        return d_internal_desc_offer_none(_session,
                                          _receiver,
                                          _report,
                                          accepted);
    }

    *_reply = refusal;
    (void)snprintf(_report->message,
                   sizeof(_report->message),
                   "%s",
                   refusal.why);
    _report->status = D_DESC_REFUSED;

#if D_CFG_DESC_SUGGEST
    d_internal_desc_suggest_near(_session,
                                 _text,
                                 _size,
                                 _receiver,
                                 _report,
                                 (size_t)refused);
#else
    (void)_text;
    (void)_size;
#endif

    return _report->status;
}

/*
d_desc_answer
  Yes where what is asked is so, its not left out, else no, after the
statement's clause: (yes not) where there is one, which French says si.
*/
const struct dj_desc_term*
d_desc_answer(
    struct dj_desc*            _session,
    const struct dj_desc_term* _said,
    int                        _holds
)
{
    const struct dj_desc_term* mark[2] = { NULL, NULL };
    const struct dj_desc_term* all[3]  = { NULL, NULL, NULL };
    size_t                     n       = 1u;

    // no session, or no statement
    if ( (_session == NULL)              ||
         (!d_desc_term_is(_session,
                          _said,
                          "statement"))  ||
         (_said->count < 2u) )
    {
        return NULL;
    }

    const int yes = ( (_holds != 0) != (_session->asks_not != 0u) ) ? 1 : 0;

    mark[0] = d_desc_term_symbol(_session,
                                 yes ? "yes" : "no");

    // the yes that is so against the question's not
    if ( (yes) &&
         (_session->asks_not != 0u) )
    {
        mark[n++] = d_desc_term_symbol(_session,
                                       "not");
    }

    all[0] = _said->items[0];
    all[1] = _said->items[1];
    all[2] = ( (mark[0] != NULL) &&
               (mark[n - 1u] != NULL) ) ? d_desc_term_list(_session,
                                                           mark,
                                                           n)
                                        : NULL;

    return (all[2] != NULL) ? d_desc_term_list(_session,
                                               all,
                                               3u)
                            : NULL;
}

/*
d_desc_internal_accept
  d_internal_desc_accept, for desc_clarify.c.
*/
int
d_desc_internal_accept(
    struct dj_desc*                _session,
    const struct dj_desc_receiver* _receiver,
    const struct dj_desc_term*     _meaning,
    int                            _dry,
    struct dj_desc_reply*          _reply
)
{
    return d_internal_desc_accept(_session,
                                  _receiver,
                                  _meaning,
                                  _dry,
                                  _reply);
}

/*
d_desc_internal_offer_one
  d_internal_desc_offer_one, for desc_clarify.c.
*/
int
d_desc_internal_offer_one(
    struct dj_desc*                _session,
    const struct dj_desc_receiver* _receiver,
    struct dj_desc_report*         _report,
    size_t                         _index,
    struct dj_desc_reply*          _reply
)
{
    return d_internal_desc_offer_one(_session,
                                     _receiver,
                                     _report,
                                     _index,
                                     _reply);
}

/*
d_desc_internal_suggest
  d_internal_desc_suggest_near, for desc_clarify.c; nothing where suggestions
are not built.
*/
void
d_desc_internal_suggest(
    struct dj_desc*                _session,
    const char*                    _text,
    size_t                         _size,
    const struct dj_desc_receiver* _receiver,
    struct dj_desc_report*         _report,
    size_t                         _refused
)
{
#if D_CFG_DESC_SUGGEST
    d_internal_desc_suggest_near(_session,
                                 _text,
                                 _size,
                                 _receiver,
                                 _report,
                                 _refused);
#else
    (void)_session;
    (void)_text;
    (void)_size;
    (void)_receiver;
    (void)_report;
    (void)_refused;
#endif

    return;
}


//==============================================================================
// 5.  RUNNING A TEXT
//==============================================================================

/**
 * @brief One line put: three texts joined, the second's mark dropped, with the
 *        spaces before it, when the third closes it instead: "Did you mean: is
 *        it empty?".
 *
 * @param[in]     _put      where it goes.
 * @param[in,out] _context  the put's own.
 * @param[in]     _a        the first text.
 * @param[in]     _b        the second.
 * @param[in]     _c        the third.
 * @return what the put answers: 0 to go on.
 */
static int
d_internal_desc_put_line(
    fn_desc_put _put,
    void*       _context,
    const char* _a,
    const char* _b,
    const char* _c
)
{
    char   line[D_DESC_REPORT_TEXT * 2] = { 0 };
    size_t b = strlen(_b);

    // a sentence put inside another ends with the outer's mark alone, and
    // no space of its own before it: "Did you mean: is it empty?"
    if ( (_c[0] != '\0')  &&
         (b != 0u)        &&
         ((_b[b - 1u] == '.')  ||
          (_b[b - 1u] == '?')  ||
          (_b[b - 1u] == '!')) )
    {
        --b;

        // the spaces at the end, left out
        while (b != 0u)
        {
            const size_t j = d_desc_internal_char_before(_b,
                                                         b);

            // a character that is not a space
            if (d_desc_internal_space_at(_b,
                                         b,
                                         j,
                                         NULL) != b - j)
            {
                break;
            }

            b = j;
        }
    }

    const size_t size = (size_t)snprintf(line,
                                         sizeof(line),
                                         "%s%.*s%s",
                                         _a,
                                         (int)b,
                                         _b,
                                         _c);

    return _put(_context,
                line,
                (size < sizeof(line)) ? size
                                      : sizeof(line) - 1u);
}

/**
 * @brief Where the sentence beginning at _at ends: after its mark - a '.', '?'
 *        or '!' that is not inside quotes, and that ends the line or has a
 *        space or a tab after it - or at the line's end.
 *
 * @param[in] _text  the text.
 * @param[in] _end   the line's end.
 * @param[in] _at    where the sentence begins.
 * @return where it ends.
 */
static size_t
d_internal_desc_sentence_end(
    const char* _text,
    size_t      _end,
    size_t      _at
)
{
    int quoted = 0;

    // each byte, quotes noted
    for (; _at < _end; ++_at)
    {
        if (_text[_at] == '"')
        {
            quoted = !quoted;

            continue;
        }

        // a sentence's mark outside quotes, then a space or the end
        if ( (!quoted)                     &&
             (strchr(".?!",
                     _text[_at]) != NULL)  &&
             ( (_at + 1u >= _end)       ||
               (_text[_at + 1] == ' ')  ||
               (_text[_at + 1] == '\t') ) )
        {
            return _at + 1u;
        }
    }

    return _end;
}

/**
 * @brief Offers a sentence read, and puts what it says back, or why it was not
 *        done.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _text      the sentence.
 * @param[in]     _size      its size in bytes.
 * @param[in,out] _report    what it was read as.
 * @param[in]     _status    its reading's status: only one read is offered.
 * @param[in]     _offer     how a reading is offered.
 * @param[in]     _with      the offer's own: the receiver, or the group.
 * @param[in]     _style     the style, or `NULL` for the session's.
 * @param[in]     _put       where each line goes.
 * @param[in,out] _context   the put's own.
 * @param[in,out] _failed    the sentences that failed: one more for this.
 * @return 1 when a put asks to stop, else 0.
 */
static int
d_internal_desc_converse_offered(
    struct dj_desc*             _session,
    const char*                 _text,
    size_t                      _size,
    struct dj_desc_report*      _report,
    int                         _status,
    fn_desc_internal_offer      _offer,
    const void*                 _with,
    const struct dj_desc_style* _style,
    fn_desc_put                 _put,
    void*                       _context,
    int*                        _failed
)
{
    struct dj_desc_reply    reply = { 0 };
    struct dj_desc_style    style = { 0 };
    char                    said[D_DESC_REPORT_TEXT * 2] = { 0 };
    int                     status = _status;

    // a reading: offered
    if (status == D_DESC_OK)
    {
        status = _offer(_with,
                        _session,
                        _text,
                        _size,
                        _report,
                        &reply);
    }

    // a sentence not done, and not asked about: counted, and why written
    if ( (status != D_DESC_OK) &&
         (status != D_DESC_ASKED) )
    {
        ++*_failed;

        return ( (d_internal_desc_put_line(_put,
                                           _context,
                                           _report->message,
                                           "",
                                           "")) ||
                 ( (_report->suggestion[0] != '\0') &&
                   (d_internal_desc_put_line(_put,
                                             _context,
                                             d_desc_message(
                                                 _session,
                                                 D_DESC_MESSAGE_DID_YOU_MEAN),
                                             _report->suggestion,
                                             d_desc_message(
                                                 _session,
                                                 D_DESC_MESSAGE_QUESTION))) ) );
    }

    // the style given, or the session's default
    if (_style != NULL)
    {
        style = *_style;
    }
    else
    {
        d_desc_internal_style_default(_session,
                                      &style);
    }

    // the conversation's numbers and lists echoed
    if (style.echo)
    {
        d_desc_style_echo(&style,
                          &_session->heard);
    }

    // what was understood, where it saw past a slip (L22 A)
    if ( (_report->read_as[0] != '\0') &&
         (d_internal_desc_put_line(_put,
                                   _context,
                                   _report->read_as,
                                   "",
                                   "")) )
    {
        return 1;
    }

    // each term of the reply, said after its lead
    for (size_t i = 0; i < reply.count; ++i)
    {
        // a line the caller stopped at
        if ( (d_desc_say_led(_session,
                             &reply,
                             i,
                             &style,
                             said,
                             sizeof(said)) != 0u) &&
             (d_internal_desc_put_line(_put,
                                       _context,
                                       said,
                                       "",
                                       "")) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether a meaning is several sentences, a command and a question after
 *        it, "push 6 and what is on top?", (and (command ...) (question ...))
 *        (DS217 A).
 *
 * @param[in] _session  the session.
 * @param[in] _meaning  the meaning, or `NULL`.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_sentences(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _meaning
)
{
    return ( (d_desc_term_is(_session,
                             _meaning,
                             "and"))      &&
             (_meaning->count == 3u)      &&
             (d_desc_term_is(_session,
                             _meaning->items[1],
                             "command"))  &&
             (d_desc_term_is(_session,
                             _meaning->items[2],
                             "question")) );
}

/**
 * @brief Each sentence of a meaning that is several
 *        (d_internal_desc_sentences) offered in turn, as if said alone, and
 *        what it says put; the rest left where one is not done.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _text     the text that said them.
 * @param[in]     _size     its size in bytes.
 * @param[in]     _report   what it was read as.
 * @param[in]     _offer    how a reading is offered.
 * @param[in]     _with     the offer's own: the receiver, or the group.
 * @param[in]     _style    the style, or `NULL` for the session's.
 * @param[in]     _put      where each line goes.
 * @param[in,out] _context  the put's own.
 * @param[in,out] _failed   the sentences that failed.
 * @return 1 when a put asks to stop, else 0.
 */
static int
d_internal_desc_converse_each(
    struct dj_desc*              _session,
    const char*                  _text,
    size_t                       _size,
    const struct dj_desc_report* _report,
    fn_desc_internal_offer       _offer,
    const void*                  _with,
    const struct dj_desc_style*  _style,
    fn_desc_put                  _put,
    void*                        _context,
    int*                         _failed
)
{
    const struct dj_desc_term* const all    = _report->readings[0].meaning;
    const int                        before = *_failed;
    struct dj_desc_report            one    = { 0 };

    // each sentence, while the one before it was done
    for (size_t i = 1u;
         ( (i < all->count) &&
           (*_failed == before) );
         ++i)
    {
        one                     = *_report;
        one.count               = 1u;
        one.found               = 1u;
        one.tied                = 0u;
        one.readings[0].meaning = all->items[i];

        // what was understood is said once
        if (i != 1u)
        {
            one.read_as[0] = '\0';
        }

        // a line the caller stopped at
        if (d_internal_desc_converse_offered(_session,
                                             _text,
                                             _size,
                                             &one,
                                             D_DESC_OK,
                                             _offer,
                                             _with,
                                             _style,
                                             _put,
                                             _context,
                                             _failed))
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief One sentence of a conversation, read and offered: one that fails
 *        puts its message, and its suggestion as a question; one that is done,
 *        or asked about (DS92 A), puts what was understood where it saw past a
 *        slip, and each reply in the style given, or the session's, after its
 *        lead where it has one, echoing what it has heard where the style
 *        asks.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _text      the sentence.
 * @param[in]     _size      its size in bytes.
 * @param[in]     _offer     what offers it: to a receiver, or to a group.
 * @param[in]     _with      the offer's own: the receiver, or the group.
 * @param[in]     _style     the style, or `NULL` for the session's.
 * @param[in]     _put       where each line goes.
 * @param[in,out] _context   the put's own.
 * @param[in,out] _failed    the sentences that failed: one more for this.
 * @return 1 when a put asks to stop, else 0.
 */
static int
d_internal_desc_converse_one(
    struct dj_desc*             _session,
    const char*                 _text,
    size_t                      _size,
    fn_desc_internal_offer      _offer,
    const void*                 _with,
    const struct dj_desc_style* _style,
    fn_desc_put                 _put,
    void*                       _context,
    int*                        _failed
)
{
    struct dj_desc_report report = { 0 };

    const int status = d_desc_read(_session,
                             _text,
                             _size,
                             &report);

    // a command and a question: each in turn
    if ( (status == D_DESC_OK) &&
         (d_internal_desc_sentences(_session,
                                    report.readings[0].meaning)) )
    {
        return d_internal_desc_converse_each(_session,
                                             _text,
                                             _size,
                                             &report,
                                             _offer,
                                             _with,
                                             _style,
                                             _put,
                                             _context,
                                             _failed);
    }

    return d_internal_desc_converse_offered(_session,
                                            _text,
                                            _size,
                                            &report,
                                            status,
                                            _offer,
                                            _with,
                                            _style,
                                            _put,
                                            _context,
                                            _failed);
}

/**
 * @brief d_desc_offer, as a conversation's offering: to the one receiver.
 *
 * @param[in]     _with     the receiver.
 * @param[in,out] _session  the session.
 * @param[in]     _text     the sentence.
 * @param[in]     _size     its size in bytes.
 * @param[in,out] _report   its report.
 * @param[out]    _reply    what was said back.
 * @return as d_desc_offer.
 */
static int
d_internal_desc_offer_to_one(
    const void*            _with,
    struct dj_desc*        _session,
    const char*            _text,
    size_t                 _size,
    struct dj_desc_report* _report,
    struct dj_desc_reply*  _reply
)
{
    return d_desc_offer(_session,
                        _text,
                        _size,
                        (const struct dj_desc_receiver*)_with,
                        _report,
                        _reply);
}

/**
 * @brief Line by line, a blank line or a comment passed by, sentence by
 *        sentence (d_internal_desc_sentence_end): each read and offered, and
 *        what it says put (d_internal_desc_converse_one). A put that asks to
 *        stop ends it.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _text     the text.
 * @param[in]     _size     its size in bytes.
 * @param[in]     _offer    how a reading is offered.
 * @param[in]     _with     to whom.
 * @param[in]     _style    the style replies are written in, or `NULL`.
 * @param[in]     _put      where each line goes.
 * @param[in,out] _context  _put's.
 * @return how many sentences failed; -1 for a missing argument.
 */
static int
d_internal_desc_converse_lines(
    struct dj_desc*             _session,
    const char*                 _text,
    size_t                      _size,
    fn_desc_internal_offer      _offer,
    const void*                 _with,
    const struct dj_desc_style* _style,
    fn_desc_put                 _put,
    void*                       _context
)
{
    size_t   end = 0u;
    size_t   at = 0u;
    size_t   stop = 0u;
    int      failed = 0;

    // a session, a text, an offering and a line writer
    if ( (_session == NULL)  ||
         (_text == NULL)     ||
         (_offer == NULL)    ||
         (_with == NULL)     ||
         (_put == NULL) )
    {
        return -1;
    }

    // each line
    for (size_t line = 0; line < _size; line = end + 1u)
    {
        // up to its end
        for (end = line;
             ( (end < _size) &&
               (_text[end] != '\n') );
             ++end)
        {
        }

        // the spaces before it
        for (at = line;
             ( (at < end) &&
               ( (_text[at] == ' ') ||
                 (_text[at] == '\t') ) );
             ++at)
        {
        }

        // a comment
        if ( (at < end) &&
             (_text[at] == '#') )
        {
            continue;
        }

        // each sentence of the line
        for (; at < end; at = stop)
        {
            // the spaces before it
            while ( (at < end) &&
                    ( (_text[at] == ' ')   ||
                      (_text[at] == '\t')  ||
                      (_text[at] == '\r') ) )
            {
                ++at;
            }

            // the line's end
            if (at >= end)
            {
                break;
            }

            stop = d_internal_desc_sentence_end(_text,
                                                end,
                                                at);

            // the caller asked to stop
            if (d_internal_desc_converse_one(_session,
                                             _text + at,
                                             stop - at,
                                             _offer,
                                             _with,
                                             _style,
                                             _put,
                                             _context,
                                             &failed))
            {
                return failed;
            }
        }
    }

    return failed;
}

/*
d_desc_internal_converse
  d_internal_desc_converse_lines, the style given the one the session replies
in while it runs (d_desc_replying; DS140 B), and the one before it again
after; with no style, the one before it.
*/
int
d_desc_internal_converse(
    struct dj_desc*             _session,
    const char*                 _text,
    size_t                      _size,
    fn_desc_internal_offer      _offer,
    const void*                 _with,
    const struct dj_desc_style* _style,
    fn_desc_put                 _put,
    void*                       _context
)
{
    const struct dj_desc_style* was = NULL;

    // no session
    if (_session == NULL)
    {
        return -1;
    }

    was                = _session->replying;
    _session->replying = (_style != NULL) ? _style : was;
    int failed         = d_internal_desc_converse_lines(_session,
                                                        _text,
                                                        _size,
                                                        _offer,
                                                        _with,
                                                        _style,
                                                        _put,
                                                        _context);
    _session->replying = was;

    return failed;
}

/*
d_desc_converse
  d_desc_internal_converse, each sentence offered to the receiver.
*/
int
d_desc_converse(
    struct dj_desc*                _session,
    const char*                    _text,
    size_t                         _size,
    const struct dj_desc_receiver* _receiver,
    const struct dj_desc_style*    _style,
    fn_desc_put                    _put,
    void*                          _context
)
{
    return d_desc_internal_converse(_session,
                                    _text,
                                    _size,
                                    d_internal_desc_offer_to_one,
                                    _receiver,
                                    _style,
                                    _put,
                                    _context);
}

/**
 * @brief A term with each part equal to one given swapped for another: a
 *        receiver's "the stack" for what it is named (DS139 C).
 *
 * @param[in,out] _session  the session: its scratch.
 * @param[in]     _term     the term.
 * @param[in]     _self     the part swapped.
 * @param[in]     _with     what it is swapped for.
 * @param[out]    _swapped  set to 1 where a part was swapped.
 * @return the term swapped, or as it was for a list too long or a scratch
 *         spent.
 */
static const struct dj_desc_term*
d_internal_desc_say_swap(
    struct dj_desc*            _session,
    const struct dj_desc_term* _term,
    const struct dj_desc_term* _self,
    const struct dj_desc_term* _with,
    int*                       _swapped
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_FOLD_ITEMS];
    int                        changed = 0;

    // the part itself
    if (d_desc_term_equal(_term,
                          _self))
    {
        *_swapped = 1;

        return _with;
    }

    // anything but a list, or one too long: as it is
    if ( (_term->kind != D_DESC_TERM_LIST) ||
         (_term->count > D_INTERNAL_DESC_FOLD_ITEMS) )
    {
        return _term;
    }

    // each item, swapped
    for (size_t i = 0; i < _term->count; ++i)
    {
        items[i] = d_internal_desc_say_swap(_session,
                                            _term->items[i],
                                            _self,
                                            _with,
                                            _swapped);
        changed |= (items[i] != _term->items[i]);
    }

    // none changed, or none made: as it is
    if (!changed)
    {
        return _term;
    }

    const struct dj_desc_term* made = d_desc_term_list(_session,
                                                       items,
                                                       _term->count);

    return (made != NULL) ? made : _term;
}

/**
 * @brief Whether a term says a name anywhere: a list headed by "name", as a
 *        reply that names a thing says one ("I called the stack todo.").
 *
 * @param[in] _session  the session: its symbols.
 * @param[in] _term     the term.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_say_names(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term
)
{
    // a name itself
    if (d_desc_term_is(_session,
                       _term,
                       "name"))
    {
        return 1;
    }

    // each item of a list, for one
    for (size_t i = 0;
         ( (_term != NULL)                    &&
           (_term->kind == D_DESC_TERM_LIST)  &&
           (i < _term->count) );
         ++i)
    {
        if (d_internal_desc_say_names(_session,
                                      _term->items[i]))
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief A reply's term as d_desc_say_led says it: its receiver's "the
 *        stack" swapped for what the reply names it, by its name or by its
 *        place as the style says (DS139 C); by its place where the term
 *        says a name of its own, so that a stack just named is not said by
 *        that name twice ("I called the first stack todo.").
 *
 * @param[in,out] _session  the session.
 * @param[in]     _reply    the reply.
 * @param[in]     _index    the term's index.
 * @param[in]     _style    the style, or NULL for the default.
 * @param[out]    _swapped  set to 1 where the term names its receiver.
 * @return the term to say.
 */
static const struct dj_desc_term*
d_internal_desc_say_named(
    struct dj_desc*             _session,
    const struct dj_desc_reply* _reply,
    size_t                      _index,
    const struct dj_desc_style* _style,
    int*                        _swapped
)
{
    const struct dj_desc_term* placed = _reply->placed[_index];
    const unsigned             named = (_style != NULL)
                                           ? _style->named
                                           : (unsigned)D_CFG_DESC_STYLE_NAMED;
    const struct dj_desc_term* with =
        ( (named == D_DESC_NAMED_PLACE) ||
          (d_internal_desc_say_names(_session,
                                     _reply->say[_index])) )
            ? placed
            : _reply->named[_index];

    *_swapped = 0;

    // not named, or not by a place: (np KIND (det the) PLACE)
    if ( (placed == NULL)                    ||
         (with == NULL)                      ||
         (placed->kind != D_DESC_TERM_LIST)  ||
         (placed->count < 3u) )
    {
        return _reply->say[_index];
    }

    // its "the stack": the place's np, its kind and its "the"
    const struct dj_desc_term* self = d_desc_term_list(_session,
                                                       placed->items,
                                                       3u);

    return (self != NULL) ? d_internal_desc_say_swap(_session,
                                                     _reply->say[_index],
                                                     self,
                                                     with,
                                                     _swapped)
                          : _reply->say[_index];
}

/*
d_desc_say_led
  The lead written as a part of a sentence - no capital, no mark - then its
first letter a capital, then ": ", then the term as d_desc_say writes it. A
term that names its receiver (DS139 C) is said with it named, and no lead.
*/
size_t
d_desc_say_led(
    struct dj_desc*             _session,
    const struct dj_desc_reply* _reply,
    size_t                      _index,
    const struct dj_desc_style* _style,
    char*                       _out,
    size_t                      _capacity
)
{
    struct dj_desc_style part;
    size_t               at = 0u;
    int                  swapped = 0;

    // a reply's term, and room
    if ( (_session == NULL)         ||
         (_reply == NULL)           ||
         (_index >= _reply->count)  ||
         (_out == NULL)             ||
         (_capacity == 0u) )
    {
        return 0u;
    }

    _out[0] = '\0';

    const struct dj_desc_term* term = d_internal_desc_say_named(_session,
                                                                _reply,
                                                                _index,
                                                                _style,
                                                                &swapped);

    // its lead as a part of a sentence, a capital first, and ": ", unless
    // the term names its receiver
    if ( (_reply->lead[_index] != NULL) &&
         (!swapped) )
    {
        d_desc_internal_style_default(_session,
                                      &part);
        part.capitals = 0u;
        part.marks    = 0u;
        at = d_desc_say(_session,
                        _reply->lead[_index],
                        &part,
                        _out,
                        _capacity);

        // nothing said, or no room for more: no lead
        if ( (at == 0u) ||
             (at + 3u >= _capacity) )
        {
            at      = 0u;
            _out[0] = '\0';
        }
        else
        {
            _out[0]    = (char)toupper((unsigned char)_out[0]);
            _out[at++] = ':';
            _out[at++] = ' ';
            _out[at]   = '\0';
        }
    }

    const size_t said = d_desc_say(_session,
                                   term,
                                   _style,
                                   _out + at,
                                   _capacity - at);

    return (said != 0u) ? at + said : 0u;
}


//==============================================================================
// 6.  A HOST'S BUILD
//==============================================================================

// dj_internal_desc_names
//   constant: each struct D_DESC_STRUCTS names, by its name.
#define D_INTERNAL_DESC_NAME_OF(_name) #_name,
static const char* const dj_internal_desc_names[] =
{
    D_DESC_STRUCTS(D_INTERNAL_DESC_NAME_OF) NULL
};
#undef D_INTERNAL_DESC_NAME_OF

// dj_internal_desc_sizes
//   constant: each struct's size, as the library was built with it.
static const size_t dj_internal_desc_sizes[] =
{
    D_DESC_STRUCTS(D_DESC_SIZE_OF) (size_t)0
};

/*
d_desc_internal_check_sizes
  Each of the host's sizes against the library's, in order, until the host's
0; a struct that differs named in _why while it fits. A list longer or shorter
than the library's is -1, said.
*/
int
d_desc_internal_check_sizes(
    const char* const* _names,
    const size_t*      _sizes,
    char*              _why,
    size_t             _capacity,
    va_list            _ap
)
{
    size_t at     = 0u;
    size_t i      = 0u;
    int    differ = 0;
    size_t host   = 0u;

    // an empty text first
    if (_capacity != 0u)
    {
        _why[0] = '\0';
    }

    // each of the host's sizes, to its 0
    for (host = va_arg(_ap,
                       size_t);
         host != 0u;
         host = va_arg(_ap,
                       size_t), ++i)
    {
        // more than the library's
        if (_sizes[i] == 0u)
        {
            differ = -1;

            break;
        }

        // another size: counted, and named where it fits
        if (host != _sizes[i])
        {
            ++differ;

            // named
            if ( (at < _capacity) &&
                 (_capacity != 0u) )
            {
                int n = snprintf(_why + at,
                                 _capacity - at,
                                 "%s%s: the host's %lu bytes, the "
                                 "library's %lu",
                                 (at != 0u) ? "; " : "",
                                 _names[i],
                                 (unsigned long)host,
                                 (unsigned long)_sizes[i]);
                at = (n > 0) ? at + (size_t)n : at;
            }
        }
    }

    // fewer than the library's, or more
    if ( (differ == -1) ||
         (_sizes[i] != 0u) )
    {
        // said
        if (_capacity != 0u)
        {
            (void)snprintf(_why,
                           _capacity,
                           "the host's headers list %s structs than the "
                           "library's",
                           (differ == -1) ? "more" : "fewer");
        }

        return -1;
    }

    return differ;
}

/*
d_desc_check_sizes
  desc_session.h's list, compared by d_desc_internal_check_sizes.
*/
int
d_desc_check_sizes(
    char*  _why,
    size_t _capacity,
    ...
)
{
    va_list ap;

    va_start(ap,
             _capacity);

    const int differ = d_desc_internal_check_sizes(dj_internal_desc_names,
                                                   dj_internal_desc_sizes,
                                                   _why,
                                                   _capacity,
                                                   ap);

    va_end(ap);

    return differ;
}
