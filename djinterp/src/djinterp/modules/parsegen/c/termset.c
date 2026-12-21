/*******************************************************************************
* djinterp [parsegen]                                                  termset.c
*
*   Definitions for the non-inline declarations in termset.h.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parsegen/c/termset.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/termset.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memset, memcpy
// djinterp
#include "../../../../../inc/djinterp/c/dbit.h"           // d_bit_count_ones64
#include "../../../../../inc/djinterp/c/memory/arena.h"  // d_arena_allocate_array
#include "../../../../../inc/djinterp/c/util/dhash.h"    // d_hash_fnv1a64_u64


/**
 * @brief Whether two sets can be combined: both bound, and of one width.
 *
 * @param[in] _set    the left set.
 * @param[in] _other  the right set.
 * @return 1 if they can; 0 otherwise.
 */
static int
d_internal_termset_pair(
    const struct dj_parsegen_termset* _set,
    const struct dj_parsegen_termset* _other
)
{
    return ( (_set != NULL)           &&
             (_other != NULL)         &&
             (_set->words != NULL)    &&
             (_other->words != NULL)  &&
             (_set->width == _other->width) )
           ? 1
           : 0;
}

/**
 * @brief Writes a text at a renderer's place in a buffer, counting what does
 *        not fit.
 *
 * @param[out]    _out     the buffer; may be NULL to count only.
 * @param[in]     _size    the buffer's size in bytes.
 * @param[in,out] _needed  the bytes written or counted so far; moved past the
 *                         text.
 * @param[in]     _text    the text.
 *
 * snprintf writes nothing past the room it is given and returns the text's
 * whole length, so the count goes on past a full buffer.
 */
static void
d_internal_termset_put(
    char*       _out,
    size_t      _size,
    size_t*     _needed,
    const char* _text
)
{
    const int room    = ( (_out != NULL) &&
                          (*_needed < _size) );
    const int written = snprintf(room ? (_out + *_needed) : NULL,
                                 room ? (_size - *_needed) : 0u,
                                 "%s",
                                 _text);

    // a failed write adds nothing
    if (written > 0)
    {
        *_needed += (size_t)written;
    }

    return;
}

/*
d_parsegen_termset_bind
  Stores the words and the width, a width of 0 when there are no words, and
clears them.
*/
void
d_parsegen_termset_bind(
    struct dj_parsegen_termset* _set,
    uint64_t*                   _words,
    uint32_t                    _width
)
{
    if (!_set)
    {
        return;
    }

    _set->words    = _words;
    _set->width    = (_words != NULL) ? _width : 0u;
    _set->reserved = 0u;

    d_parsegen_termset_clear(_set);

    return;
}

/*
d_parsegen_termset_alloc
  Draws the width's words from the arena, at least one so the set has an
address, and binds them.
*/
int
d_parsegen_termset_alloc(
    struct dj_parsegen_termset* _set,
    struct dj_arena*            _arena,
    uint32_t                    _width
)
{
    if ( (!_set)   ||
         (!_arena) )
    {
        return -1;
    }

    const uint32_t count = D_PARSEGEN_TERMSET_WORDS(_width);

    // a set of no width still gets a word, so a bound set is never NULL
    uint64_t* const words =
        (uint64_t*)d_arena_allocate_array(_arena,
                                          (count > 0u) ? count : 1u,
                                          sizeof(uint64_t),
                                          sizeof(uint64_t));

    // an arena that refused leaves the set unbound
    if (!words)
    {
        return -1;
    }

    d_parsegen_termset_bind(_set,
                            words,
                            _width);

    return 0;
}

/*
d_parsegen_termset_remove
  Clears one bit; an id past the width, or a set with no words, is left alone.
*/
void
d_parsegen_termset_remove(
    struct dj_parsegen_termset* _set,
    uint32_t                    _id
)
{
    if ( (!_set)               ||
         (!_set->words)        ||
         (_id >= _set->width)  )
    {
        return;
    }

    _set->words[_id / 64u] &= ~((uint64_t)1u << (_id % 64u));

    return;
}

/*
d_parsegen_termset_clear
  One memset over the width's words.
*/
void
d_parsegen_termset_clear(
    struct dj_parsegen_termset* _set
)
{
    if ( (!_set)        ||
         (!_set->words) )
    {
        return;
    }

    memset(_set->words,
           0,
           (size_t)D_PARSEGEN_TERMSET_WORDS(_set->width) * sizeof(uint64_t));

    return;
}

/*
d_parsegen_termset_copy
  Compares before copying, so the result says whether anything changed and an
equal copy writes nothing.
*/
int
d_parsegen_termset_copy(
    struct dj_parsegen_termset*       _set,
    const struct dj_parsegen_termset* _other
)
{
    // sets of different widths do not combine
    if (!d_internal_termset_pair(_set,
                                 _other))
    {
        return 0;
    }

    const size_t bytes =
        (size_t)D_PARSEGEN_TERMSET_WORDS(_set->width) * sizeof(uint64_t);

    // the same words already: nothing changes
    if (memcmp(_set->words,
               _other->words,
               bytes) == 0)
    {
        return 0;
    }

    memcpy(_set->words,
           _other->words,
           bytes);

    return 1;
}

/*
d_parsegen_termset_unite
  Word by word, keeping the exclusive-or of each word before and after, so one
pass both unites and says whether anything changed.
*/
int
d_parsegen_termset_unite(
    struct dj_parsegen_termset*       _set,
    const struct dj_parsegen_termset* _other
)
{
    // sets of different widths do not combine
    if (!d_internal_termset_pair(_set,
                                 _other))
    {
        return 0;
    }

    const uint32_t count   = D_PARSEGEN_TERMSET_WORDS(_set->width);
    uint64_t       changed = 0u;

    // word by word, noting whether any word grew
    for (uint32_t index = 0u; index < count; index++)
    {
        const uint64_t before = _set->words[index];

        _set->words[index] = before | _other->words[index];
        changed           |= before ^ _set->words[index];
    }

    return (changed != 0u) ? 1 : 0;
}

/*
d_parsegen_termset_intersect
  Word by word, keeping the exclusive-or of each word before and after, as the
union does.
*/
int
d_parsegen_termset_intersect(
    struct dj_parsegen_termset*       _set,
    const struct dj_parsegen_termset* _other
)
{
    // sets of different widths do not combine
    if (!d_internal_termset_pair(_set,
                                 _other))
    {
        return 0;
    }

    const uint32_t count   = D_PARSEGEN_TERMSET_WORDS(_set->width);
    uint64_t       changed = 0u;

    // word by word, noting whether any word shrank
    for (uint32_t index = 0u; index < count; index++)
    {
        const uint64_t before = _set->words[index];

        _set->words[index] = before & _other->words[index];
        changed           |= before ^ _set->words[index];
    }

    return (changed != 0u) ? 1 : 0;
}

/*
d_parsegen_termset_subtract
  Word by word, keeping the exclusive-or of each word before and after, as the
union does.
*/
int
d_parsegen_termset_subtract(
    struct dj_parsegen_termset*       _set,
    const struct dj_parsegen_termset* _other
)
{
    // sets of different widths do not combine
    if (!d_internal_termset_pair(_set,
                                 _other))
    {
        return 0;
    }

    const uint32_t count   = D_PARSEGEN_TERMSET_WORDS(_set->width);
    uint64_t       changed = 0u;

    // word by word, noting whether any word shrank
    for (uint32_t index = 0u; index < count; index++)
    {
        const uint64_t before = _set->words[index];

        _set->words[index] = before & ~_other->words[index];
        changed           |= before ^ _set->words[index];
    }

    return (changed != 0u) ? 1 : 0;
}

/*
d_parsegen_termset_equal
  One memcmp over the width's words, after the two are checked to be the same
width.
*/
int
d_parsegen_termset_equal(
    const struct dj_parsegen_termset* _set,
    const struct dj_parsegen_termset* _other
)
{
    // sets of different widths are not equal
    if (!d_internal_termset_pair(_set,
                                 _other))
    {
        return 0;
    }

    return (memcmp(_set->words,
                   _other->words,
                   (size_t)D_PARSEGEN_TERMSET_WORDS(_set->width) *
                   sizeof(uint64_t)) == 0)
           ? 1
           : 0;
}

/*
d_parsegen_termset_disjoint
  Word by word, stopping at the first word the two share a bit in.
*/
int
d_parsegen_termset_disjoint(
    const struct dj_parsegen_termset* _set,
    const struct dj_parsegen_termset* _other
)
{
    // sets of different widths share nothing
    if (!d_internal_termset_pair(_set,
                                 _other))
    {
        return 0;
    }

    const uint32_t count = D_PARSEGEN_TERMSET_WORDS(_set->width);

    // a word the two share a member in ends it
    for (uint32_t index = 0u; index < count; index++)
    {
        if ((_set->words[index] & _other->words[index]) != 0u)
        {
            return 0;
        }
    }

    return 1;
}

/*
d_parsegen_termset_subset
  Word by word, stopping at the first bit the first has and the other does not.
*/
int
d_parsegen_termset_subset(
    const struct dj_parsegen_termset* _set,
    const struct dj_parsegen_termset* _other
)
{
    // a set of another width is no subset
    if (!d_internal_termset_pair(_set,
                                 _other))
    {
        return 0;
    }

    const uint32_t count = D_PARSEGEN_TERMSET_WORDS(_set->width);

    // a member outside the other set ends it
    for (uint32_t index = 0u; index < count; index++)
    {
        if ((_set->words[index] & ~_other->words[index]) != 0u)
        {
            return 0;
        }
    }

    return 1;
}

/*
d_parsegen_termset_empty
  Whether the search for the lowest member finds none.
*/
int
d_parsegen_termset_empty(
    const struct dj_parsegen_termset* _set
)
{
    return (d_parsegen_termset_next(_set,
                                    0u) == D_PARSEGEN_TERMSET_NONE)
           ? 1
           : 0;
}

/*
d_parsegen_termset_count
  A population count of each word, summed.
*/
uint32_t
d_parsegen_termset_count(
    const struct dj_parsegen_termset* _set
)
{
    if ( (!_set)        ||
         (!_set->words) )
    {
        return 0u;
    }

    const uint32_t count = D_PARSEGEN_TERMSET_WORDS(_set->width);
    uint32_t       total = 0u;

    // the members of every word
    for (uint32_t index = 0u; index < count; index++)
    {
        total += d_bit_count_ones64(_set->words[index]);
    }

    return total;
}

/*
d_parsegen_termset_hash
  FNV-1a over the width and then each word, every one written little-endian byte
by byte, so the digest is the same on every platform.
*/
uint64_t
d_parsegen_termset_hash(
    const struct dj_parsegen_termset* _set
)
{
    // no set digests as the basis alone
    if ( (!_set)        ||
         (!_set->words) )
    {
        return D_HASH_FNV1A64_BASIS;
    }

    const uint32_t count  = D_PARSEGEN_TERMSET_WORDS(_set->width);
    uint64_t       digest = d_hash_fnv1a64_u32(D_HASH_FNV1A64_BASIS,
                                               _set->width);

    // then every word, a byte at a time
    for (uint32_t index = 0u; index < count; index++)
    {
        digest = d_hash_fnv1a64_u64(digest,
                                    _set->words[index]);
    }

    return digest;
}

/*
d_parsegen_termset_next
  Masks off the bits below `_from` in its word, then takes the lowest set bit of
that word or of the first nonzero word after it.
*/
uint32_t
d_parsegen_termset_next(
    const struct dj_parsegen_termset* _set,
    uint32_t                          _from
)
{
    if ( (!_set)                 ||
         (!_set->words)          ||
         (_from >= _set->width)  )
    {
        return D_PARSEGEN_TERMSET_NONE;
    }

    const uint32_t count = D_PARSEGEN_TERMSET_WORDS(_set->width);
    uint32_t       index = _from / 64u;

    // mask off the members below the starting id in its own word
    uint64_t word = _set->words[index] & (~(uint64_t)0u << (_from % 64u));

    // the first word from here with a member in it
    for (;;)
    {
        if (word != 0u)
        {
            return (index * 64u) + d_bit_trailing_zeros64(word);
        }

        index++;

        // past the last word: no member left
        if (index >= count)
        {
            return D_PARSEGEN_TERMSET_NONE;
        }

        word = _set->words[index];
    }
}

/*
d_parsegen_termset_render
  Walks the members in order through a writer that counts what it would write
past `_size`, so a caller can size a buffer with a first call.
*/
size_t
d_parsegen_termset_render(
    const struct dj_parsegen_termset* _set,
    dj_parsegen_termset_name_fn       _name,
    void*                             _ctx,
    char*                             _out,
    size_t                            _size
)
{
    size_t needed     = 0u;
    char   number[16] = {0};

    if ( (_out != NULL) &&
         (_size > 0u)   )
    {
        _out[0] = '\0';
    }

    d_internal_termset_put(_out,
                           _size,
                           &needed,
                           "{");

    // each member, in order
    for (uint32_t id = d_parsegen_termset_next(_set,
                                               0u);
         id != D_PARSEGEN_TERMSET_NONE;
         id = d_parsegen_termset_next(_set,
                                      id + 1u))
    {
        const char* text = (_name != NULL)
                           ? _name(_ctx,
                                   id)
                           : NULL;

        // a member the hook does not name is written as its number
        if (!text)
        {
            (void)snprintf(number,
                           sizeof(number),
                           "%u",
                           (unsigned)id);
            text = number;
        }

        d_internal_termset_put(_out,
                               _size,
                               &needed,
                               " ");
        d_internal_termset_put(_out,
                               _size,
                               &needed,
                               text);
    }

    d_internal_termset_put(_out,
                           _size,
                           &needed,
                           " }");

    return needed;
}
