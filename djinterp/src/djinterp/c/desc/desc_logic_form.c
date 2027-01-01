/*******************************************************************************
* djinterp [desc]                                              desc_logic_form.c
*
*   A meaning into its logic form (desc_logic.h; DS99 A, DS101 A). The meaning
* is made plain first, what is the same to every domain one way; then each
* clause is held to the domain's sayings, the first whose pattern it fits
* giving its form, each slot what stands there, as its kind takes it. What the
* pattern does not have is an operator round the fact - not, a time, a modal,
* how often - or how many times an action is done; anything else refuses it, as
* the domain's refuse lines say. Nothing is ignored.
*
*   A sentence is tried as it is said, then as what is the same to say: a
* command without "to me", "tell me X" as what X is, "what size is X?" as what
* the size of X is, "the top number" as the top.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_logic_form.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_logic.h"  // the API
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <string.h>  // memcpy, memset, strcmp, strlen, strstr
// djinterp
#include "./desc_internal.h"  // the session, terms, section 8
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


//==============================================================================
// 1.  TERMS
//==============================================================================

/**
 * @brief A symbol's name, or "" for a term that is not one.
 *
 * @param[in] _session  the session.
 * @param[in] _term     the term, or NULL.
 * @return the name.
 */
static const char*
d_internal_desc_form_name(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term
)
{
    return ( (_term != NULL) &&
             (_term->kind == D_DESC_TERM_SYMBOL) )
               ? d_desc_symbol_text(_session,
                                    _term->symbol)
               : "";
}

/**
 * @brief Whether a name is one of several.
 *
 * @param[in] _name   the name.
 * @param[in] _names  the names, NULL after the last.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_form_among(
    const char*        _name,
    const char* const* _names
)
{
    // the names, for the one asked
    for (size_t i = 0; _names[i] != NULL; ++i)
    {
        if (strcmp(_name,
                   _names[i]) == 0)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief (HEAD A), (HEAD A B): a list headed by a word.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _head     the head's name.
 * @param[in]     _a        the first item after it, or NULL for none.
 * @param[in]     _b        the second, or NULL for none.
 * @return the list, or NULL when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_form_list(
    struct dj_desc*            _session,
    const char*                _head,
    const struct dj_desc_term* _a,
    const struct dj_desc_term* _b
)
{
    const struct dj_desc_term* items[3] = { NULL, NULL, NULL };
    size_t                     n        = 1u;

    items[0] = d_desc_term_symbol(_session,
                                  _head);

    // the items given
    if (_a != NULL)
    {
        items[n++] = _a;
    }

    // the second
    if (_b != NULL)
    {
        items[n++] = _b;
    }

    return d_desc_term_list(_session,
                            items,
                            n);
}

/**
 * @brief (HEAD WORD): (det the), (tense past).
 *
 * @param[in,out] _session  the session.
 * @param[in]     _head     the head's name.
 * @param[in]     _word     the word's.
 * @return the list, or NULL when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_form_word(
    struct dj_desc* _session,
    const char*     _head,
    const char*     _word
)
{
    return d_internal_desc_form_list(_session,
                                     _head,
                                     d_desc_term_symbol(_session,
                                                        _word),
                                     NULL);
}

/**
 * @brief Whether a term is a field, a list whose head is a word: (subj X),
 *        (not).
 *
 * @param[in] _term  the term, or NULL.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_form_field(
    const struct dj_desc_term* _term
)
{
    return ( (_term != NULL)                    &&
             (_term->kind == D_DESC_TERM_LIST)  &&
             (_term->count >= 1u)               &&
             (_term->items[0]->kind == D_DESC_TERM_SYMBOL) ) ? 1 : 0;
}

/**
 * @brief A field's tag, the name of its head; "" for no field.
 *
 * @param[in] _session  the session.
 * @param[in] _term     the term, or NULL.
 * @return the tag.
 */
static const char*
d_internal_desc_form_tag(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term
)
{
    return d_internal_desc_form_field(_term)
               ? d_internal_desc_form_name(_session,
                                           _term->items[0])
               : "";
}

/*
d_desc_internal_logic_unknown
  A word flagged so, or each item's.
*/
size_t
d_desc_internal_logic_unknown(
    const struct dj_desc_term*  _term,
    const struct dj_desc_term** _first
)
{
    size_t found = 0u;

    // none
    if (_term == NULL)
    {
        return 0u;
    }

    // a word: one no lexicon had
    if (_term->kind == D_DESC_TERM_SYMBOL)
    {
        found  = ((_term->flags & D_DESC_TERM_FLAG_NEW) != 0u) ? 1u : 0u;
        *_first = ( (found != 0u) &&
                    (*_first == NULL) ) ? _term : *_first;

        return found;
    }

    // each item's
    for (size_t i = 0;
         ( (_term->kind == D_DESC_TERM_LIST) &&
           (i < _term->count) );
         ++i)
    {
        found += d_desc_internal_logic_unknown(_term->items[i],
                                               _first);
    }

    return found;
}

/*
d_desc_internal_logic_fill
  A slot, what it bound; a list, each item filled, but one that is the slot left
out; anything else, itself.
*/
const struct dj_desc_term*
d_desc_internal_logic_fill(
    struct dj_desc*                   _session,
    const struct dj_desc_term*        _form,
    const struct dj_desc_term* const* _bound,
    unsigned                          _skip
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    size_t                     n = 0u;

    // a slot
    if (_form->kind == D_DESC_TERM_SLOT)
    {
        return _bound[_form->symbol];
    }

    // a word, a number or a text, or a list too long
    if ( (_form->kind != D_DESC_TERM_LIST) ||
         (_form->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return _form;
    }

    // each item but the slot left out
    for (size_t i = 0; i < _form->count; ++i)
    {
        const struct dj_desc_term* item = _form->items[i];

        // the one left out
        if ( (_skip != 0u)                     &&
             (item->kind == D_DESC_TERM_SLOT)  &&
             (item->symbol + 1u == _skip) )
        {
            continue;
        }

        items[n] = d_desc_internal_logic_fill(_session,
                                              item,
                                              _bound,
                                              _skip);

        // a slot nothing bound, or no memory
        if (items[n++] == NULL)
        {
            return NULL;
        }
    }

    return d_desc_term_list(_session,
                            items,
                            n);
}


//==============================================================================
// 2.  A MEANING MADE PLAIN
//==============================================================================

/**
 * @brief An item of a list taken out.
 *
 * @param[in,out] _items  the items.
 * @param[in,out] _n      how many.
 * @param[in]     _at     the one taken out.
 */
static void
d_internal_desc_plain_out(
    const struct dj_desc_term** _items,
    size_t*                     _n,
    size_t                      _at
)
{
    // those after it move down
    for (size_t i = _at; i + 1u < *_n; ++i)
    {
        _items[i] = _items[i + 1u];
    }

    --*_n;

    return;
}

/**
 * @brief A field of a list by its tag.
 *
 * @param[in] _session  the session.
 * @param[in] _items    the items.
 * @param[in] _n        how many.
 * @param[in] _tag      the tag.
 * @return its place, or _n for none.
 */
static size_t
d_internal_desc_plain_find(
    const struct dj_desc*             _session,
    const struct dj_desc_term* const* _items,
    size_t                            _n,
    const char*                       _tag
)
{
    size_t i = 0u;

    // each item, for a field of the tag
    for (i = 0;
         ( (i < _n) &&
           (strcmp(d_internal_desc_form_tag(_session,
                                            _items[i]),
                   _tag) != 0) );
         ++i)
    {
    }

    return i;
}

/**
 * @brief A thing's items made plain: "the stack's size" and "its size" the size
 *        of the stack, of it; "how many numbers" the numbers whose count is
 *        asked, (num (wh how-many)); and no (plural) beside a count.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _items    the items, room for one more after them.
 * @param[in,out] _n        how many.
 */
static void
d_internal_desc_plain_thing(
    struct dj_desc*             _session,
    const struct dj_desc_term** _items,
    size_t*                     _n
)
{
    const size_t               det = d_internal_desc_plain_find(_session,
                                                                _items,
                                                                *_n,
                                                                "det");
    const size_t               of  = d_internal_desc_plain_find(_session,
                                                                _items,
                                                                *_n,
                                                                "of");
    const struct dj_desc_term* what = (det < *_n)
                                          ? d_desc_term_item(_items[det],
                                                             1)
                                          : NULL;
    size_t                     plural = 0u;

    // (det (poss X)), and no "of": (det the) (of X)
    if ( (d_desc_term_is(_session,
                         what,
                         "poss")) &&
         (of == *_n) )
    {
        const struct dj_desc_term* owner = d_desc_term_item(what,
                                                            1);

        // "its": a pronoun's word alone
        if ( (owner != NULL) &&
             (owner->kind == D_DESC_TERM_SYMBOL) )
        {
            owner = d_internal_desc_form_list(_session,
                                              "pronoun",
                                              owner,
                                              NULL);
        }

        // those after it move up
        for (size_t i = *_n; i > det + 1u; --i)
        {
            _items[i] = _items[i - 1u];
        }

        _items[det]      = d_internal_desc_form_word(_session,
                                                     "det",
                                                     "the");
        _items[det + 1u] = d_internal_desc_form_list(_session,
                                                     "of",
                                                     owner,
                                                     NULL);
        ++*_n;
    }

    // how many: the count asked
    if (strcmp(d_internal_desc_form_name(_session,
                                         what),
               "how-many") == 0)
    {
        _items[det] = d_internal_desc_form_list(
            _session,
            "num",
            d_internal_desc_form_word(_session,
                                      "wh",
                                      "how-many"),
            NULL);
    }

    plural = d_internal_desc_plain_find(_session,
                                        _items,
                                        *_n,
                                        "plural");

    // more than one, which a count says
    if ( (plural < *_n) &&
         (d_internal_desc_plain_find(_session,
                                     _items,
                                     *_n,
                                     "num") < *_n) )
    {
        d_internal_desc_plain_out(_items,
                                  _n,
                                  plural);
    }

    return;
}

/**
 * @brief A clause's items made plain: "is non-empty" as is not empty, and "is
 *        not non-empty" as is; and a passive that says by whom as what they do.
 *
 * @param[in,out] _session  the session.
 * @param[in,out] _items    the items, room for one more after them.
 * @param[in,out] _n        how many.
 */
static void
d_internal_desc_plain_clause(
    struct dj_desc*             _session,
    const struct dj_desc_term** _items,
    size_t*                     _n
)
{
    const size_t               comp = d_internal_desc_plain_find(_session,
                                                                 _items,
                                                                 *_n,
                                                                 "comp");
    const size_t               voice = d_internal_desc_plain_find(_session,
                                                                  _items,
                                                                  *_n,
                                                                  "voice");
    const size_t               by = d_internal_desc_plain_find(_session,
                                                               _items,
                                                               *_n,
                                                               "by");
    const struct dj_desc_term* what = (comp < *_n)
                                          ? d_desc_term_item(_items[comp],
                                                             1)
                                          : NULL;

    // (adj A non): (adj A), and "not", or no "not" where there was one
    if ( (d_desc_term_is(_session,
                         what,
                         "adj"))  &&
         (what->count == 3u)      &&
         (strcmp(d_internal_desc_form_name(_session,
                                           what->items[2]),
                 "non") == 0) )
    {
        const size_t no = d_internal_desc_plain_find(_session,
                                                     _items,
                                                     *_n,
                                                     "not");

        _items[comp] = d_internal_desc_form_list(
            _session,
            "comp",
            d_internal_desc_form_list(_session,
                                      "adj",
                                      what->items[1],
                                      NULL),
            NULL);

        // "not" twice is none
        if (no < *_n)
        {
            d_internal_desc_plain_out(_items,
                                      _n,
                                      no);
        }
        else
        {
            _items[(*_n)++] = d_internal_desc_form_list(_session,
                                                        "not",
                                                        NULL,
                                                        NULL);
        }
    }

    // done to it by someone: someone does it
    if ( (voice < *_n)  &&
         (by < *_n)     &&
         (d_internal_desc_plain_find(_session,
                                     _items,
                                     *_n,
                                     "subj") == *_n) )
    {
        _items[by] = d_internal_desc_form_list(_session,
                                               "subj",
                                               d_desc_term_item(_items[by],
                                                                1),
                                               NULL);
        d_internal_desc_plain_out(_items,
                                  _n,
                                  voice);
    }

    return;
}

/**
 * @brief "A cart has to be open", "needs to be", as "must be": the clause it
 *        has to, of what has to, (modal must).
 *
 * @note What I, you or we have to do is no rule of a domain's things, and what
 *       does not have to be may or may not: each as it is.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _term     a term.
 * @return the clause; NULL for another term, or no memory.
 */
static const struct dj_desc_term*
d_internal_desc_plain_must(
    struct dj_desc*            _session,
    const struct dj_desc_term* _term
)
{
    static const char* const   has[]   = { "have", "need", NULL };
    static const char* const   ours[]  = { "I", "you", "we", NULL };
    const int                  clause  = d_desc_term_is(_session,
                                                        _term,
                                                        "clause");
    const struct dj_desc_term* what    = clause ? d_desc_term_item(
        d_desc_term_part(_session,
                         _term,
                         "to"),
        1) : NULL;
    const struct dj_desc_term* who     = clause ? d_desc_term_item(
        d_desc_term_part(_session,
                         _term,
                         "subj"),
        1) : NULL;
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    size_t                     n       = 0u;

    // not what a thing has to do, or no more than that, or too long
    if ( (!clause)                                         ||
         (!d_internal_desc_form_among(
             d_internal_desc_form_name(_session,
                                       d_desc_term_item(_term,
                                                        1)),
             has))                                         ||
         (!d_desc_term_is(_session,
                          what,
                          "clause"))                       ||
         (who == NULL)                                     ||
         (_term->count != 4u)                              ||
         (what->count + 2u > D_INTERNAL_DESC_LOGIC_ITEMS)  ||
         ( (d_desc_term_is(_session,
                           who,
                           "pronoun")) &&
           (d_internal_desc_form_among(
               d_internal_desc_form_name(_session,
                                         d_desc_term_item(who,
                                                          1)),
               ours)) ) )
    {
        return NULL;
    }

    items[n++] = what->items[0];
    items[n++] = d_desc_term_item(what,
                                  1);
    items[n++] = d_internal_desc_form_list(
        _session,
        (strcmp(d_internal_desc_form_name(_session,
                                          d_desc_term_item(
                                              d_desc_term_part(_session,
                                                               what,
                                                               "voice"),
                                              1)),
                "passive") == 0) ? "obj" : "subj",
        who,
        NULL);

    // the rest of what it has to
    for (size_t i = 2; i < what->count; ++i)
    {
        items[n++] = what->items[i];
    }

    items[n++] = d_internal_desc_form_word(_session,
                                           "modal",
                                           "must");

    return d_desc_term_list(_session,
                            items,
                            n);
}

/*
d_desc_internal_logic_plain
  What has to be as what must (d_internal_desc_plain_must); then each item plain
first, then the list: a thing's (d_internal_desc_plain_thing), a clause's
(d_internal_desc_plain_clause), and (rel = X) as X.
*/
const struct dj_desc_term*
d_desc_internal_logic_plain(
    struct dj_desc*            _session,
    const struct dj_desc_term* _term
)
{
    const struct dj_desc_term* const must = d_internal_desc_plain_must(
        _session,
        _term);
    const struct dj_desc_term*       items[D_INTERNAL_DESC_LOGIC_ITEMS + 2u] =
        { NULL };
    size_t                           n    = 0u;

    // what has to be, as what must
    if (must != NULL)
    {
        return d_desc_internal_logic_plain(_session,
                                           must);
    }

    // a word, a number or a text, or a list too long
    if ( (_term->kind != D_DESC_TERM_LIST) ||
         (_term->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return _term;
    }

    // each item
    for (n = 0; n < _term->count; ++n)
    {
        items[n] = d_desc_internal_logic_plain(_session,
                                               _term->items[n]);

        // no memory
        if (items[n] == NULL)
        {
            return NULL;
        }
    }

    // equal to X: X
    if ( (d_desc_term_is(_session,
                         _term,
                         "rel"))  &&
         (n == 3u)                &&
         (strcmp(d_internal_desc_form_name(_session,
                                           items[1]),
                 "=") == 0) )
    {
        return items[2];
    }

    // a thing or a clause, each made plain
    if (d_desc_term_is(_session,
                       _term,
                       "np"))
    {
        d_internal_desc_plain_thing(_session,
                                    items,
                                    &n);
    }
    else if (d_desc_term_is(_session,
                            _term,
                            "clause"))
    {
        d_internal_desc_plain_clause(_session,
                                     items,
                                     &n);
    }

    return d_desc_term_list(_session,
                            items,
                            n);
}


//==============================================================================
// 3.  WHAT STANDS IN A SLOT
//==============================================================================

// dj_internal_desc_forming
//   struct: a meaning being formed: the session and the domain; the nearest
// template a clause fitted but for something more it says, and that; whether a
// rule is being formed, whose subject is taken apart, and that subject.
struct dj_internal_desc_forming
{
    struct dj_desc*             session;   // the session
    struct dj_desc_logic*       logic;     // the declarations
    const struct dj_desc_term*  more;      // the first part the nearest
                                           // template does not have, or NULL
    size_t                      extra;     // how many parts it does not
    int                         ruling;    // 1 while a rule's clause is formed
    int                         asking;    // 1 while a question's is, whose
                                           // "not" is said of all of it
    int                         negated;   // 1 where the clause formed says
                                           // "not", after its subject
    int                         must;      // 1 where it says what must be
    int                         none;      // whether a "no" of the clause makes
                                           // its fact not so: 1, or 2 for "not
                                           // every"; 3 where two make it so
    int                         given;     // 1 for a condition said alone, as
                                           // which nothing is a rule
    const struct dj_desc_term*  subject;   // its subject, as said
    size_t                      it;        // the kind "it" is, its place and
                                           // one, in a that-clause or a rule's
                                           // condition; else 0
    const char*                 key;       // the message a refuse line's
                                           // template refuses with, or NULL
};

// dj_internal_desc_fit
//   struct: a clause held to a saying's pattern: the slots' kinds, and what
// each has bound.
struct dj_internal_desc_fit
{
    struct dj_internal_desc_forming* f;         // the forming
    const uint8_t*                   kinds;     // each slot's kind
    int                              act;       // 1 for an action's saying
    const struct dj_desc_term*       bound[D_CFG_DESC_SLOTS];
                                                // each slot's term, or NULL
};

/**
 * @brief Whether a part of a meaning fits a part of a pattern.
 *
 * @param[in,out] _m        the fit: its slots.
 * @param[in]     _pattern  the pattern's part.
 * @param[in]     _term     the meaning's.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_fit_term(
    struct dj_internal_desc_fit* _m,
    const struct dj_desc_term*   _pattern,
    const struct dj_desc_term*   _term
);

/**
 * @brief A clause as a fact, as a that-clause or a question says it (section
 *        4).
 *
 * @param[in,out] _f       the forming.
 * @param[in]     _clause  the clause.
 * @return the fact, or NULL for none declared.
 */
static const struct dj_desc_term*
d_internal_desc_form_fact(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause
);

/**
 * @brief Whether a word is one of a kind's nouns.
 *
 * @param[in] _kind  the kind.
 * @param[in] _word  the word, or NULL.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_kind_noun(
    const struct dj_internal_desc_type* _kind,
    const struct dj_desc_term*          _word
)
{
    // each noun, for a word a lexicon had
    for (size_t i = 0;
         ( (_word != NULL)                                &&
           (_word->kind == D_DESC_TERM_SYMBOL)            &&
           ((_word->flags & D_DESC_TERM_FLAG_NEW) == 0u)  &&
           (i < _kind->noun_count) );
         ++i)
    {
        if (_kind->nouns[i] == _word->symbol)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief What a determiner says of a kind's things: the, a, some, every, no or
 *        what.
 *
 * @param[in] _word    the determiner's word, "" for none.
 * @param[in] _plural  1 for more than one.
 * @return the word a form says it with, or NULL for one no form does.
 */
static const char*
d_internal_desc_kind_said(
    const char* _word,
    int         _plural
)
{
    static const char* const the[]   = { "the", "this", "that", "these",
                                         "those", NULL };
    static const char* const some[]  = { "some", "any", NULL };
    static const char* const every[] = { "every", "each", "all", NULL };
    static const char* const no[]    = { "no", "neither", NULL };
    static const char* const what[]  = { "what", "which", NULL };

    // none: "numbers", some
    if (_word[0] == '\0')
    {
        return _plural ? "some" : NULL;
    }

    return d_internal_desc_form_among(_word,
                                      the)     ? "the"
           : ( (strcmp(_word,
                       "a") == 0) ||
               (strcmp(_word,
                       "an") == 0) )           ? "a"
           : d_internal_desc_form_among(_word,
                                        some)  ? "some"
           : d_internal_desc_form_among(_word,
                                        every) ? "every"
           : d_internal_desc_form_among(_word,
                                        no)    ? "no"
           : d_internal_desc_form_among(_word,
                                        what)  ? "what"
                                               : NULL;
}

/**
 * @brief The kind a slot's "it" is: the slot's own, or the kind of it that the
 *        that-clause's thing, or the rule's subject, is.
 *
 * @param[in] _f     the forming.
 * @param[in] _kind  the slot's kind.
 * @return the kind.
 */
static const struct dj_internal_desc_type*
d_internal_desc_kind_it(
    const struct dj_internal_desc_forming* _f,
    const struct dj_internal_desc_type*    _kind
)
{
    const size_t place = (size_t)(_kind - _f->logic->kinds);

    return ( (_f->it != 0u) &&
             (d_desc_internal_logic_is(_f->logic,
                                       _f->it - 1u,
                                       place)) )
               ? &_f->logic->kinds[_f->it - 1u]
               : _kind;
}

/**
 * @brief A that-clause's fact, what its noun is one of: "that holds 5", (that
 *        (holds (the stack) 5)).
 *
 * @param[in,out] _f     the forming.
 * @param[in]     _kind  the thing's kind, which "that" is.
 * @param[in]     _rel   the thing's (rel CLAUSE).
 * @return (that P), or NULL where the domain does not say it.
 */
static const struct dj_desc_term*
d_internal_desc_kind_that(
    struct dj_internal_desc_forming*    _f,
    const struct dj_internal_desc_type* _kind,
    const struct dj_desc_term*          _rel
)
{
    const struct dj_desc_term* clause = d_desc_term_item(_rel,
                                                         1);
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    const struct dj_desc_term* fact   = NULL;
    const int                  ruling = _f->ruling;
    const int                  asking = _f->asking;
    const int                  denied = _f->negated;
    const int                  must   = _f->must;
    const size_t               it     = _f->it;

    // a clause, no longer than one may be
    if ( (!d_desc_term_is(_f->session,
                          clause,
                          "clause")) ||
         (clause->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return NULL;
    }

    // the part that is the thing itself, (subj (gap)): it
    for (size_t i = 0; i < clause->count; ++i)
    {
        items[i] = d_desc_term_is(_f->session,
                                  d_desc_term_item(clause->items[i],
                                                   1),
                                  "gap")
            ? d_internal_desc_form_list(
                  _f->session,
                  d_internal_desc_form_tag(_f->session,
                                           clause->items[i]),
                  d_internal_desc_form_word(_f->session,
                                            "pronoun",
                                            "it"),
                  NULL)
            : clause->items[i];
    }

    // a fact of its own, of what "it" is in it: neither the rule's nor the
    // question's, nor under what the clause round it says is not so
    _f->ruling  = 0;
    _f->asking  = 0;
    _f->negated = 0;
    _f->must    = 0;
    _f->it      = (size_t)(_kind - _f->logic->kinds) + 1u;
    fact        = d_internal_desc_form_fact(_f,
                                            d_desc_term_list(_f->session,
                                                             items,
                                                             clause->count));
    _f->ruling  = ruling;
    _f->asking  = asking;
    _f->negated = denied;
    _f->must    = must;
    _f->it      = it;

    return (fact != NULL) ? d_internal_desc_form_list(_f->session,
                                                      "that",
                                                      fact,
                                                      NULL)
                          : NULL;
}

/**
 * @brief How many of a kind's things a phrase says, by its determiner: the, a,
 *        some, any, every, no, not-every or what. With none, "push 5 onto
 *        stack", "pop number", it is the one there is, or for a number one of
 *        them; "the carts" are every one; and "carts" and "any cart" any one.
 *
 * @param[in] _f       the forming.
 * @param[in] _kind    the kind.
 * @param[in] _det     the determiner's word, "" for none.
 * @param[in] _plural  1 for more than one.
 * @param[in] _no      1 for "not" before it: "not every cart".
 * @return the word a form says it with, or NULL for one no form does.
 */
static const char*
d_internal_desc_kind_many(
    const struct dj_internal_desc_forming* _f,
    const struct dj_internal_desc_type*    _kind,
    const char*                            _det,
    int                                    _plural,
    int                                    _no
)
{
    const int   bare = (_det[0] == '\0');
    const char* said = ( (bare) &&
                         (!_plural) )
        ? ( (_kind->klass == D_INTERNAL_DESC_KIND_NUMBER) ? "a" : "the" )
        : d_internal_desc_kind_said(_det,
                                    _plural);

    // none of them; and the domain's own thing is the one, as only a rule is of
    // each, some or none
    if ( (said == NULL) ||
         ( (_kind->klass == D_INTERNAL_DESC_KIND_OWN)  &&
           (!_f->ruling)                               &&
           (strcmp(said,
                   "the") != 0) ) )
    {
        return NULL;
    }

    // "the numbers", "the carts": every one there is
    if ( (_plural)             &&
         (strcmp(said,
                 "the") == 0)  &&
         ( (_kind->klass == D_INTERNAL_DESC_KIND_NUMBER) ||
           ( (_kind->klass == D_INTERNAL_DESC_KIND_THING) &&
             (strcmp(_det,
                     "the") == 0) ) ) )
    {
        said = "every";
    }

    // "carts", "any cart"
    if ( ( (bare) &&
           (_plural) ) ||
         (strcmp(_det,
                 "any") == 0) )
    {
        said = "any";
    }

    // "not every cart"; no other says it not
    return (!_no)                      ? said
           : (strcmp(said,
                     "every") == 0)    ? "not-every"
                                       : NULL;
}

/**
 * @brief What is said of a thing beside its noun, as a that-clause says it: "a
 *        full cart", a cart that is full; "a cart in the yard", one that is in
 *        it; "a cart with 9 boxes", one that has 9 boxes; "a cart of a driver",
 *        one that a driver has.
 *
 * @param[in,out] _f     the forming.
 * @param[in]     _kind  the thing's kind.
 * @param[in]     _part  the noun phrase's part.
 * @return (that P), or NULL where the domain does not say it.
 */
static const struct dj_desc_term*
d_internal_desc_kind_beside(
    struct dj_internal_desc_forming*    _f,
    const struct dj_internal_desc_type* _kind,
    const struct dj_desc_term*          _part
)
{
    struct dj_desc*            session = _f->session;
    const char*                tag     = d_internal_desc_form_tag(session,
                                                                  _part);
    const int                  of      = (strcmp(tag,
                                                 "of") == 0);
    const int                  with    = (strcmp(tag,
                                                 "with") == 0);
    const struct dj_desc_term* gap     = d_internal_desc_form_list(session,
                                                                   "gap",
                                                                   NULL,
                                                                   NULL);
    const struct dj_desc_term* thing   = d_desc_term_item(_part,
                                                          1);
    const struct dj_desc_term* items[4] = { NULL };

    items[0] = d_desc_term_symbol(session,
                                  "clause");
    items[1] = d_desc_term_symbol(session,
                                  ( (of) ||
                                    (with) ) ? "have" : "be");
    items[2] = d_internal_desc_form_list(session,
                                         "subj",
                                         of ? thing : gap,
                                         NULL);
    items[3] = ( (of) ||
                 (with) )
                   ? d_internal_desc_form_list(session,
                                               "obj",
                                               of ? gap : thing,
                                               NULL)
               : (strcmp(tag,
                         "adj") == 0)
                   ? d_internal_desc_form_list(session,
                                               "comp",
                                               _part,
                                               NULL)
                   : _part;

    return d_internal_desc_kind_that(
        _f,
        _kind,
        d_internal_desc_form_list(session,
                                  "rel",
                                  d_desc_term_list(session,
                                                   items,
                                                   4u),
                                  NULL));
}

/**
 * @brief A noun phrase as a kind's: (the K), (a K), (some K), (every K), (no
 *        K), (not-every K) or (what K), with (that P) where it says which; and
 *        (any K), "carts" and "any cart", which is over nothing said beside it:
 *        some, or, where a rule is of it, each.
 *
 * @param[in,out] _f     the forming.
 * @param[in]     _kind  the kind.
 * @param[in]     _np    the noun phrase.
 * @return the argument, or NULL for another noun, or one with more said of it.
 */
static const struct dj_desc_term*
d_internal_desc_kind_phrase(
    struct dj_internal_desc_forming*    _f,
    const struct dj_internal_desc_type* _kind,
    const struct dj_desc_term*          _np
)
{
    const struct dj_desc_term* noun   = d_desc_term_item(_np,
                                                         1);
    const struct dj_desc_term* facts[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    const struct dj_desc_term* that   = NULL;
    const char*                det    = "";
    const char*                said   = NULL;
    size_t                     n      = 1u;
    int                        plural = 0;
    int                        no     = 0;
    const int                  bare   = ( (noun == NULL) ||
                                          (noun->kind != D_DESC_TERM_SYMBOL) );

    // its noun one of the kind's; none, for a number's, "any"
    if ( (!d_internal_desc_kind_noun(_kind,
                                     noun)) &&
         ( (!bare) ||
           (_kind->klass != D_INTERNAL_DESC_KIND_NUMBER) ) )
    {
        return NULL;
    }

    // each thing said of it
    for (size_t i = bare ? 1u : 2u; i < _np->count; ++i)
    {
        const char* tag = d_internal_desc_form_tag(_f->session,
                                                   _np->items[i]);
        int         ok  = 0;

        // its determiner, how many it is, or which, each thing said of it one
        // the domain says
        if (strcmp(tag,
                   "det") == 0)
        {
            det = d_internal_desc_form_name(_f->session,
                                            d_desc_term_item(_np->items[i],
                                                             1));
            ok  = (det[0] != '\0');
        }
        else if (strcmp(tag,
                        "plural") == 0)
        {
            plural = 1;
            ok     = 1;
        }
        else if (strcmp(tag,
                        "not") == 0)
        {
            no = 1;
            ok = 1;
        }
        else if ( (n < (size_t)D_INTERNAL_DESC_LOGIC_ITEMS)  &&
                  (_np->items[i]->count == 2u)               &&
                  (!bare) )
        {
            that       = (strcmp(tag,
                                 "rel") == 0)
                             ? d_internal_desc_kind_that(_f,
                                                         _kind,
                                                         _np->items[i])
                             : d_internal_desc_kind_beside(_f,
                                                           _kind,
                                                           _np->items[i]);
            facts[n++] = d_desc_term_item(that,
                                          1);
            ok         = (that != NULL);
        }

        // a part no thing of the kind has
        if (!ok)
        {
            return NULL;
        }
    }

    // several things said of it: each is so
    if (n > 2u)
    {
        facts[0] = d_desc_term_symbol(_f->session,
                                      "and");
        that     = d_internal_desc_form_list(_f->session,
                                             "that",
                                             d_desc_term_list(_f->session,
                                                              facts,
                                                              n),
                                             NULL);
    }

    said = d_internal_desc_kind_many(_f,
                                     _kind,
                                     det,
                                     plural,
                                     no);

    return (said != NULL)
               ? d_internal_desc_form_list(_f->session,
                                           said,
                                           d_desc_term_symbol(_f->session,
                                                              _kind->name),
                                           that)
               : NULL;
}

/**
 * @brief A pronoun as a kind's thing: it, this, that and their plurals, the
 *        domain's own or the thing spoken of; something, some; anything, any;
 *        nothing, no; everything and all, every.
 *
 * @param[in,out] _f     the forming.
 * @param[in]     _kind  the kind.
 * @param[in]     _word  the pronoun's word.
 * @return the argument, or NULL for another pronoun.
 */
static const struct dj_desc_term*
d_internal_desc_kind_pronoun(
    struct dj_internal_desc_forming*    _f,
    const struct dj_internal_desc_type* _kind,
    const char*                         _word
)
{
    static const char* const its[]   = { "it", "this", "that", "they", "these",
                                         "those", NULL };
    static const char* const some[]  = { "something", "someone", "somebody",
                                         NULL };
    static const char* const any[]   = { "anything", "anyone", "anybody",
                                         NULL };
    static const char* const every[] = { "everything", "everyone", "everybody",
                                         "all", NULL };
    static const char* const no[]    = { "nothing", "nobody", "no one", "none",
                                         NULL };
    const int                number  =
        (_kind->klass == D_INTERNAL_DESC_KIND_NUMBER);
    const char*              said    =
        ( (!number) &&
          (d_internal_desc_form_among(_word,
                                      its)) )   ? "the"
        : d_internal_desc_form_among(_word,
                                     some)      ? "some"
        : d_internal_desc_form_among(_word,
                                     any)       ? "any"
        : d_internal_desc_form_among(_word,
                                     every)     ? "every"
        : d_internal_desc_form_among(_word,
                                     no)        ? "no"
                                                : NULL;

    // how many is no pronoun's; some, every and no are of a domain's things,
    // not of its own
    if ( (said == NULL)                                ||
         (_kind->klass == D_INTERNAL_DESC_KIND_WHOLE)  ||
         ( (_kind->klass == D_INTERNAL_DESC_KIND_OWN) &&
           (strcmp(said,
                   "the") != 0) ) )
    {
        return NULL;
    }

    return d_internal_desc_form_word(_f->session,
                                     said,
                                     _kind->name);
}

/**
 * @brief A thing named by its value, as it: "the number 5", "a 5", 5; "the
 *        numbers 5 and 6", both (DS97 A, DS131 C); "no 5", none of it.
 *
 * @param[in]  _f     the forming.
 * @param[in]  _kind  the kind.
 * @param[in]  _np    the noun phrase.
 * @param[out] _none  1 for "no", else 0.
 * @return the value, or NULL for a thing not named so.
 */
static const struct dj_desc_term*
d_internal_desc_kind_named(
    const struct dj_internal_desc_forming* _f,
    const struct dj_internal_desc_type*    _kind,
    const struct dj_desc_term*             _np,
    int*                                   _none
)
{
    static const char* const   dets[] = { "the", "a", "an", "no", NULL };
    const struct dj_desc_term* noun  = d_desc_term_item(_np,
                                                        1);
    const struct dj_desc_term* value = d_desc_term_item(
        d_desc_term_part(_f->session,
                         _np,
                         "apposition"),
        1);
    const char*                det   = d_internal_desc_form_name(
        _f->session,
        d_desc_term_item(d_desc_term_part(_f->session,
                                          _np,
                                          "det"),
                         1));
    const int                  named = ( (noun != NULL) &&
                                         (noun->kind == D_DESC_TERM_SYMBOL) );
    const size_t               parts =
        (named ? 2u : 1u) + 2u +
        ( (d_desc_term_part(_f->session,
                            _np,
                            "plural") != NULL) ? 1u : 0u );

    *_none = (strcmp(det,
                     "no") == 0);

    // a value, a determiner the, a or no, a noun of the kind or none, no more
    return ( (value != NULL)                        &&
             (_np->count == parts)                  &&
             ( (!named) ||
               (d_internal_desc_kind_noun(_kind,
                                          noun)) )  &&
             (d_internal_desc_form_among(det,
                                         dets)) ) ? value : NULL;
}

/**
 * @brief A noun phrase that says a fact's value, as the value: "the top of the
 *        stack", (top (the stack)), where "the top of <stack> is <number>" is
 *        declared; for how many, one that is how many.
 *
 * @param[in,out] _f      the forming.
 * @param[in]     _whole  1 for how many, 0 for a number.
 * @param[in]     _np     the noun phrase.
 * @return the fact without its value, or NULL for none.
 */
static const struct dj_desc_term*
d_internal_desc_kind_value(
    struct dj_internal_desc_forming* _f,
    int                              _whole,
    const struct dj_desc_term*       _np
)
{
    // each saying that is a value's
    for (size_t i = 0; i < _f->logic->said; ++i)
    {
        const struct dj_internal_desc_saying* s = &_f->logic->sayings[i];
        struct dj_internal_desc_fit           m = { 0 };

        // not a value's, or, for how many, a number's
        if ( (s->value == 0u) ||
             ( (_whole) &&
               (_f->logic->kinds[s->kinds[s->value - 1u]].klass !=
                D_INTERNAL_DESC_KIND_WHOLE) ) )
        {
            continue;
        }

        m.f     = _f;
        m.kinds = s->kinds;

        // its (subj (np V ...)) held to the phrase
        if (d_internal_desc_fit_term(&m,
                                     s->pattern->items[2]->items[1],
                                     _np))
        {
            return d_desc_internal_logic_fill(_f->session,
                                              s->means,
                                              m.bound,
                                              s->value);
        }
    }

    return NULL;
}

/**
 * @brief What stands in a slot of a kind, each of several ((and X Y), (or X Y),
 *        (range X Y), (rel OP X)) as the kind takes it.
 *
 * @param[in,out] _f     the forming.
 * @param[in]     _kind  the kind, by its place.
 * @param[in]     _term  the term, a list.
 * @param[in]     _from  the first item that is a thing.
 * @return the argument, or NULL where one is not of the kind.
 */
static const struct dj_desc_term*
d_internal_desc_kind_each(
    struct dj_internal_desc_forming* _f,
    unsigned                         _kind,
    const struct dj_desc_term*       _term,
    size_t                           _from
);

/**
 * @brief A number, how many, or what is asked or said of them, as a kind of
 *        numbers takes it.
 *
 * @param[in,out] _f     the forming.
 * @param[in]     _kind  the kind, by its place.
 * @param[in]     _term  the term.
 * @return the argument, or NULL for what is no number.
 */
static const struct dj_desc_term*
d_internal_desc_kind_number(
    struct dj_internal_desc_forming* _f,
    unsigned                         _kind,
    const struct dj_desc_term*       _term
)
{
    const struct dj_internal_desc_type* kind = &_f->logic->kinds[_kind];
    const char*                         tag  = d_internal_desc_form_tag(
                                                   _f->session,
                                                   _term);
    const struct dj_desc_term*          said = NULL;
    int                                 none = 0;

    // a number, or a sum
    if ( (_term->kind == D_DESC_TERM_NUMBER) ||
         (d_desc_calc_is(_f->session,
                         _term)) )
    {
        return _term;
    }

    // one from another to another, or that stands so to one
    if ( (strcmp(tag,
                 "range") == 0) ||
         (strcmp(tag,
                 "rel") == 0) )
    {
        return d_internal_desc_kind_each(_f,
                                         _kind,
                                         _term,
                                         (tag[1] == 'a') ? 1u : 2u);
    }

    // a phrase: named by its value, a fact's value, or a number's own
    if (strcmp(tag,
               "np") != 0)
    {
        return NULL;
    }

    said = d_internal_desc_kind_named(_f,
                                      kind,
                                      _term,
                                      &none);

    // it, or none of it
    if (said != NULL)
    {
        said = d_internal_desc_kind_each(_f,
                                         _kind,
                                         d_internal_desc_form_list(_f->session,
                                                                   "and",
                                                                   said,
                                                                   NULL),
                                         1u);

        return ( (said != NULL) &&
                 (none) ) ? d_internal_desc_form_list(_f->session,
                                                      "no",
                                                      said,
                                                      NULL)
                          : said;
    }

    said = d_internal_desc_kind_value(_f,
                                      (kind->klass ==
                                       D_INTERNAL_DESC_KIND_WHOLE),
                                      _term);

    return ( (said != NULL) ||
             (kind->klass == D_INTERNAL_DESC_KIND_WHOLE) )
               ? said : d_internal_desc_kind_phrase(_f,
                                                    kind,
                                                    _term);
}

/**
 * @brief A noun phrase as a thing of a kind, or of a kind of it: "the truck",
 *        where a vehicle stands.
 *
 * @param[in,out] _f     the forming.
 * @param[in]     _kind  the kind, by its place.
 * @param[in]     _np    the noun phrase.
 * @return the argument, or NULL for what is of none of them.
 */
static const struct dj_desc_term*
d_internal_desc_kind_thing(
    struct dj_internal_desc_forming* _f,
    unsigned                         _kind,
    const struct dj_desc_term*       _np
)
{
    const struct dj_desc_term* said = NULL;

    // each kind that is of it
    for (size_t i = 0;
         ( (said == NULL) &&
           (i < _f->logic->kind_count) );
         ++i)
    {
        said = d_desc_internal_logic_is(_f->logic,
                                        i,
                                        _kind)
                   ? d_internal_desc_kind_phrase(_f,
                                                 &_f->logic->kinds[i],
                                                 _np)
                   : NULL;
    }

    return said;
}

/**
 * @brief What stands in a slot, as its kind takes it.
 *
 * @param[in,out] _f     the forming.
 * @param[in]     _kind  the kind, by its place.
 * @param[in]     _term  what stands there.
 * @return the argument, or NULL for what is not of the kind.
 */
static const struct dj_desc_term*
d_internal_desc_kind_take(
    struct dj_internal_desc_forming* _f,
    unsigned                         _kind,
    const struct dj_desc_term*       _term
)
{
    const struct dj_internal_desc_type* kind = &_f->logic->kinds[_kind];
    const char*                         tag  = d_internal_desc_form_tag(
                                                   _f->session,
                                                   _term);
    const struct dj_desc_term*          word = d_desc_term_item(_term,
                                                                1);

    // a slot of a define line's sentence, or the domain's own, (the K), in
    // one's place; anything, where anything goes; and a text for a text's
    if ( (_term->kind == D_DESC_TERM_SLOT)          ||
         (kind->klass == D_INTERNAL_DESC_KIND_ANY)  ||
         ( (kind->klass == D_INTERNAL_DESC_KIND_TEXT) &&
           (_term->kind == D_DESC_TERM_TEXT) )      ||
         ( (strcmp(tag,
                   "the") == 0) &&
           (d_desc_internal_logic_is(
                _f->logic,
                d_desc_internal_logic_named(
                    _f->logic,
                    d_internal_desc_form_name(_f->session,
                                              word)),
                _kind)) ) )
    {
        return _term;
    }

    // a name, for a kind of words; a name of the kind, for a thing
    if (strcmp(tag,
               "name") == 0)
    {
        return ( (kind->klass == D_INTERNAL_DESC_KIND_WORD) ||
                 (d_internal_desc_kind_noun(kind,
                                            word)) ) ? _term : NULL;
    }

    // what is asked for: what, or how many; never what the domain is
    if (strcmp(tag,
               "wh") == 0)
    {
        return ( (kind->klass != D_INTERNAL_DESC_KIND_WORD) &&
                 (kind->klass != D_INTERNAL_DESC_KIND_OWN) )
                   ? d_internal_desc_form_word(_f->session,
                                               "what",
                                               kind->name)
                   : NULL;
    }

    // several of them
    if ( (strcmp(tag,
                 "and") == 0) ||
         (strcmp(tag,
                 "or") == 0) )
    {
        return d_internal_desc_kind_each(_f,
                                         _kind,
                                         _term,
                                         1u);
    }

    // nothing else is a text
    if (kind->klass == D_INTERNAL_DESC_KIND_TEXT)
    {
        return NULL;
    }

    // a pronoun: what it may stand for
    if (strcmp(tag,
               "pronoun") == 0)
    {
        return d_internal_desc_kind_pronoun(
            _f,
            d_internal_desc_kind_it(_f,
                                    kind),
            d_internal_desc_form_name(_f->session,
                                      word));
    }

    // a number's, or a thing's
    if ( (kind->klass == D_INTERNAL_DESC_KIND_NUMBER) ||
         (kind->klass == D_INTERNAL_DESC_KIND_WHOLE) )
    {
        return d_internal_desc_kind_number(_f,
                                           _kind,
                                           _term);
    }

    return ( (strcmp(tag,
                     "np") == 0) &&
             (kind->klass != D_INTERNAL_DESC_KIND_WORD) )
               ? d_internal_desc_kind_thing(_f,
                                            _kind,
                                            _term)
               : NULL;
}

/*
d_internal_desc_kind_each
  The items before _from as they are, each after as the kind takes it; one
alone, itself.
*/
static const struct dj_desc_term*
d_internal_desc_kind_each(
    struct dj_internal_desc_forming* _f,
    unsigned                         _kind,
    const struct dj_desc_term*       _term,
    size_t                           _from
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };

    // too long, or nothing in it
    if ( (_term == NULL)          ||
         (_term->count <= _from)  ||
         (_term->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return NULL;
    }

    // each item
    for (size_t i = 0; i < _term->count; ++i)
    {
        items[i] = (i < _from) ? _term->items[i]
            : d_internal_desc_kind_take(_f,
                                        _kind,
                                        _term->items[i]);

        // one that is none
        if (items[i] == NULL)
        {
            return NULL;
        }
    }

    // one of several is itself
    if ( (_term->count == 2u) &&
         (_from == 1u) )
    {
        return items[1];
    }

    return d_desc_term_list(_f->session,
                            items,
                            _term->count);
}


//==============================================================================
// 4.  A CLAUSE HELD TO THE SAYINGS
//==============================================================================

/**
 * @brief Whether a noun is a fact's value's: "size", where "the size of <stack>
 *        is <count>" is declared.
 *
 * @param[in] _logic  the declarations.
 * @param[in] _noun   the noun, a symbol.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_fit_valued(
    const struct dj_desc_logic* _logic,
    const struct dj_desc_term*  _noun
)
{
    // each saying that is a value's, for its noun
    for (size_t i = 0; i < _logic->said; ++i)
    {
        const struct dj_internal_desc_saying* s = &_logic->sayings[i];

        // this noun's
        if ( (s->value != 0u) &&
             (d_desc_term_equal(d_desc_term_item(s->pattern->items[2]->items[1],
                                                 1),
                                _noun)) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief A noun phrase with a noun before its noun, as one with "of", or as the
 *        value it is: "the stack size", the size of the stack; "the top
 *        number", the top (DS97 A, DS132 A).
 *
 * @param[in,out] _f   the forming.
 * @param[in]     _np  the noun phrase.
 * @return the phrase it is, or NULL for none such.
 */
static const struct dj_desc_term*
d_internal_desc_fit_compound(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _np
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS + 1u] =
        { NULL };
    const struct dj_desc_term* head   = d_desc_term_item(_np,
                                                         1);
    const struct dj_desc_term* before = d_desc_term_item(
        d_desc_term_part(_f->session,
                         _np,
                         "noun"),
        1);
    int                        number = 0;
    int                        thing  = 0;
    size_t                     n      = 0u;

    // no noun before it
    if ( (before == NULL)                    ||
         (head == NULL)                      ||
         (head->kind != D_DESC_TERM_SYMBOL)  ||
         (_np->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return NULL;
    }

    // the kinds its noun, and the one before it, are of
    for (size_t i = 0; i < _f->logic->kind_count; ++i)
    {
        const struct dj_internal_desc_type* kind = &_f->logic->kinds[i];

        number |= ( (kind->klass == D_INTERNAL_DESC_KIND_NUMBER) &&
                    (d_internal_desc_kind_noun(kind,
                                               head)) );
        thing  |= ( (kind->klass == D_INTERNAL_DESC_KIND_OWN) &&
                    (d_internal_desc_kind_noun(kind,
                                               before)) );
    }

    number = ( (number) &&
               (d_internal_desc_fit_valued(_f->logic,
                                           before)) );
    thing  = ( (thing) &&
               (d_internal_desc_fit_valued(_f->logic,
                                           head)) );

    // neither a number said by a value, nor a value of a thing
    if ( (!number) &&
         (!thing) )
    {
        return NULL;
    }

    // its items, the noun before it its noun, or what it is of
    for (size_t i = 0; i < _np->count; ++i)
    {
        const int here = d_desc_term_is(_f->session,
                                        _np->items[i],
                                        "noun");

        // any item but the noun before it
        if (!here)
        {
            items[n++] = ( (number) &&
                           (i == 1u) ) ? before : _np->items[i];
        }
        else if (thing)
        {
            items[n++] = d_internal_desc_form_list(
                _f->session,
                "of",
                d_internal_desc_form_list(_f->session,
                                          "np",
                                          before,
                                          d_internal_desc_form_word(
                                              _f->session,
                                              "det",
                                              "the")),
                NULL);
        }
    }

    return d_desc_term_list(_f->session,
                            items,
                            n);
}

/**
 * @brief How many a noun phrase says with no number: of an action, "a box",
 *        one; of a fact, "a box", "any box", "some boxes" and "boxes", at least
 *        one, (rel >= 1), and "no boxes", none so, (no (rel >= 1)); "box" is
 *        "a box".
 *
 * @param[in,out] _m     the fit.
 * @param[in]     _term  the noun phrase.
 * @param[in,out] _used  each of its items, 1 where used: its determiner, and
 *                       the plural.
 * @return the count, or NULL where it says none.
 */
static const struct dj_desc_term*
d_internal_desc_fit_count(
    const struct dj_internal_desc_fit* _m,
    const struct dj_desc_term*         _term,
    uint8_t*                           _used
)
{
    static const char* const   one[]   = { "a", NULL };
    static const char* const   any[]   = { "a", "some", "no", NULL };
    struct dj_desc*            session = _m->f->session;
    const struct dj_desc_term* items[3] = { NULL };
    const struct dj_desc_term* least   = NULL;
    const char*                word    = "";
    const char*                said    = NULL;
    size_t                     det     = _term->count;
    size_t                     plural  = _term->count;

    // its determiner, and whether it is more than one
    for (size_t j = 1; j < _term->count; ++j)
    {
        const char* tag = d_internal_desc_form_tag(session,
                                                   _term->items[j]);

        det    = (strcmp(tag,
                         "det") == 0) ? j : det;
        plural = (strcmp(tag,
                         "plural") == 0) ? j : plural;
    }

    word = (det < _term->count) ? d_internal_desc_form_name(
                                      session,
                                      d_desc_term_item(_term->items[det],
                                                       1))
                                : "";
    said = ( (word[0] == '\0') &&
             (plural == _term->count) )
        ? "a"
        : d_internal_desc_kind_said(word,
                                    (plural < _term->count));

    // a determiner that says none of them; one alone, for an action
    if ( (said == NULL)                                      ||
         (!d_internal_desc_form_among(said,
                                      _m->act ? one : any))  ||
         ( (det < _term->count) &&
           (_used[det]) ) )
    {
        return NULL;
    }

    // what says it is used
    if (det < _term->count)
    {
        _used[det] = 1u;
    }

    // and its plural
    if (plural < _term->count)
    {
        _used[plural] = 1u;
    }

    // an action's one
    if (_m->act)
    {
        return d_desc_term_integer(session,
                                   1);
    }

    items[0] = d_desc_term_symbol(session,
                                  "rel");
    items[1] = d_desc_term_symbol(session,
                                  ">=");
    items[2] = d_desc_term_integer(session,
                                   1);
    least    = d_desc_term_list(session,
                                items,
                                3u);

    return (said[0] == 'n') ? d_internal_desc_form_list(session,
                                                        "no",
                                                        least,
                                                        NULL)
                            : least;
}

/**
 * @brief Whether a phrase leaves out the article its pattern has: "top" for
 *        "the top", "pop number" for "pop a number".
 *
 * @param[in] _session  the session.
 * @param[in] _part     the pattern's field.
 * @param[in] _np       the phrase.
 * @return 1 when the field is "the" or "a", and the phrase a noun with no
 *         determiner and no count, which no plural is; else 0.
 */
static int
d_internal_desc_fit_article(
    struct dj_desc*            _session,
    const struct dj_desc_term* _part,
    const struct dj_desc_term* _np
)
{
    static const char* const   articles[] = { "the", "a", NULL };
    const struct dj_desc_term* noun       = d_desc_term_item(_np,
                                                             1);

    return ( (d_desc_term_is(_session,
                             _part,
                             "det"))             &&
             (d_internal_desc_form_among(
                 d_internal_desc_form_name(_session,
                                           d_desc_term_item(_part,
                                                            1)),
                 articles))                      &&
             (d_desc_term_is(_session,
                             _np,
                             "np"))              &&
             (noun != NULL)                      &&
             (noun->kind == D_DESC_TERM_SYMBOL)  &&
             (d_desc_term_part(_session,
                               _np,
                               "det") == NULL)   &&
             (d_desc_term_part(_session,
                               _np,
                               "num") == NULL)   &&
             (d_desc_term_part(_session,
                               _np,
                               "plural") == NULL) ) ? 1 : 0;
}

/**
 * @brief The field of a list that fits a pattern's field: the first unused of
 *        its tag; for a pattern's count, what says one with no number
 *        (d_internal_desc_fit_count); for its article, none said
 *        (d_internal_desc_fit_article).
 *
 * @param[in,out] _m     the fit.
 * @param[in]     _part  the pattern's field.
 * @param[in]     _term  the list.
 * @param[in,out] _used  each of its items, 1 where used.
 * @return 1 when one fits, else 0, the slots as they were.
 */
static int
d_internal_desc_fit_field(
    struct dj_internal_desc_fit* _m,
    const struct dj_desc_term*   _part,
    const struct dj_desc_term*   _term,
    uint8_t*                     _used
)
{
    const struct dj_desc_term* was[D_CFG_DESC_SLOTS] = { NULL };
    const struct dj_desc_term* count = d_desc_term_item(_part,
                                                        1);
    struct dj_desc*            session = _m->f->session;

    memcpy((void*)was,
           (const void*)_m->bound,
           sizeof(was));

    // each unused field of the tag
    for (size_t j = 0; j < _term->count; ++j)
    {
        if ( (_used[j])                                      ||
             (!d_internal_desc_form_field(_term->items[j]))  ||
             (_term->items[j]->items[0]->symbol !=
              _part->items[0]->symbol) )
        {
            continue;
        }

        // it fits: used
        if (d_internal_desc_fit_term(_m,
                                     _part,
                                     _term->items[j]))
        {
            _used[j] = 1u;

            return 1;
        }

        memcpy((void*)_m->bound,
               (const void*)was,
               sizeof(was));
    }

    // an article left out
    if (d_internal_desc_fit_article(session,
                                    _part,
                                    _term))
    {
        return 1;
    }

    // a count said with no number, where the phrase has none
    if ( (!d_desc_term_is(session,
                          _part,
                          "num"))           ||
         (count == NULL)                    ||
         (count->kind != D_DESC_TERM_SLOT)  ||
         (d_desc_term_part(session,
                           _term,
                           "num") != NULL) )
    {
        return 0;
    }

    _m->bound[count->symbol] = d_internal_desc_fit_count(_m,
                                                         _term,
                                                         _used);

    return (_m->bound[count->symbol] != NULL) ? 1 : 0;
}

/**
 * @brief Whether a list fits a pattern's: its words in their places, a noun as
 *        any noun of its kind, or none said ("how many?"); its fields by their
 *        tags, in any order; and what is left over none, or told.
 *
 * @param[in,out] _m        the fit.
 * @param[in]     _pattern  the pattern's list.
 * @param[in]     _term     the meaning's.
 * @param[out]    _more     the first field left over, NULL for none; or NULL
 *                          to fit only where none is.
 * @param[out]    _extra    how many are; may be NULL.
 * @return 1 when it fits, else 0.
 */
static int
d_internal_desc_fit_list(
    struct dj_internal_desc_fit* _m,
    const struct dj_desc_term*   _pattern,
    const struct dj_desc_term*   _term,
    const struct dj_desc_term**  _more,
    size_t*                      _extra
)
{
    uint8_t    used[D_INTERNAL_DESC_LOGIC_ITEMS] = { 0 };
    const int  np    = d_desc_term_is(_m->f->session,
                                      _pattern,
                                      "np");
    size_t     shift = 0u;
    size_t     extra = 0u;

    // too long to hold to it
    if (_term->count > D_INTERNAL_DESC_LOGIC_ITEMS)
    {
        return 0;
    }

    // each of the pattern's items
    for (size_t i = 0; i < _pattern->count; ++i)
    {
        const struct dj_desc_term* part = _pattern->items[i];
        const struct dj_desc_term* item = d_desc_term_item(_term,
                                                           i - shift);
        const int                  noun = ( (np)       &&
                                            (i == 1u)  &&
                                            (part->kind ==
                                             D_DESC_TERM_SYMBOL) );
        int                        same = 0;

        // a field: any unused of its tag
        if (d_internal_desc_form_field(part))
        {
            if (!d_internal_desc_fit_field(_m,
                                           part,
                                           _term,
                                           used))
            {
                return 0;
            }

            continue;
        }

        // a noun the phrase leaves out
        if ( (noun) &&
             ( (item == NULL) ||
               (item->kind != D_DESC_TERM_SYMBOL) ) )
        {
            shift = 1u;

            continue;
        }

        // a noun of the same kind
        for (size_t k = 0;
             ( (noun)   &&
               (!same)  &&
               (k < _m->f->logic->kind_count) );
             ++k)
        {
            same = ( (d_internal_desc_kind_noun(&_m->f->logic->kinds[k],
                                                part)) &&
                     (d_internal_desc_kind_noun(&_m->f->logic->kinds[k],
                                                item)) );
        }

        // else the word, or what stands in the slot
        if ( (!same) &&
             ( (item == NULL) ||
               (!d_internal_desc_fit_term(_m,
                                          part,
                                          item)) ) )
        {
            return 0;
        }

        used[i - shift] = 1u;
    }

    // what is left over
    for (size_t j = _term->count; j > 0u; --j)
    {
        if (!used[j - 1u])
        {
            ++extra;

            // none may be
            if (_more == NULL)
            {
                return 0;
            }

            *_more = _term->items[j - 1u];
        }
    }

    // how many more it has, where asked
    if (_extra != NULL)
    {
        *_extra = extra;
    }

    return 1;
}

/*
d_internal_desc_fit_term
  A slot binds what its kind takes, or must be what it bound; a list fits as
d_internal_desc_fit_list says, a phrase with a noun before its noun as what it
is too; anything else is equal.
*/
static int
d_internal_desc_fit_term(
    struct dj_internal_desc_fit* _m,
    const struct dj_desc_term*   _pattern,
    const struct dj_desc_term*   _term
)
{
    // a slot
    if (_pattern->kind == D_DESC_TERM_SLOT)
    {
        const struct dj_desc_term* taken = d_internal_desc_kind_take(
            _m->f,
            _m->kinds[_pattern->symbol],
            _term);

        // not of its kind, or not what it bound
        if ( (taken == NULL) ||
             ( (_m->bound[_pattern->symbol] != NULL) &&
               (!d_desc_term_equal(_m->bound[_pattern->symbol],
                                   taken)) ) )
        {
            return 0;
        }

        _m->bound[_pattern->symbol] = taken;

        return 1;
    }

    // a word, a number or a text
    if ( (_pattern->kind != D_DESC_TERM_LIST) ||
         (_term->kind != D_DESC_TERM_LIST) )
    {
        return d_desc_term_equal(_pattern,
                                 _term);
    }

    // a list
    if (d_internal_desc_fit_list(_m,
                                 _pattern,
                                 _term,
                                 NULL,
                                 NULL))
    {
        return 1;
    }

    // "the top number", "the stack size"
    if ( (d_desc_term_is(_m->f->session,
                         _pattern,
                         "np")) &&
         (d_desc_term_is(_m->f->session,
                         _term,
                         "np")) )
    {
        const struct dj_desc_term* other = d_internal_desc_fit_compound(_m->f,
                                                                        _term);

        return (other != NULL) ? d_internal_desc_fit_list(_m,
                                                          _pattern,
                                                          other,
                                                          NULL,
                                                          NULL)
                               : 0;
    }

    return 0;
}

/*
d_desc_internal_logic_subject
  The first of its subj and its obj: a passive's obj, and, of one that says by
whom, made plain, the obj too, which stays before it.
*/
size_t
d_desc_internal_logic_subject(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _clause
)
{
    size_t i = 2u;

    // each field, to the first of the two
    while ( (i < _clause->count)       &&
            (!d_desc_term_is(_session,
                             _clause->items[i],
                             "subj"))  &&
            (!d_desc_term_is(_session,
                             _clause->items[i],
                             "obj")) )
    {
        ++i;
    }

    return i;
}

/*
d_desc_internal_logic_turn
  Its head the other: what "not" makes of it, said outside it.
*/
const struct dj_desc_term*
d_desc_internal_logic_turn(
    struct dj_desc*            _session,
    const struct dj_desc_term* _arg
)
{
    static const char* const   said[]   = { "some", "a", "any", "every", "no",
                                            "not-every", "and", "or", NULL };
    static const char* const   turned[] = { "every", "every", "every", "some",
                                            "not-every", "no", "or", "and" };
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    const char*                tag      = d_internal_desc_form_tag(_session,
                                                                   _arg);
    size_t                     k        = 0u;

    // which it is
    while ( (said[k] != NULL) &&
            (strcmp(said[k],
                    tag) != 0) )
    {
        ++k;
    }

    // one thing, a value, or how many: itself; "no 5" says a value, too
    if ( (said[k] == NULL)                            ||
         (_arg->count > D_INTERNAL_DESC_LOGIC_ITEMS)  ||
         ( (k < 6u) &&
           (d_desc_term_item(_arg,
                             1)->kind != D_DESC_TERM_SYMBOL) ) )
    {
        return _arg;
    }

    // the same of the other
    for (size_t i = 0; i < _arg->count; ++i)
    {
        items[i] = (i == 0u) ? d_desc_term_symbol(_session,
                                                  turned[k])
                             : _arg->items[i];
    }

    return d_desc_term_list(_session,
                            items,
                            _arg->count);
}

/**
 * @brief Whether a term has a slot in it.
 *
 * @param[in] _term  the term.
 * @param[in] _slot  the slot, by its number.
 * @return 1 when it has, else 0.
 */
static int
d_internal_desc_form_slotted(
    const struct dj_desc_term* _term,
    size_t                     _slot
)
{
    int found = ( (_term->kind == D_DESC_TERM_SLOT) &&
                  (_term->symbol == _slot) );

    // each item of a list
    for (size_t i = 0;
         ( (!found)                           &&
           (_term->kind == D_DESC_TERM_LIST)  &&
           (i < _term->count) );
         ++i)
    {
        found = d_internal_desc_form_slotted(_term->items[i],
                                             _slot);
    }

    return found;
}

/**
 * @brief Where in a clause what a slot bound is said: the place of the field
 *        that is the pattern's with the slot in it.
 *
 * @param[in] _pattern  the saying's pattern.
 * @param[in] _clause   the clause it fits.
 * @param[in] _slot     the slot.
 * @return the place, or the clause's count for none.
 */
static size_t
d_internal_desc_form_place(
    const struct dj_desc_term* _pattern,
    const struct dj_desc_term* _clause,
    size_t                     _slot
)
{
    size_t i = 2u;
    size_t j = 2u;

    // the pattern's field with the slot in it
    while ( (i < _pattern->count) &&
            (!d_internal_desc_form_slotted(_pattern->items[i],
                                           _slot)) )
    {
        ++i;
    }

    // the clause's of its tag
    while ( (i < _pattern->count)  &&
            (j < _clause->count)   &&
            ( (!d_internal_desc_form_field(_clause->items[j])) ||
              (_clause->items[j]->items[0]->symbol !=
               _pattern->items[i]->items[0]->symbol) ) )
    {
        ++j;
    }

    return (i < _pattern->count) ? j : _clause->count;
}

/**
 * @brief How many slots of a fit after one say "no" or "not every", each a
 *        "not" under it.
 *
 * @param[in] _f       the forming.
 * @param[in] _s       the saying.
 * @param[in] _m       the fit.
 * @param[in] _places  where in the clause each is said.
 * @param[in] _k       the one.
 * @return how many.
 */
static int
d_internal_desc_form_nones(
    const struct dj_internal_desc_forming* _f,
    const struct dj_internal_desc_saying*  _s,
    const struct dj_internal_desc_fit*     _m,
    const size_t*                          _places,
    size_t                                 _k
)
{
    static const char* const nones[] = { "no", "not-every", NULL };
    int                      count   = 0;

    // each after it, in the clause or in the same part of it
    for (size_t j = 0; j < _s->count; ++j)
    {
        count += ( ( (_places[j] > _places[_k]) ||
                     ( (_places[j] == _places[_k]) &&
                       (j > _k) ) ) &&
                   (d_internal_desc_form_among(
                       d_internal_desc_form_tag(_f->session,
                                                _m->bound[j]),
                       nones)) );
    }

    return count;
}

/**
 * @brief What stands in the slots as the form has it, "not" outside the fact: a
 *        thing said first is over what is said after it, so "some carts are not
 *        parked" says that not every cart is, and "every driver drives no cart"
 *        that no driver drives one.
 *
 * @note "Carts" and "any cart" are over nothing said beside them, "carts are
 *       not parked" that none is, and nor is a number, which there is no end
 *       of; but each is over the "not" of a word a define line gives a meaning
 *       with one, "a cart is empty", some cart holds none. A question's "not",
 *       and one before its subject, "there is not", are over the whole of it.
 *       What must not be of some no form says but a rule's.
 *
 * @param[in,out] _f       the forming.
 * @param[in]     _s       the saying.
 * @param[in]     _clause  the clause it fits.
 * @param[in,out] _m       the fit: its slots.
 * @return 1, or 0 where no form says it.
 */
static int
d_internal_desc_form_scope(
    const struct dj_internal_desc_forming* _f,
    const struct dj_internal_desc_saying*  _s,
    const struct dj_desc_term*             _clause,
    struct dj_internal_desc_fit*           _m
)
{
    static const char* const lists[]  = { "and", "or", NULL };
    static const char* const somes[]  = { "a", "some", "any", "or", NULL };
    const size_t             subject  = d_desc_internal_logic_subject(
        _f->session,
        _clause);
    const int                own      = d_desc_term_is(_f->session,
                                                       _s->means,
                                                       "not");
    const int                after    =
        ( (_f->negated)  &&
          (!_f->asking)  &&
          (strcmp(d_internal_desc_form_name(_f->session,
                                            d_desc_term_item(_clause,
                                                             1)),
                  "exist") != 0) );
    size_t                   places[D_CFG_DESC_SLOTS];

    // where each is said
    for (size_t k = 0; k < _s->count; ++k)
    {
        places[k] = d_internal_desc_form_place(_s->pattern,
                                               _clause,
                                               k);
    }

    // each, by how many times "not" is said under it
    for (size_t k = 0; k < _s->count; ++k)
    {
        const char* tag    = d_internal_desc_form_tag(_f->session,
                                                      _m->bound[k]);
        const int   over   = ( ( (_f->logic->kinds[_s->kinds[k]].klass ==
                                  D_INTERNAL_DESC_KIND_THING) &&
                                 (strcmp(tag,
                                         "any") != 0) ) ||
                               (d_internal_desc_form_among(tag,
                                                           lists)) );
        const int   nots   = own
            + ( (over)   &&
                (after)  &&
                (places[k] == subject) )
            + (over ? d_internal_desc_form_nones(_f,
                                                 _s,
                                                 _m,
                                                 places,
                                                 k) : 0);

        // some that must be so not so
        if ( (nots != 0)    &&
             (_f->must)     &&
             (!_f->ruling)  &&
             (d_internal_desc_form_among(tag,
                                         somes)) )
        {
            return 0;
        }

        // an odd one turns it
        if ( ((nots & 1) != 0) &&
             (_m->bound[k] != NULL) )
        {
            _m->bound[k] = d_desc_internal_logic_turn(_f->session,
                                                      _m->bound[k]);
        }
    }

    return 1;
}

/**
 * @brief Whether what stands in a slot is said of its kind: a K, every K, some
 *        K, no K, one that ...; not a value, or a thing named.
 *
 * @param[in] _f    the forming.
 * @param[in] _s    the saying: the slot's kind.
 * @param[in] _m    the fit: the slot.
 * @param[in] _k    the slot.
 * @param[in] _the  1 to take (the K) too.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_form_of(
    const struct dj_internal_desc_forming* _f,
    const struct dj_internal_desc_saying*  _s,
    const struct dj_internal_desc_fit*     _m,
    size_t                                 _k,
    int                                    _the
)
{
    static const char* const   said[] = { "a", "every", "some", "any", "no",
                                          "not-every", NULL };
    const struct dj_desc_term* bound  = _m->bound[_k];
    const char*                tag    = d_internal_desc_form_tag(_f->session,
                                                                 bound);

    return ( ( (d_internal_desc_form_among(tag,
                                           said)) ||
               ( (_the) &&
                 (strcmp(tag,
                         "the") == 0) ) ) &&
             (d_desc_internal_logic_is(
                  _f->logic,
                  d_desc_internal_logic_named(
                      _f->logic,
                      d_internal_desc_form_name(_f->session,
                                                d_desc_term_item(bound,
                                                                 1))),
                  _s->kinds[_k])) ) ? 1 : 0;
}

/**
 * @brief A rule's subject taken out of its fact: what stands in the slot that
 *        is the clause's subject, or what is done to it, where that is said
 *        first, "a cart must be parked", "every cart must be driven by a
 *        driver"; else the first slot said of its kind, "the weight of a cart
 *        may not be 9". The fact is then about (the K).
 *
 * @param[in,out] _f       the forming: its subject.
 * @param[in]     _s       the saying.
 * @param[in]     _clause  the clause it fits.
 * @param[in,out] _m       the fit: the slot.
 */
static void
d_internal_desc_form_subject(
    struct dj_internal_desc_forming*      _f,
    const struct dj_internal_desc_saying* _s,
    const struct dj_desc_term*            _clause,
    struct dj_internal_desc_fit*          _m
)
{
    const struct dj_desc_term* first = d_desc_term_item(
        _clause,
        d_desc_internal_logic_subject(_f->session,
                                      _clause));
    const struct dj_desc_term* subj  = d_desc_term_item(
        (first != NULL) ? d_desc_term_part(_f->session,
                                           _s->pattern,
                                           d_internal_desc_form_tag(
                                               _f->session,
                                               first))
                        : NULL,
        1);
    size_t                     k     = 0u;

    // its subject's slot, or the first of which a K, each or none is said
    if ( (subj != NULL) &&
         (subj->kind == D_DESC_TERM_SLOT) )
    {
        k = subj->symbol;
    }
    else
    {
        while ( (k < _s->count) &&
                (!d_internal_desc_form_of(_f,
                                          _s,
                                          _m,
                                          k,
                                          0)) )
        {
            ++k;
        }
    }

    // no slot is its subject
    if (k >= _s->count)
    {
        return;
    }

    _f->subject = _m->bound[k];

    // a K, every K, no K, one that ...: the rule's; a thing named stays
    if (d_internal_desc_form_of(_f,
                                _s,
                                _m,
                                k,
                                1))
    {
        _m->bound[k] = d_internal_desc_form_word(
            _f->session,
            "the",
            d_internal_desc_form_name(_f->session,
                                      d_desc_term_item(_f->subject,
                                                       1)));
    }

    return;
}

/**
 * @brief The form of a saying a clause fits: in a rule, its subject apart; and
 *        what is said first over what is said after it.
 *
 * @param[in,out] _f       the forming: a rule's subject.
 * @param[in]     _s       the saying.
 * @param[in]     _clause  the clause.
 * @param[in,out] _m       the fit: its slots.
 * @return the form, or NULL where none says it.
 */
static const struct dj_desc_term*
d_internal_desc_form_filled(
    struct dj_internal_desc_forming*      _f,
    const struct dj_internal_desc_saying* _s,
    const struct dj_desc_term*            _clause,
    struct dj_internal_desc_fit*          _m
)
{
    // a rule's subject, apart
    if (_f->ruling)
    {
        d_internal_desc_form_subject(_f,
                                     _s,
                                     _clause,
                                     _m);
    }

    return d_internal_desc_form_scope(_f,
                                      _s,
                                      _clause,
                                      _m)
               ? d_desc_internal_logic_fill(_f->session,
                                            _s->means,
                                            _m->bound,
                                            0u)
               : NULL;
}

/**
 * @brief The first saying a clause fits, as the form it gives.
 *
 * @note A refuse line's template takes only a clause whose words the lexicons
 *       have, or whose others are names it has a slot for, so that a word no
 *       lexicon had is asked about.
 *
 * @param[in,out] _f       the forming: the nearest saying's leftover, where
 *                         none fits; a refusal's key.
 * @param[in]     _clause  the clause.
 * @param[in]     _moods   the sayings' moods, D_INTERNAL_DESC_MOOD_*.
 * @param[in]     _gives   what they may give, D_INTERNAL_DESC_GIVES_*.
 * @param[out]    _gave    what the one it fits gives; may be NULL.
 * @return the form, or NULL for none, and for a refusal.
 */
static const struct dj_desc_term*
d_internal_desc_form_said(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause,
    unsigned                         _moods,
    unsigned                         _gives,
    uint8_t*                         _gave
)
{
    // each saying of the moods that gives such
    for (size_t i = 0;
         ( (_clause != NULL) &&
           (i < _f->logic->said) );
         ++i)
    {
        const struct dj_internal_desc_saying* s     = &_f->logic->sayings[i];
        const struct dj_desc_term*            more  = NULL;
        const struct dj_desc_term*            first = NULL;
        struct dj_internal_desc_fit           m     = { 0 };
        size_t                                extra = 0u;
        size_t                                words = 0u;

        // of another mood, or of another use
        if ( ((s->mood & _moods) == 0u) ||
             ((s->gives & _gives) == 0u) )
        {
            continue;
        }

        m.f     = _f;
        m.kinds = s->kinds;
        m.act   = (s->gives == D_INTERNAL_DESC_GIVES_ACT);

        // not this one
        if (!d_internal_desc_fit_list(&m,
                                      s->pattern,
                                      _clause,
                                      &more,
                                      &extra))
        {
            continue;
        }

        // all but something more it says: the nearest such kept
        if (more != NULL)
        {
            if ( (s->gives != D_INTERNAL_DESC_GIVES_REFUSAL) &&
                 ( (_f->more == NULL) ||
                   (extra < _f->extra) ) )
            {
                _f->more  = more;
                _f->extra = extra;
            }

            continue;
        }

        // a refusal's: the words it has a slot for the only new ones
        if (s->gives == D_INTERNAL_DESC_GIVES_REFUSAL)
        {
            for (size_t k = 0; k < s->count; ++k)
            {
                words += (_f->logic->kinds[s->kinds[k]].klass ==
                          D_INTERNAL_DESC_KIND_WORD)
                             ? d_desc_internal_logic_unknown(m.bound[k],
                                                             &first)
                             : 0u;
            }

            // a word no lexicon has that no name of it is: not this one's
            if (d_desc_internal_logic_unknown(_clause,
                                              &first) != words)
            {
                continue;
            }

            _f->key = _f->logic->lines[s->line].name;

            return NULL;
        }

        // what it gives
        if (_gave != NULL)
        {
            *_gave = s->gives;
        }

        return d_internal_desc_form_filled(_f,
                                           s,
                                           _clause,
                                           &m);
    }

    return NULL;
}


//==============================================================================
// 5.  WHAT IS SAID ROUND A FACT
//==============================================================================

// dj_internal_desc_marks
//   struct: what a clause says besides its fact: that it is not so, when, how
// often and with what modal, in the order they are put round it, the innermost
// first; how many times; and within how long.
struct dj_internal_desc_marks
{
    const char*                round[6];  // the operators, the innermost first
    size_t                     count;     // how many
    const char*                modal;     // its modal, or NULL
    int                        negated;   // 1 for "not"
    const struct dj_desc_term* times;     // how many times, a number, or NULL
    const struct dj_desc_term* field;     // the field that says it, or NULL
    const struct dj_desc_term* within;    // (within N UNIT), or NULL
};

// D_INTERNAL_DESC_STRIP_*
//   constants: what is taken out of a clause before it is held to the sayings.

// D_INTERNAL_DESC_STRIP_IDLE
//   constant: the adverbs that say nothing more: now, still, also and their
// like.
#define D_INTERNAL_DESC_STRIP_IDLE    0x1u

// D_INTERNAL_DESC_STRIP_MARKS
//   constant: not, a tense, a modal, an aspect, how often.
#define D_INTERNAL_DESC_STRIP_MARKS   0x2u

// D_INTERNAL_DESC_STRIP_TIMES
//   constant: how many times.
#define D_INTERNAL_DESC_STRIP_TIMES   0x4u

// D_INTERNAL_DESC_STRIP_ME
//   constant: "to me" and "for me", after a command.
#define D_INTERNAL_DESC_STRIP_ME      0x8u

/**
 * @brief How many times a field says a thing is done: (times (num N)), (adv
 *        once) or (adv twice).
 *
 * @param[in,out] _session  the session.
 * @param[in]     _field    the field.
 * @return N, or NULL for a field that says none.
 */
static const struct dj_desc_term*
d_internal_desc_marks_times(
    struct dj_desc*            _session,
    const struct dj_desc_term* _field
)
{
    const char* tag  = d_internal_desc_form_tag(_session,
                                                _field);
    const char* word = d_internal_desc_form_name(_session,
                                                 d_desc_term_item(_field,
                                                                  1));

    // three times
    if (strcmp(tag,
               "times") == 0)
    {
        return d_desc_term_item(d_desc_term_item(_field,
                                                 1),
                                1);
    }

    // once, twice
    return ( (strcmp(tag,
                     "adv") == 0) &&
             ( (strcmp(word,
                       "once") == 0) ||
               (strcmp(word,
                       "twice") == 0) ) )
               ? d_desc_term_integer(_session,
                                     (word[0] == 'o') ? 1 : 2)
               : NULL;
}

/**
 * @brief Whether how many times a thing is told to be done is more than once,
 *        or not at all.
 *
 * @param[in] _times  how many, or NULL.
 * @return 1 when it is, else 0: once, or nothing said.
 */
static int
d_internal_desc_marks_many(
    const struct dj_desc_term* _times
)
{
    return ( (_times != NULL) &&
             ( (_times->kind != D_DESC_TERM_NUMBER)  ||
               (_times->number.digits != 1)          ||
               (_times->number.exponent != 0) ) ) ? 1 : 0;
}

/**
 * @brief Whether a field says nothing more of its fact: an adverb such as now
 *        and still, or to me and for me.
 *
 * @param[in] _session  the session.
 * @param[in] _field    the field.
 * @param[in] _what     what may be taken out, D_INTERNAL_DESC_STRIP_IDLE and
 *                      _ME among it.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_marks_idle(
    struct dj_desc*            _session,
    const struct dj_desc_term* _field,
    unsigned                   _what
)
{
    static const char* const   idle[] = { "now", "yet", "still", "already",
                                          "also", "too", NULL };
    const char*                tag    = d_internal_desc_form_tag(_session,
                                                                 _field);
    const struct dj_desc_term* word   = d_desc_term_item(_field,
                                                         1);

    // an adverb
    if (strcmp(tag,
               "adv") == 0)
    {
        return ( ((_what & D_INTERNAL_DESC_STRIP_IDLE) != 0u) &&
                 (d_internal_desc_form_among(d_internal_desc_form_name(_session,
                                                                       word),
                                             idle)) ) ? 1 : 0;
    }

    return ( ((_what & D_INTERNAL_DESC_STRIP_ME) != 0u)  &&
             ( (strcmp(tag,
                       "to") == 0) ||
               (strcmp(tag,
                       "for") == 0) )                    &&
             (d_desc_term_is(_session,
                             word,
                             "pronoun"))                 &&
             (strcmp(d_internal_desc_form_name(_session,
                                               d_desc_term_item(word,
                                                                1)),
                     "I") == 0) ) ? 1 : 0;
}

/**
 * @brief A field that is said round the fact, noted among a clause's marks.
 *
 * @param[in,out] _f      the forming.
 * @param[in]     _field  the field.
 * @param[in]     _what   what may be taken out, D_INTERNAL_DESC_STRIP_*.
 * @param[in,out] _marks  the marks.
 * @return 1 when it is taken out, else 0.
 */
static int
d_internal_desc_marks_take(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _field,
    unsigned                         _what,
    struct dj_internal_desc_marks*   _marks
)
{
    static const char* const   round[] = { "aspect", "tense", "freq", NULL };
    struct dj_desc*            session = _f->session;
    const char*                tag     = d_internal_desc_form_tag(session,
                                                                  _field);
    const struct dj_desc_term* word    = d_desc_term_item(_field,
                                                          1);
    const char*                name    = d_internal_desc_form_name(session,
                                                                   word);

    // one that says nothing more
    if (d_internal_desc_marks_idle(session,
                                   _field,
                                   _what))
    {
        return 1;
    }

    // how many times
    if ((_what & D_INTERNAL_DESC_STRIP_TIMES) != 0u)
    {
        const struct dj_desc_term* times = d_internal_desc_marks_times(session,
                                                                       _field);

        _marks->times = (times != NULL) ? times : _marks->times;
        _marks->field = (times != NULL) ? _field : _marks->field;

        return (times != NULL) ? 1 : 0;
    }

    // no more is asked for
    if ((_what & D_INTERNAL_DESC_STRIP_MARKS) == 0u)
    {
        return 0;
    }

    // not
    if (strcmp(tag,
               "not") == 0)
    {
        _marks->negated = 1;

        return 1;
    }

    // a modal
    if (strcmp(tag,
               "modal") == 0)
    {
        _marks->modal = name;

        return 1;
    }

    // within three turns, for a rule
    if ( (_f->ruling) &&
         (strcmp(tag,
                 "within") == 0) )
    {
        _marks->within = d_internal_desc_form_list(
            session,
            "within",
            d_desc_term_item(d_desc_term_part(session,
                                              word,
                                              "num"),
                             1),
            d_desc_term_item(word,
                             1));

        return (d_desc_term_part(session,
                                 word,
                                 "num") != NULL) ? 1 : 0;
    }

    // a tense, an aspect, how often
    if ( (_marks->count >= 6u) ||
         (!d_internal_desc_form_among(tag,
                                      round)) )
    {
        return 0;
    }

    _marks->round[_marks->count++] = name;

    return 1;
}

/**
 * @brief A clause without what is said round its fact.
 *
 * @param[in,out] _f       the forming.
 * @param[in]     _clause  the clause.
 * @param[in]     _what    what to take out, D_INTERNAL_DESC_STRIP_*.
 * @param[in,out] _marks   what was taken out.
 * @return the clause; itself where nothing was; NULL when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_form_strip(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause,
    unsigned                         _what,
    struct dj_internal_desc_marks*   _marks
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    size_t                     n = 0u;

    // too long: as it is
    if (_clause->count > D_INTERNAL_DESC_LOGIC_ITEMS)
    {
        return _clause;
    }

    // each item kept but those taken out
    for (size_t i = 0; i < _clause->count; ++i)
    {
        if ( (i < 2u) ||
             (!d_internal_desc_marks_take(_f,
                                          _clause->items[i],
                                          _what,
                                          _marks)) )
        {
            items[n++] = _clause->items[i];
        }
    }

    return (n == _clause->count) ? _clause
                                 : d_desc_term_list(_f->session,
                                                    items,
                                                    n);
}

/**
 * @brief Not a fact: the fact with "not" round it, or what it has round it.
 *
 * @param[in,out] _f     the forming.
 * @param[in]     _fact  the fact, or NULL.
 * @return the fact that it is not so; NULL for NULL.
 */
static const struct dj_desc_term*
d_internal_desc_form_not(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _fact
)
{
    return (_fact == NULL) ? NULL
        : d_desc_term_is(_f->session,
                         _fact,
                         "not") ? d_desc_term_item(_fact,
                                                   1)
        : d_internal_desc_form_list(_f->session,
                                    "not",
                                    _fact,
                                    NULL);
}

/**
 * @brief Whether a clause's "not" is inside its modal: one that says what must
 *        be, "must not".
 *
 * @param[in] _marks  the clause's marks.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_marks_inside(
    const struct dj_internal_desc_marks* _marks
)
{
    static const char* const musts[] = { "must", "shall", "should", "will",
                                         "would", NULL };

    return ( (_marks->modal != NULL) &&
             (d_internal_desc_form_among(_marks->modal,
                                         musts)) ) ? 1 : 0;
}

/**
 * @brief A fact with a clause's marks round it: an aspect, a tense and how
 *        often as they came, then a modal, and "not" outside it, but inside one
 *        that says what must be, "must not".
 *
 * @param[in,out] _f      the forming.
 * @param[in]     _fact   the fact, or NULL.
 * @param[in]     _marks  the marks.
 * @return the fact; NULL for NULL.
 */
static const struct dj_desc_term*
d_internal_desc_form_round(
    struct dj_internal_desc_forming*     _f,
    const struct dj_desc_term*           _fact,
    const struct dj_internal_desc_marks* _marks
)
{
    const int inside = d_internal_desc_marks_inside(_marks);

    // each operator, the innermost first
    for (size_t i = 0;
         ( (_fact != NULL) &&
           (i < _marks->count) );
         ++i)
    {
        _fact = d_internal_desc_form_list(_f->session,
                                          _marks->round[i],
                                          _fact,
                                          NULL);
    }

    // must not
    if ( (_marks->negated) &&
         (inside) )
    {
        _fact = d_internal_desc_form_not(_f,
                                         _fact);
    }

    // what may, can or must be
    if ( (_fact != NULL) &&
         (_marks->modal != NULL) )
    {
        _fact = d_internal_desc_form_list(_f->session,
                                          _marks->modal,
                                          _fact,
                                          NULL);
    }

    // is not, cannot
    return ( (_marks->negated) &&
             (!inside) ) ? d_internal_desc_form_not(_f,
                                                    _fact)
                         : _fact;
}

/**
 * @brief How many of a thing as a form says it: "a", "any" and "no", whose
 *        "not" is said outside, some, or in a rule a; "not every", every.
 *
 * @param[in] _tag   what the argument says, its head.
 * @param[in] _rule  1 in a rule.
 * @return the word, or NULL for one said as it is.
 */
static const char*
d_internal_desc_form_many(
    const char* _tag,
    int         _rule
)
{
    static const char* const some[] = { "a", "any", "no", NULL };

    return d_internal_desc_form_among(_tag,
                                      some) ? (_rule ? "a" : "some")
           : (strcmp(_tag,
                     "not-every") == 0)     ? "every"
                                            : NULL;
}

static const struct dj_desc_term*
d_internal_desc_form_normal(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _atom,
    int                              _act
);

/**
 * @brief A fact or action one of whose arguments is several things, as what is
 *        said of each: (or (NAME .. A ..) (NAME .. B ..)), or and.
 *
 * @param[in,out] _f      the forming.
 * @param[in]     _many   the several, (or A B ...) or (and A B ...).
 * @param[in]     _items  the fact's name and its arguments; the several one's
 *                        is written.
 * @param[in]     _count  how many they are.
 * @param[in]     _at     which of them is the several.
 * @param[in]     _act    1 for an action, else 0.
 * @return the form; NULL for a spent scratch.
 */
static const struct dj_desc_term*
d_internal_desc_form_shared(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _many,
    const struct dj_desc_term**      _items,
    size_t                           _count,
    size_t                           _at,
    int                              _act
)
{
    const struct dj_desc_term* each[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };

    // each of them, a fact of its own
    for (size_t k = 0;
         ( (k < _many->count) &&
           (k < D_INTERNAL_DESC_LOGIC_ITEMS) );
         ++k)
    {
        _items[_at] = _many->items[k];
        each[k]     = (k == 0u) ? _many->items[0]
            : d_internal_desc_form_normal(_f,
                                          d_desc_term_list(_f->session,
                                                           _items,
                                                           _count),
                                          _act);

        // no memory
        if (each[k] == NULL)
        {
            return NULL;
        }
    }

    return d_desc_term_list(_f->session,
                            each,
                            _many->count);
}

/**
 * @brief A form of one fact or action as the forms are: an argument that is no
 *        K, the fact not so of some K; one that is not every K, not so of every
 *        one; and one that is none of a value or of so many, (no 5), (no (rel
 *        >= 1)), not so of it, two of them so again; one of several, one of the
 *        facts, each of them; and "a K" and any K some K, but in a rule a K.
 *
 * @param[in,out] _f     the forming: whether its fact is made not so.
 * @param[in]     _atom  the fact or action, (NAME ARG ...), or NULL.
 * @param[in]     _act   1 for an action, whose several things are one doing.
 * @return the form; NULL for NULL, or a spent scratch.
 */
static const struct dj_desc_term*
d_internal_desc_form_normal(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _atom,
    int                              _act
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    const struct dj_desc_term* many  = NULL;
    size_t                     at    = 0u;
    int                        none  = 0;
    int                        twice = 0;

    // none, or not one that is held in a list
    if ( (_atom == NULL)                               ||
         (_atom->count > D_INTERNAL_DESC_LOGIC_ITEMS)  ||
         (d_desc_term_is(_f->session,
                         _atom,
                         "not")) )
    {
        return (d_desc_term_is(_f->session,
                               _atom,
                               "not"))
                   ? d_internal_desc_form_not(
                         _f,
                         d_internal_desc_form_normal(_f,
                                                     d_desc_term_item(_atom,
                                                                      1),
                                                     _act))
                   : _atom;
    }

    // each argument
    for (size_t i = 0; i < _atom->count; ++i)
    {
        const char*                tag  = d_internal_desc_form_tag(
                                              _f->session,
                                              _atom->items[i]);
        const struct dj_desc_term* what = d_desc_term_item(_atom->items[i],
                                                           1);
        const char*                said =
            (i > 0u) ? d_internal_desc_form_many(tag,
                                                 _f->ruling) : NULL;

        // "no", or "not every": its "not" is the fact's, and two are none
        if ( (said != NULL) &&
             (tag[0] == 'n') )
        {
            twice = (none != 0);
            none  = twice ? 0 : (said[0] == 'e') ? 2 : 1;
        }

        items[i] = (said == NULL)                         ? _atom->items[i]
                   : (what->kind != D_DESC_TERM_SYMBOL)   ? what
                       : d_internal_desc_form_list(
                             _f->session,
                             said,
                             what,
                             d_desc_term_item(_atom->items[i],
                                              2));

        // the first that is several, but an action's joined with and
        if ( (i > 0u)        &&
             (many == NULL)  &&
             ( (strcmp(tag,
                       "or") == 0) ||
               ( (!_act) &&
                 (strcmp(tag,
                         "and") == 0) ) ) )
        {
            many = _atom->items[i];
            at   = i;
        }
    }

    // each of several, a fact of its own
    _atom    = (many != NULL) ? d_internal_desc_form_shared(_f,
                                                            many,
                                                            items,
                                                            _atom->count,
                                                            at,
                                                            _act)
                              : d_desc_term_list(_f->session,
                                                 items,
                                                 _atom->count);
    _f->none = none ? none : twice ? 3 : _f->none;

    return ( (none) &&
             (_atom != NULL) ) ? d_internal_desc_form_not(_f,
                                                          _atom)
                               : _atom;
}

/**
 * @brief A clause's fact or action: as it is said, its idle adverbs aside; else
 *        with what is said round it apart.
 *
 * @param[in,out] _f       the forming.
 * @param[in]     _clause  the clause, or NULL.
 * @param[in]     _moods   the sayings' moods.
 * @param[in]     _gives   what they may give.
 * @param[out]    _gave    what the one it fits gives.
 * @param[out]    _marks   what is said round it; may be NULL, and the fact then
 *                         has it round it.
 * @return the form, or NULL for none.
 */
static const struct dj_desc_term*
d_internal_desc_form_clause(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause,
    unsigned                         _moods,
    unsigned                         _gives,
    uint8_t*                         _gave,
    struct dj_internal_desc_marks*   _marks
)
{
    struct dj_internal_desc_marks marks = { { NULL }, 0u, NULL, 0, NULL, NULL,
                                            NULL };
    const struct dj_desc_term*    plain = NULL;
    const struct dj_desc_term*    form  = NULL;

    // no clause
    if (!d_desc_term_is(_f->session,
                        _clause,
                        "clause"))
    {
        return NULL;
    }

    plain = d_internal_desc_form_strip(_f,
                                       _clause,
                                       D_INTERNAL_DESC_STRIP_IDLE,
                                       &marks);
    form  = d_internal_desc_form_said(_f,
                                      plain,
                                      _moods,
                                      _gives,
                                      _gave);

    // what is said round it apart: its "not" under what is said before it
    if ( (form == NULL) &&
         (plain != NULL) )
    {
        const struct dj_desc_term* bare = d_internal_desc_form_strip(
            _f,
            plain,
            D_INTERNAL_DESC_STRIP_MARKS,
            &marks);

        _f->negated = marks.negated;
        _f->must    = d_internal_desc_marks_inside(&marks);
        form        = (bare != plain) ? d_internal_desc_form_said(_f,
                                                                  bare,
                                                                  _moods,
                                                                  _gives,
                                                                  _gave)
                                      : NULL;
        _f->negated = 0;
        _f->must    = 0;
    }

    _f->none = 0;
    form     = d_internal_desc_form_normal(
        _f,
        form,
        ( (_gave != NULL) &&
          (*_gave == D_INTERNAL_DESC_GIVES_ACT) ));

    // told apart
    if (_marks != NULL)
    {
        *_marks = marks;

        return form;
    }

    // "not every cart must hold no boxes": some may, which is not said of what
    // must
    if ( (_f->none == 3) &&
         (marks.modal != NULL) )
    {
        return NULL;
    }

    // "not every cart must be", not so of what must be
    if ( (_f->none == 2) &&
         (d_internal_desc_marks_inside(&marks)) )
    {
        return d_internal_desc_form_not(
            _f,
            d_internal_desc_form_round(_f,
                                       d_internal_desc_form_not(_f,
                                                                form),
                                       &marks));
    }

    // "nobody drove it", not so of then, as "did not" says it
    if (d_desc_term_is(_f->session,
                       form,
                       "not"))
    {
        marks.negated = !marks.negated;
        form          = d_desc_term_item(form,
                                         1);
    }

    return d_internal_desc_form_round(_f,
                                      form,
                                      &marks);
}


//==============================================================================
// 6.  FACTS, ACTIONS AND RULES
//==============================================================================

/**
 * @brief "what size is the stack?", (clause be (subj (np size (det what)))
 *        (comp X)), as what the size of X is.
 *
 * @param[in,out] _f       the forming.
 * @param[in]     _clause  the clause.
 * @return the clause it is, or NULL for none such.
 */
static const struct dj_desc_term*
d_internal_desc_form_turned(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause
)
{
    static const char* const   whats[] = { "what", "which", NULL };
    struct dj_desc*            session = _f->session;
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    const struct dj_desc_term* np      = d_desc_term_item(
        d_desc_term_part(session,
                         _clause,
                         "subj"),
        1);
    const struct dj_desc_term* comp    = d_desc_term_part(session,
                                                          _clause,
                                                          "comp");
    const struct dj_desc_term* det     = d_desc_term_part(session,
                                                          np,
                                                          "det");

    // a value's noun asked what it is of a thing
    if ( (comp == NULL)                                  ||
         (!d_desc_term_is(session,
                          np,
                          "np"))                         ||
         (np->count != 3u)                               ||
         (np->items[1]->kind != D_DESC_TERM_SYMBOL)      ||
         (!d_internal_desc_form_among(
             d_internal_desc_form_name(session,
                                       d_desc_term_item(det,
                                                        1)),
             whats))                                     ||
         (_clause->count > D_INTERNAL_DESC_LOGIC_ITEMS)  ||
         (!d_internal_desc_fit_valued(_f->logic,
                                      np->items[1])) )
    {
        return NULL;
    }

    // the clause with its size of X its subject, and what asked
    for (size_t i = 0; i < _clause->count; ++i)
    {
        items[i] = _clause->items[i];

        // the subject
        if (d_desc_term_is(session,
                           items[i],
                           "subj"))
        {
            const struct dj_desc_term* parts[4] = { NULL };

            parts[0] = np->items[0];
            parts[1] = np->items[1];
            parts[2] = d_internal_desc_form_word(session,
                                                 "det",
                                                 "the");
            parts[3] = d_internal_desc_form_list(session,
                                                 "of",
                                                 d_desc_term_item(comp,
                                                                  1),
                                                 NULL);
            items[i] = d_internal_desc_form_list(session,
                                                 "subj",
                                                 d_desc_term_list(session,
                                                                  parts,
                                                                  4u),
                                                 NULL);
        }
        else if (items[i] == comp)
        {
            items[i] = d_internal_desc_form_list(
                session,
                "comp",
                d_internal_desc_form_word(session,
                                          "wh",
                                          "what"),
                NULL);
        }
    }

    return d_desc_term_list(session,
                            items,
                            _clause->count);
}

/**
 * @brief "5 is the top", (clause be (subj X) (comp (np V (det the)))), as the
 *        top is 5: one is the other, whichever is said first.
 *
 * @param[in,out] _f       the forming.
 * @param[in]     _clause  the clause.
 * @return the clause it is, or NULL for none such.
 */
static const struct dj_desc_term*
d_internal_desc_form_swapped(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause
)
{
    struct dj_desc*            session = _f->session;
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    const struct dj_desc_term* subj    = d_desc_term_part(session,
                                                          _clause,
                                                          "subj");
    const struct dj_desc_term* comp    = d_desc_term_part(session,
                                                          _clause,
                                                          "comp");
    const struct dj_desc_term* what    = d_desc_term_item(comp,
                                                          1);

    // a thing that is the one named
    if ( (subj == NULL)           ||
         (!d_desc_term_is(session,
                          what,
                          "np"))  ||
         (strcmp(d_internal_desc_form_name(
                     session,
                     d_desc_term_item(d_desc_term_part(session,
                                                       what,
                                                       "det"),
                                      1)),
                 "the") != 0)     ||
         (_clause->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return NULL;
    }

    // each item, the two in each other's place
    for (size_t i = 0; i < _clause->count; ++i)
    {
        items[i] = (_clause->items[i] == subj)
            ? d_internal_desc_form_list(session,
                                        "subj",
                                        what,
                                        NULL)
            : (_clause->items[i] == comp)
            ? d_internal_desc_form_list(session,
                                        "comp",
                                        d_desc_term_item(subj,
                                                         1),
                                        NULL)
            : _clause->items[i];
    }

    return d_desc_term_list(session,
                            items,
                            _clause->count);
}

/**
 * @brief A clause's fact, as it is said, or as what is the same to say: "what
 *        size is X?", what its size is; "5 is the top", the top is 5.
 *
 * @param[in,out] _f       the forming.
 * @param[in]     _clause  the clause.
 * @param[in]     _moods   the sayings' moods.
 * @param[in]     _gives   what they may give.
 * @return the fact, what is said round it round it; NULL for none declared.
 */
static const struct dj_desc_term*
d_internal_desc_form_same(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause,
    unsigned                         _moods,
    unsigned                         _gives
)
{
    const struct dj_desc_term* fact = NULL;

    // as it is said, then each way else
    for (int way = 0; ( (fact == NULL) && (way < 3) ); ++way)
    {
        uint8_t gave = 0u;

        fact = d_internal_desc_form_clause(
            _f,
            (way == 0)   ? _clause
            : (way == 1) ? d_internal_desc_form_turned(_f,
                                                       _clause)
                         : d_internal_desc_form_swapped(_f,
                                                        _clause),
            _moods,
            _gives,
            &gave,
            NULL);
    }

    return fact;
}

/*
d_internal_desc_form_fact
  A clause as a statement says it, what is said round the fact round it.
*/
static const struct dj_desc_term*
d_internal_desc_form_fact(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause
)
{
    return d_internal_desc_form_same(_f,
                                     _clause,
                                     D_INTERNAL_DESC_MOOD_STATEMENT,
                                     D_INTERNAL_DESC_GIVES_FACT);
}

/**
 * @brief Whether a clause is about one thing: "it", "the cart", a name, or a
 *        value.
 *
 * @param[in] _session  the session.
 * @param[in] _clause   the clause.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_form_single(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _clause
)
{
    const struct dj_desc_term* about = d_desc_term_item(
        d_desc_term_item(_clause,
                         d_desc_internal_logic_subject(_session,
                                                       _clause)),
        1);

    return ( (about != NULL) &&
             ( (!d_desc_term_is(_session,
                                about,
                                "np")) ||
               ( (d_desc_term_part(_session,
                                   about,
                                   "plural") == NULL) &&
                 (strcmp(d_internal_desc_form_name(
                             _session,
                             d_desc_term_item(d_desc_term_part(_session,
                                                               about,
                                                               "det"),
                                              1)),
                         "the") == 0) ) ) ) ? 1 : 0;
}

/**
 * @brief One of several that are said together: a number before so many of a
 *        thing, "3 or 4 boxes", as so many of it, and any other as it is.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _several  the several.
 * @param[in]     _at       which, from 1.
 * @return it.
 */
static const struct dj_desc_term*
d_internal_desc_form_counted(
    struct dj_desc*            _session,
    const struct dj_desc_term* _several,
    size_t                     _at
)
{
    const struct dj_desc_term* const one  = _several->items[_at];
    const struct dj_desc_term* const last =
        _several->items[_several->count - 1u];
    const struct dj_desc_term*       items[D_INTERNAL_DESC_LOGIC_ITEMS] =
        { NULL };

    // not a number, or before no so many
    if ( (one->kind != D_DESC_TERM_NUMBER)  ||
         (!d_desc_term_is(_session,
                          last,
                          "np"))            ||
         (d_desc_term_part(_session,
                           last,
                           "num") == NULL)  ||
         (last->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return one;
    }

    // the last, but that number
    for (size_t i = 0; i < last->count; ++i)
    {
        items[i] = d_desc_term_is(_session,
                                  last->items[i],
                                  "num")
                       ? d_internal_desc_form_list(_session,
                                                   "num",
                                                   one,
                                                   NULL)
                       : last->items[i];
    }

    return d_desc_term_list(_session,
                            items,
                            last->count);
}

/**
 * @brief A clause of one thing whose complement or object is several, as one of
 *        each: "it is full or open", (or (clause be ... (comp full)) (clause be
 *        ... (comp open))); "it is not full or open", not one of them.
 *
 * @note Of every cart, "full or open" is not that every one is full, or every
 *       one open: only what is said of one thing is parted so, or in a rule,
 *       which is of each alone.
 *
 * @param[in,out] _f       the forming.
 * @param[in]     _clause  the clause.
 * @return the clauses joined, or NULL for one with no such part, or of more.
 */
static const struct dj_desc_term*
d_internal_desc_form_parted(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause
)
{
    struct dj_desc*            session = _f->session;
    const char* const          part    =
        (d_desc_term_part(session,
                          _clause,
                          "comp") != NULL)                    ? "comp"
        : (strcmp(d_internal_desc_form_name(session,
                                            d_desc_term_item(_clause,
                                                             1)),
                  "exist") == 0)                              ? "subj"
                                                              : "obj";
    const struct dj_desc_term* several = d_desc_term_item(
        d_desc_term_part(session,
                         _clause,
                         part),
        1);
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    const struct dj_desc_term* parts[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    const struct dj_desc_term* joined  = NULL;
    const int                  none    = (d_desc_term_part(session,
                                                           _clause,
                                                           "not") != NULL);

    // not several, or too many, or not of one thing
    if ( ( (!d_desc_term_is(session,
                            several,
                            "or")) &&
           (!d_desc_term_is(session,
                            several,
                            "and")) )                    ||
         ( (!_f->ruling) &&
           (!d_internal_desc_form_single(session,
                                         _clause)) )     ||
         (several->count > D_INTERNAL_DESC_LOGIC_ITEMS)  ||
         (_clause->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return NULL;
    }

    items[0] = several->items[0];

    // each of them, in the clause in their place, "not" left out
    for (size_t i = 1; i < several->count; ++i)
    {
        size_t n = 0u;

        // each part of the clause
        for (size_t k = 0; k < _clause->count; ++k)
        {
            // the one that is several: this one
            if (d_desc_term_is(session,
                               _clause->items[k],
                               part))
            {
                parts[n++] = d_internal_desc_form_list(
                    session,
                    part,
                    d_internal_desc_form_counted(session,
                                                 several,
                                                 i),
                    NULL);
            }
            else if (!d_desc_term_is(session,
                                     _clause->items[k],
                                     "not"))
            {
                parts[n++] = _clause->items[k];
            }
        }

        items[i] = d_desc_term_list(session,
                                    parts,
                                    n);
    }

    joined = d_desc_term_list(session,
                              items,
                              several->count);

    return none ? d_internal_desc_form_list(session,
                                            "not",
                                            joined,
                                            NULL)
                : joined;
}

/**
 * @brief What a question asks, or a condition says: a clause's fact, or several
 *        joined.
 *
 * @param[in,out] _f     the forming.
 * @param[in]     _what  the question's clause, or clauses joined.
 * @return the fact asked, or NULL for none declared.
 */
static const struct dj_desc_term*
d_internal_desc_form_asked(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _what
)
{
    static const char* const   joined[] = { "and", "or", "but", NULL };
    const unsigned             moods    = D_INTERNAL_DESC_MOOD_STATEMENT |
                                          D_INTERNAL_DESC_MOOD_QUESTION;
    const unsigned             gives    = D_INTERNAL_DESC_GIVES_FACT |
                                          D_INTERNAL_DESC_GIVES_ASKED;
    const char*                tag      = d_internal_desc_form_tag(_f->session,
                                                                   _what);
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    const struct dj_desc_term* fact     = NULL;

    // a clause, or, a part of it several, one of each
    if (strcmp(tag,
               "clause") == 0)
    {
        fact = d_internal_desc_form_same(_f,
                                         _what,
                                         moods,
                                         gives);

        return (fact != NULL)
                   ? fact
                   : d_internal_desc_form_asked(
                         _f,
                         d_internal_desc_form_parted(_f,
                                                     _what));
    }

    // several of them, not so
    if (d_desc_term_is(_f->session,
                       _what,
                       "not"))
    {
        fact = d_internal_desc_form_asked(_f,
                                          d_desc_term_item(_what,
                                                           1));

        return (fact != NULL) ? d_internal_desc_form_not(_f,
                                                         fact)
                              : NULL;
    }

    // several, joined
    if ( (!d_internal_desc_form_among(tag,
                                      joined)) ||
         (_what->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return NULL;
    }

    // "but" as "and": both are so
    items[0] = d_desc_term_symbol(_f->session,
                                  (tag[0] == 'o') ? "or" : "and");

    // each of them
    for (size_t i = 1; i < _what->count; ++i)
    {
        items[i] = d_internal_desc_form_asked(_f,
                                              _what->items[i]);

        // one that asks nothing of the domain
        if (items[i] == NULL)
        {
            return NULL;
        }
    }

    return d_desc_term_list(_f->session,
                            items,
                            _what->count);
}

/**
 * @brief A command to tell, show, give, get or find the one who asks a thing,
 *        as what the thing is: "tell me the size", (clause be (subj X) (comp
 *        (wh what))) (DS97 A, DS117 A).
 *
 * @param[in,out] _f       the forming.
 * @param[in]     _clause  the command's clause, "to me" taken out.
 * @return the question's clause, or NULL for no such command.
 */
static const struct dj_desc_term*
d_internal_desc_form_told(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause
)
{
    static const char* const   tells[] = { "tell", "show", "give", "get",
                                           "find", NULL };
    struct dj_desc*            session = _f->session;
    const struct dj_desc_term* obj     = d_desc_term_item(_clause,
                                                          2);
    const struct dj_desc_term* items[4] = { NULL };

    // such a verb, and its object alone
    if ( (_clause == NULL)         ||
         (_clause->count != 3u)    ||
         (!d_desc_term_is(session,
                          obj,
                          "obj"))  ||
         (!d_internal_desc_form_among(
             d_internal_desc_form_name(session,
                                       _clause->items[1]),
             tells)) )
    {
        return NULL;
    }

    items[0] = _clause->items[0];
    items[1] = d_desc_term_symbol(session,
                                  "be");
    items[2] = d_internal_desc_form_list(session,
                                         "subj",
                                         d_desc_term_item(obj,
                                                          1),
                                         NULL);
    items[3] = d_internal_desc_form_list(session,
                                         "comp",
                                         d_internal_desc_form_word(session,
                                                                   "wh",
                                                                   "what"),
                                         NULL);

    return d_desc_term_list(session,
                            items,
                            4u);
}

/**
 * @brief Whether an action may be done several times: one its declarations do
 *        not say is done once, and nothing that asks.
 *
 * @param[in] _f     the forming.
 * @param[in] _form  the action, or what is asked.
 * @param[in] _gave  what it is, D_INTERNAL_DESC_GIVES_*.
 * @return 1 when it may, else 0.
 */
static int
d_internal_desc_form_again(
    const struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*             _form,
    uint8_t                                _gave
)
{
    const char* name = d_internal_desc_form_tag(_f->session,
                                                _form);

    // the action, by its name
    for (size_t i = 0;
         ( (_gave == D_INTERNAL_DESC_GIVES_ACT) &&
           (i < _f->logic->atom_count) );
         ++i)
    {
        if (strcmp(_f->logic->atoms[i].name,
                   name) == 0)
        {
            return (_f->logic->atoms[i].once == 0u) ? 1 : 0;
        }
    }

    return 0;
}

/**
 * @brief What a command that fits a template tells: its action, (times N A)
 *        where it is done more than once; or, for one that asks, (question P).
 *
 * @param[in,out] _f      the forming.
 * @param[in]     _form   the template's form, filled; NULL for none.
 * @param[in]     _gave   what it is, D_INTERNAL_DESC_GIVES_*.
 * @param[in]     _times  how many times it is told to be done, or NULL.
 * @return the action or the question, or NULL.
 */
static const struct dj_desc_term*
d_internal_desc_form_done(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _form,
    uint8_t                          _gave,
    const struct dj_desc_term*       _times
)
{
    const struct dj_desc_term* form = d_internal_desc_form_normal(
        _f,
        _form,
        (_gave == D_INTERNAL_DESC_GIVES_ACT));

    // none
    if (form == NULL)
    {
        return NULL;
    }

    // what it asks
    if (_gave == D_INTERNAL_DESC_GIVES_ASKED)
    {
        return d_internal_desc_form_list(_f->session,
                                         "question",
                                         form,
                                         NULL);
    }

    // an action, more than once
    return d_internal_desc_marks_many(_times)
               ? d_internal_desc_form_list(_f->session,
                                           "times",
                                           _times,
                                           form)
               : form;
}

/**
 * @brief What a command's clause tells: an action, how many times where it
 *        says; or, for one that asks, (question P). It is tried as it is said,
 *        then without "to me", then as a thing to tell.
 *
 * @note One told how many times that is done once is not formed, and the word
 *       that says so is what it says more (d_internal_desc_form_one).
 *
 * @param[in,out] _f       the forming.
 * @param[in]     _clause  the command's clause.
 * @param[out]    _asks    1 where it asks what a thing is, formed or not.
 * @return the action or the question, or NULL for none declared.
 */
static const struct dj_desc_term*
d_internal_desc_form_act(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause,
    int*                             _asks
)
{
    const unsigned                gives = D_INTERNAL_DESC_GIVES_ACT |
                                          D_INTERNAL_DESC_GIVES_ASKED;
    struct dj_internal_desc_marks marks = { { NULL }, 0u, NULL, 0, NULL, NULL,
                                            NULL };
    const struct dj_desc_term*    form  = NULL;
    const struct dj_desc_term*    plain = d_internal_desc_form_strip(
        _f,
        _clause,
        D_INTERNAL_DESC_STRIP_IDLE,
        &marks);
    const struct dj_desc_term*    said  = NULL;
    uint8_t                       gave  = 0u;

    // as it is said; without how many times; and each without "to me"
    for (int me = 0;
         ( (form == NULL)   &&
           (plain != NULL)  &&
           (me < 2) );
         ++me)
    {
        said = plain;
        form = d_internal_desc_form_said(_f,
                                         said,
                                         D_INTERNAL_DESC_MOOD_COMMAND,
                                         gives,
                                         &gave);

        // how many times apart
        if (form == NULL)
        {
            said = d_internal_desc_form_strip(_f,
                                              plain,
                                              D_INTERNAL_DESC_STRIP_TIMES,
                                              &marks);
            form = (said != plain)
                ? d_internal_desc_form_said(_f,
                                            said,
                                            D_INTERNAL_DESC_MOOD_COMMAND,
                                            gives,
                                            &gave)
                : NULL;

            // more than once, where it is done once: not formed
            if ( (form != NULL)                             &&
                 (d_internal_desc_marks_many(marks.times))  &&
                 (!d_internal_desc_form_again(_f,
                                              form,
                                              gave)) )
            {
                _f->more = marks.field;

                return NULL;
            }
        }

        // "to me" taken out for the next
        said  = plain;
        plain = ( (form == NULL) &&
                  (me == 0) )
            ? d_internal_desc_form_strip(_f,
                                         plain,
                                         D_INTERNAL_DESC_STRIP_ME,
                                         &marks)
            : plain;

        // nothing taken out: nothing else to try
        if ( (form == NULL)  &&
             (me == 0)       &&
             (plain == said) )
        {
            break;
        }
    }

    // a thing to tell, show or give
    if ( (form == NULL) &&
         (plain != NULL) )
    {
        said = d_internal_desc_form_told(_f,
                                         plain);
        *_asks = (said != NULL);
        form   = (said != NULL) ? d_internal_desc_form_asked(_f,
                                                             said)
                                : NULL;

        return (form != NULL) ? d_internal_desc_form_list(_f->session,
                                                          "question",
                                                          form,
                                                          NULL)
                              : NULL;
    }

    return d_internal_desc_form_done(_f,
                                     form,
                                     gave,
                                     marks.times);
}

/**
 * @brief What a modal, and "not", say must be: must, must-not, may or cannot. A
 *        rule holds at all times: "must always" is must, and "must never" must
 *        not.
 *
 * @param[in] _marks  the clause's marks.
 * @return the word; or NULL for another modal, or none, or another time.
 */
static const char*
d_internal_desc_rule_force(
    const struct dj_internal_desc_marks* _marks
)
{
    static const char* const musts[] = { "must", "shall", NULL };
    static const char* const mays[]  = { "may", "can", NULL };
    static const char* const times[] = { "always", "ever", "never", NULL };
    int                      none    = _marks->negated;

    // each time and tense said
    for (size_t i = 0; i < _marks->count; ++i)
    {
        const int never = (strcmp(_marks->round[i],
                                  "never") == 0);

        // another than all of them, or none
        if (!d_internal_desc_form_among(_marks->round[i],
                                        times))
        {
            return NULL;
        }

        none = never ? !none : none;
    }

    // no modal
    if (_marks->modal == NULL)
    {
        return NULL;
    }

    return d_internal_desc_form_among(_marks->modal,
                                      musts)
               ? (none ? "must-not" : "must")
           : d_internal_desc_form_among(_marks->modal,
                                        mays)
               ? (none ? "cannot" : "may")
               : NULL;
}

/**
 * @brief What a rule is of, where its fact's subject is no slot, "the top must
 *        be 5": the first thing the fact is of, or, for a fact of none, "the
 *        gate must be open", the domain's own.
 *
 * @param[in,out] _f     the forming.
 * @param[in]     _fact  the fact.
 * @return (the K), or NULL for a domain with nothing of its own.
 */
static const struct dj_desc_term*
d_internal_desc_rule_of(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _fact
)
{
    const struct dj_desc_term* first = d_desc_term_item(_fact,
                                                        1);

    // the first it is of
    if (d_desc_term_is(_f->session,
                       first,
                       "the"))
    {
        return first;
    }

    // the domain's own
    for (size_t i = 0;
         ( (first == NULL) &&
           (i < _f->logic->kind_count) );
         ++i)
    {
        if (_f->logic->kinds[i].klass == D_INTERNAL_DESC_KIND_OWN)
        {
            return d_internal_desc_form_word(_f->session,
                                             "the",
                                             _f->logic->kinds[i].name);
        }
    }

    return NULL;
}

/**
 * @brief What a rule that says it of no K says of each: "no cart may", each
 *        cannot, and "no cart must", each must not; or, of not every K, of
 *        some: "not every cart may", some cannot, and "not every cart cannot",
 *        some may.
 *
 * @param[in] _force  the force said.
 * @param[in] _every  1 for not every K, 0 for no K.
 * @return the force, or NULL for what no rule says, "not every cart must".
 */
static const char*
d_internal_desc_rule_none(
    const char* _force,
    int         _every
)
{
    return (strcmp(_force,
                   "may") == 0)      ? "cannot"
           : (strcmp(_force,
                     "must") == 0)   ? (_every ? NULL : "must-not")
           : ( (_every) ||
               (strcmp(_force,
                       "cannot") == 0) ) ? "may"
                                         : "must";
}

/**
 * @brief The force of a rule whose fact is not so, for the fact that is: what
 *        must be so not so must not be, and what must not or cannot, must;
 *        "may hold no box", cannot hold one, but what may be not so, "may be
 *        empty", may.
 *
 * @param[in] _force  the force.
 * @param[in] _none   1 where a "no" makes the fact not so.
 * @return the force, or NULL where it stays of the fact not so.
 */
static const char*
d_internal_desc_rule_turned(
    const char* _force,
    int         _none
)
{
    return (strcmp(_force,
                   "must") == 0)  ? "must-not"
           : (strcmp(_force,
                     "may") != 0) ? "must"
           : _none                ? "cannot"
                                  : NULL;
}

/**
 * @brief A fact that may be so of so many at most, as the one that cannot be so
 *        of more: "may hold at most 5 boxes", "cannot hold more than 5", which
 *        is what a rule that says how many there may be means.
 *
 * @param[in,out] _f     the forming.
 * @param[in]     _fact  the fact.
 * @return the fact of more, or NULL for one that is not of so many at most.
 */
static const struct dj_desc_term*
d_internal_desc_rule_most(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _fact
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    const struct dj_desc_term* more[3] = { NULL };
    int                        most = 0;

    // too long
    if (_fact->count > D_INTERNAL_DESC_LOGIC_ITEMS)
    {
        return NULL;
    }

    // each argument, for one at most, or fewer than, so many
    for (size_t i = 0; i < _fact->count; ++i)
    {
        const char* how = d_desc_term_is(_f->session,
                                         _fact->items[i],
                                         "rel")
            ? d_internal_desc_form_name(_f->session,
                                        d_desc_term_item(_fact->items[i],
                                                         1)) : "";

        items[i] = _fact->items[i];

        // more than it, or at least it
        if (how[0] == '<')
        {
            more[0]  = _fact->items[i]->items[0];
            more[1]  = d_desc_term_symbol(_f->session,
                                          (how[1] == '=') ? ">" : ">=");
            more[2]  = d_desc_term_item(_fact->items[i],
                                        2);
            items[i] = d_desc_term_list(_f->session,
                                        more,
                                        3u);
            most     = 1;
        }
    }

    return most ? d_desc_term_list(_f->session,
                                   items,
                                   _fact->count) : NULL;
}

/**
 * @brief What a rule's clause says of what it is of: a fact or an action; or, a
 *        part of it several, "must be full or open", one for each of them.
 *
 * @param[in,out] _f       the forming; its subject is the rule's then.
 * @param[in]     _clause  the clause.
 * @param[out]    _marks   what is said round it.
 * @return the form, or NULL for none.
 */
static const struct dj_desc_term*
d_internal_desc_form_ruled(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause,
    struct dj_internal_desc_marks*   _marks
)
{
    const unsigned             gives   = D_INTERNAL_DESC_GIVES_FACT |
                                         D_INTERNAL_DESC_GIVES_ACT;
    const struct dj_desc_term* several = NULL;
    const struct dj_desc_term* about   = NULL;
    const struct dj_desc_term* fact    = NULL;
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    uint8_t                    gave    = 0u;
    size_t                     i       = 1u;
    int                        none    = 0;

    _f->ruling  = 1;
    _f->subject = NULL;
    fact        = d_internal_desc_form_clause(_f,
                                              _clause,
                                              D_INTERNAL_DESC_MOOD_STATEMENT,
                                              gives,
                                              &gave,
                                              _marks);
    about       = (_f->subject != NULL) ? _f->subject
        : d_internal_desc_rule_of(_f,
                                  fact);

    // a part of it several, and whether it is none of them
    several = (fact == NULL) ? d_internal_desc_form_parted(_f,
                                                           _clause) : NULL;
    none    = d_desc_term_is(_f->session,
                             several,
                             "not");
    several = none ? d_desc_term_item(several,
                                      1) : several;

    // each of them, of what the first is of
    while ( (several != NULL) &&
            (i < several->count) )
    {
        _f->subject = NULL;
        items[i]    = d_internal_desc_form_clause(
            _f,
            several->items[i],
            D_INTERNAL_DESC_MOOD_STATEMENT,
            gives,
            &gave,
            _marks);
        _f->subject = (_f->subject != NULL) ? _f->subject
            : d_internal_desc_rule_of(_f,
                                      items[i]);
        about       = (i == 1u) ? _f->subject : about;
        several     = ( (items[i] != NULL) &&
                        (d_desc_term_equal(_f->subject,
                                           about)) ) ? several : NULL;
        ++i;
    }

    _f->ruling  = 0;
    _f->subject = about;

    // one form of them all
    if (several != NULL)
    {
        items[0]        = several->items[0];
        fact            = d_desc_term_list(_f->session,
                                           items,
                                           several->count);
        _marks->negated = none;
    }

    return fact;
}

/**
 * @brief A clause as a rule, (rule Q FORCE P) (DS101 A): Q its subject, "a K",
 *        "Ks", "any K", "the Ks", "each K" and "every K" each K; P the fact or
 *        action of it, about (the K); "no K" and "not every K" as
 *        d_internal_desc_rule_none has them, a fact not so as
 *        d_internal_desc_rule_turned does, and one that may be of so many at
 *        most as d_internal_desc_rule_most.
 *
 * @param[in,out] _f       the forming.
 * @param[in]     _clause  the clause.
 * @return the rule, or NULL for a clause with no such modal, or no fact or
 *         action declared.
 */
static const struct dj_desc_term*
d_internal_desc_form_rule(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause
)
{
    static const char* const      eaches[] = { "a", "every", "any", "no",
                                               NULL };
    static const char* const      both[]   = { "and", "or", NULL };
    struct dj_internal_desc_marks marks = { { NULL }, 0u, NULL, 0, NULL, NULL,
                                            NULL };
    const struct dj_desc_term*    items[5] = { NULL };
    const struct dj_desc_term*    fact  = d_internal_desc_form_ruled(_f,
                                                                     _clause,
                                                                     &marks);
    const char*                   force = d_internal_desc_rule_force(&marks);
    const char*                   tag   = NULL;
    int                           some  = 0;

    // no rule: no fact, no subject, no modal it says it with, or a time
    if ( (fact == NULL)         ||
         (_f->subject == NULL)  ||
         (force == NULL) )
    {
        _f->subject = NULL;

        return NULL;
    }

    tag = d_internal_desc_form_tag(_f->session,
                                   _f->subject);

    // of several things, which have a rule each
    if (d_internal_desc_form_among(tag,
                                   both))
    {
        return NULL;
    }

    some  = (strcmp(tag,
                    "not-every") == 0);
    force = ( (some) ||
              (strcmp(tag,
                      "no") == 0) ) ? d_internal_desc_rule_none(force,
                                                                some)
                                    : force;

    // not every K must: no rule's force
    if (force == NULL)
    {
        return NULL;
    }

    // a fact that is not so
    if (d_desc_term_is(_f->session,
                       fact,
                       "not"))
    {
        const char* const turned = d_internal_desc_rule_turned(force,
                                                               _f->none);

        fact  = (turned != NULL) ? d_desc_term_item(fact,
                                                    1) : fact;
        force = (turned != NULL) ? turned : force;
    }

    // so many at most
    if (strcmp(force,
               "may") == 0)
    {
        const struct dj_desc_term* const more = d_internal_desc_rule_most(_f,
                                                                          fact);

        fact  = (more != NULL) ? more : fact;
        force = (more != NULL) ? "cannot" : force;
    }

    items[0] = d_desc_term_symbol(_f->session,
                                  "rule");
    items[1] = ( (some) ||
                 (d_internal_desc_form_among(tag,
                                             eaches)) )
        ? d_internal_desc_form_list(_f->session,
                                    some ? "some" : "each",
                                    d_desc_term_item(_f->subject,
                                                     1),
                                    d_desc_term_item(_f->subject,
                                                     2))
        : _f->subject;
    items[2] = d_desc_term_symbol(_f->session,
                                  force);
    items[3] = fact;
    items[4] = marks.within;

    return d_desc_term_list(_f->session,
                            items,
                            (marks.within != NULL) ? 5u : 4u);
}

/**
 * @brief Whether a clause says a rule: one, or one of several things, "carts
 *        and drivers must", which is not said as one.
 *
 * @param[in,out] _f       the forming.
 * @param[in]     _clause  the clause.
 * @param[out]    _form    the rule, or NULL.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_form_rules(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause,
    const struct dj_desc_term**      _form
)
{
    *_form = d_internal_desc_form_rule(_f,
                                       _clause);

    return ( (*_form != NULL)         ||
             (d_desc_term_is(_f->session,
                             _f->subject,
                             "and"))  ||
             (d_desc_term_is(_f->session,
                             _f->subject,
                             "or")) ) ? 1 : 0;
}

/**
 * @brief The kind a rule's subject is of, which "it" is in the rule's
 *        conditions.
 *
 * @param[in] _f  the forming: its subject.
 * @return its place and one, or 0 for a subject of none.
 */
static size_t
d_internal_desc_form_whose(
    const struct dj_internal_desc_forming* _f
)
{
    const size_t place = d_desc_internal_logic_named(
        _f->logic,
        d_internal_desc_form_name(_f->session,
                                  d_desc_term_item(_f->subject,
                                                   1)));

    return (place < _f->logic->kind_count) ? place + 1u : 0u;
}

/**
 * @brief The kind of what a condition is about, which "it" is after it: "if a
 *        cart is full, a driver must park it".
 *
 * @param[in] _f     the forming.
 * @param[in] _cond  the condition.
 * @return its place and one, or 0 for what is of no kind.
 */
static size_t
d_internal_desc_form_named(
    const struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*             _cond
)
{
    const struct dj_desc_term* np = d_desc_term_is(_f->session,
                                                   _cond,
                                                   "clause")
        ? d_desc_term_item(d_desc_term_item(_cond,
                                            d_desc_internal_logic_subject(
                                                _f->session,
                                                _cond)),
                           1)
        : NULL;
    size_t                     k  = d_desc_term_is(_f->session,
                                                   np,
                                                   "np")
                                        ? 0u : _f->logic->kind_count;

    // each kind, for one of its noun
    while ( (k < _f->logic->kind_count) &&
            (!d_internal_desc_kind_noun(&_f->logic->kinds[k],
                                        d_desc_term_item(np,
                                                         1))) )
    {
        ++k;
    }

    return (k < _f->logic->kind_count) ? k + 1u : 0u;
}

/**
 * @brief A clause about another thing: its subject, or what is done to, that.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _clause   the clause.
 * @param[in]     _at       where what it is about is said.
 * @param[in]     _about    the other thing.
 * @return the clause.
 */
static const struct dj_desc_term*
d_internal_desc_form_about(
    struct dj_desc*            _session,
    const struct dj_desc_term* _clause,
    size_t                     _at,
    const struct dj_desc_term* _about
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };

    // each part, but that one
    for (size_t i = 0; i < _clause->count; ++i)
    {
        items[i] = (i == _at)
            ? d_internal_desc_form_list(_session,
                                        d_internal_desc_form_tag(
                                            _session,
                                            _clause->items[i]),
                                        _about,
                                        NULL)
            : _clause->items[i];
    }

    return d_desc_term_list(_session,
                            items,
                            _clause->count);
}

/**
 * @brief A rule of what its condition names, "if a cart is full, it must be
 *        parked", "... the cart must be parked", as the rule of each such, "if
 *        it is full, every cart must be parked".
 *
 * @param[in,out] _f     the forming.
 * @param[in]     _what  the rule and its condition, (TAG CONDITION RULE).
 * @return the two said so, or NULL where the rule is not of what the condition
 *         names.
 */
static const struct dj_desc_term*
d_internal_desc_form_linked(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _what
)
{
    static const char* const   under[] = { "if", "when", "whenever", "unless",
                                           NULL };
    struct dj_desc*            session = _f->session;
    const struct dj_desc_term* cond    = _what->items[1];
    const struct dj_desc_term* rule    = _what->items[2];
    const size_t               i       = d_desc_term_is(session,
                                                        cond,
                                                        "clause")
        ? d_desc_internal_logic_subject(session,
                                        cond) : 0u;
    const size_t               j       = d_desc_term_is(session,
                                                        rule,
                                                        "clause")
        ? d_desc_internal_logic_subject(session,
                                        rule) : 0u;
    const struct dj_desc_term* named   = d_desc_term_item(
        d_desc_term_item(cond,
                         i),
        1);
    const struct dj_desc_term* about   = d_desc_term_item(
        d_desc_term_item(rule,
                         j),
        1);
    const struct dj_desc_term* det     = d_internal_desc_form_word(session,
                                                                   "det",
                                                                   "a");
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };

    // a cart in the condition, and it, or the cart, in the rule
    if ( (i == 0u)                                     ||
         (j == 0u)                                     ||
         (!d_internal_desc_form_among(
             d_internal_desc_form_tag(session,
                                      _what),
             under))                                   ||
         (!d_desc_term_equal(d_desc_term_part(session,
                                              named,
                                              "det"),
                             det))                     ||
         (named->count > D_INTERNAL_DESC_LOGIC_ITEMS)  ||
         (cond->count > D_INTERNAL_DESC_LOGIC_ITEMS)   ||
         (rule->count > D_INTERNAL_DESC_LOGIC_ITEMS)   ||
         ( (!d_desc_term_equal(about,
                               d_internal_desc_form_word(session,
                                                         "pronoun",
                                                         "it"))) &&
           ( (!d_desc_term_is(session,
                              about,
                              "np"))                ||
             (about->count != 3u)                   ||
             (!d_desc_term_equal(about->items[1],
                                 named->items[1]))  ||
             (!d_desc_term_equal(about->items[2],
                                 d_internal_desc_form_word(session,
                                                           "det",
                                                           "the"))) ) ) )
    {
        return NULL;
    }

    // every such cart
    for (size_t k = 0; k < named->count; ++k)
    {
        items[k] = d_desc_term_equal(named->items[k],
                                     det)
                       ? d_internal_desc_form_word(session,
                                                   "det",
                                                   "every")
                       : named->items[k];
    }

    return d_internal_desc_form_list(
        session,
        d_internal_desc_form_tag(session,
                                 _what),
        d_internal_desc_form_about(session,
                                   cond,
                                   i,
                                   d_internal_desc_form_word(session,
                                                             "pronoun",
                                                             "it")),
        d_internal_desc_form_about(session,
                                   rule,
                                   j,
                                   d_desc_term_list(session,
                                                    items,
                                                    named->count)));
}

/**
 * @brief What a statement says with nothing it is said under: a fact, or
 *        several of one thing; a rule, but in a condition; or facts joined.
 *        Rules are said each alone.
 *
 * @param[in,out] _f     the forming.
 * @param[in]     _what  the statement's clause, or what joins several.
 * @param[out]    _rule  1 for a rule, or for more than one.
 * @return the fact or the rule, or NULL for none declared, or rules joined.
 */
static const struct dj_desc_term*
d_internal_desc_form_plainly(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _what,
    int*                             _rule
)
{
    const struct dj_desc_term* form = NULL;

    *_rule = 0;

    // facts joined, until one is a rule
    if (!d_desc_term_is(_f->session,
                        _what,
                        "clause"))
    {
        // each of them
        for (size_t i = 1; ( (!*_rule) && (i < _what->count) ); ++i)
        {
            *_rule = d_internal_desc_form_rules(_f,
                                                _what->items[i],
                                                &form);
        }

        return *_rule ? NULL : d_internal_desc_form_asked(_f,
                                                          _what);
    }

    *_rule = _f->given ? 0 : d_internal_desc_form_rules(_f,
                                                        _what,
                                                        &form);
    form   = (*_rule) ? form
                      : d_internal_desc_form_fact(_f,
                                                  _what);

    return ( (*_rule) ||
             (form != NULL) ) ? form
        : d_internal_desc_form_asked(_f,
                                     d_internal_desc_form_parted(_f,
                                                                 _what));
}

/**
 * @brief What a statement says: a fact; a rule; facts joined; or one said under
 *        another, a rule's condition after it, a fact's round it.
 *
 * @param[in,out] _f     the forming.
 * @param[in]     _what  the statement's clause, or what wraps it.
 * @param[out]    _rule  1 for a rule.
 * @return the fact or the rule, or NULL for none declared.
 */
static const struct dj_desc_term*
d_internal_desc_form_stated(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _what,
    int*                             _rule
)
{
    static const char* const   under[] = { "if", "when", "whenever", "unless",
                                           "after", NULL };
    struct dj_desc*            session = _f->session;
    const char*                tag     = d_internal_desc_form_tag(session,
                                                                  _what);
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    const struct dj_desc_term* form    = NULL;
    const struct dj_desc_term* given   = NULL;
    const size_t               it      = _f->it;
    uint8_t                    gave    = 0u;

    *_rule = 0;

    // not one said under another
    if ( (!d_internal_desc_form_among(tag,
                                      under)) ||
         (_what->count != 3u) )
    {
        return d_internal_desc_form_plainly(_f,
                                            _what,
                                            _rule);
    }

    // a rule of what its condition names: the rule of each
    given = d_internal_desc_form_linked(_f,
                                        _what);
    form  = (given != NULL) ? d_internal_desc_form_stated(_f,
                                                          given,
                                                          _rule)
                            : NULL;

    // one it is
    if (*_rule)
    {
        return form;
    }

    // what is said, in which "it" is what the condition is about; then what it
    // is said under, a fact, or, after, what is done, in which "it" is what a
    // rule is of
    _f->it = d_internal_desc_form_named(_f,
                                        _what->items[1]);
    form   = d_internal_desc_form_stated(_f,
                                         _what->items[2],
                                         _rule);
    _f->it = (*_rule) ? d_internal_desc_form_whose(_f) : it;
    given  = (tag[0] == 'a')
        ? d_internal_desc_form_clause(_f,
                                      _what->items[1],
                                      D_INTERNAL_DESC_MOOD_STATEMENT,
                                      D_INTERNAL_DESC_GIVES_ACT |
                                          D_INTERNAL_DESC_GIVES_FACT,
                                      &gave,
                                      NULL)
        : d_internal_desc_form_asked(_f,
                                     _what->items[1]);
    _f->it = it;

    // either not declared, or a rule too long
    if ( (given == NULL)  ||
         (form == NULL)   ||
         (form->count + 1u > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return NULL;
    }

    // "if" and "whenever" as "when": what is so is so each time
    given = d_internal_desc_form_list(session,
                                      ( (tag[0] == 'i') ||
                                        (tag[0] == 'w') ) ? "when" : tag,
                                      given,
                                      (*_rule) ? NULL : form);

    // a fact said under another
    if (!*_rule)
    {
        return given;
    }

    // a rule, and its condition
    for (size_t i = 0; i < form->count; ++i)
    {
        items[i] = form->items[i];
    }

    items[form->count] = given;

    return d_desc_term_list(session,
                            items,
                            (size_t)form->count + 1u);
}

/*
d_desc_internal_logic_defined
  A define line's sentence as its form: a statement's fact, a question's, or a
command's action or what it asks.
*/
const struct dj_desc_term*
d_desc_internal_logic_defined(
    struct dj_desc*            _session,
    struct dj_desc_logic*      _logic,
    const struct dj_desc_term* _plain,
    uint8_t*                   _gives
)
{
    struct dj_internal_desc_forming f    = { NULL, NULL, NULL, 0u, 0, 0, 0, 0,
                                             0, 0, NULL, 0u, NULL };
    const struct dj_desc_term*      what = d_desc_term_item(_plain,
                                                            1);
    const struct dj_desc_term*      form = NULL;
    int                             asks = 0;

    f.session = _session;
    f.logic   = _logic;

    // a statement's, or a question's
    if (!d_desc_term_is(_session,
                        _plain,
                        "command"))
    {
        *_gives = d_desc_term_is(_session,
                                 _plain,
                                 "question") ? D_INTERNAL_DESC_GIVES_ASKED
                                             : D_INTERNAL_DESC_GIVES_FACT;

        return d_internal_desc_form_asked(&f,
                                          what);
    }

    // a command's
    form    = d_desc_term_is(_session,
                             what,
                             "clause") ? d_internal_desc_form_act(&f,
                                                                  what,
                                                                  &asks)
                                       : NULL;
    *_gives = D_INTERNAL_DESC_GIVES_ACT;

    // one that asks: what it asks
    if (d_desc_term_is(_session,
                       form,
                       "question"))
    {
        *_gives = D_INTERNAL_DESC_GIVES_ASKED;

        return d_desc_term_item(form,
                                1);
    }

    return form;
}


//==============================================================================
// 7.  REFUSALS
//==============================================================================

/**
 * @brief A refusal: the part refused, and why: a term said first, then a
 *        message, its %s a word.
 *
 * @param[in,out] _session  the session.
 * @param[out]    _reply    the refusal; NULL for one not asked for.
 * @param[in]     _about    the part refused.
 * @param[in]     _said     a term to say first, or NULL.
 * @param[in]     _message  the message.
 * @param[in]     _word     the word that fills it, or NULL.
 * @return D_DESC_REFUSED.
 */
static int
d_internal_desc_form_refuse(
    struct dj_desc*            _session,
    struct dj_desc_reply*      _reply,
    const struct dj_desc_term* _about,
    const struct dj_desc_term* _said,
    const char*                _message,
    const char*                _word
)
{
    const char* at = strstr(_message,
                            "%s");
    size_t      n  = 0u;

    // not asked for
    if (_reply == NULL)
    {
        return D_DESC_REFUSED;
    }

    _reply->about = _about;

    // what is said first
    if (_said != NULL)
    {
        n = d_desc_say(_session,
                       _said,
                       NULL,
                       _reply->why,
                       sizeof(_reply->why));
    }

    // no room for more
    if (n + 2u >= sizeof(_reply->why))
    {
        return D_DESC_REFUSED;
    }

    // the message, the word in its place
    (void)snprintf(_reply->why + n,
                   sizeof(_reply->why) - n,
                   "%s%.*s%s%s",
                   (n != 0u) ? " " : "",
                   (at != NULL) ? (int)(at - _message)
                                : (int)strlen(_message),
                   _message,
                   ( (at != NULL) &&
                     (_word != NULL) ) ? _word : "",
                   (at != NULL) ? at + 2 : "");

    return D_DESC_REFUSED;
}

/**
 * @brief A refusal as a shape's message says it.
 *
 * @param[in,out] _f      the forming.
 * @param[in]     _shape  the shape, D_INTERNAL_DESC_SHAPE_*.
 * @param[in]     _about  the part refused.
 * @param[out]    _reply  the refusal.
 * @return D_DESC_REFUSED, or D_DESC_NOT_MINE where the domain has no message
 *         for the shape.
 */
static int
d_internal_desc_form_shape(
    struct dj_internal_desc_forming* _f,
    unsigned                         _shape,
    const struct dj_desc_term*       _about,
    struct dj_desc_reply*            _reply
)
{
    const char* key = _f->logic->shapes[_shape];

    return (key == NULL) ? D_DESC_NOT_MINE
        : d_internal_desc_form_refuse(_f->session,
                                      _reply,
                                      _about,
                                      NULL,
                                      d_desc_internal_logic_says(_f->session,
                                                                 _f->logic,
                                                                 key),
                                      NULL);
}

/*
d_desc_logic_more
  The message for what a command says more than its template has, the word in
the session's language.
*/
int
d_desc_logic_more(
    struct dj_desc*       _session,
    struct dj_desc_logic* _logic,
    const char*           _word,
    unsigned              _category,
    struct dj_desc_reply* _reply
)
{
    // nothing to say it of
    if ( (_session == NULL)  ||
         (_logic == NULL)    ||
         (_word == NULL) )
    {
        return D_DESC_REFUSED;
    }

    return d_internal_desc_form_refuse(
        _session,
        _reply,
        NULL,
        NULL,
        d_desc_internal_logic_says(
            _session,
            _logic,
            _logic->shapes[D_INTERNAL_DESC_SHAPE_MORE]),
        d_desc_word_of(_session,
                       _word,
                       _category));
}

/**
 * @brief A word no lexicon had, refused as unknown, as it was written.
 *
 * @param[in,out] _session  the session: its message.
 * @param[in]     _word     the word.
 * @param[out]    _reply    the refusal; may be NULL.
 * @return D_DESC_REFUSED.
 */
static int
d_internal_desc_form_unknown(
    struct dj_desc*            _session,
    const struct dj_desc_term* _word,
    struct dj_desc_reply*      _reply
)
{
    char said[64] = { 0 };

    // not asked for
    if (_reply == NULL)
    {
        return D_DESC_REFUSED;
    }

    // as it was written, or as the reader has it
    if (d_desc_source(_session,
                      _word,
                      said,
                      sizeof(said)) == 0u)
    {
        (void)snprintf(said,
                       sizeof(said),
                       "%s",
                       d_desc_symbol_text(_session,
                                          _word->symbol));
    }

    d_desc_message_fill(_session,
                        D_DESC_MESSAGE_UNKNOWN_WORD,
                        said,
                        strlen(said),
                        _reply->why,
                        sizeof(_reply->why));
    _reply->about = _word;

    return D_DESC_REFUSED;
}

/**
 * @brief A clause nothing declared says, refused: as a refuse line's template
 *        does; else for a word no lexicon had, by that.
 *
 * @param[in,out] _f       the forming.
 * @param[in]     _clause  the clause.
 * @param[in]     _moods   the templates' moods.
 * @param[out]    _reply   the refusal.
 * @return D_DESC_REFUSED, or D_DESC_OK where neither refuses it.
 */
static int
d_internal_desc_form_unsaid(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause,
    unsigned                         _moods,
    struct dj_desc_reply*            _reply
)
{
    struct dj_internal_desc_marks marks = { { NULL }, 0u, NULL, 0, NULL, NULL,
                                            NULL };
    const struct dj_desc_term*    first = NULL;

    _f->key = NULL;

    // the clause, its idle adverbs and "to me" aside
    if (d_desc_term_is(_f->session,
                       _clause,
                       "clause"))
    {
        (void)d_internal_desc_form_said(
            _f,
            d_internal_desc_form_strip(_f,
                                       _clause,
                                       D_INTERNAL_DESC_STRIP_IDLE |
                                           D_INTERNAL_DESC_STRIP_ME,
                                       &marks),
            _moods,
            D_INTERNAL_DESC_GIVES_REFUSAL,
            NULL);
    }

    // one a refuse line says
    if (_f->key != NULL)
    {
        return d_internal_desc_form_refuse(
            _f->session,
            _reply,
            _clause,
            NULL,
            d_desc_internal_logic_says(_f->session,
                                       _f->logic,
                                       _f->key),
            NULL);
    }

    // a word no lexicon had
    if (d_desc_internal_logic_unknown(_clause,
                                      &first) != 0u)
    {
        return d_internal_desc_form_unknown(_f->session,
                                            first,
                                            _reply);
    }

    return D_DESC_OK;
}

/**
 * @brief Whether a command's verb is one the domain has: some command's of its
 *        sayings.
 *
 * @param[in] _logic   the declarations.
 * @param[in] _clause  the command's clause.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_form_verb(
    const struct dj_desc_logic* _logic,
    const struct dj_desc_term*  _clause
)
{
    // each saying that is a command, for its verb
    for (size_t i = 0; i < _logic->said; ++i)
    {
        const struct dj_internal_desc_saying* s = &_logic->sayings[i];

        // this verb's
        if ( (s->mood == D_INTERNAL_DESC_MOOD_COMMAND) &&
             (d_desc_term_equal(d_desc_term_item(s->pattern,
                                                 1),
                                d_desc_term_item(_clause,
                                                 1))) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief The word a field left over is refused by: an adverb's own, else the
 *        field's, a preposition.
 *
 * @param[in]  _session   the session.
 * @param[in]  _field     the field.
 * @param[out] _category  its category, D_DESC_CATEGORY_*.
 * @return the word.
 */
static const char*
d_internal_desc_form_over(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _field,
    unsigned*                  _category
)
{
    static const char* const words[] = { "adv", "freq", NULL };
    const char*              tag     = d_internal_desc_form_tag(_session,
                                                                _field);
    const char*              word    = d_internal_desc_form_name(
                                           _session,
                                           d_desc_term_item(_field,
                                                            1));

    // twice, always: the word; with X: with
    *_category = ( (d_internal_desc_form_among(tag,
                                               words)) &&
                   (word[0] != '\0') ) ? D_DESC_CATEGORY_ADV
                                       : D_DESC_CATEGORY_PREP;

    return (*_category == D_DESC_CATEGORY_ADV) ? word : tag;
}


//==============================================================================
// 8.  SENTENCES
//==============================================================================

/**
 * @brief A question formed: what it asks; else refused, of another time, as a
 *        refuse line says, or as one the domain does not answer.
 *
 * @param[in,out] _f      the forming.
 * @param[in]     _what   the question's clause.
 * @param[out]    _form   the fact asked.
 * @param[out]    _reply  the refusal.
 * @return D_DESC_OK, D_DESC_REFUSED, or D_DESC_NOT_MINE.
 */
static int
d_internal_desc_form_question(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _what,
    const struct dj_desc_term**      _form,
    struct dj_desc_reply*            _reply
);

/**
 * @brief The question a command says to tell, asked: "tell me what is on top"
 *        (DS110 C), (question P).
 *
 * @param[in,out] _f       the forming.
 * @param[in]     _clause  the command's clause.
 * @param[out]    _form    (question P); NULL where it has no form.
 * @param[out]    _reply   the refusal.
 * @param[out]    _status  what asking it came to.
 * @return 1 for such a command, else 0, the rest as they were.
 */
static int
d_internal_desc_form_asks(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause,
    const struct dj_desc_term**      _form,
    struct dj_desc_reply*            _reply,
    int*                             _status
)
{
    const struct dj_desc_term* fact  = NULL;
    const struct dj_desc_term* given = d_desc_internal_given(
        _f->session,
        d_internal_desc_form_list(_f->session,
                                  "command",
                                  _clause,
                                  NULL));

    // a command to do a thing
    if (!d_desc_term_is(_f->session,
                        given,
                        "question"))
    {
        return 0;
    }

    _f->asking = 1;
    *_status   = d_internal_desc_form_question(_f,
                                               d_desc_term_item(given,
                                                                1),
                                               &fact,
                                               _reply);
    *_form   = (*_status == D_DESC_OK)
        ? d_internal_desc_form_list(_f->session,
                                    "question",
                                    fact,
                                    NULL)
        : NULL;

    return 1;
}

/**
 * @brief A command refused for the part it says more than its nearest template
 *        has, naming the word.
 *
 * @param[in]  _f      the forming: the part.
 * @param[out] _reply  the refusal; may be NULL.
 * @return D_DESC_REFUSED.
 */
static int
d_internal_desc_form_extra(
    const struct dj_internal_desc_forming* _f,
    struct dj_desc_reply*                  _reply
)
{
    unsigned    category = 0u;
    const char* word     = d_internal_desc_form_over(_f->session,
                                                     _f->more,
                                                     &category);
    const int   status   = d_desc_logic_more(_f->session,
                                             _f->logic,
                                             word,
                                             category,
                                             _reply);

    // the part that is more
    if (_reply != NULL)
    {
        _reply->about = _f->more;
    }

    return status;
}

/**
 * @brief One command formed: its action, or what it asks, "tell me what is on
 *        top" (DS110 C) or "peek"; else refused, as a refuse line says, for a
 *        word no lexicon had, for what it says more, or as a command of the
 *        domain's said as none of its templates.
 *
 * @param[in,out] _f       the forming.
 * @param[in]     _clause  the command's clause.
 * @param[out]    _form    the action, or (question P).
 * @param[out]    _reply   the refusal.
 * @return D_DESC_OK, D_DESC_REFUSED, or D_DESC_NOT_MINE.
 */
static int
d_internal_desc_form_one(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _clause,
    const struct dj_desc_term**      _form,
    struct dj_desc_reply*            _reply
)
{
    static const char* const   roles[]  = { "subj", "obj", "comp", "as",
                                            "that", NULL };
    int                        asks     = 0;
    int                        status   = D_DESC_OK;
    unsigned                   shape    = D_INTERNAL_DESC_SHAPES;

    // no clause: under something the domain does not read
    if (!d_desc_term_is(_f->session,
                        _clause,
                        "clause"))
    {
        return D_DESC_NOT_MINE;
    }

    // the question it says is asked
    if (d_internal_desc_form_asks(_f,
                                  _clause,
                                  _form,
                                  _reply,
                                  &status))
    {
        return status;
    }

    _f->more = NULL;
    *_form   = d_internal_desc_form_act(_f,
                                        _clause,
                                        &asks);

    // one of several told, or "push no 5", which tells not to
    shape = d_desc_term_is(_f->session,
                           *_form,
                           "or")      ? D_INTERNAL_DESC_SHAPE_OR
            : d_desc_term_is(_f->session,
                             *_form,
                             "not")   ? D_INTERNAL_DESC_SHAPE_NOT
                                      : D_INTERNAL_DESC_SHAPES;

    // where the domain says what of it
    if ( (shape < D_INTERNAL_DESC_SHAPES) &&
         (_f->logic->shapes[shape] != NULL) )
    {
        return d_internal_desc_form_shape(_f,
                                          shape,
                                          _clause,
                                          _reply);
    }

    // one the domain has
    if (*_form != NULL)
    {
        return D_DESC_OK;
    }

    status = d_internal_desc_form_unsaid(_f,
                                         _clause,
                                         D_INTERNAL_DESC_MOOD_COMMAND,
                                         _reply);

    // a refuse line's, or a word no lexicon had
    if (status != D_DESC_OK)
    {
        return status;
    }

    // a thing to tell that the domain does not
    if (asks)
    {
        return d_internal_desc_form_shape(_f,
                                          D_INTERNAL_DESC_SHAPE_QUESTION,
                                          _clause,
                                          _reply);
    }

    // one that says more than its template has, but another thing done to
    if ( (_f->more != NULL)  &&
         (!d_internal_desc_form_among(
             d_internal_desc_form_tag(_f->session,
                                      _f->more),
             roles))         &&
         (_f->logic->shapes[D_INTERNAL_DESC_SHAPE_MORE] != NULL) )
    {
        return d_internal_desc_form_extra(_f,
                                          _reply);
    }

    return d_internal_desc_form_verb(_f->logic,
                                     _clause)
               ? d_internal_desc_form_shape(_f,
                                            D_INTERNAL_DESC_SHAPE_COMMAND,
                                            _clause,
                                            _reply)
               : D_DESC_NOT_MINE;
}

/**
 * @brief Commands one after the other formed, (and A ...) (L28 A): the first
 *        refused refuses them all, by its own why and the domain's word that
 *        none is done; one not the domain's beside one that is refuses them
 *        too, saying which.
 *
 * @param[in,out] _f      the forming.
 * @param[in]     _what   the commands, (and C ...).
 * @param[out]    _form   the actions.
 * @param[out]    _reply  the refusal.
 * @return D_DESC_OK, D_DESC_REFUSED, or D_DESC_NOT_MINE where none is the
 *         domain's.
 */
static int
d_internal_desc_form_several(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _what,
    const struct dj_desc_term**      _form,
    struct dj_desc_reply*            _reply
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    const struct dj_desc_term* other = NULL;
    size_t                     mine  = 0u;

    // too many
    if (_what->count > D_INTERNAL_DESC_LOGIC_ITEMS)
    {
        return D_DESC_NOT_MINE;
    }

    items[0] = _what->items[0];

    // each command
    for (size_t i = 1; i < _what->count; ++i)
    {
        const int status = d_internal_desc_form_one(_f,
                                                    _what->items[i],
                                                    &items[i],
                                                    _reply);

        // refused: none is done
        if (status == D_DESC_REFUSED)
        {
            const size_t n = (_reply != NULL) ? strlen(_reply->why) : 0u;

            // and that none was, where a refuse line says so
            if (_reply != NULL)
            {
                (void)snprintf(
                    _reply->why + n,
                    sizeof(_reply->why) - n,
                    "%s%s",
                    ( (n != 0u) &&
                      (_f->logic->shapes[D_INTERNAL_DESC_SHAPE_NONE] != NULL) )
                        ? " " : "",
                    d_desc_internal_logic_says(
                        _f->session,
                        _f->logic,
                        _f->logic->shapes[D_INTERNAL_DESC_SHAPE_NONE]));
            }

            return status;
        }

        mine  += (status == D_DESC_OK) ? 1u : 0u;
        other  = ( (status != D_DESC_OK) &&
                   (other == NULL) ) ? _what->items[i] : other;
    }

    // none, or not all, the domain's
    if ( (mine == 0u) ||
         (other != NULL) )
    {
        return (mine == 0u) ? D_DESC_NOT_MINE
            : d_internal_desc_form_refuse(
                  _f->session,
                  _reply,
                  other,
                  d_internal_desc_form_list(_f->session,
                                            "command",
                                            other,
                                            NULL),
                  d_desc_internal_logic_says(
                      _f->session,
                      _f->logic,
                      _f->logic->shapes[D_INTERNAL_DESC_SHAPE_OTHER]),
                  NULL);
    }

    *_form = d_desc_term_list(_f->session,
                              items,
                              _what->count);

    return D_DESC_OK;
}

/**
 * @brief Whether a fact is said of another time, of how often, or with a modal:
 *        something round it but not.
 *
 * @param[in] _session  the session.
 * @param[in] _fact     the fact.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_form_timed(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _fact
)
{
    static const char* const plain[]  = { "not", "and", "or", NULL };
    static const char* const timed[]  = { "past", "future", "perfect",
                                          "progressive", "habitual",
                                          "prospective", "can", "could", "may",
                                          "might", "must", "shall", "should",
                                          "will", "would", "always", "never",
                                          "often", "sometimes", "usually",
                                          "rarely", "ever", NULL };
    const char*              tag      = d_internal_desc_form_tag(_session,
                                                                 _fact);
    int                      found    = d_internal_desc_form_among(tag,
                                                                   timed);

    // not, or several: one of them
    for (size_t i = 1;
         ( (!found)                             &&
           (d_internal_desc_form_among(tag,
                                       plain))  &&
           (i < _fact->count) );
         ++i)
    {
        found = d_internal_desc_form_timed(_session,
                                           _fact->items[i]);
    }

    return found;
}

/*
d_internal_desc_form_question
  What it asks, of now, or of another time where the domain takes one; asked no
more once it is formed.
*/
static int
d_internal_desc_form_question(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _what,
    const struct dj_desc_term**      _form,
    struct dj_desc_reply*            _reply
)
{
    int status = D_DESC_OK;

    *_form     = d_internal_desc_form_asked(_f,
                                            _what);
    _f->asking = 0;

    // one the domain has: of now, or of another time where it takes one
    if (*_form != NULL)
    {
        return ( (_f->logic->shapes[D_INTERNAL_DESC_SHAPE_TIME] != NULL) &&
                 (d_internal_desc_form_timed(_f->session,
                                             *_form)) )
                   ? d_internal_desc_form_shape(_f,
                                                D_INTERNAL_DESC_SHAPE_TIME,
                                                _what,
                                                _reply)
                   : D_DESC_OK;
    }

    status = d_internal_desc_form_unsaid(_f,
                                         _what,
                                         D_INTERNAL_DESC_MOOD_STATEMENT |
                                             D_INTERNAL_DESC_MOOD_QUESTION,
                                         _reply);

    return (status != D_DESC_OK) ? status
        : d_internal_desc_form_shape(_f,
                                     D_INTERNAL_DESC_SHAPE_QUESTION,
                                     _what,
                                     _reply);
}

/**
 * @brief A command formed: one; several, one after the other; one not to do; or
 *        one with a condition, (if P A), (unless P A), (when P A).
 *
 * @param[in,out] _f      the forming.
 * @param[in]     _what   the command's clause, or what wraps it.
 * @param[out]    _form   the action.
 * @param[out]    _reply  the refusal.
 * @return D_DESC_OK, D_DESC_REFUSED, or D_DESC_NOT_MINE.
 */
static int
d_internal_desc_form_command(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _what,
    const struct dj_desc_term**      _form,
    struct dj_desc_reply*            _reply
)
{
    static const char* const   under[] = { "if", "unless", "when", "whenever",
                                           NULL };
    const char*                tag     = d_internal_desc_form_tag(_f->session,
                                                                  _what);
    const struct dj_desc_term* given   = NULL;
    int                        status  = D_DESC_OK;

    // several, one after the other
    if (strcmp(tag,
               "and") == 0)
    {
        return d_internal_desc_form_several(_f,
                                            _what,
                                            _form,
                                            _reply);
    }

    // not to do a thing the domain does
    if (strcmp(tag,
               "not") == 0)
    {
        status = d_internal_desc_form_one(_f,
                                          d_desc_term_item(_what,
                                                           1),
                                          _form,
                                          _reply);

        // no such thing, or what is said of it
        if ( (status == D_DESC_NOT_MINE) ||
             (_f->logic->shapes[D_INTERNAL_DESC_SHAPE_NOT] != NULL) )
        {
            return (status == D_DESC_NOT_MINE) ? status
                : d_internal_desc_form_shape(_f,
                                             D_INTERNAL_DESC_SHAPE_NOT,
                                             _what,
                                             _reply);
        }

        *_form = d_internal_desc_form_not(_f,
                                          *_form);

        return status;
    }

    // one alone
    if ( (!d_internal_desc_form_among(tag,
                                      under)) ||
         (_what->count != 3u) )
    {
        return d_internal_desc_form_one(_f,
                                        _what,
                                        _form,
                                        _reply);
    }

    // what to do first, so that another's is not this domain's; then when
    status = d_internal_desc_form_command(_f,
                                          _what->items[2],
                                          _form,
                                          _reply);

    // one the domain does not do
    if (status != D_DESC_OK)
    {
        return status;
    }

    // one to do each time is a rule, where the domain keeps none
    if ( (strcmp(tag,
                 "whenever") == 0) &&
         (_f->logic->shapes[D_INTERNAL_DESC_SHAPE_RULE] != NULL) )
    {
        return d_internal_desc_form_shape(_f,
                                          D_INTERNAL_DESC_SHAPE_RULE,
                                          _what,
                                          _reply);
    }

    status = d_internal_desc_form_question(_f,
                                           _what->items[1],
                                           &given,
                                           _reply);
    *_form = (status == D_DESC_OK)
        ? d_internal_desc_form_list(_f->session,
                                    tag,
                                    given,
                                    *_form)
        : NULL;

    return status;
}

/**
 * @brief A statement formed: a rule, which has its own head, or a fact under
 *        the statement's; or refused, as a rule where the domain keeps none, or
 *        by its words, or as a statement.
 *
 * @param[in,out] _f      the forming.
 * @param[in]     _what   what is said.
 * @param[out]    _form   the form.
 * @param[out]    _reply  the refusal.
 * @return D_DESC_OK, D_DESC_REFUSED, or D_DESC_NOT_MINE.
 */
static int
d_internal_desc_form_statement(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _what,
    const struct dj_desc_term**      _form,
    struct dj_desc_reply*            _reply
)
{
    int rule   = 0;
    int status = D_DESC_OK;

    *_form = d_internal_desc_form_stated(_f,
                                         _what,
                                         &rule);

    // a rule, where the domain keeps none
    if ( (rule) &&
         (_f->logic->shapes[D_INTERNAL_DESC_SHAPE_RULE] != NULL) )
    {
        return d_internal_desc_form_shape(_f,
                                          D_INTERNAL_DESC_SHAPE_RULE,
                                          _what,
                                          _reply);
    }

    // a fact, under its head; a rule has its own
    if (*_form != NULL)
    {
        *_form = rule ? *_form : d_internal_desc_form_list(_f->session,
                                                           "statement",
                                                           *_form,
                                                           NULL);

        return D_DESC_OK;
    }

    // what is not a clause alone, whose words may refuse it, is not read; but
    // rules joined are refused, as what is not said so
    if ( (!rule) &&
         (!d_desc_term_is(_f->session,
                          _what,
                          "clause")) )
    {
        return D_DESC_NOT_MINE;
    }

    status = rule ? D_DESC_OK
                  : d_internal_desc_form_unsaid(_f,
                                                _what,
                                                D_INTERNAL_DESC_MOOD_STATEMENT,
                                                _reply);

    return (status != D_DESC_OK) ? status
        : d_internal_desc_form_shape(_f,
                                     D_INTERNAL_DESC_SHAPE_STATEMENT,
                                     _what,
                                     _reply);
}

/**
 * @brief A plain meaning formed, by what it is: a statement, a question or a
 *        command; anything else is no domain's.
 *
 * @param[in,out] _f      the forming.
 * @param[in]     _plain  the meaning.
 * @param[out]    _form   the form.
 * @param[out]    _reply  the refusal.
 * @return D_DESC_OK, D_DESC_REFUSED, or D_DESC_NOT_MINE.
 */
static int
d_internal_desc_form_sentence(
    struct dj_internal_desc_forming* _f,
    const struct dj_desc_term*       _plain,
    const struct dj_desc_term**      _form,
    struct dj_desc_reply*            _reply
)
{
    struct dj_desc*            session = _f->session;
    const struct dj_desc_term* what    = d_desc_term_item(_plain,
                                                          1);
    const char*                head    = d_internal_desc_form_tag(session,
                                                                  _plain);
    int                        status  = D_DESC_OK;

    // nothing in it: thanks, a greeting
    if (what == NULL)
    {
        return D_DESC_NOT_MINE;
    }

    // a question or a command: its form under its head
    if ( (strcmp(head,
                 "question") == 0) ||
         (strcmp(head,
                 "command") == 0) )
    {
        _f->asking = (head[0] == 'q');
        status     = (head[0] == 'q')
            ? d_internal_desc_form_question(_f,
                                            what,
                                            _form,
                                            _reply)
            : d_internal_desc_form_command(_f,
                                           what,
                                           _form,
                                           _reply);

        // a command that asks is the question
        if ( (status == D_DESC_OK) &&
             (!d_desc_term_is(session,
                              *_form,
                              "question")) )
        {
            *_form = d_internal_desc_form_list(session,
                                               head,
                                               *_form,
                                               NULL);
        }

        return status;
    }

    // neither: a statement, or another's
    return (strcmp(head,
                   "statement") == 0) ? d_internal_desc_form_statement(_f,
                                                                       what,
                                                                       _form,
                                                                       _reply)
                                      : D_DESC_NOT_MINE;
}

/*
d_desc_internal_logic_back
  The sentence plain, and formed by what it is.
*/
int
d_desc_internal_logic_back(
    struct dj_desc*             _session,
    struct dj_desc_logic*       _logic,
    const struct dj_desc_term*  _meaning,
    int                         _given,
    size_t                      _it,
    const struct dj_desc_term** _form,
    struct dj_desc_reply*       _reply
)
{
    struct dj_internal_desc_forming f      = { NULL, NULL, NULL, 0u, 0, 0, 0, 0,
                                               0, 0, NULL, 0u, NULL };
    const struct dj_desc_term*      form   = NULL;
    const struct dj_desc_term*      plain  = (_meaning != NULL)
        ? d_desc_internal_logic_plain(_session,
                                      _meaning)
        : NULL;
    int                             status = D_DESC_OK;

    *_form = NULL;

    // no memory
    if (plain == NULL)
    {
        return D_DESC_NO_MEMORY;
    }

    f.session = _session;
    f.logic   = _logic;
    f.given   = _given;
    f.it      = _it;
    status    = d_internal_desc_form_sentence(&f,
                                              plain,
                                              &form,
                                              _reply);

    // formed, unless the scratch was spent under its head
    if ( (status == D_DESC_OK) &&
         (form == NULL) )
    {
        return D_DESC_NO_MEMORY;
    }

    *_form = (status == D_DESC_OK) ? form : NULL;

    return status;
}

/*
d_desc_logic_form
  The declarations' templates read, where they are not yet; the meaning as its
fact, in the domain's senses, as a receiver is given it; and that formed.
*/
int
d_desc_logic_form(
    struct dj_desc*             _session,
    struct dj_desc_logic*       _logic,
    const struct dj_desc_term*  _meaning,
    const struct dj_desc_term** _form,
    struct dj_desc_reply*       _reply
)
{
    const struct dj_desc_term* said   = NULL;
    int                        status = D_DESC_OK;

    // a session, declarations, a meaning, and a place for its form
    if ( (_session == NULL)  ||
         (_logic == NULL)    ||
         (_meaning == NULL)  ||
         (_form == NULL) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    *_form = NULL;
    status = d_desc_internal_logic_make(_session,
                                        _logic);

    // no memory for them
    if (status != D_DESC_OK)
    {
        return status;
    }

    said = d_desc_scope_meaning(_session,
                                d_desc_fact(_session,
                                            _meaning),
                                d_desc_pack_name(_logic->pack));

    // no memory
    if (said == NULL)
    {
        return D_DESC_NO_MEMORY;
    }

    return d_desc_internal_logic_back(_session,
                                      _logic,
                                      d_desc_internal_given(_session,
                                                            said),
                                      0,
                                      0u,
                                      _form,
                                      _reply);
}
