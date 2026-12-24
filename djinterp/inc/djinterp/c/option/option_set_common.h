/*******************************************************************************
* djinterp [option]                                          option_set_common.h
*
* The option set: a flat, key-unique, declaration-ordered sequence of option
* cells over one value block. Tier 0. Both languages compile it; C++'s own
* `DOptionSet` (cpp/option/option_set.hpp) is a separate implementation of the
* same object over types, and does not use it.
*
* What containers.tex says it is. `option_set` is placed on the container axes
* as: flat structure, unordered, comparator, multiplicity 1. Each of those is a
* commitment this header keeps and can be asked about:
*   - flat means there is no descent. One array of cells, no children, so
*     addressability is an index and every traversal is a loop.
*   - multiplicity 1 means keys are unique. It is the set's central invariant,
*     it is checked on insert rather than assumed, and `d_option_set_is_valid`
*     is the predicate that says so.
*   - unordered means membership does not depend on position, and
*     body-options.tex is stronger still: an option set is a set, defined
*     entirely by K(O) and O[k]. Order is not part of the formal object at all.
*
*       Correction, and it matters. An earlier draft of this header claimed
*     declaration order was "part of the answer" because the parity oracle
*     diffs line by line. That was wrong, and wrong in the expensive direction:
*     it would have made a permutation a parity failure when the .tex says the
*     two sets are equal. Order is a property of the representation, not of the
*     set. The oracle's need for a stable line sequence is what `canon` is for
*     - and `canon` is already named in the parity law,
*     `canon(lower(A (x) B))`, precisely so that representation choices cannot
*     leak into semantic ones. `d_option_set_canon` (section VII) sorts by key;
*     every relation below is order-insensitive.
*   - comparator means the ordering is available but not imposed;
*     `d_option_key_less` is it.
*
*   The C++ face currently participates in no container axis - no
* structure_category, no multiplicity_category, no comparator - which is a
* recorded conformance defect. Placing the axes on the core rather than on the
* face fixes it for both languages at once, and is the reason this header
* names them at all.
*
* The set borrows. It never owns.
*   `struct dj_option_set` is a view: two pointers and four counts over storage
* the caller supplies. This is the same shape as `dj_maybe` and `dj_result` in
* the functional core, and it is deliberate on three counts.
*   First, goal 3: no hidden allocation; storage strategy is the caller's.
*   Second, goal 5: a fixed-buffer set works on every tier, including the ones
* with no allocator at all.
*   Third, and least obvious: it takes this subframework off the C container
* substrate's critical path. `dj_string` and `dj_vector` gate roughly 24,000
* lines elsewhere in the framework; they gate nothing here. An option set is a
* flat array of 24-byte cells over a byte block, and both can be automatic
* storage. The options pilot can therefore be finished before the substrate is
* written, which is not true of any other module of comparable size.
*
* Construction is two declarations and a view.
*     D_OPTION_SET_DECLARE(my_storage, 8, 64);   // 8 cells, 64 value bytes
*     struct my_storage        raw = D_OPTION_SET_STORAGE_INIT;
*     struct dj_option_set      set = D_OPTION_SET_VIEW(raw);
*   The widths travel with the storage, so a view can never disagree with what
* it describes - the same guarantee D_MAYBE_VIEW and D_RESULT_VIEW give, for
* the same reason.
*
* The value block is packed by the set, not by the caller.
*   `d_option_set_add` assigns each new option's `value_offset` from the
* running high-water mark, honouring the slot's alignment. A caller therefore
* never computes an offset, which is the only way the offsets-not-pointers
* decision stays true under editing.
*
* What is not here, and why.
*   No expansion, no `::expanded_t`, no flattening, no uniqueness static
* assert, no key_type uniformity assert. Those are the C++ face's
* construction-time machinery - notation, in the framework's sense - and
* what they enforce at translation time this header enforces at run time
* through `d_option_set_add` and `d_option_set_is_valid`. Same invariant,
* different enforcement tier, which goal 2 permits explicitly: enforcement may
* differ between the languages, behaviour may not.
*
* HOW TO USE
* ----------
*   Include option_set.h, or this header for the core alone.
* D_OPTION_SET_DECLARE and D_OPTION_SET_VIEW make a set over storage the caller
* owns; d_option_set_add, _get, _set and _remove change it; d_option_set_agrees,
* _equal, _union and _intersection relate two sets; d_option_set_canon and
* _compact reorder and repack it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/option/option_set_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE SET
    -------
    1.  construction
2.  POPULATION
    ----------
3.  QUERIES - THE LOOKUP HALF
    -------------------------
4.  ACCESS - THE COLUMN HALF
    ------------------------
5.  THE RELATION ALGEBRA
    --------------------
6.  UNION AND INTERSECTION
    ----------------------
7.  TRAVERSAL
    ---------
8.  LAYOUT ASSERTIONS
    -----------------
*/

#ifndef DJINTERP_C_OPTION_SET_COMMON_H
#define DJINTERP_C_OPTION_SET_COMMON_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../djinterp.h"                      // framework root
#include "../functional/functional_common.h"  // fn_binary_predicate
#include "./option_common.h"                  // struct dj_option, results
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE SET
//==============================================================================

// dj_option_set
//   struct: a borrowed view onto a flat option set.
//   `options` is the schema - `count` cells, key-unique, in declaration
// order. `values` is the block those cells address by offset. The view owns
// neither; both must outlive it.
struct dj_option_set
{
    struct dj_option* options;         // the schema cells
    unsigned char*    values;          // the value block the cells address
    uint32_t          count;           // cells in use
    uint32_t          capacity;        // cells the schema array can hold
    uint32_t          value_used;      // bytes of the value block in use
    uint32_t          value_capacity;  // bytes the value block can hold
};

// D_OPTION_SET_DECLARE
//   macro: declares a storage type for a set of at most `n` options over
// `bytes` of value block. Use it at file or block scope:
//     D_OPTION_SET_DECLARE(window_storage, 8, 64);
//   The value block leads and is `uint64_t`-aligned so that every slot the set
// packs into it can meet its own alignment without the set having to over-
// allocate. Storing the widths as members is what lets D_OPTION_SET_VIEW read
// them back rather than being told them a second time.
#define D_OPTION_SET_DECLARE(name,                                             \
                             n,                                                \
                             bytes)                                            \
    struct name                                                                \
    {                                                                          \
        uint64_t         value_block[(((bytes) + 7u) / 8u)                     \
                                         ? (((bytes) + 7u) / 8u)               \
                                         : 1u];                                \
        struct dj_option option_block[(n) ? (n) : 1u];                         \
    }

// D_OPTION_SET_STORAGE_INIT
//   macro: the zero initialiser for a D_OPTION_SET_DECLARE storage object.
// Spelled once so no call site invents a different one.
#define D_OPTION_SET_STORAGE_INIT   { { 0 }, { { 0, 0, 0, 0, 0, 0 } } }

// D_OPTION_SET_VIEW
//   macro: builds a view onto a D_OPTION_SET_DECLARE storage object. Every
// width is read from the storage's own members, so the view cannot disagree
// with what it describes.
#define D_OPTION_SET_VIEW(storage)                                             \
    d_option_set_view((storage).option_block,                                  \
                      (unsigned char*)((storage).value_block),                 \
                      (uint32_t)(sizeof((storage).option_block) /              \
                                 sizeof(struct dj_option)),                    \
                      (uint32_t)sizeof((storage).value_block))

// 1.1    construction
//------------------------------------------------------------------------------
/**
 * @brief A set over the caller's two blocks, empty; nothing is allocated.
 *
 * @param[in] _options         the cells' block.
 * @param[in] _values          the value block.
 * @param[in] _capacity        the cells' block's room, in cells.
 * @param[in] _value_capacity  the value block's room, in bytes.
 * @return the set, by value.
 */
struct dj_option_set
d_option_set_view(
    struct dj_option* _options,
    unsigned char*    _values,
    uint32_t          _capacity,
    uint32_t          _value_capacity
);

/**
 * @brief Empties a set; its blocks keep their bytes.
 *
 * @param[in,out] _set  the set; null is ignored.
 */
void
d_option_set_clear(
    struct dj_option_set* _set
);

/**
 * @brief The set's invariants, checked rather than trusted - widths
 *        consistent, offsets in range, and (the one that matters) keys unique
 *        and of one key type.
 *
 * @note This is multiplicity 1 as a predicate.
 *
 * @param[in] _set  the set.
 * @return true when every invariant holds; false for a null set.
 */
bool
d_option_set_is_valid(
    const struct dj_option_set* _set
);


//==============================================================================
// 2.  POPULATION
//==============================================================================

/**
 * @brief Append an option column and pack its slot into the value block.
 *
 * @note The offset is assigned here from the running high-water mark; the
 *       caller never computes one. A duplicate key is
 *       D_OPTION_STATUS_KEY_DUPLICATE (formal, the multiplicity invariant), and
 *       a key of another type than the set's D_OPTION_STATUS_KEY_TYPE_MISMATCH;
 *       running out of either block is D_OPTION_STATUS_CAPACITY or
 *       D_OPTION_STATUS_VALUE_CAPACITY (mechanical). On success the result
 *       carries the new option's index.
 *
 * @param[in,out] _set          the set.
 * @param[in]     _key          the key.
 * @param[in]     _key_type     the key's declared type.
 * @param[in]     _value_type   the value's declared type.
 * @param[in]     _value_size   the value's width in bytes.
 * @param[in]     _value_align  its alignment, a power of two.
 * @return the new cell's index; KEY_DUPLICATE, KEY_TYPE_MISMATCH, CAPACITY or
 *         VALUE_CAPACITY, or INVALID_ARGUMENT for a null set.
 */
struct dj_option_result
d_option_set_add(
    struct dj_option_set* _set,
    uint64_t              _key,
    dj_type_info16        _key_type,
    dj_type_info16        _value_type,
    uint32_t              _value_size,
    uint32_t              _value_align
);

/**
 * @brief Append a presence-only key - the `unit` slot of the C++ face.
 *
 * @note Consumes no value bytes.
 *
 * @param[in,out] _set       the set.
 * @param[in]     _key       the key.
 * @param[in]     _key_type  the key's declared type.
 * @return the new cell's index; KEY_DUPLICATE, KEY_TYPE_MISMATCH or CAPACITY,
 *         or INVALID_ARGUMENT for a null set.
 */
struct dj_option_result
d_option_set_add_unary(
    struct dj_option_set* _set,
    uint64_t              _key,
    dj_type_info16        _key_type
);

/**
 * @brief Append an already-formed cell, re-packing its slot.
 *
 * @note For a cell built elsewhere, a constant one say (D_OPTION_INIT): the
 *       set decides where its bytes sit, so it and one the set made differ in
 *       nothing.
 *
 * @param[in,out] _set     the set.
 * @param[in]     _option  the cell.
 * @param[in]     _value   its value's bytes; null for a unary cell.
 * @return the new cell's index, given its bytes or not; the failure
 *         d_option_set_add reports, or INVALID_ARGUMENT for a null set or
 *         cell.
 */
struct dj_option_result
d_option_set_add_cell(
    struct dj_option_set*   _set,
    const struct dj_option* _option,
    const void*             _value
);

// d_option_set_remove / d_option_set_remove_at
//   function: the inverse of add. A set is a SET, so removal is defined on a
// key; the cells after the removed one move down by one, so the remaining
// cells keep their declaration order and a traversal reads as it did. The
// removed slot's bytes stay where they were, a hole that `value_used` still
// counts, until d_option_set_compact (section VII) gives them back: removal
// itself never moves a value, so every other slot's pointer stays good.

/**
 * @brief Removes the option with `_key`, keeping the others in their order.
 *
 * @param[in,out] _set  the set.
 * @param[in]     _key  the key.
 * @return the index the option had; D_OPTION_STATUS_KEY_ABSENT when no
 *         option has `_key`, D_OPTION_STATUS_INVALID_ARGUMENT for a null set.
 * @post The cells after it are one index lower: an index or a cell pointer
 *       into them is invalid. No value moves.
 */
struct dj_option_result
d_option_set_remove(
    struct dj_option_set* _set,
    uint64_t              _key
);

/**
 * @brief Removes the option at an index, keeping the others in their order.
 *
 * @param[in,out] _set    the set.
 * @param[in]     _index  the index.
 * @return `_index`; D_OPTION_STATUS_KEY_ABSENT for an index past the last
 *         cell, D_OPTION_STATUS_INVALID_ARGUMENT for a null set.
 * @post As d_option_set_remove.
 */
struct dj_option_result
d_option_set_remove_at(
    struct dj_option_set* _set,
    uint32_t              _index
);


//==============================================================================
// 3.  QUERIES - THE LOOKUP HALF
//==============================================================================
//
//   "An option is shorthand for (lookup by key) + (set value in its column)."
// This section is the first half and section IV is the second, which is why
// they are adjacent and why nothing sits between them.

/**
 * @brief A set's count of cells.
 *
 * @param[in] _set  the set.
 * @return the count; 0 for a null set.
 */
uint32_t
d_option_set_size(
    const struct dj_option_set* _set
);

/**
 * @brief Whether a set has no cells.
 *
 * @param[in] _set  the set.
 * @return true when it has none, or is null.
 */
bool
d_option_set_empty(
    const struct dj_option_set* _set
);

/**
 * @brief Whether a set holds a key.
 *
 * @param[in] _set  the set.
 * @param[in] _key  the key.
 * @return true when it does.
 */
bool
d_option_set_contains(
    const struct dj_option_set* _set,
    uint64_t                    _key
);

/**
 * @brief Index of the option with `_key`, written through `_out_index`.
 *
 * @note Returns false and leaves `_out_index` untouched when the key is
 *       absent, so a miss cannot be mistaken for index 0. `_out_index` may be
 *       NULL when only presence is wanted, which makes this the one primitive
 *       `contains` is built on rather than a second scan.
 *
 * @param[in]  _set        the set.
 * @param[in]  _key        the key.
 * @param[out] _out_index  the index; may be null.
 * @return true when the key is there.
 */
bool
d_option_set_find(
    const struct dj_option_set* _set,
    uint64_t                    _key,
    uint32_t*                   _out_index
);

/**
 * @brief The cell at an index, or NULL when out of range.
 *
 * @param[in] _set    the set.
 * @param[in] _index  the index.
 * @return the cell, or null past the end.
 */
struct dj_option*
d_option_set_at(
    struct dj_option_set* _set,
    uint32_t              _index
);

/**
 * @brief d_option_set_at, read-only.
 *
 * @param[in] _set    the set.
 * @param[in] _index  the index.
 * @return the cell, or null past the end.
 */
const struct dj_option*
d_option_set_at_const(
    const struct dj_option_set* _set,
    uint32_t                    _index
);

/**
 * @brief The key at an index, written through `_out_key`.
 *
 * @note The keys in order are what the parity oracle diffs, so this is the
 *       accessor the report projection uses.
 *
 * @param[in]  _set      the set.
 * @param[in]  _index    the index.
 * @param[out] _out_key  the key.
 * @return true when there is a cell there and _out_key is not null.
 */
bool
d_option_set_key_at(
    const struct dj_option_set* _set,
    uint32_t                    _index,
    uint64_t*                   _out_key
);

/**
 * @brief The set's key type.
 *
 * @note Uniform across the set by invariant; zero for an empty set.
 *
 * @param[in] _set  the set.
 * @return the key type; 0 for an empty or a null set.
 */
dj_type_info16
d_option_set_key_type(
    const struct dj_option_set* _set
);


//==============================================================================
// 4.  ACCESS - THE COLUMN HALF
//==============================================================================

/**
 * @brief Copy the value at `_key` out.
 *
 * @note D_OPTION_STATUS_KEY_ABSENT when there is no such key,
 *       D_OPTION_STATUS_NO_VALUE when the key is unary, and
 *       D_OPTION_STATUS_VALUE_TYPE_MISMATCH when `_out_size` disagrees with
 *       the slot - three distinct formal failures, because collapsing them is
 *       what makes a misconfigured set look like an empty one.
 *
 * @param[in]  _set       the set.
 * @param[in]  _key       the key.
 * @param[out] _out       the copy.
 * @param[in]  _out_size  its width; must equal the slot's.
 * @return the width read, or KEY_ABSENT, NO_VALUE or VALUE_TYPE_MISMATCH;
 *         INVALID_ARGUMENT for a null set.
 */
struct dj_option_result
d_option_set_get(
    const struct dj_option_set* _set,
    uint64_t                    _key,
    void*                       _out,
    size_t                      _out_size
);

/**
 * @brief Assign the value at `_key` and raise D_OPTION_FLAG_ASSIGNED.
 *
 * @param[in,out] _set         the set.
 * @param[in]     _key         the key.
 * @param[in]     _value       the value.
 * @param[in]     _value_size  its width; must equal the slot's.
 * @return the width written, or KEY_ABSENT, NO_VALUE or VALUE_TYPE_MISMATCH;
 *         INVALID_ARGUMENT for a null set.
 */
struct dj_option_result
d_option_set_set(
    struct dj_option_set* _set,
    uint64_t              _key,
    const void*           _value,
    size_t                _value_size
);

/**
 * @brief Whether the key's slot has been written since initialisation.
 *
 * @note "Is this set pristine?" is a fold of this over the set - one loop over
 *       a flat table, not a comparison against a second set.
 *
 * @param[in] _set  the set.
 * @param[in] _key  the key.
 * @return true when the key's cell was written; false for an absent key.
 */
bool
d_option_set_is_assigned(
    const struct dj_option_set* _set,
    uint64_t                    _key
);


//==============================================================================
// 5.  THE RELATION ALGEBRA
//==============================================================================
//
//   Four relations from body-options.tex, and they are FOUR, not one with
// variations. Getting them confused is the defect this section exists to
// prevent, so each states its own quantifier.
//
//       equal      O1 = O2   <=>  K(O1) = K(O2)  and  forall k, O1[k] = O2[k]
//       agreement  O1 ~ O2   <=>  forall k in K(O1) ^ K(O2), O1[k] = O2[k]
//       conflict   O1 !~ O2  <=>  exists k in K(O1) ^ K(O2), O1[k] != O2[k]
//       key-equal            <=>  K(O1) = K(O2)                (keys only)
//
//   The quantifier is the whole difference. EQUALITY ranges over the union of
// the key sets and demands they coincide; AGREEMENT ranges only over the
// OVERLAP and says nothing about the rest. Two sets with disjoint keys agree
// vacuously and are not equal.
//
//   Every relation takes the projection pi, because the .tex specifies each of
// them in terms of option identity and identity is defined through the
// carrier. Pass NULL for pi = id.

/**
 * @brief O1 = O2 - same key set, and identical options at every key.
 *
 * @param[in] _lhs      one set.
 * @param[in] _rhs      the other.
 * @param[in] _project  the projection; null for pi = id.
 * @param[in] _compare  the value comparator; null to compare bytes.
 * @param[in] _context  passed to _project and _compare.
 * @return true when they are equal.
 */
bool
d_option_set_equal(
    const struct dj_option_set* _lhs,
    const struct dj_option_set* _rhs,
    fn_option_project           _project,
    fn_binary_predicate         _compare,
    void*                       _context
);

/**
 * @brief K(O1) = K(O2), order-insensitive, values not consulted.
 *
 * @note Not one of the .tex's named relations - it is the key-set half of
 *       equality, useful on its own and cheap. Named for what it compares so
 *       that it cannot be mistaken for equality or for agreement.
 *
 * @param[in] _lhs  one set.
 * @param[in] _rhs  the other.
 * @return true when their keys are the same; false when either is null.
 */
bool
d_option_set_key_equal(
    const struct dj_option_set* _lhs,
    const struct dj_option_set* _rhs
);

/**
 * @brief O1 ~ O2 - for every key occurring in both, the options are identical.
 *
 * @note Disjoint sets agree vacuously.
 * @note Agreement is a tolerance, not an equivalence. Reflexive and symmetric,
 *       and not transitive. The .tex spends its longest passage and an entire
 *       table on this, and states the consequence in as many words: agreement
 *       "does not partition option sets into equivalence classes and must not
 *       be used to group or deduplicate them."
 * @note The counterexample, kept here because a maintainer who finds this
 *       function and reaches for it to deduplicate will not go and read the
 *       .tex first:
 *     O1 = { (foo, 1) }
 *     O2 = { (bar, 2) }
 *     O3 = { (foo, 99) }
 *     O1 ~ O2   (no shared key - vacuous)
 *     O2 ~ O3   (no shared key - vacuous)
 *     O1 !~ O3  (shared key foo, values differ)
 * @note Framework goal 1 requires a test for every stated non-property, so
 *       that a future maintainer cannot quietly "fix" a tolerance into an
 *       equivalence. The conformance suite must assert non-transitivity on
 *       exactly the triple above. That test is not optional and it is not a
 *       formality: it is the single clearest instance in the corpus of the
 *       rule goal 1 was written for.
 *
 * @param[in] _lhs      one set.
 * @param[in] _rhs      the other.
 * @param[in] _project  the projection; null for pi = id.
 * @param[in] _compare  the value comparator; null to compare bytes.
 * @param[in] _context  passed to _project and _compare.
 * @return true when they agree; false when either is null.
 */
bool
d_option_set_agrees(
    const struct dj_option_set* _lhs,
    const struct dj_option_set* _rhs,
    fn_option_project           _project,
    fn_binary_predicate         _compare,
    void*                       _context
);

/**
 * @brief O1 !~ O2 - there is at least one shared key whose options are not
 *        identical.
 *
 * @note Exactly the negation of agreement, so the two are complementary and
 *       one is implemented as the other.
 * @note Note the vocabulary this repairs. `DMergeMode` has always been
 *       described as "conflict-resolution vocabulary", but nothing in the
 *       framework could detect a conflict: a mode is a resolution policy, and
 *       the predicate the .tex names is a different thing that did not exist.
 *       This is it.
 * @note `_out_key` receives the first conflicting key, in the left set's
 *       order, or is left untouched when the sets agree. It may be NULL. A
 *       conflict a caller cannot locate is a diagnostic they cannot act on,
 *       which is why the predicate reports the witness rather than just the
 *       verdict.
 *
 * @param[in]  _lhs      one set.
 * @param[in]  _rhs      the other.
 * @param[in]  _project  the projection; null for pi = id.
 * @param[in]  _compare  the value comparator; null to compare bytes.
 * @param[in]  _context  passed to _project and _compare.
 * @param[out] _out_key  the first conflicting key; may be null.
 * @return true when they conflict.
 */
bool
d_option_set_conflicts(
    const struct dj_option_set* _lhs,
    const struct dj_option_set* _rhs,
    fn_option_project           _project,
    fn_binary_predicate         _compare,
    void*                       _context,
    uint64_t*                   _out_key
);


//==============================================================================
// 6.  UNION AND INTERSECTION
//==============================================================================

/**
 * @brief O1 ^ O2 := { o in O1 | k(o) in K(O2) and O2[k(o)] = o }.
 *
 * @note An identity-filtered intersection, not a key intersection. A key
 *       present in both sets carrying different options belongs to neither.
 *       The distinction is not pedantic: `d_option_set_key_intersection` below
 *       is the weaker operation, the two differ on exactly the conflicting
 *       keys, and the C++ tree shipped the weaker one under a name that
 *       suggested the stronger.
 *
 * @param[out] _out      the set written; neither input.
 * @param[in]  _lhs      one set.
 * @param[in]  _rhs      the other.
 * @param[in]  _project  the projection; null for pi = id.
 * @param[in]  _compare  the value comparator; null to compare bytes.
 * @param[in]  _context  passed to _project and _compare.
 * @return the output's count; CAPACITY or VALUE_CAPACITY, or INVALID_ARGUMENT
 *         for a null set or an output that is an input.
 */
struct dj_option_result
d_option_set_intersection(
    struct dj_option_set*       _out,
    const struct dj_option_set* _lhs,
    const struct dj_option_set* _rhs,
    fn_option_project           _project,
    fn_binary_predicate         _compare,
    void*                       _context
);

/**
 * @brief K(O1) ^ K(O2) - the shared keys, values not consulted.
 *
 * @note Weaker than the operation above and named so. It is what the
 *       definitions quantify over ("for every key occurring in both"), so it
 *       is genuinely wanted; it is simply not the .tex's `^`.
 *
 * @param[in]  _lhs       one set.
 * @param[in]  _rhs       the other.
 * @param[out] _out       the shared keys; null to measure.
 * @param[in]  _capacity  its room, in keys.
 * @return the count of shared keys; BUFFER_TOO_SMALL for a buffer too short,
 *         which holds the first `_capacity` of them - a call with a null
 *         `_out` measures; INVALID_ARGUMENT for a null set.
 */
struct dj_option_result
d_option_set_key_intersection(
    const struct dj_option_set* _lhs,
    const struct dj_option_set* _rhs,
    uint64_t*                   _out,
    uint32_t                    _capacity
);

/**
 * @brief O1 u O2 - the plain union.
 *
 * @note Partial.
 * @note "is a valid option set if, and only if, O1 ~ O2; otherwise a shared
 *       key would carry two distinct options, violating uniqueness." So this
 *       operation is undefined on conflicting sets, and returns
 *       D_OPTION_STATUS_CONFLICT - a formal status, because no amount of extra
 *       buffer makes a conflicting union exist. Conflating that with a
 *       mechanical failure is precisely the anti-pattern the agent guide
 *       names: reporting "these sets are in conflict" and "the output buffer
 *       is full" identically is a conformance bug that reads as correct
 *       behaviour.
 * @note The relation to precedence, which the .tex states and which nothing in
 *       the code previously expressed: `u` is the agreement-restricted total
 *       of `(+)`, and `(+)` extends it to conflicting sets by electing a
 *       winner. On agreeing sets the two coincide in either order. So a caller
 *       who wants a union and does not care which side wins should say so by
 *       calling `(+)`; one who calls `u` is asserting there is nothing to
 *       elect, and gets told when there is.
 *
 * @param[out] _out      the set written; neither input.
 * @param[in]  _lhs      one set.
 * @param[in]  _rhs      the other.
 * @param[in]  _project  the projection; null for pi = id.
 * @param[in]  _compare  the value comparator; null to compare bytes.
 * @param[in]  _context  passed to _project and _compare.
 * @return the output's count; CONFLICT for sets that conflict;
 *         KEY_TYPE_MISMATCH for sets of two key types; CAPACITY or
 *         VALUE_CAPACITY; INVALID_ARGUMENT for a null set or an output that is
 *         an input.
 */
struct dj_option_result
d_option_set_union(
    struct dj_option_set*       _out,
    const struct dj_option_set* _lhs,
    const struct dj_option_set* _rhs,
    fn_option_project           _project,
    fn_binary_predicate         _compare,
    void*                       _context
);


//==============================================================================
// 7.  TRAVERSAL
//==============================================================================
//
//   A set is a flat sequence, so its Foldable instance is the tier 1 spine and
// not new machinery. Every projection in the framework - printing a set,
// encoding it, diffing it, emitting the parity oracle's parseable row - is
// this fold at a different algebra.

// fn_option_visit
//   function pointer: the per-cell step of a fold over a set. Returning false
// stops the walk, which is what gives quantifiers and early-exit searches the
// same shape as a full traversal.
// Note: `_context` may be NULL.
typedef bool (*fn_option_visit)(const struct dj_option* _option,
                                const unsigned char*    _values,
                                uint32_t                _index,
                                void*                   _context);

/**
 * @brief Walk the set in declaration order.
 *
 * @note Returns the number of cells visited, which equals `count` unless a
 *       step stopped the walk.
 *
 * @param[in] _set      the set.
 * @param[in] _visit    the step; false stops the walk.
 * @param[in] _context  passed to _visit.
 * @return the count of cells visited; 0 for a null set or step.
 */
uint32_t
d_option_set_for_each(
    const struct dj_option_set* _set,
    fn_option_visit             _visit,
    void*                       _context
);

/**
 * @brief The catamorphism.
 *
 * @note `_step` is an ordinary `fn_accumulator` over cells, so any fold
 *       already written against the functional core works here unchanged.
 *
 * @param[in]     _set          the set.
 * @param[in,out] _accumulator  the accumulator.
 * @param[in]     _step         the step; false stops the fold.
 * @param[in]     _context      passed to _step.
 * @return true when every step returned true; false for a null set or step.
 */
bool
d_option_set_fold(
    const struct dj_option_set* _set,
    void*                       _accumulator,
    fn_accumulator              _step,
    void*                       _context
);

/**
 * @brief Reorder the set into canonical form - ascending by key.
 *
 * @note The cells are permuted and the value block is not touched: each cell
 *       carries its own offset, so no byte of value moves.
 * @note This is the `canon` of the parity law, `canon(lower(A (x)_cpp B)) ==
 *       canon(lower(A) (x)_c lower(B))`, and it exists because an option set
 *       is a set: two representations differing only in order denote the same
 *       object, so a differential test that compared representations directly
 *       would report a divergence the .tex says is not one. Canonicalising
 *       both sides removes the representation from the comparison entirely.
 * @note It is also what makes the parity oracle's parseable table diffable
 *       line by line, which is the practical reason to have it and the wrong
 *       reason to believe order is semantic.
 * @note In place, and it needs no scratch. Offsets then no longer rise with
 *       the index, which nothing relies on: d_option_set_compact visits the
 *       slots in the order of their offsets, whatever the cells' order.
 *
 * @param[in,out] _set  the set.
 * @return the count; INVALID_ARGUMENT for a null set.
 */
struct dj_option_result
d_option_set_canon(
    struct dj_option_set* _set
);

/**
 * @brief Whether the set is already in canonical order.
 *
 * @note Cheap, and lets a caller skip the repack.
 *
 * @param[in] _set  the set.
 * @return true when the keys ascend; false for a null set.
 */
bool
d_option_set_is_canon(
    const struct dj_option_set* _set
);

/**
 * @brief The set's size on disk - cells plus value block, no traversal.
 *
 * @note Goal 4 requires every type to report this; for a flat set it is
 *       arithmetic, which is the whole benefit of offsets over pointers.
 *
 * @param[in] _set  the set.
 * @return the cells' size plus the bytes in use; 0 for a null set.
 */
size_t
d_option_set_byte_size(
    const struct dj_option_set* _set
);

/**
 * @brief Gives back the bytes removal left in the value block: every slot
 *        slides down, in the order of its offset, to the lowest offset its
 *        alignment allows, and `value_used` falls to the end of the last.
 *
 * @note In place and without scratch; the cells keep their order and only
 *       their offsets change. A slot keeps the alignment its offset had, up
 *       to eight bytes, and its size's: the largest power of two dividing
 *       both. Quadratic in the count, which a set's size makes cheap.
 *
 * @param[in,out] _set  the set; its slots disjoint, as every set built
 *                      through this header has them.
 * @return the bytes given back; D_OPTION_STATUS_INVALID_ARGUMENT for a null
 *         set.
 * @post Every pointer into the value block, d_option_slot's included, is
 *       invalid; every value reads as it did.
 */
struct dj_option_result
d_option_set_compact(
    struct dj_option_set* _set
);


//==============================================================================
// 8.  LAYOUT ASSERTIONS
//==============================================================================
//
//   Written against `sizeof(void*)` rather than against a constant, because
// the set carries two pointers and the framework supports 32-bit targets. The
// four counts are fixed width and their offsets are exact.

D_STATIC_ASSERT(offsetof(struct dj_option_set,
                         values) == sizeof(void*),
                "dj_option_set layout drift: values");
D_STATIC_ASSERT(offsetof(struct dj_option_set,
                         count) == (2u * sizeof(void*)),
                "dj_option_set layout drift: count");
D_STATIC_ASSERT(offsetof(struct dj_option_set,
                         capacity) ==
                    ((2u * sizeof(void*)) + 4u),
                "dj_option_set layout drift: capacity");
D_STATIC_ASSERT(offsetof(struct dj_option_set,
                         value_used) ==
                    ((2u * sizeof(void*)) + 8u),
                "dj_option_set layout drift: value_used");
D_STATIC_ASSERT(offsetof(struct dj_option_set,
                         value_capacity) ==
                    ((2u * sizeof(void*)) + 12u),
                "dj_option_set layout drift: value_capacity");
D_STATIC_ASSERT(sizeof(struct dj_option_set) == ((2u * sizeof(void*)) + 16u),
                "dj_option_set layout drift: trailing padding");

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_OPTION_SET_COMMON_H
