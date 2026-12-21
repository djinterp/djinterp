/*******************************************************************************
* djinterp [parsegen]                                                  termset.h
*
* Sets of terminals of any width: the second facts representation.
*   analysis.h's first sets are 256-bit charsets, because a byte grammar's
* terminals are bytes. A grammar over tokens has as many terminals as its
* terminal table declares - desc's core grammar alone has more than 256 - so
* FIRST, FOLLOW and lookahead sets over tokens are bitsets sized to the
* grammar's terminal count, with no limit of their own. Byte grammars keep the
* charset; this is the representation everything wider uses.
*
*   A SET DOES NOT OWN ITS WORDS. It is a pointer and a width, bound over
* storage the caller supplies or an arena hands out, so an array of a thousand
* sets is one allocation and a set is copied by copying its words. Two sets
* combined must have the same width; every operation that takes two says so
* and checks it.
*
*   ITERATION IS IN ID ORDER. d_parsegen_termset_next walks members from the
* lowest id up, so anything rendered or serialised from a set comes out the
* same way on every platform.
*
*   PROVISIONAL. This interface is new in 0.9, and provisional through it:
* it may change before 1.0, which holds it.
*
*   Requires: dstdint.h; memory/arena.h, in the sources that call
* d_parsegen_termset_alloc.
*
* HOW TO USE
* ----------
*   Bind a set over caller words with d_parsegen_termset_bind, or over words
* from an arena with d_parsegen_termset_alloc, at the width of the terminals it
* holds. Change it with d_parsegen_termset_add through
* d_parsegen_termset_subtract, ask it with d_parsegen_termset_test through
* d_parsegen_termset_hash, and walk it with d_parsegen_termset_next or write it
* with d_parsegen_termset_render.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A set is a pointer and a
* width.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. A set's words are the caller's or the
* arena's. The header declares only where the build has a 64-bit integer
* (INT64_MAX).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/termset.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE SET
    -------
    1.  Constants
         1.  D_PARSEGEN_TERMSET_WORD_BITS
         2.  D_PARSEGEN_TERMSET_WORDS
         3.  D_PARSEGEN_TERMSET_NONE
    2.  The type
         1.  dj_parsegen_termset
2.  OPERATIONS
    ----------
    1.  Binding
    2.  Membership
    3.  Combination
    4.  Queries
    5.  Iteration and rendering
*/

#ifndef DJINTERP_C_PARSEGEN_TERMSET_H
#define DJINTERP_C_PARSEGEN_TERMSET_H 1

// std
#include <stddef.h>      // size_t, NULL
// djinterp
#include "./parsegen.h"  // subsystem umbrella
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


// dj_arena
//   struct: memory/arena.h's arena, which this header names only by pointer;
// a source that allocates includes arena.h itself.
struct dj_arena;

// 64-bit floor: the words are 64-bit (the owner's ruling of 2026.10.03 on
// round 3's question 1, (a)).
#if defined(INT64_MAX)


//==============================================================================
// 1.  THE SET
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_PARSEGEN_TERMSET_WORD_BITS
//   constant: the members one word holds.
#define D_PARSEGEN_TERMSET_WORD_BITS    64u

// 1.1.2
// D_PARSEGEN_TERMSET_WORDS
//   macro: the words a set of a given width needs - what a caller sizes
// storage by before binding a set over it.
#define D_PARSEGEN_TERMSET_WORDS(width)                                       \
    (((uint32_t)(width) + 63u) / 64u)

// 1.1.3
// D_PARSEGEN_TERMSET_NONE
//   constant: what d_parsegen_termset_next returns when no member is left.
#define D_PARSEGEN_TERMSET_NONE         0xFFFFFFFFu

// 1.2    The type
//------------------------------------------------------------------------------
// 1.2.1
// dj_parsegen_termset
//   struct: a set of terminal ids below `width`. `words` holds
// D_PARSEGEN_TERMSET_WORDS(width) words, member i at bit (i % 64) of word
// (i / 64); bits at and above `width` are always zero, which is what lets
// equality and counting compare words without masking.
struct dj_parsegen_termset
{
    uint64_t* words;
    uint32_t  width;
    uint32_t  reserved;
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 2.1    Binding
//------------------------------------------------------------------------------
/**
 * @brief Binds a set over caller storage, and empties it.
 *
 * @param[in,out] _set    the set to bind; ignored if NULL.
 * @param[in,out] _words  D_PARSEGEN_TERMSET_WORDS(_width) words; may be NULL
 *                        with width 0.
 * @param[in]     _width  how many terminal ids the set can hold.
 */
void
d_parsegen_termset_bind(
    struct dj_parsegen_termset* _set,
    uint64_t*                   _words,
    uint32_t                    _width
);

/**
 * @brief Binds a set over words drawn from an arena.
 *
 * @param[in,out] _set    the set to bind; may not be NULL.
 * @param[in,out] _arena  the arena to draw from; may not be NULL.
 * @param[in]     _width  how many terminal ids the set can hold.
 * @return 0 on success; -1 when an argument is missing or the arena refused.
 */
D_NODISCARD
int
d_parsegen_termset_alloc(
    struct dj_parsegen_termset* _set,
    struct dj_arena*            _arena,
    uint32_t                    _width
);

// 2.2    Membership
//------------------------------------------------------------------------------
/**
 * @brief Whether a terminal is in a set.
 *
 * @param[in] _set  the set to query; may be NULL, which holds nothing.
 * @param[in] _id   the terminal id.
 * @return 1 if the id is below the set's width and a member; 0 otherwise.
 */
D_INLINE
int
d_parsegen_termset_test(
    const struct dj_parsegen_termset* _set,
    uint32_t                          _id
)
{
    // an id past the width is no member
    if ( (!_set)               ||
         (!_set->words)        ||
         (_id >= _set->width)  )
    {
        return 0;
    }

    return ((_set->words[_id / 64u] >> (_id % 64u)) & 1u) ? 1 : 0;
}

/**
 * @brief Adds a terminal to a set.
 *
 * @param[in,out] _set  the set to add to; ignored if NULL.
 * @param[in]     _id   the terminal id; ignored at or above the set's width.
 * @return 1 if the id was not a member before; 0 otherwise.
 */
D_INLINE
int
d_parsegen_termset_add(
    struct dj_parsegen_termset* _set,
    uint32_t                    _id
)
{
    if ( (!_set)               ||
         (!_set->words)        ||
         (_id >= _set->width)  )
    {
        return 0;
    }

    const uint64_t bit = (uint64_t)1u << (_id % 64u);

    // a member already there leaves the set as it was
    if ((_set->words[_id / 64u] & bit) != 0u)
    {
        return 0;
    }

    _set->words[_id / 64u] |= bit;

    return 1;
}

/**
 * @brief Removes a terminal from a set.
 *
 * @param[in,out] _set  the set to remove from; ignored if NULL.
 * @param[in]     _id   the terminal id; ignored at or above the set's width.
 */
void
d_parsegen_termset_remove(
    struct dj_parsegen_termset* _set,
    uint32_t                    _id
);

// 2.3    Combination
//------------------------------------------------------------------------------
//   each returns whether the left set changed, which is what a fixed point
// iterates on; two sets of different widths are refused with no change.
/**
 * @brief Empties a set.
 *
 * @param[in,out] _set  the set to empty; ignored if NULL or unbound.
 */
void
d_parsegen_termset_clear(
    struct dj_parsegen_termset* _set
);

/**
 * @brief Makes a set equal to another of the same width.
 *
 * @param[in,out] _set    the set to overwrite.
 * @param[in]     _other  the set to copy.
 * @return 1 if the set changed; 0 otherwise, including on a width mismatch.
 */
int
d_parsegen_termset_copy(
    struct dj_parsegen_termset*       _set,
    const struct dj_parsegen_termset* _other
);

/**
 * @brief Adds every member of another set.
 *
 * @param[in,out] _set    the set to add to.
 * @param[in]     _other  the set whose members are added.
 * @return 1 if the set gained a member; 0 otherwise, including on a width
 *         mismatch.
 */
int
d_parsegen_termset_unite(
    struct dj_parsegen_termset*       _set,
    const struct dj_parsegen_termset* _other
);

/**
 * @brief Keeps only the members another set also has.
 *
 * @param[in,out] _set    the set to narrow.
 * @param[in]     _other  the set to intersect with.
 * @return 1 if the set lost a member; 0 otherwise, including on a width
 *         mismatch.
 */
int
d_parsegen_termset_intersect(
    struct dj_parsegen_termset*       _set,
    const struct dj_parsegen_termset* _other
);

/**
 * @brief Removes every member another set has.
 *
 * @param[in,out] _set    the set to narrow.
 * @param[in]     _other  the set whose members are removed.
 * @return 1 if the set lost a member; 0 otherwise, including on a width
 *         mismatch.
 */
int
d_parsegen_termset_subtract(
    struct dj_parsegen_termset*       _set,
    const struct dj_parsegen_termset* _other
);

// 2.4    Queries
//------------------------------------------------------------------------------
/**
 * @brief Whether two sets of one width have the same members.
 *
 * @param[in] _set    one set.
 * @param[in] _other  the other.
 * @return 1 if they are equal; 0 otherwise, including on a width mismatch.
 */
int
d_parsegen_termset_equal(
    const struct dj_parsegen_termset* _set,
    const struct dj_parsegen_termset* _other
);

/**
 * @brief Whether two sets of one width share no member.
 *
 * @param[in] _set    one set.
 * @param[in] _other  the other.
 * @return 1 if they share none; 0 otherwise, including on a width mismatch.
 */
int
d_parsegen_termset_disjoint(
    const struct dj_parsegen_termset* _set,
    const struct dj_parsegen_termset* _other
);

/**
 * @brief Whether every member of one set is in another of the same width.
 *
 * @param[in] _set    the set that may be contained.
 * @param[in] _other  the set that may contain it.
 * @return 1 if it is contained; 0 otherwise, including on a width mismatch.
 */
int
d_parsegen_termset_subset(
    const struct dj_parsegen_termset* _set,
    const struct dj_parsegen_termset* _other
);

/**
 * @brief Whether a set has no member.
 *
 * @param[in] _set  the set; may be NULL, which is empty.
 * @return 1 if it is empty; 0 otherwise.
 */
int
d_parsegen_termset_empty(
    const struct dj_parsegen_termset* _set
);

/**
 * @brief How many members a set has.
 *
 * @param[in] _set  the set; may be NULL, which has none.
 * @return The count.
 */
uint32_t
d_parsegen_termset_count(
    const struct dj_parsegen_termset* _set
);

/**
 * @brief A 64-bit digest of a set's members and width.
 *
 * @param[in] _set  the set; may be NULL.
 * @return The digest.
 */
uint64_t
d_parsegen_termset_hash(
    const struct dj_parsegen_termset* _set
);

// 2.5    Iteration and rendering
//------------------------------------------------------------------------------
//   A name callback turns an id into text, so a set renders as the names a
// grammar gave its terminals rather than as numbers.
typedef const char* (*dj_parsegen_termset_name_fn)(void*    _ctx,
                                                   uint32_t _id);

/**
 * @brief The lowest member at or above an id.
 *
 * @param[in] _set   the set; may be NULL, which has none.
 * @param[in] _from  the id to search from.
 * @return The member, or D_PARSEGEN_TERMSET_NONE when there is none.
 */
uint32_t
d_parsegen_termset_next(
    const struct dj_parsegen_termset* _set,
    uint32_t                          _from
);

/**
 * @brief Writes a set as `{ a b c }`, each member by its name.
 *
 * @param[in]  _set   the set; may be NULL, which renders as `{ }`.
 * @param[in]  _name  turns an id into text; may be NULL, which writes the id.
 * @param[in]  _ctx   passed to _name.
 * @param[out] _out   the buffer; may be NULL when _size is 0.
 * @param[in]  _size  its size, terminator included.
 * @return The characters the full rendering needs, terminator excluded.
 */
size_t
d_parsegen_termset_render(
    const struct dj_parsegen_termset* _set,
    dj_parsegen_termset_name_fn       _name,
    void*                             _ctx,
    char*                             _out,
    size_t                            _size
);

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_PARSEGEN_TERMSET_H
