/*******************************************************************************
* djinterp [c][desc]                                                 desc_ties.c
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
*                                                            revised: 2026.12.06
*******************************************************************************/
#include "./desc_internal.h"  // corresponding header
// std
#include <string.h>  // memcpy, memset


//==============================================================================
// 1.  THE RULES' NAMES
//==============================================================================

// d_internal_desc_tie_names
//   constant: each rule's name, by its number.
static const char* const d_internal_desc_tie_names[D_DESC_TIE_RULE_COUNT] =
{
    "",      "near",  "far",  "fewer", "more",    "shallow", "deep",
    "order", "rank",  "known", "heard", "machine", "first"
};

const char*
d_desc_tie_name(
    unsigned _rule
)
{
    return (_rule < D_DESC_TIE_RULE_COUNT) ? d_internal_desc_tie_names[_rule]
                                           : "";
}

/*
d_internal_desc_tie_lower
  A byte in lower case, if it is an ASCII letter.
*/
static char
d_internal_desc_tie_lower(
    char _c
)
{
    return ( (_c >= 'A') && (_c <= 'Z') ) ? (char)(_c - 'A' + 'a') : _c;
}

/*
d_internal_desc_tie_space
  Whether a byte is ASCII white space.
*/
static int
d_internal_desc_tie_space(
    char _c
)
{
    return (_c == ' ') || (_c == '\t') || (_c == '\n') || (_c == '\r') ||
           (_c == '\v') || (_c == '\f');
}

unsigned
d_desc_tie_find(
    const char*  _name,
    size_t       _size
)
{
    const char*  known;
    unsigned     rule;
    size_t       i;

    if (_name == NULL)
    {
        return D_DESC_TIE_END;
    }

    for (rule = 1u; rule < D_DESC_TIE_RULE_COUNT; ++rule)
    {
        known = d_internal_desc_tie_names[rule];

        for (i = 0; (i < _size) && (known[i] != '\0') &&
                    (d_internal_desc_tie_lower(_name[i]) == known[i]); ++i)
        {
        }

        if ( (i == _size) && (known[i] == '\0') )
        {
            return rule;
        }
    }

    return D_DESC_TIE_END;
}


//==============================================================================
// 2.  A CHAIN AS TEXT
//==============================================================================

int
d_desc_ties_parse(
    struct dj_desc_ties*   _ties,
    const char*            _text,
    size_t                 _size
)
{
    uint8_t   rules[D_DESC_TIE_CHAIN];
    size_t    count = 0;
    size_t    at    = 0;
    size_t    begin;
    size_t    end;
    unsigned  rule;

    if ( (_ties == NULL) || ( (_text == NULL) && (_size != 0u) ) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    // white space alone is no rule
    while ( (at < _size) && d_internal_desc_tie_space(_text[at]) )
    {
        ++at;
    }

    for (at = (at == _size) ? _size + 1u : 0u; at <= _size; ++at)
    {
        begin = at;

        while ( (at < _size) && (_text[at] != ',') )
        {
            ++at;
        }

        for (end = at; (begin < end) &&
                       d_internal_desc_tie_space(_text[begin]); ++begin)
        {
        }

        while ( (end > begin) && d_internal_desc_tie_space(_text[end - 1u]) )
        {
            --end;
        }

        rule = d_desc_tie_find(_text + begin, end - begin);

        if ( (rule == D_DESC_TIE_END) || (count >= D_DESC_TIE_CHAIN) )
        {
            return D_DESC_BAD_ARGUMENT;
        }

        rules[count++] = (uint8_t)rule;
    }

    memset(_ties->rules, 0, sizeof(_ties->rules));

    if (count != 0u)
    {
        memcpy(_ties->rules, rules, count);
    }

    _ties->count = (uint8_t)count;

    return 0;
}

/*
d_internal_desc_ties_put
  Puts text after the *_length bytes written, as much as fits with its NUL,
and counts all of it, as snprintf does.
*/
static void
d_internal_desc_ties_put(
    char*        _out,
    size_t       _capacity,
    size_t*      _length,
    const char*  _text
)
{
    for (; *_text != '\0'; ++_text, ++*_length)
    {
        if ( (_out != NULL) && (*_length + 1u < _capacity) )
        {
            _out[*_length]      = *_text;
            _out[*_length + 1u] = '\0';
        }
    }

    return;
}

size_t
d_desc_ties_write(
    const struct dj_desc_ties*   _ties,
    char*                        _out,
    size_t                       _capacity
)
{
    size_t length = 0;
    size_t i;

    if ( (_out != NULL) && (_capacity != 0u) )
    {
        _out[0] = '\0';
    }

    if (_ties == NULL)
    {
        return 0;
    }

    for (i = 0; (i < _ties->count) && (i < D_DESC_TIE_CHAIN); ++i)
    {
        if (i != 0u)
        {
            d_internal_desc_ties_put(_out, _capacity, &length, ",");
        }

        d_internal_desc_ties_put(_out, _capacity, &length,
                                 d_desc_tie_name(_ties->rules[i]));
    }

    return length;
}


//==============================================================================
// 3.  A SESSION'S TIES
//==============================================================================

int
d_desc_ties_default(
    struct dj_desc_ties* _ties
)
{
    static const char rules[] = D_CFG_DESC_TIE_RULES;
    int               status;

    if (_ties == NULL)
    {
        return D_DESC_BAD_ARGUMENT;
    }

    memset(_ties, 0, sizeof(*_ties));
    _ties->accept = (uint8_t)D_CFG_DESC_TIES;
    _ties->offer  = (uint8_t)D_CFG_DESC_TIE_OFFER;
    status        = d_desc_ties_parse(_ties, rules, sizeof(rules) - 1u);

    if (status != 0)
    {
        _ties->count    = 1u;
        _ties->rules[0] = (uint8_t)D_DESC_TIE_NEAR;
    }

    return status;
}

int
d_desc_set_ties(
    struct dj_desc*              _session,
    const struct dj_desc_ties*   _ties
)
{
    size_t i;

    if ( (_session == NULL) || (_ties == NULL) || (_ties->accept > 1u) ||
         (_ties->offer > 1u) || (_ties->count > D_DESC_TIE_CHAIN) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    for (i = 0; i < _ties->count; ++i)
    {
        if ( (_ties->rules[i] == D_DESC_TIE_END) ||
             (_ties->rules[i] >= D_DESC_TIE_RULE_COUNT) )
        {
            return D_DESC_BAD_ARGUMENT;
        }
    }

    _session->ties          = *_ties;
    _session->ties.reserved = 0u;
    memset(_session->ties.rules + _ties->count, 0,
           D_DESC_TIE_CHAIN - _ties->count);

    return 0;
}

const struct dj_desc_ties*
d_desc_ties(
    const struct dj_desc* _session
)
{
    return (_session != NULL) ? &_session->ties : NULL;
}

int
d_desc_set_ties_text(
    struct dj_desc*  _session,
    unsigned         _accept,
    unsigned         _offer,
    const char*      _rules,
    size_t           _size
)
{
    struct dj_desc_ties ties;

    if ( (_session == NULL) || (_accept > 1u) || (_offer > 1u) )
    {
        return D_DESC_BAD_ARGUMENT;
    }

    ties        = _session->ties;
    ties.accept = (uint8_t)_accept;
    ties.offer  = (uint8_t)_offer;

    if (d_desc_ties_parse(&ties, _rules, _size) != 0)
    {
        return D_DESC_BAD_ARGUMENT;
    }

    return d_desc_set_ties(_session, &ties);
}


//==============================================================================
// 4.  A READING'S PARTS
//==============================================================================

// dj_internal_desc_flat
//   struct: a reading's parts as they are found, in the session's buffer.
struct dj_internal_desc_flat
{
    struct dj_desc*   session;
    size_t            count;
    int               over;    // more than D_CFG_DESC_PARTS
    int               spent;   // the scratch is
};

static void d_internal_desc_flat_node(struct dj_internal_desc_flat*   _f,
                                      const struct dj_desc_trace*     _node,
                                      size_t                          _parent);

/*
d_internal_desc_flat_items
  A list's or a run's items, in order, each a part of _parent. Its node holds
the list or run so far and the item it adds; a list's first holds its first
item alone, a run's first nothing.
*/
static void
d_internal_desc_flat_items(
    struct dj_internal_desc_flat*   _f,
    const struct dj_desc_trace*     _node,
    size_t                          _parent
)
{
    const struct dj_desc_trace*    at;
    const struct dj_desc_trace**   items;
    size_t                         n = 0;
    size_t                         i;

    for (at = _node; (at != NULL) && (at->count == 2u); at = at->kids[0])
    {
        ++n;
    }

    n += ( (at != NULL) && (at->count == 1u) ) ? 1u : 0u;

    if (n == 0u)
    {
        return;
    }

    items = (const struct dj_desc_trace**)d_desc_arena_get(
                _f->session->scratch, sizeof(*items) * n);

    if (items == NULL)
    {
        _f->spent = 1;

        return;
    }

    i = n;

    for (at = _node; (at != NULL) && (at->count == 2u); at = at->kids[0])
    {
        items[--i] = at->kids[1];
    }

    if ( (at != NULL) && (at->count == 1u) )
    {
        items[--i] = at->kids[0];
    }

    for (i = 0; (i < n) && !_f->over && !_f->spent; ++i)
    {
        d_internal_desc_flat_node(_f, items[i], _parent);
    }

    return;
}

/*
d_internal_desc_flat_node
  A node's parts: a construction's or a list's own, then its children's. A
run is not a part: its items are parts of the construction whose run it is.
*/
static void
d_internal_desc_flat_node(
    struct dj_internal_desc_flat*   _f,
    const struct dj_desc_trace*     _node,
    size_t                          _parent
)
{
    struct dj_desc_part*   part;
    size_t                 at;
    size_t                 i;

    if ( (_node == NULL) || _f->over || _f->spent )
    {
        return;
    }

    if (_node->kind == D_DESC_TRACE_RUN)
    {
        d_internal_desc_flat_items(_f, _node, _parent);

        return;
    }

    if (_f->count >= (size_t)D_CFG_DESC_PARTS)
    {
        _f->over = 1;

        return;
    }

    at             = _f->count++;
    part           = &_f->session->parts[at];
    part->name     = _node->name;
    part->start    = _node->start;
    part->end      = _node->end;
    part->parent   = (uint16_t)_parent;
    part->reserved = 0u;

    if (_node->kind == D_DESC_TRACE_LIST)
    {
        d_internal_desc_flat_items(_f, _node, at);

        return;
    }

    for (i = 0; i < _node->count; ++i)
    {
        d_internal_desc_flat_node(_f, _node->kids[i], at);
    }

    return;
}

int
d_desc_reading_parts(
    struct dj_desc*                 _session,
    const struct dj_desc_trace*     _trace,
    const struct dj_desc_part**     _parts,
    uint16_t*                       _count
)
{
    struct dj_internal_desc_flat   flat;
    struct dj_desc_part*           kept;

    *_parts       = NULL;
    *_count       = 0u;
    flat.session  = _session;
    flat.count    = 0;
    flat.over     = 0;
    flat.spent    = 0;
    d_internal_desc_flat_node(&flat, _trace, 0u);

    if (flat.spent)
    {
        return -1;
    }

    if ( flat.over || (flat.count == 0u) )
    {
        return 0;
    }

    kept = (struct dj_desc_part*)d_desc_arena_get(
               _session->scratch, sizeof(*kept) * flat.count);

    if (kept == NULL)
    {
        return -1;
    }

    memcpy(kept, _session->parts, sizeof(*kept) * flat.count);
    *_parts = kept;
    *_count = (uint16_t)flat.count;

    return 0;
}


//==============================================================================
// 5.  THE RULES
//==============================================================================

/*
d_internal_desc_tie_depth
  How deeply a term nests: an atom 0, a list one more than its deepest item.
*/
static int64_t
d_internal_desc_tie_depth(
    const struct dj_desc_term* _term
)
{
    int64_t  deepest = 0;
    int64_t  depth;
    size_t   i;

    if ( (_term == NULL) || (_term->kind != D_DESC_TERM_LIST) )
    {
        return 0;
    }

    for (i = 0; i < _term->count; ++i)
    {
        depth = d_internal_desc_tie_depth(_term->items[i]);

        if (depth > deepest)
        {
            deepest = depth;
        }
    }

    return deepest + 1;
}

/*
d_internal_desc_tie_new
  How many words a term reads as new: symbols no lexicon had.
*/
static int64_t
d_internal_desc_tie_new(
    const struct dj_desc_term* _term
)
{
    int64_t  count = 0;
    size_t   i;

    if (_term == NULL)
    {
        return 0;
    }

    if (_term->kind == D_DESC_TERM_SYMBOL)
    {
        return (_term->flags & D_DESC_TERM_FLAG_NEW) ? 1 : 0;
    }

    if (_term->kind == D_DESC_TERM_LIST)
    {
        for (i = 0; i < _term->count; ++i)
        {
            count += d_internal_desc_tie_new(_term->items[i]);
        }
    }

    return count;
}

/*
d_internal_desc_tie_index
  Where a construction is in the session's grammar, by its name: the first of
that name; the grammar's count for none.
*/
static size_t
d_internal_desc_tie_index(
    const struct dj_desc*  _session,
    uint32_t               _name
)
{
    size_t i;

    for (i = 0; i < _session->grammar.count; ++i)
    {
        if (_session->grammar.constructions[i].name == _name)
        {
            return i;
        }
    }

    return _session->grammar.count;
}

/*
d_internal_desc_tie_parts
  What a rule that reads parts measures of a reading, the less the better:
near's sum, far's negated; the constructions, fewer's count, more's negated;
rank's sum; heard's count, negated.
*/
static int64_t
d_internal_desc_tie_parts(
    const struct dj_desc*           _session,
    const struct dj_desc_reading*   _reading,
    unsigned                        _rule
)
{
    const struct dj_desc_part*   part;
    int64_t                      sum = 0;
    size_t                       i;
    size_t                       k;

    for (i = 0; i < _reading->part_count; ++i)
    {
        part = &_reading->parts[i];

        if ( (_rule == D_DESC_TIE_NEAR) || (_rule == D_DESC_TIE_FAR) )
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
            k    = d_internal_desc_tie_index(_session, part->name);
            sum += (k < _session->grammar.count)
                       ? (int64_t)_session->grammar.constructions[k].rank
                       : 0;
        }
        else if (_rule == D_DESC_TIE_HEARD)
        {
            for (k = 0; (k < _session->heard.used) &&
                        (_session->heard.names[k] != part->name); ++k)
            {
            }

            sum += (k < _session->heard.used) ? 1 : 0;
        }
        else
        {
            ++sum;
        }
    }

    return ( (_rule == D_DESC_TIE_FAR) || (_rule == D_DESC_TIE_MORE) ||
             (_rule == D_DESC_TIE_HEARD) ) ? -sum : sum;
}

/*
d_internal_desc_tie_order
  Whether _a's constructions come before _b's in the grammars (-1), with
them (0) or after (1), compared as they read the sentence, left to right; of
two that agree as far as one goes, the shorter first.
*/
static int
d_internal_desc_tie_order(
    const struct dj_desc*           _session,
    const struct dj_desc_reading*   _a,
    const struct dj_desc_reading*   _b
)
{
    size_t  i = 0;
    size_t  j = 0;
    size_t  x;
    size_t  y;

    for (;; ++i, ++j)
    {
        while ( (i < _a->part_count) && (_a->parts[i].name == 0u) )
        {
            ++i;
        }

        while ( (j < _b->part_count) && (_b->parts[j].name == 0u) )
        {
            ++j;
        }

        if ( (i == _a->part_count) || (j == _b->part_count) )
        {
            return (i != _a->part_count) ? 1
                 : (j != _b->part_count) ? -1 : 0;
        }

        if (_a->parts[i].name != _b->parts[j].name)
        {
            x = d_internal_desc_tie_index(_session, _a->parts[i].name);
            y = d_internal_desc_tie_index(_session, _b->parts[j].name);

            if (x != y)
            {
                return (x < y) ? -1 : 1;
            }
        }
    }
}

/*
d_internal_desc_tie_machine
  The machine rule: the ties' fn_desc_tie, given the readings in play as an
array, in the order read. None, a machine that cannot tell, or one that keeps
none, keeps them all.
*/
static void
d_internal_desc_tie_machine(
    struct dj_desc*                 _session,
    const struct dj_desc_reading*   _readings,
    size_t                          _count,
    uint8_t*                        _keep
)
{
    struct dj_desc_reading  tied[D_CFG_DESC_READINGS];
    uint8_t                 said[D_CFG_DESC_READINGS];
    size_t                  at[D_CFG_DESC_READINGS];
    size_t                  n    = 0;
    size_t                  kept = 0;
    size_t                  i;

    if (_session->ties.machine == NULL)
    {
        return;
    }

    memset(tied, 0, sizeof(tied));

    for (i = 0; i < _count; ++i)
    {
        if (_keep[i])
        {
            tied[n]   = _readings[i];
            said[n]   = 1u;
            at[n++]   = i;
        }
    }

    if (_session->ties.machine(_session->ties.context, _session, tied, n,
                               said) != 0)
    {
        return;
    }

    for (i = 0; i < n; ++i)
    {
        kept += (said[i] != 0u) ? 1u : 0u;
    }

    for (i = 0; (i < n) && (kept != 0u); ++i)
    {
        _keep[at[i]] = (uint8_t)( (said[i] != 0u) ? 1u : 0u );
    }

    return;
}

/*
d_internal_desc_tie_rule
  One rule: of the readings in play (_keep), keeps the ones it likes best. A
rule that reads parts keeps them all when one has none recorded.
*/
static void
d_internal_desc_tie_rule(
    struct dj_desc*                 _session,
    const struct dj_desc_reading*   _readings,
    size_t                          _count,
    uint8_t*                        _keep,
    unsigned                        _rule
)
{
    int64_t  measure[D_CFG_DESC_READINGS];
    size_t   best = _count;
    size_t   i;
    int      parts;

    if (_rule == D_DESC_TIE_MACHINE)
    {
        d_internal_desc_tie_machine(_session, _readings, _count, _keep);

        return;
    }

    parts = (_rule != D_DESC_TIE_SHALLOW) && (_rule != D_DESC_TIE_DEEP) &&
            (_rule != D_DESC_TIE_KNOWN) && (_rule != D_DESC_TIE_FIRST);

    for (i = 0; i < _count; ++i)
    {
        if ( _keep[i] && parts && (_readings[i].part_count == 0u) )
        {
            return;
        }
    }

    for (i = 0; i < _count; ++i)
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
                   : d_internal_desc_tie_parts(_session, &_readings[i],
                                               _rule);

        if ( (best == _count) || (measure[i] < measure[best]) ||
             ( (_rule == D_DESC_TIE_ORDER) &&
               (d_internal_desc_tie_order(_session, &_readings[i],
                                          &_readings[best]) < 0) ) )
        {
            best = i;
        }
    }

    for (i = 0; i < _count; ++i)
    {
        if ( _keep[i] &&
             ( (_rule == D_DESC_TIE_ORDER)
                   ? (d_internal_desc_tie_order(_session, &_readings[i],
                                                &_readings[best]) != 0)
                   : (measure[i] != measure[best]) ) )
        {
            _keep[i] = 0u;
        }
    }

    return;
}

/*
d_internal_desc_tie_group
  Ranks readings of one cost - penalty and words left out (DS6 A): of those
not ranked yet, the ones the chain keeps take the next rank, until all have
one; refused ties rank all 0. Returns the rule that left one reading first,
0 if none did.
*/
static unsigned
d_internal_desc_tie_group(
    struct dj_desc*           _session,
    struct dj_desc_reading*   _readings,
    size_t                    _count
)
{
    uint8_t   left[D_CFG_DESC_READINGS];
    uint8_t   keep[D_CFG_DESC_READINGS];
    size_t    remaining = _count;
    size_t    kept;
    size_t    i;
    size_t    k;
    unsigned  rank   = 0;
    unsigned  parted = 0;
    unsigned  by;

    for (i = 0; i < _count; ++i)
    {
        left[i]           = 1u;
        _readings[i].rank = 0u;
    }

    if ( (_count < 2u) || (_session->ties.accept != D_DESC_TIES_RESOLVE) )
    {
        return 0;
    }

    for (; remaining != 0u; ++rank)
    {
        memcpy(keep, left, _count);
        kept = remaining;
        by   = 0;

        for (k = 0; (k < _session->ties.count) && (kept > 1u); ++k)
        {
            d_internal_desc_tie_rule(_session, _readings, _count, keep,
                                     _session->ties.rules[k]);

            for (i = 0, kept = 0; i < _count; ++i)
            {
                kept += keep[i];
            }

            by = (kept == 1u) ? _session->ties.rules[k] : 0u;
        }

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

void
d_desc_rank_readings(
    struct dj_desc*           _session,
    struct dj_desc_report*    _report
)
{
    struct dj_desc_reading  moving;
    unsigned                parted;
    size_t                  lo;
    size_t                  hi;
    size_t                  i;
    size_t                  j;

    _report->tied   = 0u;
    _report->parted = 0u;

    for (lo = 0; lo < _report->count; lo = hi)
    {
        for (hi = lo + 1u;
             (hi < _report->count) &&
             ( (unsigned)_report->readings[hi].penalty +
               _report->readings[hi].left_out ==
               (unsigned)_report->readings[lo].penalty +
               _report->readings[lo].left_out ); ++hi)
        {
        }

        parted = d_internal_desc_tie_group(_session, &_report->readings[lo],
                                           hi - lo);

        if (lo == 0u)
        {
            _report->tied   = (uint16_t)( (hi > 1u) ? hi : 0u );
            _report->parted = (uint8_t)parted;
        }

        // by rank, readings of one rank as read
        for (i = lo + 1u; i < hi; ++i)
        {
            moving = _report->readings[i];

            for (j = i; (j > lo) &&
                        (_report->readings[j - 1u].rank > moving.rank); --j)
            {
                _report->readings[j] = _report->readings[j - 1u];
            }

            _report->readings[j] = moving;
        }
    }

    return;
}
