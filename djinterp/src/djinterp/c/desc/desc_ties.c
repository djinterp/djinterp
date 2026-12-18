/*******************************************************************************
* djinterp [desc]                                                    desc_ties.c
*
*   desc's ties: what a session does with readings that mean different things
* at one cost (DS5 A; DS6 A: a reading's penalty and the filler words it left
* out). It refuses them, or parts them by rules taken in
* order, each keeping, of the readings still tied, the ones it likes best: by
* where each phrase, clause and list stands (near, far), how many
* constructions read it (fewer, more), how nested its meaning is (shallow,
* deep), which constructions the grammars give first (order) or the writer
* tries first (rank), how many words it read as new (known), what the session
* has lately read with (heard), a program's own machine, or the first as read.
* A reading's parts - each construction and list that read it, and where it
* stood - come from its trace here too.
*
*
* path:      /src/djinterp/c/desc/desc_ties.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.05
*                                                            revised: 2026.12.18
*******************************************************************************/
#include "./desc_internal.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <string.h>  // memcpy, memset
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint8_t,
                                                       // uint16_t, uint32_t


//==============================================================================
// 1.  THE RULES' NAMES
//==============================================================================

// dj_internal_desc_tie_names
//   constant: each rule's name, by its number.
static const char* const dj_internal_desc_tie_names[D_DESC_TIE_RULE_COUNT] =
{
    "",      "near",  "far",  "fewer", "more",    "shallow", "deep",
    "order", "rank",  "known", "heard", "machine", "first"
};

/*
d_desc_tie_name
  The rule's name in dj_internal_desc_tie_names; "" past the last, and for
D_DESC_TIE_END.
*/
const char*
d_desc_tie_name(
    unsigned _rule
)
{
    return (_rule < D_DESC_TIE_RULE_COUNT) ? dj_internal_desc_tie_names[_rule]
                                           : "";
}

/**
 * @brief A byte in lower case, if it is an ASCII letter.
 *
 * @param[in] _c  the byte.
 * @return the byte, its letter small.
 */
static char
d_internal_desc_tie_lower(
    char _c
)
{
    return ( (_c >= 'A') &&
             (_c <= 'Z') ) ? (char)(_c - 'A' + 'a') : _c;
}

/**
 * @brief Whether a byte is ASCII white space.
 *
 * @param[in] _c  the byte.
 * @return 1 when it is, else 0.
 */
static int
d_internal_desc_tie_space(
    char _c
)
{
    return ( (_c == ' ')   ||
             (_c == '\t')  ||
             (_c == '\n')  ||
             (_c == '\r')  ||
             (_c == '\v')  ||
             (_c == '\f') );
}

/*
d_desc_tie_find
  Each rule's name is compared with the counted name, an ASCII letter's case
ignored; the name must be all of it. None: D_DESC_TIE_END.
*/
unsigned
d_desc_tie_find(
    const char* _name,
    size_t      _size
)
{
    size_t       i = 0u;

    // no name: no rule
    if (_name == NULL)
    {
        return D_DESC_TIE_END;
    }

    // each rule's name, for the one named
    for (unsigned rule = 1u; rule < D_DESC_TIE_RULE_COUNT; ++rule)
    {
        const char* known = dj_internal_desc_tie_names[rule];

        // the name's letters, case ignored, as far as they agree
        for (i = 0;
             ( (i < _size)         &&
               (known[i] != '\0')  &&
               (d_internal_desc_tie_lower(_name[i]) == known[i]) );
             ++i)
        {
        }

        // the whole name alike: this rule
        if ( (i == _size) &&
             (known[i] == '\0') )
        {
            return rule;
        }
    }

    return D_DESC_TIE_END;
}


//==============================================================================
// 2.  A CHAIN AS TEXT
//==============================================================================

/*
d_desc_ties_parse
  The text is split at its commas, each piece's white space trimmed, and each
piece must name a rule; D_DESC_TIE_CHAIN rules at most. Empty text, or white
space alone, is the empty chain. A text refused leaves the ties as they were;
one read replaces their chain, its rules after the last zeroed.
*/
int
d_desc_ties_parse(
    struct dj_desc_ties* _ties,
    const char*          _text,
    size_t               _size
)
{
    uint8_t   rules[D_DESC_TIE_CHAIN] = { 0 };
    size_t    count = 0;
    size_t    at    = 0;
    size_t    end = 0u;

    // a place for the chain, and a text where it has a size
    if ( (_ties == NULL) ||
         ( (_text == NULL) &&
           (_size != 0u) ) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    // white space alone is no rule
    while ( (at < _size) &&
            (d_internal_desc_tie_space(_text[at])) )
    {
        ++at;
    }

    // each rule between commas; an empty text is an empty chain
    for (at = (at == _size) ? _size + 1u : 0u; at <= _size; ++at)
    {
        size_t begin = at;

        // up to the next comma
        while ( (at < _size) &&
                (_text[at] != ',') )
        {
            ++at;
        }

        // spaces before the name passed over
        for (end = at;
             ( (begin < end) &&
               (d_internal_desc_tie_space(_text[begin])) );
             ++begin)
        {
        }

        // and spaces after it
        while ( (end > begin) &&
                (d_internal_desc_tie_space(_text[end - 1u])) )
        {
            --end;
        }

        const unsigned rule = d_desc_tie_find(_text + begin,
                                              end - begin);

        // a name no rule has, or a chain too long, is refused
        if ( (rule == D_DESC_TIE_END) ||
             (count >= D_DESC_TIE_CHAIN) )
        {
            return D_DESC_BAD_ARGUMENT;
        }

        rules[count++] = (uint8_t)rule;
    }

    memset(_ties->rules,
           0,
           sizeof(_ties->rules));

    // the chain, kept
    if (count != 0u)
    {
        memcpy(_ties->rules,
               rules,
               count);
    }

    _ties->count = (uint8_t)count;

    return 0;
}

/**
 * @brief Puts text after the *_length bytes written, as much as fits with its
 *        NUL, and counts all of it, as snprintf does.
 *
 * @param[out]    _out       the buffer, NUL-terminated after each byte that
 *                           fits; `NULL` counts alone.
 * @param[in]     _capacity  its size in bytes.
 * @param[in,out] _length    the bytes counted so far.
 * @param[in]     _text      the text.
 */
static void
d_internal_desc_ties_put(
    char*       _out,
    size_t      _capacity,
    size_t*     _length,
    const char* _text
)
{
    // each byte, kept while the buffer has room; the length counts all
    for (; *_text != '\0'; ++_text, ++*_length)
    {
        if ( (_out != NULL) &&
             (*_length + 1u < _capacity) )
        {
            _out[*_length]      = *_text;
            _out[*_length + 1u] = '\0';
        }
    }

    return;
}

/*
d_desc_ties_write
  The chain's names, a comma between each two, by d_internal_desc_ties_put. The
buffer holds "" first, so a chain of no rules, or no ties, writes "".
*/
size_t
d_desc_ties_write(
    const struct dj_desc_ties* _ties,
    char*                      _out,
    size_t                     _capacity
)
{
    size_t length = 0;

    // an empty text first, where the buffer has room
    if ( (_out != NULL) &&
         (_capacity != 0u) )
    {
        _out[0] = '\0';
    }

    // no chain: nothing to write
    if (_ties == NULL)
    {
        return 0;
    }

    // each rule's name, in the chain's order
    for (size_t i = 0;
         ( (i < _ties->count) &&
           (i < D_DESC_TIE_CHAIN) );
         ++i)
    {
        // a comma between names
        if (i != 0u)
        {
            d_internal_desc_ties_put(_out,
                                     _capacity,
                                     &length,
                                     ",");
        }

        d_internal_desc_ties_put(_out,
                                 _capacity,
                                 &length,
                                 d_desc_tie_name(_ties->rules[i]));
    }

    return length;
}


//==============================================================================
// 3.  A SESSION'S TIES
//==============================================================================

/*
d_desc_ties_default
  Zeroed, then D_CFG_DESC_TIES, D_CFG_DESC_TIE_OFFER, and D_CFG_DESC_TIE_RULES
read as a chain. A knob that does not read as one still leaves a chain: near
alone, and its status says so.
*/
int
d_desc_ties_default(
    struct dj_desc_ties* _ties
)
{
    static const char rules[] = D_CFG_DESC_TIE_RULES;
    int               status = 0;

    // no place for the chain
    if (_ties == NULL)
    {
        return D_DESC_BAD_ARGUMENT;
    }

    memset(_ties,
           0,
           sizeof(*_ties));
    _ties->accept = (uint8_t)D_CFG_DESC_TIES;
    _ties->offer  = (uint8_t)D_CFG_DESC_TIE_OFFER;
    status        = d_desc_ties_parse(_ties,
                                      rules,
                                      sizeof(rules) - 1u);

    // a knob whose chain does not read: the near rule alone
    if (status != 0)
    {
        _ties->count    = 1u;
        _ties->rules[0] = (uint8_t)D_DESC_TIE_NEAR;
    }

    return status;
}

/*
d_desc_set_ties
  Each field is checked first: accept and offer 0 or 1, D_DESC_TIE_CHAIN rules
at most, each one known and none D_DESC_TIE_END. Then the session takes a copy,
its reserved byte and its rules after the last zeroed.
*/
int
d_desc_set_ties(
    struct dj_desc*            _session,
    const struct dj_desc_ties* _ties
)
{
    // a session, a chain, and settings and a length that are known
    if ( (_session == NULL)    ||
         (_ties == NULL)       ||
         (_ties->accept > 1u)  ||
         (_ties->offer > 1u)   ||
         (_ties->count > D_DESC_TIE_CHAIN) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    // each rule must be one that exists
    for (size_t i = 0; i < _ties->count; ++i)
    {
        if ( (_ties->rules[i] == D_DESC_TIE_END) ||
             (_ties->rules[i] >= D_DESC_TIE_RULE_COUNT) )
        {
            return D_DESC_BAD_ARGUMENT;
        }
    }

    _session->ties          = *_ties;
    _session->ties.reserved = 0u;
    memset(_session->ties.rules + _ties->count,
           0,
           D_DESC_TIE_CHAIN - _ties->count);

    return 0;
}

/*
d_desc_ties
  The session's own ties, `NULL` without a session.
*/
const struct dj_desc_ties*
d_desc_ties(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? &_session->ties : NULL;
}

/*
d_desc_set_ties_text
  The session's ties, with the accept, the offer and the chain read from the
text by d_desc_ties_parse, set by d_desc_set_ties. The machine and its context
stay as they were.
*/
int
d_desc_set_ties_text(
    struct dj_desc* _session,
    unsigned        _accept,
    unsigned        _offer,
    const char*     _rules,
    size_t          _size
)
{
    // a session, and settings that are known
    if ( (_session == NULL)  ||
         (_accept > 1u)      ||
         (_offer > 1u) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    struct dj_desc_ties ties = _session->ties;
    ties.accept = (uint8_t)_accept;
    ties.offer  = (uint8_t)_offer;

    // a chain whose text does not read is refused
    if (d_desc_ties_parse(&ties,
                          _rules,
                          _size) != 0)
    {
        return D_DESC_BAD_ARGUMENT;
    }

    return d_desc_set_ties(_session,
                           &ties);
}


//==============================================================================
// 4.  A READING'S PARTS
//==============================================================================

// dj_internal_desc_flat
//   struct: a reading's parts as they are found, in the session's buffer.
struct dj_internal_desc_flat
{
    struct dj_desc*   session;  // its parts buffer and its scratch
    size_t            count;    // the parts found so far
    int               over;     // more than D_CFG_DESC_PARTS
    int               spent;    // the scratch is
};

/**
 * @brief A node's parts: a construction's or a list's own, then its children's.
 *        A run is not a part: its items are parts of the construction whose run
 *        it is.
 *
 * @note Nothing is found once the parts are over D_CFG_DESC_PARTS or the
 *       scratch is spent.
 *
 * @param[in,out] _f       the parts found so far.
 * @param[in]     _node    the node; `NULL` has none.
 * @param[in]     _parent  the place of the part it belongs to.
 */
static void
d_internal_desc_flat_node(
    struct dj_internal_desc_flat* _f,
    const struct dj_desc_trace*   _node,
    size_t                        _parent
);

/**
 * @brief A list's or a run's items, in order, each a part of _parent. Its node
 *        holds the list or run so far and the item it adds; a list's first
 *        holds its first item alone, a run's first nothing.
 *
 * @note The items are gathered back to front in the session's scratch, then
 *       found front to back; a scratch that cannot hold them marks the parts
 *       spent.
 *
 * @param[in,out] _f       the parts found so far.
 * @param[in]     _node    the list's or the run's last node.
 * @param[in]     _parent  the place of the part the items belong to.
 */
static void
d_internal_desc_flat_items(
    struct dj_internal_desc_flat* _f,
    const struct dj_desc_trace*   _node,
    size_t                        _parent
)
{
    const struct dj_desc_trace*    at = NULL;
    const struct dj_desc_trace**   items = NULL;
    size_t                         n = 0;

    // the run's items, each a node down its left side
    for (at = _node;
         ( (at != NULL) &&
           (at->count == 2u) );
         at = at->kids[0])
    {
        ++n;
    }

    n += ( (at != NULL) &&
           (at->count == 1u) ) ? 1u : 0u;

    // an empty run has no parts
    if (n == 0u)
    {
        return;
    }

    items = (const struct dj_desc_trace**)d_desc_internal_arena_get(
                _f->session->scratch,
                sizeof(*items) * n);

    // no memory for the items: the parts are spent
    if (items == NULL)
    {
        _f->spent = 1;

        return;
    }

    size_t i = n;

    // the items again, kept in the order they were read
    for (at = _node;
         ( (at != NULL) &&
           (at->count == 2u) );
         at = at->kids[0])
    {
        items[--i] = at->kids[1];
    }

    if ( (at != NULL) &&
         (at->count == 1u) )
    {
        items[--i] = at->kids[0];
    }

    // each item's own parts, while there is room
    for (i = 0;
         ( (i < n)      &&
           (!_f->over)  &&
           (!_f->spent) );
         ++i)
    {
        d_internal_desc_flat_node(_f,
                                  items[i],
                                  _parent);
    }

    return;
}

/*
d_internal_desc_flat_node
  A run's items go to d_internal_desc_flat_items for the part above it. Anything
else takes the next place in the session's parts buffer: its name, where it
starts and ends, its parent; then a list's items, or each child, are found as
its parts.
*/
static void
d_internal_desc_flat_node(
    struct dj_internal_desc_flat* _f,
    const struct dj_desc_trace*   _node,
    size_t                        _parent
)
{
    // no node, or no room left: nothing more
    if ( (_node == NULL)  ||
         (_f->over)       ||
         (_f->spent) )
    {
        return;
    }

    // a run is its items' parts
    if (_node->kind == D_DESC_TRACE_RUN)
    {
        d_internal_desc_flat_items(_f,
                                   _node,
                                   _parent);

        return;
    }

    // more parts than a reading keeps: over
    if (_f->count >= (size_t)D_CFG_DESC_PARTS)
    {
        _f->over = 1;

        return;
    }

    const size_t at = _f->count++;
    struct dj_desc_part* part = &_f->session->parts[at];
    part->name     = _node->name;
    part->start    = _node->start;
    part->end      = _node->end;
    part->parent   = (uint16_t)_parent;
    part->reserved = 0u;

    // a list is its items' parts
    if (_node->kind == D_DESC_TRACE_LIST)
    {
        d_internal_desc_flat_items(_f,
                                   _node,
                                   at);

        return;
    }

    // and its kids' parts
    for (size_t i = 0; i < _node->count; ++i)
    {
        d_internal_desc_flat_node(_f,
                                  _node->kids[i],
                                  at);
    }

    return;
}

/*
d_desc_internal_reading_parts
  A reading's trace, flattened into the session's parts buffer by
d_internal_desc_flat_node, then copied into its scratch. A trace of more than
D_CFG_DESC_PARTS parts, or none, gives no parts and 0: the rules that read parts
pass such a reading by. A spent scratch: -1.
*/
int
d_desc_internal_reading_parts(
    struct dj_desc*             _session,
    const struct dj_desc_trace* _trace,
    const struct dj_desc_part** _parts,
    uint16_t*                   _count
)
{
    struct dj_internal_desc_flat   flat = { 0 };
    struct dj_desc_part*           kept = NULL;

    *_parts       = NULL;
    *_count       = 0u;
    flat.session  = _session;
    flat.count    = 0;
    flat.over     = 0;
    flat.spent    = 0;
    d_internal_desc_flat_node(&flat,
                              _trace,
                              0u);

    // no memory: no parts
    if (flat.spent)
    {
        return -1;
    }

    // too many parts, or none: the reading keeps none
    if ( (flat.over) ||
         (flat.count == 0u) )
    {
        return 0;
    }

    kept = (struct dj_desc_part*)d_desc_internal_arena_get(
               _session->scratch,
               sizeof(*kept) * flat.count);

    // a spent arena keeps no parts
    if (kept == NULL)
    {
        return -1;
    }

    memcpy(kept,
           _session->parts,
           sizeof(*kept) * flat.count);
    *_parts = kept;
    *_count = (uint16_t)flat.count;

    return 0;
}


//==============================================================================
// 5.  THE RULES
//==============================================================================

/**
 * @brief How deeply a term nests: an atom 0, a list one more than its deepest
 *        item.
 *
 * @param[in] _term  the term; `NULL` is 0.
 * @return the depth.
 */
static int64_t
d_internal_desc_tie_depth(
    const struct dj_desc_term* _term
)
{
    int64_t  deepest = 0;

    // only a list has depth
    if ( (_term == NULL) ||
         (_term->kind != D_DESC_TERM_LIST) )
    {
        return 0;
    }

    // the deepest of its items
    for (size_t i = 0; i < _term->count; ++i)
    {
        const int64_t depth = d_internal_desc_tie_depth(_term->items[i]);

        if (depth > deepest)
        {
            deepest = depth;
        }
    }

    return deepest + 1;
}

/**
 * @brief How many words a term reads as new: symbols no lexicon had.
 *
 * @param[in] _term  the term; `NULL` is 0.
 * @return the count.
 */
static int64_t
d_internal_desc_tie_new(
    const struct dj_desc_term* _term
)
{
    int64_t  count = 0;

    // no term holds no new word
    if (_term == NULL)
    {
        return 0;
    }

    // a word no lexicon had counts once
    if (_term->kind == D_DESC_TERM_SYMBOL)
    {
        return (_term->flags & D_DESC_TERM_FLAG_NEW) ? 1 : 0;
    }

    // a list counts its items' new words
    if (_term->kind == D_DESC_TERM_LIST)
    {
        for (size_t i = 0; i < _term->count; ++i)
        {
            count += d_internal_desc_tie_new(_term->items[i]);
        }
    }

    return count;
}

/**
 * @brief Where a construction is in the session's grammar, by its name: the
 *        first of that name; the grammar's count for none.
 *
 * @param[in] _session  the session.
 * @param[in] _name     the construction's name, a symbol.
 * @return its index, or the grammar's count.
 */
static size_t
d_internal_desc_tie_index(
    const struct dj_desc* _session,
    uint32_t              _name
)
{
    // the construction's place in the grammar
    for (size_t i = 0; i < _session->grammar.count; ++i)
    {
        if (_session->grammar.constructions[i].name == _name)
        {
            return i;
        }
    }

    return _session->grammar.count;
}

/**
 * @brief What a rule that reads parts measures of a reading, the less the
 *        better: near's sum, far's negated; the constructions, fewer's count,
 *        more's negated; rank's sum; heard's count, negated.
 *
 * @note Near and far sum how far each part that holds a word starts from its
 *       parent's start. The others count only the parts that are constructions,
 *       their name not 0.
 *
 * @param[in] _session  the session: its grammar's ranks and what it has heard.
 * @param[in] _reading  the reading, its parts recorded.
 * @param[in] _rule     the rule: near, far, fewer, more, rank or heard.
 * @return the measure.
 */
static int64_t
d_internal_desc_tie_parts(
    const struct dj_desc*         _session,
    const struct dj_desc_reading* _reading,
    unsigned                      _rule
)
{
    int64_t                      sum = 0;
    size_t                       k = 0u;

    // each part of the reading, measured as the rule asks
    for (size_t i = 0; i < _reading->part_count; ++i)
    {
        const struct dj_desc_part* part = &_reading->parts[i];

        if ( (_rule == D_DESC_TIE_NEAR) ||
             (_rule == D_DESC_TIE_FAR) )
        {
            // a part that holds no word stands nowhere
            if (part->end > part->start)
            {
                sum += (int64_t)part->start -
                       (int64_t)_reading->parts[part->parent].start;
            }
        }
        else if (part->name == 0u)
        {
            continue;
        }
        else if (_rule == D_DESC_TIE_RANK)
        {
            k    = d_internal_desc_tie_index(_session,
                                             part->name);
            sum += (k < _session->grammar.count)
                       ? (int64_t)_session->grammar.constructions[k].rank
                       : 0;
        }
        else if (_rule == D_DESC_TIE_HEARD)
        {
            // how recently the construction was heard
            for (k = 0;
                 ( (k < _session->heard.used) &&
                   (_session->heard.names[k] != part->name) );
                 ++k)
            {
            }

            sum += (k < _session->heard.used) ? 1 : 0;
        }
        else
        {
            ++sum;
        }
    }

    return ( (_rule == D_DESC_TIE_FAR)   ||
             (_rule == D_DESC_TIE_MORE)  ||
             (_rule == D_DESC_TIE_HEARD) ) ? -sum : sum;
}

/**
 * @brief Whether _a's constructions come before _b's in the grammars (-1), with
 *        them (0) or after (1), compared as they read the sentence, left to
 *        right; of two that agree as far as one goes, the shorter first.
 *
 * @param[in] _session  the session, for its grammar's order.
 * @param[in] _a        one reading.
 * @param[in] _b        the other.
 * @return -1, 0 or 1.
 */
static int
d_internal_desc_tie_order(
    const struct dj_desc*         _session,
    const struct dj_desc_reading* _a,
    const struct dj_desc_reading* _b
)
{
    size_t  i = 0;
    size_t  j = 0;

    // the parts of both readings, side by side, the empty ones passed over
    for (;; ++i, ++j)
    {
        while ( (i < _a->part_count) &&
                (_a->parts[i].name == 0u) )
        {
            ++i;
        }

        while ( (j < _b->part_count) &&
                (_b->parts[j].name == 0u) )
        {
            ++j;
        }

        // one reading runs out first: it comes first
        if ( (i == _a->part_count) ||
             (j == _b->part_count) )
        {
            return (i != _a->part_count) ? 1
                 : (j != _b->part_count) ? -1 : 0;
        }

        // two constructions differ: the grammar's order decides
        if (_a->parts[i].name != _b->parts[j].name)
        {
            const size_t x = d_internal_desc_tie_index(_session,
                                                       _a->parts[i].name);
            const size_t y = d_internal_desc_tie_index(_session,
                                                       _b->parts[j].name);

            if (x != y)
            {
                return (x < y) ? -1 : 1;
            }
        }
    }
}

/**
 * @brief The machine rule: the ties' fn_desc_tie, given the readings in play as
 *        an array, in the order read. None, a machine that cannot tell, or one
 *        that keeps none, keeps them all.
 *
 * @param[in,out] _session   the session; its ties' machine is called with it.
 * @param[in]     _readings  the readings.
 * @param[in]     _count     how many, D_CFG_DESC_READINGS at most.
 * @param[in,out] _keep      1 for each reading in play; those the machine does
 *                           not keep become 0.
 */
static void
d_internal_desc_tie_machine(
    struct dj_desc*               _session,
    const struct dj_desc_reading* _readings,
    size_t                        _count,
    uint8_t*                      _keep
)
{
    struct dj_desc_reading  tied[D_CFG_DESC_READINGS] = { 0 };
    uint8_t                 said[D_CFG_DESC_READINGS] = { 0 };
    size_t                  at[D_CFG_DESC_READINGS] = { 0 };
    size_t                  n    = 0;
    size_t                  kept = 0;

    // no machine: nothing parted
    if (_session->ties.machine == NULL)
    {
        return;
    }

    memset(tied,
           0,
           sizeof(tied));

    // the readings still tied, for the machine
    for (size_t i = 0; i < _count; ++i)
    {
        if (_keep[i])
        {
            tied[n]   = _readings[i];
            said[n]   = 1u;
            at[n++]   = i;
        }
    }

    // a machine that cannot tell leaves them tied
    if (_session->ties.machine(_session->ties.context,
                               _session,
                               tied,
                               n,
                               said) != 0)
    {
        return;
    }

    // how many the machine kept
    for (size_t i = 0; i < n; ++i)
    {
        kept += (said[i] != 0u) ? 1u : 0u;
    }

    // where it kept any, the others leave the tie
    for (size_t i = 0;
         ( (i < n) &&
           (kept != 0u) );
         ++i)
    {
        _keep[at[i]] = (uint8_t)( (said[i] != 0u) ? 1u : 0u );
    }

    return;
}

/**
 * @brief One rule: of the readings in play (_keep), keeps the ones it likes
 *        best. A rule that reads parts keeps them all when one has none
 *        recorded.
 *
 * @note Every rule but the machine measures each reading in play, the less the
 *       better, and keeps those that measure as the best does; order compares
 *       constructions instead, keeping those the best's order equals.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _readings  the readings.
 * @param[in]     _count     how many, D_CFG_DESC_READINGS at most.
 * @param[in,out] _keep      1 for each reading in play; those the rule does not
 *                           keep become 0.
 * @param[in]     _rule      the rule, D_DESC_TIE_*.
 */
static void
d_internal_desc_tie_rule(
    struct dj_desc*               _session,
    const struct dj_desc_reading* _readings,
    size_t                        _count,
    uint8_t*                      _keep,
    unsigned                      _rule
)
{
    int64_t  measure[D_CFG_DESC_READINGS] = { 0 };
    size_t   best = _count;

    // the machine's rule asks the session's machine
    if (_rule == D_DESC_TIE_MACHINE)
    {
        d_internal_desc_tie_machine(_session,
                                    _readings,
                                    _count,
                                    _keep);

        return;
    }

    int parts = ( (_rule != D_DESC_TIE_SHALLOW)  &&
                  (_rule != D_DESC_TIE_DEEP)     &&
                  (_rule != D_DESC_TIE_KNOWN)    &&
                  (_rule != D_DESC_TIE_FIRST) );

    // a rule of parts parts nothing where a tied reading has none
    for (size_t i = 0; i < _count; ++i)
    {
        if ( (_keep[i])  &&
             (parts)     &&
             (_readings[i].part_count == 0u) )
        {
            return;
        }
    }

    // each tied reading, measured as the rule asks
    for (size_t i = 0; i < _count; ++i)
    {
        if (!_keep[i])
        {
            continue;
        }

        measure[i] = (_rule == D_DESC_TIE_FIRST)   ? (int64_t)i
                   : (_rule == D_DESC_TIE_SHALLOW)
                         ? d_internal_desc_tie_depth(_readings[i].meaning)
                   : (_rule == D_DESC_TIE_DEEP)
                         ? -d_internal_desc_tie_depth(_readings[i].meaning)
                   : (_rule == D_DESC_TIE_KNOWN)
                         ? d_internal_desc_tie_new(_readings[i].meaning)
                   : (_rule == D_DESC_TIE_ORDER) ? 0
                   : d_internal_desc_tie_parts(_session,
                                               &_readings[i],
                                               _rule);

        // the best so far: the lowest measure, or first in order
        if ( (best == _count)              ||
             (measure[i] < measure[best])  ||
             ( (_rule == D_DESC_TIE_ORDER) &&
               (d_internal_desc_tie_order(_session,
                                          &_readings[i],
                                          &_readings[best]) < 0) ) )
        {
            best = i;
        }
    }

    // a reading measured worse than the best leaves the tie
    for (size_t i = 0; i < _count; ++i)
    {
        if ( (_keep[i]) &&
             ( (_rule == D_DESC_TIE_ORDER)
                   ? (d_internal_desc_tie_order(_session,
                                                &_readings[i],
                                                &_readings[best]) != 0)
                   : (measure[i] != measure[best]) ) )
        {
            _keep[i] = 0u;
        }
    }

    return;
}

/**
 * @brief Ranks readings of one cost - penalty and words left out (DS6 A): of
 *        those not ranked yet, the ones the chain keeps take the next rank,
 *        until all have one; refused ties rank all 0.
 *
 * @note The chain's rules are taken in order until one reading is left; those
 *       left take the rank, and the rest go round again.
 *
 * @param[in,out] _session   the session: its ties.
 * @param[in,out] _readings  the group's readings; each one's rank is set.
 * @param[in]     _count     how many, D_CFG_DESC_READINGS at most: a group
 *                           larger is not ranked.
 * @return the rule that left one reading first, 0 if none did.
 */
static unsigned
d_internal_desc_tie_group(
    struct dj_desc*         _session,
    struct dj_desc_reading* _readings,
    size_t                  _count
)
{
    uint8_t   left[D_CFG_DESC_READINGS] = { 0 };
    uint8_t   keep[D_CFG_DESC_READINGS] = { 0 };
    size_t    remaining = _count;
    size_t    i = 0u;
    unsigned  rank   = 0;
    unsigned  parted = 0;

    // a group larger than a report holds: not ranked
    if (_count > D_CFG_DESC_READINGS)
    {
        return 0;
    }

    // every reading starts tied, unranked
    for (i = 0; i < _count; ++i)
    {
        left[i]           = 1u;
        _readings[i].rank = 0u;
    }

    if ( (_count < 2u) ||
         (_session->ties.accept != D_DESC_TIES_RESOLVE) )
    {
        return 0;
    }

    // rank after rank, until every reading has one
    for (; remaining != 0u; ++rank)
    {
        memcpy(keep,
               left,
               _count);
        size_t kept = remaining;
        unsigned by = 0;

        // each rule of the chain, while more than one is left
        for (size_t k = 0;
             ( (k < _session->ties.count) &&
               (kept > 1u) );
             ++k)
        {
            d_internal_desc_tie_rule(_session,
                                     _readings,
                                     _count,
                                     keep,
                                     _session->ties.rules[k]);

            for (i = 0, kept = 0; i < _count; ++i)
            {
                kept += keep[i];
            }

            by = (kept == 1u) ? _session->ties.rules[k] : 0u;
        }

        // the readings left share this rank
        for (i = 0; i < _count; ++i)
        {
            if (keep[i])
            {
                _readings[i].rank = (uint8_t)rank;
                left[i]           = 0u;
                --remaining;
            }
        }

        parted = (rank == 0u) ? by : parted;
    }

    return parted;
}

/*
d_desc_internal_rank_readings
  The report's readings, in order of cost, are taken in groups of one cost, each
ranked by d_internal_desc_tie_group and then sorted by rank, a stable insertion
sort so that readings of one rank stay as read. The first group says whether the
best readings tied, and which rule parted them.
*/
void
d_desc_internal_rank_readings(
    struct dj_desc*        _session,
    struct dj_desc_report* _report
)
{
    unsigned                parted = 0u;
    size_t                  hi = 0u;
    size_t                  j = 0u;

    _report->tied   = 0u;
    _report->parted = 0u;

    // each run of readings at one cost
    for (size_t lo = 0; lo < _report->count; lo = hi)
    {
        for (hi = lo + 1u;
             ( (hi < _report->count) &&
               ( (unsigned)_report->readings[hi].penalty +
                 _report->readings[hi].left_out ==
                 (unsigned)_report->readings[lo].penalty +
                 _report->readings[lo].left_out ) );
             ++hi)
        {
        }

        parted = d_internal_desc_tie_group(_session,
                                           &_report->readings[lo],
                                           hi - lo);

        // the readings at the best cost: how many tied, and which rule parted
        // them
        if (lo == 0u)
        {
            _report->tied   = (uint16_t)( (hi > 1u) ? hi : 0u );
            _report->parted = (uint8_t)parted;
        }

        // by rank, readings of one rank as read
        for (size_t i = lo + 1u; i < hi; ++i)
        {
            struct dj_desc_reading moving = _report->readings[i];

            // moved back past those that rank after it
            for (j = i;
                 ( (j > lo) &&
                   (_report->readings[j - 1u].rank > moving.rank) );
                 --j)
            {
                _report->readings[j] = _report->readings[j - 1u];
            }

            _report->readings[j] = moving;
        }
    }

    return;
}
