/*******************************************************************************
* djinterp [meta]                                                       lookup.h
*
* Finding a record in a contiguous array of records, by a key whose position
* and width the record itself declares. Tier 0 - compiled by BOTH faces.
*
*   Why this is a module and not four scans. kv.h answers "where does the key
* sit and how do I read it". It does not answer "which record". Four places in
* this tree answer that separately:
*
*     d_option_set_find    linear scan, uint64_t key compared inline
*     dj_registry           sorted index + binary search, const char* key,
*                          reached through a macro that hard-codes offset 0
*     dj_test_registry_row  the same, through the registry
*     dj_test_metadata      linear scan, interned key compared inline
*     DBasicMetadata<>     linear scan, keys compared with operator==
*
*   They disagree on where the key sits, on how it is compared, on whether the
* array is ordered, and on what a miss returns. This module is the one answer,
* parameterised on an offset and a width so the disagreements become arguments.
*
*   The key is two members, not a descriptor. kv.h carried a field descriptor
* and this view embedded one; both are gone. The view is unchanged at 40 bytes -
* its padding absorbed the difference - so it is the one consumer that neither
* gained nor lost by the removal.
*
*   Three things that are easy to get wrong and are fixed once here. A
* comparison is not a subtraction. `return (int)(lhs - rhs)` is the familiar
* spelling and it wraps: two uint64_t keys a hair apart across the signed
* boundary compare backwards, and the sort built on it silently stops being a
* sort. Every comparison below is the three-branch form.
*
*   Case folding is not tolower(). tolower() is locale-dependent, so a registry
* keyed case-insensitively answers differently under a Turkish locale than under
* C - and goal 4 wants one answer. It also takes an int that must be
* representable as unsigned char, so handing it a plain `char` that went
* negative is undefined. d_lookup_fold_ascii is locale-free and takes the
* character as unsigned, and it is deliberately ASCII-only: a fold that claimed
* to handle more would be claiming a Unicode table this framework does not have.
* strcasecmp is not an option regardless - it is POSIX, not C.
*
*   A binary search midpoint overflows. `(low + high) / 2` is wrong for large
* counts; `low + (high - low) / 2` is not. The form is used below even though no
* array here is near the boundary, because the day one is, nothing will report
* it.
*
*   What a miss returns. `found` false, `record` NULL, and `index` set to THE
* INSERTION POINT - where the key would go to keep the array ordered. That is
* what a caller adding a row wants and what a bare "not found" throws away. For
* an unsorted view the insertion point is `count`, because appending is the only
* placement that preserves the (absent) order.
*
*   What this module is not. It does not own a sorted index. dj_registry keeps a
* permutation array - `struct dj_registry_lookup_entry { const char* key; size_t
* row_index; }` - so that the rows themselves may stay in insertion order while
* lookup stays logarithmic. That is a second container with its own invariants,
* and it lands with the registry rather than being guessed at here. A view over
* the permutation is expressible with what is below; maintaining it is not.
*
*   It does not mutate. Every view is const. A consumer that found a record and
* wants to write it uses kv.h's store and write entry points against the address
* it got back.
*
* HOW TO USE
* ----------
*   Include lookup.h to find a record in an array of records by a key the record
* declares: D_LOOKUP_VIEW_OF (or d_lookup_view_make) describes the array, its
* stride and its key's offset and width, with D_LOOKUP_FLAG_SORTED when it is
* ordered; d_lookup_find_unsigned, _signed, _string and _bytes then find a
* record, a miss giving the insertion point; D_LOOKUP_FOR_EACH walks the records
* in order.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A view's flags (sorted,
* case-insensitive, key held by pointer) are set by its maker.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/meta/lookup.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.05
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FINDING A RECORD
    ----------------
    1.  The lookup view
         1.  dj_lookup_view
         2.  dj_lookup_result
    2.  Macros
         1.  D_LOOKUP_FLAG_NONE
         2.  D_LOOKUP_FLAG_SORTED
         3.  D_LOOKUP_FLAG_KEY_IS_POINTER
         4.  D_LOOKUP_FLAG_CASE_INSENSITIVE
         5.  D_LOOKUP_FLAG_MASK
         6.  D_LOOKUP_FLAG_KEY_SIGNED
         7.  D_LOOKUP_VIEW_INIT
         8.  D_LOOKUP_RESULT_MISS
         9.  D_LOOKUP_VIEW_OF
         10. D_LOOKUP_VIEW_OF_SIGNED
    3.  View construction and inspection
         1.  d_lookup_view_make
         2.  d_lookup_view_is_empty
         3.  d_lookup_view_is_sorted
         4.  d_lookup_at
    4.  Key comparison
         1.  d_lookup_compare_unsigned
         2.  d_lookup_compare_signed
         3.  d_lookup_fold_ascii
         4.  d_lookup_compare_string
         5.  d_lookup_compare_bytes
    5.  Key access
         1.  d_lookup_key_unsigned
         2.  d_lookup_key_signed
         3.  d_lookup_key_string
         4.  d_lookup_key_bytes
    6.  Finding
         1.  D_INTERNAL_LOOKUP_DEFINE_FIND
         2.  D_INTERNAL_LOOKUP_DEFINE_FIND(unsigned)
         3.  D_INTERNAL_LOOKUP_DEFINE_FIND(signed)
         4.  D_INTERNAL_LOOKUP_DEFINE_FIND(string)
         5.  D_INTERNAL_LOOKUP_DEFINE_FIND(bytes)
         6.  d_lookup_find_field
         7.  d_lookup_contains
    7.  Iteration
         1.  D_LOOKUP_FOR_EACH
    8.  Layout assertions
*/

#ifndef DJINTERP_C_META_LOOKUP_H
#define DJINTERP_C_META_LOOKUP_H 1

// std
// c
#include <stddef.h>  // size_t, NULL, offsetof
#include <string.h>  // memcmp
// djinterp
#include "../djinterp.h"  // framework root
#include "./kv.h"         // D_KV_OFFSET, D_KV_WIDTH, d_kv_load_unsigned
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // int64_t, uint16_t, uint32_t,
                                                // uint64_t, UINT32_MAX


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FINDING A RECORD
//==============================================================================

// 1.1    The lookup view
//------------------------------------------------------------------------------
// 1.1.1
// dj_lookup_view
//   struct: a contiguous array of records and where the key sits in each. The
// records are BORROWED; this struct owns nothing and outlives nothing.
//   `stride` is the distance between consecutive records, which is the record
// type's sizeof and not the key's width. It doubles as the per-record capacity
// handed to kv.h, so a key field that would read past the end of one record is
// refused by the same bounds check that guards every other read.
struct dj_lookup_view
{
    const void* records;        // borrowed; the first record, or NULL
    size_t      stride;         // bytes between consecutive records
    size_t      count;          // number of records
    uint32_t    key_offset;     // where the key sits within one record
    uint32_t    key_size;       // its width; 0 means the view is unusable
    uint16_t    flags;          // D_LOOKUP_FLAG_*
    uint16_t    pad;            // reserved; written zero
};

// 1.1.2
// dj_lookup_result
//   struct: the outcome of a search. On a miss `index` is the INSERTION POINT
// rather than a sentinel, so a caller that failed to find a key already knows
// where to put it.
struct dj_lookup_result
{
    const void* record;     // borrowed; NULL when not found
    size_t      index;      // position when found; insertion point when not
    bool        found;      // the verdict
};

// 1.2    Macros
//------------------------------------------------------------------------------
// 1.2.1
// D_LOOKUP_FLAG_NONE
//   constant: no flags. An unsorted view of inline keys.
#define D_LOOKUP_FLAG_NONE                  ((uint16_t)0u)

// 1.2.2
// D_LOOKUP_FLAG_SORTED
//   constant: the records are already in ascending key order, so a search may
// bisect. SETTING THIS ON AN UNSORTED VIEW IS A LIE THE MODULE CANNOT CATCH:
// the search will miss keys that are present and report an insertion point
// that does not preserve anything.
#define D_LOOKUP_FLAG_SORTED                ((uint16_t)(1u << 0))

// 1.2.3
// D_LOOKUP_FLAG_KEY_IS_POINTER
//   constant: the key field holds a POINTER TO the key rather than the key
// itself - a `const char*` member, not a `char[32]` member. This is what
// dj_registry's key macro encoded by casting a row to `const char* const*`, and
// it is a property of the record rather than of the search, so it lives on the
// view.
#define D_LOOKUP_FLAG_KEY_IS_POINTER        ((uint16_t)(1u << 1))

// 1.2.4
// D_LOOKUP_FLAG_CASE_INSENSITIVE
//   constant: string keys are compared with an ASCII case fold. This is
// dj_registry's D_REGISTRY_FLAG_CASE_INSENSITIVE, become a comparator choice
// now that the key's type is described rather than assumed.
#define D_LOOKUP_FLAG_CASE_INSENSITIVE      ((uint16_t)(1u << 2))

// 1.2.5
// D_LOOKUP_FLAG_MASK
//   constant: every flag this version defines. Bits outside the mask are
// reserved and written zero.
#define D_LOOKUP_FLAG_MASK                  ((uint16_t)0x000Fu)

// 1.2.6
// D_LOOKUP_FLAG_KEY_SIGNED
//   constant: the key holds a SIGNED integer, so a search driven by the view
// alone sign-extends it. The named forms - d_lookup_find_signed and
// d_lookup_find_unsigned - say it at the call site and ignore this flag; it
// exists for d_lookup_find_field, which has only the view to go on.
//   THIS IS WHERE THE DESCRIPTOR'S SIGNED BIT WENT. It was a flag on an
// embedded field descriptor; with that type gone it belongs where the view's
// other claims already live.
#define D_LOOKUP_FLAG_KEY_SIGNED            ((uint16_t)(1u << 3))

// 1.2.7
// D_LOOKUP_VIEW_INIT
//   macro: the empty view - no records, no count, no key. Every search
// against it misses at insertion point zero.
#define D_LOOKUP_VIEW_INIT                                                     \
{                                                                              \
    NULL, 0u, 0u, 0u, 0u, D_LOOKUP_FLAG_NONE, 0u                               \
}

// 1.2.8
// D_LOOKUP_RESULT_MISS
//   macro: the miss at insertion point zero, which is what an invalid view
// returns.
#define D_LOOKUP_RESULT_MISS        { NULL, 0u, false }

// 1.2.9
// D_LOOKUP_VIEW_OF
//   macro: a view over an array of a known record type. The stride comes from
// the record's sizeof and the key field from offsetof, so a padded record is
// walked correctly without the caller computing anything.
#define D_LOOKUP_VIEW_OF(record, key_member, records, count, info, flags)      \
{                                                                              \
    (const void*)(records), sizeof(record), (size_t)(count),                   \
    D_KV_OFFSET(record, key_member, uint32_t),                                 \
    D_KV_WIDTH(record, key_member, uint32_t),                                  \
    (uint16_t)((flags) & D_LOOKUP_FLAG_MASK), 0u                               \
}

// 1.2.10
// D_LOOKUP_VIEW_OF_SIGNED
//   macro: the same, for a record whose key is a signed integer.
//   D_LOOKUP_FLAG_KEY_SIGNED IS FOLDED IN HERE, so a call site naming this
// macro cannot forget it. That flag is where the removed field descriptor's
// signed bit went; the named find functions still say it at the call site
// and ignore the flag entirely.
#define D_LOOKUP_VIEW_OF_SIGNED(record, key_member, records, count, info,      \
                                flags)                                         \
{                                                                              \
    (const void*)(records), sizeof(record), (size_t)(count),                   \
    D_KV_OFFSET(record, key_member, uint32_t),                                 \
    D_KV_WIDTH(record, key_member, uint32_t),                                  \
    (uint16_t)(((flags) | D_LOOKUP_FLAG_KEY_SIGNED) &                          \
               D_LOOKUP_FLAG_MASK), 0u                                         \
}

// 1.3    View construction and inspection
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief A view from loose parts, for an array whose record type is not visible
 *        where the search happens.
 *
 * @note A STRIDE WIDER THAN UINT32_MAX YIELDS AN EMPTY VIEW rather than a
 *       truncated one. The stride is handed to kv.h as a per-record capacity,
 *       which is 32-bit, and a silent narrowing there would turn the bounds
 *       check into decoration.
 *
 * @param[in] _records     the first record.
 * @param[in] _stride      the distance from one record to the next, in bytes.
 * @param[in] _count       the number of records.
 * @param[in] _key_offset  the key field's offset in a record, in bytes.
 * @param[in] _key_size    the key field's width, in bytes.
 * @param[in] _flags       the D_LOOKUP_FLAG_ flags.
 * @return the view; empty when the stride is wider than UINT32_MAX.
 */
D_NODISCARD D_INLINE
struct dj_lookup_view
d_lookup_view_make(
    const void* _records,
    size_t      _stride,
    size_t      _count,
    uint32_t    _key_offset,
    uint32_t    _key_size,
    uint16_t    _flags
)
{
    struct dj_lookup_view view = D_LOOKUP_VIEW_INIT;

    // reject a view that cannot describe a record, or a key it cannot reach
    if ( (!_records)                     ||
         (_key_size == 0u)               ||
         (_stride == 0u)                 ||
         (_stride > (size_t)UINT32_MAX)  ||
         (!d_kv_fits(_key_offset,
                     _key_size,
                     (uint32_t)_stride)) )
    {
        return view;
    }

    view.records = _records;
    view.stride  = _stride;
    view.count      = _count;
    view.key_offset = _key_offset;
    view.key_size   = _key_size;
    view.flags   = (uint16_t)(_flags & D_LOOKUP_FLAG_MASK);

    return view;
}

// 1.3.2
/**
 * @brief Whether a view can be searched at all.
 *
 * @note An invalid view and an array of zero records answer the same, because
 *       both find nothing.
 *
 * @param[in] _view  the lookup view.
 * @return `true` if a view can be searched at all.
 */
D_NODISCARD D_INLINE
bool
d_lookup_view_is_empty(
    const struct dj_lookup_view* _view
)
{
    return ( (!_view)               ||
             (!_view->records)      ||
             (_view->stride == 0u)  ||
             (_view->count == 0u) );
}

// 1.3.3
/**
 * @brief Whether the view claims ascending key order.
 *
 * @note A CLAIM, not a check: verifying it costs a full scan, which is the
 *       thing bisecting was meant to avoid.
 *
 * @param[in] _view  the lookup view.
 * @return `true` if the view claims ascending key order.
 */
D_NODISCARD D_INLINE
bool
d_lookup_view_is_sorted(
    const struct dj_lookup_view* _view
)
{
    return ( (_view != NULL) &&
             ((_view->flags & D_LOOKUP_FLAG_SORTED) != 0u) );
}

// 1.3.4
/**
 * @brief The record at `_index`, or NULL when the index is past the end.
 *
 * @param[in] _view   the lookup view.
 * @param[in] _index  the record's index.
 * @return the record, or NULL past the end.
 */
D_NODISCARD D_INLINE
const void*
d_lookup_at(
    const struct dj_lookup_view* _view,
    size_t                       _index
)
{
    // an empty view has no record at any index
    if ( (d_lookup_view_is_empty(_view)) ||
         (_index >= _view->count) )
    {
        return NULL;
    }

    return (const void*)(((const unsigned char*)_view->records) +
                         (_index * _view->stride));
}

// 1.4    Key comparison
//------------------------------------------------------------------------------
//   three-way, returning negative, zero or positive. The equivalence these
// induce is ORDERING equivalence, which is not identity: two records whose
// keys compare equal may still differ everywhere else, and a caller wanting
// identity compares the records, not the keys.

// 1.4.1
/**
 * @brief Orders two unsigned keys.
 *
 * @note THE THREE-BRANCH FORM IS NOT AN INDULGENCE. `(int)(_lhs - _rhs)` wraps
 *       for keys far apart and truncates for keys more than INT_MAX apart, and
 *       both failures produce a comparator that is not a strict weak ordering -
 *       which a binary search reads as a permanently missing key.
 *
 * @param[in] _lhs  the first key.
 * @param[in] _rhs  the second key.
 * @return -1, 0 or 1 as _lhs is less than, equal to or greater than _rhs.
 */
D_NODISCARD D_INLINE
int
d_lookup_compare_unsigned(
    uint64_t _lhs,
    uint64_t _rhs
)
{
    // strictly less
    if (_lhs < _rhs)
    {
        return -1;
    }

    // strictly greater
    if (_lhs > _rhs)
    {
        return 1;
    }

    return 0;
}

// 1.4.2
/**
 * @brief Orders two signed keys.
 *
 * @param[in] _lhs  the first key.
 * @param[in] _rhs  the second key.
 * @return -1, 0 or 1 as _lhs is less than, equal to or greater than _rhs.
 */
D_NODISCARD D_INLINE
int
d_lookup_compare_signed(
    int64_t _lhs,
    int64_t _rhs
)
{
    // strictly less
    if (_lhs < _rhs)
    {
        return -1;
    }

    // strictly greater
    if (_lhs > _rhs)
    {
        return 1;
    }

    return 0;
}

// 1.4.3
/**
 * @brief Lower-cases an ASCII letter, and pass every other byte through.
 *
 * @note LOCALE-FREE AND DELIBERATELY ASCII-ONLY. tolower() answers differently
 *       under different locales, so a case-insensitive registry built on it is
 *       not deterministic across builds - and it takes an int that must be
 *       representable as unsigned char, so a plain `char` that went negative is
 *       undefined behaviour rather than a wrong answer. Folding beyond ASCII
 *       would require a Unicode table this framework does not have and must not
 *       pretend to.
 *
 * @param[in] _character  the character.
 * @return the lower-case letter, or the byte unchanged.
 */
D_NODISCARD D_INLINE
unsigned char
d_lookup_fold_ascii(
    unsigned char _character
)
{
    // only the twenty-six upper-case ASCII letters fold
    if ( (_character >= (unsigned char)'A') &&
         (_character <= (unsigned char)'Z') )
    {
        return (unsigned char)(_character +
                               ((unsigned char)'a' - (unsigned char)'A'));
    }

    return _character;
}

// 1.4.4
/**
 * @brief Orders two NUL-terminated strings, optionally case-folded.
 *
 * @note A NULL string orders before every non-NULL one, and two NULLs are
 *       equal, so that a row with no key sorts to one end instead of faulting.
 *
 * @param[in] _lhs        the first string; may be NULL.
 * @param[in] _rhs        the second string; may be NULL.
 * @param[in] _fold_case  whether to compare without regard to case.
 * @return -1, 0 or 1 as _lhs sorts before, with or after _rhs.
 */
D_NODISCARD D_INLINE
int
d_lookup_compare_string(
    const char* _lhs,
    const char* _rhs,
    bool        _fold_case
)
{
    // a missing string orders before a present one
    if ( (!_lhs) ||
         (!_rhs) )
    {
        if (_lhs == _rhs)
        {
            return 0;
        }

        return (!_lhs) ? -1 : 1;
    }

    // walk until the strings differ or one of them ends
    for (;;)
    {
        unsigned char lhs_char = (unsigned char)*_lhs;
        unsigned char rhs_char = (unsigned char)*_rhs;

        if (_fold_case)
        {
            lhs_char = d_lookup_fold_ascii(lhs_char);
            rhs_char = d_lookup_fold_ascii(rhs_char);
        }

        if (lhs_char != rhs_char)
        {
            return (lhs_char < rhs_char) ? -1 : 1;
        }

        // equal characters, and both strings ended together
        if (lhs_char == (unsigned char)'\0')
        {
            return 0;
        }

        ++_lhs;
        ++_rhs;
    }
}

// 1.4.5
/**
 * @brief Orders two opaque keys of the same width. memcmp's sign is unspecified
 *        beyond its direction, so the result is normalised to -1, 0 or 1 - a
 *        caller storing a comparison result should get the same value from
 *        every implementation.
 *
 * @param[in] _lhs   the first key.
 * @param[in] _rhs   the second key.
 * @param[in] _size  the keys' width, in bytes.
 * @return -1, 0 or 1: memcmp's sign, normalised.
 */
D_NODISCARD D_INLINE
int
d_lookup_compare_bytes(
    const void* _lhs,
    const void* _rhs,
    size_t      _size
)
{
    // a missing key orders before a present one
    if ( (!_lhs) ||
         (!_rhs) )
    {
        if (_lhs == _rhs)
        {
            return 0;
        }

        return (!_lhs) ? -1 : 1;
    }

    // a zero-width key carries no information, so all such keys are equal
    if (_size == 0u)
    {
        return 0;
    }

    int result = memcmp(_lhs,
                        _rhs,
                        _size);

    // normalise: memcmp's magnitude is unspecified
    if (result < 0)
    {
        return -1;
    }

    return (result > 0) ? 1 : 0;
}

// 1.5    Key access
//------------------------------------------------------------------------------
//   reading the key out of a record, honouring D_LOOKUP_FLAG_KEY_IS_POINTER.
// An inline key is the bytes at the field; an indirect key is the bytes the
// pointer at the field leads to.

// 1.5.1
/**
 * @brief The unsigned key of the record at `_index`, widened.
 *
 * @note Zero for an absent record, which is why a caller distinguishing "key is
 *       zero" from "no such record" tests the index first.
 *
 * @param[in] _view   the lookup view.
 * @param[in] _index  the record's index.
 * @return the key, or 0 for an absent record.
 */
D_NODISCARD D_INLINE
uint64_t
d_lookup_key_unsigned(
    const struct dj_lookup_view* _view,
    size_t                       _index
)
{
    const void* record = d_lookup_at(_view,
                                     _index);

    // no record, no key
    if (!record)
    {
        return 0u;
    }

    return d_kv_load_unsigned(record,
                              _view->key_offset,
                              _view->key_size,
                              (uint32_t)_view->stride);
}

// 1.5.2
/**
 * @brief The signed key of the record at `_index`, sign-extended.
 *
 * @param[in] _view   the lookup view.
 * @param[in] _index  the record's index.
 * @return the key, or 0 for an absent record.
 */
D_NODISCARD D_INLINE
int64_t
d_lookup_key_signed(
    const struct dj_lookup_view* _view,
    size_t                       _index
)
{
    const void* record = d_lookup_at(_view,
                                     _index);

    // no record, no key
    if (!record)
    {
        return 0;
    }

    return d_kv_load_signed(record,
                            _view->key_offset,
                            _view->key_size,
                            (uint32_t)_view->stride);
}

// 1.5.3
/**
 * @brief The string key of the record at `_index`.
 *
 * @note With D_LOOKUP_FLAG_KEY_IS_POINTER the field holds a `const char*` and
 *       is dereferenced; without it the field IS the characters, as a `char[]`
 *       member.
 *
 * @param[in] _view   the lookup view.
 * @param[in] _index  the record's index.
 * @return the key, or NULL for an absent record.
 */
D_NODISCARD D_INLINE
const char*
d_lookup_key_string(
    const struct dj_lookup_view* _view,
    size_t                       _index
)
{
    const void* record = d_lookup_at(_view,
                                     _index);

    // no record, no key
    if (!record)
    {
        return NULL;
    }

    // an indirect key is a pointer stored in the row; load it, do not cast it
    if ((_view->flags & D_LOOKUP_FLAG_KEY_IS_POINTER) != 0u)
    {
        return (const char*)d_kv_load_pointer(record,
                                              _view->key_offset,
                                              (uint32_t)_view->stride);
    }

    return (const char*)d_kv_at_const(record,
                                      _view->key_offset);
}

// 1.5.4
/**
 * @brief The address of the opaque key of the record at `_index`, under the
 *        same indirection rule as d_lookup_key_string.
 *
 * @param[in] _view   the lookup view.
 * @param[in] _index  the record's index.
 * @return the key's address, or NULL for an absent record.
 */
D_NODISCARD D_INLINE
const void*
d_lookup_key_bytes(
    const struct dj_lookup_view* _view,
    size_t                       _index
)
{
    const void* record = d_lookup_at(_view,
                                     _index);

    // no record, no key
    if (!record)
    {
        return NULL;
    }

    // an indirect key is a pointer stored in the row; load it, do not cast it
    if ((_view->flags & D_LOOKUP_FLAG_KEY_IS_POINTER) != 0u)
    {
        return d_kv_load_pointer(record,
                                 _view->key_offset,
                                 (uint32_t)_view->stride);
    }

    return d_kv_at_const(record,
                         _view->key_offset);
}

// 1.6    Finding
//------------------------------------------------------------------------------
//   each entry point picks linear or bisecting from D_LOOKUP_FLAG_SORTED. A
// caller that knows better than the flag has the comparison and key-access
// primitives above and can write the scan it wants; these are the two scans
// worth not writing five times.

// 1.6.1
// D_INTERNAL_LOOKUP_DEFINE_FIND
//   macro: generate the find for one key form. The scan is identical in every
// form and only the comparison differs, so it is written once here rather than
// four times below.
//   the midpoint is low + (high - low) / 2. `(low + high) / 2` overflows for
// counts near SIZE_MAX; no array in this framework is close, and the day one
// is, nothing would report it.
#define D_INTERNAL_LOOKUP_DEFINE_FIND(name, key_param, compare_expr)           \
    D_NODISCARD D_INLINE struct dj_lookup_result                               \
    d_lookup_find_##name(                                                      \
        const struct dj_lookup_view* _view,                                    \
        key_param                                                              \
    )                                                                          \
    {                                                                          \
        struct dj_lookup_result result = D_LOOKUP_RESULT_MISS;                 \
        size_t                 low;                                            \
        size_t                 high;                                           \
        size_t                 mid;                                            \
        int                    order;                                          \
                                                                               \
        /* an empty view misses at insertion point zero */                     \
        if (d_lookup_view_is_empty(_view))                                     \
        {                                                                      \
            return result;                                                     \
        }                                                                      \
                                                                               \
        /* an unordered view has to be walked, and appends on a miss */        \
        if (!d_lookup_view_is_sorted(_view))                                   \
        {                                                                      \
            for (low = 0u; low < _view->count; ++low)                          \
            {                                                                  \
                mid   = low;                                                   \
                order = (compare_expr);                                        \
                                                                               \
                if (order == 0)                                                \
                {                                                              \
                    result.record = d_lookup_at(_view, low);                   \
                    result.index  = low;                                       \
                    result.found  = true;                                      \
                                                                               \
                    return result;                                             \
                }                                                              \
            }                                                                  \
                                                                               \
            result.index = _view->count;                                       \
                                                                               \
            return result;                                                     \
        }                                                                      \
                                                                               \
        low  = 0u;                                                             \
        high = _view->count;                                                   \
                                                                               \
        /* bisect, narrowing to the insertion point when the key is absent */  \
        while (low < high)                                                     \
        {                                                                      \
            mid   = low + ((high - low) / 2u);                                 \
            order = (compare_expr);                                            \
                                                                               \
            if (order == 0)                                                    \
            {                                                                  \
                result.record = d_lookup_at(_view, mid);                       \
                result.index  = mid;                                           \
                result.found  = true;                                          \
                                                                               \
                return result;                                                 \
            }                                                                  \
                                                                               \
            /* the record sorts before the key, so the key is to the right */  \
            if (order < 0)                                                     \
            {                                                                  \
                low = mid + 1u;                                                \
            }                                                                  \
            else                                                               \
            {                                                                  \
                high = mid;                                                    \
            }                                                                  \
        }                                                                      \
                                                                               \
        result.index = low;                                                    \
                                                                               \
        return result;                                                         \
    }

// 1.6.2
/**
 * @brief Finds a record by an unsigned key.
 *
 * @note The comparison is stored-key against sought-key, in that order, so
 *       a negative result means the record sorts before the key and the
 *       bisection moves right. Reversing the operands reverses the search.
 *
 * @param[in] _view  the view to search.
 * @param[in] _key   the key.
 * @return the result: the record, or NULL, and its index or insertion
 *         point.
 */
D_INTERNAL_LOOKUP_DEFINE_FIND(
    unsigned,
    uint64_t _key,
    d_lookup_compare_unsigned(d_lookup_key_unsigned(_view,
                                                    mid),
                              _key))

// 1.6.3
/**
 * @brief Finds a record by a signed key.
 *
 * @param[in] _view  the view to search.
 * @param[in] _key   the key.
 * @return the result: the record, or NULL, and its index or insertion
 *         point.
 */
D_INTERNAL_LOOKUP_DEFINE_FIND(signed,
                              int64_t _key,
                              d_lookup_compare_signed(d_lookup_key_signed(_view,
                                                                          mid),
                                                      _key))

// 1.6.4
/**
 * @brief Finds a record by a string key.
 *
 * @note Case-insensitively when the view's flags say so.
 *
 * @param[in] _view  the view to search.
 * @param[in] _key   the key.
 * @return the result: the record, or NULL, and its index or insertion
 *         point.
 */
D_INTERNAL_LOOKUP_DEFINE_FIND(
    string,
    const char* _key,
    d_lookup_compare_string(d_lookup_key_string(_view,
                                                mid),
                            _key,
                            ((_view->flags & D_LOOKUP_FLAG_CASE_INSENSITIVE)
                                 != 0u)))

// 1.6.5
/**
 * @brief Finds a record by an opaque key, compared as key_size bytes.
 *
 * @param[in] _view  the view to search.
 * @param[in] _key   the key.
 * @return the result: the record, or NULL, and its index or insertion
 *         point.
 */
D_INTERNAL_LOOKUP_DEFINE_FIND(bytes,
                              const void* _key,
                              d_lookup_compare_bytes(d_lookup_key_bytes(_view,
                                                                        mid),
                                                     _key,
                                                     (size_t)_view->key_size))

// 1.6.6
/**
 * @brief Finds a record by whichever integral form the key field declares,
 *        so a caller holding only a descriptor need not branch on
 *        signedness itself.
 *
 * @note Integral keys only. A string or opaque key has no widened value to
 *       pass, and silently treating a pointer-valued key as an integer is
 *       the class of mistake this module exists to remove, so those go
 *       through the named entry points above.
 *
 * @param[in] _view  the view to search.
 * @param[in] _key   the key, widened to 64 bits.
 * @return the result: found or not, and the index.
 */
D_NODISCARD D_INLINE
struct dj_lookup_result
d_lookup_find_field(
    const struct dj_lookup_view* _view,
    int64_t                      _key
)
{
    struct dj_lookup_result result = D_LOOKUP_RESULT_MISS;

    // an empty view misses at insertion point zero
    if (d_lookup_view_is_empty(_view))
    {
        return result;
    }

    // the descriptor, not the call site, decides how the key is signed
    if ((_view->flags & D_LOOKUP_FLAG_KEY_SIGNED) != 0u)
    {
        return d_lookup_find_signed(_view,
                                    _key);
    }

    return d_lookup_find_unsigned(_view,
                                  (uint64_t)_key);
}

// 1.6.7
/**
 * @brief Whether the key is present, for a caller that wants the verdict and
 *        not the record.
 *
 * @param[in] _view  the lookup view.
 * @param[in] _key   the key, widened.
 * @return `true` if the key is present, for a caller that wants the verdict and
 *         not the record.
 */
D_NODISCARD D_INLINE
bool
d_lookup_contains(
    const struct dj_lookup_view* _view,
    int64_t                      _key
)
{
    return d_lookup_find_field(_view,
                               _key).found;
}

// 1.7    Iteration
//------------------------------------------------------------------------------
// 1.7.1
// D_LOOKUP_FOR_EACH
//   macro: walk every record of a view, binding `var` to each in turn. `view`
// is evaluated once; `var` must already be declared as a `const void*`.
#define D_LOOKUP_FOR_EACH(view, index_var, var)                                \
    for ((index_var) = 0u,                                                     \
             (var) = d_lookup_at((view), 0u);                                  \
         (var) != NULL;                                                        \
         ++(index_var),                                                        \
             (var) = d_lookup_at((view), (index_var)))

// 1.8    Layout assertions
//------------------------------------------------------------------------------
//   these are derived, not literal, and that is not laziness. Both structs
// below hold a pointer and a size_t, so their exact offsets differ between
// LP64, LLP64 and ILP32 targets. A literal `sizeof == 40` would assert the
// host rather than the layout. What is asserted instead is what actually
// matters: the ordering of the members and the absence of interior padding.

D_STATIC_ASSERT(offsetof(struct dj_lookup_view,
                         records) == 0,
                "dj_lookup_view layout drift: records must lead");
D_STATIC_ASSERT(offsetof(struct dj_lookup_view,
                         stride) <
                    offsetof(struct dj_lookup_view,
                             count),
                "dj_lookup_view layout drift: stride must precede count");
D_STATIC_ASSERT(offsetof(struct dj_lookup_view,
                         count) <
                    offsetof(struct dj_lookup_view,
                             key_offset),
                "dj_lookup_view layout drift: count must precede key");
//   the slack is bounded rather than forbidden, and the change is what
// dropping the field descriptor forced. The members used to sum to exactly
// sizeof, because a 12-byte descriptor happened to land the total on the
// alignment boundary; two uint32_t sum to four bytes less and the struct keeps
// its size, so four bytes of TAIL padding appear. That is the alignment doing
// its job, not drift. Interior padding would push the slack past one alignment
// unit, which is what this catches.
D_STATIC_ASSERT(( (sizeof(struct dj_lookup_view) >=
                       ( sizeof(const void*) + sizeof(size_t) +
                         sizeof(size_t) + sizeof(uint32_t) +
                         sizeof(uint32_t) + sizeof(uint16_t) +
                         sizeof(uint16_t) )) &&
                  ((sizeof(struct dj_lookup_view) -
                        ( sizeof(const void*) + sizeof(size_t) +
                          sizeof(size_t) + sizeof(uint32_t) +
                          sizeof(uint32_t) + sizeof(uint16_t) +
                          sizeof(uint16_t) )) < sizeof(const void*)) ),
                "dj_lookup_view: a member width has introduced interior "
                "padding");

D_STATIC_ASSERT(offsetof(struct dj_lookup_result,
                         record) == 0,
                "dj_lookup_result layout drift: record must lead");
D_STATIC_ASSERT(offsetof(struct dj_lookup_result,
                         record) <
                    offsetof(struct dj_lookup_result,
                             index),
                "dj_lookup_result layout drift: record must precede index");
D_STATIC_ASSERT(offsetof(struct dj_lookup_result,
                         index) <
                    offsetof(struct dj_lookup_result,
                             found),
                "dj_lookup_result layout drift: index must precede found");

//   the stride must be able to serve as a kv capacity. d_lookup_view_make
// refuses a stride wider than UINT32_MAX for this reason; the assertion states
// the relation the refusal is protecting.
D_STATIC_ASSERT(sizeof(((struct dj_lookup_view*)0)->stride) >=
                    sizeof(uint32_t),
                "dj_lookup_view: stride cannot address a record");

//   the flag set is closed. The mask is only meaningful while every defined
// flag sits inside it.
D_STATIC_ASSERT(( D_LOOKUP_FLAG_SORTED           |
                  D_LOOKUP_FLAG_KEY_IS_POINTER   |
                  D_LOOKUP_FLAG_CASE_INSENSITIVE |
                  D_LOOKUP_FLAG_KEY_SIGNED ) == D_LOOKUP_FLAG_MASK,
                "dj_lookup_view: a flag has escaped D_LOOKUP_FLAG_MASK");

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_META_LOOKUP_H
