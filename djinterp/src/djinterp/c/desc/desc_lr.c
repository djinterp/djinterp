/*******************************************************************************
* djinterp [desc]                                                      desc_lr.c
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
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_lr.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_lr.h"  // corresponding header
// std
#include <stdarg.h>  // va_list
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf, vsnprintf
#include <stdlib.h>  // realloc, free, qsort
#include <string.h>  // memcpy, memset, strcmp, strlen
// djinterp
#include "./desc_internal.h"                                      // the engine
#include "../../../../inc/djinterp/modules/parse/c/diagnostic.h"  // sinks
#include "../../../../inc/djinterp/modules/parsegen/c/grammar.h"  // grammars
#include "../../../../inc/djinterp/modules/parsegen/c/lower.h"    // BNF
#include "../../../../inc/djinterp/modules/parsegen/c/lr.h"       // tables
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, uint8_t,
                                                       // uint16_t, uint32_t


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

// D_INTERNAL_DESC_LR_PIECE
//   constant: a piece's handle: this bit, and its number among the pieces.
#define D_INTERNAL_DESC_LR_PIECE    0x40000000u

// D_INTERNAL_DESC_LR_NONE
//   constant: "no terminal of ours", in by_table; no second maker, in a
// declaration.
#define D_INTERNAL_DESC_LR_NONE     0xFFFFFFFFu

// D_INTERNAL_DESC_LR_PARTS
//   constant: the most pieces in one run, and alternatives in one rule.
#define D_INTERNAL_DESC_LR_PARTS    128u

// D_INTERNAL_DESC_LR_HANDLES
//   constant: the most handles one expect name stands for (constructions may
// share a name).
#define D_INTERNAL_DESC_LR_HANDLES  16u

// D_INTERNAL_DESC_LR_NAME
//   constant: room for a piece's name, and the ".tail" of a list's helper.
#define D_INTERNAL_DESC_LR_NAME     ((size_t)D_CFG_DESC_LINE + 16u)

// dj_internal_desc_lr_piece
//   struct: a piece the build made a rule of.
struct dj_internal_desc_lr_piece
{
    const char*   name;   // its rule's name (d_desc_internal_piece_name)
    size_t        elem;   // the element it was first made from
};

// dj_internal_desc_lr_terminal
//   struct: a terminal, by its id in the grammar.
struct dj_internal_desc_lr_terminal
{
    const char*           name;  // its name
    struct dj_desc_elem   elem;  // the element it was first made from (the
                                 // article's, if any was the article)
};

// dj_internal_desc_lr_said
//   struct: a declaration's expect line and word.
struct dj_internal_desc_lr_said
{
    uint32_t   expect;  // its line, by its number among the grammar's
    uint32_t   word;    // its word's place among that line's words
    uint32_t   like;    // the like line that made it from that line, or
                        // D_INTERNAL_DESC_LR_NONE (DS143 A)
};

// dj_desc_lr
//   struct: a build: the grammar as parsegen's, its tables and findings,
// and what it took to make them.
struct dj_desc_lr
{
    struct dj_desc*                         session;   // the grammar's
    unsigned                                flags;     // D_DESC_LR_*
    int                                     status;    // the build's
    int                                     made;      // what to release,
                                                       // D_INTERNAL_DESC_LR_
                                                       // MADE_*
    struct dj_parsegen_grammar              grammar;   // as desc wrote it
    struct dj_parsegen_grammar              lowered;   // in BNF
    struct dj_parse_diag_sink               sink;      // what parsegen said
    struct dj_arena                         arena;     // tables, names,
                                                       // examples
    const struct dj_parsegen_tables*        tables;    // the LR tables
    uint8_t*                                live;      // each construction:
                                                       // 1 when a reading
                                                       // can use it
    size_t                                  read;      // how many are live
    struct dj_internal_desc_lr_piece*       pieces;    // the pieces made
    size_t                                  piece_count;
    size_t                                  piece_capacity;
    struct dj_internal_desc_lr_terminal*    terminals; // by grammar id
    size_t                                  terminal_count;
    size_t                                  terminal_capacity;
    uint32_t*                               by_table;  // a table terminal's
                                                       // place in terminals
    struct dj_internal_desc_lr_said*        said;      // by declaration
    size_t                                  said_count;
    size_t                                  said_capacity;
    uint8_t*                                answered;  // each expect word: 1
                                                       // when declared
    uint8_t*                                found;     // each expect line: 1
                                                       // when found wanting
    uint8_t*                                liked;     // each like line: 1
                                                       // when it declared one
                                                       // (DS143 A)
    struct dj_desc_lr_finding*              findings;  // what it found
    size_t                                  finding_count;
    size_t                                  finding_capacity;
    int32_t*                                alts;      // a category's
                                                       // productions
    char                                    why[256];  // why it was refused
    char                                    word[128]; // the example hook's
};

// D_INTERNAL_DESC_LR_MADE_GRAMMAR
//   constant: a `made` bit: the grammar is to be released.
#define D_INTERNAL_DESC_LR_MADE_GRAMMAR   0x01

// D_INTERNAL_DESC_LR_MADE_LOWERED
//   constant: a `made` bit: the lowered grammar is.
#define D_INTERNAL_DESC_LR_MADE_LOWERED   0x02

// D_INTERNAL_DESC_LR_MADE_SINK
//   constant: a `made` bit: the sink is.
#define D_INTERNAL_DESC_LR_MADE_SINK      0x04

// D_INTERNAL_DESC_LR_MADE_ARENA
//   constant: a `made` bit: the arena is.
#define D_INTERNAL_DESC_LR_MADE_ARENA     0x08

/**
 * @brief An array with room for one more after _count, grown when it has none,
 *        to twice its capacity (32 at least).
 *
 * @param[in]     _array     the array, or `NULL` for none yet.
 * @param[in,out] _capacity  its capacity in items; set when it grows.
 * @param[in]     _count     the items it holds.
 * @param[in]     _size      an item's size in bytes.
 * @return the array (moved, perhaps), or `NULL` with the old one kept when it
 *         cannot grow.
 */
static void*
d_internal_desc_lr_grow(
    void*   _array,
    size_t* _capacity,
    size_t  _count,
    size_t  _size
)
{
    // room enough: the array as it is
    if ( (_array != NULL) &&
         (_count < *_capacity) )
    {
        return _array;
    }

    const size_t capacity = (*_capacity < 16u) ? 32u : *_capacity * 2u;
    void* grown = realloc(_array,
                          capacity * _size);

    // grown: the new capacity kept
    if (grown != NULL)
    {
        *_capacity = capacity;
    }

    return grown;
}

/**
 * @brief A string kept as long as the build, in its arena.
 *
 * @param[in,out] _lr    the build.
 * @param[in]     _text  the string.
 * @return the copy, or `NULL` with no memory.
 */
static const char*
d_internal_desc_lr_keep(
    struct dj_desc_lr* _lr,
    const char*        _text
)
{
    return d_arena_duplicate_string(&_lr->arena,
                                    _text);
}

/**
 * @brief Refuses the build with why, unless a reason is there already.
 *
 * @param[in,out] _lr    the build: its why.
 * @param[in]     _what  what is wrong.
 * @param[in]     _name  what it is wrong with; 120 bytes of it at most are
 *                       kept.
 * @return D_PARSEGEN_NO_NODE, so a node's maker can answer with it.
 */
static int32_t
d_internal_desc_lr_refuse(
    struct dj_desc_lr* _lr,
    const char*        _what,
    const char*        _name
)
{
    // the first reason refused is the one kept
    if (_lr->why[0] == '\0')
    {
        snprintf(_lr->why,
                 sizeof(_lr->why),
                 "%s: %.120s",
                 _what,
                 _name);
    }

    return D_PARSEGEN_NO_NODE;
}


//==============================================================================
// 2.  WHAT A READING CAN USE
//==============================================================================

/**
 * @brief Whether a reading can use every category a construction's pattern
 *        needs: each slot and list of a category, but a {many X}'s, which may
 *        read none. No [ ] holds a slot, so every one of them is needed.
 *
 * @param[in] _g       the grammar.
 * @param[in] _x       the construction.
 * @param[in] _usable  each category: 1 when a reading can use one of its
 *                     constructions.
 * @return 1 when it can, else 0.
 */
static int
d_internal_desc_lr_needs(
    const struct dj_desc_grammar*      _g,
    const struct dj_desc_construction* _x,
    const uint8_t*                     _usable
)
{
    // each element of the pattern
    for (size_t i = _x->lo; i < _x->hi; ++i)
    {
        const struct dj_desc_elem* e = &_g->elems[i];

        // a slot or list of a category no reading can use
        if ( ( (e->type == D_DESC_ELEM_SLOT) ||
               (e->type == D_DESC_ELEM_LIST) )  &&
             (e->take & D_DESC_TAKE_CATEGORY)   &&
             (!_usable[e->take & 0xFFu]) )
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Which constructions a reading can use: each one read (not say) whose
 *        needed categories have a construction a reading can use, until no more
 *        do.
 *
 * @param[in,out] _lr  the build: its live marks and their count are set.
 */
static void
d_internal_desc_lr_live(
    struct dj_desc_lr* _lr
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;
    uint8_t                         usable[D_DESC_CATEGORIES_MOST] = { 0 };
    int                             more = 1;

    memset(usable,
           0,
           sizeof(usable));
    memset(_lr->live,
           0,
           g->count + 1u);
    _lr->read = 0;

    // until a round marks no more
    while (more)
    {
        more = 0;

        // each construction not yet live
        for (size_t k = 0; k < g->count; ++k)
        {
            // live already, said only, or needing a category none can fill
            if ( (_lr->live[k])                               ||
                 (g->constructions[k].use == D_DESC_USE_SAY)  ||
                 (!d_internal_desc_lr_needs(g,
                                            &g->constructions[k],
                                            usable)) )
            {
                continue;
            }

            _lr->live[k] = 1;
            ++_lr->read;
            more = ( (more) ||
                     (!usable[g->constructions[k].category]) );
            usable[g->constructions[k].category] = 1;
        }
    }

    return;
}

/**
 * @brief Whether a category has a construction a reading can use.
 *
 * @param[in] _lr        the build, its live marks set.
 * @param[in] _category  the category.
 * @return 1 when it has, else 0.
 */
static int
d_internal_desc_lr_usable(
    const struct dj_desc_lr* _lr,
    unsigned                 _category
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;

    // each live construction, for one of the category
    for (size_t k = 0; k < g->count; ++k)
    {
        if ( (_lr->live[k]) &&
             (g->constructions[k].category == _category) )
        {
            return 1;
        }
    }

    return 0;
}


//==============================================================================
// 3.  TERMINALS AND PIECES
//==============================================================================

/**
 * @brief The terminal an element is - a word, a mark, the article, a word slot,
 *        a lemma - as a new token node, named as d_desc_internal_terminal_name
 *        names it. The first element of each name is kept, or the article's:
 *        "a" takes "an" too.
 *
 * @param[in,out] _lr  the build: its grammar and terminals.
 * @param[in]     _e   the element.
 * @return the node, or D_PARSEGEN_NO_NODE with why.
 */
static int32_t
d_internal_desc_lr_token(
    struct dj_desc_lr*         _lr,
    const struct dj_desc_elem* _e
)
{
    struct dj_internal_desc_lr_terminal*   grown = NULL;
    char                                   name[256] = { 0 };
    size_t                                 id = 0u;

    const size_t n = d_desc_internal_terminal_name(_lr->session,
                                                   _e,
                                                   name,
                                                   sizeof(name));

    // no name, or one too long for a terminal
    if ( (n == 0u) ||
         (n >= sizeof(name)) )
    {
        return d_internal_desc_lr_refuse(_lr,
                                         "no terminal's name",
                                         name);
    }

    const int32_t node = d_parsegen_token_named(&_lr->grammar,
                                                name);
    const struct dj_parsegen_node* made = d_parsegen_node_at(&_lr->grammar,
                                                             node);

    // no terminal made
    if ( (made == NULL) ||
         (made->a < 0) )
    {
        return d_internal_desc_lr_refuse(_lr,
                                         "a terminal refused",
                                         name);
    }

    // the terminals' list, grown to hold this one
    for (id = (size_t)made->a;
         _lr->terminal_count <= id;
         ++_lr->terminal_count)
    {
        grown = (struct dj_internal_desc_lr_terminal*)d_internal_desc_lr_grow(
                    _lr->terminals,
                    &_lr->terminal_capacity,
                    _lr->terminal_count,
                    sizeof(*grown));

        // no memory for it
        if (grown == NULL)
        {
            return d_internal_desc_lr_refuse(_lr,
                                             "no memory",
                                             name);
        }

        _lr->terminals = grown;
        memset(&grown[_lr->terminal_count],
               0,
               sizeof(*grown));
    }

    // a terminal named the first time it is used
    if (_lr->terminals[id].name == NULL)
    {
        _lr->terminals[id].name = d_internal_desc_lr_keep(_lr,
                                                          name);
        _lr->terminals[id].elem = *_e;
    }
    else if (_e->type == D_DESC_ELEM_ART)
    {
        _lr->terminals[id].elem = *_e;
    }

    return (_lr->terminals[id].name != NULL)
               ? node : d_internal_desc_lr_refuse(_lr,
                                                  "no memory",
                                                  name);
}

/**
 * @brief The rule a piece is, made the first time its name is met, as a new
 *        reference to it.
 *
 * @note A piece's productions take its handle, D_INTERNAL_DESC_LR_PIECE and its
 *       number among the pieces.
 *
 * @param[in,out] _lr     the build.
 * @param[in]     _index  the piece's first element in the grammar.
 * @return the reference, or D_PARSEGEN_NO_NODE with why.
 */
static int32_t
d_internal_desc_lr_piece(
    struct dj_desc_lr* _lr,
    size_t             _index
);

/**
 * @brief One piece of a pattern as a new node: a terminal; a category, by its
 *        rule's name; any other piece, by the rule it is.
 *
 * @param[in,out] _lr     the build.
 * @param[in]     _e      the piece's element.
 * @param[in]     _index  its place in the grammar, for a piece of its own.
 * @return the node, or D_PARSEGEN_NO_NODE with why.
 */
static int32_t
d_internal_desc_lr_atom(
    struct dj_desc_lr*         _lr,
    const struct dj_desc_elem* _e,
    size_t                     _index
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;

    // a slot, a lemma, a word, or a piece
    switch (_e->type)
    {
        case D_DESC_ELEM_SLOT:
            // a slot that takes a category: that category's rule
            if (_e->take & D_DESC_TAKE_CATEGORY)
            {
                return d_parsegen_ref(&_lr->grammar,
                                      d_desc_symbol_text(
                                          _lr->session,
                                          g->categories[_e->take & 0xFFu]));
            }

            return d_internal_desc_lr_token(_lr,
                                            _e);

        case D_DESC_ELEM_LIT:
        case D_DESC_ELEM_ART:
        case D_DESC_ELEM_LEMMA:
            return d_internal_desc_lr_token(_lr,
                                            _e);

        default:
            return d_internal_desc_lr_piece(_lr,
                                            _index);
    }
}

/**
 * @brief What a {many X} or a list takes, as a slot of its own, agreeing with
 *        nothing.
 *
 * @param[in,out] _lr  the build.
 * @param[in]     _e   the {many X} or the list.
 * @return the node, or D_PARSEGEN_NO_NODE with why.
 */
static int32_t
d_internal_desc_lr_item(
    struct dj_desc_lr*         _lr,
    const struct dj_desc_elem* _e
)
{
    struct dj_desc_elem   item = *_e;

    item.type  = D_DESC_ELEM_SLOT;
    item.agree = 0;

    return d_internal_desc_lr_atom(_lr,
                                   &item,
                                   0u);
}

/**
 * @brief A word an element holds - a list's conjunction or separator, an
 *        agreement's form - as a terminal.
 *
 * @param[in,out] _lr      the build.
 * @param[in]     _symbol  the word.
 * @return the node, or D_PARSEGEN_NO_NODE with why.
 */
static int32_t
d_internal_desc_lr_word(
    struct dj_desc_lr* _lr,
    uint32_t           _symbol
)
{
    struct dj_desc_elem   lit = { 0 };

    memset(&lit,
           0,
           sizeof(lit));
    lit.type   = D_DESC_ELEM_LIT;
    lit.symbol = _symbol;

    return d_internal_desc_lr_token(_lr,
                                    &lit);
}

/**
 * @brief Nodes in order as one sequence, with a handle: one production; none of
 *        them for the empty one.
 *
 * @param[in,out] _lr      the build.
 * @param[in]     _parts   the nodes.
 * @param[in]     _count   how many.
 * @param[in]     _handle  the production's handle.
 * @return the production, or D_PARSEGEN_NO_NODE when any of the nodes is.
 */
static int32_t
d_internal_desc_lr_sequence(
    struct dj_desc_lr* _lr,
    const int32_t*     _parts,
    uint32_t           _count,
    uint32_t           _handle
)
{
    // each part must have been made
    for (uint32_t i = 0; i < _count; ++i)
    {
        if (_parts[i] == D_PARSEGEN_NO_NODE)
        {
            return D_PARSEGEN_NO_NODE;
        }
    }

    const int32_t node = (_count == 0u) ? d_parsegen_empty(&_lr->grammar)
                                        : d_parsegen_sequence(&_lr->grammar,
                                                              _parts,
                                                              _count);

    return (node == D_PARSEGEN_NO_NODE)
               ? D_PARSEGEN_NO_NODE
               : d_parsegen_handle(&_lr->grammar,
                                   node,
                                   _handle);
}

/**
 * @brief Elements _lo to _hi as one production with a handle: each piece's node
 *        in turn, none for an empty run.
 *
 * @param[in,out] _lr      the build.
 * @param[in]     _lo      the first element.
 * @param[in]     _hi      one past the last.
 * @param[in]     _handle  the production's handle.
 * @return the production, or D_PARSEGEN_NO_NODE with why: more than
 *         D_INTERNAL_DESC_LR_PARTS pieces among them.
 */
static int32_t
d_internal_desc_lr_run(
    struct dj_desc_lr* _lr,
    size_t             _lo,
    size_t             _hi,
    uint32_t           _handle
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;
    int32_t                         parts[D_INTERNAL_DESC_LR_PARTS] = { 0 };
    uint32_t                        count = 0;

    // each piece of the run, a part
    for (size_t i = _lo;
         i < _hi;
         i = d_desc_internal_piece_end(g,
                                       i))
    {
        // a run of too many pieces
        if (count == D_INTERNAL_DESC_LR_PARTS)
        {
            return d_internal_desc_lr_refuse(_lr,
                                             "a pattern of too many "
                                             "pieces",
                                             "");
        }

        parts[count++] = d_internal_desc_lr_atom(_lr,
                                                 &g->elems[i],
                                                 i);
    }

    return d_internal_desc_lr_sequence(_lr,
                                       parts,
                                       count,
                                       _handle);
}

/**
 * @brief A rule of alternatives, added to the grammar.
 *
 * @param[in,out] _lr     the build.
 * @param[in]     _name   the rule's name.
 * @param[in]     _alts   its alternatives.
 * @param[in]     _count  how many.
 * @param[in]     _flags  parsegen's rule flags.
 * @return 0, or -1 and no rule when any alternative is D_PARSEGEN_NO_NODE, or
 *         with why when parsegen refuses it.
 */
static int
d_internal_desc_lr_rule(
    struct dj_desc_lr* _lr,
    const char*        _name,
    const int32_t*     _alts,
    uint32_t           _count,
    uint16_t           _flags
)
{
    // each alternative must have been made
    for (uint32_t i = 0; i < _count; ++i)
    {
        if (_alts[i] == D_PARSEGEN_NO_NODE)
        {
            return -1;
        }
    }

    const int32_t body = d_parsegen_unordered(&_lr->grammar,
                                              _alts,
                                              _count);

    // a rule with no body, or one the grammar refused
    if ( (body == D_PARSEGEN_NO_NODE) ||
         (d_parsegen_rule_add(&_lr->grammar,
                              _name,
                              body,
                              _flags) != 0) )
    {
        d_internal_desc_lr_refuse(_lr,
                                  "a rule refused",
                                  _name);

        return -1;
    }

    return 0;
}

/**
 * @brief A list's tail rule, {list X w}.tail: w and X; the separator, w and
 *        X; or the separator, X and the tail - right recursive, so that lists
 *        over one X with another w need not part before w comes.
 *
 * @param[in,out] _lr      the build.
 * @param[in]     _e       the list.
 * @param[in]     _tail    the tail rule's name.
 * @param[in]     _handle  its productions' handle.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_lr_tail(
    struct dj_desc_lr*         _lr,
    const struct dj_desc_elem* _e,
    const char*                _tail,
    uint32_t                   _handle
)
{
    int32_t   alts[3] = { 0 };
    int32_t   p[3] = { 0 };

    p[0]    = d_internal_desc_lr_word(_lr,
                                      _e->symbol);
    p[1]    = d_internal_desc_lr_item(_lr,
                                      _e);
    alts[0] = d_internal_desc_lr_sequence(_lr,
                                          p,
                                          2u,
                                          _handle);
    p[0]    = d_internal_desc_lr_word(_lr,
                                      _e->separator);
    p[1]    = d_internal_desc_lr_word(_lr,
                                      _e->symbol);
    p[2]    = d_internal_desc_lr_item(_lr,
                                      _e);
    alts[1] = d_internal_desc_lr_sequence(_lr,
                                          p,
                                          3u,
                                          _handle);
    p[0]    = d_internal_desc_lr_word(_lr,
                                      _e->separator);
    p[1]    = d_internal_desc_lr_item(_lr,
                                      _e);
    p[2]    = d_parsegen_ref(&_lr->grammar,
                             _tail);
    alts[2] = d_internal_desc_lr_sequence(_lr,
                                          p,
                                          3u,
                                          _handle);

    return d_internal_desc_lr_rule(_lr,
                                   _tail,
                                   alts,
                                   3u,
                                   D_PARSEGEN_RULE_GENERATED);
}

/**
 * @brief A list's productions. {join X w}: X w X, or the join, w and X - left
 *        recursive, since w is read before anything is reduced. {list X w}: X
 *        and its tail (d_internal_desc_lr_tail), and X alone for list1.
 *
 * @param[in,out] _lr      the build.
 * @param[in]     _e       the list.
 * @param[in]     _name    its rule's name.
 * @param[in]     _handle  its productions' handle.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_lr_list(
    struct dj_desc_lr*         _lr,
    const struct dj_desc_elem* _e,
    const char*                _name,
    uint32_t                   _handle
)
{
    char       tail[D_INTERNAL_DESC_LR_NAME] = { 0 };
    int32_t    alts[3] = { 0 };
    int32_t    p[3] = { 0 };
    uint32_t   count = 0;
    size_t     n     = strlen(_name);

    // no room for the tail rule's name
    if (n + sizeof(".tail") > sizeof(tail))
    {
        d_internal_desc_lr_refuse(_lr,
                                  "a piece's name too long",
                                  _name);

        return -1;
    }

    memcpy(tail,
           _name,
           n);
    memcpy(tail + n,
           ".tail",
           sizeof(".tail"));

    // a list joined by its own word: item word item, and list word item
    if (_e->symbol == _e->separator)
    {
        p[0]          = d_internal_desc_lr_item(_lr,
                                                _e);
        p[1]          = d_internal_desc_lr_word(_lr,
                                                _e->symbol);
        p[2]          = d_internal_desc_lr_item(_lr,
                                                _e);
        alts[count++] = d_internal_desc_lr_sequence(_lr,
                                                    p,
                                                    3u,
                                                    _handle);
        p[0]          = d_parsegen_ref(&_lr->grammar,
                                       _name);
        p[1]          = d_internal_desc_lr_word(_lr,
                                                _e->symbol);
        p[2]          = d_internal_desc_lr_item(_lr,
                                                _e);
        alts[count++] = d_internal_desc_lr_sequence(_lr,
                                                    p,
                                                    3u,
                                                    _handle);
    }
    else
    {
        if (d_internal_desc_lr_tail(_lr,
                                    _e,
                                    tail,
                                    _handle) != 0)
        {
            return -1;
        }

        p[0]          = d_internal_desc_lr_item(_lr,
                                                _e);
        p[1]          = d_parsegen_ref(&_lr->grammar,
                                       tail);
        alts[count++] = d_internal_desc_lr_sequence(_lr,
                                                    p,
                                                    2u,
                                                    _handle);
    }

    // a list that may hold one item: that item alone
    if (_e->mode & D_DESC_MODE_ONE)
    {
        p[0]          = d_internal_desc_lr_item(_lr,
                                                _e);
        alts[count++] = d_internal_desc_lr_sequence(_lr,
                                                    p,
                                                    1u,
                                                    _handle);
    }

    return d_internal_desc_lr_rule(_lr,
                                   _name,
                                   alts,
                                   count,
                                   0u);
}

/**
 * @brief A choice's rule, {a|b c}: each run of words, the alternatives split
 *        at the empty words between them.
 *
 * @param[in,out] _lr      the build.
 * @param[in]     _e       the choice.
 * @param[in]     _name    its rule's name.
 * @param[in]     _handle  its productions' handle.
 * @return 0, or -1 with why: past D_INTERNAL_DESC_LR_PARTS choices.
 */
static int
d_internal_desc_lr_choice(
    struct dj_desc_lr*         _lr,
    const struct dj_desc_elem* _e,
    const char*                _name,
    uint32_t                   _handle
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;
    int32_t                         alts[D_INTERNAL_DESC_LR_PARTS] = { 0 };
    uint32_t                        count = 0;
    size_t                          lo = _e->lo;

    // each word of the choice; an empty one ends an alternative
    for (size_t i = _e->lo; i <= _e->hi; ++i)
    {
        // inside an alternative: on to its end
        if ( (i < _e->hi) &&
             (!( (g->elems[i].type == D_DESC_ELEM_LIT) &&
                 (g->elems[i].symbol == 0u) )) )
        {
            continue;
        }

        // a choice of too many alternatives
        if (count == D_INTERNAL_DESC_LR_PARTS)
        {
            d_internal_desc_lr_refuse(_lr,
                                      "too many choices",
                                      _name);

            return -1;
        }

        alts[count++] = d_internal_desc_lr_run(_lr,
                                               lo,
                                               i,
                                               _handle);
        lo            = i + 1u;
    }

    return d_internal_desc_lr_rule(_lr,
                                   _name,
                                   alts,
                                   count,
                                   0u);
}

/**
 * @brief A piece's rule: [x] none, or x; {a|b c} each run of words
 *        (d_internal_desc_lr_choice); {is|are@1} each form; {many X} none, or
 *        the many and X; a list (d_internal_desc_lr_list).
 *
 * @note A {many X} whose X no reading can use is a run of none.
 *
 * @param[in,out] _lr      the build.
 * @param[in]     _index   the piece's element in the grammar.
 * @param[in]     _name    its rule's name.
 * @param[in]     _handle  its productions' handle.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_lr_body(
    struct dj_desc_lr* _lr,
    size_t             _index,
    const char*        _name,
    uint32_t           _handle
)
{
    const struct dj_desc_elem*   e = &_lr->session->grammar.elems[_index];
    int32_t                      alts[2] = { 0 };
    int32_t                      p[2] = { 0 };
    uint32_t                     count = 0;

    p[0] = D_PARSEGEN_NO_NODE;
    p[1] = D_PARSEGEN_NO_NODE;

    // a piece: [ ], a choice, a list, or a run
    switch (e->type)
    {
        case D_DESC_ELEM_OPT:
            alts[count++] = d_internal_desc_lr_sequence(_lr,
                                                        p,
                                                        0u,
                                                        _handle);
            alts[count++] = d_internal_desc_lr_run(_lr,
                                                   e->lo,
                                                   e->hi,
                                                   _handle);
            break;

        case D_DESC_ELEM_ALT:
            return d_internal_desc_lr_choice(_lr,
                                             e,
                                             _name,
                                             _handle);

        case D_DESC_ELEM_AGREE:
            p[0]          = d_internal_desc_lr_word(_lr,
                                                    e->symbol);
            alts[count++] = d_internal_desc_lr_sequence(_lr,
                                                        p,
                                                        1u,
                                                        _handle);
            p[0]          = d_internal_desc_lr_word(_lr,
                                                    e->separator);
            alts[count++] = d_internal_desc_lr_sequence(_lr,
                                                        p,
                                                        1u,
                                                        _handle);
            break;

        case D_DESC_ELEM_MANY:
            alts[count++] = d_internal_desc_lr_sequence(_lr,
                                                        p,
                                                        0u,
                                                        _handle);

            // X with no construction to read: a run of none
            if ( (!(e->take & D_DESC_TAKE_CATEGORY)) ||
                 (d_internal_desc_lr_usable(_lr,
                                            e->take & 0xFFu)) )
            {
                p[0]          = d_parsegen_ref(&_lr->grammar,
                                               _name);
                p[1]          = d_internal_desc_lr_item(_lr,
                                                        e);
                alts[count++] = d_internal_desc_lr_sequence(_lr,
                                                            p,
                                                            2u,
                                                            _handle);
            }

            break;

        case D_DESC_ELEM_LIST:
            return d_internal_desc_lr_list(_lr,
                                           e,
                                           _name,
                                           _handle);

        default:
            d_internal_desc_lr_refuse(_lr,
                                      "not a piece",
                                      _name);

            return -1;
    }

    return d_internal_desc_lr_rule(_lr,
                                   _name,
                                   alts,
                                   count,
                                   0u);
}

/*
d_internal_desc_lr_piece
  A piece met before is referred to by its name; a new one is kept among the
pieces, then its rule made by d_internal_desc_lr_body.
*/
static int32_t
d_internal_desc_lr_piece(
    struct dj_desc_lr* _lr,
    size_t             _index
)
{
    char name[D_INTERNAL_DESC_LR_NAME] = { 0 };

    const size_t n = d_desc_internal_piece_name(_lr->session,
                                                _index,
                                                name,
                                                sizeof(name) - 16u);

    // no room for the piece's name
    if (n >= sizeof(name) - 16u)
    {
        return d_internal_desc_lr_refuse(_lr,
                                         "a piece's name too long",
                                         name);
    }

    // a piece made before: its rule
    if (d_parsegen_rule_index(&_lr->grammar,
                              name) >= 0)
    {
        return d_parsegen_ref(&_lr->grammar,
                              name);
    }

    struct dj_internal_desc_lr_piece* grown =
        (struct dj_internal_desc_lr_piece*)d_internal_desc_lr_grow(
            _lr->pieces,
            &_lr->piece_capacity,
            _lr->piece_count,
            sizeof(*grown));

    // no memory for the piece
    if (grown == NULL)
    {
        return d_internal_desc_lr_refuse(_lr,
                                         "no memory",
                                         name);
    }

    _lr->pieces                         = grown;
    const uint32_t handle = D_INTERNAL_DESC_LR_PIECE |
                            (uint32_t)_lr->piece_count;
    _lr->pieces[_lr->piece_count].name  = d_internal_desc_lr_keep(_lr,
                                                                  name);
    _lr->pieces[_lr->piece_count].elem  = _index;
    ++_lr->piece_count;

    // no memory for its name, or a body not made
    if ( (_lr->pieces[_lr->piece_count - 1u].name == NULL) ||
         (d_internal_desc_lr_body(_lr,
                                  _index,
                                  name,
                                  handle) != 0) )
    {
        return d_internal_desc_lr_refuse(_lr,
                                         "a piece refused",
                                         name);
    }

    return d_parsegen_ref(&_lr->grammar,
                          name);
}


//==============================================================================
// 4.  THE GRAMMAR
//==============================================================================

/**
 * @brief Each category with a construction a reading can use, as a rule: each
 *        such construction a production of it, in the grammar's order, its
 *        handle its number.
 *
 * @param[in,out] _lr  the build.
 * @return 0, or -1 with why.
 */
static int
d_internal_desc_lr_categories(
    struct dj_desc_lr* _lr
)
{
    const struct dj_desc_grammar*        g = &_lr->session->grammar;
    uint32_t                             count = 0u;
    size_t                               k = 0u;

    // each category: its live constructions, its rule's alternatives
    for (size_t c = 0; c < g->category_count; ++c)
    {
        // each construction
        for (count = 0, k = 0; k < g->count; ++k)
        {
            const struct dj_desc_construction* x = &g->constructions[k];

            // live and of this category: its run, an alternative
            if ( (_lr->live[k]) &&
                 (x->category == c) )
            {
                _lr->alts[count++] = d_internal_desc_lr_run(_lr,
                                                            x->lo,
                                                            x->hi,
                                                            (uint32_t)k);
            }
        }

        // a category with alternatives whose rule was refused
        if ( (count != 0u) &&
             (d_internal_desc_lr_rule(_lr,
                                      d_desc_symbol_text(_lr->session,
                                                         g->categories[c]),
                                      _lr->alts,
                                      count,
                                      0u) != 0) )
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Whether a name is a terminal of the grammar.
 *
 * @param[in] _lr    the build.
 * @param[in] _name  the name.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_lr_terminal(
    const struct dj_desc_lr* _lr,
    const char*              _name
)
{
    // each terminal, for the one named
    for (size_t t = 0; t < _lr->terminal_count; ++t)
    {
        if ( (_lr->terminals[t].name != NULL) &&
             (strcmp(_lr->terminals[t].name,
                     _name) == 0) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief The handles an expect line's name stands for: each construction a
 *        reading can use that has the name, or the piece's.
 *
 * @param[in]  _lr    the build.
 * @param[in]  _name  the name, a symbol; a piece's begins with '[' or '{'.
 * @param[out] _out   the handles, D_INTERNAL_DESC_LR_HANDLES at most.
 * @return how many.
 */
static size_t
d_internal_desc_lr_handles(
    const struct dj_desc_lr* _lr,
    uint32_t                 _name,
    uint32_t*                _out
)
{
    const struct dj_desc_grammar*   g    = &_lr->session->grammar;
    const char*                     text = d_desc_symbol_text(_lr->session,
                                                              _name);
    size_t                          n = 0;

    // a piece's name: that piece
    if ( (text[0] == '[') ||
         (text[0] == '{') )
    {
        // each piece, for the one named
        for (size_t k = 0; k < _lr->piece_count; ++k)
        {
            if (strcmp(_lr->pieces[k].name,
                       text) == 0)
            {
                _out[0] = D_INTERNAL_DESC_LR_PIECE | (uint32_t)k;

                return 1;
            }
        }

        return 0;
    }

    // else each live construction of the name
    for (size_t k = 0;
         ( (k < g->count) &&
           (n < D_INTERNAL_DESC_LR_HANDLES) );
         ++k)
    {
        if ( (_lr->live[k]) &&
             (g->constructions[k].name == _name) )
        {
            _out[n++] = (uint32_t)k;
        }
    }

    return n;
}

/**
 * @brief One finding more: a line's (_x, with its text and line) or a
 *        conflict's or a construction's (_x `NULL`). Its strings are kept in
 *        the build's arena.
 *
 * @param[in,out] _lr      the build: its findings.
 * @param[in]     _kind    the finding's kind, D_DESC_LR_*.
 * @param[in]     _x       the expect line it is about, or `NULL`.
 * @param[in]     _first   the first maker or name, or `NULL`.
 * @param[in]     _second  the second, or `NULL`.
 * @param[in]     _words   its words, or `NULL`.
 * @return 0, or -1 with no memory.
 */
static int
d_internal_desc_lr_find(
    struct dj_desc_lr*           _lr,
    unsigned                     _kind,
    const struct dj_desc_expect* _x,
    const char*                  _first,
    const char*                  _second,
    const char*                  _words
);

/**
 * @brief One declaration, "@first" and "@second" (or the shift) on a word, and
 *        the line and word it came from.
 *
 * @param[in,out] _lr      the build: its grammar and its declarations.
 * @param[in]     _first   the first maker's handle.
 * @param[in]     _second  the second's, or D_INTERNAL_DESC_LR_NONE for the
 *                         shift.
 * @param[in]     _word    the terminal.
 * @param[in]     _expect  the line, by its number among the grammar's.
 * @param[in]     _index   the word's place among that line's words.
 * @param[in]     _like    the like line that made it of that line, or
 *                         D_INTERNAL_DESC_LR_NONE.
 * @return 0, or -1 when parsegen refuses it or there is no memory.
 */
static int
d_internal_desc_lr_said(
    struct dj_desc_lr* _lr,
    uint32_t           _first,
    uint32_t           _second,
    const char*        _word,
    uint32_t           _expect,
    uint32_t           _index,
    uint32_t           _like
)
{
    char first[24] = { 0 };
    char second[24] = { 0 };

    struct dj_internal_desc_lr_said* grown =
        (struct dj_internal_desc_lr_said*)d_internal_desc_lr_grow(
            _lr->said,
            &_lr->said_capacity,
            _lr->said_count,
            sizeof(*grown));

    // no memory for the declaration
    if (grown == NULL)
    {
        return -1;
    }

    _lr->said = grown;
    snprintf(first,
             sizeof(first),
             "@%lu",
             (unsigned long)_first);
    snprintf(second,
             sizeof(second),
             "@%lu",
             (unsigned long)_second);

    // a declaration the grammar refused
    if (d_parsegen_grammar_expect(&_lr->grammar,
                                  first,
                                  (_second == D_INTERNAL_DESC_LR_NONE)
                                      ? NULL : second,
                                  _word) != 0)
    {
        return -1;
    }

    _lr->said[_lr->said_count].expect = _expect;
    _lr->said[_lr->said_count].word   = _index;
    _lr->said[_lr->said_count].like   = _like;
    ++_lr->said_count;

    return 0;
}

/**
 * @brief One like line's declarations (DS143 A): of a line that names CORE,
 *        the same conflict with NAME in CORE's place, on each of its words
 *        that is a terminal.
 *
 * @param[in,out] _lr    the build.
 * @param[in]     _like  the like line, by its number among the grammar's.
 * @param[in]     _k     the line that names CORE, likewise.
 * @param[in]     _a     NAME's handles.
 * @param[in]     _na    how many.
 * @return 0, or -1 with no memory.
 */
static int
d_internal_desc_lr_liken(
    struct dj_desc_lr* _lr,
    size_t             _like,
    size_t             _k,
    const uint32_t*    _a,
    size_t             _na
)
{
    const struct dj_desc_grammar*   g    = &_lr->session->grammar;
    const struct dj_desc_expect*    x    = &g->expects[_like];
    const struct dj_desc_expect*    y    = &g->expects[_k];
    const uint32_t                  other = (y->first == x->second)
                                                ? y->second : y->first;
    uint32_t                        b[D_INTERNAL_DESC_LR_HANDLES] = { 0 };

    b[0] = D_INTERNAL_DESC_LR_NONE;
    const size_t nb = (other != 0u) ? d_internal_desc_lr_handles(_lr,
                                                                 other,
                                                                 b)
                                    : 1u;

    // each of the line's words that is a terminal
    for (size_t w = 0; w < y->word_count; ++w)
    {
        const char* word = d_desc_symbol_text(_lr->session,
                                              g->expect_words[y->words + w]);

        // a word that is no terminal: that line's finding, not this one's
        if (!d_internal_desc_lr_terminal(_lr,
                                         word))
        {
            continue;
        }

        // each pair of handles, declared on the word
        for (size_t j = 0; j < _na * nb; ++j)
        {
            if (d_internal_desc_lr_said(_lr,
                                        _a[j / nb],
                                        b[j % nb],
                                        word,
                                        (uint32_t)_k,
                                        (uint32_t)w,
                                        (uint32_t)_like) != 0)
            {
                return -1;
            }
        }
    }

    return 0;
}

/**
 * @brief Each like line's declarations, after every other line's, so that a
 *        line of a grammar's own for the same conflict answers it first
 *        (DS143 A): of each line that names CORE and is not found wanting;
 *        a NAME or CORE that stands for nothing found.
 *
 * @param[in,out] _lr  the build.
 * @return 0, or -1 with no memory.
 */
static int
d_internal_desc_lr_declare_like(
    struct dj_desc_lr* _lr
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;
    uint32_t                        a[D_INTERNAL_DESC_LR_HANDLES] = { 0 };
    uint32_t                        c[D_INTERNAL_DESC_LR_HANDLES] = { 0 };

    // each like line
    for (size_t i = 0; i < g->expect_count; ++i)
    {
        const struct dj_desc_expect* x = &g->expects[i];

        // not a like line
        if (!x->like)
        {
            continue;
        }

        const size_t na = d_internal_desc_lr_handles(_lr,
                                                     x->first,
                                                     a);
        const size_t nc = d_internal_desc_lr_handles(_lr,
                                                     x->second,
                                                     c);

        // a name that stands for nothing: found
        if ( (na == 0u) ||
             (nc == 0u) )
        {
            _lr->found[i] = 1;

            if (d_internal_desc_lr_find(_lr,
                                        D_DESC_LR_NO_NAME,
                                        x,
                                        d_desc_symbol_text(
                                            _lr->session,
                                            (na == 0u) ? x->first : x->second),
                                        NULL,
                                        NULL) != 0)
            {
                return -1;
            }

            continue;
        }

        // each line that names CORE, its own and not found wanting
        for (size_t k = 0; k < g->expect_count; ++k)
        {
            const struct dj_desc_expect* y = &g->expects[k];

            // a like line, one found wanting, or one that names not CORE
            if ( (y->like)        ||
                 (_lr->found[k])  ||
                 ( (y->first != x->second) &&
                   (y->second != x->second) ) )
            {
                continue;
            }

            // no memory for its declarations
            if (d_internal_desc_lr_liken(_lr,
                                         i,
                                         k,
                                         a,
                                         na) != 0)
            {
                return -1;
            }
        }
    }

    return 0;
}

/**
 * @brief Each expect line's words declared, for each handle its names stand
 *        for; a name that stands for none, or a word that is no terminal,
 *        found.
 *
 * @param[in,out] _lr  the build.
 * @return 0, or -1 with no memory.
 */
static int
d_internal_desc_lr_declare(
    struct dj_desc_lr* _lr
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;
    uint32_t                        a[D_INTERNAL_DESC_LR_HANDLES] = { 0 };
    uint32_t                        b[D_INTERNAL_DESC_LR_HANDLES] = { 0 };
    const char*                     word = NULL;

    // each expect line but a like line
    for (size_t i = 0; i < g->expect_count; ++i)
    {
        const struct dj_desc_expect* x = &g->expects[i];
        b[0] = D_INTERNAL_DESC_LR_NONE;

        // a like line: after every other (d_internal_desc_lr_declare_like)
        if (x->like)
        {
            continue;
        }

        const size_t na = d_internal_desc_lr_handles(_lr,
                                                     x->first,
                                                     a);
        const size_t nb = (x->second != 0u)
                              ? d_internal_desc_lr_handles(_lr,
                                                           x->second,
                                                           b) : 1u;

        // a name that stands for nothing: found
        if ( (na == 0u) ||
             (nb == 0u) )
        {
            _lr->found[i] = 1;

            if (d_internal_desc_lr_find(_lr,
                                        D_DESC_LR_NO_NAME,
                                        x,
                                        d_desc_symbol_text(
                                            _lr->session,
                                            (na == 0u) ? x->first : x->second),
                                        NULL,
                                        NULL) != 0)
            {
                return -1;
            }

            continue;
        }

        // each of the line's words
        for (size_t w = 0; w < x->word_count; ++w)
        {
            word = d_desc_symbol_text(_lr->session,
                                      g->expect_words[x->words + w]);

            // a word that is no terminal: found
            if (!d_internal_desc_lr_terminal(_lr,
                                             word))
            {
                _lr->answered[x->words + w] = 1;

                if (d_internal_desc_lr_find(_lr,
                                            D_DESC_LR_NO_TERMINAL,
                                            x,
                                            NULL,
                                            NULL,
                                            word) != 0)
                {
                    return -1;
                }

                continue;
            }

            // each pair of the names' handles, declared on the word
            for (size_t j = 0; j < na * nb; ++j)
            {
                if (d_internal_desc_lr_said(_lr,
                                            a[j / nb],
                                            b[j % nb],
                                            word,
                                            (uint32_t)i,
                                            (uint32_t)w,
                                            D_INTERNAL_DESC_LR_NONE) != 0)
                {
                    return -1;
                }
            }
        }
    }

    return d_internal_desc_lr_declare_like(_lr);
}


//==============================================================================
// 5.  THE TABLES
//==============================================================================

/**
 * @brief The lexicon's category a word slot takes.
 *
 * @param[in] _take  the slot's take, D_DESC_TAKE_*.
 * @return the category, or 0 for a number, a text or any word.
 */
static unsigned
d_internal_desc_lr_category_of(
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
 * @brief Whether an entry lists none of its forms, so its language's rules make
 *        them all.
 *
 * @param[in] _e  the entry.
 * @return 1 when it lists none, else 0.
 */
static int
d_internal_desc_lr_regular(
    const struct dj_desc_entry* _e
)
{
    // each form, for one the lexicon spells out
    for (size_t f = 0; f < D_DESC_FORMS; ++f)
    {
        if (_e->forms[f] != NULL)
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief The entry of a category a counterexample shows, from the session's
 *        lexicons: a regular one before one that lists forms, then a ranked one
 *        before one that is not, then the commoner; the first so good.
 *
 * @param[in]  _session   the session.
 * @param[in]  _category  the category.
 * @param[out] _lexicon   the lexicon it is in; written only when one is found.
 * @return the entry, or `NULL` for none.
 */
static const struct dj_desc_entry*
d_internal_desc_lr_commonest(
    const struct dj_desc*          _session,
    unsigned                       _category,
    const struct dj_desc_lexicon** _lexicon
)
{
    const struct dj_desc_entry*   best = NULL;
    const struct dj_desc_entry*   e = NULL;
    int                           best_regular = 0;

    // each lexicon
    for (size_t l = 0; l < _session->layer_count; ++l)
    {
        // each entry
        for (size_t i = 0;
             (e = d_desc_lexicon_entry(_session->layers[l],
                                       i)) != NULL;
             ++i)
        {
            // not of the category
            if (e->category != _category)
            {
                continue;
            }

            const int regular = d_internal_desc_lr_regular(e);

            // the best so far: regular, then the commonest
            if ( (best == NULL)            ||
                 (regular > best_regular)  ||
                 ( (regular == best_regular)  &&
                   (e->rank != 0u)            &&
                   ( (best->rank == 0u) ||
                     (e->rank < best->rank) ) ) )
            {
                best         = e;
                best_regular = regular;
                *_lexicon    = _session->layers[l];
            }
        }
    }

    return best;
}

/**
 * @brief An entry's form with the features a terminal wants: the first of its
 *        category's forms that says every dimension they say, the same way.
 *
 * @param[in] _language  the language.
 * @param[in] _category  the category.
 * @param[in] _want      the features wanted.
 * @return the form, or the lemma for none.
 */
static unsigned
d_internal_desc_lr_form(
    const struct dj_desc_language* _language,
    unsigned                       _category,
    dj_desc_features               _want
)
{
    // each form of the category, for one with the features wanted
    for (const struct dj_desc_form_spec* f = _language->forms;
         ( (_want != 0u)  &&
           (f != NULL)    &&
           (f->category != 0u) );
         ++f)
    {
        if ( (f->category == _category)      &&
             (d_desc_features_agree(_language,
                                    f->features,
                                    _want))  &&
             (d_desc_features_merge(_language,
                                    f->features,
                                    _want) ==
              d_desc_features_merge(_language,
                                    f->features,
                                    0u)) )
        {
            return f->form;
        }
    }

    return D_DESC_WORD_FORM_BASE;
}

/**
 * @brief A word for a terminal in a counterexample (parsegen's example hook):
 *        its name for a word or a mark; for a lemma, its form; for a word slot,
 *        the form of a made-up word if it takes new words or its class has none
 *        in the lexicons (a name, before any is given), else of the commonest
 *        regular word of its class; 5, "hello" and frob for a number, a text
 *        and any word.
 *
 * @param[in,out] _ctx       the build; a form is written into its word buffer.
 * @param[in]     _terminal  the terminal, by its number in the tables.
 * @param[in]     _name      its name in the tables, not read.
 * @return the word, or `NULL` for parsegen's own: a word or a mark, or a form
 *         that does not fit.
 */
static const char*
d_internal_desc_lr_example(
    void*       _ctx,
    uint32_t    _terminal,
    const char* _name
)
{
    struct dj_desc_lr*              lr = (struct dj_desc_lr*)_ctx;
    const struct dj_desc_lexicon*   lexicon = NULL;
    const struct dj_desc_entry*     entry = NULL;
    struct dj_desc_entry            made = { 0 };

    (void)_name;

    // no terminal of the build
    if ( (lr->by_table == NULL)                     ||
         (_terminal >= lr->tables->terminal_count)  ||
         (lr->by_table[_terminal] == D_INTERNAL_DESC_LR_NONE) )
    {
        return NULL;
    }

    const struct dj_desc_elem* e = &lr->terminals[lr->by_table[_terminal]].elem;
    unsigned category = d_internal_desc_lr_category_of(e->take);

    // a lemma: the word itself
    if (e->type == D_DESC_ELEM_LEMMA)
    {
        entry = d_desc_internal_find_word(lr->session,
                                          d_desc_symbol_text(lr->session,
                                                             e->symbol),
                                          0u,
                                          &lexicon);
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
              (d_internal_desc_lr_commonest(lr->session,
                                            category,
                                            &lexicon) == NULL) )
    {
        memset(&made,
               0,
               sizeof(made));
        made.lemma    = (category == D_DESC_CATEGORY_VERB) ? "frob"
                                                           : "blicket";
        made.category = (uint16_t)category;
        const size_t n = d_desc_inflect(lr->session->language,
                                        &made,
                                        d_internal_desc_lr_form(
                                            lr->session->language,
                                            category,
                                            e->want),
                                        lr->word,
                                        sizeof(lr->word));

        return ( (n == 0u) ||
                 (n >= sizeof(lr->word)) ) ? NULL : lr->word;
    }
    else
    {
        entry = d_internal_desc_lr_commonest(lr->session,
                                             category,
                                             &lexicon);
    }

    // no word, or no form of it
    if ( (entry == NULL)    ||
         (lexicon == NULL)  ||
         (d_desc_lexicon_form(lexicon,
                              entry,
                              d_internal_desc_lr_form(lr->session->language,
                                                      category,
                                                      e->want),
                              lr->word,
                              sizeof(lr->word)) >= sizeof(lr->word)) )
    {
        return NULL;
    }

    return lr->word;
}

/**
 * @brief Whether parsegen stopped at a cap: an error of its LIMIT family in the
 *        build's sink.
 *
 * @param[in] _lr  the build.
 * @return 1 when it did, else 0.
 */
static int
d_internal_desc_lr_limited(
    const struct dj_desc_lr* _lr
)
{
    // each error the sink holds
    for (uint32_t i = 0; i < _lr->sink.count; ++i)
    {
        const struct dj_parse_diagnostic* d = d_parse_diag_at(&_lr->sink,
                                                              i);

        // parsegen's, of its LIMIT family
        if ( (d != NULL)                                             &&
             (d->severity >= D_PARSE_SEVERITY_ERROR)                 &&
             (d->domain == (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY)  &&
             (d->code == (uint16_t)D_PARSEGEN_DIAG_FAMILY_LIMIT) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief The LR tables of the lowered grammar, over the sentence's and the
 *        question's categories (those a reading can use), and each table
 *        terminal's own.
 *
 * @note A conflict's example is searched for once a pair of makers, by the
 *       findings, not once a state and terminal; nor are declared ones noted. A
 *       conflict no line declares still gives tables, which the findings say.
 *
 * @param[in,out] _lr  the build: its tables and by_table.
 * @return D_DESC_OK; D_DESC_BAD_TEXT with why when parsegen made none, or there
 *         is nothing to start from; D_DESC_NO_MEMORY.
 */
static int
d_internal_desc_lr_tables(
    struct dj_desc_lr* _lr
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;
    struct dj_parsegen_lr_options   options = { 0 };
    struct dj_arena                 scratch = { 0 };
    const char*                     starts[2] = { 0 };
    uint32_t                        count = 0;

    memset(&options,
           0,
           sizeof(options));

    // a sentence and a question start the tables, where usable
    if (d_internal_desc_lr_usable(_lr,
                                  g->sentence))
    {
        starts[count++] = d_desc_symbol_text(_lr->session,
                                             g->categories[g->sentence]);
    }

    if (d_internal_desc_lr_usable(_lr,
                                  g->question))
    {
        starts[count++] = d_desc_symbol_text(_lr->session,
                                             g->categories[g->question]);
    }

    // a conflict's example is searched for once a pair of makers, by the
    // findings, not once a state and terminal; nor are declared ones noted
    options.kind        = (_lr->flags & D_DESC_LR_LALR) ? D_PARSEGEN_LR_LALR
                                                        : D_PARSEGEN_LR_IELR;
    options.flags       = D_PARSEGEN_LR_NO_EXAMPLES     |
                          D_PARSEGEN_LR_QUIET_DECLARED  |
                          ( (_lr->flags & D_DESC_LR_NO_EXACT)
                                ? D_PARSEGEN_LR_NO_EXACT : 0u );
    options.starts      = starts;
    options.start_count = count;
    // the session's budget, where the build keeps it; 0: parsegen's cap
    options.max_items   = (_lr->flags & D_DESC_LR_BUDGETED)
                              ? _lr->session->lr_budget : 0u;
    options.example     = d_internal_desc_lr_example;
    options.example_ctx = _lr;

    // nothing to start from, or no memory
    if ( (count == 0u) ||
         (d_arena_init(&scratch,
                       NULL) != D_MEM_OK) )
    {
        snprintf(_lr->why,
                 sizeof(_lr->why),
                 "%s",
                 (count == 0u) ? "no sentence and no question to start from"
                               : "no memory");

        return (count == 0u) ? D_DESC_BAD_TEXT : D_DESC_NO_MEMORY;
    }

    // -1 with tables: a conflict no line declares, which findings say
    const int built = d_parsegen_lr_build(&_lr->lowered,
                                          &options,
                                          &_lr->arena,
                                          &scratch,
                                          &_lr->tables,
                                          &_lr->sink);
    d_arena_release(&scratch);
    (void)built;

    // the tables could not be made: past the budget, or refused
    if (_lr->tables == NULL)
    {
        return d_internal_desc_lr_limited(_lr) ? D_DESC_BUDGET
                                               : D_DESC_BAD_TEXT;
    }

    _lr->by_table = (uint32_t*)malloc(sizeof(uint32_t) *
                                      (_lr->tables->terminal_count + 1u));

    // each terminal of the tables: the build's own
    for (uint32_t t = 0;
         ( (_lr->by_table != NULL) &&
           (t < _lr->tables->terminal_count) );
         ++t)
    {
        const char*   name = d_parsegen_tables_symbol_name(_lr->tables,
                                                           t);
        size_t        k    = 0u;

        // the build's terminal of the name, or none
        for (k = 0;
             ( (k < _lr->terminal_count) &&
               ( (_lr->terminals[k].name == NULL) ||
                 (strcmp(_lr->terminals[k].name,
                         name) != 0) ) );
             ++k)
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
  The findings grow by one, zeroed, and take the line's text and number, and
copies of the strings given.
*/
static int
d_internal_desc_lr_find(
    struct dj_desc_lr*           _lr,
    unsigned                     _kind,
    const struct dj_desc_expect* _x,
    const char*                  _first,
    const char*                  _second,
    const char*                  _words
)
{
    struct dj_desc_lr_finding* grown =
        (struct dj_desc_lr_finding*)d_internal_desc_lr_grow(
            _lr->findings,
            &_lr->finding_capacity,
            _lr->finding_count,
            sizeof(*grown));

    // no memory for the finding
    if (grown == NULL)
    {
        return -1;
    }

    _lr->findings = grown;
    struct dj_desc_lr_finding* f = &grown[_lr->finding_count++];
    memset(f,
           0,
           sizeof(*f));
    f->kind   = _kind;
    f->text   = (_x != NULL) ? _x->text : 0u;
    f->line   = (_x != NULL) ? _x->line : 0u;
    f->first  = (_first != NULL) ? d_internal_desc_lr_keep(_lr,
                                                           _first)
                                 : NULL;
    f->second = (_second != NULL) ? d_internal_desc_lr_keep(_lr,
                                                            _second)
                                  : NULL;
    f->words  = (_words != NULL) ? d_internal_desc_lr_keep(_lr,
                                                           _words)
                                 : NULL;

    return ( ( (_first != NULL) &&
               (f->first == NULL) )   ||
             ( (_second != NULL) &&
               (f->second == NULL) )  ||
             ( (_words != NULL) &&
               (f->words == NULL) ) ) ? -1 : 0;
}

/**
 * @brief A production's maker, for a conflict: its construction's name or its
 *        piece's.
 *
 * @param[in] _lr          the build.
 * @param[in] _production  the production, or D_PARSEGEN_LR_NONE.
 * @return the name, or "shift" for none.
 */
static const char*
d_internal_desc_lr_maker(
    const struct dj_desc_lr* _lr,
    uint32_t                 _production
)
{
    return (_production == D_PARSEGEN_LR_NONE)
               ? "shift" : d_desc_lr_label(_lr,
                                           (unsigned)_production);
}

// dj_internal_desc_lr_row
//   struct: one conflict of the grammar's own.
struct dj_internal_desc_lr_row
{
    const char*   first;     // its makers, in order
    const char*   second;
    uint32_t      declared;  // 1 when a line declares it
    uint32_t      terminal;  // the terminal it is on
    uint32_t      conflict;  // its number in the tables
    uint32_t      like;      // the like line that declared it, or
                             // D_INTERNAL_DESC_LR_NONE (DS143 A)
    uint32_t      by;        // the line it took it from, likewise
};

/**
 * @brief qsort's order for conflicts: declared after those that are not, then
 *        by their makers, then by terminal, then as the tables have them.
 *
 * @param[in] _a  one row.
 * @param[in] _b  the other.
 * @return below 0, 0 or above 0, as strcmp answers.
 */
static int
d_internal_desc_lr_by_row(
    const void* _a,
    const void* _b
)
{
    const struct dj_internal_desc_lr_row* a =
        (const struct dj_internal_desc_lr_row*)_a;
    const struct dj_internal_desc_lr_row* b =
        (const struct dj_internal_desc_lr_row*)_b;
    int                                   c = 0;

    // undeclared first, then by the makers' names, then the like line and
    // its line, then the terminal
    if (a->declared != b->declared)
    {
        return (a->declared < b->declared) ? -1 : 1;
    }

    if ( ((c = strcmp(a->first,
                      b->first)) != 0) ||
         ((c = strcmp(a->second,
                      b->second)) != 0) )
    {
        return c;
    }

    if ( (a->like != b->like) ||
         (a->by != b->by) )
    {
        return ( (a->like < b->like) ||
                 ( (a->like == b->like) &&
                   (a->by < b->by) ) ) ? -1 : 1;
    }

    if (a->terminal != b->terminal)
    {
        return (a->terminal < b->terminal) ? -1 : 1;
    }

    return (a->conflict < b->conflict) ? -1
         : (a->conflict > b->conflict) ? 1 : 0;
}

/**
 * @brief The grammar's own conflicts as rows, in order: by whether declared,
 *        then by their makers, then by terminal; each expect word a declaration
 *        answers marked.
 *
 * @param[in,out] _lr    the build: its answered marks.
 * @param[out]    _rows  the rows, in malloc's memory, the caller's to free.
 * @return how many, or -1 with no memory.
 */
static long
d_internal_desc_lr_rows(
    struct dj_desc_lr*               _lr,
    struct dj_internal_desc_lr_row** _rows
)
{
    const struct dj_desc_grammar*        g = &_lr->session->grammar;
    long                                 n = 0;

    *_rows = (struct dj_internal_desc_lr_row*)malloc(
                 sizeof(**_rows) * (_lr->tables->conflict_count + 1u));

    // no memory for the rows
    if (*_rows == NULL)
    {
        return -1;
    }

    // each conflict the grammar's own
    for (uint32_t i = 0; i < _lr->tables->conflict_count; ++i)
    {
        const struct dj_parsegen_conflict* c = &_lr->tables->conflicts[i];

        // a conflict of the lowering's making is passed over
        if (!c->own)
        {
            continue;
        }

        struct dj_internal_desc_lr_row* r = &(*_rows)[n++];
        r->first    = d_internal_desc_lr_maker(_lr,
                                               c->first);
        r->second   = d_internal_desc_lr_maker(_lr,
                                               c->second);
        r->declared = (c->declared != D_PARSEGEN_LR_NONE) ? 1u : 0u;
        r->terminal = c->terminal;
        r->conflict = i;
        r->like     = D_INTERNAL_DESC_LR_NONE;
        r->by       = D_INTERNAL_DESC_LR_NONE;

        // the two makers in order, the lesser first
        if ( (c->second != D_PARSEGEN_LR_NONE) &&
             (strcmp(r->first,
                     r->second) > 0) )
        {
            r->first  = r->second;
            r->second = d_internal_desc_lr_maker(_lr,
                                                 c->first);
        }

        // a declared conflict: its expect line's word answered, or the like
        // line that declared it (DS143 A)
        if ( (r->declared) &&
             (c->declared < _lr->said_count) )
        {
            const struct dj_internal_desc_lr_said* s = &_lr->said[c->declared];

            // the like line's, and the line it took it from
            if (s->like != D_INTERNAL_DESC_LR_NONE)
            {
                _lr->liked[s->like] = 1;
                r->like             = s->like;
                r->by               = s->expect;
            }
            else
            {
                _lr->answered[g->expects[s->expect].words + s->word] = 1;
            }
        }
    }

    qsort(*_rows,
          (size_t)n,
          sizeof(**_rows),
          d_internal_desc_lr_by_row);

    return n;
}

/**
 * @brief A conflict's counterexample as parsegen writes it, its words the
 *        session's, kept in the build's arena; the search's own memory given
 *        back after each, which for a grammar of 20,000 states is tens of
 *        megabytes.
 *
 * @param[in,out] _lr        the build.
 * @param[in]     _conflict  the conflict's number in the tables.
 * @return the text, or `NULL` when none was found within the search's budget,
 *         or with no memory.
 */
static const char*
d_internal_desc_lr_example_of(
    struct dj_desc_lr* _lr,
    uint32_t           _conflict
)
{
    struct dj_parsegen_counterexample example = { 0 };
    struct dj_arena                   scratch = { 0 };

    // no memory for the search
    if (d_arena_init(&scratch,
                     NULL) != D_MEM_OK)
    {
        return NULL;
    }

    // no counterexample within the search's budget
    if ( (d_parsegen_lr_counterexample(_lr->tables,
                                       _conflict,
                                       0u,
                                       &scratch,
                                       &example) != 0) ||
         (!example.found) )
    {
        d_arena_release(&scratch);

        return NULL;
    }

    size_t need = d_parsegen_counterexample_render(_lr->tables,
                                                   &example,
                                                   d_internal_desc_lr_example,
                                                   _lr,
                                                   NULL,
                                                   0u);
    char* text = (char*)d_arena_allocate(&_lr->arena,
                                         need + 1u,
                                         1u);

    // one: drawn
    if (text != NULL)
    {
        d_parsegen_counterexample_render(_lr->tables,
                                         &example,
                                         d_internal_desc_lr_example,
                                         _lr,
                                         text,
                                         need + 1u);
    }

    d_arena_release(&scratch);

    return text;
}

/**
 * @brief A finding's like line (DS143 A): its text and line, its CORE, and
 *        the line of CORE's it took a declaration from.
 *
 * @param[in,out] _lr    the build: its arena.
 * @param[in,out] _f     the finding.
 * @param[in]     _like  the like line, by its number among the grammar's.
 * @param[in]     _by    the line it took it from, likewise, or
 *                       D_INTERNAL_DESC_LR_NONE.
 * @return 0, or -1 with no memory.
 */
static int
d_internal_desc_lr_liked(
    struct dj_desc_lr*         _lr,
    struct dj_desc_lr_finding* _f,
    uint32_t                   _like,
    uint32_t                   _by
)
{
    const struct dj_desc_grammar* g = &_lr->session->grammar;
    const struct dj_desc_expect*  x = &g->expects[_like];

    _f->text    = x->text;
    _f->line    = x->line;
    _f->like    = d_internal_desc_lr_keep(_lr,
                                          d_desc_symbol_text(_lr->session,
                                                             x->second));
    _f->by_text = (_by != D_INTERNAL_DESC_LR_NONE) ? g->expects[_by].text
                                                   : 0u;
    _f->by_line = (_by != D_INTERNAL_DESC_LR_NONE) ? g->expects[_by].line
                                                   : 0u;

    return (_f->like != NULL) ? 0 : -1;
}

/**
 * @brief The grammar's own conflicts as findings, one for each pair of makers,
 *        declared or not: its terminals, how many conflicts it is, and a
 *        sentence.
 *
 * @note An undeclared group always has its counterexample searched for; a
 *       declared one only where D_DESC_LR_EXAMPLES asks. Its terminals' names
 *       stop at 1024 bytes.
 *
 * @param[in,out] _lr  the build.
 * @return 0, or -1 with no memory.
 */
static int
d_internal_desc_lr_groups(
    struct dj_desc_lr* _lr
)
{
    struct dj_internal_desc_lr_row*   rows = NULL;
    char                              words[1024] = { 0 };
    size_t                            used = 0u;
    long                              n = 0;
    long                              j = 0;

    // no memory for the rows
    if ((n = d_internal_desc_lr_rows(_lr,
                                     &rows)) < 0)
    {
        return -1;
    }

    // each group of rows: the same makers, declared or not
    for (long i = 0; i < n; i = j)
    {
        // the group's rows, their terminals listed
        for (used = 0, words[0] = '\0', j = i;
             ( (j < n)                                 &&
               (rows[j].declared == rows[i].declared)  &&
               (rows[j].like == rows[i].like)          &&
               (rows[j].by == rows[i].by)              &&
               (strcmp(rows[j].first,
                       rows[i].first) == 0)            &&
               (strcmp(rows[j].second,
                       rows[i].second) == 0) );
             ++j)
        {
            // each terminal once
            if ( ( (j == i) ||
                   (rows[j].terminal != rows[j - 1].terminal) ) &&
                 (used < sizeof(words)) )
            {
                used += (size_t)snprintf(words + used,
                                         sizeof(words) - used,
                                         "%s%s",
                                         (used != 0u) ? " " : "",
                                         d_parsegen_tables_symbol_name(
                                             _lr->tables,
                                             rows[j].terminal));
            }
        }

        // no memory for the finding
        if (d_internal_desc_lr_find(_lr,
                                    rows[i].declared
                                        ? D_DESC_LR_DECLARED
                                        : D_DESC_LR_UNDECLARED,
                                    NULL,
                                    rows[i].first,
                                    rows[i].second,
                                    words) != 0)
        {
            free(rows);

            return -1;
        }

        struct dj_desc_lr_finding* f = &_lr->findings[_lr->finding_count - 1u];
        f->conflicts = (unsigned)(j - i);

        // declared by a like line: it, and the line it took them from
        if ( (rows[i].like != D_INTERNAL_DESC_LR_NONE) &&
             (d_internal_desc_lr_liked(_lr,
                                       f,
                                       rows[i].like,
                                       rows[i].by) != 0) )
        {
            free(rows);

            return -1;
        }

        f->example   = ( (!rows[i].declared) ||
                         (_lr->flags & D_DESC_LR_EXAMPLES) )
                           ? d_internal_desc_lr_example_of(_lr,
                                                           rows[i].conflict)
                           : NULL;
    }

    free(rows);

    return 0;
}

/**
 * @brief Each expect word no declaration answered, of a line whose names stand
 *        for something: found.
 *
 * @param[in,out] _lr  the build.
 * @return 0, or -1 with no memory.
 */
static int
d_internal_desc_lr_stale(
    struct dj_desc_lr* _lr
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;

    // each expect line not found
    for (size_t i = 0; i < g->expect_count; ++i)
    {
        const struct dj_desc_expect* x = &g->expects[i];

        // a like line that declared nothing: found (DS143 A)
        if ( (x->like)         &&
             (!_lr->found[i])  &&
             (!_lr->liked[i]) )
        {
            if ( (d_internal_desc_lr_find(_lr,
                                          D_DESC_LR_STALE,
                                          x,
                                          d_desc_symbol_text(_lr->session,
                                                             x->first),
                                          NULL,
                                          NULL) != 0)  ||
                 (d_internal_desc_lr_liked(
                      _lr,
                      &_lr->findings[_lr->finding_count - 1u],
                      (uint32_t)i,
                      D_INTERNAL_DESC_LR_NONE) != 0) )
            {
                return -1;
            }

            continue;
        }

        // each word, for one no conflict answered
        for (size_t w = 0;
             ( (!_lr->found[i]) &&
               (w < x->word_count) );
             ++w)
        {
            // a stale word: found
            if ( (!_lr->answered[x->words + w]) &&
                 (d_internal_desc_lr_find(_lr,
                                          D_DESC_LR_STALE,
                                          x,
                                          d_desc_symbol_text(_lr->session,
                                                             x->first),
                                          (x->second != 0u)
                                              ? d_desc_symbol_text(_lr->session,
                                                                   x->second)
                                              : "shift",
                                          d_desc_symbol_text(
                                              _lr->session,
                                              g->expect_words[x->words + w])) !=
                  0) )
            {
                return -1;
            }
        }
    }

    return 0;
}

/**
 * @brief qsort's order for findings: by kind, then by text and line, then by
 *        their first and second names.
 *
 * @param[in] _a  one finding.
 * @param[in] _b  the other.
 * @return below 0, 0 or above 0, as strcmp answers.
 */
static int
d_internal_desc_lr_by_finding(
    const void* _a,
    const void* _b
)
{
    const struct dj_desc_lr_finding*   a = (const struct dj_desc_lr_finding*)
                                           _a;
    const struct dj_desc_lr_finding*   b = (const struct dj_desc_lr_finding*)
                                           _b;

    // by kind, then by place
    if (a->kind != b->kind)
    {
        return (a->kind < b->kind) ? -1 : 1;
    }

    if ( (a->text != b->text) ||
         (a->line != b->line) )
    {
        return ( (a->text < b->text) ||
                 ( (a->text == b->text) &&
                   (a->line < b->line) ) ) ? -1 : 1;
    }

    const int c = strcmp((a->first != NULL) ? a->first : "",
                         (b->first != NULL) ? b->first : "");

    return (c != 0) ? c : strcmp((a->second != NULL) ? a->second : "",
                                 (b->second != NULL) ? b->second : "");
}

/**
 * @brief What the build found, after its tables: the conflicts, the stale
 *        words, the constructions no reading can use; in order.
 *
 * @param[in,out] _lr  the build.
 * @return 0, or -1 with no memory.
 */
static int
d_internal_desc_lr_findings(
    struct dj_desc_lr* _lr
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;

    // no memory for the groups or the stale words
    if ( (d_internal_desc_lr_groups(_lr) != 0) ||
         (d_internal_desc_lr_stale(_lr) != 0) )
    {
        return -1;
    }

    // each construction a reading cannot use
    for (size_t k = 0; k < g->count; ++k)
    {
        // one not said only: found, unless no memory
        if ( (!_lr->live[k])                              &&
             (g->constructions[k].use != D_DESC_USE_SAY)  &&
             (d_internal_desc_lr_find(_lr,
                                      D_DESC_LR_UNREAD,
                                      NULL,
                                      d_desc_symbol_text(
                                          _lr->session,
                                          g->constructions[k].name),
                                      NULL,
                                      NULL) != 0) )
        {
            return -1;
        }
    }

    // the findings sorted
    if (_lr->finding_count != 0u)
    {
        qsort(_lr->findings,
              _lr->finding_count,
              sizeof(*_lr->findings),
              d_internal_desc_lr_by_finding);
    }

    return 0;
}


//==============================================================================
// 7.  BUILDING
//==============================================================================

/**
 * @brief What a build holds, made empty: its grammars, its sink, its arena, and
 *        room for its constructions' and expect lines' marks.
 *
 * @note Each part made is marked in `made`, so d_desc_lr_free releases what
 *       there is. Without the heap parsegen and parse need, nothing can be
 *       made.
 *
 * @param[in,out] _lr  the build, its session set.
 * @return 0, or -1 when something cannot be made.
 */
static int
d_internal_desc_lr_start(
    struct dj_desc_lr* _lr
)
{
    const struct dj_desc_grammar*   g = &_lr->session->grammar;

    _lr->live     = (uint8_t*)calloc(g->count + 1u,
                                     1u);
    _lr->answered = (uint8_t*)calloc(g->expect_word_count + 1u,
                                     1u);
    _lr->found    = (uint8_t*)calloc(g->expect_count + 1u,
                                     1u);
    _lr->liked    = (uint8_t*)calloc(g->expect_count + 1u,
                                     1u);
    _lr->alts     = (int32_t*)malloc(sizeof(int32_t) * (g->count + 1u));

    // no memory for the build's arrays
    if ( (_lr->live == NULL)      ||
         (_lr->answered == NULL)  ||
         (_lr->found == NULL)     ||
         (_lr->liked == NULL)     ||
         (_lr->alts == NULL) )
    {
        return -1;
    }

#if (D_INTERNAL_DESC_LR_HEAP == 1)
    // no arena
    if (d_arena_init(&_lr->arena,
                     NULL) != D_MEM_OK)
    {
        return -1;
    }

    _lr->made |= D_INTERNAL_DESC_LR_MADE_ARENA;

    // no diagnostic sink
    if (d_parse_diag_sink_init_heap(&_lr->sink,
                                    64u,
                                    1u << 14) != 0)
    {
        return -1;
    }

    _lr->made |= D_INTERNAL_DESC_LR_MADE_SINK;

    // no grammar
    if (d_parsegen_grammar_init_heap(&_lr->grammar,
                                     0u,
                                     0u) != 0)
    {
        return -1;
    }

    _lr->made |= D_INTERNAL_DESC_LR_MADE_GRAMMAR;

    // no lowered grammar
    if (d_parsegen_grammar_init_heap(&_lr->lowered,
                                     0u,
                                     0u) != 0)
    {
        return -1;
    }

    _lr->made |= D_INTERNAL_DESC_LR_MADE_LOWERED;

    return 0;
#else
    return -1;
#endif
}

/**
 * @brief The first error parsegen reported, as why, unless a reason is there;
 *        "parsegen refused it" when it reported none.
 *
 * @param[in,out] _lr  the build.
 */
static void
d_internal_desc_lr_why(
    struct dj_desc_lr* _lr
)
{
    // the first error the sink holds
    for (uint32_t i = 0;
         ( (_lr->why[0] == '\0') &&
           (i < _lr->sink.count) );
         ++i)
    {
        const struct dj_parse_diagnostic* d = d_parse_diag_at(&_lr->sink,
                                                              i);

        if ( (d != NULL) &&
             (d->severity >= D_PARSE_SEVERITY_ERROR) )
        {
            snprintf(_lr->why,
                     sizeof(_lr->why),
                     "%s",
                     d_parse_diag_message(&_lr->sink,
                                          d));
        }
    }

    // no error: a reason in general
    if (_lr->why[0] == '\0')
    {
        snprintf(_lr->why,
                 sizeof(_lr->why),
                 "parsegen refused it");
    }

    return;
}

/**
 * @brief The grammar, its declarations, its lowering, its tables and its
 *        findings, in turn.
 *
 * @param[in,out] _lr  the build, started.
 * @return D_DESC_OK, or the first that failed: D_DESC_BAD_TEXT with why, or
 *         D_DESC_NO_MEMORY.
 */
static int
d_internal_desc_lr_make(
    struct dj_desc_lr* _lr
)
{
    d_internal_desc_lr_live(_lr);

    // the grammar refused its rules
    if ( (d_parsegen_grammar_source(&_lr->grammar,
                                    "desc",
                                    0) < 0) ||
         (d_internal_desc_lr_categories(_lr) != 0) )
    {
        d_internal_desc_lr_why(_lr);

        return D_DESC_BAD_TEXT;
    }

    // no memory for the declarations
    if (d_internal_desc_lr_declare(_lr) != 0)
    {
        return D_DESC_NO_MEMORY;
    }

    // the grammar would not resolve or lower
    if ( (d_parsegen_grammar_resolve(&_lr->grammar,
                                     &_lr->sink) != 0) ||
         (d_parsegen_lower(&_lr->grammar,
                           &_lr->lowered,
                           NULL,
                           &_lr->sink) != 0) )
    {
        d_internal_desc_lr_why(_lr);

        return D_DESC_BAD_TEXT;
    }

    const int status = d_internal_desc_lr_tables(_lr);

    // no tables
    if (status != D_DESC_OK)
    {
        d_internal_desc_lr_why(_lr);

        return status;
    }

    return (d_internal_desc_lr_findings(_lr) == 0) ? D_DESC_OK
                                                   : D_DESC_NO_MEMORY;
}

/*
d_desc_lr_build
  The build is made and started (d_internal_desc_lr_start), then made whole
(d_internal_desc_lr_make). A build without memory is freed: D_DESC_NO_MEMORY and
no build. Any other answer comes with the build, so its why and its findings can
be read: D_DESC_OK, or D_DESC_BAD_TEXT. Without the heap parsegen needs, the
flags are as wrong as an unknown one: D_DESC_BAD_ARGUMENT.
*/
int
d_desc_lr_build(
    struct dj_desc*     _session,
    unsigned            _flags,
    struct dj_desc_lr** _lr
)
{
    // nothing made yet
    if (_lr != NULL)
    {
        *_lr = NULL;
    }

    // a session, a place for the build, and flags that are known
    if ( (_session == NULL)  ||
         (_lr == NULL)       ||
         (_flags & ~(D_DESC_LR_LALR     |
                     D_DESC_LR_EXAMPLES |
                     D_DESC_LR_NO_EXACT |
                     D_DESC_LR_BUDGETED)) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    struct dj_desc_lr* lr = (struct dj_desc_lr*)calloc(1u,
                                                       sizeof(*lr));

    // no memory for the build
    if (lr == NULL)
    {
        return D_DESC_NO_MEMORY;
    }

    lr->session = _session;
    lr->flags   = _flags;

    // no memory to start it
    if (d_internal_desc_lr_start(lr) != 0)
    {
        d_desc_lr_free(lr);

        return (D_INTERNAL_DESC_LR_HEAP == 1) ? D_DESC_NO_MEMORY
                                              : D_DESC_BAD_ARGUMENT;
    }

    lr->status = d_internal_desc_lr_make(lr);

    // no memory to make it
    if (lr->status == D_DESC_NO_MEMORY)
    {
        d_desc_lr_free(lr);

        return D_DESC_NO_MEMORY;
    }

    *_lr = lr;

    return lr->status;
}

/*
d_desc_lr_free
  What was made is released, as `made` marks it, then the arrays, then the
build. `NULL` is left alone.
*/
void
d_desc_lr_free(
    struct dj_desc_lr* _lr
)
{
    // nothing to free
    if (_lr == NULL)
    {
        return;
    }

#if (D_INTERNAL_DESC_LR_HEAP == 1)
    // each part, freed where it was made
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
    free(_lr->liked);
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

/*
d_desc_lr_findings
  The build's findings, in order; `NULL` and 0 with no build.
*/
size_t
d_desc_lr_findings(
    const struct dj_desc_lr*          _lr,
    const struct dj_desc_lr_finding** _findings
)
{
    // the findings, where asked
    if (_findings != NULL)
    {
        *_findings = (_lr != NULL) ? _lr->findings : NULL;
    }

    return (_lr != NULL) ? _lr->finding_count : 0u;
}

/*
d_desc_lr_failing
  The findings but the declared conflicts, and one more when the build made no
tables.
*/
size_t
d_desc_lr_failing(
    const struct dj_desc_lr* _lr
)
{
    size_t   n = 0;

    // no build: nothing failing
    if (_lr == NULL)
    {
        return 0;
    }

    // every finding but a declared conflict fails
    for (size_t i = 0; i < _lr->finding_count; ++i)
    {
        n += (_lr->findings[i].kind != D_DESC_LR_DECLARED) ? 1u : 0u;
    }

    return n + ( (_lr->status != D_DESC_OK) ? 1u : 0u );
}

/*
d_desc_lr_counts
  The counts are zeroed, then the build's: its constructions, pieces and rules,
and with tables their productions, terminals, states, the conflicts no line
declares, and the grammar's own conflicts.
*/
void
d_desc_lr_counts(
    const struct dj_desc_lr*  _lr,
    struct dj_desc_lr_counts* _counts
)
{
    memset(_counts,
           0,
           sizeof(*_counts));

    // no build: no counts
    if (_lr == NULL)
    {
        return;
    }

    _counts->constructions = _lr->read;
    _counts->pieces        = _lr->piece_count;
    _counts->rules         = _lr->lowered.rule_count;

    // the tables' counts, where there are tables
    if (_lr->tables != NULL)
    {
        _counts->productions = _lr->tables->production_count;
        _counts->terminals   = _lr->tables->terminal_count;
        _counts->states      = _lr->tables->state_count;
        _counts->undeclared  = _lr->tables->undeclared_count;

        for (uint32_t i = 0; i < _lr->tables->conflict_count; ++i)
        {
            _counts->conflicts += _lr->tables->conflicts[i].own ? 1u : 0u;
        }
    }

    return;
}

/*
d_desc_lr_label
  A production's handle: a piece's name, or its construction's; "" past the last
production, for a handle of neither, and with no tables.
*/
const char*
d_desc_lr_label(
    const struct dj_desc_lr* _lr,
    unsigned                 _production
)
{
    // no build, no tables, or no such production
    if ( (_lr == NULL)          ||
         (_lr->tables == NULL)  ||
         (_production >= _lr->tables->production_count) )
    {
        return "";
    }

    const uint32_t handle = _lr->tables->production_handle[_production];

    // a piece's production: the piece's name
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

/*
d_desc_lr_tables
  The build's tables; `NULL` with none, or no build.
*/
const struct dj_parsegen_tables*
d_desc_lr_tables(
    const struct dj_desc_lr* _lr
)
{
    return (_lr != NULL) ? _lr->tables : NULL;
}

/*
d_desc_internal_lr_terminal_elem
  The element a table terminal was first made from, through by_table; `NULL` for
one desc did not make.
*/
const struct dj_desc_elem*
d_desc_internal_lr_terminal_elem(
    const struct dj_desc_lr* _lr,
    uint32_t                 _terminal
)
{
    // no build, or no such terminal
    if ( (_lr == NULL)                               ||
         (_lr->by_table == NULL)                     ||
         (_terminal >= _lr->tables->terminal_count)  ||
         (_lr->by_table[_terminal] == D_INTERNAL_DESC_LR_NONE) )
    {
        return NULL;
    }

    return &_lr->terminals[_lr->by_table[_terminal]].elem;
}

/*
d_desc_internal_lr_piece_elem
  The element a piece's handle was first made from; `NULL` for a handle that is
not a piece's.
*/
const struct dj_desc_elem*
d_desc_internal_lr_piece_elem(
    const struct dj_desc_lr* _lr,
    uint32_t                 _handle
)
{
    // no build, or no such piece
    if ( (_lr == NULL)                            ||
         (!(_handle & D_INTERNAL_DESC_LR_PIECE))  ||
         ( (_handle & ~D_INTERNAL_DESC_LR_PIECE) >= _lr->piece_count ) )
    {
        return NULL;
    }

    return &_lr->session->grammar.elems[
        _lr->pieces[_handle & ~D_INTERNAL_DESC_LR_PIECE].elem];
}

/*
d_desc_lr_bnf
  parsegen's BNF of the lowered grammar, its rules named as the grammar named
them; "" and 0 without one.
*/
size_t
d_desc_lr_bnf(
    const struct dj_desc_lr* _lr,
    char*                    _out,
    size_t                   _capacity
)
{
    // an empty text first, where there is room
    if ( (_out != NULL) &&
         (_capacity != 0u) )
    {
        _out[0] = '\0';
    }

    return ( (_lr == NULL) ||
             (!(_lr->made & D_INTERNAL_DESC_LR_MADE_LOWERED)) )
               ? 0u
               : d_parsegen_bnf_render(&_lr->lowered,
                                       &_lr->grammar,
                                       _out,
                                       _capacity);
}


//==============================================================================
// 9.  THE REPORT
//==============================================================================

/**
 * @brief Text after the *_length bytes written, as much as fits with its NUL,
 *        all of it counted, as snprintf counts.
 *
 * @param[out]    _out       the buffer; `NULL` counts alone.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _length    the bytes counted so far.
 * @param[in]     _format    the text's format, as printf's.
 * @param[in]     ...        its arguments.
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

    va_start(args,
             _format);
    const int n = vsnprintf(( (_out != NULL) &&
                              (*_length < _capacity) )
                                ? _out + *_length : NULL,
                            ( (_out != NULL) &&
                              (*_length < _capacity) )
                                ? _capacity - *_length : 0u,
                            _format,
                            args);
    va_end(args);
    *_length += (n > 0) ? (size_t)n : 0u;

    return;
}

/**
 * @brief A counterexample, each of its lines after four spaces, and a line
 *        break.
 *
 * @param[in]     _text      the counterexample.
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _length    the bytes counted so far.
 */
static void
d_internal_desc_lr_indent(
    const char* _text,
    char*       _out,
    size_t      _capacity,
    size_t*     _length
)
{
    const char*   end = NULL;

    // each line of the counterexample, indented
    for (; *_text != '\0'; _text = (*end != '\0') ? end + 1 : end)
    {
        for (end = _text;
             ( (*end != '\0') &&
               (*end != '\n') );
             ++end)
        {
        }

        d_internal_desc_lr_put(_out,
                               _capacity,
                               _length,
                               "    %.*s\n",
                               (int)(end - _text),
                               _text);
    }

    return;
}

/**
 * @brief A conflict as a paragraph: declared or not, its makers and words,
 *        the like line that declared it and the line it took it from
 *        (DS143 A), its sentence, and the line that would declare it.
 *
 * @param[in]     _f         the finding, D_DESC_LR_UNDECLARED or _DECLARED.
 * @param[in]     _text      the name of the text a like line is in.
 * @param[in]     _by        the name of the text of the line it took it from.
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _length    the bytes counted so far.
 */
static void
d_internal_desc_lr_write_conflict(
    const struct dj_desc_lr_finding* _f,
    const char*                      _text,
    const char*                      _by,
    char*                            _out,
    size_t                           _capacity,
    size_t*                          _length
)
{
    d_internal_desc_lr_put(_out,
                           _capacity,
                           _length,
                           "%s: %s / %s on %s (%u in the tables)\n",
                           (_f->kind == D_DESC_LR_DECLARED)
                               ? "declared" : "not declared",
                           _f->first,
                           _f->second,
                           _f->words,
                           _f->conflicts);

    // declared by a like line: it, and the line it took them from
    if (_f->like != NULL)
    {
        d_internal_desc_lr_put(_out,
                               _capacity,
                               _length,
                               "    by %s:%u, like %s, as %s:%u\n",
                               _text,
                               _f->line,
                               _f->like,
                               _by,
                               _f->by_line);
    }

    // an example, or the note that there was none
    if ( (_f->example != NULL) ||
         (_f->kind == D_DESC_LR_UNDECLARED) )
    {
        d_internal_desc_lr_indent((_f->example != NULL)
                                      ? _f->example
                                      : "(no example within the "
                                        "search's budget)",
                                  _out,
                                  _capacity,
                                  _length);
    }

    // an undeclared conflict: how to declare it
    if (_f->kind == D_DESC_LR_UNDECLARED)
    {
        d_internal_desc_lr_put(_out,
                               _capacity,
                               _length,
                               "    to declare it: expect %s %s on "
                               "%s # why\n",
                               _f->first,
                               _f->second,
                               _f->words);
    }

    return;
}

/**
 * @brief One finding as a paragraph: a conflict with its sentence, and the line
 *        that would declare it; a line's finding after TEXT:LINE:.
 *
 * @param[in]     _f         the finding.
 * @param[in]     _text      the name of the text its line is in.
 * @param[in]     _by        the name of the text of the line a like line took
 *                           a declaration from (DS143 A).
 * @param[out]    _out       the buffer.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _length    the bytes counted so far.
 */
static void
d_internal_desc_lr_write(
    const struct dj_desc_lr_finding* _f,
    const char*                      _text,
    const char*                      _by,
    char*                            _out,
    size_t                           _capacity,
    size_t*                          _length
)
{
    // a conflict, a name or word that stands for nothing, or a stale word
    switch (_f->kind)
    {
        case D_DESC_LR_UNDECLARED:
        case D_DESC_LR_DECLARED:
            d_internal_desc_lr_write_conflict(_f,
                                              _text,
                                              _by,
                                              _out,
                                              _capacity,
                                              _length);
            break;

        case D_DESC_LR_STALE:
            // a like line's: no conflict of NAME's is one CORE's lines declare
            if (_f->like != NULL)
            {
                d_internal_desc_lr_put(_out,
                                       _capacity,
                                       _length,
                                       "%s:%u: expect %s like %s: no conflict "
                                       "of its is one %s's lines declare\n",
                                       _text,
                                       _f->line,
                                       _f->first,
                                       _f->like,
                                       _f->like);

                break;
            }

            d_internal_desc_lr_put(_out,
                                   _capacity,
                                   _length,
                                   "%s:%u: expect %s %s on %s: no such "
                                   "conflict is left\n",
                                   _text,
                                   _f->line,
                                   _f->first,
                                   _f->second,
                                   _f->words);
            break;

        case D_DESC_LR_NO_NAME:
            d_internal_desc_lr_put(_out,
                                   _capacity,
                                   _length,
                                   "%s:%u: %s: nothing the grammar reads has "
                                   "this name\n",
                                   _text,
                                   _f->line,
                                   _f->first);
            break;

        case D_DESC_LR_NO_TERMINAL:
            d_internal_desc_lr_put(_out,
                                   _capacity,
                                   _length,
                                   "%s:%u: %s: no terminal has this name\n",
                                   _text,
                                   _f->line,
                                   _f->words);
            break;

        default:
            d_internal_desc_lr_put(_out,
                                   _capacity,
                                   _length,
                                   "%s: no reading can use it: a category "
                                   "its pattern needs has no construction a "
                                   "reading can use\n",
                                   _f->first);
            break;
    }

    return;
}

/*
d_desc_lr_report
  Why there are no tables, when there are none; then each finding in order by
d_internal_desc_lr_write, the declared conflicts only when _declared asks, a
line's text named from _texts or else "text N". It answers the bytes the report
needs, as snprintf counts them.
*/
size_t
d_desc_lr_report(
    const struct dj_desc_lr* _lr,
    const char* const*       _texts,
    size_t                   _text_count,
    int                      _declared,
    char*                    _out,
    size_t                   _capacity
)
{
    char                               text[32] = { 0 };
    char                               by[32] = { 0 };
    size_t                             length = 0;

    // an empty text first, where there is room
    if ( (_out != NULL) &&
         (_capacity != 0u) )
    {
        _out[0] = '\0';
    }

    // no build: nothing to report
    if (_lr == NULL)
    {
        return 0;
    }

    // a build that failed: why
    if (_lr->status != D_DESC_OK)
    {
        d_internal_desc_lr_put(_out,
                               _capacity,
                               &length,
                               "no tables: %s\n",
                               _lr->why);
    }

    // each finding
    for (size_t i = 0; i < _lr->finding_count; ++i)
    {
        const struct dj_desc_lr_finding* f = &_lr->findings[i];

        // declared conflicts only where asked for
        if ( (f->kind == D_DESC_LR_DECLARED) &&
             (!_declared) )
        {
            continue;
        }

        snprintf(text,
                 sizeof(text),
                 "text %u",
                 f->text);
        snprintf(by,
                 sizeof(by),
                 "text %u",
                 f->by_text);
        d_internal_desc_lr_write(f,
                                 ( (_texts != NULL) &&
                                   (f->text < _text_count) )
                                     ? _texts[f->text] : text,
                                 ( (_texts != NULL) &&
                                   (f->by_text < _text_count) )
                                     ? _texts[f->by_text] : by,
                                 _out,
                                 _capacity,
                                 &length);
    }

    return length;
}


//==============================================================================
// 10. A HOST'S BUILD
//==============================================================================

// dj_internal_desc_lr_names
//   constant: each struct D_DESC_LR_STRUCTS names, by its name.
#define D_INTERNAL_DESC_LR_NAME_OF(_name) #_name,
static const char* const dj_internal_desc_lr_names[] =
{
    D_DESC_LR_STRUCTS(D_INTERNAL_DESC_LR_NAME_OF) NULL
};
#undef D_INTERNAL_DESC_LR_NAME_OF

// dj_internal_desc_lr_sizes
//   constant: each struct's size, as the library was built with it.
static const size_t dj_internal_desc_lr_sizes[] =
{
    D_DESC_LR_STRUCTS(D_DESC_SIZE_OF) (size_t)0
};

/*
d_desc_lr_check_sizes
  This header's list, compared by d_desc_internal_check_sizes.
*/
int
d_desc_lr_check_sizes(
    char*  _why,
    size_t _capacity,
    ...
)
{
    va_list ap;

    va_start(ap,
             _capacity);

    const int differ = d_desc_internal_check_sizes(dj_internal_desc_lr_names,
                                                   dj_internal_desc_lr_sizes,
                                                   _why,
                                                   _capacity,
                                                   ap);

    va_end(ap);

    return differ;
}
