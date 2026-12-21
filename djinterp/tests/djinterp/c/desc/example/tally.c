/*******************************************************************************
* djinterp [desc]                                                        tally.c
*
*   desc's minimum working example: a running total you talk to in English, a
* line at a time ("add 5": "The total is 5."; "what is the total?"). All of it
* is here: the two words desc's core English lacks, a receiver that takes the
* meanings it does and refuses the rest (the bindings guide, M1 and M2), and a
* loop. No construction of its own: the core grammar reads every sentence.
* tally.txt, beside it, gives tally.expected.
*   usage:   build.sh DJINTERP_ROOT && ./tally < tally.txt
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/desc/example/tally.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.30
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // fprintf, snprintf, fgets, stderr
#include <string.h>  // strlen, strcspn
// djinterp
#include "djinterp/c/desc/desc_session.h"  // sessions, receivers
#include "djinterp/c/desc/desc_en.h"       // English
// re_std
#include "re_std/c/cstdint/dstdint.h"  // int64_t


// dj_internal_words
//   constant: the words the tally adds to desc's core English, which has
// add, reset and total already, as a .lex file has them.
static const char dj_internal_words[] =
    "noun tally gloss=\"a running total\"\n"
    "verb subtract gloss=\"take a number away\"\n";

// dj_internal_tally
//   struct: the running total.
struct dj_internal_tally
{
    int64_t total;
};

/**
 * @brief Whether a term is the symbol named.
 *
 * @param[in] _session  the session the term is in.
 * @param[in] _term     the term.
 * @param[in] _name     the symbol's name.
 * @return 1 when it is, else 0.
 */
static int
d_internal_named(
    const struct dj_desc*      _session,
    const struct dj_desc_term* _term,
    const char*                _name
)
{
    return ( (_term != NULL)                      &&
             (_term->kind == D_DESC_TERM_SYMBOL)  &&
             (_term->symbol == d_desc_symbol_find(_session,
                                                  _name,
                                                  strlen(_name))) );
}

/**
 * @brief Whether a meaning is the one an s-expression writes.
 *
 * @param[in,out] _session   the session; the s-expression is read in its
 *                           scratch.
 * @param[in]     _meaning   the meaning.
 * @param[in]     _expected  the s-expression.
 * @return 1 when it is, else 0.
 */
static int
d_internal_means(
    struct dj_desc*            _session,
    const struct dj_desc_term* _meaning,
    const char*                _expected
)
{
    return d_desc_term_equal(_meaning,
                             d_desc_term_read(_session,
                                              _expected,
                                              strlen(_expected)));
}

/**
 * @brief "The total is N." as a term: (statement (clause be (subj (np total
 *        (det the))) (comp N))).
 *
 * @param[in,out] _session  the session, whose scratch holds the term.
 * @param[in]     _total    the total.
 * @return the term, or `NULL` when the scratch is spent.
 */
static const struct dj_desc_term*
d_internal_total(
    struct dj_desc* _session,
    int64_t         _total
)
{
    const struct dj_desc_term* comp[2] = { 0 };
    const struct dj_desc_term* clause[4] = { 0 };
    const struct dj_desc_term* statement[2] = { 0 };

    comp[0]      = d_desc_term_symbol(_session,
                                      "comp");
    comp[1]      = d_desc_term_integer(_session,
                                       _total);
    clause[0]    = d_desc_term_symbol(_session,
                                      "clause");
    clause[1]    = d_desc_term_symbol(_session,
                                      "be");
    clause[2]    = d_desc_term_read(_session,
                                    "(subj (np total (det the)))",
                                    27u);
    clause[3]    = d_desc_term_list(_session,
                                    comp,
                                    2u);
    statement[0] = d_desc_term_symbol(_session,
                                      "statement");
    statement[1] = d_desc_term_list(_session,
                                    clause,
                                    4u);

    return d_desc_term_list(_session,
                            statement,
                            2u);
}

/**
 * @brief One command of the tally's: "add 5" and "subtract 3", (clause add (obj
 *        5)) with nothing else said, and "reset the tally".
 *
 * @param[in,out] _tally    the tally.
 * @param[in,out] _session  the session.
 * @param[in]     _clause   the command's clause.
 * @param[in]     _dry      0 to act; else only to answer whether it would.
 * @param[out]    _reply    on a refusal, why.
 * @return D_DESC_OK; D_DESC_REFUSED for an add or a subtract that says more;
 *         D_DESC_NOT_MINE for any other clause.
 *
 * An add or a subtract that says more ("add 5 twice", "add 5 to the list") is
 * refused, never done as if the rest were not there (M2).
 */
static int
d_internal_command(
    struct dj_internal_tally*  _tally,
    struct dj_desc*            _session,
    const struct dj_desc_term* _clause,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    const struct dj_desc_term* verb = d_desc_term_item(_clause,
                                                       1);
    int64_t                    n    = 0;
    const int                  add  = d_internal_named(_session,
                                                       verb,
                                                       "add");

    // add or subtract
    if ( (d_desc_term_is(_session,
                         _clause,
                         "clause")) &&
         ( (add) ||
           (d_internal_named(_session,
                             verb,
                             "subtract")) ) )
    {
        // not one whole number
        if ( (_clause->count != 3u) ||
             (d_desc_term_integer_of(d_desc_term_item(d_desc_term_part(_session,
                                                                       _clause,
                                                                       "obj"),
                                                      1),
                                     &n) != 0) )
        {
            snprintf(_reply->why,
                     sizeof(_reply->why),
                     "I %s a whole number "
                     "and nothing more: %s 5.",
                     add ? "add" : "subtract",
                     add ? "add" : "subtract");

            return D_DESC_REFUSED;
        }

        _tally->total += _dry ? 0 : (add ? n : -n);

        return D_DESC_OK;
    }

    // reset the tally
    if (d_internal_means(_session,
                         _clause,
                         "(clause reset (obj (np tally "
                         "(det the))))"))
    {
        _tally->total = _dry ? _tally->total : 0;

        return D_DESC_OK;
    }

    return D_DESC_NOT_MINE;
}

/**
 * @brief The tally's receiver: what it does with a meaning desc read.
 *
 * @param[in,out] _context  the tally.
 * @param[in,out] _session  the session.
 * @param[in]     _meaning  the reading's meaning.
 * @param[in]     _dry      1 when desc asks whether it would; 0 when it tells
 *                          it to.
 * @param[out]    _reply    the total; on a refusal, why.
 * @return D_DESC_OK; D_DESC_REFUSED when a command is refused; D_DESC_NOT_MINE
 *         for anything not the tally's.
 *
 * A command, or commands one after the other ("add 3, then subtract 2":
 * (command (and C1 C2))), all of them or none: each is checked before any is
 * done. "what is the total?" is answered. desc asks first whether it would
 * (_dry 1), then tells it to (_dry 0); either way it answers with the total.
 */
static int
d_internal_accept(
    void*                      _context,
    struct dj_desc*            _session,
    const struct dj_desc_term* _meaning,
    int                        _dry,
    struct dj_desc_reply*      _reply
)
{
    struct dj_internal_tally*  tally = (struct dj_internal_tally*)_context;
    const struct dj_desc_term* said  = d_desc_term_item(_meaning,
                                                        1);
    size_t                     first = 0;
    size_t                     count = 1;
    int                        r     = D_DESC_NOT_MINE;

    // a command
    if (d_desc_term_is(_session,
                       _meaning,
                       "command"))
    {
        // a sequence's commands are its items after (and)
        if (d_desc_term_is(_session,
                           said,
                           "and"))
        {
            first = 1;
            count = said->count - 1u;
        }

        // first every one checked, then, told to, every one done
        for (int pass = 1; pass >= (_dry ? 1 : 0); --pass)
        {
            // each command of the sequence
            for (size_t i = 0; i < count; ++i)
            {
                r = d_internal_command(tally,
                                       _session,
                                       first ? said->items[first + i] : said,
                                       pass,
                                       _reply);

                // one refused: the sequence refused
                if (r != D_DESC_OK)
                {
                    return r;
                }
            }
        }
    }
    else if (d_internal_means(_session,
                              _meaning,
                              "(question (clause be (subj "
                              "(np total (det the))) (comp "
                              "(wh what))))"))
    {
        r = D_DESC_OK;
    }

    // done: the total said
    if ( (r == D_DESC_OK) &&
         (!_dry) )
    {
        _reply->say[_reply->count++] = d_internal_total(_session,
                                                        tally->total);
    }

    return r;
}

/**
 * @brief Puts a line desc writes back on standard output, indented.
 *
 * @param[in] _context  unused.
 * @param[in] _text     the line.
 * @param[in] _size     its size in bytes.
 * @return 0, to go on.
 */
static int
d_internal_put(
    void*       _context,
    const char* _text,
    size_t      _size
)
{
    (void)_context;
    printf("   %.*s\n",
           (int)_size,
           _text);

    return 0;
}

/*
main
  A session of English, the two words it lacks and the receiver are set up,
then each line of standard input is run, its replies written back.
*/
int
main(void)
{
    struct dj_internal_tally tally     = { 0 };
    struct dj_desc_receiver  receiver  = { 0 };
    char                     line[256] = { 0 };

    // a session in English, and the tally's words above its core's
    struct dj_desc*         session = d_desc_new(&dj_desc_en);
    struct dj_desc_lexicon* words   = d_desc_lexicon_new(&dj_desc_en,
                                                         "tally");

    // no session, no words, or words that do not load
    if ( (session == NULL)               ||
         (words == NULL)                 ||
         (d_desc_lexicon_load(words,
                              dj_internal_words,
                              sizeof(dj_internal_words) - 1u,
                              NULL,
                              0u) != 0)  ||
         (d_desc_use(session,
                     words) != 0) )
    {
        fprintf(stderr,
                "tally: desc did not start\n");
        d_desc_free(session);
        d_desc_lexicon_free(words);

        return 1;
    }

    receiver.object.meta = &dj_desc_receiver_meta;
    receiver.name        = "tally";
    receiver.context     = &tally;
    receiver.accept      = d_internal_accept;

    // a line at a time: read, offered to the tally, its reply written back
    while (fgets(line,
                 sizeof(line),
                 stdin) != NULL)
    {
        const size_t n = strcspn(line,
                                 "\r\n");
        line[n] = '\0';

        // a reply: said
        if (n != 0u)
        {
            printf("> %s\n",
                   line);
            (void)d_desc_converse(session,
                                  line,
                                  n,
                                  &receiver,
                                  NULL,
                                  d_internal_put,
                                  NULL);
        }
    }

    // the lexicon outlives the session that reads through it
    d_desc_free(session);
    d_desc_lexicon_free(words);

    return 0;
}
