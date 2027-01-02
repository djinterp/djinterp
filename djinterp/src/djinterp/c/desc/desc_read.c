/*******************************************************************************
* djinterp [desc]                                                    desc_read.c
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
* not kept ("the stack are") 2, a pronoun read in a case or shape its slot
* does not ask ("vous lui aidez") 2 (DS185 A), and a construction its own
* cost. Where reading fails, the furthest token reached and what was
* expected there are kept, for the message.
*   This is the chart reader, which step 5's parser (desc_glr.c) replaced. It
* reads only when a session is told to (D_DESC_READER_CHART), as the oracle
* the parser is checked against (DS8 A), and never a grammar whose category
* can begin with itself, which the parser reads. Section 8 gives the parser
* the reader's own matching at a token, what it says it expected there, and
* its reading of a construction, a list, a join and a run from what their
* pieces read, so the two read alike.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_read.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./desc_internal.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <string.h>  // memcpy, memset, strcmp
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint8_t,
                                                       // uint16_t, uint32_t


//==============================================================================
// 1.  STATES AND RESULTS
//==============================================================================

// D_INTERNAL_DESC_AGREES
//   constant: the most agreements one way of reading records.
#define D_INTERNAL_DESC_AGREES     8u

// D_INTERNAL_DESC_NONE
//   constant: no integer: a number that is none, or a tally's bound with no
// number yet.
#define D_INTERNAL_DESC_NONE       ((int64_t)0x7FFFFFFFFFFFFFFFll)

// D_INTERNAL_DESC_LEXEMES
//   constant: the most lexemes a token begins, through every layer, and the
// most senses in other domains a spot gives.
#define D_INTERNAL_DESC_LEXEMES    48u

// D_INTERNAL_DESC_ROUNDS
//   constant: the most rounds a list or a run reads, each one item more.
#define D_INTERNAL_DESC_ROUNDS     64u

// dj_internal_desc_state
//   struct: a way of reading a construction, part way through its pattern.
// Each agreement records the slot agreed with and what agrees with it: its
// number, its features, and for a word its entry, its form and the features
// its slot wants.
struct dj_internal_desc_state
{
    struct dj_internal_desc_state*   next;      // the next way, in a list
    const struct dj_desc_term*       slot[D_CFG_DESC_SLOTS];
                                                // each slot's term, NULL
                                                // until it is filled
    const struct dj_desc_trace*      trace[D_CFG_DESC_SLOTS];
                                                // each slot's trace
    uint8_t                          plural[D_CFG_DESC_SLOTS];
                                                // each slot's number: 0
                                                // one, 1 more, 2 neither
    uint8_t                          counted[D_CFG_DESC_SLOTS];
                                                // 1: a bare number already
                                                // a count
    dj_desc_features                 features[D_CFG_DESC_SLOTS];
                                                // each slot's features
    uint8_t                          agree_slot[D_INTERNAL_DESC_AGREES];
                                                // the slot agreed with
    uint8_t                          agree_seen[D_INTERNAL_DESC_AGREES];
                                                // the number of what agrees
    uint8_t                          agree_form[D_INTERNAL_DESC_AGREES];
                                                // a word's form
    dj_desc_features                 agree_features[D_INTERNAL_DESC_AGREES];
                                                // its features
    dj_desc_features                 agree_want[D_INTERNAL_DESC_AGREES];
                                                // what its slot wants
    const struct dj_desc_entry*      agree_entry[D_INTERNAL_DESC_AGREES];
                                                // a word's entry, or NULL
    uint8_t                          agrees;    // how many agreements
    const struct dj_desc_entry*      verb;      // the last verb a slot read,
                                                // or NULL (DS196 A)
    const struct dj_desc_construction*
                                     astray;    // what read an infinitive said
                                                // after another word than its
                                                // verb's, or NULL
    dj_desc_features                 lemmas;    // the features its lemma
                                                // words were read in
    uint8_t                          serial;    // the serial comma: 0 none
                                                // seen, 1 left out, 2 said
    uint8_t                          grouping;  // 1 digits that should be
                                                // grouped, 2 grouped
    uint32_t                         choices;   // each option's bits: said,
                                                // or the alternative read
    struct dj_desc_tally             values;    // the numbers read as values
    struct dj_desc_tally             counts;    // the numbers read as counts
    uint16_t                         pos;       // the token it is at
    uint16_t                         penalty;   // its penalty so far
};

// dj_internal_desc_states
//   struct: ways of reading, a list in turn.
struct dj_internal_desc_states
{
    struct dj_internal_desc_state*   head;  // the first, or NULL
    struct dj_internal_desc_state*   tail;  // the last, or NULL
};

// dj_internal_desc_results
//   struct: results, a list in turn.
struct dj_internal_desc_results
{
    struct dj_desc_result*   head;  // the first, or NULL
    struct dj_desc_result*   tail;  // the last, or NULL
};

// dj_internal_desc_reader
//   struct: one reading: the session, and the chart it reads with.
struct dj_internal_desc_reader
{
    struct dj_desc*         session;  // the session
    struct dj_desc_chart*   chart;    // the chart
};

/**
 * @brief Adds a way of reading to the end of a list.
 *
 * @param[in,out] _list   the list.
 * @param[in,out] _state  the way: its next made NULL.
 */
static void
d_internal_desc_add_state(
    struct dj_internal_desc_states* _list,
    struct dj_internal_desc_state*  _state
)
{
    _state->next = NULL;

    // after the last, if there is one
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

/**
 * @brief A copy of a way of reading in the scratch, in no list.
 *
 * @param[in,out] _r      the reading: its chart spent when the scratch is.
 * @param[in]     _state  the way.
 * @return the copy, or `NULL` when the scratch is spent.
 */
static struct dj_internal_desc_state*
d_internal_desc_copy_state(
    struct dj_internal_desc_reader*      _r,
    const struct dj_internal_desc_state* _state
)
{
    struct dj_internal_desc_state* copy =
        (struct dj_internal_desc_state*)d_desc_internal_arena_get(
            _r->session->scratch,
            sizeof(*copy));

    // no scratch for the copy
    if (copy == NULL)
    {
        _r->chart->spent = 1;

        return NULL;
    }

    memcpy(copy,
           _state,
           sizeof(*copy));
    copy->next = NULL;

    return copy;
}

/**
 * @brief Adds a result to the end of a list.
 *
 * @param[in,out] _list    the list.
 * @param[in,out] _result  the result: its next made NULL.
 */
static void
d_internal_desc_add_result(
    struct dj_internal_desc_results* _list,
    struct dj_desc_result*           _result
)
{
    _result->next = NULL;

    // after the last, if there is one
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

/**
 * @brief Prepares a tally of no numbers.
 *
 * @param[out] _tally  the tally.
 */
static void
d_internal_desc_tally_open(
    struct dj_desc_tally* _tally
)
{
    memset(_tally,
           0,
           sizeof(*_tally));
    _tally->words_most   = -1;
    _tally->digits_least = D_INTERNAL_DESC_NONE;

    return;
}

/**
 * @brief Adds one tally's numbers to another's.
 *
 * @param[in,out] _into  the tally added to.
 * @param[in]     _from  the tally added.
 */
static void
d_internal_desc_tally_add(
    struct dj_desc_tally*       _into,
    const struct dj_desc_tally* _from
)
{
    _into->forms = (uint8_t)(_into->forms | _from->forms);

    // the most in words, of both
    if (_from->words_most > _into->words_most)
    {
        _into->words_most = _from->words_most;
    }

    // the least in digits, of both
    if (_from->digits_least < _into->digits_least)
    {
        _into->digits_least = _from->digits_least;
    }

    return;
}

/**
 * @brief Adds a number read to a tally, by the form it was read in: words or
 *        digits.
 *
 * @param[in,out] _tally   the tally.
 * @param[in]     _number  the number.
 */
static void
d_internal_desc_tally_number(
    struct dj_desc_tally*        _tally,
    const struct dj_desc_number* _number
)
{
    int64_t integer = 0;

    // a number that is not whole counts as none
    if (d_desc_internal_number_integer(_number,
                                       &integer) != 0)
    {
        integer = D_INTERNAL_DESC_NONE;
    }

    // seen in words
    if (_number->form == D_DESC_NUMBER_WORDS)
    {
        _tally->forms = (uint8_t)(_tally->forms | D_DESC_TALLY_WORDS);

        // the most in words so far
        if (integer > _tally->words_most)
        {
            _tally->words_most = integer;
        }
    }
    else if (_number->form == D_DESC_NUMBER_DIGITS)
    {
        _tally->forms = (uint8_t)(_tally->forms | D_DESC_TALLY_DIGITS);

        // the least in digits so far
        if (integer < _tally->digits_least)
        {
            _tally->digits_least = integer;
        }
    }

    return;
}

/**
 * @brief A result in the scratch: a term read up to a token, its penalty and
 *        its number, with tallies of no numbers.
 *
 * @param[in,out] _r        the reading: its chart spent when the scratch is.
 * @param[in]     _end      the token past the last it read.
 * @param[in]     _term     its term, or `NULL` when the term could not be made.
 * @param[in]     _penalty  its penalty.
 * @param[in]     _plural   its number: 0 one, 1 more, 2 neither.
 * @return the result, or `NULL` for no term or a spent scratch.
 */
static struct dj_desc_result*
d_internal_desc_result(
    struct dj_internal_desc_reader* _r,
    size_t                          _end,
    const struct dj_desc_term*      _term,
    unsigned                        _penalty,
    unsigned                        _plural
)
{
    struct dj_desc_result* result =
        (struct dj_desc_result*)d_desc_internal_arena_get(_r->session->scratch,
                                                          sizeof(*result));

    // no scratch for the result, or no term
    if ( (result == NULL) ||
         (_term == NULL) )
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

/**
 * @brief The token at a place in the sentence.
 *
 * @param[in] _r   the reading.
 * @param[in] _at  the place.
 * @return the token, or `NULL` past the last.
 */
static const struct dj_desc_token*
d_internal_desc_token(
    const struct dj_internal_desc_reader* _r,
    size_t                                _at
)
{
    return (_at < _r->chart->count) ? &_r->chart->tokens[_at] : NULL;
}

/**
 * @brief The name a function word's category goes by in what reading expected -
 *        "a determiner", "a preposition", "a conjunction" - as a symbol.
 *
 * @param[in,out] _r         the reading: the name's symbol.
 * @param[in]     _category  the category.
 * @return the symbol, or 0 for another category, whose words are named
 *         themselves.
 */
static uint32_t
d_internal_desc_class(
    struct dj_internal_desc_reader* _r,
    unsigned                        _category
)
{
    const char* name = NULL;

    // a determiner, preposition or conjunction is named by its class
    switch (_category)
    {
        case D_DESC_CATEGORY_DET:
            name = d_desc_message(_r->session,
                                  D_DESC_MESSAGE_DET);
            break;
        case D_DESC_CATEGORY_PREP:
            name = d_desc_message(_r->session,
                                  D_DESC_MESSAGE_PREP);
            break;
        case D_DESC_CATEGORY_CONJ:
            name = d_desc_message(_r->session,
                                  D_DESC_MESSAGE_CONJ);
            break;
        default:
            return 0u;
    }

    return d_desc_symbol(_r->session,
                         name,
                         strlen(name));
}

/**
 * @brief Keeps what was expected at the furthest token reading reached: a word
 *        the pattern says, or what a slot takes, by its language's name ("a
 *        noun").
 *
 * @note A word the lexicon has as a determiner, a preposition or a conjunction
 *       is kept as that ("a determiner", not 'the', 'a', 'every' ...), and when
 *       the list is full a name takes a word's place: what may come next,
 *       before the words it may be. A quiet chart keeps nothing.
 *
 * @param[in,out] _r     the reading: its chart's furthest token and what was
 *                       expected there.
 * @param[in]     _at    the token.
 * @param[in]     _what  the word's symbol, or the name's; 0 keeps only the
 *                       token.
 * @param[in]     _word  1 for a word, 0 for a name.
 */
static void
d_internal_desc_expect(
    struct dj_internal_desc_reader* _r,
    size_t                          _at,
    uint32_t                        _what,
    int                             _word
)
{
    static const unsigned classes[] =
    {
        D_DESC_CATEGORY_DET, D_DESC_CATEGORY_PREP, D_DESC_CATEGORY_CONJ
    };
    struct dj_desc_chart*           c = _r->chart;
    const struct dj_desc_entry*     entry = NULL;
    const char*                     text = NULL;
    size_t                          i = 0u;
    size_t                          l = 0u;

    if (c->quiet)
    {
        return;
    }

    if (_at > c->far)
    {
        c->far            = _at;
        c->expected_count = 0;
    }

    if ( (_at != c->far) ||
         (_what == 0u) )
    {
        return;
    }

    // a word: named by its class where it is a function word
    if (_word)
    {
        text = d_desc_symbol_text(_r->session,
                                  _what);

        // the word itself, by its lemma through the layers, never by a
        // sense: French's "a" is avoir's, though "un" is the sense a. (A
        // search by sense reads every entry; the parser's failure report
        // can expect a hundred words.)
        for (i = 0;
             ( (_word) &&
               (i < sizeof(classes) / sizeof(classes[0])) );
             ++i)
        {
            for (l = 0; l < _r->session->layer_count; ++l)
            {
                entry = d_desc_lexicon_find(_r->session->layers[l],
                                            text,
                                            classes[i]);

                if ( (entry != NULL) &&
                     (strcmp(entry->lemma,
                             text) == 0) )
                {
                    _what = d_internal_desc_class(_r,
                                                  classes[i]);
                    _word = 0;

                    break;
                }
            }
        }
    }

    uint8_t word = (uint8_t)(_word ? 1u : 0u);

    for (i = 0; i < c->expected_count; ++i)
    {
        if ( (c->expected[i] == _what) &&
             (c->expected_word[i] == word) )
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
    for (i = c->expected_count;
         ( (!word) &&
           (i != 0u) );
         --i)
    {
        if (c->expected_word[i - 1u])
        {
            c->expected[i - 1u]      = _what;
            c->expected_word[i - 1u] = 0u;

            return;
        }
    }

    return;
}


//==============================================================================
// 2.  TERMS READ
//==============================================================================

/**
 * @brief A symbol term of a text, standing on tokens _from to _to.
 *
 * @param[in,out] _r      the reading: the text's symbol.
 * @param[in]     _text   the text.
 * @param[in]     _flags  the term's flags.
 * @param[in]     _from   its first token.
 * @param[in]     _to     the token past its last.
 * @return the term, or `NULL` when the scratch is spent.
 */
static struct dj_desc_term*
d_internal_desc_word_term(
    struct dj_internal_desc_reader* _r,
    const char*                     _text,
    unsigned                        _flags,
    size_t                          _from,
    size_t                          _to
)
{
    const struct dj_desc_token*   first = &_r->chart->tokens[_from];
    const struct dj_desc_token*   last  = &_r->chart->tokens[_to - 1u];

    struct dj_desc_term* term = d_desc_internal_term_new(_r->session->scratch,
                                                         D_DESC_TERM_SYMBOL);

    // no scratch for the term
    if (term == NULL)
    {
        _r->chart->spent = 1;

        return NULL;
    }

    term->symbol = d_desc_symbol(_r->session,
                                 _text,
                                 strlen(_text));
    term->flags  = (uint8_t)_flags;
    term->start  = first->start;
    term->size   = last->start + last->size - first->start;

    return term;
}

/*
d_desc_internal_plural
  An np is more than one with (plural), or with (num N) for N not 1, a sum's
value N among them, by its exact value; (and ...) of two items or more is more
than one; (or ...) and (either ...) are as their last; a number, a text, a
sum, a name, (quantity ...) and any other list are one; a pronoun by its
English word: "they", "we", "these" and "those" more than one, "what", "which"
and "who" neither, any other one. NULL, and any other term, is neither.
*/
unsigned
d_desc_internal_plural(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term
)
{
    struct dj_desc_number        count = { 0 };
    int64_t                      value = 0;

    if (_term == NULL)
    {
        return 2u;
    }

    if ( (_term->kind == D_DESC_TERM_NUMBER)  ||
         (_term->kind == D_DESC_TERM_TEXT)    ||
         (d_desc_calc_is(_session,
                         _term)) )
    {
        return 0u;
    }

    if (_term->kind != D_DESC_TERM_LIST)
    {
        return 2u;
    }

    const char* head = d_desc_symbol_text(_session,
                                          d_desc_term_head(_term));

    if (strcmp(head,
               "np") == 0)
    {
        if (d_desc_term_part(_session,
                             _term,
                             "plural") != NULL)
        {
            return 1u;
        }

        const struct dj_desc_term* num = d_desc_term_part(_session,
                                                          _term,
                                                          "num");

        if ( (num != NULL)       &&
             (num->count == 2u)  &&
             ( (num->items[1]->kind == D_DESC_TERM_NUMBER) ||
               (d_desc_calc_is(_session,
                               num->items[1])) ) )
        {
            return ( (d_desc_calc_value(_session,
                                        num->items[1],
                                        &count) == D_DESC_CALC_EXACT)  &&
                     (d_desc_internal_number_integer(&count,
                                                     &value) == 0)     &&
                     (value == 1) ) ? 0u : 1u;
        }

        return 0u;
    }

    if (strcmp(head,
               "and") == 0)
    {
        return (_term->count > 2u) ? 1u : 0u;
    }

    // the last of several; and a thing said with only, as it is (DS217 A)
    if ( (strcmp(head,
                 "or") == 0)      ||
         (strcmp(head,
                 "either") == 0)  ||
         (strcmp(head,
                 "only") == 0) )
    {
        return d_desc_internal_plural(_session,
                                      _term->items[_term->count - 1u]);
    }

    if ( (strcmp(head,
                 "pronoun") == 0) &&
         (_term->count == 2u) )
    {
        head = d_desc_symbol_text(_session,
                                  _term->items[1]->symbol);

        if ( (strcmp(head,
                     "they") == 0)   ||
             (strcmp(head,
                     "we") == 0)     ||
             (strcmp(head,
                     "these") == 0)  ||
             (strcmp(head,
                     "those") == 0) )
        {
            return 1u;
        }

        return ( (strcmp(head,
                         "what") == 0)   ||
                 (strcmp(head,
                         "which") == 0)  ||
                 (strcmp(head,
                         "who") == 0) ) ? 2u : 0u;
    }

    return 0u;
}

/**
 * @brief A count's number: one is one, any other count more.
 *
 * @param[in] _term  the count, a number term.
 * @return 0 for 1 and -1, 1 for any other number, 2 for no number.
 */
static unsigned
d_internal_desc_count_plural(
    const struct dj_desc_term* _term
)
{
    int64_t value = 0;

    // no number: not known
    if ( (_term == NULL) ||
         (_term->kind != D_DESC_TERM_NUMBER) )
    {
        return 2u;
    }

    return ( (d_desc_internal_number_integer(&_term->number,
                                             &value) == 0) &&
             ((value == 1) ||
              (value == -1)) ) ? 0u : 1u;
}

/**
 * @brief A construction's meaning with its slots filled: a slot is its term, a
 *        list is made new, and anything else is the meaning itself.
 *
 * @param[in,out] _r        the reading.
 * @param[in]     _meaning  the meaning.
 * @param[in]     _slots    the slots' terms.
 * @return the term, or `NULL` for a slot not filled or a spent scratch.
 */
static const struct dj_desc_term*
d_internal_desc_fill(
    struct dj_internal_desc_reader*   _r,
    const struct dj_desc_term*        _meaning,
    const struct dj_desc_term* const* _slots
);

/**
 * @brief A list meaning with its slots filled, always made new in the scratch,
 *        so the reader may give it the span it read: $n is the slot's term,
 *        $n... the items of a list the slot read, spliced where it stands.
 *
 * @param[in,out] _r        the reading.
 * @param[in]     _meaning  the meaning, a list.
 * @param[in]     _slots    the slots' terms.
 * @return the term, or `NULL` for a slot not filled, more than 96 items, a
 *         (fill ...) of no gap, or a spent scratch.
 */
static struct dj_desc_term*
d_internal_desc_fill_list(
    struct dj_internal_desc_reader*   _r,
    const struct dj_desc_term*        _meaning,
    const struct dj_desc_term* const* _slots
)
{
    // filled before it is read, on the reading path: not zeroed
    const struct dj_desc_term*    items[96];
    const struct dj_desc_term*    filled = NULL;
    const struct dj_desc_term*    spliced = NULL;
    size_t                        count = 0;

    // each item of the meaning, spliced or filled
    for (size_t i = 0; i < _meaning->count; ++i)
    {
        // a splice: the slot's items, in its place
        if ( (_meaning->items[i]->kind == D_DESC_TERM_SLOT) &&
             (_meaning->items[i]->flags & D_DESC_TERM_FLAG_SPLICE) )
        {
            spliced = _slots[_meaning->items[i]->symbol];

            // a list's items
            if ( (spliced != NULL) &&
                 (spliced->kind == D_DESC_TERM_LIST) )
            {
                // each, while there is room
                for (size_t k = 0;
                     ( (k < spliced->count) &&
                       (count < 96u) );
                     ++k)
                {
                    items[count++] = spliced->items[k];
                }
            }
            else if ( (spliced != NULL) &&
                      (count < 96u) )
            {
                items[count++] = spliced;
            }

            continue;
        }

        filled = d_internal_desc_fill(_r,
                                      _meaning->items[i],
                                      _slots);

        // no item, or too many
        if ( (filled == NULL) ||
             (count >= 96u) )
        {
            return NULL;
        }

        items[count++] = filled;
    }

    // a clause with its gap filled, or a part more (DS222 A)
    if ( (count == 3u)                           &&
         (items[0]->kind == D_DESC_TERM_SYMBOL)  &&
         ( (items[0]->symbol == _r->session->sym.fill) ||
           (items[0]->symbol == _r->session->sym.add) ) )
    {
        return d_desc_internal_clause_made(_r->session,
                                           items[1],
                                           items[2],
                                           items[0]->symbol ==
                                               _r->session->sym.add);
    }

    struct dj_desc_term* term = d_desc_internal_term_new(_r->session->scratch,
                                                         D_DESC_TERM_LIST);
    const struct dj_desc_term** kept =
        (const struct dj_desc_term**)d_desc_internal_arena_get(
            _r->session->scratch,
            sizeof(*kept) * (count + 1u));

    // no scratch for the list
    if ( (term == NULL) ||
         (kept == NULL) )
    {
        _r->chart->spent = 1;

        return NULL;
    }

    // the items copied
    if (count != 0u)
    {
        memcpy((void*)kept,
               (const void*)items,
               sizeof(*kept) * count);
    }

    term->count = (uint16_t)count;
    term->items = kept;

    return term;
}

/*
d_internal_desc_fill
  A slot by its number; a list made new (d_internal_desc_fill_list); anything
else as it stands.
*/
static const struct dj_desc_term*
d_internal_desc_fill(
    struct dj_internal_desc_reader*   _r,
    const struct dj_desc_term*        _meaning,
    const struct dj_desc_term* const* _slots
)
{
    // a slot: what it holds
    if (_meaning->kind == D_DESC_TERM_SLOT)
    {
        return _slots[_meaning->symbol];
    }

    // a list: filled item by item
    if (_meaning->kind == D_DESC_TERM_LIST)
    {
        return d_internal_desc_fill_list(_r,
                                         _meaning,
                                         _slots);
    }

    return _meaning;
}

/**
 * @brief A list term in the scratch: items, and one more.
 *
 * @param[in,out] _r      the reading.
 * @param[in]     _items  the items, or `NULL` for none.
 * @param[in]     _count  how many.
 * @param[in]     _more   one item more, or `NULL`.
 * @return the term, or `NULL` when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_list_term(
    struct dj_internal_desc_reader*   _r,
    const struct dj_desc_term* const* _items,
    size_t                            _count,
    const struct dj_desc_term*        _more
)
{
    struct dj_desc_term* term = d_desc_internal_term_new(_r->session->scratch,
                                                         D_DESC_TERM_LIST);
    const struct dj_desc_term** kept =
        (const struct dj_desc_term**)d_desc_internal_arena_get(
            _r->session->scratch,
            sizeof(*kept) * (_count + 2u));

    // no scratch for the list
    if ( (term == NULL) ||
         (kept == NULL) )
    {
        _r->chart->spent = 1;

        return NULL;
    }

    // the items copied
    if (_count != 0u)
    {
        memcpy((void*)kept,
               (const void*)_items,
               sizeof(*kept) * _count);
    }

    // and the one more
    if (_more != NULL)
    {
        kept[_count++] = _more;
    }

    term->count = (uint16_t)_count;
    term->items = kept;

    return term;
}

/**
 * @brief A trace's node: a construction's (D_DESC_TRACE_CONSTRUCTION, with its
 *        name and choices), a list's or a run's, its children, and the tokens
 *        it stood on, [_start, _end).
 *
 * @param[in,out] _r        the reading.
 * @param[in]     _kind     what it is a node of.
 * @param[in]     _name     a construction's name.
 * @param[in]     _choices  a construction's choices.
 * @param[in]     _kids     its children, or `NULL` for none.
 * @param[in]     _count    how many.
 * @param[in]     _start    its first token.
 * @param[in]     _end      the token past its last.
 * @return the node, or `NULL` when the scratch is spent.
 */
static const struct dj_desc_trace*
d_internal_desc_trace(
    struct dj_internal_desc_reader*    _r,
    unsigned                           _kind,
    uint32_t                           _name,
    uint32_t                           _choices,
    const struct dj_desc_trace* const* _kids,
    size_t                             _count,
    size_t                             _start,
    size_t                             _end
)
{
    struct dj_desc_trace*        node =
        (struct dj_desc_trace*)d_desc_internal_arena_get(_r->session->scratch,
                                                         sizeof(*node));
    const struct dj_desc_trace** kids =
        (const struct dj_desc_trace**)d_desc_internal_arena_get(
            _r->session->scratch,
            sizeof(*kids) * (_count + 1u));

    // no scratch for the trace
    if ( (node == NULL) ||
         (kids == NULL) )
    {
        _r->chart->spent = 1;

        return NULL;
    }

    // the kids copied
    if (_count != 0u)
    {
        memcpy((void*)kids,
               (const void*)_kids,
               sizeof(*kids) * _count);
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
d_desc_internal_function_word
  By its category, else by its flag.
*/
int
d_desc_internal_function_word(
    const struct dj_desc_entry* _entry
)
{
    // a determiner, preposition, conjunction, and the like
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

/**
 * @brief Whether a number's digits were grouped: "1,234", "1 234".
 *
 * @param[in] _text   the number's text.
 * @param[in] _size   its size in bytes.
 * @param[in] _group  the language's group separator.
 * @return 1 when they were, else 0.
 */
static int
d_internal_desc_grouped(
    const char* _text,
    size_t      _size,
    const char* _group
)
{
    // each digit, for a group mark after it
    for (size_t i = 0; i < _size; ++i)
    {
        if ( (_text[i] >= '0')  &&
             (_text[i] <= '9')  &&
             (d_desc_internal_group_at(_text,
                                       _size,
                                       i + 1u,
                                       _group) != 0u) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether a lexeme is a pack's, whose sense is its domain's (L21 A).
 *
 * @param[in] _session  the session: where its packs' layers are.
 * @param[in] _lexeme   the lexeme.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_scoped(
    const struct dj_desc*        _session,
    const struct dj_desc_lexeme* _lexeme
)
{
    return ( (_lexeme->layer >= _session->pack_layer) &&
             (_lexeme->layer < _session->pack_layer +
                               _session->pack_count) ) ? 1 : 0;
}

/**
 * @brief A word's sense: its entry's, or its lemma where it gives none.
 *
 * @param[in] _entry  the entry.
 * @return the sense.
 */
static const char*
d_internal_desc_sense_of(
    const struct dj_desc_entry* _entry
)
{
    return (_entry->sense != NULL) ? _entry->sense : _entry->lemma;
}

/**
 * @brief Whether two analyses read a text as one word in one way: the same
 *        category, lemma, form and span, features, class and flags.
 *
 * @param[in] _a  the first.
 * @param[in] _b  the second.
 * @return 1 when they do, else 0.
 */
static int
d_internal_desc_same_lexeme(
    const struct dj_desc_lexeme* _a,
    const struct dj_desc_lexeme* _b
)
{
    const struct dj_desc_entry*   a = _a->analysis.entry;
    const struct dj_desc_entry*   b = _b->analysis.entry;

    return ( (a->category == b->category)                &&
             (_a->analysis.form == _b->analysis.form)    &&
             (_a->analysis.words == _b->analysis.words)  &&
             (a->features == b->features)                &&
             (a->inflection == b->inflection)            &&
             (a->flags == b->flags)                      &&
             (d_desc_internal_same_word(a->lemma,
                                        b->lemma)) ) ? 1 : 0;
}

// dj_internal_desc_attach
//   struct: a domain's sense given to a lexeme, until the spot's senses are
// made.
struct dj_internal_desc_attach
{
    size_t        lexeme;  // the lexeme, by its place in the spot
    const char*   domain;  // the domain, its pack's name
    const char*   sense;   // its sense there
};

// dj_internal_desc_attaching
//   struct: the senses given at a spot so far.
struct dj_internal_desc_attaching
{
    struct dj_internal_desc_attach   at[D_INTERNAL_DESC_LEXEMES];  // them
    size_t                           count;                        // how many
};

/**
 * @brief Gives a lexeme a domain's sense, unless it has that domain's already
 *        or the sense is its own.
 *
 * @param[in,out] _a       the senses given so far.
 * @param[in]     _spot    the spot.
 * @param[in]     _lexeme  the lexeme, by its place in the spot.
 * @param[in]     _entry   the pack's entry: its domain and its sense.
 */
static void
d_internal_desc_attach(
    struct dj_internal_desc_attaching* _a,
    const struct dj_desc_spot*         _spot,
    size_t                             _lexeme,
    const struct dj_desc_entry*        _entry
)
{
    const struct dj_desc_entry*   own =
        _spot->lexemes[_lexeme].analysis.entry;

    // a pack's word in its own domain already
    if ( (own->domain != NULL) &&
         (strcmp(own->domain,
                 _entry->domain) == 0) )
    {
        return;
    }

    // each sense given, for this lexeme's in this domain
    for (size_t i = 0; i < _a->count; ++i)
    {
        if ( (_a->at[i].lexeme == _lexeme) &&
             (strcmp(_a->at[i].domain,
                     _entry->domain) == 0) )
        {
            return;
        }
    }

    // another sense, while there is room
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

/**
 * @brief Adds the spot's words of packs (L21 A), each pack's domain its name.
 *
 * @note A pack's word that reads a text as one of the session's own words does
 *       - the same category, lemma, form, span, features, class and flags -
 *       joins that word, its domain's sense beside the word's own. One that
 *       reads it as none of them does is a word of its own, and the same word
 *       of another pack joins it in that pack's sense. A pack's word hides
 *       none: a pack changes no reading the session made without it.
 *
 * @param[in]     _session  the session.
 * @param[in,out] _spot     the spot: its words of packs.
 * @param[in]     _found    every lexeme found at the token.
 * @param[in]     _count    how many.
 * @param[out]    _a        the senses given.
 */
static void
d_internal_desc_spot_scope(
    const struct dj_desc*              _session,
    struct dj_desc_spot*               _spot,
    const struct dj_desc_lexeme*       _found,
    size_t                             _count,
    struct dj_internal_desc_attaching* _a
)
{
    size_t   core = _spot->count;

    // each lexeme found
    for (size_t i = 0; i < _count; ++i)
    {
        // not a pack's
        if (!d_internal_desc_scoped(_session,
                                    &_found[i]))
        {
            continue;
        }

        int taken = 0;

        // each of the session's own words, for one it reads as
        for (size_t j = 0; j < core; ++j)
        {
            if (d_internal_desc_same_lexeme(&_spot->lexemes[j],
                                            &_found[i]))
            {
                d_internal_desc_attach(_a,
                                       _spot,
                                       j,
                                       _found[i].analysis.entry);
                taken = 1;
            }
        }

        // none of the session's own: the same word another pack read first
        // takes this pack's sense
        for (size_t j = core;
             ( (j < _spot->count) &&
               (taken != 1) );
             ++j)
        {
            // and each pack's word before it, for the same word
            if ( (_spot->lexemes[j].layer != _found[i].layer) &&
                 (d_internal_desc_same_lexeme(&_spot->lexemes[j],
                                              &_found[i])) )
            {
                d_internal_desc_attach(_a,
                                       _spot,
                                       j,
                                       _found[i].analysis.entry);
                taken = 2;
            }
        }

        // a pack's word of its own
        if (!taken)
        {
            _spot->lexemes[_spot->count++] = _found[i];
        }
    }

    return;
}

/**
 * @brief Gives each lexeme its senses in other domains, as pairs of symbols.
 *
 * @param[in,out] _session  the session: its scratch, and the symbols.
 * @param[in,out] _spot     the spot.
 * @param[in]     _a        the senses given.
 * @return 0, or -1 when the scratch is spent.
 */
static int
d_internal_desc_spot_senses(
    struct dj_desc*                          _session,
    struct dj_desc_spot*                     _spot,
    const struct dj_internal_desc_attaching* _a
)
{
    uint32_t*   pairs = NULL;
    size_t      n = 0u;
    size_t      i = 0u;

    // each lexeme
    for (size_t k = 0; k < _spot->count; ++k)
    {
        // its senses in other domains, counted
        for (n = 0, i = 0; i < _a->count; ++i)
        {
            n += (_a->at[i].lexeme == k) ? 1u : 0u;
        }

        // none
        if (n == 0u)
        {
            continue;
        }

        pairs = (uint32_t*)d_desc_internal_arena_get(_session->scratch,
                                                     sizeof(*pairs) * 2u * n);

        // no scratch for them
        if (pairs == NULL)
        {
            return -1;
        }

        // each, a pair: its domain and its sense
        for (n = 0, i = 0; i < _a->count; ++i)
        {
            if (_a->at[i].lexeme == k)
            {
                pairs[n++] = d_desc_symbol(_session,
                                           _a->at[i].domain,
                                           strlen(_a->at[i].domain));
                pairs[n++] = d_desc_symbol(_session,
                                           _a->at[i].sense,
                                           strlen(_a->at[i].sense));
            }
        }

        _spot->lexemes[k].senses      = pairs;
        _spot->lexemes[k].sense_count = (uint16_t)(n / 2u);
    }

    return 0;
}

/**
 * @brief Every analysis of the keys a token begins, through every layer: keys
 *        of one to D_DESC_LEMMA_WORDS tokens, joined by a space where the text
 *        had one.
 *
 * @param[in,out] _session  the session: its layers.
 * @param[in]     _chart    the chart: its tokens.
 * @param[in]     _at       the token.
 * @param[out]    _found    the lexemes; it holds D_INTERNAL_DESC_LEXEMES.
 * @return how many.
 */
static size_t
d_internal_desc_spot_find(
    struct dj_desc*             _session,
    const struct dj_desc_chart* _chart,
    size_t                      _at,
    struct dj_desc_lexeme*      _found
)
{
    struct dj_desc_analysis       some[16] = { 0 };
    // filled before it is read, on the reading path: not zeroed
    struct dj_desc_key            key;
    size_t                        count = 0;

    d_desc_internal_key_begin(&key);

    // the words from the token, one more each time
    for (size_t k = 1;
         ( (k <= D_DESC_LEMMA_WORDS) &&
           (_at + k <= _chart->count) );
         ++k)
    {
        const struct dj_desc_token* t = &_chart->tokens[_at + k - 1u];

        // a text, a slot, or a key too long; else the word added, after a
        // space where there was one
        if ( (t->kind == D_DESC_TOKEN_TEXT)  ||
             (t->kind == D_DESC_TOKEN_SLOT)  ||
             (d_desc_internal_key_add(&key,
                                      (t->flags & D_DESC_TOKEN_SPACE) != 0u,
                                      t->text,
                                      t->length) != 0) )
        {
            break;
        }

        // each lexicon, for the words as a key
        for (size_t l = 0; l < _session->layer_count; ++l)
        {
            const size_t n = d_desc_internal_key_analyse(_session->layers[l],
                                                         &key,
                                                         some,
                                                         16);

            // each analysis, while there is room
            for (size_t i = 0;
                 ( (i < n)    &&
                   (i < 16u)  &&
                   (count < D_INTERNAL_DESC_LEXEMES) );
                 ++i)
            {
                memset(&_found[count],
                       0,
                       sizeof(_found[count]));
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
d_desc_internal_spot
  Found once a chart (d_internal_desc_spot_find); an entry of a higher layer
hides one of a lower with its lemma and category, a pack's hides none
(d_internal_desc_scoped); then the packs' words, each with its domain's sense
(d_internal_desc_spot_scope, d_internal_desc_spot_senses). A spent scratch says
so in the chart.
*/
const struct dj_desc_spot*
d_desc_internal_spot(
    struct dj_desc*       _session,
    struct dj_desc_chart* _chart,
    size_t                _at
)
{
    struct dj_desc_spot*                spot = &_chart->spots[_at];
    // filled before it is read, on the reading path: not zeroed
    struct dj_desc_lexeme               found[D_INTERNAL_DESC_LEXEMES];
    struct dj_internal_desc_attaching   attaching;

    // done, or past the end
    if ( (spot->done) ||
         (_at >= _chart->count) )
    {
        return spot;
    }

    spot->done = 1;
    const size_t count = d_internal_desc_spot_find(_session,
                                                   _chart,
                                                   _at,
                                                   found);

    spot->lexemes = (struct dj_desc_lexeme*)d_desc_internal_arena_get(
                        _session->scratch,
                        sizeof(*spot->lexemes) * (count + 1u));

    // no scratch for the lexemes
    if (spot->lexemes == NULL)
    {
        _chart->spent = 1;

        return spot;
    }

    // each found, unless hidden
    for (size_t i = 0; i < count; ++i)
    {
        const struct dj_desc_entry* a = found[i].analysis.entry;
        int hidden = d_internal_desc_scoped(_session,
                                            &found[i]);

        // an earlier layer's word of the same lemma and category hides it
        for (size_t j = 0;
             ( (j < count) &&
               (!hidden) );
             ++j)
        {
            const struct dj_desc_entry* b = found[j].analysis.entry;
            hidden = ( (found[j].layer < found[i].layer)     &&
                       (!d_internal_desc_scoped(_session,
                                                &found[j]))  &&
                       (b->category == a->category)          &&
                       (d_desc_internal_same_word(b->lemma,
                                                  a->lemma)) );
        }

        // not hidden: kept
        if (!hidden)
        {
            spot->lexemes[spot->count++] = found[i];
        }
    }

    attaching.count = 0;
    d_internal_desc_spot_scope(_session,
                               spot,
                               found,
                               count,
                               &attaching);

    // no scratch for the senses
    if (d_internal_desc_spot_senses(_session,
                                    spot,
                                    &attaching) != 0)
    {
        _chart->spent = 1;
    }

    spot->known = (spot->count != 0u) ? 1u : 0u;

    return spot;
}

/**
 * @brief Whether a spot has a lexeme of a category.
 *
 * @param[in] _spot       the spot.
 * @param[in] _category   the category.
 * @param[in] _one_token  1 to count only a lexeme of one token.
 * @return 1 when it has, else 0.
 */
static int
d_internal_desc_has(
    const struct dj_desc_spot* _spot,
    unsigned                   _category,
    int                        _one_token
)
{
    // each lexeme, for one of the category
    for (size_t i = 0; i < _spot->count; ++i)
    {
        if ( (_spot->lexemes[i].analysis.entry->category == _category) &&
             ((!_one_token) ||
              (_spot->lexemes[i].analysis.words == 1u)) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether a spot has a function word of one token
 *        (d_desc_internal_function_word).
 *
 * @param[in] _spot  the spot.
 * @return 1 when it has, else 0.
 */
static int
d_internal_desc_function_at(
    const struct dj_desc_spot* _spot
)
{
    // each lexeme of one word, for a function word
    for (size_t i = 0; i < _spot->count; ++i)
    {
        if ( (_spot->lexemes[i].analysis.words == 1u) &&
             (d_desc_internal_function_word(_spot->lexemes[i].analysis.entry)) )
        {
            return 1;
        }
    }

    return 0;
}


//==============================================================================
// 4.  WHAT A SLOT READS
//==============================================================================

/**
 * @brief A category's readings at a token, as the chart remembers them: each
 *        construction of the category read from there by every way its pattern
 *        reads; one reading of a term once, at its lowest penalty.
 *
 * @param[in,out] _r         the reading: its chart's memo.
 * @param[in]     _category  the category.
 * @param[in]     _at        the token.
 * @return the readings, the chart's own, or `NULL` for none.
 */
static struct dj_desc_result*
d_internal_desc_category(
    struct dj_internal_desc_reader* _r,
    unsigned                        _category,
    size_t                          _at
);

/**
 * @brief The word category a slot takes.
 *
 * @param[in] _take  what the slot takes.
 * @return the category, or 0 for none.
 */
static unsigned
d_internal_desc_take_category(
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
 * @brief What a slot is called in a message, as a symbol.
 *
 * @param[in,out] _r     the reading: the name's symbol.
 * @param[in]     _take  what the slot takes.
 * @return the symbol, or 0 for a slot of a category.
 */
static uint32_t
d_internal_desc_slot_name(
    struct dj_internal_desc_reader* _r,
    unsigned                        _take
)
{
    const char* name = NULL;

    // the slot's name, by what it takes
    switch (_take)
    {
        case D_DESC_TAKE_NOUN:
            name = d_desc_message(_r->session,
                                  D_DESC_MESSAGE_NOUN);
            break;
        case D_DESC_TAKE_NAME:
            name = d_desc_message(_r->session,
                                  D_DESC_MESSAGE_NAME);
            break;
        case D_DESC_TAKE_ADJ:
            name = d_desc_message(_r->session,
                                  D_DESC_MESSAGE_ADJ);
            break;
        case D_DESC_TAKE_VERB:
            name = d_desc_message(_r->session,
                                  D_DESC_MESSAGE_VERB);
            break;
        case D_DESC_TAKE_NUMBER:
            name = d_desc_message(_r->session,
                                  D_DESC_MESSAGE_NUMBER);
            break;
        case D_DESC_TAKE_TEXT:
            name = d_desc_message(_r->session,
                                  D_DESC_MESSAGE_TEXT);
            break;
        case D_DESC_TAKE_UNIT:
            name = d_desc_message(_r->session,
                                  D_DESC_MESSAGE_UNIT);
            break;
        case D_DESC_TAKE_PRONOUN:
            name = d_desc_message(_r->session,
                                  D_DESC_MESSAGE_PRONOUN);
            break;
        case D_DESC_TAKE_ADV:
            name = d_desc_message(_r->session,
                                  D_DESC_MESSAGE_ADV);
            break;
        case D_DESC_TAKE_PREP:
            name = d_desc_message(_r->session,
                                  D_DESC_MESSAGE_PREP);
            break;
        case D_DESC_TAKE_MODAL:
            name = d_desc_message(_r->session,
                                  D_DESC_MESSAGE_MODAL);
            break;
        case D_DESC_TAKE_WH:
            name = d_desc_message(_r->session,
                                  D_DESC_MESSAGE_WH);
            break;
        default:
            return 0u;
    }

    return d_desc_symbol(_r->session,
                         name,
                         strlen(name));
}

/**
 * @brief The number at a token: digits, an ordinal's among them ("3rd"), or the
 *        words the language reads as one ("twenty-one", "minus five").
 *
 * @param[in,out] _r      the reading.
 * @param[in]     _at     the token.
 * @param[out]    _taken  the tokens it takes.
 * @return its term, or `NULL` for none or a spent scratch.
 */
static struct dj_desc_term*
d_internal_desc_number_term(
    struct dj_internal_desc_reader* _r,
    size_t                          _at,
    size_t*                         _taken
)
{
    const struct dj_desc_token*      t = d_internal_desc_token(_r,
                                                               _at);
    const struct dj_desc_language*   language = _r->session->language;
    struct dj_desc_number            value = { 0 };
    const char*                      words[24] = { 0 };
    size_t                           sizes[24] = { 0 };
    size_t                           n = 0;
    size_t                           length = 0u;

    // no token
    if (t == NULL)
    {
        return NULL;
    }

    // a number in digits, its ordinal suffix left out
    if (t->kind == D_DESC_TOKEN_NUMBER)
    {
        length = t->length - ((t->flags & D_DESC_TOKEN_ORDINAL)
                                  ? d_desc_internal_ordinal_suffix(language,
                                                                   t->text,
                                                                   t->length)
                                  : 0u);

        // digits that are no number
        if (d_desc_internal_number_digits(t->text,
                                          length,
                                          language->profile.group,
                                          language->profile.decimal,
                                          &value) != 0)
        {
            return NULL;
        }

        value.ordinal = (t->flags & D_DESC_TOKEN_ORDINAL) ? 1u : 0u;
        n = 1;
    }
    else if (t->kind == D_DESC_TOKEN_WORD)
    {
        // else the number words, as many as read
        while ( (n < 24u)                     &&
                (_at + n < _r->chart->count)  &&
                ( (_r->chart->tokens[_at + n].kind == D_DESC_TOKEN_WORD) ||
                  (_r->chart->tokens[_at + n].kind == D_DESC_TOKEN_PUNCT) ) )
        {
            words[n] = _r->chart->tokens[_at + n].text;
            sizes[n] = _r->chart->tokens[_at + n].length;
            ++n;
        }

        n = language->number_read(language,
                                  words,
                                  sizes,
                                  n,
                                  &value);

        // no number word
        if (n == 0u)
        {
            return NULL;
        }
    }
    else
    {
        return NULL;
    }

    struct dj_desc_term* term = d_desc_internal_term_new(_r->session->scratch,
                                                         D_DESC_TERM_NUMBER);

    // no scratch for the term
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

/**
 * @brief A number read as the {number} slot reads one, from its first token to
 *        _end: a value until a construction finds a noun agreeing with it, the
 *        third person, singular for 1 and -1 and plural else; its digits
 *        grouped as they were written ("1,234") or where they should have been.
 *
 * @param[in,out] _r     the reading.
 * @param[in]     _term  the number.
 * @param[in]     _end   the token past its last.
 * @return the result, or `NULL` when the scratch is spent.
 */
static struct dj_desc_result*
d_internal_desc_number_result(
    struct dj_internal_desc_reader* _r,
    const struct dj_desc_term*      _term,
    size_t                          _end
)
{
    const struct dj_desc_language*   language = _r->session->language;
    const struct dj_desc_token*      last = &_r->chart->tokens[_end - 1u];
    int64_t                          integer = 0;

    struct dj_desc_result* result =
        d_internal_desc_result(_r,
                               _end,
                               _term,
                               0,
                               d_internal_desc_count_plural(_term));

    // no scratch for the result
    if (result == NULL)
    {
        return NULL;
    }

    // a number that is not whole counts as none
    if (d_desc_internal_number_integer(&_term->number,
                                       &integer) != 0)
    {
        integer = D_INTERNAL_DESC_NONE;
    }

    // a value until a construction finds a noun agreeing with it
    d_internal_desc_tally_number(&result->values,
                                 &_term->number);
    result->features = D_DESC_VAL(language,
                                  PERSON,
                                  THIRD) |
                       ( ((integer == 1) ||
                          (integer == -1))
                             ? D_DESC_VAL(language,
                                          NUMBER,
                                          SG)
                             : D_DESC_VAL(language,
                                          NUMBER,
                                          PL) );

    // digits: grouped or not
    if (_term->number.form != D_DESC_NUMBER_WORDS)
    {
        if (d_internal_desc_grouped(last->text,
                                    last->length,
                                    language->profile.group))
        {
            result->grouping = 2u;
        }
        else if ( (integer != D_INTERNAL_DESC_NONE) &&
                  ((integer >= 1000) ||
                   (integer <= -1000)) )
        {
            result->grouping = 1u;
        }
    }

    return result;
}

/**
 * @brief The number at a token, read once a chart
 *        (d_desc_internal_read_number's spot), an ordinal among them, which
 *        a {number.ordinal} slot takes alone and a {number} slot never.
 *
 * @param[in,out] _r   the reading.
 * @param[in]     _at  the token.
 * @return the result, or `NULL` for none.
 */
static struct dj_desc_result*
d_internal_desc_number_at(
    struct dj_internal_desc_reader* _r,
    size_t                          _at
)
{
    const struct dj_desc_term*   term = NULL;

    (void)d_desc_internal_read_number(_r->session,
                                      _r->chart,
                                      _at,
                                      &term);

    // past the end, or no number there
    if ( (_at >= _r->chart->count) ||
         (_r->chart->spots[_at].number == NULL) )
    {
        return NULL;
    }

    term = _r->chart->spots[_at].number;
    const size_t n = _r->chart->spots[_at].number_taken;

    return d_internal_desc_number_result(_r,
                                         term,
                                         _at + n);
}

/**
 * @brief Adds every number a sum reads, each a value, to a tally.
 *
 * @param[in,out] _tally  the tally.
 * @param[in]     _tree   the sum's tree.
 */
static void
d_internal_desc_sum_tally(
    struct dj_desc_tally*      _tally,
    const struct dj_desc_term* _tree
)
{
    // a number: tallied
    if (_tree->kind == D_DESC_TERM_NUMBER)
    {
        d_internal_desc_tally_number(_tally,
                                     &_tree->number);

        return;
    }

    // each operand of an operation
    for (size_t i = 1;
         ( (_tree->kind == D_DESC_TERM_LIST) &&
           (i < _tree->count) );
         ++i)
    {
        d_internal_desc_sum_tally(_tally,
                                  _tree->items[i]);
    }

    return;
}

/**
 * @brief Adds what a {number} slot reads at a token past a number
 *        (desc_calc.c): a sum, (calc TREE), read as a number is, the third
 *        person, singular where its value is 1 or -1 and plural else, so that a
 *        noun it counts agrees with it ("pop 2 plus 1 numbers"); or a number
 *        with its sign word, read as any number is.
 *
 * @param[in,out] _r    the reading.
 * @param[in]     _at   the token.
 * @param[in,out] _out  the results.
 */
static void
d_internal_desc_sum_at(
    struct dj_internal_desc_reader*  _r,
    size_t                           _at,
    struct dj_internal_desc_results* _out
)
{
    const struct dj_desc_language*   language = _r->session->language;
    struct dj_desc_result*           result = NULL;
    struct dj_desc_number            value = { 0 };
    int64_t                          integer = D_INTERNAL_DESC_NONE;
    size_t                           end = _at;
    unsigned                         plural = 0u;

    const struct dj_desc_term* sum = d_desc_internal_calc_read(_r->session,
                                                               _r->chart,
                                                               _at,
                                                               &end);

    // no sum there
    if (sum == NULL)
    {
        return;
    }

    // a number alone: its result
    if (sum->kind == D_DESC_TERM_NUMBER)
    {
        result = d_internal_desc_number_result(_r,
                                               sum,
                                               end);
    }
    else
    {
        plural = ( (d_desc_calc_value(_r->session,
                                      sum,
                                      &value) == D_DESC_CALC_EXACT)  &&
                   (d_desc_internal_number_integer(&value,
                                                   &integer) == 0)   &&
                   ( (integer == 1) ||
                     (integer == -1) ) ) ? 0u : 1u;

        result = d_internal_desc_result(_r,
                                        end,
                                        sum,
                                        0,
                                        plural);

        // a sum: its numbers tallied
        if (result != NULL)
        {
            d_internal_desc_sum_tally(&result->values,
                                      sum->items[1]);
            result->features = D_DESC_VAL(language,
                                          PERSON,
                                          THIRD) |
                               ( (plural == 0u)
                                     ? D_DESC_VAL(language,
                                                  NUMBER,
                                                  SG)
                                     : D_DESC_VAL(language,
                                                  NUMBER,
                                                  PL) );
        }
    }

    // a result: kept
    if (result != NULL)
    {
        d_internal_desc_add_result(_out,
                                   result);
    }

    return;
}

/**
 * @brief The number features say.
 *
 * @param[in] _language  the language.
 * @param[in] _features  the features.
 * @return 0 for singular, 1 for plural, 2 for neither.
 */
static unsigned
d_internal_desc_plural_of(
    const struct dj_desc_language* _language,
    dj_desc_features               _features
)
{
    // plural
    if (D_DESC_IS(_language,
                  _features,
                  NUMBER,
                  PL))
    {
        return 1u;
    }

    return D_DESC_IS(_language,
                     _features,
                     NUMBER,
                     SG) ? 0u : 2u;
}

/**
 * @brief What a word slot wants of a form.
 *
 * @note A verb or an auxiliary that agrees and says nothing of its tense or
 *       mood is the present indicative ("the stack holds", "nous sommes"),
 *       which is what agreeing with a subject means of a verb with no tense
 *       said. One that wants a participle, an infinitive or a gerund is not
 *       finite, and agrees in what that form says ("la pile est vidée";
 *       DS166 A).
 *
 * @param[in] _language  the language.
 * @param[in] _category  the word's category.
 * @param[in] _e         the slot.
 * @return the features.
 */
static dj_desc_features
d_internal_desc_verb_want(
    const struct dj_desc_language* _language,
    unsigned                       _category,
    const struct dj_desc_elem*     _e
)
{
    dj_desc_features want = _e->want;

    // an agreeing verb or auxiliary is finite, but for one that wants a
    // participle, an infinitive or a gerund
    if ( ( (_category == D_DESC_CATEGORY_VERB) ||
           (_category == D_DESC_CATEGORY_AUX) )  &&
         (_e->agree != 0u)                       &&
         ((want & D_DESC_DIM(_language,
                             VERBFORM)) == 0u) )
    {
        // present, unless said otherwise
        if ((want & D_DESC_DIM(_language,
                               TENSE)) == 0u)
        {
            want |= D_DESC_VAL(_language,
                               TENSE,
                               PRESENT);
        }

        // and indicative
        if ((want & D_DESC_DIM(_language,
                               MOOD)) == 0u)
        {
            want |= D_DESC_VAL(_language,
                               MOOD,
                               INDICATIVE);
        }
    }

    return want;
}

/**
 * @brief A noun's plural, the form a new word's lemma is guessed from: the
 *        first of the language's noun forms that is plural (English's and
 *        French's 1, Latin's nominative plural).
 *
 * @param[in] _language  the language.
 * @return the form.
 */
static unsigned
d_internal_desc_plural_form(
    const struct dj_desc_language* _language
)
{
    // each form, for the noun's plural
    for (const struct dj_desc_form_spec* spec = _language->forms;
         ( (spec != NULL) &&
           (spec->category != 0u) );
         ++spec)
    {
        if ( (spec->category == D_DESC_CATEGORY_NOUN) &&
             (D_DESC_IS(_language,
                        spec->features,
                        NUMBER,
                        PL)) )
        {
            return spec->form;
        }
    }

    return D_DESC_WORD_FORM_PLURAL;
}

/**
 * @brief A word's term, in its sense, with its senses in other domains (L21 A):
 *        its items, in pairs, each domain's name and its sense, as
 *        d_desc_scope_meaning takes them.
 *
 * @param[in,out] _r       the reading.
 * @param[in]     _lexeme  the word.
 * @param[in]     _at      its first token.
 * @return the term, or `NULL` when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_sense_term(
    struct dj_internal_desc_reader* _r,
    const struct dj_desc_lexeme*    _lexeme,
    size_t                          _at
)
{
    size_t n = 2u * (size_t)_lexeme->sense_count;

    struct dj_desc_term* term = d_internal_desc_word_term(
        _r,
        d_internal_desc_sense_of(_lexeme->analysis.entry),
        0,
        _at,
        _at + _lexeme->analysis.words);

    // no senses: the word as it is
    if ( (term == NULL) ||
         (n == 0u) )
    {
        return term;
    }

    const struct dj_desc_term** items =
        (const struct dj_desc_term**)d_desc_internal_arena_get(
            _r->session->scratch,
            sizeof(*items) * n);

    // each sense, a pair: its domain and its sense
    for (size_t i = 0;
         ( (items != NULL) &&
           (i < n) );
         ++i)
    {
        struct dj_desc_term* item =
            d_desc_internal_term_new(_r->session->scratch,
                                     D_DESC_TERM_SYMBOL);

        // no scratch for one
        if (item == NULL)
        {
            items = NULL;

            break;
        }

        item->symbol = _lexeme->senses[i];
        items[i]     = item;
    }

    // no scratch for the senses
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

/**
 * @brief The term a word slot reads of a lexeme: a name's (name SENSE), any
 *        other word's its sense (d_internal_desc_sense_term).
 *
 * @param[in,out] _r         the reading.
 * @param[in]     _category  the category the slot takes.
 * @param[in]     _lexeme    the lexeme.
 * @param[in]     _at        its first token.
 * @return the term, or `NULL` when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_lexeme_term(
    struct dj_internal_desc_reader* _r,
    unsigned                        _category,
    const struct dj_desc_lexeme*    _lexeme,
    size_t                          _at
)
{
    const struct dj_desc_term* items[2] = { 0 };

    // a word but a name: the word, with its senses
    if (_category != D_DESC_CATEGORY_NAME)
    {
        return d_internal_desc_sense_term(_r,
                                          _lexeme,
                                          _at);
    }

    items[0] = d_internal_desc_word_term(_r,
                                         "name",
                                         0,
                                         _at,
                                         _at + 1u);
    items[1] = d_internal_desc_sense_term(_r,
                                          _lexeme,
                                          _at);

    // no scratch for the name
    if ( (items[0] == NULL) ||
         (items[1] == NULL) )
    {
        return NULL;
    }

    return d_internal_desc_list_term(_r,
                                     items,
                                     2,
                                     NULL);
}

/**
 * @brief Whether a slot's modes take a word: a .framed slot takes a verb with
 *        frames only, a .takesobj slot and its like one with a frame that
 *        takes what they name (d_desc_internal_frames_mode; DS211 A), a .state
 *        slot one flagged state only (DS121 B), an .unaccusative slot one
 *        flagged unaccusative only
 *        (DS128 A), a .passive slot one not flagged unaccusative (DS141 A),
 *        a .clitic slot a pronoun flagged clitic only (DS189 A),
 *        a .to= slot one whose to= is its word (d_desc_internal_to_takes;
 *        DS164 A), a .se= slot one whose se= is its (d_desc_internal_se_takes;
 *        DS170 A), a .obj= slot one whose obj= is its
 *        (d_desc_internal_obj_takes; DS168 A); any other slot any word.
 *
 * @param[in,out] _r      the reading.
 * @param[in]     _e      the slot.
 * @param[in]     _entry  the word's entry.
 * @return nonzero when they do.
 */
static int
d_internal_desc_mode_takes(
    struct dj_internal_desc_reader* _r,
    const struct dj_desc_elem*      _e,
    const struct dj_desc_entry*     _entry
)
{
    return ( (d_desc_internal_frames_mode(_r->session,
                                          _e->mode,
                                          _entry->lemma))            &&
             ( ((_e->mode & D_DESC_MODE_STATE) == 0u) ||
               ((_entry->flags & D_DESC_FLAG_STATE) != 0u) )         &&
             ( ((_e->mode & D_DESC_MODE_UNACCUSATIVE) == 0u) ||
               ((_entry->flags & D_DESC_FLAG_UNACCUSATIVE) != 0u) )  &&
             ( ((_e->mode & D_DESC_MODE_PASSIVE) == 0u) ||
               ((_entry->flags & D_DESC_FLAG_UNACCUSATIVE) == 0u) )  &&
             ( ((_e->mode & D_DESC_MODE_CLITIC) == 0u) ||
               ((_entry->flags & D_DESC_FLAG_CLITIC) != 0u) )        &&
             ( ((_e->mode & D_DESC_MODE_PERSON) == 0u) ||
               ((_entry->flags & D_DESC_FLAG_PERSON) != 0u) )        &&
             (d_desc_internal_to_takes(_r->session,
                                       _e,
                                       _entry))                      &&
             (d_desc_internal_se_takes(_e,
                                       _entry))                      &&
             (d_desc_internal_obj_takes(_e,
                                        _entry)) );
}

/**
 * @brief Whether a slot takes a word's form: a .base slot its lemma only; any
 *        slot one whose features agree with what it wants, a pronoun's but
 *        in its case and its shape, which its cost holds it to
 *        (d_internal_desc_case_cost; DS185 A), and a .self slot's pronoun
 *        one whose form says it, "se", not "le" (DS170 A); a verb wanting
 *        nothing and agreeing with nothing its lemma, its other forms, a
 *        participle or a gerund, only when wanted.
 *
 * @param[in] _language  the language.
 * @param[in] _e         the slot.
 * @param[in] _category  the category it takes.
 * @param[in] _form      the form.
 * @param[in] _have      the form's features.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_form_takes(
    const struct dj_desc_language* _language,
    const struct dj_desc_elem*     _e,
    unsigned                       _category,
    unsigned                       _form,
    dj_desc_features               _have
)
{
    const dj_desc_features verbform = D_DESC_DIM(_language,
                                                 VERBFORM);
    // a pronoun's case and shape: its cost's, not this (DS185 A)
    const dj_desc_features held     =
        (_category == D_DESC_CATEGORY_PRONOUN)
            ? (dj_desc_features)~((dj_desc_features)(D_DESC_DIM(_language,
                                                                CASE) |
                                                     D_DESC_DIM(_language,
                                                                SHAPE)))
            : (dj_desc_features)~(dj_desc_features)0u;

    // a .base slot's lemma; and a .self slot's pronoun, one whose form says
    // what the slot wants
    if ( ( (_e->mode & D_DESC_MODE_BASE) &&
           (_form != D_DESC_WORD_FORM_BASE) )  ||
         (!d_desc_features_agree(_language,
                                 _have,
                                 d_internal_desc_verb_want(_language,
                                                           _category,
                                                           _e) &
                                     held))    ||
         ( (_e->mode & D_DESC_MODE_SELF) &&
           (!d_desc_internal_features_say(_language,
                                          _have,
                                          _e->want)) ) )
    {
        return 0;
    }

    // a verb wanting nothing and agreeing with nothing is its lemma; its
    // other forms, a participle or a gerund, only when wanted
    return !( (_category == D_DESC_CATEGORY_VERB) &&
              ( ( (_e->want == 0u)                  &&
                  (_e->agree == 0u)                 &&
                  (!(_e->mode & D_DESC_MODE_BASE))  &&
                  (_form != D_DESC_WORD_FORM_BASE) ) ||
                ((_have & verbform) != (_e->want & verbform)) ) );
}

/**
 * @brief What a pronoun's form costs the slot that reads it (DS185 A): 2 where
 *        it is not the form writing would choose for the case and shape the
 *        slot asks, in the form's own person, number and gender, nor spelled
 *        as that form is - another case's, "lui" where the slot asks le's,
 *        "le" where it asks lui's, or a stressed one where it asks none -, as
 *        a form that disagrees costs (d_internal_desc_complete); else 0. An
 *        elided form is held to the elided form writing would choose; a
 *        .self slot's pronoun costs nothing, its form held to the slot
 *        already (d_internal_desc_form_takes).
 *
 * @param[in] _language  the language.
 * @param[in] _e         the slot.
 * @param[in] _entry     the pronoun's entry.
 * @param[in] _form      the form read.
 * @param[in] _have      its features.
 * @return the cost.
 */
static unsigned
d_internal_desc_case_cost(
    const struct dj_desc_language* _language,
    const struct dj_desc_elem*     _e,
    const struct dj_desc_entry*    _entry,
    unsigned                       _form,
    dj_desc_features               _have
)
{
    const dj_desc_features elided       =
        (D_DESC_IS(_language,
                   _have,
                   SHAPE,
                   ELIDED)) ? D_DESC_VAL(_language,
                                         SHAPE,
                                         ELIDED)
                            : 0u;
    const dj_desc_features marked       = D_DESC_DIM(_language,
                                                     CASE) |
                                          D_DESC_DIM(_language,
                                                     SHAPE);
    // what the slot asks of case and shape, the rest the form's own
    const unsigned         chosen       =
        d_desc_internal_form_choose(_language,
                                    _entry,
                                    (_have & ~marked)     |
                                        (_e->want & marked) |
                                        elided);
    char                   read_as[128] = { 0 };
    char                   written[128] = { 0 };

    // a .self slot's, or the form writing would choose: nothing
    if ( ((_e->mode & D_DESC_MODE_SELF) != 0u) ||
         (chosen == _form) )
    {
        return 0u;
    }

    (void)d_desc_internal_entry_form(_language,
                                     _entry,
                                     _form,
                                     read_as,
                                     sizeof(read_as));
    (void)d_desc_internal_entry_form(_language,
                                     _entry,
                                     chosen,
                                     written,
                                     sizeof(written));

    return (strcmp(read_as,
                   written) == 0) ? 0u : 2u;
}

/**
 * @brief Adds what a slot of a word's category reads in one lexeme at a
 *        token: the lexeme, when it is of that category and in the form the
 *        slot asks for.
 *
 * @note A verb that wants nothing and agrees with nothing is its lemma; a
 *       verb's other forms, a participle or a gerund, only when wanted. A
 *       noun or a name is the third person. A .framed or .state slot takes
 *       the verbs d_internal_desc_mode_takes says. A pronoun in a form of
 *       another case or shape than its slot asks costs 2
 *       (d_internal_desc_case_cost; DS185 A).
 *       Long as it holds a lexeme to each of those in turn.
 *
 * @param[in,out] _r         the reading.
 * @param[in]     _e         the slot.
 * @param[in]     _category  the category it takes.
 * @param[in]     _lexeme    the lexeme.
 * @param[in]     _at        the token.
 * @param[in,out] _out       the results.
 * @return 0, or -1 when the scratch is spent.
 */
static int
d_internal_desc_lexeme(
    struct dj_internal_desc_reader*  _r,
    const struct dj_desc_elem*       _e,
    unsigned                         _category,
    const struct dj_desc_lexeme*     _lexeme,
    size_t                           _at,
    struct dj_internal_desc_results* _out
)
{
    const struct dj_desc_language*   language = _r->session->language;
    const struct dj_desc_entry*      entry = _lexeme->analysis.entry;
    const unsigned                   form = _lexeme->analysis.form;

    // another category's, or one the slot's modes do not take
    if ( (entry->category != _category) ||
         (!d_internal_desc_mode_takes(_r,
                                      _e,
                                      entry)) )
    {
        return 0;
    }

    const dj_desc_features have = d_desc_internal_form_features(language,
                                                                entry,
                                                                form);

    // a form the slot does not take, or a pronoun put back before its verb
    // where the slot asks for no subject (DS193 A)
    if ( (!d_internal_desc_form_takes(language,
                                      _e,
                                      _category,
                                      form,
                                      have)) ||
         ( ((_r->chart->tokens[_at].flags &
             D_DESC_TOKEN_SUBJECT) != 0u) &&
           (!D_DESC_IS(language,
                       _e->want,
                       CASE,
                       NOM)) ) )
    {
        return 0;
    }

    const struct dj_desc_term* term = d_internal_desc_lexeme_term(_r,
                                                                  _category,
                                                                  _lexeme,
                                                                  _at);

    if (term == NULL)
    {
        return -1;
    }

    // English's base, which says no number, counts as a plural's
    unsigned plural = d_internal_desc_plural_of(language,
                                                have);

    if (_category == D_DESC_CATEGORY_VERB)
    {
        plural = (plural == 0u) ? 0u : 1u;
    }
    else if (_category == D_DESC_CATEGORY_NOUN)
    {
        plural = (plural == 1u) ? 1u : 0u;
    }
    else
    {
        plural = 2u;
    }

    // a pronoun: what its form costs its slot (DS185 A)
    const unsigned cost = (_category == D_DESC_CATEGORY_PRONOUN)
                              ? d_internal_desc_case_cost(language,
                                                          _e,
                                                          entry,
                                                          form,
                                                          have)
                              : 0u;

    struct dj_desc_result* result =
        d_internal_desc_result(_r,
                               _at + _lexeme->analysis.words,
                               term,
                               cost,
                               plural);

    if (result == NULL)
    {
        return -1;
    }

    result->entry    = entry;
    result->form     = (uint8_t)form;
    result->features = have;

    if ( (_category == D_DESC_CATEGORY_NOUN) ||
         (_category == D_DESC_CATEGORY_NAME) )
    {
        result->features = d_desc_features_merge(language,
                                                 have,
                                                 D_DESC_VAL(language,
                                                            PERSON,
                                                            THIRD));
    }

    d_internal_desc_add_result(_out,
                               result);

    return 0;
}

/**
 * @brief Adds a word no lexicon has, read new at a token: its term, costing
 *        1, with the number and features given.
 *
 * @param[in,out] _r         the reading.
 * @param[in]     _term      its term, or `NULL` when the scratch is spent.
 * @param[in]     _at        the token.
 * @param[in]     _plural    its number: 0 one, 1 more.
 * @param[in]     _features  its features.
 * @param[in,out] _out       the results.
 */
static void
d_internal_desc_add_new(
    struct dj_internal_desc_reader*  _r,
    const struct dj_desc_term*       _term,
    size_t                           _at,
    unsigned                         _plural,
    dj_desc_features                 _features,
    struct dj_internal_desc_results* _out
)
{
    // no scratch for the term
    if (_term == NULL)
    {
        _r->chart->spent = 1;

        return;
    }

    struct dj_desc_result* result = d_internal_desc_result(_r,
                                                           _at + 1u,
                                                           _term,
                                                           1,
                                                           _plural);

    // its features
    if (result != NULL)
    {
        result->features = _features;
        d_internal_desc_add_result(_out,
                                   result);
    }

    return;
}

/**
 * @brief Adds what a slot that takes a word no lexicon has reads at a token
 *        none of its category's words is: a new name, (name WORD); or a new
 *        noun, singular as it is written and plural by the lemma guessed
 *        from it, as the slot allows.
 *
 * @note A name is one word, and the third person singular; a noun the third
 *       person.
 *
 * @param[in,out] _r         the reading.
 * @param[in]     _e         the slot.
 * @param[in]     _category  the category it takes: a noun or a name.
 * @param[in]     _at        the token, a word.
 * @param[in,out] _out       the results.
 */
static void
d_internal_desc_new_word(
    struct dj_internal_desc_reader*  _r,
    const struct dj_desc_elem*       _e,
    unsigned                         _category,
    size_t                           _at,
    struct dj_internal_desc_results* _out
)
{
    const struct dj_desc_language*   language = _r->session->language;
    const struct dj_desc_token*      t = &_r->chart->tokens[_at];
    const dj_desc_features           third = D_DESC_VAL(language,
                                                        PERSON,
                                                        THIRD);
    const struct dj_desc_term*       items[2] = { 0 };
    char                             lemma[128] = { 0 };

    // a name: (name word), singular, the third person
    if (_category == D_DESC_CATEGORY_NAME)
    {
        items[0] = d_internal_desc_word_term(_r,
                                             "name",
                                             0,
                                             _at,
                                             _at + 1u);
        items[1] = d_internal_desc_word_term(_r,
                                             t->text,
                                             D_DESC_TERM_FLAG_NEW,
                                             _at,
                                             _at + 1u);

        if ( (items[0] != NULL) &&
             (items[1] != NULL) )
        {
            d_internal_desc_add_new(_r,
                                    d_internal_desc_list_term(_r,
                                                              items,
                                                              2,
                                                              NULL),
                                    _at,
                                    0u,
                                    D_DESC_VAL(language,
                                               NUMBER,
                                               SG) | third,
                                    _out);
        }

        return;
    }

    // a plural's lemma, the language's rules undoing it, where the slot takes
    // a plural
    const size_t n = (_e->mode & D_DESC_MODE_SINGULAR)
                         ? 0u
                         : d_desc_lemma(language,
                                        t->text,
                                        t->length,
                                        D_DESC_CATEGORY_NOUN,
                                        d_internal_desc_plural_form(language),
                                        lemma,
                                        sizeof(lemma));
    const int    plural = ( (n != 0u) &&
                            (n < sizeof(lemma)) );

    // a noun not plural: as it stands; marked as said where the rules read
    // it as another word's plural too, so that it is written as it was in
    // any number: "five gizmos", not "gizmoses" (DS175 A)
    if (!(_e->mode & D_DESC_MODE_PLURAL))
    {
        d_internal_desc_add_new(
            _r,
            d_internal_desc_word_term(
                _r,
                t->text,
                ( (plural) &&
                  (strcmp(lemma,
                          t->text) != 0) )
                    ? (D_DESC_TERM_FLAG_NEW | D_DESC_TERM_FLAG_AS_SAID)
                    : D_DESC_TERM_FLAG_NEW,
                _at,
                _at + 1u),
            _at,
            0u,
            D_DESC_VAL(language,
                       NUMBER,
                       SG) | third,
            _out);
    }

    // a plural: the lemma the language's rules undo
    if (plural)
    {
        d_internal_desc_add_new(_r,
                                d_internal_desc_word_term(_r,
                                                          lemma,
                                                          D_DESC_TERM_FLAG_NEW,
                                                          _at,
                                                          _at + 1u),
                                _at,
                                1u,
                                D_DESC_VAL(language,
                                           NUMBER,
                                           PL) | third,
                                _out);
    }

    return;
}

/**
 * @brief Adds what a slot of a word's category reads at a token: each lexeme
 *        of that category in the form the slot asks for; and, for a slot that
 *        takes a word no lexicon has, the token itself, marked new.
 *
 * @param[in,out] _r    the reading.
 * @param[in]     _e    the slot.
 * @param[in]     _at   the token.
 * @param[in,out] _out  the results.
 */
static void
d_internal_desc_lexical(
    struct dj_internal_desc_reader*  _r,
    const struct dj_desc_elem*       _e,
    size_t                           _at,
    struct dj_internal_desc_results* _out
)
{
    const struct dj_desc_token*   t = d_internal_desc_token(_r,
                                                            _at);
    const unsigned                category =
        d_internal_desc_take_category(_e->take);

    // no token, or no category
    if ( (t == NULL) ||
         (category == 0u) )
    {
        return;
    }

    const struct dj_desc_spot* spot = d_desc_internal_spot(_r->session,
                                                           _r->chart,
                                                           _at);

    // each lexeme at the token
    for (size_t i = 0; i < spot->count; ++i)
    {
        if (d_internal_desc_lexeme(_r,
                                   _e,
                                   category,
                                   &spot->lexemes[i],
                                   _at,
                                   _out) != 0)
        {
            return;
        }
    }

    // a word no lexicon has in this category: a new noun, or a new name
    if ( (!(_e->mode & D_DESC_MODE_NEW))         ||
         ( (category != D_DESC_CATEGORY_NOUN) &&
           (category != D_DESC_CATEGORY_NAME) )  ||
         (t->kind != D_DESC_TOKEN_WORD)          ||
         (d_internal_desc_has(spot,
                              category,
                              1))                ||
         (d_internal_desc_function_at(spot))     ||
         (d_desc_internal_letter_at(t->text,
                                    strlen(t->text),
                                    0) == 0u) )
    {
        return;
    }

    d_internal_desc_new_word(_r,
                             _e,
                             category,
                             _at,
                             _out);

    return;
}

/**
 * @brief What a slot reads at a token.
 *
 * @note A category's results are the chart's own, shared, and are not changed
 *       here. A slot that reads nothing keeps what it takes as expected there.
 *
 * @param[in,out] _r   the reading.
 * @param[in]     _e   the slot.
 * @param[in]     _at  the token.
 * @return the results, or `NULL` for none.
 */
static struct dj_desc_result*
d_internal_desc_slot(
    struct dj_internal_desc_reader* _r,
    const struct dj_desc_elem*      _e,
    size_t                          _at
)
{
    struct dj_internal_desc_results   out = { NULL, NULL };
    struct dj_desc_result*            result = NULL;
    struct dj_desc_term*              term = NULL;

    // a category: its constructions
    if (_e->take & D_DESC_TAKE_CATEGORY)
    {
        return d_internal_desc_category(_r,
                                        _e->take & 0xFFu,
                                        _at);
    }

    const struct dj_desc_token* t = d_internal_desc_token(_r,
                                                          _at);

    // else by what the slot takes
    if (t != NULL)
    {
        switch (_e->take)
        {
            case D_DESC_TAKE_NUMBER:
                result = d_internal_desc_number_at(_r,
                                                   _at);

                // a number, an ordinal where the slot asks for one alone
                if ( (result != NULL) &&
                     ( (_r->chart->spots[_at].number->number.ordinal != 0u) ==
                       ((_e->mode & D_DESC_MODE_ORDINAL) != 0u) ) )
                {
                    d_internal_desc_add_result(&out,
                                               result);
                }

                d_internal_desc_sum_at(_r,
                                       _at,
                                       &out);
                break;

            case D_DESC_TAKE_TEXT:
            case D_DESC_TAKE_WORD:
                // a text or a word of its kind
                if ( ((_e->take == D_DESC_TAKE_TEXT) &&
                      (t->kind == D_DESC_TOKEN_TEXT)) ||
                     ((_e->take == D_DESC_TAKE_WORD) &&
                      (t->kind == D_DESC_TOKEN_WORD)) )
                {
                    term =
                        d_desc_internal_term_new(_r->session->scratch,
                                                 (_e->take == D_DESC_TAKE_TEXT)
                                                       ? D_DESC_TERM_TEXT
                                                       : D_DESC_TERM_SYMBOL);

                    // no scratch for the term
                    if (term == NULL)
                    {
                        _r->chart->spent = 1;
                        break;
                    }

                    term->symbol = t->symbol;
                    term->start  = t->start;
                    term->size   = t->size;
                    result = d_internal_desc_result(_r,
                                                    _at + 1u,
                                                    term,
                                                    0,
                                                    0);

                    if (result != NULL)
                    {
                        d_internal_desc_add_result(&out,
                                                   result);
                    }
                }

                break;

            default:
                d_internal_desc_lexical(_r,
                                        _e,
                                        _at,
                                        &out);
                break;
        }
    }

    // nothing read: what the slot expected
    if (out.head == NULL)
    {
        d_internal_desc_expect(_r,
                               _at,
                               d_internal_desc_slot_name(_r,
                                                         _e->take),
                               0);
    }

    return out.head;
}


//==============================================================================
// 5.  ELEMENTS
//==============================================================================

/**
 * @brief Adds what a result saw to a way of reading: its serial comma, its
 *        grouping, its numbers, its penalty.
 *
 * @note A result that fills a slot itself (_slot) and is a bare number keeps
 *       its use open: a count it already is stays one, and whether it is
 *       otherwise a value or a count is for the construction to say when it is
 *       read whole (d_internal_desc_tally_slots).
 *
 * @param[in,out] _state   the way.
 * @param[in]     _result  the result.
 * @param[in]     _slot    1 when the result fills a slot itself.
 */
static void
d_internal_desc_merge(
    struct dj_internal_desc_state* _state,
    const struct dj_desc_result*   _result,
    int                            _slot
)
{
    // the serial comma, if seen
    if (_result->serial > _state->serial)
    {
        _state->serial = _result->serial;
    }

    // grouping, if seen
    if (_result->grouping > _state->grouping)
    {
        _state->grouping = _result->grouping;
    }

    // the slot's numbers, unless it is one: values
    if ( (!_slot) ||
         (_result->term->kind != D_DESC_TERM_NUMBER) )
    {
        d_internal_desc_tally_add(&_state->values,
                                  &_result->values);
    }

    d_internal_desc_tally_add(&_state->counts,
                              &_result->counts);

    _state->penalty = (uint16_t)(_state->penalty + _result->penalty);

    return;
}

/**
 * @brief Records that what was read agrees with a slot.
 *
 * @note Past D_INTERNAL_DESC_AGREES agreements, no more are recorded.
 *
 * @param[in]     _language  the language.
 * @param[in,out] _s         the way of reading.
 * @param[in]     _e         the element that agrees: its slot agreed with, and
 *                           what it wants.
 * @param[in]     _plural    the number of what was read.
 * @param[in]     _features  its features.
 * @param[in]     _entry     a word's entry, or `NULL`.
 * @param[in]     _form      a word's form.
 */
static void
d_internal_desc_agreement(
    const struct dj_desc_language* _language,
    struct dj_internal_desc_state* _s,
    const struct dj_desc_elem*     _e,
    unsigned                       _plural,
    dj_desc_features               _features,
    const struct dj_desc_entry*    _entry,
    unsigned                       _form
)
{
    // no room for another agreement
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
                                             _language,
                                             _entry->category,
                                             _e)
                                         : _e->want;
    ++_s->agrees;

    return;
}

/**
 * @brief Whether a slot takes what was read: a category's reading must be what
 *        the slot wants ({SUBJ.nom}).
 *
 * @param[in] _r       the reading.
 * @param[in] _e       the slot.
 * @param[in] _result  what was read.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_takes(
    const struct dj_internal_desc_reader* _r,
    const struct dj_desc_elem*            _e,
    const struct dj_desc_result*          _result
)
{
    return ( (!(_e->take & D_DESC_TAKE_CATEGORY)) ||
             (d_desc_features_agree(_r->session->language,
                                    _result->features,
                                    _e->want)) );
}

/**
 * @brief Whether a line says before its infinitive the word a verb's to= is
 *        (DS196 A).
 *
 * @param[in] _r     the reading.
 * @param[in] _line  what read the infinitive, or `NULL`.
 * @param[in] _verb  the verb's entry, or `NULL` for one no lexicon has.
 * @return 1 when it does, or says no to=; else 0.
 */
static int
d_internal_desc_to_agrees(
    const struct dj_internal_desc_reader* _r,
    const struct dj_desc_construction*    _line,
    const struct dj_desc_entry*           _verb
)
{
    const char* const to = (_verb != NULL) ? _verb->to : NULL;

    // a line that says none
    if ( (_line == NULL) ||
         (_line->led == 0u) )
    {
        return 1;
    }

    // a bare infinitive: a verb that says none
    if ( (_line->to == 0u) ||
         (to == NULL) )
    {
        return ( (_line->to == 0u) &&
                 (to == NULL) );
    }

    return (strcmp(to,
                   d_desc_symbol_text(_r->session,
                                      _line->to)) == 0);
}

/**
 * @brief Fills a slot in a way of reading, in place, with what was read: its
 *        term, trace, number and features, the way moved on past it, and its
 *        agreement recorded; the verb it read kept, and a .to slot's part
 *        noted where it is said after another word than that verb's
 *        (d_internal_desc_to_agrees).
 *
 * @param[in,out] _r       the reading.
 * @param[in,out] _s       the way.
 * @param[in]     _e       the slot.
 * @param[in]     _result  what was read.
 */
static void
d_internal_desc_fill_in(
    struct dj_internal_desc_reader* _r,
    struct dj_internal_desc_state*  _s,
    const struct dj_desc_elem*      _e,
    const struct dj_desc_result*    _result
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
    d_internal_desc_merge(_s,
                          _result,
                          1);

    // a verb, or a category's that means one ({IMPV}): the one a .to slot
    // after it is held to, and its clause's frames are (DS196 A)
    if ( (_e->take == D_DESC_TAKE_VERB) ||
         (_result->verb != NULL) )
    {
        _s->verb = (_e->take == D_DESC_TAKE_VERB) ? _result->entry
                                                  : _result->verb;
    }

    // a .to slot, after another word than its verb's or not
    if (_e->mode & D_DESC_MODE_TO_OF)
    {
        _s->astray = d_internal_desc_to_agrees(_r,
                                               _result->line,
                                               _s->verb) ? _s->astray
                                                         : _result->line;

        return;
    }

    // an agreeing slot: its agreement
    if (_e->agree != 0u)
    {
        d_internal_desc_agreement(_r->session->language,
                                  _s,
                                  _e,
                                  _result->plural,
                                  _result->features,
                                  _result->entry,
                                  _result->form);
    }

    return;
}

/**
 * @brief A way of reading on from a slot filled.
 *
 * @param[in,out] _r       the reading.
 * @param[in]     _from    the way before the slot.
 * @param[in]     _e       the slot.
 * @param[in]     _result  what was read.
 * @return the way, or `NULL` when the slot refuses what was read or the scratch
 *         is spent.
 */
static struct dj_internal_desc_state*
d_internal_desc_fill_slot(
    struct dj_internal_desc_reader*      _r,
    const struct dj_internal_desc_state* _from,
    const struct dj_desc_elem*           _e,
    const struct dj_desc_result*         _result
)
{
    // a result the slot does not take
    if (!d_internal_desc_takes(_r,
                               _e,
                               _result))
    {
        return NULL;
    }

    struct dj_internal_desc_state* s = d_internal_desc_copy_state(_r,
                                                                  _from);

    // filled
    if (s != NULL)
    {
        d_internal_desc_fill_in(_r,
                                s,
                                _e,
                                _result);
    }

    return s;
}

/**
 * @brief A list's first item, as d_internal_desc_list begins one: a list of
 *        it, with a penalty of 0.
 *
 * @param[in,out] _r      the reading.
 * @param[in]     _at     the list's first token.
 * @param[in]     _first  its first item.
 * @return the list, or `NULL` when the scratch is spent.
 */
static struct dj_desc_result*
d_internal_desc_list_first(
    struct dj_internal_desc_reader* _r,
    size_t                          _at,
    const struct dj_desc_result*    _first
)
{
    struct dj_desc_result* f =
        d_internal_desc_result(_r,
                               _first->end,
                               d_internal_desc_list_term(_r,
                                                         NULL,
                                                         0,
                                                         _first->term),
                               0u,
                               0u);

    // no scratch for the list
    if (f == NULL)
    {
        return NULL;
    }

    f->values   = _first->values;
    f->counts   = _first->counts;
    f->grouping = _first->grouping;
    f->trace    = d_internal_desc_trace(_r,
                                        D_DESC_TRACE_LIST,
                                        0,
                                        0,
                                        &_first->trace,
                                        1,
                                        _at,
                                        _first->end);

    return f;
}

/**
 * @brief One item more, by a step of d_internal_desc_list: 0 the
 *        conjunction, 1 a separator and the conjunction, 2 a separator; with
 *        a penalty of 0.
 *
 * @param[in,out] _r      the reading.
 * @param[in]     _at     the list's first token.
 * @param[in]     _f      the list so far.
 * @param[in]     _more   the item.
 * @param[in]     _step   the step.
 * @param[out]    _extra  what it adds to the cost: 1 for a list of two with
 *                        a comma before its conjunction.
 * @return the list, or `NULL` when the scratch is spent.
 */
static struct dj_desc_result*
d_internal_desc_list_more(
    struct dj_internal_desc_reader* _r,
    size_t                          _at,
    const struct dj_desc_result*    _f,
    const struct dj_desc_result*    _more,
    unsigned                        _step,
    unsigned*                       _extra
)
{
    const struct dj_desc_trace*   kids[2] = { 0 };
    unsigned                      serial = 0;

    *_extra = 0;

    // a conjunction after two or more: the serial comma left out
    if ( (_step == 0u) &&
         (_f->term->count >= 2u) )
    {
        serial = 1;
    }
    else if (_step == 1u)
    {
        serial  = (_f->term->count >= 2u) ? 2u : 0u;
        *_extra = (_f->term->count < 2u) ? 1u : 0u;
    }

    struct dj_desc_result* g =
        d_internal_desc_result(_r,
                               _more->end,
                               d_internal_desc_list_term(_r,
                                                         _f->term->items,
                                                         _f->term->count,
                                                         _more->term),
                               0u,
                               0u);

    // no scratch for the list
    if (g == NULL)
    {
        return NULL;
    }

    g->values   = _f->values;
    g->counts   = _f->counts;
    d_internal_desc_tally_add(&g->values,
                              &_more->values);
    d_internal_desc_tally_add(&g->counts,
                              &_more->counts);
    g->grouping = (_f->grouping > _more->grouping) ? _f->grouping
                                                   : _more->grouping;
    g->serial   = (uint8_t)( (serial > _f->serial) ? serial : _f->serial );
    kids[0]     = _f->trace;
    kids[1]     = _more->trace;
    g->trace    = d_internal_desc_trace(_r,
                                        D_DESC_TRACE_LIST,
                                        0,
                                        0,
                                        kids,
                                        2,
                                        _at,
                                        _more->end);

    return g;
}

/**
 * @brief Adds a copy of a result, in the scratch, to a list.
 *
 * @param[in,out] _r       the reading.
 * @param[in]     _result  the result.
 * @param[in,out] _list    the list.
 * @return 0, or -1 when the scratch is spent.
 */
static int
d_internal_desc_add_copy(
    struct dj_internal_desc_reader*  _r,
    const struct dj_desc_result*     _result,
    struct dj_internal_desc_results* _list
)
{
    struct dj_desc_result* copy = d_internal_desc_result(_r,
                                                         _result->end,
                                                         _result->term,
                                                         _result->penalty,
                                                         0);

    // no scratch for the copy
    if (copy == NULL)
    {
        return -1;
    }

    *copy      = *_result;
    copy->next = NULL;
    d_internal_desc_add_result(_list,
                               copy);

    return 0;
}

/**
 * @brief Whether a step of a list reads at the tokens after the list so far:
 *        0 the conjunction, 1 a separator and the conjunction, 2 a separator.
 *
 * @note A join's items are joined by its separator alone: its step is 2.
 *
 * @param[in] _e     the list.
 * @param[in] _t     the token after the list so far, or `NULL`.
 * @param[in] _u     the token after it, or `NULL`.
 * @param[in] _step  the step.
 * @return 1 when it reads, else 0.
 */
static int
d_internal_desc_list_reads(
    const struct dj_desc_elem*  _e,
    const struct dj_desc_token* _t,
    const struct dj_desc_token* _u,
    unsigned                    _step
)
{
    const int join = (_e->symbol == _e->separator);

    // the conjunction, a comma and the conjunction, or a separator
    switch (_step)
    {
        case 0u:
            return ( (!join)       &&
                     (_t != NULL)  &&
                     (_t->symbol == _e->symbol) );

        case 1u:
            return ( (!join)                        &&
                     (_t != NULL)                   &&
                     (_u != NULL)                   &&
                     (_t->symbol == _e->separator)  &&
                     (_u->symbol == _e->symbol) );

        default:
            return ( (_t != NULL) &&
                     (_t->symbol == _e->separator) );
    }
}

/**
 * @brief Adds each list one item longer than a list so far: by each step that
 *        reads after it, each item that reads there. A list it ends - by the
 *        conjunction, or any of a join's - goes into the lists read; one a
 *        separator leaves open, or any of a join's, into the next round's.
 *
 * @param[in,out] _r     the reading.
 * @param[in]     _e     the list.
 * @param[in]     _item  a slot of its item.
 * @param[in]     _at    the list's first token.
 * @param[in]     _f     the list so far.
 * @param[in,out] _out   the lists read.
 * @param[in,out] _next  the next round's lists so far.
 * @return 0, or -1 when the scratch is spent.
 */
static int
d_internal_desc_list_on(
    struct dj_internal_desc_reader*  _r,
    const struct dj_desc_elem*       _e,
    const struct dj_desc_elem*       _item,
    size_t                           _at,
    const struct dj_desc_result*     _f,
    struct dj_internal_desc_results* _out,
    struct dj_internal_desc_results* _next
)
{
    const struct dj_desc_token*    t = d_internal_desc_token(_r,
                                                             _f->end);
    const struct dj_desc_token*    u = d_internal_desc_token(_r,
                                                             _f->end + 1u);
    const int                      join = (_e->symbol == _e->separator);
    const struct dj_desc_result*   more = NULL;
    unsigned                       extra = 0u;

    // each step that reads after the list so far
    for (unsigned step = 0; step < 3u; ++step)
    {
        if (!d_internal_desc_list_reads(_e,
                                        t,
                                        u,
                                        step))
        {
            continue;
        }

        // each item read after it
        for (more = d_internal_desc_slot(_r,
                                         _item,
                                         _f->end + ((step == 1u) ? 2u : 1u));
             more != NULL;
             more = more->next)
        {
            struct dj_desc_result* g = d_internal_desc_list_more(_r,
                                                                 _at,
                                                                 _f,
                                                                 more,
                                                                 step,
                                                                 &extra);

            // no scratch for the list
            if (g == NULL)
            {
                return -1;
            }

            g->penalty = (uint16_t)(_f->penalty + more->penalty + extra);

            // a list it ends: read
            if ( ( (join) ||
                   (step != 2u) ) &&
                 (d_internal_desc_add_copy(_r,
                                           g,
                                           _out) != 0) )
            {
                return -1;
            }

            // one left open: the next round's
            if ( (join) ||
                 (step == 2u) )
            {
                d_internal_desc_add_result(_next,
                                           g);
            }
        }
    }

    return 0;
}

/**
 * @brief Items joined by a separator and a conjunction - "3, 8 and 13", with
 *        or without the comma before the conjunction (the serial comma, which
 *        the result records) - or, for a join, by the separator alone.
 *
 * @note Each round reads each list so far one item longer, up to
 *       D_INTERNAL_DESC_ROUNDS rounds; a list of one item is read only where
 *       the list may be one.
 *
 * @param[in,out] _r   the reading.
 * @param[in]     _e   the list.
 * @param[in]     _at  its first token.
 * @return the lists read, or `NULL` for none.
 */
static struct dj_desc_result*
d_internal_desc_list(
    struct dj_internal_desc_reader* _r,
    const struct dj_desc_elem*      _e,
    size_t                          _at
)
{
    struct dj_internal_desc_results   out = { NULL, NULL };
    struct dj_internal_desc_results   frontier = { NULL, NULL };
    struct dj_internal_desc_results   next = { 0 };
    struct dj_desc_elem               item = *_e;
    const struct dj_desc_result*      first = NULL;
    struct dj_desc_result*            f = NULL;

    item.type  = D_DESC_ELEM_SLOT;
    item.agree = 0;

    // each list so far is a result whose term holds its items
    for (first = d_internal_desc_slot(_r,
                                      &item,
                                      _at);
         first != NULL;
         first = first->next)
    {
        f = d_internal_desc_list_first(_r,
                                       _at,
                                       first);

        // no first item
        if (f == NULL)
        {
            return out.head;
        }

        f->penalty = first->penalty;
        d_internal_desc_add_result(&frontier,
                                   f);
    }

    // one item more each round
    for (size_t round = 0;
         ( (round < D_INTERNAL_DESC_ROUNDS) &&
           (frontier.head != NULL) );
         ++round)
    {
        next.head = NULL;
        next.tail = NULL;

        // each list so far
        for (f = frontier.head; f != NULL; f = f->next)
        {
            // list1: a list of one item is a list
            if ( (_e->mode & D_DESC_MODE_ONE) &&
                 (f->term->count == 1u) )
            {
                (void)d_internal_desc_add_copy(_r,
                                               f,
                                               &out);
            }

            // no scratch
            if (d_internal_desc_list_on(_r,
                                        _e,
                                        &item,
                                        _at,
                                        f,
                                        &out,
                                        &next) != 0)
            {
                return out.head;
            }
        }

        frontier = next;
    }

    return out.head;
}

/**
 * @brief Elements _lo to _hi, in turn: the ways read before them become the
 *        ways read after them.
 *
 * @note An optional or a choice reads its own elements, and the sequence goes
 *       on after them.
 *
 * @param[in,out] _r       the reading.
 * @param[in]     _x       the construction.
 * @param[in]     _lo      the first element.
 * @param[in]     _hi      the element past the last.
 * @param[in,out] _states  the ways of reading.
 */
static void
d_internal_desc_sequence(
    struct dj_internal_desc_reader*    _r,
    const struct dj_desc_construction* _x,
    size_t                             _lo,
    size_t                             _hi,
    struct dj_internal_desc_states*    _states
);

/**
 * @brief The word a {=lemma} slot wanted where nothing read: the form agreement
 *        asks for, as the writer would choose it ("est" after "la pile", not
 *        "être"), or the lemma when the lexicon has none of it; a function
 *        word's class for a determiner, a preposition or a conjunction.
 *
 * @param[in,out] _r     the reading: the word's symbol.
 * @param[in]     _s     the way of reading: the features of the slot agreed
 *                       with.
 * @param[in]     _e     the element.
 * @param[out]    _word  1 for a word, 0 for a class.
 * @return the word's or the class's symbol.
 */
static dj_desc_features
d_internal_desc_lemma_wanted(
    struct dj_internal_desc_reader*      _r,
    const struct dj_internal_desc_state* _s,
    const struct dj_desc_elem*           _e,
    int*                                 _word
)
{
    const struct dj_desc_lexicon*   lexicon = NULL;
    char                            text[64] = { 0 };

    const struct dj_desc_entry* entry =
        d_desc_internal_find_word(_r->session,
                                  d_desc_symbol_text(_r->session,
                                                     _e->symbol),
                                  0u,
                                  &lexicon);

    *_word = 1;

    // a lemma no lexicon has: as written
    if (entry == NULL)
    {
        return _e->symbol;
    }

    // "le", "la", "les": a determiner, whichever agreement wanted
    if (d_internal_desc_class(_r,
                              entry->category) != 0u)
    {
        *_word = 0;

        return d_internal_desc_class(_r,
                                     entry->category);
    }

    dj_desc_features want = d_internal_desc_verb_want(_r->session->language,
                                                      entry->category,
                                                      _e);

    // an agreeing lemma: its slot's features too
    if ( (_e->agree != 0u) &&
         (_e->agree <= D_CFG_DESC_SLOTS) )
    {
        want = d_desc_features_merge(_r->session->language,
                                     want,
                                     _s->features[_e->agree - 1u]);
    }

    size_t size = d_desc_internal_entry_form(
                      _r->session->language,
                      entry,
                      d_desc_internal_form_choose(_r->session->language,
                                                  entry,
                                                  want),
                      text,
                      sizeof(text));

    return ( (size == 0u) ||
             (size >= sizeof(text)) )
               ? _e->symbol
               : d_desc_symbol(_r->session,
                               text,
                               size);
}

/**
 * @brief Keeps the word a {=lemma} element wanted as expected at a token
 *        (d_internal_desc_lemma_wanted).
 *
 * @param[in,out] _r   the reading.
 * @param[in]     _s   the way of reading: what was read before the element.
 * @param[in]     _e   the element.
 * @param[in]     _at  the token.
 */
static void
d_internal_desc_expect_lemma(
    struct dj_internal_desc_reader*      _r,
    const struct dj_internal_desc_state* _s,
    const struct dj_desc_elem*           _e,
    size_t                               _at
)
{
    int                word = 0;

    const dj_desc_features wanted = d_internal_desc_lemma_wanted(_r,
                                                                 _s,
                                                                 _e,
                                                                 &word);
    d_internal_desc_expect(_r,
                           _at,
                           (uint32_t)wanted,
                           word);

    return;
}

/**
 * @brief Whether a word is one a {=lemma} element reads: an entry with that
 *        lemma or sense, in a form that agrees with what the element wants.
 *
 * @param[in] _language  the language.
 * @param[in] _e         the element.
 * @param[in] _lemma     its lemma's text.
 * @param[in] _entry     the word's entry.
 * @param[in] _have      the features of the word's form.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_lemma_is(
    const struct dj_desc_language* _language,
    const struct dj_desc_elem*     _e,
    const char*                    _lemma,
    const struct dj_desc_entry*    _entry,
    dj_desc_features               _have
)
{
    return ( ( (strcmp(_entry->lemma,
                       _lemma) == 0) ||
               ( (_entry->sense != NULL) &&
                 (strcmp(_entry->sense,
                         _lemma) == 0) ) ) &&
             (d_desc_features_agree(_language,
                                    _have,
                                    _e->want)) );
}

/**
 * @brief Whether a {=lemma} element's way through an entry, in a form's
 *        features, is one taken already at the token.
 *
 * @param[in] _taken        the entries taken.
 * @param[in] _taken_have   the features each was taken in.
 * @param[in] _taken_count  how many were taken.
 * @param[in] _entry        the entry.
 * @param[in] _have         the features of its form.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_lemma_taken(
    const struct dj_desc_entry* const* _taken,
    const dj_desc_features*            _taken_have,
    size_t                             _taken_count,
    const struct dj_desc_entry*        _entry,
    dj_desc_features                   _have
)
{
    // each way taken, against this one
    for (size_t k = 0; k < _taken_count; ++k)
    {
        // the same entry, in the same features
        if ( (_taken[k] == _entry) &&
             (_taken_have[k] == _have) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Reads a {=lemma} element: a word whose entry has that lemma or
 *        sense, in a form that agrees with what the element wants; one way on
 *        for each entry that reads so in each set of features its forms
 *        there say (French's "les" two, masculine and feminine), and its
 *        agreement recorded.
 *
 * @note Where none reads, what was wanted is kept as expected
 *       (d_internal_desc_expect_lemma).
 *
 * @param[in,out] _r    the reading.
 * @param[in]     _e    the element.
 * @param[in]     _s    the way of reading before it.
 * @param[in,out] _out  the ways after it.
 */
static void
d_internal_desc_lemma(
    struct dj_internal_desc_reader* _r,
    const struct dj_desc_elem*      _e,
    struct dj_internal_desc_state*  _s,
    struct dj_internal_desc_states* _out
)
{
    const struct dj_desc_language*   language = _r->session->language;
    const struct dj_desc_entry*      taken[8] = { 0 };
    dj_desc_features                 taken_have[8] = { 0 };
    size_t                           taken_count = 0;

    // past the end: what was expected
    if (d_internal_desc_token(_r,
                              _s->pos) == NULL)
    {
        d_internal_desc_expect_lemma(_r,
                                     _s,
                                     _e,
                                     _s->pos);

        return;
    }

    // the spot first: it adds its senses' names, which may move the lemma's
    const struct dj_desc_spot* spot = d_desc_internal_spot(_r->session,
                                                           _r->chart,
                                                           _s->pos);
    const char* lemma = d_desc_symbol_text(_r->session,
                                           _e->symbol);

    // each lexeme at the token, once each
    for (size_t i = 0; i < spot->count; ++i)
    {
        const struct dj_desc_entry* entry = spot->lexemes[i].analysis.entry;
        const unsigned form = spot->lexemes[i].analysis.form;
        const dj_desc_features have = d_desc_internal_form_features(language,
                                                                    entry,
                                                                    form);

        // not the lemma, or taken already in these features: each entry
        // once in each set of features
        if ( (!d_internal_desc_lemma_is(language,
                                        _e,
                                        lemma,
                                        entry,
                                        have)) ||
             (d_internal_desc_lemma_taken(taken,
                                          taken_have,
                                          taken_count,
                                          entry,
                                          have)) )
        {
            continue;
        }

        // noted, while there is room
        if (taken_count < sizeof(taken) / sizeof(taken[0]))
        {
            taken_have[taken_count] = have;
            taken[taken_count++]    = entry;
        }

        struct dj_internal_desc_state* c = d_internal_desc_copy_state(_r,
                                                                      _s);

        // no scratch for the way
        if (c == NULL)
        {
            return;
        }

        c->pos    = (uint16_t)(_s->pos + spot->lexemes[i].analysis.words);
        c->lemmas = d_desc_features_merge(language,
                                          c->lemmas,
                                          have);

        // an agreeing lemma: its agreement
        if (_e->agree != 0u)
        {
            d_internal_desc_agreement(language,
                                      c,
                                      _e,
                                      d_internal_desc_plural_of(language,
                                                                have),
                                      have,
                                      entry,
                                      form);
        }

        d_internal_desc_add_state(_out,
                                  c);
    }

    // none: what was expected
    if (taken_count == 0u)
    {
        d_internal_desc_expect_lemma(_r,
                                     _s,
                                     _e,
                                     _s->pos);
    }

    return;
}

/**
 * @brief The number an agreement's form says: its first the singular, its
 *        second the plural ({is|are}).
 *
 * @param[in] _language  the language.
 * @param[in] _said      the form said: 0 its first, 1 its second.
 * @return the features.
 */
static dj_desc_features
d_internal_desc_said_number(
    const struct dj_desc_language* _language,
    unsigned                       _said
)
{
    return (_said != 0u) ? D_DESC_VAL(_language,
                                      NUMBER,
                                      PL)
                         : D_DESC_VAL(_language,
                                      NUMBER,
                                      SG);
}

/**
 * @brief Adds every way of reading of one list to the end of another, in
 *        turn.
 *
 * @param[in,out] _out    the list added to.
 * @param[in]     _ways   the ways added: each moved, in turn.
 */
static void
d_internal_desc_add_states(
    struct dj_internal_desc_states*       _out,
    const struct dj_internal_desc_states* _ways
)
{
    struct dj_internal_desc_state*   following = NULL;

    // each way, onto the list
    for (struct dj_internal_desc_state* c = _ways->head;
         c != NULL;
         c = following)
    {
        following = c->next;
        d_internal_desc_add_state(_out,
                                  c);
    }

    return;
}

/**
 * @brief Fills a run's slot in a way of reading with a run of none, its trace
 *        standing where the way is.
 *
 * @param[in,out] _r  the reading.
 * @param[in]     _e  the run.
 * @param[in,out] _s  the way.
 */
static void
d_internal_desc_run_none(
    struct dj_internal_desc_reader* _r,
    const struct dj_desc_elem*      _e,
    struct dj_internal_desc_state*  _s
)
{
    _s->slot[_e->slot]  = d_internal_desc_list_term(_r,
                                                    NULL,
                                                    0,
                                                    NULL);
    _s->trace[_e->slot] = d_internal_desc_trace(_r,
                                                D_DESC_TRACE_RUN,
                                                0,
                                                0,
                                                NULL,
                                                0,
                                                _s->pos,
                                                _s->pos);

    return;
}

/**
 * @brief Reads a word or the article in one way of reading: on past the
 *        token that is it ("a" or "an" for the article), else the word kept
 *        as expected there.
 *
 * @param[in,out] _r    the reading.
 * @param[in]     _e    the element.
 * @param[in,out] _s    the way.
 * @param[in]     _t    the token it is at, or `NULL`.
 * @param[in,out] _out  the ways after the element.
 */
static void
d_internal_desc_step_word(
    struct dj_internal_desc_reader* _r,
    const struct dj_desc_elem*      _e,
    struct dj_internal_desc_state*  _s,
    const struct dj_desc_token*     _t,
    struct dj_internal_desc_states* _out
)
{
    // the word, a mark, or the article where it stands
    if ( (_t != NULL) &&
         ( ( (_e->type == D_DESC_ELEM_LIT) &&
             (_t->symbol == _e->symbol) ) ||
           ( (_e->type == D_DESC_ELEM_ART) &&
             ( (strcmp(_t->text,
                       "a") == 0) ||
               (strcmp(_t->text,
                       "an") == 0) ) ) ) )
    {
        ++_s->pos;
        d_internal_desc_add_state(_out,
                                  _s);

        return;
    }

    d_internal_desc_expect(_r,
                           _s->pos,
                           (_e->type == D_DESC_ELEM_ART)
                               ? d_desc_symbol(_r->session,
                                               "a",
                                               1)
                               : _e->symbol,
                           1);

    return;
}

/**
 * @brief Reads an agreement's form in one way of reading ({is|are}): on past
 *        the token that is one of its forms, with what it agrees in recorded;
 *        else both forms kept as expected there.
 *
 * @param[in,out] _r    the reading.
 * @param[in]     _e    the element.
 * @param[in,out] _s    the way.
 * @param[in]     _t    the token it is at, or `NULL`.
 * @param[in,out] _out  the ways after the element.
 */
static void
d_internal_desc_step_agree(
    struct dj_internal_desc_reader* _r,
    const struct dj_desc_elem*      _e,
    struct dj_internal_desc_state*  _s,
    const struct dj_desc_token*     _t,
    struct dj_internal_desc_states* _out
)
{
    // neither form, where one stands
    if ( (_t == NULL) ||
         ( (_t->symbol != _e->symbol) &&
           (_t->symbol != _e->separator) ) )
    {
        d_internal_desc_expect(_r,
                               _s->pos,
                               _e->symbol,
                               1);
        d_internal_desc_expect(_r,
                               _s->pos,
                               _e->separator,
                               1);

        return;
    }

    const unsigned said = (_t->symbol == _e->symbol) ? 0u : 1u;
    ++_s->pos;
    d_internal_desc_agreement(_r->session->language,
                              _s,
                              _e,
                              said,
                              d_internal_desc_said_number(_r->session->language,
                                                          said),
                              NULL,
                              0u);
    d_internal_desc_add_state(_out,
                              _s);

    return;
}

/**
 * @brief Reads a slot or a list in one way of reading: a way on for each of
 *        its readings the slot takes (d_internal_desc_fill_slot).
 *
 * @param[in,out] _r    the reading.
 * @param[in]     _e    the slot or the list.
 * @param[in]     _s    the way.
 * @param[in,out] _out  the ways after the element.
 */
static void
d_internal_desc_step_slot(
    struct dj_internal_desc_reader* _r,
    const struct dj_desc_elem*      _e,
    struct dj_internal_desc_state*  _s,
    struct dj_internal_desc_states* _out
)
{
    const struct dj_desc_result*     r = NULL;

    // each reading of the slot, or list, at the token
    for (r = (_e->type == D_DESC_ELEM_LIST)
                 ? d_internal_desc_list(_r,
                                        _e,
                                        _s->pos)
                 : d_internal_desc_slot(_r,
                                        _e,
                                        _s->pos);
         r != NULL;
         r = r->next)
    {
        struct dj_internal_desc_state* c = d_internal_desc_fill_slot(_r,
                                                                     _s,
                                                                     _e,
                                                                     r);

        // a way on
        if (c != NULL)
        {
            d_internal_desc_add_state(_out,
                                      c);
        }
    }

    return;
}

/**
 * @brief One round of a run: each way of the round's, one item more, by each
 *        of the item's readings - its slot holding the items so far and the
 *        trace of the run so far.
 *
 * @param[in,out] _r         the reading.
 * @param[in]     _e         the run.
 * @param[in]     _item      a slot of its item.
 * @param[in]     _frontier  the round's ways.
 * @param[out]    _next      the ways one item longer.
 */
static void
d_internal_desc_run_more(
    struct dj_internal_desc_reader*       _r,
    const struct dj_desc_elem*            _e,
    const struct dj_desc_elem*            _item,
    const struct dj_internal_desc_states* _frontier,
    struct dj_internal_desc_states*       _next
)
{
    const struct dj_desc_trace*            kids[2] = { 0 };
    const struct dj_desc_result*           r = NULL;

    _next->head = NULL;
    _next->tail = NULL;

    // a way whose run could not be made (a spent scratch) reads no more
    for (const struct dj_internal_desc_state* c = _frontier->head;
         c != NULL;
         c = c->next)
    {
        // each way with a run: one item more
        for (r = (c->slot[_e->slot] != NULL)
                     ? d_internal_desc_slot(_r,
                                            _item,
                                            c->pos)
                     : NULL;
             r != NULL;
             r = r->next)
        {
            struct dj_internal_desc_state* m = d_internal_desc_copy_state(_r,
                                                                          c);

            // no scratch for the way
            if (m == NULL)
            {
                break;
            }

            m->slot[_e->slot]  =
                d_internal_desc_list_term(_r,
                                          c->slot[_e->slot]->items,
                                          c->slot[_e->slot]->count,
                                          r->term);
            kids[0]            = c->trace[_e->slot];
            kids[1]            = r->trace;
            m->trace[_e->slot] = d_internal_desc_trace(
                _r,
                D_DESC_TRACE_RUN,
                0,
                0,
                kids,
                2,
                (kids[0] != NULL) ? kids[0]->start : c->pos,
                r->end);
            m->pos             = r->end;
            d_internal_desc_merge(m,
                                  r,
                                  0);
            d_internal_desc_add_state(_next,
                                      m);
        }
    }

    return;
}

/**
 * @brief Reads a run in one way of reading ({many X}): none, then one item
 *        more at a time, each run a way on, up to D_INTERNAL_DESC_ROUNDS
 *        items.
 *
 * @param[in,out] _r    the reading.
 * @param[in]     _e    the run.
 * @param[in,out] _s    the way: its run of none.
 * @param[in,out] _out  the ways after the element.
 */
static void
d_internal_desc_step_run(
    struct dj_internal_desc_reader* _r,
    const struct dj_desc_elem*      _e,
    struct dj_internal_desc_state*  _s,
    struct dj_internal_desc_states* _out
)
{
    struct dj_internal_desc_states   frontier = { NULL, NULL };
    struct dj_internal_desc_states   next = { 0 };
    struct dj_desc_elem              item = *_e;

    item.type = D_DESC_ELEM_SLOT;
    d_internal_desc_run_none(_r,
                             _e,
                             _s);
    struct dj_internal_desc_state* c = d_internal_desc_copy_state(_r,
                                                                  _s);

    // no scratch for the run of none
    if (c == NULL)
    {
        return;
    }

    d_internal_desc_add_state(&frontier,
                              _s);
    d_internal_desc_add_state(_out,
                              c);

    // one item more each round
    for (size_t round = 0;
         ( (round < D_INTERNAL_DESC_ROUNDS) &&
           (frontier.head != NULL) );
         ++round)
    {
        d_internal_desc_run_more(_r,
                                 _e,
                                 &item,
                                 &frontier,
                                 &next);

        // each run a way on, kept apart from the next round's
        for (c = next.head; c != NULL; c = c->next)
        {
            struct dj_internal_desc_state* kept = d_internal_desc_copy_state(_r,
                                                                             c);

            // a way on, its run as it stands
            if (kept != NULL)
            {
                d_internal_desc_add_state(_out,
                                          kept);
            }
        }

        frontier = next;
    }

    return;
}

/**
 * @brief Reads an optional in one way of reading ([x]): left out, the way as
 *        it stands; and said, its elements read from a copy, its bit set in
 *        the choices.
 *
 * @param[in,out] _r    the reading.
 * @param[in]     _x    the construction.
 * @param[in]     _e    the optional.
 * @param[in,out] _s    the way.
 * @param[in,out] _out  the ways after the element.
 */
static void
d_internal_desc_step_opt(
    struct dj_internal_desc_reader*    _r,
    const struct dj_desc_construction* _x,
    const struct dj_desc_elem*         _e,
    struct dj_internal_desc_state*     _s,
    struct dj_internal_desc_states*    _out
)
{
    struct dj_internal_desc_states   sub = { 0 };

    struct dj_internal_desc_state* c = d_internal_desc_copy_state(_r,
                                                                  _s);

    // no scratch for the way
    if (c == NULL)
    {
        return;
    }

    c->choices |= (uint32_t)1u << _e->bit;
    sub.head    = c;
    sub.tail    = c;
    d_internal_desc_sequence(_r,
                             _x,
                             _e->lo,
                             _e->hi,
                             &sub);
    d_internal_desc_add_state(_out,
                              _s);
    d_internal_desc_add_states(_out,
                               &sub);

    return;
}

/**
 * @brief Reads a choice in one way of reading ({a|b}): each alternative's
 *        elements read from a copy, the alternative read set at its bit in
 *        the choices.
 *
 * @param[in,out] _r    the reading.
 * @param[in]     _x    the construction.
 * @param[in]     _e    the choice.
 * @param[in]     _s    the way.
 * @param[in,out] _out  the ways after the element.
 */
static void
d_internal_desc_step_alt(
    struct dj_internal_desc_reader*    _r,
    const struct dj_desc_construction* _x,
    const struct dj_desc_elem*         _e,
    struct dj_internal_desc_state*     _s,
    struct dj_internal_desc_states*    _out
)
{
    const struct dj_desc_grammar*    g = &_r->session->grammar;
    struct dj_internal_desc_states   sub = { 0 };
    unsigned                         alternative = 0;
    size_t                           lo = _e->lo;

    // the alternatives end at the empty words between them, and at its end
    for (size_t i = _e->lo; i <= _e->hi; ++i)
    {
        // inside an alternative: on to its end
        if ( (i < _e->hi) &&
             (!( (g->elems[i].type == D_DESC_ELEM_LIT) &&
                 (g->elems[i].symbol == 0u) )) )
        {
            continue;
        }

        struct dj_internal_desc_state* c = d_internal_desc_copy_state(_r,
                                                                      _s);

        // no scratch for the way
        if (c == NULL)
        {
            return;
        }

        c->choices |= (uint32_t)alternative << _e->bit;
        sub.head    = c;
        sub.tail    = c;
        d_internal_desc_sequence(_r,
                                 _x,
                                 lo,
                                 i,
                                 &sub);
        d_internal_desc_add_states(_out,
                                   &sub);
        lo = i + 1u;
        ++alternative;
    }

    return;
}

/**
 * @brief Reads one element: the ways read before it become the ways read
 *        after it.
 *
 * @param[in,out] _r       the reading.
 * @param[in]     _x       the construction.
 * @param[in]     _e       the element.
 * @param[in,out] _states  the ways of reading.
 */
static void
d_internal_desc_step(
    struct dj_internal_desc_reader*    _r,
    const struct dj_desc_construction* _x,
    const struct dj_desc_elem*         _e,
    struct dj_internal_desc_states*    _states
)
{
    struct dj_internal_desc_states   out = { NULL, NULL };
    struct dj_internal_desc_state*   rest = NULL;

    // each way, stepped by the element
    for (struct dj_internal_desc_state* s = _states->head; s != NULL; s = rest)
    {
        rest = s->next;

        // a word, a mark, an agreement, a lemma, a slot, a run, a [ ], or a
        // choice
        switch (_e->type)
        {
            case D_DESC_ELEM_LIT:
            case D_DESC_ELEM_ART:
                d_internal_desc_step_word(_r,
                                          _e,
                                          s,
                                          d_internal_desc_token(_r,
                                                                s->pos),
                                          &out);
                break;

            case D_DESC_ELEM_AGREE:
                d_internal_desc_step_agree(_r,
                                           _e,
                                           s,
                                           d_internal_desc_token(_r,
                                                                 s->pos),
                                           &out);
                break;

            case D_DESC_ELEM_LEMMA:
                d_internal_desc_lemma(_r,
                                      _e,
                                      s,
                                      &out);
                break;

            case D_DESC_ELEM_SLOT:
            case D_DESC_ELEM_LIST:
                d_internal_desc_step_slot(_r,
                                          _e,
                                          s,
                                          &out);
                break;

            case D_DESC_ELEM_MANY:
                d_internal_desc_step_run(_r,
                                         _e,
                                         s,
                                         &out);
                break;

            case D_DESC_ELEM_OPT:
                d_internal_desc_step_opt(_r,
                                         _x,
                                         _e,
                                         s,
                                         &out);
                break;

            case D_DESC_ELEM_ALT:
                d_internal_desc_step_alt(_r,
                                         _x,
                                         _e,
                                         s,
                                         &out);
                break;

            default:
                break;
        }
    }

    *_states = out;

    return;
}

/*
d_internal_desc_sequence
  Each element in turn (d_internal_desc_step) while any way reads on; past an
optional or a choice, which reads its own elements, the next is the one after
them.
*/
static void
d_internal_desc_sequence(
    struct dj_internal_desc_reader*    _r,
    const struct dj_desc_construction* _x,
    size_t                             _lo,
    size_t                             _hi,
    struct dj_internal_desc_states*    _states
)
{
    const struct dj_desc_grammar*   g = &_r->session->grammar;

    // each element, while there are ways
    for (size_t i = _lo;
         ( (i < _hi) &&
           (_states->head != NULL) );
         ++i)
    {
        const struct dj_desc_elem* e = &g->elems[i];
        d_internal_desc_step(_r,
                             _x,
                             e,
                             _states);

        // a [ ] or a choice: its elements read inside it
        if ( (e->type == D_DESC_ELEM_OPT) ||
             (e->type == D_DESC_ELEM_ALT) )
        {
            i = (size_t)e->hi - 1u;
        }
    }

    return;
}


//==============================================================================
// 6.  CATEGORIES
//==============================================================================

/**
 * @brief Whether a construction's slot takes a number itself.
 *
 * @param[in] _r     the reading.
 * @param[in] _x     the construction.
 * @param[in] _slot  the slot.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_takes_number(
    const struct dj_internal_desc_reader* _r,
    const struct dj_desc_construction*    _x,
    unsigned                              _slot
)
{
    const struct dj_desc_grammar*   g = &_r->session->grammar;

    // the construction's slots, for this one
    for (size_t i = _x->lo; i < _x->hi; ++i)
    {
        if ( (g->elems[i].type == D_DESC_ELEM_SLOT) &&
             (g->elems[i].slot == _slot) )
        {
            return (g->elems[i].take == D_DESC_TAKE_NUMBER);
        }
    }

    return 0;
}

/**
 * @brief Whether a word is another as the orthography writes it before a
 *        vowel, glued to what follows: "s'", "se".
 *
 * @param[in] _language  the language.
 * @param[in] _glued     the word, which ends in an apostrophe.
 * @param[in] _whole     the other.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_glued_as(
    const struct dj_desc_language* _language,
    const char*                    _glued,
    const char*                    _whole
)
{
    const size_t n = strlen(_glued);

    // not one that glues
    if ( (n == 0u) ||
         (_glued[n - 1u] != '\'') )
    {
        return 0;
    }

    // each elision, the glued form and the whole
    for (const char* const* pair = _language->orthography.elisions;
         ( (pair != NULL) &&
           (pair[0] != NULL) );
         pair += 2)
    {
        if ( (strcmp(pair[0],
                     _glued) == 0) &&
             (strcmp(pair[1],
                     _whole) == 0) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether what was read disagrees with the slot it agrees with.
 *
 * @note A word does when it is not the form writing would choose for the
 *       features its slot wants and the slot agreed with has, unless it is
 *       spelled as that form is ("les" is both genders' plural); anything else,
 *       when its number or its features are not the other's. A pronoun takes
 *       the other's person, number and gender, not its case or shape: "se"
 *       agrees with "ils" (DS185 A); and so does its form glued to what
 *       follows it, "s'", which the orthography writes "se" as before a
 *       vowel (DS190 A).
 *
 * @param[in] _r  the reading.
 * @param[in] _s  the way of reading.
 * @param[in] _k  the agreement.
 * @return 1 when it disagrees, else 0.
 */
static int
d_internal_desc_disagrees(
    const struct dj_internal_desc_reader* _r,
    const struct dj_internal_desc_state*  _s,
    size_t                                _k
)
{
    const struct dj_desc_language*   language = _r->session->language;
    const struct dj_desc_entry*      entry    = _s->agree_entry[_k];
    unsigned                         slot     = _s->agree_slot[_k];
    unsigned                         want     = _s->plural[slot];
    dj_desc_features                 target   = _s->features[slot];
    unsigned                         chosen = 0u;
    char                             read_as[128] = { 0 };
    char                             written[128] = { 0 };

    // a pronoun agrees in person, number and gender, its case and shape
    // its own slot's: "me" agrees with "je", not as "je" (DS185 A)
    if ( (entry != NULL) &&
         (entry->category == D_DESC_CATEGORY_PRONOUN) )
    {
        target &= (dj_desc_features)~((dj_desc_features)(
                      D_DESC_DIM(language,
                                 CASE) |
                      D_DESC_DIM(language,
                                 SHAPE)));
    }

    // the form writing would choose
    if (entry != NULL)
    {
        chosen = d_desc_internal_form_choose(
                     language,
                     entry,
                     d_desc_features_merge(language,
                                           _s->agree_want[_k],
                                           target));

        // the same as read: it agrees
        if (chosen == _s->agree_form[_k])
        {
            return 0;
        }

        (void)d_desc_internal_entry_form(language,
                                         entry,
                                         _s->agree_form[_k],
                                         read_as,
                                         sizeof(read_as));
        (void)d_desc_internal_entry_form(language,
                                         entry,
                                         chosen,
                                         written,
                                         sizeof(written));

        return ( (strcmp(read_as,
                         written) != 0) &&
                 (!d_internal_desc_glued_as(language,
                                            read_as,
                                            written)) );
    }

    return ( ( (want != 2u)                &&
               (_s->agree_seen[_k] != 2u)  &&
               (want != _s->agree_seen[_k]) ) ||
             (!d_desc_features_agree(language,
                                     _s->agree_features[_k],
                                     target)) );
}

/**
 * @brief Tallies the numbers a construction read bare, each by its use: a count
 *        when a later slot agrees with it ("{number} {noun@1}": "two numbers"),
 *        a value otherwise ("push 3"), unless a smaller construction already
 *        made it a count.
 *
 * @note A bare number passed up is decided again by each construction it fills,
 *       which only a count survives.
 *
 * @param[in]     _x       the construction.
 * @param[in]     _s       the way it was read.
 * @param[in,out] _result  its result: its values and counts.
 */
static void
d_internal_desc_tally_slots(
    const struct dj_desc_construction*   _x,
    const struct dj_internal_desc_state* _s,
    struct dj_desc_result*               _result
)
{
    size_t k = 0u;

    // each slot that holds a number
    for (size_t i = 0; i < _x->slots; ++i)
    {
        if ( (_s->slot[i] == NULL) ||
             (_s->slot[i]->kind != D_DESC_TERM_NUMBER) )
        {
            continue;
        }

        // the agreements, for one with the slot
        for (k = 0;
             ( (k < _s->agrees) &&
               (_s->agree_slot[k] != i) );
             ++k)
        {
        }

        // a number a word agrees with is a count; one not counted, a value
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

/**
 * @brief A construction's features read whole, and its number: its lead
 *        slot's features, else its lemma words'; a number read as a thing
 *        one; the number its line says (number=sg or pl; DS151 A), in the
 *        third person where they say no person; where they say no number,
 *        the meaning's; and its number, where the features say one.
 *
 * @note A number read as a thing is one ("8 est sur la pile"); only a count,
 *       a number its noun agrees with, says how many. "vacui" is plural
 *       though (adj empty) says nothing of it. A line's number is read as
 *       written (DS163 A): "plusieurs", of no number of its own, plural.
 *
 * @param[in]     _r       the reading.
 * @param[in]     _x       the construction.
 * @param[in]     _s       the way it was read.
 * @param[in,out] _plural  the meaning's number (d_desc_internal_plural); its
 *                         number.
 * @return its features.
 */
static dj_desc_features
d_internal_desc_features_of(
    const struct dj_internal_desc_reader* _r,
    const struct dj_desc_construction*    _x,
    const struct dj_internal_desc_state*  _s,
    unsigned*                             _plural
)
{
    const struct dj_desc_language*   language = _r->session->language;
    const dj_desc_features           third = D_DESC_VAL(language,
                                                        PERSON,
                                                        THIRD);
    const dj_desc_features           sg = D_DESC_VAL(language,
                                                     NUMBER,
                                                     SG);
    const dj_desc_features           pl = D_DESC_VAL(language,
                                                     NUMBER,
                                                     PL);

    dj_desc_features features =
        (_x->lead < _x->slots) ? _s->features[_x->lead] : _s->lemmas;

    // a clause with no subject said: its finite verb's, the auxiliary's where
    // it has one (DS222 A)
    if (_x->gapped != 0u)
    {
        const dj_desc_features person = D_DESC_DIM(language,
                                                   PERSON);

        features = _s->lemmas;

        // the first slot with a person, where no lemma has one
        for (size_t k = 0;
             ( (k < _x->slots) &&
               ((features & person) == 0u) );
             ++k)
        {
            features = ((_s->features[k] & person) != 0u) ? _s->features[k]
                                                          : features;
        }
    }

    // a number leading: singular and the third person
    if ( (_x->lead < _x->slots) &&
         (d_internal_desc_takes_number(_r,
                                       _x,
                                       _x->lead)) )
    {
        features = sg | third;
    }

    // a line that says its number: that number, and the third person where
    // no person is said
    if (_x->number != 0u)
    {
        features = (features & ~D_DESC_DIM(language,
                                           NUMBER)) |
                   ( (_x->number == 1u) ? sg : pl );

        // no person said: the third
        if ((features & D_DESC_DIM(language,
                                   PERSON)) == 0u)
        {
            features |= third;
        }
    }

    // no number said: the third person, plural or singular as read
    if ( ((features & D_DESC_DIM(language,
                                 NUMBER)) == 0u) &&
         (*_plural != 2u) )
    {
        features = d_desc_features_merge(language,
                                         features,
                                         third | ( (*_plural == 1u) ? pl
                                                                    : sg ));
    }

    // plural
    if (D_DESC_IS(language,
                  features,
                  NUMBER,
                  PL))
    {
        *_plural = 1u;
    }
    else if (D_DESC_IS(language,
                       features,
                       NUMBER,
                       SG))
    {
        *_plural = 0u;
    }

    return features;
}

/**
 * @brief Keeps why a way that says an infinitive after another word than its
 *        verb's is not read (DS196 A), where it ends furthest, for the message
 *        when nothing reads.
 *
 * @param[in,out] _r  the reading: its chart's refusal.
 * @param[in]     _s  the way: the verb, and what read the infinitive.
 */
static void
d_internal_desc_led_astray(
    struct dj_internal_desc_reader*      _r,
    const struct dj_internal_desc_state* _s
)
{
    struct dj_desc_refusal why = { 0 };

    // a verb no lexicon has says nothing; nor does one that ends sooner
    if ( (_s->verb == NULL) ||
         (_s->pos < _r->chart->refused.end) )
    {
        return;
    }

    why.verb = _s->verb->lemma;
    why.led  = 1u;
    why.word = (_s->astray->to != 0u)
                   ? d_desc_symbol_text(_r->session,
                                        _s->astray->to)
                   : NULL;
    why.to   = _s->verb->to;
    why.end  = _s->pos;

    _r->chart->refused = why;

    return;
}

/**
 * @brief A meaning just made held to its clause's verb's frames
 *        (d_desc_internal_frames_fit), and a loose line's clause put in a
 *        clause's order (DS222 A).
 *
 * @param[in,out] _r      the reading.
 * @param[in]     _x      the construction.
 * @param[in]     _s      the way it was read.
 * @param[in,out] _made   the meaning, or `NULL`.
 * @param[in,out] _added  the cost, the frame's added.
 * @param[out]    _why    the refusal.
 * @return 0 when they let it be, or it has no clause; 1 when not; -1 when the
 *         scratch is spent.
 */
static int
d_internal_desc_held(
    struct dj_internal_desc_reader*      _r,
    const struct dj_desc_construction*   _x,
    const struct dj_internal_desc_state* _s,
    struct dj_desc_term*                 _made,
    unsigned*                            _added,
    struct dj_desc_refusal*              _why
)
{
    int fits = 0;

    // no clause to hold
    if ( (_made == NULL) ||
         (_x->clause == 0u) )
    {
        return 0;
    }

    fits = d_desc_internal_frames_fit(_r->session,
                                      _x,
                                      _s->slot,
                                      _s->verb,
                                      _made,
                                      _added,
                                      _why);

    // a loose line's parts, in a clause's order
    if ( (fits == 0)        &&
         (_x->loose != 0u)  &&
         (_x->clause == 1u) )
    {
        d_desc_internal_clause_order(
            _r->session,
            (const struct dj_desc_term**)_made->items,
            _made->count);
    }

    return fits;
}

/**
 * @brief What a construction read whole means, from one way of reading it: its
 *        meaning with the slots filled (a list made new carries the span it
 *        read, _at to the way's token); its features and its number
 *        (d_internal_desc_features_of); and what it adds to the penalty of what
 *        filled it, its own cost and 2 for each agreement not kept, and an
 *        adjunct's cost where its clause's verb has frames
 *        (d_desc_internal_frames_fit), which may refuse it: the chart keeps
 *        why.
 *
 * @param[in,out] _r         the reading.
 * @param[in]     _x         the construction.
 * @param[in]     _s         the way.
 * @param[in]     _at        its first token.
 * @param[out]    _term      its meaning.
 * @param[out]    _features  its features.
 * @param[out]    _plural    its number.
 * @param[out]    _added     what it adds to the penalty.
 * @return 0, or -1 when no meaning is made, its verb's frames do not let it
 *         be, or an infinitive is said after another word than its verb's
 *         (DS196 A).
 */
static int
d_internal_desc_complete(
    struct dj_internal_desc_reader*      _r,
    const struct dj_desc_construction*   _x,
    const struct dj_internal_desc_state* _s,
    size_t                               _at,
    const struct dj_desc_term**          _term,
    dj_desc_features*                    _features,
    unsigned*                            _plural,
    unsigned*                            _added
)
{
    // an infinitive after another word than its verb's: not read so
    if (_s->astray != NULL)
    {
        d_internal_desc_led_astray(_r,
                                   _s);

        return -1;
    }

    // every agreement against the slot it agrees with
    *_added = _x->cost;

    // each agreement: 2 for one that disagrees
    for (size_t k = 0; k < _s->agrees; ++k)
    {
        if (d_internal_desc_disagrees(_r,
                                      _s,
                                      k))
        {
            *_added += 2u;
        }
    }

    // a list: filled from the slots
    if (_x->meaning->kind == D_DESC_TERM_LIST)
    {
        struct dj_desc_term* made = d_internal_desc_fill_list(_r,
                                                              _x->meaning,
                                                              _s->slot);

        // a term made here carries the span it read
        if ( (made != NULL) &&
             (_s->pos > _at) )
        {
            made->start = _r->chart->tokens[_at].start;
            made->size  = _r->chart->tokens[_s->pos - 1u].start +
                          _r->chart->tokens[_s->pos - 1u].size -
                          _r->chart->tokens[_at].start;
        }

        // a clause its verb's frames hold (desc_frames.c)
        struct dj_desc_refusal why = { 0 };
        const int              fits = d_internal_desc_held(_r,
                                                           _x,
                                                           _s,
                                                           made,
                                                           _added,
                                                           &why);

        // what the frames refused, kept where it ends furthest, for the
        // message when nothing reads
        if ( (fits > 0)          &&
             (why.verb != NULL)  &&
             (_s->pos >= _r->chart->refused.end) )
        {
            why.end            = _s->pos;
            _r->chart->refused = why;
        }

        if (fits != 0)
        {
            _r->chart->spent = ( (_r->chart->spent) ||
                                 (fits < 0) );

            return -1;
        }

        *_term = made;
    }
    else
    {
        *_term = d_internal_desc_fill(_r,
                                      _x->meaning,
                                      _s->slot);
    }

    // no term made
    if (*_term == NULL)
    {
        return -1;
    }

    *_plural   = d_desc_internal_plural(_r->session,
                                        *_term);
    *_features = d_internal_desc_features_of(_r,
                                             _x,
                                             _s,
                                             _plural);

    return 0;
}

/**
 * @brief The result a construction read whole makes: its meaning, penalty,
 *        number and features (d_internal_desc_complete), what it saw - its
 *        serial comma, its grouping, its numbers as values and as counts - and
 *        its trace.
 *
 * @param[in,out] _r         the reading.
 * @param[in]     _x         the construction.
 * @param[in]     _s         the way it was read.
 * @param[in]     _at        its first token.
 * @param[in]     _term      its meaning.
 * @param[in]     _features  its features.
 * @param[in]     _plural    its number.
 * @param[in]     _penalty   its penalty.
 * @return the result, or `NULL` when the scratch is spent.
 */
static struct dj_desc_result*
d_internal_desc_made(
    struct dj_internal_desc_reader*      _r,
    const struct dj_desc_construction*   _x,
    const struct dj_internal_desc_state* _s,
    size_t                               _at,
    const struct dj_desc_term*           _term,
    dj_desc_features                     _features,
    unsigned                             _plural,
    unsigned                             _penalty
)
{
    struct dj_desc_result* result = d_internal_desc_result(_r,
                                                           _s->pos,
                                                           _term,
                                                           _penalty,
                                                           _plural);

    // no scratch for the result
    if (result == NULL)
    {
        return NULL;
    }

    result->serial   = _s->serial;
    result->grouping = _s->grouping;
    result->values   = _s->values;
    result->counts   = _s->counts;
    result->features = _features;
    result->line     = _x;
    result->verb     = (_x->meaning->kind == D_DESC_TERM_SLOT) ? _s->verb
                                                               : NULL;
    d_internal_desc_tally_slots(_x,
                                _s,
                                result);
    result->trace    = d_internal_desc_trace(_r,
                                             D_DESC_TRACE_CONSTRUCTION,
                                             _x->name,
                                             _s->choices,
                                             _s->trace,
                                             _x->slots,
                                             _at,
                                             _s->pos);

    return result;
}

/*
d_desc_internal_to_same
  A category that means no verb has none: two with none are alike, and one
with none is like a verb whose line says no to=.
*/
int
d_desc_internal_to_same(
    const struct dj_desc_entry* _a,
    const struct dj_desc_entry* _b
)
{
    const char* const a = (_a != NULL) ? _a->to : NULL;
    const char* const b = (_b != NULL) ? _b->to : NULL;

    return ( (a == b) ||
             ( (a != NULL)  &&
               (b != NULL)  &&
               (strcmp(a,
                       b) == 0) ) );
}

/**
 * @brief Adds a construction's reading by one way of reading it to a
 *        category's readings at a token: the way completed
 *        (d_internal_desc_complete), and kept once.
 *
 * @note One reading of a term once - but a term read with other features is
 *       another reading: "numeri" the nominative plural and the vocative,
 *       each a different slot's; and so is a verb read by another line of its
 *       word, which says another word before its infinitive (DS206 A). A term
 *       read again with the same features, up to the same token, keeps the
 *       lower penalty.
 *
 * @param[in,out] _r    the reading.
 * @param[in]     _x    the construction.
 * @param[in]     _s    the way.
 * @param[in]     _at   the token.
 * @param[in,out] _out  the readings.
 * @return 0, or -1 when the scratch is spent.
 */
static int
d_internal_desc_keep(
    struct dj_internal_desc_reader*      _r,
    const struct dj_desc_construction*   _x,
    const struct dj_internal_desc_state* _s,
    size_t                               _at,
    struct dj_internal_desc_results*     _out
)
{
    const struct dj_desc_term*   term = NULL;
    dj_desc_features             features = 0u;
    unsigned                     added = 0u;
    unsigned                     plural = 0u;

    // a way that makes no reading
    if (d_internal_desc_complete(_r,
                                 _x,
                                 _s,
                                 _at,
                                 &term,
                                 &features,
                                 &plural,
                                 &added) != 0)
    {
        return 0;
    }

    const unsigned              penalty = (unsigned)_s->penalty + added;
    const struct dj_desc_entry* verb    =
        (_x->meaning->kind == D_DESC_TERM_SLOT) ? _s->verb : NULL;

    // each reading kept, for the same one
    for (struct dj_desc_result* same = _out->head;
         same != NULL;
         same = same->next)
    {
        // the same end, features, term and word before its infinitive
        if ( (same->end == _s->pos)        &&
             (same->features == features)  &&
             (d_desc_term_equal(same->term,
                                term))     &&
             (d_desc_internal_to_same(same->verb,
                                      verb)) )
        {
            // the lower penalty kept
            if (penalty < same->penalty)
            {
                same->penalty = (uint16_t)penalty;
            }

            return 0;
        }
    }

    struct dj_desc_result* result = d_internal_desc_made(_r,
                                                         _x,
                                                         _s,
                                                         _at,
                                                         term,
                                                         features,
                                                         plural,
                                                         penalty);

    // no scratch for the result
    if (result == NULL)
    {
        return -1;
    }

    d_internal_desc_add_result(_out,
                               result);

    return 0;
}

/*
d_internal_desc_category
  Read once a token (the memo); a construction meant only for saying is not
read. Each construction's ways are read from a way at _at
(d_internal_desc_sequence) and each kept (d_internal_desc_keep). A spent
scratch stops it with what it read.
*/
static struct dj_desc_result*
d_internal_desc_category(
    struct dj_internal_desc_reader* _r,
    unsigned                        _category,
    size_t                          _at
)
{
    const struct dj_desc_grammar*        g = &_r->session->grammar;
    struct dj_internal_desc_states       states = { 0 };
    struct dj_internal_desc_results      out = { NULL, NULL };
    struct dj_internal_desc_state*       start = NULL;

    struct dj_desc_memo* memo =
        &_r->chart->memo[_category * (_r->chart->count + 1u) + _at];

    // read here already
    if (memo->state != 0u)
    {
        return memo->results;
    }

    memo->state = 1;

    // each construction of the category, until the scratch is spent
    for (size_t i = 0;
         ( (i < g->count) &&
           (!_r->chart->spent) );
         ++i)
    {
        const struct dj_desc_construction* x = &g->constructions[i];

        // another category's, or one that only writes
        if ( (x->category != _category) ||
             (x->use == D_DESC_USE_SAY) )
        {
            continue;
        }

        start = (struct dj_internal_desc_state*)d_desc_internal_arena_get(
                    _r->session->scratch,
                    sizeof(*start));

        // no scratch for the way
        if (start == NULL)
        {
            _r->chart->spent = 1;

            break;
        }

        start->pos  = (uint16_t)_at;
        d_internal_desc_tally_open(&start->values);
        d_internal_desc_tally_open(&start->counts);
        states.head = start;
        states.tail = start;
        d_internal_desc_sequence(_r,
                                 x,
                                 x->lo,
                                 x->hi,
                                 &states);

        // each way read whole
        for (struct dj_internal_desc_state* s = states.head;
             s != NULL;
             s = s->next)
        {
            // no scratch
            if (d_internal_desc_keep(_r,
                                     x,
                                     s,
                                     _at,
                                     &out) != 0)
            {
                break;
            }
        }
    }

    memo->results = out.head;
    memo->state   = 2;

    return out.head;
}


//==============================================================================
// 7.  THE CHART
//==============================================================================

/*
d_desc_internal_chart_open
  Its spots and its memo, in the session's scratch: a spot a token, a memo a
category and a token.
*/
int
d_desc_internal_chart_open(
    struct dj_desc*             _session,
    struct dj_desc_chart*       _chart,
    const struct dj_desc_token* _tokens,
    size_t                      _count
)
{
    memset(_chart,
           0,
           sizeof(*_chart));
    _chart->tokens = _tokens;
    _chart->count  = _count;
    _chart->spots  = (struct dj_desc_spot*)d_desc_internal_arena_get(
                         _session->scratch,
                         sizeof(*_chart->spots) * (_count + 1u));
    _chart->memo   = (struct dj_desc_memo*)d_desc_internal_arena_get(
                         _session->scratch,
                         sizeof(*_chart->memo) * (_count + 1u) *
                         (_session->grammar.category_count + 1u));

    return ( (_chart->spots == NULL) ||
             (_chart->memo == NULL) ) ? -1 : 0;
}

/*
d_desc_internal_chart_read
  The category's readings at the first token (d_internal_desc_category), those
that end at the last copied; one that ends sooner says the token past it
expected the end.
*/
struct dj_desc_result*
d_desc_internal_chart_read(
    struct dj_desc*       _session,
    struct dj_desc_chart* _chart,
    uint32_t              _category
)
{
    struct dj_internal_desc_reader    r = { 0 };
    struct dj_internal_desc_results   out = { NULL, NULL };
    struct dj_desc_result*            result = NULL;
    struct dj_desc_result*            copy = NULL;

    r.session = _session;
    r.chart   = _chart;

    // each reading of the category from the first token
    for (result = d_internal_desc_category(&r,
                                           _category,
                                           0);
         result != NULL;
         result = result->next)
    {
        // one that ends short: the end was expected there
        if (result->end != _chart->count)
        {
            d_internal_desc_expect(&r,
                                   result->end,
                                   0,
                                   0);

            continue;
        }

        copy =
            (struct dj_desc_result*)d_desc_internal_arena_get(_session->scratch,
                                                              sizeof(*copy));

        // no scratch for the copy
        if (copy == NULL)
        {
            _chart->spent = 1;

            break;
        }

        *copy = *result;
        d_internal_desc_add_result(&out,
                                   copy);
    }

    return out.head;
}


//==============================================================================
// 8.  THE READER, AS STEP 5'S PARSER SEES IT
//==============================================================================

/*
d_desc_internal_read_slot
  The chart is quiet while the slot reads, so a failed match records nothing. A
slot of a category reads nothing here: the parser reads categories.
*/
struct dj_desc_result*
d_desc_internal_read_slot(
    struct dj_desc*            _session,
    struct dj_desc_chart*      _chart,
    const struct dj_desc_elem* _e,
    size_t                     _at
)
{
    struct dj_internal_desc_reader   r = { 0 };
    int                              quiet = _chart->quiet;

    // a category is not read here
    if (_e->take & D_DESC_TAKE_CATEGORY)
    {
        return NULL;
    }

    r.session     = _session;
    r.chart       = _chart;
    _chart->quiet = 1;
    struct dj_desc_result* results = d_internal_desc_slot(&r,
                                                          _e,
                                                          _at);
    _chart->quiet = quiet;

    return results;
}

/*
d_desc_internal_read_number
  Read once a chart into the spot (d_internal_desc_number_term), as a sum asks
again and again.
*/
size_t
d_desc_internal_read_number(
    struct dj_desc*             _session,
    struct dj_desc_chart*       _chart,
    size_t                      _at,
    const struct dj_desc_term** _out
)
{
    struct dj_internal_desc_reader   r = { 0 };
    size_t                           n = 0;

    *_out = NULL;

    // past the end
    if (_at >= _chart->count)
    {
        return 0u;
    }

    // read once a chart, as a sum asks again and again
    struct dj_desc_spot* spot = &_chart->spots[_at];

    // the number at the token, read once
    if (!spot->number_done)
    {
        r.session          = _session;
        r.chart            = _chart;
        spot->number_done  = 1u;
        spot->number       = d_internal_desc_number_term(&r,
                                                         _at,
                                                         &n);
        spot->number_taken = (uint16_t)n;
    }

    // a number that is no ordinal
    if ( (spot->number != NULL) &&
         (!spot->number->number.ordinal) )
    {
        *_out = spot->number;

        return spot->number_taken;
    }

    return 0u;
}

/*
d_desc_internal_read_lemma
  As d_internal_desc_lemma reads: an entry with that lemma or sense, in a form
that agrees with what the element wants; one piece an entry in each set of
features its forms there say.
*/
size_t
d_desc_internal_read_lemma(
    struct dj_desc*            _session,
    struct dj_desc_chart*      _chart,
    const struct dj_desc_elem* _e,
    size_t                     _at,
    struct dj_desc_piece*      _out,
    size_t                     _capacity
)
{
    size_t                        n = 0;
    size_t                        k = 0u;

    // past the end
    if (_at >= _chart->count)
    {
        return 0;
    }

    // the spot first: it adds its senses' names, which may move the lemma's
    const struct dj_desc_spot* spot = d_desc_internal_spot(_session,
                                                           _chart,
                                                           _at);
    const char* lemma = d_desc_symbol_text(_session,
                                           _e->symbol);

    // as d_internal_desc_lemma: an entry with that lemma or sense, in a
    // form that agrees with what the element wants; each set of features
    // once
    for (size_t i = 0;
         ( (i < spot->count) &&
           (n < _capacity) );
         ++i)
    {
        const struct dj_desc_entry* entry = spot->lexemes[i].analysis.entry;
        const unsigned form = spot->lexemes[i].analysis.form;
        const dj_desc_features have =
            d_desc_internal_form_features(_session->language,
                                          entry,
                                          form);

        // each entry once in each set of features
        for (k = 0;
             ( (k < n) &&
               ( (_out[k].entry != entry) ||
                 (_out[k].have != have) ) );
             ++k)
        {
        }

        // not the lemma, or taken already
        if ( (!d_internal_desc_lemma_is(_session->language,
                                        _e,
                                        lemma,
                                        entry,
                                        have)) ||
             (k < n) )
        {
            continue;
        }

        memset(&_out[n],
               0,
               sizeof(_out[n]));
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

/**
 * @brief The agreements a language's forms say, of any category: each form's
 *        person, number and gender, once each.
 *
 * @param[in]  _language  the language.
 * @param[out] _out       the agreements.
 * @param[in]  _capacity  how many it holds.
 * @return how many.
 */
static size_t
d_internal_desc_agreements(
    const struct dj_desc_language* _language,
    dj_desc_features*              _out,
    size_t                         _capacity
)
{
    const dj_desc_features            mask = D_DESC_DIM(_language,
                                                        PERSON) |
                                             D_DESC_DIM(_language,
                                                        NUMBER) |
                                             D_DESC_DIM(_language,
                                                        GENDER);
    size_t                            n = 0;
    size_t                            k = 0u;

    // each form, for the agreements its features say
    for (const struct dj_desc_form_spec* spec = _language->forms;
         ( (spec != NULL) &&
           (spec->category != 0u) );
         ++spec)
    {
        const dj_desc_features said = spec->features & mask;

        // said already
        for (k = 0;
             ( (k < n) &&
               (_out[k] != said) );
             ++k)
        {
        }

        // a new one, while there is room
        if ( (said != 0u)  &&
             (k == n)      &&
             (n < _capacity) )
        {
            _out[n++] = said;
        }
    }

    return n;
}

/**
 * @brief Keeps what a {=lemma@N} element was expected to be where step 5's
 *        parser stopped, where the parse's stacks cannot say what the element
 *        agrees with (an agreeing word in a run or a list, a walk back past its
 *        bounds): every form agreement could ask for - the form chosen for each
 *        person, number and gender the language's forms say: "am", "is" and
 *        "are" for {=be.pres@1}, "has" and "have" for {=have@1} - each a word
 *        (DS9 C).
 *
 * @note Elsewhere d_desc_internal_read_expect_after names the one form from the
 *       stacks (DS9 A). A lemma no lexicon has, or a function word's, is what
 *       d_internal_desc_lemma_wanted says.
 *
 * @param[in,out] _r   the reading.
 * @param[in]     _e   the element.
 * @param[in]     _at  the token.
 */
static void
d_internal_desc_every_form(
    struct dj_internal_desc_reader* _r,
    const struct dj_desc_elem*      _e,
    size_t                          _at
)
{
    const struct dj_desc_language*   language = _r->session->language;
    const struct dj_desc_lexicon*    lexicon = NULL;
    struct dj_internal_desc_state    none = { 0 };
    dj_desc_features                 agreement[16] = { 0 };
    char                             text[64] = { 0 };
    size_t                           size = 0u;

    const struct dj_desc_entry* entry =
        d_desc_internal_find_word(_r->session,
                                  d_desc_symbol_text(_r->session,
                                                     _e->symbol),
                                  0u,
                                  &lexicon);
    const size_t n = d_internal_desc_agreements(language,
                                                agreement,
                                                16u);

    // no entry, no agreements, or a function word: the lemma alone
    if ( (entry == NULL)  ||
         (n == 0u)        ||
         (d_internal_desc_class(_r,
                                entry->category) != 0u) )
    {
        memset(&none,
               0,
               sizeof(none));
        d_internal_desc_expect_lemma(_r,
                                     &none,
                                     _e,
                                     _at);

        return;
    }

    const dj_desc_features want = d_internal_desc_verb_want(language,
                                                            entry->category,
                                                            _e);

    // each agreement's form
    for (size_t k = 0; k < n; ++k)
    {
        size = d_desc_internal_entry_form(
                   language,
                   entry,
                   d_desc_internal_form_choose(language,
                                               entry,
                                               d_desc_features_merge(
                                                   language,
                                                   want,
                                                   agreement[k])),
                   text,
                   sizeof(text));

        // a form: expected
        if ( (size != 0u) &&
             (size < sizeof(text)) )
        {
            d_internal_desc_expect(_r,
                                   _at,
                                   d_desc_symbol(_r->session,
                                                 text,
                                                 size),
                                   1);
        }
    }

    return;
}

/*
d_desc_internal_read_expect
  A word as itself, the article as "a", a slot by its name, a lemma as
d_internal_desc_lemma_wanted says it with nothing read before it, and a lemma
that agrees in every form (d_internal_desc_every_form). Other elements are no
terminal's and expect nothing.
*/
void
d_desc_internal_read_expect(
    struct dj_desc*            _session,
    struct dj_desc_chart*      _chart,
    const struct dj_desc_elem* _e,
    size_t                     _at
)
{
    struct dj_internal_desc_reader   r = { 0 };
    struct dj_internal_desc_state    none = { 0 };

    r.session = _session;
    r.chart   = _chart;
    memset(&none,
           0,
           sizeof(none));

    // a word or mark, the article, a slot, or a lemma
    switch (_e->type)
    {
        case D_DESC_ELEM_LIT:
            d_internal_desc_expect(&r,
                                   _at,
                                   _e->symbol,
                                   1);
            break;

        case D_DESC_ELEM_ART:
            d_internal_desc_expect(&r,
                                   _at,
                                   d_desc_symbol(_session,
                                                 "a",
                                                 1),
                                   1);
            break;

        case D_DESC_ELEM_SLOT:
            d_internal_desc_expect(&r,
                                   _at,
                                   d_internal_desc_slot_name(&r,
                                                             _e->take),
                                   0);
            break;

        // a word that agrees: every form agreement could ask for, where the
        // parser's stacks cannot say which (d_desc_internal_read_expect_after
        // says it from them, DS9 A)
        case D_DESC_ELEM_LEMMA:
            // an agreeing word: each of its forms
            if (_e->agree != 0u)
            {
                d_internal_desc_every_form(&r,
                                           _e,
                                           _at);

                break;
            }

            d_internal_desc_expect_lemma(&r,
                                         &none,
                                         _e,
                                         _at);
            break;

        default:
            break;
    }

    return;
}

/**
 * @brief The elements of a choice's alternative.
 *
 * @param[in]  _g   the grammar.
 * @param[in]  _e   the choice.
 * @param[in]  _n   the alternative.
 * @param[out] _lo  its first element.
 * @param[out] _hi  the element past its last; both the choice's end for an
 *                  alternative it has not.
 */
static void
d_internal_desc_alternative(
    const struct dj_desc_grammar* _g,
    const struct dj_desc_elem*    _e,
    unsigned                      _n,
    size_t*                       _lo,
    size_t*                       _hi
)
{
    size_t     i = 0u;
    unsigned   k = 0;

    // each word of the choice; an empty one ends an alternative
    for (*_lo = _e->lo, i = _e->lo; i <= _e->hi; ++i)
    {
        if ( (i < _e->hi) &&
             (!( (_g->elems[i].type == D_DESC_ELEM_LIT) &&
                 (_g->elems[i].symbol == 0u) )) )
        {
            continue;
        }

        // the alternative asked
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

/**
 * @brief Moves a way of reading past a word's, an agreement's or a lemma's
 *        piece, and records what it agrees in.
 *
 * @param[in,out] _r  the reading.
 * @param[in]     _e  the element.
 * @param[in]     _p  its piece.
 * @param[in,out] _s  the way.
 */
static void
d_internal_desc_replay_word(
    struct dj_internal_desc_reader* _r,
    const struct dj_desc_elem*      _e,
    const struct dj_desc_piece*     _p,
    struct dj_internal_desc_state*  _s
)
{
    const struct dj_desc_language*   language = _r->session->language;

    // an agreement: its form
    if (_e->type == D_DESC_ELEM_AGREE)
    {
        _s->pos = (uint16_t)(_p->at + 1u);
        d_internal_desc_agreement(language,
                                  _s,
                                  _e,
                                  _p->said,
                                  d_internal_desc_said_number(language,
                                                              _p->said),
                                  NULL,
                                  0u);

        return;
    }

    // a word, a mark or the article: one token
    if (_e->type != D_DESC_ELEM_LEMMA)
    {
        _s->pos = (uint16_t)(_p->at + 1u);

        return;
    }

    _s->pos    = (uint16_t)(_p->at + _p->words);
    _s->lemmas = d_desc_features_merge(language,
                                       _s->lemmas,
                                       _p->have);

    // an agreeing lemma: its agreement
    if (_e->agree != 0u)
    {
        d_internal_desc_agreement(language,
                                  _s,
                                  _e,
                                  d_internal_desc_plural_of(language,
                                                            _p->have),
                                  _p->have,
                                  _p->entry,
                                  _p->form);
    }

    return;
}

/**
 * @brief Fills a slot or a list in a way of reading, in place, from its
 *        piece, as d_internal_desc_fill_slot fills it.
 *
 * @note A category's reading of no words (an empty piece) is read here,
 *       where it is.
 *
 * @param[in,out] _r  the reading.
 * @param[in]     _e  the slot or the list.
 * @param[in]     _p  its piece.
 * @param[in,out] _s  the way.
 * @return 0, or -1 when the slot refuses what was read or it reads nothing.
 */
static int
d_internal_desc_replay_slot(
    struct dj_internal_desc_reader* _r,
    const struct dj_desc_elem*      _e,
    const struct dj_desc_piece*     _p,
    struct dj_internal_desc_state*  _s
)
{
    const struct dj_desc_result* read =
        (_p->kind == D_DESC_PIECE_EMPTY)
            ? d_desc_internal_read_empty(_r->session,
                                         _r->chart,
                                         _p,
                                         _s->pos)
            : _p->result;

    // nothing read, or a result the slot does not take
    if ( (read == NULL) ||
         (!d_internal_desc_takes(_r,
                                 _e,
                                 read)) )
    {
        return -1;
    }

    d_internal_desc_fill_in(_r,
                            _s,
                            _e,
                            read);

    return 0;
}

/**
 * @brief Fills a run's slot in a way of reading, in place, from its piece:
 *        its items, and the way on past them; a run of none where it read
 *        none.
 *
 * @param[in,out] _r  the reading.
 * @param[in]     _e  the run.
 * @param[in]     _p  its piece.
 * @param[in,out] _s  the way.
 */
static void
d_internal_desc_replay_run(
    struct dj_internal_desc_reader* _r,
    const struct dj_desc_elem*      _e,
    const struct dj_desc_piece*     _p,
    struct dj_internal_desc_state*  _s
)
{
    // a run of none
    if (_p->result == NULL)
    {
        d_internal_desc_run_none(_r,
                                 _e,
                                 _s);

        return;
    }

    _s->slot[_e->slot]  = _p->result->term;
    _s->trace[_e->slot] = _p->result->trace;
    _s->pos             = _p->result->end;
    d_internal_desc_merge(_s,
                          _p->result,
                          0);

    return;
}

/**
 * @brief Makes a way of reading elements _lo to _hi, in place, from the
 *        pieces step 5's parser read for them, one a piece, as
 *        d_internal_desc_step makes it from what it finds.
 *
 * @note A word, an agreement's form and a lemma's word move on past their
 *       tokens, where the parser read them (a filler it left out may come
 *       before), and the last two record what they agree in; a slot or a
 *       list is filled as d_internal_desc_fill_slot fills it; a run fills its
 *       slot with its items; an optional said, and a choice, read their own
 *       pieces in turn, and record the option taken.
 *
 * @param[in,out] _r      the reading.
 * @param[in]     _lo     the first element.
 * @param[in]     _hi     the element past the last.
 * @param[in]     _kids   the pieces.
 * @param[in]     _count  how many.
 * @param[in,out] _s      the way.
 * @return 0, or -1 when the reader would not read it so.
 */
static int
d_internal_desc_replay(
    struct dj_internal_desc_reader*    _r,
    size_t                             _lo,
    size_t                             _hi,
    const struct dj_desc_piece* const* _kids,
    size_t                             _count,
    struct dj_internal_desc_state*     _s
)
{
    const struct dj_desc_grammar*   g = &_r->session->grammar;
    size_t                          lo = 0u;
    size_t                          hi = 0u;
    size_t                          k = 0;

    // each element, its piece
    for (size_t i = _lo;
         i < _hi;
         i = d_desc_internal_piece_end(g,
                                       i), ++k)
    {
        const struct dj_desc_elem* e = &g->elems[i];
        const struct dj_desc_piece* p = (k < _count) ? _kids[k] : NULL;

        if (p == NULL)
        {
            return -1;
        }

        // a word, a slot, a run, a [ ], or a choice
        switch (e->type)
        {
            case D_DESC_ELEM_LIT:
            case D_DESC_ELEM_ART:
            case D_DESC_ELEM_AGREE:
            case D_DESC_ELEM_LEMMA:
                d_internal_desc_replay_word(_r,
                                            e,
                                            p,
                                            _s);
                break;

            case D_DESC_ELEM_SLOT:
            case D_DESC_ELEM_LIST:
                // a slot that does not take what was read
                if (d_internal_desc_replay_slot(_r,
                                                e,
                                                p,
                                                _s) != 0)
                {
                    return -1;
                }

                break;

            case D_DESC_ELEM_MANY:
                d_internal_desc_replay_run(_r,
                                           e,
                                           p,
                                           _s);
                break;

            // an optional left out reads none of its pieces
            case D_DESC_ELEM_OPT:
                _s->choices |= (uint32_t)( (p->said != 0u) ? 1u : 0u )
                               << e->bit;

                if ( (p->said != 0u) &&
                     (d_internal_desc_replay(_r,
                                             e->lo,
                                             e->hi,
                                             p->kids,
                                             p->kid_count,
                                             _s) != 0) )
                {
                    return -1;
                }

                break;

            case D_DESC_ELEM_ALT:
                _s->choices |= (uint32_t)p->said << e->bit;
                d_internal_desc_alternative(g,
                                            e,
                                            p->said,
                                            &lo,
                                            &hi);

                // a choice: its alternative's pieces
                if (d_internal_desc_replay(_r,
                                           lo,
                                           hi,
                                           p->kids,
                                           p->kid_count,
                                           _s) != 0)
                {
                    return -1;
                }

                break;

            default:
                return -1;
        }
    }

    return ( (k == _count) &&
             (!_r->chart->spent) ) ? 0 : -1;
}

/*
d_desc_internal_read_construction
  A way of reading made from the pieces (d_internal_desc_replay), completed
(d_internal_desc_complete), and its result made with a penalty of 0
(d_internal_desc_made).
*/
struct dj_desc_result*
d_desc_internal_read_construction(
    struct dj_desc*                    _session,
    struct dj_desc_chart*              _chart,
    const struct dj_desc_construction* _x,
    size_t                             _at,
    const struct dj_desc_piece* const* _kids,
    size_t                             _count,
    unsigned*                          _cost
)
{
    struct dj_internal_desc_reader   r = { 0 };
    struct dj_internal_desc_state    s = { 0 };
    const struct dj_desc_term*       term = NULL;
    dj_desc_features                 features = 0u;
    unsigned                         plural = 0u;

    r.session = _session;
    r.chart   = _chart;
    *_cost    = 0;
    memset(&s,
           0,
           sizeof(s));
    s.pos = (uint16_t)_at;
    d_internal_desc_tally_open(&s.values);
    d_internal_desc_tally_open(&s.counts);

    // a derivation the reader would not read so
    if ( (d_internal_desc_replay(&r,
                                 _x->lo,
                                 _x->hi,
                                 _kids,
                                 _count,
                                 &s) != 0) ||
         (d_internal_desc_complete(&r,
                                   _x,
                                   &s,
                                   _at,
                                   &term,
                                   &features,
                                   &plural,
                                   _cost) != 0) )
    {
        return NULL;
    }

    return d_internal_desc_made(&r,
                                _x,
                                &s,
                                _at,
                                term,
                                features,
                                plural,
                                0u);
}

/**
 * @brief Goes one level down a path back through the parse's stacks: into the
 *        optional there, said, or the choice's alternative, as the replay
 *        reads one whole.
 *
 * @param[in]     _g     the grammar.
 * @param[in]     _e     the element: an optional or a choice.
 * @param[in]     _into  the level gone into: the alternative said.
 * @param[in,out] _s     the way of reading: the option taken.
 * @param[out]    _lo    the level's first element.
 * @param[out]    _hi    the element past its last.
 * @return 0, or -1 for another element.
 */
static int
d_internal_desc_go_into(
    const struct dj_desc_grammar*  _g,
    const struct dj_desc_elem*     _e,
    const struct dj_desc_into*     _into,
    struct dj_internal_desc_state* _s,
    size_t*                        _lo,
    size_t*                        _hi
)
{
    // an optional: said
    if (_e->type == D_DESC_ELEM_OPT)
    {
        _s->choices |= (uint32_t)1u << _e->bit;
        *_lo         = _e->lo;
        *_hi         = _e->hi;

        return 0;
    }

    // nor a choice: no level to go into
    if (_e->type != D_DESC_ELEM_ALT)
    {
        return -1;
    }

    _s->choices |= (uint32_t)_into->said << _e->bit;
    d_internal_desc_alternative(_g,
                                _e,
                                _into->said,
                                _lo,
                                _hi);

    return 0;
}

/*
d_desc_internal_read_expect_after
  At each level the pieces read are replayed quietly, so they expect nothing of
their own, and the element after them is the next level's optional or choice,
gone into as the replay reads one whole (d_internal_desc_go_into). At the last,
an element not a word that agrees is what d_desc_internal_read_expect says it; a
word that agrees is the form what was read asks for
(d_internal_desc_expect_lemma).
*/
int
d_desc_internal_read_expect_after(
    struct dj_desc*                    _session,
    struct dj_desc_chart*              _chart,
    const struct dj_desc_construction* _x,
    size_t                             _start,
    const struct dj_desc_piece* const* _kids,
    size_t                             _count,
    const struct dj_desc_into*         _into,
    size_t                             _depth,
    size_t                             _at
)
{
    const struct dj_desc_grammar*        g = &_session->grammar;
    struct dj_internal_desc_reader       r = { 0 };
    struct dj_internal_desc_state        s = { 0 };
    const struct dj_desc_elem*           e = NULL;
    const struct dj_desc_piece* const*   kids  = _kids;
    size_t                               count = _count;
    size_t                               lo    = _x->lo;
    size_t                               hi    = _x->hi;
    size_t                               i = 0u;
    size_t                               k = 0u;
    int                                  quiet = _chart->quiet;
    int                                  replayed = 0;

    r.session = _session;
    r.chart   = _chart;
    memset(&s,
           0,
           sizeof(s));
    s.pos = (uint16_t)_start;
    d_internal_desc_tally_open(&s.values);
    d_internal_desc_tally_open(&s.counts);

    // each level the walk went into
    for (size_t level = 0; ; ++level)
    {
        // the element after the pieces read, which they read up to
        for (i = lo, k = 0;
             ( (k < count) &&
               (i < hi) );
             ++k)
        {
            i = d_desc_internal_piece_end(g,
                                          i);
        }

        // more pieces than the level holds, or none after them
        if ( (k < count) ||
             (i >= hi) )
        {
            return -1;
        }

        // what the pieces read is no expectation of its own
        _chart->quiet = 1;
        replayed      = d_internal_desc_replay(&r,
                                               lo,
                                               i,
                                               kids,
                                               count,
                                               &s);
        _chart->quiet = quiet;
        e             = &g->elems[i];

        // the level the walk ended at
        if ( (replayed != 0) ||
             (level == _depth) )
        {
            break;
        }

        // else into the [ ] or choice there
        if (d_internal_desc_go_into(g,
                                    e,
                                    &_into[level],
                                    &s,
                                    &lo,
                                    &hi) != 0)
        {
            return -1;
        }

        kids  = _into[level].kids;
        count = _into[level].count;
    }

    // pieces that would not replay
    if (replayed != 0)
    {
        return -1;
    }

    // the form what was read asks for, as the chart reader names it
    if (e->type == D_DESC_ELEM_LEMMA)
    {
        d_internal_desc_expect_lemma(&r,
                                     &s,
                                     e,
                                     _at);
    }
    else
    {
        d_desc_internal_read_expect(_session,
                                    _chart,
                                    e,
                                    _at);
    }

    return 0;
}

/*
d_desc_internal_read_empty
  d_desc_internal_read_construction of the piece's construction, at _at; the
cost it gives is the parser's already.
*/
struct dj_desc_result*
d_desc_internal_read_empty(
    struct dj_desc*             _session,
    struct dj_desc_chart*       _chart,
    const struct dj_desc_piece* _piece,
    size_t                      _at
)
{
    unsigned cost = 0u;

    // no piece, not an empty one, or no such construction
    if ( (_piece == NULL)                      ||
         (_piece->kind != D_DESC_PIECE_EMPTY)  ||
         (_piece->handle >= _session->grammar.count) )
    {
        return NULL;
    }

    return d_desc_internal_read_construction(
               _session,
               _chart,
               &_session->grammar.constructions[_piece->handle],
               _at,
               _piece->kids,
               _piece->kid_count,
               &cost);
}

/*
d_desc_internal_read_list
  The first item a list of it (d_internal_desc_list_first); a list of one only
where the list may be one. Then each of the tail's steps adds one item
(d_internal_desc_list_more), a separator's tail going on to its own.
*/
struct dj_desc_result*
d_desc_internal_read_list(
    struct dj_desc*              _session,
    struct dj_desc_chart*        _chart,
    const struct dj_desc_elem*   _e,
    size_t                       _at,
    const struct dj_desc_result* _first,
    const struct dj_desc_piece*  _tail,
    unsigned*                    _cost
)
{
    struct dj_internal_desc_reader   r = { 0 };
    unsigned                         extra = 0u;

    r.session = _session;
    r.chart   = _chart;
    *_cost    = 0;
    struct dj_desc_result* f = d_internal_desc_list_first(&r,
                                                          _at,
                                                          _first);

    // list1: one item, as it stands
    if ( (_tail == NULL)  &&
         (f != NULL)      &&
         (!(_e->mode & D_DESC_MODE_ONE)) )
    {
        return NULL;
    }

    // each step of the tail, its item added
    for (const struct dj_desc_piece* t = _tail;
         ( (t != NULL) &&
           (f != NULL) );
         t = (t->said == 2u) ? t->kids[0] : NULL)
    {
        // not a tail, no item, or a step with no rest
        if ( (t->kind != D_DESC_PIECE_TAIL)  ||
             (t->result == NULL)             ||
             ( (t->said == 2u) &&
               (t->kid_count == 0u) ) )
        {
            return NULL;
        }

        f       = d_internal_desc_list_more(&r,
                                            _at,
                                            f,
                                            t->result,
                                            t->said,
                                            &extra);
        *_cost += extra;
    }

    return f;
}

/*
d_desc_internal_read_join
  Its first item a list when there is none so far, then one item more by a
separator (d_internal_desc_list_more).
*/
struct dj_desc_result*
d_desc_internal_read_join(
    struct dj_desc*              _session,
    struct dj_desc_chart*        _chart,
    size_t                       _at,
    const struct dj_desc_result* _so_far,
    const struct dj_desc_result* _first,
    const struct dj_desc_result* _more
)
{
    struct dj_internal_desc_reader   r = { 0 };
    const struct dj_desc_result*     f = _so_far;
    unsigned                         extra = 0u;

    r.session = _session;
    r.chart   = _chart;

    // no list so far: its first item
    if (f == NULL)
    {
        f = d_internal_desc_list_first(&r,
                                       _at,
                                       _first);
    }

    return (f != NULL)
               ? d_internal_desc_list_more(&r,
                                           _at,
                                           f,
                                           _more,
                                           2u,
                                           &extra)
               : NULL;
}

/*
d_desc_internal_read_run
  Its items so far and one more, what they saw added as d_internal_desc_merge
adds each one's, and its trace from where the run begins.
*/
struct dj_desc_result*
d_desc_internal_read_run(
    struct dj_desc*              _session,
    struct dj_desc_chart*        _chart,
    size_t                       _at,
    const struct dj_desc_result* _so_far,
    const struct dj_desc_result* _more
)
{
    struct dj_internal_desc_reader   r = { 0 };
    const struct dj_desc_trace*      kids[2] = { 0 };

    r.session = _session;
    r.chart   = _chart;
    kids[0]   = (_so_far != NULL)
                    ? _so_far->trace
                    : d_internal_desc_trace(&r,
                                            D_DESC_TRACE_RUN,
                                            0,
                                            0,
                                            NULL,
                                            0,
                                            _at,
                                            _at);
    kids[1]   = _more->trace;
    struct dj_desc_result* run = d_internal_desc_result(
        &r,
        _more->end,
        d_internal_desc_list_term(
            &r,
            (_so_far != NULL) ? _so_far->term->items : NULL,
            (_so_far != NULL) ? _so_far->term->count : 0u,
            _more->term),
        0u,
        0u);

    // no run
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

    d_internal_desc_tally_add(&run->values,
                              &_more->values);
    d_internal_desc_tally_add(&run->counts,
                              &_more->counts);
    run->serial   = (_more->serial > run->serial) ? _more->serial
                                                  : run->serial;
    run->grouping = (_more->grouping > run->grouping) ? _more->grouping
                                                      : run->grouping;
    run->trace    = d_internal_desc_trace(&r,
                                          D_DESC_TRACE_RUN,
                                          0,
                                          0,
                                          kids,
                                          2,
                                          (kids[0] != NULL) ? kids[0]->start
                                                            : _at,
                                          _more->end);

    return run;
}
