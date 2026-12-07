/*******************************************************************************
* djinterp [c][desc]                                                  desc_say.c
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
*
*
* path:      /src/djinterp/c/desc/desc_say.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.07
*******************************************************************************/
#include "./desc_internal.h"  // corresponding header
// std
#include <string.h>  // memcpy, strlen, strcmp
// djinterp
#include "../../../../inc/djinterp/c/text/symbol/emoji/emoji.h"


//==============================================================================
// 1.  STYLES
//==============================================================================

void
d_desc_style_init(
    struct dj_desc_style* _style
)
{
    if (_style == NULL)
    {
        return;
    }

    memset(_style, 0, sizeof(*_style));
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
    _style->number_flags = ~0u;

    return;
}

void
d_desc_style_tone(
    struct dj_desc_style*   _style,
    unsigned                _tone
)
{
    if (_style != NULL)
    {
        _style->tone = (uint8_t)_tone;
    }

    return;
}

void
d_desc_style_numbers(
    struct dj_desc_style*   _style,
    unsigned                _mode,
    int64_t                 _words_upto
)
{
    if (_style != NULL)
    {
        _style->numbers    = (uint8_t)_mode;
        _style->words_upto = _words_upto;
    }

    return;
}

#if D_CFG_DESC_ECHO
// numbers of one use as they were seen: all in words when only words were,
// all in digits when only digits, and in words up to the largest written so
// when every number in digits was larger; else as the style had them
static void
d_internal_desc_echo_tally(
    const struct dj_desc_tally*   _seen,
    uint8_t*                      _mode,
    int64_t*                      _upto
)
{
    if (_seen->forms == D_DESC_TALLY_WORDS)
    {
        *_mode = D_DESC_NUMBERS_WORDS;
    }
    else if (_seen->forms == D_DESC_TALLY_DIGITS)
    {
        *_mode = D_DESC_NUMBERS_DIGITS;
    }
    else if ( (_seen->forms ==
               (D_DESC_TALLY_WORDS | D_DESC_TALLY_DIGITS)) &&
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
  Follows what a reading saw: counts as its counts were written, values as
its values were, each by d_internal_desc_echo_tally.
*/
void
d_desc_style_echo(
    struct dj_desc_style*            _style,
    const struct dj_desc_evidence*   _seen
)
{
    if ( (_style == NULL) || (_seen == NULL) )
    {
        return;
    }

#if D_CFG_DESC_ECHO
    _style->seen = _seen;

    if (_seen->serial != 0u)
    {
        _style->serial = (_seen->serial == 2u) ? D_DESC_SERIAL_ON
                                               : D_DESC_SERIAL_OFF;
    }

    if (_seen->grouping != 0u)
    {
        _style->group = (_seen->grouping == 2u) ? 1u : 0u;
    }

    d_internal_desc_echo_tally(&_seen->counts, &_style->numbers,
                               &_style->words_upto);
    d_internal_desc_echo_tally(&_seen->values, &_style->values,
                               &_style->values_upto);
#endif

    return;
}

void
d_desc_evidence_fold(
    struct dj_desc_evidence*         _into,
    const struct dj_desc_evidence*   _from
)
{
    size_t i;
    size_t k;

    if ( (_into == NULL) || (_from == NULL) )
    {
        return;
    }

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
    for (i = 0; i < _from->used; ++i)
    {
        for (k = 0; (k < _into->used) && (_into->names[k] != _from->names[i]);
             ++k)
        {
        }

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

void
d_desc_style_default(
    const struct dj_desc* _session,
    struct dj_desc_style* _style
)
{
    d_desc_style_init(_style);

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

#define D_INTERNAL_DESC_SAY_TOKENS 256u

#define D_INTERNAL_DESC_SAY_WORD      1u   // a word: capitalised first
#define D_INTERNAL_DESC_SAY_NAME      2u   // a name: as written
#define D_INTERNAL_DESC_SAY_DIGITS    3u   // a number in digits
#define D_INTERNAL_DESC_SAY_WORDS     4u   // a number in words
#define D_INTERNAL_DESC_SAY_MARK      5u   // no space before
#define D_INTERNAL_DESC_SAY_OPEN      6u   // no space after
#define D_INTERNAL_DESC_SAY_ART       7u   // "a" or "an", by the next
#define D_INTERNAL_DESC_SAY_TEXT      8u   // a quoted text
#define D_INTERNAL_DESC_SAY_JOIN      9u   // a hyphen: no space either side

struct dj_internal_desc_said
{
    const char* text;
    uint16_t    size;
    uint16_t    kind;
    uint16_t    flags;   // the word's entry's flags, for its article
};

struct dj_internal_desc_writer
{
    struct dj_desc*                  session;
    const struct dj_desc_style*      style;
    struct dj_internal_desc_said     said[D_INTERNAL_DESC_SAY_TOKENS];
    size_t                           count;
    int                              depth;
    int                              full;
    dj_desc_features                 context;     // the features the slot
                                                  // being written wants:
                                                  // what its words agree
                                                  // with
    dj_desc_features               antecedent;    // the last noun written:
                                                  // its gender and number,
                                                  // which "it" takes
};

static int
d_internal_desc_put(
    struct dj_internal_desc_writer*   _w,
    const char*                       _text,
    size_t                            _size,
    unsigned                          _kind,
    unsigned                          _flags
)
{
    char* copy;

    if (_w->count >= D_INTERNAL_DESC_SAY_TOKENS)
    {
        _w->full = 1;

        return 0;
    }

    copy = d_desc_arena_text(_w->session->scratch, _text, _size);

    if (copy == NULL)
    {
        _w->full = 1;

        return 0;
    }

    _w->said[_w->count].text  = copy;
    _w->said[_w->count].size  = (uint16_t)_size;
    _w->said[_w->count].kind  = (uint16_t)_kind;
    _w->said[_w->count].flags = (uint16_t)_flags;
    ++_w->count;

    return 1;
}

static int
d_internal_desc_put_literal(
    struct dj_internal_desc_writer*   _w,
    uint32_t                          _symbol
)
{
    const char* text = d_desc_symbol_text(_w->session, _symbol);
    size_t      size = strlen(text);
    unsigned    kind = D_INTERNAL_DESC_SAY_WORD;

    if ( (size == 1u) && (strchr(",.:;?!)", text[0]) != NULL) )
    {
        kind = D_INTERNAL_DESC_SAY_MARK;
    }
    else if ( (size == 1u) && (text[0] == '(') )
    {
        kind = D_INTERNAL_DESC_SAY_OPEN;
    }
    else if ( (size == 1u) && (text[0] == '-') )
    {
        kind = D_INTERNAL_DESC_SAY_JOIN;
    }

    return d_internal_desc_put(_w, text, size, kind, 0);
}


//==============================================================================
// 3.  FITTING A MEANING
//==============================================================================

static const struct dj_desc_elem*
d_internal_desc_slot_elem(
    const struct dj_desc_grammar*        _g,
    const struct dj_desc_construction*   _x,
    unsigned                             _slot
)
{
    size_t i;

    for (i = _x->lo; i < _x->hi; ++i)
    {
        if ( ( (_g->elems[i].type == D_DESC_ELEM_SLOT) ||
               (_g->elems[i].type == D_DESC_ELEM_LIST) ||
               (_g->elems[i].type == D_DESC_ELEM_MANY) ) &&
             (_g->elems[i].slot == _slot) )
        {
            return &_g->elems[i];
        }
    }

    return NULL;
}

static int d_internal_desc_fit(struct dj_internal_desc_writer* _w,
                               const struct dj_desc_construction* _x,
                               const struct dj_desc_term* _meaning,
                               const struct dj_desc_term* _term,
                               const struct dj_desc_term** _bound);

/*
d_internal_desc_could_say
  Whether a category has a construction whose meaning a term fits at its
top: how a splice that is not last knows where its items end.
*/
static int
d_internal_desc_could_say(
    struct dj_internal_desc_writer*   _w,
    unsigned                          _take,
    const struct dj_desc_term*        _term
)
{
    const struct dj_desc_grammar*   g = &_w->session->grammar;
    const struct dj_desc_term*      bound[D_CFG_DESC_SLOTS];
    size_t                          i;

    if (!(_take & D_DESC_TAKE_CATEGORY))
    {
        return 1;
    }

    for (i = 0; i < g->count; ++i)
    {
        if ( (g->constructions[i].category != (_take & 0xFFu)) ||
             (g->constructions[i].use == D_DESC_USE_READ) )
        {
            continue;
        }

        memset((void*)bound, 0, sizeof(bound));

        if (d_internal_desc_fit(_w, &g->constructions[i],
                                g->constructions[i].meaning, _term, bound))
        {
            return 1;
        }
    }

    return 0;
}

static const struct dj_desc_term*
d_internal_desc_items(
    struct dj_internal_desc_writer*     _w,
    const struct dj_desc_term* const*   _items,
    size_t                              _count
)
{
    struct dj_desc_term*          term;
    const struct dj_desc_term**   kept;

    term = d_desc_term_new(_w->session->scratch, D_DESC_TERM_LIST);
    kept = (const struct dj_desc_term**)d_desc_arena_get(
               _w->session->scratch, sizeof(*kept) * (_count + 1u));

    if ( (term == NULL) || (kept == NULL) )
    {
        return NULL;
    }

    if (_count != 0u)
    {
        memcpy((void*)kept, (const void*)_items, sizeof(*kept) * _count);
    }

    term->count = (uint16_t)_count;
    term->items = kept;

    return term;
}

/*
d_internal_desc_fit
  Binds a construction's meaning to a term: $n binds the part it stands
for (and must equal it if bound already); a splice binds items, all that
are left when it is last, else as many as its slot's category could say.
*/
static int
d_internal_desc_fit(
    struct dj_internal_desc_writer*      _w,
    const struct dj_desc_construction*   _x,
    const struct dj_desc_term*           _meaning,
    const struct dj_desc_term*           _term,
    const struct dj_desc_term**          _bound
)
{
    const struct dj_desc_elem* e;
    const struct dj_desc_term*   part;
    size_t                       i;
    size_t                       j = 0;
    size_t                       from;
    unsigned                     k;

    if (_term == NULL)
    {
        return 0;
    }

    if (_meaning->kind == D_DESC_TERM_SLOT)
    {
        k = _meaning->symbol;

        if (_bound[k] != NULL)
        {
            return d_desc_term_equal(_bound[k], _term);
        }

        _bound[k] = _term;

        return 1;
    }

    if (_meaning->kind != D_DESC_TERM_LIST)
    {
        return d_desc_term_equal(_meaning, _term);
    }

    if (_term->kind != D_DESC_TERM_LIST)
    {
        return 0;
    }

    for (i = 0; i < _meaning->count; ++i)
    {
        part = _meaning->items[i];

        if ( (part->kind == D_DESC_TERM_SLOT) &&
             (part->flags & D_DESC_TERM_FLAG_SPLICE) )
        {
            k    = part->symbol;
            from = j;

            if (i + 1u == _meaning->count)
            {
                j = _term->count;
            }
            else
            {
                e = d_internal_desc_slot_elem(&_w->session->grammar, _x, k);

                while ( (j < _term->count) && (e != NULL) &&
                        d_internal_desc_could_say(_w, e->take,
                                                  _term->items[j]) )
                {
                    ++j;
                }
            }

            part = d_internal_desc_items(_w, _term->items + from, j - from);

            if ( (part == NULL) ||
                 ( (_bound[k] != NULL) &&
                   !d_desc_term_equal(_bound[k], part) ) )
            {
                return 0;
            }

            _bound[k] = part;

            continue;
        }

        if ( (j >= _term->count) ||
             !d_internal_desc_fit(_w, _x, part, _term->items[j], _bound) )
        {
            return 0;
        }

        ++j;
    }

    return (j == _term->count) ? 1 : 0;
}


//==============================================================================
// 4.  SAYING
//==============================================================================

static int d_internal_desc_say(struct dj_internal_desc_writer* _w,
                               const struct dj_desc_term* _term,
                               unsigned _category);

static int
d_internal_desc_words(
    const struct dj_desc_style*    _style,
    const struct dj_desc_number*   _value,
    int                            _first,
    int                            _count
)
{
    int64_t value;
    int64_t bound;

    if (d_desc_number_integer(_value, &value) != 0)
    {
        return 0;
    }

    if (_first && _count && _style->start_words)
    {
        return 1;
    }

    switch (_count ? _style->numbers : _style->values)
    {
        case D_DESC_NUMBERS_WORDS:
            return 1;

        case D_DESC_NUMBERS_UPTO:
            bound = _count ? _style->words_upto : _style->values_upto;

            return ( (value <= bound) && (value >= -bound) ) ? 1 : 0;

        case D_DESC_NUMBERS_FUNCTION:
            return (_style->words_if != NULL)
                       ? _style->words_if(_value, _style->words_context) : 0;

        default:
            return 0;
    }
}

static int
d_internal_desc_say_number(
    struct dj_internal_desc_writer*   _w,
    const struct dj_desc_term*        _term,
    int                               _count
)
{
    const struct dj_desc_language*   language = _w->session->language;
    char                             text[256];
    size_t                           size;
    unsigned                         flags;

    if ( (_term == NULL) || (_term->kind != D_DESC_TERM_NUMBER) )
    {
        return 0;
    }

    flags = (_w->style->number_flags == ~0u) ? language->number_flags
                                              : _w->style->number_flags;

    if (d_internal_desc_words(_w->style, &_term->number, _w->count == 0u,
                              _count))
    {
        size = language->number_write(language, &_term->number, flags,
                                      _w->context, text, sizeof(text));

        if ( (size != 0u) && (size < sizeof(text)) )
        {
            return d_internal_desc_put(_w, text, size,
                                       D_INTERNAL_DESC_SAY_WORDS, 0);
        }
    }

    size = d_desc_number_write_digits(&_term->number, language->profile.group,
                                      language->profile.decimal,
                                      _w->style->group, text, sizeof(text));

    return (size < sizeof(text))
               ? d_internal_desc_put(_w, text, size,
                                     D_INTERNAL_DESC_SAY_DIGITS, 0)
               : 0;
}

static unsigned d_internal_desc_take_category_of(unsigned _take);

// a pronoun's features, by its sense: its entry's person and number, and a
// third person's gender, where the pronoun has none, the antecedent's ("la
// pile ... elle")
static dj_desc_features
d_internal_desc_pronoun_features(
    struct dj_internal_desc_writer*   _w,
    const struct dj_desc_term*        _symbol
)
{
    const struct dj_desc_language*   language = _w->session->language;
    const struct dj_desc_lexicon*    lexicon  = NULL;
    const struct dj_desc_entry*      entry;
    dj_desc_features                 features;

    entry    = d_desc_find_word(_w->session,
                                d_desc_symbol_text(_w->session,
                                                   _symbol->symbol),
                                  D_DESC_CATEGORY_PRONOUN, &lexicon);
    features = (entry != NULL) ? entry->features : 0u;

    if ( ( ((features & D_DESC_DIM(language, PERSON)) == 0u) ||
           D_DESC_IS(language, features, PERSON, THIRD) ) &&
         ((features & D_DESC_DIM(language, GENDER)) == 0u) )
    {
        features |= _w->antecedent & D_DESC_DIM(language, GENDER);
    }

    return features;
}

/*
d_internal_desc_one
  Whether a count is one: a number, or a sum's value (desc_calc.h), 1 or -1.
*/
static int
d_internal_desc_one(
    const struct dj_internal_desc_writer*   _w,
    const struct dj_desc_term*              _term
)
{
    struct dj_desc_number   value;
    int64_t                 integer;

    return (d_desc_calc_value(_w->session, _term, &value) ==
            D_DESC_CALC_EXACT) &&
           (d_desc_number_integer(&value, &integer) == 0) &&
           ( (integer == 1) || (integer == -1) );
}

/*
d_internal_desc_term_features
  A bound term's features, as what agrees with it reads them: a number's by
its value; a noun phrase's its noun's, with its number; a pronoun's its
own, a third person's gender the antecedent's; a list joined by "and" a
plural; a word's its entry's.
*/
static dj_desc_features
d_internal_desc_term_features(
    struct dj_internal_desc_writer*   _w,
    const struct dj_desc_term*        _term
)
{
    const struct dj_desc_language*   language = _w->session->language;
    const struct dj_desc_lexicon*    lexicon  = NULL;
    const struct dj_desc_entry*      entry;
    const struct dj_desc_term*       part;
    const char*                      head;
    dj_desc_features                 features;

    if (_term == NULL)
    {
        return 0u;
    }

    // a number or a sum as a thing is one: "8 est sur la pile"; a count's
    // number is its value's, which a slot taking it says (slot_features)
    if ( (_term->kind == D_DESC_TERM_NUMBER) ||
         (_term->kind == D_DESC_TERM_TEXT) ||
         d_desc_calc_is(_w->session, _term) )
    {
        return D_DESC_VAL(language, PERSON, THIRD) |
               D_DESC_VAL(language, NUMBER, SG);
    }

    if (_term->kind == D_DESC_TERM_SYMBOL)
    {
        entry = d_desc_find_word(_w->session,
                                 d_desc_symbol_text(_w->session,
                                                    _term->symbol),
                                   D_DESC_CATEGORY_NOUN, &lexicon);

        return (entry != NULL)
                   ? d_desc_features_merge(
                         language, d_desc_form_features(language, entry, 0u),
                         D_DESC_VAL(language, PERSON, THIRD))
                   : D_DESC_VAL(language, PERSON, THIRD);
    }

    if ( (_term->kind != D_DESC_TERM_LIST) || (_term->count < 2u) )
    {
        return 0u;
    }

    head = d_desc_symbol_text(_w->session, d_desc_term_head(_term));

    if ( (strcmp(head, "np") == 0) &&
         (_term->items[1]->kind == D_DESC_TERM_SYMBOL) )
    {
        features = d_internal_desc_term_features(_w, _term->items[1]);
        features &= ~D_DESC_DIM(language, NUMBER);
        part      = d_desc_term_part(_w->session, _term, "num");

        // a count's number is its value's, a sum's too: (num 4) is four
        if ( (part != NULL) && (part->count >= 2u) &&
             ( (part->items[1]->kind == D_DESC_TERM_NUMBER) ||
               d_desc_calc_is(_w->session, part->items[1]) ) )
        {
            features |= d_internal_desc_one(_w, part->items[1])
                            ? D_DESC_VAL(language, NUMBER, SG)
                            : D_DESC_VAL(language, NUMBER, PL);
        }
        else if ( (part != NULL) && (part->count >= 2u) )
        {
            features |= d_internal_desc_term_features(_w, part->items[1]) &
                        D_DESC_DIM(language, NUMBER);
        }
        else
        {
            features |= (d_desc_term_part(_w->session, _term, "plural") !=
                         NULL)
                            ? D_DESC_VAL(language, NUMBER, PL)
                            : D_DESC_VAL(language, NUMBER, SG);
        }

        return features;
    }

    if ( (strcmp(head, "pronoun") == 0) &&
         (_term->items[1]->kind == D_DESC_TERM_SYMBOL) )
    {
        return d_internal_desc_pronoun_features(_w, _term->items[1]);
    }

    if (strcmp(head, "and") == 0)
    {
        return D_DESC_VAL(language, NUMBER, PL) |
               D_DESC_VAL(language, PERSON, THIRD);
    }

    if (strcmp(head, "or") == 0)
    {
        return d_internal_desc_term_features(_w, _term->items[1]);
    }

    if (strcmp(head, "name") == 0)
    {
        return D_DESC_VAL(language, NUMBER, SG) |
               D_DESC_VAL(language, PERSON, THIRD);
    }

    return 0u;
}

/*
d_internal_desc_slot_features
  A slot's features, as an agreement with it reads them: what its element
wants, then its term's.
*/
static dj_desc_features
d_internal_desc_slot_features(
    struct dj_internal_desc_writer*      _w,
    const struct dj_desc_construction*   _x,
    unsigned                             _slot,
    const struct dj_desc_term* const*    _bound
)
{
    const struct dj_desc_language*   language = _w->session->language;
    const struct dj_desc_elem*       e;

    e = d_internal_desc_slot_elem(&_w->session->grammar, _x, _slot);

    if ( (e == NULL) || (_bound[_slot] == NULL) )
    {
        return 0u;
    }

    // a pronoun a slot binds bare - one the verb agrees with though it is not
    // written ("imposui": I) - is its entry's person and number
    if ( (d_internal_desc_take_category_of(e->take) ==
          D_DESC_CATEGORY_PRONOUN) &&
         (_bound[_slot]->kind == D_DESC_TERM_SYMBOL) )
    {
        return d_desc_features_merge(
                   language, e->want,
                   d_internal_desc_pronoun_features(_w, _bound[_slot]));
    }

    // a count: as many as its value, a sum's among them
    if ( (e->take == D_DESC_TAKE_NUMBER) &&
         ( (_bound[_slot]->kind == D_DESC_TERM_NUMBER) ||
           d_desc_calc_is(_w->session, _bound[_slot]) ) )
    {
        return d_desc_features_merge(
                   language, e->want,
                   D_DESC_VAL(language, PERSON, THIRD) |
                   ( d_internal_desc_one(_w, _bound[_slot])
                         ? D_DESC_VAL(language, NUMBER, SG)
                         : D_DESC_VAL(language, NUMBER, PL) ));
    }

    return d_desc_features_merge(language, e->want,
                                 d_internal_desc_term_features(
                                       _w, _bound[_slot]));
}

/*
d_internal_desc_wanted
  What a word of an element wants: the element's features, those of the
slot it agrees with, and the context's; a verb that agrees and says no
tense or mood is the present indicative, as reading takes it.
*/
static dj_desc_features
d_internal_desc_wanted(
    struct dj_internal_desc_writer*      _w,
    const struct dj_desc_construction*   _x,
    const struct dj_desc_elem*           _e,
    unsigned                             _category,
    const struct dj_desc_term* const*    _bound
)
{
    const struct dj_desc_language*   language = _w->session->language;
    dj_desc_features                 wanted   = _e->want;

    if (_e->agree != 0u)
    {
        wanted = d_desc_features_merge(
                     language, wanted,
                     d_internal_desc_slot_features(_w, _x, _e->agree - 1u,
                                                   _bound));
    }

    wanted = d_desc_features_merge(language, wanted, _w->context);

    // an agreeing verb or auxiliary is finite: present indicative unless
    // said otherwise ("nous sommes", not the imperative "soyons")
    if ( ( (_category == D_DESC_CATEGORY_VERB) ||
           (_category == D_DESC_CATEGORY_AUX) ) &&
         (_e->agree != 0u) )
    {
        if ((wanted & D_DESC_DIM(language, TENSE)) == 0u)
        {
            wanted |= D_DESC_VAL(language, TENSE, PRESENT);
        }

        if ((wanted & D_DESC_DIM(language, MOOD)) == 0u)
        {
            wanted |= D_DESC_VAL(language, MOOD, INDICATIVE);
        }
    }

    return wanted;
}

/*
d_internal_desc_slot_plural
  A slot's number, as an agreement with it reads it: a count by its value, a
plural noun slot as more than one, any other by its term.
*/
static unsigned
d_internal_desc_slot_plural(
    struct dj_internal_desc_writer*      _w,
    const struct dj_desc_construction*   _x,
    unsigned                             _slot,
    const struct dj_desc_term* const*    _bound
)
{
    const struct dj_desc_elem*   e;

    e = d_internal_desc_slot_elem(&_w->session->grammar, _x, _slot);

    if ( (e == NULL) || (_bound[_slot] == NULL) )
    {
        return 2u;
    }

    if (e->take == D_DESC_TAKE_NUMBER)
    {
        return d_internal_desc_one(_w, _bound[_slot]) ? 0u : 1u;
    }

    if ( (e->take == D_DESC_TAKE_NOUN) && (e->mode & D_DESC_MODE_PLURAL) )
    {
        return 1u;
    }

    return d_desc_plural(_w->session, _bound[_slot]);
}

static unsigned
d_internal_desc_take_category_of(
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

/*
d_internal_desc_say_word
  A word slot's part: the entry the symbol names, in the form the slot
asks for. A noun or verb no lexicon has is made by the language's rule; a
word of a closed class must be in a lexicon.
*/
static int
d_internal_desc_say_word(
    struct dj_internal_desc_writer*      _w,
    const struct dj_desc_construction*   _x,
    const struct dj_desc_elem*           _e,
    const struct dj_desc_term*           _term,
    const struct dj_desc_term* const*    _bound
)
{
    const struct dj_desc_language*   language = _w->session->language;
    const struct dj_desc_entry*      entry;
    const struct dj_desc_lexicon*    lexicon = NULL;
    struct dj_desc_entry             made;
    const char*                      word;
    char                             text[256];
    unsigned                         category;
    unsigned                         form = D_DESC_WORD_FORM_BASE;
    dj_desc_features                 wanted;
    size_t                           size;

    category = d_internal_desc_take_category_of(_e->take);

    if ( (_term == NULL) || (_term->kind != D_DESC_TERM_SYMBOL) ||
         (category == 0u) )
    {
        return 0;
    }

    // a silent slot is bound, and agreed with, and not written
    if (_e->mode & D_DESC_MODE_SILENT)
    {
        return 1;
    }

    word  = d_desc_symbol_text(_w->session, _term->symbol);
    entry = d_desc_find_word(_w->session, word, category, &lexicon);

    memset(&made, 0, sizeof(made));
    made.lemma    = word;
    made.category = (uint16_t)category;

    // the form that says what the element, the slot it agrees with and
    // the context want; a third person's gender the antecedent's
    wanted = d_internal_desc_wanted(_w, _x, _e, category, _bound);

    if ( (category == D_DESC_CATEGORY_PRONOUN) && (entry != NULL) &&
         ( ((entry->features & D_DESC_DIM(language, PERSON)) == 0u) ||
           D_DESC_IS(language, entry->features, PERSON, THIRD) ) &&
         ((entry->features & D_DESC_DIM(language, GENDER)) == 0u) )
    {
        wanted = d_desc_features_merge(
                     language, wanted,
                     _w->antecedent & D_DESC_DIM(language, GENDER));
    }

    form = (_e->mode & D_DESC_MODE_BASE)
               ? D_DESC_WORD_FORM_BASE
               : d_desc_form_choose(language,
                                    (entry != NULL) ? entry : &made,
                                    wanted);

    if (category == D_DESC_CATEGORY_NOUN)
    {
        _w->antecedent = d_desc_form_features(language,
                                              (entry != NULL)   ? entry
                                                                : &made,
                                                form) &
                         (D_DESC_DIM(language, GENDER) |
                          D_DESC_DIM(language, NUMBER));
    }

    if (entry != NULL)
    {
        size = d_desc_lexicon_form(lexicon, entry, form, text, sizeof(text));
    }
    else if ( (category == D_DESC_CATEGORY_NOUN) ||
              (category == D_DESC_CATEGORY_VERB) ||
              (category == D_DESC_CATEGORY_ADJ) )
    {
        size = (form == D_DESC_WORD_FORM_BASE)
                   ? strlen(word)
                   : d_desc_inflect(language, &made, form, text,
                                    sizeof(text));

        if (form == D_DESC_WORD_FORM_BASE)
        {
            if (size >= sizeof(text))
            {
                return 0;
            }

            memcpy(text, word, size + 1u);
        }
    }
    else
    {
        return 0;
    }

    if ( (size == 0u) || (size >= sizeof(text)) )
    {
        return 0;
    }

    return d_internal_desc_put(_w, text, size,
                               (category == D_DESC_CATEGORY_NAME)
                                     ? D_INTERNAL_DESC_SAY_NAME
                                     : D_INTERNAL_DESC_SAY_WORD,
                                 (entry != NULL) ? entry->flags : 0u);
}

// what a count takes of the noun it agrees with: its gender ("duae", "une")
// and the case its slot wants ("duos numeros", "unum numerum")
static dj_desc_features
d_internal_desc_count_gender(
    struct dj_internal_desc_writer*      _w,
    const struct dj_desc_construction*   _x,
    const struct dj_desc_elem*           _e,
    const struct dj_desc_term* const*    _bound
)
{
    const struct dj_desc_grammar*   g = &_w->session->grammar;
    size_t                          i;

    for (i = _x->lo; i < _x->hi; ++i)
    {
        if ( (g->elems[i].type == D_DESC_ELEM_SLOT) &&
             (g->elems[i].take == D_DESC_TAKE_NOUN) &&
             (g->elems[i].agree == (unsigned)_e->slot + 1u) )
        {
            return ( d_internal_desc_term_features(
                         _w, _bound[g->elems[i].slot]) &
                     D_DESC_DIM(_w->session->language, GENDER) ) |
                   (g->elems[i].want &
                    D_DESC_DIM(_w->session->language, CASE));
        }
    }

    return 0u;
}

/*
d_internal_desc_say_lemma
  A {=lemma} element: its word, in the form wanted; the lemma itself where
no lexicon has it.
*/
static int
d_internal_desc_say_lemma(
    struct dj_internal_desc_writer*      _w,
    const struct dj_desc_construction*   _x,
    const struct dj_desc_elem*           _e,
    const struct dj_desc_term* const*    _bound
)
{
    const struct dj_desc_lexicon*   lexicon = NULL;
    const struct dj_desc_entry*     entry;
    const char*                     lemma;
    char                            text[256];
    unsigned                        form;
    size_t                          size;

    lemma = d_desc_symbol_text(_w->session, _e->symbol);
    entry = d_desc_find_word(_w->session, lemma, 0u, &lexicon);

    if (entry == NULL)
    {
        return d_internal_desc_put(_w, lemma, strlen(lemma),
                                   D_INTERNAL_DESC_SAY_WORD, 0);
    }

    form = (_e->mode & D_DESC_MODE_BASE)
               ? D_DESC_WORD_FORM_BASE
               : d_desc_form_choose(_w->session->language, entry,
                                    d_internal_desc_wanted(
                                          _w, _x, _e, entry->category,
                                          _bound));
    size = d_desc_lexicon_form(lexicon, entry, form, text, sizeof(text));

    if ( (size == 0u) || (size >= sizeof(text)) )
    {
        return 0;
    }

    return d_internal_desc_put(_w, text, size, D_INTERNAL_DESC_SAY_WORD,
                               entry->flags);
}

/*
d_internal_desc_counts
  Whether a number slot is a count: a noun of its construction agrees with
it ("{number} {noun@1}": three numbers).
*/
static int
d_internal_desc_counts(
    struct dj_internal_desc_writer*      _w,
    const struct dj_desc_construction*   _x,
    const struct dj_desc_elem*           _e
)
{
    const struct dj_desc_grammar*   g = &_w->session->grammar;
    size_t                          i;

    for (i = _x->lo; i < _x->hi; ++i)
    {
        if ( (g->elems[i].type == D_DESC_ELEM_SLOT) &&
             (g->elems[i].take == D_DESC_TAKE_NOUN) &&
             (g->elems[i].agree == (unsigned)_e->slot + 1u) )
        {
            return 1;
        }
    }

    return 0;
}

// sums (desc_calc.h): where a part stands in what holds it - nothing of the
// sum after it, "and" or a comma after it, or an operator after it, which
// an explicit form's last operand would read on into
#define D_INTERNAL_DESC_SUM_END    0u
#define D_INTERNAL_DESC_SUM_ITEM   1u
#define D_INTERNAL_DESC_SUM_LEFT   2u

static int d_internal_desc_say_sum(struct dj_internal_desc_writer* _w,
                                   const struct dj_desc_term* _t,
                                   unsigned _at);

// a part's operator, or NULL for a number (or a head no sum has)
static const struct dj_desc_calc_op*
d_internal_desc_sum_op(
    const struct dj_internal_desc_writer*   _w,
    const struct dj_desc_term*              _t
)
{
    if (_t->kind != D_DESC_TERM_LIST)
    {
        return NULL;
    }

    return d_desc_calc_head(d_desc_symbol_text(_w->session,
                                               d_desc_term_head(_t)));
}

// how tightly a part binds: a number most, an operator by its precedence
static int32_t
d_internal_desc_sum_binds(
    const struct dj_internal_desc_writer*   _w,
    const struct dj_desc_term*              _t
)
{
    const struct dj_desc_calc_op* op = d_internal_desc_sum_op(_w, _t);

    return (op != NULL) ? op->precedence : 1000;
}

// whether a part is a power of two numbers, which a plain sum lets stand
// where a number does: "2 times 3 to the power of 2"
static int
d_internal_desc_sum_power(
    const struct dj_internal_desc_writer*   _w,
    const struct dj_desc_term*              _t
)
{
    const struct dj_desc_calc_op* op = d_internal_desc_sum_op(_w, _t);

    return ( (op != NULL) && (op->head[0] == '^') && (_t->count == 3u) &&
             (_t->items[1]->kind == D_DESC_TERM_NUMBER) &&
             (_t->items[2]->kind == D_DESC_TERM_NUMBER) ) ? 1 : 0;
}

// the words a session says a sense with, as one word
static int
d_internal_desc_sum_words(
    struct dj_internal_desc_writer*   _w,
    const char*                       _sense
)
{
    const char* words = d_desc_calc_words(_w->session, _sense);

    return (words != NULL) &&
           d_internal_desc_put(_w, words, strlen(words),
                               D_INTERNAL_DESC_SAY_WORD, 0);
}

// a part in a group, which a comma closes: "the quantity 2 plus 3,"
static int
d_internal_desc_sum_group(
    struct dj_internal_desc_writer*   _w,
    const struct dj_desc_term*        _t
)
{
    return d_internal_desc_sum_words(_w, "quantity") &&
           d_internal_desc_say_sum(_w, _t, D_INTERNAL_DESC_SUM_ITEM) &&
           d_internal_desc_put(_w, ",", 1u, D_INTERNAL_DESC_SAY_MARK, 0);
}

static int d_internal_desc_sum_right(struct dj_internal_desc_writer* _w,
                                     const struct dj_desc_term* _t,
                                     unsigned _at, int32_t _floor,
                                     int _from_right);

/*
d_internal_desc_sum_open
  A part in its explicit form: "the sum of 3, 4 and 5", "the difference
between 5 and 3", "the negative of the sum of 2 and 3". Its operands but
the last stand before a comma or "and", a list's last "and" after a comma
where the style's lists have one; the last, which the form reads on into,
stands where the whole does, said as the right operand of something
binding at the form's floor. Never where an operator follows.
*/
static int
d_internal_desc_sum_open(
    struct dj_internal_desc_writer*   _w,
    const struct dj_desc_term*        _t,
    unsigned                          _at
)
{
    const struct dj_desc_calc_op*   op = d_internal_desc_sum_op(_w, _t);
    const struct dj_desc_calc_op*   form;
    size_t                          i;
    int                             serial;

    form = (op != NULL) ? d_desc_calc_op(op->open) : NULL;

    if ( (form == NULL) || (_at == D_INTERNAL_DESC_SUM_LEFT) ||
         ( (form->arity != 0u) && (_t->count != form->arity + 1u) ) ||
         !d_internal_desc_sum_words(_w, op->open) )
    {
        return 0;
    }

    serial = (_t->count > 3u) &&
             ( (_w->style->serial == D_DESC_SERIAL_ON) ||
               ( (_w->style->serial == D_DESC_SERIAL_PACK) &&
                 _w->session->language->profile.serial_comma ) );

    for (i = 1; i + 1u < _t->count; ++i)
    {
        if ( !d_internal_desc_say_sum(_w, _t->items[i],
                                      D_INTERNAL_DESC_SUM_ITEM) ||
             ( ( (i + 2u < _t->count) || serial ) &&
               !d_internal_desc_put(_w, ",", 1u, D_INTERNAL_DESC_SAY_MARK,
                                    0) ) ||
             ( (i + 2u == _t->count) &&
               !d_internal_desc_sum_words(_w, "and") ) )
        {
            return 0;
        }
    }

    return d_internal_desc_sum_right(_w, _t->items[_t->count - 1u], _at,
                                     form->precedence, 1);
}

/*
d_internal_desc_sum_right
  A part that stands after an operator binding at _floor, or last in an
explicit form, said where it stands: as it is where a reader reading on
would group it so - a number, a sign's part, a power of two numbers, or,
where the style leans on which operator binds first, one that binds tighter
(or as tight, from the right); else in its explicit form, where nothing
follows that its last operand would read on into; else in a group.
*/
static int
d_internal_desc_sum_right(
    struct dj_internal_desc_writer*   _w,
    const struct dj_desc_term*        _t,
    unsigned                          _at,
    int32_t                           _floor,
    int                               _from_right
)
{
    const struct dj_desc_calc_op*   op    = d_internal_desc_sum_op(_w, _t);
    int32_t                         binds = d_internal_desc_sum_binds(_w, _t);
    size_t                          mark  = _w->count;

    if ( (op == NULL) || (op->form == D_DESC_CALC_PREFIX) ||
         d_internal_desc_sum_power(_w, _t) ||
         ( (_w->style->sums == D_DESC_SUMS_WRITTEN) &&
           ( (binds > _floor) || ( (binds == _floor) && _from_right ) ) ) )
    {
        if (d_internal_desc_say_sum(_w, _t, _at))
        {
            return 1;
        }

        _w->count = mark;
    }

    if (d_internal_desc_sum_open(_w, _t, _at))
    {
        return 1;
    }

    _w->count = mark;

    return d_internal_desc_sum_group(_w, _t);
}

/*
d_internal_desc_sum_infix
  An operation of two between its operands: "2 plus 3". The left one as it
is where the reader groups it so - binding tighter, or as tight from the
left - else in a group, which only _group allows; the right one as
d_internal_desc_sum_right says.
*/
static int
d_internal_desc_sum_infix(
    struct dj_internal_desc_writer*   _w,
    const struct dj_desc_term*        _t,
    unsigned                          _at,
    int                               _group
)
{
    const struct dj_desc_calc_op*   op = d_internal_desc_sum_op(_w, _t);
    int32_t                         binds;
    int                             as_is;

    if ( (op == NULL) || (op->form != D_DESC_CALC_INFIX) ||
         (_t->count != 3u) )
    {
        return 0;
    }

    binds = d_internal_desc_sum_binds(_w, _t->items[1]);
    as_is = (binds > op->precedence) ||
            ( (binds == op->precedence) && !op->right &&
              (_t->items[1]->count <= 3u) );

    if ( !as_is && !_group )
    {
        return 0;
    }

    return ( as_is ? d_internal_desc_say_sum(_w, _t->items[1],
                                             D_INTERNAL_DESC_SUM_LEFT)
                   : d_internal_desc_sum_group(_w, _t->items[1]) ) &&
           d_internal_desc_sum_words(_w, op->sense) &&
           d_internal_desc_sum_right(_w, _t->items[2], _at, op->precedence,
                                     op->right);
}

/*
d_internal_desc_say_sum
  A sum's tree, said (desc_calc.h): a number as a value is; a sign's part
"the negative of X", or "negative" and a group before an operator, a
number made negative; an operation between its operands where its left one
stands as it is, else in its explicit form where nothing follows that would
read on into it, else between its operands with the left grouped; and
anything else in a group. What it says reads back as the same tree.
*/
static int
d_internal_desc_say_sum(
    struct dj_internal_desc_writer*   _w,
    const struct dj_desc_term*        _t,
    unsigned                          _at
)
{
    const struct dj_desc_calc_op*   op = d_internal_desc_sum_op(_w, _t);
    struct dj_desc_term             negative;
    size_t                          mark = _w->count;

    if (_t->kind == D_DESC_TERM_NUMBER)
    {
        return d_internal_desc_say_number(_w, _t, 0);
    }

    if (op == NULL)
    {
        return 0;
    }

    if ( (op->form == D_DESC_CALC_PREFIX) && (_t->count == 2u) )
    {
        if (_t->items[1]->kind == D_DESC_TERM_NUMBER)
        {
            negative               = *_t->items[1];
            negative.number.digits = -negative.number.digits;

            return d_internal_desc_say_number(_w, &negative, 0);
        }

        if (d_internal_desc_sum_open(_w, _t, _at))
        {
            return 1;
        }

        _w->count = mark;

        return d_internal_desc_sum_words(_w, op->sense) &&
               d_internal_desc_sum_group(_w, _t->items[1]);
    }

    if (d_internal_desc_sum_infix(_w, _t, _at, 0))
    {
        return 1;
    }

    _w->count = mark;

    if (d_internal_desc_sum_open(_w, _t, _at))
    {
        return 1;
    }

    _w->count = mark;

    if (d_internal_desc_sum_infix(_w, _t, _at, 1))
    {
        return 1;
    }

    _w->count = mark;

    return d_internal_desc_sum_group(_w, _t);
}

/*
d_internal_desc_say_taken_number
  A number where a construction takes one: a sum, said where it stands,
nothing of it after; or a count, agreeing with its noun (duae, une, duos)
after what its own slot wants ({number.acc}).
*/
static int
d_internal_desc_say_taken_number(
    struct dj_internal_desc_writer*      _w,
    const struct dj_desc_construction*   _x,
    const struct dj_desc_elem*           _e,
    const struct dj_desc_term*           _term,
    const struct dj_desc_term* const*    _bound
)
{
    dj_desc_features   saved;
    int                said;

    if (d_desc_calc_is(_w->session, _term))
    {
        return d_internal_desc_say_sum(_w, _term->items[1],
                                       D_INTERNAL_DESC_SUM_END);
    }

    saved       = _w->context;
    _w->context = d_desc_features_merge(
                      _w->session->language, _e->want,
                      d_desc_features_merge(
                          _w->session->language,
                          d_internal_desc_count_gender(_w, _x, _e, _bound),
                          saved));
    said        = d_internal_desc_say_number(
                      _w, _term, d_internal_desc_counts(_w, _x, _e));
    _w->context = saved;

    return said;
}

static int
d_internal_desc_say_item(
    struct dj_internal_desc_writer*      _w,
    const struct dj_desc_construction*   _x,
    const struct dj_desc_elem*           _e,
    const struct dj_desc_term*           _term,
    const struct dj_desc_term* const*    _bound
)
{
    const char*        text;
    size_t             size;
    char*              quoted;
    dj_desc_features   saved;
    int                said;

    if (_term == NULL)
    {
        return 0;
    }

    // a category's words agree with what its slot wants and agrees with,
    // and with what the slot around it wanted, where it says nothing
    if (_e->take & D_DESC_TAKE_CATEGORY)
    {
        saved       = _w->context;
        _w->context = _e->want;

        if (_e->agree != 0u)
        {
            _w->context = d_desc_features_merge(
                              _w->session->language, _w->context,
                              d_internal_desc_slot_features(
                                  _w, _x, _e->agree - 1u, _bound));
        }

        _w->context = d_desc_features_merge(_w->session->language,
                                            _w->context, saved);
        said        = d_internal_desc_say(_w, _term, _e->take & 0xFFu);
        _w->context = saved;

        return said;
    }

    switch (_e->take)
    {
        case D_DESC_TAKE_NUMBER:
            return d_internal_desc_say_taken_number(_w, _x, _e, _term,
                                                    _bound);

        case D_DESC_TAKE_TEXT:
            if (_term->kind != D_DESC_TERM_TEXT)
            {
                return 0;
            }

            text   = d_desc_symbol_text(_w->session, _term->symbol);
            size   = strlen(text);
            quoted = (char*)d_desc_arena_get(_w->session->scratch,
                                             size + 3u);

            if (quoted == NULL)
            {
                return 0;
            }

            quoted[0] = '"';
            memcpy(quoted + 1, text, size);
            quoted[size + 1u] = '"';

            return d_internal_desc_put(_w, quoted, size + 2u,
                                       D_INTERNAL_DESC_SAY_TEXT, 0);

        case D_DESC_TAKE_WORD:
            if (_term->kind != D_DESC_TERM_SYMBOL)
            {
                return 0;
            }

            text = d_desc_symbol_text(_w->session, _term->symbol);

            return d_internal_desc_put(_w, text, strlen(text),
                                       D_INTERNAL_DESC_SAY_WORD, 0);

        case D_DESC_TAKE_NAME:
            if ( (_term->kind != D_DESC_TERM_LIST) || (_term->count < 2u) )
            {
                return 0;
            }

            return d_internal_desc_say_word(_w, _x, _e, _term->items[1],
                                            _bound);

        default:
            return d_internal_desc_say_word(_w, _x, _e, _term, _bound);
    }
}

static int
d_internal_desc_say_list(
    struct dj_internal_desc_writer*      _w,
    const struct dj_desc_construction*   _x,
    const struct dj_desc_elem*           _e,
    const struct dj_desc_term*           _term,
    const struct dj_desc_term* const*    _bound
)
{
    size_t i;
    int    join = (_e->symbol == _e->separator);

    if ( (_term == NULL) || (_term->kind != D_DESC_TERM_LIST) ||
         (_term->count < ((_e->mode & D_DESC_MODE_ONE) ? 1u : 2u)) )
    {
        return 0;
    }

    for (i = 0; i < _term->count; ++i)
    {
        if (i != 0u)
        {
            if (join || (i + 1u < _term->count))
            {
                if (!d_internal_desc_put_literal(_w, _e->separator))
                {
                    return 0;
                }
            }
            else
            {
                if ( (_term->count > 2u) &&
                     ( (_w->style->serial == D_DESC_SERIAL_ON) ||
                       ( (_w->style->serial == D_DESC_SERIAL_PACK) &&
                         _w->session->language->profile.serial_comma ) ) &&
                     !d_internal_desc_put_literal(_w, _e->separator) )
                {
                    return 0;
                }

                if (!d_internal_desc_put_literal(_w, _e->symbol))
                {
                    return 0;
                }
            }
        }

        if (!d_internal_desc_say_item(_w, _x, _e, _term->items[i], _bound))
        {
            return 0;
        }
    }

    return 1;
}

static uint32_t
d_internal_desc_echoed(
    const struct dj_desc_style*   _style,
    uint32_t                      _name,
    int*                          _found
)
{
    size_t i;

    *_found = 0;

    if (_style->seen == NULL)
    {
        return 0;
    }

    for (i = 0; i < _style->seen->used; ++i)
    {
        if (_style->seen->names[i] == _name)
        {
            *_found = 1;

            return _style->seen->choices[i];
        }
    }

    return 0;
}

static int
d_internal_desc_say_pattern(
    struct dj_internal_desc_writer*      _w,
    const struct dj_desc_construction*   _x,
    size_t                               _lo,
    size_t                               _hi,
    const struct dj_desc_term* const*    _bound,
    uint32_t                             _choices
)
{
    const struct dj_desc_grammar*   g = &_w->session->grammar;
    const struct dj_desc_elem*      e;
    size_t                          i;
    size_t                          k;
    size_t                          lo;
    unsigned                        alternative;
    unsigned                        want;
    unsigned                        plural;

    for (i = _lo; i < _hi; ++i)
    {
        e = &g->elems[i];

        switch (e->type)
        {
            case D_DESC_ELEM_LIT:
                if (!d_internal_desc_put_literal(_w, e->symbol))
                {
                    return 0;
                }

                break;

            case D_DESC_ELEM_ART:
                if (!d_internal_desc_put(_w, "a", 1,
                                         D_INTERNAL_DESC_SAY_ART, 0))
                {
                    return 0;
                }

                break;

            case D_DESC_ELEM_AGREE:
                plural = d_internal_desc_slot_plural(_w, _x, e->agree - 1u,
                                                     _bound);

                if (!d_internal_desc_put_literal(_w, (plural == 1u)
                                                           ? e->separator
                                                           : e->symbol))
                {
                    return 0;
                }

                break;

            case D_DESC_ELEM_SLOT:
                if (!d_internal_desc_say_item(_w, _x, e, _bound[e->slot],
                                              _bound))
                {
                    return 0;
                }

                break;

            case D_DESC_ELEM_LEMMA:
                if (!d_internal_desc_say_lemma(_w, _x, e, _bound))
                {
                    return 0;
                }

                break;

            case D_DESC_ELEM_LIST:
                if (!d_internal_desc_say_list(_w, _x, e, _bound[e->slot],
                                              _bound))
                {
                    return 0;
                }

                break;

            case D_DESC_ELEM_MANY:
                if (_bound[e->slot] == NULL)
                {
                    break;
                }

                for (k = 0; k < _bound[e->slot]->count; ++k)
                {
                    if (!d_internal_desc_say_item(_w, _x, e,
                                                  _bound[e->slot]->items[k],
                                                  _bound))
                    {
                        return 0;
                    }
                }

                break;

            case D_DESC_ELEM_OPT:
                // said only when the reader saw it said
                if ( (_choices & ((uint32_t)1u << e->bit)) &&
                     !d_internal_desc_say_pattern(_w, _x, e->lo, e->hi,
                                                  _bound, _choices) )
                {
                    return 0;
                }

                i = (size_t)e->hi - 1u;

                break;

            case D_DESC_ELEM_ALT:
                want = (unsigned)((_choices >> e->bit) & 3u);

                for (lo = e->lo, alternative = 0, k = e->lo; k <= e->hi; ++k)
                {
                    if ( (k < e->hi) &&
                         !( (g->elems[k].type == D_DESC_ELEM_LIT) &&
                            (g->elems[k].symbol == 0u) ) )
                    {
                        continue;
                    }

                    if (alternative == want)
                    {
                        if (!d_internal_desc_say_pattern(_w, _x, lo, k,
                                                         _bound, _choices))
                        {
                            return 0;
                        }

                        break;
                    }

                    lo = k + 1u;
                    ++alternative;
                }

                i = (size_t)e->hi - 1u;

                break;

            default:
                break;
        }
    }

    return 1;
}

/*
d_internal_desc_rank
  Lower is tried first: preferred by the style; then, the more of its meaning
fixed the sooner, echoed, then of the style's tone, then of no tone, then of
another. Echo chooses between ways of saying the same thing; that the reader
used "sur {COORD}" for "sur la pile" says nothing against "au sommet".
*/
static int
d_internal_desc_rank(
    struct dj_internal_desc_writer*      _w,
    const struct dj_desc_construction*   _x
)
{
    const char* name = d_desc_symbol_text(_w->session, _x->name);
    size_t      i;
    int         found;

    int         unfixed = (255 - (int)_x->fixed) * 8;

    if (_w->style->prefer != NULL)
    {
        for (i = 0; _w->style->prefer[i] != NULL; ++i)
        {
            if (strcmp(_w->style->prefer[i], name) == 0)
            {
                return 0;
            }
        }
    }

    (void)d_internal_desc_echoed(_w->style, _x->name, &found);

    if (found)
    {
        return unfixed + 1;
    }

    if (_x->tone == _w->style->tone)
    {
        return unfixed + 2;
    }

    return unfixed + ((_x->tone == 0u) ? 3 : 4);
}

static int
d_internal_desc_say(
    struct dj_internal_desc_writer*   _w,
    const struct dj_desc_term*        _term,
    unsigned                          _category
)
{
    const struct dj_desc_grammar*        g = &_w->session->grammar;
    const struct dj_desc_construction*   x;
    const struct dj_desc_term*           bound[D_CFG_DESC_SLOTS];
    size_t                               order[256];
    long                                 ranks[256];
    long                                 swap;
    size_t                               count = 0;
    size_t                               mark;
    size_t                               i;
    size_t                               k;
    size_t                               t;
    uint32_t                             head = d_desc_term_head(_term);
    uint32_t                             choices;
    int                                  found;

    if ( (_term == NULL) || (++_w->depth > 48) )
    {
        --_w->depth;

        return 0;
    }

    // the constructions that could, in the order to try them
    for (i = 0; (i < g->count) && (count < 256u); ++i)
    {
        x = &g->constructions[i];

        if ( (x->category != _category) || (x->use == D_DESC_USE_READ) ||
             ((x->head != 0u) && (x->head != head)) )
        {
            continue;
        }

        order[count] = i;
        // spaced so that any rank fits between two tiers
        ranks[count] = (long)d_internal_desc_rank(_w, x) * 65536L +
                       (long)x->rank;

        for (k = count; (k > 0u) && (ranks[k - 1u] > ranks[k]); --k)
        {
            t                = order[k];
            order[k]         = order[k - 1u];
            order[k - 1u]    = t;
            swap             = ranks[k];
            ranks[k]         = ranks[k - 1u];
            ranks[k - 1u]    = swap;
        }

        ++count;
    }

    for (i = 0; i < count; ++i)
    {
        x = &g->constructions[order[i]];
        memset((void*)bound, 0, sizeof(bound));

        if (!d_internal_desc_fit(_w, x, x->meaning, _term, bound))
        {
            continue;
        }

        mark    = _w->count;
        choices = d_internal_desc_echoed(_w->style, x->name, &found);

        if (d_internal_desc_say_pattern(_w, x, x->lo, x->hi, bound,
                                        choices))
        {
            --_w->depth;

            return 1;
        }

        _w->count = mark;
    }

    --_w->depth;

    return 0;
}


//==============================================================================
// 5.  THE TEXT
//==============================================================================

// writes _text at *_at, a whole character at a time, and counts it whether
// it fits or not; what is written stays terminated, and is never cut inside
// a character: once one does not fit, no later one can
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
    size_t n;

    while (i < _size)
    {
        n = d_desc_char_at(_text, _size, i, NULL);

        if (*_at + n < _capacity)
        {
            memcpy(_out + *_at, _text + i, n);
            _out[*_at + n] = '\0';
        }

        *_at += n;
        i    += n;
    }

    return;
}

// the words of a sentence as they meet on the page
struct dj_internal_desc_page
{
    const char* text[D_INTERNAL_DESC_SAY_TOKENS];
    size_t      size[D_INTERNAL_DESC_SAY_TOKENS];     // 0: dropped
    uint8_t     glued[D_INTERNAL_DESC_SAY_TOKENS];    // no space before
};

// whether a word begins with a sound a word before it elides to: a vowel,
// or one of the language's own ("é", "h")
static int
d_internal_desc_vowel_first(
    const struct dj_desc_orthography*   _o,
    const char*                         _text,
    size_t                              _size
)
{
    const char* const* v;
    size_t             n;

    if ( (_size != 0u) && (strchr("aeiouyAEIOUY", _text[0]) != NULL) )
    {
        return 1;
    }

    for (v = _o->vowels; (v != NULL) && (*v != NULL); ++v)
    {
        n = strlen(*v);

        if ( (n <= _size) && (memcmp(_text, *v, n) == 0) )
        {
            return 1;
        }
    }

    return 0;
}

// whether a said word is a word, for what meets it
static int
d_internal_desc_wordlike(
    unsigned _kind
)
{
    return (_kind == D_INTERNAL_DESC_SAY_WORD) ||
           (_kind == D_INTERNAL_DESC_SAY_NAME) ||
           (_kind == D_INTERNAL_DESC_SAY_WORDS) ||
           (_kind == D_INTERNAL_DESC_SAY_ART);
}

/*
d_internal_desc_meet
  The language's orthography done, on the words said: the article chosen by
the word after it; a word that elides before a vowel elided and glued on
("j'ai"); two words a contraction stands for contracted ("au"); an enclitic
glued onto the word before ("estne"); a hyphen glued both ways.
*/
static int
d_internal_desc_meet(
    struct dj_internal_desc_writer*   _w,
    struct dj_internal_desc_page*     _page
)
{
    const struct dj_desc_language*      language = _w->session->language;
    const struct dj_desc_orthography*   o        = &language->orthography;
    const struct dj_internal_desc_said* s;
    const char* const*                  pair;
    const char*                         article;
    char                                both[128];
    size_t                              i;
    size_t                              n;

    for (i = 0; i < _w->count; ++i)
    {
        s               = &_w->said[i];
        _page->text[i]  = s->text;
        _page->size[i]  = s->size;
        _page->glued[i] = 0u;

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

        if ( (s->kind == D_INTERNAL_DESC_SAY_JOIN) ||
             ( (i != 0u) &&
               (_w->said[i - 1u].kind == D_INTERNAL_DESC_SAY_JOIN) ) ||
             ( (i != 0u) &&
               (_w->said[i - 1u].kind == D_INTERNAL_DESC_SAY_OPEN) ) )
        {
            _page->glued[i] = 1u;
        }

        // an enclitic, said as "-ne", onto the word before
        if ( (s->size > 1u) && (s->text[0] == '-') && (i != 0u) )
        {
            for (pair = o->enclitics; (pair != NULL) && (*pair != NULL);
                 ++pair)
            {
                if ( (strlen(*pair) == s->size - 1u) &&
                     (memcmp(*pair, s->text + 1, s->size - 1u) == 0) )
                {
                    _page->text[i]  = s->text + 1;
                    _page->size[i]  = s->size - 1u;
                    _page->glued[i] = 1u;

                    break;
                }
            }
        }
    }

    // elisions: "je" before "ai" is "j'", and what follows is glued on
    for (i = 0; i + 1u < _w->count; ++i)
    {
        if ( !d_internal_desc_wordlike(_w->said[i].kind) ||
             !d_internal_desc_wordlike(_w->said[i + 1u].kind) ||
             (_w->said[i + 1u].flags & D_DESC_FLAG_ASPIRATE) ||
             !d_internal_desc_vowel_first(o, _page->text[i + 1u],
                                          _page->size[i + 1u]) )
        {
            continue;
        }

        for (pair = o->elisions; (pair != NULL) && (pair[0] != NULL);
             pair += 2)
        {
            if ( (strlen(pair[1]) == _page->size[i]) &&
                 (memcmp(pair[1], _page->text[i], _page->size[i]) == 0) )
            {
                _page->text[i]       = pair[0];
                _page->size[i]       = strlen(pair[0]);
                _page->glued[i + 1u] = 1u;

                break;
            }
        }
    }

    // a word ending in an apostrophe, as an elided form is, is glued on to
    for (i = 0; i + 1u < _w->count; ++i)
    {
        if ( (_page->size[i] != 0u) &&
             (_page->text[i][_page->size[i] - 1u] == '\'') )
        {
            _page->glued[i + 1u] = 1u;
        }
    }

    // contractions: "à le" is "au", where neither was elided or glued
    for (i = 0; i + 1u < _w->count; ++i)
    {
        if ( !d_internal_desc_wordlike(_w->said[i].kind) ||
             !d_internal_desc_wordlike(_w->said[i + 1u].kind) ||
             _page->glued[i + 1u] || (_page->size[i] == 0u) ||
             (_page->size[i] + _page->size[i + 1u] + 2u > sizeof(both)) )
        {
            continue;
        }

        n = _page->size[i];
        memcpy(both, _page->text[i], n);
        both[n] = ' ';
        memcpy(both + n + 1u, _page->text[i + 1u], _page->size[i + 1u]);
        both[n + 1u + _page->size[i + 1u]] = '\0';

        for (pair = o->contractions; (pair != NULL) && (pair[0] != NULL);
             pair += 2)
        {
            if (strcmp(pair[1], both) == 0)
            {
                _page->text[i]      = pair[0];
                _page->size[i]      = strlen(pair[0]);
                _page->size[i + 1u] = 0u;

                break;
            }
        }
    }

    return 1;
}

// writes a word with its first letter a capital, as d_desc_upper_code
// makes one: ASCII's, Latin-1's and the ligature oe's
static void
d_internal_desc_capital(
    char*       _out,
    size_t      _capacity,
    size_t*     _at,
    const char* _text,
    size_t      _size
)
{
    char     first[4];
    uint32_t code = 0;
    size_t   n    = d_desc_char_at(_text, _size, 0, &code);
    size_t   m    = 0;

    if (n != 0u)
    {
        m = d_text_emoji_utf8_encode(d_desc_upper_code(code), first);
    }

    // an empty word, or one whose first byte is not UTF-8, as it is
    if ( (m == 0u) || (m != n) )
    {
        d_internal_desc_out(_out, _capacity, _at, _text, _size);

        return;
    }

    d_internal_desc_out(_out, _capacity, _at, first, m);
    d_internal_desc_out(_out, _capacity, _at, _text + n, _size - n);

    return;
}

/*
d_internal_desc_say_commas
  A comma a mark follows is left out, the mark closing what it would: a
sum's group before "; 5 is on top" or before the sentence's own mark, which
a sentence or a question has where the style gives marks ("... the quantity
7 modulo 3."); desc_calc.c reads a group closed where its sum ends.
*/
static void
d_internal_desc_say_commas(
    const struct dj_internal_desc_writer*   _w,
    struct dj_internal_desc_page*           _page,
    const struct dj_desc_style*             _style,
    uint32_t                                _category
)
{
    const struct dj_desc_grammar*   grammar = &_w->session->grammar;
    size_t                          i;
    size_t                          next    = _w->count;   // the next kept
    int                             marked;

    marked = _style->marks && ( (_category == grammar->sentence) ||
                                (_category == grammar->question) );

    for (i = _w->count; i-- > 0u; )
    {
        if (_page->size[i] == 0u)
        {
            continue;
        }

        if ( (_w->said[i].kind == D_INTERNAL_DESC_SAY_MARK) &&
             (_page->size[i] == 1u) && (_page->text[i][0] == ',') &&
             ( ( (next == _w->count) && marked ) ||
               ( (next < _w->count) &&
                 (_w->said[next].kind == D_INTERNAL_DESC_SAY_MARK) &&
                 (strchr(";:.?!", _page->text[next][0]) != NULL) ) ) )
        {
            _page->size[i] = 0u;

            continue;
        }

        next = i;
    }

    return;
}

size_t
d_desc_say_in(
    struct dj_desc*               _session,
    const struct dj_desc_term*    _term,
    uint32_t                      _category,
    const struct dj_desc_style*   _style,
    char*                         _out,
    size_t                        _capacity
)
{
    struct dj_internal_desc_writer*       w;
    const struct dj_internal_desc_said*   s;
    struct dj_internal_desc_page          page;
    const char*                           space_before;
    const char*                           space;
    const char*                           mark;
    size_t                                at = 0;
    size_t                                i;
    const char*                           head;

    w = (struct dj_internal_desc_writer*)d_desc_arena_get(
            _session->scratch, sizeof(*w));

    if ( (w == NULL) || (_style == NULL) )
    {
        return 0;
    }

    w->session   = _session;
    w->style     = _style;
    space_before = (_session->language->orthography.space_before != NULL)
                       ? _session->language->orthography.space_before : "";
    space        = (_session->language->orthography.space != NULL)
                       ? _session->language->orthography.space : " ";

    if ( !d_internal_desc_say(w, _term, _category) || w->full )
    {
        if (_capacity != 0u)
        {
            _out[0] = '\0';
        }

        return 0;
    }

    if (!d_internal_desc_meet(w, &page))
    {
        if (_capacity != 0u)
        {
            _out[0] = '\0';
        }

        return 0;
    }

    if (_capacity != 0u)
    {
        _out[0] = '\0';
    }

    d_internal_desc_say_commas(w, &page, _style, _category);

    for (i = 0; i < w->count; ++i)
    {
        s = &w->said[i];

        if (page.size[i] == 0u)
        {
            continue;
        }

        // a space before every word but the first, a mark, a word glued
        // on, or what follows an opening or an elision; the language's
        // space before the marks that take one
        if ( (at != 0u) && !page.glued[i] )
        {
            if (s->kind == D_INTERNAL_DESC_SAY_MARK)
            {
                if (strchr(space_before, page.text[i][0]) != NULL)
                {
                    d_internal_desc_out(_out, _capacity, &at, space,
                                        strlen(space));
                }
            }
            else
            {
                d_internal_desc_out(_out, _capacity, &at, " ", 1);
            }
        }

        // a sentence's first word takes its capital; a name does not
        if ( (at == 0u) && _style->capitals &&
             ( (s->kind == D_INTERNAL_DESC_SAY_WORD) ||
               (s->kind == D_INTERNAL_DESC_SAY_WORDS) ||
               (s->kind == D_INTERNAL_DESC_SAY_ART) ) )
        {
            d_internal_desc_capital(_out, _capacity, &at, page.text[i],
                                    page.size[i]);

            continue;
        }

        d_internal_desc_out(_out, _capacity, &at, page.text[i],
                            page.size[i]);
    }

    // its mark: a question's "?", any other sentence's "."
    head = d_desc_symbol_text(_session, d_desc_term_head(_term));

    if ( _style->marks && (w->count != 0u) &&
         ( (_category == _session->grammar.sentence) ||
           (_category == _session->grammar.question) ) )
    {
        mark = (strcmp(head, "question") == 0) ? "?" : ".";

        if (strchr(space_before, mark[0]) != NULL)
        {
            d_internal_desc_out(_out, _capacity, &at, space, strlen(space));
        }

        d_internal_desc_out(_out, _capacity, &at, mark, 1);
    }

    // past _capacity, the text stays as d_internal_desc_out ended it
    if (at < _capacity)
    {
        _out[at] = '\0';
    }

    return at;
}

/*
d_desc_say
  A statement or a command is written as a sentence (S), a question as a
question (Q); any other term by the first category that can say it.
*/
size_t
d_desc_say(
    struct dj_desc*               _session,
    const struct dj_desc_term*    _term,
    const struct dj_desc_style*   _style,
    char*                         _out,
    size_t                        _capacity
)
{
    struct dj_desc_style   style;
    const char*            head;
    size_t                 size;
    size_t                 c;

    if ( (_session == NULL) || (_term == NULL) ||
         ((_out == NULL) && (_capacity != 0u)) )
    {
        return 0;
    }

    if (_style == NULL)
    {
        d_desc_style_default(_session, &style);
        _style = &style;
    }

    head = d_desc_symbol_text(_session, d_desc_term_head(_term));

    if ( (strcmp(head, "statement") == 0) || (strcmp(head, "command") == 0) )
    {
        return d_desc_say_in(_session, _term, _session->grammar.sentence,
                             _style, _out, _capacity);
    }

    if (strcmp(head, "question") == 0)
    {
        return d_desc_say_in(_session, _term, _session->grammar.question,
                             _style, _out, _capacity);
    }

    for (c = 0; c < _session->grammar.category_count; ++c)
    {
        size = d_desc_say_in(_session, _term, (uint32_t)c, _style, _out,
                             _capacity);

        if (size != 0u)
        {
            return size;
        }
    }

    return 0;
}
