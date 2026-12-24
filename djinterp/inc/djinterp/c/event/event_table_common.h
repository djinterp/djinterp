/*******************************************************************************
* djinterp [event]                                          event_table_common.h
*
*   The erased store - the shared C core (tier 0): type-erased handler storage:
* the realization of erasure. The table maps each key kappa(e) to an
* insertion-ordered word of handler entries, and carries the mask m that
* switches individual letters on and off without removing them. It provides
* bind, unbind, enable, disable, lookup, ordered iteration, statistics,
* pointwise merge, and clearing.
*
*   This replaces the pre-core C hash table, and holds what the C++ DEventTable
* holds, which has a store of its own. The two were not the same object: the
* pre-core C table was a map (insert replaced the
* listener bound to a key, so multiplicity was 1) while the C++ table was an
* ordered multimap (bind appended a letter to a word). The word is the object
* the note defines, so the word is what the core provides; the C map behaviour
* is not recoverable from it and is not preserved. Call sites that relied on
* rebinding a key to replace its handler must now unbind first.
*
*   Storage model: entries live in one flat arena and chain by 32-bit index, not
* by pointer, so a table is relocatable, memcpy-able, and fwrite-able
* (AGENT_README.md section 8). Two forms are provided:
*     fixed     - caller supplies the arena and bucket arrays; no allocation,
*                  so the whole module is usable before the C container
*                  substrate exists.
*     allocating - the table owns its storage and rehashes on load.
*   Both satisfy the same contract; only D_EVENT_ERR_CAPACITY distinguishes
* them, and only when the fixed form is full.
*
*   Formal correspondence ("Definition of an Event"): erasure  kappa : T_e -> K
* - the key stored on each entry
*   word     rho_e              - the per-key chain, in bind order
*   mask     m : L -> {on,off}  - dj_event_entry::enabled
*   bind / unbind               - d_event_table_bind / _unbind
*   enable / disable            - flip the mask; the letter stays in the word
*   merge    rho (+) rho'       - d_event_table_merge (pointwise
*                                  concatenation; identity: the empty table)
*   fibre condition             - an erased payload is touched only by code
*                                  selected by its own key, because bind and
*                                  dispatch key by the same kappa
*
*   Portable across: C99, C11, C17, C23  /  C++11, C++14, C++17, C++20, C++23,
* C++26
*
* HOW TO USE
* ----------
*   Include event.h rather than this header. The table stores each key's word of
* handlers, with their masks, fixed over caller storage or allocating.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The knobs of cfg_event_table.h - allocation, the default capacities, the
* rehash policy and the optional operations - each described where it is
* defined.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/event/event_table_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RESOLVED CONFIGURATION
    ----------------------
2.  THE ENTRY, ONE LETTER OF A WORD
    -------------------------------
3.  THE TABLE
    ---------
4.  CREATION AND DESTRUCTION
    ------------------------
5.  BIND AND UNBIND
    ---------------
6.  THE MASK
    --------
7.  WORD ACCESS
    -----------
8.  COUNTS AND ORDERED ITERATION
    ----------------------------
9.  MERGE
    -----
10.  STATISTICS AND MAINTENANCE
     --------------------------
11.  LAYOUT ASSERTIONS
     -----------------
*/

#ifndef DJINTERP_C_EVENT_TABLE_COMMON_H
#define DJINTERP_C_EVENT_TABLE_COMMON_H 1

// std
#include <stddef.h>  // size_t, NULL, offsetof
// djinterp
#include "../djinterp.h"                           // framework root
#include "../../config/c/event/cfg_event_table.h"  // the table's knobs
#include "./event_common.h"                        // keys, payloads, verdicts
#include "./event_handler_common.h"                // dj_event_step
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  RESOLVED CONFIGURATION
//==============================================================================
//   reads only. Every value below is resolved in cfg_event_table.h; this
// header re-publishes them under the module's own names so that call sites
// read as intent rather than as plumbing.

// D_EVENT_TABLE_DEFAULT_CAPACITY
//   constant: the entries an allocating table falls back to when given 0.
#define D_EVENT_TABLE_DEFAULT_CAPACITY                                        \
    ((size_t)D_INTERNAL_EVENT_TABLE_DEFAULT_CAPACITY)

// D_EVENT_TABLE_DEFAULT_BUCKETS
//   constant: the buckets an allocating table falls back to when given 0.
#define D_EVENT_TABLE_DEFAULT_BUCKETS                                         \
    ((size_t)D_INTERNAL_EVENT_TABLE_DEFAULT_BUCKETS)

// D_EVENT_TABLE_LOAD_FACTOR_NUM
//   constant: the rehash threshold's numerator. The threshold is an exact
// rational, so that both languages take the decision at the same entry
// count: a double literal would make it depend on rounding, and a rehash that
// fires at a different moment in C than in C++ changes iteration order.
#define D_EVENT_TABLE_LOAD_FACTOR_NUM   D_INTERNAL_EVENT_TABLE_LOAD_NUM

// D_EVENT_TABLE_LOAD_FACTOR_DEN
//   constant: the rehash threshold's denominator.
#define D_EVENT_TABLE_LOAD_FACTOR_DEN   D_INTERNAL_EVENT_TABLE_LOAD_DEN

// D_EVENT_TABLE_GROWTH_FACTOR
//   constant: multiplier applied to the bucket count on rehash.
#define D_EVENT_TABLE_GROWTH_FACTOR     D_INTERNAL_EVENT_TABLE_GROWTH


//==============================================================================
// 2.  THE ENTRY, ONE LETTER OF A WORD
//==============================================================================

// dj_event_entry
//   struct: one bound handler. `next` is the index of the following entry in
// the same bucket chain, or D_EVENT_INDEX_NONE. `state_free` is called on the
// step's state when the entry is unbound or the table is cleared; it may be
// NULL, in which case the state is borrowed and the caller owns its lifetime.
struct dj_event_entry
{
    dj_handler_id        id;             // 0 when the slot is free
    dj_event_key         key;            // kappa(e) - which word this letter
                                        // belongs to
    struct dj_event_step step;           // the handler itself
    fn_free              state_free;     // may be NULL (borrowed state)
    uint32_t             next;           // index-linked chain, not a pointer
    uint8_t              enabled;        // the mask m
    uint8_t              reserved[3];    // must be 0
};


//==============================================================================
// 3.  THE TABLE
//==============================================================================

// D_EVENT_TABLE_FLAG_OWNS_STORAGE
//   constant: set when the table allocated its own arena and must free it.
#define D_EVENT_TABLE_FLAG_OWNS_STORAGE     ((uint32_t)0x00000001u)

// D_EVENT_TABLE_FLAG_FIXED
//   constant: set when the arena is caller-provided and may not grow. Insert
// past capacity returns D_EVENT_ERR_CAPACITY rather than rehashing.
#define D_EVENT_TABLE_FLAG_FIXED            ((uint32_t)0x00000002u)

// dj_event_table
//   struct: the erased store. Bucket chains preserve append order, so the
// relative order of two entries sharing a key is their bind order - which is
// the word order, and therefore the dispatch priority.
struct dj_event_table
{
    struct dj_event_entry* entries;       // the flat entry arena
    uint32_t*              bucket_head;   // first entry index per bucket
    uint32_t*              bucket_tail;   // last entry index per bucket
    size_t                 capacity;      // arena capacity, in entries
    size_t                 bucket_count;  // length of the bucket arrays
    size_t                 count;         // live entries
    size_t                 enabled_count; // live entries with the mask on
    dj_handler_id          next_id;       // id counter; first bind yields 1
    uint32_t               free_head;     // free-list head index
    uint32_t               used;          // arena high-water mark
    uint32_t               flags;         // D_EVENT_TABLE_FLAG_*
    uint32_t               reserved;      // must be 0
};

#if (D_INTERNAL_EVENT_TABLE_STATS == 1)

// dj_event_table_stats
//   struct: a snapshot of table metrics.
//   NOTE: instrumentation, not formal content - the note does not define a
// statistics record. It is nonetheless declared HERE rather than once per
// language because the pre-core forms had DIFFERENT FIELDS (the C
// dj_event_hash_stats counted only elements; the C++ DEventTableStats also
// counted enabled entries and distinct types), and two shapes for one report
// is a silent parity break the moment either is printed.
struct dj_event_table_stats
{
    size_t total_buckets;
    size_t used_buckets;
    size_t total_entries;
    size_t enabled_entries;
    size_t key_count;
    size_t max_entries_per_key;
    double average_entries_per_key;
    double load_factor;
};

#endif  // D_INTERNAL_EVENT_TABLE_STATS


//==============================================================================
// 4.  CREATION AND DESTRUCTION
//==============================================================================

/**
 * @brief Initializes a table over caller-provided storage.
 *
 * @note No allocation occurs and none ever will: the table is marked fixed and
 *       returns D_EVENT_ERR_CAPACITY when the arena fills.
 * @note `_entries` must hold `_capacity` entries; `_bucket_head` and
 *       `_bucket_tail` must each hold `_bucket_count` indices.
 *
 * @param[in,out] _table         the table.
 * @param[in,out] _entries       the entries' storage, the caller's.
 * @param[in]     _capacity      the entries _entries holds.
 * @param[in,out] _bucket_head   each bucket's first entry, the caller's
 *                               storage.
 * @param[in,out] _bucket_tail   each bucket's last entry, the caller's
 *                               storage.
 * @param[in]     _bucket_count  the buckets _bucket_head and _bucket_tail
 *                               hold; at least one.
 * @return D_EVENT_OK, or D_EVENT_ERR_NULL on a missing argument, a zero
 *         bucket count among them.
 */
int
d_event_table_init_fixed(
    struct dj_event_table* _table,
    struct dj_event_entry* _entries,
    size_t                 _capacity,
    uint32_t*              _bucket_head,
    uint32_t*              _bucket_tail,
    size_t                 _bucket_count
);

#if (D_INTERNAL_EVENT_TABLE_ALLOC == 1)

/**
 * @brief Initializes an allocating table with the given capacities.
 *
 * @note A zero argument selects the corresponding D_EVENT_TABLE_DEFAULT_*; the
 *       bucket count is rounded up to the next prime.
 *
 * @param[in,out] _table         the table.
 * @param[in]     _capacity      the entries it holds; 0 for the default.
 * @param[in]     _bucket_count  the buckets; 0 for the default.
 * @return D_EVENT_OK, or D_EVENT_ERR_ALLOC / D_EVENT_ERR_NULL.
 */
int
d_event_table_init(
    struct dj_event_table* _table,
    size_t                 _capacity,
    size_t                 _bucket_count
);

#endif  // D_INTERNAL_EVENT_TABLE_ALLOC

/**
 * @brief Releases every entry's state through its state_free hook and, if the
 *        table owns its storage, frees the arena.
 *
 * @note Safe on a zeroed table and safe to call twice.
 *
 * @param[in,out] _table  the table.
 */
void
d_event_table_dispose(
    struct dj_event_table* _table
);

/**
 * @brief Removes every entry, running each state_free hook, and returns the
 *        table to the empty state.
 *
 * @note Storage and capacity are retained.
 * @note The empty table is the identity of merge.
 *
 * @param[in,out] _table  the table.
 */
void
d_event_table_clear(
    struct dj_event_table* _table
);

/**
 * @brief Removes every entry bound to one key.
 *
 * @param[in,out] _table  the table.
 * @param[in]     _key    the event's key.
 * @return the number of entries removed.
 */
size_t
d_event_table_clear_key(
    struct dj_event_table* _table,
    dj_event_key           _key
);


//==============================================================================
// 5.  BIND AND UNBIND
//==============================================================================

/**
 * @brief Appends a letter to the word for `_key`.
 *
 * @note The entry is enabled on bind. `_state_free`, when non-NULL, is called
 *       on the step's state when the entry is unbound, cleared, or the table
 *       is disposed - which is how the C++ face gives the core ownership of a
 *       heap-promoted closure without adding a member to its wrapper.
 * @note `_id_out` may be NULL.
 *
 * @param[in,out] _table       the table.
 * @param[in]     _key         the event's key.
 * @param[in]     _step        the handler's step.
 * @param[in]     _state_free  frees the step's state when the handler goes;
 *                             null for none.
 * @param[out]    _id_out      the handler's id; null when not wanted.
 * @return D_EVENT_OK, D_EVENT_ERR_NULL, D_EVENT_ERR_CAPACITY (fixed arena
 *         full), or D_EVENT_ERR_ALLOC.
 */
int
d_event_table_bind(
    struct dj_event_table* _table,
    dj_event_key           _key,
    struct dj_event_step   _step,
    fn_free                _state_free,
    dj_handler_id*         _id_out
);

/**
 * @brief Removes the letter named by `_id` from whichever word holds it,
 *        running its state_free hook.
 *
 * @param[in,out] _table  the table.
 * @param[in]     _id     the handler's id.
 * @return D_EVENT_OK or D_EVENT_ERR_NOT_FOUND.
 */
int
d_event_table_unbind(
    struct dj_event_table* _table,
    dj_handler_id          _id
);


//==============================================================================
// 6.  THE MASK
//==============================================================================
// A masked-off letter remains in the word and acts as skip during dispatch.
// Because skip is the monoid unit, masking cannot change the verdict of a
// word that would otherwise pass - which is the algebraic content of the
// mask and the property its conformance test must assert.

/**
 * @brief Flips the mask on for `_id`.
 *
 * @note The three-way result is deliberate: the pre-core C and C++ forms
 *       disagreed here (C returned true for an already-enabled listener, C++
 *       returned false), and reporting "already in that state" as either
 *       success or absence loses information one of the two call sites needs.
 *
 * @param[in,out] _table  the table.
 * @param[in]     _id     the handler's id.
 * @return D_EVENT_OK if the entry was found and was previously disabled;
 *         D_EVENT_ERR_STATE if it was found but already enabled;
 *         D_EVENT_ERR_NOT_FOUND otherwise.
 */
int
d_event_table_enable(
    struct dj_event_table* _table,
    dj_handler_id          _id
);

/**
 * @brief Flips the mask off for `_id`.
 *
 * @note Result convention as for d_event_table_enable.
 *
 * @param[in,out] _table  the table.
 * @param[in]     _id     the handler's id.
 * @return D_EVENT_OK if the entry was found and was enabled; D_EVENT_ERR_STATE
 *         if it was found but already disabled; D_EVENT_ERR_NOT_FOUND
 *         otherwise.
 */
int
d_event_table_disable(
    struct dj_event_table* _table,
    dj_handler_id          _id
);

/**
 * @brief True if the entry exists and its mask is on.
 *
 * @param[in] _table  the table.
 * @param[in] _id     the handler's id.
 * @return true when the entry exists and its mask is on.
 */
bool
d_event_table_is_enabled(
    const struct dj_event_table* _table,
    dj_handler_id                _id
);

/**
 * @brief True if an entry with `_id` exists in any word.
 *
 * @param[in] _table  the table.
 * @param[in] _id     the handler's id.
 * @return true when an entry with the id exists.
 */
bool
d_event_table_contains(
    const struct dj_event_table* _table,
    dj_handler_id                _id
);


//==============================================================================
// 7.  WORD ACCESS
//==============================================================================
// access is by index rather than by pointer so that a bind occurring during
// iteration cannot invalidate a caller's cursor by reallocating the arena.

/**
 * @brief Index of the first entry of the word for `_key`, or
 *        D_EVENT_INDEX_NONE if the word is empty.
 *
 * @param[in] _table  the table.
 * @param[in] _key    the event's key.
 * @return the first entry's index; D_EVENT_INDEX_NONE for an empty word.
 */
uint32_t
d_event_table_first(
    const struct dj_event_table* _table,
    dj_event_key                 _key
);

/**
 * @brief Index of the next entry of the same word after `_index`, or
 *        D_EVENT_INDEX_NONE at the end.
 *
 * @note Entries of other keys sharing the bucket are skipped.
 *
 * @param[in] _table  the table.
 * @param[in] _key    the event's key.
 * @param[in] _index  an entry's place in the table.
 * @return the next entry's index; D_EVENT_INDEX_NONE at the end.
 */
uint32_t
d_event_table_next(
    const struct dj_event_table* _table,
    dj_event_key                 _key,
    uint32_t                     _index
);

/**
 * @brief The entry at `_index`, or NULL if the index is out of range or names
 *        a free slot.
 *
 * @param[in] _table  the table.
 * @param[in] _index  an entry's place in the table.
 * @return the entry; null for an index out of range or a free slot.
 */
const struct dj_event_entry*
d_event_table_at(
    const struct dj_event_table* _table,
    uint32_t                     _index
);

/**
 * @brief The entry named by `_id`, or NULL.
 *
 * @param[in] _table  the table.
 * @param[in] _id     the handler's id.
 * @return the entry; null for none.
 */
const struct dj_event_entry*
d_event_table_find(
    const struct dj_event_table* _table,
    dj_handler_id                _id
);


//==============================================================================
// 8.  COUNTS AND ORDERED ITERATION
//==============================================================================

/**
 * @brief Total live entries across every word.
 *
 * @param[in] _table  the table.
 * @return the live entries.
 */
size_t
d_event_table_count(
    const struct dj_event_table* _table
);

/**
 * @brief Live entries whose mask is on.
 *
 * @param[in] _table  the table.
 * @return the live entries whose mask is on.
 */
size_t
d_event_table_enabled_count(
    const struct dj_event_table* _table
);

/**
 * @brief Length of the word for `_key`.
 *
 * @param[in] _table  the table.
 * @param[in] _key    the event's key.
 * @return the word's length.
 */
size_t
d_event_table_count_for(
    const struct dj_event_table* _table,
    dj_event_key                 _key
);

/**
 * @brief True if the word for `_key` is non-empty.
 *
 * @param[in] _table  the table.
 * @param[in] _key    the event's key.
 * @return true when the word is not empty.
 */
bool
d_event_table_has_entries_for(
    const struct dj_event_table* _table,
    dj_event_key                 _key
);

/**
 * @brief Number of distinct keys with a non-empty word.
 *
 * @param[in] _table  the table.
 * @return the keys whose word is not empty.
 */
size_t
d_event_table_key_count(
    const struct dj_event_table* _table
);

// fn_event_entry_visitor
//   function pointer: receives each visited entry. Returning false stops the
// walk.
typedef bool (*fn_event_entry_visitor)(const struct dj_event_entry* _entry,
                                       void*                       _context);

/**
 * @brief Visits every live entry in ascending handler ID order, i.e.
 *
 * @note In global bind order.
 * @note The ordering is not an incidental choice. Bucket order depends on the
 *       hash and the capacity, so it differs between two tables holding the
 *       same bindings and would make any dump non-comparable - and a dump that
 *       is not comparable cannot serve the parity law. Bind order is the one
 *       total order both languages agree on without coordination.
 *
 * @param[in] _table    the table.
 * @param[in] _visitor  called with each entry.
 * @param[in] _context  passed to the visitor.
 * @return the number of entries visited.
 */
size_t
d_event_table_for_each(
    const struct dj_event_table* _table,
    fn_event_entry_visitor       _visitor,
    void*                        _context
);

/**
 * @brief Visits the word for one key, in word order.
 *
 * @param[in] _table    the table.
 * @param[in] _key      the event's key.
 * @param[in] _visitor  called with each entry.
 * @param[in] _context  passed to the visitor.
 * @return the number of entries visited.
 */
size_t
d_event_table_for_each_key(
    const struct dj_event_table* _table,
    dj_event_key                 _key,
    fn_event_entry_visitor       _visitor,
    void*                        _context
);


//==============================================================================
// 9.  MERGE
//==============================================================================

#if (D_INTERNAL_EVENT_TABLE_MERGE == 1)

/**
 * @brief Appends every entry of `_other` into `_table`, key by key, with this
 *        table's entries first - the pointwise concatenation rho (+) rho'.
 *
 * @note The merged entries receive fresh ids from this table's id space, so
 *       ids from `_other` do not survive; the mask travels with each letter.
 * @note The merged entries borrow their state: `state_free` is not copied,
 *       since two tables must not both own one state block. `_other` remains
 *       valid and unchanged.
 * @note `_merged_out` may be NULL.
 *
 * @param[in,out] _table       the table.
 * @param[in]     _other       the one merged in, left as it was.
 * @param[out]    _merged_out  how many entries were merged; null when not
 *                             wanted.
 * @return D_EVENT_OK, D_EVENT_ERR_NULL, or D_EVENT_ERR_CAPACITY. On
 *         D_EVENT_ERR_CAPACITY the merge is partial and `_merged_out` reports
 *         how far it got; merge is not transactional, because rolling back
 *         would require the allocation the fixed form exists to avoid.
 */
int
d_event_table_merge(
    struct dj_event_table*       _table,
    const struct dj_event_table* _other,
    size_t*                      _merged_out
);

#endif  // D_INTERNAL_EVENT_TABLE_MERGE


//==============================================================================
// 10.  STATISTICS AND MAINTENANCE
//==============================================================================

#if (D_INTERNAL_EVENT_TABLE_STATS == 1)

/**
 * @brief Computes a metrics snapshot.
 *
 * @note Safe on a zeroed table, which yields an all-zero record.
 *
 * @param[in] _table  the table.
 * @return the snapshot.
 */
struct dj_event_table_stats
d_event_table_get_stats(
    const struct dj_event_table* _table
);

#endif  // D_INTERNAL_EVENT_TABLE_STATS

/**
 * @brief Live entries divided by bucket count.
 *
 * @note 0.0 when there are no buckets.
 * @note Not gated on D_CFG_EVENT_TABLE_STATS: the load factor is what the
 *       rehash policy tests, not something it reports, so a build with
 *       instrumentation compiled out still needs it.
 *
 * @param[in] _table  the table.
 * @return the live entries over the buckets; 0.0 without buckets.
 */
double
d_event_table_load_factor(
    const struct dj_event_table* _table
);

#if (D_INTERNAL_EVENT_TABLE_ALLOC == 1)

/**
 * @brief Rebuilds the bucket arrays at `_bucket_count` buckets, rounded up to
 *        the next prime.
 *
 * @note Word order is preserved. A no-op on a fixed table, which returns
 *       D_EVENT_ERR_STATE.
 *
 * @param[in,out] _table         the table.
 * @param[in]     _bucket_count  the buckets to have.
 * @return D_EVENT_OK, D_EVENT_ERR_ALLOC, or D_EVENT_ERR_STATE.
 */
int
d_event_table_rehash(
    struct dj_event_table* _table,
    size_t                 _bucket_count
);

/**
 * @brief Grows the entry arena to hold at least `_capacity` entries.
 *
 * @note A no-op on a fixed table, which returns D_EVENT_ERR_STATE.
 *
 * @param[in,out] _table     the table.
 * @param[in]     _capacity  the entries it must hold.
 * @return D_EVENT_OK; D_EVENT_ERR_NULL for a null table; D_EVENT_ERR_STATE on
 *         a fixed table; D_EVENT_ERR_CAPACITY past the index range, before
 *         anything is allocated; D_EVENT_ERR_ALLOC when it cannot grow.
 */
int
d_event_table_reserve(
    struct dj_event_table* _table,
    size_t                 _capacity
);

#endif  // D_INTERNAL_EVENT_TABLE_ALLOC

/**
 * @brief The table's total byte footprint including owned storage - the
 *        runtime `sizeof` that goals section 4 requires of every type.
 *
 * @param[in] _table  the table.
 * @return the bytes, owned storage included.
 */
size_t
d_event_table_footprint(
    const struct dj_event_table* _table
);


//==============================================================================
// 11.  LAYOUT ASSERTIONS
//==============================================================================

#if (D_INTERNAL_EVENT_ASSERT_SIZES == 1)

    D_STATIC_ASSERT(sizeof(struct dj_event_entry) == 48,
                    "dj_event_entry layout drift");
    D_STATIC_ASSERT(sizeof(struct dj_event_table) == 80,
                    "dj_event_table layout drift");
#if (D_INTERNAL_EVENT_TABLE_STATS == 1)
    D_STATIC_ASSERT(sizeof(struct dj_event_table_stats) == 64,
                    "dj_event_table_stats layout drift");
#endif
    D_STATIC_ASSERT(offsetof(struct dj_event_entry,
                             step) == 16,
                    "dj_event_entry field drift");
    D_STATIC_ASSERT(offsetof(struct dj_event_table,
                             count) == 40,
                    "dj_event_table field drift");

#endif  // D_INTERNAL_EVENT_ASSERT_SIZES

#if (D_INTERNAL_EVENT_ASSERT_LAYOUT == 1)

D_STATIC_ASSERT(offsetof(struct dj_event_entry,
                         id) == 0,
                "dj_event_entry field drift");
D_STATIC_ASSERT(offsetof(struct dj_event_table,
                         entries) == 0,
                "dj_event_table field drift");

#endif  // D_INTERNAL_EVENT_ASSERT_LAYOUT

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_EVENT_TABLE_COMMON_H
