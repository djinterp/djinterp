/*******************************************************************************
* djinterp [parse]                                                     charset.h
*
* A set of byte values, as 256 bits.
*   What a grammar writes as `[0-9A-F]` and what a recognizer needs at run time
* are different things. The text is a spelling; the set is the meaning, and
* several spellings mean the same set. Resolving to bits at build time buys
* three things at once: membership becomes one shifted load instead of a scan,
* a class becomes a fixed-size POD that can be interned and hashed, and two
* spellings of one set become one entry - canonical by construction, which no
* amount of care with the text would give.
*
*   It also carries what an optimiser needs to CHOOSE an encoding. A set that
* is one contiguous range compiles to two compares; a sparse one wants the
* bitmap; a dense one may want a 256-byte table. d_parse_charset_range and
* d_parse_charset_count answer those questions in constant and near-constant
* time, so the decision is a lookup rather than an analysis.
*
*   Requires: c/djinterp.h (qualifier kit).
*
* HOW TO USE
* ----------
*   Clear a dj_parse_charset (d_parse_charset_clear) or read one from its
* spelling (d_parse_charset_parse), then add, remove and combine bytes with the
* set operations. Test membership with d_parse_charset_test, and write a set
* back out with d_parse_charset_render.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A set is data, chosen by
* what is added to it.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/charset.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE SET
    -------
    1.  Constants
         1.  D_PARSE_CHARSET_BYTES
         2.  D_PARSE_CHARSET_VALUES
    2.  The type
         1.  dj_parse_charset
2.  OPERATIONS
    ----------
    1.  Membership
    2.  Construction
    3.  Set algebra
    4.  Shape
    5.  Notation
*/

#ifndef DJINTERP_C_PARSE_CHARSET_H
#define DJINTERP_C_PARSE_CHARSET_H 1

// std
#include <stddef.h>            // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


//==============================================================================
// 1.  THE SET
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_PARSE_CHARSET_BYTES
//   constant: the size of the bitmap - one bit per byte value.
#define D_PARSE_CHARSET_BYTES       32u

// 1.1.2
// D_PARSE_CHARSET_VALUES
//   constant: how many distinct values the set can hold.
#define D_PARSE_CHARSET_VALUES      256u

// 1.2    The type
//------------------------------------------------------------------------------
// 1.2.1
// dj_parse_charset
//   struct: the bitmap. A plain array so the type is trivially copyable, has
// no padding, and hashes and serialises as its own bytes with nothing to
// canonicalise first.
struct dj_parse_charset
{
    uint8_t bits[D_PARSE_CHARSET_BYTES];
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 2.1    Membership
//------------------------------------------------------------------------------
/**
 * @brief Whether a byte value is in the set.
 *
 * @note This is the inner loop of every class-matching operator, so it is a
 *       shift and a mask over one loaded byte and nothing else. No bounds
 *       check is needed: an unsigned char cannot index outside the bitmap.
 *
 * @param[in] _set    the set to query; must not be NULL.
 * @param[in] _value  the byte value to look for.
 * @retval 1  when the value is in the set.
 * @retval 0  otherwise.
 */
D_INLINE
int
d_parse_charset_test(
    const struct dj_parse_charset* _set,
    unsigned char                  _value
)
{
    return (_set->bits[_value >> 3] >> (_value & 7u)) & 1u;
}

/**
 * @brief Adds a byte value to the set.
 *
 * @param[in,out] _set    the set to modify; must not be NULL.
 * @param[in]     _value  the byte value to add.
 */
D_INLINE
void
d_parse_charset_add(
    struct dj_parse_charset* _set,
    unsigned char            _value
)
{
    _set->bits[_value >> 3] |= (uint8_t)(1u << (_value & 7u));

    return;
}

/**
 * @brief Removes a byte value from the set.
 *
 * @param[in,out] _set    the set to modify; must not be NULL.
 * @param[in]     _value  the byte value to remove.
 */
D_INLINE
void
d_parse_charset_remove(
    struct dj_parse_charset* _set,
    unsigned char            _value
)
{
    _set->bits[_value >> 3] &= (uint8_t)~(1u << (_value & 7u));

    return;
}

// 2.2    Construction
//------------------------------------------------------------------------------
/**
 * @brief Empties a set.
 *
 * @param[in,out] _set  the set to empty; ignored if NULL.
 */
void
d_parse_charset_clear(
    struct dj_parse_charset* _set
);

/**
 * @brief Puts every byte value into a set.
 *
 * @param[out] _set  the set to fill; ignored if NULL.
 */
void
d_parse_charset_fill(
    struct dj_parse_charset* _set
);

/**
 * @brief Adds an inclusive range of byte values to a set.
 *
 * @param[in,out] _set   the set to modify; ignored if NULL.
 * @param[in]     _low   the first value of the range.
 * @param[in]     _high  the last value of the range, inclusive.
 */
void
d_parse_charset_add_range(
    struct dj_parse_charset* _set,
    unsigned char            _low,
    unsigned char            _high
);

// 2.3    Set algebra
//------------------------------------------------------------------------------
/**
 * @brief Replaces a set with its complement over all 256 byte values.
 *
 * @param[in,out] _set  the set to complement; ignored if NULL.
 */
void
d_parse_charset_negate(
    struct dj_parse_charset* _set
);

/**
 * @brief Adds every member of one set to another.
 *
 * @param[in,out] _set    the set to modify; ignored if NULL.
 * @param[in]     _other  the set to add; ignored if NULL.
 */
void
d_parse_charset_unite(
    struct dj_parse_charset*       _set,
    const struct dj_parse_charset* _other
);

/**
 * @brief Removes from a set every value not also in another.
 *
 * @param[in,out] _set    the set to modify; ignored if NULL.
 * @param[in]     _other  the set to intersect with; ignored if NULL.
 */
void
d_parse_charset_intersect(
    struct dj_parse_charset*       _set,
    const struct dj_parse_charset* _other
);

/**
 * @brief Removes from a set every value that is in another.
 *
 * @param[in,out] _set    the set to modify; ignored if NULL.
 * @param[in]     _other  the set whose members to remove; ignored if NULL.
 */
void
d_parse_charset_subtract(
    struct dj_parse_charset*       _set,
    const struct dj_parse_charset* _other
);

/**
 * @brief Whether two sets have the same members.
 *
 * @param[in] _set    the first set; may be NULL.
 * @param[in] _other  the second set; may be NULL.
 * @retval 1  when both are the same set or both are NULL.
 * @retval 0  otherwise.
 */
int
d_parse_charset_equal(
    const struct dj_parse_charset* _set,
    const struct dj_parse_charset* _other
);

/**
 * @brief Whether two sets share no member.
 *
 * @param[in] _set    the first set; may be NULL, which is disjoint with
 *                    anything.
 * @param[in] _other  the second set; may be NULL.
 * @retval 1  when no value is in both sets.
 * @retval 0  otherwise.
 */
int
d_parse_charset_disjoint(
    const struct dj_parse_charset* _set,
    const struct dj_parse_charset* _other
);

// 2.4    Shape
//------------------------------------------------------------------------------
//   what an optimiser asks before choosing how to compile a class.
/**
 * @brief How many byte values are in a set.
 *
 * @param[in] _set  the set to measure; may be NULL.
 * @return the number of members, from 0 to 256.
 */
uint32_t
d_parse_charset_count(
    const struct dj_parse_charset* _set
);

/**
 * @brief Whether a set is exactly one contiguous run of values, and which.
 *
 * @param[in]  _set   the set to inspect; may be NULL.
 * @param[out] _low   receives the first value of the run; optional.
 * @param[out] _high  receives the last value of the run; optional.
 * @retval 1  when the set is one non-empty contiguous run.
 * @retval 0  otherwise.
 */
int
d_parse_charset_range(
    const struct dj_parse_charset* _set,
    unsigned char*                 _low,
    unsigned char*                 _high
);

// 2.5    Notation
//------------------------------------------------------------------------------
//   text in and text out, for reading a grammar and for disassembling one.
// The rendering is canonical: it folds runs back into ranges, so two spellings
// of one set render identically.
/**
 * @brief Builds a set from the body of a class notation - the text between the
 *        brackets.
 *
 * @param[out] _set   the set to build into; must not be NULL. Cleared first.
 * @param[in]  _spec  the class body, without the surrounding brackets; must not
 *                    be NULL.
 * @return 0 on success; -1 on a NULL argument or a trailing backslash with
 *         nothing to escape.
 */
D_NODISCARD
int
d_parse_charset_parse(
    struct dj_parse_charset* _set,
    const char*              _spec
);

/**
 * @brief Renders a set in class notation, brackets included, with each run
 *        of three or more values folded into a range.
 *
 * @note A set holding more than half the values renders negated, as `[^...]`.
 *
 * @param[in]  _set   the set; NULL renders as the empty set.
 * @param[out] _out   the buffer, cut short and terminated where the rendering
 *                    does not fit; may be NULL when _size is 0.
 * @param[in]  _size  the buffer's size in bytes.
 * @return the rendering's length without the terminator, as snprintf counts
 *         it; at least _size where the buffer was too small.
 */
size_t
d_parse_charset_render(
    const struct dj_parse_charset* _set,
    char*                          _out,
    size_t                         _size
);

D_EXTERN_C_END


#endif  // DJINTERP_C_PARSE_CHARSET_H
