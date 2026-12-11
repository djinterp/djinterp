/*******************************************************************************
* djinterp [c][tools]                                          desc_gen_layout.c
*
*   desc_gen's feature layout, as gen_desc.py made it. A dimension sits at one
* place, coded one way, in every language that has it; dimensions are placed
* most common first (the most languages, then the registry's rank), those
* that the same languages share together; a field never crosses an octet;
* and two dimensions no one language has both may share bits, so a
* language's word holds only octets of its own. A dimension is as wide as the
* largest code a built language uses of it. The unit also writes the layout's
* report, and checks the three-language fixture against the layout made by
* hand (--selftest).
*
*
* path:      /src/djinterp/tools/desc_gen/desc_gen_layout.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.11
*******************************************************************************/
#include "../../../../inc/djinterp/tools/desc_gen/desc_gen.h"  // corresponding header

// std
#include <stdio.h>   // fputs, printf
#include <string.h>  // memset, strcmp


/*
TABLE OF CONTENTS
=================
1.  THE DATA'S PARTS
2.  PLACING THE DIMENSIONS
3.  EACH LANGUAGE'S WORD
4.  THE REPORT
5.  THE SELF-TEST
*/

//==============================================================================
// 1.  THE DATA'S PARTS
//==============================================================================

// D_DESC_GEN_FEATURE_BITS_MOST
//   constant: the widest feature word the engine may have
// (D_CFG_DESC_FEATURE_BITS).
#define D_DESC_GEN_FEATURE_BITS_MOST 64u

/**
 * @brief A language of a tree's, by its place in tag order.
 *
 * @param[in] _data   the tree's data.
 * @param[in] _index  the place.
 * @return the language.
 */
const struct dj_desc_gen_lang*
d_desc_gen_lang(
    const struct dj_desc_gen_data* _data,
    size_t                         _index
)
{
    return (const struct dj_desc_gen_lang*)d_desc_gen_at(&_data->langs,
                                                         _index);
}

/**
 * @brief A dimension of a tree's, by its place in the registry.
 *
 * @param[in] _data   the tree's data.
 * @param[in] _index  the place.
 * @return the dimension.
 */
const struct dj_desc_gen_dim*
d_desc_gen_dim(
    const struct dj_desc_gen_data* _data,
    size_t                         _index
)
{
    return (const struct dj_desc_gen_dim*)d_desc_gen_at(&_data->dims,
                                                        _index);
}

/**
 * @brief The languages in the order gen_desc.py built them in: one first,
 *        the rest by tag.
 *
 * @param[in,out] _gen    the run's memory.
 * @param[in]     _data   the tree's data.
 * @param[in]     _first  the tag that goes first.
 * @param[out]    _order  the languages' places (size_t), put at its end.
 * @return 0, or -1 for no memory, said.
 */
int
d_desc_gen_built(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    const char*                    _first,
    struct dj_desc_gen_array*      _order
)
{
    size_t pass = 0u;
    size_t i    = 0u;

    // the first, then the others, each pass in tag order
    for (pass = 0u; pass < 2u; ++pass)
    {
        // each language of the pass
        for (i = 0u; i < _data->langs.count; ++i)
        {
            const int first = (strcmp(d_desc_gen_lang(_data,
                                                      i)->tag,
                                      _first) == 0);
            size_t*   slot  = NULL;

            // not this pass's
            if (first != (pass == 0u))
            {
                continue;
            }

            slot = (size_t*)d_desc_gen_push(_gen,
                                            _order);

            // no memory: said
            if (slot == NULL)
            {
                return -1;
            }

            *slot = i;
        }
    }

    return 0;
}

/**
 * @brief The narrowest unsigned type that holds a word of so many octets.
 *
 * @param[in] _octets  the octets.
 * @return the type's name.
 */
const char*
d_desc_gen_word_type(
    unsigned _octets
)
{
    return (_octets == 1u) ? "uint8_t"
         : (_octets == 2u) ? "uint16_t"
         : (_octets <= 4u) ? "uint32_t"
                           : "uint64_t";
}

/**
 * @brief A value's code, by its name, in a dimension.
 *
 * @param[in] _dim   the dimension.
 * @param[in] _name  the value's name.
 * @return the code, or 0 where it has none.
 */
static
long
d_internal_desc_gen_code_of(
    const struct dj_desc_gen_dim* _dim,
    const char*                   _name
)
{
    size_t i = 0u;

    // each value
    for (i = 0u; i < _dim->values.count; ++i)
    {
        const struct dj_desc_gen_value* const value =
            (const struct dj_desc_gen_value*)d_desc_gen_at(&_dim->values,
                                                           i);

        // found
        if (strcmp(value->name,
                   _name) == 0)
        {
            return value->code;
        }
    }

    return 0;
}

/**
 * @brief Whether two dimensions' users are the same languages, or share
 *        one.
 *
 * @param[in] _a     a dimension's place.
 * @param[in] _b     another's.
 * @param[in] _same  1 to ask the same; 0 to ask one shared.
 * @return 1 or 0.
 */
static
int
d_internal_desc_gen_users(
    const struct dj_desc_gen_place* _a,
    const struct dj_desc_gen_place* _b,
    int                             _same
)
{
    size_t i = 0u;
    size_t k = 0u;

    // the same: as many, each the same
    if (_same != 0)
    {
        // a different count
        if (_a->users.count != _b->users.count)
        {
            return 0;
        }

        // each, in order
        for (i = 0u; i < _a->users.count; ++i)
        {
            // a different language
            if (*(const size_t*)d_desc_gen_at(&_a->users,
                                              i) !=
                *(const size_t*)d_desc_gen_at(&_b->users,
                                              i))
            {
                return 0;
            }
        }

        return 1;
    }

    // one shared
    for (i = 0u; i < _a->users.count; ++i)
    {
        // each of the other's
        for (k = 0u; k < _b->users.count; ++k)
        {
            // the same language
            if (*(const size_t*)d_desc_gen_at(&_a->users,
                                              i) ==
                *(const size_t*)d_desc_gen_at(&_b->users,
                                              k))
            {
                return 1;
            }
        }
    }

    return 0;
}


//==============================================================================
// 2.  PLACING THE DIMENSIONS
//==============================================================================

/**
 * @brief Each dimension's users, the languages that have it, and the width
 *        of a dimension some language has: the bits of the largest code
 *        those languages use.
 *
 * @param[in,out] _gen   the run.
 * @param[in,out] _data  the tree's data; its places made.
 * @return 0, or -1 for no memory or a field past an octet, said.
 */
static
int
d_internal_desc_gen_widths(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_data* _data
)
{
    size_t d = 0u;
    size_t t = 0u;
    size_t v = 0u;

    // each dimension
    for (d = 0u; d < _data->dims.count; ++d)
    {
        struct dj_desc_gen_place* const     place = &_data->places[d];
        const struct dj_desc_gen_dim* const dim   = d_desc_gen_dim(_data,
                                                                   d);
        long                                top   = 0;

        d_desc_gen_array_init(&place->users,
                              sizeof(size_t));

        // each language that has it: a user, and its codes
        for (t = 0u; t < _data->langs.count; ++t)
        {
            const struct dj_desc_gen_lang* const lang = d_desc_gen_lang(_data,
                                                                        t);
            size_t* slot = NULL;

            // not its
            if (lang->has[d] == 0u)
            {
                continue;
            }

            slot = (size_t*)d_desc_gen_push(_gen,
                                            &place->users);

            // no memory: said
            if (slot == NULL)
            {
                return -1;
            }

            *slot = t;

            // its largest code
            for (v = 0u; v < lang->features[d].count; ++v)
            {
                const long code = d_internal_desc_gen_code_of(
                    dim,
                    d_desc_gen_str(&lang->features[d],
                                   v));

                top = (code > top) ? code : top;
            }
        }

        // its width: the largest code's bits
        while ( (top >> place->width) != 0)
        {
            place->width += 1u;
        }

        // past an octet: refused, where gen_desc.py never ended
        if (place->width > 8u)
        {
            return d_desc_gen_fail(_gen,
                                   "%s's codes need %u bits; a field is one "
                                   "octet at most",
                                   dim->name,
                                   place->width);
        }
    }

    return 0;
}

/**
 * @brief Whether a dimension goes before another: more languages, then the
 *        least rank of the dimensions the same languages have, then its own
 *        rank (gen_desc.py's group_key).
 *
 * @param[in] _data  the tree's data.
 * @param[in] _a     a dimension's place.
 * @param[in] _b     another's.
 * @return 1 where _a goes before _b.
 */
static
int
d_internal_desc_gen_before(
    const struct dj_desc_gen_data* _data,
    size_t                         _a,
    size_t                         _b
)
{
    long   rank[2] = { 0, 0 };
    size_t which   = 0u;
    size_t e       = 0u;

    // more languages first
    if (_data->places[_a].users.count != _data->places[_b].users.count)
    {
        return (_data->places[_a].users.count >
                _data->places[_b].users.count) ? 1 : 0;
    }

    // the least rank of each one's group
    for (which = 0u; which < 2u; ++which)
    {
        const size_t d = (which == 0u) ? _a : _b;

        rank[which] = d_desc_gen_dim(_data,
                                     d)->rank;

        // each dimension the same languages have
        for (e = 0u; e < _data->dims.count; ++e)
        {
            // the same languages, some
            if ( (_data->places[e].users.count > 0u) &&
                 (d_internal_desc_gen_users(&_data->places[e],
                                            &_data->places[d],
                                            1) != 0) &&
                 (d_desc_gen_dim(_data,
                                 e)->rank < rank[which]) )
            {
                rank[which] = d_desc_gen_dim(_data,
                                             e)->rank;
            }
        }
    }

    // the group's least rank, then its own
    if (rank[0] != rank[1])
    {
        return (rank[0] < rank[1]) ? 1 : 0;
    }

    return (d_desc_gen_dim(_data,
                           _a)->rank < d_desc_gen_dim(_data,
                                                      _b)->rank) ? 1 : 0;
}

/**
 * @brief Places a dimension: the lowest shift at which its field stays in
 *        one octet and holds no bit of a placed dimension a language of its
 *        has.
 *
 * @param[in,out] _data  the tree's data.
 * @param[in]     _d     the dimension.
 * @param[out]    _room  octets for the bits taken, zeroed by it.
 * @param[in]     _size  their count.
 */
static
void
d_internal_desc_gen_place(
    struct dj_desc_gen_data* _data,
    size_t                   _d,
    unsigned char*           _room,
    size_t                   _size
)
{
    struct dj_desc_gen_place* const place = &_data->places[_d];
    const unsigned                  field = (1u << place->width) - 1u;
    size_t                          e     = 0u;
    unsigned                        shift = 0u;

    memset(_room,
           0,
           _size);

    // the bits of each placed dimension a language of its has
    for (e = 0u; e < _data->dims.count; ++e)
    {
        const struct dj_desc_gen_place* const other = &_data->places[e];

        // placed, and sharing a language
        if ( (other->placed != 0) &&
             (d_internal_desc_gen_users(other,
                                        place,
                                        0) != 0) )
        {
            _room[other->shift / 8u] |=
                (unsigned char)(((1u << other->width) - 1u) <<
                                (other->shift % 8u));
        }
    }

    // the lowest shift free, in one octet
    while ( ( (shift % 8u) + place->width > 8u) ||
            ( (_room[shift / 8u] & (field << (shift % 8u))) != 0u) )
    {
        ++shift;
    }

    place->shift  = shift;
    place->placed = 1;

    return;
}

/**
 * @brief Places every dimension some language has, the first by
 *        d_internal_desc_gen_before first, an even order kept.
 *
 * @param[in,out] _gen   the run.
 * @param[in,out] _data  the tree's data.
 * @return 0, or -1, said.
 */
static
int
d_internal_desc_gen_place_all(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_data* _data
)
{
    const size_t   size  = _data->dims.count + 2u;
    unsigned char* room  = (unsigned char*)d_desc_gen_alloc(_gen,
                                                            size);
    size_t*        order = (size_t*)d_desc_gen_alloc(_gen,
                                                     size * sizeof(size_t));
    size_t         count = 0u;
    size_t         i     = 0u;
    size_t         k     = 0u;

    // no memory: said
    if ( (room == NULL) ||
         (order == NULL) )
    {
        return -1;
    }

    // those some language has, sorted stably
    for (i = 0u; i < _data->dims.count; ++i)
    {
        // none has it
        if (_data->places[i].users.count == 0u)
        {
            continue;
        }

        // moved up past each that goes after it
        for (k = count; (k > 0u) && (d_internal_desc_gen_before(
                                          _data,
                                          i,
                                          order[k - 1u]) != 0); --k)
        {
            order[k] = order[k - 1u];
        }

        order[k] = i;
        ++count;
    }

    // each placed, in that order
    for (i = 0u; i < count; ++i)
    {
        d_internal_desc_gen_place(_data,
                                  order[i],
                                  room,
                                  size);
    }

    return 0;
}


//==============================================================================
// 3.  EACH LANGUAGE'S WORD
//==============================================================================

/**
 * @brief A language's word: its fields, their high bits, its octets, and
 *        the bits of others' fields within them; refused past 64 bits.
 *
 * @param[in,out] _gen   the run.
 * @param[in,out] _data  the tree's data.
 * @param[in]     _t     the language.
 * @return 0, or -1 for a word past 64 bits, said.
 */
static
int
d_internal_desc_gen_word(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_data* _data,
    size_t                   _t
)
{
    struct dj_desc_gen_word* const word = &_data->words[_t];
    uint64_t                       span = 0u;
    size_t                         d    = 0u;
    unsigned                       top  = 0u;

    memset(word,
           0,
           sizeof(*word));

    // its own fields: their bits, the highest one after them all
    for (d = 0u; d < _data->dims.count; ++d)
    {
        const struct dj_desc_gen_place* const place = &_data->places[d];

        // a dimension of its
        if ( (place->placed != 0) &&
             (d_desc_gen_lang(_data,
                              _t)->has[d] != 0u) )
        {
            top = (place->shift + place->width > top)
                      ? (place->shift + place->width)
                      : top;
        }
    }

    // past 64 bits: refused
    if (top > D_DESC_GEN_FEATURE_BITS_MOST)
    {
        return d_desc_gen_fail(_gen,
                               "%s's features need %u bits; desc's feature "
                               "word holds at most %u "
                               "(D_CFG_DESC_FEATURE_BITS)",
                               d_desc_gen_lang(_data,
                                               _t)->name,
                               top,
                               D_DESC_GEN_FEATURE_BITS_MOST);
    }

    word->bits   = top;
    word->octets = (top > 0u) ? ((top + 7u) / 8u) : 1u;
    span         = (word->octets >= 8u)
                       ? ~(uint64_t)0u
                       : (((uint64_t)1u << (8u * word->octets)) - 1u);

    // each placed dimension: its, or another's seen in its octets
    for (d = 0u; d < _data->dims.count; ++d)
    {
        const struct dj_desc_gen_place* const place = &_data->places[d];
        uint64_t                              field = 0u;

        // not placed: no bits
        if (place->placed == 0)
        {
            continue;
        }

        field = (place->shift >= 64u)
                    ? 0u
                    : ((((uint64_t)1u << place->width) - 1u) << place->shift);

        // its own, or another's
        if (d_desc_gen_lang(_data,
                            _t)->has[d] != 0u)
        {
            word->fields |= field;
            word->hi     |= (uint64_t)1u << (place->shift + place->width - 1u);
        }
        else
        {
            word->foreign |= field & span;
        }
    }

    word->lo      = word->fields & ~word->hi;
    word->unused  = span & ~word->fields & ~word->foreign;
    word->foreign = word->foreign & ~word->fields;

    return 0;
}

/**
 * @brief Lays out a tree's languages: each dimension some language has,
 *        placed, and each language's word.
 *
 * @param[in,out] _gen   the run.
 * @param[in,out] _data  the tree's data; its places and words made.
 * @return 0, or -1, said.
 */
int
d_desc_gen_lay_out(
    struct dj_desc_gen*      _gen,
    struct dj_desc_gen_data* _data
)
{
    size_t t    = 0u;
    int    held = 0;

    _data->places = (struct dj_desc_gen_place*)d_desc_gen_alloc(
        _gen,
        (_data->dims.count + 1u) * sizeof(struct dj_desc_gen_place));
    _data->words  = (struct dj_desc_gen_word*)d_desc_gen_alloc(
        _gen,
        (_data->langs.count + 1u) * sizeof(struct dj_desc_gen_word));
    held          = ( (_data->places != NULL) &&
                      (_data->words != NULL) ) ? 0 : -1;
    held          = (held == 0) ? d_internal_desc_gen_widths(_gen,
                                                             _data)
                                : -1;
    held          = (held == 0) ? d_internal_desc_gen_place_all(_gen,
                                                                _data)
                                : -1;

    // each language's word, in tag order
    for (t = 0u; (held == 0) && (t < _data->langs.count); ++t)
    {
        held = d_internal_desc_gen_word(_gen,
                                        _data,
                                        t);
    }

    return held;
}


//==============================================================================
// 4.  THE REPORT
//==============================================================================

/**
 * @brief How many bits a word has set.
 *
 * @param[in] _bits  the word.
 * @return the count.
 */
static
unsigned
d_internal_desc_gen_count(
    uint64_t _bits
)
{
    unsigned count = 0u;

    // each bit set
    while (_bits != 0u)
    {
        count += (unsigned)(_bits & 1u);
        _bits >>= 1;
    }

    return count;
}

/**
 * @brief The layout's report: each language's octets, and the bits it
 *        holds, leaves unused and sees of others'; then each dimension's
 *        bits and languages. Its lines are joined by "\n", with none after
 *        the last.
 *
 * @param[in,out] _gen   the run's memory.
 * @param[in]     _data  the tree's data, laid out.
 * @param[out]    _out   the text the lines are put in.
 * @return 0, or -1 for no memory, said.
 */
int
d_desc_gen_report(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    struct dj_desc_gen_text*       _out
)
{
    struct dj_desc_gen_array order;
    size_t                   i    = 0u;
    size_t                   u    = 0u;
    int                      held = 0;

    d_desc_gen_array_init(&order,
                          sizeof(size_t));
    held = d_desc_gen_built(_gen,
                            _data,
                            "en",
                            &order);

    // each language, English first
    for (i = 0u; (held == 0) && (i < order.count); ++i)
    {
        const size_t                         t    = *(const size_t*)
            d_desc_gen_at(&order,
                          i);
        const struct dj_desc_gen_word* const w    = &_data->words[t];
        const struct dj_desc_gen_lang* const lang = d_desc_gen_lang(_data,
                                                                    t);

        held = d_desc_gen_line(_gen,
                               _out,
                               "%s (%s): %u octet%s, fields 0x%llX, high "
                               "0x%llX, low 0x%llX",
                               lang->tag,
                               lang->name,
                               w->octets,
                               (w->octets == 1u) ? "" : "s",
                               (unsigned long long)w->fields,
                               (unsigned long long)w->hi,
                               (unsigned long long)w->lo);
        held = (held == 0)
                   ? d_desc_gen_line(_gen,
                                     _out,
                                     "    unused bits %u (0x%llX); others' "
                                     "bits seen %u (0x%llX)",
                                     d_internal_desc_gen_count(w->unused),
                                     (unsigned long long)w->unused,
                                     d_internal_desc_gen_count(w->foreign),
                                     (unsigned long long)w->foreign)
                   : -1;
    }

    // each placed dimension, in the registry's order
    for (i = 0u; (held == 0) && (i < _data->dims.count); ++i)
    {
        const struct dj_desc_gen_place* const place = &_data->places[i];

        // not placed: not in the report
        if (place->placed == 0)
        {
            continue;
        }

        held = d_desc_gen_line(_gen,
                               _out,
                               "  %-9s bits %2u-%-2u ",
                               d_desc_gen_dim(_data,
                                              i)->name,
                               place->shift,
                               place->shift + place->width - 1u);

        // its languages' tags
        for (u = 0u; (held == 0) && (u < place->users.count); ++u)
        {
            held = d_desc_gen_format(
                _gen,
                _out,
                " %s",
                d_desc_gen_lang(_data,
                                *(const size_t*)d_desc_gen_at(&place->users,
                                                              u))->tag);
        }
    }

    return held;
}


//==============================================================================
// 5.  THE SELF-TEST
//==============================================================================

// dj_internal_desc_gen_want_dim
//   struct: a dimension's bits as made by hand.
struct dj_internal_desc_gen_want_dim
{
    const char* name;
    uint64_t    mask;
};

// dj_internal_desc_gen_want_word
//   struct: a language's word as made by hand.
struct dj_internal_desc_gen_want_word
{
    const char* tag;
    uint64_t    fields;
    uint64_t    hi;
    uint64_t    lo;
    unsigned    octets;
};

// dj_internal_desc_gen_want_dims
//   constant: each dimension's bits as made by hand.
static const struct dj_internal_desc_gen_want_dim
    dj_internal_desc_gen_want_dims[] =
{
    { "number",   0x0003u },
    { "person",   0x000Cu },
    { "tense",    0x0030u },
    { "verbform", 0x00C0u },
    { "mood",     0x0300u },
    { "gender",   0x0C00u },
    { "shape",    0x1000u },
    { "case",     0x7000u },
    { NULL,       0u      }
};

// dj_internal_desc_gen_want_words
//   constant: each language's word as made by hand.
static const struct dj_internal_desc_gen_want_word
    dj_internal_desc_gen_want_words[] =
{
    { "en", 0x00FFu, 0x00AAu, 0x0055u, 1u },
    { "fr", 0x1FFFu, 0x1AAAu, 0x0555u, 2u },
    { "la", 0x7FFFu, 0x4AAAu, 0x3555u, 2u },
    { NULL, 0u,      0u,      0u,      0u }
};

/**
 * @brief Checks a laid-out fixture's dimensions against their bits made by
 *        hand; each difference is printed.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _data  the fixture, laid out.
 * @param[out]    _bad   the differences, counted on.
 * @return 0, or -1 for a dimension the fixture does not place, said.
 */
static
int
d_internal_desc_gen_compare_dims(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    unsigned*                      _bad
)
{
    const struct dj_internal_desc_gen_want_dim* want = NULL;
    size_t                                      k    = 0u;

    // each dimension's bits
    for (want = dj_internal_desc_gen_want_dims; want->name != NULL; ++want)
    {
        uint64_t got = 0u;

        // the dimension of that name
        for (k = 0u; k < _data->dims.count; ++k)
        {
            // found
            if (strcmp(d_desc_gen_dim(_data,
                                      k)->name,
                       want->name) == 0)
            {
                break;
            }
        }

        // none, or not placed: refused
        if ( (k == _data->dims.count) ||
             (_data->places[k].placed == 0) )
        {
            return d_desc_gen_fail(_gen,
                                   "selftest: the fixture places no %s",
                                   want->name);
        }

        got = (((uint64_t)1u << _data->places[k].width) - 1u)
              << _data->places[k].shift;

        // not as made by hand: said
        if (got != want->mask)
        {
            printf("selftest: %s at 0x%04llX, not 0x%04llX\n",
                   want->name,
                   (unsigned long long)got,
                   (unsigned long long)want->mask);
            *_bad += 1u;
        }
    }

    return 0;
}

/**
 * @brief Checks a laid-out fixture's words against those made by hand for
 *        English, French and Latin (proto/features): byte 0 shared; byte
 *        1's low nibble French's and Latin's; its high nibble French's
 *        elision or Latin's case. Each difference is printed.
 *
 * @param[in,out] _gen   the run.
 * @param[in]     _data  the fixture, laid out.
 * @param[out]    _bad   the differences, counted on.
 * @return 0, or -1 for a language the fixture lacks, said.
 */
static
int
d_internal_desc_gen_compare_words(
    struct dj_desc_gen*            _gen,
    const struct dj_desc_gen_data* _data,
    unsigned*                      _bad
)
{
    const struct dj_internal_desc_gen_want_word* want = NULL;
    size_t                                       k    = 0u;

    // each language's word
    for (want = dj_internal_desc_gen_want_words; want->tag != NULL; ++want)
    {
        const struct dj_desc_gen_word* w = NULL;

        // the language of that tag
        for (k = 0u; k < _data->langs.count; ++k)
        {
            // found
            if (strcmp(d_desc_gen_lang(_data,
                                       k)->tag,
                       want->tag) == 0)
            {
                break;
            }
        }

        // none: refused
        if (k == _data->langs.count)
        {
            return d_desc_gen_fail(_gen,
                                   "selftest: the fixture has no %s",
                                   want->tag);
        }

        w = &_data->words[k];

        // not as made by hand: said
        if ( (w->fields != want->fields) ||
             (w->hi != want->hi) ||
             (w->lo != want->lo) ||
             (w->octets != want->octets) )
        {
            printf("selftest: %s is 0x%llX/0x%llX/0x%llX/%u\n",
                   want->tag,
                   (unsigned long long)w->fields,
                   (unsigned long long)w->hi,
                   (unsigned long long)w->lo,
                   w->octets);
            *_bad += 1u;
        }
    }

    return 0;
}

/**
 * @brief Lays out the three-language fixture and checks it against the
 *        layout made by hand: prints each difference, the report, and the
 *        verdict.
 *
 * @param[in,out] _gen  the run.
 * @return 0 for the hand-made layout, exactly; 1 for differences; -1 for a
 *         fixture not read, said.
 */
int
d_desc_gen_selftest(
    struct dj_desc_gen* _gen
)
{
    char                    res[D_DESC_GEN_PATH];
    struct dj_desc_gen_data data;
    struct dj_desc_gen_text report = { NULL, 0u, 0u, 0u };
    unsigned                bad    = 0u;
    int                     held   = d_desc_gen_path(
        _gen,
        res,
        _gen->root,
        "scripts/desc_gen_fixture");

    memset(&data,
           0,
           sizeof(data));
    held = (held == 0) ? d_desc_gen_load(_gen,
                                         res,
                                         &data)
                       : -1;
    held = (held == 0) ? d_desc_gen_lay_out(_gen,
                                            &data)
                       : -1;
    held = (held == 0) ? d_internal_desc_gen_compare_dims(_gen,
                                                          &data,
                                                          &bad)
                       : -1;
    held = (held == 0) ? d_internal_desc_gen_compare_words(_gen,
                                                           &data,
                                                           &bad)
                       : -1;
    held = (held == 0) ? d_desc_gen_report(_gen,
                                           &data,
                                           &report)
                       : -1;

    // refused: said by the caller
    if (held != 0)
    {
        return -1;
    }

    printf("%s\n",
           (report.data != NULL) ? report.data : "");

    // the verdict
    if (bad == 0u)
    {
        printf("selftest: the hand-made layout, exactly\n");
    }
    else
    {
        printf("selftest: %u differences\n",
               bad);
    }

    return (bad == 0u) ? 0 : 1;
}
