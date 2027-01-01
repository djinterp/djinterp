/*******************************************************************************
* djinterp [desc]                                               desc_logic_say.c
*
*   A logic form said (desc_logic.h; DS99 A): as the first of its domain's
* sayings that says it, its arguments in the slots, what is said round it - not,
* a time, a modal, how often - after. A saying is passed over where no
* construction writes its sentence so, or where that would mean another thing,
* so that a form's one sentence reads back to the form. A fact and its not are
* said by whichever comes first in the declarations: a stack that holds no
* numbers is empty, and one that holds some is not empty.
*
*   And what a receiver of logic forms needs besides: the answer to a question
* of whether, how a number stands to what is asked, and the check of a domain's
* declarations.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_logic_say.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_logic.h"  // the API
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <stdlib.h>  // free, malloc
#include <string.h>  // memcpy, memset, strcmp, strlen
// djinterp
#include "./desc_internal.h"  // the session, terms, section 8
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint64_t


//==============================================================================
// 1.  AN ARGUMENT SAID
//==============================================================================

// D_INTERNAL_DESC_RULING_*
//   constants: where in a rule a clause is said.

// D_INTERNAL_DESC_RULING_NOT
//   constant: in none.
#define D_INTERNAL_DESC_RULING_NOT    0

// D_INTERNAL_DESC_RULING_CLAUSE
//   constant: the rule's own, where "a K" is each and "some K" one.
#define D_INTERNAL_DESC_RULING_CLAUSE 1

// D_INTERNAL_DESC_RULING_AFTER
//   constant: what it is after, where "a K" is one: "after a driver parks it".
#define D_INTERNAL_DESC_RULING_AFTER  2

// D_INTERNAL_DESC_NONE_*
//   constants: whether "not" is said round a clause.

// D_INTERNAL_DESC_NONE_NOT
//   constant: it is not.
#define D_INTERNAL_DESC_NONE_NOT  0

// D_INTERNAL_DESC_NONE_DUE
//   constant: it is, unless the clause says it.
#define D_INTERNAL_DESC_NONE_DUE  1

// D_INTERNAL_DESC_NONE_SAID
//   constant: the clause has: "no cart is parked".
#define D_INTERNAL_DESC_NONE_SAID 2

// dj_internal_desc_told
//   struct: a form being said: the session and the domain; where in a rule it
// is said, whose actions are said as statements; whether "not" is said round
// it; whether it is a condition; and the thing a that-clause is about, which it
// leaves out.
struct dj_internal_desc_told
{
    struct dj_desc*             session;  // the session
    struct dj_desc_logic*       logic;    // the declarations
    int                         ruling;   // D_INTERNAL_DESC_RULING_*
    int                         none;     // D_INTERNAL_DESC_NONE_*
    int                         given;    // 1 while a condition is said
    const struct dj_desc_term*  gap;      // what a that-clause leaves out, or
                                          // NULL
    const struct dj_desc_term*  it;       // what a rule's condition says "it"
                                          // of, its subject, or NULL
};

/**
 * @brief A form's tag: its head's name; "" for no form.
 *
 * @param[in] _session  the session.
 * @param[in] _form     the form, or NULL.
 * @return the tag.
 */
static const char*
d_internal_desc_say_tag(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _form
)
{
    const struct dj_desc_term* head = d_desc_term_item(_form,
                                                       0);

    return ( (head != NULL) &&
             (head->kind == D_DESC_TERM_SYMBOL) )
               ? d_desc_symbol_text(_session,
                                    head->symbol)
               : "";
}

/**
 * @brief (HEAD A B C), those given.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _head     the head's name.
 * @param[in]     _a        the first after it, or NULL.
 * @param[in]     _b        the second, or NULL.
 * @param[in]     _c        the third, or NULL.
 * @return the list, or NULL when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_say_list(
    struct dj_desc*            _session,
    const char*                _head,
    const struct dj_desc_term* _a,
    const struct dj_desc_term* _b,
    const struct dj_desc_term* _c
)
{
    const struct dj_desc_term* items[4] = { NULL };
    size_t                     n = 0u;

    items[n++] = d_desc_term_symbol(_session,
                                    _head);

    // those given
    if (_a != NULL)
    {
        items[n++] = _a;
    }

    // the second
    if (_b != NULL)
    {
        items[n++] = _b;
    }

    // the third
    if (_c != NULL)
    {
        items[n++] = _c;
    }

    return d_desc_term_list(_session,
                            items,
                            n);
}

/**
 * @brief (HEAD WORD).
 *
 * @param[in,out] _session  the session.
 * @param[in]     _head     the head's name.
 * @param[in]     _word     the word's.
 * @return the list, or NULL when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_say_word(
    struct dj_desc* _session,
    const char*     _head,
    const char*     _word
)
{
    return d_internal_desc_say_list(_session,
                                    _head,
                                    d_desc_term_symbol(_session,
                                                       _word),
                                    NULL,
                                    NULL);
}

/**
 * @brief Whether a saying's form, or a part of it, is a form's: a slot what
 *        stands there, else the same.
 *
 * @param[in]     _means  the saying's form, or a part of it.
 * @param[in]     _form   the form's.
 * @param[in,out] _bound  each slot's term, or NULL.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_say_same(
    const struct dj_desc_term*  _means,
    const struct dj_desc_term*  _form,
    const struct dj_desc_term** _bound
)
{
    // a slot: what stands there, one thing each time
    if (_means->kind == D_DESC_TERM_SLOT)
    {
        // seen before
        if (_bound[_means->symbol] != NULL)
        {
            return d_desc_term_equal(_bound[_means->symbol],
                                     _form);
        }

        _bound[_means->symbol] = _form;

        return 1;
    }

    // a word or a number
    if ( (_means->kind != D_DESC_TERM_LIST) ||
         (_form->kind != D_DESC_TERM_LIST) )
    {
        return d_desc_term_equal(_means,
                                 _form);
    }

    // each item, as many
    for (size_t i = 0; i < _means->count; ++i)
    {
        if ( (_form->count != _means->count) ||
             (!d_internal_desc_say_same(_means->items[i],
                                        _form->items[i],
                                        _bound)) )
        {
            return 0;
        }
    }

    return (_form->count == _means->count) ? 1 : 0;
}

/**
 * @brief An argument, said as its kind's things are (section 1).
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _kind  the kind, by its place.
 * @param[in]     _arg   the argument.
 * @return what is said, or NULL for one no words say.
 */
static const struct dj_desc_term*
d_internal_desc_say_arg(
    struct dj_internal_desc_told* _s,
    unsigned                      _kind,
    const struct dj_desc_term*    _arg
);

/**
 * @brief A fact or an action said by its sayings in the declarations' order,
 *        those that say it or that it is not so, the first passed over as many
 *        times as asked; then with what is said round it apart (section 2).
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _head  what its sentence is: "statement", "question" or
 *                       "command".
 * @param[in]     _form  the fact or the action.
 * @param[in,out] _skip  how many to pass over; then how many are left to.
 * @return the clause, or NULL when it has no more.
 */
static const struct dj_desc_term*
d_internal_desc_say_next(
    struct dj_internal_desc_told* _s,
    const char*                   _head,
    const struct dj_desc_term*    _form,
    size_t*                       _skip
);

/**
 * @brief Whose a thing is, where a clause says no more than that another has
 *        it: "a driver has (gap)", (of (np driver (det a))).
 *
 * @param[in,out] _s       the saying.
 * @param[in]     _clause  the clause.
 * @return (of X), or NULL for a clause that says anything else.
 */
static const struct dj_desc_term*
d_internal_desc_say_whose(
    struct dj_internal_desc_told* _s,
    const struct dj_desc_term*    _clause
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* verb    = d_desc_term_item(_clause,
                                                          1);

    return ( (_clause->count == 4u)              &&
             (verb->kind == D_DESC_TERM_SYMBOL)  &&
             (strcmp(d_desc_symbol_text(session,
                                        verb->symbol),
                     "have") == 0)               &&
             (d_desc_term_is(session,
                             d_desc_term_item(d_desc_term_part(session,
                                                               _clause,
                                                               "obj"),
                                              1),
                             "gap")) )
               ? d_internal_desc_say_list(
                     session,
                     "of",
                     d_desc_term_item(d_desc_term_part(session,
                                                       _clause,
                                                       "subj"),
                                      1),
                     NULL,
                     NULL)
               : NULL;
}

/**
 * @brief One thing said of a thing beside its noun: an adjective, where its
 *        fact is said with one, "a full cart"; whose it is, where another has
 *        it, "the cart of a driver"; else a that-clause that leaves the thing
 *        out: the first of the fact's sayings that a construction writes so.
 *
 * @param[in,out] _s      the saying.
 * @param[in]     _kind   the thing's kind.
 * @param[in]     _fact   the fact.
 * @param[in]     _items  the noun phrase to here.
 * @param[in]     _count  how many items it has.
 * @return the part, or NULL where nothing says it so.
 */
static const struct dj_desc_term*
d_internal_desc_say_which(
    struct dj_internal_desc_told*       _s,
    const struct dj_internal_desc_type* _kind,
    const struct dj_desc_term*          _fact,
    const struct dj_desc_term* const*   _items,
    size_t                              _count
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* gap     = _s->gap;
    const int                  ruling  = _s->ruling;
    const int                  none    = _s->none;
    const int                  every   = ( (_count > 3u) &&
                                           (d_desc_term_is(session,
                                                           _items[3],
                                                           "not")) );
    const struct dj_desc_term* items[2u * D_INTERNAL_DESC_LOGIC_ITEMS] =
        { NULL };
    size_t                     n       = 0u;

    // the noun phrase to here, with "the", so that "which" and "not every"
    // write as the others
    for (size_t i = 0; i < _count; ++i)
    {
        items[n] = d_desc_term_is(session,
                                  _items[i],
                                  "det") ? d_internal_desc_say_word(session,
                                                                    "det",
                                                                    "the")
                                         : _items[i];
        n       += d_desc_term_is(session,
                                  _items[i],
                                  "not") ? 0u : 1u;
    }

    // each clause that says it and leaves the thing out, until one is written
    for (size_t skip = 0; ; ++skip)
    {
        const struct dj_desc_term* clause = NULL;
        const struct dj_desc_term* ways[3] = { NULL };
        size_t                     left   = skip;

        // a fact of its own, not the rule's, nor under its "not"
        _s->ruling = D_INTERNAL_DESC_RULING_NOT;
        _s->none   = D_INTERNAL_DESC_NONE_NOT;
        _s->gap    = d_internal_desc_say_word(session,
                                              "the",
                                              _kind->name);
        clause     = d_internal_desc_say_next(_s,
                                              "statement",
                                              _fact,
                                              &left);
        _s->gap    = gap;
        _s->none   = none;
        _s->ruling = ruling;

        // nothing says it
        if (clause == NULL)
        {
            return NULL;
        }

        // that it is so, and no more: the adjective alone; that another has it:
        // of whom it is, but for "not every"; else the clause
        ways[0] = (clause->count == 4u) ? d_desc_term_item(d_desc_term_part(
                                                               session,
                                                               clause,
                                                               "comp"),
                                                           1)
                                        : NULL;
        ways[0] = d_desc_term_is(session,
                                 ways[0],
                                 "adj") ? ways[0] : NULL;
        ways[1] = every ? NULL : d_internal_desc_say_whose(_s,
                                                           clause);
        ways[2] = d_internal_desc_say_list(session,
                                           "rel",
                                           clause,
                                           NULL,
                                           NULL);

        // the first of them written, a thing answered alone
        for (size_t way = 0; way < 3u; ++way)
        {
            items[n] = ways[way];

            // this one
            if ( (ways[way] != NULL) &&
                 (d_desc_say(session,
                             d_internal_desc_say_list(
                                 session,
                                 "answer",
                                 d_desc_term_list(session,
                                                  items,
                                                  n + 1u),
                                 NULL,
                                 NULL),
                             NULL,
                             NULL,
                             0u) != 0u) )
            {
                return items[n];
            }
        }
    }
}

/**
 * @brief A thing by its noun: (the K), (a K), (some K), (every K), (each K),
 *        (no K), (not-every K) or (what K), with the that-clause that says
 *        which (d_internal_desc_say_which).
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _kind  the kind.
 * @param[in]     _arg   the argument.
 * @param[in]     _det   the determiner that says it.
 * @return the noun phrase, or NULL for a kind with no noun, or where nothing
 *         says which.
 */
static const struct dj_desc_term*
d_internal_desc_say_thing(
    struct dj_internal_desc_told*       _s,
    const struct dj_internal_desc_type* _kind,
    const struct dj_desc_term*          _arg,
    const char*                         _det
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* that    = d_desc_term_item(
        d_desc_term_item(_arg,
                         2),
        1);
    const int                  each    = d_desc_term_is(session,
                                                        that,
                                                        "and");
    const int                  no      = (strcmp(_det,
                                                 "not-every") == 0);
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS + 5u] =
        { NULL };
    struct dj_desc_term*       noun    = (_kind->noun_count != 0u)
        ? d_desc_internal_term_new(session->scratch,
                                   D_DESC_TERM_SYMBOL)
        : NULL;
    size_t                     n       = 0u;

    // a noun to say it with, and no more of it than a form has
    if ( (noun == NULL) ||
         ( (that != NULL) &&
           (that->count > D_INTERNAL_DESC_LOGIC_ITEMS) ) )
    {
        return NULL;
    }

    noun->symbol = _kind->nouns[0];
    items[n++]   = d_desc_term_symbol(session,
                                      "np");
    items[n++]   = noun;
    items[n++]   = d_internal_desc_say_word(session,
                                            "det",
                                            no ? "every" : _det);

    // not every one: "not" after "every", as a phrase has it
    if (no)
    {
        items[n++] = d_internal_desc_say_list(session,
                                              "not",
                                              NULL,
                                              NULL,
                                              NULL);
    }

    // some of them
    if (strcmp(_det,
               "some") == 0)
    {
        items[n++] = d_internal_desc_say_list(session,
                                              "plural",
                                              NULL,
                                              NULL,
                                              NULL);
    }

    // each thing said of it, an adjective's before its noun's others
    for (size_t i = 1;
         ( (that != NULL) &&
           (i <= (each ? that->count - 1u : 1u)) );
         ++i)
    {
        items[n] = d_internal_desc_say_which(_s,
                                             _kind,
                                             each ? that->items[i] : that,
                                             items,
                                             n);

        // one nothing says
        if (items[n++] == NULL)
        {
            return NULL;
        }
    }

    return d_desc_term_list(session,
                            items,
                            n);
}

/**
 * @brief A fact's value, the fact without its last argument, as its noun: (top
 *        (the stack)), "the top of the stack".
 *
 * @param[in,out] _s    the saying.
 * @param[in]     _arg  the argument.
 * @return the noun phrase, or NULL where no saying is of it.
 */
static const struct dj_desc_term*
d_internal_desc_say_value(
    struct dj_internal_desc_told* _s,
    const struct dj_desc_term*    _arg
)
{
    // each saying that is a value's
    for (size_t i = 0; i < _s->logic->said; ++i)
    {
        const struct dj_internal_desc_saying* s = &_s->logic->sayings[i];
        const struct dj_desc_term*            bound[D_CFG_DESC_SLOTS + 1] =
            { NULL };
        const struct dj_desc_term*            items[D_INTERNAL_DESC_LOGIC_ITEMS]
            = { NULL };
        size_t                                n = 0u;

        // not a value's, or one too long
        if ( (s->value == 0u) ||
             (s->means->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
        {
            continue;
        }

        // its form without the value
        for (size_t k = 0; k < s->means->count; ++k)
        {
            if ( (s->means->items[k]->kind != D_DESC_TERM_SLOT) ||
                 (s->means->items[k]->symbol + 1u != s->value) )
            {
                items[n++] = s->means->items[k];
            }
        }

        // this one: its subject, the slots said
        if (d_internal_desc_say_same(d_desc_term_list(_s->session,
                                                      items,
                                                      n),
                                     _arg,
                                     bound))
        {
            for (size_t k = 0; k < s->count; ++k)
            {
                bound[k] = (bound[k] != NULL)
                               ? d_internal_desc_say_arg(_s,
                                                         s->kinds[k],
                                                         bound[k])
                               : NULL;
            }

            return d_desc_internal_logic_fill(_s->session,
                                              s->pattern->items[2]->items[1],
                                              bound,
                                              0u);
        }
    }

    return NULL;
}

/**
 * @brief Several, or how one stands to others: (and X Y), (or X Y), (range X
 *        Y), (rel OP X), each thing said.
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _kind  the kind, by its place.
 * @param[in]     _arg   the argument.
 * @param[in]     _from  the first item that is a thing.
 * @return the term, or NULL where one is not said.
 */
static const struct dj_desc_term*
d_internal_desc_say_each(
    struct dj_internal_desc_told* _s,
    unsigned                      _kind,
    const struct dj_desc_term*    _arg,
    size_t                        _from
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };

    // too many
    if (_arg->count > D_INTERNAL_DESC_LOGIC_ITEMS)
    {
        return NULL;
    }

    // each
    for (size_t i = 0; i < _arg->count; ++i)
    {
        items[i] = (i < _from) ? _arg->items[i]
                               : d_internal_desc_say_arg(_s,
                                                         _kind,
                                                         _arg->items[i]);

        // one nothing says
        if (items[i] == NULL)
        {
            return NULL;
        }
    }

    return d_desc_term_list(_s->session,
                            items,
                            _arg->count);
}

/**
 * @brief An argument that is not said by its noun: what a that-clause leaves
 *        out, (gap); and what a rule is of, in its condition, "it".
 *
 * @param[in,out] _s    the saying.
 * @param[in]     _arg  the argument.
 * @return the phrase, or NULL for another.
 */
static const struct dj_desc_term*
d_internal_desc_say_spoken(
    struct dj_internal_desc_told* _s,
    const struct dj_desc_term*    _arg
)
{
    // left out
    if ( (_s->gap != NULL) &&
         (d_desc_term_equal(_s->gap,
                            _arg)) )
    {
        return d_internal_desc_say_list(_s->session,
                                        "gap",
                                        NULL,
                                        NULL,
                                        NULL);
    }

    return ( (_s->it != NULL) &&
             (d_desc_term_equal(_s->it,
                                _arg)) )
               ? d_internal_desc_say_word(_s->session,
                                          "pronoun",
                                          "it")
               : NULL;
}

/*
d_internal_desc_say_arg
  What a that-clause leaves out, (gap); a value, a sum or a name, itself; what
is asked, (wh what), of how many, (wh how-many), and of a thing, which it is; a
thing by its noun, its own kind's where that is one of the slot's; several,
each; else a fact's value.
*/
static const struct dj_desc_term*
d_internal_desc_say_arg(
    struct dj_internal_desc_told* _s,
    unsigned                      _kind,
    const struct dj_desc_term*    _arg
)
{
    static const char* const            dets[]  = { "the", "a", "every", "each",
                                                    "no", "not-every", NULL };
    struct dj_desc*                     session = _s->session;
    const struct dj_desc_term*          word    = d_desc_term_item(_arg,
                                                                   1);
    const size_t                        named   =
        ( (word != NULL) &&
          (word->kind == D_DESC_TERM_SYMBOL) )
            ? d_desc_internal_logic_named(_s->logic,
                                          d_desc_symbol_text(session,
                                                             word->symbol))
            : _s->logic->kind_count;
    const struct dj_internal_desc_type* kind    =
        &_s->logic->kinds[d_desc_internal_logic_is(_s->logic,
                                                   named,
                                                   _kind) ? named : _kind];
    const char*                         tag     = d_internal_desc_say_tag(
                                                      session,
                                                      _arg);
    const struct dj_desc_term*          spoken  = d_internal_desc_say_spoken(
                                                      _s,
                                                      _arg);

    // left out, or "it"
    if (spoken != NULL)
    {
        return spoken;
    }

    // a value, a sum, a name, or anything, for a kind of anything
    if ( (_arg->kind != D_DESC_TERM_LIST)  ||
         (d_desc_calc_is(session,
                         _arg))            ||
         (strcmp(tag,
                 "name") == 0)             ||
         (kind->klass == D_INTERNAL_DESC_KIND_ANY) )
    {
        return _arg;
    }

    // which thing is asked, or what, or how many
    if (strcmp(tag,
               "what") == 0)
    {
        return (kind->klass == D_INTERNAL_DESC_KIND_THING)
            ? d_internal_desc_say_thing(_s,
                                        kind,
                                        _arg,
                                        "which")
            : d_internal_desc_say_word(
                  session,
                  "wh",
                  (kind->klass == D_INTERNAL_DESC_KIND_WHOLE) ? "how-many"
                                                              : "what");
    }

    // some: one of them, which a rule tells from each
    if (strcmp(tag,
               "some") == 0)
    {
        return d_internal_desc_say_thing(_s,
                                         kind,
                                         _arg,
                                         (_s->ruling ==
                                          D_INTERNAL_DESC_RULING_CLAUSE)
                                             ? "some" : "a");
    }

    // the others by their nouns
    for (size_t i = 0; dets[i] != NULL; ++i)
    {
        if (strcmp(tag,
                   dets[i]) == 0)
        {
            return d_internal_desc_say_thing(_s,
                                             kind,
                                             _arg,
                                             dets[i]);
        }
    }

    // several, or one that stands so to others
    if ( (strcmp(tag,
                 "and") == 0)    ||
         (strcmp(tag,
                 "or") == 0)     ||
         (strcmp(tag,
                 "range") == 0)  ||
         (strcmp(tag,
                 "rel") == 0) )
    {
        return d_internal_desc_say_each(_s,
                                        _kind,
                                        _arg,
                                        (strcmp(tag,
                                                "rel") == 0) ? 2u : 1u);
    }

    return d_internal_desc_say_value(_s,
                                     _arg);
}


//==============================================================================
// 2.  A FACT OR AN ACTION SAID
//==============================================================================

/**
 * @brief Whether a count is at least one, (rel >= 1), which a noun alone says:
 *        "the cart holds boxes".
 *
 * @param[in,out] _session  the session.
 * @param[in]     _count    the count, or NULL.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_say_least(
    struct dj_desc*            _session,
    const struct dj_desc_term* _count
)
{
    const struct dj_desc_term* op = d_desc_term_item(_count,
                                                     1);

    return ( (d_desc_term_is(_session,
                             _count,
                             "rel"))           &&
             (_count->count == 3u)             &&
             (op->kind == D_DESC_TERM_SYMBOL)  &&
             (strcmp(d_desc_symbol_text(_session,
                                        op->symbol),
                     ">=") == 0)               &&
             (d_desc_term_equal(d_desc_term_item(_count,
                                                 2),
                                d_desc_term_integer(_session,
                                                    1))) ) ? 1 : 0;
}

/**
 * @brief Whose a thing is, where it is a pronoun's: (det (poss it)) for "the
 *        line of it".
 *
 * @param[in,out] _session  the session.
 * @param[in]     _np       the noun phrase.
 * @return the determiner, or NULL for a thing of no pronoun's, or with a
 *         determiner of its own.
 */
static const struct dj_desc_term*
d_internal_desc_say_its(
    struct dj_desc*            _session,
    const struct dj_desc_term* _np
)
{
    const struct dj_desc_term* of  = d_desc_term_item(
        d_desc_term_part(_session,
                         _np,
                         "of"),
        1);
    const struct dj_desc_term* det = d_desc_term_part(_session,
                                                      _np,
                                                      "det");

    return ( (d_desc_term_is(_session,
                             of,
                             "pronoun")) &&
             (d_desc_term_equal(det,
                                d_internal_desc_say_word(_session,
                                                         "det",
                                                         "the"))) )
               ? d_internal_desc_say_list(_session,
                                          "det",
                                          d_internal_desc_say_list(
                                              _session,
                                              "poss",
                                              d_desc_term_item(of,
                                                               1),
                                              NULL,
                                              NULL),
                                          NULL,
                                          NULL)
               : NULL;
}

/**
 * @brief A saying's clause, its slots filled, as the grammar has it: a count
 *        that is asked "how many", one that is no number with the plural its
 *        noun takes, at least one as the plural alone, and one asked where no
 *        noun follows "what"; and "its line" for the line of it.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _term     the clause, or a part of it.
 * @return the clause, or NULL when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_say_unplain(
    struct dj_desc*            _session,
    const struct dj_desc_term* _term
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS + 1u] =
        { NULL };
    const int                  np = d_desc_term_is(_session,
                                                   _term,
                                                   "np");
    const int                  more = ( (np) &&
                                        (d_desc_term_part(_session,
                                                          _term,
                                                          "plural") == NULL) );
    const struct dj_desc_term* its  = np ? d_internal_desc_say_its(_session,
                                                                   _term)
                                         : NULL;
    size_t                     n  = 0u;

    // a word, a number or a text, or a list too long
    if ( (_term->kind != D_DESC_TERM_LIST) ||
         (_term->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return _term;
    }

    // a count asked with no noun after it: what
    if ( (d_desc_term_is(_session,
                         _term,
                         "wh"))                         &&
         (_term->count == 2u)                           &&
         (_term->items[1]->kind == D_DESC_TERM_SYMBOL)  &&
         (strcmp(d_desc_symbol_text(_session,
                                    _term->items[1]->symbol),
                 "how-many") == 0) )
    {
        return d_internal_desc_say_word(_session,
                                        "wh",
                                        "what");
    }

    // each item
    for (size_t i = 0; i < _term->count; ++i)
    {
        const struct dj_desc_term* item  = _term->items[i];
        const struct dj_desc_term* count = d_desc_term_item(item,
                                                            1);
        const int                  many  = ( (np)                     &&
                                             (d_desc_term_is(_session,
                                                             item,
                                                             "num"))  &&
                                             (count != NULL)          &&
                                             (count->kind ==
                                              D_DESC_TERM_LIST)       &&
                                             (!d_desc_calc_is(_session,
                                                              count)) );

        // whose it is, in its determiner's place and not after it
        if ( (its != NULL) &&
             ( (d_desc_term_is(_session,
                               item,
                               "det")) ||
               (d_desc_term_is(_session,
                               item,
                               "of")) ) )
        {
            items[n]  = its;
            n        += (size_t)d_desc_term_is(_session,
                                               item,
                                               "det");

            continue;
        }

        // how many, or more than two: with the plural
        if ( (!many) ||
             (!d_internal_desc_say_least(_session,
                                         count)) )
        {
            items[n++] = ( (many) &&
                           (d_desc_term_is(_session,
                                           count,
                                           "wh")) )
                ? d_internal_desc_say_word(_session,
                                           "det",
                                           "how-many")
                : d_internal_desc_say_unplain(_session,
                                              item);
        }

        // more than one: its noun's plural
        if ( (many) &&
             (more) )
        {
            items[n++] = d_internal_desc_say_list(_session,
                                                  "plural",
                                                  NULL,
                                                  NULL,
                                                  NULL);
        }
    }

    return d_desc_term_list(_session,
                            items,
                            n);
}

/**
 * @brief A clause with a field more, in the grammar's order.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _clause   the clause, or NULL.
 * @param[in]     _field    the field.
 * @return the clause; NULL for NULL, one too long, or a spent scratch.
 */
static const struct dj_desc_term*
d_internal_desc_say_with(
    struct dj_desc*            _session,
    const struct dj_desc_term* _clause,
    const struct dj_desc_term* _field
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS + 1u] =
        { NULL };

    // no clause, or one too long
    if ( (_clause == NULL)  ||
         (_field == NULL)   ||
         (_clause->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return NULL;
    }

    memcpy((void*)items,
           (const void*)_clause->items,
           sizeof(*items) * _clause->count);
    items[_clause->count] = _field;
    d_desc_internal_clause_order(_session,
                                 items,
                                 (size_t)_clause->count + 1u);

    return d_desc_term_list(_session,
                            items,
                            (size_t)_clause->count + 1u);
}

/**
 * @brief Whether a saying may say a fact or an action of a sentence.
 *
 * @param[in] _saying  the saying.
 * @param[in] _head    what the sentence is: "statement", "question" or
 *                     "command".
 * @param[in] _ruling  1 in a rule, whose actions are said as statements.
 * @return 1 when it may, else 0.
 */
static int
d_internal_desc_say_may(
    const struct dj_internal_desc_saying* _saying,
    const char*                           _head,
    int                                   _ruling
)
{
    // a command: one that tells an action
    if (_head[0] == 'c')
    {
        return ( (_saying->mood == D_INTERNAL_DESC_MOOD_COMMAND) &&
                 (_saying->gives == D_INTERNAL_DESC_GIVES_ACT) ) ? 1 : 0;
    }

    // a question: a fact said, or a question that asks it
    if ( (_head[0] == 'q')                                 &&
         (_saying->mood == D_INTERNAL_DESC_MOOD_QUESTION)  &&
         (_saying->gives == D_INTERNAL_DESC_GIVES_ASKED) )
    {
        return 1;
    }

    // a fact said, or, in a rule, an action
    return ( (_saying->mood == D_INTERNAL_DESC_MOOD_STATEMENT) &&
             ( (_saying->gives == D_INTERNAL_DESC_GIVES_FACT) ||
               ( (_ruling) &&
                 (_saying->gives == D_INTERNAL_DESC_GIVES_ACT) ) ) ) ? 1 : 0;
}

/**
 * @brief The field that says what is said round a fact: (not), (tense past),
 *        (modal can), (aspect perfect), or, by any other name, how often,
 *        (freq always).
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _form  the fact, with an operator round it or none.
 * @return the field, or NULL where nothing is said round it.
 */
static const struct dj_desc_term*
d_internal_desc_say_round(
    struct dj_internal_desc_told* _s,
    const struct dj_desc_term*    _form
)
{
    static const char* const   tenses[]  = { "past", "future", NULL };
    static const char* const   aspects[] = { "perfect", "progressive",
                                             "habitual", "prospective", NULL };
    static const char* const   modals[]  = { "can", "could", "may", "might",
                                             "must", "shall", "should", "will",
                                             "would", NULL };
    static const char* const*  lists[]   = { tenses, aspects, modals };
    static const char* const   tags[]    = { "tense", "aspect", "modal" };
    const struct dj_desc_term* inside    = d_desc_term_item(_form,
                                                            1);
    const char*                tag       = d_internal_desc_say_tag(_s->session,
                                                                   _form);

    // not one thing round another
    if ( (inside == NULL)      ||
         (_form->count != 2u)  ||
         (inside->kind != D_DESC_TERM_LIST) )
    {
        return NULL;
    }

    // not so
    if (strcmp(tag,
               "not") == 0)
    {
        return d_internal_desc_say_list(_s->session,
                                        "not",
                                        NULL,
                                        NULL,
                                        NULL);
    }

    // a fact or an action by its name
    for (size_t i = 0; i < _s->logic->atom_count; ++i)
    {
        if (strcmp(tag,
                   _s->logic->atoms[i].name) == 0)
        {
            return NULL;
        }
    }

    // a tense, an aspect or a modal
    for (size_t k = 0; k < 3u; ++k)
    {
        for (size_t i = 0; lists[k][i] != NULL; ++i)
        {
            if (strcmp(tag,
                       lists[k][i]) == 0)
            {
                return d_internal_desc_say_word(_s->session,
                                                tags[k],
                                                tag);
            }
        }
    }

    return d_internal_desc_say_word(_s->session,
                                    "freq",
                                    tag);
}

/**
 * @brief The first slot in a term.
 *
 * @param[in] _term  the term.
 * @param[in] _none  what is given for none.
 * @return the slot, by its number, or _none.
 */
static size_t
d_internal_desc_say_slot(
    const struct dj_desc_term* _term,
    size_t                     _none
)
{
    size_t slot = (_term->kind == D_DESC_TERM_SLOT) ? _term->symbol : _none;

    // each item of a list
    for (size_t i = 0;
         ( (slot == _none)                    &&
           (_term->kind == D_DESC_TERM_LIST)  &&
           (i < _term->count) );
         ++i)
    {
        slot = d_internal_desc_say_slot(_term->items[i],
                                        _none);
    }

    return slot;
}

/**
 * @brief What a clause that is not so is about, said so that it says it: of
 *        some, none of them, "no cart is parked"; of every one, not every one;
 *        several, each as one of them is with "not" after them.
 *
 * @param[in,out] _s    the saying.
 * @param[in]     _arg  the argument.
 * @param[out]    _no   1 where it says that it is not so itself, else 0.
 * @return the argument.
 */
static const struct dj_desc_term*
d_internal_desc_say_none(
    struct dj_internal_desc_told* _s,
    const struct dj_desc_term*    _arg,
    int*                          _no
)
{
    const char* tag = d_internal_desc_say_tag(_s->session,
                                              _arg);

    *_no = ( (strcmp(tag,
                     "some") == 0) ||
             (strcmp(tag,
                     "every") == 0) );

    return (*_no) ? d_internal_desc_say_list(_s->session,
                                             (tag[0] == 's') ? "no"
                                                             : "not-every",
                                             d_desc_term_item(_arg,
                                                              1),
                                             d_desc_term_item(_arg,
                                                              2),
                                             NULL)
           : ( (strcmp(tag,
                       "and") == 0) ||
               (strcmp(tag,
                       "or") == 0) ) ? d_desc_internal_logic_turn(_s->session,
                                                                  _arg)
                                     : _arg;
}

/**
 * @brief One of a saying's clauses, its slots filled by the arguments its form
 *        bound; where it is not so, by what it is about, "no cart is parked",
 *        "not every cart is parked", or, where that is one thing, by "not".
 *
 * @note "A cart is not parked" is of one of them, and says that not every cart
 *       is (d_internal_desc_form_scope); what is so of not one is said of none.
 *
 * @param[in,out] _s       the saying: whether "not" is said round the clause.
 * @param[in]     _saying  which of the domain's it is.
 * @param[in,out] _bound   each slot's argument; then what says it.
 * @param[in]     _not     1 where its form is not so, else 0.
 * @return the clause, or NULL where an argument has no words.
 */
static const struct dj_desc_term*
d_internal_desc_say_filled(
    struct dj_internal_desc_told*         _s,
    const struct dj_internal_desc_saying* _saying,
    const struct dj_desc_term**           _bound,
    int                                   _not
)
{
    const struct dj_desc_term* clause = NULL;
    const struct dj_desc_term* about  = d_desc_term_item(
        _saying->pattern,
        d_desc_internal_logic_subject(_s->session,
                                      _saying->pattern));
    const size_t               at     = (about != NULL)
        ? d_internal_desc_say_slot(about,
                                   _saying->count) : _saying->count;
    const int                  due    = (_s->none == D_INTERNAL_DESC_NONE_DUE);
    const int                  no     = (_not != due);
    int                        said   = 0;

    // each the other way round under a "not" the saying's own form has
    for (size_t k = 0;
         ( (k < _saying->count) &&
           (d_desc_term_is(_s->session,
                           _saying->means,
                           "not")) );
         ++k)
    {
        _bound[k] = (_bound[k] != NULL)
                        ? d_desc_internal_logic_turn(_s->session,
                                                     _bound[k])
                        : NULL;
    }

    // what it is about says that it is not so
    if ( (no)                   &&
         (at < _saying->count)  &&
         (_bound[at] != NULL) )
    {
        _bound[at] = d_internal_desc_say_none(_s,
                                              _bound[at],
                                              &said);
    }

    // each argument said
    for (size_t k = 0; k < _saying->count; ++k)
    {
        _bound[k] = (_bound[k] != NULL) ? d_internal_desc_say_arg(
                                              _s,
                                              _saying->kinds[k],
                                              _bound[k])
                                        : NULL;
    }

    clause = d_desc_internal_logic_fill(_s->session,
                                        _saying->pattern,
                                        _bound,
                                        0u);
    clause = (clause != NULL) ? d_internal_desc_say_unplain(_s->session,
                                                            clause)
                              : NULL;

    // said, or none to say: none is said round it
    if ( (due) &&
         ( (said) ||
           (!no) ) )
    {
        _s->none = D_INTERNAL_DESC_NONE_SAID;
    }

    return ( (clause == NULL)  ||
             (!no)             ||
             (said)            ||
             (due) )
               ? clause
               : d_internal_desc_say_with(_s->session,
                                          clause,
                                          d_internal_desc_say_list(_s->session,
                                                                   "not",
                                                                   NULL,
                                                                   NULL,
                                                                   NULL));
}

/*
d_internal_desc_say_next
  Each saying that may say it, in order: one whose form it is, or is not it with
"not"; then what is said round it, a field more on the clause of what is inside,
but a "not" that the clause says itself.
*/
static const struct dj_desc_term*
d_internal_desc_say_next(
    struct dj_internal_desc_told* _s,
    const char*                   _head,
    const struct dj_desc_term*    _form,
    size_t*                       _skip
)
{
    const struct dj_desc_term* field  = d_internal_desc_say_round(_s,
                                                                  _form);
    const struct dj_desc_term* ways[2] = { _form, NULL };
    const struct dj_desc_term* inside  = NULL;
    const int                  none    = _s->none;
    const int                  isnt    = d_desc_term_is(_s->session,
                                                        _form,
                                                        "not");

    // it, and that it is not so
    ways[1] = isnt
        ? d_desc_term_item(_form,
                           1)
        : d_internal_desc_say_list(_s->session,
                                   "not",
                                   _form,
                                   NULL,
                                   NULL);

    // each saying of the sentence's kind, each way
    for (size_t i = 0; i < 2u * _s->logic->said; ++i)
    {
        const struct dj_internal_desc_saying* s =
            &_s->logic->sayings[i / 2u];
        const struct dj_desc_term*            bound[D_CFG_DESC_SLOTS + 1] =
            { NULL };
        const struct dj_desc_term*            clause = NULL;

        // not one that may say it so
        if ( (!d_internal_desc_say_may(s,
                                       _head,
                                       _s->ruling))  ||
             (ways[i % 2u] == NULL)                  ||
             (!d_internal_desc_say_same(s->means,
                                        ways[i % 2u],
                                        bound)) )
        {
            continue;
        }

        _s->none = none;
        clause   = d_internal_desc_say_filled(_s,
                                              s,
                                              bound,
                                              (int)(i % 2u));

        // this one, or the next where it is passed over
        if ( (clause != NULL) &&
             (*_skip == 0u) )
        {
            return clause;
        }

        *_skip -= (clause != NULL) ? 1u : 0u;
    }

    // nothing round it, or "not" twice, which no form has
    if ( (field == NULL) ||
         ( (isnt) &&
           (none != D_INTERNAL_DESC_NONE_NOT) ) )
    {
        return NULL;
    }

    // what is inside, "not" round it where it is
    _s->none = isnt ? D_INTERNAL_DESC_NONE_DUE : none;
    inside   = d_internal_desc_say_next(_s,
                                        _head,
                                        d_desc_term_item(_form,
                                                         1),
                                        _skip);

    // which says that it is not so itself
    if ( (isnt) &&
         (_s->none == D_INTERNAL_DESC_NONE_SAID) )
    {
        _s->none = none;

        return inside;
    }

    _s->none = isnt ? none : _s->none;

    return d_internal_desc_say_with(_s->session,
                                    inside,
                                    field);
}


//==============================================================================
// 3.  A SENTENCE SAID
//==============================================================================

/**
 * @brief (HEAD A) of a sentence said.
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _head  the head's name.
 * @param[in]     _a     what is in it, or NULL.
 * @return the list; NULL for NULL, or a spent scratch.
 */
static const struct dj_desc_term*
d_internal_desc_say_under(
    struct dj_internal_desc_told* _s,
    const char*                   _head,
    const struct dj_desc_term*    _a
)
{
    return (_a != NULL) ? d_internal_desc_say_list(_s->session,
                                                   _head,
                                                   _a,
                                                   NULL,
                                                   NULL)
                        : NULL;
}

/**
 * @brief Whether a sentence says a form: it means the form, and a construction
 *        writes it.
 *
 * @param[in,out] _s         the saying.
 * @param[in]     _sentence  the sentence, a meaning, or NULL.
 * @param[in]     _form      the form, its head among it.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_say_holds(
    struct dj_internal_desc_told* _s,
    const struct dj_desc_term*    _sentence,
    const struct dj_desc_term*    _form
)
{
    struct dj_arena* const     scratch = _s->session->scratch;
    const struct dj_arena_mark mark    = d_arena_mark_get(scratch);
    const struct dj_desc_term* back    = NULL;
    const struct dj_desc_term* it      = d_desc_term_item(_s->it,
                                                          1);
    const size_t               kind    = (it != NULL)
        ? d_desc_internal_logic_named(_s->logic,
                                      d_desc_symbol_text(_s->session,
                                                         it->symbol)) + 1u
        : 0u;
    const int                  holds   = (
        (_sentence != NULL)                              &&
        (_form != NULL)                                  &&
        (d_desc_internal_logic_back(_s->session,
                                    _s->logic,
                                    _sentence,
                                    _s->given,
                                    kind,
                                    &back,
                                    NULL) == D_DESC_OK)  &&
        (d_desc_term_equal(back,
                           _form))                       &&
        (d_desc_say(_s->session,
                    _sentence,
                    NULL,
                    NULL,
                    0u) != 0u) );

    // what it was read back into is not kept
    (void)d_arena_rewind(scratch,
                         mark);

    return holds;
}

/**
 * @brief A fact's or an action's clause: the first of its sayings that says it.
 *
 * @param[in,out] _s      the saying.
 * @param[in]     _head   what its sentence is.
 * @param[in]     _form   the fact or the action, as it is said.
 * @param[in]     _means  what its sentence means: _form, or the facts it joins
 *                        (d_internal_desc_say_joined).
 * @return the clause, or NULL where none says it.
 */
static const struct dj_desc_term*
d_internal_desc_say_clause(
    struct dj_internal_desc_told* _s,
    const char*                   _head,
    const struct dj_desc_term*    _form,
    const struct dj_desc_term*    _means
)
{
    const struct dj_desc_term* clause = NULL;
    const struct dj_desc_term* whole  = d_internal_desc_say_under(_s,
                                                                  _head,
                                                                  _means);
    const struct dj_arena_mark mark   = d_arena_mark_get(_s->session->scratch);
    size_t                     skip   = 0u;
    size_t                     left   = 0u;

    // each of its sayings, until one says it, the last given back
    do
    {
        (void)d_arena_rewind(_s->session->scratch,
                             mark);
        left   = skip++;
        clause = d_internal_desc_say_next(_s,
                                          _head,
                                          _form,
                                          &left);
    }
    while ( (clause != NULL) &&
            (!d_internal_desc_say_holds(_s,
                                        d_internal_desc_say_under(_s,
                                                                  _head,
                                                                  clause),
                                        whole)) );

    return clause;
}

/**
 * @brief Whether a form is several joined, (and P Q ...) or (or P Q ...).
 *
 * @param[in] _session  the session.
 * @param[in] _form     the form, or NULL.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_say_many(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _form
)
{
    return ( (d_desc_term_is(_session,
                             _form,
                             "and")) ||
             (d_desc_term_is(_session,
                             _form,
                             "or")) ) ? 1 : 0;
}

/**
 * @brief Facts joined that are one but for one thing, as one fact of them all:
 *        (or (top S 5) (top S 6)), (top S (or 5 6)), "is 5 or 6 on top?"; and
 *        joined so under "not", a tense and their like, (not (or ...)).
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _form  the facts, (and P Q ...) or (or P Q ...).
 * @return the fact, or NULL where they differ in more, or none is joined.
 */
static const struct dj_desc_term*
d_internal_desc_say_joined(
    struct dj_internal_desc_told* _s,
    const struct dj_desc_term*    _form
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    const struct dj_desc_term* each[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    const struct dj_desc_term* first = d_desc_term_item(_form,
                                                        1);
    size_t                     at    = 0u;

    // under what is said round them
    if (d_internal_desc_say_round(_s,
                                  _form) != NULL)
    {
        const struct dj_desc_term* const inside = d_internal_desc_say_joined(
            _s,
            first);

        return (inside != NULL)
                   ? d_internal_desc_say_list(_s->session,
                                              d_internal_desc_say_tag(
                                                  _s->session,
                                                  _form),
                                              inside,
                                              NULL,
                                              NULL)
                   : NULL;
    }

    // none joined, or one too long
    if ( (!d_internal_desc_say_many(_s->session,
                                    _form))  ||
         (first == NULL)                     ||
         (first->kind != D_DESC_TERM_LIST)   ||
         (first->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return NULL;
    }

    each[0] = _form->items[0];

    // each item of the facts, for the one place they differ
    for (size_t k = 0; k < first->count; ++k)
    {
        size_t others = 0u;

        // each fact's there
        for (size_t i = 1; i < _form->count; ++i)
        {
            const struct dj_desc_term* other = _form->items[i];

            // a fact of another length
            if ( (other->kind != D_DESC_TERM_LIST) ||
                 (other->count != first->count) )
            {
                return NULL;
            }

            others += d_desc_term_equal(other->items[k],
                                        first->items[k]) ? 0u : 1u;
        }

        // two places, or the fact itself
        if ( (others != 0u) &&
             ( (at != 0u) ||
               (k == 0u) ) )
        {
            return NULL;
        }

        at       = (others != 0u) ? k : at;
        items[k] = first->items[k];
    }

    // each one's thing there
    for (size_t i = 1;
         ( (at != 0u) &&
           (i < _form->count) );
         ++i)
    {
        each[i] = _form->items[i]->items[at];
    }

    // all of them one
    if (at == 0u)
    {
        return NULL;
    }

    items[at] = d_desc_term_list(_s->session,
                                 each,
                                 _form->count);

    return (items[at] != NULL) ? d_desc_term_list(_s->session,
                                                  items,
                                                  first->count)
                               : NULL;
}

/**
 * @brief A part of a sentence (d_internal_desc_say_part, below).
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _head  what its sentence is.
 * @param[in]     _form  the part.
 * @return the clause, or what joins or wraps it; NULL where none says it.
 */
static const struct dj_desc_term*
d_internal_desc_say_part(
    struct dj_internal_desc_told* _s,
    const char*                   _head,
    const struct dj_desc_term*    _form
);

/**
 * @brief What is asked among commands, as the command to tell it: "tell me what
 *        is on top", (clause tell (obj (pronoun I)) (that (question C))).
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _fact  the fact asked.
 * @return the clause, or NULL where none says it.
 */
static const struct dj_desc_term*
d_internal_desc_say_told(
    struct dj_internal_desc_told* _s,
    const struct dj_desc_term*    _fact
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* clause  = d_internal_desc_say_part(_s,
                                                                  "question",
                                                                  _fact);

    return (clause == NULL) ? NULL
        : d_internal_desc_say_list(
              session,
              "clause",
              d_desc_term_symbol(session,
                                 "tell"),
              d_internal_desc_say_under(_s,
                                        "obj",
                                        d_internal_desc_say_word(session,
                                                                 "pronoun",
                                                                 "I")),
              d_internal_desc_say_under(_s,
                                        "that",
                                        d_internal_desc_say_under(_s,
                                                                  "question",
                                                                  clause)));
}

/**
 * @brief An action done several times: "push 5 twice", "push 5 three times".
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _head  what its sentence is.
 * @param[in]     _form  (times N A).
 * @return the clause, or NULL where none says the action.
 */
static const struct dj_desc_term*
d_internal_desc_say_times(
    struct dj_internal_desc_told* _s,
    const char*                   _head,
    const struct dj_desc_term*    _form
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* times   = d_desc_term_item(_form,
                                                          1);

    return d_internal_desc_say_with(
        session,
        d_internal_desc_say_part(_s,
                                 _head,
                                 d_desc_term_item(_form,
                                                  2)),
        d_desc_term_equal(times,
                          d_desc_term_integer(session,
                                              2))
            ? d_internal_desc_say_word(session,
                                       "adv",
                                       "twice")
            : d_internal_desc_say_under(_s,
                                        "times",
                                        d_internal_desc_say_under(_s,
                                                                  "num",
                                                                  times)));
}

/**
 * @brief Clauses joined that are one but for one part, as one clause with that
 *        part of them all: "it is full or it is open", "it is full or open".
 *
 * @param[in,out] _s       the saying.
 * @param[in]     _head    what their sentence is.
 * @param[in]     _joined  the clauses, (and C ...) or (or C ...).
 * @param[in]     _means   what the sentence is to mean, its head and all: "it
 *                         is not full and open" is not that it is neither.
 * @return the clause, or the clauses as they were.
 */
static const struct dj_desc_term*
d_internal_desc_say_merged(
    struct dj_internal_desc_told* _s,
    const char*                   _head,
    const struct dj_desc_term*    _joined,
    const struct dj_desc_term*    _means
)
{
    const struct dj_desc_term* one  = d_internal_desc_say_joined(_s,
                                                                 _joined);
    const struct dj_desc_term* parts[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    const char*                head = "";

    // not one but for one part, or too long
    if ( (one == NULL) ||
         (one->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return _joined;
    }

    // each part of the clause, for the one that is several
    for (size_t i = 0; i < one->count; ++i)
    {
        const struct dj_desc_term* several = one->items[i];

        items[i] = several;

        // one part of all the clauses
        if (!d_internal_desc_say_many(_s->session,
                                      several))
        {
            continue;
        }

        parts[0] = several->items[0];
        head     = d_internal_desc_say_tag(_s->session,
                                           several->items[1]);

        // each clause's: of one name, and one thing in it
        for (size_t k = 1; k < several->count; ++k)
        {
            // another's name, or more
            if ( (strcmp(d_internal_desc_say_tag(_s->session,
                                                 several->items[k]),
                         head) != 0) ||
                 (several->items[k]->count != 2u) )
            {
                return _joined;
            }

            parts[k] = several->items[k]->items[1];
        }

        items[i] = d_internal_desc_say_list(_s->session,
                                            head,
                                            d_desc_term_list(_s->session,
                                                             parts,
                                                             several->count),
                                            NULL,
                                            NULL);
    }

    one = d_desc_term_list(_s->session,
                           items,
                           one->count);

    return d_internal_desc_say_holds(_s,
                                     d_internal_desc_say_under(_s,
                                                               _head,
                                                               one),
                                     _means) ? one : _joined;
}

/**
 * @brief Whether a form's head says that what follows is under a condition:
 *        (if P A), (when P A), (whenever P A) or (unless P A).
 *
 * @param[in] _tag  the form's head.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_say_is_under(
    const char* _tag
)
{
    static const char* const under[] = { "if", "when", "whenever", "unless" };

    // each such head
    for (size_t i = 0; i < sizeof(under) / sizeof(under[0]); ++i)
    {
        if (strcmp(_tag,
                   under[i]) == 0)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Several that are not so, as one clause of them all: (not (or P Q)),
 *        "the cart is not full or open".
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _head  what its sentence is.
 * @param[in]     _form  the form, or NULL.
 * @return the clause; NULL where none says it, or it is another form.
 */
static const struct dj_desc_term*
d_internal_desc_say_neither(
    struct dj_internal_desc_told* _s,
    const char*                   _head,
    const struct dj_desc_term*    _form
)
{
    const struct dj_desc_term* const several = d_desc_term_is(_s->session,
                                                              _form,
                                                              "not")
        ? d_desc_term_item(_form,
                           1) : NULL;
    const struct dj_desc_term*       items[D_INTERNAL_DESC_LOGIC_ITEMS] =
        { NULL };
    const struct dj_desc_term*       clause = NULL;

    // not several that are not so, or too many
    if ( (several == NULL)                     ||
         (!d_internal_desc_say_many(_s->session,
                                    several))  ||
         (several->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return NULL;
    }

    items[0] = several->items[0];

    // each, not so
    for (size_t i = 1; i < several->count; ++i)
    {
        items[i] = d_internal_desc_say_part(
            _s,
            _head,
            d_internal_desc_say_under(_s,
                                      "not",
                                      several->items[i]));

        // one nothing says
        if (items[i] == NULL)
        {
            return NULL;
        }
    }

    clause = d_internal_desc_say_merged(_s,
                                        _head,
                                        d_desc_term_list(_s->session,
                                                         items,
                                                         several->count),
                                        d_internal_desc_say_under(_s,
                                                                  _head,
                                                                  _form));

    return d_desc_term_is(_s->session,
                          clause,
                          "clause") ? clause : NULL;
}

/**
 * @brief Several facts as one clause: those that differ in one thing as one
 *        fact of them all, or those that are not so as neither.
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _head  what its sentence is.
 * @param[in]     _form  the facts, or NULL.
 * @return the clause, or NULL where none says it, or it is one fact.
 */
static const struct dj_desc_term*
d_internal_desc_say_at_once(
    struct dj_internal_desc_told* _s,
    const char*                   _head,
    const struct dj_desc_term*    _form
)
{
    const struct dj_desc_term* joined = (_form != NULL)
        ? d_internal_desc_say_joined(_s,
                                     _form) : NULL;

    joined = (joined != NULL) ? d_internal_desc_say_clause(_s,
                                                           _head,
                                                           joined,
                                                           _form) : NULL;

    return (joined != NULL) ? joined
        : d_internal_desc_say_neither(_s,
                                      _head,
                                      _form);
}

/*
d_internal_desc_say_part
  Several joined, one under another, one not to be done, one done several times,
one that a command asks, or a fact or an action alone.
*/
static const struct dj_desc_term*
d_internal_desc_say_part(
    struct dj_internal_desc_told* _s,
    const char*                   _head,
    const struct dj_desc_term*    _form
)
{
    struct dj_desc*            session = _s->session;
    const char*                tag     = d_internal_desc_say_tag(session,
                                                                 _form);
    const int                  told    = (_head[0] == 'c');
    const int                  given   = _s->given;
    const struct dj_desc_term* joined  = NULL;
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };
    size_t                     n       = 0u;
    const int                  many    = d_internal_desc_say_many(session,
                                                                  _form);
    const int                  under   = d_internal_desc_say_is_under(tag);

    // asked among commands: "tell me what is on top"
    if ( (told) &&
         (strcmp(tag,
                 "question") == 0) )
    {
        return d_internal_desc_say_told(_s,
                                        d_desc_term_item(_form,
                                                         1));
    }

    joined = told ? NULL : d_internal_desc_say_at_once(_s,
                                                       _head,
                                                       _form);

    // several facts said as one
    if (joined != NULL)
    {
        return joined;
    }

    // a fact or an action, or one that is no form
    if ( (_form == NULL)                               ||
         (_form->count > D_INTERNAL_DESC_LOGIC_ITEMS)  ||
         ( (!many)                   &&
           ( (!under) ||
             (_form->count != 3u) )  &&
           ( (!told) ||
             ( (strcmp(tag,
                       "not") != 0) &&
               (strcmp(tag,
                       "times") != 0) ) ) ) )
    {
        return (_form != NULL) ? d_internal_desc_say_clause(_s,
                                                            _head,
                                                            _form,
                                                            _form)
                               : NULL;
    }

    // done several times
    if (tag[0] == 't')
    {
        return d_internal_desc_say_times(_s,
                                         _head,
                                         _form);
    }

    items[0] = _form->items[0];

    // each said, a condition as a statement is, but no rule
    for (n = 1; n < _form->count; ++n)
    {
        _s->given = ( (given) ||
                      ( (under) &&
                        (n == 1u) ) );
        items[n]  = d_internal_desc_say_part(_s,
                                             ( (under) &&
                                               (n == 1u) ) ? "statement"
                                                           : _head,
                                             _form->items[n]);
        _s->given = given;

        // one nothing says
        if (items[n] == NULL)
        {
            return NULL;
        }
    }

    return ( (many) &&
             (!told) )
        ? d_internal_desc_say_merged(_s,
                                     _head,
                                     d_desc_term_list(session,
                                                      items,
                                                      n),
                                     d_internal_desc_say_under(_s,
                                                               _head,
                                                               _form))
        : d_desc_term_list(session,
                           items,
                           n);
}

/**
 * @brief A term with the first place a part of it has given to another.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _term     the term.
 * @param[in]     _from     the part.
 * @param[in]     _to       what takes its place.
 * @param[in,out] _done     1 once it has.
 * @return the term; NULL for a spent scratch, or no _to.
 */
static const struct dj_desc_term*
d_internal_desc_say_swap(
    struct dj_desc*            _session,
    const struct dj_desc_term* _term,
    const struct dj_desc_term* _from,
    const struct dj_desc_term* _to,
    int*                       _done
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS] = { NULL };

    // the part
    if ( (!*_done) &&
         (d_desc_term_equal(_term,
                            _from)) )
    {
        *_done = 1;

        return _to;
    }

    // a word, a number or a text, a list too long, or one after the part
    if ( (*_done)                           ||
         (_term->kind != D_DESC_TERM_LIST)  ||
         (_term->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return _term;
    }

    // each item
    for (size_t i = 0; i < _term->count; ++i)
    {
        items[i] = d_internal_desc_say_swap(_session,
                                            _term->items[i],
                                            _from,
                                            _to,
                                            _done);

        // no memory
        if (items[i] == NULL)
        {
            return NULL;
        }
    }

    return (*_done) ? d_desc_term_list(_session,
                                       items,
                                       _term->count)
                    : _term;
}

/**
 * @brief A clause that says who does a thing, as what is done to that has it:
 *        "a driver drives the cart", "the cart is driven by a driver".
 *
 * @param[in,out] _session  the session.
 * @param[in]     _clause   the clause.
 * @param[in]     _whose    what it is to be about.
 * @return the clause; as it is where it is not what is done to, or there is no
 *         one who does it.
 */
static const struct dj_desc_term*
d_internal_desc_say_passive(
    struct dj_desc*            _session,
    const struct dj_desc_term* _clause,
    const struct dj_desc_term* _whose
)
{
    const struct dj_desc_term* items[D_INTERNAL_DESC_LOGIC_ITEMS + 1u] =
        { NULL };
    const struct dj_desc_term* who = d_desc_term_part(_session,
                                                      _clause,
                                                      "subj");
    size_t                     n   = 0u;

    // not so said, or too long to be
    if ( (_whose == NULL)                                ||
         (who == NULL)                                   ||
         (_clause->count > D_INTERNAL_DESC_LOGIC_ITEMS)  ||
         (!d_desc_term_equal(_whose,
                             d_desc_term_item(d_desc_term_part(_session,
                                                               _clause,
                                                               "obj"),
                                              1))) )
    {
        return _clause;
    }

    // all but who does it, then by whom
    for (size_t i = 0; i < _clause->count; ++i)
    {
        if (_clause->items[i] != who)
        {
            items[n++] = _clause->items[i];
        }
    }

    items[n++] = d_internal_desc_say_word(_session,
                                          "voice",
                                          "passive");
    items[n++] = d_internal_desc_say_list(_session,
                                          "by",
                                          d_desc_term_item(who,
                                                           1),
                                          NULL,
                                          NULL);

    return d_desc_term_list(_session,
                            items,
                            n);
}

/**
 * @brief A rule's clause: its fact or action said as a statement of what the
 *        rule is of, with the modal of its force: "each stack must hold 5",
 *        "no stack may hold 5" (DS101 A).
 *
 * @param[in,out] _s      the saying.
 * @param[in]     _rule   the rule, (rule Q FORCE P COND ...).
 * @param[in]     _force  its force.
 * @param[in]     _skip   how many of the fact's sayings to pass over.
 * @return the clause, or NULL when it has no more.
 */
static const struct dj_desc_term*
d_internal_desc_say_ruled(
    struct dj_internal_desc_told* _s,
    const struct dj_desc_term*    _rule,
    const char*                   _force,
    size_t                        _skip
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* of      = _rule->items[1];
    const struct dj_desc_term* named   = d_desc_term_item(of,
                                                          1);
    const int                  none    = ( (strcmp(_force,
                                                   "cannot") == 0) &&
                                           (d_desc_term_is(session,
                                                           of,
                                                           "each")) );
    const struct dj_desc_term* joined  = d_internal_desc_say_joined(
        _s,
        _rule->items[3]);
    const struct dj_desc_term* clause  = d_internal_desc_say_next(
        _s,
        "statement",
        (joined != NULL) ? joined : _rule->items[3],
        &_skip);
    const struct dj_desc_term* whose   = NULL;
    unsigned                   kind    = 0u;
    int                        done    = 0;

    // no clause
    if (clause == NULL)
    {
        return NULL;
    }

    // its kind, by its name
    while ( (kind + 1u < _s->logic->kind_count) &&
            ( (named == NULL)                      ||
              (named->kind != D_DESC_TERM_SYMBOL)  ||
              (strcmp(_s->logic->kinds[kind].name,
                      d_desc_symbol_text(session,
                                         named->symbol)) != 0) ) )
    {
        ++kind;
    }

    // the one it is of, as the clause says it; "the gate", which is no slot,
    // is not there
    whose = d_internal_desc_say_arg(
        _s,
        kind,
        d_internal_desc_say_list(session,
                                 "the",
                                 named,
                                 NULL,
                                 NULL));

    // what the rule is of in its place, and first; where each cannot, that none
    // may
    clause = d_internal_desc_say_passive(session,
                                         clause,
                                         whose);
    clause = d_internal_desc_say_with(
        session,
        (whose == NULL) ? clause
            : d_internal_desc_say_swap(
                  session,
                  clause,
                  whose,
                  d_internal_desc_say_arg(
                      _s,
                      kind,
                      none ? d_internal_desc_say_list(session,
                                                      "no",
                                                      named,
                                                      d_desc_term_item(of,
                                                                       2),
                                                      NULL)
                           : of),
                  &done),
        d_internal_desc_say_word(session,
                                 "modal",
                                 (_force[0] == 'm') ? ( (_force[1] == 'a')
                                                            ? "may" : "must" )
                                 : none             ? "may"
                                                    : "can"));

    // must not, cannot
    return ( (strcmp(_force,
                     "must-not") == 0) ||
             ( (_force[0] == 'c') &&
               (!none) ) )
               ? d_internal_desc_say_with(session,
                                          clause,
                                          d_internal_desc_say_list(session,
                                                                   "not",
                                                                   NULL,
                                                                   NULL,
                                                                   NULL))
               : clause;
}

/**
 * @brief Within how long a rule's action is to be done: (within 3 turn),
 *        "within three turns".
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _cond  the condition.
 * @return the field that says it.
 */
static const struct dj_desc_term*
d_internal_desc_say_within(
    struct dj_internal_desc_told* _s,
    const struct dj_desc_term*    _cond
)
{
    return d_internal_desc_say_under(
        _s,
        "within",
        d_internal_desc_say_list(_s->session,
                                 "np",
                                 d_desc_term_item(_cond,
                                                  2),
                                 d_internal_desc_say_under(_s,
                                                           "num",
                                                           d_desc_term_item(
                                                               _cond,
                                                               1)),
                                 NULL));
}

/**
 * @brief A rule with no condition said, as the first of its fact's sayings
 *        that says it.
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _rule  the rule, (rule Q FORCE P).
 * @return the clause, or NULL where none says it.
 */
static const struct dj_desc_term*
d_internal_desc_say_alone(
    struct dj_internal_desc_told* _s,
    const struct dj_desc_term*    _rule
)
{
    const char* const          force  = d_desc_symbol_text(
        _s->session,
        _rule->items[2]->symbol);
    const struct dj_desc_term* clause = NULL;
    const struct dj_arena_mark mark   = d_arena_mark_get(_s->session->scratch);
    size_t                     skip   = 0u;

    // each of its fact's sayings, until one says the rule, the last given back
    do
    {
        (void)d_arena_rewind(_s->session->scratch,
                             mark);
        _s->ruling = D_INTERNAL_DESC_RULING_CLAUSE;
        clause     = d_internal_desc_say_ruled(_s,
                                               _rule,
                                               force,
                                               skip++);
        _s->ruling = D_INTERNAL_DESC_RULING_NOT;
    }
    while ( (clause != NULL) &&
            (!d_internal_desc_say_holds(_s,
                                        d_internal_desc_say_under(_s,
                                                                  "statement",
                                                                  clause),
                                        _rule)) );

    return clause;
}

/**
 * @brief A rule with no condition whose fact is several, as one clause of them:
 *        "each cart must be full or open".
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _rule  the rule, (rule Q FORCE (or P ...)).
 * @return the clause, or NULL where none says it.
 */
static const struct dj_desc_term*
d_internal_desc_say_severally(
    struct dj_internal_desc_told* _s,
    const struct dj_desc_term*    _rule
)
{
    const struct dj_desc_term* const several = _rule->items[3];
    const struct dj_desc_term*       items[D_INTERNAL_DESC_LOGIC_ITEMS] =
        { NULL };
    const struct dj_desc_term*       one[4] = { NULL };
    const struct dj_desc_term*       clause = NULL;

    // one, or too many
    if ( (!d_internal_desc_say_many(_s->session,
                                    several)) ||
         (several->count > D_INTERNAL_DESC_LOGIC_ITEMS) )
    {
        return NULL;
    }

    items[0] = several->items[0];
    one[0]   = _rule->items[0];
    one[1]   = _rule->items[1];
    one[2]   = _rule->items[2];

    // the rule of each
    for (size_t i = 1; i < several->count; ++i)
    {
        one[3]   = several->items[i];
        items[i] = d_internal_desc_say_alone(_s,
                                             d_desc_term_list(_s->session,
                                                              one,
                                                              4u));

        // one nothing says
        if (items[i] == NULL)
        {
            return NULL;
        }
    }

    clause = d_internal_desc_say_merged(_s,
                                        "statement",
                                        d_desc_term_list(_s->session,
                                                         items,
                                                         several->count),
                                        _rule);

    return d_desc_term_is(_s->session,
                          clause,
                          "clause") ? clause : NULL;
}

/**
 * @brief What a rule is of, as its condition says "it": "each cart must be open
 *        unless it is full".
 *
 * @note One that does what it is told is as a person is, and is not "it": "each
 *       driver must park the cart after the driver drives the cart".
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _name  its kind's name.
 * @return (the K); or NULL for one that is told to do a thing, (you K), or a
 *         spent scratch.
 */
static const struct dj_desc_term*
d_internal_desc_say_as_it(
    struct dj_internal_desc_told* _s,
    const struct dj_desc_term*    _name
)
{
    // each saying of an action
    for (size_t i = 0; i < _s->logic->said; ++i)
    {
        const struct dj_internal_desc_saying* saying = &_s->logic->sayings[i];

        // each of what it is of
        for (size_t k = 1;
             ( (saying->gives == D_INTERNAL_DESC_GIVES_ACT)  &&
               (saying->means != NULL)                       &&
               (k < saying->means->count) );
             ++k)
        {
            // told to do it
            if ( (d_desc_term_is(_s->session,
                                 saying->means->items[k],
                                 "you")) &&
                 (d_desc_term_equal(d_desc_term_item(saying->means->items[k],
                                                     1),
                                    _name)) )
            {
                return NULL;
            }
        }
    }

    return d_internal_desc_say_list(_s->session,
                                    "the",
                                    _name,
                                    NULL,
                                    NULL);
}

/**
 * @brief A rule of each thing that something is so of, said as what must be
 *        when it is so of one: "when a cart is full, it must be open", for
 *        (rule (each cart) must (open (the cart)) (when (full (the cart)))).
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _rule  the rule, (rule Q FORCE P COND ...).
 * @return the clause under its condition; NULL for another rule, or one that
 *         is not said so.
 */
static const struct dj_desc_term*
d_internal_desc_say_when(
    struct dj_internal_desc_told* _s,
    const struct dj_desc_term*    _rule
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* named   = d_desc_term_item(_rule->items[1],
                                                          1);
    const struct dj_desc_term* items[4] = { NULL };
    const struct dj_desc_term* one     = NULL;
    const struct dj_desc_term* clause  = NULL;
    const struct dj_desc_term* given   = NULL;
    const struct dj_desc_term* it      = NULL;
    size_t                     kind    = 0u;
    int                        done    = 0;

    // not each of a kind, under one condition
    if ( (_rule->count != 5u)       ||
         (!d_desc_term_is(session,
                          _rule->items[4],
                          "when"))  ||
         (!d_desc_term_is(session,
                          _rule->items[1],
                          "each"))  ||
         (named == NULL)            ||
         (named->kind != D_DESC_TERM_SYMBOL) )
    {
        return NULL;
    }

    // what must be of the one
    kind     = d_desc_internal_logic_named(_s->logic,
                                           d_desc_symbol_text(session,
                                                              named->symbol));
    items[0] = _rule->items[0];
    items[1] = d_internal_desc_say_list(session,
                                        "the",
                                        named,
                                        NULL,
                                        NULL);
    items[2] = _rule->items[2];
    items[3] = _rule->items[3];
    one      = d_desc_term_list(session,
                                items,
                                4u);

    // no memory, or no kind of the domain's
    if ( (one == NULL) ||
         (kind >= _s->logic->kind_count) )
    {
        return NULL;
    }

    _s->it = d_internal_desc_say_as_it(_s,
                                       named);
    it     = d_internal_desc_say_arg(_s,
                                     (unsigned)kind,
                                     items[1]);
    clause = d_internal_desc_say_alone(_s,
                                       one);
    clause = (clause != NULL) ? clause
                              : d_internal_desc_say_severally(_s,
                                                              one);

    // when what is so is so of one, which the condition names first
    _s->given = 1;
    given     = (clause != NULL) ? d_internal_desc_say_part(
        _s,
        "statement",
        d_desc_term_item(_rule->items[4],
                         1)) : NULL;
    _s->given = 0;
    _s->it    = NULL;
    given     = ( (given != NULL) &&
                  (it != NULL) )
        ? d_internal_desc_say_swap(session,
                                   given,
                                   it,
                                   d_internal_desc_say_arg(
                                       _s,
                                       (unsigned)kind,
                                       d_internal_desc_say_list(
                                           session,
                                           "some",
                                           named,
                                           d_desc_term_item(_rule->items[1],
                                                            2),
                                           NULL)),
                                   &done)
        : NULL;
    clause    = done ? d_internal_desc_say_list(session,
                                                "when",
                                                given,
                                                clause,
                                                NULL) : NULL;

    return d_internal_desc_say_holds(_s,
                                     d_internal_desc_say_under(_s,
                                                               "statement",
                                                               clause),
                                     _rule) ? clause : NULL;
}

/**
 * @brief A rule said: its clause, the first that says it, within how long it is
 *        to be done, and each of its conditions round it.
 *
 * @param[in,out] _s     the saying.
 * @param[in]     _rule  the rule, (rule Q FORCE P COND ...).
 * @return the clause, or what wraps it; NULL where none says it.
 */
static const struct dj_desc_term*
d_internal_desc_say_rule(
    struct dj_internal_desc_told* _s,
    const struct dj_desc_term*    _rule
)
{
    struct dj_desc*            session = _s->session;
    const struct dj_desc_term* force   = d_desc_term_item(_rule,
                                                          2);
    const struct dj_desc_term* clause  = NULL;
    const struct dj_desc_term* bare    = NULL;
    size_t                     skip    = 0u;

    // not a rule's shape
    if ( (_rule->count < 4u) ||
         (force->kind != D_DESC_TERM_SYMBOL) )
    {
        return NULL;
    }

    clause = d_internal_desc_say_when(_s,
                                      _rule);

    // of what its condition names
    if (clause != NULL)
    {
        return clause;
    }

    bare   = d_desc_term_list(session,
                              _rule->items,
                              4u);
    clause = d_internal_desc_say_alone(_s,
                                       bare);
    clause = (clause != NULL) ? clause
                              : d_internal_desc_say_severally(_s,
                                                              bare);

    // each condition: within how long, after what is done, or when
    for (size_t i = 4;
         ( (clause != NULL) &&
           (i < _rule->count) );
         ++i)
    {
        const struct dj_desc_term* cond  = _rule->items[i];
        const struct dj_desc_term* given = NULL;

        // within how long
        if (d_desc_term_is(session,
                           cond,
                           "within"))
        {
            clause = d_internal_desc_say_with(session,
                                              clause,
                                              d_internal_desc_say_within(_s,
                                                                         cond));

            continue;
        }

        // what is done is said as a statement, as a rule's is, and what the
        // rule is of as "it"
        _s->it     = d_internal_desc_say_as_it(
            _s,
            d_desc_term_item(_rule->items[1],
                             1));
        skip       = 0u;
        _s->ruling = d_desc_term_is(session,
                                    cond,
                                    "after") ? D_INTERNAL_DESC_RULING_AFTER
                                             : D_INTERNAL_DESC_RULING_NOT;
        _s->given  = 1;
        given      = (_s->ruling != D_INTERNAL_DESC_RULING_NOT)
            ? d_internal_desc_say_next(_s,
                                       "statement",
                                       d_desc_term_item(cond,
                                                        1),
                                       &skip)
            : d_internal_desc_say_part(_s,
                                       "statement",
                                       d_desc_term_item(cond,
                                                        1));
        _s->given  = 0;
        _s->ruling = D_INTERNAL_DESC_RULING_NOT;
        _s->it     = NULL;
        clause     = (given != NULL)
            ? d_internal_desc_say_list(session,
                                       d_internal_desc_say_tag(session,
                                                               cond),
                                       given,
                                       clause,
                                       NULL)
            : NULL;
    }

    return clause;
}

/*
d_desc_logic_meaning
  A rule's clause, or the part under the form's head, under the head its
sentence has.
*/
const struct dj_desc_term*
d_desc_logic_meaning(
    struct dj_desc*            _session,
    struct dj_desc_logic*      _logic,
    const struct dj_desc_term* _form
)
{
    static const char* const     heads[] = { "statement", "question", "command",
                                             NULL };
    struct dj_internal_desc_told s       = { NULL, NULL, 0, 0, 0, NULL, NULL };
    const char*                  tag     = NULL;

    // nothing to say, or declarations that do not read
    if ( (_session == NULL)  ||
         (_logic == NULL)    ||
         (_form == NULL)     ||
         (d_desc_internal_logic_make(_session,
                                     _logic) != D_DESC_OK) )
    {
        return NULL;
    }

    s.session = _session;
    s.logic   = _logic;
    tag       = d_internal_desc_say_tag(_session,
                                        _form);

    // a rule is said as a statement
    if (strcmp(tag,
               "rule") == 0)
    {
        return d_internal_desc_say_under(&s,
                                         "statement",
                                         d_internal_desc_say_rule(&s,
                                                                  _form));
    }

    // a statement, a question or a command
    for (size_t i = 0; heads[i] != NULL; ++i)
    {
        if (strcmp(tag,
                   heads[i]) == 0)
        {
            return d_internal_desc_say_under(
                &s,
                tag,
                d_internal_desc_say_part(&s,
                                         heads[i],
                                         d_desc_term_item(_form,
                                                          1)));
        }
    }

    return NULL;
}

/*
d_desc_logic_say
  The form's one sentence, as d_desc_say writes a meaning.
*/
size_t
d_desc_logic_say(
    struct dj_desc*             _session,
    struct dj_desc_logic*       _logic,
    const struct dj_desc_term*  _form,
    const struct dj_desc_style* _style,
    char*                       _out,
    size_t                      _capacity
)
{
    const struct dj_desc_term* meaning = d_desc_logic_meaning(_session,
                                                              _logic,
                                                              _form);

    // nothing says it
    if (meaning == NULL)
    {
        // an empty text
        if ( (_out != NULL) &&
             (_capacity != 0u) )
        {
            _out[0] = '\0';
        }

        return 0u;
    }

    return d_desc_say(_session,
                      meaning,
                      _style,
                      _out,
                      _capacity);
}


//==============================================================================
// 4.  WHAT A RECEIVER NEEDS
//==============================================================================

/*
d_desc_logic_answer
  The fact where it is so, else that it is not, (statement P), with (yes) or
(no) after its clause.
*/
const struct dj_desc_term*
d_desc_logic_answer(
    struct dj_desc*            _session,
    struct dj_desc_logic*      _logic,
    const struct dj_desc_term* _fact,
    int                        _holds
)
{
    const struct dj_desc_term* fact    = _fact;
    const struct dj_desc_term* meaning = NULL;

    // no fact
    if ( (_session == NULL) ||
         (_fact == NULL) )
    {
        return NULL;
    }

    // not so: that it is not, or, asked whether it is not, that it is
    if (!_holds)
    {
        fact = d_desc_term_is(_session,
                              _fact,
                              "not") ? d_desc_term_item(_fact,
                                                        1)
                                     : d_internal_desc_say_list(_session,
                                                                "not",
                                                                _fact,
                                                                NULL,
                                                                NULL);
    }

    meaning = d_desc_logic_meaning(_session,
                                   _logic,
                                   d_internal_desc_say_list(_session,
                                                            "statement",
                                                            fact,
                                                            NULL,
                                                            NULL));

    return (meaning != NULL)
               ? d_internal_desc_say_list(_session,
                                          "statement",
                                          meaning->items[1],
                                          d_internal_desc_say_list(
                                              _session,
                                              _holds ? "yes" : "no",
                                              NULL,
                                              NULL,
                                              NULL),
                                          NULL)
               : NULL;
}

/**
 * @brief How many decimal digits a magnitude has.
 *
 * @param[in] _m  the magnitude, above 0.
 * @return its digits.
 */
static int
d_internal_desc_stand_places(
    uint64_t _m
)
{
    int places = 0;

    // a digit at a time
    for (; _m != 0u; _m /= 10u)
    {
        ++places;
    }

    return places;
}

/**
 * @brief Two exact numbers compared, each its digits times a power of ten: by
 *        sign, then by order of magnitude, then digit for digit, written to the
 *        same power of ten, in 19 digits at most, which 64 bits hold.
 *
 * @param[in] _a  one number.
 * @param[in] _b  the other.
 * @return below 0 when _a is less, 0 when they are equal, above 0 when it is
 *         greater.
 */
static int
d_internal_desc_stand_compare(
    const struct dj_desc_number* _a,
    const struct dj_desc_number* _b
)
{
    const int sa    = (_a->digits > 0) - (_a->digits < 0);
    const int sb    = (_b->digits > 0) - (_b->digits < 0);
    uint64_t  ma    = (_a->digits < 0)
                          ? (uint64_t)(-(_a->digits + 1)) + 1u
                          : (uint64_t)_a->digits;
    uint64_t  mb    = (_b->digits < 0)
                          ? (uint64_t)(-(_b->digits + 1)) + 1u
                          : (uint64_t)_b->digits;
    int       ea    = _a->exponent;
    int       eb    = _b->exponent;
    int       order = 0;

    // signs that differ, or both zero
    if ( (sa != sb) ||
         (sa == 0) )
    {
        return (sa > sb) - (sa < sb);
    }

    order = (d_internal_desc_stand_places(ma) + ea) -
            (d_internal_desc_stand_places(mb) + eb);

    // of one order: digit for digit, at the same power of ten
    if (order == 0)
    {
        // the one with more places after its point, given as many
        for (; ea > eb; --ea)
        {
            ma *= 10u;
        }

        // or the other
        for (; eb > ea; --eb)
        {
            mb *= 10u;
        }

        order = (ma > mb) - (ma < mb);
    }

    return (sa > 0) ? ( (order > 0) - (order < 0) )
                    : ( (order < 0) - (order > 0) );
}

/*
d_desc_logic_stands
  A number or a sum: equal to it; (rel OP X), or (rel between X Y), either way
round and each end among them, the number compared with each; some of a kind,
any number.
*/
int
d_desc_logic_stands(
    struct dj_desc*              _session,
    const struct dj_desc_term*   _asked,
    const struct dj_desc_number* _number,
    const struct dj_desc_term**  _about
)
{
    static const char* const   ops[]  = { "=", "<", "<=", ">=", ">", "between",
                                          NULL };
    const struct dj_desc_term* word   = d_desc_term_item(_asked,
                                                         1);
    const int                  rel    = d_desc_term_is(_session,
                                                       _asked,
                                                       "rel");
    const char*                name   = ( (rel)           &&
                                          (word != NULL)  &&
                                          (word->kind == D_DESC_TERM_SYMBOL) )
        ? d_desc_symbol_text(_session,
                             word->symbol)
        : "=";
    int                        cmp[2] = { 0, 0 };
    size_t                     op     = 0u;

    // no part has no value, so far
    if (_about != NULL)
    {
        *_about = NULL;
    }

    // some number: any
    if (d_desc_term_is(_session,
                       _asked,
                       "some"))
    {
        return 1;
    }

    // how it is to stand
    while ( (ops[op] != NULL) &&
            (strcmp(ops[op],
                    name) != 0) )
    {
        ++op;
    }

    // to what: one, or two for between
    for (size_t k = 0; k < ( (op == 5u) ? 2u : 1u ); ++k)
    {
        const struct dj_desc_term* to     = rel ? d_desc_term_item(_asked,
                                                                   k + 2u)
                                                : _asked;
        struct dj_desc_number      value  = { 0, 0, 0u, 0u };
        const int                  status = ( (to != NULL) &&
                                              (ops[op] != NULL) )
            ? d_desc_calc_value(_session,
                                to,
                                &value)
            : D_DESC_CALC_NOT_A_SUM;

        // no exact value
        if (status != D_DESC_CALC_EXACT)
        {
            if (_about != NULL)
            {
                *_about = to;
            }

            return -status;
        }

        cmp[k] = d_internal_desc_stand_compare(_number,
                                               &value);
    }

    // each relation, by its place
    switch (op)
    {
        case 0u:
            return (cmp[0] == 0) ? 1 : 0;

        case 1u:
            return (cmp[0] < 0) ? 1 : 0;

        case 2u:
            return (cmp[0] <= 0) ? 1 : 0;

        case 3u:
            return (cmp[0] >= 0) ? 1 : 0;

        case 4u:
            return (cmp[0] > 0) ? 1 : 0;

        default:
            return ( ( (cmp[0] >= 0) &&
                       (cmp[1] <= 0) ) ||
                     ( (cmp[0] <= 0) &&
                       (cmp[1] >= 0) ) ) ? 1 : 0;
    }
}


//==============================================================================
// 5.  CHECKING
//==============================================================================

// dj_internal_desc_checking
//   struct: a check of a domain's declarations: whose, and where to say what is
// wrong.
struct dj_internal_desc_checking
{
    struct dj_desc*        session;   // the session
    struct dj_desc_logic*  logic;     // the declarations
    char*                  why;       // why they are refused, or NULL
    size_t                 capacity;  // its size in bytes
    char                   said[D_DESC_REPORT_TEXT];
                                      // a form's one sentence
    char                   back[D_DESC_REPORT_TEXT];
                                      // what it reads back as
    struct dj_desc_report  report;    // its reading
};

/**
 * @brief Why a line is refused, said once the last meanings are written.
 *
 * @param[in,out] _c       the check: its why.
 * @param[in]     _line    the line's number.
 * @param[in]     _format  the reason's format, two %s.
 * @param[in]     _a       the first.
 * @param[in]     _b       the second.
 * @return D_DESC_BAD_TEXT.
 */
static int
d_internal_desc_check_why(
    struct dj_internal_desc_checking* _c,
    uint32_t                          _line,
    const char*                       _format,
    const char*                       _a,
    const char*                       _b
)
{
    char said[2u * D_DESC_REPORT_TEXT] = { 0 };

    (void)snprintf(said,
                   sizeof(said),
                   _format,
                   _a,
                   _b);

    // where there is room for it
    if ( (_c->why != NULL) &&
         (_c->capacity != 0u) )
    {
        (void)snprintf(_c->why,
                       _c->capacity,
                       "%s's logic, line %lu: %s",
                       d_desc_pack_name(_c->logic->pack),
                       (unsigned long)_line,
                       said);
    }

    return D_DESC_BAD_TEXT;
}

/**
 * @brief A thing of a kind to check a slot with: 5 and those after it, 2 and
 *        those after it for how many, the domain's own, or, for a name, a text
 *        and anything, what the kind's phrase means.
 *
 * @param[in,out] _c      the check.
 * @param[in]     _kind   the kind, by its place.
 * @param[in]     _place  the slot's place among its template's.
 * @return the thing, or NULL when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_desc_check_thing(
    struct dj_internal_desc_checking* _c,
    unsigned                          _kind,
    size_t                            _place
)
{
    const struct dj_internal_desc_type* kind = &_c->logic->kinds[_kind];

    // by what its things are
    switch (kind->klass)
    {
        case D_INTERNAL_DESC_KIND_NUMBER:
            return d_desc_term_integer(_c->session,
                                       (int64_t)_place + 5);

        case D_INTERNAL_DESC_KIND_WHOLE:
            return d_desc_term_integer(_c->session,
                                       (int64_t)_place + 2);

        case D_INTERNAL_DESC_KIND_WORD:
        case D_INTERNAL_DESC_KIND_TEXT:
        case D_INTERNAL_DESC_KIND_ANY:
            return kind->said;

        default:
            return d_internal_desc_say_word(_c->session,
                                            "the",
                                            kind->name);
    }
}

/**
 * @brief Checks that a form's one sentence reads back to it: written, read
 *        apart and formed as a receiver's would be.
 *
 * @param[in,out] _c     the check.
 * @param[in]     _form  the form, its head among it.
 * @param[in]     _line  the line it is checked for.
 * @return D_DESC_OK, or D_DESC_BAD_TEXT with why.
 */
static int
d_internal_desc_check_form(
    struct dj_internal_desc_checking* _c,
    const struct dj_desc_term*        _form,
    uint32_t                          _line
)
{
    const struct dj_desc_term* back = NULL;

    // the form written, for why
    (void)d_desc_term_write(_c->session,
                            _form,
                            _c->back,
                            sizeof(_c->back));

    // nothing says it
    if (d_desc_logic_say(_c->session,
                         _c->logic,
                         _form,
                         NULL,
                         _c->said,
                         sizeof(_c->said)) == 0u)
    {
        return d_internal_desc_check_why(_c,
                                         _line,
                                         "no template says %s%s",
                                         _c->back,
                                         "");
    }

    // its sentence read, and the first of its readings formed
    if ( (d_desc_internal_read_apart(_c->session,
                                     _c->session->scratch,
                                     _c->said,
                                     strlen(_c->said),
                                     &_c->report) == D_DESC_OK) &&
         (_c->report.count != 0u) )
    {
        (void)d_desc_logic_form(_c->session,
                                _c->logic,
                                _c->report.readings[0].meaning,
                                &back,
                                NULL);
    }

    // the same form
    if ( (back != NULL) &&
         (d_desc_term_equal(back,
                            _form)) )
    {
        return D_DESC_OK;
    }

    // what it reads back as, or nothing
    _c->back[0] = '\0';

    // what it reads back as
    if (back != NULL)
    {
        (void)d_desc_term_write(_c->session,
                                back,
                                _c->back,
                                sizeof(_c->back));
    }

    return d_internal_desc_check_why(_c,
                                     _line,
                                     "its form is said as '%s', which does not "
                                     "read back to it, but to %s",
                                     _c->said,
                                     (back != NULL) ? _c->back : "none");
}

/**
 * @brief Checks that a refuse line's sentence was refused with its message.
 *
 * @param[in,out] _c     the check.
 * @param[in]     _line  the line.
 * @param[in]     _back  the form its sentence had, or NULL for none.
 * @param[in]     _said  why it had none.
 * @return D_DESC_OK, or D_DESC_BAD_TEXT with why.
 */
static int
d_internal_desc_check_refused(
    struct dj_internal_desc_checking*   _c,
    const struct dj_internal_desc_line* _line,
    const struct dj_desc_term*          _back,
    const char*                         _said
)
{
    return ( (_back == NULL) &&
             (strcmp(_said,
                     d_desc_internal_logic_says(_c->session,
                                                _c->logic,
                                                _line->name)) == 0) )
               ? D_DESC_OK
               : d_internal_desc_check_why(_c,
                                           _line->number,
                                           "'%s' is not refused with %s: a "
                                           "line before it reads it",
                                           _line->left,
                                           _line->name);
}

/**
 * @brief Checks a saying: its template's sentence, with a thing of its kind in
 *        each slot, means what its line says, or is refused as it says; and its
 *        form's one sentence reads back to it.
 *
 * @param[in,out] _c       the check.
 * @param[in]     _saying  the saying, by its place.
 * @return D_DESC_OK, or D_DESC_BAD_TEXT with why.
 */
static int
d_internal_desc_check_saying(
    struct dj_internal_desc_checking* _c,
    size_t                            _saying
)
{
    const struct dj_internal_desc_saying* s     =
        &_c->logic->sayings[_saying];
    const struct dj_internal_desc_line*   line  = &_c->logic->lines[s->line];
    struct dj_desc*                       session = _c->session;
    const int                             refuses =
        (s->gives == D_INTERNAL_DESC_GIVES_REFUSAL);
    const char*                           head  =
        (s->mood == D_INTERNAL_DESC_MOOD_COMMAND)    ? "command"
        : (s->mood == D_INTERNAL_DESC_MOOD_QUESTION) ? "question"
                                                     : "statement";
    const struct dj_desc_term*            bound[D_CFG_DESC_SLOTS + 1] =
        { NULL };
    const struct dj_desc_term*            back  = NULL;
    const struct dj_desc_term*            form  = NULL;
    struct dj_desc_reply                  reply = { 0 };

    // an action a statement tells is a rule's alone
    if ( (s->mood == D_INTERNAL_DESC_MOOD_STATEMENT) &&
         (s->gives == D_INTERNAL_DESC_GIVES_ACT) )
    {
        return D_DESC_OK;
    }

    // a thing in each slot
    for (size_t k = 0; k < s->count; ++k)
    {
        bound[k] = d_internal_desc_check_thing(_c,
                                               s->kinds[k],
                                               k);
    }

    // its form, under the head it has
    form = refuses ? NULL
        : d_internal_desc_say_list(
              session,
              (s->gives == D_INTERNAL_DESC_GIVES_ASKED) ? "question" : head,
              d_desc_internal_logic_fill(session,
                                         s->means,
                                         bound,
                                         0u),
              NULL,
              NULL);

    // its sentence formed
    (void)d_desc_internal_logic_back(
        session,
        _c->logic,
        d_internal_desc_say_list(session,
                                 head,
                                 d_desc_internal_logic_fill(session,
                                                            s->pattern,
                                                            bound,
                                                            0u),
                                 NULL,
                                 NULL),
        0,
        0u,
        &back,
        &reply);

    // a refusal's: with its message
    if (refuses)
    {
        return d_internal_desc_check_refused(_c,
                                             line,
                                             back,
                                             reply.why);
    }

    // another form: a line before it reads it
    if ( (back == NULL) ||
         (!d_desc_term_equal(back,
                             form)) )
    {
        _c->back[0] = '\0';

        // the form the line before it gives
        if (back != NULL)
        {
            (void)d_desc_term_write(session,
                                    back,
                                    _c->back,
                                    sizeof(_c->back));
        }

        return d_internal_desc_check_why(_c,
                                         line->number,
                                         "'%s' means another thing by a line "
                                         "before it: %s",
                                         line->left,
                                         (back != NULL) ? _c->back
                                                        : reply.why);
    }

    return d_internal_desc_check_form(_c,
                                      form,
                                      line->number);
}

/**
 * @brief Refuses declarations some of which do not read: why the first does
 *        not, with whose they are, and how many more do not.
 *
 * @param[in]  _logic     the declarations.
 * @param[out] _why       where to say it; may be NULL.
 * @param[in]  _capacity  its size in bytes.
 * @return D_DESC_BAD_TEXT.
 */
static int
d_internal_desc_check_left(
    const struct dj_desc_logic* _logic,
    char*                       _why,
    size_t                      _capacity
)
{
    char more[32] = { 0 };

    // no place to say it
    if ( (_why == NULL) ||
         (_capacity == 0u) )
    {
        return D_DESC_BAD_TEXT;
    }

    // more than one
    if (_logic->bad > 1u)
    {
        (void)snprintf(more,
                       sizeof(more),
                       "; and %lu more",
                       (unsigned long)(_logic->bad - 1u));
    }

    (void)snprintf(_why,
                   _capacity,
                   "%s's logic, %s%s",
                   d_desc_pack_name(_logic->pack),
                   _logic->why,
                   more);

    return D_DESC_BAD_TEXT;
}

/*
d_desc_logic_check
  Each saying (d_internal_desc_check_saying), its scratch the declarations' own,
so that what the session read last is as it was.
*/
int
d_desc_logic_check(
    struct dj_desc*       _session,
    struct dj_desc_logic* _logic,
    char*                 _why,
    size_t                _why_capacity
)
{
    struct dj_internal_desc_checking* c      = NULL;
    struct dj_arena*                  scratch = NULL;
    int                               status = D_DESC_OK;

    // a session and declarations
    if ( (_session == NULL) ||
         (_logic == NULL) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    status = d_desc_internal_logic_make(_session,
                                        _logic);

    // one that does not read, which a session leaves out
    if ( (status == D_DESC_OK) &&
         (_logic->bad != 0u) )
    {
        return d_internal_desc_check_left(_logic,
                                          _why,
                                          _why_capacity);
    }

    c = (struct dj_internal_desc_checking*)malloc(sizeof(*c));

    // no memory
    if ( (status != D_DESC_OK) ||
         (c == NULL) )
    {
        free(c);

        return D_DESC_NO_MEMORY;
    }

    c->session        = _session;
    c->logic          = _logic;
    c->why            = _why;
    c->capacity       = _why_capacity;
    scratch           = _session->scratch;
    _session->scratch = &_logic->scratch;

    // each saying
    for (size_t i = 0;
         ( (status == D_DESC_OK) &&
           (i < _logic->said) );
         ++i)
    {
        d_arena_reset(&_logic->scratch);
        status = d_internal_desc_check_saying(c,
                                              i);
    }

    d_arena_trim(&_logic->scratch);
    _session->scratch = scratch;
    free(c);

    return status;
}
