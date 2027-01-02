/*******************************************************************************
* djinterp [desc]                                                     desc_say.c
*
*   desc's writer, and its styles. A term is written by a construction whose
* meaning it fits: the construction's $n are bound to the term's parts, and its
* pattern is said with each slot written from its part. Of the constructions
* that fit, the style's preferred go first; then the more specific, an idiom
* for the whole term ("au sommet" for (on (np top))) before a pattern of slots
* ("sur {COORD}"); among the equally specific, those echo saw the reader use,
* then those of the style's tone, then by rank. One that cannot say a part gives
* way to the next.
*
*   The words are tokens until the end, so the article is chosen from the word
* that follows it ("an 8", "a unicorn", "an SQLite"), a mark takes no space
* before it, and the sentence's first word, if a word, takes its capital.
*   A write takes its writer and its words from the session's scratch and gives
* them back when its text is out (DS188 A), where the arena keeps marks.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_say.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./desc_internal.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <string.h>  // memcpy, strlen, strcmp
// djinterp
#include "../../../../inc/djinterp/c/text/symbol/emoji/emoji.h"  // encoding
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint8_t,
                                                       // uint16_t, uint32_t


//==============================================================================
// 1.  STYLES
//==============================================================================

/*
d_desc_style_init
  Zeroed, then each default its knob's (cfg_desc_session.h, section 1.4): tone,
serial comma, counts and values in words or digits and their bounds, number
words at a sentence's start, capitals, marks, grouping, echo, sums, spelling,
naming, address and asking; the language's own number flags. `NULL` is left
alone.
*/
void
d_desc_style_init(
    struct dj_desc_style* _style
)
{
    // no style to set
    if (_style == NULL)
    {
        return;
    }

    memset(_style,
           0,
           sizeof(*_style));
    // each default a knob (cfg_desc_session.h, section 1.4)
    _style->tone         = (uint8_t)D_CFG_DESC_STYLE_TONE;
    _style->serial       = (uint8_t)D_CFG_DESC_STYLE_SERIAL;
    _style->numbers      = (uint8_t)D_CFG_DESC_STYLE_COUNTS;
    _style->values       = (uint8_t)D_CFG_DESC_STYLE_VALUES;
    _style->words_upto   = (int64_t)D_CFG_DESC_STYLE_COUNTS_UPTO;
    _style->values_upto  = (int64_t)D_CFG_DESC_STYLE_VALUES_UPTO;
    _style->start_words  = (uint8_t)D_CFG_DESC_STYLE_START_WORDS;
    _style->capitals     = (uint8_t)D_CFG_DESC_STYLE_CAPITALS;
    _style->marks        = (uint8_t)D_CFG_DESC_STYLE_MARKS;
    _style->group        = (uint8_t)D_CFG_DESC_STYLE_GROUP;
    _style->echo         = (uint8_t)D_CFG_DESC_STYLE_ECHO;
    _style->sums         = (uint8_t)D_CFG_DESC_STYLE_SUMS;
    _style->spelling     = (uint8_t)D_CFG_DESC_STYLE_SPELLING;
    _style->named        = (uint8_t)D_CFG_DESC_STYLE_NAMED;
    _style->address      = (uint8_t)D_CFG_DESC_STYLE_ADDRESS;
    _style->asking       = (uint8_t)D_CFG_DESC_STYLE_ASKING;
    _style->number_flags = ~0u;

    return;
}

/*
d_desc_style_tone
  The tone the style prefers; `NULL` is left alone.
*/
void
d_desc_style_tone(
    struct dj_desc_style* _style,
    unsigned              _tone
)
{
    // the tone, where there is a style
    if (_style != NULL)
    {
        _style->tone = (uint8_t)_tone;
    }

    return;
}

/*
d_desc_style_numbers
  How counts are written, and the bound D_DESC_NUMBERS_UPTO writes them in words
to; `NULL` is left alone.
*/
void
d_desc_style_numbers(
    struct dj_desc_style* _style,
    unsigned              _mode,
    int64_t               _words_upto
)
{
    // the mode and its bound, where there is a style
    if (_style != NULL)
    {
        _style->numbers    = (uint8_t)_mode;
        _style->words_upto = _words_upto;
    }

    return;
}

#if D_CFG_DESC_ECHO
/**
 * @brief Numbers of one use as they were seen: all in words when only words
 *        were, all in digits when only digits, and in words up to the largest
 *        written so when every number in digits was larger; else as the style
 *        had them.
 *
 * @param[in]     _seen  what was seen of that use's numbers.
 * @param[in,out] _mode  the style's mode for them, D_DESC_NUMBERS_*.
 * @param[in,out] _upto  its bound for words.
 */
static void
d_internal_desc_echo_tally(
    const struct dj_desc_tally* _seen,
    uint8_t*                    _mode,
    int64_t*                    _upto
)
{
    // numbers seen only in words, or only in digits; else as they were
    if (_seen->forms == D_DESC_TALLY_WORDS)
    {
        *_mode = D_DESC_NUMBERS_WORDS;
    }
    else if (_seen->forms == D_DESC_TALLY_DIGITS)
    {
        *_mode = D_DESC_NUMBERS_DIGITS;
    }
    else if ( (_seen->forms == (D_DESC_TALLY_WORDS | D_DESC_TALLY_DIGITS)) &&
              (_seen->words_most < _seen->digits_least) )
    {
        *_mode = D_DESC_NUMBERS_UPTO;
        *_upto = _seen->words_most;
    }

    return;
}
#endif

/*
d_desc_style_echo
  Follows what a reading saw, where echo is built: its serial comma and its
grouping where it showed them, counts as its counts were written, values as its
values were, each by d_internal_desc_echo_tally; and the constructions it used,
for their options. Without echo, the style is left as it is.
*/
void
d_desc_style_echo(
    struct dj_desc_style*          _style,
    const struct dj_desc_evidence* _seen
)
{
    // no style, or nothing seen
    if ( (_style == NULL) ||
         (_seen == NULL) )
    {
        return;
    }

#if D_CFG_DESC_ECHO
    _style->seen = _seen;

    // a serial comma seen, or seen left out
    if (_seen->serial != 0u)
    {
        _style->serial = (_seen->serial == 2u) ? D_DESC_SERIAL_ON
                                               : D_DESC_SERIAL_OFF;
    }

    // digits seen grouped, or not
    if (_seen->grouping != 0u)
    {
        _style->group = (_seen->grouping == 2u) ? 1u : 0u;
    }

    d_internal_desc_echo_tally(&_seen->counts,
                               &_style->numbers,
                               &_style->words_upto);
    d_internal_desc_echo_tally(&_seen->values,
                               &_style->values,
                               &_style->values_upto);
#endif

    return;
}

/*
d_desc_evidence_fold
  What one reading saw, kept in the conversation's: each thing it showed
replaces what was there, and each construction's options move to the last place,
the oldest dropped when D_DESC_EVIDENCE_USED are kept.
*/
void
d_desc_evidence_fold(
    struct dj_desc_evidence*       _into,
    const struct dj_desc_evidence* _from
)
{
    size_t k = 0u;

    // nothing to fold
    if ( (_into == NULL) ||
         (_from == NULL) )
    {
        return;
    }

    // what the reading showed replaces what was kept
    if (_from->serial != 0u)
    {
        _into->serial = _from->serial;
    }

    if (_from->grouping != 0u)
    {
        _into->grouping = _from->grouping;
    }

    // each use's numbers are kept together: their forms and the bound
    if (_from->values.forms != 0u)
    {
        _into->values = _from->values;
    }

    if (_from->counts.forms != 0u)
    {
        _into->counts = _from->counts;
    }

    if (_from->mark != 0u)
    {
        _into->mark = _from->mark;
    }

    // each construction's options, the latest last
    for (size_t i = 0; i < _from->used; ++i)
    {
        // the construction kept before, if it was
        for (k = 0;
             ( (k < _into->used) &&
               (_into->names[k] != _from->names[i]) );
             ++k)
        {
        }

        // kept: moved to the end
        if (k < _into->used)
        {
            for (; k + 1u < _into->used; ++k)
            {
                _into->names[k]   = _into->names[k + 1u];
                _into->choices[k] = _into->choices[k + 1u];
            }

            --_into->used;
        }
        else if (_into->used == D_DESC_EVIDENCE_USED)
        {
            // else, with no room, the oldest dropped
            for (k = 0; k + 1u < _into->used; ++k)
            {
                _into->names[k]   = _into->names[k + 1u];
                _into->choices[k] = _into->choices[k + 1u];
            }

            --_into->used;
        }

        _into->names[_into->used]   = _from->names[i];
        _into->choices[_into->used] = _from->choices[i];
        ++_into->used;
    }

    return;
}

/*
d_desc_internal_style_default
  The style the session replies in now (d_desc_replying; DS140 B), so that
what a receiver writes in its reply is in the reply's style; else
d_desc_style_init, then the language's serial comma; with no session, the
knobs' alone.
*/
void
d_desc_internal_style_default(
    const struct dj_desc* _session,
    struct dj_desc_style* _style
)
{
    // the style the session replies in now
    if ( (_session != NULL) &&
         (_session->replying != NULL) )
    {
        *_style = *_session->replying;

        return;
    }

    d_desc_style_init(_style);

    // the language's serial comma and grouping, where there is a session
    if (_session != NULL)
    {
        _style->serial = _session->language->profile.serial_comma
                             ? D_DESC_SERIAL_ON : D_DESC_SERIAL_OFF;
    }

    return;
}


//==============================================================================
// 2.  THE WORDS SO FAR
//==============================================================================

// D_INTERNAL_DESC_SAY_TOKENS
//   constant: the most words and marks a sentence is written in.
#define D_INTERNAL_DESC_SAY_TOKENS 256u

// D_INTERNAL_DESC_SAY_*
//   constants: what a word said is, for what meets it.

// D_INTERNAL_DESC_SAY_WORD
//   constant: a word: capitalised first.
#define D_INTERNAL_DESC_SAY_WORD      1u

// D_INTERNAL_DESC_SAY_NAME
//   constant: a name: as written, but capitalised where it begins a sentence
// ("Todo holds two numbers."; DS139 C).
#define D_INTERNAL_DESC_SAY_NAME      2u

// D_INTERNAL_DESC_SAY_DIGITS
//   constant: a number in digits.
#define D_INTERNAL_DESC_SAY_DIGITS    3u

// D_INTERNAL_DESC_SAY_WORDS
//   constant: a number in words.
#define D_INTERNAL_DESC_SAY_WORDS     4u

// D_INTERNAL_DESC_SAY_MARK
//   constant: a mark: no space before.
#define D_INTERNAL_DESC_SAY_MARK      5u

// D_INTERNAL_DESC_SAY_OPEN
//   constant: an opening: no space after.
#define D_INTERNAL_DESC_SAY_OPEN      6u

// D_INTERNAL_DESC_SAY_ART
//   constant: the article, "a" or "an" by the word after it.
#define D_INTERNAL_DESC_SAY_ART       7u

// D_INTERNAL_DESC_SAY_TEXT
//   constant: a quoted text.
#define D_INTERNAL_DESC_SAY_TEXT      8u

// D_INTERNAL_DESC_SAY_JOIN
//   constant: a hyphen: no space either side.
#define D_INTERNAL_DESC_SAY_JOIN      9u

// dj_internal_desc_said
//   struct: a word or mark said.
struct dj_internal_desc_said
{
    const char* text;   // its text, the scratch's
    uint16_t    size;   // its size in bytes
    uint16_t    kind;   // D_INTERNAL_DESC_SAY_*
    uint16_t    flags;  // the word's entry's flags, for its article
    uint16_t    apart;  // 1 for an object pronoun, which no contraction
                        // takes in: "de le dépiler" (DS164 A)
};

// dj_internal_desc_turn
//   struct: a clause said to be asked inverted (DS193 A), as its line says it:
// where its subject and its finite verb end among the words said.
struct dj_internal_desc_turn
{
    size_t           subject;   // the word past its subject's last
    size_t           finite;    // the word past its finite verb; 0 for none
    unsigned         slot;      // its subject's slot, 1-based; 0 for a word
    int              never;     // 1 where no pronoun is put after that verb
    dj_desc_features features;  // its subject's, for a noun's own pronoun
};

// dj_internal_desc_verb
//   struct: a clause's verb, and the word it is being written with (DS195 A).
struct dj_internal_desc_verb
{
    const struct dj_desc_term*      term;   // the verb, its symbol, or NULL
    const struct dj_desc_entry*     entry;  // the word, or NULL for one no
                                            // lexicon has
    const struct dj_desc_lexicon*   layer;  // the lexicon the word is in
    unsigned                        which;  // which of its sense's words it
                                            // is, 0 the first
};

// dj_internal_desc_writer
//   struct: a sentence being written: its words so far, and what agrees.
struct dj_internal_desc_writer
{
    struct dj_desc*                  session;     // the session
    const struct dj_desc_style*      style;       // the style
    struct dj_internal_desc_said     said[D_INTERNAL_DESC_SAY_TOKENS];
                                                  // the words so far
    size_t                           count;       // how many
    int                              depth;       // how deep the writing
                                                  // goes, 48 at most
    int                              full;        // 1 once a word did not
                                                  // fit
    dj_desc_features                 context;     // the features the slot
                                                  // being written wants:
                                                  // what its words agree
                                                  // with
    dj_desc_features                 antecedent;  // the last noun written:
                                                  // its gender and number,
                                                  // which "it" takes
    uint8_t*                         numbers;     // the construction being
                                                  // written: the number= of
                                                  // the line that said each
                                                  // slot, 0 for none
                                                  // (DS167 A)
    uint8_t                          made;        // the number= of the line
                                                  // that said the last part
                                                  // said whole
    struct dj_internal_desc_turn*    turn;        // the clause said next, to
                                                  // be asked inverted, or
                                                  // NULL (DS193 A)
    struct dj_internal_desc_verb     verb;        // the verb of the clause
                                                  // being written (DS195 A)
    uint8_t                          led;         // 1: the part said next is
                                                  // said by a line whose to=
                                                  // is that word's (DS196 A)
};

/**
 * @brief A word or mark said, its text copied into the scratch.
 *
 * @param[in,out] _w      the writer; full once there is no room, or no memory.
 * @param[in]     _text   the text.
 * @param[in]     _size   its size in bytes.
 * @param[in]     _kind   what it is, D_INTERNAL_DESC_SAY_*.
 * @param[in]     _flags  the word's entry's flags, for its article; 0 for none.
 * @return 1 when said, 0 when it did not fit.
 */
static int
d_internal_desc_put(
    struct dj_internal_desc_writer* _w,
    const char*                     _text,
    size_t                          _size,
    unsigned                        _kind,
    unsigned                        _flags
)
{
    // no room for another token
    if (_w->count >= D_INTERNAL_DESC_SAY_TOKENS)
    {
        _w->full = 1;

        return 0;
    }

    char* copy = d_desc_internal_arena_text(_w->session->scratch,
                                            _text,
                                            _size);

    // no memory for its text
    if (copy == NULL)
    {
        _w->full = 1;

        return 0;
    }

    _w->said[_w->count].text  = copy;
    _w->said[_w->count].size  = (uint16_t)_size;
    _w->said[_w->count].kind  = (uint16_t)_kind;
    _w->said[_w->count].flags = (uint16_t)_flags;
    _w->said[_w->count].apart = 0u;
    ++_w->count;

    return 1;
}

/**
 * @brief A pattern's literal said: one of ,.:;?!) a mark, and so one that
 *        starts with an apostrophe (a possessive's 's: DS91 A), a lone one
 *        's after a word that does not end in s ("the people's names", "the
 *        carts' drivers": DS217 A); "(" an opening, "-" a join, anything
 *        else a word.
 *
 * @param[in,out] _w       the writer.
 * @param[in]     _symbol  the literal.
 * @return 1 when said, 0 when it did not fit.
 */
static int
d_internal_desc_put_literal(
    struct dj_internal_desc_writer* _w,
    uint32_t                        _symbol
)
{
    const char* text = d_desc_symbol_text(_w->session,
                                          _symbol);
    size_t      size = strlen(text);
    unsigned    kind = D_INTERNAL_DESC_SAY_WORD;

    // a plural's apostrophe, after one that does not end in s: 's
    if ( (size == 1u)                           &&
         (text[0] == '\'')                      &&
         (_w->count != 0u)                      &&
         (_w->said[_w->count - 1u].size != 0u)  &&
         (_w->said[_w->count - 1u]
              .text[_w->said[_w->count - 1u].size - 1u] != 's') )
    {
        text = "'s";
        size = 2u;
    }

    // a mark that sticks to the word before it: a stop, or 's
    if ( ( (size == 1u) &&
           (strchr(",.:;?!)'",
                   text[0]) != NULL) ) ||
         ( (size > 1u) &&
           (text[0] == '\'') ) )
    {
        kind = D_INTERNAL_DESC_SAY_MARK;
    }
    else if ( (size == 1u) &&
              (text[0] == '(') )
    {
        kind = D_INTERNAL_DESC_SAY_OPEN;
    }
    else if ( (size == 1u) &&
              (text[0] == '-') )
    {
        kind = D_INTERNAL_DESC_SAY_JOIN;
    }

    return d_internal_desc_put(_w,
                               text,
                               size,
                               kind,
                               0);
}


//==============================================================================
// 3.  FITTING A MEANING
//==============================================================================

/**
 * @brief A construction's element that binds a slot: a slot, a list or a {many
 *        X}.
 *
 * @param[in] _g     the grammar.
 * @param[in] _x     the construction.
 * @param[in] _slot  the slot's number.
 * @return the element, or `NULL` for none.
 */
static const struct dj_desc_elem*
d_internal_desc_slot_elem(
    const struct dj_desc_grammar*      _g,
    const struct dj_desc_construction* _x,
    unsigned                           _slot
)
{
    // the construction's elements, for the slot's
    for (size_t i = _x->lo; i < _x->hi; ++i)
    {
        if ( ( (_g->elems[i].type == D_DESC_ELEM_SLOT)  ||
               (_g->elems[i].type == D_DESC_ELEM_LIST)  ||
               (_g->elems[i].type == D_DESC_ELEM_MANY) ) &&
             (_g->elems[i].slot == _slot) )
        {
            return &_g->elems[i];
        }
    }

    return NULL;
}

/**
 * @brief Binds a construction's meaning to a term: $n binds the part it stands
 *        for (and must equal it if bound already); a splice binds items, all
 *        that are left when it is last, else as many as its slot's category
 *        could say.
 *
 * @param[in,out] _w        the writer, for the splices' lists and what could
 *                          say them.
 * @param[in]     _x        the construction.
 * @param[in]     _meaning  its meaning, or a part of it.
 * @param[in]     _term     the term, or the part it meets.
 * @param[in,out] _bound    each slot's part, `NULL` until bound.
 * @return 1 when the term fits, else 0.
 */
static int
d_internal_desc_fit(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_term*         _meaning,
    const struct dj_desc_term*         _term,
    const struct dj_desc_term**        _bound
);

/**
 * @brief Whether a category has a construction whose meaning a term fits at its
 *        top: how a splice that is not last knows where its items end.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _take  the slot's take; one that takes no category takes
 *                       anything.
 * @param[in]     _term  the term.
 * @return 1 when one could, else 0.
 */
static int
d_internal_desc_could_say(
    struct dj_internal_desc_writer* _w,
    unsigned                        _take,
    const struct dj_desc_term*      _term
)
{
    const struct dj_desc_grammar*   g = &_w->session->grammar;
    const struct dj_desc_term*      bound[D_CFG_DESC_SLOTS] = { 0 };

    // a slot of no category takes the term as it is
    if (!(_take & D_DESC_TAKE_CATEGORY))
    {
        return 1;
    }

    // each construction of the category that writes
    for (size_t i = 0; i < g->count; ++i)
    {
        // another category's, or one that only reads
        if ( (g->constructions[i].category != (_take & 0xFFu)) ||
             (g->constructions[i].use == D_DESC_USE_READ) )
        {
            continue;
        }

        memset((void*)bound,
               0,
               sizeof(bound));

        // one that could say the term
        if (d_internal_desc_fit(_w,
                                &g->constructions[i],
                                g->constructions[i].meaning,
                                _term,
                                bound))
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Items made a list of their own, in the scratch: a splice's part.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _items  the items.
 * @param[in]     _count  how many.
 * @return the list, or `NULL` when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_items(
    struct dj_internal_desc_writer*   _w,
    const struct dj_desc_term* const* _items,
    size_t                            _count
)
{
    struct dj_desc_term* term = d_desc_internal_term_new(_w->session->scratch,
                                                         D_DESC_TERM_LIST);
    const struct dj_desc_term** kept =
        (const struct dj_desc_term**)d_desc_internal_arena_get(
            _w->session->scratch,
            sizeof(*kept) * (_count + 1u));

    // no memory for the list
    if ( (term == NULL) ||
         (kept == NULL) )
    {
        return NULL;
    }

    // the items copied
    if (_count != 0u)
    {
        memcpy((void*)kept,
               (const void*)_items,
               sizeof(*kept) * _count);
    }

    term->count = (uint16_t)_count;
    term->items = kept;

    return term;
}

/**
 * @brief A term fitted to a clause with its gap filled, or with a part more
 *        (D_INTERNAL_DESC_FILL, D_INTERNAL_DESC_ADD; DS222 A): one of the
 *        term's parts is what fills it, or the part, and the clause is the term
 *        with a gap there, or without it.
 *
 * @param[in,out] _w        the writer.
 * @param[in]     _x        the construction.
 * @param[in]     _meaning  (fill CLAUSE X) or (add CLAUSE PART).
 * @param[in]     _term     the term.
 * @param[in,out] _bound    each slot's part.
 * @return 1 when it fits, else 0.
 */
static int
d_internal_desc_fit_made(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_term*         _meaning,
    const struct dj_desc_term*         _term,
    const struct dj_desc_term**        _bound
)
{
    const int add = (_meaning->items[0]->symbol == _w->session->sym.add);

    // no clause
    if (!d_desc_term_is(_w->session,
                        _term,
                        "clause"))
    {
        return 0;
    }

    // each part of the clause
    for (size_t i = 2u; i < _term->count; ++i)
    {
        const struct dj_desc_term* const part = _term->items[i];
        const struct dj_desc_term*       was[D_CFG_DESC_SLOTS] = { 0 };
        const struct dj_desc_term*       rest = NULL;
        // what fills a gap is a subject or an object
        const int                        may  =
            ( (add)                     ||
              (d_desc_term_is(_w->session,
                              part,
                              "subj"))  ||
              (d_desc_term_is(_w->session,
                              part,
                              "obj")) );

        memcpy((void*)was,
               (const void*)_bound,
               sizeof(was));

        // the part, or what it says; and the rest of the clause
        if ( (may)                                                &&
             (d_internal_desc_fit(_w,
                                  _x,
                                  _meaning->items[2],
                                  add ? part : part->items[1],
                                  _bound))                        &&
             ((rest = d_desc_internal_clause_less(_w->session,
                                                  _term,
                                                  i,
                                                  add)) != NULL)  &&
             (d_internal_desc_fit(_w,
                                  _x,
                                  _meaning->items[1],
                                  rest,
                                  _bound)) )
        {
            return 1;
        }

        memcpy((void*)_bound,
               (const void*)was,
               sizeof(was));
    }

    return 0;
}

/**
 * @brief A clause fitted to a loose line's (DS222 A): each of the line's parts
 *        finds the first of the clause's not yet taken that it fits, a slot's
 *        one its category could say, and the rest are its splice's, as they
 *        stand.
 *
 * @param[in,out] _w        the writer.
 * @param[in]     _x        the construction.
 * @param[in]     _meaning  its clause.
 * @param[in]     _term     the clause.
 * @param[in,out] _bound    each slot's part.
 * @return 1 when it fits, else 0.
 */
static int
d_internal_desc_fit_loose(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_term*         _meaning,
    const struct dj_desc_term*         _term,
    const struct dj_desc_term**        _bound
)
{
    const struct dj_desc_term* rest[64] = { 0 };
    const struct dj_desc_term* splice   = NULL;
    uint64_t                   taken    = 0u;
    size_t                     n        = 0u;

    // the verb, and no more parts than can be counted
    if ( (_term->count < 2u)   ||
         (_term->count > 64u)  ||
         (!d_internal_desc_fit(_w,
                               _x,
                               _meaning->items[1],
                               _term->items[1],
                               _bound)) )
    {
        return 0;
    }

    // each of the line's parts
    for (size_t i = 2u; i < _meaning->count; ++i)
    {
        const struct dj_desc_term* const part = _meaning->items[i];
        const int                        slot =
            (part->kind == D_DESC_TERM_SLOT);
        const struct dj_desc_elem* const e    =
            slot ? d_internal_desc_slot_elem(&_w->session->grammar,
                                             _x,
                                             part->symbol) : NULL;
        int                              found = 0;

        // what is left is its
        if ( (slot) &&
             ((part->flags & D_DESC_TERM_FLAG_SPLICE) != 0u) )
        {
            splice = part;

            continue;
        }

        // the first of the clause's that it fits
        for (size_t j = 2u;
             ( (!found) &&
               (j < _term->count) );
             ++j)
        {
            found = ( ((taken & ((uint64_t)1u << j)) == 0u)  &&
                      ( (e == NULL) ||
                        (d_internal_desc_could_say(
                             _w,
                             e->take,
                             _term->items[j])) )             &&
                      (d_internal_desc_fit(_w,
                                           _x,
                                           part,
                                           _term->items[j],
                                           _bound)) );
            taken |= found ? ((uint64_t)1u << j) : 0u;
        }

        if (!found)
        {
            return 0;
        }
    }

    // the rest, as they stand
    for (size_t j = 2u; j < _term->count; ++j)
    {
        if ((taken & ((uint64_t)1u << j)) == 0u)
        {
            rest[n++] = _term->items[j];
        }
    }

    if (splice == NULL)
    {
        return (n == 0u) ? 1 : 0;
    }

    _bound[splice->symbol] = d_internal_desc_items(_w,
                                                   rest,
                                                   n);

    return (_bound[splice->symbol] != NULL) ? 1 : 0;
}

/**
 * @brief A clause as a loose line says it, its parts in the line's order, for
 *        its verb's frames (d_desc_internal_frames_let).
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _x      the construction, its meaning a clause.
 * @param[in]     _bound  each slot's part.
 * @return the clause, or `NULL` when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_loose_said(
    struct dj_internal_desc_writer*   _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_term* const* _bound
)
{
    const struct dj_desc_term* items[64] = { 0 };
    size_t                     n         = 0u;

    // each of the line's parts: a splice's items, a slot's part, or the part
    // as the line names it
    for (size_t i = 0u; i < _x->meaning->count; ++i)
    {
        const struct dj_desc_term* const part = _x->meaning->items[i];
        const struct dj_desc_term* const said =
            (part->kind == D_DESC_TERM_SLOT) ? _bound[part->symbol] : part;
        const int                        many =
            ( (part->kind == D_DESC_TERM_SLOT) &&
              ((part->flags & D_DESC_TERM_FLAG_SPLICE) != 0u) );

        // each item of a splice, or the one
        for (size_t k = 0u;
             ( (said != NULL)                   &&
               (k < (many ? said->count : 1u))  &&
               (n < 64u) );
             ++k)
        {
            items[n++] = many ? said->items[k] : said;
        }
    }

    return d_internal_desc_items(_w,
                                 items,
                                 n);
}

/**
 * @brief A list fitted item by item, its splices taking runs: all that are left
 *        when last, else as many as the slot's category could say.
 *
 * @param[in,out] _w        the writer.
 * @param[in]     _x        the construction.
 * @param[in]     _meaning  its meaning, or a part of it, a list.
 * @param[in]     _term     the list it meets.
 * @param[in,out] _bound    each slot's part.
 * @return 1 when it fits, else 0.
 */
static int
d_internal_desc_fit_items(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_term*         _meaning,
    const struct dj_desc_term*         _term,
    const struct dj_desc_term**        _bound
)
{
    const struct dj_desc_elem* e = NULL;
    size_t                       j = 0;
    unsigned                     k = 0u;

    // each of the meaning's items
    for (size_t i = 0; i < _meaning->count; ++i)
    {
        const struct dj_desc_term* part = _meaning->items[i];

        if ( (part->kind == D_DESC_TERM_SLOT) &&
             (part->flags & D_DESC_TERM_FLAG_SPLICE) )
        {
            k    = part->symbol;
            const size_t from = j;

            if (i + 1u == _meaning->count)
            {
                j = _term->count;
            }
            else
            {
                e = d_internal_desc_slot_elem(&_w->session->grammar,
                                              _x,
                                              k);

                while ( (j < _term->count)  &&
                        (e != NULL)         &&
                        (d_internal_desc_could_say(_w,
                                                   e->take,
                                                   _term->items[j])) )
                {
                    ++j;
                }
            }

            part = d_internal_desc_items(_w,
                                         _term->items + from,
                                         j - from);

            // no memory, or a run unlike what the splice bound
            if ( (part == NULL) ||
                 ( (_bound[k] != NULL) &&
                   (!d_desc_term_equal(_bound[k],
                                       part)) ) )
            {
                return 0;
            }

            _bound[k] = part;

            continue;
        }

        if ( (j >= _term->count) ||
             (!d_internal_desc_fit(_w,
                                   _x,
                                   part,
                                   _term->items[j],
                                   _bound)) )
        {
            return 0;
        }

        ++j;
    }

    return (j == _term->count) ? 1 : 0;
}

/*
d_internal_desc_fit
  A slot binds; a list fits item by item, its splices taking runs; a clause with
its gap filled, or a part more, and a loose line's clause, each its own way
(DS222 A); anything else must equal the term.
*/
static int
d_internal_desc_fit(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_term*         _meaning,
    const struct dj_desc_term*         _term,
    const struct dj_desc_term**        _bound
)
{
    if (_term == NULL)
    {
        return 0;
    }

    // a slot binds the term, or must equal what it bound
    if (_meaning->kind == D_DESC_TERM_SLOT)
    {
        // what it bound before
        if (_bound[_meaning->symbol] != NULL)
        {
            return d_desc_term_equal(_bound[_meaning->symbol],
                                     _term);
        }

        _bound[_meaning->symbol] = _term;

        return 1;
    }

    if (_meaning->kind != D_DESC_TERM_LIST)
    {
        return d_desc_term_equal(_meaning,
                                 _term);
    }

    if (_term->kind != D_DESC_TERM_LIST)
    {
        return 0;
    }

    // a clause with its gap filled, or a part more
    if ( (_meaning->count == 3u)                           &&
         (_meaning->items[0]->kind == D_DESC_TERM_SYMBOL)  &&
         ( (_meaning->items[0]->symbol == _w->session->sym.fill) ||
           (_meaning->items[0]->symbol == _w->session->sym.add) ) )
    {
        return d_internal_desc_fit_made(_w,
                                        _x,
                                        _meaning,
                                        _term,
                                        _bound);
    }

    // a loose line's clause
    if ( (_x->loose != 0u)          &&
         (_meaning == _x->meaning)  &&
         (d_desc_term_is(_w->session,
                         _term,
                         "clause")) )
    {
        return d_internal_desc_fit_loose(_w,
                                         _x,
                                         _meaning,
                                         _term,
                                         _bound);
    }

    return d_internal_desc_fit_items(_w,
                                     _x,
                                     _meaning,
                                     _term,
                                     _bound);
}


//==============================================================================
// 4.  SAYING
//==============================================================================

/**
 * @brief A term said by a category's constructions: those whose meaning it
 *        fits, in the order d_internal_desc_rank gives, then by rank, the first
 *        that can say every part; a clause's roles fitted as its verb's frames
 *        mark them (d_desc_internal_frames_unmap).
 *
 * @note The writer goes 48 deep at most; a category has
 *       D_INTERNAL_DESC_ORDERED constructions that write at most.
 *
 * @param[in,out] _w         the writer.
 * @param[in]     _term      the term.
 * @param[in]     _category  the category.
 * @return 1 when said, 0 when no construction could.
 */
static int
d_internal_desc_say(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _term,
    unsigned                        _category
);

/**
 * @brief Whether a number is written in words, by the style: a count at a
 *        sentence's start where it asks; else counts and values each by their
 *        mode, D_DESC_NUMBERS_*.
 *
 * @param[in] _style  the style.
 * @param[in] _value  the number; one that is not whole is written in digits.
 * @param[in] _first  1 when it is the sentence's first word.
 * @param[in] _count  1 for a count, 0 for a value.
 * @return 1 for words, 0 for digits.
 */
static int
d_internal_desc_words(
    const struct dj_desc_style*  _style,
    const struct dj_desc_number* _value,
    int                          _first,
    int                          _count
)
{
    int64_t value = 0;
    int64_t bound = 0;

    // a number that is not whole is written in digits
    if (d_desc_internal_number_integer(_value,
                                       &value) != 0)
    {
        return 0;
    }

    // a count first in a sentence, where the style asks
    if ((_first)  &&
        (_count)  &&
        (_style->start_words))
    {
        return 1;
    }

    // else by the mode of counts or of values
    switch (_count ? _style->numbers : _style->values)
    {
        case D_DESC_NUMBERS_WORDS:
            return 1;

        case D_DESC_NUMBERS_UPTO:
            bound = _count ? _style->words_upto : _style->values_upto;

            return ( (value <= bound) &&
                     (value >= -bound) ) ? 1 : 0;

        case D_DESC_NUMBERS_FUNCTION:
            return (_style->words_if != NULL)
                       ? _style->words_if(_value,
                                          _style->words_context) : 0;

        default:
            return 0;
    }
}

/**
 * @brief A number said: in words by the language's writer where the style asks
 *        and they fit, else in digits, grouped as the style says.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _term   the number term.
 * @param[in]     _count  1 for a count, 0 for a value.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_say_number(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _term,
    int                             _count
)
{
    const struct dj_desc_language*   language = _w->session->language;
    char                             text[256] = { 0 };
    size_t                           size = 0u;

    // only a number is said as one
    if ( (_term == NULL) ||
         (_term->kind != D_DESC_TERM_NUMBER) )
    {
        return 0;
    }

    unsigned flags = (_w->style->number_flags == ~0u)
                         ? language->number_flags
                         : _w->style->number_flags;

    // in words, or in digits
    if (d_internal_desc_words(_w->style,
                              &_term->number,
                              _w->count == 0u,
                              _count))
    {
        size = language->number_write(language,
                                      &_term->number,
                                      flags,
                                      _w->context,
                                      text,
                                      sizeof(text));

        // a number said
        if ( (size != 0u) &&
             (size < sizeof(text)) )
        {
            return d_internal_desc_put(_w,
                                       text,
                                       size,
                                       D_INTERNAL_DESC_SAY_WORDS,
                                       0);
        }
    }

    size = d_desc_internal_number_write_digits(&_term->number,
                                               language->profile.group,
                                               language->profile.decimal,
                                               _w->style->group,
                                               text,
                                               sizeof(text));

    return (size < sizeof(text))
               ? d_internal_desc_put(_w,
                                     text,
                                     size,
                                     D_INTERNAL_DESC_SAY_DIGITS,
                                     0)
               : 0;
}

/**
 * @brief The lexicon's category a word slot takes.
 *
 * @param[in] _take  the slot's take, D_DESC_TAKE_*.
 * @return the category, or 0 for a number, a text or any word.
 */
static unsigned
d_internal_desc_take_category_of(
    unsigned _take
);

/**
 * @brief A word as a style says it: the entry the session finds for it
 *        (d_desc_internal_find_word); where the style addresses its hearer
 *        familiarly (DS123 B), a pronoun's familiar word for its sense, where
 *        a lexicon flags one ("tu" for you, where "vous" is found).
 *
 * @param[in]  _w         the writer: its session and style.
 * @param[in]  _lemma     the word, as a symbol holds it.
 * @param[in]  _category  its category.
 * @param[out] _lexicon   the lexicon it is in.
 * @return its entry, or NULL for none.
 */
static const struct dj_desc_entry*
d_internal_desc_styled_word(
    const struct dj_internal_desc_writer* _w,
    const char*                           _lemma,
    unsigned                              _category,
    const struct dj_desc_lexicon**        _lexicon
)
{
    const struct dj_desc_entry* entry = NULL;

    // a pronoun said familiarly: the familiar word of its sense, if any
    for (size_t l = 0;
         ( (_w->style->address == D_DESC_ADDRESS_FAMILIAR)  &&
           (_category == D_DESC_CATEGORY_PRONOUN)           &&
           (l < _w->session->layer_count) );
         ++l)
    {
        for (size_t i = 0;
             (entry = d_desc_lexicon_entry(_w->session->layers[l],
                                           i)) != NULL;
             ++i)
        {
            // of the category, flagged familiar, of the word's sense
            if ( (entry->category == _category)                 &&
                 ((entry->flags & D_DESC_FLAG_FAMILIAR) != 0u)  &&
                 (strcmp((entry->sense != NULL) ? entry->sense
                                                : entry->lemma,
                         _lemma) == 0) )
            {
                *_lexicon = _w->session->layers[l];

                return entry;
            }
        }
    }

    // the word found, or another of its sense where it is read only
    // (DS148 A)
    return d_desc_internal_written_word(
               _w->session,
               d_desc_internal_find_word(_w->session,
                                         _lemma,
                                         _category,
                                         _lexicon),
               _lexicon);
}

/**
 * @brief A verb's words, the ones the writer may say its sense with, in turn
 *        (DS195 A): the one it finds first (d_internal_desc_styled_word), then
 *        each other of its category and sense that is written, through the
 *        layers.
 *
 * @param[in]  _w        the writer: its session.
 * @param[in]  _lemma    the verb, as a symbol holds it.
 * @param[in]  _which    which: 0 the first.
 * @param[out] _lexicon  the lexicon it is in.
 * @return its entry, or NULL where there are no more.
 */
static const struct dj_desc_entry*
d_internal_desc_verb_word(
    const struct dj_internal_desc_writer* _w,
    const char*                           _lemma,
    unsigned                              _which,
    const struct dj_desc_lexicon**        _lexicon
)
{
    const struct dj_desc_entry* const first =
        d_internal_desc_styled_word(_w,
                                    _lemma,
                                    D_DESC_CATEGORY_VERB,
                                    _lexicon);
    const struct dj_desc_entry*       entry = NULL;
    unsigned                          left = _which;

    // the first, or a word no lexicon has, which has no other
    if ( (_which == 0u) ||
         (first == NULL) )
    {
        return (_which == 0u) ? first : NULL;
    }

    const char* const sense = (first->sense != NULL) ? first->sense
                                                     : first->lemma;

    // each lexicon, for the others of that sense
    for (size_t l = 0; l < _w->session->layer_count; ++l)
    {
        // each of its entries
        for (size_t i = 0;
             (entry = d_desc_lexicon_entry(_w->session->layers[l],
                                           i)) != NULL;
             ++i)
        {
            // a verb of the sense, written, and as many of them on as asked
            if ( (entry != first)                           &&
                 (entry->category == D_DESC_CATEGORY_VERB)  &&
                 ((entry->flags & D_DESC_FLAG_READ) == 0u)  &&
                 (strcmp((entry->sense != NULL) ? entry->sense
                                                : entry->lemma,
                         sense) == 0)                       &&
                 (--left == 0u) )
            {
                *_lexicon = _w->session->layers[l];

                return entry;
            }
        }
    }

    return NULL;
}

/**
 * @brief A pronoun's features, by its sense: its entry's person and number, and
 *        a third person's gender, where the pronoun has none, the antecedent's
 *        ("la pile ... elle").
 *
 * @param[in,out] _w       the writer.
 * @param[in]     _symbol  the pronoun's symbol.
 * @return its features.
 */
static dj_desc_features
d_internal_desc_pronoun_features(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _symbol
)
{
    const struct dj_desc_language*   language = _w->session->language;
    const struct dj_desc_lexicon*    lexicon  = NULL;

    const struct dj_desc_entry* entry =
        d_internal_desc_styled_word(_w,
                                    d_desc_symbol_text(_w->session,
                                                       _symbol->symbol),
                                    D_DESC_CATEGORY_PRONOUN,
                                    &lexicon);
    dj_desc_features features = (entry != NULL) ? entry->features : 0u;

    // a third-person pronoun with no gender takes its antecedent's
    if ( ( ((features & D_DESC_DIM(language,
                                   PERSON)) == 0u) ||
           (D_DESC_IS(language,
                      features,
                      PERSON,
                      THIRD)) ) &&
         ((features & D_DESC_DIM(language,
                                 GENDER)) == 0u) )
    {
        features |= _w->antecedent & D_DESC_DIM(language,
                                                GENDER);
    }

    return features;
}

/**
 * @brief Whether a count is one: a number, or a sum's value (desc_calc.h), 1 or
 *        -1.
 *
 * @param[in] _w     the writer.
 * @param[in] _term  the count.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_one(
    const struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*            _term
)
{
    struct dj_desc_number   value = { 0 };
    int64_t                 integer = 0;

    return ( (d_desc_calc_value(_w->session,
                                _term,
                                &value) == D_DESC_CALC_EXACT)  &&
             (d_desc_internal_number_integer(&value,
                                             &integer) == 0)   &&
             ( (integer == 1) ||
               (integer == -1) ) );
}

/**
 * @brief A noun phrase's features, as what agrees with it reads them: its
 *        noun's, with its number - a count's by its value, a sum's too ((num
 *        4) is four), another (num X)'s by X, else plural where it says
 *        (plural) and singular where it does not.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _term  the noun phrase, (np NOUN ...).
 * @return its features.
 */
static dj_desc_features
d_internal_desc_np_features(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _term
);

/**
 * @brief The features of what a construction makes, where it says its number
 *        (number=sg or pl; DS151 A): a pack's own item, (pair 1 2).
 *
 * @param[in] _w     the writer.
 * @param[in] _head  the meaning's head.
 * @return its number and the third person; 0 where a construction making it
 *         says none, or another.
 */
static dj_desc_features
d_internal_desc_made_features(
    const struct dj_internal_desc_writer* _w,
    uint32_t                              _head
);

/**
 * @brief A bound term's features, as what agrees with it reads them: a
 *        number's by its value; a noun phrase's its noun's, with its number
 *        (d_internal_desc_np_features); a pronoun's its own, a third person's
 *        gender the antecedent's; a list joined by "and" a plural; a word's
 *        its entry's.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _term  the term, or `NULL`.
 * @return its features; 0 for one that has none.
 */
static dj_desc_features
d_internal_desc_term_features(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _term
)
{
    const struct dj_desc_language*   language = _w->session->language;
    const struct dj_desc_lexicon*    lexicon  = NULL;
    const dj_desc_features           third    = D_DESC_VAL(language,
                                                           PERSON,
                                                           THIRD);

    // no term: no features
    if (_term == NULL)
    {
        return 0u;
    }

    // a number or a sum as a thing is one: "8 est sur la pile"; a count's
    // number is its value's, which a slot taking it says (slot_features)
    if ( (_term->kind == D_DESC_TERM_NUMBER)  ||
         (_term->kind == D_DESC_TERM_TEXT)    ||
         (d_desc_calc_is(_w->session,
                         _term)) )
    {
        return third |
               D_DESC_VAL(language,
                          NUMBER,
                          SG);
    }

    if (_term->kind == D_DESC_TERM_SYMBOL)
    {
        const struct dj_desc_entry* const entry =
            d_desc_internal_find_word(_w->session,
                                      d_desc_symbol_text(_w->session,
                                                         _term->symbol),
                                      D_DESC_CATEGORY_NOUN,
                                      &lexicon);

        return (entry != NULL)
                   ? d_desc_features_merge(language,
                                           d_desc_internal_form_features(
                                               language,
                                               entry,
                                               0u),
                                           third)
                   : third;
    }

    if ( (_term->kind != D_DESC_TERM_LIST) ||
         (_term->count < 2u) )
    {
        return 0u;
    }

    const char* head = d_desc_symbol_text(_w->session,
                                          d_desc_term_head(_term));

    // a noun phrase's, by its noun
    if ( (strcmp(head,
                 "np") == 0) &&
         (_term->items[1]->kind == D_DESC_TERM_SYMBOL) )
    {
        return d_internal_desc_np_features(_w,
                                           _term);
    }

    // a pronoun's, by its word
    if ( (strcmp(head,
                 "pronoun") == 0) &&
         (_term->items[1]->kind == D_DESC_TERM_SYMBOL) )
    {
        return d_internal_desc_pronoun_features(_w,
                                                _term->items[1]);
    }

    // a choice's, by its first; what is said with only, as it is
    if ( (strcmp(head,
                 "or") == 0) ||
         (strcmp(head,
                 "only") == 0) )
    {
        return d_internal_desc_term_features(_w,
                                             _term->items[1]);
    }

    return (strcmp(head,
                   "and") == 0) ? D_DESC_VAL(language,
                                             NUMBER,
                                             PL) |
                                  third
           : (strcmp(head,
                     "name") == 0) ? D_DESC_VAL(language,
                                                NUMBER,
                                                SG) |
                                     third
                                   : d_internal_desc_made_features(
                                         _w,
                                         d_desc_term_head(_term));
}

/*
d_internal_desc_made_features
  The number every construction that makes a meaning of this head says,
number=sg or pl (DS151 A), in the third person; 0 where one says none or
another, so that a line saying a number for a head other lines make too, a
noun phrase's, leaves theirs as it was.
*/
static dj_desc_features
d_internal_desc_made_features(
    const struct dj_internal_desc_writer* _w,
    uint32_t                              _head
)
{
    const struct dj_desc_grammar*  g        = &_w->session->grammar;
    const struct dj_desc_language* language = _w->session->language;
    unsigned                       number   = 0u;

    // each construction making this head, while each says the same number
    for (size_t i = 0; i < g->count; ++i)
    {
        // another head
        if (g->constructions[i].head != _head)
        {
            continue;
        }

        // one that says none, or another
        if ( (g->constructions[i].number == 0u) ||
             ( (number != 0u) &&
               (g->constructions[i].number != number) ) )
        {
            return 0u;
        }

        number = g->constructions[i].number;
    }

    return (number == 0u) ? 0u
         : ( (number == 1u) ? D_DESC_VAL(language,
                                         NUMBER,
                                         SG)
                            : D_DESC_VAL(language,
                                         NUMBER,
                                         PL) ) |
           D_DESC_VAL(language,
                      PERSON,
                      THIRD);
}

/*
d_internal_desc_np_features
  Its noun's features (d_internal_desc_term_features) less their number, and
the number of its (num X) or (plural).
*/
static dj_desc_features
d_internal_desc_np_features(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _term
)
{
    const struct dj_desc_language*   language = _w->session->language;

    dj_desc_features features = d_internal_desc_term_features(_w,
                                                              _term->items[1]);
    features &= ~D_DESC_DIM(language,
                            NUMBER);
    const struct dj_desc_term* part = d_desc_term_part(_w->session,
                                                       _term,
                                                       "num");

    // a count: plural unless it is one
    if ( (part != NULL)       &&
         (part->count >= 2u)  &&
         ( (part->items[1]->kind == D_DESC_TERM_NUMBER) ||
           (d_desc_calc_is(_w->session,
                           part->items[1])) ) )
    {
        return features | (d_internal_desc_one(_w,
                                               part->items[1])
                               ? D_DESC_VAL(language,
                                            NUMBER,
                                            SG)
                               : D_DESC_VAL(language,
                                            NUMBER,
                                            PL));
    }

    // else the count's own number, unless it is said to be more than one: a
    // bound's, "more than 2 numbers" (DS114 A)
    if ( (part != NULL)       &&
         (part->count >= 2u)  &&
         (d_desc_term_part(_w->session,
                           _term,
                           "plural") == NULL) )
    {
        return features | (d_internal_desc_term_features(_w,
                                                         part->items[1]) &
                           D_DESC_DIM(language,
                                      NUMBER));
    }

    return features | ( (d_desc_term_part(_w->session,
                                          _term,
                                          "plural") != NULL)
                            ? D_DESC_VAL(language,
                                         NUMBER,
                                         PL)
                            : D_DESC_VAL(language,
                                         NUMBER,
                                         SG) );
}

/**
 * @brief A slot's features, as an agreement with it reads them: what its
 *        element wants, then its term's.
 *
 * @note A pronoun a slot binds bare - one the verb agrees with though it is not
 *       written ("imposui": I) - is its entry's person and number; a count is
 *       as many as its value.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _x      the construction.
 * @param[in]     _slot   the slot.
 * @param[in]     _bound  each slot's part.
 * @return its features; 0 for a slot not bound.
 */
static dj_desc_features
d_internal_desc_slot_features(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    unsigned                           _slot,
    const struct dj_desc_term* const*  _bound
)
{
    const struct dj_desc_language* language = _w->session->language;
    dj_desc_features               features = 0u;

    const struct dj_desc_elem* e =
        d_internal_desc_slot_elem(&_w->session->grammar,
                                  _x,
                                  _slot);

    // no slot, or nothing bound to it
    if ( (e == NULL) ||
         (_bound[_slot] == NULL) )
    {
        return 0u;
    }

    // a pronoun a slot binds bare - one the verb agrees with though it is not
    // written ("imposui": I) - is its entry's person and number; a count is
    // as many as its value, a sum's among them; any other, its term's
    if ( (d_internal_desc_take_category_of(e->take) ==
          D_DESC_CATEGORY_PRONOUN) &&
         (_bound[_slot]->kind == D_DESC_TERM_SYMBOL) )
    {
        features = d_internal_desc_pronoun_features(_w,
                                                    _bound[_slot]);
    }
    else if ( (e->take == D_DESC_TAKE_NUMBER) &&
              ( (_bound[_slot]->kind == D_DESC_TERM_NUMBER) ||
                (d_desc_calc_is(_w->session,
                                _bound[_slot])) ) )
    {
        features = D_DESC_VAL(language,
                              PERSON,
                              THIRD) |
                   ( d_internal_desc_one(_w,
                                         _bound[_slot])
                         ? D_DESC_VAL(language,
                                      NUMBER,
                                      SG)
                         : D_DESC_VAL(language,
                                      NUMBER,
                                      PL) );
    }
    else
    {
        features = d_internal_desc_term_features(_w,
                                                 _bound[_slot]);
    }

    // a slot said by a line that says its number: that number (DS167
    // A), and the third person where it has none, as reading takes it
    if ( (_w->numbers != NULL) &&
         (_w->numbers[_slot] != 0u) )
    {
        features = (features & ~D_DESC_DIM(language,
                                           NUMBER)) |
                   ( (_w->numbers[_slot] == 1u)
                         ? D_DESC_VAL(language,
                                      NUMBER,
                                      SG)
                         : D_DESC_VAL(language,
                                      NUMBER,
                                      PL) );

        // no person said: the third
        if ((features & D_DESC_DIM(language,
                                   PERSON)) == 0u)
        {
            features |= D_DESC_VAL(language,
                                   PERSON,
                                   THIRD);
        }
    }

    return d_desc_features_merge(language,
                                 e->want,
                                 features);
}

/**
 * @brief What a word of an element wants: the element's features, those of the
 *        slot it agrees with, and the context's; a verb that agrees and says no
 *        tense or mood is the present indicative, as reading takes it.
 *
 * @param[in,out] _w         the writer.
 * @param[in]     _x         the construction.
 * @param[in]     _e         the element.
 * @param[in]     _category  the word's category.
 * @param[in]     _bound     each slot's part.
 * @return the features wanted.
 */
static dj_desc_features
d_internal_desc_wanted(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_elem*         _e,
    unsigned                           _category,
    const struct dj_desc_term* const*  _bound
)
{
    const struct dj_desc_language*   language = _w->session->language;
    dj_desc_features                 wanted   = _e->want;

    // an agreeing word takes its slot's features
    if (_e->agree != 0u)
    {
        wanted = d_desc_features_merge(language,
                                       wanted,
                                       d_internal_desc_slot_features(
                                           _w,
                                           _x,
                                           _e->agree - 1u,
                                           _bound));
    }

    wanted = d_desc_features_merge(language,
                                   wanted,
                                   _w->context);

    // an agreeing verb or auxiliary is finite: present indicative unless
    // said otherwise ("nous sommes", not the imperative "soyons"); a
    // participle that agrees agrees in gender and number alone ("la pile a
    // été vidée", DS121), and so takes no person
    if ( ( (_category == D_DESC_CATEGORY_VERB) ||
           (_category == D_DESC_CATEGORY_AUX) )  &&
         (_e->agree != 0u)                       &&
         ( (wanted & D_DESC_DIM(language,
                                VERBFORM)) != 0u ) )
    {
        wanted &= ~D_DESC_DIM(language,
                              PERSON);
    }
    else if ( ( (_category == D_DESC_CATEGORY_VERB) ||
                (_category == D_DESC_CATEGORY_AUX) ) &&
              (_e->agree != 0u) )
    {
        // an agreeing verb is present unless said otherwise
        if ((wanted & D_DESC_DIM(language,
                                 TENSE)) == 0u)
        {
            wanted |= D_DESC_VAL(language,
                                 TENSE,
                                 PRESENT);
        }

        // and indicative
        if ((wanted & D_DESC_DIM(language,
                                 MOOD)) == 0u)
        {
            wanted |= D_DESC_VAL(language,
                                 MOOD,
                                 INDICATIVE);
        }
    }

    return wanted;
}

/**
 * @brief A slot's number, as an agreement with it reads it: a count by its
 *        value, a plural noun slot as more than one, any other by its term.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _x      the construction.
 * @param[in]     _slot   the slot.
 * @param[in]     _bound  each slot's part.
 * @return 0 for one, 1 for more, 2 for a slot not bound; else as
 *         d_desc_internal_plural answers.
 */
static unsigned
d_internal_desc_slot_plural(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    unsigned                           _slot,
    const struct dj_desc_term* const*  _bound
)
{
    const struct dj_desc_elem* e =
        d_internal_desc_slot_elem(&_w->session->grammar,
                                  _x,
                                  _slot);

    // no slot, or nothing bound: not known
    if ( (e == NULL) ||
         (_bound[_slot] == NULL) )
    {
        return 2u;
    }

    // a slot said by a line that says its number: that number (DS167 A)
    if ( (_w->numbers != NULL) &&
         (_w->numbers[_slot] != 0u) )
    {
        return (_w->numbers[_slot] == 1u) ? 0u : 1u;
    }

    // a number: plural unless it is one
    if (e->take == D_DESC_TAKE_NUMBER)
    {
        return d_internal_desc_one(_w,
                                   _bound[_slot]) ? 0u : 1u;
    }

    // a noun said in the plural
    if ( (e->take == D_DESC_TAKE_NOUN) &&
         (e->mode & D_DESC_MODE_PLURAL) )
    {
        return 1u;
    }

    return d_desc_internal_plural(_w->session,
                                  _bound[_slot]);
}

/*
d_internal_desc_take_category_of
  Each word slot's take, its category; any other take, 0.
*/
static unsigned
d_internal_desc_take_category_of(
    unsigned _take
)
{
    // the category a slot takes
    switch (_take)
    {
        case D_DESC_TAKE_NOUN:      return D_DESC_CATEGORY_NOUN;
        case D_DESC_TAKE_NAME:      return D_DESC_CATEGORY_NAME;
        case D_DESC_TAKE_ADJ:       return D_DESC_CATEGORY_ADJ;
        case D_DESC_TAKE_VERB:      return D_DESC_CATEGORY_VERB;
        case D_DESC_TAKE_UNIT:      return D_DESC_CATEGORY_UNIT;
        case D_DESC_TAKE_PRONOUN:   return D_DESC_CATEGORY_PRONOUN;
        case D_DESC_TAKE_ADV:       return D_DESC_CATEGORY_ADV;
        case D_DESC_TAKE_PREP:      return D_DESC_CATEGORY_PREP;
        case D_DESC_TAKE_MODAL:     return D_DESC_CATEGORY_MODAL;
        case D_DESC_TAKE_WH:        return D_DESC_CATEGORY_WH;
        default:                    return 0u;
    }
}

/**
 * @brief The form a word slot's word is written in: what the element, the
 *        slot it agrees with and the context want, a noun's gender its own, a
 *        third person pronoun's the antecedent's; the lemma for a .base slot,
 *        and for a new word read as it was written (DS175 A). A noun written
 *        becomes the antecedent: its gender and number.
 *
 * @param[in,out] _w         the writer: the antecedent.
 * @param[in]     _x         the construction.
 * @param[in]     _e         the slot's element.
 * @param[in]     _category  the word's category.
 * @param[in]     _entry     its entry, or the one made for a word no lexicon
 *                           has.
 * @param[in]     _found     1 when a lexicon has it, else 0.
 * @param[in]     _flags     its term's flags: D_DESC_TERM_FLAG_AS_SAID for a
 *                           word no lexicon has read as it was written,
 *                           whose lemma it is written as (DS175 A).
 * @param[in]     _bound     each slot's part.
 * @return the form.
 */
static unsigned
d_internal_desc_word_form(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_elem*         _e,
    unsigned                           _category,
    const struct dj_desc_entry*        _entry,
    int                                _found,
    unsigned                           _flags,
    const struct dj_desc_term* const*  _bound
)
{
    const struct dj_desc_language*   language = _w->session->language;

    dj_desc_features wanted = d_internal_desc_wanted(_w,
                                                     _x,
                                                     _e,
                                                     _category,
                                                     _bound);

    // a third-person pronoun with no gender takes its antecedent's
    if ( (_category == D_DESC_CATEGORY_PRONOUN)  &&
         (_found)                                &&
         ( ((_entry->features & D_DESC_DIM(language,
                                           PERSON)) == 0u) ||
           (D_DESC_IS(language,
                      _entry->features,
                      PERSON,
                      THIRD)) )                  &&
         ((_entry->features & D_DESC_DIM(language,
                                         GENDER)) == 0u) )
    {
        wanted = d_desc_features_merge(language,
                                       wanted,
                                       _w->antecedent & D_DESC_DIM(language,
                                                                   GENDER));
    }

    // a noun's gender is its own, whatever it is said after: "le programme aux
    // piles", not "aux pile", pile no masculine
    if ( (_category == D_DESC_CATEGORY_NOUN) &&
         ((_entry->features & D_DESC_DIM(language,
                                         GENDER)) != 0u) )
    {
        wanted &= ~D_DESC_DIM(language,
                              GENDER);
    }

    const unsigned form = (_e->mode & D_DESC_MODE_BASE)
                              ? D_DESC_WORD_FORM_BASE
                              : d_desc_internal_form_choose(language,
                                                            _entry,
                                                            wanted);

    // a noun is the next pronoun's antecedent
    if (_category == D_DESC_CATEGORY_NOUN)
    {
        _w->antecedent = d_desc_internal_form_features(language,
                                                       _entry,
                                                       form) &
                         (D_DESC_DIM(language,
                                     GENDER) |
                          D_DESC_DIM(language,
                                     NUMBER));
    }

    // and a name that stands for a thing, as its noun ("todo ; elle est
    // vide", todo a stack: DS139 C, DS128 A)
    const struct dj_desc_lexicon* layer = NULL;
    const struct dj_desc_entry*   noun  =
        ( (_category == D_DESC_CATEGORY_NAME) &&
          (_entry->sense != NULL) ) ? d_desc_internal_find_word(
                                          _w->session,
                                          _entry->sense,
                                          D_DESC_CATEGORY_NOUN,
                                          &layer)
                                    : NULL;

    // a name's noun: its gender, the singular's
    if (noun != NULL)
    {
        _w->antecedent = d_desc_internal_form_features(language,
                                                       noun,
                                                       0u) &
                         (D_DESC_DIM(language,
                                     GENDER) |
                          D_DESC_DIM(language,
                                     NUMBER));
    }

    // a word no lexicon has, read as it was written though the rules read it
    // as another's plural too: its lemma in any number, "five gizmos", not
    // "gizmoses", the antecedent the form wanted (DS175 A)
    return ( (!_found) &&
             (_flags & D_DESC_TERM_FLAG_AS_SAID) ) ? D_DESC_WORD_FORM_BASE
                                                   : form;
}

/**
 * @brief Writes an entry's form in the spelling the style asks for: its
 *        language's other where it asks for that (D_DESC_SPELLING_OTHER) and
 *        the language spells the form two ways, "je paye" (DS173 A); else its
 *        own, as its lexicon lists or its rules make it, "je paie".
 *
 * @param[in]  _w         the writer: its style.
 * @param[in]  _lexicon   the lexicon that has it, or `NULL` for none.
 * @param[in]  _entry     the entry: a lexicon's, or one made for a word no
 *                        lexicon has.
 * @param[in]  _form      the form.
 * @param[out] _text      the text, terminated where it fits.
 * @param[in]  _capacity  its size in bytes.
 * @return its size in bytes, as snprintf counts it; 0 for no such form.
 */
static size_t
d_internal_desc_spelled_form(
    const struct dj_internal_desc_writer* _w,
    const struct dj_desc_lexicon*         _lexicon,
    const struct dj_desc_entry*           _entry,
    unsigned                              _form,
    char*                                 _text,
    size_t                                _capacity
)
{
    const int    asked = (_w->style->spelling == D_DESC_SPELLING_OTHER);
    const size_t other = (!asked)
                             ? 0u
                             : (_lexicon != NULL)
                                 ? d_desc_lexicon_form_other(_lexicon,
                                                             _entry,
                                                             _form,
                                                             _text,
                                                             _capacity)
                                 : d_desc_inflect_other(_w->session->language,
                                                        _entry,
                                                        _form,
                                                        _text,
                                                        _capacity);

    // the other spelling, where it is asked for and the form has one
    if (other != 0u)
    {
        return other;
    }

    return (_lexicon != NULL) ? d_desc_lexicon_form(_lexicon,
                                                    _entry,
                                                    _form,
                                                    _text,
                                                    _capacity)
                              : d_desc_inflect(_w->session->language,
                                               _entry,
                                               _form,
                                               _text,
                                               _capacity);
}

/**
 * @brief Writes a word's form: its lexicon's; for a noun, a verb or an
 *        adjective no lexicon has, the language's rule's, the lemma as it is;
 *        for a new name where its slot takes one, the name as it is (DS99 A);
 *        each in the spelling the style asks for (DS173 A).
 *
 * @param[in]  _w          the writer: its language.
 * @param[in]  _lexicon    the lexicon that has it, or `NULL`.
 * @param[in]  _entry      its entry, or `NULL` for none.
 * @param[in]  _made       the entry made for a word no lexicon has.
 * @param[in]  _named      1 where the slot takes a name no lexicon has, and the
 *                         word was read as one.
 * @param[in]  _form       the form.
 * @param[out] _text       the text, terminated where it fits.
 * @param[in]  _capacity   its size in bytes.
 * @return its size in bytes, as snprintf counts it; 0 for a word of another
 *         category no lexicon has.
 */
static size_t
d_internal_desc_word_text(
    const struct dj_internal_desc_writer* _w,
    const struct dj_desc_lexicon*         _lexicon,
    const struct dj_desc_entry*           _entry,
    const struct dj_desc_entry*           _made,
    int                                   _named,
    unsigned                              _form,
    char*                                 _text,
    size_t                                _capacity
)
{
    // a word the lexicon has: its form
    if (_entry != NULL)
    {
        return d_internal_desc_spelled_form(_w,
                                            _lexicon,
                                            _entry,
                                            _form,
                                            _text,
                                            _capacity);
    }

    // else only nouns, verbs and adjectives are made, and a new name
    if ( (_made->category != D_DESC_CATEGORY_NOUN)  &&
         (_made->category != D_DESC_CATEGORY_VERB)  &&
         (_made->category != D_DESC_CATEGORY_ADJ)   &&
         (!_named) )
    {
        return 0;
    }

    // an inflected form, by the language's rules; a name has none
    if ( (_form != D_DESC_WORD_FORM_BASE) &&
         (!_named) )
    {
        return d_internal_desc_spelled_form(_w,
                                            NULL,
                                            _made,
                                            _form,
                                            _text,
                                            _capacity);
    }

    const size_t size = strlen(_made->lemma);

    // the base form as it was written
    if (size < _capacity)
    {
        memcpy(_text,
               _made->lemma,
               size + 1u);
    }

    return size;
}

/**
 * @brief Whether a word slot says an entry, as it reads one: a .state or
 *        .unaccusative slot a verb so flagged only (DS121 B, DS128 A), a
 *        .passive slot one not flagged unaccusative (DS141 A), a .clitic slot
 *        a pronoun so flagged (DS189 A), a .to= slot
 *        one whose to= is its word (d_desc_internal_to_takes; DS164 A), a
 *        .se= slot one whose se= is its (d_desc_internal_se_takes; DS170
 *        A), a .obj= slot one whose obj= is its (d_desc_internal_obj_takes;
 *        DS168 A), and a pronoun slot that wants a person, number or gender a
 *        pronoun of them only: {pronoun.acc.1} says me or nous, never le
 *        (DS164 A).
 *
 * @param[in] _w         the writer.
 * @param[in] _e         the slot's element.
 * @param[in] _category  the category it takes.
 * @param[in] _entry     the word's entry, or NULL for one no lexicon has.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_word_takes(
    const struct dj_internal_desc_writer* _w,
    const struct dj_desc_elem*            _e,
    unsigned                              _category,
    const struct dj_desc_entry*           _entry
)
{
    // a .state or .unaccusative slot says a verb so flagged only, a .clitic
    // slot a pronoun so flagged, a .person slot a word so flagged, a .passive
    // slot a verb not flagged unaccusative, a .to= slot one whose to= is its
    // word, a .se= slot one whose se= is its, and a .obj= slot one whose obj=
    // is its
    if ( ( (_e->mode & D_DESC_MODE_STATE) &&
           ( (_entry == NULL) ||
             ((_entry->flags & D_DESC_FLAG_STATE) == 0u) ) )         ||
         ( (_e->mode & D_DESC_MODE_UNACCUSATIVE) &&
           ( (_entry == NULL) ||
             ((_entry->flags & D_DESC_FLAG_UNACCUSATIVE) == 0u) ) )  ||
         ( (_e->mode & D_DESC_MODE_PASSIVE)  &&
           (_entry != NULL)                  &&
           ((_entry->flags & D_DESC_FLAG_UNACCUSATIVE) != 0u) )      ||
         ( (_e->mode & D_DESC_MODE_CLITIC) &&
           ( (_entry == NULL) ||
             ((_entry->flags & D_DESC_FLAG_CLITIC) == 0u) ) )        ||
         ( (_e->mode & D_DESC_MODE_PERSON) &&
           ( (_entry == NULL) ||
             ((_entry->flags & D_DESC_FLAG_PERSON) == 0u) ) )        ||
         (!d_desc_internal_to_takes(_w->session,
                                    _e,
                                    _entry))                         ||
         (!d_desc_internal_se_takes(_e,
                                    _entry))                         ||
         (!d_desc_internal_obj_takes(_e,
                                     _entry)) )
    {
        return 0;
    }

    // a pronoun of the person, number and gender the slot wants only
    return ( (_category != D_DESC_CATEGORY_PRONOUN)  ||
             (_entry == NULL)                        ||
             (d_desc_features_agree(_w->session->language,
                                    _entry->features,
                                    _e->want)) );
}

/**
 * @brief Whether a slot takes a name no lexicon has, and a word was read as one
 *        (DS99 A).
 *
 * @param[in] _e     the slot's element.
 * @param[in] _term  the word's symbol.
 * @return 1 when both, else 0.
 */
static int
d_internal_desc_new_name(
    const struct dj_desc_elem* _e,
    const struct dj_desc_term* _term
)
{
    return ( (d_internal_desc_take_category_of(_e->take) ==
              D_DESC_CATEGORY_NAME)                &&
             ((_e->mode & D_DESC_MODE_NEW) != 0u)  &&
             ((_term->flags & D_DESC_TERM_FLAG_NEW) != 0u) ) ? 1 : 0;
}

/**
 * @brief The entry a slot's symbol is said by: for the clause's verb, the word
 *        its clause is tried with (DS195 A), else the first of its sense in
 *        the session's style (d_internal_desc_styled_word).
 *
 * @param[in,out] _w        the writer.
 * @param[in]     _term     the symbol.
 * @param[in]     _category the slot's category.
 * @param[out]    _lexicon  the lexicon the entry is in; unchanged with none.
 * @return the entry, or `NULL`.
 */
static const struct dj_desc_entry*
d_internal_desc_say_entry(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _term,
    unsigned                        _category,
    const struct dj_desc_lexicon**  _lexicon
)
{
    // the verb the clause is tried with
    if ( (_term == _w->verb.term) &&
         (_category == D_DESC_CATEGORY_VERB) )
    {
        *_lexicon = _w->verb.layer;

        return _w->verb.entry;
    }

    return d_internal_desc_styled_word(_w,
                                       d_desc_symbol_text(_w->session,
                                                          _term->symbol),
                                       _category,
                                       _lexicon);
}

/**
 * @brief A word slot's part: the entry the symbol names, in the form the slot
 *        asks for (d_internal_desc_word_form). A noun or verb no lexicon has
 *        is made by the language's rule, and a new name said as it is where the
 *        slot takes one; a word of a closed class must be in a lexicon
 *        (d_internal_desc_word_text).
 *
 * @note A silent slot is bound and agreed with, and not written. A .framed
 *       slot says a verb with frames only, as it reads one, a .takesobj slot
 *       and its like one with a frame that takes what they name, and the slot's
 *       other modes the words d_internal_desc_word_takes says. A pronoun is
 *       the word flagged familiar for its sense where the style addresses
 *       its hearer familiarly (DS123 B); an object pronoun, said, is marked
 *       apart, for no contraction to take it in (DS164 A).
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _x      the construction.
 * @param[in]     _e      the slot's element.
 * @param[in]     _term   the symbol.
 * @param[in]     _bound  each slot's part.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_say_word(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_elem*         _e,
    const struct dj_desc_term*         _term,
    const struct dj_desc_term* const*  _bound
)
{
    const unsigned                  category =
        d_internal_desc_take_category_of(_e->take);
    const struct dj_desc_lexicon*   lexicon = NULL;
    struct dj_desc_entry            made = { 0 };
    char                            text[256] = { 0 };

    // only a word of a category is said as one
    if ( (_term == NULL)                      ||
         (_term->kind != D_DESC_TERM_SYMBOL)  ||
         (category == 0u) )
    {
        return 0;
    }

    // a verb by its frames, as its slot reads one (desc_frames.c)
    if (!d_desc_internal_frames_mode(_w->session,
                                     _e->mode,
                                     d_desc_symbol_text(_w->session,
                                                        _term->symbol)))
    {
        return 0;
    }

    // a silent slot is bound, and agreed with, and not written
    if (_e->mode & D_DESC_MODE_SILENT)
    {
        return 1;
    }

    made.lemma    = d_desc_symbol_text(_w->session,
                                       _term->symbol);
    made.category = (uint16_t)category;

    const struct dj_desc_entry* entry = d_internal_desc_say_entry(_w,
                                                                  _term,
                                                                  category,
                                                                  &lexicon);

    // a word the slot's modes do not say
    if (!d_internal_desc_word_takes(_w,
                                    _e,
                                    category,
                                    entry))
    {
        return 0;
    }

    const unsigned form = d_internal_desc_word_form(
                              _w,
                              _x,
                              _e,
                              category,
                              (entry != NULL) ? entry : &made,
                              (entry != NULL),
                              _term->flags,
                              _bound);
    const size_t size = d_internal_desc_word_text(_w,
                                                  lexicon,
                                                  entry,
                                                  &made,
                                                  d_internal_desc_new_name(
                                                      _e,
                                                      _term),
                                                  form,
                                                  text,
                                                  sizeof(text));

    // no form, or one too long
    if ( (size == 0u) ||
         (size >= sizeof(text)) )
    {
        return 0;
    }

    const int said = d_internal_desc_put(_w,
                                         text,
                                         size,
                                         (category == D_DESC_CATEGORY_NAME)
                                             ? D_INTERNAL_DESC_SAY_NAME
                                             : D_INTERNAL_DESC_SAY_WORD,
                                         (entry != NULL) ? entry->flags : 0u);

    // an object pronoun, which no contraction takes in: "de le dépiler", not
    // "du dépiler" (DS164 A)
    if ( (said)                                 &&
         (category == D_DESC_CATEGORY_PRONOUN)  &&
         (D_DESC_IS(_w->session->language,
                    _e->want,
                    CASE,
                    ACC)) )
    {
        _w->said[_w->count - 1u].apart = 1u;
    }

    return said;
}

/**
 * @brief What a count takes of the noun it agrees with: its gender ("duae",
 *        "une") and the case its slot wants ("duos numeros", "unum numerum").
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _x      the construction.
 * @param[in]     _e      the count's element.
 * @param[in]     _bound  each slot's part.
 * @return those features; 0 when no noun agrees with it.
 */
static dj_desc_features
d_internal_desc_count_gender(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_elem*         _e,
    const struct dj_desc_term* const*  _bound
)
{
    const struct dj_desc_grammar*   g = &_w->session->grammar;

    // the construction's elements, for its counted noun
    for (size_t i = _x->lo; i < _x->hi; ++i)
    {
        if ( (g->elems[i].type == D_DESC_ELEM_SLOT)  &&
             (g->elems[i].take == D_DESC_TAKE_NOUN)  &&
             (g->elems[i].agree == (unsigned)_e->slot + 1u) )
        {
            return ( d_internal_desc_term_features(_w,
                                                   _bound[g->elems[i].slot]) &
                     D_DESC_DIM(_w->session->language,
                                GENDER) ) |
                   (g->elems[i].want &
                    D_DESC_DIM(_w->session->language,
                               CASE));
        }
    }

    return 0u;
}

/**
 * @brief A {=lemma} element: its word, in the form wanted; the lemma itself
 *        where no lexicon has it.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _x      the construction.
 * @param[in]     _e      the element.
 * @param[in]     _bound  each slot's part.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_say_lemma(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_elem*         _e,
    const struct dj_desc_term* const*  _bound
)
{
    const struct dj_desc_lexicon*   lexicon = NULL;
    char                            text[256] = { 0 };

    const char* lemma = d_desc_symbol_text(_w->session,
                                           _e->symbol);
    const struct dj_desc_entry* entry = d_desc_internal_find_word(_w->session,
                                                                  lemma,
                                                                  0u,
                                                                  &lexicon);

    // a lemma no lexicon has: its words as they are
    if (entry == NULL)
    {
        return d_internal_desc_put(_w,
                                   lemma,
                                   strlen(lemma),
                                   D_INTERNAL_DESC_SAY_WORD,
                                   0);
    }

    unsigned form = (_e->mode & D_DESC_MODE_BASE)
                        ? D_DESC_WORD_FORM_BASE
                        : d_desc_internal_form_choose(_w->session->language,
                                                      entry,
                                                      d_internal_desc_wanted(
                                                          _w,
                                                          _x,
                                                          _e,
                                                          entry->category,
                                                          _bound));
    const size_t size = d_internal_desc_spelled_form(_w,
                                                     lexicon,
                                                     entry,
                                                     form,
                                                     text,
                                                     sizeof(text));

    // no form, or one too long
    if ( (size == 0u) ||
         (size >= sizeof(text)) )
    {
        return 0;
    }

    return d_internal_desc_put(_w,
                               text,
                               size,
                               D_INTERNAL_DESC_SAY_WORD,
                               entry->flags);
}

/**
 * @brief Whether a number slot is a count: a noun of its construction agrees
 *        with it ("{number} {noun@1}": three numbers), or a lemma does
 *        ("{number} {=time@1}": three times, DS118 A).
 *
 * @param[in,out] _w  the writer.
 * @param[in]     _x  the construction.
 * @param[in]     _e  the number slot's element.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_counts(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_elem*         _e
)
{
    const struct dj_desc_grammar*   g = &_w->session->grammar;

    // the construction's elements, for a counted noun, or a lemma that
    // agrees with it ("{number} {=time@1}": three times, DS118 A)
    for (size_t i = _x->lo; i < _x->hi; ++i)
    {
        if ( ( ( (g->elems[i].type == D_DESC_ELEM_SLOT) &&
                 (g->elems[i].take == D_DESC_TAKE_NOUN) ) ||
               (g->elems[i].type == D_DESC_ELEM_LEMMA) ) &&
             (g->elems[i].agree == (unsigned)_e->slot + 1u) )
        {
            return 1;
        }
    }

    return 0;
}

// D_INTERNAL_DESC_SUM_END, _ITEM, _LEFT
//   constants: sums (desc_calc.h): where a part stands in what holds it.

// D_INTERNAL_DESC_SUM_END
//   constant: nothing of the sum after it.
#define D_INTERNAL_DESC_SUM_END    0u

// D_INTERNAL_DESC_SUM_ITEM
//   constant: "and" or a comma after it.
#define D_INTERNAL_DESC_SUM_ITEM   1u

// D_INTERNAL_DESC_SUM_LEFT
//   constant: an operator after it, which an explicit form's last operand
// would read on into.
#define D_INTERNAL_DESC_SUM_LEFT   2u

/**
 * @brief A sum's tree, said (desc_calc.h): a number as a value is; a sign's
 *        part "the negative of X", or "negative" and a group before an
 *        operator, a number made negative; an operation between its operands
 *        where its left one stands as it is, else in its explicit form where
 *        nothing follows that would read on into it, else between its operands
 *        with the left grouped; and anything else in a group. What it says
 *        reads back as the same tree.
 *
 * @param[in,out] _w   the writer; what a way that failed said is taken back.
 * @param[in]     _t   the tree, or a part of it.
 * @param[in]     _at  where it stands, D_INTERNAL_DESC_SUM_*.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_say_sum(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _t,
    unsigned                        _at
);

/**
 * @brief A part's operator.
 *
 * @param[in] _w  the writer.
 * @param[in] _t  the part.
 * @return its row, or `NULL` for a number (or a head no sum has).
 */
static const struct dj_desc_calc_op*
d_internal_desc_sum_op(
    const struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*            _t
)
{
    // only a list is an operation
    if (_t->kind != D_DESC_TERM_LIST)
    {
        return NULL;
    }

    return d_desc_internal_calc_head(d_desc_symbol_text(_w->session,
                                                        d_desc_term_head(_t)));
}

/**
 * @brief How tightly a part binds: a number most, an operator by its
 *        precedence.
 *
 * @param[in] _w  the writer.
 * @param[in] _t  the part.
 * @return its precedence; 1000 for a number.
 */
static int32_t
d_internal_desc_sum_binds(
    const struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*            _t
)
{
    const struct dj_desc_calc_op* op = d_internal_desc_sum_op(_w,
                                                              _t);

    return (op != NULL) ? op->precedence : 1000;
}

/**
 * @brief Whether a part is a power of two numbers, which a plain sum lets stand
 *        where a number does: "2 times 3 to the power of 2".
 *
 * @param[in] _w  the writer.
 * @param[in] _t  the part.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_sum_power(
    const struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*            _t
)
{
    const struct dj_desc_calc_op* op = d_internal_desc_sum_op(_w,
                                                              _t);

    return ( (op != NULL)                                &&
             (op->head[0] == '^')                        &&
             (_t->count == 3u)                           &&
             (_t->items[1]->kind == D_DESC_TERM_NUMBER)  &&
             (_t->items[2]->kind == D_DESC_TERM_NUMBER) ) ? 1 : 0;
}

/**
 * @brief The words a session says a sense with, as one word.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _sense  the sense.
 * @return 1 when said, 0 when the session has no words for it or they do not
 *         fit.
 */
static int
d_internal_desc_sum_words(
    struct dj_internal_desc_writer* _w,
    const char*                     _sense
)
{
    const char* words = d_desc_internal_calc_words(_w->session,
                                                   _sense);

    return ( (words != NULL) &&
             (d_internal_desc_put(_w,
                                  words,
                                  strlen(words),
                                  D_INTERNAL_DESC_SAY_WORD,
                                  0)) );
}

/**
 * @brief A part in a group, which a comma closes: "the quantity 2 plus 3,".
 *
 * @param[in,out] _w  the writer.
 * @param[in]     _t  the part.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_sum_group(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _t
)
{
    return ( (d_internal_desc_sum_words(_w,
                                        "quantity"))              &&
             (d_internal_desc_say_sum(_w,
                                      _t,
                                      D_INTERNAL_DESC_SUM_ITEM))  &&
             (d_internal_desc_put(_w,
                                  ",",
                                  1u,
                                  D_INTERNAL_DESC_SAY_MARK,
                                  0)) );
}

/**
 * @brief A part that stands after an operator binding at _floor, or last in an
 *        explicit form, said where it stands: as it is where a reader reading
 *        on would group it so - a number, a sign's part, a power of two
 *        numbers, or, where the style leans on which operator binds first, one
 *        that binds tighter (or as tight, from the right); else in its explicit
 *        form, where nothing follows that its last operand would read on into;
 *        else in a group.
 *
 * @param[in,out] _w           the writer.
 * @param[in]     _t           the part.
 * @param[in]     _at          where the whole stands.
 * @param[in]     _floor       the precedence it stands after.
 * @param[in]     _from_right  1 when what it stands after groups from the
 *                             right, else 0.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_sum_right(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _t,
    unsigned                        _at,
    int32_t                         _floor,
    int                             _from_right
);

/**
 * @brief A part in its explicit form: "the sum of 3, 4 and 5", "the difference
 *        between 5 and 3", "the negative of the sum of 2 and 3". Its operands
 *        but the last stand before a comma or "and", a list's last "and" after
 *        a comma where the style's lists have one; the last, which the form
 *        reads on into, stands where the whole does, said as the right operand
 *        of something binding at the form's floor. Never where an operator
 *        follows.
 *
 * @param[in,out] _w   the writer.
 * @param[in]     _t   the part.
 * @param[in]     _at  where it stands.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_sum_open(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _t,
    unsigned                        _at
)
{
    const struct dj_desc_calc_op* op = d_internal_desc_sum_op(_w,
                                                              _t);

    const struct dj_desc_calc_op* form = (op != NULL) ? d_desc_internal_calc_op(
                                                            op->open) : NULL;

    // no explicit form, a left operand, or one of another arity
    if ( (form == NULL)                       ||
         (_at == D_INTERNAL_DESC_SUM_LEFT)    ||
         ( (form->arity != 0u) &&
           (_t->count != form->arity + 1u) )  ||
         (!d_internal_desc_sum_words(_w,
                                     op->open)) )
    {
        return 0;
    }

    const int serial =
        ( (_t->count > 3u) &&
          ( (_w->style->serial == D_DESC_SERIAL_ON) ||
            ( (_w->style->serial == D_DESC_SERIAL_PACK) &&
              (_w->session->language->profile.serial_comma) ) ) );

    // each operand but the last, a comma or "and" after
    for (size_t i = 1; i + 1u < _t->count; ++i)
    {
        if ( (!d_internal_desc_say_sum(_w,
                                       _t->items[i],
                                       D_INTERNAL_DESC_SUM_ITEM))  ||
             ( ( (i + 2u < _t->count) ||
                 (serial) ) &&
               (!d_internal_desc_put(_w,
                                     ",",
                                     1u,
                                     D_INTERNAL_DESC_SAY_MARK,
                                     0)) )                         ||
             ( (i + 2u == _t->count) &&
               (!d_internal_desc_sum_words(_w,
                                           "and")) ) )
        {
            return 0;
        }
    }

    return d_internal_desc_sum_right(_w,
                                     _t->items[_t->count - 1u],
                                     _at,
                                     form->precedence,
                                     1);
}

/*
d_internal_desc_sum_right
  Each way is tried in turn, and what one that fails said is taken back.
*/
static int
d_internal_desc_sum_right(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _t,
    unsigned                        _at,
    int32_t                         _floor,
    int                             _from_right
)
{
    const struct dj_desc_calc_op*   op    = d_internal_desc_sum_op(_w,
                                                                   _t);
    int32_t                         binds = d_internal_desc_sum_binds(_w,
                                                                      _t);
    size_t                          mark  = _w->count;

    // as it is, where the reader groups it so
    if ( (op == NULL)                      ||
         (op->form == D_DESC_CALC_PREFIX)  ||
         (d_internal_desc_sum_power(_w,
                                    _t))   ||
         ( (_w->style->sums == D_DESC_SUMS_WRITTEN) &&
           ( (binds > _floor) ||
             ( (binds == _floor) &&
               (_from_right) ) ) ) )
    {
        if (d_internal_desc_say_sum(_w,
                                    _t,
                                    _at))
        {
            return 1;
        }

        _w->count = mark;
    }

    // else in its explicit form
    if (d_internal_desc_sum_open(_w,
                                 _t,
                                 _at))
    {
        return 1;
    }

    _w->count = mark;

    return d_internal_desc_sum_group(_w,
                                     _t);
}

/**
 * @brief An operation of two between its operands: "2 plus 3". The left one as
 *        it is where the reader groups it so - binding tighter, or as tight
 *        from the left - else in a group, which only _group allows; the right
 *        one as d_internal_desc_sum_right says.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _t      the operation.
 * @param[in]     _at     where it stands.
 * @param[in]     _group  1 when the left operand may stand in a group, else 0.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_sum_infix(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _t,
    unsigned                        _at,
    int                             _group
)
{
    const struct dj_desc_calc_op*   op = d_internal_desc_sum_op(_w,
                                                                _t);

    // no operation of two between its operands
    if ( (op == NULL)                     ||
         (op->form != D_DESC_CALC_INFIX)  ||
         (_t->count != 3u) )
    {
        return 0;
    }

    const int32_t binds = d_internal_desc_sum_binds(_w,
                                                    _t->items[1]);
    const int as_is = ( (binds > op->precedence) ||
                        ( (binds == op->precedence)  &&
                          (!op->right)               &&
                          (_t->items[1]->count <= 3u) ) );

    // a left operand that needs a group, where none is allowed
    if ( (!as_is) &&
         (!_group) )
    {
        return 0;
    }

    return ( ( as_is ? d_internal_desc_say_sum(_w,
                                               _t->items[1],
                                               D_INTERNAL_DESC_SUM_LEFT)
                     : d_internal_desc_sum_group(_w,
                                                 _t->items[1]) )  &&
             (d_internal_desc_sum_words(_w,
                                        op->sense))               &&
             (d_internal_desc_sum_right(_w,
                                        _t->items[2],
                                        _at,
                                        op->precedence,
                                        op->right)) );
}

/*
d_internal_desc_say_sum
  A number is said as one; a sign's part, by its number or its explicit form or
"negative" and a group; an operation, between its operands, in its explicit
form, between them with its left grouped, or in a group, the first that can be.
*/
static int
d_internal_desc_say_sum(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _t,
    unsigned                        _at
)
{
    const struct dj_desc_calc_op*   op = d_internal_desc_sum_op(_w,
                                                                _t);
    struct dj_desc_term             negative = { 0 };
    size_t                          mark = _w->count;

    // a number
    if (_t->kind == D_DESC_TERM_NUMBER)
    {
        return d_internal_desc_say_number(_w,
                                          _t,
                                          0);
    }

    // no operation
    if (op == NULL)
    {
        return 0;
    }

    // a sign's part: by its number, its explicit form, or a group
    if ( (op->form == D_DESC_CALC_PREFIX) &&
         (_t->count == 2u) )
    {
        // a number: said negative
        if (_t->items[1]->kind == D_DESC_TERM_NUMBER)
        {
            negative               = *_t->items[1];
            negative.number.digits = -negative.number.digits;

            return d_internal_desc_say_number(_w,
                                              &negative,
                                              0);
        }

        if (d_internal_desc_sum_open(_w,
                                     _t,
                                     _at))
        {
            return 1;
        }

        _w->count = mark;

        return ( (d_internal_desc_sum_words(_w,
                                            op->sense)) &&
                 (d_internal_desc_sum_group(_w,
                                            _t->items[1])) );
    }

    // an operation: between its operands
    if (d_internal_desc_sum_infix(_w,
                                  _t,
                                  _at,
                                  0))
    {
        return 1;
    }

    _w->count = mark;

    // else in its explicit form
    if (d_internal_desc_sum_open(_w,
                                 _t,
                                 _at))
    {
        return 1;
    }

    _w->count = mark;

    // else between them, its left grouped
    if (d_internal_desc_sum_infix(_w,
                                  _t,
                                  _at,
                                  1))
    {
        return 1;
    }

    _w->count = mark;

    return d_internal_desc_sum_group(_w,
                                     _t);
}

/**
 * @brief A number where a construction takes one: a sum, said where it stands,
 *        nothing of it after; or a count, agreeing with its noun (duae, une,
 *        duos) after what its own slot wants ({number.acc}).
 *
 * @param[in,out] _w      the writer; its context is kept as it was.
 * @param[in]     _x      the construction.
 * @param[in]     _e      the number slot's element.
 * @param[in]     _term   the number or sum.
 * @param[in]     _bound  each slot's part.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_say_taken_number(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_elem*         _e,
    const struct dj_desc_term*         _term,
    const struct dj_desc_term* const*  _bound
)
{
    // a sum
    if (d_desc_calc_is(_w->session,
                       _term))
    {
        return d_internal_desc_say_sum(_w,
                                       _term->items[1],
                                       D_INTERNAL_DESC_SUM_END);
    }

    const dj_desc_features saved = _w->context;
    _w->context = d_desc_features_merge(
        _w->session->language,
        _e->want,
        d_desc_features_merge(_w->session->language,
                              d_internal_desc_count_gender(_w,
                                                           _x,
                                                           _e,
                                                           _bound),
                              saved));
    const int said = d_internal_desc_say_number(_w,
                                                _term,
                                                d_internal_desc_counts(_w,
                                                                       _x,
                                                                       _e));
    _w->context = saved;

    return said;
}

/**
 * @brief A category slot's part said by the category's constructions, its
 *        words agreeing with what its slot wants and agrees with, and with
 *        what the slot around it wanted, where it says nothing; a .to slot's
 *        by a line whose to= is the clause's verb's (DS196 A).
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _x      the construction.
 * @param[in]     _e      the slot's element.
 * @param[in]     _term   the part.
 * @param[in]     _bound  each slot's part.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_say_category(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_elem*         _e,
    const struct dj_desc_term*         _term,
    const struct dj_desc_term* const*  _bound
)
{
    const dj_desc_features   saved = _w->context;

    _w->context = _e->want;
    _w->led     = (uint8_t)((_e->mode & D_DESC_MODE_TO_OF) != 0u);

    // an agreeing word takes its slot's features
    if ( (_e->agree != 0u) &&
         (_w->led == 0u) )
    {
        _w->context = d_desc_features_merge(_w->session->language,
                                            _w->context,
                                            d_internal_desc_slot_features(
                                                _w,
                                                _x,
                                                _e->agree - 1u,
                                                _bound));
    }

    _w->context = d_desc_features_merge(_w->session->language,
                                        _w->context,
                                        saved);
    const int said = d_internal_desc_say(_w,
                                         _term,
                                         _e->take & 0xFFu);
    _w->context = saved;

    // the number the line that said a slot says, which what agrees with the
    // slot takes (DS167 A)
    if ( (said)                          &&
         (_e->type == D_DESC_ELEM_SLOT)  &&
         (_w->numbers != NULL)           &&
         (_e->slot < D_CFG_DESC_SLOTS) )
    {
        _w->numbers[_e->slot] = _w->made;
    }

    return said;
}

/**
 * @brief A quoted text said, in quotes.
 *
 * @param[in,out] _w     the writer: the scratch the quoted text is made in.
 * @param[in]     _term  the text.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_say_quoted(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _term
)
{
    // only text is quoted
    if (_term->kind != D_DESC_TERM_TEXT)
    {
        return 0;
    }

    const char* text = d_desc_symbol_text(_w->session,
                                          _term->symbol);
    const size_t size = strlen(text);
    char* quoted = (char*)d_desc_internal_arena_get(_w->session->scratch,
                                                    size + 3u);

    // no memory for it
    if (quoted == NULL)
    {
        return 0;
    }

    quoted[0] = '"';
    memcpy(quoted + 1,
           text,
           size);
    quoted[size + 1u] = '"';

    return d_internal_desc_put(_w,
                               quoted,
                               size + 2u,
                               D_INTERNAL_DESC_SAY_TEXT,
                               0);
}

/**
 * @brief A pronoun of features: the first, through the session's layers, of
 *        their person and number, in a form that says what the slot wants.
 *
 * @param[in,out] _w       the writer.
 * @param[in]     _e       the slot's element.
 * @param[in]     _wanted  the features.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_say_own(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_elem*      _e,
    dj_desc_features                _wanted
)
{
    const struct dj_desc_language*   language = _w->session->language;
    const struct dj_desc_entry*      entry    = NULL;
    char                             text[64] = { 0 };
    const dj_desc_features           person   = _wanted &
                                                (D_DESC_DIM(language,
                                                            PERSON) |
                                                 D_DESC_DIM(language,
                                                            NUMBER));

    // each layer's pronouns, for one of the person and number with the form
    for (size_t l = 0; l < _w->session->layer_count; ++l)
    {
        for (size_t i = 0;
             (entry = d_desc_lexicon_entry(_w->session->layers[l],
                                           i)) != NULL;
             ++i)
        {
            const unsigned         form = d_desc_internal_form_choose(
                                              language,
                                              entry,
                                              _wanted);
            const dj_desc_features have = d_desc_internal_form_features(
                                              language,
                                              entry,
                                              form);

            // a pronoun of the person and number, in a form saying what the
            // slot wants
            if ( (entry->category != D_DESC_CATEGORY_PRONOUN)  ||
                 (!d_internal_desc_word_takes(_w,
                                              _e,
                                              D_DESC_CATEGORY_PRONOUN,
                                              entry))          ||
                 (!d_desc_internal_features_say(language,
                                                have,
                                                person))       ||
                 (!d_desc_internal_features_say(language,
                                                have,
                                                _e->want))     ||
                 (!d_desc_features_agree(language,
                                         have,
                                         _wanted)) )
            {
                continue;
            }

            const size_t size = d_desc_lexicon_form(_w->session->layers[l],
                                                    entry,
                                                    form,
                                                    text,
                                                    sizeof(text));

            // a form to write
            if ( (size != 0u) &&
                 (size < sizeof(text)) )
            {
                return d_internal_desc_put(_w,
                                           text,
                                           size,
                                           D_INTERNAL_DESC_SAY_WORD,
                                           entry->flags);
            }
        }
    }

    return 0;
}

/**
 * @brief A pronoun no meaning holds, its subject's own (.self; DS170 A): the
 *        pronoun of the person and number of the slot it agrees with
 *        (d_internal_desc_say_own), in a form that says what the
 *        slot wants: French's "vous" of "vous vous rappelez", "te" of "tu te
 *        rappelles", "se" of "la pile se vide".
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _x      the construction.
 * @param[in]     _e      the slot's element.
 * @param[in]     _bound  each slot's part.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_say_self(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_elem*         _e,
    const struct dj_desc_term* const*  _bound
)
{
    // its case and shape are the slot's own, not those of a pronoun it agrees
    // with ("vous arrêtez-vous ?", DS189 A)
    const dj_desc_features marked = D_DESC_DIM(_w->session->language,
                                               CASE) |
                                    D_DESC_DIM(_w->session->language,
                                               SHAPE);

    return d_internal_desc_say_own(_w,
                                   _e,
                                   (_e->want & marked) |
                                       (d_internal_desc_wanted(
                                            _w,
                                            _x,
                                            _e,
                                            D_DESC_CATEGORY_PRONOUN,
                                            _bound) & ~marked));
}

/**
 * @brief What a clause to be asked inverted notes of an element just said
 *        (DS193 A): the words of the first, its subject, and the finite verb's,
 *        the first that agrees with it, or that wants a person where its
 *        subject is a word, "il y a".
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _x      the clause's construction.
 * @param[in]     _at     the element, among the grammar's.
 * @param[in]     _bound  each slot's part.
 * @param[in,out] _turn   what is noted.
 */
static void
d_internal_desc_turn_note(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    size_t                             _at,
    const struct dj_desc_term* const*  _bound,
    struct dj_internal_desc_turn*      _turn
)
{
    const struct dj_desc_language* language = _w->session->language;
    const struct dj_desc_elem*     e        = &_w->session->grammar.elems[_at];
    const dj_desc_features         never    =
        language->orthography.inversion->never;

    // its subject: a slot's part, or a word, one of the third person
    if (_at == _x->lo)
    {
        _turn->subject  = _w->count;
        _turn->slot     = (e->type == D_DESC_ELEM_SLOT)
                              ? (unsigned)e->slot + 1u : 0u;
        _turn->features = (_turn->slot != 0u)
                              ? d_internal_desc_slot_features(_w,
                                                              _x,
                                                              e->slot,
                                                              _bound)
                              : D_DESC_VAL(language,
                                           PERSON,
                                           THIRD) |
                                D_DESC_VAL(language,
                                           NUMBER,
                                           SG);

        return;
    }

    // said already, or no verb of the subject's
    if ( (_turn->finite != 0u)                 ||
         ((e->mode & D_DESC_MODE_SELF) != 0u)  ||
         ( (_turn->slot != 0u)
               ? ((unsigned)e->agree != _turn->slot)
               : ((e->want & D_DESC_DIM(language,
                                        PERSON)) == 0u) ) )
    {
        return;
    }

    _turn->finite = _w->count;
    _turn->never  = ( (never != 0u)                  &&
                      (e->take == D_DESC_TAKE_VERB)  &&
                      (d_desc_internal_features_say(
                           language,
                           d_internal_desc_wanted(_w,
                                                  _x,
                                                  e,
                                                  D_DESC_CATEGORY_VERB,
                                                  _bound),
                           never)) );

    return;
}

/**
 * @brief A verb's word as it is written before a pronoun put after it: "peux"
 *        before "je" is "puis" (dj_desc_inversion's turned; DS193 A).
 *
 * @param[in]     _w     the writer.
 * @param[in,out] _verb  the verb's word: the hyphen and the pronoun are after
 *                       it.
 */
static void
d_internal_desc_turned_word(
    const struct dj_internal_desc_writer* _w,
    struct dj_internal_desc_said*         _verb
)
{
    // each word written otherwise before a pronoun
    for (const char* const* turned =
             _w->session->language->orthography.inversion->turned;
         ( (turned != NULL) &&
           (turned[0] != NULL) );
         turned += 3)
    {
        if ( (strcmp(turned[1],
                     _verb[0].text) == 0) &&
             (strcmp(turned[2],
                     _verb[2].text) == 0) )
        {
            _verb->text = turned[0];
            _verb->size = (uint16_t)strlen(turned[0]);

            return;
        }
    }

    return;
}

/**
 * @brief A clause said after the mark that asks it inverted
 *        (D_INTERNAL_DESC_ASKED; DS193 A): the mark a hyphen after its finite
 *        verb, and its subject's pronoun after that, "vous n'êtes pas" as
 *        "n'êtes-vous pas"; a noun, or a word no hyphen joins, stays, and its
 *        own pronoun is said there, "la pile est vide" as "la pile est-elle
 *        vide". What is asked of it may stand between, "pourquoi" (DS222 A).
 *
 * @param[in,out] _w     the writer: the clause its last words.
 * @param[in]     _at    the clause's first word, the mark before it.
 * @param[in]     _turn  where its subject and its finite verb end.
 * @return 1 when it is asked so, 0 for one that is not: no finite verb of its
 *         subject's, or one no pronoun is put after.
 */
static int
d_internal_desc_turned(
    struct dj_internal_desc_writer*     _w,
    size_t                              _at,
    const struct dj_internal_desc_turn* _turn
)
{
    const struct dj_desc_language* language = _w->session->language;
    struct dj_internal_desc_said* const said    = _w->said;
    struct dj_internal_desc_said        hyphen  = { 0 };
    struct dj_internal_desc_said        pronoun = { 0 };
    struct dj_desc_elem                 own     = { 0 };
    const size_t                        finite  = _turn->finite;
    size_t                              mark    = _at;

    // back to the mark, before what is asked of the clause: "pourquoi"
    while ( (mark > 0u) &&
            (strcmp(said[mark - 1u].text,
                    D_INTERNAL_DESC_ASKED) != 0) )
    {
        --mark;
    }

    // no mark before it, no finite verb, or one asked another way
    if ( (mark == 0u)    ||
         (finite == 0u)  ||
         (_turn->never) )
    {
        return 0;
    }

    // what is between them, where the mark was
    memmove(&said[mark - 1u],
            &said[mark],
            (_at - mark) * sizeof(said[0]));

    hyphen.text = "-";
    hyphen.size = 1u;
    hyphen.kind = (uint16_t)D_INTERNAL_DESC_SAY_JOIN;

    // a pronoun a hyphen joins: the hyphen and it, after the verb
    if ( (_turn->subject == _at + 1u) &&
         (d_desc_internal_clitic(_w->session,
                                 said[_at].text,
                                 said[_at].size,
                                 1) != 0u) )
    {
        pronoun = said[_at];
        memmove(&said[_at - 1u],
                &said[_at + 1u],
                (finite - _at - 1u) * sizeof(said[0]));
        said[finite - 2u] = hyphen;
        said[finite - 1u] = pronoun;
        d_internal_desc_turned_word(_w,
                                    &said[finite - 3u]);

        return 1;
    }

    // else a noun's own, said last, then put after the hyphen
    own.type = D_DESC_ELEM_SLOT;
    own.take = D_DESC_TAKE_PRONOUN;
    own.mode = D_DESC_MODE_SELF | D_DESC_MODE_CLITIC;
    own.want = D_DESC_VAL(language,
                          CASE,
                          NOM);

    if (!d_internal_desc_say_own(_w,
                                 &own,
                                 own.want |
                                     (_turn->features &
                                      (D_DESC_DIM(language,
                                                  PERSON) |
                                       D_DESC_DIM(language,
                                                  NUMBER) |
                                       D_DESC_DIM(language,
                                                  GENDER)))))
    {
        return 0;
    }

    pronoun = said[_w->count - 1u];
    memmove(&said[_at - 1u],
            &said[_at],
            (finite - _at) * sizeof(said[0]));
    memmove(&said[finite + 1u],
            &said[finite],
            (_w->count - 1u - finite) * sizeof(said[0]));
    said[finite - 1u] = hyphen;
    said[finite]      = pronoun;

    return 1;
}

/**
 * @brief A category's part said to be asked inverted (.inverted; DS193 A): as
 *        d_internal_desc_say_category says it, then turned
 *        (d_internal_desc_turned).
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _x      the construction.
 * @param[in]     _e      the slot's element.
 * @param[in]     _term   the part.
 * @param[in]     _bound  each slot's part.
 * @return 1 when said so, else 0.
 */
static int
d_internal_desc_say_inverted(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_elem*         _e,
    const struct dj_desc_term*         _term,
    const struct dj_desc_term* const*  _bound
)
{
    struct dj_internal_desc_turn turn = { 0 };
    const size_t                 at   = _w->count;
    int                          said = 0;

    // a language with no inversion
    if (_w->session->language->orthography.inversion == NULL)
    {
        return 0;
    }

    _w->turn = &turn;
    said     = d_internal_desc_say_category(_w,
                                            _x,
                                            _e,
                                            _term,
                                            _bound);
    _w->turn = NULL;

    return ( (said) &&
             (d_internal_desc_turned(_w,
                                     at,
                                     &turn)) );
}

/**
 * @brief Whether a category's slot says a part, by its number, person and
 *        gender: one said .sg or .pl a part of that number only (DS123 B: "la
 *        pile est-elle", "les nombres sont-ils"), one said .3 a part of that
 *        person only (DS189 A: "le programme empile-t-il", and I not so), one
 *        said .f a part of that gender only ("aucune des piles", DS222 A); a
 *        clause, said in the slot's, of any.
 *
 * @param[in,out] _w     the writer.
 * @param[in]     _e     the slot's element.
 * @param[in]     _term  the part.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_category_takes(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_elem*      _e,
    const struct dj_desc_term*      _term
)
{
    const dj_desc_features person = D_DESC_DIM(_w->session->language,
                                               PERSON);
    const dj_desc_features gender = D_DESC_DIM(_w->session->language,
                                               GENDER);
    dj_desc_features       have   = 0u;

    // a clause has no number of its own: its verb takes the slot's (DS222 A)
    if (d_desc_term_is(_w->session,
                       _term,
                       "clause"))
    {
        return 1;
    }

    // another number than the one it says
    if ( ( (_e->mode & D_DESC_MODE_SINGULAR) &&
           (d_desc_internal_plural(_w->session,
                                   _term) == 1u) ) ||
         ( (_e->mode & D_DESC_MODE_PLURAL) &&
           (d_desc_internal_plural(_w->session,
                                   _term) == 0u) ) )
    {
        return 0;
    }

    // it says no person and no gender
    if ((_e->want & (person | gender)) == 0u)
    {
        return 1;
    }

    have = d_internal_desc_term_features(_w,
                                         _term);

    // each the slot's, where both say one
    return ( ( ((_e->want & person) == 0u)  ||
               ((have & person) == 0u)      ||
               ((have & person) == (_e->want & person)) ) &&
             ( ((_e->want & gender) == 0u)  ||
               ((have & gender) == 0u)      ||
               ((have & gender) == (_e->want & gender)) ) );
}

/**
 * @brief A slot's part said, as its take asks: a category's by its
 *        constructions (d_internal_desc_say_category), where it takes one of
 *        its number and person (d_internal_desc_category_takes); a number; a
 *        quoted text
 *        (d_internal_desc_say_quoted); any word as it is; a name's word; a
 *        word slot's word.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _x      the construction.
 * @param[in]     _e      the slot's element.
 * @param[in]     _term   the part.
 * @param[in]     _bound  each slot's part.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_say_item(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_elem*         _e,
    const struct dj_desc_term*         _term,
    const struct dj_desc_term* const*  _bound
)
{
    const char* text = NULL;

    // a pronoun no meaning holds, its subject's own (DS170 A)
    if (_e->mode & D_DESC_MODE_SELF)
    {
        return d_internal_desc_say_self(_w,
                                        _x,
                                        _e,
                                        _bound);
    }

    // no term: nothing said
    if (_term == NULL)
    {
        return 0;
    }

    // a category: a construction of it, for a part of the number and the
    // person it says
    if (_e->take & D_DESC_TAKE_CATEGORY)
    {
        return ( (d_internal_desc_category_takes(_w,
                                                 _e,
                                                 _term)) &&
                 ( ((_e->mode & D_DESC_MODE_INVERTED) != 0u)
                       ? d_internal_desc_say_inverted(_w,
                                                      _x,
                                                      _e,
                                                      _term,
                                                      _bound)
                       : d_internal_desc_say_category(_w,
                                                      _x,
                                                      _e,
                                                      _term,
                                                      _bound) ) );
    }

    // else by what the slot takes
    switch (_e->take)
    {
        case D_DESC_TAKE_NUMBER:
            return d_internal_desc_say_taken_number(_w,
                                                    _x,
                                                    _e,
                                                    _term,
                                                    _bound);

        case D_DESC_TAKE_TEXT:
            return d_internal_desc_say_quoted(_w,
                                              _term);

        case D_DESC_TAKE_WORD:
            // a word must be a symbol
            if (_term->kind != D_DESC_TERM_SYMBOL)
            {
                return 0;
            }

            text = d_desc_symbol_text(_w->session,
                                      _term->symbol);

            return d_internal_desc_put(_w,
                                       text,
                                       strlen(text),
                                       D_INTERNAL_DESC_SAY_WORD,
                                       0);

        case D_DESC_TAKE_NAME:
            // a name must be a list of two or more
            if ( (_term->kind != D_DESC_TERM_LIST) ||
                 (_term->count < 2u) )
            {
                return 0;
            }

            return d_internal_desc_say_word(_w,
                                            _x,
                                            _e,
                                            _term->items[1],
                                            _bound);

        default:
            return d_internal_desc_say_word(_w,
                                            _x,
                                            _e,
                                            _term,
                                            _bound);
    }
}

/**
 * @brief A list slot's items, each said, its separator between them and its
 *        conjunction before the last; a serial comma before the conjunction
 *        where the style asks, or where it follows the language and the
 *        language has one. A join's separator stands between every two.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _x      the construction.
 * @param[in]     _e      the list's element.
 * @param[in]     _term   the list; two items at least, or one for list1.
 * @param[in]     _bound  each slot's part.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_say_list(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_elem*         _e,
    const struct dj_desc_term*         _term,
    const struct dj_desc_term* const*  _bound
)
{
    int    join = (_e->symbol == _e->separator);

    // no list, or too few items
    if ( (_term == NULL)                    ||
         (_term->kind != D_DESC_TERM_LIST)  ||
         (_term->count < ((_e->mode & D_DESC_MODE_ONE) ? 1u : 2u)) )
    {
        return 0;
    }

    // each item, its separator or conjunction before
    for (size_t i = 0; i < _term->count; ++i)
    {
        if (i != 0u)
        {
            if ((join) ||
                (i + 1u < _term->count))
            {
                if (!d_internal_desc_put_literal(_w,
                                                 _e->separator))
                {
                    return 0;
                }
            }
            else
            {
                // a serial comma, where the style has one
                if ( (_term->count > 2u)                                    &&
                     ( (_w->style->serial == D_DESC_SERIAL_ON) ||
                       ( (_w->style->serial == D_DESC_SERIAL_PACK) &&
                         (_w->session->language->profile.serial_comma) ) )  &&
                     (!d_internal_desc_put_literal(_w,
                                                   _e->separator)) )
                {
                    return 0;
                }

                if (!d_internal_desc_put_literal(_w,
                                                 _e->symbol))
                {
                    return 0;
                }
            }
        }

        // an item that cannot be said
        if (!d_internal_desc_say_item(_w,
                                      _x,
                                      _e,
                                      _term->items[i],
                                      _bound))
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief The options a reading used a construction with, as echo saw them.
 *
 * @param[in]  _style  the style: what it has seen.
 * @param[in]  _name   the construction's name.
 * @param[out] _found  1 when echo saw it used, else 0.
 * @return its options' bits; 0 for none.
 */
static uint32_t
d_internal_desc_echoed(
    const struct dj_desc_style* _style,
    uint32_t                    _name,
    int*                        _found
)
{
    *_found = 0;

    // nothing seen
    if (_style->seen == NULL)
    {
        return 0;
    }

    // each construction seen, for this one
    for (size_t i = 0; i < _style->seen->used; ++i)
    {
        if (_style->seen->names[i] == _name)
        {
            *_found = 1;

            return _style->seen->choices[i];
        }
    }

    return 0;
}

/**
 * @brief One element of a pattern said with the slots bound, but an option
 *        or a choice: a literal, the article, an agreement's form, a slot, a
 *        lemma, a list, or a run's items.
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _x      the construction.
 * @param[in]     _e      the element.
 * @param[in]     _bound  each slot's part.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_say_elem(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_elem*         _e,
    const struct dj_desc_term* const*  _bound
)
{
    // a word, a mark, the article, a slot, a lemma, or a piece
    switch (_e->type)
    {
        case D_DESC_ELEM_LIT:
            return d_internal_desc_put_literal(_w,
                                               _e->symbol);

        case D_DESC_ELEM_ART:
            return d_internal_desc_put(_w,
                                       "a",
                                       1,
                                       D_INTERNAL_DESC_SAY_ART,
                                       0);

        case D_DESC_ELEM_AGREE:
            return d_internal_desc_put_literal(
                _w,
                (d_internal_desc_slot_plural(_w,
                                             _x,
                                             _e->agree - 1u,
                                             _bound) == 1u)
                    ? _e->separator : _e->symbol);

        case D_DESC_ELEM_SLOT:
            return d_internal_desc_say_item(_w,
                                            _x,
                                            _e,
                                            _bound[_e->slot],
                                            _bound);

        case D_DESC_ELEM_LEMMA:
            return d_internal_desc_say_lemma(_w,
                                             _x,
                                             _e,
                                             _bound);

        case D_DESC_ELEM_LIST:
            return d_internal_desc_say_list(_w,
                                            _x,
                                            _e,
                                            _bound[_e->slot],
                                            _bound);

        case D_DESC_ELEM_MANY:
            // each item bound to the slot
            for (size_t k = 0;
                 ( (_bound[_e->slot] != NULL) &&
                   (k < _bound[_e->slot]->count) );
                 ++k)
            {
                if (!d_internal_desc_say_item(_w,
                                              _x,
                                              _e,
                                              _bound[_e->slot]->items[k],
                                              _bound))
                {
                    return 0;
                }
            }

            return 1;

        default:
            return 1;
    }
}

/**
 * @brief The elements of a choice's alternative: those between the markers
 *        before and after it.
 *
 * @param[in]  _g     the grammar.
 * @param[in]  _e     the choice.
 * @param[in]  _want  the alternative.
 * @param[out] _lo    its first element.
 * @param[out] _hi    the element past its last; both the choice's end for an
 *                    alternative it has not.
 */
static void
d_internal_desc_say_alternative(
    const struct dj_desc_grammar* _g,
    const struct dj_desc_elem*    _e,
    unsigned                      _want,
    size_t*                       _lo,
    size_t*                       _hi
)
{
    unsigned   alternative = 0;
    size_t     lo          = _e->lo;

    // each word of the choice; an empty one ends an alternative
    for (size_t k = _e->lo; k <= _e->hi; ++k)
    {
        if ( (k < _e->hi) &&
             (!( (_g->elems[k].type == D_DESC_ELEM_LIT) &&
                 (_g->elems[k].symbol == 0u) )) )
        {
            continue;
        }

        // the alternative wanted
        if (alternative == _want)
        {
            *_lo = lo;
            *_hi = k;

            return;
        }

        lo = k + 1u;
        ++alternative;
    }

    *_lo = _e->hi;
    *_hi = _e->hi;

    return;
}

/**
 * @brief Whether an alternative is the elided form of a choice's first,
 *        French's "n'" of {ne|n'}: the first is said for it, which the orthography
 *        elides where the word after it begins so ("n'est", "ne sont").
 *
 * @param[in] _w   the writer.
 * @param[in] _e   the choice.
 * @param[in] _lo  the alternative's first element.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_say_elided(
    const struct dj_internal_desc_writer* _w,
    const struct dj_desc_elem*            _e,
    size_t                                _lo
)
{
    const struct dj_desc_grammar* const g     = &_w->session->grammar;
    const struct dj_desc_elem* const    first = &g->elems[_e->lo];
    const struct dj_desc_elem* const    said  = &g->elems[_lo];
    const char* const*                  pair  =
        _w->session->language->orthography.elisions;

    // the first itself, or either no word
    if ( (_lo == _e->lo)                   ||
         (_lo >= _e->hi)                   ||
         (first->type != D_DESC_ELEM_LIT)  ||
         (said->type != D_DESC_ELEM_LIT)   ||
         (pair == NULL) )
    {
        return 0;
    }

    // the language's elisions, each an elided form and its word
    for (; *pair != NULL; pair += 2)
    {
        if ( (strcmp(pair[0],
                     d_desc_symbol_text(_w->session,
                                        said->symbol)) == 0) &&
             (strcmp(pair[1],
                     d_desc_symbol_text(_w->session,
                                        first->symbol)) == 0) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief A pattern's elements _lo to _hi said with the slots bound
 *        (d_internal_desc_say_elem); an option only when the reader saw it
 *        said, and of choices the one it saw
 *        (d_internal_desc_say_alternative).
 *
 * @param[in,out] _w        the writer.
 * @param[in]     _x        the construction.
 * @param[in]     _lo       the first element.
 * @param[in]     _hi       one past the last.
 * @param[in]     _bound    each slot's part.
 * @param[in]     _choices  the options' bits echo saw: an option's bit, a
 *                          choice's two.
 * @param[in,out] _turn     what a clause to be asked inverted notes of its
 *                          words (d_internal_desc_turn_note), or NULL.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_say_pattern(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    size_t                             _lo,
    size_t                             _hi,
    const struct dj_desc_term* const*  _bound,
    uint32_t                           _choices,
    struct dj_internal_desc_turn*      _turn
)
{
    const struct dj_desc_grammar*   g = &_w->session->grammar;
    size_t                          lo = 0u;
    size_t                          hi = 0u;

    // each element of the pattern
    for (size_t i = _lo; i < _hi; ++i)
    {
        const struct dj_desc_elem* e = &g->elems[i];

        // a word, a mark or a slot, said
        if ( (e->type != D_DESC_ELEM_OPT) &&
             (e->type != D_DESC_ELEM_ALT) )
        {
            if (!d_internal_desc_say_elem(_w,
                                          _x,
                                          e,
                                          _bound))
            {
                return 0;
            }

            if (_turn != NULL)
            {
                d_internal_desc_turn_note(_w,
                                          _x,
                                          i,
                                          _bound,
                                          _turn);
            }

            continue;
        }

        // an option said only when the reader saw it said
        lo = e->lo;
        hi = ( (_choices & ((uint32_t)1u << e->bit)) != 0u ) ? e->hi : e->lo;

        // a choice: the alternative chosen
        if (e->type == D_DESC_ELEM_ALT)
        {
            d_internal_desc_say_alternative(g,
                                            e,
                                            (unsigned)((_choices >> e->bit) &
                                                       3u),
                                            &lo,
                                            &hi);

            // an elided form, by the word it elides
            if (d_internal_desc_say_elided(_w,
                                           e,
                                           lo))
            {
                d_internal_desc_say_alternative(g,
                                                e,
                                                0u,
                                                &lo,
                                                &hi);
            }
        }

        // a [ ] said, or a choice's alternative
        if (!d_internal_desc_say_pattern(_w,
                                         _x,
                                         lo,
                                         hi,
                                         _bound,
                                         _choices,
                                         NULL))
        {
            return 0;
        }

        i = (size_t)e->hi - 1u;
    }

    return 1;
}

/**
 * @brief Whether a line is a way of saying the style does not ask for: its
 *        address= or asking= another than the style's (DS123 B), or unbound
 *        where a noun was written before it in the sentence (DS128 A).
 *
 * @param[in] _w  the writer: its style and antecedent.
 * @param[in] _x  the construction.
 * @return 1 when it is not to be written, else 0.
 */
static int
d_internal_desc_say_not_asked(
    const struct dj_internal_desc_writer* _w,
    const struct dj_desc_construction*    _x
)
{
    return ( ( (_x->address != 0u) &&
               (_x->address != (unsigned)_w->style->address + 1u) )  ||
             ( (_x->asking != 0u) &&
               (_x->asking != (unsigned)_w->style->asking + 1u) )    ||
             ( (_x->unbound != 0u) &&
               (_w->antecedent != 0u) ) );
}

/**
 * @brief Lower is tried first: preferred by the style; then, the more of its
 *        meaning fixed the sooner, a way of saying the style asks for
 *        (address= or asking=, DS123 B), echoed, then of the style's tone,
 *        then of no tone, then of another. Echo chooses between ways of
 *        saying the same thing; that the reader used "sur {COORD}" for "sur
 *        la pile" says nothing against "au sommet".
 *
 * @param[in,out] _w  the writer.
 * @param[in]     _x  the construction.
 * @return its tier: 0 for one preferred.
 */
static int
d_internal_desc_rank(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x
)
{
    const char* name = d_desc_symbol_text(_w->session,
                                          _x->name);
    int         found = 0;

    int         unfixed = (255 - (int)_x->fixed) * 8;

    // a construction the style prefers first
    if (_w->style->prefer != NULL)
    {
        for (size_t i = 0; _w->style->prefer[i] != NULL; ++i)
        {
            if (strcmp(_w->style->prefer[i],
                       name) == 0)
            {
                return 0;
            }
        }
    }

    // then a way of saying the style asks for
    if ( (_x->address != 0u) ||
         (_x->asking != 0u) )
    {
        return unfixed;
    }

    (void)d_internal_desc_echoed(_w->style,
                                 _x->name,
                                 &found);

    // then one seen in the conversation
    if (found)
    {
        return unfixed + 1;
    }

    // then one of the style's tone
    if (_x->tone == _w->style->tone)
    {
        return unfixed + 2;
    }

    return unfixed + ((_x->tone == 0u) ? 3 : 4);
}

/**
 * @brief The constructions of a category that write, and whose head is the
 *        term's or none, in the order to try them: by d_internal_desc_rank's
 *        tier, then by rank, then as the grammar has them. The index has them
 *        nearly so, what the style asks for and the conversation left out, so
 *        an insertion sort moves few.
 *
 * @param[in]  _w         the writer.
 * @param[in]  _category  the category.
 * @param[in]  _head      the term's head.
 * @param[out] _order     the constructions' indexes, D_INTERNAL_DESC_ORDERED
 *                        of them at most.
 * @return how many there are.
 */
static size_t
d_internal_desc_say_order(
    struct dj_internal_desc_writer* _w,
    unsigned                        _category,
    uint32_t                        _head,
    uint16_t*                       _order
)
{
    const struct dj_desc_grammar*        g = &_w->session->grammar;
    const struct dj_desc_construction*   x = NULL;
    // filled before it is read, for each part a sentence has: not zeroed
    int32_t                              ranks[D_INTERNAL_DESC_ORDERED];
    size_t                               count = 0;

    // each construction of the category that writes, of this head or none
    for (uint32_t i = g->line_first[_category];
         ( (i < g->line_first[_category + 1u]) &&
           (count < D_INTERNAL_DESC_ORDERED) );
         ++i)
    {
        x = &g->constructions[g->lines[i]];

        // another head's, or a way of saying the style does not ask for
        if ( ( (x->head != 0u) &&
               (x->head != _head) ) ||
             (d_internal_desc_say_not_asked(_w,
                                            x)) )
        {
            continue;
        }

        _order[count] = g->lines[i];
        // spaced so that any rank fits between two tiers
        ranks[count] = (int32_t)d_internal_desc_rank(_w,
                                                     x) * 65536 +
                       (int32_t)x->rank;

        // moved back past those that rank after it
        for (size_t k = count;
             ( (k > 0u) &&
               ( (ranks[k - 1u] > ranks[k]) ||
                 ( (ranks[k - 1u] == ranks[k]) &&
                   (_order[k - 1u] > _order[k]) ) ) );
             --k)
        {
            const uint16_t t    = _order[k];
            const int32_t  swap = ranks[k];

            _order[k]      = _order[k - 1u];
            _order[k - 1u] = t;
            ranks[k]       = ranks[k - 1u];
            ranks[k - 1u]  = swap;
        }

        ++count;
    }

    return count;
}

/**
 * @brief Whether a line says before its infinitive the word the clause's verb
 *        is written with says, or says no to= (DS196 A).
 *
 * @param[in] _w  the writer: that verb's word.
 * @param[in] _x  the construction.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_led_so(
    const struct dj_internal_desc_writer* _w,
    const struct dj_desc_construction*    _x
)
{
    const char* const to = (_w->verb.entry != NULL) ? _w->verb.entry->to
                                                    : NULL;

    // a line that says none: any verb's, a clause after que
    if (_x->led == 0u)
    {
        return 1;
    }

    // a bare infinitive, or a verb that says none: both, or neither
    if ( (_x->to == 0u) ||
         (to == NULL) )
    {
        return ( (_x->to == 0u) &&
                 (to == NULL) );
    }

    return (strcmp(to,
                   d_desc_symbol_text(_w->session,
                                      _x->to)) == 0);
}

/**
 * @brief A construction's meaning fitted to a term, its clause's verb written
 *        with a word of its sense's: its roles as that word's frames mark them
 *        (d_desc_internal_frames_unmap), each one that they let it take
 *        (d_desc_internal_frames_let; DS195 A).
 *
 * @param[in,out] _w      the writer: the word, where the construction says a
 *                        clause.
 * @param[in]     _x      the construction.
 * @param[in]     _term   the term.
 * @param[in]     _which  which of its sense's words, 0 the first; a
 *                        construction that says no clause has the first alone.
 * @param[out]    _bound  each slot's part.
 * @return 2 when it fits; 1 when it does and the word needs what the clause
 *         does not say; else 0.
 */
static int
d_internal_desc_say_fits(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_term*         _term,
    unsigned                           _which,
    const struct dj_desc_term**        _bound
)
{
    const struct dj_desc_term* const clause =
        (_x->clause == 0u) ? NULL
                           : d_desc_internal_frames_clause(_x,
                                                           _term);
    const struct dj_desc_term*       said = NULL;

    memset((void*)_bound,
           0,
           sizeof(*_bound) * D_CFG_DESC_SLOTS);

    // no clause: the term as it is, once
    if (clause == NULL)
    {
        return ( (_which == 0u) &&
                 (d_internal_desc_fit(_w,
                                      _x,
                                      _x->meaning,
                                      _term,
                                      _bound)) ) ? 2 : 0;
    }

    // the clause's verb, and its word, where they are not those at hand
    if ( (_w->verb.term != clause->items[1]) ||
         (_w->verb.which != _which) )
    {
        _w->verb.term  = clause->items[1];
        _w->verb.which = _which;
        _w->verb.entry = d_internal_desc_verb_word(
                             _w,
                             d_desc_symbol_text(_w->session,
                                                _w->verb.term->symbol),
                             _which,
                             &_w->verb.layer);
    }

    // no more words
    if ( (_w->verb.entry == NULL) &&
         (_which != 0u) )
    {
        return 0;
    }

    said = d_desc_internal_frames_unmap(_w->session,
                                        _x,
                                        _term,
                                        _w->verb.entry);

    // no clause's roles, or a meaning that does not fit
    if ( (said == NULL) ||
         (!d_internal_desc_fit(_w,
                               _x,
                               _x->meaning,
                               said,
                               _bound)) )
    {
        return 0;
    }

    return d_desc_internal_frames_let(
               _w->session,
               _x,
               _bound,
               ( (_x->loose != 0u) &&
                 (_x->clause == 1u) ) ? d_internal_desc_loose_said(_w,
                                                                   _x,
                                                                   _bound)
                                      : said,
               _w->verb.entry);
}

/**
 * @brief A construction said with its slots bound, whole or not at all: what
 *        it said is taken back where it cannot say every part.
 *
 * @param[in,out] _w      the writer: the number the line says, where said.
 * @param[in]     _x      the construction.
 * @param[in]     _bound  each slot's part.
 * @param[in,out] _turn   what a clause to be asked inverted notes of its words,
 *                        or `NULL`.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_say_line(
    struct dj_internal_desc_writer*    _w,
    const struct dj_desc_construction* _x,
    const struct dj_desc_term* const*  _bound,
    struct dj_internal_desc_turn*      _turn
)
{
    uint8_t                             numbers[D_CFG_DESC_SLOTS] = { 0 };
    uint8_t* const                      outer   = _w->numbers;
    const struct dj_internal_desc_verb  verb    = _w->verb;
    const size_t                        mark    = _w->count;
    int                                 found   = 0;
    const uint32_t                      choices =
        d_internal_desc_echoed(_w->style,
                               _x->name,
                               &found);

    _w->numbers = numbers;

    // nothing noted of a line that failed
    if (_turn != NULL)
    {
        memset(_turn,
               0,
               sizeof(*_turn));
    }

    const int said = d_internal_desc_say_pattern(_w,
                                                 _x,
                                                 _x->lo,
                                                 _x->hi,
                                                 _bound,
                                                 choices,
                                                 _turn);

    _w->numbers = outer;
    _w->verb    = verb;

    // said whole: the number its line says; else taken back
    if (said)
    {
        _w->made = _x->number;
    }
    else
    {
        _w->count = mark;
    }

    return said;
}

/**
 * @brief The constructions that could say a term tried in their order
 *        (d_internal_desc_say_order), its clause's verb written with one word
 *        of its sense's: the first that fits (d_internal_desc_say_fits) and
 *        says every part (d_internal_desc_say_line).
 *
 * @param[in,out] _w      the writer.
 * @param[in]     _term   the term.
 * @param[in]     _order  the constructions' indexes, in the order to try them.
 * @param[in]     _count  how many.
 * @param[in]     _led    1 for the lines alone whose to= is the word's that the
 *                        writer has at hand (d_internal_desc_led_so).
 * @param[in]     _tries  which of the sense's words, 0 the first.
 * @param[in]     _least  what fits: 2 a clause that says what the word needs, 1
 *                        one that does not.
 * @param[in,out] _turn   what a clause to be asked inverted notes, or `NULL`.
 * @param[in,out] _lacks  set to 1 where a line lacked what the word needs.
 * @return 1 when said, else 0.
 */
static int
d_internal_desc_say_with(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _term,
    const uint16_t*                 _order,
    size_t                          _count,
    int                             _led,
    unsigned                        _tries,
    int                             _least,
    struct dj_internal_desc_turn*   _turn,
    int*                            _lacks
)
{
    const struct dj_desc_term* bound[D_CFG_DESC_SLOTS] = { 0 };

    // each construction, in order
    for (size_t i = 0; i < _count; ++i)
    {
        const struct dj_desc_construction* const x =
            &_w->session->grammar.constructions[_order[i]];

        // led by another word than its verb's
        if ( (_led) &&
             (!d_internal_desc_led_so(_w,
                                      x)) )
        {
            continue;
        }

        const int fits = d_internal_desc_say_fits(_w,
                                                  x,
                                                  _term,
                                                  _tries,
                                                  bound);

        *_lacks = ( (*_lacks != 0) ||
                    (fits == 1) );

        // the first said whole
        if ( (fits == _least) &&
             (d_internal_desc_say_line(_w,
                                       x,
                                       bound,
                                       _turn)) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief The clause a category's constructions would say of a term, the first
 *        that has one: for its verb's words (DS195 A).
 *
 * @param[in] _w      the writer.
 * @param[in] _term   the term.
 * @param[in] _order  the constructions' indexes.
 * @param[in] _count  how many.
 * @return the clause, or `NULL` for none.
 */
static const struct dj_desc_term*
d_internal_desc_say_clause(
    const struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*            _term,
    const uint16_t*                       _order,
    size_t                                _count
)
{
    const struct dj_desc_term* clause = NULL;

    // each construction, for one that says a clause where the term has it
    for (size_t i = 0;
         ( (clause == NULL) &&
           (i < _count) );
         ++i)
    {
        const struct dj_desc_construction* const x =
            &_w->session->grammar.constructions[_order[i]];

        clause = (x->clause != 0u) ? d_desc_internal_frames_clause(x,
                                                                   _term)
                                   : NULL;
    }

    return clause;
}

/*
d_internal_desc_say
  The constructions that could, in order, each with the first word of the
clause's verb's sense, then, where none could, with the next (DS195 A;
d_internal_desc_say_with); and where none said it whose word needs no more than
the clause says, one whose word does.
*/
static int
d_internal_desc_say(
    struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*      _term,
    unsigned                        _category
)
{
    struct dj_internal_desc_turn* const  turn  = _w->turn;
    const struct dj_internal_desc_verb   verb  = _w->verb;
    const int                            led   = (_w->led != 0u);
    // filled before it is read, for each part a sentence has: not zeroed
    uint16_t                             order[D_INTERNAL_DESC_ORDERED];
    int                                  said  = 0;
    int                                  lacks = 0;

    // what is said to be asked inverted, or led by its verb's word, is this
    // part, and no part of it
    _w->turn = NULL;
    _w->led  = 0u;

    // no term, or too deep
    if ( (_term == NULL) ||
         (++_w->depth > 48) )
    {
        --_w->depth;

        return 0;
    }

    const size_t                     count  = d_internal_desc_say_order(
                                                  _w,
                                                  _category,
                                                  d_desc_term_head(_term),
                                                  order);
    const struct dj_desc_term* const clause = d_internal_desc_say_clause(_w,
                                                                         _term,
                                                                         order,
                                                                         count);

    // a word that needs no more than the clause says, then one that does
    for (int least = 2;
         ( (!said) &&
           ( (least == 2) ||
             ( (least == 1) &&
               (lacks) ) ) );
         --least)
    {
        const struct dj_desc_lexicon* layer = NULL;

        // each word of the clause's verb's sense, while there is another; a
        // term with no clause has the one way
        for (unsigned which = 0u;
             ( (!said) &&
               ( (which == 0u) ||
                 ( (clause != NULL) &&
                   (d_internal_desc_verb_word(
                        _w,
                        d_desc_symbol_text(_w->session,
                                           clause->items[1]->symbol),
                        which,
                        &layer) != NULL) ) ) );
             ++which)
        {
            said = d_internal_desc_say_with(_w,
                                            _term,
                                            order,
                                            count,
                                            led,
                                            which,
                                            least,
                                            turn,
                                            &lacks);
        }
    }

    _w->verb = verb;
    --_w->depth;

    return said;
}


//==============================================================================
// 5.  THE TEXT
//==============================================================================

/**
 * @brief Writes _text at *_at, a whole character at a time, and counts it
 *        whether it fits or not; what is written stays terminated, and is never
 *        cut inside a character: once one does not fit, no later one can.
 *
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes counted so far.
 * @param[in]     _text      the text.
 * @param[in]     _size      its size in bytes.
 */
static void
d_internal_desc_out(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _text,
    size_t      _size
)
{
    size_t i = 0;

    // each character, while there is room
    while (i < _size)
    {
        const size_t n = d_desc_internal_char_at(_text,
                                                 _size,
                                                 i,
                                                 NULL);

        if (*_at + n < _capacity)
        {
            memcpy(_out + *_at,
                   _text + i,
                   n);
            _out[*_at + n] = '\0';
        }

        *_at += n;
        i    += n;
    }

    return;
}

// dj_internal_desc_page
//   struct: the words of a sentence as they meet on the page.
struct dj_internal_desc_page
{
    const char* text[D_INTERNAL_DESC_SAY_TOKENS];   // each word's text
    size_t      size[D_INTERNAL_DESC_SAY_TOKENS];   // its size; 0: dropped
    uint8_t     glued[D_INTERNAL_DESC_SAY_TOKENS];  // 1: no space before
};

/*
d_desc_internal_vowel_first
  An ASCII vowel first, else one of the language's vowels at its start.
*/
int
d_desc_internal_vowel_first(
    const struct dj_desc_orthography* _o,
    const char*                       _text,
    size_t                            _size
)
{
    // a vowel in ASCII
    if ( (_size != 0u) &&
         (strchr("aeiouyAEIOUY",
                 _text[0]) != NULL) )
    {
        return 1;
    }

    // else the language's vowels
    for (const char* const* v = _o->vowels;
         ( (v != NULL) &&
           (*v != NULL) );
         ++v)
    {
        const size_t n = strlen(*v);

        if ( (n <= _size) &&
             (memcmp(_text,
                     *v,
                     n) == 0) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether a said word is a word, for what meets it.
 *
 * @param[in] _kind  what it is, D_INTERNAL_DESC_SAY_*.
 * @return 1 for a word, a name, a number in words or the article, else 0.
 */
static int
d_internal_desc_wordlike(
    unsigned _kind
)
{
    return ( (_kind == D_INTERNAL_DESC_SAY_WORD)   ||
             (_kind == D_INTERNAL_DESC_SAY_NAME)   ||
             (_kind == D_INTERNAL_DESC_SAY_WORDS)  ||
             (_kind == D_INTERNAL_DESC_SAY_ART) );
}

/**
 * @brief Whether a said word is an enclitic, said as "-ne": the language's
 *        enclitic after the hyphen.
 *
 * @param[in] _o     the language's orthography.
 * @param[in] _text  the word.
 * @param[in] _size  its size in bytes.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_enclitic_said(
    const struct dj_desc_orthography* _o,
    const char*                       _text,
    size_t                            _size
)
{
    // an enclitic is written after a hyphen
    if ( (_size <= 1u) ||
         (_text[0] != '-') )
    {
        return 0;
    }

    // the language's enclitics
    for (const char* const* pair = _o->enclitics;
         ( (pair != NULL) &&
           (*pair != NULL) );
         ++pair)
    {
        if ( (strlen(*pair) == _size - 1u) &&
             (memcmp(*pair,
                     _text + 1,
                     _size - 1u) == 0) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief The words said, on the page: the article chosen by the word after
 *        it; a word glued on after a join, or after an opening, and a join
 *        glued on; an enclitic, said as "-ne", glued onto the word before.
 *
 * @param[in]  _w     the writer.
 * @param[out] _page  the words as they meet.
 */
static void
d_internal_desc_meet_words(
    const struct dj_internal_desc_writer* _w,
    struct dj_internal_desc_page*         _page
)
{
    const struct dj_desc_language*         language = _w->session->language;
    const char*                            article = NULL;

    // each token, as it is written
    for (size_t i = 0; i < _w->count; ++i)
    {
        const struct dj_internal_desc_said* s = &_w->said[i];
        _page->text[i]  = s->text;
        _page->size[i]  = s->size;
        _page->glued[i] = ( (s->kind == D_INTERNAL_DESC_SAY_JOIN) ||
                            ( (i != 0u) &&
                              ( (_w->said[i - 1u].kind ==
                                 D_INTERNAL_DESC_SAY_JOIN) ||
                                (_w->said[i - 1u].kind ==
                                 D_INTERNAL_DESC_SAY_OPEN) ) ) ) ? 1u : 0u;

        // the article, by the word after it
        if ( (s->kind == D_INTERNAL_DESC_SAY_ART) &&
             (language->article != NULL) )
        {
            article = (i + 1u < _w->count)
                          ? language->article(language,
                                              _w->said[i + 1u].text,
                                              _w->said[i + 1u].size,
                                              _w->said[i + 1u].flags)
                          : "a";
            _page->text[i] = article;
            _page->size[i] = strlen(article);
        }

        // an enclitic, glued to the word before it
        if ( (i != 0u) &&
             (d_internal_desc_enclitic_said(&language->orthography,
                                            s->text,
                                            s->size)) )
        {
            _page->text[i]  = s->text + 1;
            _page->size[i]  = s->size - 1u;
            _page->glued[i] = 1u;
        }
    }

    return;
}

/**
 * @brief Whether a word ends in a vowel: a, e, i, o, u or y, or another of the
 *        language's (d_desc_internal_vowel_first), but its mute h.
 *
 * @param[in] _o     the language's orthography.
 * @param[in] _text  the word.
 * @param[in] _size  its size in bytes.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_vowel_last(
    const struct dj_desc_orthography* _o,
    const char*                       _text,
    size_t                            _size
)
{
    size_t at = _size;

    // back to where its last character begins
    while ( (at > 0u) &&
            ((at == _size) ||
             (((unsigned char)_text[at] & 0xC0u) == 0x80u)) )
    {
        --at;
    }

    return ( (_size > 0u)        &&
             (_text[at] != 'h')  &&
             (d_desc_internal_vowel_first(_o,
                                          _text + at,
                                          _size - at)) ) ? 1 : 0;
}

/**
 * @brief Links on the page: a hyphen between a word that ends in a vowel and
 *        one the language links so is its link, "empile-il" "empile-t-il"
 *        (DS189 A).
 *
 * @param[in]     _w     the writer.
 * @param[in,out] _page  the words as they meet.
 */
static void
d_internal_desc_meet_link(
    const struct dj_internal_desc_writer* _w,
    struct dj_internal_desc_page*         _page
)
{
    const struct dj_desc_orthography* o     =
        &_w->session->language->orthography;
    const char* const*                links = o->links;

    // each hyphen between two words
    for (size_t i = 1u;
         ( (links != NULL) &&
           (i + 1u < _w->count) );
         ++i)
    {
        size_t k = 1u;

        // no hyphen, or no vowel before it
        if ( (_w->said[i].kind != D_INTERNAL_DESC_SAY_JOIN) ||
             (!d_internal_desc_vowel_last(o,
                                          _page->text[i - 1u],
                                          _page->size[i - 1u])) )
        {
            continue;
        }

        // the word after it, among those linked
        while ( (links[k] != NULL) &&
                ( (strlen(links[k]) != _page->size[i + 1u]) ||
                  (memcmp(links[k],
                          _page->text[i + 1u],
                          _page->size[i + 1u]) != 0) ) )
        {
            ++k;
        }

        // one of them
        if (links[k] != NULL)
        {
            _page->text[i] = links[0];
            _page->size[i] = strlen(links[0]);
        }
    }

    return;
}

/**
 * @brief Elisions on the page: "je" before "ai" is "j'", and what follows is
 *        glued on, as what follows any word ending in an apostrophe is; an
 *        elided form with none is a word of its own ("ce" before "arbre" is
 *        "cet", "ma" before "amie" "mon"). A word after a hyphen keeps its
 *        form: "empilez-le et", "puis-je essayer".
 *
 * @param[in]     _w     the writer.
 * @param[in,out] _page  the words as they meet.
 */
static void
d_internal_desc_meet_elide(
    const struct dj_internal_desc_writer* _w,
    struct dj_internal_desc_page*         _page
)
{
    const struct dj_desc_orthography*   o =
        &_w->session->language->orthography;
    const char* const*                  pair = NULL;

    // each pair of words, for one that elides
    for (size_t i = 0; i + 1u < _w->count; ++i)
    {
        // not two words, an aspirate, or no vowel first
        if ( (!d_internal_desc_wordlike(_w->said[i].kind))       ||
             (!d_internal_desc_wordlike(_w->said[i + 1u].kind))  ||
             (_w->said[i + 1u].flags & D_DESC_FLAG_ASPIRATE)     ||
             (!d_desc_internal_vowel_first(o,
                                           _page->text[i + 1u],
                                           _page->size[i + 1u])) )
        {
            continue;
        }

        // a word after a hyphen, as a pronoun joined to its verb is
        if ( (i != 0u) &&
             (_w->said[i - 1u].kind == D_INTERNAL_DESC_SAY_JOIN) )
        {
            continue;
        }

        // the elision of the first word
        for (pair = o->elisions;
             ( (pair != NULL)     &&
               (pair[0] != NULL)  &&
               ( (strlen(pair[1]) != _page->size[i]) ||
                 (memcmp(pair[1],
                         _page->text[i],
                         _page->size[i]) != 0) ) );
             pair += 2)
        {
        }

        // found: the first word elided; an apostrophe's form glues to the
        // second below ("l'arbre"), and any other is a word of its own
        // ("cet arbre", "mon amie")
        if ( (pair != NULL) &&
             (pair[0] != NULL) )
        {
            _page->text[i] = pair[0];
            _page->size[i] = strlen(pair[0]);
        }
    }

    // a word ending in an apostrophe glues to the next, but not a mark that
    // is one ("the carts' drivers")
    for (size_t i = 0; i + 1u < _w->count; ++i)
    {
        if ( (_page->size[i] != 0u)                          &&
             (_w->said[i].kind != D_INTERNAL_DESC_SAY_MARK)  &&
             (_page->text[i][_page->size[i] - 1u] == '\'') )
        {
            _page->glued[i + 1u] = 1u;
        }
    }

    return;
}

/**
 * @brief Contractions on the page: "à le" is "au", where neither was elided
 *        or glued, and the second is no object pronoun ("à le dépiler";
 *        DS164 A).
 *
 * @param[in]     _w     the writer.
 * @param[in,out] _page  the words as they meet.
 */
static void
d_internal_desc_meet_contract(
    const struct dj_internal_desc_writer* _w,
    struct dj_internal_desc_page*         _page
)
{
    const struct dj_desc_orthography*   o =
        &_w->session->language->orthography;
    const char* const*                  pair = NULL;
    char                                both[128] = { 0 };

    // each pair of words, for one that contracts
    for (size_t i = 0; i + 1u < _w->count; ++i)
    {
        if ( (!d_internal_desc_wordlike(_w->said[i].kind))       ||
             (!d_internal_desc_wordlike(_w->said[i + 1u].kind))  ||
             (_w->said[i + 1u].apart)                            ||
             (_page->glued[i + 1u])                              ||
             (_page->size[i] == 0u)                              ||
             (_page->size[i] + _page->size[i + 1u] + 2u > sizeof(both)) )
        {
            continue;
        }

        const size_t n = _page->size[i];
        memcpy(both,
               _page->text[i],
               n);
        both[n] = ' ';
        memcpy(both + n + 1u,
               _page->text[i + 1u],
               _page->size[i + 1u]);
        both[n + 1u + _page->size[i + 1u]] = '\0';

        // the contraction of the two
        for (pair = o->contractions;
             ( (pair != NULL)     &&
               (pair[0] != NULL)  &&
               (strcmp(pair[1],
                       both) != 0) );
             pair += 2)
        {
        }

        // found: the first word stands for both
        if ( (pair != NULL) &&
             (pair[0] != NULL) )
        {
            _page->text[i]      = pair[0];
            _page->size[i]      = strlen(pair[0]);
            _page->size[i + 1u] = 0u;
        }
    }

    return;
}

/**
 * @brief Each word the language writes otherwise where the style asks for
 *        -ize, so written (DS115 C): British English's "initialise" as
 *        "initialize". Its page is laid (d_internal_desc_meet_words).
 *
 * @param[in]     _w     the writer.
 * @param[in,out] _page  the words as they meet.
 */
static void
d_internal_desc_meet_respell(
    const struct dj_internal_desc_writer* _w,
    struct dj_internal_desc_page*         _page
)
{
    const char* const* const ize =
        _w->session->language->orthography.ize;
    const char* const*       pair = NULL;

    // the language's own spelling, or none other to write
    if ( (_w->style == NULL)                             ||
         (_w->style->spelling != D_DESC_SPELLING_OTHER)  ||
         (ize == NULL) )
    {
        return;
    }

    // each word, for one written otherwise
    for (size_t i = 0; i < _w->count; ++i)
    {
        // a mark, or no word
        if ( (!d_internal_desc_wordlike(_w->said[i].kind)) ||
             (_page->size[i] == 0u) )
        {
            continue;
        }

        // its pair: the -ise first, the -ize after
        for (pair = ize;
             ( (pair[0] != NULL) &&
               ( (strlen(pair[0]) != _page->size[i]) ||
                 (memcmp(pair[0],
                         _page->text[i],
                         _page->size[i]) != 0) ) );
             pair += 2)
        {
        }

        // found: written the other way
        if (pair[0] != NULL)
        {
            _page->text[i] = pair[1];
            _page->size[i] = strlen(pair[1]);
        }
    }

    return;
}

/**
 * @brief The language's orthography done, on the words said: the article
 *        chosen by the word after it, an enclitic glued onto the word before
 *        ("estne"), a hyphen glued both ways (d_internal_desc_meet_words); a
 *        word written otherwise where the style asks for -ize ("initialize",
 *        d_internal_desc_meet_respell), its first letters, which its article
 *        goes by, the same; a hyphen after a vowel the link it is there
 *        ("-t-", d_internal_desc_meet_link); a word that elides before a
 *        vowel elided and
 *        glued on ("j'ai", d_internal_desc_meet_elide); two words a
 *        contraction stands for contracted ("au",
 *        d_internal_desc_meet_contract).
 *
 * @param[in,out] _w     the writer.
 * @param[out]    _page  the words as they meet.
 * @return 1.
 */
static int
d_internal_desc_meet(
    struct dj_internal_desc_writer* _w,
    struct dj_internal_desc_page*   _page
)
{
    d_internal_desc_meet_words(_w,
                               _page);
    d_internal_desc_meet_respell(_w,
                                 _page);
    d_internal_desc_meet_link(_w,
                              _page);
    d_internal_desc_meet_elide(_w,
                               _page);
    d_internal_desc_meet_contract(_w,
                                  _page);

    return 1;
}

/**
 * @brief Writes a word with its first letter a capital, as
 *        d_desc_internal_upper_code makes one: ASCII's, Latin-1's and the
 *        ligature oe's.
 *
 * @note An empty word, or one whose first character is not UTF-8, is written as
 *       it is.
 *
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes counted so far.
 * @param[in]     _text      the word.
 * @param[in]     _size      its size in bytes.
 */
static void
d_internal_desc_capital(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _text,
    size_t      _size
)
{
    char     first[4] = { 0 };
    uint32_t code = 0;
    size_t   n    = d_desc_internal_char_at(_text,
                                            _size,
                                            0,
                                            &code);
    size_t   m    = 0;

    // the first letter, in upper case
    if (n != 0u)
    {
        m = d_text_emoji_utf8_encode(d_desc_internal_upper_code(code),
                                     first);
    }

    // an empty word, or one whose first byte is not UTF-8, as it is
    if ( (m == 0u) ||
         (m != n) )
    {
        d_internal_desc_out(_out,
                            _capacity,
                            _at,
                            _text,
                            _size);

        return;
    }

    d_internal_desc_out(_out,
                        _capacity,
                        _at,
                        first,
                        m);
    d_internal_desc_out(_out,
                        _capacity,
                        _at,
                        _text + n,
                        _size - n);

    return;
}

/**
 * @brief A comma a mark follows is left out, the mark closing what it would: a
 *        sum's group before "; 5 is on top" or before the sentence's own mark,
 *        which a sentence or a question has where the style gives marks ("...
 *        the quantity 7 modulo 3."); desc_calc.c reads a group closed where its
 *        sum ends.
 *
 * @param[in]     _w         the writer.
 * @param[in,out] _page      the words as they meet; a comma left out is
 *                           dropped.
 * @param[in]     _style     the style.
 * @param[in]     _category  the category the term is said by.
 */
static void
d_internal_desc_say_commas(
    const struct dj_internal_desc_writer* _w,
    struct dj_internal_desc_page*         _page,
    const struct dj_desc_style*           _style,
    uint32_t                              _category
)
{
    const struct dj_desc_grammar*   grammar = &_w->session->grammar;
    size_t                          next    = _w->count;   // the next kept

    int marked = ( (_style->marks) &&
                   ( (_category == grammar->sentence) ||
                     (_category == grammar->question) ) );

    // each token, from the end
    for (size_t i = _w->count; i-- > 0u; )
    {
        // one dropped
        if (_page->size[i] == 0u)
        {
            continue;
        }

        // a comma before the sentence's mark, or another mark, dropped
        if ( (_w->said[i].kind == D_INTERNAL_DESC_SAY_MARK)  &&
             (_page->size[i] == 1u)                          &&
             (_page->text[i][0] == ',')                      &&
             ( ( (next == _w->count) &&
                 (marked) ) ||
               ( (next < _w->count)                                 &&
                 (_w->said[next].kind == D_INTERNAL_DESC_SAY_MARK)  &&
                 (strchr(";:.?!",
                         _page->text[next][0]) != NULL) ) ) )
        {
            _page->size[i] = 0u;

            continue;
        }

        next = i;
    }

    return;
}

/**
 * @brief Lays the words on the page out: a space before every word but the
 *        first, a mark, a word glued on, or what follows an opening or an
 *        elision; the language's own space before the marks that take one;
 *        the first word's capital where the style asks, a name's never.
 *
 * @param[in]     _w         the writer: what was said, and the style.
 * @param[in]     _page      the words as they meet.
 * @param[out]    _out       the text.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes counted so far.
 */
static void
d_internal_desc_lay(
    const struct dj_internal_desc_writer* _w,
    const struct dj_internal_desc_page*   _page,
    char*                                 _out,
    size_t                                _capacity,
    size_t*                               _at
)
{
    const struct dj_desc_orthography*     o =
        &_w->session->language->orthography;
    const char*                           space_before =
        (o->space_before != NULL) ? o->space_before : "";
    const char*                           space =
        (o->space != NULL) ? o->space : " ";

    // each token
    for (size_t i = 0; i < _w->count; ++i)
    {
        const struct dj_internal_desc_said* s = &_w->said[i];

        // one dropped
        if (_page->size[i] == 0u)
        {
            continue;
        }

        // a space between words
        if ( (*_at != 0u)        &&
             (!_page->glued[i])  &&
             (s->kind != D_INTERNAL_DESC_SAY_MARK) )
        {
            d_internal_desc_out(_out,
                                _capacity,
                                _at,
                                " ",
                                1);
        }
        else if ( (*_at != 0u)        &&
                  (!_page->glued[i])  &&
                  (strchr(space_before,
                          _page->text[i][0]) != NULL) )
        {
            d_internal_desc_out(_out,
                                _capacity,
                                _at,
                                space,
                                strlen(space));
        }

        // the sentence's first word or name, capitalised where the style
        // asks
        if ( (*_at == 0u)           &&
             (_w->style->capitals)  &&
             ( (s->kind == D_INTERNAL_DESC_SAY_WORD)   ||
               (s->kind == D_INTERNAL_DESC_SAY_NAME)   ||
               (s->kind == D_INTERNAL_DESC_SAY_WORDS)  ||
               (s->kind == D_INTERNAL_DESC_SAY_ART) ) )
        {
            d_internal_desc_capital(_out,
                                    _capacity,
                                    _at,
                                    _page->text[i],
                                    _page->size[i]);
        }
        else
        {
            d_internal_desc_out(_out,
                                _capacity,
                                _at,
                                _page->text[i],
                                _page->size[i]);
        }
    }

    return;
}

/**
 * @brief Writes a sentence's or a question's mark, where the style asks for
 *        marks and something was said: a question's "?", any other
 *        sentence's "."; the language's own space before it where the mark
 *        takes one.
 *
 * @param[in]     _w         the writer: the session and the style.
 * @param[in]     _term      the term said.
 * @param[in]     _category  the category it was said as.
 * @param[out]    _out       the text.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _at        the bytes counted so far.
 */
static void
d_internal_desc_say_mark(
    const struct dj_internal_desc_writer* _w,
    const struct dj_desc_term*            _term,
    uint32_t                              _category,
    char*                                 _out,
    size_t                                _capacity,
    size_t*                               _at
)
{
    const struct dj_desc_orthography*   o =
        &_w->session->language->orthography;

    // no marks, nothing said, or not a sentence
    if ( (!_w->style->marks)  ||
         (_w->count == 0u)    ||
         ( (_category != _w->session->grammar.sentence) &&
           (_category != _w->session->grammar.question) ) )
    {
        return;
    }

    // a command and a question after it end as the question does (DS217 A)
    const struct dj_desc_term* const last =
        ( (d_desc_term_is(_w->session,
                          _term,
                          "and")) &&
          (_term->count > 1u) ) ? _term->items[_term->count - 1u] : _term;
    const char*                      mark =
        (strcmp(d_desc_symbol_text(_w->session,
                                   d_desc_term_head(last)),
                "question") == 0) ? "?" : ".";

    // a space before the mark, where the language puts one
    if ( (o->space_before != NULL) &&
         (strchr(o->space_before,
                 mark[0]) != NULL) )
    {
        d_internal_desc_out(_out,
                            _capacity,
                            _at,
                            (o->space != NULL) ? o->space : " ",
                            strlen((o->space != NULL) ? o->space : " "));
    }

    d_internal_desc_out(_out,
                        _capacity,
                        _at,
                        mark,
                        1);

    return;
}

/**
 * @brief The term said by the category's constructions into _out (as
 *        d_desc_internal_say_in), the writer and its words taken from the
 *        session's scratch.
 *
 * @param[in,out] _session   the session: its scratch.
 * @param[in]     _term      the term.
 * @param[in]     _category  the category.
 * @param[in]     _style     the style.
 * @param[out]    _out       where to write.
 * @param[in]     _capacity  _out's size, in bytes.
 * @return the bytes the text needs; 0 when nothing says it.
 */
static size_t
d_internal_desc_say_text(
    struct dj_desc*             _session,
    const struct dj_desc_term*  _term,
    uint32_t                    _category,
    const struct dj_desc_style* _style,
    char*                       _out,
    size_t                      _capacity
)
{
    struct dj_internal_desc_page page = { 0 };
    size_t                       at = 0;

    struct dj_internal_desc_writer* w =
        (struct dj_internal_desc_writer*)d_desc_internal_arena_get(
            _session->scratch,
            sizeof(*w));

    // no memory for the writer or the grammar's index, or no style
    if ( (w == NULL)       ||
         (_style == NULL)  ||
         (d_desc_internal_grammar_index(_session) != 0) )
    {
        return 0;
    }

    w->session = _session;
    w->style   = _style;

    // the fact a meaning says, said as its one sentence (DS137 C), but for
    // the folds the style leaves out
    _term = d_desc_internal_fold_facts(_session,
                                       _term,
                                       _style->unfold);

    // an empty text first
    if (_capacity != 0u)
    {
        _out[0] = '\0';
    }

    // nothing said, too much, or a page that cannot be laid
    if ( (!d_internal_desc_say(w,
                               _term,
                               _category))  ||
         (w->full)                          ||
         (!d_internal_desc_meet(w,
                                &page)) )
    {
        return 0;
    }

    d_internal_desc_say_commas(w,
                               &page,
                               _style,
                               _category);
    d_internal_desc_lay(w,
                        &page,
                        _out,
                        _capacity,
                        &at);
    d_internal_desc_say_mark(w,
                             _term,
                             _category,
                             _out,
                             _capacity,
                             &at);

    // past _capacity, the text stays as d_internal_desc_out ended it
    if (at < _capacity)
    {
        _out[at] = '\0';
    }

    return at;
}

/*
d_desc_internal_say_in
  The term said by the category's constructions, the words meeting by the
language's orthography (d_internal_desc_meet), then laid out
(d_internal_desc_lay) and marked (d_internal_desc_say_mark), its facts
folded first (d_desc_internal_fold_facts, DS137 C). Nothing said, or too much
for the writer: "" and 0. It answers the bytes the text needs, as
snprintf counts them, never cut inside a character. What the writer took from
the scratch is given back once the text is out, where the arena keeps marks
(DS188 A), so that a session that only writes lasts as one that reads does.
*/
size_t
d_desc_internal_say_in(
    struct dj_desc*             _session,
    const struct dj_desc_term*  _term,
    uint32_t                    _category,
    const struct dj_desc_style* _style,
    char*                       _out,
    size_t                      _capacity
)
{
#if (D_INTERNAL_ARENA_MARKS == 1)
    struct dj_arena* const     scratch = _session->scratch;
    const struct dj_arena_mark mark    = d_arena_mark_get(scratch);
#endif
    const size_t               said    = d_internal_desc_say_text(_session,
                                                                  _term,
                                                                  _category,
                                                                  _style,
                                                                  _out,
                                                                  _capacity);

#if (D_INTERNAL_ARENA_MARKS == 1)
    // what the writer took goes back, its text being out
    (void)d_arena_rewind(scratch,
                         mark);
#endif

    return said;
}

/*
d_desc_say
  A statement or a command is written as a sentence (S), a question as a
question (Q); any other term by the first category that can say it. With no
style, the session's default.
*/
size_t
d_desc_say(
    struct dj_desc*             _session,
    const struct dj_desc_term*  _term,
    const struct dj_desc_style* _style,
    char*                       _out,
    size_t                      _capacity
)
{
    struct dj_desc_style   style = { 0 };

    // a session, a term, and a buffer where there is room
    if ( (_session == NULL)  ||
         (_term == NULL)     ||
         ((_out == NULL) &&
          (_capacity != 0u)) )
    {
        return 0;
    }

    // no style: the session's default
    if (_style == NULL)
    {
        d_desc_internal_style_default(_session,
                                      &style);
        _style = &style;
    }

    const char* head = d_desc_symbol_text(_session,
                                          d_desc_term_head(_term));

    // a statement or a command: a sentence
    if ( (strcmp(head,
                 "statement") == 0) ||
         (strcmp(head,
                 "command") == 0) )
    {
        return d_desc_internal_say_in(_session,
                                      _term,
                                      _session->grammar.sentence,
                                      _style,
                                      _out,
                                      _capacity);
    }

    // a question
    if (strcmp(head,
               "question") == 0)
    {
        return d_desc_internal_say_in(_session,
                                      _term,
                                      _session->grammar.question,
                                      _style,
                                      _out,
                                      _capacity);
    }

    // else each category, the first that says it
    for (size_t c = 0; c < _session->grammar.category_count; ++c)
    {
        const size_t size = d_desc_internal_say_in(_session,
                                                   _term,
                                                   (uint32_t)c,
                                                   _style,
                                                   _out,
                                                   _capacity);

        if (size != 0u)
        {
            return size;
        }
    }

    return 0;
}
