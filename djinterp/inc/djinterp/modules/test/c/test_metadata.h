/*******************************************************************************
* djinterp [test]                                                test_metadata.h
*
*   The metadata container: a flat, borrowed, back-insertable row sequence with
* linear-scan lookup.  Extracted from test_object.h (revision.md §6).
*
*   Why this is its own module. The node used to hold the container by value,
* which made metadata mandatory: every translation unit that knew what a node
* was also had to know what a row was, and the node's layout moved when the
* container's did. The node now holds a pointer that may be null, so the C-side
* dependency breaks completely - test_object.h names this module only through an
* incomplete type and test_object.c calls nothing in it. That is the pointer's
* real payoff and it is invisible in a diff, which is why it is written here.
*
*   The direction of dependency. This header includes test_object.h, not the
* other way round, and that is deliberate: the optional module may depend on the
* mandatory one, never the reverse. What it needs from there is enum
* dj_test_object_result, which stays with the node (revision.md §5) so the
* ten-plus consumers of D_TEST_OBJECT_OK and friends are untouched. There is no
* cycle, because the node reaches back only through `struct dj_test_metadata;`.
*
*   What this revision changes, and what it deliberately does not, follows.
*
*   The value gains a width and a meaning, not an owner. A row was an interned
* key beside an untyped `void*`, and that pointer is still borrowed, still never
* dereferenced or freed by the container, still the caller's business in every
* respect that matters. What it lacked was any statement of how many bytes it
* leads to or what they mean - so two metadata Values could not be compared.
* dj_option has d_option_carrier_eq for exactly this; metadata had nothing, so a
* parity diff over metadata could compare keys and pointer identity and no more.
* Metadata is where a suite attaches its names, which makes that the half of the
* record the oracle most wants.
*
*   The row grows from two members to five and, at the default key width, from
* sixteen bytes to twenty-four.  That is the same trade test_object.h makes for
* `status` in its own words - widening costs bytes and removes a question -
* rather than a new principle.
*
*   It is not a knob. A knob that adds or removes a member of dj_test_kv is
* precisely the dconfig 6.2 hazard this header already names about
* dj_test_object: optionality that alters a shared struct, with two translation
* units disagreeing about sizeof and no diagnostic anywhere. The optionality
* stays at the module grain, where D_CFG_TEST_METADATA already puts it, and the
* eight bytes are paid unconditionally.
*
*   The field-descriptor half of kv does not apply here, and it would be a
* mistake to force it.  dj_test_kv's layout is fixed and known: two direct
* members, no offsets to compute, nothing for a dj_kv_field to describe that the
* struct does not already say.  What this module takes from kv is the width and
* type vocabulary, and from lookup the scan it was open-coding.
*
*   What still does not converge with C++. DBasicMetadata<> is std::string to
* std::string, owning and allocating; this is an interned id to a borrowed
* void*. Those are not divergent in layout, they are divergent in ownership, and
* no amount of descriptor work closes that. Typing the value narrows the gap -
* values become comparable across the boundary - and the interned key closes the
* key half outright, since interning a std::string at the boundary is what
* interning is for. The value half waits for dj_string, exactly as test_object.h
* says.
*
* HOW TO USE
* ----------
*   Bind the container to a node's storage, then set and read rows by key id:
*
*     struct dj_test_metadata meta = D_TEST_METADATA_INIT;
*
*     d_test_metadata_set(&meta, KEY_NAME, (void*)"parse");
*     d_test_metadata_get(&meta, KEY_NAME);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Set before dconfig.h is included, or with -D; each defaults in
* modules/test/config/c/cfg_test_metadata.h: D_CFG_TEST_METADATA,
* D_CFG_TEST_METADATA_REPLACE, D_CFG_TEST_METADATA_MAX and
* D_CFG_TEST_KEY_ID_TYPE.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_metadata.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.10
*                                                            revised: 2026.12.04
*******************************************************************************/
/*
TABLE OF CONTENTS
=================
1.  THE ROW AND THE CONTAINER
    -------------------------
2.  LAYOUT ASSERTION
    ----------------
3.  OPERATIONS
    ----------
*/

#ifndef DJINTERP_C_TEST_METADATA_H
#define DJINTERP_C_TEST_METADATA_H 1

// std
#include <stddef.h>  // size_t, offsetof
// djinterp
#include "../../../c/djinterp.h"            // framework root
#include "../config/c/cfg_test_metadata.h"  // D_CFG/D_INTERNAL_TEST_METADATA_*
#include "./test_object.h"                  // enum dj_test_object_result


//   the framework root above is load-bearing, not conventional. This header
// used to open with
//
//     #if !defined(D_EXTERN_C_BEGIN)
//         #error "<this file> needs D_EXTERN_C_BEGIN; define it or set ..."
//     #endif
//
// and revision.md §8 removed it: the macro is assumed present-or-empty. That
// trades a compile-time diagnostic naming this file for a link error naming
// nothing, so djinterp.h must stay mandatory and first here. Moving it, or
// letting it become conditional, is how a caller ends up debugging a missing
// symbol three headers away from the cause.
//
//   The block form is kept. revision.md §8 also says to spell the opener
// D_EXTERN_C and leave D_EXTERN_C_END unchanged. That pairing does not
// compile: djinterp.h defines D_EXTERN_C as a linkage specification on one
// declaration and D_EXTERN_C_BEGIN/_END as the block form, and flags the
// asymmetry itself: "`extern "C" { ... }` is a linkage block, `extern "C"
// decl;` is a linkage specification on one declaration." Swapping only the
// opener leaves `extern "C"` applied to the next declaration and an unmatched
// `}` at the end of the file. The guard removal, which is what §8 is actually
// for, is done; the token swap is not. See the log.
//
//   The whole module is optional, and this is the gate. With
// D_CFG_TEST_METADATA off, this header declares nothing: no struct, no
// functions, no macros. The knob was defined and normalised in cfg_test.h from
// the start and read by nothing, so setting it to 0 compiled clean, produced
// byte-identical object code, and reported as supported. It is wired here.
//
//   struct dj_test_object's layout does not change either way. The node holds
// no metadata at all, so it is the same size and shape in both
// configurations. That is why revision.md 6 moved metadata out of the node:
// optionality that alters a shared struct is the one-layout hazard of dconfig
// 6.2, and two translation units disagreeing about sizeof diagnose as nothing
// at all.
#if D_INTERNAL_TEST_METADATA

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE ROW AND THE CONTAINER
//==============================================================================

// dj_test_key_id
//   type: an interned metadata key. Width from D_CFG_TEST_KEY_ID_TYPE.
typedef D_CFG_TEST_KEY_ID_TYPE dj_test_key_id;

D_STATIC_ASSERT(((dj_test_key_id)-1) > 0,
                "dj_test_key_id: D_CFG_TEST_KEY_ID_TYPE must name an "
                "unsigned integer type");
D_STATIC_ASSERT( ( (sizeof(dj_test_key_id) == 1)  ||
                   (sizeof(dj_test_key_id) == 2)  ||
                   (sizeof(dj_test_key_id) == 4)  ||
                   (sizeof(dj_test_key_id) == 8) ),
                "dj_test_key_id: width must be 1, 2, 4 or 8 bytes");

// D_TEST_NO_KEY
//   constant: the reserved zero key. A row never carries it and set() refuses
// it, so it doubles as "absent" without a second sentinel. Same convention as
// D_TEST_NO_CALLABLE.
#define D_TEST_NO_KEY ((dj_test_key_id)0)

// dj_test_kv
//   struct: one metadata row: an interned key and one borrowed, untyped value.
// The container stores the pointer and never dereferences, copies or frees it:
// what it points at, how long it lives and what type it really is are all the
// caller's business. This is the C form of DKvPair<_Key, _Value> at the
// framework's default instantiation.
struct dj_test_kv
{
    dj_test_key_id key;
    void*          value;  // borrowed; may be null
};

// dj_test_metadata
//   struct: a flat, back-insertable row sequence with linear-scan lookup.
// Borrowed storage, never owned, never grown: set() on a full container
// returns FULL rather than reallocating.
//
//   Order is insertion order, and that is a contract, not an accident: a
// projection that walks metadata must produce the same sequence in both forks,
// and a container that sorted or hashed would make the walk's output a
// property of the hash rather than of the suite.
struct dj_test_metadata
{
    struct dj_test_kv* rows;      // borrowed
    size_t             count;
    size_t             capacity;
};

// D_TEST_METADATA_INIT
//   macro: an empty, unbound metadata container.
#define D_TEST_METADATA_INIT                                                   \
{                                                                              \
    (struct dj_test_kv*)0, (size_t)0, (size_t)0                                \
}

// D_TEST_METADATA_MISS
//   constant: what get() returns for a key that is not present.
#define D_TEST_METADATA_MISS ((void*)0)

//   the never-null contract is gone, and it could not survive this change.
// MISS was "", an empty string, matching what a value-initialised std::string
// is, so the C++ face's container and this one agreed about a miss without
// converting, and get() could be printed without a null test. A void* has no
// empty value. Null is the only miss a pointer can express.
//
//   So get() can now return null, and two different situations return it: the
// key is absent, and the key is present with a null value. That is what
// contains() is for: it was already the documented way to tell those apart
// back when the distinction was rarer. It is now the only way, and every
// caller that reads a value it did not itself store needs it.
//
//   This supersedes a decision taken two revisions ago. get() on a null
// container was changed to return MISS specifically to preserve the
// never-null contract. That contract no longer exists, so the reasoning behind
// it is void; the behaviour is unchanged, because MISS is now null and a null
// container still reads as empty.


//==============================================================================
// 2.  LAYOUT ASSERTION
//==============================================================================
//   moved here with the struct it describes. The container is pointer-bearing
// and is asserted for order only.

D_STATIC_ASSERT(offsetof(struct dj_test_metadata, count) >
                offsetof(struct dj_test_metadata, rows),
                "dj_test_metadata: count must follow rows");


//==============================================================================
// 3.  OPERATIONS
//==============================================================================
//   set() replaces an existing key in place rather than appending a second
// row, so lookup stays unambiguous under a linear scan; the previous value is
// simply overwritten, and REPLACED says so.
//
//   The null container. Every one of these accepts a null container, because
// a node that was never given one is the ordinary case rather than an error.
// A null container reads as empty and refuses writes: count 0, contains 0, row
// null, get MISS, set INVALID.
//
//   A wrong turn, recorded because it cost a round trip. revision.md 6's table
// briefly specified a null return from get() on a null container while MISS
// was still "". It was wrong on three counts and the rev02 session was right
// to flag it rather than implement it quietly: it contradicted the summary
// sentence directly above it ("a null container reads as empty", and an empty
// container's get returns MISS); it broke what was then MISS's never-null
// contract; and it was a silent change to existing behaviour, since the
// delivered get() already accepted a null container. The table was written
// without reading the delivered function. It is reverted at the source;
// injection G is the pin.

/**
 * @brief Empties a container and unbinds its storage.
 *
 * @param[out] _metadata  the container.
 * @post Every member equals D_TEST_METADATA_INIT's.
 * @return D_TEST_OBJECT_OK, or D_TEST_OBJECT_INVALID when `_metadata` is
 *         `NULL`.
 */
enum dj_test_object_result
d_test_metadata_init(
    struct dj_test_metadata* _metadata
);

/**
 * @brief Gives a container the caller's storage for its rows.
 *
 * @param[in,out] _metadata  the container.
 * @param[in]     _storage   the rows' array, borrowed and never grown; may be
 *                           `NULL` only when `_capacity` is 0.
 * @param[in]     _capacity  how many rows `_storage` holds.
 * @post The container is empty. `_storage` must outlive its use.
 * @return D_TEST_OBJECT_OK, or D_TEST_OBJECT_INVALID when `_metadata` is
 *         `NULL` or `_storage` is `NULL` with a capacity.
 */
enum dj_test_object_result
d_test_metadata_bind(
    struct dj_test_metadata* _metadata,
    struct dj_test_kv*       _storage,
    size_t                   _capacity
);

/**
 * @brief Sets a key's value.
 *
 * @note With D_CFG_TEST_METADATA_REPLACE, the default and always in a test
 *       build, an existing key's row is replaced in place; without it, a
 *       second row is appended.
 *
 * @param[in,out] _metadata  the container; `NULL` is refused.
 * @param[in]     _key       the key; D_TEST_NO_KEY is refused.
 * @param[in]     _value     the value, borrowed; may be `NULL`.
 * @return D_TEST_OBJECT_OK when a row was added; D_TEST_OBJECT_REPLACED when
 *         an existing key's value was replaced; D_TEST_OBJECT_FULL when there
 *         was no room; D_TEST_OBJECT_INVALID for `NULL` or D_TEST_NO_KEY.
 */
enum dj_test_object_result
d_test_metadata_set(
    struct dj_test_metadata* _metadata,
    dj_test_key_id           _key,
    void*                    _value
);

/**
 * @brief Reads a key's value.
 *
 * @param[in] _metadata  the container; may be `NULL`.
 * @param[in] _key       the key.
 * @return the first row's value for `_key`, which may itself be `NULL`, or
 *         D_TEST_METADATA_MISS (`NULL`) when the key is absent, is
 *         D_TEST_NO_KEY, or `_metadata` is `NULL`; d_test_metadata_contains
 *         tells the two apart.
 */
void*
d_test_metadata_get(
    const struct dj_test_metadata* _metadata,
    dj_test_key_id                 _key
);

/**
 * @brief Says whether a container has a row for a key.
 *
 * @param[in] _metadata  the container; may be `NULL`.
 * @param[in] _key       the key.
 * @return 1 when a row carries `_key`, else 0, and 0 for `NULL` or
 *         D_TEST_NO_KEY.
 */
int
d_test_metadata_contains(
    const struct dj_test_metadata* _metadata,
    dj_test_key_id                 _key
);

/**
 * @brief Counts a container's rows.
 *
 * @param[in] _metadata  the container; may be `NULL`.
 * @return the count, or 0 for `NULL`.
 */
size_t
d_test_metadata_count(
    const struct dj_test_metadata* _metadata
);

/**
 * @brief Gives a container's row by position, in insertion order.
 *
 * @param[in] _metadata  the container; may be `NULL`.
 * @param[in] _index     the row's position, from 0.
 * @return the row, or `NULL` when `_metadata` is `NULL` or `_index` is past
 *         the last row.
 */
const struct dj_test_kv*
d_test_metadata_row(
    const struct dj_test_metadata* _metadata,
    size_t                         _index
);

D_EXTERN_C_END

#else  // D_INTERNAL_TEST_METADATA

//   off. struct dj_test_metadata is left incomplete rather than undeclared, so
// every consumer that only stores or forwards a pointer to it keeps compiling.
// A consumer that tries to dereference it gets an incomplete-type error naming
// this file, which is the diagnostic you want, not an unknown-identifier error
// three headers away.
struct dj_test_metadata;

#endif  // D_INTERNAL_TEST_METADATA


#endif  // DJINTERP_C_TEST_METADATA_H
