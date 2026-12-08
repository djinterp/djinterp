/*******************************************************************************
* djinterp [c][desc]                                                  desc_glr.c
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
* path:      /src/djinterp/c/desc/desc_glr.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2026.12.08
*******************************************************************************/
#include "./desc_internal.h"                                  // the engine
#include "../../../../inc/djinterp/c/desc/desc_lr.h"          // the tables
#include "../../../../inc/djinterp/modules/parsegen/c/glr.h"  // the parser
#include "../../../../inc/djinterp/modules/parsegen/c/lr.h"   // their parts
// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // calloc, free
#include <string.h>  // memcpy, memset, strcmp, strlen


//==============================================================================
// 1.  WHAT THE PARSER HOLDS
//==============================================================================

// what a production does at a reduction
#define D_INTERNAL_DESC_GLR_START          0u   // $accept: the parser's own
#define D_INTERNAL_DESC_GLR_CONSTRUCTION   1u
#define D_INTERNAL_DESC_GLR_OPT_OUT        2u   // [x]: left out
#define D_INTERNAL_DESC_GLR_OPT_SAID       3u   // [x]: said
#define D_INTERNAL_DESC_GLR_ALT            4u   // {a|b}: an alternative
#define D_INTERNAL_DESC_GLR_AGREE          5u   // {is|are}: a form
#define D_INTERNAL_DESC_GLR_RUN_NONE       6u   // {many X}: none
#define D_INTERNAL_DESC_GLR_RUN_MORE       7u   // {many X}: the many and X
#define D_INTERNAL_DESC_GLR_LIST_ONE       8u   // a list of one (list1)
#define D_INTERNAL_DESC_GLR_LIST_FULL      9u   // X and its tail
#define D_INTERNAL_DESC_GLR_TAIL_END      10u   // w X
#define D_INTERNAL_DESC_GLR_TAIL_SERIAL   11u   // , w X
#define D_INTERNAL_DESC_GLR_TAIL_MORE     12u   // , X and the tail
#define D_INTERNAL_DESC_GLR_JOIN_FIRST    13u   // X w X
#define D_INTERNAL_DESC_GLR_JOIN_MORE     14u   // the join, w and X

// the most pieces one production has (desc_lr.c's D_INTERNAL_DESC_LR_PARTS),
// derivations of one cost weighed for the fewest fillers left out, and
// buckets of the table that makes each piece once
#define D_INTERNAL_DESC_GLR_KIDS      128u
#define D_INTERNAL_DESC_GLR_TIED       32u
#define D_INTERNAL_DESC_GLR_BUCKETS  1024u
#define D_INTERNAL_DESC_GLR_SKIPPED    16u
#define D_INTERNAL_DESC_GLR_NONE      0xFFFFFFFFu

// a piece's address fits the parser's 64-bit value
typedef char d_internal_desc_glr_fits[(sizeof(void*) <= 8u) ? 1 : -1];

// a production's part: what it does, and for a choice its alternative and
// for an agreement its form
struct dj_internal_desc_glr_production
{
    uint8_t   shape;
    uint8_t   said;
};

struct dj_desc_glr
{
    struct dj_desc_lr*                        lr;
    const struct dj_parsegen_tables*          tables;
    struct dj_internal_desc_glr_production*   productions;
    uint32_t                                  start[2];  // S's and Q's
                                                         // index among the
                                                         // starts, or NONE
    uint64_t                                  digest;    // the set it was
                                                         // made for
    int                                       status;    // D_DESC_OK, or why
                                                         // no tables were made
};

// a piece as the parser holds it: the reader's piece, and its address as the
// parser's value of a node
struct dj_internal_desc_glr_piece
{
    struct dj_desc_piece   piece;
    uint64_t               value;
};

// one piece made, by what it reads alike by
struct dj_internal_desc_glr_kept
{
    struct dj_internal_desc_glr_kept*    next;
    uint64_t                             hash;
    uint32_t                             lhs;
    struct dj_internal_desc_glr_piece*   piece;
};

// one parse: the hook's context
struct dj_internal_desc_glr_parse
{
    struct dj_desc*                       session;
    const struct dj_desc_glr*             glr;
    struct dj_desc_chart*                 chart;
    struct dj_internal_desc_glr_kept**    buckets;
    struct dj_internal_desc_glr_piece**   words;    // a word's, by token
    int                                   intern;   // 0: made again, apart
    int                                   spent;
};

// what makes a piece what it is: a reading of a rule over its tokens (lhs,
// at, its result's end, features and term), or its parts (kind, said, at,
// result, kids, and an empty construction's handle)
struct dj_internal_desc_glr_key
{
    uint32_t                             lhs;
    uint8_t                              kind;
    uint8_t                              said;
    uint16_t                             at;
    uint16_t                             handle;
    const struct dj_desc_result*         result;
    const struct dj_desc_piece* const*   kids;
    uint16_t                             kid_count;
    uint8_t                              by_result;
};


//==============================================================================
// 2.  THE TABLES, AND WHAT EACH PRODUCTION DOES
//==============================================================================

// the name of the node desc_lr.c makes a piece's atom: a category's rule, a
// terminal, or a piece's rule
static void
d_internal_desc_glr_atom(
    struct dj_desc*   _session,
    size_t            _index,
    char*             _out,
    size_t            _capacity
)
{
    const struct dj_desc_grammar*   g = &_session->grammar;
    const struct dj_desc_elem*      e = &g->elems[_index];

    switch (e->type)
    {
        case D_DESC_ELEM_SLOT:
            if (e->take & D_DESC_TAKE_CATEGORY)
            {
                (void)snprintf(_out, _capacity, "%s",
                               d_desc_symbol_text(
                                   _session,
                                   g->categories[e->take & 0xFFu]));

                return;
            }

            (void)d_desc_terminal_name(_session, e, _out, _capacity);

            return;

        case D_DESC_ELEM_LIT:
        case D_DESC_ELEM_ART:
        case D_DESC_ELEM_LEMMA:
            (void)d_desc_terminal_name(_session, e, _out, _capacity);

            return;

        default:
            (void)d_desc_piece_name(_session, _index, _out, _capacity);

            return;
    }
}

// whether elements _lo to _hi are a production's right side, piece by piece
static int
d_internal_desc_glr_same_run(
    struct dj_desc*                    _session,
    const struct dj_parsegen_tables*   _tables,
    uint32_t                           _production,
    size_t                             _lo,
    size_t                             _hi
)
{
    const uint32_t   first = _tables->production_rhs[_production];
    const uint32_t   n     = _tables->production_rhs[_production + 1u] - first;
    char             name[D_CFG_DESC_LINE + 16];
    uint32_t         k = 0;
    size_t           i;

    for (i = _lo; i < _hi; i = d_desc_piece_end(&_session->grammar, i), ++k)
    {
        if (k >= n)
        {
            return 0;
        }

        d_internal_desc_glr_atom(_session, i, name, sizeof(name));

        if (strcmp(name, d_parsegen_tables_symbol_name(
                             _tables, _tables->rhs[first + k])) != 0)
        {
            return 0;
        }
    }

    return (k == n);
}

// which alternative of a choice a production is, or -1
static int
d_internal_desc_glr_alternative(
    struct dj_desc*                    _session,
    const struct dj_parsegen_tables*   _tables,
    uint32_t                           _production,
    const struct dj_desc_elem*         _e
)
{
    const struct dj_desc_grammar*   g = &_session->grammar;
    size_t                          lo;
    size_t                          i;
    int                             k = 0;

    for (lo = _e->lo, i = _e->lo; i <= _e->hi; ++i)
    {
        if ( (i < _e->hi) &&
             !( (g->elems[i].type == D_DESC_ELEM_LIT) &&
                (g->elems[i].symbol == 0u) ) )
        {
            continue;
        }

        if (d_internal_desc_glr_same_run(_session, _tables, _production, lo,
                                         i))
        {
            return k;
        }

        lo = i + 1u;
        ++k;
    }

    return -1;
}

// which form of an agreement a production says, or -1
static int
d_internal_desc_glr_form(
    struct dj_desc*                    _session,
    const struct dj_parsegen_tables*   _tables,
    uint32_t                           _production,
    const struct dj_desc_elem*         _e
)
{
    struct dj_desc_elem   lit;
    char                  name[256];
    const char*           said;

    said = d_parsegen_tables_symbol_name(
               _tables, _tables->rhs[_tables->production_rhs[_production]]);
    memset(&lit, 0, sizeof(lit));
    lit.type   = D_DESC_ELEM_LIT;
    lit.symbol = _e->symbol;
    (void)d_desc_terminal_name(_session, &lit, name, sizeof(name));

    if (strcmp(name, said) == 0)
    {
        return 0;
    }

    lit.symbol = _e->separator;
    (void)d_desc_terminal_name(_session, &lit, name, sizeof(name));

    return (strcmp(name, said) == 0) ? 1 : -1;
}

// what a list's production does, by its right side and its rule's
static unsigned
d_internal_desc_glr_list_shape(
    const struct dj_parsegen_tables*   _tables,
    uint32_t                           _production,
    const struct dj_desc_elem*         _e
)
{
    const uint32_t   first = _tables->production_rhs[_production];
    const uint32_t   n     = _tables->production_rhs[_production + 1u] - first;
    const uint32_t   lhs   = _tables->production_lhs[_production];
    const char*      name  = d_parsegen_tables_symbol_name(_tables, lhs);
    const size_t     size  = strlen(name);

    if ( (size > 5u) && (strcmp(name + size - 5u, ".tail") == 0) )
    {
        return (n == 2u) ? D_INTERNAL_DESC_GLR_TAIL_END
               : (n != 3u) ? D_INTERNAL_DESC_GLR_START
               : (_tables->rhs[first + 2u] == lhs)
                     ? D_INTERNAL_DESC_GLR_TAIL_MORE
                     : D_INTERNAL_DESC_GLR_TAIL_SERIAL;
    }

    if (n == 1u)
    {
        return D_INTERNAL_DESC_GLR_LIST_ONE;
    }

    if (_e->symbol == _e->separator)
    {
        return (n != 3u) ? D_INTERNAL_DESC_GLR_START
               : (_tables->rhs[first] == lhs) ? D_INTERNAL_DESC_GLR_JOIN_MORE
                                              : D_INTERNAL_DESC_GLR_JOIN_FIRST;
    }

    return (n == 2u) ? D_INTERNAL_DESC_GLR_LIST_FULL
                     : D_INTERNAL_DESC_GLR_START;
}

/*
d_internal_desc_glr_shape
  What a production does: the parser's own start; a construction's; or what
its piece's rule does by the piece and its right side. -1 for a production
that is none of them, which no grammar desc's frontend lowers makes.
*/
static int
d_internal_desc_glr_shape(
    struct dj_desc*       _session,
    struct dj_desc_glr*   _glr,
    uint32_t              _production
)
{
    const struct dj_parsegen_tables*          t = _glr->tables;
    struct dj_internal_desc_glr_production*   p;
    const struct dj_desc_elem*                e;
    const uint32_t                            handle =
        t->production_handle[_production];
    const uint32_t                            n =
        t->production_rhs[_production + 1u] - t->production_rhs[_production];
    int                                       said = 0;

    p = &_glr->productions[_production];

    if (_production < t->start_count)
    {
        p->shape = D_INTERNAL_DESC_GLR_START;

        return 0;
    }

    if (handle < _session->grammar.count)
    {
        p->shape = D_INTERNAL_DESC_GLR_CONSTRUCTION;

        return 0;
    }

    e = d_desc_lr_piece_elem(_glr->lr, handle);

    switch ( (e != NULL) ? e->type : 0u )
    {
        case D_DESC_ELEM_OPT:
            p->shape = (n == 0u) ? D_INTERNAL_DESC_GLR_OPT_OUT
                                 : D_INTERNAL_DESC_GLR_OPT_SAID;
            break;

        case D_DESC_ELEM_ALT:
            said     = d_internal_desc_glr_alternative(_session, t,
                                                       _production, e);
            p->shape = D_INTERNAL_DESC_GLR_ALT;
            break;

        case D_DESC_ELEM_AGREE:
            said     = (n == 1u) ? d_internal_desc_glr_form(_session, t,
                                                            _production, e)
                                 : -1;
            p->shape = D_INTERNAL_DESC_GLR_AGREE;
            break;

        case D_DESC_ELEM_MANY:
            p->shape = (n == 0u) ? D_INTERNAL_DESC_GLR_RUN_NONE
                       : (n == 2u) ? D_INTERNAL_DESC_GLR_RUN_MORE
                                   : D_INTERNAL_DESC_GLR_START;
            break;

        case D_DESC_ELEM_LIST:
            p->shape = (uint8_t)d_internal_desc_glr_list_shape(t, _production,
                                                               e);
            break;

        default:
            p->shape = D_INTERNAL_DESC_GLR_START;
            break;
    }

    p->said = (uint8_t)( (said > 0) ? said : 0 );

    return ( (p->shape == D_INTERNAL_DESC_GLR_START) || (said < 0) ) ? -1 : 0;
}

/*
d_internal_desc_glr_check
  Whether every production of the tables does something the hook knows, as
every production desc's frontend makes does. Finds S's and Q's starts.
D_DESC_OK or D_DESC_BAD_TEXT.
*/
static int
d_internal_desc_glr_check(
    struct dj_desc*       _session,
    struct dj_desc_glr*   _glr
)
{
    const struct dj_parsegen_tables*   t = _glr->tables;
    const struct dj_desc_grammar*      g = &_session->grammar;
    const char*                        s;
    const char*                        q;
    uint32_t                           p;
    uint32_t                           k;

    for (p = 0; p < t->production_count; ++p)
    {
        if (d_internal_desc_glr_shape(_session, _glr, p) != 0)
        {
            return D_DESC_BAD_TEXT;
        }
    }

    s = d_desc_symbol_text(_session, g->categories[g->sentence]);
    q = d_desc_symbol_text(_session, g->categories[g->question]);
    _glr->start[0] = D_INTERNAL_DESC_GLR_NONE;
    _glr->start[1] = D_INTERNAL_DESC_GLR_NONE;

    for (k = 0; k < t->start_count; ++k)
    {
        const char* name = d_parsegen_tables_symbol_name(t,
                                                         t->start_symbol[k]);

        if (strcmp(name, s) == 0)
        {
            _glr->start[0] = k;
        }
        else if (strcmp(name, q) == 0)
        {
            _glr->start[1] = k;
        }
    }

    return D_DESC_OK;
}

/*
d_internal_desc_glr_make
  The session's parser: its grammar's LALR(1) tables, and what each
production does. One whose tables could not be made says why in its status,
and is kept until the grammar changes. NULL when there is no memory for it.
*/
static struct dj_desc_glr*
d_internal_desc_glr_make(
    struct dj_desc* _session
)
{
    struct dj_desc_glr* glr;

    glr = (struct dj_desc_glr*)calloc(1u, sizeof(*glr));

    if (glr == NULL)
    {
        return NULL;
    }

    glr->digest     = d_desc_grammar_digest(_session);
    glr->status     = d_desc_lr_build(_session, D_DESC_LR_LALR, &glr->lr);
    glr->tables     = d_desc_lr_tables(glr->lr);

    if ( (glr->status != D_DESC_OK) || (glr->tables == NULL) )
    {
        glr->status = (glr->status != D_DESC_OK) ? glr->status
                                                 : D_DESC_BAD_TEXT;

        return glr;
    }

    glr->productions = (struct dj_internal_desc_glr_production*)calloc(
                           glr->tables->production_count + 1u,
                           sizeof(*glr->productions));
    glr->status      = (glr->productions != NULL)
                           ? d_internal_desc_glr_check(_session, glr)
                           : D_DESC_NO_MEMORY;

    return glr;
}

void
d_desc_glr_free(
    struct dj_desc_glr* _glr
)
{
    if (_glr == NULL)
    {
        return;
    }

    d_desc_lr_free(_glr->lr);
    free(_glr->productions);
    free(_glr);

    return;
}

void
d_desc_parsers_free(
    struct dj_desc* _session
)
{
    size_t i;

    for (i = 0; i < D_DESC_PARSERS; ++i)
    {
        d_desc_glr_free(_session->parsers[i]);
        _session->parsers[i] = NULL;
    }

    _session->glr = NULL;

    return;
}

// puts a kept parser first, the rest after it in the order they were
static void
d_internal_desc_glr_latest(
    struct dj_desc*        _session,
    size_t                 _at,
    struct dj_desc_glr*    _glr,
    uint64_t               _digest
)
{
    size_t i;

    for (i = _at; i > 0u; --i)
    {
        _session->parsers[i]        = _session->parsers[i - 1u];
        _session->parser_digests[i] = _session->parser_digests[i - 1u];
    }

    _session->parsers[0]        = _glr;
    _session->parser_digests[0] = _digest;
    _session->glr               = _glr;

    return;
}

/*
d_internal_desc_glr_ready
  The session's parser for its set of grammars as it stands: the one it read
with last, or one it keeps for the set's digest, or one made now. The
parsers it keeps (D_CFG_DESC_PARSERS) go by when each was last read with,
the latest first, and a new one takes the place of the one read with
longest ago; so a pack unloaded and loaded again, or a set read with
lately, costs no new tables (desc_pack.h). NULL when none can be made.
*/
static const struct dj_desc_glr*
d_internal_desc_glr_ready(
    struct dj_desc* _session
)
{
    const uint64_t        digest = d_desc_grammar_digest(_session);
    struct dj_desc_glr*   glr;
    size_t                i;

    if ( (_session->glr != NULL) && (_session->glr->digest == digest) )
    {
        return _session->glr;
    }

    for (i = 0; i < D_DESC_PARSERS; ++i)
    {
        if ( (_session->parsers[i] != NULL) &&
             (_session->parser_digests[i] == digest) )
        {
            d_internal_desc_glr_latest(_session, i, _session->parsers[i],
                                       digest);

            return _session->glr;
        }
    }

    glr = d_internal_desc_glr_make(_session);

    if (glr == NULL)
    {
        return NULL;
    }

    d_desc_glr_free(_session->parsers[D_DESC_PARSERS - 1u]);
    d_internal_desc_glr_latest(_session, D_DESC_PARSERS - 1u, glr, digest);

    return glr;
}


//==============================================================================
// 3.  PIECES, EACH MADE ONCE
//==============================================================================

static uint64_t
d_internal_desc_glr_mix(
    uint64_t   _hash,
    uint64_t   _value
)
{
    _hash ^= _value + 0x9E3779B97F4A7C15ull + (_hash << 6) + (_hash >> 2);

    return _hash * 0x100000001B3ull;
}

static uint64_t
d_internal_desc_glr_address(
    const void* _pointer
)
{
    uint64_t bits = 0;

    memcpy(&bits, &_pointer, sizeof(_pointer));

    return bits;
}

// a term's hash, alike for terms d_desc_term_equal finds equal: a number's
// by its kind alone, since equal numbers may be written apart
static uint64_t
d_internal_desc_glr_term_hash(
    const struct dj_desc_term* _term
)
{
    uint64_t   hash;
    size_t     i;

    if (_term == NULL)
    {
        return 0u;
    }

    hash = d_internal_desc_glr_mix((uint64_t)_term->kind, _term->flags);

    if (_term->kind == D_DESC_TERM_LIST)
    {
        hash = d_internal_desc_glr_mix(hash, _term->count);

        for (i = 0; i < _term->count; ++i)
        {
            hash = d_internal_desc_glr_mix(
                       hash, d_internal_desc_glr_term_hash(_term->items[i]));
        }
    }
    else if (_term->kind == D_DESC_TERM_NUMBER)
    {
        hash = d_internal_desc_glr_mix(hash, _term->number.ordinal);
    }
    else
    {
        hash = d_internal_desc_glr_mix(hash, _term->symbol);
    }

    return hash;
}

static uint64_t
d_internal_desc_glr_hash(
    const struct dj_internal_desc_glr_key* _key
)
{
    uint64_t   hash;
    size_t     i;

    if (_key->by_result)
    {
        hash = d_internal_desc_glr_mix(_key->lhs, _key->at);
        hash = d_internal_desc_glr_mix(hash, _key->result->end);
        hash = d_internal_desc_glr_mix(hash,
                                       (uint64_t)_key->result->features);

        return d_internal_desc_glr_mix(
                   hash, d_internal_desc_glr_term_hash(_key->result->term));
    }

    hash = d_internal_desc_glr_mix(_key->kind, _key->said);
    hash = d_internal_desc_glr_mix(hash, _key->at);
    hash = d_internal_desc_glr_mix(hash, _key->handle);
    hash = d_internal_desc_glr_mix(hash,
                                   d_internal_desc_glr_address(_key->result));

    for (i = 0; i < _key->kid_count; ++i)
    {
        hash = d_internal_desc_glr_mix(
                   hash, d_internal_desc_glr_address(_key->kids[i]));
    }

    return hash;
}

// whether a piece made is the one a key names
static int
d_internal_desc_glr_is(
    const struct dj_internal_desc_glr_kept*   _kept,
    const struct dj_internal_desc_glr_key*    _key
)
{
    const struct dj_desc_piece*   p = &_kept->piece->piece;
    const struct dj_desc_result*  r = p->result;
    size_t                        i;

    if ( (p->kind != _key->kind) || (p->at != _key->at) )
    {
        return 0;
    }

    if (_key->by_result)
    {
        return (_kept->lhs == _key->lhs) && (r != NULL) &&
               (r->end == _key->result->end) &&
               (r->features == _key->result->features) &&
               d_desc_term_equal(r->term, _key->result->term);
    }

    if ( (p->said != _key->said) || (r != _key->result) ||
         (p->kid_count != _key->kid_count) || (p->handle != _key->handle) )
    {
        return 0;
    }

    for (i = 0; i < _key->kid_count; ++i)
    {
        if (p->kids[i] != _key->kids[i])
        {
            return 0;
        }
    }

    return 1;
}

// a new piece in the scratch, its kids copied, its value its address
static struct dj_internal_desc_glr_piece*
d_internal_desc_glr_new(
    struct dj_internal_desc_glr_parse*       _parse,
    const struct dj_internal_desc_glr_key*   _key
)
{
    struct dj_internal_desc_glr_piece*   made;
    const struct dj_desc_piece**         kids = NULL;
    const struct dj_desc_piece*          address;

    made = (struct dj_internal_desc_glr_piece*)d_desc_arena_get(
               _parse->session->scratch, sizeof(*made));

    if ( (made != NULL) && (_key->kid_count != 0u) )
    {
        kids = (const struct dj_desc_piece**)d_desc_arena_get(
                   _parse->session->scratch,
                   sizeof(*kids) * _key->kid_count);

        if (kids != NULL)
        {
            memcpy(kids, _key->kids, sizeof(*kids) * _key->kid_count);
        }
    }

    if ( (made == NULL) || ( (_key->kid_count != 0u) && (kids == NULL) ) )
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
    address               = &made->piece;
    memcpy(&made->value, &address, sizeof(address));

    return made;
}

/*
d_internal_desc_glr_keep
  The piece a key names: the one made already, or a new one. While a reading
is made again (intern 0) every piece is new, so that it holds what that
derivation saw.
*/
static struct dj_internal_desc_glr_piece*
d_internal_desc_glr_keep(
    struct dj_internal_desc_glr_parse*       _parse,
    const struct dj_internal_desc_glr_key*   _key
)
{
    struct dj_internal_desc_glr_kept*   kept;
    uint64_t                            hash;
    size_t                              b;

    if (!_parse->intern)
    {
        return d_internal_desc_glr_new(_parse, _key);
    }

    hash = d_internal_desc_glr_hash(_key);
    b    = (size_t)(hash % D_INTERNAL_DESC_GLR_BUCKETS);

    for (kept = _parse->buckets[b]; kept != NULL; kept = kept->next)
    {
        if ( (kept->hash == hash) && d_internal_desc_glr_is(kept, _key) )
        {
            return kept->piece;
        }
    }

    kept = (struct dj_internal_desc_glr_kept*)d_desc_arena_get(
               _parse->session->scratch, sizeof(*kept));

    if (kept == NULL)
    {
        _parse->spent = 1;

        return NULL;
    }

    kept->piece = d_internal_desc_glr_new(_parse, _key);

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

// a key of parts
static struct dj_internal_desc_glr_key
d_internal_desc_glr_parts(
    unsigned                             _kind,
    unsigned                             _said,
    unsigned                             _at,
    const struct dj_desc_result*         _result,
    const struct dj_desc_piece* const*   _kids,
    size_t                               _count
)
{
    struct dj_internal_desc_glr_key key;

    memset(&key, 0, sizeof(key));
    key.kind      = (uint8_t)_kind;
    key.said      = (uint8_t)_said;
    key.at        = (uint16_t)_at;
    key.result    = _result;
    key.kids      = _kids;
    key.kid_count = (uint16_t)_count;

    return key;
}

// the piece of a rule's reading, made once by what it reads alike by; NULL
// for none (the reader would not read it so, or the scratch is spent)
static struct dj_internal_desc_glr_piece*
d_internal_desc_glr_reading(
    struct dj_internal_desc_glr_parse*   _parse,
    unsigned                             _kind,
    uint32_t                             _lhs,
    unsigned                             _at,
    const struct dj_desc_result*         _result
)
{
    struct dj_internal_desc_glr_key key;

    if (_result == NULL)
    {
        _parse->spent = _parse->spent || _parse->chart->spent;

        return NULL;
    }

    key           = d_internal_desc_glr_parts(_kind, 0u, _at, _result, NULL,
                                              0u);
    key.lhs       = _lhs;
    key.by_result = 1u;

    return d_internal_desc_glr_keep(_parse, &key);
}

// the first token of pieces read in turn; NOWHERE when they read none
static unsigned
d_internal_desc_glr_first(
    const struct dj_desc_piece* const*   _kids,
    size_t                               _count
)
{
    size_t i;

    for (i = 0; i < _count; ++i)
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

// a run's, a list's or a join's reading, by its production's part
static struct dj_internal_desc_glr_piece*
d_internal_desc_glr_items(
    struct dj_internal_desc_glr_parse*   _parse,
    unsigned                             _shape,
    uint32_t                             _production,
    const struct dj_desc_piece* const*   _kids,
    unsigned*                            _cost
)
{
    const struct dj_parsegen_tables*   t = _parse->glr->tables;
    const uint32_t                     lhs = t->production_lhs[_production];
    const struct dj_desc_elem*         e;
    const struct dj_desc_result*       r = NULL;
    unsigned                           at = _kids[0]->at;
    unsigned                           kind = D_DESC_PIECE_RESULT;

    e = d_desc_lr_piece_elem(_parse->glr->lr,
                             t->production_handle[_production]);

    switch (_shape)
    {
        case D_INTERNAL_DESC_GLR_RUN_MORE:
            kind = D_DESC_PIECE_RUN;
            at   = (at != D_DESC_PIECE_NOWHERE) ? at : _kids[1]->at;
            r    = (_kids[1]->result == NULL)
                       ? NULL
                       : d_desc_read_run(_parse->session, _parse->chart, at,
                                         _kids[0]->result, _kids[1]->result);
            break;

        case D_INTERNAL_DESC_GLR_LIST_ONE:
        case D_INTERNAL_DESC_GLR_LIST_FULL:
            r = (_kids[0]->result == NULL)
                    ? NULL
                    : d_desc_read_list(
                          _parse->session, _parse->chart, e, at,
                          _kids[0]->result,
                          (_shape == D_INTERNAL_DESC_GLR_LIST_FULL)
                              ? _kids[1] : NULL, _cost);
            break;

        case D_INTERNAL_DESC_GLR_JOIN_FIRST:
        case D_INTERNAL_DESC_GLR_JOIN_MORE:
            r = ( (_kids[0]->result == NULL) || (_kids[2]->result == NULL) )
                    ? NULL
                    : d_desc_read_join(
                          _parse->session, _parse->chart, at,
                          (_shape == D_INTERNAL_DESC_GLR_JOIN_MORE)
                              ? _kids[0]->result : NULL,
                          _kids[0]->result, _kids[2]->result);
            break;

        default:
            break;
    }

    return d_internal_desc_glr_reading(_parse, kind, lhs, at, r);
}

// a construction that read no words: its piece, once it reads at all
static struct dj_internal_desc_glr_piece*
d_internal_desc_glr_empty(
    struct dj_internal_desc_glr_parse*   _parse,
    uint32_t                             _production,
    const struct dj_desc_piece* const*   _kids,
    size_t                               _count,
    unsigned*                            _cost
)
{
    const struct dj_parsegen_tables*   t = _parse->glr->tables;
    struct dj_internal_desc_glr_key    key;
    const uint32_t                     handle =
        t->production_handle[_production];

    if ( (handle > 0xFFFFu) ||
         (d_desc_read_construction(
              _parse->session, _parse->chart,
              &_parse->session->grammar.constructions[handle], 0u, _kids,
              _count, _cost) == NULL) )
    {
        _parse->spent = _parse->spent || _parse->chart->spent;

        return NULL;
    }

    key        = d_internal_desc_glr_parts(D_DESC_PIECE_EMPTY, 0u,
                                           D_DESC_PIECE_NOWHERE, NULL, _kids,
                                           _count);
    key.handle = (uint16_t)handle;

    return d_internal_desc_glr_keep(_parse, &key);
}

// a construction's reading: the reader's, from its pieces
static struct dj_internal_desc_glr_piece*
d_internal_desc_glr_construction(
    struct dj_internal_desc_glr_parse*   _parse,
    uint32_t                             _production,
    const struct dj_desc_piece* const*   _kids,
    size_t                               _count,
    unsigned*                            _cost
)
{
    const struct dj_parsegen_tables*     t = _parse->glr->tables;
    const struct dj_desc_construction*   x;
    const struct dj_desc_result*         r;
    unsigned                             at;

    x  = &_parse->session->grammar.constructions[
             t->production_handle[_production]];
    at = d_internal_desc_glr_first(_kids, _count);

    // a construction that read no words has no token to stand at: a piece
    // with no place, read where it is used (d_desc_read_empty); here it is
    // read at the sentence's first token only to see that it reads, and for
    // its cost, which is no matter of where
    if (at == D_DESC_PIECE_NOWHERE)
    {
        return d_internal_desc_glr_empty(_parse, _production, _kids, _count,
                                         _cost);
    }

    r = d_desc_read_construction(_parse->session, _parse->chart, x, at,
                                 _kids, _count, _cost);

    return d_internal_desc_glr_reading(_parse, D_DESC_PIECE_RESULT,
                                       t->production_lhs[_production], at,
                                       r);
}

/*
d_internal_desc_glr_apply
  What a production reads from its pieces, and what it adds to their cost:
a construction's, a run's, a list's and a join's readings, as the reader
reads them; an optional's, a choice's, an agreement's and a list tail's
parts, for the reading they are in to read. NULL when it is not read so.
*/
static struct dj_internal_desc_glr_piece*
d_internal_desc_glr_apply(
    struct dj_internal_desc_glr_parse*   _parse,
    uint32_t                             _production,
    const struct dj_desc_piece* const*   _kids,
    size_t                               _count,
    unsigned*                            _cost
)
{
    const struct dj_internal_desc_glr_production* p =
        &_parse->glr->productions[_production];
    struct dj_internal_desc_glr_key key;

    *_cost = 0;

    switch (p->shape)
    {
        case D_INTERNAL_DESC_GLR_CONSTRUCTION:
            return d_internal_desc_glr_construction(_parse, _production,
                                                    _kids, _count, _cost);

        case D_INTERNAL_DESC_GLR_OPT_OUT:
        case D_INTERNAL_DESC_GLR_OPT_SAID:
        case D_INTERNAL_DESC_GLR_ALT:
            key = d_internal_desc_glr_parts(
                      (p->shape == D_INTERNAL_DESC_GLR_ALT)
                          ? D_DESC_PIECE_ALT : D_DESC_PIECE_OPT,
                      (p->shape == D_INTERNAL_DESC_GLR_OPT_SAID) ? 1u
                                                                 : p->said,
                      d_internal_desc_glr_first(_kids, _count), NULL, _kids,
                      _count);
            break;

        case D_INTERNAL_DESC_GLR_AGREE:
            key = d_internal_desc_glr_parts(D_DESC_PIECE_AGREE, p->said,
                                            _kids[0]->at, NULL, NULL, 0u);
            break;

        case D_INTERNAL_DESC_GLR_RUN_NONE:
            key = d_internal_desc_glr_parts(D_DESC_PIECE_RUN, 0u,
                                            D_DESC_PIECE_NOWHERE, NULL, NULL,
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

            if (key.result == NULL)
            {
                return NULL;
            }

            break;

        default:
            return d_internal_desc_glr_items(_parse, p->shape, _production,
                                             _kids, _cost);
    }

    return d_internal_desc_glr_keep(_parse, &key);
}

// the piece a node's value names
static const struct dj_desc_piece*
d_internal_desc_glr_piece_of(
    const void* _value
)
{
    const struct dj_desc_piece* piece = NULL;

    if (_value != NULL)
    {
        memcpy(&piece, _value, sizeof(piece));
    }

    return piece;
}

/*
d_internal_desc_glr_reduce
  The parser's reduce hook: the production's pieces, from its children's
values, read as the reader reads them; the new node's value is the piece
made, its cost what the reading adds. 0 rejects the reduction.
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
    const struct dj_desc_piece*          kids[D_INTERNAL_DESC_GLR_KIDS];
    struct dj_internal_desc_glr_piece*   made;
    unsigned                             cost;
    uint32_t                             i;

    (void)_handle;
    (void)_start;
    (void)_end;

    if ( parse->spent || (_count > D_INTERNAL_DESC_GLR_KIDS) )
    {
        return 0;
    }

    for (i = 0; i < _count; ++i)
    {
        kids[i] = d_internal_desc_glr_piece_of(_children[i]);

        if (kids[i] == NULL)
        {
            return 0;
        }
    }

    made = d_internal_desc_glr_apply(parse, _production, kids, _count, &cost);

    if (made == NULL)
    {
        return 0;
    }

    memcpy(_value, &made->value, sizeof(made->value));
    *_cost = cost;

    return 1;
}


//==============================================================================
// 5.  THE LATTICE
//==============================================================================

struct dj_internal_desc_glr_edges
{
    struct dj_parsegen_edge*   edges;
    uint32_t                   count;
    uint32_t                   capacity;
};

// one edge more, the array grown in the scratch when full; -1 when spent
static int
d_internal_desc_glr_edge(
    struct dj_internal_desc_glr_parse*   _parse,
    struct dj_internal_desc_glr_edges*   _out,
    size_t                               _from,
    size_t                               _to,
    uint32_t                             _terminal,
    unsigned                             _cost,
    const struct dj_internal_desc_glr_piece* _piece
)
{
    struct dj_parsegen_edge*   grown;
    struct dj_parsegen_edge*   e;

    if (_out->count == _out->capacity)
    {
        grown = (struct dj_parsegen_edge*)d_desc_arena_get(
                    _parse->session->scratch,
                    sizeof(*grown) * _out->capacity * 2u);

        if (grown == NULL)
        {
            _parse->spent = 1;

            return -1;
        }

        memcpy(grown, _out->edges, sizeof(*grown) * _out->count);
        _out->edges     = grown;
        _out->capacity *= 2u;
    }

    e           = &_out->edges[_out->count++];
    e->from     = (uint32_t)_from;
    e->to       = (uint32_t)_to;
    e->terminal = _terminal;
    e->cost     = _cost;
    e->payload  = NULL;
    e->value    = (_piece != NULL) ? (const void*)&_piece->value : NULL;

    return 0;
}

// the piece of a token read as a word or a mark, made once
static const struct dj_internal_desc_glr_piece*
d_internal_desc_glr_word(
    struct dj_internal_desc_glr_parse*   _parse,
    size_t                               _at
)
{
    struct dj_internal_desc_glr_key key;

    if (_parse->words[_at] == NULL)
    {
        key = d_internal_desc_glr_parts(D_DESC_PIECE_WORD, 0u,
                                        (unsigned)_at, NULL, NULL, 0u);
        _parse->words[_at] = d_internal_desc_glr_new(_parse, &key);
    }

    return _parse->words[_at];
}

// the edges of a slot's or a lemma's terminal at a token: one a reading
static int
d_internal_desc_glr_reads(
    struct dj_internal_desc_glr_parse*   _parse,
    struct dj_internal_desc_glr_edges*   _out,
    const struct dj_desc_elem*           _e,
    uint32_t                             _terminal,
    size_t                               _at
)
{
    struct dj_internal_desc_glr_piece*   made;
    struct dj_internal_desc_glr_key      key;
    const struct dj_desc_result*         r;
    struct dj_desc_piece                 lemmas[16];
    size_t                               n;
    size_t                               k;

    if (_e->type == D_DESC_ELEM_SLOT)
    {
        for (r = d_desc_read_slot(_parse->session, _parse->chart, _e, _at);
             r != NULL; r = r->next)
        {
            key  = d_internal_desc_glr_parts(D_DESC_PIECE_RESULT, 0u,
                                             (unsigned)_at, r, NULL, 0u);
            made = d_internal_desc_glr_new(_parse, &key);

            if ( (made == NULL) ||
                 (d_internal_desc_glr_edge(_parse, _out, _at, r->end,
                                           _terminal, r->penalty, made) !=
                  0) )
            {
                return -1;
            }
        }

        return _parse->chart->spent ? -1 : 0;
    }

    n = d_desc_read_lemma(_parse->session, _parse->chart, _e, _at, lemmas,
                          sizeof(lemmas) / sizeof(lemmas[0]));

    for (k = 0; k < n; ++k)
    {
        key  = d_internal_desc_glr_parts(D_DESC_PIECE_LEMMA, 0u,
                                         (unsigned)_at, NULL, NULL, 0u);
        made = d_internal_desc_glr_new(_parse, &key);

        if (made == NULL)
        {
            return -1;
        }

        made->piece.entry = lemmas[k].entry;
        made->piece.form  = lemmas[k].form;
        made->piece.have  = lemmas[k].have;
        made->piece.words = lemmas[k].words;

        if (d_internal_desc_glr_edge(_parse, _out, _at,
                                     _at + lemmas[k].words, _terminal, 0u,
                                     made) != 0)
        {
            return -1;
        }
    }

    return 0;
}

// whether a token is a word of one token the lexicon has as a filler
static int
d_internal_desc_glr_filler(
    struct dj_internal_desc_glr_parse*   _parse,
    size_t                               _at
)
{
    const struct dj_desc_spot*   spot;
    size_t                       n;

    spot = d_desc_spot(_parse->session, _parse->chart, _at);

    for (n = 0; n < spot->count; ++n)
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

/*
d_internal_desc_glr_lattice
  The sentence's lattice: at each token, an edge for each terminal that reads
it - a word or a mark by its symbol, the article by "a" or "an", a slot by
what the reader reads there, which may span tokens and cost (a word no
lexicon has, 1), a lemma by its words - and a skip over a filler of one
word, costing 1 (DS6 A). -1 when the scratch is spent.
*/
static int
d_internal_desc_glr_lattice(
    struct dj_internal_desc_glr_parse*   _parse,
    struct dj_internal_desc_glr_edges*   _out
)
{
    const struct dj_parsegen_tables*           t = _parse->glr->tables;
    const struct dj_desc_token*                token;
    const struct dj_desc_elem*                 e;
    const struct dj_internal_desc_glr_piece*   word;
    size_t                                     i;
    uint32_t                                   k;
    int                                        bad = 0;

    for (i = 0; (i < _parse->chart->count) && !bad; ++i)
    {
        token = &_parse->chart->tokens[i];

        for (k = 1; (k < t->terminal_count) && !bad; ++k)
        {
            e = d_desc_lr_terminal_elem(_parse->glr->lr, k);

            if ( (e == NULL) ||
                 ( (e->type == D_DESC_ELEM_LIT) &&
                   (token->symbol != e->symbol) ) ||
                 ( (e->type == D_DESC_ELEM_ART) &&
                   (strcmp(token->text, "a") != 0) &&
                   (strcmp(token->text, "an") != 0) ) )
            {
                continue;
            }

            if ( (e->type == D_DESC_ELEM_LIT) ||
                 (e->type == D_DESC_ELEM_ART) )
            {
                word = d_internal_desc_glr_word(_parse, i);
                bad  = (word == NULL) ||
                       (d_internal_desc_glr_edge(_parse, _out, i, i + 1u, k,
                                                 0u, word) != 0);
            }
            else
            {
                bad = (d_internal_desc_glr_reads(_parse, _out, e, k, i) != 0);
            }
        }

        if ( !bad && d_internal_desc_glr_filler(_parse, i) )
        {
            bad = (d_internal_desc_glr_edge(_parse, _out, i, i + 1u,
                                            D_PARSEGEN_SKIP, 1u, NULL) != 0);
        }
    }

    return bad ? -1 : 0;
}


//==============================================================================
// 6.  THE CHART READER'S ORDER
//==============================================================================

// the order the chart reader finds what a node reads in (desc_read.c): each
// node's first family as the chart reader would find it, NONE until known
struct dj_internal_desc_glr_order
{
    const struct dj_desc_glr*          glr;
    const struct dj_parsegen_forest*   forest;
    struct dj_desc*                    session;
    uint32_t*                          first;
};

static uint32_t d_internal_desc_glr_first_family(
    struct dj_internal_desc_glr_order* _order, uint32_t _node);

// a family's part, by its production
static const struct dj_internal_desc_glr_production*
d_internal_desc_glr_part(
    const struct dj_internal_desc_glr_order*   _order,
    uint32_t                                   _family
)
{
    return &_order->glr->productions[
                _order->forest->families[_family].production];
}

// whether a family is a list's or a join's
static int
d_internal_desc_glr_is_list(
    unsigned _shape
)
{
    return (_shape == D_INTERNAL_DESC_GLR_LIST_ONE) ||
           (_shape == D_INTERNAL_DESC_GLR_LIST_FULL) ||
           (_shape == D_INTERNAL_DESC_GLR_JOIN_FIRST) ||
           (_shape == D_INTERNAL_DESC_GLR_JOIN_MORE);
}

/*
d_internal_desc_glr_place
  A family's place among its node's, as the chart reader tries them: a
construction by its number in the grammar; [x] left out, then said; a
choice's alternatives and an agreement's forms in turn; a run of none, then
of more; a list tail's steps as d_internal_desc_list takes them.
*/
static uint32_t
d_internal_desc_glr_place(
    const struct dj_internal_desc_glr_order*   _order,
    uint32_t                                   _family
)
{
    const struct dj_internal_desc_glr_production* p =
        d_internal_desc_glr_part(_order, _family);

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

// one item more of a list laid flat; -1 when there is no room
static int
d_internal_desc_glr_lay(
    uint32_t*   _items,
    uint8_t*    _steps,
    size_t      _capacity,
    size_t*     _n,
    unsigned    _step,
    uint32_t    _item
)
{
    if (*_n >= _capacity)
    {
        return -1;
    }

    _steps[*_n]   = (uint8_t)_step;
    _items[*_n]   = _item;
    ++*_n;

    return 0;
}

/*
d_internal_desc_glr_flat
  A list's or a join's family laid flat: its items' nodes, and the step
before each but the first (0 its conjunction, 1 a separator and the
conjunction, 2 a separator, a join's every one). A tail has one family; a
join's left part, its first. -1 when there is no room.
*/
static int
d_internal_desc_glr_flat(
    struct dj_internal_desc_glr_order*   _order,
    uint32_t                             _family,
    uint32_t*                            _items,
    uint8_t*                             _steps,
    size_t                               _capacity,
    size_t*                              _n
)
{
    const struct dj_parsegen_forest*   f = _order->forest;
    uint32_t                           at = _family;
    uint32_t                           tail;
    unsigned                           step;
    size_t                             i;
    int                                bad = 0;

    *_n = 0;

    // a join's items, right to left, then turned round
    while ( !bad && (d_internal_desc_glr_part(_order, at)->shape ==
                     D_INTERNAL_DESC_GLR_JOIN_MORE) )
    {
        bad = d_internal_desc_glr_lay(_items, _steps, _capacity, _n, 2u,
                                      d_parsegen_forest_child(f, at, 2u));
        at  = d_internal_desc_glr_first_family(
                  _order, d_parsegen_forest_child(f, at, 0u));
    }

    if ( !bad && (d_internal_desc_glr_part(_order, at)->shape ==
                  D_INTERNAL_DESC_GLR_JOIN_FIRST) )
    {
        bad = d_internal_desc_glr_lay(_items, _steps, _capacity, _n, 2u,
                                      d_parsegen_forest_child(f, at, 2u));
    }

    if (!bad)
    {
        bad = d_internal_desc_glr_lay(_items, _steps, _capacity, _n, 0u,
                                      d_parsegen_forest_child(f, at, 0u));
    }

    for (i = 0; !bad && (i < *_n / 2u); ++i)
    {
        tail                 = _items[i];
        step                 = _steps[i];
        _items[i]            = _items[*_n - 1u - i];
        _steps[i]            = _steps[*_n - 1u - i];
        _items[*_n - 1u - i] = tail;
        _steps[*_n - 1u - i] = (uint8_t)step;
    }

    if (d_internal_desc_glr_part(_order, _family)->shape !=
        D_INTERNAL_DESC_GLR_LIST_FULL)
    {
        return bad ? -1 : 0;
    }

    // a list's tail: w X; a separator, w X; or a separator, X and more
    for (at = d_parsegen_forest_child(f, _family, 1u); !bad; )
    {
        tail = d_internal_desc_glr_first_family(_order, at);
        step = (unsigned)(d_internal_desc_glr_part(_order, tail)->shape -
                          D_INTERNAL_DESC_GLR_TAIL_END);
        bad  = d_internal_desc_glr_lay(_items, _steps, _capacity, _n, step,
                                       d_parsegen_forest_child(
                                           f, tail, (step == 1u) ? 2u : 1u));

        if (step != 2u)
        {
            break;
        }

        at = d_parsegen_forest_child(f, tail, 2u);
    }

    return bad ? -1 : 0;
}

static int d_internal_desc_glr_node_order(
    struct dj_internal_desc_glr_order* _order, uint32_t _a, uint32_t _b);

/*
d_internal_desc_glr_list_order
  Two lists in the chart reader's order (d_internal_desc_list): a round
reads lists of up to two items, then each round one item more, so the
fewer items first, those of one or two items as one round; then by their
items in turn - a list's last step and item last - and of one first item,
the list of it alone before the lists of two.
*/
static int
d_internal_desc_glr_list_order(
    struct dj_internal_desc_glr_order*   _order,
    uint32_t                             _a,
    uint32_t                             _b
)
{
    const size_t   capacity = _order->forest->lattice->positions + 1u;
    uint32_t*      items[2];
    uint8_t*       steps[2];
    size_t         n[2];
    size_t         round[2];
    size_t         k;
    int            c;

    for (k = 0; k < 2u; ++k)
    {
        items[k] = (uint32_t*)d_desc_arena_get(_order->session->scratch,
                                               sizeof(uint32_t) * capacity);
        steps[k] = (uint8_t*)d_desc_arena_get(_order->session->scratch,
                                              capacity);

        if ( (items[k] == NULL) || (steps[k] == NULL) ||
             (d_internal_desc_glr_flat(_order, (k == 0u) ? _a : _b, items[k],
                                       steps[k], capacity, &n[k]) != 0) )
        {
            return 0;
        }

        round[k] = (n[k] <= 2u) ? 0u : n[k] - 2u;
    }

    if (round[0] != round[1])
    {
        return (round[0] < round[1]) ? -1 : 1;
    }

    for (k = 0; (k == 0u) || ( (k + 1u < n[0]) && (k + 1u < n[1]) ); ++k)
    {
        if ((c = d_internal_desc_glr_node_order(_order, items[0][k],
                                                items[1][k])) != 0)
        {
            return c;
        }
    }

    // of one round, a list of one first item alone, then one of two
    if ( (n[0] != n[1]) || (n[0] == 1u) )
    {
        return (n[0] < n[1]) ? -1 : (n[0] > n[1]) ? 1 : 0;
    }

    if (steps[0][n[0] - 1u] != steps[1][n[1] - 1u])
    {
        return (steps[0][n[0] - 1u] < steps[1][n[1] - 1u]) ? -1 : 1;
    }

    return d_internal_desc_glr_node_order(_order, items[0][n[0] - 1u],
                                          items[1][n[1] - 1u]);
}

// two families of a node in the chart reader's order: by their places, then
// by their children's, in turn
static int
d_internal_desc_glr_family_order(
    struct dj_internal_desc_glr_order*   _order,
    uint32_t                             _a,
    uint32_t                             _b
)
{
    const struct dj_parsegen_forest*   f = _order->forest;
    uint32_t                           pa;
    uint32_t                           pb;
    uint32_t                           i;
    int                                c;

    if (_a == _b)
    {
        return 0;
    }

    if ( d_internal_desc_glr_is_list(d_internal_desc_glr_part(_order,
                                                              _a)->shape) &&
         d_internal_desc_glr_is_list(d_internal_desc_glr_part(_order,
                                                              _b)->shape) )
    {
        return d_internal_desc_glr_list_order(_order, _a, _b);
    }

    pa = d_internal_desc_glr_place(_order, _a);
    pb = d_internal_desc_glr_place(_order, _b);

    if (pa != pb)
    {
        return (pa < pb) ? -1 : 1;
    }

    for (i = 0; (i < f->families[_a].child_count) &&
                (i < f->families[_b].child_count); ++i)
    {
        c = d_internal_desc_glr_node_order(
                _order, d_parsegen_forest_child(f, _a, i),
                d_parsegen_forest_child(f, _b, i));

        if (c != 0)
        {
            return c;
        }
    }

    return 0;
}

// a node's first family, as the chart reader would find it
static uint32_t
d_internal_desc_glr_first_family(
    struct dj_internal_desc_glr_order*   _order,
    uint32_t                             _node
)
{
    const struct dj_parsegen_forest_node*   n = &_order->forest->nodes[_node];
    uint32_t                                best = D_INTERNAL_DESC_GLR_NONE;
    uint32_t                                f;

    if (_order->first[_node] != D_INTERNAL_DESC_GLR_NONE)
    {
        return _order->first[_node];
    }

    for (f = n->first_family; f < n->first_family + n->family_count; ++f)
    {
        if ( (best == D_INTERNAL_DESC_GLR_NONE) ||
             (d_internal_desc_glr_family_order(_order, f, best) < 0) )
        {
            best = f;
        }
    }

    _order->first[_node] = best;

    return best;
}

// two nodes of one symbol from one token in the chart reader's order: two
// leaves as the reader read them there, others by their first families
static int
d_internal_desc_glr_node_order(
    struct dj_internal_desc_glr_order*   _order,
    uint32_t                             _a,
    uint32_t                             _b
)
{
    const struct dj_parsegen_forest_node*   a = &_order->forest->nodes[_a];
    const struct dj_parsegen_forest_node*   b = &_order->forest->nodes[_b];

    if (_a == _b)
    {
        return 0;
    }

    if ( (a->flags & D_PARSEGEN_FOREST_LEAF) ||
         (b->flags & D_PARSEGEN_FOREST_LEAF) )
    {
        return (a->edge < b->edge) ? -1 : (a->edge > b->edge) ? 1 : 0;
    }

    return d_internal_desc_glr_family_order(
               _order, d_internal_desc_glr_first_family(_order, _a),
               d_internal_desc_glr_first_family(_order, _b));
}

// two derivations of a node in the chart reader's order: by their families,
// then by their children's derivations, in turn
static int
d_internal_desc_glr_derivation_order(
    struct dj_internal_desc_glr_order*   _order,
    struct dj_parsegen_kbest*            _kbest,
    uint32_t                             _node,
    uint32_t                             _a,
    uint32_t                             _b
)
{
    const struct dj_parsegen_forest*   f = _order->forest;
    uint32_t                           fa;
    uint32_t                           fb;
    uint32_t                           i;
    int                                c = 0;

    if ( (_a == _b) || (f->nodes[_node].flags &
                        (D_PARSEGEN_FOREST_LEAF | D_PARSEGEN_FOREST_EMPTY)) )
    {
        return 0;
    }

    fa = d_parsegen_kbest_family(_kbest, _node, _a);
    fb = d_parsegen_kbest_family(_kbest, _node, _b);

    if ( (fa == D_PARSEGEN_LR_NONE) || (fb == D_PARSEGEN_LR_NONE) )
    {
        return 0;
    }

    if (fa != fb)
    {
        return d_internal_desc_glr_family_order(_order, fa, fb);
    }

    for (i = 0; (c == 0) && (i < f->families[fa].child_count); ++i)
    {
        c = d_internal_desc_glr_derivation_order(
                _order, _kbest, d_parsegen_forest_child(f, fa, i),
                d_parsegen_kbest_child(_kbest, _node, _a, i),
                d_parsegen_kbest_child(_kbest, _node, _b, i));
    }

    return c;
}


//==============================================================================
// 7.  READINGS
//==============================================================================

// the fillers a derivation left out: how many, and up to _capacity of their
// tokens in turn
struct dj_internal_desc_glr_skips
{
    unsigned   count;
    uint16_t   at[D_INTERNAL_DESC_GLR_SKIPPED];
};

static void
d_internal_desc_glr_note(
    struct dj_internal_desc_glr_skips*   _skips,
    size_t                               _from,
    size_t                               _to
)
{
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

// the tokens a derivation's leaves left out before them
static void
d_internal_desc_glr_skipped(
    struct dj_parsegen_kbest*            _kbest,
    uint32_t                             _node,
    uint32_t                             _rank,
    struct dj_internal_desc_glr_skips*   _skips
)
{
    const struct dj_parsegen_forest*        f = _kbest->forest;
    const struct dj_parsegen_forest_node*   n = &f->nodes[_node];
    uint32_t                                family;
    uint32_t                                i;

    if (n->flags & D_PARSEGEN_FOREST_EMPTY)
    {
        return;
    }

    if (n->flags & D_PARSEGEN_FOREST_LEAF)
    {
        d_internal_desc_glr_note(_skips, n->start,
                                 f->lattice->edges[n->edge].from);

        return;
    }

    family = d_parsegen_kbest_family(_kbest, _node, _rank);

    for (i = 0; (family != D_PARSEGEN_LR_NONE) &&
                (i < f->families[family].child_count); ++i)
    {
        d_internal_desc_glr_skipped(
            _kbest, d_parsegen_forest_child(f, family, i),
            d_parsegen_kbest_child(_kbest, _node, _rank, i), _skips);
    }

    return;
}

/*
d_internal_desc_glr_again
  A derivation's reading made again, apart from what the forest packed with
it, so that its trace and evidence are its own: each leaf's piece, and each
reduction applied again to its children's. The node's own piece if it
cannot be.
*/
static const struct dj_desc_piece*
d_internal_desc_glr_again(
    struct dj_internal_desc_glr_parse*   _parse,
    struct dj_parsegen_kbest*            _kbest,
    uint32_t                             _node,
    uint32_t                             _rank
)
{
    const struct dj_parsegen_forest*     f = _kbest->forest;
    const struct dj_desc_piece**         kids;
    struct dj_internal_desc_glr_piece*   made;
    uint32_t                             family;
    uint32_t                             count;
    uint32_t                             i;
    unsigned                             cost;

    family = (f->nodes[_node].flags &
              (D_PARSEGEN_FOREST_LEAF | D_PARSEGEN_FOREST_EMPTY))
                 ? D_PARSEGEN_LR_NONE
                 : d_parsegen_kbest_family(_kbest, _node, _rank);

    if (family == D_PARSEGEN_LR_NONE)
    {
        return d_internal_desc_glr_piece_of(
                   d_parsegen_forest_value(f, _node));
    }

    count = f->families[family].child_count;
    kids  = (const struct dj_desc_piece**)d_desc_arena_get(
                _parse->session->scratch, sizeof(*kids) * (count + 1u));

    for (i = 0; (kids != NULL) && (i < count); ++i)
    {
        kids[i] = d_internal_desc_glr_again(
                      _parse, _kbest, d_parsegen_forest_child(f, family, i),
                      d_parsegen_kbest_child(_kbest, _node, _rank, i));
    }

    made = (kids != NULL)
               ? d_internal_desc_glr_apply(_parse,
                                           f->families[family].production,
                                           kids, count, &cost)
               : NULL;

    return (made != NULL) ? &made->piece
                          : d_internal_desc_glr_piece_of(
                                d_parsegen_forest_value(f, _node));
}

// one reading of a start: its node, the derivation chosen, and its cost
struct dj_internal_desc_glr_reading
{
    uint32_t                            node;
    uint32_t                            rank;
    uint64_t                            cost;
    struct dj_internal_desc_glr_skips   skips;
};

/*
d_internal_desc_glr_choose
  Of a top family's reading, the derivation at its best cost that leaves out
fewest fillers, then the first as the chart reader finds them (of the first
D_INTERNAL_DESC_GLR_TIED), with the fillers the family leaves out after
it. 0, or -1 when it has none.
*/
static int
d_internal_desc_glr_choose(
    struct dj_internal_desc_glr_order*     _order,
    struct dj_parsegen_kbest*              _kbest,
    uint32_t                               _family,
    struct dj_internal_desc_glr_reading*   _out
)
{
    const struct dj_parsegen_forest*    f = _kbest->forest;
    struct dj_internal_desc_glr_skips   skips;
    uint64_t                            best;
    uint64_t                            cost;
    uint32_t                            rank;

    memset(_out, 0, sizeof(*_out));
    _out->node = d_parsegen_forest_child(f, _family, 0u);

    if ( (_out->node == D_PARSEGEN_LR_NONE) ||
         (d_parsegen_kbest_get(_kbest, _out->node, 0u, &best) != 1) )
    {
        return -1;
    }

    for (rank = 0; (rank < D_INTERNAL_DESC_GLR_TIED) &&
                   (d_parsegen_kbest_get(_kbest, _out->node, rank, &cost) ==
                    1) && (cost == best); ++rank)
    {
        memset(&skips, 0, sizeof(skips));
        d_internal_desc_glr_skipped(_kbest, _out->node, rank, &skips);

        if ( (rank == 0u) || (skips.count < _out->skips.count) ||
             ( (skips.count == _out->skips.count) &&
               (d_internal_desc_glr_derivation_order(_order, _kbest,
                                                     _out->node, rank,
                                                     _out->rank) < 0) ) )
        {
            _out->skips = skips;
            _out->rank  = rank;
        }
    }

    d_internal_desc_glr_note(&_out->skips, f->nodes[_out->node].end,
                             f->lattice->positions - 1u);
    _out->cost = best + f->families[_family].cost;

    return 0;
}

// the words a reading left out, as the report's ignored says them; NULL for
// none, or when the scratch is spent
static const char*
d_internal_desc_glr_words(
    struct dj_internal_desc_glr_parse*          _parse,
    const struct dj_internal_desc_glr_skips*    _skips
)
{
    char*      text;
    size_t     at = 0;
    unsigned   i;

    if (_skips->count == 0u)
    {
        return NULL;
    }

    text = (char*)d_desc_arena_get(_parse->session->scratch, 128u);

    for (i = 0; (text != NULL) && (i < _skips->count) &&
                (i < D_INTERNAL_DESC_GLR_SKIPPED) && (at < 127u); ++i)
    {
        at += (size_t)snprintf(text + at, 128u - at, "%s'%s'",
                               (at != 0u) ? ", " : "",
                               _parse->chart->tokens[_skips->at[i]].text);
    }

    return text;
}

// readings in order: by cost, then as the chart reader finds them
static int
d_internal_desc_glr_before(
    struct dj_internal_desc_glr_order*           _order,
    const struct dj_internal_desc_glr_reading*   _a,
    const struct dj_internal_desc_glr_reading*   _b
)
{
    if (_a->cost != _b->cost)
    {
        return (_a->cost < _b->cost);
    }

    return (d_internal_desc_glr_node_order(_order, _a->node, _b->node) < 0);
}

/*
d_internal_desc_glr_result
  A reading's result, made again from its derivation: its penalty its cost
without the fillers it left out, and those fillers. NULL when the scratch is
spent.
*/
static struct dj_desc_result*
d_internal_desc_glr_result(
    struct dj_internal_desc_glr_parse*            _parse,
    struct dj_parsegen_kbest*                     _kbest,
    const struct dj_internal_desc_glr_reading*    _reading
)
{
    const struct dj_desc_piece*    piece;
    const struct dj_desc_result*   read;
    struct dj_desc_result*         copy;

    _parse->intern = 0;
    piece          = d_internal_desc_glr_again(_parse, _kbest, _reading->node,
                                               _reading->rank);
    _parse->intern = 1;
    copy           = (struct dj_desc_result*)d_desc_arena_get(
                         _parse->session->scratch, sizeof(*copy));

    // a sentence that read no words at all is read where it begins
    read = (piece == NULL) ? NULL
           : (piece->kind == D_DESC_PIECE_EMPTY)
               ? d_desc_read_empty(_parse->session, _parse->chart, piece, 0u)
               : piece->result;

    if ( (copy == NULL) || (read == NULL) )
    {
        return NULL;
    }

    *copy         = *read;
    copy->next    = NULL;
    copy->ignored = (uint8_t)( (_reading->skips.count < 255u)
                                   ? _reading->skips.count : 255u );
    copy->penalty = (uint16_t)(_reading->cost - _reading->skips.count);
    copy->skipped = d_internal_desc_glr_words(_parse, &_reading->skips);

    return copy;
}

/*
d_internal_desc_glr_readings
  The readings of the start a sentence is read as first - else the other's -
each family of the forest's top for it, best first: by cost, then as the
chart reader finds them. D_DESC_OK with them in *_found, or D_DESC_BUDGET.
*/
static int
d_internal_desc_glr_readings(
    struct dj_internal_desc_glr_parse*   _parse,
    const struct dj_parsegen_forest*     _forest,
    uint32_t                             _first,
    uint32_t                             _second,
    struct dj_desc_result**              _found
)
{
    const struct dj_parsegen_forest_node*   top = &_forest->nodes[_forest->top];
    struct dj_internal_desc_glr_reading*    readings;
    struct dj_internal_desc_glr_reading     moving;
    struct dj_internal_desc_glr_order       order;
    struct dj_parsegen_kbest                kbest;
    struct dj_desc_result**                 tail = _found;
    uint32_t                                want = _second;
    uint32_t                                n = 0;
    uint32_t                                f;
    uint32_t                                i;
    uint32_t                                j;

    // the first start, if anything read as it
    for (f = top->first_family; f < top->first_family + top->family_count;
         ++f)
    {
        if ( (_first != D_INTERNAL_DESC_GLR_NONE) &&
             (_forest->families[f].production == _first) )
        {
            want = _first;
        }
    }

    readings      = (struct dj_internal_desc_glr_reading*)d_desc_arena_get(
                        _parse->session->scratch,
                        sizeof(*readings) * (top->family_count + 1u));
    order.glr     = _parse->glr;
    order.forest  = _forest;
    order.session = _parse->session;
    order.first   = (uint32_t*)d_desc_arena_get(
                        _parse->session->scratch,
                        sizeof(uint32_t) * (_forest->node_count + 1u));

    if ( (readings == NULL) || (order.first == NULL) ||
         (d_parsegen_kbest_init(&kbest, _forest,
                                _parse->session->scratch) != 0) )
    {
        return D_DESC_BUDGET;
    }

    memset(order.first, 0xFF, sizeof(uint32_t) * (_forest->node_count + 1u));

    // each reading, put in order as it comes
    for (f = top->first_family; f < top->first_family + top->family_count;
         ++f)
    {
        if ( (_forest->families[f].production != want) ||
             (d_internal_desc_glr_choose(&order, &kbest, f, &moving) != 0) )
        {
            continue;
        }

        for (j = n++; (j > 0u) &&
                      d_internal_desc_glr_before(&order, &moving,
                                                 &readings[j - 1u]);
             --j)
        {
            readings[j] = readings[j - 1u];
        }

        readings[j] = moving;
    }

    for (i = 0, *_found = NULL; i < n; ++i)
    {
        *tail = d_internal_desc_glr_result(_parse, &kbest, &readings[i]);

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

// a parse's context, and a chart for the reader's matching at a token: its
// lexemes, with no memo, since no category is read through it
static int
d_internal_desc_glr_open(
    struct dj_desc*                      _session,
    const struct dj_desc_glr*            _glr,
    struct dj_desc_chart*                _chart,
    const struct dj_desc_token*          _tokens,
    size_t                               _count,
    struct dj_internal_desc_glr_parse*   _parse
)
{
    memset(_chart, 0, sizeof(*_chart));
    memset(_parse, 0, sizeof(*_parse));
    _chart->tokens  = _tokens;
    _chart->count   = _count;
    _chart->quiet   = 1;
    _chart->spots   = (struct dj_desc_spot*)d_desc_arena_get(
                          _session->scratch,
                          sizeof(*_chart->spots) * (_count + 1u));
    _parse->session = _session;
    _parse->glr     = _glr;
    _parse->chart   = _chart;
    _parse->intern  = 1;
    _parse->buckets = (struct dj_internal_desc_glr_kept**)d_desc_arena_get(
                          _session->scratch,
                          sizeof(*_parse->buckets) *
                          D_INTERNAL_DESC_GLR_BUCKETS);
    _parse->words   = (struct dj_internal_desc_glr_piece**)d_desc_arena_get(
                          _session->scratch,
                          sizeof(*_parse->words) * (_count + 1u));

    return ( (_chart->spots == NULL) || (_parse->buckets == NULL) ||
             (_parse->words == NULL) ) ? -1 : 0;
}

// the most paths back through the stacks a word that agrees is named from,
// and the most optionals and choices one path goes into; past either, it is
// named in every form (DS9 C)
#define D_INTERNAL_DESC_GLR_PATHS   64u
#define D_INTERNAL_DESC_GLR_DEPTH    8u

// a walk back through the stacks a failed parse left, from a place that
// expects a word that agrees, to the construction it is in: at each level,
// innermost first, the pieces read of what the path is in; and how many
// paths were walked
struct dj_internal_desc_glr_walk
{
    struct dj_internal_desc_glr_parse*   parse;
    const struct dj_parsegen_forest*     forest;
    const struct dj_desc_piece*
        kids[D_INTERNAL_DESC_GLR_DEPTH + 1u][D_INTERNAL_DESC_GLR_KIDS];
    struct dj_desc_into                  into[D_INTERNAL_DESC_GLR_DEPTH];
    unsigned                             paths;
};

// the symbol after a production's dot, or NONE at its end
static uint32_t
d_internal_desc_glr_after(
    const struct dj_parsegen_tables*   _t,
    uint32_t                           _production,
    uint32_t                           _dot
)
{
    const uint32_t first = _t->production_rhs[_production];

    return (first + _dot < _t->production_rhs[_production + 1u])
               ? _t->rhs[first + _dot]
               : D_INTERNAL_DESC_GLR_NONE;
}

// whether a state shifts a terminal
static int
d_internal_desc_glr_shifts(
    const struct dj_parsegen_tables*   _t,
    uint32_t                           _state,
    uint32_t                           _terminal
)
{
    uint32_t at;

    for (at = _t->action_index[_state]; at < _t->action_index[_state + 1u];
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

/*
d_internal_desc_glr_predicted
  The productions a state's closure adds - items [A -> . s b], nothing of
them read - whose first symbol is _symbol: into _out, which holds one a
production; how many, or -1 when the scratch is spent.
*/
static int
d_internal_desc_glr_predicted(
    struct dj_internal_desc_glr_parse*   _parse,
    uint32_t                             _state,
    uint32_t                             _symbol,
    uint32_t*                            _out
)
{
    const struct dj_parsegen_tables*   t = _parse->glr->tables;
    uint8_t*                           seen;
    uint32_t*                          queue;
    uint32_t                           head = 0;
    uint32_t                           tail = 0;
    uint32_t                           at;
    uint32_t                           p;
    uint32_t                           s;
    int                                found = 0;

    seen  = (uint8_t*)d_desc_arena_get(_parse->session->scratch,
                                       t->symbol_count);
    queue = (uint32_t*)d_desc_arena_get(_parse->session->scratch,
                                        sizeof(*queue) * t->symbol_count);

    if ( (seen == NULL) || (queue == NULL) )
    {
        _parse->spent = 1;

        return -1;
    }

    memset(seen, 0, t->symbol_count);

    // the rules the kernel predicts, each once, then those their productions'
    // first symbols predict
    for (at = t->kernel_index[_state]; at < t->kernel_index[_state + 1u];
         ++at)
    {
        s = d_internal_desc_glr_after(t, t->kernels[at].production,
                                      t->kernels[at].dot);

        if ( (s != D_INTERNAL_DESC_GLR_NONE) && (s >= t->terminal_count) &&
             !seen[s] )
        {
            seen[s]       = 1u;
            queue[tail++] = s;
        }
    }

    while (head < tail)
    {
        const uint32_t rule = queue[head++];

        for (p = 0; p < t->production_count; ++p)
        {
            if (t->production_lhs[p] != rule)
            {
                continue;
            }

            s = d_internal_desc_glr_after(t, p, 0u);

            if (s == _symbol)
            {
                _out[found++] = p;
            }

            if ( (s != D_INTERNAL_DESC_GLR_NONE) &&
                 (s >= t->terminal_count) && !seen[s] )
            {
                seen[s]       = 1u;
                queue[tail++] = s;
            }
        }
    }

    return found;
}

static int d_internal_desc_glr_back(struct dj_internal_desc_glr_walk* _w,
                                    uint32_t _node, uint32_t _production,
                                    uint32_t _dot, uint32_t _left,
                                    unsigned _level);

/*
d_internal_desc_glr_up
  Where a path back of a production's pieces ended, at stack node _node: a
construction's names what it expected after them, through the optionals and
choices the walk went into (d_desc_read_expect_after); a path the reader would
not read so names nothing, as the chart reader never reaches it. An
optional's or a choice's goes up to each item there with its rule after the
dot - each of the kernel's, whose pieces are walked back in turn, and each the
closure adds, which read none. -1 for another piece's rule (a run's, a
list's), too deep a walk, too many paths, or a spent scratch.
*/
static int
d_internal_desc_glr_up(
    struct dj_internal_desc_glr_walk*   _w,
    uint32_t                            _node,
    uint32_t                            _production,
    uint32_t                            _dot,
    unsigned                            _level
)
{
    const struct dj_parsegen_tables*   t = _w->parse->glr->tables;
    struct dj_desc_into                into[D_INTERNAL_DESC_GLR_DEPTH];
    const uint32_t                     state =
        _w->forest->stacks.nodes[_node].state;
    const uint32_t                     rule  = t->production_lhs[_production];
    const uint8_t                      shape =
        _w->parse->glr->productions[_production].shape;
    uint32_t*                          predicted;
    unsigned                           start;
    unsigned                           i;
    uint32_t                           at;
    int                                n;

    if (shape == D_INTERNAL_DESC_GLR_CONSTRUCTION)
    {
        if (++_w->paths > D_INTERNAL_DESC_GLR_PATHS)
        {
            return -1;
        }

        // the levels gone into, the outermost first
        for (i = 0; i < _level; ++i)
        {
            into[i] = _w->into[_level - 1u - i];
        }

        start = d_internal_desc_glr_first(_w->kids[_level], _dot);
        start = (start != D_DESC_PIECE_NOWHERE)
                    ? start : _w->forest->stacks.nodes[_node].position;
        (void)d_desc_read_expect_after(
                  _w->parse->session, _w->parse->chart,
                  &_w->parse->session->grammar.constructions[
                      t->production_handle[_production]],
                  start, _w->kids[_level], _dot, into, _level,
                  _w->parse->chart->far);

        return 0;
    }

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

    for (at = t->kernel_index[state]; at < t->kernel_index[state + 1u]; ++at)
    {
        if ( (d_internal_desc_glr_after(t, t->kernels[at].production,
                                        t->kernels[at].dot) == rule) &&
             (d_internal_desc_glr_back(_w, _node, t->kernels[at].production,
                                       t->kernels[at].dot,
                                       t->kernels[at].dot, _level + 1u) !=
              0) )
        {
            return -1;
        }
    }

    predicted = (uint32_t*)d_desc_arena_get(
                    _w->parse->session->scratch,
                    sizeof(*predicted) * (t->production_count + 1u));
    n         = (predicted != NULL)
                    ? d_internal_desc_glr_predicted(_w->parse, state, rule,
                                                    predicted)
                    : -1;

    for (i = 0; (n > 0) && (i < (unsigned)n); ++i)
    {
        if (d_internal_desc_glr_back(_w, _node, predicted[i], 0u, 0u,
                                     _level + 1u) != 0)
        {
            return -1;
        }
    }

    return (n < 0) ? -1 : 0;
}

/*
d_internal_desc_glr_back
  An item [A -> a . b] at a stack node, a's last _left pieces still to walk
back: each edge back, its label's piece kept as the piece it is of a, then
the rest from where it leads; where none is left, where the path ended
(d_internal_desc_glr_up). Every path back of |a| edges reads a (glr.h). -1
as d_internal_desc_glr_up, or for a label with no piece.
*/
static int
d_internal_desc_glr_back(
    struct dj_internal_desc_glr_walk*   _w,
    uint32_t                            _node,
    uint32_t                            _production,
    uint32_t                            _dot,
    uint32_t                            _left,
    unsigned                            _level
)
{
    const struct dj_desc_piece*   piece;
    uint32_t                      label = 0;
    uint32_t                      to;
    uint32_t                      i;

    if (_dot > D_INTERNAL_DESC_GLR_KIDS)
    {
        return -1;
    }

    if (_left == 0u)
    {
        return d_internal_desc_glr_up(_w, _node, _production, _dot, _level);
    }

    for (i = 0; i < _w->forest->stacks.nodes[_node].edge_count; ++i)
    {
        to    = d_parsegen_forest_stack_edge(_w->forest, _node, i, &label);
        piece = d_internal_desc_glr_piece_of(
                    d_parsegen_forest_value(_w->forest, label));

        if (piece == NULL)
        {
            return -1;
        }

        _w->kids[_level][_left - 1u] = piece;

        if (d_internal_desc_glr_back(_w, to, _production, _dot, _left - 1u,
                                     _level) != 0)
        {
            return -1;
        }
    }

    return 0;
}

/*
d_internal_desc_glr_agreeing
  A word that agrees, expected where a failed parse stopped, named as the
chart reader names it (DS9 A): at each of the stacks' tops that shifts its
terminal, each item with the terminal after its dot - the kernel's, and those
the closure adds - is walked back to the construction it is in, and names the
form what was read before it asks for. 0 when every such place was walked;
-1 when one could not be (no stacks; an agreeing word in a run or a list;
too deep, too many paths; a spent scratch), and the caller names every form.
*/
static int
d_internal_desc_glr_agreeing(
    struct dj_internal_desc_glr_parse*   _parse,
    const struct dj_parsegen_forest*     _forest,
    uint32_t                             _terminal
)
{
    const struct dj_parsegen_tables*   t = _parse->glr->tables;
    struct dj_internal_desc_glr_walk*  w;
    uint32_t*                          predicted;
    uint32_t                           top;
    uint32_t                           at;
    uint32_t                           state;
    unsigned                           places = 0;
    int                                n;
    int                                k;

    w         = (struct dj_internal_desc_glr_walk*)d_desc_arena_get(
                    _parse->session->scratch, sizeof(*w));
    predicted = (uint32_t*)d_desc_arena_get(
                    _parse->session->scratch,
                    sizeof(*predicted) * (t->production_count + 1u));

    if ( (w == NULL) || (predicted == NULL) )
    {
        _parse->spent = 1;

        return -1;
    }

    memset(w, 0, sizeof(*w));
    w->parse  = _parse;
    w->forest = _forest;

    for (top = 0; top < _forest->stacks.top_count; ++top)
    {
        state = _forest->stacks.nodes[top].state;

        if (!d_internal_desc_glr_shifts(t, state, _terminal))
        {
            continue;
        }

        for (at = t->kernel_index[state]; at < t->kernel_index[state + 1u];
             ++at)
        {
            if (d_internal_desc_glr_after(t, t->kernels[at].production,
                                          t->kernels[at].dot) != _terminal)
            {
                continue;
            }

            ++places;

            if (d_internal_desc_glr_back(w, top, t->kernels[at].production,
                                         t->kernels[at].dot,
                                         t->kernels[at].dot, 0u) != 0)
            {
                return -1;
            }
        }

        n = d_internal_desc_glr_predicted(_parse, state, _terminal,
                                          predicted);

        for (k = 0; k < n; ++k, ++places)
        {
            if (d_internal_desc_glr_back(w, top, predicted[k], 0u, 0u, 0u) !=
                0)
            {
                return -1;
            }
        }

        if (n < 0)
        {
            return -1;
        }
    }

    return (places > 0u) ? 0 : -1;
}

/*
d_internal_desc_glr_stopped
  Where a parse that read nothing stopped, as the chart reader keeps it for
the message (DS8 A): the furthest token the parse was alive at, and each
terminal that could have come there, in the terminals' order, as the reader
says it expected that terminal's element (d_desc_read_expect), and a word
that agrees in the form what was read before it asks for (DS9 A). The end of
the sentence is no element, and is left out, as the chart reader leaves it.
*/
static void
d_internal_desc_glr_stopped(
    struct dj_internal_desc_glr_parse*   _parse,
    const struct dj_parsegen_forest*     _forest,
    struct dj_desc_stop*                 _stop
)
{
    struct dj_desc_chart*        chart = _parse->chart;
    const struct dj_desc_elem*   e;
    uint32_t                     k;

    chart->quiet          = 0;
    chart->far            = _forest->furthest;
    chart->expected_count = 0;

    for (k = d_parsegen_termset_next(&_forest->expected, 1u);
         k != D_PARSEGEN_TERMSET_NONE;
         k = d_parsegen_termset_next(&_forest->expected, k + 1u))
    {
        e = d_desc_lr_terminal_elem(_parse->glr->lr, k);

        // a word that agrees: the form what was read before it asks for,
        // from the stacks (DS9 A); every form where they cannot say
        if ( (e == NULL) ||
             ( (e->type == D_DESC_ELEM_LEMMA) && (e->agree != 0u) &&
               (d_internal_desc_glr_agreeing(_parse, _forest, k) == 0) ) )
        {
            continue;
        }

        d_desc_read_expect(_parse->session, chart, e, chart->far);
    }

    chart->quiet = 1;

    if (_stop != NULL)
    {
        memset(_stop, 0, sizeof(*_stop));
        _stop->far            = chart->far;
        _stop->expected_count = chart->expected_count;
        memcpy(_stop->expected, chart->expected,
               sizeof(_stop->expected[0]) * chart->expected_count);
        memcpy(_stop->expected_word, chart->expected_word,
               sizeof(_stop->expected_word[0]) * chart->expected_count);
    }

    return;
}

int
d_desc_glr_read(
    struct dj_desc*                 _session,
    const struct dj_desc_token*     _tokens,
    size_t                          _count,
    uint32_t                        _first,
    uint32_t                        _second,
    struct dj_desc_result**         _found,
    struct dj_desc_stop*            _stop
)
{
    const struct dj_desc_glr*             glr;
    struct dj_internal_desc_glr_parse     parse;
    struct dj_internal_desc_glr_edges     edges;
    struct dj_desc_chart                  chart;
    struct dj_parsegen_lattice            lattice;
    struct dj_parsegen_parse_options      options;
    struct dj_parsegen_forest             forest;

    *_found = NULL;
    glr     = d_internal_desc_glr_ready(_session);

    if ( (glr == NULL) || (glr->status != D_DESC_OK) )
    {
        return (glr == NULL) ? D_DESC_NO_MEMORY : glr->status;
    }

    edges.count    = 0;
    edges.capacity = (uint32_t)(16u * (_count + 1u));
    edges.edges    = (struct dj_parsegen_edge*)d_desc_arena_get(
                         _session->scratch,
                         sizeof(*edges.edges) * edges.capacity);

    if ( (edges.edges == NULL) ||
         (d_internal_desc_glr_open(_session, glr, &chart, _tokens, _count,
                                   &parse) != 0) ||
         (d_internal_desc_glr_lattice(&parse, &edges) != 0) )
    {
        return D_DESC_BUDGET;
    }

    lattice.edges      = edges.edges;
    lattice.edge_count = edges.count;
    lattice.positions  = (uint32_t)_count + 1u;
    memset(&options, 0, sizeof(options));
    options.value_size = (uint32_t)sizeof(uint64_t);
    options.reduce     = d_internal_desc_glr_reduce;
    options.reduce_ctx = &parse;

    if ( (d_parsegen_parse(glr->tables, &lattice, &options, _session->scratch,
                           &forest, NULL) != 0) ||
         parse.spent || chart.spent ||
         (forest.status == D_PARSEGEN_PARSE_LIMIT) )
    {
        return D_DESC_BUDGET;
    }

    if (forest.status != D_PARSEGEN_PARSE_OK)
    {
        d_internal_desc_glr_stopped(&parse, &forest, _stop);

        return parse.spent || chart.spent ? D_DESC_BUDGET : D_DESC_NO_READING;
    }

    return d_internal_desc_glr_readings(
               &parse, &forest,
               (_first == _session->grammar.question) ? glr->start[1]
                                                      : glr->start[0],
               (_second == _session->grammar.question) ? glr->start[1]
                                                       : glr->start[0],
               _found);
}
