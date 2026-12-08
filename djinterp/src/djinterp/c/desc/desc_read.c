/*******************************************************************************
* djinterp [c][desc]                                                 desc_read.c
*
*   desc's reader: every reading of a sentence. Each category is read from
* each token at most once (the chart remembers what it read there), so a
* category's readings at a token are shared by every construction that asks for
* them; and since it reads no grammar whose category can begin with itself,
* every reading is found in finite time. Each element of a pattern turns the
* ways read so far into the ways read after it: a word keeps those whose next
* token is that word, a slot multiplies them by what can fill it.
*
*   A reading's penalty ranks it: a word no lexicon had costs 1, an agreement
* not kept ("the stack are") 2, and a construction its own cost. Where reading
* fails, the furthest token reached and what was expected there are kept, for
* the message.
*   This is the chart reader, which step 5's parser (desc_glr.c) replaced. It
* reads only when a session is told to (D_DESC_READER_CHART), as the oracle
* the parser is checked against (DS8 A), and never a grammar whose category
* can begin with itself, which the parser reads. Section 8 gives the parser
* the reader's own matching at a token, what it says it expected there, and
* its reading of a construction, a list, a join and a run from what their
* pieces read, so the two read alike.
*
*
* path:      /src/djinterp/c/desc/desc_read.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.08
*******************************************************************************/
#include "./desc_internal.h"  // corresponding header
// std
#include <string.h>  // memcpy, memset, strcmp


//==============================================================================
// 1.  STATES AND RESULTS
//==============================================================================

#define D_INTERNAL_DESC_AGREES     8u
#define D_INTERNAL_DESC_NONE       ((int64_t)0x7FFFFFFFFFFFFFFFll)
#define D_INTERNAL_DESC_LEXEMES    48u
#define D_INTERNAL_DESC_ROUNDS     64u

// a way of reading a construction, part way through its pattern
struct dj_internal_desc_state
{
    struct dj_internal_desc_state*   next;
    const struct dj_desc_term*       slot[D_CFG_DESC_SLOTS];
    const struct dj_desc_trace*      trace[D_CFG_DESC_SLOTS];
    uint8_t                          plural[D_CFG_DESC_SLOTS];
    uint8_t                          counted[D_CFG_DESC_SLOTS];  // a bare
                                         // number already a count
    dj_desc_features               features[D_CFG_DESC_SLOTS];
    // each agreement: the slot agreed with, and what agrees with it - its
    // plural, its features, and for a word its entry, form and the
    // features its slot wants
    uint8_t                          agree_slot[D_INTERNAL_DESC_AGREES];
    uint8_t                          agree_seen[D_INTERNAL_DESC_AGREES];
    uint8_t                          agree_form[D_INTERNAL_DESC_AGREES];
    dj_desc_features                 agree_features[D_INTERNAL_DESC_AGREES];
    dj_desc_features                 agree_want[D_INTERNAL_DESC_AGREES];
    const struct dj_desc_entry*      agree_entry[D_INTERNAL_DESC_AGREES];
    uint8_t                          agrees;
    dj_desc_features                 lemmas;  // the features its lemma
                                              // words were read in
    uint8_t                          serial;
    uint8_t                          grouping;
    uint32_t                         choices;
    struct dj_desc_tally             values;
    struct dj_desc_tally             counts;
    uint16_t                         pos;
    uint16_t                         penalty;
};

struct dj_internal_desc_states
{
    struct dj_internal_desc_state* head;
    struct dj_internal_desc_state* tail;
};

struct dj_internal_desc_results
{
    struct dj_desc_result* head;
    struct dj_desc_result* tail;
};

struct dj_internal_desc_reader
{
    struct dj_desc*         session;
    struct dj_desc_chart*   chart;
};

static void
d_internal_desc_add_state(
    struct dj_internal_desc_states*   _list,
    struct dj_internal_desc_state*    _state
)
{
    _state->next = NULL;

    if (_list->tail != NULL)
    {
        _list->tail->next = _state;
    }
    else
    {
        _list->head = _state;
    }

    _list->tail = _state;

    return;
}

static struct dj_internal_desc_state*
d_internal_desc_copy_state(
    struct dj_internal_desc_reader*        _r,
    const struct dj_internal_desc_state*   _state
)
{
    struct dj_internal_desc_state* copy;

    copy = (struct dj_internal_desc_state*)d_desc_arena_get(
               _r->session->scratch, sizeof(*copy));

    if (copy == NULL)
    {
        _r->chart->spent = 1;

        return NULL;
    }

    memcpy(copy, _state, sizeof(*copy));
    copy->next = NULL;

    return copy;
}

static void
d_internal_desc_add_result(
    struct dj_internal_desc_results*   _list,
    struct dj_desc_result*             _result
)
{
    _result->next = NULL;

    if (_list->tail != NULL)
    {
        _list->tail->next = _result;
    }
    else
    {
        _list->head = _result;
    }

    _list->tail = _result;

    return;
}

// a tally of no numbers
static void
d_internal_desc_tally_open(
    struct dj_desc_tally* _tally
)
{
    memset(_tally, 0, sizeof(*_tally));
    _tally->words_most   = -1;
    _tally->digits_least = D_INTERNAL_DESC_NONE;

    return;
}

// one tally's numbers added to another's
static void
d_internal_desc_tally_add(
    struct dj_desc_tally*         _into,
    const struct dj_desc_tally*   _from
)
{
    _into->forms = (uint8_t)(_into->forms | _from->forms);

    if (_from->words_most > _into->words_most)
    {
        _into->words_most = _from->words_most;
    }

    if (_from->digits_least < _into->digits_least)
    {
        _into->digits_least = _from->digits_least;
    }

    return;
}

// a number read, by the form it was read in
static void
d_internal_desc_tally_number(
    struct dj_desc_tally*          _tally,
    const struct dj_desc_number*   _number
)
{
    int64_t integer;

    if (d_desc_number_integer(_number, &integer) != 0)
    {
        integer = D_INTERNAL_DESC_NONE;
    }

    if (_number->form == D_DESC_NUMBER_WORDS)
    {
        _tally->forms = (uint8_t)(_tally->forms | D_DESC_TALLY_WORDS);

        if (integer > _tally->words_most)
        {
            _tally->words_most = integer;
        }
    }
    else if (_number->form == D_DESC_NUMBER_DIGITS)
    {
        _tally->forms = (uint8_t)(_tally->forms | D_DESC_TALLY_DIGITS);

        if (integer < _tally->digits_least)
        {
            _tally->digits_least = integer;
        }
    }

    return;
}

static struct dj_desc_result*
d_internal_desc_result(
    struct dj_internal_desc_reader*   _r,
    size_t                            _end,
    const struct dj_desc_term*        _term,
    unsigned                          _penalty,
    unsigned                          _plural
)
{
    struct dj_desc_result* result;

    result = (struct dj_desc_result*)d_desc_arena_get(
                 _r->session->scratch, sizeof(*result));

    if ( (result == NULL) || (_term == NULL) )
    {
        _r->chart->spent = 1;

        return NULL;
    }

    result->term         = _term;
    result->end          = (uint16_t)_end;
    result->penalty      = (uint16_t)_penalty;
    result->plural       = (uint8_t)_plural;
    d_internal_desc_tally_open(&result->values);
    d_internal_desc_tally_open(&result->counts);

    return result;
}

static const struct dj_desc_token*
d_internal_desc_token(
    const struct dj_internal_desc_reader*   _r,
    size_t                                  _at
)
{
    return (_at < _r->chart->count) ? &_r->chart->tokens[_at] : NULL;
}

/*
d_internal_desc_class
  The name a function word's category goes by in what reading expected - "a
determiner", "a preposition", "a conjunction" - as a symbol; 0 for another
category, whose words are named themselves.
*/
static uint32_t
d_internal_desc_class(
    struct dj_internal_desc_reader*   _r,
    unsigned                          _category
)
{
    const char* name;

    switch (_category)
    {
        case D_DESC_CATEGORY_DET:
            name = d_desc_message(_r->session, D_DESC_MESSAGE_DET);
            break;
        case D_DESC_CATEGORY_PREP:
            name = d_desc_message(_r->session, D_DESC_MESSAGE_PREP);
            break;
        case D_DESC_CATEGORY_CONJ:
            name = d_desc_message(_r->session, D_DESC_MESSAGE_CONJ);
            break;
        default:
            return 0u;
    }

    return d_desc_symbol(_r->session, name, strlen(name));
}

/*
d_internal_desc_expect
  Keeps what was expected at the furthest token reading reached: a word the
pattern says (_word 1), or what a slot takes, by its pack's name ("a noun").
A word the lexicon has as a determiner, a preposition or a conjunction is
kept as that ("a determiner", not 'the', 'a', 'every' ...), and when the list
is full a name takes a word's place: what may come next, before the words it
may be.
*/
static void
d_internal_desc_expect(
    struct dj_internal_desc_reader*   _r,
    size_t                            _at,
    uint32_t                          _what,
    int                               _word
)
{
    static const unsigned classes[] =
    {
        D_DESC_CATEGORY_DET, D_DESC_CATEGORY_PREP, D_DESC_CATEGORY_CONJ
    };
    struct dj_desc_chart*           c = _r->chart;
    const struct dj_desc_entry*     entry;
    const char*                     text;
    size_t                          i;
    size_t                          l;
    uint8_t                         word;

    if (c->quiet)
    {
        return;
    }

    if (_at > c->far)
    {
        c->far            = _at;
        c->expected_count = 0;
    }

    if ( (_at != c->far) || (_what == 0u) )
    {
        return;
    }

    if (_word)
    {
        text = d_desc_symbol_text(_r->session, _what);

        // the word itself, by its lemma through the layers, never by a
        // sense: French's "a" is avoir's, though "un" is the sense a. (A
        // search by sense reads every entry; the parser's failure report
        // can expect a hundred words.)
        for (i = 0; _word && (i < sizeof(classes) / sizeof(classes[0])); ++i)
        {
            for (l = 0; l < _r->session->layer_count; ++l)
            {
                entry = d_desc_lexicon_find(_r->session->layers[l], text,
                                            classes[i]);

                if ( (entry != NULL) && (strcmp(entry->lemma, text) == 0) )
                {
                    _what = d_internal_desc_class(_r, classes[i]);
                    _word = 0;

                    break;
                }
            }
        }
    }

    word = (uint8_t)(_word ? 1u : 0u);

    for (i = 0; i < c->expected_count; ++i)
    {
        if ( (c->expected[i] == _what) && (c->expected_word[i] == word) )
        {
            return;
        }
    }

    if (c->expected_count < D_DESC_EXPECTED)
    {
        c->expected_word[c->expected_count] = word;
        c->expected[c->expected_count++]    = _what;

        return;
    }

    // full: a name in place of the last word
    for (i = c->expected_count; !word && (i != 0u); --i)
    {
        if (c->expected_word[i - 1u])
        {
            c->expected[i - 1u] = _what;
            c->expected_word[i - 1u] = 0u;

            return;
        }
    }

    return;
}


//==============================================================================
// 2.  TERMS READ
//==============================================================================

static struct dj_desc_term*
d_internal_desc_word_term(
    struct dj_internal_desc_reader*   _r,
    const char*                       _text,
    unsigned                          _flags,
    size_t                            _from,
    size_t                            _to
)
{
    struct dj_desc_term*          term;
    const struct dj_desc_token*   first = &_r->chart->tokens[_from];
    const struct dj_desc_token* last    = &_r->chart->tokens[_to - 1u];

    term = d_desc_term_new(_r->session->scratch, D_DESC_TERM_SYMBOL);

    if (term == NULL)
    {
        _r->chart->spent = 1;

        return NULL;
    }

    term->symbol = d_desc_symbol(_r->session, _text, strlen(_text));
    term->flags  = (uint8_t)_flags;
    term->start  = first->start;
    term->size   = last->start + last->size - first->start;

    return term;
}

/*
d_desc_plural
  A term's number: an np is more than one with (plural), or with (num N)
for N not 1, a sum's value N among them; (and ...) is more than one; (or
...) and (either ...) are as their last; a name, a number, a text, a sum
and (quantity ...) are one; a pronoun by its word.
*/
unsigned
d_desc_plural(
    const struct dj_desc*        _session,
    const struct dj_desc_term*   _term
)
{
    const struct dj_desc_term*   num;
    const char*                  head;
    struct dj_desc_number        count;
    int64_t                      value;

    if (_term == NULL)
    {
        return 2u;
    }

    if ( (_term->kind == D_DESC_TERM_NUMBER) ||
         (_term->kind == D_DESC_TERM_TEXT) ||
         d_desc_calc_is(_session, _term) )
    {
        return 0u;
    }

    if (_term->kind != D_DESC_TERM_LIST)
    {
        return 2u;
    }

    head = d_desc_symbol_text(_session, d_desc_term_head(_term));

    if (strcmp(head, "np") == 0)
    {
        if (d_desc_term_part(_session, _term, "plural") != NULL)
        {
            return 1u;
        }

        num = d_desc_term_part(_session, _term, "num");

        if ( (num != NULL) && (num->count == 2u) &&
             ( (num->items[1]->kind == D_DESC_TERM_NUMBER) ||
               d_desc_calc_is(_session, num->items[1]) ) )
        {
            return ( (d_desc_calc_value(_session, num->items[1], &count) ==
                      D_DESC_CALC_EXACT) &&
                     (d_desc_number_integer(&count, &value) == 0) &&
                     (value == 1) ) ? 0u : 1u;
        }

        return 0u;
    }

    if (strcmp(head, "and") == 0)
    {
        return (_term->count > 2u) ? 1u : 0u;
    }

    if ( (strcmp(head, "or") == 0) || (strcmp(head, "either") == 0) )
    {
        return d_desc_plural(_session, _term->items[_term->count - 1u]);
    }

    if ( (strcmp(head, "pronoun") == 0) && (_term->count == 2u) )
    {
        head = d_desc_symbol_text(_session, _term->items[1]->symbol);

        if ( (strcmp(head, "they") == 0) || (strcmp(head, "we") == 0) ||
             (strcmp(head, "these") == 0) || (strcmp(head, "those") == 0) )
        {
            return 1u;
        }

        return ( (strcmp(head, "what") == 0) || (strcmp(head, "which") == 0) ||
                 (strcmp(head, "who") == 0) ) ? 2u : 0u;
    }

    return 0u;
}

// a count's number: one is one, any other count more
static unsigned
d_internal_desc_count_plural(
    const struct dj_desc_term* _term
)
{
    int64_t value;

    if ( (_term == NULL) || (_term->kind != D_DESC_TERM_NUMBER) )
    {
        return 2u;
    }

    return ( (d_desc_number_integer(&_term->number, &value) == 0) &&
             ((value == 1) || (value == -1)) ) ? 0u : 1u;
}

static const struct dj_desc_term*
d_internal_desc_fill(
    struct dj_internal_desc_reader*     _r,
    const struct dj_desc_term*          _meaning,
    const struct dj_desc_term* const*   _slots
);

/*
d_internal_desc_fill_list
  A list meaning with its slots filled, always made new in the scratch, so
the reader may give it the span it read: $n is the slot's term, $n... the
items of a list the slot read, spliced where it stands.
*/
static struct dj_desc_term*
d_internal_desc_fill_list(
    struct dj_internal_desc_reader*     _r,
    const struct dj_desc_term*          _meaning,
    const struct dj_desc_term* const*   _slots
)
{
    const struct dj_desc_term*    items[96];
    const struct dj_desc_term**   kept;
    const struct dj_desc_term*    filled;
    const struct dj_desc_term*    spliced;
    struct dj_desc_term*          term;
    size_t                        count = 0;
    size_t                        i;
    size_t                        k;

    for (i = 0; i < _meaning->count; ++i)
    {
        if ( (_meaning->items[i]->kind == D_DESC_TERM_SLOT) &&
             (_meaning->items[i]->flags & D_DESC_TERM_FLAG_SPLICE) )
        {
            spliced = _slots[_meaning->items[i]->symbol];

            if ( (spliced != NULL) && (spliced->kind == D_DESC_TERM_LIST) )
            {
                for (k = 0; (k < spliced->count) && (count < 96u); ++k)
                {
                    items[count++] = spliced->items[k];
                }
            }
            else if ( (spliced != NULL) && (count < 96u) )
            {
                items[count++] = spliced;
            }

            continue;
        }

        filled = d_internal_desc_fill(_r, _meaning->items[i], _slots);

        if ( (filled == NULL) || (count >= 96u) )
        {
            return NULL;
        }

        items[count++] = filled;
    }

    term = d_desc_term_new(_r->session->scratch, D_DESC_TERM_LIST);
    kept = (const struct dj_desc_term**)d_desc_arena_get(
               _r->session->scratch, sizeof(*kept) * (count + 1u));

    if ( (term == NULL) || (kept == NULL) )
    {
        _r->chart->spent = 1;

        return NULL;
    }

    if (count != 0u)
    {
        memcpy((void*)kept, (const void*)items, sizeof(*kept) * count);
    }

    term->count = (uint16_t)count;
    term->items = kept;

    return term;
}

/*
d_internal_desc_fill
  A construction's meaning with its slots filled: a slot is its term, a list
is made new, and anything else is the meaning itself.
*/
static const struct dj_desc_term*
d_internal_desc_fill(
    struct dj_internal_desc_reader*     _r,
    const struct dj_desc_term*          _meaning,
    const struct dj_desc_term* const*   _slots
)
{
    if (_meaning->kind == D_DESC_TERM_SLOT)
    {
        return _slots[_meaning->symbol];
    }

    if (_meaning->kind == D_DESC_TERM_LIST)
    {
        return d_internal_desc_fill_list(_r, _meaning, _slots);
    }

    return _meaning;
}

static const struct dj_desc_term*
d_internal_desc_list_term(
    struct dj_internal_desc_reader*     _r,
    const struct dj_desc_term* const*   _items,
    size_t                              _count,
    const struct dj_desc_term*          _more
)
{
    struct dj_desc_term*          term;
    const struct dj_desc_term**   kept;

    term = d_desc_term_new(_r->session->scratch, D_DESC_TERM_LIST);
    kept = (const struct dj_desc_term**)d_desc_arena_get(
               _r->session->scratch, sizeof(*kept) * (_count + 2u));

    if ( (term == NULL) || (kept == NULL) )
    {
        _r->chart->spent = 1;

        return NULL;
    }

    if (_count != 0u)
    {
        memcpy((void*)kept, (const void*)_items, sizeof(*kept) * _count);
    }

    if (_more != NULL)
    {
        kept[_count++] = _more;
    }

    term->count = (uint16_t)_count;
    term->items = kept;

    return term;
}

/*
d_internal_desc_trace
  A trace's node: a construction's (D_DESC_TRACE_CONSTRUCTION, with its name
and choices), a list's or a run's, its children, and the tokens it stood on,
[_start, _end).
*/
static const struct dj_desc_trace*
d_internal_desc_trace(
    struct dj_internal_desc_reader*      _r,
    unsigned                             _kind,
    uint32_t                             _name,
    uint32_t                             _choices,
    const struct dj_desc_trace* const*   _kids,
    size_t                               _count,
    size_t                               _start,
    size_t                               _end
)
{
    struct dj_desc_trace*          node;
    const struct dj_desc_trace**   kids;

    node = (struct dj_desc_trace*)d_desc_arena_get(_r->session->scratch,
                                                   sizeof(*node));
    kids = (const struct dj_desc_trace**)d_desc_arena_get(
               _r->session->scratch, sizeof(*kids) * (_count + 1u));

    if ( (node == NULL) || (kids == NULL) )
    {
        _r->chart->spent = 1;

        return NULL;
    }

    if (_count != 0u)
    {
        memcpy((void*)kids, (const void*)_kids, sizeof(*kids) * _count);
    }

    node->kids     = kids;
    node->name     = _name;
    node->choices  = _choices;
    node->count    = (uint16_t)_count;
    node->start    = (uint16_t)_start;
    node->end      = (uint16_t)_end;
    node->kind     = (uint8_t)_kind;
    node->reserved = 0u;

    return node;
}


//==============================================================================
// 3.  LEXEMES
//==============================================================================

/*
d_desc_function_word
  Whether a slot that takes a word no lexicon has never reads this one as new:
a word of a closed class (a determiner, a preposition, a conjunction, an
auxiliary, a wh word, a particle, a pronoun, a modal), one flagged function,
or a filler ("please", "just", "kindly"), which a sentence can lose and mean
the same (DS7 A). Both readers ask here, so neither reads "push please" as
pushing a new noun.
*/
int
d_desc_function_word(
    const struct dj_desc_entry* _entry
)
{
    switch (_entry->category)
    {
        case D_DESC_CATEGORY_DET:
        case D_DESC_CATEGORY_PREP:
        case D_DESC_CATEGORY_CONJ:
        case D_DESC_CATEGORY_AUX:
        case D_DESC_CATEGORY_WH:
        case D_DESC_CATEGORY_PARTICLE:
        case D_DESC_CATEGORY_PRONOUN:
        case D_DESC_CATEGORY_MODAL:
        case D_DESC_CATEGORY_FILLER:
            return 1;

        default:
            return (_entry->flags & D_DESC_FLAG_FUNCTION) ? 1 : 0;
    }
}

// whether a number's digits were grouped: "1,234", "1 234"
static int
d_internal_desc_grouped(
    const char* _text,
    size_t      _size,
    const char* _group
)
{
    size_t i;

    for (i = 0; i < _size; ++i)
    {
        if ( (_text[i] >= '0') && (_text[i] <= '9') &&
             (d_desc_group_at(_text, _size, i + 1u, _group) != 0u) )
        {
            return 1;
        }
    }

    return 0;
}

// whether a lexeme is a pack's, whose sense is its domain's (L21 A)
static int
d_internal_desc_scoped(
    const struct dj_desc*           _session,
    const struct dj_desc_lexeme*    _lexeme
)
{
    return ( (_lexeme->layer >= _session->pack_layer) &&
             (_lexeme->layer < _session->pack_layer +
                               _session->pack_count) ) ? 1 : 0;
}

// a word's sense: its entry's, or its lemma where it gives none
static const char*
d_internal_desc_sense_of(
    const struct dj_desc_entry* _entry
)
{
    return (_entry->sense != NULL) ? _entry->sense : _entry->lemma;
}

// whether two analyses read a text as one word in one way: the same
// category, lemma, form and span, features, class and flags
static int
d_internal_desc_same_lexeme(
    const struct dj_desc_lexeme* _a,
    const struct dj_desc_lexeme* _b
)
{
    const struct dj_desc_entry* a = _a->analysis.entry;
    const struct dj_desc_entry* b = _b->analysis.entry;

    return ( (a->category == b->category) &&
             (_a->analysis.form == _b->analysis.form) &&
             (_a->analysis.words == _b->analysis.words) &&
             (a->features == b->features) &&
             (a->inflection == b->inflection) &&
             (a->flags == b->flags) &&
             d_desc_same_word(a->lemma, b->lemma) ) ? 1 : 0;
}

// a domain's sense given to a lexeme, until the spot's senses are made
struct dj_internal_desc_attach
{
    size_t        lexeme;
    const char*   domain;
    const char*   sense;
};

struct dj_internal_desc_attaching
{
    struct dj_internal_desc_attach   at[D_INTERNAL_DESC_LEXEMES];
    size_t                           count;
};

// gives a lexeme a domain's sense, unless it has that domain's already or
// the sense is its own
static void
d_internal_desc_attach(
    struct dj_internal_desc_attaching*   _a,
    const struct dj_desc_spot*           _spot,
    size_t                               _lexeme,
    const struct dj_desc_entry*          _entry
)
{
    const struct dj_desc_entry* own = _spot->lexemes[_lexeme].analysis.entry;
    size_t                      i;

    if ( (own->domain != NULL) && (strcmp(own->domain, _entry->domain) == 0) )
    {
        return;
    }

    for (i = 0; i < _a->count; ++i)
    {
        if ( (_a->at[i].lexeme == _lexeme) &&
             (strcmp(_a->at[i].domain, _entry->domain) == 0) )
        {
            return;
        }
    }

    if ( (strcmp(d_internal_desc_sense_of(own),
                 d_internal_desc_sense_of(_entry)) != 0) &&
         (_a->count < D_INTERNAL_DESC_LEXEMES) )
    {
        _a->at[_a->count].lexeme = _lexeme;
        _a->at[_a->count].domain = _entry->domain;
        _a->at[_a->count].sense  = d_internal_desc_sense_of(_entry);
        ++_a->count;
    }

    return;
}

/*
d_internal_desc_spot_scope
  The spot's words of packs (L21 A), each pack's domain its name. A pack's
word that reads a text as one of the session's own words does - the same
category, lemma, form, span, features, class and flags - joins that word,
its domain's sense beside the word's own. One that reads it as none of
them does is a word of its own, and the same word of another pack joins it
in that pack's sense. A pack's word hides none: a pack changes no reading
the session made without it.
*/
static void
d_internal_desc_spot_scope(
    const struct dj_desc*                _session,
    struct dj_desc_spot*                 _spot,
    const struct dj_desc_lexeme*         _found,
    size_t                               _count,
    struct dj_internal_desc_attaching*   _a
)
{
    size_t core = _spot->count;
    size_t i;
    size_t j;
    int    taken;

    for (i = 0; i < _count; ++i)
    {
        if (!d_internal_desc_scoped(_session, &_found[i]))
        {
            continue;
        }

        taken = 0;

        for (j = 0; j < core; ++j)
        {
            if (d_internal_desc_same_lexeme(&_spot->lexemes[j], &_found[i]))
            {
                d_internal_desc_attach(_a, _spot, j,
                                       _found[i].analysis.entry);
                taken = 1;
            }
        }

        // none of the session's own: the same word another pack read first
        // takes this pack's sense
        for (j = core; (j < _spot->count) && (taken != 1); ++j)
        {
            if ( (_spot->lexemes[j].layer != _found[i].layer) &&
                 d_internal_desc_same_lexeme(&_spot->lexemes[j],
                                             &_found[i]) )
            {
                d_internal_desc_attach(_a, _spot, j,
                                       _found[i].analysis.entry);
                taken = 2;
            }
        }

        if (!taken)
        {
            _spot->lexemes[_spot->count++] = _found[i];
        }
    }

    return;
}

// each lexeme's senses in other domains, as pairs of symbols; -1 when the
// scratch is spent
static int
d_internal_desc_spot_senses(
    struct dj_desc*                            _session,
    struct dj_desc_spot*                       _spot,
    const struct dj_internal_desc_attaching*   _a
)
{
    uint32_t* pairs;
    size_t    n;
    size_t    i;
    size_t    k;

    for (k = 0; k < _spot->count; ++k)
    {
        for (n = 0, i = 0; i < _a->count; ++i)
        {
            n += (_a->at[i].lexeme == k) ? 1u : 0u;
        }

        if (n == 0u)
        {
            continue;
        }

        pairs = (uint32_t*)d_desc_arena_get(_session->scratch,
                                            sizeof(*pairs) * 2u * n);

        if (pairs == NULL)
        {
            return -1;
        }

        for (n = 0, i = 0; i < _a->count; ++i)
        {
            if (_a->at[i].lexeme == k)
            {
                pairs[n++] = d_desc_symbol(_session, _a->at[i].domain,
                                           strlen(_a->at[i].domain));
                pairs[n++] = d_desc_symbol(_session, _a->at[i].sense,
                                           strlen(_a->at[i].sense));
            }
        }

        _spot->lexemes[k].senses      = pairs;
        _spot->lexemes[k].sense_count = (uint16_t)(n / 2u);
    }

    return 0;
}

// every analysis of the keys a token begins, through every layer, into
// _found; how many
static size_t
d_internal_desc_spot_find(
    struct dj_desc*                _session,
    const struct dj_desc_chart*    _chart,
    size_t                         _at,
    struct dj_desc_lexeme*         _found
)
{
    struct dj_desc_analysis       some[16];
    char                          key[128];
    size_t                        size  = 0;
    size_t                        count = 0;
    size_t                        k;
    size_t                        i;
    size_t                        n;
    size_t                        l;
    const struct dj_desc_token*   t;

    for (k = 1; (k <= D_DESC_LEMMA_WORDS) && (_at + k <= _chart->count);
         ++k)
    {
        t = &_chart->tokens[_at + k - 1u];

        if ( (t->kind == D_DESC_TOKEN_TEXT) ||
             (t->kind == D_DESC_TOKEN_SLOT) ||
             (size + t->length + 2u >= sizeof(key)) )
        {
            break;
        }

        if ( (k > 1u) && (t->flags & D_DESC_TOKEN_SPACE) )
        {
            key[size++] = ' ';
        }

        memcpy(key + size, t->text, t->length);
        size += t->length;

        for (l = 0; l < _session->layer_count; ++l)
        {
            n = d_desc_lexicon_analyse(_session->layers[l], key, size, some,
                                       16);

            for (i = 0; (i < n) && (i < 16u) &&
                        (count < D_INTERNAL_DESC_LEXEMES); ++i)
            {
                memset(&_found[count], 0, sizeof(_found[count]));
                _found[count].analysis       = some[i];
                _found[count].analysis.words = (uint16_t)k;
                _found[count].layer          = (uint16_t)l;
                ++count;
            }
        }
    }

    return count;
}

/*
d_desc_spot
  Every lexeme a token begins, through every layer: keys of one to
D_DESC_LEMMA_WORDS (six) tokens, joined by a space where the text had one
("goal box") and by nothing where it had none ("m/s^2"). An entry of a
higher layer hides one of a lower with its lemma and category: the
program's words over the core's. A pack's hides none and is hidden by none:
it carries its domain's sense (L21 A, d_internal_desc_spot_scope).
*/
const struct dj_desc_spot*
d_desc_spot(
    struct dj_desc*         _session,
    struct dj_desc_chart*   _chart,
    size_t                  _at
)
{
    struct dj_desc_spot*                spot = &_chart->spots[_at];
    struct dj_desc_lexeme               found[D_INTERNAL_DESC_LEXEMES];
    struct dj_internal_desc_attaching   attaching;
    const struct dj_desc_entry*         a;
    const struct dj_desc_entry*         b;
    size_t                              count;
    size_t                              i;
    size_t                              j;
    int                                 hidden;

    if ( spot->done || (_at >= _chart->count) )
    {
        return spot;
    }

    spot->done = 1;
    count      = d_internal_desc_spot_find(_session, _chart, _at, found);

    spot->lexemes = (struct dj_desc_lexeme*)d_desc_arena_get(
                        _session->scratch, sizeof(*spot->lexemes) *
                                            (count + 1u));

    if (spot->lexemes == NULL)
    {
        _chart->spent = 1;

        return spot;
    }

    for (i = 0; i < count; ++i)
    {
        a      = found[i].analysis.entry;
        hidden = d_internal_desc_scoped(_session, &found[i]);

        for (j = 0; (j < count) && !hidden; ++j)
        {
            b      = found[j].analysis.entry;
            hidden = (found[j].layer < found[i].layer) &&
                     !d_internal_desc_scoped(_session, &found[j]) &&
                     (b->category == a->category) &&
                     d_desc_same_word(b->lemma, a->lemma);
        }

        if (!hidden)
        {
            spot->lexemes[spot->count++] = found[i];
        }
    }

    attaching.count = 0;
    d_internal_desc_spot_scope(_session, spot, found, count, &attaching);

    if (d_internal_desc_spot_senses(_session, spot, &attaching) != 0)
    {
        _chart->spent = 1;
    }

    spot->known = (spot->count != 0u) ? 1u : 0u;

    return spot;
}

static int
d_internal_desc_has(
    const struct dj_desc_spot*   _spot,
    unsigned                     _category,
    int                          _one_token
)
{
    size_t i;

    for (i = 0; i < _spot->count; ++i)
    {
        if ( (_spot->lexemes[i].analysis.entry->category == _category) &&
             (!_one_token || (_spot->lexemes[i].analysis.words == 1u)) )
        {
            return 1;
        }
    }

    return 0;
}

static int
d_internal_desc_function_at(
    const struct dj_desc_spot* _spot
)
{
    size_t i;

    for (i = 0; i < _spot->count; ++i)
    {
        if ( (_spot->lexemes[i].analysis.words == 1u) &&
             d_desc_function_word(_spot->lexemes[i].analysis.entry) )
        {
            return 1;
        }
    }

    return 0;
}


//==============================================================================
// 4.  WHAT A SLOT READS
//==============================================================================

static struct dj_desc_result* d_internal_desc_category(
    struct dj_internal_desc_reader* _r, unsigned _category, size_t _at);

static unsigned
d_internal_desc_take_category(
    unsigned _take
)
{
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

// what a slot is called in a message
static uint32_t
d_internal_desc_slot_name(
    struct dj_internal_desc_reader*   _r,
    unsigned                          _take
)
{
    const char* name;

    switch (_take)
    {
        case D_DESC_TAKE_NOUN:
            name = d_desc_message(_r->session, D_DESC_MESSAGE_NOUN);
            break;
        case D_DESC_TAKE_NAME:
            name = d_desc_message(_r->session, D_DESC_MESSAGE_NAME);
            break;
        case D_DESC_TAKE_ADJ:
            name = d_desc_message(_r->session, D_DESC_MESSAGE_ADJ);
            break;
        case D_DESC_TAKE_VERB:
            name = d_desc_message(_r->session, D_DESC_MESSAGE_VERB);
            break;
        case D_DESC_TAKE_NUMBER:
            name = d_desc_message(_r->session, D_DESC_MESSAGE_NUMBER);
            break;
        case D_DESC_TAKE_TEXT:
            name = d_desc_message(_r->session, D_DESC_MESSAGE_TEXT);
            break;
        case D_DESC_TAKE_UNIT:
            name = d_desc_message(_r->session, D_DESC_MESSAGE_UNIT);
            break;
        case D_DESC_TAKE_PRONOUN:
            name = d_desc_message(_r->session, D_DESC_MESSAGE_PRONOUN);
            break;
        case D_DESC_TAKE_ADV:
            name = d_desc_message(_r->session, D_DESC_MESSAGE_ADV);
            break;
        case D_DESC_TAKE_PREP:
            name = d_desc_message(_r->session, D_DESC_MESSAGE_PREP);
            break;
        case D_DESC_TAKE_MODAL:
            name = d_desc_message(_r->session, D_DESC_MESSAGE_MODAL);
            break;
        case D_DESC_TAKE_WH:
            name = d_desc_message(_r->session, D_DESC_MESSAGE_WH);
            break;
        default:
            return 0u;
    }

    return d_desc_symbol(_r->session, name, strlen(name));
}

/*
d_internal_desc_number_term
  The number at a token: digits, an ordinal's among them ("3rd"), or the
words the language reads as one ("twenty-one", "minus five"). Its term, and
the tokens it takes in *_taken; NULL for none.
*/
static struct dj_desc_term*
d_internal_desc_number_term(
    struct dj_internal_desc_reader*   _r,
    size_t                            _at,
    size_t*                           _taken
)
{
    const struct dj_desc_token* t = d_internal_desc_token(_r, _at);
    const struct dj_desc_language* language = _r->session->language;
    struct dj_desc_number         value;
    struct dj_desc_term*          term;
    const char*                   words[24];
    size_t                        sizes[24];
    size_t                        n = 0;
    size_t                        length;

    if (t == NULL)
    {
        return NULL;
    }

    if (t->kind == D_DESC_TOKEN_NUMBER)
    {
        length = t->length - ((t->flags & D_DESC_TOKEN_ORDINAL)
                                  ? d_desc_ordinal_suffix(language, t->text,
                                                          t->length)
                                  : 0u);

        if (d_desc_number_digits(t->text, length, language->profile.group,
                                 language->profile.decimal, &value) != 0)
        {
            return NULL;
        }

        value.ordinal = (t->flags & D_DESC_TOKEN_ORDINAL) ? 1u : 0u;
        n = 1;
    }
    else if (t->kind == D_DESC_TOKEN_WORD)
    {
        while ( (n < 24u) && (_at + n < _r->chart->count) &&
                ( (_r->chart->tokens[_at + n].kind == D_DESC_TOKEN_WORD) ||
                  (_r->chart->tokens[_at + n].kind == D_DESC_TOKEN_PUNCT) ) )
        {
            words[n] = _r->chart->tokens[_at + n].text;
            sizes[n] = _r->chart->tokens[_at + n].length;
            ++n;
        }

        n = language->number_read(language, words, sizes, n, &value);

        if (n == 0u)
        {
            return NULL;
        }
    }
    else
    {
        return NULL;
    }

    term = d_desc_term_new(_r->session->scratch, D_DESC_TERM_NUMBER);

    if (term == NULL)
    {
        _r->chart->spent = 1;

        return NULL;
    }

    term->number = value;
    term->start  = t->start;
    term->size   = _r->chart->tokens[_at + n - 1u].start +
                   _r->chart->tokens[_at + n - 1u].size - t->start;
    *_taken      = n;

    return term;
}

/*
d_internal_desc_number_result
  A number read as the {number} slot reads one, from its first token to
_end: a value until a construction finds a noun agreeing with it, the third
person, singular for 1 and -1 and plural else; its digits grouped as they
were written ("1,234") or where they should have been.
*/
static struct dj_desc_result*
d_internal_desc_number_result(
    struct dj_internal_desc_reader*   _r,
    const struct dj_desc_term*        _term,
    size_t                            _end
)
{
    const struct dj_desc_language* language = _r->session->language;
    const struct dj_desc_token*   last = &_r->chart->tokens[_end - 1u];
    struct dj_desc_result*        result;
    int64_t                       integer;

    result = d_internal_desc_result(_r, _end, _term, 0,
                                    d_internal_desc_count_plural(_term));

    if (result == NULL)
    {
        return NULL;
    }

    if (d_desc_number_integer(&_term->number, &integer) != 0)
    {
        integer = D_INTERNAL_DESC_NONE;
    }

    // a value until a construction finds a noun agreeing with it
    d_internal_desc_tally_number(&result->values, &_term->number);
    result->features = D_DESC_VAL(language, PERSON, THIRD) |
                       ( ((integer == 1) || (integer == -1))
                             ? D_DESC_VAL(language, NUMBER, SG)
                             : D_DESC_VAL(language, NUMBER, PL) );

    if (_term->number.form != D_DESC_NUMBER_WORDS)
    {
        if (d_internal_desc_grouped(last->text, last->length,
                                    language->profile.group))
        {
            result->grouping = 2u;
        }
        else if ( (integer != D_INTERNAL_DESC_NONE) &&
                  ((integer >= 1000) || (integer <= -1000)) )
        {
            result->grouping = 1u;
        }
    }

    return result;
}

// the number at a token, read once a chart (d_desc_read_number's spot), as
// the {number} slot reads one, an ordinal among them
static struct dj_desc_result*
d_internal_desc_number_at(
    struct dj_internal_desc_reader*   _r,
    size_t                            _at
)
{
    const struct dj_desc_term*   term;
    size_t                       n;

    (void)d_desc_read_number(_r->session, _r->chart, _at, &term);

    if ( (_at >= _r->chart->count) || (_r->chart->spots[_at].number == NULL) )
    {
        return NULL;
    }

    term = _r->chart->spots[_at].number;
    n    = _r->chart->spots[_at].number_taken;

    return d_internal_desc_number_result(_r, term, _at + n);
}

// every number a sum reads, each a value
static void
d_internal_desc_sum_tally(
    struct dj_desc_tally*        _tally,
    const struct dj_desc_term*   _tree
)
{
    size_t i;

    if (_tree->kind == D_DESC_TERM_NUMBER)
    {
        d_internal_desc_tally_number(_tally, &_tree->number);

        return;
    }

    for (i = 1; (_tree->kind == D_DESC_TERM_LIST) && (i < _tree->count); ++i)
    {
        d_internal_desc_sum_tally(_tally, _tree->items[i]);
    }

    return;
}

/*
d_internal_desc_sum_at
  What a {number} slot reads at a token past a number (desc_calc.c): a sum,
(calc TREE), read as a number is, the third person, singular where its value
is 1 or -1 and plural else, so that a noun it counts agrees with it ("pop 2
plus 1 numbers"); or a number with its sign word, read as any number is.
*/
static void
d_internal_desc_sum_at(
    struct dj_internal_desc_reader*    _r,
    size_t                             _at,
    struct dj_internal_desc_results*   _out
)
{
    const struct dj_desc_language*   language = _r->session->language;
    const struct dj_desc_term*       sum;
    struct dj_desc_result*           result;
    struct dj_desc_number            value;
    int64_t                          integer = D_INTERNAL_DESC_NONE;
    size_t                           end = _at;
    unsigned                         plural;

    sum = d_desc_calc_read(_r->session, _r->chart, _at, &end);

    if (sum == NULL)
    {
        return;
    }

    if (sum->kind == D_DESC_TERM_NUMBER)
    {
        result = d_internal_desc_number_result(_r, sum, end);
    }
    else
    {
        plural = ( (d_desc_calc_value(_r->session, sum, &value) ==
                    D_DESC_CALC_EXACT) &&
                   (d_desc_number_integer(&value, &integer) == 0) &&
                   ( (integer == 1) || (integer == -1) ) ) ? 0u : 1u;

        result = d_internal_desc_result(_r, end, sum, 0, plural);

        if (result != NULL)
        {
            d_internal_desc_sum_tally(&result->values, sum->items[1]);
            result->features = D_DESC_VAL(language, PERSON, THIRD) |
                               ( (plural == 0u)
                                     ? D_DESC_VAL(language, NUMBER, SG)
                                     : D_DESC_VAL(language, NUMBER, PL) );
        }
    }

    if (result != NULL)
    {
        d_internal_desc_add_result(_out, result);
    }

    return;
}

// 0 for singular features, 1 for plural, 2 for neither
static unsigned
d_internal_desc_plural_of(
    const struct dj_desc_language*   _language,
    dj_desc_features                 _features
)
{
    if (D_DESC_IS(_language, _features, NUMBER, PL))
    {
        return 1u;
    }

    return D_DESC_IS(_language, _features, NUMBER, SG) ? 0u : 2u;
}

/*
d_internal_desc_verb_want
  What a word slot wants of a form. A verb or an auxiliary that agrees and
says nothing of its tense or mood is the present indicative ("the stack
holds", "nous sommes"), which is what agreeing with a subject means of a
verb with no tense said.
*/
static dj_desc_features
d_internal_desc_verb_want(
    const struct dj_desc_language*   _language,
    unsigned                         _category,
    const struct dj_desc_elem*       _e
)
{
    dj_desc_features want = _e->want;

    if ( ( (_category == D_DESC_CATEGORY_VERB) ||
           (_category == D_DESC_CATEGORY_AUX) ) &&
         (_e->agree != 0u) )
    {
        if ((want & D_DESC_DIM(_language, TENSE)) == 0u)
        {
            want |= D_DESC_VAL(_language, TENSE, PRESENT);
        }

        if ((want & D_DESC_DIM(_language, MOOD)) == 0u)
        {
            want |= D_DESC_VAL(_language, MOOD, INDICATIVE);
        }
    }

    return want;
}

// a noun's plural, the form a new word's lemma is guessed from: the first of
// the language's noun forms that is plural (English's and French's 1,
// Latin's nominative plural)
static unsigned
d_internal_desc_plural_form(
    const struct dj_desc_language* _language
)
{
    const struct dj_desc_form_spec* spec;

    for (spec = _language->forms; (spec != NULL) && (spec->category != 0u);
         ++spec)
    {
        if ( (spec->category == D_DESC_CATEGORY_NOUN) &&
             D_DESC_IS(_language, spec->features, NUMBER, PL) )
        {
            return spec->form;
        }
    }

    return D_DESC_WORD_FORM_PLURAL;
}

/*
d_internal_desc_sense_term
  A word's term, in its sense, with its senses in other domains (L21 A):
its items, in pairs, each domain's name and its sense, as
d_desc_scope_meaning takes them. NULL when the scratch is spent.
*/
static const struct dj_desc_term*
d_internal_desc_sense_term(
    struct dj_internal_desc_reader*   _r,
    const struct dj_desc_lexeme*      _lexeme,
    size_t                            _at
)
{
    struct dj_desc_term*          term;
    struct dj_desc_term*          item;
    const struct dj_desc_term**   items;
    size_t                        n = 2u * (size_t)_lexeme->sense_count;
    size_t                        i;

    term = d_internal_desc_word_term(
               _r, d_internal_desc_sense_of(_lexeme->analysis.entry), 0, _at,
               _at + _lexeme->analysis.words);

    if ( (term == NULL) || (n == 0u) )
    {
        return term;
    }

    items = (const struct dj_desc_term**)d_desc_arena_get(
                _r->session->scratch, sizeof(*items) * n);

    for (i = 0; (items != NULL) && (i < n); ++i)
    {
        item = d_desc_term_new(_r->session->scratch, D_DESC_TERM_SYMBOL);

        if (item == NULL)
        {
            items = NULL;

            break;
        }

        item->symbol = _lexeme->senses[i];
        items[i]     = item;
    }

    if (items == NULL)
    {
        _r->chart->spent = 1;

        return NULL;
    }

    term->flags = (uint8_t)(term->flags | D_DESC_TERM_FLAG_SENSES);
    term->items = items;
    term->count = (uint16_t)n;

    return term;
}

/*
d_internal_desc_lexical
  What a slot of a word's category reads at a token: each lexeme of that
category in the form the slot asks for; and, for a slot that takes a word
no lexicon has, the token itself, marked new.
*/
static void
d_internal_desc_lexical(
    struct dj_internal_desc_reader*    _r,
    const struct dj_desc_elem*         _e,
    size_t                             _at,
    struct dj_internal_desc_results*   _out
)
{
    const struct dj_desc_spot*    spot;
    const struct dj_desc_token*   t = d_internal_desc_token(_r, _at);
    const struct dj_desc_entry*   entry;
    const struct dj_desc_term*    term;
    struct dj_desc_result*        result;
    unsigned                      category;
    unsigned                      form;
    unsigned                      plural;
    dj_desc_features              have;
    size_t                        i;
    size_t                        n;
    char                          lemma[128];
    const struct dj_desc_language* language = _r->session->language;

    category = d_internal_desc_take_category(_e->take);

    if ( (t == NULL) || (category == 0u) )
    {
        return;
    }

    spot = d_desc_spot(_r->session, _r->chart, _at);

    for (i = 0; i < spot->count; ++i)
    {
        entry = spot->lexemes[i].analysis.entry;
        form  = spot->lexemes[i].analysis.form;

        if (entry->category != category)
        {
            continue;
        }

        have = d_desc_form_features(_r->session->language, entry, form);

        if ( ( (_e->mode & D_DESC_MODE_BASE) &&
               (form != D_DESC_WORD_FORM_BASE) ) ||
             !d_desc_features_agree(language, have,
                                    d_internal_desc_verb_want(
                                          language, category, _e)) )
        {
            continue;
        }

        // a verb wanting nothing and agreeing with nothing is its lemma
        if ( (category == D_DESC_CATEGORY_VERB) && (_e->want == 0u) &&
             (_e->agree == 0u) && !(_e->mode & D_DESC_MODE_BASE) &&
             (form != D_DESC_WORD_FORM_BASE) )
        {
            continue;
        }

        // a verb's other forms, a participle or a gerund, only when wanted
        if ( (category == D_DESC_CATEGORY_VERB) &&
             ((have & D_DESC_DIM(language, VERBFORM)) !=
              (_e->want & D_DESC_DIM(language, VERBFORM))) )
        {
            continue;
        }

        if (category == D_DESC_CATEGORY_NAME)
        {
            const struct dj_desc_term* items[2];

            items[0] = d_internal_desc_word_term(_r, "name", 0, _at,
                                                 _at + 1u);
            items[1] = d_internal_desc_sense_term(_r, &spot->lexemes[i],
                                                  _at);

            if ( (items[0] == NULL) || (items[1] == NULL) )
            {
                return;
            }

            term = d_internal_desc_list_term(_r, items, 2, NULL);
        }
        else
        {
            term = d_internal_desc_sense_term(_r, &spot->lexemes[i], _at);
        }

        if (category == D_DESC_CATEGORY_VERB)
        {
            // English's base, which says no number, counts as a plural's
            plural = (d_internal_desc_plural_of(language, have) == 0u)
                         ? 0u : 1u;
        }
        else if (category == D_DESC_CATEGORY_NOUN)
        {
            plural = (d_internal_desc_plural_of(language, have) == 1u)
                         ? 1u : 0u;
        }
        else
        {
            plural = 2u;
        }

        result = d_internal_desc_result(_r, _at +
                                        spot->lexemes[i].analysis.words,
                                        term, 0, plural);

        if (result == NULL)
        {
            return;
        }

        // a noun or a name is the third person
        result->entry    = entry;
        result->form     = (uint8_t)form;
        result->features = ( (category == D_DESC_CATEGORY_NOUN) ||
                             (category == D_DESC_CATEGORY_NAME) )
                               ? d_desc_features_merge(
                                     language, have,
                                     D_DESC_VAL(language, PERSON, THIRD))
                               : have;

        d_internal_desc_add_result(_out, result);
    }

    // a word no lexicon has in this category: a new noun, or a new name
    if ( !(_e->mode & D_DESC_MODE_NEW) ||
         ( (category != D_DESC_CATEGORY_NOUN) &&
           (category != D_DESC_CATEGORY_NAME) ) ||
         (t->kind != D_DESC_TOKEN_WORD) ||
         d_internal_desc_has(spot, category, 1) ||
         d_internal_desc_function_at(spot) ||
         (d_desc_letter_at(t->text, strlen(t->text), 0) == 0u) )
    {
        return;
    }

    // (name WORD), WORD new: what a name slot reads, of a word not yet one;
    // a name is one word, and the third person singular
    if (category == D_DESC_CATEGORY_NAME)
    {
        const struct dj_desc_term* items[2];

        items[0] = d_internal_desc_word_term(_r, "name", 0, _at, _at + 1u);
        items[1] = d_internal_desc_word_term(_r, t->text,
                                             D_DESC_TERM_FLAG_NEW, _at,
                                             _at + 1u);

        if ( (items[0] == NULL) || (items[1] == NULL) )
        {
            return;
        }

        term   = d_internal_desc_list_term(_r, items, 2, NULL);
        result = (term != NULL) ? d_internal_desc_result(_r, _at + 1u, term,
                                                         1, 0)
                                : NULL;

        if (result != NULL)
        {
            result->features = D_DESC_VAL(language, NUMBER, SG) |
                               D_DESC_VAL(language, PERSON, THIRD);
            d_internal_desc_add_result(_out, result);
        }

        return;
    }

    if (!(_e->mode & D_DESC_MODE_PLURAL))
    {
        term   = d_internal_desc_word_term(_r, t->text,
                                           D_DESC_TERM_FLAG_NEW, _at,
                                           _at + 1u);
        result = d_internal_desc_result(_r, _at + 1u, term, 1, 0);

        if (result != NULL)
        {
            result->features = D_DESC_VAL(language, NUMBER, SG) |
                               D_DESC_VAL(language, PERSON, THIRD);
            d_internal_desc_add_result(_out, result);
        }
    }

    if (!(_e->mode & D_DESC_MODE_SINGULAR))
    {
        n = d_desc_lemma(language, t->text, t->length,
                         D_DESC_CATEGORY_NOUN,
                         d_internal_desc_plural_form(language), lemma,
                         sizeof(lemma));

        if ( (n != 0u) && (n < sizeof(lemma)) )
        {
            term   = d_internal_desc_word_term(_r, lemma,
                                               D_DESC_TERM_FLAG_NEW, _at,
                                               _at + 1u);
            result = d_internal_desc_result(_r, _at + 1u, term, 1, 1);

            if (result != NULL)
            {
                result->features = D_DESC_VAL(language, NUMBER, PL) |
                                   D_DESC_VAL(language, PERSON, THIRD);
                d_internal_desc_add_result(_out, result);
            }
        }
    }

    return;
}

/*
d_internal_desc_slot
  What a slot reads at a token. A category's results are the chart's own,
shared, and are not changed here.
*/
static struct dj_desc_result*
d_internal_desc_slot(
    struct dj_internal_desc_reader*   _r,
    const struct dj_desc_elem*        _e,
    size_t                            _at
)
{
    struct dj_internal_desc_results   out = { NULL, NULL };
    const struct dj_desc_token*       t;
    struct dj_desc_result*            result;
    struct dj_desc_term*              term;

    if (_e->take & D_DESC_TAKE_CATEGORY)
    {
        return d_internal_desc_category(_r, _e->take & 0xFFu, _at);
    }

    t = d_internal_desc_token(_r, _at);

    if (t != NULL)
    {
        switch (_e->take)
        {
            case D_DESC_TAKE_NUMBER:
                result = d_internal_desc_number_at(_r, _at);

                if (result != NULL)
                {
                    d_internal_desc_add_result(&out, result);
                }

                d_internal_desc_sum_at(_r, _at, &out);
                break;

            case D_DESC_TAKE_TEXT:
            case D_DESC_TAKE_WORD:
                if ( ((_e->take == D_DESC_TAKE_TEXT) &&
                      (t->kind == D_DESC_TOKEN_TEXT)) ||
                     ((_e->take == D_DESC_TAKE_WORD) &&
                      (t->kind == D_DESC_TOKEN_WORD)) )
                {
                    term = d_desc_term_new(_r->session->scratch,
                                           (_e->take == D_DESC_TAKE_TEXT)
                                                 ? D_DESC_TERM_TEXT
                                                 : D_DESC_TERM_SYMBOL);

                    if (term == NULL)
                    {
                        _r->chart->spent = 1;
                        break;
                    }

                    term->symbol = t->symbol;
                    term->start  = t->start;
                    term->size   = t->size;
                    result = d_internal_desc_result(_r, _at + 1u, term, 0, 0);

                    if (result != NULL)
                    {
                        d_internal_desc_add_result(&out, result);
                    }
                }

                break;

            default:
                d_internal_desc_lexical(_r, _e, _at, &out);
                break;
        }
    }

    if (out.head == NULL)
    {
        d_internal_desc_expect(_r, _at,
                               d_internal_desc_slot_name(_r, _e->take), 0);
    }

    return out.head;
}


//==============================================================================
// 5.  ELEMENTS
//==============================================================================

/*
d_internal_desc_merge
  Adds what a result saw to a state. A result that fills a slot itself
(_slot) and is a bare number keeps its use open: a count it already is stays
one, and whether it is otherwise a value or a count is for the construction
to say when it is read whole (d_internal_desc_tally_slots).
*/
static void
d_internal_desc_merge(
    struct dj_internal_desc_state*   _state,
    const struct dj_desc_result*     _result,
    int                              _slot
)
{
    if (_result->serial > _state->serial)
    {
        _state->serial = _result->serial;
    }

    if (_result->grouping > _state->grouping)
    {
        _state->grouping = _result->grouping;
    }

    if ( !_slot || (_result->term->kind != D_DESC_TERM_NUMBER) )
    {
        d_internal_desc_tally_add(&_state->values, &_result->values);
    }

    d_internal_desc_tally_add(&_state->counts, &_result->counts);

    _state->penalty = (uint16_t)(_state->penalty + _result->penalty);

    return;
}

// records that what was read agrees with a slot
static void
d_internal_desc_agreement(
    const struct dj_desc_language* _language,
    struct dj_internal_desc_state*   _s,
    const struct dj_desc_elem*       _e,
    unsigned                         _plural,
    dj_desc_features                 _features,
    const struct dj_desc_entry*      _entry,
    unsigned                         _form
)
{
    if (_s->agrees >= D_INTERNAL_DESC_AGREES)
    {
        return;
    }

    _s->agree_slot[_s->agrees]     = (uint8_t)(_e->agree - 1u);
    _s->agree_seen[_s->agrees]     = (uint8_t)_plural;
    _s->agree_features[_s->agrees] = _features;
    _s->agree_entry[_s->agrees]    = _entry;
    _s->agree_form[_s->agrees]     = (uint8_t)_form;
    _s->agree_want[_s->agrees]     = (_entry != NULL)
                                         ? d_internal_desc_verb_want(
                                               _language, _entry->category,
                                               _e)
                                         : _e->want;
    ++_s->agrees;

    return;
}

// whether a slot takes what was read: a category's reading must be what the
// slot wants ({SUBJ.nom})
static int
d_internal_desc_takes(
    const struct dj_internal_desc_reader*   _r,
    const struct dj_desc_elem*              _e,
    const struct dj_desc_result*            _result
)
{
    return !(_e->take & D_DESC_TAKE_CATEGORY) ||
           d_desc_features_agree(_r->session->language, _result->features,
                                 _e->want);
}

// a slot filled in a way of reading, in place
static void
d_internal_desc_fill_in(
    struct dj_internal_desc_reader*   _r,
    struct dj_internal_desc_state*    _s,
    const struct dj_desc_elem*        _e,
    const struct dj_desc_result*      _result
)
{
    _s->slot[_e->slot]     = _result->term;
    _s->trace[_e->slot]    = _result->trace;
    _s->plural[_e->slot]   = _result->plural;
    _s->counted[_e->slot]  = (uint8_t)(_result->counts.forms != 0u);
    _s->features[_e->slot] = d_desc_features_merge(_r->session->language,
                                                   _result->features,
                                                   _e->want);
    _s->pos                = _result->end;
    d_internal_desc_merge(_s, _result, 1);

    if (_e->agree != 0u)
    {
        d_internal_desc_agreement(_r->session->language, _s, _e,
                                  _result->plural, _result->features,
                                  _result->entry, _result->form);
    }

    return;
}

// a way of reading on from a slot filled, or NULL when the slot refuses
// what was read or the scratch is spent
static struct dj_internal_desc_state*
d_internal_desc_fill_slot(
    struct dj_internal_desc_reader*        _r,
    const struct dj_internal_desc_state*   _from,
    const struct dj_desc_elem*             _e,
    const struct dj_desc_result*           _result
)
{
    struct dj_internal_desc_state* s;

    if (!d_internal_desc_takes(_r, _e, _result))
    {
        return NULL;
    }

    s = d_internal_desc_copy_state(_r, _from);

    if (s != NULL)
    {
        d_internal_desc_fill_in(_r, s, _e, _result);
    }

    return s;
}

/*
d_internal_desc_list
  Items joined by a separator and a conjunction - "3, 8 and 13", with or
without the comma before the conjunction (the serial comma, which the
result records) - or, for a join, by the separator alone.
*/
static struct dj_desc_result*
d_internal_desc_list(
    struct dj_internal_desc_reader*   _r,
    const struct dj_desc_elem*        _e,
    size_t                            _at
)
{
    struct dj_internal_desc_results out = { NULL, NULL };
    struct dj_internal_desc_results frontier = { NULL, NULL };
    struct dj_internal_desc_results   next;
    struct dj_desc_elem               item = *_e;
    const struct dj_desc_result*      first;
    const struct dj_desc_result*      more;
    struct dj_desc_result*            f;
    struct dj_desc_result*            g;
    const struct dj_desc_token*       t;
    const struct dj_desc_token*       u;
    int                               join = (_e->symbol == _e->separator);
    size_t                            round;
    size_t                            p;
    unsigned                          serial;
    unsigned                          extra;
    unsigned                          step;

    item.type  = D_DESC_ELEM_SLOT;
    item.agree = 0;

    // each partial list is a result whose term holds its items so far
    for (first = d_internal_desc_slot(_r, &item, _at); first != NULL;
         first = first->next)
    {
        f = d_internal_desc_result(_r, first->end,
                                   d_internal_desc_list_term(_r, NULL, 0,
                                                             first->term),
                                     first->penalty, 0);

        if (f == NULL)
        {
            return out.head;
        }

        f->values       = first->values;
        f->counts       = first->counts;
        f->grouping     = first->grouping;
        f->trace        = d_internal_desc_trace(_r, D_DESC_TRACE_LIST, 0, 0,
                                                &first->trace, 1, _at,
                                                first->end);
        d_internal_desc_add_result(&frontier, f);
    }

    for (round = 0; (round < D_INTERNAL_DESC_ROUNDS) &&
                    (frontier.head != NULL); ++round)
    {
        next.head = NULL;
        next.tail = NULL;

        for (f = frontier.head; f != NULL; f = f->next)
        {
            p = f->end;

            if ( (_e->mode & D_DESC_MODE_ONE) && (f->term->count == 1u) )
            {
                g = d_internal_desc_result(_r, f->end, f->term, f->penalty,
                                           0);

                if (g != NULL)
                {
                    *g = *f;
                    g->next = NULL;
                    d_internal_desc_add_result(&out, g);
                }
            }

            t = d_internal_desc_token(_r, p);
            u = d_internal_desc_token(_r, p + 1u);

            for (step = 0; step < 3u; ++step)
            {
                // 0: the conjunction, an item, the end
                // 1: a separator, the conjunction, an item, the end
                // 2: a separator, an item, and more to come
                if ( (step == 0u) &&
                     ((t == NULL) || (t->symbol != _e->symbol) || join) )
                {
                    continue;
                }

                if ( (step == 1u) &&
                     ( join || (t == NULL) || (u == NULL) ||
                       (t->symbol != _e->separator) ||
                       (u->symbol != _e->symbol) ) )
                {
                    continue;
                }

                if ( (step == 2u) &&
                     ((t == NULL) || (t->symbol != _e->separator)) )
                {
                    continue;
                }

                for (more = d_internal_desc_slot(
                                _r, &item, p + ((step == 1u) ? 2u : 1u));
                     more != NULL; more = more->next)
                {
                    serial = 0;
                    extra  = 0;

                    if ( (step == 0u) && (f->term->count >= 2u) )
                    {
                        serial = 1;
                    }
                    else if (step == 1u)
                    {
                        serial = (f->term->count >= 2u) ? 2u : 0u;
                        extra  = (f->term->count < 2u) ? 1u : 0u;
                    }

                    g = d_internal_desc_result(
                            _r, more->end,
                            d_internal_desc_list_term(_r, f->term->items,
                                                      f->term->count,
                                                      more->term),
                            f->penalty + more->penalty + extra, 0);

                    if (g == NULL)
                    {
                        return out.head;
                    }

                    g->values       = f->values;
                    g->counts       = f->counts;
                    d_internal_desc_tally_add(&g->values, &more->values);
                    d_internal_desc_tally_add(&g->counts, &more->counts);
                    g->grouping     = (f->grouping > more->grouping)
                                          ? f->grouping : more->grouping;
                    g->serial       = (uint8_t)((serial > f->serial)
                                                    ? serial : f->serial);
                    {
                        const struct dj_desc_trace* kids[2];

                        kids[0]  = f->trace;
                        kids[1]  = more->trace;
                        g->trace = d_internal_desc_trace(_r,
                                                         D_DESC_TRACE_LIST,
                                                         0, 0, kids, 2, _at,
                                                         more->end);
                    }

                    if ( join || (step != 2u) )
                    {
                        struct dj_desc_result* done;

                        done = d_internal_desc_result(_r, g->end, g->term,
                                                      g->penalty, 0);

                        if (done == NULL)
                        {
                            return out.head;
                        }

                        *done      = *g;
                        done->next = NULL;
                        d_internal_desc_add_result(&out, done);
                    }

                    if ( (step == 2u) || join )
                    {
                        d_internal_desc_add_result(&next, g);
                    }
                }
            }
        }

        frontier = next;
    }

    return out.head;
}

static void d_internal_desc_sequence(
    struct dj_internal_desc_reader*        _r,
    const struct dj_desc_construction*     _x,
    size_t                                 _lo,
    size_t                                 _hi,
    struct dj_internal_desc_states*        _states);

/*
d_internal_desc_lemma_wanted
  The word a {=lemma} slot wanted where nothing read: the form agreement asks
for, as the writer would choose it ("est" after "la pile", not "être"), or
the lemma when the lexicon has none of it; a function word's class (*_word
0) for a determiner, a preposition or a conjunction.
*/
static dj_desc_features
d_internal_desc_lemma_wanted(
    struct dj_internal_desc_reader*        _r,
    const struct dj_internal_desc_state*   _s,
    const struct dj_desc_elem*             _e,
    int*                                   _word
)
{
    const struct dj_desc_lexicon*   lexicon = NULL;
    const struct dj_desc_entry*     entry;
    dj_desc_features                want;
    char                            text[64];
    size_t                          size;

    entry = d_desc_find_word(_r->session,
                             d_desc_symbol_text(_r->session, _e->symbol),
                             0u, &lexicon);

    *_word = 1;

    if (entry == NULL)
    {
        return _e->symbol;
    }

    // "le", "la", "les": a determiner, whichever agreement wanted
    if (d_internal_desc_class(_r, entry->category) != 0u)
    {
        *_word = 0;

        return d_internal_desc_class(_r, entry->category);
    }

    want = d_internal_desc_verb_want(_r->session->language,
                                     entry->category, _e);

    if ( (_e->agree != 0u) && (_e->agree <= D_CFG_DESC_SLOTS) )
    {
        want = d_desc_features_merge(_r->session->language, want,
                                     _s->features[_e->agree - 1u]);
    }

    size = d_desc_entry_form(_r->session->language, entry,
                             d_desc_form_choose(_r->session->language,
                                                entry, want),
                               text, sizeof(text));

    return ( (size == 0u) || (size >= sizeof(text)) )
               ? _e->symbol
               : d_desc_symbol(_r->session, text, size);
}

/*
d_internal_desc_lemma
  A {=lemma} element: a word whose entry has that lemma or sense, in a form
that agrees with what the element wants; one way on for each entry that
reads so, and its agreement recorded.
*/
static void
d_internal_desc_lemma(
    struct dj_internal_desc_reader*   _r,
    const struct dj_desc_elem*        _e,
    struct dj_internal_desc_state*    _s,
    struct dj_internal_desc_states*   _out
)
{
    const struct dj_desc_token*      t = d_internal_desc_token(_r, _s->pos);
    const struct dj_desc_spot*       spot;
    const struct dj_desc_entry*      entry;
    const struct dj_desc_entry*      taken[8];
    struct dj_internal_desc_state*   c;
    const char*                      lemma;
    dj_desc_features                 have;
    dj_desc_features                 wanted;
    unsigned                         form;
    int                              word;
    size_t                           taken_count = 0;
    size_t                           i;
    size_t                           k;

    if (t == NULL)
    {
        wanted = d_internal_desc_lemma_wanted(_r, _s, _e, &word);
        d_internal_desc_expect(_r, _s->pos, wanted, word);

        return;
    }

    lemma = d_desc_symbol_text(_r->session, _e->symbol);
    spot  = d_desc_spot(_r->session, _r->chart, _s->pos);

    for (i = 0; i < spot->count; ++i)
    {
        entry = spot->lexemes[i].analysis.entry;
        form  = spot->lexemes[i].analysis.form;
        have  = d_desc_form_features(_r->session->language, entry, form);

        if ( ( (strcmp(entry->lemma, lemma) != 0) &&
               ( (entry->sense == NULL) ||
                 (strcmp(entry->sense, lemma) != 0) ) ) ||
             !d_desc_features_agree(_r->session->language, have,
                                    _e->want) )
        {
            continue;
        }

        for (k = 0; (k < taken_count) && (taken[k] != entry); ++k)
        {
        }

        if (k < taken_count)
        {
            continue;
        }

        if (taken_count < sizeof(taken) / sizeof(taken[0]))
        {
            taken[taken_count++] = entry;
        }

        c = d_internal_desc_copy_state(_r, _s);

        if (c == NULL)
        {
            return;
        }

        c->pos    = (uint16_t)(_s->pos + spot->lexemes[i].analysis.words);
        c->lemmas = d_desc_features_merge(_r->session->language, c->lemmas,
                                          have);

        if (_e->agree != 0u)
        {
            d_internal_desc_agreement(_r->session->language, c, _e,
                                      d_internal_desc_plural_of(
                                            _r->session->language, have),
                                        have, entry, form);
        }

        d_internal_desc_add_state(_out, c);
    }

    if (taken_count == 0u)
    {
        wanted = d_internal_desc_lemma_wanted(_r, _s, _e, &word);
        d_internal_desc_expect(_r, _s->pos, wanted, word);
    }

    return;
}

/*
d_internal_desc_step
  One element: the ways read before it become the ways read after it.
*/
static void
d_internal_desc_step(
    struct dj_internal_desc_reader*      _r,
    const struct dj_desc_construction*   _x,
    const struct dj_desc_elem*           _e,
    struct dj_internal_desc_states*      _states
)
{
    const struct dj_desc_grammar*    g = &_r->session->grammar;
    struct dj_internal_desc_states   out = { NULL, NULL };
    struct dj_internal_desc_states sub;
    struct dj_internal_desc_states frontier;
    struct dj_internal_desc_states next;
    struct dj_internal_desc_state* s;
    struct dj_internal_desc_state* c;
    struct dj_internal_desc_state* rest;
    struct dj_internal_desc_state*   following;
    const struct dj_desc_token*      t;
    const struct dj_desc_result*     r;
    size_t                           lo;
    size_t                           i;
    size_t                           round;
    unsigned                         alternative;
    int                              seen;

    for (s = _states->head; s != NULL; s = rest)
    {
        rest = s->next;
        t    = d_internal_desc_token(_r, s->pos);

        switch (_e->type)
        {
            case D_DESC_ELEM_LIT:
            case D_DESC_ELEM_ART:
                if ( (t != NULL) &&
                     ( ((_e->type == D_DESC_ELEM_LIT) &&
                        (t->symbol == _e->symbol)) ||
                       ((_e->type == D_DESC_ELEM_ART) &&
                        ( (strcmp(t->text, "a") == 0) ||
                          (strcmp(t->text, "an") == 0) )) ) )
                {
                    ++s->pos;
                    d_internal_desc_add_state(&out, s);
                }
                else
                {
                    d_internal_desc_expect(
                        _r, s->pos, (_e->type == D_DESC_ELEM_ART)
                                        ? d_desc_symbol(_r->session, "a", 1)
                                        : _e->symbol, 1);
                }

                break;

            case D_DESC_ELEM_AGREE:
                seen = -1;

                if ( (t != NULL) && (t->symbol == _e->symbol) )
                {
                    seen = 0;
                }
                else if ( (t != NULL) && (t->symbol == _e->separator) )
                {
                    seen = 1;
                }

                if (seen < 0)
                {
                    d_internal_desc_expect(_r, s->pos, _e->symbol, 1);
                    d_internal_desc_expect(_r, s->pos, _e->separator, 1);

                    break;
                }

                ++s->pos;
                d_internal_desc_agreement(
                    _r->session->language, s, _e, (unsigned)seen,
                    (seen != 0) ? D_DESC_VAL(_r->session->language, NUMBER,
                                             PL)
                                : D_DESC_VAL(_r->session->language, NUMBER,
                                             SG),
                    NULL, 0u);
                d_internal_desc_add_state(&out, s);

                break;

            case D_DESC_ELEM_LEMMA:
                d_internal_desc_lemma(_r, _e, s, &out);

                break;

            case D_DESC_ELEM_SLOT:
                for (r = d_internal_desc_slot(_r, _e, s->pos); r != NULL;
                     r = r->next)
                {
                    c = d_internal_desc_fill_slot(_r, s, _e, r);

                    if (c != NULL)
                    {
                        d_internal_desc_add_state(&out, c);
                    }
                }

                break;

            case D_DESC_ELEM_LIST:
                for (r = d_internal_desc_list(_r, _e, s->pos); r != NULL;
                     r = r->next)
                {
                    c = d_internal_desc_fill_slot(_r, s, _e, r);

                    if (c != NULL)
                    {
                        d_internal_desc_add_state(&out, c);
                    }
                }

                break;

            case D_DESC_ELEM_MANY:
                // none, then one more at a time
                s->slot[_e->slot]  = d_internal_desc_list_term(_r, NULL, 0,
                                                               NULL);
                s->trace[_e->slot] = d_internal_desc_trace(_r,
                                                           D_DESC_TRACE_RUN,
                                                           0, 0, NULL, 0,
                                                           s->pos, s->pos);
                frontier.head = NULL;
                frontier.tail = NULL;
                c = d_internal_desc_copy_state(_r, s);

                if (c == NULL)
                {
                    break;
                }

                d_internal_desc_add_state(&frontier, s);
                d_internal_desc_add_state(&out, c);

                for (round = 0; (round < D_INTERNAL_DESC_ROUNDS) &&
                                (frontier.head != NULL); ++round)
                {
                    struct dj_desc_elem item = *_e;

                    item.type = D_DESC_ELEM_SLOT;
                    next.head = NULL;
                    next.tail = NULL;

                    for (c = frontier.head; c != NULL; c = c->next)
                    {
                        for (r = d_internal_desc_slot(_r, &item, c->pos);
                             r != NULL; r = r->next)
                        {
                            struct dj_internal_desc_state*   m;
                            const struct dj_desc_trace*      kids[2];

                            m = d_internal_desc_copy_state(_r, c);

                            if (m == NULL)
                            {
                                break;
                            }

                            m->slot[_e->slot] = d_internal_desc_list_term(
                                _r, c->slot[_e->slot]->items,
                                c->slot[_e->slot]->count, r->term);
                            kids[0] = c->trace[_e->slot];
                            kids[1] = r->trace;
                            m->trace[_e->slot] = d_internal_desc_trace(
                                _r, D_DESC_TRACE_RUN, 0, 0, kids, 2,
                                (kids[0] != NULL) ? kids[0]->start : c->pos,
                                r->end);
                            m->pos = r->end;
                            d_internal_desc_merge(m, r, 0);
                            d_internal_desc_add_state(&next, m);
                        }
                    }

                    for (c = next.head; c != NULL; c = c->next)
                    {
                        struct dj_internal_desc_state* kept;

                        kept = d_internal_desc_copy_state(_r, c);

                        if (kept != NULL)
                        {
                            d_internal_desc_add_state(&out, kept);
                        }
                    }

                    frontier = next;
                }

                break;

            case D_DESC_ELEM_OPT:
                // left out, or said
                c = d_internal_desc_copy_state(_r, s);

                if (c == NULL)
                {
                    break;
                }

                c->choices |= (uint32_t)1u << _e->bit;
                sub.head = c;
                sub.tail = c;
                d_internal_desc_sequence(_r, _x, _e->lo, _e->hi, &sub);
                d_internal_desc_add_state(&out, s);

                for (c = sub.head; c != NULL; c = following)
                {
                    following = c->next;
                    d_internal_desc_add_state(&out, c);
                }

                break;

            case D_DESC_ELEM_ALT:
                for (lo = _e->lo, alternative = 0, i = _e->lo; i <= _e->hi;
                     ++i)
                {
                    if ( (i < _e->hi) &&
                         !( (g->elems[i].type == D_DESC_ELEM_LIT) &&
                            (g->elems[i].symbol == 0u) ) )
                    {
                        continue;
                    }

                    c = d_internal_desc_copy_state(_r, s);

                    if (c == NULL)
                    {
                        break;
                    }

                    c->choices |= (uint32_t)alternative << _e->bit;
                    sub.head = c;
                    sub.tail = c;
                    d_internal_desc_sequence(_r, _x, lo, i, &sub);

                    for (c = sub.head; c != NULL; c = following)
                    {
                        following = c->next;
                        d_internal_desc_add_state(&out, c);
                    }

                    lo = i + 1u;
                    ++alternative;
                }

                break;

            default:
                break;
        }
    }

    *_states = out;

    return;
}

static void
d_internal_desc_sequence(
    struct dj_internal_desc_reader*      _r,
    const struct dj_desc_construction*   _x,
    size_t                               _lo,
    size_t                               _hi,
    struct dj_internal_desc_states*      _states
)
{
    const struct dj_desc_grammar*   g = &_r->session->grammar;
    const struct dj_desc_elem*      e;
    size_t                          i;

    for (i = _lo; (i < _hi) && (_states->head != NULL); ++i)
    {
        e = &g->elems[i];
        d_internal_desc_step(_r, _x, e, _states);

        if ( (e->type == D_DESC_ELEM_OPT) || (e->type == D_DESC_ELEM_ALT) )
        {
            i = (size_t)e->hi - 1u;
        }
    }

    return;
}


//==============================================================================
// 6.  CATEGORIES
//==============================================================================

// whether a construction's slot takes a number itself
static int
d_internal_desc_takes_number(
    const struct dj_internal_desc_reader*   _r,
    const struct dj_desc_construction*      _x,
    unsigned                                _slot
)
{
    const struct dj_desc_grammar*   g = &_r->session->grammar;
    size_t                          i;

    for (i = _x->lo; i < _x->hi; ++i)
    {
        if ( (g->elems[i].type == D_DESC_ELEM_SLOT) &&
             (g->elems[i].slot == _slot) )
        {
            return (g->elems[i].take == D_DESC_TAKE_NUMBER);
        }
    }

    return 0;
}

/*
d_internal_desc_disagrees
  Whether what was read disagrees with the slot it agrees with. A word does
when it is not the form writing would choose for the features its slot
wants and the slot agreed with has, unless it is spelled as that form is
("les" is both genders' plural); anything else, when its number or its
features are not the other's.
*/
static int
d_internal_desc_disagrees(
    const struct dj_internal_desc_reader*   _r,
    const struct dj_internal_desc_state*    _s,
    size_t                                  _k
)
{
    const struct dj_desc_language*   language = _r->session->language;
    const struct dj_desc_entry*      entry    = _s->agree_entry[_k];
    unsigned                         slot     = _s->agree_slot[_k];
    unsigned                         want     = _s->plural[slot];
    dj_desc_features                 target   = _s->features[slot];
    unsigned                         chosen;
    char                             read_as[128];
    char                             written[128];

    if (entry != NULL)
    {
        chosen = d_desc_form_choose(language, entry,
                                    d_desc_features_merge(
                                          language, _s->agree_want[_k],
                                          target));

        if (chosen == _s->agree_form[_k])
        {
            return 0;
        }

        (void)d_desc_entry_form(language, entry, _s->agree_form[_k],
                                read_as, sizeof(read_as));
        (void)d_desc_entry_form(language, entry, chosen, written,
                                sizeof(written));

        return (strcmp(read_as, written) != 0);
    }

    return ( ( (want != 2u) && (_s->agree_seen[_k] != 2u) &&
               (want != _s->agree_seen[_k]) ) ||
             !d_desc_features_agree(language, _s->agree_features[_k],
                                    target) );
}

/*
d_internal_desc_tally_slots
  The numbers a construction read bare, each one tallied by its use: a count
when a later slot agrees with it ("{number} {noun@1}": "two numbers"), a
value otherwise ("push 3"), unless a smaller construction already made it a
count. A bare number passed up is decided again by each construction it
fills, which only a count survives.
*/
static void
d_internal_desc_tally_slots(
    const struct dj_desc_construction*     _x,
    const struct dj_internal_desc_state*   _s,
    struct dj_desc_result*                 _result
)
{
    size_t i;
    size_t k;

    for (i = 0; i < _x->slots; ++i)
    {
        if ( (_s->slot[i] == NULL) ||
             (_s->slot[i]->kind != D_DESC_TERM_NUMBER) )
        {
            continue;
        }

        for (k = 0; (k < _s->agrees) && (_s->agree_slot[k] != i); ++k)
        {
        }

        if (k < _s->agrees)
        {
            d_internal_desc_tally_number(&_result->counts,
                                         &_s->slot[i]->number);
        }
        else if (!_s->counted[i])
        {
            d_internal_desc_tally_number(&_result->values,
                                         &_s->slot[i]->number);
        }
    }

    return;
}

/*
d_internal_desc_complete
  What a construction read whole means, from one way of reading it: its
meaning with the slots filled (a list made new carries the span it read,
_at to the way's token); its features - its lead slot's, else its lemma
words', a number read as a thing one, and where they say no number the
meaning's; its number, where the features say one; and what it adds to the
penalty of what filled it, its own cost and 2 for each agreement not kept.
-1 when no meaning is made.
*/
static int
d_internal_desc_complete(
    struct dj_internal_desc_reader*        _r,
    const struct dj_desc_construction*     _x,
    const struct dj_internal_desc_state*   _s,
    size_t                                 _at,
    const struct dj_desc_term**            _term,
    dj_desc_features*                      _features,
    unsigned*                              _plural,
    unsigned*                              _added
)
{
    const struct dj_desc_language*   language = _r->session->language;
    struct dj_desc_term*             made;
    dj_desc_features                 features;
    unsigned                         plural;
    size_t                           k;

    // every agreement against the slot it agrees with
    *_added = _x->cost;

    for (k = 0; k < _s->agrees; ++k)
    {
        if (d_internal_desc_disagrees(_r, _s, k))
        {
            *_added += 2u;
        }
    }

    if (_x->meaning->kind == D_DESC_TERM_LIST)
    {
        made = d_internal_desc_fill_list(_r, _x->meaning, _s->slot);

        // a term made here carries the span it read
        if ( (made != NULL) && (_s->pos > _at) )
        {
            made->start = _r->chart->tokens[_at].start;
            made->size  = _r->chart->tokens[_s->pos - 1u].start +
                          _r->chart->tokens[_s->pos - 1u].size -
                          _r->chart->tokens[_at].start;
        }

        *_term = made;
    }
    else
    {
        *_term = d_internal_desc_fill(_r, _x->meaning, _s->slot);
    }

    if (*_term == NULL)
    {
        return -1;
    }

    plural = d_desc_plural(_r->session, *_term);

    // its features are its lead slot's, else its lemma words'; and where
    // those say no number, the meaning's ("3, 8 and 13")
    features = (_x->lead < _x->slots) ? _s->features[_x->lead] : _s->lemmas;

    // a number read as a thing is one ("8 est sur la pile"); only a count,
    // a number its noun agrees with, says how many
    if ( (_x->lead < _x->slots) &&
         d_internal_desc_takes_number(_r, _x, _x->lead) )
    {
        features = D_DESC_VAL(language, NUMBER, SG) |
                   D_DESC_VAL(language, PERSON, THIRD);
    }

    if ( ((features & D_DESC_DIM(language, NUMBER)) == 0u) &&
         (plural != 2u) )
    {
        features = d_desc_features_merge(
                       language, features,
                       D_DESC_VAL(language, PERSON, THIRD) |
                       ( (plural == 1u) ? D_DESC_VAL(language, NUMBER, PL)
                                        : D_DESC_VAL(language, NUMBER, SG) ));
    }

    // its number, where its features say one: "vacui" is plural though
    // (adj empty) says nothing of it
    if (D_DESC_IS(language, features, NUMBER, PL))
    {
        plural = 1u;
    }
    else if (D_DESC_IS(language, features, NUMBER, SG))
    {
        plural = 0u;
    }

    *_features = features;
    *_plural   = plural;

    return 0;
}

/*
d_internal_desc_made
  The result a construction read whole makes: its meaning, penalty, number
and features (d_internal_desc_complete), what it saw - its serial comma,
its grouping, its numbers as values and as counts - and its trace. NULL
when the scratch is spent.
*/
static struct dj_desc_result*
d_internal_desc_made(
    struct dj_internal_desc_reader*        _r,
    const struct dj_desc_construction*     _x,
    const struct dj_internal_desc_state*   _s,
    size_t                                 _at,
    const struct dj_desc_term*             _term,
    dj_desc_features                       _features,
    unsigned                               _plural,
    unsigned                               _penalty
)
{
    struct dj_desc_result* result;

    result = d_internal_desc_result(_r, _s->pos, _term, _penalty, _plural);

    if (result == NULL)
    {
        return NULL;
    }

    result->serial   = _s->serial;
    result->grouping = _s->grouping;
    result->values   = _s->values;
    result->counts   = _s->counts;
    result->features = _features;
    d_internal_desc_tally_slots(_x, _s, result);
    result->trace    = d_internal_desc_trace(_r, D_DESC_TRACE_CONSTRUCTION,
                                             _x->name, _s->choices, _s->trace,
                                             _x->slots, _at, _s->pos);

    return result;
}

static struct dj_desc_result*
d_internal_desc_category(
    struct dj_internal_desc_reader*   _r,
    unsigned                          _category,
    size_t                            _at
)
{
    const struct dj_desc_grammar*        g = &_r->session->grammar;
    const struct dj_desc_construction*   x;
    struct dj_desc_memo*                 memo;
    struct dj_internal_desc_states       states;
    struct dj_internal_desc_results      out = { NULL, NULL };
    struct dj_internal_desc_state*       start;
    struct dj_internal_desc_state*       s;
    struct dj_desc_result*               result;
    struct dj_desc_result*               same;
    const struct dj_desc_term*           term;
    size_t                               i;
    unsigned                             penalty;
    unsigned                             added;
    unsigned                             plural;
    dj_desc_features                     features;

    memo = &_r->chart->memo[_category * (_r->chart->count + 1u) + _at];

    if (memo->state != 0u)
    {
        return memo->results;
    }

    memo->state = 1;

    for (i = 0; (i < g->count) && !_r->chart->spent; ++i)
    {
        x = &g->constructions[i];

        if ( (x->category != _category) || (x->use == D_DESC_USE_SAY) )
        {
            continue;
        }

        start = (struct dj_internal_desc_state*)d_desc_arena_get(
                    _r->session->scratch, sizeof(*start));

        if (start == NULL)
        {
            _r->chart->spent = 1;

            break;
        }

        start->pos          = (uint16_t)_at;
        d_internal_desc_tally_open(&start->values);
        d_internal_desc_tally_open(&start->counts);
        states.head = start;
        states.tail = start;
        d_internal_desc_sequence(_r, x, x->lo, x->hi, &states);

        for (s = states.head; s != NULL; s = s->next)
        {
            if (d_internal_desc_complete(_r, x, s, _at, &term, &features,
                                         &plural, &added) != 0)
            {
                continue;
            }

            penalty = (unsigned)s->penalty + added;

            // one reading of a term once - but a term read with other
            // features is another reading: "numeri" the nominative plural
            // and the vocative, each a different slot's
            for (same = out.head; same != NULL; same = same->next)
            {
                if ( (same->end == s->pos) && (same->features == features) &&
                     d_desc_term_equal(same->term, term) )
                {
                    break;
                }
            }

            if (same != NULL)
            {
                if (penalty < same->penalty)
                {
                    same->penalty = (uint16_t)penalty;
                }

                continue;
            }

            result = d_internal_desc_made(_r, x, s, _at, term, features,
                                          plural, penalty);

            if (result == NULL)
            {
                break;
            }

            d_internal_desc_add_result(&out, result);
        }
    }

    memo->results = out.head;
    memo->state   = 2;

    return out.head;
}


//==============================================================================
// 7.  THE CHART
//==============================================================================

int
d_desc_chart_open(
    struct dj_desc*               _session,
    struct dj_desc_chart*         _chart,
    const struct dj_desc_token*   _tokens,
    size_t                        _count
)
{
    memset(_chart, 0, sizeof(*_chart));
    _chart->tokens = _tokens;
    _chart->count  = _count;
    _chart->spots  = (struct dj_desc_spot*)d_desc_arena_get(
                         _session->scratch,
                         sizeof(*_chart->spots) * (_count + 1u));
    _chart->memo   = (struct dj_desc_memo*)d_desc_arena_get(
                         _session->scratch,
                         sizeof(*_chart->memo) * (_count + 1u) *
                         (_session->grammar.category_count + 1u));

    return ( (_chart->spots == NULL) || (_chart->memo == NULL) ) ? -1 : 0;
}

/*
d_desc_chart_read
  The readings of a category that span the whole sentence, as the chart
found them: equal meanings merged, each at its lowest penalty.
*/
struct dj_desc_result*
d_desc_chart_read(
    struct dj_desc*         _session,
    struct dj_desc_chart*   _chart,
    uint32_t                _category
)
{
    struct dj_internal_desc_reader    r;
    struct dj_internal_desc_results   out = { NULL, NULL };
    struct dj_desc_result*            result;
    struct dj_desc_result*            copy;

    r.session = _session;
    r.chart   = _chart;

    for (result = d_internal_desc_category(&r, _category, 0);
         result != NULL; result = result->next)
    {
        if (result->end != _chart->count)
        {
            d_internal_desc_expect(&r, result->end, 0, 0);

            continue;
        }

        copy = (struct dj_desc_result*)d_desc_arena_get(
                   _session->scratch, sizeof(*copy));

        if (copy == NULL)
        {
            _chart->spent = 1;

            break;
        }

        *copy = *result;
        d_internal_desc_add_result(&out, copy);
    }

    return out.head;
}


//==============================================================================
// 8.  THE READER, AS STEP 5'S PARSER SEES IT
//==============================================================================

struct dj_desc_result*
d_desc_read_slot(
    struct dj_desc*              _session,
    struct dj_desc_chart*        _chart,
    const struct dj_desc_elem*   _e,
    size_t                       _at
)
{
    struct dj_internal_desc_reader   r;
    struct dj_desc_result*           results;
    int                              quiet = _chart->quiet;

    if (_e->take & D_DESC_TAKE_CATEGORY)
    {
        return NULL;
    }

    r.session     = _session;
    r.chart       = _chart;
    _chart->quiet = 1;
    results       = d_internal_desc_slot(&r, _e, _at);
    _chart->quiet = quiet;

    return results;
}

size_t
d_desc_read_number(
    struct dj_desc*               _session,
    struct dj_desc_chart*         _chart,
    size_t                        _at,
    const struct dj_desc_term**   _out
)
{
    struct dj_internal_desc_reader   r;
    struct dj_desc_spot*             spot;
    size_t                           n = 0;

    *_out = NULL;

    if (_at >= _chart->count)
    {
        return 0u;
    }

    // read once a chart, as a sum asks again and again
    spot = &_chart->spots[_at];

    if (!spot->number_done)
    {
        r.session          = _session;
        r.chart            = _chart;
        spot->number_done  = 1u;
        spot->number       = d_internal_desc_number_term(&r, _at, &n);
        spot->number_taken = (uint16_t)n;
    }

    if ( (spot->number != NULL) && !spot->number->number.ordinal )
    {
        *_out = spot->number;

        return spot->number_taken;
    }

    return 0u;
}

size_t
d_desc_read_lemma(
    struct dj_desc*              _session,
    struct dj_desc_chart*        _chart,
    const struct dj_desc_elem*   _e,
    size_t                       _at,
    struct dj_desc_piece*        _out,
    size_t                       _capacity
)
{
    const struct dj_desc_spot*    spot;
    const struct dj_desc_entry*   entry;
    const char*                   lemma;
    dj_desc_features              have;
    unsigned                      form;
    size_t                        n = 0;
    size_t                        i;
    size_t                        k;

    if (_at >= _chart->count)
    {
        return 0;
    }

    lemma = d_desc_symbol_text(_session, _e->symbol);
    spot  = d_desc_spot(_session, _chart, _at);

    // as d_internal_desc_lemma: an entry with that lemma or sense, in a
    // form that agrees with what the element wants; its first such form
    for (i = 0; (i < spot->count) && (n < _capacity); ++i)
    {
        entry = spot->lexemes[i].analysis.entry;
        form  = spot->lexemes[i].analysis.form;
        have  = d_desc_form_features(_session->language, entry, form);

        if ( ( (strcmp(entry->lemma, lemma) != 0) &&
               ( (entry->sense == NULL) ||
                 (strcmp(entry->sense, lemma) != 0) ) ) ||
             !d_desc_features_agree(_session->language, have, _e->want) )
        {
            continue;
        }

        for (k = 0; (k < n) && (_out[k].entry != entry); ++k)
        {
        }

        if (k < n)
        {
            continue;
        }

        memset(&_out[n], 0, sizeof(_out[n]));
        _out[n].kind  = D_DESC_PIECE_LEMMA;
        _out[n].entry = entry;
        _out[n].form  = (uint8_t)form;
        _out[n].have  = have;
        _out[n].words = (uint8_t)spot->lexemes[i].analysis.words;
        _out[n].at    = (uint16_t)_at;
        ++n;
    }

    return n;
}

// the agreements a language's forms say, of any category: each form's
// person, number and gender, once each, up to _capacity; how many
static size_t
d_internal_desc_agreements(
    const struct dj_desc_language*   _language,
    dj_desc_features*                _out,
    size_t                           _capacity
)
{
    const struct dj_desc_form_spec*   spec;
    const dj_desc_features            mask =
        D_DESC_DIM(_language, PERSON) | D_DESC_DIM(_language, NUMBER) |
        D_DESC_DIM(_language, GENDER);
    dj_desc_features                  said;
    size_t                            n = 0;
    size_t                            k;

    for (spec = _language->forms; (spec != NULL) && (spec->category != 0u);
         ++spec)
    {
        said = spec->features & mask;

        for (k = 0; (k < n) && (_out[k] != said); ++k)
        {
        }

        if ( (said != 0u) && (k == n) && (n < _capacity) )
        {
            _out[n++] = said;
        }
    }

    return n;
}

/*
d_internal_desc_every_form
  What a {=lemma@N} element was expected to be where step 5's parser
stopped, where the parse's stacks cannot say what the element agrees with
(an agreeing word in a run or a list, a walk back past its bounds): every
form agreement could ask for - the form chosen for each person, number and
gender the language's forms say: "am", "is" and "are" for {=be.pres@1},
"has" and "have" for {=have@1} - each a word (DS9 C). Elsewhere
d_desc_read_expect_after names the one form from the stacks (DS9 A). A
lemma no lexicon has, or a function word's, is what
d_internal_desc_lemma_wanted says.
*/
static void
d_internal_desc_every_form(
    struct dj_internal_desc_reader*   _r,
    const struct dj_desc_elem*        _e,
    size_t                            _at
)
{
    const struct dj_desc_language*  language = _r->session->language;
    const struct dj_desc_lexicon*   lexicon = NULL;
    const struct dj_desc_entry*     entry;
    struct dj_internal_desc_state   none;
    dj_desc_features                agreement[16];
    dj_desc_features                want;
    char                            text[64];
    size_t                          n;
    size_t                          k;
    size_t                          size;
    int                             word;

    entry = d_desc_find_word(_r->session,
                             d_desc_symbol_text(_r->session, _e->symbol),
                             0u, &lexicon);
    n     = d_internal_desc_agreements(language, agreement, 16u);

    if ( (entry == NULL) || (n == 0u) ||
         (d_internal_desc_class(_r, entry->category) != 0u) )
    {
        memset(&none, 0, sizeof(none));
        want = d_internal_desc_lemma_wanted(_r, &none, _e, &word);
        d_internal_desc_expect(_r, _at, (uint32_t)want, word);

        return;
    }

    want = d_internal_desc_verb_want(language, entry->category, _e);

    for (k = 0; k < n; ++k)
    {
        size = d_desc_entry_form(
                   language, entry,
                   d_desc_form_choose(language, entry,
                                      d_desc_features_merge(language, want,
                                                            agreement[k])),
                   text, sizeof(text));

        if ( (size != 0u) && (size < sizeof(text)) )
        {
            d_internal_desc_expect(_r, _at,
                                   d_desc_symbol(_r->session, text, size), 1);
        }
    }

    return;
}

void
d_desc_read_expect(
    struct dj_desc*              _session,
    struct dj_desc_chart*        _chart,
    const struct dj_desc_elem*   _e,
    size_t                       _at
)
{
    struct dj_internal_desc_reader   r;
    struct dj_internal_desc_state    none;
    uint32_t                         wanted;
    int                              word;

    r.session = _session;
    r.chart   = _chart;
    memset(&none, 0, sizeof(none));

    switch (_e->type)
    {
        case D_DESC_ELEM_LIT:
            d_internal_desc_expect(&r, _at, _e->symbol, 1);
            break;

        case D_DESC_ELEM_ART:
            d_internal_desc_expect(&r, _at, d_desc_symbol(_session, "a", 1),
                                   1);
            break;

        case D_DESC_ELEM_SLOT:
            d_internal_desc_expect(&r, _at,
                                   d_internal_desc_slot_name(&r, _e->take),
                                   0);
            break;

        // a word that agrees: every form agreement could ask for, where
        // the parser's stacks cannot say which (d_desc_read_expect_after
        // says it from them, DS9 A)
        case D_DESC_ELEM_LEMMA:
            if (_e->agree != 0u)
            {
                d_internal_desc_every_form(&r, _e, _at);

                break;
            }

            wanted = (uint32_t)d_internal_desc_lemma_wanted(&r, &none, _e,
                                                            &word);
            d_internal_desc_expect(&r, _at, wanted, word);
            break;

        default:
            break;
    }

    return;
}

// the elements of a choice's alternative _n, [*_lo, *_hi)
static void
d_internal_desc_alternative(
    const struct dj_desc_grammar*   _g,
    const struct dj_desc_elem*      _e,
    unsigned                        _n,
    size_t*                         _lo,
    size_t*                         _hi
)
{
    size_t     i;
    unsigned   k = 0;

    for (*_lo = _e->lo, i = _e->lo; i <= _e->hi; ++i)
    {
        if ( (i < _e->hi) &&
             !( (_g->elems[i].type == D_DESC_ELEM_LIT) &&
                (_g->elems[i].symbol == 0u) ) )
        {
            continue;
        }

        if (k++ == _n)
        {
            *_hi = i;

            return;
        }

        *_lo = i + 1u;
    }

    *_lo = _e->hi;
    *_hi = _e->hi;

    return;
}

/*
d_internal_desc_replay
  A way of reading elements _lo to _hi made, in place, from the pieces step
5's parser read for them, one a piece, as d_internal_desc_step makes it from
what it finds: a word, an agreement's form and a lemma's word move on past
their tokens, where the parser read them (a filler it left out may come
before), and the last two record what they agree in; a slot or a list is
filled as d_internal_desc_fill_slot fills it; a run fills its slot with its
items; an optional said, and a choice, read their own pieces in turn, and
record the option taken. -1 when the reader would not read it so.
*/
// a word's, an agreement's or a lemma's piece in a way of reading: past its
// tokens, and what it agrees in recorded
static void
d_internal_desc_replay_word(
    struct dj_internal_desc_reader*   _r,
    const struct dj_desc_elem*        _e,
    const struct dj_desc_piece*       _p,
    struct dj_internal_desc_state*    _s
)
{
    const struct dj_desc_language* language = _r->session->language;

    if (_e->type == D_DESC_ELEM_AGREE)
    {
        _s->pos = (uint16_t)(_p->at + 1u);
        d_internal_desc_agreement(
            language, _s, _e, _p->said,
            (_p->said != 0u) ? D_DESC_VAL(language, NUMBER, PL)
                             : D_DESC_VAL(language, NUMBER, SG),
            NULL, 0u);

        return;
    }

    if (_e->type != D_DESC_ELEM_LEMMA)
    {
        _s->pos = (uint16_t)(_p->at + 1u);

        return;
    }

    _s->pos    = (uint16_t)(_p->at + _p->words);
    _s->lemmas = d_desc_features_merge(language, _s->lemmas, _p->have);

    if (_e->agree != 0u)
    {
        d_internal_desc_agreement(
            language, _s, _e, d_internal_desc_plural_of(language, _p->have),
            _p->have, _p->entry, _p->form);
    }

    return;
}

static int
d_internal_desc_replay(
    struct dj_internal_desc_reader*      _r,
    size_t                               _lo,
    size_t                               _hi,
    const struct dj_desc_piece* const*   _kids,
    size_t                               _count,
    struct dj_internal_desc_state*       _s
)
{
    const struct dj_desc_grammar*    g = &_r->session->grammar;
    const struct dj_desc_elem*       e;
    const struct dj_desc_piece*      p;
    const struct dj_desc_result*     read;
    size_t                           lo;
    size_t                           hi;
    size_t                           k = 0;
    size_t                           i;

    for (i = _lo; i < _hi; i = d_desc_piece_end(g, i), ++k)
    {
        e = &g->elems[i];
        p = (k < _count) ? _kids[k] : NULL;

        if (p == NULL)
        {
            return -1;
        }

        switch (e->type)
        {
            case D_DESC_ELEM_LIT:
            case D_DESC_ELEM_ART:
            case D_DESC_ELEM_AGREE:
            case D_DESC_ELEM_LEMMA:
                d_internal_desc_replay_word(_r, e, p, _s);
                break;

            // a category's reading of no words is read here, where it is
            case D_DESC_ELEM_SLOT:
            case D_DESC_ELEM_LIST:
                read = (p->kind == D_DESC_PIECE_EMPTY)
                           ? d_desc_read_empty(_r->session, _r->chart, p,
                                               _s->pos)
                           : p->result;

                if ( (read == NULL) || !d_internal_desc_takes(_r, e, read) )
                {
                    return -1;
                }

                d_internal_desc_fill_in(_r, _s, e, read);
                break;

            case D_DESC_ELEM_MANY:
                if (p->result == NULL)
                {
                    _s->slot[e->slot]  = d_internal_desc_list_term(_r, NULL,
                                                                   0, NULL);
                    _s->trace[e->slot] = d_internal_desc_trace(
                                             _r, D_DESC_TRACE_RUN, 0, 0, NULL,
                                             0, _s->pos, _s->pos);
                }
                else
                {
                    _s->slot[e->slot]  = p->result->term;
                    _s->trace[e->slot] = p->result->trace;
                    _s->pos            = p->result->end;
                    d_internal_desc_merge(_s, p->result, 0);
                }

                break;

            case D_DESC_ELEM_OPT:
                if (p->said != 0u)
                {
                    _s->choices |= (uint32_t)1u << e->bit;

                    if (d_internal_desc_replay(_r, e->lo, e->hi, p->kids,
                                               p->kid_count, _s) != 0)
                    {
                        return -1;
                    }
                }

                break;

            case D_DESC_ELEM_ALT:
                _s->choices |= (uint32_t)p->said << e->bit;
                d_internal_desc_alternative(g, e, p->said, &lo, &hi);

                if (d_internal_desc_replay(_r, lo, hi, p->kids, p->kid_count,
                                           _s) != 0)
                {
                    return -1;
                }

                break;

            default:
                return -1;
        }
    }

    return ( (k == _count) && !_r->chart->spent ) ? 0 : -1;
}

struct dj_desc_result*
d_desc_read_construction(
    struct dj_desc*                      _session,
    struct dj_desc_chart*                _chart,
    const struct dj_desc_construction*   _x,
    size_t                               _at,
    const struct dj_desc_piece* const*   _kids,
    size_t                               _count,
    unsigned*                            _cost
)
{
    struct dj_internal_desc_reader   r;
    struct dj_internal_desc_state    s;
    const struct dj_desc_term*       term;
    dj_desc_features                 features;
    unsigned                         plural;

    r.session = _session;
    r.chart   = _chart;
    *_cost    = 0;
    memset(&s, 0, sizeof(s));
    s.pos = (uint16_t)_at;
    d_internal_desc_tally_open(&s.values);
    d_internal_desc_tally_open(&s.counts);

    if ( (d_internal_desc_replay(&r, _x->lo, _x->hi, _kids, _count, &s) !=
          0) ||
         (d_internal_desc_complete(&r, _x, &s, _at, &term, &features,
                                   &plural, _cost) != 0) )
    {
        return NULL;
    }

    return d_internal_desc_made(&r, _x, &s, _at, term, features, plural, 0u);
}

int
d_desc_read_expect_after(
    struct dj_desc*                      _session,
    struct dj_desc_chart*                _chart,
    const struct dj_desc_construction*   _x,
    size_t                               _start,
    const struct dj_desc_piece* const*   _kids,
    size_t                               _count,
    const struct dj_desc_into*           _into,
    size_t                               _depth,
    size_t                               _at
)
{
    const struct dj_desc_grammar*        g = &_session->grammar;
    struct dj_internal_desc_reader       r;
    struct dj_internal_desc_state        s;
    const struct dj_desc_elem*           e = NULL;
    const struct dj_desc_piece* const*   kids  = _kids;
    size_t                               count = _count;
    size_t                               lo    = _x->lo;
    size_t                               hi    = _x->hi;
    size_t                               level;
    size_t                               i;
    size_t                               k;
    uint32_t                             wanted;
    int                                  word;
    int                                  quiet = _chart->quiet;
    int                                  replayed;

    r.session = _session;
    r.chart   = _chart;
    memset(&s, 0, sizeof(s));
    s.pos = (uint16_t)_start;
    d_internal_desc_tally_open(&s.values);
    d_internal_desc_tally_open(&s.counts);

    for (level = 0; ; ++level)
    {
        // the element after the pieces read, which they read up to
        for (i = lo, k = 0; (k < count) && (i < hi); ++k)
        {
            i = d_desc_piece_end(g, i);
        }

        if ( (k < count) || (i >= hi) )
        {
            return -1;
        }

        // what the pieces read is no expectation of its own
        _chart->quiet = 1;
        replayed      = d_internal_desc_replay(&r, lo, i, kids, count, &s);
        _chart->quiet = quiet;
        e             = &g->elems[i];

        if ( (replayed != 0) || (level == _depth) )
        {
            break;
        }

        // into the optional, said, or the choice's alternative, as the
        // replay reads one whole
        if (e->type == D_DESC_ELEM_OPT)
        {
            s.choices |= (uint32_t)1u << e->bit;
            lo         = e->lo;
            hi         = e->hi;
        }
        else if (e->type == D_DESC_ELEM_ALT)
        {
            s.choices |= (uint32_t)_into[level].said << e->bit;
            d_internal_desc_alternative(g, e, _into[level].said, &lo, &hi);
        }
        else
        {
            return -1;
        }

        kids  = _into[level].kids;
        count = _into[level].count;
    }

    if (replayed != 0)
    {
        return -1;
    }

    if (e->type != D_DESC_ELEM_LEMMA)
    {
        d_desc_read_expect(_session, _chart, e, _at);

        return 0;
    }

    // the form what was read asks for, as the chart reader names it
    wanted = (uint32_t)d_internal_desc_lemma_wanted(&r, &s, e, &word);
    d_internal_desc_expect(&r, _at, wanted, word);

    return 0;
}

struct dj_desc_result*
d_desc_read_empty(
    struct dj_desc*                _session,
    struct dj_desc_chart*          _chart,
    const struct dj_desc_piece*    _piece,
    size_t                         _at
)
{
    unsigned cost;

    if ( (_piece == NULL) || (_piece->kind != D_DESC_PIECE_EMPTY) ||
         (_piece->handle >= _session->grammar.count) )
    {
        return NULL;
    }

    return d_desc_read_construction(
               _session, _chart,
               &_session->grammar.constructions[_piece->handle], _at,
               _piece->kids, _piece->kid_count, &cost);
}

// a list's first item, as d_internal_desc_list begins one: a list of it
static struct dj_desc_result*
d_internal_desc_list_first(
    struct dj_internal_desc_reader*   _r,
    size_t                            _at,
    const struct dj_desc_result*      _first
)
{
    struct dj_desc_result* f;

    f = d_internal_desc_result(_r, _first->end,
                               d_internal_desc_list_term(_r, NULL, 0,
                                                         _first->term),
                               0u, 0u);

    if (f == NULL)
    {
        return NULL;
    }

    f->values   = _first->values;
    f->counts   = _first->counts;
    f->grouping = _first->grouping;
    f->trace    = d_internal_desc_trace(_r, D_DESC_TRACE_LIST, 0, 0,
                                        &_first->trace, 1, _at,
                                        _first->end);

    return f;
}

// one item more, by a step of d_internal_desc_list: 0 the conjunction, 1 a
// separator and the conjunction, 2 a separator; what it adds to the cost
static struct dj_desc_result*
d_internal_desc_list_more(
    struct dj_internal_desc_reader*   _r,
    size_t                            _at,
    const struct dj_desc_result*      _f,
    const struct dj_desc_result*      _more,
    unsigned                          _step,
    unsigned*                         _extra
)
{
    const struct dj_desc_trace*   kids[2];
    struct dj_desc_result*        g;
    unsigned                      serial = 0;

    *_extra = 0;

    if ( (_step == 0u) && (_f->term->count >= 2u) )
    {
        serial = 1;
    }
    else if (_step == 1u)
    {
        serial  = (_f->term->count >= 2u) ? 2u : 0u;
        *_extra = (_f->term->count < 2u) ? 1u : 0u;
    }

    g = d_internal_desc_result(_r, _more->end,
                               d_internal_desc_list_term(_r, _f->term->items,
                                                         _f->term->count,
                                                         _more->term),
                               0u, 0u);

    if (g == NULL)
    {
        return NULL;
    }

    g->values   = _f->values;
    g->counts   = _f->counts;
    d_internal_desc_tally_add(&g->values, &_more->values);
    d_internal_desc_tally_add(&g->counts, &_more->counts);
    g->grouping = (_f->grouping > _more->grouping) ? _f->grouping
                                                   : _more->grouping;
    g->serial   = (uint8_t)( (serial > _f->serial) ? serial : _f->serial );
    kids[0]     = _f->trace;
    kids[1]     = _more->trace;
    g->trace    = d_internal_desc_trace(_r, D_DESC_TRACE_LIST, 0, 0, kids, 2,
                                        _at, _more->end);

    return g;
}

struct dj_desc_result*
d_desc_read_list(
    struct dj_desc*                _session,
    struct dj_desc_chart*          _chart,
    const struct dj_desc_elem*     _e,
    size_t                         _at,
    const struct dj_desc_result*   _first,
    const struct dj_desc_piece*    _tail,
    unsigned*                      _cost
)
{
    struct dj_internal_desc_reader   r;
    struct dj_desc_result*           f;
    const struct dj_desc_piece*      t;
    unsigned                         extra;

    r.session = _session;
    r.chart   = _chart;
    *_cost    = 0;
    f         = d_internal_desc_list_first(&r, _at, _first);

    // list1: one item, as it stands
    if ( (_tail == NULL) && (f != NULL) && !(_e->mode & D_DESC_MODE_ONE) )
    {
        return NULL;
    }

    for (t = _tail; (t != NULL) && (f != NULL);
         t = (t->said == 2u) ? t->kids[0] : NULL)
    {
        if ( (t->kind != D_DESC_PIECE_TAIL) || (t->result == NULL) ||
             ( (t->said == 2u) && (t->kid_count == 0u) ) )
        {
            return NULL;
        }

        f       = d_internal_desc_list_more(&r, _at, f, t->result, t->said,
                                            &extra);
        *_cost += extra;
    }

    return f;
}

struct dj_desc_result*
d_desc_read_join(
    struct dj_desc*                _session,
    struct dj_desc_chart*          _chart,
    size_t                         _at,
    const struct dj_desc_result*   _so_far,
    const struct dj_desc_result*   _first,
    const struct dj_desc_result*   _more
)
{
    struct dj_internal_desc_reader   r;
    const struct dj_desc_result*     f = _so_far;
    unsigned                         extra;

    r.session = _session;
    r.chart   = _chart;

    if (f == NULL)
    {
        f = d_internal_desc_list_first(&r, _at, _first);
    }

    return (f != NULL)
               ? d_internal_desc_list_more(&r, _at, f, _more, 2u, &extra)
               : NULL;
}

struct dj_desc_result*
d_desc_read_run(
    struct dj_desc*                _session,
    struct dj_desc_chart*          _chart,
    size_t                         _at,
    const struct dj_desc_result*   _so_far,
    const struct dj_desc_result*   _more
)
{
    struct dj_internal_desc_reader   r;
    struct dj_desc_result*           run;
    const struct dj_desc_trace*      kids[2];

    r.session = _session;
    r.chart   = _chart;
    kids[0]   = (_so_far != NULL)
                    ? _so_far->trace
                    : d_internal_desc_trace(&r, D_DESC_TRACE_RUN, 0, 0, NULL,
                                            0, _at, _at);
    kids[1]   = _more->trace;
    run       = d_internal_desc_result(
                    &r, _more->end,
                    d_internal_desc_list_term(
                        &r, (_so_far != NULL) ? _so_far->term->items : NULL,
                        (_so_far != NULL) ? _so_far->term->count : 0u,
                        _more->term),
                    0u, 0u);

    if (run == NULL)
    {
        return NULL;
    }

    // what its items saw, as d_internal_desc_merge adds each one's
    if (_so_far != NULL)
    {
        run->values   = _so_far->values;
        run->counts   = _so_far->counts;
        run->serial   = _so_far->serial;
        run->grouping = _so_far->grouping;
    }

    d_internal_desc_tally_add(&run->values, &_more->values);
    d_internal_desc_tally_add(&run->counts, &_more->counts);
    run->serial   = (_more->serial > run->serial) ? _more->serial
                                                  : run->serial;
    run->grouping = (_more->grouping > run->grouping) ? _more->grouping
                                                      : run->grouping;
    run->trace    = d_internal_desc_trace(&r, D_DESC_TRACE_RUN, 0, 0, kids, 2,
                                          (kids[0] != NULL) ? kids[0]->start
                                                            : _at,
                                          _more->end);

    return run;
}
