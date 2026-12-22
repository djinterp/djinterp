/*******************************************************************************
* djinterp [desc]                                                 desc_clarify.c
*
*   Several receivers, and asking which is meant (DS92 A to DS95 A): a
* sentence offered to a group of receivers, each reading tried on each as
* d_desc_offer tries them on one, in dry runs. Where one receiver would take
* one reading, it is done. Where more than one would take it, or two readings
* that mean different things would, the sentence could mean more than one
* thing: refused, naming the possibilities, where the session does not ask;
* asked about where it does ("Do you mean todo or chores?"), the sentence held
* for the next one, which is taken as the answer if it reads as one, and read
* as new if it does not. A question about fewer things than the list's bound
* is answered for each instead, and a command is always asked about.
*   The words that point: "it" is the one the last sentence was about, where
* one was; "these", "those", "they" and "them" the ones it was about, or every
* one that would take the sentence - a question about them answered for each,
* a command to them asked once. And "which one?" after a reply is answered with
* what that reply was about. What the session calls each receiver is its own
* term where it gives one (dj_desc_receiver's call), else its name and its
* place among those of its kind ("the second stack").
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_clarify.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./desc_internal.h"  // the session
// std
#include <ctype.h>   // tolower
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <string.h>  // memset, strlen, strcmp
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, int64_t


//==============================================================================
// 0.  WHAT IT WORKS WITH
//==============================================================================

// D_INTERNAL_DESC_CLARIFY_LABEL
//   constant: the bytes a candidate's name, or a kind's, is kept in.
#define D_INTERNAL_DESC_CLARIFY_LABEL  64u

// D_INTERNAL_DESC_CLARIFY_TERM
//   constant: the bytes a term made here is spelled in before it is read.
#define D_INTERNAL_DESC_CLARIFY_TERM   1024u

// dj_internal_desc_pick
//   struct: a reading a receiver of the group would take: the reading's index
// in the report, and the receiver's in the group.
struct dj_internal_desc_pick
{
    uint8_t reading;
    uint8_t receiver;
};

// dj_internal_desc_picks
//   struct: what a sentence offered to a group comes to: the picks, best
// reading first within each receiver, in the group's order; and the first
// refusal, its reply, its receiver and its reading, for none taken.
struct dj_internal_desc_picks
{
    struct dj_internal_desc_pick pick[D_CFG_DESC_GROUP];
    size_t                       count;
    struct dj_desc_reply         refusal;
    long                         refused;
    size_t                       refuser;
};

// D_INTERNAL_DESC_ANSWER_*
//   constants: what an answer to a question is: none that reads as one, a
// thing by its number, its place, its kind or its name, every one (both, all,
// yes), or none (neither, never mind, no).
#define D_INTERNAL_DESC_ANSWER_NOT     0u
#define D_INTERNAL_DESC_ANSWER_NUMBER  1u
#define D_INTERNAL_DESC_ANSWER_PLACE   2u
#define D_INTERNAL_DESC_ANSWER_KIND    3u
#define D_INTERNAL_DESC_ANSWER_NAME    4u
#define D_INTERNAL_DESC_ANSWER_ALL     5u
#define D_INTERNAL_DESC_ANSWER_NONE    6u

// dj_internal_desc_answer
//   struct: an answer, taken apart before the sentence it answers is read
// again (which replaces the sentence its words' source is quoted from): what
// it is, its number or place (1 the first; 0 the last), and the kind and the
// name it says, lower case.
struct dj_internal_desc_answer
{
    unsigned what;
    int64_t  number;
    char     kind[D_INTERNAL_DESC_CLARIFY_LABEL];
    char     name[D_INTERNAL_DESC_CLARIFY_LABEL];
};

// dj_internal_desc_ordinals
//   variable: the places an answer may say, by their words (1 the first; 0
// the last), and the words a question calls the first three of a kind by.
static const char* const dj_internal_desc_ordinals[] =
{
    "last", "first", "second", "third", NULL
};


//==============================================================================
// 1.  TERMS
//==============================================================================

/**
 * @brief Whether a term is the symbol spelled so.
 *
 * @param[in] _session  the session.
 * @param[in] _term     the term, or `NULL`.
 * @param[in] _text     the spelling.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_clarify_is(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    const char*                _text
)
{
    return ( (_term != NULL)                      &&
             (_term->kind == D_DESC_TERM_SYMBOL)  &&
             (strcmp(d_desc_symbol_text(_session,
                                        _term->symbol),
                     _text) == 0) ) ? 1 : 0;
}

/**
 * @brief Reads a term from its s-expression, as the session's scratch keeps
 *        it.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _text     the s-expression.
 * @return the term, or `NULL` for one that does not read.
 */
static const struct dj_desc_term*
d_internal_desc_clarify_read(
    struct dj_desc* _session,
    const char*     _text
)
{
    return d_desc_term_read(_session,
                            _text,
                            strlen(_text));
}

// dj_internal_desc_points
//   struct: what a meaning's words point with (DS95 A): "it"; "this" or "that";
// and a plural, "these", "those", "they" or "them", or "these stacks".
struct dj_internal_desc_points
{
    int it;
    int this_that;
    int plural;
};

/**
 * @brief What a meaning's words point with, at any depth.
 *
 * @param[in]     _session  the session.
 * @param[in]     _term     the meaning, or a part of it.
 * @param[in,out] _points   what was found, added to.
 */
static void
d_internal_desc_clarify_points(
    const struct dj_desc*           _session,
    const struct dj_desc_term*      _term,
    struct dj_internal_desc_points* _points
)
{
    const struct dj_desc_term* word = NULL;

    // nothing more to look in
    if ( (_term == NULL) ||
         (_term->kind != D_DESC_TERM_LIST) )
    {
        return;
    }

    word = d_desc_term_item(_term,
                            1);

    // a pronoun: the one it is
    if (d_desc_term_is(_session,
                       _term,
                       "pronoun"))
    {
        _points->it        |= d_internal_desc_clarify_is(_session,
                                                         word,
                                                         "it");
        _points->this_that |= ( d_internal_desc_clarify_is(_session,
                                                           word,
                                                           "this")  ||
                                d_internal_desc_clarify_is(_session,
                                                           word,
                                                           "that") );
        _points->plural    |= ( d_internal_desc_clarify_is(_session,
                                                           word,
                                                           "they")   ||
                                d_internal_desc_clarify_is(_session,
                                                           word,
                                                           "these")  ||
                                d_internal_desc_clarify_is(_session,
                                                           word,
                                                           "those") );

        return;
    }

    // a determiner that points: these, those, this or that
    if (d_desc_term_is(_session,
                       _term,
                       "det"))
    {
        _points->this_that |= ( d_internal_desc_clarify_is(_session,
                                                           word,
                                                           "this")  ||
                                d_internal_desc_clarify_is(_session,
                                                           word,
                                                           "that") );
        _points->plural    |= ( d_internal_desc_clarify_is(_session,
                                                           word,
                                                           "these")  ||
                                d_internal_desc_clarify_is(_session,
                                                           word,
                                                           "those") );

        return;
    }

    // each item
    for (size_t i = 0; i < _term->count; ++i)
    {
        d_internal_desc_clarify_points(_session,
                                       _term->items[i],
                                       _points);
    }
}


//==============================================================================
// 2.  WHAT A GROUP WOULD TAKE
//==============================================================================

/**
 * @brief Each receiver of the group's dry runs, as d_desc_offer's: the
 *        readings, best first, while they are as good as the best that
 *        receiver would take; one the tie rules set aside only where the
 *        session's ties offer it.
 *
 * @param[in,out] _session    the session.
 * @param[in]     _receivers  the group.
 * @param[in]     _count      how many, D_CFG_DESC_GROUP at most.
 * @param[in]     _report     the sentence's report.
 * @param[out]    _picks      what each would take, and the first refusal.
 */
static void
d_internal_desc_clarify_picks(
    struct dj_desc*                       _session,
    const struct dj_desc_receiver* const* _receivers,
    size_t                                _count,
    const struct dj_desc_report*          _report,
    struct dj_internal_desc_picks*        _picks
)
{
    struct dj_desc_reply trial;

    memset(_picks,
           0,
           sizeof(*_picks));
    _picks->refused = -1;

    // each receiver
    for (size_t k = 0; k < _count; ++k)
    {
        size_t first = 0u;
        size_t taken = 0u;

        // a receiver that cannot be offered anything
        if ( (_receivers[k] == NULL) ||
             (_receivers[k]->accept == NULL) )
        {
            continue;
        }

        // each reading it may be offered
        for (size_t i = 0; i < _report->count; ++i)
        {
            const struct dj_desc_reading* r = &_report->readings[i];

            // one the rules set aside, where ties are not offered
            if ( (r->rank != 0u) &&
                 (_session->ties.offer == 0u) )
            {
                continue;
            }

            // one worse than the best it would take ends its trial
            if ( (taken != 0u)  &&
                 ( ( (r->penalty + r->left_out) >
                     (_report->readings[first].penalty +
                      _report->readings[first].left_out) )  ||
                   (r->rank > _report->readings[first].rank) ) )
            {
                break;
            }

            memset(&trial,
                   0,
                   sizeof(trial));
            const int status = d_desc_internal_accept(_session,
                                                      _receivers[k],
                                                      r->meaning,
                                                      1,
                                                      &trial);

            // taken: a pick, while there is room
            if (status == D_DESC_OK)
            {
                first = (taken++ == 0u) ? i : first;

                if (_picks->count < D_CFG_DESC_GROUP)
                {
                    _picks->pick[_picks->count].reading  = (uint8_t)i;
                    _picks->pick[_picks->count].receiver = (uint8_t)k;
                    ++_picks->count;
                }
            }
            // refused: the first refusal kept
            else if ( (status == D_DESC_REFUSED) &&
                      (_picks->refused < 0) )
            {
                _picks->refused = (long)i;
                _picks->refuser = k;
                _picks->refusal = trial;
            }
        }
    }
}

/**
 * @brief Whether the picks are of one reading, each a receiver of its own.
 *
 * @param[in] _picks  the picks; one at least.
 * @return 1 when every pick's reading is the first's, else 0.
 */
static int
d_internal_desc_clarify_one_reading(
    const struct dj_internal_desc_picks* _picks
)
{
    // each pick after the first
    for (size_t i = 1; i < _picks->count; ++i)
    {
        if (_picks->pick[i].reading != _picks->pick[0].reading)
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Whether a receiver is one the last sentence done was about.
 *
 * @param[in] _session   the session.
 * @param[in] _receiver  the receiver.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_clarify_was_about(
    const struct dj_desc*          _session,
    const struct dj_desc_receiver* _receiver
)
{
    // each it was about
    for (size_t i = 0; i < _session->about_count; ++i)
    {
        if (_session->about[i] == _receiver)
        {
            return 1;
        }
    }

    return 0;
}


//==============================================================================
// 3.  WHAT A QUESTION CALLS EACH
//==============================================================================

/**
 * @brief How many of the picks' receivers are of a kind, and the place of
 *        one among them (1 the first).
 *
 * @param[in]  _receivers  the group.
 * @param[in]  _picks      the picks.
 * @param[in]  _index      the pick whose kind is counted.
 * @param[out] _place      its place among them.
 * @return how many are of its kind.
 */
static size_t
d_internal_desc_clarify_kin(
    const struct dj_desc_receiver* const* _receivers,
    const struct dj_internal_desc_picks*  _picks,
    size_t                                _index,
    size_t*                               _place
)
{
    const char* kind  = _receivers[_picks->pick[_index].receiver]->name;
    size_t      count = 0u;

    *_place = 0u;

    // each pick of its kind
    for (size_t i = 0; i < _picks->count; ++i)
    {
        const char* name = _receivers[_picks->pick[i].receiver]->name;

        if ( (name != NULL)  &&
             (kind != NULL)  &&
             (strcmp(name,
                     kind) == 0) )
        {
            ++count;

            if (i == _index)
            {
                *_place = count;
            }
        }
    }

    return count;
}

/**
 * @brief What a question calls a pick's receiver: its own term, else "the
 *        stack" where it is the only one of its kind, else "the second
 *        stack", by its place among them ("the stack 4" past the third).
 *
 * @param[in,out] _session    the session.
 * @param[in]     _receivers  the group.
 * @param[in]     _picks      the picks.
 * @param[in]     _index      the pick's.
 * @return the term, or `NULL` for no memory.
 */
static const struct dj_desc_term*
d_internal_desc_clarify_label(
    struct dj_desc*                       _session,
    const struct dj_desc_receiver* const* _receivers,
    const struct dj_internal_desc_picks*  _picks,
    size_t                                _index
)
{
    const struct dj_desc_receiver* r =
        _receivers[_picks->pick[_index].receiver];
    const struct dj_desc_term*     own = NULL;
    char                           text[D_INTERNAL_DESC_CLARIFY_TERM];
    size_t                         place = 0u;

    // its own term
    if (r->call != NULL)
    {
        own = r->call(r->context,
                      _session);

        if (own != NULL)
        {
            return own;
        }
    }

    const size_t kin = d_internal_desc_clarify_kin(_receivers,
                                                   _picks,
                                                   _index,
                                                   &place);

    // the only one of its kind; by its place among them
    if (kin <= 1u)
    {
        (void)snprintf(text,
                       sizeof(text),
                       "(np %s (det the))",
                       r->name);
    }
    else if (place <= 3u)
    {
        (void)snprintf(text,
                       sizeof(text),
                       "(np %s (det the) (adj %s))",
                       r->name,
                       dj_internal_desc_ordinals[place]);
    }
    else
    {
        (void)snprintf(text,
                       sizeof(text),
                       "(np %s (det the) (num %lu))",
                       r->name,
                       (unsigned long)place);
    }

    return d_internal_desc_clarify_read(_session,
                                        text);
}

/**
 * @brief A term written in words, as a part of a sentence: no capital, and
 *        no mark after it.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _term      the term.
 * @param[out]    _out       where to write.
 * @param[in]     _capacity  _out's size, in bytes.
 * @return the length; 0 when nothing says it.
 */
static size_t
d_internal_desc_clarify_words(
    struct dj_desc*            _session,
    const struct dj_desc_term* _term,
    char*                      _out,
    size_t                     _capacity
)
{
    struct dj_desc_style style;

    d_desc_internal_style_default(_session,
                                  &style);
    style.capitals = 0u;
    style.marks    = 0u;

    return d_desc_say(_session,
                      _term,
                      &style,
                      _out,
                      _capacity);
}

/**
 * @brief The labels of the picks joined, inside a term: "(or A B)" for a
 *        question that asks which, "(and A B)" for one that asks whether
 *        each; a tie's readings each said back, quoted.
 *
 * @param[in,out] _session    the session.
 * @param[in]     _receivers  the group.
 * @param[in]     _picks      the picks.
 * @param[in]     _readings   nonzero to say the readings, else the receivers.
 * @param[in]     _join       "or" or "and".
 * @return the term, or `NULL` where two readings say the same, or no memory.
 */
static const struct dj_desc_term*
d_internal_desc_clarify_choices(
    struct dj_desc*                       _session,
    const struct dj_desc_receiver* const* _receivers,
    const struct dj_internal_desc_picks*  _picks,
    const struct dj_desc_report*          _report,
    int                                   _readings,
    const char*                           _join
)
{
    const struct dj_desc_term* item[D_CFG_DESC_GROUP + 1u] = { 0 };
    char                       said[D_CFG_DESC_GROUP][256];
    char                       quoted[D_INTERNAL_DESC_CLARIFY_TERM];
    size_t                     n = 0u;

    item[n++] = d_desc_term_symbol(_session,
                                   _join);

    // each pick
    for (size_t i = 0; i < _picks->count; ++i)
    {
        // a reading, said back and quoted; the same twice cannot be asked
        if (_readings)
        {
            char*  mine = said[i];
            size_t size = d_internal_desc_clarify_words(
                _session,
                _report->readings[_picks->pick[i].reading].meaning,
                mine,
                sizeof(said[i]));

            // too long to quote, or nothing says it
            if ( (size == 0u) ||
                 (size >= sizeof(said[i])) )
            {
                return NULL;
            }

            // a mark at its end left out
            while ( (size != 0u) &&
                    ( (mine[size - 1u] == '.')  ||
                      (mine[size - 1u] == '?')  ||
                      (mine[size - 1u] == '!') ) )
            {
                mine[--size] = '\0';
            }

            // the same as another's
            for (size_t j = 0; j < i; ++j)
            {
                if (strcmp(said[j],
                           mine) == 0)
                {
                    return NULL;
                }
            }

            (void)snprintf(quoted,
                           sizeof(quoted),
                           "\"%.*s\"",
                           (int)size,
                           mine);
            item[n] = d_internal_desc_clarify_read(_session,
                                                   quoted);
        }
        else
        {
            item[n] = d_internal_desc_clarify_label(_session,
                                                    _receivers,
                                                    _picks,
                                                    i);
        }

        // no memory
        if (item[n] == NULL)
        {
            return NULL;
        }

        ++n;
    }

    return d_desc_term_list(_session,
                            item,
                            n);
}

/**
 * @brief A question that asks of the picks: "Do you mean todo or chores?"
 *        (which), "Do you mean todo and chores?" (whether each).
 *
 * @param[in,out] _session    the session.
 * @param[in]     _receivers  the group.
 * @param[in]     _picks      the picks.
 * @param[in]     _report     the sentence's report.
 * @param[in]     _readings   nonzero to ask of the readings.
 * @param[in]     _join       "or" or "and".
 * @return the question, or `NULL` where it cannot be asked.
 */
static const struct dj_desc_term*
d_internal_desc_clarify_question(
    struct dj_desc*                       _session,
    const struct dj_desc_receiver* const* _receivers,
    const struct dj_internal_desc_picks*  _picks,
    const struct dj_desc_report*          _report,
    int                                   _readings,
    const char*                           _join
)
{
    const struct dj_desc_term* said[3] = { 0 };
    const struct dj_desc_term* choices =
        d_internal_desc_clarify_choices(_session,
                                        _receivers,
                                        _picks,
                                        _report,
                                        _readings,
                                        _join);

    // nothing to ask with
    if (choices == NULL)
    {
        return NULL;
    }

    said[0] = d_desc_term_symbol(_session,
                                 "obj");
    said[1] = choices;
    said[2] = d_internal_desc_clarify_read(
        _session,
        "(question (clause mean (subj (pronoun you))))");

    const struct dj_desc_term* obj = d_desc_term_list(_session,
                                                      said,
                                                      2u);
    const struct dj_desc_term* clause = d_desc_term_item(said[2],
                                                         1);

    // the clause with its object, in a question
    if ( (obj == NULL) ||
         (clause == NULL) )
    {
        return NULL;
    }

    const struct dj_desc_term* parts[4] = { clause->items[0],
                                            clause->items[1],
                                            clause->items[2],
                                            obj };
    const struct dj_desc_term* whole[2] = { said[2]->items[0],
                                            d_desc_term_list(_session,
                                                             parts,
                                                             4u) };

    return (whole[1] != NULL) ? d_desc_term_list(_session,
                                                 whole,
                                                 2u)
                              : NULL;
}


//==============================================================================
// 4.  DOING IT
//==============================================================================

/**
 * @brief A reply's terms added to another's, each led by a term where one is
 *        given, while there is room.
 *
 * @param[in,out] _to    the reply added to.
 * @param[in]     _from  the reply added.
 * @param[in]     _lead  what each of its terms is about, or `NULL`.
 */
static void
d_internal_desc_clarify_add(
    struct dj_desc_reply*       _to,
    const struct dj_desc_reply* _from,
    const struct dj_desc_term*  _lead
)
{
    // each term, while there is room
    for (size_t i = 0;
         ( (i < _from->count) &&
           (_to->count < D_DESC_REPLY_TERMS) );
         ++i)
    {
        _to->lead[_to->count] = (i == 0u) ? _lead : NULL;
        _to->say[_to->count]  = _from->say[i];
        ++_to->count;
    }
}

/**
 * @brief Names a reply's terms from one receiver, where the group has more
 *        than one of its kind (DS139 C): by its place among them ("the first
 *        stack"), and by what it calls itself where it has a name, else by
 *        its place; d_desc_say_led says them in place of its "the stack".
 *
 * @param[in,out] _session    the session: the group's size.
 * @param[in]     _receivers  the group.
 * @param[in]     _receiver   the receiver's index in it.
 * @param[in,out] _reply      the reply.
 * @param[in]     _from       its first term from that receiver.
 */
static void
d_internal_desc_clarify_names(
    struct dj_desc*                       _session,
    const struct dj_desc_receiver* const* _receivers,
    size_t                                _receiver,
    struct dj_desc_reply*                 _reply,
    size_t                                _from
)
{
    const struct dj_desc_receiver* r = _receivers[_receiver];
    const struct dj_desc_term*     placed = NULL;
    const struct dj_desc_term*     own = NULL;
    char                           text[D_INTERNAL_DESC_CLARIFY_TERM];
    size_t                         count = 0u;
    size_t                         place = 0u;

    // each of the group's receivers of its kind, for its place among them
    for (size_t k = 0;
         ( (r->name != NULL) &&
           (k < _session->group_count) );
         ++k)
    {
        // one of its kind
        if ( (_receivers[k]->name != NULL) &&
             (strcmp(_receivers[k]->name,
                     r->name) == 0) )
        {
            ++count;
            place = (k == _receiver) ? count : place;
        }
    }

    // the only one of its kind: "the stack", as it says itself
    if ( (count <= 1u) ||
         (place == 0u) )
    {
        return;
    }

    // by its place: an ordinal to the third, then its number
    if (place <= 3u)
    {
        (void)snprintf(text,
                       sizeof(text),
                       "(np %s (det the) (adj %s))",
                       r->name,
                       dj_internal_desc_ordinals[place]);
    }
    else
    {
        (void)snprintf(text,
                       sizeof(text),
                       "(np %s (det the) (num %lu))",
                       r->name,
                       (unsigned long)place);
    }

    placed = d_internal_desc_clarify_read(_session,
                                          text);
    own    = (r->call != NULL) ? r->call(r->context,
                                         _session)
                               : NULL;

    // each of its terms, named
    for (size_t i = _from; i < _reply->count; ++i)
    {
        _reply->placed[i] = placed;
        _reply->named[i]  = (own != NULL) ? own : placed;
    }
}

/**
 * @brief Remembers what a sentence done was about: the receivers of the
 *        picks given, in order, each once.
 *
 * @param[in,out] _session    the session.
 * @param[in]     _receivers  the group.
 * @param[in]     _picks      the picks done.
 * @param[in]     _count      how many.
 */
static void
d_internal_desc_clarify_remember(
    struct dj_desc*                       _session,
    const struct dj_desc_receiver* const* _receivers,
    const struct dj_internal_desc_pick*   _picks,
    size_t                                _count
)
{
    _session->about_count = 0u;

    // each pick's receiver, once
    for (size_t i = 0; i < _count; ++i)
    {
        const struct dj_desc_receiver* r = _receivers[_picks[i].receiver];

        if ( (!d_internal_desc_clarify_was_about(_session,
                                                 r))  &&
             (_session->about_count < D_CFG_DESC_GROUP) )
        {
            _session->about[_session->about_count++] = r;
        }
    }
}

/**
 * @brief One pick done: its reading by its receiver, as d_desc_offer does the
 *        reading it chose, and remembered as what the sentence was about.
 *
 * @param[in,out] _session    the session.
 * @param[in]     _receivers  the group.
 * @param[in,out] _report     the sentence's report.
 * @param[in]     _pick       the pick.
 * @param[out]    _reply      what its receiver said back.
 * @return the report's status.
 */
static int
d_internal_desc_clarify_do(
    struct dj_desc*                       _session,
    const struct dj_desc_receiver* const* _receivers,
    struct dj_desc_report*                _report,
    struct dj_internal_desc_pick          _pick,
    struct dj_desc_reply*                 _reply
)
{
    const int status = d_desc_internal_offer_one(_session,
                                                 _receivers[_pick.receiver],
                                                 _report,
                                                 _pick.reading,
                                                 _reply);

    // done: what the sentence was about, and its receiver named
    if (status == D_DESC_OK)
    {
        d_internal_desc_clarify_remember(_session,
                                         _receivers,
                                         &_pick,
                                         1u);
        d_internal_desc_clarify_names(_session,
                                      _receivers,
                                      _pick.receiver,
                                      _reply,
                                      0u);
    }

    return status;
}

/**
 * @brief Each pick done, in order, each reply led by what it is about where
 *        two of the picks are of one kind (DS93 A): a question answered for
 *        each, or a command done to each that was confirmed (DS95 A).
 *
 * @param[in,out] _session    the session.
 * @param[in]     _receivers  the group.
 * @param[in,out] _report     the sentence's report.
 * @param[in]     _picks      the picks.
 * @param[out]    _reply      every reply, joined.
 * @return D_DESC_OK when one was done at least, else the last status.
 */
static int
d_internal_desc_clarify_each(
    struct dj_desc*                       _session,
    const struct dj_desc_receiver* const* _receivers,
    struct dj_desc_report*                _report,
    const struct dj_internal_desc_picks*  _picks,
    struct dj_desc_reply*                 _reply
)
{
    struct dj_desc_reply one;
    int                  status = D_DESC_REFUSED;
    int                  done = 0;
    size_t               place = 0u;

    memset(_reply,
           0,
           sizeof(*_reply));

    // each pick
    for (size_t i = 0; i < _picks->count; ++i)
    {
        const int kin = (d_internal_desc_clarify_kin(_receivers,
                                                     _picks,
                                                     i,
                                                     &place) > 1u);

        memset(&one,
               0,
               sizeof(one));
        status = d_desc_internal_offer_one(_session,
                                           _receivers[_picks->pick[i].receiver],
                                           _report,
                                           _picks->pick[i].reading,
                                           &one);

        // done, or refused: its words, led where two are of its kind
        if ( (status == D_DESC_OK) ||
             (status == D_DESC_REFUSED) )
        {
            done |= (status == D_DESC_OK);

            const size_t from = _reply->count;

            // a refusal's words are its why, said as they are
            if (status == D_DESC_OK)
            {
                d_internal_desc_clarify_add(
                    _reply,
                    &one,
                    kin ? d_internal_desc_clarify_label(_session,
                                                        _receivers,
                                                        _picks,
                                                        i)
                        : NULL);
                d_internal_desc_clarify_names(_session,
                                              _receivers,
                                              _picks->pick[i].receiver,
                                              _reply,
                                              from);
            }
        }
    }

    // what it was about
    d_internal_desc_clarify_remember(_session,
                                     _receivers,
                                     _picks->pick,
                                     _picks->count);
    _report->status = done ? D_DESC_OK : status;

    return _report->status;
}

/**
 * @brief The question asked, and the sentence held for its answer.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _text     the sentence.
 * @param[in]     _size     its size in bytes.
 * @param[in]     _asked    D_INTERNAL_DESC_ASKED_*.
 * @param[in]     _question the question.
 * @param[in,out] _report   the report: its status.
 * @param[out]    _reply    the question, to say.
 * @return D_DESC_ASKED, or D_DESC_AMBIGUOUS where the sentence is too long to
 *         hold.
 */
static int
d_internal_desc_clarify_ask(
    struct dj_desc*            _session,
    const char*                _text,
    size_t                     _size,
    unsigned                   _asked,
    const struct dj_desc_term* _question,
    struct dj_desc_report*     _report,
    struct dj_desc_reply*      _reply
)
{
    // too long to hold, or nothing to ask with: as though it did not ask
    if ( (_size >= sizeof(_session->asked_text)) ||
         (_question == NULL) )
    {
        return D_DESC_AMBIGUOUS;
    }

    memcpy(_session->asked_text,
           _text,
           _size);
    _session->asked_text[_size] = '\0';
    _session->asked_size        = (uint16_t)_size;
    _session->asked             = (uint8_t)_asked;

    memset(_reply,
           0,
           sizeof(*_reply));
    _reply->say[0]  = _question;
    _reply->count   = 1u;
    _report->status = D_DESC_ASKED;

    return D_DESC_ASKED;
}

/**
 * @brief Refused for meaning more than one thing, where the session does not
 *        ask: the receivers it could be about named ("That could be about
 *        todo or chores; say which."), or a tie's readings counted.
 *
 * @param[in,out] _session    the session.
 * @param[in]     _receivers  the group.
 * @param[in]     _picks      the picks.
 * @param[in,out] _report     the report: its message and status.
 * @return D_DESC_AMBIGUOUS.
 */
static int
d_internal_desc_clarify_refuse(
    struct dj_desc*                       _session,
    const struct dj_desc_receiver* const* _receivers,
    const struct dj_internal_desc_picks*  _picks,
    struct dj_desc_report*                _report
)
{
    char named[D_DESC_REPORT_TEXT] = { 0 };
    char count[24] = { 0 };

    // one reading, several receivers: which, named
    if (d_internal_desc_clarify_one_reading(_picks))
    {
        const struct dj_desc_term* choices =
            d_internal_desc_clarify_choices(_session,
                                            _receivers,
                                            _picks,
                                            _report,
                                            0,
                                            "or");

        // the receivers' names joined
        if ( (choices != NULL) &&
             (d_internal_desc_clarify_words(_session,
                                            choices,
                                            named,
                                            sizeof(named)) != 0u) )
        {
            d_desc_message_fill(_session,
                                D_DESC_MESSAGE_ABOUT_ONES,
                                named,
                                strlen(named),
                                _report->message,
                                sizeof(_report->message));
            _report->status = D_DESC_AMBIGUOUS;

            return D_DESC_AMBIGUOUS;
        }
    }

    (void)snprintf(count,
                   sizeof(count),
                   "%lu",
                   (unsigned long)_picks->count);
    d_desc_message_fill(_session,
                        D_DESC_MESSAGE_AMBIGUOUS,
                        count,
                        strlen(count),
                        _report->message,
                        sizeof(_report->message));
    _report->status = D_DESC_AMBIGUOUS;

    return D_DESC_AMBIGUOUS;
}


//==============================================================================
// 5.  ANSWERS
//==============================================================================

/**
 * @brief A term's source, lower case: the words it was read from.
 *
 * @param[in]  _session   the session.
 * @param[in]  _term      the term.
 * @param[out] _out       where to write.
 * @param[in]  _capacity  _out's size, in bytes.
 */
static void
d_internal_desc_clarify_source(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    char*                      _out,
    size_t                     _capacity
)
{
    _out[0] = '\0';

    (void)d_desc_source(_session,
                        _term,
                        _out,
                        _capacity);

    // lower case
    for (char* c = _out; *c != '\0'; ++c)
    {
        *c = (char)tolower((unsigned char)*c);
    }
}

/**
 * @brief A thing given as an answer, taken apart: by its name after it ("the
 *        stack todo"), its place ("the second stack", "the first one") or
 *        its kind ("the stack"); a place past the ordinals is no answer.
 *
 * @param[in]  _session  the session: the source of the answer's words.
 * @param[in]  _thing    the thing, (np KIND ...), its kind a symbol.
 * @param[out] _answer   what it is, its kind's text kept.
 */
static void
d_internal_desc_clarify_thing(
    const struct dj_desc*           _session,
    const struct dj_desc_term*      _thing,
    struct dj_internal_desc_answer* _answer
)
{
    const struct dj_desc_term* named = d_desc_term_part(_session,
                                                        _thing,
                                                        "name");
    const struct dj_desc_term* adj = d_desc_term_part(_session,
                                                      _thing,
                                                      "adj");

    (void)snprintf(_answer->kind,
                   sizeof(_answer->kind),
                   "%s",
                   d_desc_symbol_text(_session,
                                      d_desc_term_item(_thing,
                                                       1)->symbol));

    // "the stack todo": its name
    if (named != NULL)
    {
        d_internal_desc_clarify_source(_session,
                                       d_desc_term_item(named,
                                                        1),
                                       _answer->name,
                                       sizeof(_answer->name));
        _answer->what = D_INTERNAL_DESC_ANSWER_NAME;

        return;
    }

    // no place: its kind
    if (adj == NULL)
    {
        _answer->what = D_INTERNAL_DESC_ANSWER_KIND;

        return;
    }

    // "the second stack", "the first one": its place
    for (size_t i = 0; dj_internal_desc_ordinals[i] != NULL; ++i)
    {
        if (d_internal_desc_clarify_is(_session,
                                       d_desc_term_item(adj,
                                                        1),
                                       dj_internal_desc_ordinals[i]))
        {
            _answer->what   = D_INTERNAL_DESC_ANSWER_PLACE;
            _answer->number = (int64_t)i;

            return;
        }
    }

    return;
}

/**
 * @brief An answer taken apart: (answer X) - X a number, both or all, neither
 *        or none, yes or no, a thing by its place ("the second stack", "the
 *        first one", "the first"), its kind ("the stack") or its name
 *        ("todo"; "the stack todo").
 *
 * @param[in]  _session  the session: the source of the answer's words.
 * @param[in]  _meaning  the sentence's meaning.
 * @param[out] _answer   what it is.
 * @return 1 when the sentence is an answer, else 0.
 */
static int
d_internal_desc_clarify_answer(
    const struct dj_desc*           _session,
    const struct dj_desc_term*      _meaning,
    struct dj_internal_desc_answer* _answer
)
{
    const struct dj_desc_term* x = d_desc_term_item(_meaning,
                                                    1);
    const struct dj_desc_term* head = d_desc_term_item(x,
                                                       1);

    memset(_answer,
           0,
           sizeof(*_answer));

    // no answer
    if ( (!d_desc_term_is(_session,
                          _meaning,
                          "answer"))  ||
         (x == NULL) )
    {
        return 0;
    }

    // a number: a place by its number
    if (x->kind == D_DESC_TERM_NUMBER)
    {
        _answer->what = (d_desc_term_integer_of(x,
                                                &_answer->number) == 0)
                            ? D_INTERNAL_DESC_ANSWER_NUMBER
                            : D_INTERNAL_DESC_ANSWER_NOT;

        return 1;
    }

    // every one, or none
    if ( d_desc_term_is(_session,
                        x,
                        "all")  ||
         d_desc_term_is(_session,
                        x,
                        "yes") )
    {
        _answer->what = D_INTERNAL_DESC_ANSWER_ALL;

        return 1;
    }

    if ( d_desc_term_is(_session,
                        x,
                        "none")  ||
         d_desc_term_is(_session,
                        x,
                        "no") )
    {
        _answer->what = D_INTERNAL_DESC_ANSWER_NONE;

        return 1;
    }

    // a name: its words as it was said
    if (d_desc_term_is(_session,
                       x,
                       "name"))
    {
        d_internal_desc_clarify_source(_session,
                                       head,
                                       _answer->name,
                                       sizeof(_answer->name));
        _answer->what = D_INTERNAL_DESC_ANSWER_NAME;

        return 1;
    }

    // a thing: by its name after it, its place, or its kind
    if ( (d_desc_term_is(_session,
                         x,
                         "np"))  &&
         (head != NULL)          &&
         (head->kind == D_DESC_TERM_SYMBOL) )
    {
        d_internal_desc_clarify_thing(_session,
                                      x,
                                      _answer);
    }

    return 1;
}

/**
 * @brief The pick an answer names among the picks, by number, place, kind or
 *        name.
 *
 * @param[in,out] _session    the session.
 * @param[in]     _receivers  the group.
 * @param[in]     _picks      the picks, as the question named them.
 * @param[in]     _answer     the answer.
 * @return the pick's index, or -1 for none, or for more than one.
 */
static long
d_internal_desc_clarify_named(
    struct dj_desc*                       _session,
    const struct dj_desc_receiver* const* _receivers,
    const struct dj_internal_desc_picks*  _picks,
    const struct dj_internal_desc_answer* _answer
)
{
    const int one = ( (_answer->kind[0] == '\0') ||
                      (strcmp(_answer->kind,
                              "one") == 0) );
    long      found = -1;
    size_t    seen = 0u;

    // by its number
    if (_answer->what == D_INTERNAL_DESC_ANSWER_NUMBER)
    {
        return ( (_answer->number >= 1) &&
                 ((size_t)_answer->number <= _picks->count) )
                   ? (long)(_answer->number - 1)
                   : -1;
    }

    // each pick: its place among its kind, or among all; its kind; its name
    for (size_t i = 0; i < _picks->count; ++i)
    {
        const struct dj_desc_receiver* r = _receivers[_picks->pick[i].receiver];
        const int                      kind = ( (r->name != NULL)  &&
                                                (strcmp(r->name,
                                                        _answer->kind) == 0) );

        // its place: among its kind, or among all
        if (_answer->what == D_INTERNAL_DESC_ANSWER_PLACE)
        {
            seen += (one || kind) ? 1u : 0u;

            if ( (one || kind)  &&
                 ( ((int64_t)seen == _answer->number) ||
                   (_answer->number == 0) ) )
            {
                found = (long)i;

                // the first of its place, but the last goes on to the end
                if (_answer->number != 0)
                {
                    return found;
                }
            }
        }
        // its kind: the only one of it
        else if (_answer->what == D_INTERNAL_DESC_ANSWER_KIND)
        {
            if (kind)
            {
                found = (found < 0) ? (long)i : -2;
            }
        }
        // its name: its own term's, a name
        else if ( (_answer->what == D_INTERNAL_DESC_ANSWER_NAME) &&
                  (r->call != NULL) )
        {
            const struct dj_desc_term* own = r->call(r->context,
                                                     _session);
            const struct dj_desc_term* word = d_desc_term_item(own,
                                                               1);
            char                       text[D_INTERNAL_DESC_CLARIFY_LABEL];

            // the name's own word, lower case
            if ( (own != NULL)             &&
                 (d_desc_term_is(_session,
                                 own,
                                 "name"))  &&
                 (word != NULL)            &&
                 (word->kind == D_DESC_TERM_SYMBOL) )
            {
                (void)snprintf(text,
                               sizeof(text),
                               "%s",
                               d_desc_symbol_text(_session,
                                                  word->symbol));

                for (char* c = text; *c != '\0'; ++c)
                {
                    *c = (char)tolower((unsigned char)*c);
                }

                if (strcmp(text,
                           _answer->name) == 0)
                {
                    return (long)i;
                }
            }
        }
    }

    return (found >= 0) ? found : -1;
}

/**
 * @brief Whether a meaning asks the session which it meant (DS94 A): "what do
 *        you mean?", "which stack do you mean?", "which one?".
 *
 * @param[in] _session  the session.
 * @param[in] _meaning  the meaning.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_clarify_asks_meant(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _meaning
)
{
    const struct dj_desc_term* clause = d_desc_term_item(_meaning,
                                                         1);
    const struct dj_desc_term* verb = d_desc_term_item(clause,
                                                       1);
    const struct dj_desc_term* subj = d_desc_term_item(
        d_desc_term_part(_session,
                         clause,
                         "subj"),
        1);
    const struct dj_desc_term* obj = d_desc_term_item(
        d_desc_term_part(_session,
                         clause,
                         "obj"),
        1);
    const struct dj_desc_term* det = d_desc_term_item(
        d_desc_term_part(_session,
                         obj,
                         "det"),
        1);

    // a question
    if (!d_desc_term_is(_session,
                        _meaning,
                        "question"))
    {
        return 0;
    }

    // "what do you mean?", "which stack do you mean?"
    if ( d_internal_desc_clarify_is(_session,
                                    verb,
                                    "mean")  &&
         d_desc_term_is(_session,
                        subj,
                        "pronoun")           &&
         d_internal_desc_clarify_is(_session,
                                    d_desc_term_item(subj,
                                                     1),
                                    "you")   &&
         ( d_desc_term_is(_session,
                          obj,
                          "wh")  ||
           d_internal_desc_clarify_is(_session,
                                      det,
                                      "which") ) )
    {
        return 1;
    }

    // "which one?", "which stack?"
    det = d_desc_term_item(d_desc_term_part(_session,
                                            subj,
                                            "det"),
                           1);

    return ( d_internal_desc_clarify_is(_session,
                                        verb,
                                        "exist")  &&
             d_desc_term_is(_session,
                            subj,
                            "np")                 &&
             d_internal_desc_clarify_is(_session,
                                        det,
                                        "which") ) ? 1 : 0;
}

/**
 * @brief "I mean chores.": what the last sentence done was about, each called
 *        as a question about them all would call it.
 *
 * @param[in,out] _session  the session.
 * @param[out]    _reply    the statement.
 * @return D_DESC_OK, or D_DESC_NO_MEMORY.
 */
static int
d_internal_desc_clarify_meant(
    struct dj_desc*       _session,
    struct dj_desc_reply* _reply
)
{
    struct dj_internal_desc_picks picks;
    const struct dj_desc_term*    item[D_CFG_DESC_GROUP + 1u] = { 0 };
    const struct dj_desc_term*    said[2] = { 0 };
    size_t                        n = 1u;

    memset(&picks,
           0,
           sizeof(picks));

    // the receivers it was about, as picks of their own
    for (size_t i = 0; i < _session->about_count; ++i)
    {
        picks.pick[picks.count].receiver = (uint8_t)i;
        ++picks.count;
    }

    item[0] = d_desc_term_symbol(_session,
                                 "and");

    // each called
    for (size_t i = 0; i < picks.count; ++i)
    {
        item[n] = d_internal_desc_clarify_label(_session,
                                                _session->about,
                                                &picks,
                                                i);

        if (item[n] == NULL)
        {
            return D_DESC_NO_MEMORY;
        }

        ++n;
    }

    said[0] = d_desc_term_symbol(_session,
                                 "obj");
    said[1] = (n == 2u) ? item[1]
                        : d_desc_term_list(_session,
                                           item,
                                           n);

    const struct dj_desc_term* obj = d_desc_term_list(_session,
                                                      said,
                                                      2u);
    const struct dj_desc_term* base = d_internal_desc_clarify_read(
        _session,
        "(statement (clause mean (subj (pronoun I))))");
    const struct dj_desc_term* clause = d_desc_term_item(base,
                                                         1);

    // no memory
    if ( (obj == NULL) ||
         (clause == NULL) )
    {
        return D_DESC_NO_MEMORY;
    }

    const struct dj_desc_term* parts[4] = { clause->items[0],
                                            clause->items[1],
                                            clause->items[2],
                                            obj };
    const struct dj_desc_term* whole[2] = { base->items[0],
                                            d_desc_term_list(_session,
                                                             parts,
                                                             4u) };

    memset(_reply,
           0,
           sizeof(*_reply));
    _reply->say[0] = (whole[1] != NULL) ? d_desc_term_list(_session,
                                                           whole,
                                                           2u)
                                        : NULL;
    _reply->count  = (_reply->say[0] != NULL) ? 1u : 0u;

    return (_reply->count != 0u) ? D_DESC_OK : D_DESC_NO_MEMORY;
}


//==============================================================================
// 6.  SEVERAL MEANT
//==============================================================================

/**
 * @brief The picks a plural means (DS95 A): the ones the last sentence was
 *        about, where it was about more than one of these; else all of them.
 *
 * @param[in]  _session    the session: what its last sentence was about.
 * @param[in]  _receivers  the group.
 * @param[in]  _picks      the picks.
 * @param[out] _set        the ones meant.
 */
static void
d_internal_desc_clarify_plural(
    const struct dj_desc*                 _session,
    const struct dj_desc_receiver* const* _receivers,
    const struct dj_internal_desc_picks*  _picks,
    struct dj_internal_desc_picks*        _set
)
{
    memset(_set,
           0,
           sizeof(*_set));

    // those it was about, where it was about more than one
    if (_session->about_count > 1u)
    {
        for (size_t i = 0; i < _picks->count; ++i)
        {
            if (d_internal_desc_clarify_was_about(
                    _session,
                    _receivers[_picks->pick[i].receiver]))
            {
                _set->pick[_set->count++] = _picks->pick[i];
            }
        }
    }

    // fewer than two of them: all
    if (_set->count < 2u)
    {
        *_set = *_picks;
    }

    return;
}

/**
 * @brief The pick "it" means (DS95 A): the one the last sentence was about,
 *        where this one says "it", not "this" or "that", the last was about
 *        one alone, and that one would take this sentence.
 *
 * @param[in] _session    the session: what its last sentence was about.
 * @param[in] _receivers  the group.
 * @param[in] _picks      the picks.
 * @param[in] _points     what the sentence points with.
 * @return its index among the picks, or their count where "it" means none.
 */
static size_t
d_internal_desc_clarify_it(
    const struct dj_desc*                 _session,
    const struct dj_desc_receiver* const* _receivers,
    const struct dj_internal_desc_picks*  _picks,
    const struct dj_internal_desc_points* _points
)
{
    // not "it" alone, or not one before: none
    if ( (!_points->it)        ||
         (_points->this_that)  ||
         (_session->about_count != 1u) )
    {
        return _picks->count;
    }

    // the one the last sentence was about, if it would take this one
    for (size_t i = 0; i < _picks->count; ++i)
    {
        if (_receivers[_picks->pick[i].receiver] == _session->about[0])
        {
            return i;
        }
    }

    return _picks->count;
}

/**
 * @brief Asks which of the picks is meant, or whether each is (asked each:
 *        "Do you mean todo and chores?"), or which reading (a tie, its
 *        readings said back); where it cannot ask, refuses, naming them.
 *
 * @param[in,out] _session    the session: the question held.
 * @param[in]     _text       the sentence.
 * @param[in]     _size       its size in bytes.
 * @param[in]     _asked      D_INTERNAL_DESC_ASKED_WHICH, _EACH or _READING.
 * @param[in]     _receivers  the group.
 * @param[in]     _picks      the picks.
 * @param[in,out] _report     the sentence's report.
 * @param[out]    _reply      the question.
 * @return D_DESC_ASKED, or as d_internal_desc_clarify_refuse.
 */
static int
d_internal_desc_clarify_ask_which(
    struct dj_desc*                       _session,
    const char*                           _text,
    size_t                                _size,
    unsigned                              _asked,
    const struct dj_desc_receiver* const* _receivers,
    struct dj_internal_desc_picks*        _picks,
    struct dj_desc_report*                _report,
    struct dj_desc_reply*                 _reply
)
{
    const int status = d_internal_desc_clarify_ask(
        _session,
        _text,
        _size,
        _asked,
        d_internal_desc_clarify_question(
            _session,
            _receivers,
            _picks,
            _report,
            (_asked == D_INTERNAL_DESC_ASKED_READING) ? 1 : 0,
            (_asked == D_INTERNAL_DESC_ASKED_EACH) ? "and" : "or"),
        _report,
        _reply);

    return (status == D_DESC_ASKED) ? status
                                    : d_internal_desc_clarify_refuse(_session,
                                                                     _receivers,
                                                                     _picks,
                                                                     _report);
}

/**
 * @brief A plural that several picks would take (DS95 A): the ones the last
 *        sentence was about, where it was about more than one of these, else
 *        all; a question about them answered for each, a command to them
 *        asked about once ("Do you mean todo and chores?").
 *
 * @param[in,out] _session    the session.
 * @param[in]     _text       the sentence.
 * @param[in]     _size       its size in bytes.
 * @param[in]     _receivers  the group.
 * @param[in,out] _report     its report.
 * @param[in,out] _picks      the picks; the ones meant, where it asks.
 * @param[in]     _question   whether the sentence is a question.
 * @param[out]    _reply      what was said back.
 * @return as d_desc_offer_group.
 */
static int
d_internal_desc_clarify_them(
    struct dj_desc*                       _session,
    const char*                           _text,
    size_t                                _size,
    const struct dj_desc_receiver* const* _receivers,
    struct dj_desc_report*                _report,
    struct dj_internal_desc_picks*        _picks,
    int                                   _question,
    struct dj_desc_reply*                 _reply
)
{
    struct dj_internal_desc_picks set;

    d_internal_desc_clarify_plural(_session,
                                   _receivers,
                                   _picks,
                                   &set);

    // a question: answered for each
    if (_question)
    {
        return d_internal_desc_clarify_each(_session,
                                            _receivers,
                                            _report,
                                            &set,
                                            _reply);
    }

    // a command: asked once
    *_picks = set;

    return d_internal_desc_clarify_ask_which(_session,
                                             _text,
                                             _size,
                                             D_INTERNAL_DESC_ASKED_EACH,
                                             _receivers,
                                             _picks,
                                             _report,
                                             _reply);
}

/**
 * @brief A sentence that several picks would take, done, answered for each,
 *        asked about or refused, as the session asks (DS92 A to DS95 A).
 *
 * @param[in,out] _session    the session.
 * @param[in]     _text       the sentence.
 * @param[in]     _size       its size in bytes.
 * @param[in]     _receivers  the group.
 * @param[in,out] _report     its report.
 * @param[in]     _picks      the picks; two at least.
 * @param[out]    _reply      what was said back.
 * @return as d_desc_offer_group.
 */
static int
d_internal_desc_clarify_several(
    struct dj_desc*                       _session,
    const char*                           _text,
    size_t                                _size,
    const struct dj_desc_receiver* const* _receivers,
    struct dj_desc_report*                _report,
    struct dj_internal_desc_picks*        _picks,
    struct dj_desc_reply*                 _reply
)
{
    struct dj_internal_desc_points points = { 0, 0, 0 };
    const struct dj_desc_term*     meaning =
        _report->readings[_picks->pick[0].reading].meaning;
    const int                      question = d_desc_term_is(_session,
                                                             meaning,
                                                             "question");

    // where it does not ask: refused, naming them
    if (_session->clarify != D_DESC_CLARIFY_ASK)
    {
        return d_internal_desc_clarify_refuse(_session,
                                              _receivers,
                                              _picks,
                                              _report);
    }

    // readings that differ: asked which
    if (!d_internal_desc_clarify_one_reading(_picks))
    {
        return d_internal_desc_clarify_ask_which(_session,
                                                 _text,
                                                 _size,
                                                 D_INTERNAL_DESC_ASKED_READING,
                                                 _receivers,
                                                 _picks,
                                                 _report,
                                                 _reply);
    }

    d_internal_desc_clarify_points(_session,
                                   meaning,
                                   &points);

    // a plural (DS95 A): a question answered for each, a command asked once
    if (points.plural)
    {
        return d_internal_desc_clarify_them(_session,
                                            _text,
                                            _size,
                                            _receivers,
                                            _report,
                                            _picks,
                                            question,
                                            _reply);
    }

    const size_t it = d_internal_desc_clarify_it(_session,
                                                 _receivers,
                                                 _picks,
                                                 &points);

    // "it" (DS95 A): the one the last sentence was about
    if (it < _picks->count)
    {
        return d_internal_desc_clarify_do(_session,
                                          _receivers,
                                          _report,
                                          _picks->pick[it],
                                          _reply);
    }

    // a question about fewer than the list's bound: answered for each
    if ( (question)                      &&
         (_session->clarify_list != 0u)  &&
         (_picks->count < _session->clarify_list) )
    {
        return d_internal_desc_clarify_each(_session,
                                            _receivers,
                                            _report,
                                            _picks,
                                            _reply);
    }

    // asked which
    return d_internal_desc_clarify_ask_which(_session,
                                             _text,
                                             _size,
                                             D_INTERNAL_DESC_ASKED_WHICH,
                                             _receivers,
                                             _picks,
                                             _report,
                                             _reply);
}

/**
 * @brief The picks of one reading: what would take the reading an answer
 *        chose, which may be one or several.
 *
 * @param[in]  _picks    the picks.
 * @param[in]  _reading  the reading chosen.
 * @param[out] _set      those of it.
 */
static void
d_internal_desc_clarify_reading(
    const struct dj_internal_desc_picks* _picks,
    uint8_t                              _reading,
    struct dj_internal_desc_picks*       _set
)
{
    memset(_set,
           0,
           sizeof(*_set));

    // each pick of that reading
    for (size_t i = 0; i < _picks->count; ++i)
    {
        if (_picks->pick[i].reading == _reading)
        {
            _set->pick[_set->count++] = _picks->pick[i];
        }
    }

    return;
}

/**
 * @brief "neither", "none", "no" or "never mind" as an answer: nothing done,
 *        and "I left it." said; "I left them." where it was asked of each of
 *        several ("Do you mean todo and chores?").
 *
 * @param[in,out] _session  the session.
 * @param[in]     _asked    the question it held (D_INTERNAL_DESC_ASKED_*).
 * @param[in,out] _report   the answer's report: its status OK.
 * @param[out]    _reply    "I left it.", or "I left them.".
 * @return D_DESC_OK.
 */
static int
d_internal_desc_clarify_left(
    struct dj_desc*        _session,
    unsigned               _asked,
    struct dj_desc_report* _report,
    struct dj_desc_reply*  _reply
)
{
    memset(_reply,
           0,
           sizeof(*_reply));
    _reply->say[0] = d_internal_desc_clarify_read(
        _session,
        (_asked == D_INTERNAL_DESC_ASKED_EACH)
            ? "(statement (clause leave (subj (pronoun I)) (obj (pronoun "
              "they)) (tense past)))"
            : "(statement (clause leave (subj (pronoun I)) (obj (pronoun "
              "it)) (tense past)))");
    _reply->count   = (_reply->say[0] != NULL) ? 1u : 0u;
    _report->status = D_DESC_OK;

    return D_DESC_OK;
}

/**
 * @brief "both" or "all" as an answer: each done, where it was asked of each
 *        or is a question; else, a command done to one at a time, the reason
 *        given and the question asked again.
 *
 * @param[in,out] _session    the session: the question held again.
 * @param[in]     _text       the held sentence.
 * @param[in]     _size       its size in bytes.
 * @param[in]     _receivers  the group.
 * @param[in]     _asked      the question it held (D_INTERNAL_DESC_ASKED_*).
 * @param[in]     _picks      what would take the held sentence.
 * @param[in,out] _report     the held sentence's report.
 * @param[out]    _reply      what was said back.
 * @return as d_internal_desc_clarify_each; D_DESC_REFUSED where it asks
 *         again.
 */
static int
d_internal_desc_clarify_all(
    struct dj_desc*                       _session,
    const char*                           _text,
    size_t                                _size,
    const struct dj_desc_receiver* const* _receivers,
    unsigned                              _asked,
    struct dj_internal_desc_picks*        _picks,
    struct dj_desc_report*                _report,
    struct dj_desc_reply*                 _reply
)
{
    // asked of each, or a question: each
    if ( (_asked == D_INTERNAL_DESC_ASKED_EACH)               ||
         ( (_asked == D_INTERNAL_DESC_ASKED_WHICH) &&
           (d_desc_term_is(_session,
                           _report->readings[0].meaning,
                           "question")) ) )
    {
        return d_internal_desc_clarify_each(_session,
                                            _receivers,
                                            _report,
                                            _picks,
                                            _reply);
    }

    // a command, one at a time: asked again
    d_desc_message_fill(_session,
                        D_DESC_MESSAGE_SAY_WHICH,
                        NULL,
                        0u,
                        _report->message,
                        sizeof(_report->message));
    (void)d_internal_desc_clarify_ask(
        _session,
        _text,
        _size,
        _asked,
        d_internal_desc_clarify_question(_session,
                                         _receivers,
                                         _picks,
                                         _report,
                                         (_asked ==
                                          D_INTERNAL_DESC_ASKED_READING),
                                         "or"),
        _report,
        _reply);
    _report->status = D_DESC_REFUSED;

    return D_DESC_REFUSED;
}

/**
 * @brief The sentence a question held is about, answered: read again, the
 *        picks found again, and the one the answer names done; every one,
 *        where it says so and that may be; nothing, where it says none.
 *
 * @param[in,out] _session    the session.
 * @param[in]     _receivers  the group.
 * @param[in]     _count      how many.
 * @param[in]     _asked      the question it held (D_INTERNAL_DESC_ASKED_*).
 * @param[in]     _answer     the answer, taken apart.
 * @param[in,out] _report     the answer's report, which becomes the held
 *                            sentence's.
 * @param[out]    _reply      what was said back.
 * @return as d_desc_offer_group; D_DESC_NOT_MINE where the answer names none of
 *         them, for the answer to be read as new.
 */
static int
d_internal_desc_clarify_answered(
    struct dj_desc*                       _session,
    const struct dj_desc_receiver* const* _receivers,
    size_t                                _count,
    unsigned                              _asked,
    const struct dj_internal_desc_answer* _answer,
    struct dj_desc_report*                _report,
    struct dj_desc_reply*                 _reply
)
{
    struct dj_internal_desc_picks picks;
    struct dj_internal_desc_picks set;
    char                          text[sizeof(_session->asked_text)];
    const size_t                  size = _session->asked_size;
    long                          named = -1;

    memcpy(text,
           _session->asked_text,
           size + 1u);

    // none: left as it is
    if (_answer->what == D_INTERNAL_DESC_ANSWER_NONE)
    {
        return d_internal_desc_clarify_left(_session,
                                            _asked,
                                            _report,
                                            _reply);
    }

    // the held sentence read again, and what would take it found again
    if ( (d_desc_read(_session,
                      text,
                      size,
                      _report) != D_DESC_OK)  ||
         (_report->count == 0u) )
    {
        return _report->status;
    }

    d_internal_desc_clarify_picks(_session,
                                  _receivers,
                                  _count,
                                  _report,
                                  &picks);

    // the plural's set, as it was asked of
    if (_asked == D_INTERNAL_DESC_ASKED_EACH)
    {
        d_internal_desc_clarify_plural(_session,
                                       _receivers,
                                       &picks,
                                       &set);
        picks = set;
    }

    // every one: each done, or asked again
    if (_answer->what == D_INTERNAL_DESC_ANSWER_ALL)
    {
        return d_internal_desc_clarify_all(_session,
                                           text,
                                           size,
                                           _receivers,
                                           _asked,
                                           &picks,
                                           _report,
                                           _reply);
    }

    named = d_internal_desc_clarify_named(_session,
                                          _receivers,
                                          &picks,
                                          _answer);

    // none of them named: the answer is read as new
    if (named < 0)
    {
        return D_DESC_NOT_MINE;
    }

    // a reading chosen: what would take it, which may still be several
    if (_asked == D_INTERNAL_DESC_ASKED_READING)
    {
        d_internal_desc_clarify_reading(&picks,
                                        picks.pick[named].reading,
                                        &set);

        return (set.count == 1u) ? d_internal_desc_clarify_do(_session,
                                                              _receivers,
                                                              _report,
                                                              set.pick[0],
                                                              _reply)
                                 : d_internal_desc_clarify_several(_session,
                                                                   text,
                                                                   size,
                                                                   _receivers,
                                                                   _report,
                                                                   &set,
                                                                   _reply);
    }

    return d_internal_desc_clarify_do(_session,
                                      _receivers,
                                      _report,
                                      picks.pick[named],
                                      _reply);
}

/**
 * @brief A sentence's picks acted on: the one done; several done, answered
 *        for each, asked about or refused (d_internal_desc_clarify_several);
 *        none taken but one refusing, its refusal and a suggestion, as
 *        d_desc_offer's; none at all, not for the first of the group.
 *
 * @param[in,out] _session    the session.
 * @param[in]     _text       the sentence.
 * @param[in]     _size       its size in bytes.
 * @param[in]     _receivers  the group; one at least.
 * @param[in,out] _report     its report.
 * @param[in,out] _picks      what would take it.
 * @param[out]    _reply      what was said back.
 * @return as d_desc_offer_group.
 */
static int
d_internal_desc_clarify_take(
    struct dj_desc*                       _session,
    const char*                           _text,
    size_t                                _size,
    const struct dj_desc_receiver* const* _receivers,
    struct dj_desc_report*                _report,
    struct dj_internal_desc_picks*        _picks,
    struct dj_desc_reply*                 _reply
)
{
    // one: done
    if (_picks->count == 1u)
    {
        return d_internal_desc_clarify_do(_session,
                                          _receivers,
                                          _report,
                                          _picks->pick[0],
                                          _reply);
    }

    // several
    if (_picks->count > 1u)
    {
        return d_internal_desc_clarify_several(_session,
                                               _text,
                                               _size,
                                               _receivers,
                                               _report,
                                               _picks,
                                               _reply);
    }

    // none taken, one refused: why, and a near word for one no lexicon had,
    // as d_desc_offer gives
    if (_picks->refused >= 0)
    {
        *_reply = _picks->refusal;
        (void)snprintf(_report->message,
                       sizeof(_report->message),
                       "%s",
                       _picks->refusal.why);
        _report->status = D_DESC_REFUSED;
        d_desc_internal_suggest(_session,
                                _text,
                                _size,
                                _receivers[_picks->refuser],
                                _report,
                                (size_t)_picks->refused);

        return _report->status;
    }

    // none at all: not for the first of them, named in the session's
    // language (DS120)
    const char* const name =
        d_desc_internal_receiver_word(_session,
                                      _receivers[0]->name);

    d_desc_message_fill(_session,
                        D_DESC_MESSAGE_NOT_FOR,
                        name,
                        strlen(name),
                        _report->message,
                        sizeof(_report->message));
    _report->status = D_DESC_NOT_MINE;

    return D_DESC_NOT_MINE;
}


//==============================================================================
// 7.  THE API
//==============================================================================

/*
d_desc_set_clarify
  D_DESC_CLARIFY_OFF or D_DESC_CLARIFY_ASK; a question held is dropped when
asking is turned off.
*/
int
d_desc_set_clarify(
    struct dj_desc* _session,
    unsigned        _mode
)
{
    // a session, and a mode it knows
    if ( (_session == NULL)                  ||
         ( (_mode != D_DESC_CLARIFY_OFF) &&
           (_mode != D_DESC_CLARIFY_ASK) ) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    _session->clarify = (uint8_t)_mode;
    _session->asked   = (_mode == D_DESC_CLARIFY_ASK)
                            ? _session->asked
                            : (uint8_t)D_INTERNAL_DESC_ASKED_NONE;

    return D_DESC_OK;
}

/*
d_desc_clarify
  The session's mode; off with no session.
*/
unsigned
d_desc_clarify(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? _session->clarify : D_DESC_CLARIFY_OFF;
}

/*
d_desc_set_clarify_list
  0 to 255.
*/
int
d_desc_set_clarify_list(
    struct dj_desc* _session,
    unsigned        _below
)
{
    // a session, and a bound that fits
    if ( (_session == NULL) ||
         (_below > 255u) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    _session->clarify_list = (uint8_t)_below;

    return D_DESC_OK;
}

/*
d_desc_clarify_list
  The session's bound; 0 with no session.
*/
unsigned
d_desc_clarify_list(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? _session->clarify_list : 0u;
}

/*
d_desc_offer_group
  A question held first: an answer acts on the sentence it was asked about,
and anything else drops it. Then "which one?" after a reply; then each
receiver's dry runs, and the one pick done, or several done, answered for
each, asked about or refused (d_internal_desc_clarify_several), or a refusal
or a pass.
*/
int
d_desc_offer_group(
    struct dj_desc*                       _session,
    const char*                           _text,
    size_t                                _size,
    const struct dj_desc_receiver* const* _receivers,
    size_t                                _count,
    struct dj_desc_report*                _report,
    struct dj_desc_reply*                 _reply
)
{
    struct dj_internal_desc_picks  picks;
    struct dj_internal_desc_answer answer;
    unsigned                       asked = D_INTERNAL_DESC_ASKED_NONE;

    if ( (_session == NULL)    ||
         (_receivers == NULL)  ||
         (_count == 0u)        ||
         (_report == NULL)     ||
         (_reply == NULL) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    memset(_reply,
           0,
           sizeof(*_reply));
    _count = (_count < D_CFG_DESC_GROUP) ? _count : D_CFG_DESC_GROUP;
    asked  = _session->asked;
    _session->group_count = (uint8_t)_count;

    // a question held: this sentence is its answer, or it is dropped
    _session->asked = (uint8_t)D_INTERNAL_DESC_ASKED_NONE;

    // a report of no reading
    if (_report->status != D_DESC_OK)
    {
        return _report->status;
    }

    // an answer to the question held
    if ( (asked != D_INTERNAL_DESC_ASKED_NONE)      &&
         (d_internal_desc_clarify_answer(_session,
                                         _report->readings[0].meaning,
                                         &answer))  &&
         (answer.what != D_INTERNAL_DESC_ANSWER_NOT) )
    {
        const int status = d_internal_desc_clarify_answered(_session,
                                                            _receivers,
                                                            _count,
                                                            asked,
                                                            &answer,
                                                            _report,
                                                            _reply);

        // an answer that names none: read again, as new
        if ( (status != D_DESC_NOT_MINE) ||
             (d_desc_read(_session,
                          _text,
                          _size,
                          _report) != D_DESC_OK) )
        {
            return (status != D_DESC_NOT_MINE) ? status : _report->status;
        }
    }

    // asked what the last reply was about (DS94 A)
    if ( (_session->clarify == D_DESC_CLARIFY_ASK)  &&
         (_session->about_count != 0u)              &&
         (d_internal_desc_clarify_asks_meant(
             _session,
             _report->readings[0].meaning)) )
    {
        _report->status = d_internal_desc_clarify_meant(_session,
                                                        _reply);

        return _report->status;
    }

    d_internal_desc_clarify_picks(_session,
                                  _receivers,
                                  _count,
                                  _report,
                                  &picks);

    return d_internal_desc_clarify_take(_session,
                                        _text,
                                        _size,
                                        _receivers,
                                        _report,
                                        &picks,
                                        _reply);
}

// dj_internal_desc_group
//   struct: a group, as a conversation's offering is given it.
struct dj_internal_desc_group
{
    const struct dj_desc_receiver* const* receivers;
    size_t                                count;
};

/**
 * @brief d_desc_offer_group, as a conversation's offering.
 *
 * @param[in]     _with     the group.
 * @param[in,out] _session  the session.
 * @param[in]     _text     the sentence.
 * @param[in]     _size     its size in bytes.
 * @param[in,out] _report   its report.
 * @param[out]    _reply    what was said back.
 * @return as d_desc_offer_group.
 */
static int
d_internal_desc_clarify_offer(
    const void*            _with,
    struct dj_desc*        _session,
    const char*            _text,
    size_t                 _size,
    struct dj_desc_report* _report,
    struct dj_desc_reply*  _reply
)
{
    const struct dj_internal_desc_group* group =
        (const struct dj_internal_desc_group*)_with;

    return d_desc_offer_group(_session,
                              _text,
                              _size,
                              group->receivers,
                              group->count,
                              _report,
                              _reply);
}

/*
d_desc_converse_group
  d_desc_converse's run, each sentence offered to the group.
*/
int
d_desc_converse_group(
    struct dj_desc*                       _session,
    const char*                           _text,
    size_t                                _size,
    const struct dj_desc_receiver* const* _receivers,
    size_t                                _count,
    const struct dj_desc_style*           _style,
    fn_desc_put                           _put,
    void*                                 _context
)
{
    const struct dj_internal_desc_group group = { _receivers,
                                                  _count };

    // a group
    if ( (_receivers == NULL) ||
         (_count == 0u) )
    {
        return -1;
    }

    return d_desc_internal_converse(_session,
                                    _text,
                                    _size,
                                    d_internal_desc_clarify_offer,
                                    &group,
                                    _style,
                                    _put,
                                    _context);
}
