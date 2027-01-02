/*******************************************************************************
* djinterp [desc]                                                     desc_glr.c
*
*   Step 5's parser (desc's parser plan): a sentence read by parsegen's
* generalized LR parser (glr.h) on the LALR(1) tables desc's frontend makes of
* the session's grammar (desc_lr.h), as S and as Q in one parse. The input is
* a lattice: each token's terminals, as the reader matches them (desc_read.c,
* section 8), and a skip over each one-word filler, which costs 1 (DS6 A).
* At each reduction the reader's own code reads the construction, list, join
* or run from what its pieces read - its agreement, the features its slots
* want, its meaning and its cost - and a reduction the reader would not read
* is rejected. What reads alike is made once, so the forest packs it. A
* construction that reads no words is a piece with no place, read where it
* is used, since an empty reading has no token to stand at; a category may
* begin with itself.
*   A reading's cost is its penalty and the fillers it left out; of a meaning
* read more than one way, the cheapest, then the one that leaves out fewest,
* is made again, so that what it saw (its parts, its evidence) is its own. The
* penalty it reports leaves the fillers out, and their words are kept for the
* report. Where nothing reads, the parse's failure report - the furthest
* token it was alive at, and the terminals that could have come there - is
* kept as the chart reader keeps what it expected, for the message (DS8 A).
* A word that agrees is named in the form what was read before it asks for,
* found by walking back through the stacks the parse left (DS9 A). The
* parser reads every grammar desc loads; the chart reader reads only as its
* oracle.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_glr.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./desc_internal.h"                                  // the engine
#include "../../../../inc/djinterp/c/desc/desc_lr.h"          // the tables
#include "../../../../inc/djinterp/modules/parsegen/c/glr.h"  // the parser
#include "../../../../inc/djinterp/modules/parsegen/c/lr.h"   // their parts
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <stdlib.h>  // calloc, free
#include <string.h>  // memcpy, memset, strcmp, strlen
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint16_t,
                                                       // uint32_t, uint64_t


//==============================================================================
// 1.  WHAT THE PARSER HOLDS
//==============================================================================

// D_INTERNAL_DESC_GLR_START to D_INTERNAL_DESC_GLR_JOIN_MORE
//   constants: what a production does at a reduction, its part's shape; a
// tail's step (d_internal_desc_glr_flat) is its shape less
// D_INTERNAL_DESC_GLR_TAIL_END.

// D_INTERNAL_DESC_GLR_START
//   constant: $accept, the parser's own start; a production of no shape the
// hook knows is given it, and refused (d_internal_desc_glr_shape).
#define D_INTERNAL_DESC_GLR_START            0u

// D_INTERNAL_DESC_GLR_CONSTRUCTION
//   constant: a construction's, read from its pieces.
#define D_INTERNAL_DESC_GLR_CONSTRUCTION     1u

// D_INTERNAL_DESC_GLR_OPT_OUT
//   constant: [x], left out.
#define D_INTERNAL_DESC_GLR_OPT_OUT          2u

// D_INTERNAL_DESC_GLR_OPT_SAID
//   constant: [x], said.
#define D_INTERNAL_DESC_GLR_OPT_SAID         3u

// D_INTERNAL_DESC_GLR_ALT
//   constant: {a|b}, an alternative: its part's said is which.
#define D_INTERNAL_DESC_GLR_ALT              4u

// D_INTERNAL_DESC_GLR_AGREE
//   constant: {is|are}, a form: its part's said is which.
#define D_INTERNAL_DESC_GLR_AGREE            5u

// D_INTERNAL_DESC_GLR_RUN_NONE
//   constant: {many X}, none.
#define D_INTERNAL_DESC_GLR_RUN_NONE         6u

// D_INTERNAL_DESC_GLR_RUN_MORE
//   constant: {many X}, the run so far and one X more.
#define D_INTERNAL_DESC_GLR_RUN_MORE         7u

// D_INTERNAL_DESC_GLR_LIST_ONE
//   constant: a list of one item (list1).
#define D_INTERNAL_DESC_GLR_LIST_ONE         8u

// D_INTERNAL_DESC_GLR_LIST_FULL
//   constant: a list: its first item X, and its tail.
#define D_INTERNAL_DESC_GLR_LIST_FULL        9u

// D_INTERNAL_DESC_GLR_TAIL_END
//   constant: a list's tail w X: its conjunction and last item.
#define D_INTERNAL_DESC_GLR_TAIL_END        10u

// D_INTERNAL_DESC_GLR_TAIL_SERIAL
//   constant: a list's tail , w X: a separator, the conjunction and the
// last item.
#define D_INTERNAL_DESC_GLR_TAIL_SERIAL     11u

// D_INTERNAL_DESC_GLR_TAIL_MORE
//   constant: a list's tail , X and the tail after it: a separator, an
// item and the rest.
#define D_INTERNAL_DESC_GLR_TAIL_MORE       12u

// D_INTERNAL_DESC_GLR_JOIN_FIRST
//   constant: a join's first two items, X w X.
#define D_INTERNAL_DESC_GLR_JOIN_FIRST      13u

// D_INTERNAL_DESC_GLR_JOIN_MORE
//   constant: the join so far, w and one X more.
#define D_INTERNAL_DESC_GLR_JOIN_MORE       14u

// D_INTERNAL_DESC_GLR_KIDS
//   constant: the most pieces one production has (desc_lr.c's
// D_INTERNAL_DESC_LR_PARTS).
#define D_INTERNAL_DESC_GLR_KIDS      128u

// D_INTERNAL_DESC_GLR_TIED
//   constant: the most derivations of one cost weighed for the fewest fillers
// left out (d_internal_desc_glr_choose).
#define D_INTERNAL_DESC_GLR_TIED       32u

// D_INTERNAL_DESC_GLR_BUCKETS
//   constant: the buckets of the table that makes each piece once.
#define D_INTERNAL_DESC_GLR_BUCKETS  1024u

// D_INTERNAL_DESC_GLR_SKIPPED
//   constant: the most fillers' tokens a reading keeps for the report; past
// them, fillers are counted only.
#define D_INTERNAL_DESC_GLR_SKIPPED    16u

// D_INTERNAL_DESC_GLR_NONE
//   constant: no index: no start, no family known yet, no symbol after a dot.
#define D_INTERNAL_DESC_GLR_NONE      0xFFFFFFFFu

// dj_internal_desc_glr_fits
//   typedef: refused at compile time where a piece's address does not fit the
// parser's 64-bit value of a node.
typedef char dj_internal_desc_glr_fits[(sizeof(void*) <= 8u) ? 1 : -1];

// dj_internal_desc_glr_production
//   struct: a production's part: what it does, and for a choice its
// alternative and for an agreement its form.
struct dj_internal_desc_glr_production
{
    uint8_t   shape;  // what it does: a D_INTERNAL_DESC_GLR_ shape
    uint8_t   said;   // a choice's alternative, an agreement's form
};

// dj_desc_glr
//   struct: the session's parser for one set of grammars: desc's frontend's
// build of it, its tables, what each production does, and its starts.
struct dj_desc_glr
{
    struct dj_desc_lr*                        lr;        // the build
    const struct dj_parsegen_tables*          tables;    // its LALR(1) tables
    struct dj_internal_desc_glr_production*   productions;
                                                         // each one's part
    uint32_t                                  start[2];  // S's and Q's
                                                         // index among the
                                                         // starts, or NONE
    uint64_t                                  digest;    // the set it was
                                                         // made for
    int                                       status;    // D_DESC_OK, or why
                                                         // no tables were made
};

// dj_internal_desc_glr_piece
//   struct: a piece as the parser holds it: the reader's piece, and its
// address as the parser's value of a node.
struct dj_internal_desc_glr_piece
{
    struct dj_desc_piece   piece;  // the reader's piece
    uint64_t               value;  // its address, a node's value
};

// dj_internal_desc_glr_kept
//   struct: one piece made, by what it reads alike by: an entry of the table
// that makes each piece once.
struct dj_internal_desc_glr_kept
{
    struct dj_internal_desc_glr_kept*    next;   // the next in its bucket
    uint64_t                             hash;   // its key's hash
    uint32_t                             lhs;    // the rule a reading reads
    struct dj_internal_desc_glr_piece*   piece;  // the piece
};

// dj_internal_desc_glr_parse
//   struct: one parse: the reduce hook's context.
struct dj_internal_desc_glr_parse
{
    struct dj_desc*                       session;  // the session
    const struct dj_desc_glr*             glr;      // its parser
    struct dj_desc_chart*                 chart;    // the reader's matching
    struct dj_internal_desc_glr_kept**    buckets;  // each piece made once
    struct dj_internal_desc_glr_piece**   words;    // a word's, by token
    int                                   intern;   // 1: each piece made
                                                    // once; 0: made again,
                                                    // apart
    int                                   spent;    // 1 once the scratch is
                                                    // spent
};

// dj_internal_desc_glr_key
//   struct: what makes a piece what it is: a reading of a rule over its
// tokens (lhs, at, its result's end, features and term), or its parts (kind,
// said, at, result, kids, and an empty construction's handle).
struct dj_internal_desc_glr_key
{
    uint32_t                             lhs;        // the rule it reads
    uint8_t                              kind;       // a D_DESC_PIECE_ kind
    uint8_t                              said;       // which alternative,
                                                     // form or step
    uint16_t                             at;         // its first token
    uint16_t                             handle;     // an empty
                                                     // construction's
    const struct dj_desc_result*         result;     // what it read, or NULL
    const struct dj_desc_piece* const*   kids;       // its pieces
    uint16_t                             kid_count;  // how many
    uint8_t                              by_result;  // 1: a reading, alike
                                                     // by its result
};


//==============================================================================
// 2.  THE TABLES, AND WHAT EACH PRODUCTION DOES
//==============================================================================

/**
 * @brief Writes the name of the node desc_lr.c makes an element's atom: a
 *        category's rule, a terminal, or a piece's rule.
 *
 * @param[in]  _session   the session.
 * @param[in]  _index     the element's index in the grammar.
 * @param[out] _out       the buffer.
 * @param[in]  _capacity  its size in bytes.
 */
static void
d_internal_desc_glr_atom(
    struct dj_desc* _session,
    size_t          _index,
    char*           _out,
    size_t          _capacity
)
{
    const struct dj_desc_grammar*   g = &_session->grammar;
    const struct dj_desc_elem*      e = &g->elems[_index];

    // a slot, a lemma, a word, the article, or a piece
    switch (e->type)
    {
        case D_DESC_ELEM_SLOT:
            // a slot that takes a category: that category's name
            if (e->take & D_DESC_TAKE_CATEGORY)
            {
                (void)snprintf(
                    _out,
                    _capacity,
                    "%s",
                    d_desc_symbol_text(_session,
                                       g->categories[e->take & 0xFFu]));

                return;
            }

            (void)d_desc_internal_terminal_name(_session,
                                                e,
                                                _out,
                                                _capacity);

            break;

        case D_DESC_ELEM_LIT:
        case D_DESC_ELEM_ART:
        case D_DESC_ELEM_LEMMA:
            (void)d_desc_internal_terminal_name(_session,
                                                e,
                                                _out,
                                                _capacity);

            break;

        default:
            (void)d_desc_internal_piece_name(_session,
                                             _index,
                                             _out,
                                             _capacity);

            break;
    }

    return;
}

/**
 * @brief Whether elements _lo to _hi are a production's right side, piece by
 *        piece.
 *
 * @param[in] _session     the session.
 * @param[in] _tables      the tables.
 * @param[in] _production  the production.
 * @param[in] _lo          the first element.
 * @param[in] _hi          the element past the last.
 * @return 1 when they are, else 0.
 */
static int
d_internal_desc_glr_same_run(
    struct dj_desc*                  _session,
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _production,
    size_t                           _lo,
    size_t                           _hi
)
{
    const uint32_t   first = _tables->production_rhs[_production];
    const uint32_t   n     = _tables->production_rhs[_production + 1u] - first;
    char             name[D_CFG_DESC_LINE + 16] = { 0 };
    uint32_t         k = 0;

    // each piece of the run, against the production's symbols
    for (size_t i = _lo;
         i < _hi;
         i = d_desc_internal_piece_end(&_session->grammar,
                                       i), ++k)
    {
        // more pieces than symbols
        if (k >= n)
        {
            return 0;
        }

        d_internal_desc_glr_atom(_session,
                                 i,
                                 name,
                                 sizeof(name));

        // a piece whose name is not the symbol's
        if (strcmp(name,
                   d_parsegen_tables_symbol_name(_tables,
                                                 _tables->rhs[first + k])) != 0)
        {
            return 0;
        }
    }

    return (k == n);
}

/**
 * @brief Which alternative of a choice a production is.
 *
 * @param[in] _session     the session.
 * @param[in] _tables      the tables.
 * @param[in] _production  the production.
 * @param[in] _e           the choice.
 * @return the alternative's index, or -1 when it is none of them.
 */
static int
d_internal_desc_glr_alternative(
    struct dj_desc*                  _session,
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _production,
    const struct dj_desc_elem*       _e
)
{
    const struct dj_desc_grammar*   g = &_session->grammar;
    size_t                          lo = 0u;
    size_t                          i = 0u;
    int                             k = 0;

    // each word of the choice; an empty one ends an alternative
    for (lo = _e->lo, i = _e->lo; i <= _e->hi; ++i)
    {
        // inside an alternative: on to its end
        if ( (i < _e->hi) &&
             (!( (g->elems[i].type == D_DESC_ELEM_LIT) &&
                 (g->elems[i].symbol == 0u) )) )
        {
            continue;
        }

        // the production is this alternative
        if (d_internal_desc_glr_same_run(_session,
                                         _tables,
                                         _production,
                                         lo,
                                         i))
        {
            return k;
        }

        lo = i + 1u;
        ++k;
    }

    return -1;
}

/**
 * @brief Which form of an agreement a production says.
 *
 * @param[in] _session     the session.
 * @param[in] _tables      the tables.
 * @param[in] _production  the production.
 * @param[in] _e           the agreement.
 * @return 0 its first form, 1 its second, or -1 for neither.
 */
static int
d_internal_desc_glr_form(
    struct dj_desc*                  _session,
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _production,
    const struct dj_desc_elem*       _e
)
{
    struct dj_desc_elem   lit = { 0 };
    char                  name[256] = { 0 };

    const char* said = d_parsegen_tables_symbol_name(
                           _tables,
                           _tables->rhs[_tables->production_rhs[_production]]);
    memset(&lit,
           0,
           sizeof(lit));
    lit.type   = D_DESC_ELEM_LIT;
    lit.symbol = _e->symbol;
    (void)d_desc_internal_terminal_name(_session,
                                        &lit,
                                        name,
                                        sizeof(name));

    // the name said: the [ ] said
    if (strcmp(name,
               said) == 0)
    {
        return 0;
    }

    lit.symbol = _e->separator;
    (void)d_desc_internal_terminal_name(_session,
                                        &lit,
                                        name,
                                        sizeof(name));

    return (strcmp(name,
                   said) == 0) ? 1 : -1;
}

/**
 * @brief What a list's production does, by its right side and its rule's name.
 *
 * @param[in] _tables      the tables.
 * @param[in] _production  the production.
 * @param[in] _e           the list.
 * @return its shape; D_INTERNAL_DESC_GLR_START for none a list has.
 */
static unsigned
d_internal_desc_glr_list_shape(
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _production,
    const struct dj_desc_elem*       _e
)
{
    const uint32_t   first = _tables->production_rhs[_production];
    const uint32_t   n     = _tables->production_rhs[_production + 1u] - first;
    const uint32_t   lhs   = _tables->production_lhs[_production];
    const char*      name  = d_parsegen_tables_symbol_name(_tables,
                                                           lhs);
    const size_t     size  = strlen(name);

    // a tail: its end, more of it, or the serial comma
    if ( (size > 5u) &&
         (strcmp(name + size - 5u,
                 ".tail") == 0) )
    {
        return (n == 2u) ? D_INTERNAL_DESC_GLR_TAIL_END
               : (n != 3u) ? D_INTERNAL_DESC_GLR_START
               : (_tables->rhs[first + 2u] == lhs)
                     ? D_INTERNAL_DESC_GLR_TAIL_MORE
                     : D_INTERNAL_DESC_GLR_TAIL_SERIAL;
    }

    // one item alone
    if (n == 1u)
    {
        return D_INTERNAL_DESC_GLR_LIST_ONE;
    }

    // a list joined by its own word: its first join or another
    if (_e->symbol == _e->separator)
    {
        return (n != 3u) ? D_INTERNAL_DESC_GLR_START
               : (_tables->rhs[first] == lhs) ? D_INTERNAL_DESC_GLR_JOIN_MORE
                                              : D_INTERNAL_DESC_GLR_JOIN_FIRST;
    }

    return (n == 2u) ? D_INTERNAL_DESC_GLR_LIST_FULL
                     : D_INTERNAL_DESC_GLR_START;
}

/**
 * @brief Finds what a production does: the parser's own start; a
 *        construction's; or what its piece's rule does by the piece and its
 *        right side.
 *
 * @param[in]     _session     the session.
 * @param[in,out] _glr         the parser: the production's part.
 * @param[in]     _production  the production.
 * @return 0, or -1 for a production that is none of them, which no grammar
 *         desc's frontend lowers makes.
 */
static int
d_internal_desc_glr_shape(
    struct dj_desc*     _session,
    struct dj_desc_glr* _glr,
    uint32_t            _production
)
{
    const struct dj_parsegen_tables*          t = _glr->tables;
    const uint32_t                            handle =
        t->production_handle[_production];
    const uint32_t                            n =
        t->production_rhs[_production + 1u] - t->production_rhs[_production];
    int                                       said = 0;

    struct dj_internal_desc_glr_production* p = &_glr->productions[_production];

    // a start's production
    if (_production < t->start_count)
    {
        p->shape = D_INTERNAL_DESC_GLR_START;

        return 0;
    }

    // a construction's
    if (handle < _session->grammar.count)
    {
        p->shape = D_INTERNAL_DESC_GLR_CONSTRUCTION;

        return 0;
    }

    const struct dj_desc_elem* e = d_desc_internal_lr_piece_elem(_glr->lr,
                                                                 handle);

    // else a piece's: [ ], a choice, a list, or a run
    switch ( (e != NULL) ? e->type : 0u )
    {
        case D_DESC_ELEM_OPT:
            p->shape = (n == 0u) ? D_INTERNAL_DESC_GLR_OPT_OUT
                                 : D_INTERNAL_DESC_GLR_OPT_SAID;
            break;

        case D_DESC_ELEM_ALT:
            said     = d_internal_desc_glr_alternative(_session,
                                                       t,
                                                       _production,
                                                       e);
            p->shape = D_INTERNAL_DESC_GLR_ALT;
            break;

        case D_DESC_ELEM_AGREE:
            said     = (n == 1u) ? d_internal_desc_glr_form(_session,
                                                            t,
                                                            _production,
                                                            e)
                                 : -1;
            p->shape = D_INTERNAL_DESC_GLR_AGREE;
            break;

        case D_DESC_ELEM_MANY:
            p->shape = (n == 0u) ? D_INTERNAL_DESC_GLR_RUN_NONE
                       : (n == 2u) ? D_INTERNAL_DESC_GLR_RUN_MORE
                                   : D_INTERNAL_DESC_GLR_START;
            break;

        case D_DESC_ELEM_LIST:
            p->shape = (uint8_t)d_internal_desc_glr_list_shape(t,
                                                               _production,
                                                               e);
            break;

        default:
            p->shape = D_INTERNAL_DESC_GLR_START;
            break;
    }

    p->said = (uint8_t)( (said > 0) ? said : 0 );

    return ( (p->shape == D_INTERNAL_DESC_GLR_START) ||
             (said < 0) ) ? -1 : 0;
}

/**
 * @brief Whether every production of the tables does something the hook knows,
 *        as every production desc's frontend makes does; finds S's and Q's
 *        starts.
 *
 * @param[in]     _session  the session.
 * @param[in,out] _glr      the parser: each production's part, and its starts.
 * @return D_DESC_OK, or D_DESC_BAD_TEXT.
 */
static int
d_internal_desc_glr_check(
    struct dj_desc*     _session,
    struct dj_desc_glr* _glr
)
{
    const struct dj_parsegen_tables*   t = _glr->tables;
    const struct dj_desc_grammar*      g = &_session->grammar;

    // each production must have a shape
    for (uint32_t p = 0; p < t->production_count; ++p)
    {
        if (d_internal_desc_glr_shape(_session,
                                      _glr,
                                      p) != 0)
        {
            return D_DESC_BAD_TEXT;
        }
    }

    const char* s = d_desc_symbol_text(_session,
                                       g->categories[g->sentence]);
    const char* q = d_desc_symbol_text(_session,
                                       g->categories[g->question]);
    _glr->start[0] = D_INTERNAL_DESC_GLR_NONE;
    _glr->start[1] = D_INTERNAL_DESC_GLR_NONE;

    // each start, for the sentence's and the question's
    for (uint32_t k = 0; k < t->start_count; ++k)
    {
        const char* name = d_parsegen_tables_symbol_name(t,
                                                         t->start_symbol[k]);

        // the sentence's start
        if (strcmp(name,
                   s) == 0)
        {
            _glr->start[0] = k;
        }
        else if (strcmp(name,
                        q) == 0)
        {
            _glr->start[1] = k;
        }
    }

    return D_DESC_OK;
}

/**
 * @brief Makes the session's parser: its grammar's LALR(1) tables, and what
 *        each production does.
 *
 * @note One whose tables could not be made says why in its status, and is kept
 *       until the grammar changes.
 *
 * @param[in] _session  the session.
 * @return the parser, or `NULL` when there is no memory for it.
 */
static struct dj_desc_glr*
d_internal_desc_glr_make(
    struct dj_desc* _session
)
{
    struct dj_desc_glr* glr = (struct dj_desc_glr*)calloc(1u,
                                                          sizeof(*glr));

    // no memory for the parser
    if (glr == NULL)
    {
        return NULL;
    }

    glr->digest     = d_desc_internal_grammar_digest(_session);
    // the exact pass left out where the session reads without it (DS147 A)
    // and they stop at the session's budget (DS142 C)
    glr->status     = d_desc_lr_build(_session,
                                      D_DESC_LR_LALR     |
                                      D_DESC_LR_BUDGETED |
                                      ( (_session->lr_exact == 0u)
                                            ? D_DESC_LR_NO_EXACT : 0u ),
                                      &glr->lr);
    glr->tables     = d_desc_lr_tables(glr->lr);

    // a build that failed, or no tables
    if ( (glr->status != D_DESC_OK) ||
         (glr->tables == NULL) )
    {
        glr->status = (glr->status != D_DESC_OK) ? glr->status
                                                 : D_DESC_BAD_TEXT;

        return glr;
    }

    glr->productions = (struct dj_internal_desc_glr_production*)calloc(
                           glr->tables->production_count + 1u,
                           sizeof(*glr->productions));
    glr->status      = (glr->productions != NULL)
                           ? d_internal_desc_glr_check(_session,
                                                       glr)
                           : D_DESC_NO_MEMORY;

    return glr;
}

/*
d_desc_internal_glr_free
  Its build, which holds its tables, then its parts and itself. `NULL` is left
alone.
*/
void
d_desc_internal_glr_free(
    struct dj_desc_glr* _glr
)
{
    // nothing to free
    if (_glr == NULL)
    {
        return;
    }

    d_desc_lr_free(_glr->lr);
    free(_glr->productions);
    free(_glr);

    return;
}

/*
d_desc_internal_parsers_free
  Each parser the session keeps, and the one it read with last, which is one of
them.
*/
void
d_desc_internal_parsers_free(
    struct dj_desc* _session
)
{
    // each parser kept
    for (size_t i = 0; i < D_DESC_PARSERS; ++i)
    {
        d_desc_internal_glr_free(_session->parsers[i]);
        _session->parsers[i] = NULL;
    }

    _session->glr = NULL;

    return;
}

/**
 * @brief Puts a parser first among those the session keeps, the ones before its
 *        place one place on, and makes it the one the session reads with.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _at       the place it is moved from; the last place for a new
 *                          one.
 * @param[in]     _glr      the parser.
 * @param[in]     _digest   the digest of the set it was made for.
 */
static void
d_internal_desc_glr_latest(
    struct dj_desc*     _session,
    size_t              _at,
    struct dj_desc_glr* _glr,
    uint64_t            _digest
)
{
    // the parsers after it moved down, this one first
    for (size_t i = _at; i > 0u; --i)
    {
        _session->parsers[i]        = _session->parsers[i - 1u];
        _session->parser_digests[i] = _session->parser_digests[i - 1u];
    }

    _session->parsers[0]        = _glr;
    _session->parser_digests[0] = _digest;
    _session->glr               = _glr;

    return;
}

/**
 * @brief The session's parser for its set of grammars as it stands: the one it
 *        read with last, or one it keeps for the set's digest, or one made now.
 *
 * @note The parsers it keeps (D_CFG_DESC_PARSERS) go by when each was last read
 *       with, the latest first, and a new one takes the place of the one read
 *       with longest ago; so a pack unloaded and loaded again, or a set read
 *       with lately, costs no new tables (desc_pack.h).
 *
 * @param[in,out] _session  the session.
 * @return the parser, or `NULL` when none can be made.
 */
static const struct dj_desc_glr*
d_internal_desc_glr_ready(
    struct dj_desc* _session
)
{
    const uint64_t        digest = d_desc_internal_grammar_digest(_session);

    // the parser for this grammar, made already
    if ( (_session->glr != NULL) &&
         (_session->glr->digest == digest) )
    {
        return _session->glr;
    }

    // else one kept, for the same grammar
    for (size_t i = 0; i < D_DESC_PARSERS; ++i)
    {
        if ( (_session->parsers[i] != NULL) &&
             (_session->parser_digests[i] == digest) )
        {
            d_internal_desc_glr_latest(_session,
                                       i,
                                       _session->parsers[i],
                                       digest);

            return _session->glr;
        }
    }

    struct dj_desc_glr* glr = d_internal_desc_glr_make(_session);

    // else a new one, if there is memory
    if (glr == NULL)
    {
        return NULL;
    }

    d_desc_internal_glr_free(_session->parsers[D_DESC_PARSERS - 1u]);
    d_internal_desc_glr_latest(_session,
                               D_DESC_PARSERS - 1u,
                               glr,
                               digest);

    return glr;
}


//==============================================================================
// 3.  PIECES, EACH MADE ONCE
//==============================================================================

/**
 * @brief A pointer's bits, for a hash.
 *
 * @param[in] _pointer  the pointer.
 * @return its bits.
 */
static uint64_t
d_internal_desc_glr_address(
    const void* _pointer
)
{
    uint64_t bits = 0;

    memcpy(&bits,
           &_pointer,
           sizeof(_pointer));

    return bits;
}

/**
 * @brief A term's hash, alike for terms d_desc_term_equal finds equal: a
 *        number's by its kind alone, since equal numbers may be written apart.
 *
 * @param[in] _term  the term, or `NULL`.
 * @return its hash; 0 for `NULL`.
 */
static uint64_t
d_internal_desc_glr_term_hash(
    const struct dj_desc_term* _term
)
{
    // no term hashes as 0
    if (_term == NULL)
    {
        return 0u;
    }

    uint64_t hash = d_hash_combine64((uint64_t)_term->kind,
                                     _term->flags);

    // a list by its count, then its items
    if (_term->kind == D_DESC_TERM_LIST)
    {
        hash = d_hash_combine64(hash,
                                _term->count);

        // each item
        for (size_t i = 0; i < _term->count; ++i)
        {
            hash = d_hash_combine64(
                       hash,
                       d_internal_desc_glr_term_hash(_term->items[i]));
        }
    }
    else if (_term->kind == D_DESC_TERM_NUMBER)
    {
        hash = d_hash_combine64(hash,
                                _term->number.ordinal);
    }
    else
    {
        hash = d_hash_combine64(hash,
                                _term->symbol);
    }

    return hash;
}

/**
 * @brief A key's hash: a reading's by its rule, token, end, features and term;
 *        parts' by themselves, their result's and kids' addresses.
 *
 * @param[in] _key  the key.
 * @return its hash.
 */
static uint64_t
d_internal_desc_glr_hash(
    const struct dj_internal_desc_glr_key* _key
)
{
    uint64_t   hash = 0u;

    // a reading: by its rule, token, end, features and term
    if (_key->by_result)
    {
        hash = d_hash_combine64(_key->lhs,
                                _key->at);
        hash = d_hash_combine64(hash,
                                _key->result->end);
        hash = d_hash_combine64(hash,
                                (uint64_t)_key->result->features);

        return d_hash_combine64(
                   hash,
                   d_internal_desc_glr_term_hash(_key->result->term));
    }

    hash = d_hash_combine64(_key->kind,
                            _key->said);
    hash = d_hash_combine64(hash,
                            _key->at);
    hash = d_hash_combine64(hash,
                            _key->handle);
    hash = d_hash_combine64(hash,
                            d_internal_desc_glr_address(_key->result));

    // each kid, by its address
    for (size_t i = 0; i < _key->kid_count; ++i)
    {
        hash =
            d_hash_combine64(hash,
                             d_internal_desc_glr_address(_key->kids[i]));
    }

    return hash;
}

/**
 * @brief Whether a piece made is the one a key names.
 *
 * @param[in] _kept  the piece made.
 * @param[in] _key   the key.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_glr_is(
    const struct dj_internal_desc_glr_kept* _kept,
    const struct dj_internal_desc_glr_key*  _key
)
{
    const struct dj_desc_piece*   p = &_kept->piece->piece;
    const struct dj_desc_result*  r = p->result;

    // of another kind or token: not the same
    if ( (p->kind != _key->kind) ||
         (p->at != _key->at) )
    {
        return 0;
    }

    // a reading: the same rule, end, features and term, and the same word
    // before its verb's infinitive (DS206 A)
    if (_key->by_result)
    {
        return ( (_kept->lhs == _key->lhs)                &&
                 (r != NULL)                              &&
                 (r->end == _key->result->end)            &&
                 (r->features == _key->result->features)  &&
                 (d_desc_term_equal(r->term,
                                    _key->result->term))  &&
                 (d_desc_internal_to_same(r->verb,
                                          _key->result->verb)) );
    }

    // parts: the same said, result, kids and handle
    if ( (p->said != _key->said)            ||
         (r != _key->result)                ||
         (p->kid_count != _key->kid_count)  ||
         (p->handle != _key->handle) )
    {
        return 0;
    }

    // and the same kids
    for (size_t i = 0; i < _key->kid_count; ++i)
    {
        if (p->kids[i] != _key->kids[i])
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Makes a new piece in the scratch, its kids copied, its value its
 *        address.
 *
 * @param[in,out] _parse  the parse: spent when the scratch is.
 * @param[in]     _key    what it is.
 * @return the piece, or `NULL` when the scratch is spent.
 */
static struct dj_internal_desc_glr_piece*
d_internal_desc_glr_new(
    struct dj_internal_desc_glr_parse*     _parse,
    const struct dj_internal_desc_glr_key* _key
)
{
    const struct dj_desc_piece** kids = NULL;

    struct dj_internal_desc_glr_piece* made =
        (struct dj_internal_desc_glr_piece*)d_desc_internal_arena_get(
            _parse->session->scratch,
            sizeof(*made));

    // the kids copied into the scratch
    if ( (made != NULL) &&
         (_key->kid_count != 0u) )
    {
        kids = (const struct dj_desc_piece**)d_desc_internal_arena_get(
                   _parse->session->scratch,
                   sizeof(*kids) * _key->kid_count);

        if (kids != NULL)
        {
            memcpy(kids,
                   _key->kids,
                   sizeof(*kids) * _key->kid_count);
        }
    }

    // no scratch for the piece or its kids
    if ( (made == NULL) ||
         ( (_key->kid_count != 0u) &&
           (kids == NULL) ) )
    {
        _parse->spent = 1;

        return NULL;
    }

    made->piece.kind      = _key->kind;
    made->piece.said      = _key->said;
    made->piece.at        = _key->at;
    made->piece.handle    = _key->handle;
    made->piece.result    = _key->result;
    made->piece.kids      = kids;
    made->piece.kid_count = _key->kid_count;
    const struct dj_desc_piece* address = &made->piece;
    memcpy(&made->value,
           &address,
           sizeof(address));

    return made;
}

/**
 * @brief The piece a key names: the one made already, or a new one.
 *
 * @note While a reading is made again (intern 0) every piece is new, so that it
 *       holds what that derivation saw.
 *
 * @param[in,out] _parse  the parse: its table, and spent when the scratch is.
 * @param[in]     _key    what it is.
 * @return the piece, or `NULL` when the scratch is spent.
 */
static struct dj_internal_desc_glr_piece*
d_internal_desc_glr_keep(
    struct dj_internal_desc_glr_parse*     _parse,
    const struct dj_internal_desc_glr_key* _key
)
{
    struct dj_internal_desc_glr_kept*   kept = NULL;

    // a reading made again: every piece new
    if (!_parse->intern)
    {
        return d_internal_desc_glr_new(_parse,
                                       _key);
    }

    const uint64_t hash = d_internal_desc_glr_hash(_key);
    const size_t b = (size_t)(hash % D_INTERNAL_DESC_GLR_BUCKETS);

    // the bucket's pieces, for one made already
    for (kept = _parse->buckets[b]; kept != NULL; kept = kept->next)
    {
        if ( (kept->hash == hash) &&
             (d_internal_desc_glr_is(kept,
                                     _key)) )
        {
            return kept->piece;
        }
    }

    kept = (struct dj_internal_desc_glr_kept*)d_desc_internal_arena_get(
               _parse->session->scratch,
               sizeof(*kept));

    // no scratch to keep it in
    if (kept == NULL)
    {
        _parse->spent = 1;

        return NULL;
    }

    kept->piece = d_internal_desc_glr_new(_parse,
                                          _key);

    // no piece made
    if (kept->piece == NULL)
    {
        return NULL;
    }

    kept->hash          = hash;
    kept->lhs           = _key->lhs;
    kept->next          = _parse->buckets[b];
    _parse->buckets[b]  = kept;

    return kept->piece;
}

/**
 * @brief A key of parts.
 *
 * @param[in] _kind    the piece's kind.
 * @param[in] _said    which alternative, form or step it says.
 * @param[in] _at      its first token.
 * @param[in] _result  what it read, or `NULL`.
 * @param[in] _kids    its pieces.
 * @param[in] _count   how many.
 * @return the key.
 */
static struct dj_internal_desc_glr_key
d_internal_desc_glr_parts(
    unsigned                           _kind,
    unsigned                           _said,
    unsigned                           _at,
    const struct dj_desc_result*       _result,
    const struct dj_desc_piece* const* _kids,
    size_t                             _count
)
{
    struct dj_internal_desc_glr_key key = { 0 };

    memset(&key,
           0,
           sizeof(key));
    key.kind      = (uint8_t)_kind;
    key.said      = (uint8_t)_said;
    key.at        = (uint16_t)_at;
    key.result    = _result;
    key.kids      = _kids;
    key.kid_count = (uint16_t)_count;

    return key;
}

/**
 * @brief The piece of a rule's reading, made once by what it reads alike by.
 *
 * @param[in,out] _parse   the parse.
 * @param[in]     _kind    the piece's kind.
 * @param[in]     _lhs     the rule.
 * @param[in]     _at      its first token.
 * @param[in]     _result  the reading, or `NULL` for none.
 * @return the piece, or `NULL` for none: the reader would not read it so, or
 *         the scratch is spent.
 */
static struct dj_internal_desc_glr_piece*
d_internal_desc_glr_reading(
    struct dj_internal_desc_glr_parse* _parse,
    unsigned                           _kind,
    uint32_t                           _lhs,
    unsigned                           _at,
    const struct dj_desc_result*       _result
)
{
    // no result: no piece, spent if the chart is
    if (_result == NULL)
    {
        _parse->spent = ( (_parse->spent) ||
                          (_parse->chart->spent) );

        return NULL;
    }

    struct dj_internal_desc_glr_key key = d_internal_desc_glr_parts(_kind,
                                                                    0u,
                                                                    _at,
                                                                    _result,
                                                                    NULL,
                                                                    0u);
    key.lhs       = _lhs;
    key.by_result = 1u;

    return d_internal_desc_glr_keep(_parse,
                                    &key);
}

/**
 * @brief The first token of pieces read in turn.
 *
 * @param[in] _kids   the pieces.
 * @param[in] _count  how many.
 * @return the token, or D_DESC_PIECE_NOWHERE when they read none.
 */
static unsigned
d_internal_desc_glr_first(
    const struct dj_desc_piece* const* _kids,
    size_t                             _count
)
{
    // the first kid that holds a word
    for (size_t i = 0; i < _count; ++i)
    {
        if (_kids[i]->at != D_DESC_PIECE_NOWHERE)
        {
            return _kids[i]->at;
        }
    }

    return D_DESC_PIECE_NOWHERE;
}


//==============================================================================
// 4.  REDUCTIONS
//==============================================================================

/**
 * @brief A run's, a list's or a join's reading, by its production's part.
 *
 * @param[in,out] _parse       the parse.
 * @param[in]     _shape       the production's shape.
 * @param[in]     _production  the production.
 * @param[in]     _kids        its pieces.
 * @param[out]    _cost        what the reading adds to their cost.
 * @return the piece, or `NULL` when it is not read so.
 */
static struct dj_internal_desc_glr_piece*
d_internal_desc_glr_items(
    struct dj_internal_desc_glr_parse* _parse,
    unsigned                           _shape,
    uint32_t                           _production,
    const struct dj_desc_piece* const* _kids,
    unsigned*                          _cost
)
{
    const struct dj_parsegen_tables*   t = _parse->glr->tables;
    const uint32_t                     lhs = t->production_lhs[_production];
    const struct dj_desc_result*       r = NULL;
    unsigned                           at = _kids[0]->at;
    unsigned                           kind = D_DESC_PIECE_RESULT;

    const struct dj_desc_elem* e =
        d_desc_internal_lr_piece_elem(_parse->glr->lr,
                                      t->production_handle[_production]);

    // a run's, a list's or a join's reading, by the production's shape
    switch (_shape)
    {
        case D_INTERNAL_DESC_GLR_RUN_MORE:
            kind = D_DESC_PIECE_RUN;
            at   = (at != D_DESC_PIECE_NOWHERE) ? at : _kids[1]->at;
            r    = (_kids[1]->result == NULL)
                       ? NULL
                       : d_desc_internal_read_run(_parse->session,
                                                  _parse->chart,
                                                  at,
                                                  _kids[0]->result,
                                                  _kids[1]->result);
            break;

        case D_INTERNAL_DESC_GLR_LIST_ONE:
        case D_INTERNAL_DESC_GLR_LIST_FULL:
            r = (_kids[0]->result == NULL)
                    ? NULL
                    : d_desc_internal_read_list(
                          _parse->session,
                          _parse->chart,
                          e,
                          at,
                          _kids[0]->result,
                          (_shape == D_INTERNAL_DESC_GLR_LIST_FULL)
                              ? _kids[1] : NULL,
                          _cost);
            break;

        case D_INTERNAL_DESC_GLR_JOIN_FIRST:
        case D_INTERNAL_DESC_GLR_JOIN_MORE:
            r = ( (_kids[0]->result == NULL) ||
                  (_kids[2]->result == NULL) )
                    ? NULL
                    : d_desc_internal_read_join(
                          _parse->session,
                          _parse->chart,
                          at,
                          (_shape == D_INTERNAL_DESC_GLR_JOIN_MORE)
                              ? _kids[0]->result : NULL,
                          _kids[0]->result,
                          _kids[2]->result);
            break;

        default:
            break;
    }

    return d_internal_desc_glr_reading(_parse,
                                       kind,
                                       lhs,
                                       at,
                                       r);
}

/**
 * @brief A construction that read no words: its piece, once it reads at all.
 *
 * @param[in,out] _parse       the parse.
 * @param[in]     _production  the construction's production.
 * @param[in]     _kids        its pieces.
 * @param[in]     _count       how many.
 * @param[out]    _cost        what the reading adds to their cost.
 * @return the piece, or `NULL` when it is not read so.
 */
static struct dj_internal_desc_glr_piece*
d_internal_desc_glr_empty(
    struct dj_internal_desc_glr_parse* _parse,
    uint32_t                           _production,
    const struct dj_desc_piece* const* _kids,
    size_t                             _count,
    unsigned*                          _cost
)
{
    const struct dj_parsegen_tables*   t = _parse->glr->tables;
    struct dj_internal_desc_glr_key    key = { 0 };
    const uint32_t                     handle =
        t->production_handle[_production];

    // no construction, or one the reader does not read so
    if ( (handle > 0xFFFFu) ||
         (d_desc_internal_read_construction(
             _parse->session,
             _parse->chart,
             &_parse->session->grammar.constructions[handle],
             0u,
             _kids,
             _count,
             _cost) == NULL) )
    {
        _parse->spent = ( (_parse->spent) ||
                          (_parse->chart->spent) );

        return NULL;
    }

    key        = d_internal_desc_glr_parts(D_DESC_PIECE_EMPTY,
                                           0u,
                                           D_DESC_PIECE_NOWHERE,
                                           NULL,
                                           _kids,
                                           _count);
    key.handle = (uint16_t)handle;

    return d_internal_desc_glr_keep(_parse,
                                    &key);
}

/**
 * @brief A construction's reading: the reader's, from its pieces.
 *
 * @param[in,out] _parse       the parse.
 * @param[in]     _production  the construction's production.
 * @param[in]     _kids        its pieces.
 * @param[in]     _count       how many.
 * @param[out]    _cost        what the reading adds to their cost.
 * @return the piece, or `NULL` when it is not read so.
 */
static struct dj_internal_desc_glr_piece*
d_internal_desc_glr_construction(
    struct dj_internal_desc_glr_parse* _parse,
    uint32_t                           _production,
    const struct dj_desc_piece* const* _kids,
    size_t                             _count,
    unsigned*                          _cost
)
{
    const struct dj_parsegen_tables* t = _parse->glr->tables;

    const struct dj_desc_construction* x =
        &_parse->session->grammar.constructions[
            t->production_handle[_production]];
    const unsigned at = d_internal_desc_glr_first(_kids,
                                                  _count);

    // a construction that read no words has no token to stand at: a piece with
    // no place, read where it is used (d_desc_internal_read_empty); here it is
    // read at the sentence's first token only to see that it reads, and for its
    // cost, which is no matter of where
    if (at == D_DESC_PIECE_NOWHERE)
    {
        return d_internal_desc_glr_empty(_parse,
                                         _production,
                                         _kids,
                                         _count,
                                         _cost);
    }

    const struct dj_desc_result* r =
        d_desc_internal_read_construction(_parse->session,
                                          _parse->chart,
                                          x,
                                          at,
                                          _kids,
                                          _count,
                                          _cost);

    return d_internal_desc_glr_reading(_parse,
                                       D_DESC_PIECE_RESULT,
                                       t->production_lhs[_production],
                                       at,
                                       r);
}

/**
 * @brief What a production reads from its pieces, and what it adds to their
 *        cost: a construction's, a run's, a list's and a join's readings, as
 *        the reader reads them; an optional's, a choice's, an agreement's and a
 *        list tail's parts, for the reading they are in to read.
 *
 * @param[in,out] _parse       the parse.
 * @param[in]     _production  the production.
 * @param[in]     _kids        its pieces.
 * @param[in]     _count       how many.
 * @param[out]    _cost        what it adds to their cost.
 * @return the piece, or `NULL` when it is not read so.
 */
static struct dj_internal_desc_glr_piece*
d_internal_desc_glr_apply(
    struct dj_internal_desc_glr_parse* _parse,
    uint32_t                           _production,
    const struct dj_desc_piece* const* _kids,
    size_t                             _count,
    unsigned*                          _cost
)
{
    const struct dj_internal_desc_glr_production* p =
        &_parse->glr->productions[_production];
    struct dj_internal_desc_glr_key key = { 0 };

    *_cost = 0;

    // a construction, a [ ], a choice, a list or a run
    switch (p->shape)
    {
        case D_INTERNAL_DESC_GLR_CONSTRUCTION:
            return d_internal_desc_glr_construction(_parse,
                                                    _production,
                                                    _kids,
                                                    _count,
                                                    _cost);

        case D_INTERNAL_DESC_GLR_OPT_OUT:
        case D_INTERNAL_DESC_GLR_OPT_SAID:
        case D_INTERNAL_DESC_GLR_ALT:
            key = d_internal_desc_glr_parts(
                (p->shape == D_INTERNAL_DESC_GLR_ALT)
                    ? D_DESC_PIECE_ALT : D_DESC_PIECE_OPT,
                (p->shape == D_INTERNAL_DESC_GLR_OPT_SAID) ? 1u : p->said,
                d_internal_desc_glr_first(_kids,
                                          _count),
                NULL,
                _kids,
                _count);
            break;

        case D_INTERNAL_DESC_GLR_AGREE:
            key = d_internal_desc_glr_parts(D_DESC_PIECE_AGREE,
                                            p->said,
                                            _kids[0]->at,
                                            NULL,
                                            NULL,
                                            0u);
            break;

        case D_INTERNAL_DESC_GLR_RUN_NONE:
            key = d_internal_desc_glr_parts(D_DESC_PIECE_RUN,
                                            0u,
                                            D_DESC_PIECE_NOWHERE,
                                            NULL,
                                            NULL,
                                            0u);
            break;

        case D_INTERNAL_DESC_GLR_TAIL_END:
        case D_INTERNAL_DESC_GLR_TAIL_SERIAL:
        case D_INTERNAL_DESC_GLR_TAIL_MORE:
            key = d_internal_desc_glr_parts(
                D_DESC_PIECE_TAIL,
                (unsigned)(p->shape - D_INTERNAL_DESC_GLR_TAIL_END),
                _kids[0]->at,
                _kids[(p->shape == D_INTERNAL_DESC_GLR_TAIL_SERIAL)
                          ? 2u : 1u]->result,
                (p->shape == D_INTERNAL_DESC_GLR_TAIL_MORE)
                    ? &_kids[2] : NULL,
                (p->shape == D_INTERNAL_DESC_GLR_TAIL_MORE) ? 1u : 0u);

            // a reading that could not be made
            if (key.result == NULL)
            {
                return NULL;
            }

            break;

        default:
            return d_internal_desc_glr_items(_parse,
                                             p->shape,
                                             _production,
                                             _kids,
                                             _cost);
    }

    return d_internal_desc_glr_keep(_parse,
                                    &key);
}

/**
 * @brief The piece a node's value names.
 *
 * @param[in] _value  the value, or `NULL`.
 * @return the piece, or `NULL`.
 */
static const struct dj_desc_piece*
d_internal_desc_glr_piece_of(
    const void* _value
)
{
    const struct dj_desc_piece* piece = NULL;

    // the piece the value holds
    if (_value != NULL)
    {
        memcpy(&piece,
               _value,
               sizeof(piece));
    }

    return piece;
}

/**
 * @brief The parser's reduce hook: the production's pieces, from its children's
 *        values, read as the reader reads them.
 *
 * @param[in,out] _ctx         the parse.
 * @param[in]     _production  the production.
 * @param[in]     _handle      unused.
 * @param[in]     _children    its children's values.
 * @param[in]     _count       how many.
 * @param[in]     _start       unused.
 * @param[in]     _end         unused.
 * @param[out]    _value       the new node's value: the piece made.
 * @param[out]    _cost        what the reading adds.
 * @return 1, or 0 to reject the reduction.
 */
static int
d_internal_desc_glr_reduce(
    void*              _ctx,
    uint32_t           _production,
    uint32_t           _handle,
    const void* const* _children,
    uint32_t           _count,
    uint32_t           _start,
    uint32_t           _end,
    void*              _value,
    uint64_t*          _cost
)
{
    struct dj_internal_desc_glr_parse*   parse =
        (struct dj_internal_desc_glr_parse*)_ctx;
    // filled before it is read, on the reading path: not zeroed
    const struct dj_desc_piece*          kids[D_INTERNAL_DESC_GLR_KIDS];
    unsigned                             cost = 0u;

    (void)_handle;
    (void)_start;
    (void)_end;

    // a spent parse, or more kids than a piece holds
    if ( (parse->spent) ||
         (_count > D_INTERNAL_DESC_GLR_KIDS) )
    {
        return 0;
    }

    // each child's piece
    for (uint32_t i = 0; i < _count; ++i)
    {
        kids[i] = d_internal_desc_glr_piece_of(_children[i]);

        // a child with none
        if (kids[i] == NULL)
        {
            return 0;
        }
    }

    struct dj_internal_desc_glr_piece* made =
        d_internal_desc_glr_apply(parse,
                                  _production,
                                  kids,
                                  _count,
                                  &cost);

    // no piece made
    if (made == NULL)
    {
        return 0;
    }

    memcpy(_value,
           &made->value,
           sizeof(made->value));
    *_cost = cost;

    return 1;
}


//==============================================================================
// 5.  THE LATTICE
//==============================================================================

// dj_internal_desc_glr_edges
//   struct: the lattice's edges as they are made, in the scratch.
struct dj_internal_desc_glr_edges
{
    struct dj_parsegen_edge*   edges;     // the edges
    uint32_t                   count;     // how many
    uint32_t                   capacity;  // how many fit
};

/**
 * @brief Adds one edge, the array grown in the scratch when full.
 *
 * @param[in,out] _parse     the parse: spent when the scratch is.
 * @param[in,out] _out       the edges.
 * @param[in]     _from      the token it starts at.
 * @param[in]     _to        the token it ends before.
 * @param[in]     _terminal  its terminal.
 * @param[in]     _cost      its cost.
 * @param[in]     _piece     its piece, or `NULL` for a skip.
 * @return 0, or -1 when the scratch is spent.
 */
static int
d_internal_desc_glr_edge(
    struct dj_internal_desc_glr_parse*       _parse,
    struct dj_internal_desc_glr_edges*       _out,
    size_t                                   _from,
    size_t                                   _to,
    uint32_t                                 _terminal,
    unsigned                                 _cost,
    const struct dj_internal_desc_glr_piece* _piece
)
{
    struct dj_parsegen_edge*   grown = NULL;

    // the edges full: their room doubled
    if (_out->count == _out->capacity)
    {
        grown = (struct dj_parsegen_edge*)d_desc_internal_arena_get(
                    _parse->session->scratch,
                    sizeof(*grown) * _out->capacity * 2u);

        // no scratch for them
        if (grown == NULL)
        {
            _parse->spent = 1;

            return -1;
        }

        memcpy(grown,
               _out->edges,
               sizeof(*grown) * _out->count);
        _out->edges     = grown;
        _out->capacity *= 2u;
    }

    struct dj_parsegen_edge* e = &_out->edges[_out->count++];
    e->from     = (uint32_t)_from;
    e->to       = (uint32_t)_to;
    e->terminal = _terminal;
    e->cost     = _cost;
    e->payload  = NULL;
    e->value    = (_piece != NULL) ? (const void*)&_piece->value : NULL;

    return 0;
}

/**
 * @brief The piece of a token read as a word or a mark, made once.
 *
 * @param[in,out] _parse  the parse: the token's piece.
 * @param[in]     _at     the token.
 * @return the piece, or `NULL` when the scratch is spent.
 */
static const struct dj_internal_desc_glr_piece*
d_internal_desc_glr_word(
    struct dj_internal_desc_glr_parse* _parse,
    size_t                             _at
)
{
    struct dj_internal_desc_glr_key key = { 0 };

    // a word's piece, made once a token
    if (_parse->words[_at] == NULL)
    {
        key = d_internal_desc_glr_parts(D_DESC_PIECE_WORD,
                                        0u,
                                        (unsigned)_at,
                                        NULL,
                                        NULL,
                                        0u);
        _parse->words[_at] = d_internal_desc_glr_new(_parse,
                                                     &key);
    }

    return _parse->words[_at];
}

/**
 * @brief Adds the edges of a slot's or a lemma's terminal at a token: one a
 *        reading.
 *
 * @param[in,out] _parse     the parse.
 * @param[in,out] _out       the edges.
 * @param[in]     _e         the slot or the lemma.
 * @param[in]     _terminal  its terminal.
 * @param[in]     _at        the token.
 * @return 0, or -1 when the scratch is spent.
 */
static int
d_internal_desc_glr_reads(
    struct dj_internal_desc_glr_parse* _parse,
    struct dj_internal_desc_glr_edges* _out,
    const struct dj_desc_elem*         _e,
    uint32_t                           _terminal,
    size_t                             _at
)
{
    struct dj_internal_desc_glr_piece*   made = NULL;
    // filled before it is read, on the reading path: not zeroed
    struct dj_internal_desc_glr_key      key;
    const struct dj_desc_result*         r = NULL;
    // filled before it is read, on the reading path: not zeroed
    struct dj_desc_piece                 lemmas[16];

    // a slot: an edge for each reading of it there
    if (_e->type == D_DESC_ELEM_SLOT)
    {
        // each reading of the slot at the token
        for (r = d_desc_internal_read_slot(_parse->session,
                                           _parse->chart,
                                           _e,
                                           _at);
             r != NULL;
             r = r->next)
        {
            key  = d_internal_desc_glr_parts(D_DESC_PIECE_RESULT,
                                             0u,
                                             (unsigned)_at,
                                             r,
                                             NULL,
                                             0u);
            made = d_internal_desc_glr_new(_parse,
                                           &key);

            // no scratch for the piece or its edge
            if ( (made == NULL) ||
                 (d_internal_desc_glr_edge(_parse,
                                           _out,
                                           _at,
                                           r->end,
                                           _terminal,
                                           r->penalty,
                                           made) != 0) )
            {
                return -1;
            }
        }

        return _parse->chart->spent ? -1 : 0;
    }

    const size_t n =
        d_desc_internal_read_lemma(_parse->session,
                                   _parse->chart,
                                   _e,
                                   _at,
                                   lemmas,
                                   sizeof(lemmas) / sizeof(lemmas[0]));

    // a lemma: an edge for each of its words read there
    for (size_t k = 0; k < n; ++k)
    {
        key  = d_internal_desc_glr_parts(D_DESC_PIECE_LEMMA,
                                         0u,
                                         (unsigned)_at,
                                         NULL,
                                         NULL,
                                         0u);
        made = d_internal_desc_glr_new(_parse,
                                       &key);

        // no scratch for the piece
        if (made == NULL)
        {
            return -1;
        }

        made->piece.entry = lemmas[k].entry;
        made->piece.form  = lemmas[k].form;
        made->piece.have  = lemmas[k].have;
        made->piece.words = lemmas[k].words;

        // no scratch for its edge
        if (d_internal_desc_glr_edge(_parse,
                                     _out,
                                     _at,
                                     _at + lemmas[k].words,
                                     _terminal,
                                     0u,
                                     made) != 0)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Whether a token is a word of one token the lexicon has as a filler.
 *
 * @param[in,out] _parse  the parse: its chart's spot at the token.
 * @param[in]     _at     the token.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_glr_filler(
    struct dj_internal_desc_glr_parse* _parse,
    size_t                             _at
)
{
    const struct dj_desc_spot* spot = d_desc_internal_spot(_parse->session,
                                                           _parse->chart,
                                                           _at);

    // each lexeme at the token, for a filler of one word
    for (size_t n = 0; n < spot->count; ++n)
    {
        if ( (spot->lexemes[n].analysis.entry->category ==
              D_DESC_CATEGORY_FILLER) &&
             (spot->lexemes[n].analysis.words == 1u) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Makes the sentence's lattice: at each token, an edge for each terminal
 *        that reads it - a word or a mark by its symbol, the article by "a" or
 *        "an", a slot by what the reader reads there, which may span tokens and
 *        cost (a word no lexicon has, 1), a lemma by its words - and a skip
 *        over a filler of one word, costing 1 (DS6 A).
 *
 * @param[in,out] _parse  the parse.
 * @param[in,out] _out    the edges.
 * @return 0, or -1 when the scratch is spent.
 */
static int
d_internal_desc_glr_lattice(
    struct dj_internal_desc_glr_parse* _parse,
    struct dj_internal_desc_glr_edges* _out
)
{
    const struct dj_parsegen_tables*           t = _parse->glr->tables;
    const struct dj_desc_elem*                 e = NULL;
    const struct dj_internal_desc_glr_piece*   word = NULL;
    int                                        bad = 0;

    // each token
    for (size_t i = 0;
         ( (i < _parse->chart->count) &&
           (!bad) );
         ++i)
    {
        const struct dj_desc_token* token = &_parse->chart->tokens[i];

        // each terminal that may read it
        for (uint32_t k = 1;
             ( (k < t->terminal_count) &&
               (!bad) );
             ++k)
        {
            e = d_desc_internal_lr_terminal_elem(_parse->glr->lr,
                                                 k);

            // a word or mark of another symbol, or an article that is not one
            if ( (e == NULL)                       ||
                 ( (e->type == D_DESC_ELEM_LIT) &&
                   (token->symbol != e->symbol) )  ||
                 ( (e->type == D_DESC_ELEM_ART)  &&
                   (strcmp(token->text,
                           "a") != 0)            &&
                   (strcmp(token->text,
                           "an") != 0) ) )
            {
                continue;
            }

            // a word, a mark, or the article: an edge of one token
            if ( (e->type == D_DESC_ELEM_LIT) ||
                 (e->type == D_DESC_ELEM_ART) )
            {
                word = d_internal_desc_glr_word(_parse,
                                                i);
                bad  = ( (word == NULL) ||
                         (d_internal_desc_glr_edge(_parse,
                                                   _out,
                                                   i,
                                                   i + 1u,
                                                   k,
                                                   0u,
                                                   word) != 0) );
            }
            else
            {
                bad = (d_internal_desc_glr_reads(_parse,
                                                 _out,
                                                 e,
                                                 k,
                                                 i) != 0);
            }
        }

        // a filler of one word: a skip over it, costing 1
        if ( (!bad) &&
             (d_internal_desc_glr_filler(_parse,
                                         i)) )
        {
            bad = (d_internal_desc_glr_edge(_parse,
                                            _out,
                                            i,
                                            i + 1u,
                                            D_PARSEGEN_SKIP,
                                            1u,
                                            NULL) != 0);
        }
    }

    return bad ? -1 : 0;
}


//==============================================================================
// 6.  THE CHART READER'S ORDER
//==============================================================================

// dj_internal_desc_glr_order
//   struct: the order the chart reader finds what a node reads in
// (desc_read.c): each node's first family as the chart reader would find it,
// NONE until known.
struct dj_internal_desc_glr_order
{
    const struct dj_desc_glr*          glr;      // the parser
    const struct dj_parsegen_forest*   forest;   // the forest
    struct dj_desc*                    session;  // the session, its scratch
    uint32_t*                          first;    // each node's first family
};

/**
 * @brief A node's first family, as the chart reader would find it, kept once
 *        known.
 *
 * @param[in,out] _order  the order: the node's first family.
 * @param[in]     _node   the node.
 * @return the family.
 */
static uint32_t
d_internal_desc_glr_first_family(
    struct dj_internal_desc_glr_order* _order,
    uint32_t                           _node
);

/**
 * @brief A family's part, by its production.
 *
 * @param[in] _order   the order.
 * @param[in] _family  the family.
 * @return the part.
 */
static const struct dj_internal_desc_glr_production*
d_internal_desc_glr_part(
    const struct dj_internal_desc_glr_order* _order,
    uint32_t                                 _family
)
{
    return &_order->glr->productions[
                _order->forest->families[_family].production];
}

/**
 * @brief Whether a family's shape is a list's or a join's.
 *
 * @param[in] _shape  the shape.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_glr_is_list(
    unsigned _shape
)
{
    return ( (_shape == D_INTERNAL_DESC_GLR_LIST_ONE)    ||
             (_shape == D_INTERNAL_DESC_GLR_LIST_FULL)   ||
             (_shape == D_INTERNAL_DESC_GLR_JOIN_FIRST)  ||
             (_shape == D_INTERNAL_DESC_GLR_JOIN_MORE) );
}

/**
 * @brief A family's place among its node's, as the chart reader tries them: a
 *        construction by its number in the grammar; [x] left out, then said; a
 *        choice's alternatives and an agreement's forms in turn; a run of none,
 *        then of more; a list tail's steps as d_internal_desc_list takes them.
 *
 * @param[in] _order   the order.
 * @param[in] _family  the family.
 * @return its place; the lower, the sooner.
 */
static uint32_t
d_internal_desc_glr_place(
    const struct dj_internal_desc_glr_order* _order,
    uint32_t                                 _family
)
{
    const struct dj_internal_desc_glr_production* p =
        d_internal_desc_glr_part(_order,
                                 _family);

    // a construction by its number; else a piece's place among its kind's
    switch (p->shape)
    {
        case D_INTERNAL_DESC_GLR_CONSTRUCTION:
            return _order->glr->tables->production_handle[
                       _order->forest->families[_family].production];

        case D_INTERNAL_DESC_GLR_OPT_SAID:
        case D_INTERNAL_DESC_GLR_RUN_MORE:
        case D_INTERNAL_DESC_GLR_TAIL_SERIAL:
            return 1u;

        case D_INTERNAL_DESC_GLR_TAIL_MORE:
            return 2u;

        case D_INTERNAL_DESC_GLR_ALT:
        case D_INTERNAL_DESC_GLR_AGREE:
            return p->said;

        default:
            return 0u;
    }
}

/**
 * @brief Adds one item to a list laid flat.
 *
 * @param[out]    _items     the items' nodes.
 * @param[out]    _steps     the step before each.
 * @param[in]     _capacity  how many each holds.
 * @param[in,out] _n         how many are laid.
 * @param[in]     _step      the item's step.
 * @param[in]     _item      its node.
 * @return 0, or -1 when there is no room.
 */
static int
d_internal_desc_glr_lay(
    uint32_t* _items,
    uint8_t*  _steps,
    size_t    _capacity,
    size_t*   _n,
    unsigned  _step,
    uint32_t  _item
)
{
    // no room for another item
    if (*_n >= _capacity)
    {
        return -1;
    }

    _steps[*_n]   = (uint8_t)_step;
    _items[*_n]   = _item;
    ++*_n;

    return 0;
}

/**
 * @brief Lays a list's first item flat, or a join's items: a join's from its
 *        left part, right to left, then turned round, its first item first,
 *        each after it with the step 2 before it.
 *
 * @param[in,out] _order     the order.
 * @param[in]     _family    the list's or the join's family.
 * @param[out]    _items     the items' nodes.
 * @param[out]    _steps     the step before each.
 * @param[in]     _capacity  how many each holds.
 * @param[in,out] _n         how many are laid.
 * @return 0, or -1 when there is no room.
 */
static int
d_internal_desc_glr_flat_items(
    struct dj_internal_desc_glr_order* _order,
    uint32_t                           _family,
    uint32_t*                          _items,
    uint8_t*                           _steps,
    size_t                             _capacity,
    size_t*                            _n
)
{
    const struct dj_parsegen_forest*   f = _order->forest;
    uint32_t                           at = _family;
    int                                bad = 0;

    // a join's items, right to left
    while ( (!bad) &&
            (d_internal_desc_glr_part(_order,
                                      at)->shape ==
             D_INTERNAL_DESC_GLR_JOIN_MORE) )
    {
        bad = d_internal_desc_glr_lay(_items,
                                      _steps,
                                      _capacity,
                                      _n,
                                      2u,
                                      d_parsegen_forest_child(f,
                                                              at,
                                                              2u));
        at  = d_internal_desc_glr_first_family(_order,
                                               d_parsegen_forest_child(f,
                                                                       at,
                                                                       0u));
    }

    // the join's first item
    if ( (!bad) &&
         (d_internal_desc_glr_part(_order,
                                   at)->shape ==
          D_INTERNAL_DESC_GLR_JOIN_FIRST) )
    {
        bad = d_internal_desc_glr_lay(_items,
                                      _steps,
                                      _capacity,
                                      _n,
                                      2u,
                                      d_parsegen_forest_child(f,
                                                              at,
                                                              2u));
    }

    // and the item after it
    if (!bad)
    {
        bad = d_internal_desc_glr_lay(_items,
                                      _steps,
                                      _capacity,
                                      _n,
                                      0u,
                                      d_parsegen_forest_child(f,
                                                              at,
                                                              0u));
    }

    // then turned round
    for (size_t i = 0;
         ( (!bad) &&
           (i < *_n / 2u) );
         ++i)
    {
        const uint32_t item = _items[i];
        const unsigned step = _steps[i];
        _items[i]            = _items[*_n - 1u - i];
        _steps[i]            = _steps[*_n - 1u - i];
        _items[*_n - 1u - i] = item;
        _steps[*_n - 1u - i] = (uint8_t)step;
    }

    return bad ? -1 : 0;
}

/**
 * @brief Lays a list's tail flat after its first item: w X; a separator,
 *        w X; or a separator, X and more, each step and item in turn.
 *
 * @param[in,out] _order     the order.
 * @param[in]     _node      the tail's node.
 * @param[out]    _items     the items' nodes.
 * @param[out]    _steps     the step before each.
 * @param[in]     _capacity  how many each holds.
 * @param[in,out] _n         how many are laid.
 * @return 0, or -1 when there is no room.
 */
static int
d_internal_desc_glr_flat_tail(
    struct dj_internal_desc_glr_order* _order,
    uint32_t                           _node,
    uint32_t*                          _items,
    uint8_t*                           _steps,
    size_t                             _capacity,
    size_t*                            _n
)
{
    const struct dj_parsegen_forest*   f = _order->forest;
    uint32_t                           at = _node;

    // each step of the tail, until its end
    for (;;)
    {
        const uint32_t tail = d_internal_desc_glr_first_family(_order,
                                                               at);
        const unsigned step = (unsigned)(d_internal_desc_glr_part(_order,
                                                                  tail)->shape -
                                         D_INTERNAL_DESC_GLR_TAIL_END);

        // no room for the item
        if (d_internal_desc_glr_lay(_items,
                                    _steps,
                                    _capacity,
                                    _n,
                                    step,
                                    d_parsegen_forest_child(
                                        f,
                                        tail,
                                        (step == 1u) ? 2u : 1u)) != 0)
        {
            return -1;
        }

        // the tail ends here
        if (step != 2u)
        {
            return 0;
        }

        at = d_parsegen_forest_child(f,
                                     tail,
                                     2u);
    }
}

/**
 * @brief A list's or a join's family laid flat: its items' nodes, and the
 *        step before each but the first (0 its conjunction, 1 a separator and
 *        the conjunction, 2 a separator, a join's every one).
 *
 * @note A tail has one family; a join's left part, its first.
 *
 * @param[in,out] _order     the order.
 * @param[in]     _family    the family.
 * @param[out]    _items     the items' nodes.
 * @param[out]    _steps     the step before each.
 * @param[in]     _capacity  how many each holds.
 * @param[out]    _n         how many were laid.
 * @return 0, or -1 when there is no room.
 */
static int
d_internal_desc_glr_flat(
    struct dj_internal_desc_glr_order* _order,
    uint32_t                           _family,
    uint32_t*                          _items,
    uint8_t*                           _steps,
    size_t                             _capacity,
    size_t*                            _n
)
{
    *_n = 0;

    // no room for its items
    if (d_internal_desc_glr_flat_items(_order,
                                       _family,
                                       _items,
                                       _steps,
                                       _capacity,
                                       _n) != 0)
    {
        return -1;
    }

    // a list of more than its first item: its tail too
    if (d_internal_desc_glr_part(_order,
                                 _family)->shape !=
        D_INTERNAL_DESC_GLR_LIST_FULL)
    {
        return 0;
    }

    return d_internal_desc_glr_flat_tail(_order,
                                         d_parsegen_forest_child(_order->forest,
                                                                 _family,
                                                                 1u),
                                         _items,
                                         _steps,
                                         _capacity,
                                         _n);
}

/**
 * @brief Two nodes of one symbol from one token in the chart reader's order:
 *        two leaves as the reader read them there, others by their first
 *        families.
 *
 * @param[in,out] _order  the order.
 * @param[in]     _a      the first node.
 * @param[in]     _b      the second.
 * @return below 0 when _a comes first, above 0 when _b does, 0 for neither.
 */
static int
d_internal_desc_glr_node_order(
    struct dj_internal_desc_glr_order* _order,
    uint32_t                           _a,
    uint32_t                           _b
);

/**
 * @brief Two lists in the chart reader's order (d_internal_desc_list): a round
 *        reads lists of up to two items, then each round one item more, so the
 *        fewer items first, those of one or two items as one round; then by
 *        their items in turn - a list's last step and item last - and of one
 *        first item, the list of it alone before the lists of two.
 *
 * @param[in,out] _order  the order.
 * @param[in]     _a      the first list's family.
 * @param[in]     _b      the second's.
 * @return below 0 when _a comes first, above 0 when _b does, 0 for neither or a
 *         spent scratch.
 */
static int
d_internal_desc_glr_list_order(
    struct dj_internal_desc_glr_order* _order,
    uint32_t                           _a,
    uint32_t                           _b
)
{
    const size_t   capacity = _order->forest->lattice->positions + 1u;
    uint32_t*      items[2] = { 0 };
    uint8_t*       steps[2] = { 0 };
    size_t         n[2] = { 0 };
    size_t         round[2] = { 0 };
    int            c = 0;

    // both lists laid flat
    for (size_t k = 0; k < 2u; ++k)
    {
        items[k] =
            (uint32_t*)d_desc_internal_arena_get(_order->session->scratch,
                                                 sizeof(uint32_t) * capacity);
        steps[k] = (uint8_t*)d_desc_internal_arena_get(_order->session->scratch,
                                                       capacity);

        // no scratch, or no room
        if ( (items[k] == NULL)  ||
             (steps[k] == NULL)  ||
             (d_internal_desc_glr_flat(_order,
                                       (k == 0u) ? _a : _b,
                                       items[k],
                                       steps[k],
                                       capacity,
                                       &n[k]) != 0) )
        {
            return 0;
        }

        round[k] = (n[k] <= 2u) ? 0u : n[k] - 2u;
    }

    // the earlier round first
    if (round[0] != round[1])
    {
        return (round[0] < round[1]) ? -1 : 1;
    }

    // then item by item, the last step and item last
    for (size_t k = 0;
         ( (k == 0u) ||
           ( (k + 1u < n[0]) &&
             (k + 1u < n[1]) ) );
         ++k)
    {
        // the first item that differs
        if ((c = d_internal_desc_glr_node_order(_order,
                                                items[0][k],
                                                items[1][k])) != 0)
        {
            return c;
        }
    }

    // of one round, a list of one first item alone, then one of two
    if ( (n[0] != n[1]) ||
         (n[0] == 1u) )
    {
        return (n[0] < n[1]) ? -1 : (n[0] > n[1]) ? 1 : 0;
    }

    if (steps[0][n[0] - 1u] != steps[1][n[1] - 1u])
    {
        return (steps[0][n[0] - 1u] < steps[1][n[1] - 1u]) ? -1 : 1;
    }

    return d_internal_desc_glr_node_order(_order,
                                          items[0][n[0] - 1u],
                                          items[1][n[1] - 1u]);
}

/**
 * @brief Two families of a node in the chart reader's order: by their places,
 *        then by their children's, in turn.
 *
 * @param[in,out] _order  the order.
 * @param[in]     _a      the first family.
 * @param[in]     _b      the second.
 * @return below 0 when _a comes first, above 0 when _b does, 0 for neither.
 */
static int
d_internal_desc_glr_family_order(
    struct dj_internal_desc_glr_order* _order,
    uint32_t                           _a,
    uint32_t                           _b
)
{
    const struct dj_parsegen_forest*   f = _order->forest;
    int                                c = 0;

    // a family against itself
    if (_a == _b)
    {
        return 0;
    }

    // two lists: in the chart reader's order of lists
    if ( (d_internal_desc_glr_is_list(d_internal_desc_glr_part(_order,
                                                               _a)->shape)) &&
         (d_internal_desc_glr_is_list(d_internal_desc_glr_part(_order,
                                                               _b)->shape)) )
    {
        return d_internal_desc_glr_list_order(_order,
                                              _a,
                                              _b);
    }

    const uint32_t pa = d_internal_desc_glr_place(_order,
                                                  _a);
    const uint32_t pb = d_internal_desc_glr_place(_order,
                                                  _b);

    // else the earlier place first
    if (pa != pb)
    {
        return (pa < pb) ? -1 : 1;
    }

    // then child by child
    for (uint32_t i = 0;
         ( (i < f->families[_a].child_count) &&
           (i < f->families[_b].child_count) );
         ++i)
    {
        c = d_internal_desc_glr_node_order(_order,
                                           d_parsegen_forest_child(f,
                                                                   _a,
                                                                   i),
                                           d_parsegen_forest_child(f,
                                                                   _b,
                                                                   i));

        // the first child that differs
        if (c != 0)
        {
            return c;
        }
    }

    return 0;
}

/*
d_internal_desc_glr_first_family
  Each of the node's families weighed against the best so far
(d_internal_desc_glr_family_order), the best kept in the order's first, so that
each node's is found once.
*/
static uint32_t
d_internal_desc_glr_first_family(
    struct dj_internal_desc_glr_order* _order,
    uint32_t                           _node
)
{
    const struct dj_parsegen_forest_node*   n = &_order->forest->nodes[_node];
    uint32_t                                best = D_INTERNAL_DESC_GLR_NONE;

    // a node's first family, found once
    if (_order->first[_node] != D_INTERNAL_DESC_GLR_NONE)
    {
        return _order->first[_node];
    }

    // the first of its families, in order
    for (uint32_t f = n->first_family;
         f < n->first_family + n->family_count;
         ++f)
    {
        if ( (best == D_INTERNAL_DESC_GLR_NONE) ||
             (d_internal_desc_glr_family_order(_order,
                                               f,
                                               best) < 0) )
        {
            best = f;
        }
    }

    _order->first[_node] = best;

    return best;
}

/*
d_internal_desc_glr_node_order
  Leaves by their edges, which the lattice made in the order the reader read
them there; others by their first families (d_internal_desc_glr_family_order).
*/
static int
d_internal_desc_glr_node_order(
    struct dj_internal_desc_glr_order* _order,
    uint32_t                           _a,
    uint32_t                           _b
)
{
    const struct dj_parsegen_forest_node*   a = &_order->forest->nodes[_a];
    const struct dj_parsegen_forest_node*   b = &_order->forest->nodes[_b];

    // a node against itself
    if (_a == _b)
    {
        return 0;
    }

    // a leaf: by its edge
    if ( (a->flags & D_PARSEGEN_FOREST_LEAF) ||
         (b->flags & D_PARSEGEN_FOREST_LEAF) )
    {
        return (a->edge < b->edge) ? -1 : (a->edge > b->edge) ? 1 : 0;
    }

    return d_internal_desc_glr_family_order(_order,
                                            d_internal_desc_glr_first_family(
                                                _order,
                                                _a),
                                            d_internal_desc_glr_first_family(
                                                _order,
                                                _b));
}

/**
 * @brief Two derivations of a node in the chart reader's order: by their
 *        families, then by their children's derivations, in turn.
 *
 * @param[in,out] _order  the order.
 * @param[in,out] _kbest  the forest's derivations, by rank.
 * @param[in]     _node   the node.
 * @param[in]     _a      the first derivation's rank.
 * @param[in]     _b      the second's.
 * @return below 0 when _a comes first, above 0 when _b does, 0 for neither.
 */
static int
d_internal_desc_glr_derivation_order(
    struct dj_internal_desc_glr_order* _order,
    struct dj_parsegen_kbest*          _kbest,
    uint32_t                           _node,
    uint32_t                           _a,
    uint32_t                           _b
)
{
    const struct dj_parsegen_forest*   f = _order->forest;
    int                                c = 0;

    // one derivation, or a node with none to choose
    if ( (_a == _b) ||
         (f->nodes[_node].flags &
          (D_PARSEGEN_FOREST_LEAF | D_PARSEGEN_FOREST_EMPTY)) )
    {
        return 0;
    }

    const uint32_t fa = d_parsegen_kbest_family(_kbest,
                                                _node,
                                                _a);
    const uint32_t fb = d_parsegen_kbest_family(_kbest,
                                                _node,
                                                _b);

    // a rank with no family
    if ( (fa == D_PARSEGEN_LR_NONE) ||
         (fb == D_PARSEGEN_LR_NONE) )
    {
        return 0;
    }

    // two families: in their order
    if (fa != fb)
    {
        return d_internal_desc_glr_family_order(_order,
                                                fa,
                                                fb);
    }

    // else child by child
    for (uint32_t i = 0;
         ( (c == 0) &&
           (i < f->families[fa].child_count) );
         ++i)
    {
        c = d_internal_desc_glr_derivation_order(_order,
                                                 _kbest,
                                                 d_parsegen_forest_child(f,
                                                                         fa,
                                                                         i),
                                                 d_parsegen_kbest_child(_kbest,
                                                                        _node,
                                                                        _a,
                                                                        i),
                                                 d_parsegen_kbest_child(_kbest,
                                                                        _node,
                                                                        _b,
                                                                        i));
    }

    return c;
}


//==============================================================================
// 7.  READINGS
//==============================================================================

// dj_internal_desc_glr_skips
//   struct: the fillers a derivation left out: how many, and the first
// D_INTERNAL_DESC_GLR_SKIPPED of their tokens in turn.
struct dj_internal_desc_glr_skips
{
    unsigned   count;                            // how many
    uint16_t   at[D_INTERNAL_DESC_GLR_SKIPPED];  // their tokens
};

/**
 * @brief Adds tokens _from to _to to the fillers left out: each counted, the
 *        first D_INTERNAL_DESC_GLR_SKIPPED kept.
 *
 * @param[in,out] _skips  the fillers.
 * @param[in]     _from   the first token.
 * @param[in]     _to     the token past the last.
 */
static void
d_internal_desc_glr_note(
    struct dj_internal_desc_glr_skips* _skips,
    size_t                             _from,
    size_t                             _to
)
{
    // each token left out, the first few kept
    for (; _from < _to; ++_from)
    {
        if (_skips->count < D_INTERNAL_DESC_GLR_SKIPPED)
        {
            _skips->at[_skips->count] = (uint16_t)_from;
        }

        ++_skips->count;
    }

    return;
}

/**
 * @brief Adds the tokens a derivation's leaves left out before them.
 *
 * @param[in,out] _kbest  the forest's derivations, by rank.
 * @param[in]     _node   the node.
 * @param[in]     _rank   the derivation's rank.
 * @param[in,out] _skips  the fillers.
 */
static void
d_internal_desc_glr_skipped(
    struct dj_parsegen_kbest*          _kbest,
    uint32_t                           _node,
    uint32_t                           _rank,
    struct dj_internal_desc_glr_skips* _skips
)
{
    const struct dj_parsegen_forest*        f = _kbest->forest;
    const struct dj_parsegen_forest_node*   n = &f->nodes[_node];

    // an empty node leaves out nothing
    if (n->flags & D_PARSEGEN_FOREST_EMPTY)
    {
        return;
    }

    // a leaf: the tokens its edge skipped
    if (n->flags & D_PARSEGEN_FOREST_LEAF)
    {
        d_internal_desc_glr_note(_skips,
                                 n->start,
                                 f->lattice->edges[n->edge].from);

        return;
    }

    const uint32_t family = d_parsegen_kbest_family(_kbest,
                                                    _node,
                                                    _rank);

    // else each child's
    for (uint32_t i = 0;
         ( (family != D_PARSEGEN_LR_NONE) &&
           (i < f->families[family].child_count) );
         ++i)
    {
        d_internal_desc_glr_skipped(_kbest,
                                    d_parsegen_forest_child(f,
                                                            family,
                                                            i),
                                    d_parsegen_kbest_child(_kbest,
                                                           _node,
                                                           _rank,
                                                           i),
                                    _skips);
    }

    return;
}

/**
 * @brief A derivation's reading made again, apart from what the forest packed
 *        with it, so that its trace and evidence are its own: each leaf's
 *        piece, and each reduction applied again to its children's.
 *
 * @param[in,out] _parse  the parse.
 * @param[in,out] _kbest  the forest's derivations, by rank.
 * @param[in]     _node   the node.
 * @param[in]     _rank   the derivation's rank.
 * @return the piece, or the node's own piece when it cannot be made again.
 */
static const struct dj_desc_piece*
d_internal_desc_glr_again(
    struct dj_internal_desc_glr_parse* _parse,
    struct dj_parsegen_kbest*          _kbest,
    uint32_t                           _node,
    uint32_t                           _rank
)
{
    const struct dj_parsegen_forest*     f = _kbest->forest;
    unsigned                             cost = 0u;

    const uint32_t family = (f->nodes[_node].flags &
                             (D_PARSEGEN_FOREST_LEAF | D_PARSEGEN_FOREST_EMPTY))
                                ? D_PARSEGEN_LR_NONE
                                : d_parsegen_kbest_family(_kbest,
                                                          _node,
                                                          _rank);

    // a leaf, or no family: the node's own piece
    if (family == D_PARSEGEN_LR_NONE)
    {
        return d_internal_desc_glr_piece_of(d_parsegen_forest_value(f,
                                                                    _node));
    }

    const uint32_t count = f->families[family].child_count;
    const struct dj_desc_piece** kids =
        (const struct dj_desc_piece**)d_desc_internal_arena_get(
            _parse->session->scratch,
            sizeof(*kids) * (count + 1u));

    // each child made again
    for (uint32_t i = 0;
         ( (kids != NULL) &&
           (i < count) );
         ++i)
    {
        kids[i] = d_internal_desc_glr_again(_parse,
                                            _kbest,
                                            d_parsegen_forest_child(f,
                                                                    family,
                                                                    i),
                                            d_parsegen_kbest_child(_kbest,
                                                                   _node,
                                                                   _rank,
                                                                   i));
    }

    struct dj_internal_desc_glr_piece* made =
        (kids != NULL)
            ? d_internal_desc_glr_apply(_parse,
                                        f->families[family].production,
                                        kids,
                                        count,
                                        &cost)
            : NULL;

    return (made != NULL)
               ? &made->piece
               : d_internal_desc_glr_piece_of(d_parsegen_forest_value(f,
                                                                      _node));
}

// dj_internal_desc_glr_reading
//   struct: one reading of a start: its node, the derivation chosen, and its
// cost.
struct dj_internal_desc_glr_reading
{
    uint32_t                            node;   // the start's node
    uint32_t                            rank;   // the derivation, by its rank
    uint64_t                            cost;   // its cost, fillers and all
    struct dj_internal_desc_glr_skips   skips;  // the fillers it left out
};

/**
 * @brief Of a top family's reading, the derivation at its best cost that leaves
 *        out fewest fillers, then the first as the chart reader finds them (of
 *        the first D_INTERNAL_DESC_GLR_TIED), with the fillers the family
 *        leaves out after it.
 *
 * @param[in,out] _order   the order.
 * @param[in,out] _kbest   the forest's derivations, by rank.
 * @param[in]     _family  the top family.
 * @param[out]    _out     the reading.
 * @return 0, or -1 when the family has none.
 */
static int
d_internal_desc_glr_choose(
    struct dj_internal_desc_glr_order*   _order,
    struct dj_parsegen_kbest*            _kbest,
    uint32_t                             _family,
    struct dj_internal_desc_glr_reading* _out
)
{
    const struct dj_parsegen_forest*    f = _kbest->forest;
    struct dj_internal_desc_glr_skips   skips = { 0 };
    uint64_t                            best = 0u;
    uint64_t                            cost = 0u;

    memset(_out,
           0,
           sizeof(*_out));
    _out->node = d_parsegen_forest_child(f,
                                         _family,
                                         0u);

    // a family with no derivation
    if ( (_out->node == D_PARSEGEN_LR_NONE) ||
         (d_parsegen_kbest_get(_kbest,
                               _out->node,
                               0u,
                               &best) != 1) )
    {
        return -1;
    }

    // each derivation at the best cost, up to the tied
    for (uint32_t rank = 0;
         ( (rank < D_INTERNAL_DESC_GLR_TIED)   &&
           (d_parsegen_kbest_get(_kbest,
                                 _out->node,
                                 rank,
                                 &cost) == 1)  &&
           (cost == best) );
         ++rank)
    {
        memset(&skips,
               0,
               sizeof(skips));
        d_internal_desc_glr_skipped(_kbest,
                                    _out->node,
                                    rank,
                                    &skips);

        // the fewest fillers left out, then the chart reader's first
        if ( (rank == 0u)                       ||
             (skips.count < _out->skips.count)  ||
             ( (skips.count == _out->skips.count) &&
               (d_internal_desc_glr_derivation_order(_order,
                                                     _kbest,
                                                     _out->node,
                                                     rank,
                                                     _out->rank) < 0) ) )
        {
            _out->skips = skips;
            _out->rank  = rank;
        }
    }

    d_internal_desc_glr_note(&_out->skips,
                             f->nodes[_out->node].end,
                             f->lattice->positions - 1u);
    _out->cost = best + f->families[_family].cost;

    return 0;
}

/**
 * @brief The words a reading left out, as the report's ignored says them.
 *
 * @param[in,out] _parse  the parse.
 * @param[in]     _skips  the fillers.
 * @return the words, or `NULL` for none or when the scratch is spent.
 */
static const char*
d_internal_desc_glr_words(
    struct dj_internal_desc_glr_parse*       _parse,
    const struct dj_internal_desc_glr_skips* _skips
)
{
    size_t     at = 0;

    // none left out: no words
    if (_skips->count == 0u)
    {
        return NULL;
    }

    char* text = (char*)d_desc_internal_arena_get(_parse->session->scratch,
                                                  128u);

    // the words left out, while there is room
    for (unsigned i = 0;
         ( (text != NULL)                     &&
           (i < _skips->count)                &&
           (i < D_INTERNAL_DESC_GLR_SKIPPED)  &&
           (at < 127u) );
         ++i)
    {
        at += (size_t)snprintf(text + at,
                               128u - at,
                               "%s'%s'",
                               (at != 0u) ? ", " : "",
                               _parse->chart->tokens[_skips->at[i]].text);
    }

    return text;
}

/**
 * @brief Whether one reading comes before another: by cost, then as the chart
 *        reader finds them.
 *
 * @param[in,out] _order  the order.
 * @param[in]     _a      the first reading.
 * @param[in]     _b      the second.
 * @return 1 when _a comes first, else 0.
 */
static int
d_internal_desc_glr_before(
    struct dj_internal_desc_glr_order*         _order,
    const struct dj_internal_desc_glr_reading* _a,
    const struct dj_internal_desc_glr_reading* _b
)
{
    // the lower cost first
    if (_a->cost != _b->cost)
    {
        return (_a->cost < _b->cost);
    }

    return (d_internal_desc_glr_node_order(_order,
                                           _a->node,
                                           _b->node) < 0);
}

/**
 * @brief A reading's result, made again from its derivation: its penalty its
 *        cost without the fillers it left out, and those fillers.
 *
 * @param[in,out] _parse    the parse.
 * @param[in,out] _kbest    the forest's derivations, by rank.
 * @param[in]     _reading  the reading.
 * @return the result, or `NULL` when the scratch is spent.
 */
static struct dj_desc_result*
d_internal_desc_glr_result(
    struct dj_internal_desc_glr_parse*         _parse,
    struct dj_parsegen_kbest*                  _kbest,
    const struct dj_internal_desc_glr_reading* _reading
)
{
    _parse->intern = 0;
    const struct dj_desc_piece* piece =
        d_internal_desc_glr_again(_parse,
                                  _kbest,
                                  _reading->node,
                                  _reading->rank);
    _parse->intern = 1;
    struct dj_desc_result* copy =
        (struct dj_desc_result*)d_desc_internal_arena_get(
            _parse->session->scratch,
            sizeof(*copy));

    // a sentence that read no words at all is read where it begins
    const struct dj_desc_result* read =
        (piece == NULL) ? NULL
        : (piece->kind == D_DESC_PIECE_EMPTY)
            ? d_desc_internal_read_empty(_parse->session,
                                         _parse->chart,
                                         piece,
                                         0u)
            : piece->result;

    // no scratch for the result
    if ( (copy == NULL) ||
         (read == NULL) )
    {
        return NULL;
    }

    *copy         = *read;
    copy->next    = NULL;
    copy->ignored = (uint8_t)( (_reading->skips.count < 255u)
                                   ? _reading->skips.count : 255u );
    copy->penalty = (uint16_t)(_reading->cost - _reading->skips.count);
    copy->skipped = d_internal_desc_glr_words(_parse,
                                              &_reading->skips);

    return copy;
}

/**
 * @brief The readings of the start a sentence is read as first - else the
 *        other's - each family of the forest's top for it, best first: by cost,
 *        then as the chart reader finds them.
 *
 * @param[in,out] _parse   the parse.
 * @param[in]     _forest  the forest.
 * @param[in]     _first   the start read as first, or D_INTERNAL_DESC_GLR_NONE.
 * @param[in]     _second  the other.
 * @param[out]    _found   the readings.
 * @return D_DESC_OK, or D_DESC_BUDGET.
 */
static int
d_internal_desc_glr_readings(
    struct dj_internal_desc_glr_parse* _parse,
    const struct dj_parsegen_forest*   _forest,
    uint32_t                           _first,
    uint32_t                           _second,
    struct dj_desc_result**            _found
)
{
    const struct dj_parsegen_forest_node*   top = &_forest->nodes[_forest->top];
    struct dj_internal_desc_glr_reading     moving = { 0 };
    struct dj_internal_desc_glr_order       order = { 0 };
    struct dj_parsegen_kbest                kbest = { 0 };
    struct dj_desc_result**                 tail = _found;
    uint32_t                                want = _second;
    uint32_t                                n = 0;
    uint32_t                                i = 0u;
    uint32_t                                j = 0u;

    // the first start, if anything read as it
    for (uint32_t f = top->first_family;
         f < top->first_family + top->family_count;
         ++f)
    {
        // the first start's reading, where there is one
        if ( (_first != D_INTERNAL_DESC_GLR_NONE) &&
             (_forest->families[f].production == _first) )
        {
            want = _first;
        }
    }

    struct dj_internal_desc_glr_reading* readings =
        (struct dj_internal_desc_glr_reading*)d_desc_internal_arena_get(
            _parse->session->scratch,
            sizeof(*readings) * (top->family_count + 1u));
    order.glr     = _parse->glr;
    order.forest  = _forest;
    order.session = _parse->session;
    order.first   = (uint32_t*)d_desc_internal_arena_get(
                        _parse->session->scratch,
                        sizeof(uint32_t) * (_forest->node_count + 1u));

    // no scratch for the readings
    if ( (readings == NULL)     ||
         (order.first == NULL)  ||
         (d_parsegen_kbest_init(&kbest,
                                _forest,
                                _parse->session->scratch) != 0) )
    {
        return D_DESC_BUDGET;
    }

    memset(order.first,
           0xFF,
           sizeof(uint32_t) * (_forest->node_count + 1u));

    // each reading, put in order as it comes
    for (uint32_t f = top->first_family;
         f < top->first_family + top->family_count;
         ++f)
    {
        // another start's, or none to choose
        if ( (_forest->families[f].production != want) ||
             (d_internal_desc_glr_choose(&order,
                                         &kbest,
                                         f,
                                         &moving) != 0) )
        {
            continue;
        }

        // moved back past those it comes before
        for (j = n++;
             ( (j > 0u) &&
               (d_internal_desc_glr_before(&order,
                                           &moving,
                                           &readings[j - 1u])) );
             --j)
        {
            readings[j] = readings[j - 1u];
        }

        readings[j] = moving;
    }

    // each reading, a result in turn
    for (i = 0, *_found = NULL; i < n; ++i)
    {
        *tail = d_internal_desc_glr_result(_parse,
                                           &kbest,
                                           &readings[i]);

        // no scratch for it
        if (*tail == NULL)
        {
            return D_DESC_BUDGET;
        }

        tail = &(*tail)->next;
    }

    return D_DESC_OK;
}


//==============================================================================
// 8.  READING A SENTENCE
//==============================================================================

/**
 * @brief Prepares a parse's context, and a chart for the reader's matching at a
 *        token: its lexemes, with no memo, since no category is read through
 *        it.
 *
 * @param[in,out] _session  the session: its scratch.
 * @param[in]     _glr      the parser.
 * @param[out]    _chart    the chart.
 * @param[in]     _tokens   the sentence's tokens.
 * @param[in]     _count    how many.
 * @param[out]    _parse    the parse.
 * @return 0, or -1 when the scratch is spent.
 */
static int
d_internal_desc_glr_open(
    struct dj_desc*                    _session,
    const struct dj_desc_glr*          _glr,
    struct dj_desc_chart*              _chart,
    const struct dj_desc_token*        _tokens,
    size_t                             _count,
    struct dj_internal_desc_glr_parse* _parse
)
{
    memset(_chart,
           0,
           sizeof(*_chart));
    memset(_parse,
           0,
           sizeof(*_parse));
    _chart->tokens  = _tokens;
    _chart->count   = _count;
    _chart->quiet   = 1;
    _chart->spots   = (struct dj_desc_spot*)d_desc_internal_arena_get(
                          _session->scratch,
                          sizeof(*_chart->spots) * (_count + 1u));
    _parse->session = _session;
    _parse->glr     = _glr;
    _parse->chart   = _chart;
    _parse->intern  = 1;
    _parse->buckets =
        (struct dj_internal_desc_glr_kept**)d_desc_internal_arena_get(
            _session->scratch,
            sizeof(*_parse->buckets) *
            D_INTERNAL_DESC_GLR_BUCKETS);
    _parse->words   =
        (struct dj_internal_desc_glr_piece**)d_desc_internal_arena_get(
            _session->scratch,
            sizeof(*_parse->words) * (_count + 1u));

    return ( (_chart->spots == NULL)    ||
             (_parse->buckets == NULL)  ||
             (_parse->words == NULL) ) ? -1 : 0;
}

// D_INTERNAL_DESC_GLR_PATHS
//   constant: the most paths back through the stacks a word that agrees is
// named from; past it, the word is named in every form (DS9 C).
#define D_INTERNAL_DESC_GLR_PATHS   64u

// D_INTERNAL_DESC_GLR_DEPTH
//   constant: the most optionals and choices one path goes into; past it, the
// word is named in every form (DS9 C).
#define D_INTERNAL_DESC_GLR_DEPTH    8u

// dj_internal_desc_glr_walk
//   struct: a walk back through the stacks a failed parse left, from a place
// that expects a word that agrees, to the construction it is in.
struct dj_internal_desc_glr_walk
{
    struct dj_internal_desc_glr_parse*   parse;   // the parse
    const struct dj_parsegen_forest*     forest;  // its forest and stacks
    const struct dj_desc_piece*
        kids[D_INTERNAL_DESC_GLR_DEPTH + 1u][D_INTERNAL_DESC_GLR_KIDS];
                                                  // at each level, innermost
                                                  // first, the pieces read
                                                  // of what the path is in
    struct dj_desc_into                  into[D_INTERNAL_DESC_GLR_DEPTH];
                                                  // the optionals and
                                                  // choices gone into
    unsigned                             paths;   // how many paths were
                                                  // walked
};

/**
 * @brief The symbol after a production's dot.
 *
 * @param[in] _t           the tables.
 * @param[in] _production  the production.
 * @param[in] _dot         the dot.
 * @return the symbol, or D_INTERNAL_DESC_GLR_NONE at its end.
 */
static uint32_t
d_internal_desc_glr_after(
    const struct dj_parsegen_tables* _t,
    uint32_t                         _production,
    uint32_t                         _dot
)
{
    const uint32_t first = _t->production_rhs[_production];

    return (first + _dot < _t->production_rhs[_production + 1u])
               ? _t->rhs[first + _dot]
               : D_INTERNAL_DESC_GLR_NONE;
}

/**
 * @brief Whether a state shifts a terminal.
 *
 * @param[in] _t         the tables.
 * @param[in] _state     the state.
 * @param[in] _terminal  the terminal.
 * @return 1 when it does, else 0.
 */
static int
d_internal_desc_glr_shifts(
    const struct dj_parsegen_tables* _t,
    uint32_t                         _state,
    uint32_t                         _terminal
)
{
    // the state's actions, for a shift on the terminal
    for (uint32_t at = _t->action_index[_state];
         at < _t->action_index[_state + 1u];
         ++at)
    {
        if ( (_t->actions[at].terminal == _terminal) &&
             (_t->actions[at].kind == (uint16_t)D_PARSEGEN_ACTION_SHIFT) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief The productions a state's closure adds - items [A -> . s b], nothing
 *        of them read - whose first symbol is _symbol.
 *
 * @param[in,out] _parse   the parse: spent when the scratch is.
 * @param[in]     _state   the state.
 * @param[in]     _symbol  the symbol.
 * @param[out]    _out     the productions; it holds one a production.
 * @return how many, or -1 when the scratch is spent.
 */
static int
d_internal_desc_glr_predicted(
    struct dj_internal_desc_glr_parse* _parse,
    uint32_t                           _state,
    uint32_t                           _symbol,
    uint32_t*                          _out
)
{
    const struct dj_parsegen_tables*   t = _parse->glr->tables;
    uint32_t                           head = 0;
    uint32_t                           tail = 0;
    uint32_t                           s = 0u;
    int                                found = 0;

    uint8_t* seen =
        (uint8_t*)d_desc_internal_arena_get(_parse->session->scratch,
                                            t->symbol_count);
    uint32_t* queue =
        (uint32_t*)d_desc_internal_arena_get(_parse->session->scratch,
                                             sizeof(*queue) * t->symbol_count);

    // no scratch for the walk
    if ( (seen == NULL) ||
         (queue == NULL) )
    {
        _parse->spent = 1;

        return -1;
    }

    memset(seen,
           0,
           t->symbol_count);

    // the rules the kernel predicts, each once, then those their productions'
    // first symbols predict
    for (uint32_t at = t->kernel_index[_state];
         at < t->kernel_index[_state + 1u];
         ++at)
    {
        s = d_internal_desc_glr_after(t,
                                      t->kernels[at].production,
                                      t->kernels[at].dot);

        // a rule after the dot, not seen yet
        if ( (s != D_INTERNAL_DESC_GLR_NONE)  &&
             (s >= t->terminal_count)         &&
             (!seen[s]) )
        {
            seen[s]       = 1u;
            queue[tail++] = s;
        }
    }

    // each rule queued
    while (head < tail)
    {
        const uint32_t rule = queue[head++];

        // each production of the rule
        for (uint32_t p = 0; p < t->production_count; ++p)
        {
            if (t->production_lhs[p] != rule)
            {
                continue;
            }

            s = d_internal_desc_glr_after(t,
                                          p,
                                          0u);

            // one whose first symbol is the symbol
            if (s == _symbol)
            {
                _out[found++] = p;
            }

            // a rule first, not seen yet: queued
            if ( (s != D_INTERNAL_DESC_GLR_NONE)  &&
                 (s >= t->terminal_count)         &&
                 (!seen[s]) )
            {
                seen[s]       = 1u;
                queue[tail++] = s;
            }
        }
    }

    return found;
}

/**
 * @brief Walks an item [A -> a . b] at a stack node back, a's last _left pieces
 *        still to walk: each edge back, its label's piece kept as the piece it
 *        is of a, then the rest from where it leads; where none is left, where
 *        the path ended (d_internal_desc_glr_up).
 *
 * @note Every path back of |a| edges reads a (glr.h).
 *
 * @param[in,out] _w           the walk.
 * @param[in]     _node        the stack node.
 * @param[in]     _production  A's production.
 * @param[in]     _dot         the dot.
 * @param[in]     _left        the pieces still to walk.
 * @param[in]     _level       the level of the walk.
 * @return 0, or -1 as d_internal_desc_glr_up, or for a label with no piece.
 */
static int
d_internal_desc_glr_back(
    struct dj_internal_desc_glr_walk* _w,
    uint32_t                          _node,
    uint32_t                          _production,
    uint32_t                          _dot,
    uint32_t                          _left,
    unsigned                          _level
);

/**
 * @brief Where a path back ended in a construction, at stack node _node: names
 *        what the construction expected after the pieces walked, through the
 *        optionals and choices the walk went into
 *        (d_desc_internal_read_expect_after); a path the reader would not read
 *        so names nothing, as the chart reader never reaches it.
 *
 * @param[in,out] _w           the walk: how many paths were walked.
 * @param[in]     _node        the stack node.
 * @param[in]     _production  the construction's production.
 * @param[in]     _dot         how many of its pieces were walked.
 * @param[in]     _level       how many levels the walk went into.
 * @return 0, or -1 past D_INTERNAL_DESC_GLR_PATHS paths.
 */
static int
d_internal_desc_glr_named(
    struct dj_internal_desc_glr_walk* _w,
    uint32_t                          _node,
    uint32_t                          _production,
    uint32_t                          _dot,
    unsigned                          _level
)
{
    const struct dj_parsegen_tables*   t = _w->parse->glr->tables;
    struct dj_desc_into                into[D_INTERNAL_DESC_GLR_DEPTH] = { 0 };

    // too many paths
    if (++_w->paths > D_INTERNAL_DESC_GLR_PATHS)
    {
        return -1;
    }

    // the levels gone into, the outermost first
    for (unsigned i = 0; i < _level; ++i)
    {
        into[i] = _w->into[_level - 1u - i];
    }

    unsigned start = d_internal_desc_glr_first(_w->kids[_level],
                                               _dot);
    start = (start != D_DESC_PIECE_NOWHERE)
                ? start : _w->forest->stacks.nodes[_node].position;
    (void)d_desc_internal_read_expect_after(
        _w->parse->session,
        _w->parse->chart,
        &_w->parse->session->grammar.constructions[
            t->production_handle[_production]],
        start,
        _w->kids[_level],
        _dot,
        into,
        _level,
        _w->parse->chart->far);

    return 0;
}

/**
 * @brief Where a path back of a production's pieces ended, at stack node
 *        _node: a construction's names what it expected after them
 *        (d_internal_desc_glr_named).
 *
 * @note An optional's or a choice's goes up to each item there with its rule
 *       after the dot - each of the kernel's, whose pieces are walked back in
 *       turn, and each the closure adds, which read none.
 *
 * @param[in,out] _w           the walk.
 * @param[in]     _node        the stack node.
 * @param[in]     _production  the production.
 * @param[in]     _dot         the dot.
 * @param[in]     _level       the level of the walk.
 * @return 0, or -1 for another piece's rule (a run's, a list's), too deep a
 *         walk, too many paths, or a spent scratch.
 */
static int
d_internal_desc_glr_up(
    struct dj_internal_desc_glr_walk* _w,
    uint32_t                          _node,
    uint32_t                          _production,
    uint32_t                          _dot,
    unsigned                          _level
)
{
    const struct dj_parsegen_tables*   t = _w->parse->glr->tables;
    const uint32_t                     state =
        _w->forest->stacks.nodes[_node].state;
    const uint32_t                     rule  = t->production_lhs[_production];
    const uint8_t                      shape =
        _w->parse->glr->productions[_production].shape;

    // a construction: what it expected
    if (shape == D_INTERNAL_DESC_GLR_CONSTRUCTION)
    {
        return d_internal_desc_glr_named(_w,
                                         _node,
                                         _production,
                                         _dot,
                                         _level);
    }

    // neither a [ ] nor a choice, or too deep
    if ( ( (shape != D_INTERNAL_DESC_GLR_OPT_SAID) &&
           (shape != D_INTERNAL_DESC_GLR_ALT) ) ||
         (_level >= D_INTERNAL_DESC_GLR_DEPTH) )
    {
        return -1;
    }

    _w->into[_level].kids  = _w->kids[_level];
    _w->into[_level].count = _dot;
    _w->into[_level].said  =
        (shape == D_INTERNAL_DESC_GLR_ALT)
            ? _w->parse->glr->productions[_production].said : 1u;

    // each kernel item with the rule after the dot
    for (uint32_t at = t->kernel_index[state];
         at < t->kernel_index[state + 1u];
         ++at)
    {
        if ( (d_internal_desc_glr_after(t,
                                        t->kernels[at].production,
                                        t->kernels[at].dot) == rule) &&
             (d_internal_desc_glr_back(_w,
                                       _node,
                                       t->kernels[at].production,
                                       t->kernels[at].dot,
                                       t->kernels[at].dot,
                                       _level + 1u) != 0) )
        {
            return -1;
        }
    }

    uint32_t* predicted = (uint32_t*)d_desc_internal_arena_get(
                              _w->parse->session->scratch,
                              sizeof(*predicted) * (t->production_count + 1u));
    const int n = (predicted != NULL)
                      ? d_internal_desc_glr_predicted(_w->parse,
                                                      state,
                                                      rule,
                                                      predicted)
                      : -1;

    // and each production predicted there
    for (unsigned i = 0;
         ( (n > 0) &&
           (i < (unsigned)n) );
         ++i)
    {
        if (d_internal_desc_glr_back(_w,
                                     _node,
                                     predicted[i],
                                     0u,
                                     0u,
                                     _level + 1u) != 0)
        {
            return -1;
        }
    }

    return (n < 0) ? -1 : 0;
}

/*
d_internal_desc_glr_back
  Each edge back from the stack node, its label's piece kept at the level as the
piece it is of a, and the rest walked from where the edge leads; with none left,
d_internal_desc_glr_up. A dot past D_INTERNAL_DESC_GLR_KIDS is refused.
*/
static int
d_internal_desc_glr_back(
    struct dj_internal_desc_glr_walk* _w,
    uint32_t                          _node,
    uint32_t                          _production,
    uint32_t                          _dot,
    uint32_t                          _left,
    unsigned                          _level
)
{
    const struct dj_desc_piece*   piece = NULL;
    uint32_t                      label = 0;

    // a dot past the kids a piece holds
    if (_dot > D_INTERNAL_DESC_GLR_KIDS)
    {
        return -1;
    }

    // nothing left to walk: up
    if (_left == 0u)
    {
        return d_internal_desc_glr_up(_w,
                                      _node,
                                      _production,
                                      _dot,
                                      _level);
    }

    // each edge back from the node
    for (uint32_t i = 0; i < _w->forest->stacks.nodes[_node].edge_count; ++i)
    {
        const uint32_t to = d_parsegen_forest_stack_edge(_w->forest,
                                                         _node,
                                                         i,
                                                         &label);
        piece = d_internal_desc_glr_piece_of(d_parsegen_forest_value(_w->forest,
                                                                     label));

        // a label with no piece
        if (piece == NULL)
        {
            return -1;
        }

        _w->kids[_level][_left - 1u] = piece;

        if (d_internal_desc_glr_back(_w,
                                     to,
                                     _production,
                                     _dot,
                                     _left - 1u,
                                     _level) != 0)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Names a word that agrees, expected where a failed parse stopped, as
 *        the chart reader names it (DS9 A): at each of the stacks' tops that
 *        shifts its terminal, each item with the terminal after its dot - the
 *        kernel's, and those the closure adds - is walked back to the
 *        construction it is in, and names the form what was read before it asks
 *        for.
 *
 * @param[in,out] _parse     the parse.
 * @param[in]     _forest    the forest and its stacks.
 * @param[in]     _terminal  the word's terminal.
 * @return 0 when every such place was walked; -1 when one could not be (no
 *         stacks; an agreeing word in a run or a list; too deep, too many
 *         paths; a spent scratch), and the caller names every form.
 */
static int
d_internal_desc_glr_agreeing(
    struct dj_internal_desc_glr_parse* _parse,
    const struct dj_parsegen_forest*   _forest,
    uint32_t                           _terminal
)
{
    const struct dj_parsegen_tables*   t = _parse->glr->tables;
    unsigned                           places = 0;

    struct dj_internal_desc_glr_walk* w         =
        (struct dj_internal_desc_glr_walk*)d_desc_internal_arena_get(
            _parse->session->scratch,
            sizeof(*w));
    uint32_t*                         predicted =
        (uint32_t*)d_desc_internal_arena_get(
            _parse->session->scratch,
            sizeof(*predicted) * (t->production_count + 1u));

    // no scratch for the walk
    if ( (w == NULL) ||
         (predicted == NULL) )
    {
        _parse->spent = 1;

        return -1;
    }

    memset(w,
           0,
           sizeof(*w));
    w->parse  = _parse;
    w->forest = _forest;

    // each top of the stacks
    for (uint32_t top = 0; top < _forest->stacks.top_count; ++top)
    {
        const uint32_t state = _forest->stacks.nodes[top].state;

        // a state that does not shift the word
        if (!d_internal_desc_glr_shifts(t,
                                        state,
                                        _terminal))
        {
            continue;
        }

        // each kernel item with the word after the dot
        for (uint32_t at = t->kernel_index[state];
             at < t->kernel_index[state + 1u];
             ++at)
        {
            if (d_internal_desc_glr_after(t,
                                          t->kernels[at].production,
                                          t->kernels[at].dot) != _terminal)
            {
                continue;
            }

            ++places;

            if (d_internal_desc_glr_back(w,
                                         top,
                                         t->kernels[at].production,
                                         t->kernels[at].dot,
                                         t->kernels[at].dot,
                                         0u) != 0)
            {
                return -1;
            }
        }

        const int n = d_internal_desc_glr_predicted(_parse,
                                                    state,
                                                    _terminal,
                                                    predicted);

        // and each production predicted there
        for (int k = 0; k < n; ++k, ++places)
        {
            if (d_internal_desc_glr_back(w,
                                         top,
                                         predicted[k],
                                         0u,
                                         0u,
                                         0u) != 0)
            {
                return -1;
            }
        }

        // no scratch to predict
        if (n < 0)
        {
            return -1;
        }
    }

    return (places > 0u) ? 0 : -1;
}

/**
 * @brief Keeps where a parse that read nothing stopped, as the chart reader
 *        keeps it for the message (DS8 A): the furthest token the parse was
 *        alive at, and each terminal that could have come there, in the
 *        terminals' order, as the reader says it expected that terminal's
 *        element (d_desc_internal_read_expect), and a word that agrees in the
 *        form what was read before it asks for (DS9 A); and what a verb's
 *        frames refused last, which its reductions kept on the chart.
 *
 * @note The end of the sentence is no element, and is left out, as the chart
 *       reader leaves it.
 *
 * @param[in,out] _parse   the parse: its chart's expected.
 * @param[in]     _forest  the forest.
 * @param[out]    _stop    where it stopped, or `NULL`.
 */
static void
d_internal_desc_glr_stopped(
    struct dj_internal_desc_glr_parse* _parse,
    const struct dj_parsegen_forest*   _forest,
    struct dj_desc_stop*               _stop
)
{
    struct dj_desc_chart*        chart = _parse->chart;
    uint32_t                     k = 0u;

    chart->quiet          = 0;
    chart->far            = _forest->furthest;
    chart->expected_count = 0;

    // each terminal expected
    for (k = d_parsegen_termset_next(&_forest->expected,
                                     1u);
         k != D_PARSEGEN_TERMSET_NONE;
         k = d_parsegen_termset_next(&_forest->expected,
                                     k + 1u))
    {
        const struct dj_desc_elem* e =
            d_desc_internal_lr_terminal_elem(_parse->glr->lr,
                                             k);

        // a word that agrees: the form what was read before it asks for,
        // from the stacks (DS9 A); every form where they cannot say
        if ( (e == NULL) ||
             ( (e->type == D_DESC_ELEM_LEMMA)  &&
               (e->agree != 0u)                &&
               (d_internal_desc_glr_agreeing(_parse,
                                             _forest,
                                             k) == 0) ) )
        {
            continue;
        }

        d_desc_internal_read_expect(_parse->session,
                                    chart,
                                    e,
                                    chart->far);
    }

    chart->quiet = 1;

    // where it stopped, where asked
    if (_stop != NULL)
    {
        memset(_stop,
               0,
               sizeof(*_stop));
        _stop->far            = chart->far;
        _stop->refused        = chart->refused;
        _stop->expected_count = chart->expected_count;
        memcpy(_stop->expected,
               chart->expected,
               sizeof(_stop->expected[0]) * chart->expected_count);
        memcpy(_stop->expected_word,
               chart->expected_word,
               sizeof(_stop->expected_word[0]) * chart->expected_count);
    }

    return;
}

/*
d_desc_internal_glr_lr
  The parser for the session's grammar as it is (d_internal_desc_glr_ready),
made where it is not yet: its LR build, and its status.
*/
int
d_desc_internal_glr_lr(
    struct dj_desc*           _session,
    const struct dj_desc_lr** _lr
)
{
    const struct dj_desc_glr* glr = d_internal_desc_glr_ready(_session);

    *_lr = (glr != NULL) ? glr->lr : NULL;

    return (glr == NULL) ? D_DESC_NO_MEMORY : glr->status;
}

/*
d_desc_internal_glr_read
  The session's parser for its set (d_internal_desc_glr_ready), the sentence's
lattice (d_internal_desc_glr_lattice), and one parse of it with the reader's own
code at each reduction (d_internal_desc_glr_reduce); a scratch spent or the
parser's limit met is D_DESC_BUDGET. A parse that read nothing keeps where it
stopped (d_internal_desc_glr_stopped); one that read gives its readings of the
start asked first (d_internal_desc_glr_readings).
*/
int
d_desc_internal_glr_read(
    struct dj_desc*             _session,
    const struct dj_desc_token* _tokens,
    size_t                      _count,
    uint32_t                    _first,
    uint32_t                    _second,
    struct dj_desc_result**     _found,
    struct dj_desc_stop*        _stop
)
{
    // filled before it is read, on the reading path: not zeroed
    struct dj_internal_desc_glr_parse     parse;
    struct dj_internal_desc_glr_edges     edges;
    struct dj_desc_chart                  chart;
    struct dj_parsegen_lattice            lattice;
    struct dj_parsegen_parse_options      options = { 0 };
    // filled before it is read, on the reading path: not zeroed
    struct dj_parsegen_forest             forest;

    *_found = NULL;
    const struct dj_desc_glr* glr = d_internal_desc_glr_ready(_session);

    // no parser, or one that failed
    if ( (glr == NULL) ||
         (glr->status != D_DESC_OK) )
    {
        return (glr == NULL) ? D_DESC_NO_MEMORY : glr->status;
    }

    edges.count    = 0;
    edges.capacity = (uint32_t)(16u * (_count + 1u));
    edges.edges    = (struct dj_parsegen_edge*)d_desc_internal_arena_get(
                         _session->scratch,
                         sizeof(*edges.edges) * edges.capacity);

    // no scratch for the edges or the parse
    if ( (edges.edges == NULL)                    ||
         (d_internal_desc_glr_open(_session,
                                   glr,
                                   &chart,
                                   _tokens,
                                   _count,
                                   &parse) != 0)  ||
         (d_internal_desc_glr_lattice(&parse,
                                      &edges) != 0) )
    {
        return D_DESC_BUDGET;
    }

    lattice.edges      = edges.edges;
    lattice.edge_count = edges.count;
    lattice.positions  = (uint32_t)_count + 1u;
    memset(&options,
           0,
           sizeof(options));
    options.value_size    = (uint32_t)sizeof(uint64_t);
    options.reduce        = d_internal_desc_glr_reduce;
    options.reduce_ctx    = &parse;
    // every production whole, whatever the build's knob or parsegen's row
    // asks: the readings are made again from whole families, which a
    // binarized forest does not hold
    options.binarize_from = D_PARSEGEN_BINARIZE_NEVER;

    // a parse past the budget
    if ( (d_parsegen_parse(glr->tables,
                           &lattice,
                           &options,
                           _session->scratch,
                           &forest,
                           NULL) != 0)  ||
         (parse.spent)                  ||
         (chart.spent)                  ||
         (forest.status == D_PARSEGEN_PARSE_LIMIT) )
    {
        return D_DESC_BUDGET;
    }

    // a parse that stopped: where, and what was expected
    if (forest.status != D_PARSEGEN_PARSE_OK)
    {
        d_internal_desc_glr_stopped(&parse,
                                    &forest,
                                    _stop);

        return ( (parse.spent) ||
                 (chart.spent) ) ? D_DESC_BUDGET : D_DESC_NO_READING;
    }

    return d_internal_desc_glr_readings(
               &parse,
               &forest,
               (_first == _session->grammar.question) ? glr->start[1]
                                                      : glr->start[0],
               (_second == _session->grammar.question) ? glr->start[1]
                                                       : glr->start[0],
               _found);
}
