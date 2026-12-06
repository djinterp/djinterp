/*******************************************************************************
* djinterp [c][desc]                                                   desc_lr.c
*
*   desc's grammar as parsegen's, its expect lines declared, and its LR tables
* and findings (desc_lr.h). A category is a rule; a construction a production
* of it, with its number as the handle; a piece a rule named as the piece is
* named, each production of it with the piece's handle, D_INTERNAL_DESC_LR_
* PIECE and the piece's number. The BNF reads what the reader reads
* (desc_read.c): [x] none or x; {a|b c} a run of words each; {many X} none
* or more, left recursive; {join X w} X (w X)+, left recursive; {list X w}
* X (, X)* w X or X (, X)* , w X, and X alone for list1, its tail - all but
* the first X - a rule of its own, {list X w}.tail, right recursive. A list
* of two with a comma before w costs 1 in the reader: a cost, which step 5's
* reductions add, not a production.
*
*
* path:      /src/djinterp/c/desc/desc_lr.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2026.12.06
*******************************************************************************/
#include "./desc_internal.h"                               // the engine
#include "../../../../inc/djinterp/c/desc/desc_lr.h"       // its API
// djinterp
#include "../../../../inc/djinterp/modules/parse/c/diagnostic.h"  // sinks
#include "../../../../inc/djinterp/modules/parsegen/c/grammar.h"  // grammars
#include "../../../../inc/djinterp/modules/parsegen/c/lower.h"    // BNF
#include "../../../../inc/djinterp/modules/parsegen/c/lr.h"       // tables
// std
#include <stdarg.h>  // va_list
#include <stdio.h>   // snprintf, vsnprintf
#include <stdlib.h>  // realloc, free, qsort
#include <string.h>  // memcpy, memset, strcmp, strlen


//==============================================================================
// 1.  WHAT A BUILD HOLDS
//==============================================================================

// D_INTERNAL_DESC_LR_HEAP
//   constant: 1 when parsegen's grammars and parse's sinks may allocate, as a
// build needs them to; with 0, a build is refused.
#if ( (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1) &&                              \
      (D_INTERNAL_PARSE_DIAG_HEAP == 1) )
    #define D_INTERNAL_DESC_LR_HEAP 1
#else
    #define D_INTERNAL_DESC_LR_HEAP 0
#endif

// a piece's handle: this bit, and its number among the pieces
#define D_INTERNAL_DESC_LR_PIECE    0x40000000u
// "no terminal of ours", in by_table
#define D_INTERNAL_DESC_LR_NONE     0xFFFFFFFFu
// the most pieces in one run, alternatives in one rule, and handles one
// expect name stands for (constructions may share a name)
#define D_INTERNAL_DESC_LR_PARTS    128u
#define D_INTERNAL_DESC_LR_HANDLES  16u
// room for a piece's name, and the ".tail" of a list's helper
#define D_INTERNAL_DESC_LR_NAME     ((size_t)D_CFG_DESC_LINE + 16u)

// a piece the build made a rule of
struct dj_internal_desc_lr_piece
{
    const char*   name;   // its rule's name (d_desc_piece_name)
    size_t        elem;   // the element it was first made from
};

// a terminal, by its id in the grammar: its name, and the element it was
// first made from (the article's, if any was the article)
struct dj_internal_desc_lr_terminal
{
    const char*           name;
    struct dj_desc_elem   elem;
};

// a declaration's expect line, by its number among the grammar's, and its
// word's place among that line's words
struct dj_internal_desc_lr_said
{
    uint32_t   expect;
    uint32_t   word;
};

struct dj_desc_lr
{
    struct dj_desc*                         session;
    unsigned                                flags;
    int                                     status;
    int                                     made;      // what to release
    struct dj_parsegen_grammar              grammar;
    struct dj_parsegen_grammar              lowered;
    struct dj_parse_diag_sink               sink;
    struct dj_arena                         arena;     // tables, names,
                                                       // examples
    const struct dj_parsegen_tables*        tables;
    uint8_t*                                live;      // each construction
    size_t                                  read;      // how many are live
    struct dj_internal_desc_lr_piece*       pieces;
    size_t                                  piece_count;
    size_t                                  piece_capacity;
    struct dj_internal_desc_lr_terminal*    terminals;
    size_t                                  terminal_count;
    size_t                                  terminal_capacity;
    uint32_t*                               by_table;  // a table terminal's
    struct dj_internal_desc_lr_said*        said;      // by declaration
    size_t                                  said_count;
    size_t                                  said_capacity;
    uint8_t*                                answered;  // each expect word
    uint8_t*                                found;     // ... found wanting
    struct dj_desc_lr_finding*              findings;
    size_t                                  finding_count;
    size_t                                  finding_capacity;
    int32_t*                                alts;      // a category's
    char                                    why[256];
    char                                    word[128]; // the example hook's
};

#define D_INTERNAL_DESC_LR_MADE_GRAMMAR   0x01
#define D_INTERNAL_DESC_LR_MADE_LOWERED   0x02
#define D_INTERNAL_DESC_LR_MADE_SINK      0x04
#define D_INTERNAL_DESC_LR_MADE_ARENA     0x08

/*
d_internal_desc_lr_grow
  An array with room for one more after _count, grown when it has none:
the array (moved, perhaps), or NULL with the old one kept when it cannot
grow.
*/
static void*
d_internal_desc_lr_grow(
    void*     _array,
    size_t*   _capacity,
    size_t    _count,
    size_t    _size
)
{
    void*    grown;
    size_t   capacity;

    if ( (_array != NULL) && (_count < *_capacity) )
    {
        return _array;
    }

    capacity = (*_capacity < 16u) ? 32u : *_capacity * 2u;
    grown    = realloc(_array, capacity * _size);

    if (grown != NULL)
    {
        *_capacity = capacity;
    }

    return grown;
}

// a string kept as long as the build; NULL with no memory
static const char*
d_internal_desc_lr_keep(
    struct dj_desc_lr*   _lr,
    const char*          _text
)
{
    return d_arena_duplicate_string(&_lr->arena, _text);
}

// refuses the build with why, unless a reason is there already
static int32_t
d_internal_desc_lr_refuse(
    struct dj_desc_lr*   _lr,
    const char*          _what,
    const char*          _name
)
{
    if (_lr->why[0] == '\0')
    {
        snprintf(_lr->why, sizeof(_lr->why), "%s: %.120s", _what, _name);
    }

    return D_PARSEGEN_NO_NODE;
}


//==============================================================================
// 2.  WHAT A READING CAN USE
//==============================================================================

/*
d_internal_desc_lr_needs
  Whether a reading can use every category a construction's pattern needs:
each slot and list of a category, but a {many X}'s, which may read none.
No [ ] holds a slot, so every one of them is needed.
*/
static int
d_internal_desc_lr_needs(
    const struct dj_desc_grammar*        _g,
    const struct dj_desc_construction*   _x,
    const uint8_t*                       _usable
)
{
    const struct dj_desc_elem*   e;
    size_t                       i;

    for (i = _x->lo; i < _x->hi; ++i)
    {
        e = &_g->elems[i];

        if ( ( (e->type == D_DESC_ELEM_SLOT) ||
               (e->type == D_DESC_ELEM_LIST) ) &&
             (e->take & D_DESC_TAKE_CATEGORY) &&
             !_usable[e->take & 0xFFu] )
        {
            return 0;
        }
    }

    return 1;
}

/*
d_internal_desc_lr_live
  Which constructions a reading can use: each one read (not say) whose
needed categories have a construction a reading can use, until no more do.
*/
static void
d_internal_desc_lr_live(
    struct dj_desc_lr* _lr
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;
    uint8_t                         usable[D_DESC_CATEGORIES_MOST];
    int                             more = 1;
    size_t                          k;

    memset(usable, 0, sizeof(usable));
    memset(_lr->live, 0, g->count + 1u);
    _lr->read = 0;

    while (more)
    {
        more = 0;

        for (k = 0; k < g->count; ++k)
        {
            if ( _lr->live[k] ||
                 (g->constructions[k].use == D_DESC_USE_SAY) ||
                 !d_internal_desc_lr_needs(g, &g->constructions[k],
                                           usable) )
            {
                continue;
            }

            _lr->live[k] = 1;
            ++_lr->read;
            more = more || !usable[g->constructions[k].category];
            usable[g->constructions[k].category] = 1;
        }
    }

    return;
}

// whether a category has a construction a reading can use
static int
d_internal_desc_lr_usable(
    const struct dj_desc_lr*   _lr,
    unsigned                   _category
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;
    size_t                          k;

    for (k = 0; k < g->count; ++k)
    {
        if ( _lr->live[k] && (g->constructions[k].category == _category) )
        {
            return 1;
        }
    }

    return 0;
}


//==============================================================================
// 3.  TERMINALS AND PIECES
//==============================================================================

/*
d_internal_desc_lr_token
  The terminal an element is - a word, a mark, the article, a word slot, a
lemma - as a new token node, named as d_desc_terminal_name names it. The
first element of each name is kept, or the article's: "a" takes "an" too.
*/
static int32_t
d_internal_desc_lr_token(
    struct dj_desc_lr*           _lr,
    const struct dj_desc_elem*   _e
)
{
    struct dj_internal_desc_lr_terminal*   grown;
    const struct dj_parsegen_node*         made;
    char                                   name[256];
    size_t                                 n;
    size_t                                 id;
    int32_t                                node;

    n = d_desc_terminal_name(_lr->session, _e, name, sizeof(name));

    if ( (n == 0u) || (n >= sizeof(name)) )
    {
        return d_internal_desc_lr_refuse(_lr, "no terminal's name", name);
    }

    node = d_parsegen_token_named(&_lr->grammar, name);
    made = d_parsegen_node_at(&_lr->grammar, node);

    if ( (made == NULL) || (made->a < 0) )
    {
        return d_internal_desc_lr_refuse(_lr, "a terminal refused", name);
    }

    for (id = (size_t)made->a; _lr->terminal_count <= id;
         ++_lr->terminal_count)
    {
        grown = (struct dj_internal_desc_lr_terminal*)d_internal_desc_lr_grow(
                    _lr->terminals, &_lr->terminal_capacity,
                    _lr->terminal_count, sizeof(*grown));

        if (grown == NULL)
        {
            return d_internal_desc_lr_refuse(_lr, "no memory", name);
        }

        _lr->terminals = grown;
        memset(&grown[_lr->terminal_count], 0, sizeof(*grown));
    }

    if (_lr->terminals[id].name == NULL)
    {
        _lr->terminals[id].name = d_internal_desc_lr_keep(_lr, name);
        _lr->terminals[id].elem = *_e;
    }
    else if (_e->type == D_DESC_ELEM_ART)
    {
        _lr->terminals[id].elem = *_e;
    }

    return (_lr->terminals[id].name != NULL)
               ? node : d_internal_desc_lr_refuse(_lr, "no memory", name);
}

static int32_t d_internal_desc_lr_piece(struct dj_desc_lr*   _lr,
                                        size_t               _index);

/*
d_internal_desc_lr_atom
  One piece of a pattern as a new node: a terminal; a category, by its rule's
name; any other piece, by the rule it is.
*/
static int32_t
d_internal_desc_lr_atom(
    struct dj_desc_lr*           _lr,
    const struct dj_desc_elem*   _e,
    size_t                       _index
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;

    switch (_e->type)
    {
        case D_DESC_ELEM_SLOT:
            if (_e->take & D_DESC_TAKE_CATEGORY)
            {
                return d_parsegen_ref(&_lr->grammar,
                                      d_desc_symbol_text(
                                          _lr->session,
                                          g->categories[_e->take & 0xFFu]));
            }

            return d_internal_desc_lr_token(_lr, _e);

        case D_DESC_ELEM_LIT:
        case D_DESC_ELEM_ART:
        case D_DESC_ELEM_LEMMA:
            return d_internal_desc_lr_token(_lr, _e);

        default:
            return d_internal_desc_lr_piece(_lr, _index);
    }
}

// what a {many X} or a list takes, as a slot of its own
static int32_t
d_internal_desc_lr_item(
    struct dj_desc_lr*           _lr,
    const struct dj_desc_elem*   _e
)
{
    struct dj_desc_elem   item = *_e;

    item.type  = D_DESC_ELEM_SLOT;
    item.agree = 0;

    return d_internal_desc_lr_atom(_lr, &item, 0u);
}

// a word an element holds, a list's conjunction or separator or an
// agreement's form, as a terminal
static int32_t
d_internal_desc_lr_word(
    struct dj_desc_lr*   _lr,
    uint32_t             _symbol
)
{
    struct dj_desc_elem   lit;

    memset(&lit, 0, sizeof(lit));
    lit.type   = D_DESC_ELEM_LIT;
    lit.symbol = _symbol;

    return d_internal_desc_lr_token(_lr, &lit);
}

/*
d_internal_desc_lr_sequence
  Nodes in order as one sequence, with a handle: one production. NO_NODE when
any of them is.
*/
static int32_t
d_internal_desc_lr_sequence(
    struct dj_desc_lr*   _lr,
    const int32_t*       _parts,
    uint32_t             _count,
    uint32_t             _handle
)
{
    uint32_t   i;
    int32_t    node;

    for (i = 0; i < _count; ++i)
    {
        if (_parts[i] == D_PARSEGEN_NO_NODE)
        {
            return D_PARSEGEN_NO_NODE;
        }
    }

    node = (_count == 0u) ? d_parsegen_empty(&_lr->grammar)
                          : d_parsegen_sequence(&_lr->grammar, _parts,
                                                _count);

    return (node == D_PARSEGEN_NO_NODE)
               ? D_PARSEGEN_NO_NODE
               : d_parsegen_handle(&_lr->grammar, node, _handle);
}

/*
d_internal_desc_lr_run
  Elements _lo to _hi as one production with a handle: each piece's node in
turn, none for an empty run.
*/
static int32_t
d_internal_desc_lr_run(
    struct dj_desc_lr*   _lr,
    size_t               _lo,
    size_t               _hi,
    uint32_t             _handle
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;
    int32_t                         parts[D_INTERNAL_DESC_LR_PARTS];
    uint32_t                        count = 0;
    size_t                          i;

    for (i = _lo; i < _hi; i = d_desc_piece_end(g, i))
    {
        if (count == D_INTERNAL_DESC_LR_PARTS)
        {
            return d_internal_desc_lr_refuse(_lr, "a pattern of too many "
                                             "pieces", "");
        }

        parts[count++] = d_internal_desc_lr_atom(_lr, &g->elems[i], i);
    }

    return d_internal_desc_lr_sequence(_lr, parts, count, _handle);
}

/*
d_internal_desc_lr_rule
  A rule of alternatives; NO_NODE, and no rule, when any of them is NO_NODE.
*/
static int
d_internal_desc_lr_rule(
    struct dj_desc_lr*   _lr,
    const char*          _name,
    const int32_t*       _alts,
    uint32_t             _count,
    uint16_t             _flags
)
{
    uint32_t   i;
    int32_t    body;

    for (i = 0; i < _count; ++i)
    {
        if (_alts[i] == D_PARSEGEN_NO_NODE)
        {
            return -1;
        }
    }

    body = d_parsegen_unordered(&_lr->grammar, _alts, _count);

    if ( (body == D_PARSEGEN_NO_NODE) ||
         (d_parsegen_rule_add(&_lr->grammar, _name, body, _flags) != 0) )
    {
        d_internal_desc_lr_refuse(_lr, "a rule refused", _name);

        return -1;
    }

    return 0;
}

/*
d_internal_desc_lr_list
  A list's productions. {join X w}: X w X, or the join, w and X - left
recursive, since w is read before anything is reduced. {list X w}: X and
its tail, and X alone for list1; the tail, {list X w}.tail: w and X, the
separator, w and X, or the separator, X and the tail - right recursive, so
that lists over one X with another w need not part before w comes, which
one word of lookahead could not do.
*/
static int
d_internal_desc_lr_list(
    struct dj_desc_lr*           _lr,
    const struct dj_desc_elem*   _e,
    const char*                  _name,
    uint32_t                     _handle
)
{
    char       tail[D_INTERNAL_DESC_LR_NAME];
    int32_t    alts[3];
    int32_t    p[3];
    uint32_t   count = 0;
    size_t     n     = strlen(_name);

    if (n + sizeof(".tail") > sizeof(tail))
    {
        d_internal_desc_lr_refuse(_lr, "a piece's name too long", _name);

        return -1;
    }

    memcpy(tail, _name, n);
    memcpy(tail + n, ".tail", sizeof(".tail"));

    if (_e->symbol == _e->separator)
    {
        p[0]          = d_internal_desc_lr_item(_lr, _e);
        p[1]          = d_internal_desc_lr_word(_lr, _e->symbol);
        p[2]          = d_internal_desc_lr_item(_lr, _e);
        alts[count++] = d_internal_desc_lr_sequence(_lr, p, 3u, _handle);
        p[0]          = d_parsegen_ref(&_lr->grammar, _name);
        p[1]          = d_internal_desc_lr_word(_lr, _e->symbol);
        p[2]          = d_internal_desc_lr_item(_lr, _e);
        alts[count++] = d_internal_desc_lr_sequence(_lr, p, 3u, _handle);
    }
    else
    {
        p[0]    = d_internal_desc_lr_word(_lr, _e->symbol);
        p[1]    = d_internal_desc_lr_item(_lr, _e);
        alts[0] = d_internal_desc_lr_sequence(_lr, p, 2u, _handle);
        p[0]    = d_internal_desc_lr_word(_lr, _e->separator);
        p[1]    = d_internal_desc_lr_word(_lr, _e->symbol);
        p[2]    = d_internal_desc_lr_item(_lr, _e);
        alts[1] = d_internal_desc_lr_sequence(_lr, p, 3u, _handle);
        p[0]    = d_internal_desc_lr_word(_lr, _e->separator);
        p[1]    = d_internal_desc_lr_item(_lr, _e);
        p[2]    = d_parsegen_ref(&_lr->grammar, tail);
        alts[2] = d_internal_desc_lr_sequence(_lr, p, 3u, _handle);

        if (d_internal_desc_lr_rule(_lr, tail, alts, 3u,
                                    D_PARSEGEN_RULE_GENERATED) != 0)
        {
            return -1;
        }

        p[0]          = d_internal_desc_lr_item(_lr, _e);
        p[1]          = d_parsegen_ref(&_lr->grammar, tail);
        alts[count++] = d_internal_desc_lr_sequence(_lr, p, 2u, _handle);
    }

    if (_e->mode & D_DESC_MODE_ONE)
    {
        p[0]          = d_internal_desc_lr_item(_lr, _e);
        alts[count++] = d_internal_desc_lr_sequence(_lr, p, 1u, _handle);
    }

    return d_internal_desc_lr_rule(_lr, _name, alts, count, 0u);
}

/*
d_internal_desc_lr_body
  A piece's rule: [x] none, or x; {a|b c} each run of words; {is|are@1} each
form; {many X} none, or the many and X; a list (d_internal_desc_lr_list).
*/
static int
d_internal_desc_lr_body(
    struct dj_desc_lr*   _lr,
    size_t               _index,
    const char*          _name,
    uint32_t             _handle
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;
    const struct dj_desc_elem*      e = &g->elems[_index];
    int32_t                         alts[D_INTERNAL_DESC_LR_PARTS];
    int32_t                         p[2];
    uint32_t                        count = 0;
    size_t                          lo;
    size_t                          i;

    p[0] = D_PARSEGEN_NO_NODE;
    p[1] = D_PARSEGEN_NO_NODE;

    switch (e->type)
    {
        case D_DESC_ELEM_OPT:
            alts[count++] = d_internal_desc_lr_sequence(_lr, p, 0u, _handle);
            alts[count++] = d_internal_desc_lr_run(_lr, e->lo, e->hi,
                                                   _handle);
            break;

        case D_DESC_ELEM_ALT:
            for (lo = e->lo, i = e->lo; i <= e->hi; ++i)
            {
                if ( (i < e->hi) &&
                     !( (g->elems[i].type == D_DESC_ELEM_LIT) &&
                        (g->elems[i].symbol == 0u) ) )
                {
                    continue;
                }

                if (count == D_INTERNAL_DESC_LR_PARTS)
                {
                    d_internal_desc_lr_refuse(_lr, "too many choices", _name);

                    return -1;
                }

                alts[count++] = d_internal_desc_lr_run(_lr, lo, i, _handle);
                lo            = i + 1u;
            }

            break;

        case D_DESC_ELEM_AGREE:
            p[0]          = d_internal_desc_lr_word(_lr, e->symbol);
            alts[count++] = d_internal_desc_lr_sequence(_lr, p, 1u, _handle);
            p[0]          = d_internal_desc_lr_word(_lr, e->separator);
            alts[count++] = d_internal_desc_lr_sequence(_lr, p, 1u, _handle);
            break;

        case D_DESC_ELEM_MANY:
            alts[count++] = d_internal_desc_lr_sequence(_lr, p, 0u, _handle);

            // X with no construction to read: a run of none
            if ( !(e->take & D_DESC_TAKE_CATEGORY) ||
                 d_internal_desc_lr_usable(_lr, e->take & 0xFFu) )
            {
                p[0]          = d_parsegen_ref(&_lr->grammar, _name);
                p[1]          = d_internal_desc_lr_item(_lr, e);
                alts[count++] = d_internal_desc_lr_sequence(_lr, p, 2u,
                                                            _handle);
            }

            break;

        case D_DESC_ELEM_LIST:
            return d_internal_desc_lr_list(_lr, e, _name, _handle);

        default:
            d_internal_desc_lr_refuse(_lr, "not a piece", _name);

            return -1;
    }

    return d_internal_desc_lr_rule(_lr, _name, alts, count, 0u);
}

/*
d_internal_desc_lr_piece
  The rule a piece is, made the first time its name is met, as a new
reference to it.
*/
static int32_t
d_internal_desc_lr_piece(
    struct dj_desc_lr*   _lr,
    size_t               _index
)
{
    struct dj_internal_desc_lr_piece*   grown;
    char                                name[D_INTERNAL_DESC_LR_NAME];
    size_t                              n;
    uint32_t                            handle;

    n = d_desc_piece_name(_lr->session, _index, name, sizeof(name) - 16u);

    if (n >= sizeof(name) - 16u)
    {
        return d_internal_desc_lr_refuse(_lr, "a piece's name too long",
                                         name);
    }

    if (d_parsegen_rule_index(&_lr->grammar, name) >= 0)
    {
        return d_parsegen_ref(&_lr->grammar, name);
    }

    grown = (struct dj_internal_desc_lr_piece*)d_internal_desc_lr_grow(
                _lr->pieces, &_lr->piece_capacity, _lr->piece_count,
                sizeof(*grown));

    if (grown == NULL)
    {
        return d_internal_desc_lr_refuse(_lr, "no memory", name);
    }

    _lr->pieces                         = grown;
    handle                              = D_INTERNAL_DESC_LR_PIECE |
                                          (uint32_t)_lr->piece_count;
    _lr->pieces[_lr->piece_count].name  = d_internal_desc_lr_keep(_lr, name);
    _lr->pieces[_lr->piece_count].elem  = _index;
    ++_lr->piece_count;

    if ( (_lr->pieces[_lr->piece_count - 1u].name == NULL) ||
         (d_internal_desc_lr_body(_lr, _index, name, handle) != 0) )
    {
        return d_internal_desc_lr_refuse(_lr, "a piece refused", name);
    }

    return d_parsegen_ref(&_lr->grammar, name);
}


//==============================================================================
// 4.  THE GRAMMAR
//==============================================================================

/*
d_internal_desc_lr_categories
  Each category with a construction a reading can use, as a rule: each such
construction a production of it, in the grammar's order, its handle its
number.
*/
static int
d_internal_desc_lr_categories(
    struct dj_desc_lr* _lr
)
{
    const struct dj_desc_grammar*        g = &_lr->session->grammar;
    const struct dj_desc_construction*   x;
    uint32_t                             count;
    size_t                               c;
    size_t                               k;

    for (c = 0; c < g->category_count; ++c)
    {
        for (count = 0, k = 0; k < g->count; ++k)
        {
            x = &g->constructions[k];

            if ( _lr->live[k] && (x->category == c) )
            {
                _lr->alts[count++] = d_internal_desc_lr_run(_lr, x->lo, x->hi,
                                                            (uint32_t)k);
            }
        }

        if ( (count != 0u) &&
             (d_internal_desc_lr_rule(_lr,
                                      d_desc_symbol_text(_lr->session,
                                                         g->categories[c]),
                                      _lr->alts, count, 0u) != 0) )
        {
            return -1;
        }
    }

    return 0;
}

// whether a name is a terminal of the grammar
static int
d_internal_desc_lr_terminal(
    const struct dj_desc_lr*   _lr,
    const char*                _name
)
{
    size_t   t;

    for (t = 0; t < _lr->terminal_count; ++t)
    {
        if ( (_lr->terminals[t].name != NULL) &&
             (strcmp(_lr->terminals[t].name, _name) == 0) )
        {
            return 1;
        }
    }

    return 0;
}

/*
d_internal_desc_lr_handles
  The handles an expect line's name stands for: each construction a reading
can use that has the name, or the piece's; how many, up to
D_INTERNAL_DESC_LR_HANDLES.
*/
static size_t
d_internal_desc_lr_handles(
    const struct dj_desc_lr*   _lr,
    uint32_t                   _name,
    uint32_t*                  _out
)
{
    const struct dj_desc_grammar*   g    = &_lr->session->grammar;
    const char*                     text = d_desc_symbol_text(_lr->session,
                                                              _name);
    size_t                          n = 0;
    size_t                          k;

    if ( (text[0] == '[') || (text[0] == '{') )
    {
        for (k = 0; k < _lr->piece_count; ++k)
        {
            if (strcmp(_lr->pieces[k].name, text) == 0)
            {
                _out[0] = D_INTERNAL_DESC_LR_PIECE | (uint32_t)k;

                return 1;
            }
        }

        return 0;
    }

    for (k = 0; (k < g->count) && (n < D_INTERNAL_DESC_LR_HANDLES); ++k)
    {
        if ( _lr->live[k] && (g->constructions[k].name == _name) )
        {
            _out[n++] = (uint32_t)k;
        }
    }

    return n;
}

static int d_internal_desc_lr_find(struct dj_desc_lr*             _lr,
                                   unsigned                       _kind,
                                   const struct dj_desc_expect*   _x,
                                   const char*                    _first,
                                   const char*                    _second,
                                   const char*                    _words);

/*
d_internal_desc_lr_said
  One declaration, "@first" and "@second" (or the shift) on a word, and the
line and word it came from.
*/
static int
d_internal_desc_lr_said(
    struct dj_desc_lr*   _lr,
    uint32_t             _first,
    uint32_t             _second,
    const char*          _word,
    uint32_t             _expect,
    uint32_t             _index
)
{
    struct dj_internal_desc_lr_said*   grown;
    char                               first[24];
    char                               second[24];

    grown = (struct dj_internal_desc_lr_said*)d_internal_desc_lr_grow(
                _lr->said, &_lr->said_capacity, _lr->said_count,
                sizeof(*grown));

    if (grown == NULL)
    {
        return -1;
    }

    _lr->said = grown;
    snprintf(first, sizeof(first), "@%lu", (unsigned long)_first);
    snprintf(second, sizeof(second), "@%lu", (unsigned long)_second);

    if (d_parsegen_grammar_expect(&_lr->grammar, first,
                                  (_second == D_INTERNAL_DESC_LR_NONE)
                                      ? NULL : second,
                                  _word) != 0)
    {
        return -1;
    }

    _lr->said[_lr->said_count].expect = _expect;
    _lr->said[_lr->said_count].word   = _index;
    ++_lr->said_count;

    return 0;
}

/*
d_internal_desc_lr_declare
  Each expect line's words declared, for each handle its names stand for; a
name that stands for none, or a word that is no terminal, found.
*/
static int
d_internal_desc_lr_declare(
    struct dj_desc_lr* _lr
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;
    const struct dj_desc_expect*    x;
    uint32_t                        a[D_INTERNAL_DESC_LR_HANDLES];
    uint32_t                        b[D_INTERNAL_DESC_LR_HANDLES];
    const char*                     word;
    size_t                          na;
    size_t                          nb;
    size_t                          i;
    size_t                          j;
    size_t                          w;

    for (i = 0; i < g->expect_count; ++i)
    {
        x    = &g->expects[i];
        b[0] = D_INTERNAL_DESC_LR_NONE;
        na   = d_internal_desc_lr_handles(_lr, x->first, a);
        nb   = (x->second != 0u)
                   ? d_internal_desc_lr_handles(_lr, x->second, b) : 1u;

        if ( (na == 0u) || (nb == 0u) )
        {
            _lr->found[i] = 1;

            if (d_internal_desc_lr_find(
                    _lr, D_DESC_LR_NO_NAME, x,
                    d_desc_symbol_text(_lr->session,
                                       (na == 0u) ? x->first : x->second),
                    NULL, NULL) != 0)
            {
                return -1;
            }

            continue;
        }

        for (w = 0; w < x->word_count; ++w)
        {
            word = d_desc_symbol_text(_lr->session,
                                      g->expect_words[x->words + w]);

            if (!d_internal_desc_lr_terminal(_lr, word))
            {
                _lr->answered[x->words + w] = 1;

                if (d_internal_desc_lr_find(_lr, D_DESC_LR_NO_TERMINAL, x,
                                            NULL, NULL, word) != 0)
                {
                    return -1;
                }

                continue;
            }

            for (j = 0; j < na * nb; ++j)
            {
                if (d_internal_desc_lr_said(_lr, a[j / nb], b[j % nb], word,
                                            (uint32_t)i, (uint32_t)w) != 0)
                {
                    return -1;
                }
            }
        }
    }

    return 0;
}


//==============================================================================
// 5.  THE TABLES
//==============================================================================

// the lexicon's category a word slot takes, or 0 for a number, a text or
// any word
static unsigned
d_internal_desc_lr_category_of(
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

// whether an entry lists none of its forms, so its language's rules make
// them all
static int
d_internal_desc_lr_regular(
    const struct dj_desc_entry* _e
)
{
    size_t   f;

    for (f = 0; f < D_DESC_FORMS; ++f)
    {
        if (_e->forms[f] != NULL)
        {
            return 0;
        }
    }

    return 1;
}

/*
d_internal_desc_lr_commonest
  The entry of a category a counterexample shows, from the session's
lexicons: a regular one before one that lists forms, then a ranked one
before one that is not, then the commoner; the first so good. NULL for
none.
*/
static const struct dj_desc_entry*
d_internal_desc_lr_commonest(
    const struct dj_desc*            _session,
    unsigned                         _category,
    const struct dj_desc_lexicon**   _lexicon
)
{
    const struct dj_desc_entry*   best = NULL;
    const struct dj_desc_entry*   e;
    int                           best_regular = 0;
    int                           regular;
    size_t                        l;
    size_t                        i;

    for (l = 0; l < _session->layer_count; ++l)
    {
        for (i = 0; (e = d_desc_lexicon_entry(_session->layers[l], i)) != NULL;
             ++i)
        {
            if (e->category != _category)
            {
                continue;
            }

            regular = d_internal_desc_lr_regular(e);

            if ( (best == NULL) || (regular > best_regular) ||
                 ( (regular == best_regular) && (e->rank != 0u) &&
                   ( (best->rank == 0u) || (e->rank < best->rank) ) ) )
            {
                best         = e;
                best_regular = regular;
                *_lexicon    = _session->layers[l];
            }
        }
    }

    return best;
}

/*
d_internal_desc_lr_form
  An entry's form with the features a terminal wants: the first of its
category's forms that says every dimension they say, the same way; the
lemma for none.
*/
static unsigned
d_internal_desc_lr_form(
    const struct dj_desc_language*   _language,
    unsigned                         _category,
    dj_desc_features                 _want
)
{
    const struct dj_desc_form_spec*   f;

    for (f = _language->forms;
         (_want != 0u) && (f != NULL) && (f->category != 0u); ++f)
    {
        if ( (f->category == _category) &&
             d_desc_features_agree(_language, f->features, _want) &&
             (d_desc_features_merge(_language, f->features, _want) ==
              d_desc_features_merge(_language, f->features, 0u)) )
        {
            return f->form;
        }
    }

    return D_DESC_WORD_FORM_BASE;
}

/*
d_internal_desc_lr_example
  A word for a terminal in a counterexample (parsegen's example hook): its
name for a word or a mark; for a lemma, its form; for a word slot, the form
of a made-up word if it takes new words or its class has none in the
lexicons (a name, before any is given), else of the commonest regular word
of its class; 5, "hello" and frob for a number, a text and any word.
*/
static const char*
d_internal_desc_lr_example(
    void*         _ctx,
    uint32_t      _terminal,
    const char*   _name
)
{
    struct dj_desc_lr*              lr = (struct dj_desc_lr*)_ctx;
    const struct dj_desc_elem*      e;
    const struct dj_desc_lexicon*   lexicon = NULL;
    const struct dj_desc_entry*     entry;
    struct dj_desc_entry            made;
    unsigned                        category;
    size_t                          n;

    (void)_name;

    if ( (lr->by_table == NULL) || (_terminal >= lr->tables->terminal_count) ||
         (lr->by_table[_terminal] == D_INTERNAL_DESC_LR_NONE) )
    {
        return NULL;
    }

    e        = &lr->terminals[lr->by_table[_terminal]].elem;
    category = d_internal_desc_lr_category_of(e->take);

    if (e->type == D_DESC_ELEM_LEMMA)
    {
        entry = d_desc_find_word(lr->session,
                                 d_desc_symbol_text(lr->session, e->symbol),
                                 0u, &lexicon);
        category = (entry != NULL) ? entry->category : 0u;
    }
    else if (e->type != D_DESC_ELEM_SLOT)
    {
        return NULL;
    }
    else if (category == 0u)
    {
        return (e->take == D_DESC_TAKE_NUMBER) ? "5"
             : (e->take == D_DESC_TAKE_TEXT)   ? "\"hello\"" : "frob";
    }
    else if ( (e->mode & D_DESC_MODE_NEW) ||
              (d_internal_desc_lr_commonest(lr->session, category,
                                            &lexicon) == NULL) )
    {
        memset(&made, 0, sizeof(made));
        made.lemma    = (category == D_DESC_CATEGORY_VERB) ? "frob"
                                                           : "blicket";
        made.category = (uint16_t)category;
        n             = d_desc_inflect(lr->session->language, &made,
                                       d_internal_desc_lr_form(
                                           lr->session->language, category,
                                           e->want),
                                       lr->word, sizeof(lr->word));

        return ( (n == 0u) || (n >= sizeof(lr->word)) ) ? NULL : lr->word;
    }
    else
    {
        entry = d_internal_desc_lr_commonest(lr->session, category,
                                             &lexicon);
    }

    if ( (entry == NULL) || (lexicon == NULL) ||
         (d_desc_lexicon_form(lexicon, entry,
                              d_internal_desc_lr_form(lr->session->language,
                                                      category, e->want),
                              lr->word, sizeof(lr->word)) >=
          sizeof(lr->word)) )
    {
        return NULL;
    }

    return lr->word;
}

/*
d_internal_desc_lr_tables
  The LR tables of the lowered grammar, over the sentence's and the
question's categories (those a reading can use), and each table terminal's
own; D_DESC_BAD_TEXT with why when parsegen made none.
*/
static int
d_internal_desc_lr_tables(
    struct dj_desc_lr* _lr
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;
    struct dj_parsegen_lr_options   options;
    struct dj_arena                 scratch;
    const char*                     starts[2];
    uint32_t                        count = 0;
    uint32_t                        t;
    int                             built;

    memset(&options, 0, sizeof(options));

    if (d_internal_desc_lr_usable(_lr, g->sentence))
    {
        starts[count++] = d_desc_symbol_text(_lr->session,
                                             g->categories[g->sentence]);
    }

    if (d_internal_desc_lr_usable(_lr, g->question))
    {
        starts[count++] = d_desc_symbol_text(_lr->session,
                                             g->categories[g->question]);
    }

    // a conflict's example is searched for once a pair of makers, by the
    // findings, not once a state and terminal; nor are declared ones noted
    options.kind        = (_lr->flags & D_DESC_LR_LALR) ? D_PARSEGEN_LR_LALR
                                                        : D_PARSEGEN_LR_IELR;
    options.flags       = D_PARSEGEN_LR_NO_EXAMPLES |
                          D_PARSEGEN_LR_QUIET_DECLARED;
    options.starts      = starts;
    options.start_count = count;
    options.example     = d_internal_desc_lr_example;
    options.example_ctx = _lr;

    if ( (count == 0u) || (d_arena_init(&scratch, NULL) != D_MEM_OK) )
    {
        snprintf(_lr->why, sizeof(_lr->why), "%s",
                 (count == 0u) ? "no sentence and no question to start from"
                               : "no memory");

        return (count == 0u) ? D_DESC_BAD_TEXT : D_DESC_NO_MEMORY;
    }

    // -1 with tables: a conflict no line declares, which findings say
    built = d_parsegen_lr_build(&_lr->lowered, &options, &_lr->arena,
                                &scratch, &_lr->tables, &_lr->sink);
    d_arena_release(&scratch);
    (void)built;

    if (_lr->tables == NULL)
    {
        return D_DESC_BAD_TEXT;
    }

    _lr->by_table = (uint32_t*)malloc(sizeof(uint32_t) *
                                      (_lr->tables->terminal_count + 1u));

    for (t = 0; (_lr->by_table != NULL) && (t < _lr->tables->terminal_count);
         ++t)
    {
        const char*   name = d_parsegen_tables_symbol_name(_lr->tables, t);
        size_t        k;

        for (k = 0; (k < _lr->terminal_count) &&
                    ( (_lr->terminals[k].name == NULL) ||
                      (strcmp(_lr->terminals[k].name, name) != 0) ); ++k)
        {
        }

        _lr->by_table[t] = (k < _lr->terminal_count)
                               ? (uint32_t)k : D_INTERNAL_DESC_LR_NONE;
    }

    return (_lr->by_table != NULL) ? D_DESC_OK : D_DESC_NO_MEMORY;
}


//==============================================================================
// 6.  FINDINGS
//==============================================================================

/*
d_internal_desc_lr_find
  One finding more: a line's (_x, with its text and line) or a conflict's
or a construction's (_x NULL). Its strings are kept.
*/
static int
d_internal_desc_lr_find(
    struct dj_desc_lr*             _lr,
    unsigned                       _kind,
    const struct dj_desc_expect*   _x,
    const char*                    _first,
    const char*                    _second,
    const char*                    _words
)
{
    struct dj_desc_lr_finding*   grown;
    struct dj_desc_lr_finding*   f;

    grown = (struct dj_desc_lr_finding*)d_internal_desc_lr_grow(
                _lr->findings, &_lr->finding_capacity, _lr->finding_count,
                sizeof(*grown));

    if (grown == NULL)
    {
        return -1;
    }

    _lr->findings = grown;
    f             = &grown[_lr->finding_count++];
    memset(f, 0, sizeof(*f));
    f->kind   = _kind;
    f->text   = (_x != NULL) ? _x->text : 0u;
    f->line   = (_x != NULL) ? _x->line : 0u;
    f->first  = (_first != NULL) ? d_internal_desc_lr_keep(_lr, _first)
                                 : NULL;
    f->second = (_second != NULL) ? d_internal_desc_lr_keep(_lr, _second)
                                  : NULL;
    f->words  = (_words != NULL) ? d_internal_desc_lr_keep(_lr, _words)
                                 : NULL;

    return ( ( (_first != NULL) && (f->first == NULL) ) ||
             ( (_second != NULL) && (f->second == NULL) ) ||
             ( (_words != NULL) && (f->words == NULL) ) ) ? -1 : 0;
}

// a production's maker, for a conflict: its construction's name or its
// piece's; "shift" for none
static const char*
d_internal_desc_lr_maker(
    const struct dj_desc_lr*   _lr,
    uint32_t                   _production
)
{
    return (_production == D_PARSEGEN_LR_NONE)
               ? "shift" : d_desc_lr_label(_lr, (unsigned)_production);
}

// one conflict of the grammar's own: its makers, ordered, and whether it is
// declared
struct dj_internal_desc_lr_row
{
    const char*   first;
    const char*   second;
    uint32_t      declared;
    uint32_t      terminal;
    uint32_t      conflict;
};

static int
d_internal_desc_lr_by_row(
    const void*   _a,
    const void*   _b
)
{
    const struct dj_internal_desc_lr_row* a =
        (const struct dj_internal_desc_lr_row*)_a;
    const struct dj_internal_desc_lr_row* b =
        (const struct dj_internal_desc_lr_row*)_b;
    int                                   c;

    if (a->declared != b->declared)
    {
        return (a->declared < b->declared) ? -1 : 1;
    }

    if ( ((c = strcmp(a->first, b->first)) != 0) ||
         ((c = strcmp(a->second, b->second)) != 0) )
    {
        return c;
    }

    if (a->terminal != b->terminal)
    {
        return (a->terminal < b->terminal) ? -1 : 1;
    }

    return (a->conflict < b->conflict) ? -1
         : (a->conflict > b->conflict) ? 1 : 0;
}

/*
d_internal_desc_lr_rows
  The grammar's own conflicts as rows, in order: by whether declared, then
by their makers, then by terminal; each expect word a declaration answers
marked. Returns how many, or -1 with no memory.
*/
static long
d_internal_desc_lr_rows(
    struct dj_desc_lr*                  _lr,
    struct dj_internal_desc_lr_row**    _rows
)
{
    const struct dj_desc_grammar*        g = &_lr->session->grammar;
    const struct dj_parsegen_conflict*   c;
    struct dj_internal_desc_lr_row*      r;
    const struct dj_internal_desc_lr_said*   s;
    long                                 n = 0;
    uint32_t                             i;

    *_rows = (struct dj_internal_desc_lr_row*)malloc(
                 sizeof(**_rows) * (_lr->tables->conflict_count + 1u));

    if (*_rows == NULL)
    {
        return -1;
    }

    for (i = 0; i < _lr->tables->conflict_count; ++i)
    {
        c = &_lr->tables->conflicts[i];

        if (!c->own)
        {
            continue;
        }

        r           = &(*_rows)[n++];
        r->first    = d_internal_desc_lr_maker(_lr, c->first);
        r->second   = d_internal_desc_lr_maker(_lr, c->second);
        r->declared = (c->declared != D_PARSEGEN_LR_NONE) ? 1u : 0u;
        r->terminal = c->terminal;
        r->conflict = i;

        if ( (c->second != D_PARSEGEN_LR_NONE) &&
             (strcmp(r->first, r->second) > 0) )
        {
            r->first  = r->second;
            r->second = d_internal_desc_lr_maker(_lr, c->first);
        }

        if ( r->declared && (c->declared < _lr->said_count) )
        {
            s = &_lr->said[c->declared];
            _lr->answered[g->expects[s->expect].words + s->word] = 1;
        }
    }

    qsort(*_rows, (size_t)n, sizeof(**_rows), d_internal_desc_lr_by_row);

    return n;
}

/*
d_internal_desc_lr_example_of
  A conflict's counterexample as parsegen writes it, its words the
session's, kept; NULL when none was found within the search's budget.
*/
static const char*
d_internal_desc_lr_example_of(
    struct dj_desc_lr*   _lr,
    uint32_t             _conflict
)
{
    struct dj_parsegen_counterexample   example;
    size_t                              need;
    char*                               text;

    if ( (d_parsegen_lr_counterexample(_lr->tables, _conflict, 0u,
                                       &_lr->arena, &example) != 0) ||
         !example.found )
    {
        return NULL;
    }

    need = d_parsegen_counterexample_render(_lr->tables, &example,
                                            d_internal_desc_lr_example, _lr,
                                            NULL, 0u);
    text = (char*)d_arena_allocate(&_lr->arena, need + 1u, 1u);

    if (text != NULL)
    {
        d_parsegen_counterexample_render(_lr->tables, &example,
                                         d_internal_desc_lr_example, _lr,
                                         text, need + 1u);
    }

    return text;
}

/*
d_internal_desc_lr_groups
  The grammar's own conflicts as findings, one for each pair of makers,
declared or not: its terminals, how many conflicts it is, and a sentence.
*/
static int
d_internal_desc_lr_groups(
    struct dj_desc_lr* _lr
)
{
    struct dj_internal_desc_lr_row*   rows;
    struct dj_desc_lr_finding*        f;
    char                              words[1024];
    size_t                            used;
    long                              n;
    long                              i;
    long                              j;

    if ((n = d_internal_desc_lr_rows(_lr, &rows)) < 0)
    {
        return -1;
    }

    for (i = 0; i < n; i = j)
    {
        for (used = 0, words[0] = '\0', j = i;
             (j < n) && (rows[j].declared == rows[i].declared) &&
             (strcmp(rows[j].first, rows[i].first) == 0) &&
             (strcmp(rows[j].second, rows[i].second) == 0); ++j)
        {
            if ( ( (j == i) || (rows[j].terminal != rows[j - 1].terminal) ) &&
                 (used < sizeof(words)) )
            {
                used += (size_t)snprintf(
                            words + used, sizeof(words) - used, "%s%s",
                            (used != 0u) ? " " : "",
                            d_parsegen_tables_symbol_name(_lr->tables,
                                                          rows[j].terminal));
            }
        }

        if (d_internal_desc_lr_find(_lr, rows[i].declared
                                             ? D_DESC_LR_DECLARED
                                             : D_DESC_LR_UNDECLARED,
                                    NULL, rows[i].first, rows[i].second,
                                    words) != 0)
        {
            free(rows);

            return -1;
        }

        f            = &_lr->findings[_lr->finding_count - 1u];
        f->conflicts = (unsigned)(j - i);
        f->example   = ( !rows[i].declared ||
                         (_lr->flags & D_DESC_LR_EXAMPLES) )
                           ? d_internal_desc_lr_example_of(_lr,
                                                           rows[i].conflict)
                           : NULL;
    }

    free(rows);

    return 0;
}

/*
d_internal_desc_lr_stale
  Each expect word no declaration answered, of a line whose names stand for
something: found.
*/
static int
d_internal_desc_lr_stale(
    struct dj_desc_lr* _lr
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;
    const struct dj_desc_expect*    x;
    size_t                          i;
    size_t                          w;

    for (i = 0; i < g->expect_count; ++i)
    {
        x = &g->expects[i];

        for (w = 0; !_lr->found[i] && (w < x->word_count); ++w)
        {
            if ( !_lr->answered[x->words + w] &&
                 (d_internal_desc_lr_find(
                      _lr, D_DESC_LR_STALE, x,
                      d_desc_symbol_text(_lr->session, x->first),
                      (x->second != 0u)
                          ? d_desc_symbol_text(_lr->session, x->second)
                          : "shift",
                      d_desc_symbol_text(_lr->session,
                                         g->expect_words[x->words + w])) !=
                  0) )
            {
                return -1;
            }
        }
    }

    return 0;
}

static int
d_internal_desc_lr_by_finding(
    const void*   _a,
    const void*   _b
)
{
    const struct dj_desc_lr_finding*   a = (const struct dj_desc_lr_finding*)
                                           _a;
    const struct dj_desc_lr_finding*   b = (const struct dj_desc_lr_finding*)
                                           _b;
    int                                c;

    if (a->kind != b->kind)
    {
        return (a->kind < b->kind) ? -1 : 1;
    }

    if ( (a->text != b->text) || (a->line != b->line) )
    {
        return ( (a->text < b->text) ||
                 ( (a->text == b->text) && (a->line < b->line) ) ) ? -1 : 1;
    }

    c = strcmp((a->first != NULL) ? a->first : "",
               (b->first != NULL) ? b->first : "");

    return (c != 0) ? c : strcmp((a->second != NULL) ? a->second : "",
                                 (b->second != NULL) ? b->second : "");
}

/*
d_internal_desc_lr_findings
  What the build found, after its tables: the conflicts, the stale words,
the constructions no reading can use; in order.
*/
static int
d_internal_desc_lr_findings(
    struct dj_desc_lr* _lr
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;
    size_t                          k;

    if ( (d_internal_desc_lr_groups(_lr) != 0) ||
         (d_internal_desc_lr_stale(_lr) != 0) )
    {
        return -1;
    }

    for (k = 0; k < g->count; ++k)
    {
        if ( !_lr->live[k] && (g->constructions[k].use != D_DESC_USE_SAY) &&
             (d_internal_desc_lr_find(
                  _lr, D_DESC_LR_UNREAD, NULL,
                  d_desc_symbol_text(_lr->session,
                                     g->constructions[k].name),
                  NULL, NULL) != 0) )
        {
            return -1;
        }
    }

    if (_lr->finding_count != 0u)
    {
        qsort(_lr->findings, _lr->finding_count, sizeof(*_lr->findings),
              d_internal_desc_lr_by_finding);
    }

    return 0;
}


//==============================================================================
// 7.  BUILDING
//==============================================================================

/*
d_internal_desc_lr_start
  What a build holds, made empty: its grammars, its sink, its arena, and room
for its constructions' and expect lines' marks.
*/
static int
d_internal_desc_lr_start(
    struct dj_desc_lr* _lr
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;

    _lr->live     = (uint8_t*)calloc(g->count + 1u, 1u);
    _lr->answered = (uint8_t*)calloc(g->expect_word_count + 1u, 1u);
    _lr->found    = (uint8_t*)calloc(g->expect_count + 1u, 1u);
    _lr->alts     = (int32_t*)malloc(sizeof(int32_t) * (g->count + 1u));

    if ( (_lr->live == NULL) || (_lr->answered == NULL) ||
         (_lr->found == NULL) || (_lr->alts == NULL) )
    {
        return -1;
    }

#if (D_INTERNAL_DESC_LR_HEAP == 1)
    if (d_arena_init(&_lr->arena, NULL) != D_MEM_OK)
    {
        return -1;
    }

    _lr->made |= D_INTERNAL_DESC_LR_MADE_ARENA;

    if (d_parse_diag_sink_init_heap(&_lr->sink, 64u, 1u << 14) != 0)
    {
        return -1;
    }

    _lr->made |= D_INTERNAL_DESC_LR_MADE_SINK;

    if (d_parsegen_grammar_init_heap(&_lr->grammar, 0u, 0u) != 0)
    {
        return -1;
    }

    _lr->made |= D_INTERNAL_DESC_LR_MADE_GRAMMAR;

    if (d_parsegen_grammar_init_heap(&_lr->lowered, 0u, 0u) != 0)
    {
        return -1;
    }

    _lr->made |= D_INTERNAL_DESC_LR_MADE_LOWERED;

    return 0;
#else
    return -1;
#endif
}

// the first error parsegen reported, as why, unless a reason is there
static void
d_internal_desc_lr_why(
    struct dj_desc_lr* _lr
)
{
    const struct dj_parse_diagnostic*   d;
    uint32_t                            i;

    for (i = 0; (_lr->why[0] == '\0') && (i < _lr->sink.count); ++i)
    {
        d = d_parse_diag_at(&_lr->sink, i);

        if ( (d != NULL) && (d->severity >= D_PARSE_SEVERITY_ERROR) )
        {
            snprintf(_lr->why, sizeof(_lr->why), "%s",
                     d_parse_diag_message(&_lr->sink, d));
        }
    }

    if (_lr->why[0] == '\0')
    {
        snprintf(_lr->why, sizeof(_lr->why), "parsegen refused it");
    }

    return;
}

/*
d_internal_desc_lr_make
  The grammar, its declarations, its lowering, its tables and its findings,
in turn; D_DESC_OK, or the first that failed.
*/
static int
d_internal_desc_lr_make(
    struct dj_desc_lr* _lr
)
{
    int   status;

    d_internal_desc_lr_live(_lr);

    if ( (d_parsegen_grammar_source(&_lr->grammar, "desc", 0) < 0) ||
         (d_internal_desc_lr_categories(_lr) != 0) )
    {
        d_internal_desc_lr_why(_lr);

        return D_DESC_BAD_TEXT;
    }

    if (d_internal_desc_lr_declare(_lr) != 0)
    {
        return D_DESC_NO_MEMORY;
    }

    if ( (d_parsegen_grammar_resolve(&_lr->grammar, &_lr->sink) != 0) ||
         (d_parsegen_lower(&_lr->grammar, &_lr->lowered, NULL,
                           &_lr->sink) != 0) )
    {
        d_internal_desc_lr_why(_lr);

        return D_DESC_BAD_TEXT;
    }

    status = d_internal_desc_lr_tables(_lr);

    if (status != D_DESC_OK)
    {
        d_internal_desc_lr_why(_lr);

        return status;
    }

    return (d_internal_desc_lr_findings(_lr) == 0) ? D_DESC_OK
                                                   : D_DESC_NO_MEMORY;
}

int
d_desc_lr_build(
    struct dj_desc*       _session,
    unsigned              _flags,
    struct dj_desc_lr**   _lr
)
{
    struct dj_desc_lr*   lr;

    if (_lr != NULL)
    {
        *_lr = NULL;
    }

    if ( (_session == NULL) || (_lr == NULL) ||
         (_flags & ~(D_DESC_LR_LALR | D_DESC_LR_EXAMPLES)) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    lr = (struct dj_desc_lr*)calloc(1u, sizeof(*lr));

    if (lr == NULL)
    {
        return D_DESC_NO_MEMORY;
    }

    lr->session = _session;
    lr->flags   = _flags;

    if (d_internal_desc_lr_start(lr) != 0)
    {
        d_desc_lr_free(lr);

        return (D_INTERNAL_DESC_LR_HEAP == 1) ? D_DESC_NO_MEMORY
                                              : D_DESC_BAD_ARGUMENT;
    }

    lr->status = d_internal_desc_lr_make(lr);

    if (lr->status == D_DESC_NO_MEMORY)
    {
        d_desc_lr_free(lr);

        return D_DESC_NO_MEMORY;
    }

    *_lr = lr;

    return lr->status;
}

void
d_desc_lr_free(
    struct dj_desc_lr* _lr
)
{
    if (_lr == NULL)
    {
        return;
    }

#if (D_INTERNAL_DESC_LR_HEAP == 1)
    if (_lr->made & D_INTERNAL_DESC_LR_MADE_LOWERED)
    {
        d_parsegen_grammar_release(&_lr->lowered);
    }

    if (_lr->made & D_INTERNAL_DESC_LR_MADE_GRAMMAR)
    {
        d_parsegen_grammar_release(&_lr->grammar);
    }

    if (_lr->made & D_INTERNAL_DESC_LR_MADE_SINK)
    {
        d_parse_diag_sink_release(&_lr->sink);
    }
#endif

    if (_lr->made & D_INTERNAL_DESC_LR_MADE_ARENA)
    {
        d_arena_release(&_lr->arena);
    }

    free(_lr->live);
    free(_lr->answered);
    free(_lr->found);
    free(_lr->alts);
    free(_lr->pieces);
    free(_lr->terminals);
    free(_lr->by_table);
    free(_lr->said);
    free(_lr->findings);
    free(_lr);

    return;
}


//==============================================================================
// 8.  WHAT IT MADE
//==============================================================================

size_t
d_desc_lr_findings(
    const struct dj_desc_lr*            _lr,
    const struct dj_desc_lr_finding**   _findings
)
{
    if (_findings != NULL)
    {
        *_findings = (_lr != NULL) ? _lr->findings : NULL;
    }

    return (_lr != NULL) ? _lr->finding_count : 0u;
}

size_t
d_desc_lr_failing(
    const struct dj_desc_lr* _lr
)
{
    size_t   n = 0;
    size_t   i;

    if (_lr == NULL)
    {
        return 0;
    }

    for (i = 0; i < _lr->finding_count; ++i)
    {
        n += (_lr->findings[i].kind != D_DESC_LR_DECLARED) ? 1u : 0u;
    }

    return n + ( (_lr->status != D_DESC_OK) ? 1u : 0u );
}

void
d_desc_lr_counts(
    const struct dj_desc_lr*    _lr,
    struct dj_desc_lr_counts*   _counts
)
{
    uint32_t   i;

    memset(_counts, 0, sizeof(*_counts));

    if (_lr == NULL)
    {
        return;
    }

    _counts->constructions = _lr->read;
    _counts->pieces        = _lr->piece_count;
    _counts->rules         = _lr->lowered.rule_count;

    if (_lr->tables != NULL)
    {
        _counts->productions = _lr->tables->production_count;
        _counts->terminals   = _lr->tables->terminal_count;
        _counts->states      = _lr->tables->state_count;
        _counts->undeclared  = _lr->tables->undeclared_count;

        for (i = 0; i < _lr->tables->conflict_count; ++i)
        {
            _counts->conflicts += _lr->tables->conflicts[i].own ? 1u : 0u;
        }
    }

    return;
}

const char*
d_desc_lr_label(
    const struct dj_desc_lr*   _lr,
    unsigned                   _production
)
{
    uint32_t   handle;

    if ( (_lr == NULL) || (_lr->tables == NULL) ||
         (_production >= _lr->tables->production_count) )
    {
        return "";
    }

    handle = _lr->tables->production_handle[_production];

    if ( (handle & D_INTERNAL_DESC_LR_PIECE) &&
         ( (handle & ~D_INTERNAL_DESC_LR_PIECE) < _lr->piece_count ) )
    {
        return _lr->pieces[handle & ~D_INTERNAL_DESC_LR_PIECE].name;
    }

    return (handle < _lr->session->grammar.count)
               ? d_desc_symbol_text(
                     _lr->session,
                     _lr->session->grammar.constructions[handle].name)
               : "";
}

const struct dj_parsegen_tables*
d_desc_lr_tables(
    const struct dj_desc_lr* _lr
)
{
    return (_lr != NULL) ? _lr->tables : NULL;
}

const struct dj_desc_elem*
d_desc_lr_terminal_elem(
    const struct dj_desc_lr*   _lr,
    uint32_t                   _terminal
)
{
    if ( (_lr == NULL) || (_lr->by_table == NULL) ||
         (_terminal >= _lr->tables->terminal_count) ||
         (_lr->by_table[_terminal] == D_INTERNAL_DESC_LR_NONE) )
    {
        return NULL;
    }

    return &_lr->terminals[_lr->by_table[_terminal]].elem;
}

const struct dj_desc_elem*
d_desc_lr_piece_elem(
    const struct dj_desc_lr*   _lr,
    uint32_t                   _handle
)
{
    if ( (_lr == NULL) || !(_handle & D_INTERNAL_DESC_LR_PIECE) ||
         ( (_handle & ~D_INTERNAL_DESC_LR_PIECE) >= _lr->piece_count ) )
    {
        return NULL;
    }

    return &_lr->session->grammar.elems[
        _lr->pieces[_handle & ~D_INTERNAL_DESC_LR_PIECE].elem];
}

size_t
d_desc_lr_bnf(
    const struct dj_desc_lr*   _lr,
    char*                      _out,
    size_t                     _capacity
)
{
    if ( (_out != NULL) && (_capacity != 0u) )
    {
        _out[0] = '\0';
    }

    return ( (_lr == NULL) ||
             !(_lr->made & D_INTERNAL_DESC_LR_MADE_LOWERED) )
               ? 0u
               : d_parsegen_bnf_render(&_lr->lowered, &_lr->grammar, _out,
                                       _capacity);
}


//==============================================================================
// 9.  THE REPORT
//==============================================================================

/*
d_internal_desc_lr_put
  Text after the *_length bytes written, as much as fits with its NUL, all
of it counted, as snprintf counts.
*/
static void
d_internal_desc_lr_put(
    char*         _out,
    size_t        _capacity,
    size_t*       _length,
    const char*   _format,
    ...
)
{
    va_list   args;
    int       n;

    va_start(args, _format);
    n = vsnprintf( ( (_out != NULL) && (*_length < _capacity) )
                       ? _out + *_length : NULL,
                   ( (_out != NULL) && (*_length < _capacity) )
                       ? _capacity - *_length : 0u,
                   _format, args);
    va_end(args);
    *_length += (n > 0) ? (size_t)n : 0u;

    return;
}

// a counterexample, each of its lines after four spaces
static void
d_internal_desc_lr_indent(
    const char*   _text,
    char*         _out,
    size_t        _capacity,
    size_t*       _length
)
{
    const char*   end;

    for (; *_text != '\0'; _text = (*end != '\0') ? end + 1 : end)
    {
        for (end = _text; (*end != '\0') && (*end != '\n'); ++end)
        {
        }

        d_internal_desc_lr_put(_out, _capacity, _length, "    %.*s\n",
                               (int)(end - _text), _text);
    }

    return;
}

/*
d_internal_desc_lr_write
  One finding as a paragraph: a conflict with its sentence, and the line
that would declare it; a line's finding after TEXT:LINE:.
*/
static void
d_internal_desc_lr_write(
    const struct dj_desc_lr_finding*   _f,
    const char*                        _text,
    char*                              _out,
    size_t                             _capacity,
    size_t*                            _length
)
{
    switch (_f->kind)
    {
        case D_DESC_LR_UNDECLARED:
        case D_DESC_LR_DECLARED:
            d_internal_desc_lr_put(_out, _capacity, _length,
                                   "%s: %s / %s on %s (%u in the tables)\n",
                                   (_f->kind == D_DESC_LR_DECLARED)
                                       ? "declared" : "not declared",
                                   _f->first, _f->second, _f->words,
                                   _f->conflicts);
            if ( (_f->example != NULL) ||
                 (_f->kind == D_DESC_LR_UNDECLARED) )
            {
                d_internal_desc_lr_indent((_f->example != NULL)
                                              ? _f->example
                                              : "(no example within the "
                                                "search's budget)",
                                          _out, _capacity, _length);
            }

            if (_f->kind == D_DESC_LR_UNDECLARED)
            {
                d_internal_desc_lr_put(_out, _capacity, _length,
                                       "    to declare it: expect %s %s on "
                                       "%s # why\n", _f->first, _f->second,
                                       _f->words);
            }

            break;

        case D_DESC_LR_STALE:
            d_internal_desc_lr_put(_out, _capacity, _length,
                                   "%s:%u: expect %s %s on %s: no such "
                                   "conflict is left\n", _text, _f->line,
                                   _f->first, _f->second, _f->words);
            break;

        case D_DESC_LR_NO_NAME:
            d_internal_desc_lr_put(_out, _capacity, _length,
                                   "%s:%u: %s: nothing the grammar reads has "
                                   "this name\n", _text, _f->line, _f->first);
            break;

        case D_DESC_LR_NO_TERMINAL:
            d_internal_desc_lr_put(_out, _capacity, _length,
                                   "%s:%u: %s: no terminal has this name\n",
                                   _text, _f->line, _f->words);
            break;

        default:
            d_internal_desc_lr_put(_out, _capacity, _length,
                                   "%s: no reading can use it: a category "
                                   "its pattern needs has no construction a "
                                   "reading can use\n", _f->first);
            break;
    }

    return;
}

size_t
d_desc_lr_report(
    const struct dj_desc_lr*   _lr,
    const char* const*         _texts,
    size_t                     _text_count,
    int                        _declared,
    char*                      _out,
    size_t                     _capacity
)
{
    const struct dj_desc_lr_finding*   f;
    char                               text[32];
    size_t                             length = 0;
    size_t                             i;

    if ( (_out != NULL) && (_capacity != 0u) )
    {
        _out[0] = '\0';
    }

    if (_lr == NULL)
    {
        return 0;
    }

    if (_lr->status != D_DESC_OK)
    {
        d_internal_desc_lr_put(_out, _capacity, &length, "no tables: %s\n",
                               _lr->why);
    }

    for (i = 0; i < _lr->finding_count; ++i)
    {
        f = &_lr->findings[i];

        if ( (f->kind == D_DESC_LR_DECLARED) && !_declared )
        {
            continue;
        }

        snprintf(text, sizeof(text), "text %u", f->text);
        d_internal_desc_lr_write(f,
                                 ( (_texts != NULL) &&
                                   (f->text < _text_count) )
                                     ? _texts[f->text] : text,
                                 _out, _capacity, &length);
    }

    return length;
}
