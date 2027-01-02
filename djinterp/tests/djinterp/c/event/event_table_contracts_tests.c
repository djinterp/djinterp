/*******************************************************************************
* djinterp [event]                                 event_table_contracts_tests.c
*
*   The event table's contracts, in DTest's C face. event_table_common.h: the
* fixed and allocating initializers, their refusals and their defaults, the
* bucket count rounded up to a prime; dispose, safe on a zeroed table and
* twice; clear and clear_key, with each state_free hook run once; bind and
* unbind, with a full fixed arena refused; the three-way mask; access by
* index, a free slot and an index out of range among them; the counts; the
* walks, which count the entry they stop at, their order at either setting of
* D_CFG_EVENT_TABLE_ORDERED_ITERATION, and what a visitor's own edits do to
* them; merge, which borrows state,
* keeps the other table as it was, and reports how far a partial merge got;
* the statistics and the load factor of a zeroed table; rehash and reserve,
* refused on a fixed table, and reserve refused past the index range; and
* the footprint.
*   Each check holds a function to its header's words, so a change that
* breaks a promise fails here by the promise's name.
*
*
* requires:  C17
* path:      /tests/djinterp/c/event/event_table_contracts_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./event_table_contracts_tests.h"  // corresponding header

// std
#include <string.h>  // memset
// djinterp
#include "../../../../inc/djinterp/c/event/event_table_common.h"  // under test

#if RE_STD_HAS_INT64


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// D_TESTS_ETC_NULLS
//   macro: whether null arguments may be passed: not where they assert.
#define D_TESTS_ETC_NULLS  (D_INTERNAL_EVENT_STRICT_ARGS != 1)

// dj_internal_etc_freed
//   variable: how many times the suite's state_free hook ran.
static int dj_internal_etc_freed;

// dj_internal_etc_seen
//   variable: how many entries the suite's visitor was given.
static size_t dj_internal_etc_seen;

// dj_internal_etc_state
//   variable: a state block the suite's steps borrow.
static int dj_internal_etc_state;

/**
 * @brief The suite's state_free hook: counts.
 *
 * @param[in] _state  the state; unused.
 */
static
void
d_internal_etc_free(
    void* _state
)
{
    (void)_state;
    ++dj_internal_etc_freed;

    return;
}

/**
 * @brief A visitor that stops at the second entry.
 *
 * @param[in] _entry    the entry; unused.
 * @param[in] _context  unused.
 * @return false at the second entry.
 */
static
bool
d_internal_etc_two(
    const struct dj_event_entry* _entry,
    void*                        _context
)
{
    (void)_entry;
    (void)_context;
    ++dj_internal_etc_seen;

    return (dj_internal_etc_seen < 2u);
}

// dj_internal_etc_walk
//   struct: what a walk visited, and the table its visitor edits, if any.
struct dj_internal_etc_walk
{
    struct dj_event_table* table;     // null for a visitor that only looks
    dj_handler_id          ids[8];    // the ids, in the order visited
    size_t                 count;
    dj_handler_id          drop;      // unbound at the first entry; 0 for none
    dj_handler_id          bound;     // what was bound then
};

/**
 * @brief A visitor that records each entry's id; at the first, given a table,
 *        it unbinds an entry still to come and binds another.
 *
 * @param[in]     _entry    the entry.
 * @param[in,out] _context  the walk, a struct dj_internal_etc_walk.
 * @return true, always.
 */
static
bool
d_internal_etc_record(
    const struct dj_event_entry* _entry,
    void*                        _context
)
{
    struct dj_internal_etc_walk* const walk = _context;

    // no more than the record holds
    if (walk->count < 8u)
    {
        walk->ids[walk->count] = _entry->id;
    }

    ++walk->count;

    // at the first entry, the edits: the freed slot goes to the new letter
    if ( (walk->table != NULL) &&
         (walk->count == 1u) )
    {
        (void)d_event_table_unbind(walk->table, walk->drop);
        (void)d_event_table_bind(walk->table, 9u, d_event_step_skip(), NULL,
                                 &walk->bound);
    }

    return true;
}

/**
 * @brief A step that borrows the suite's state.
 *
 * @return the step: the unit's function, the suite's state.
 */
static
struct dj_event_step
d_internal_etc_step(void)
{
    return d_event_step_make(NULL,
                             &dj_internal_etc_state);
}


//==============================================================================
// 2.  THE TESTS
//==============================================================================

/*
d_tests_etc_init
  Creation and destruction.
  Tests the following:
  - init_fixed refuses a missing argument with D_EVENT_ERR_NULL, and makes
    a fixed table that owns nothing
  - init with 0 and 0 takes the defaults; a bucket count is rounded up to a
    prime
  - dispose is safe on a zeroed table, and twice
*/
static
void
d_tests_etc_init(
    struct dj_test_suite* _suite
)
{
    struct dj_event_entry entries[4];
    uint32_t              head[3];
    uint32_t              tail[3];
    struct dj_event_table table;
    struct dj_event_table zeroed;

    memset(&zeroed,
           0,
           sizeof(zeroed));
    (void)d_test_suite_test(_suite,
                            "creation and destruction");
    (void)d_test_suite_describe(_suite,
                                "fixed and allocating; defaults; disposed");

#if D_TESTS_ETC_NULLS
    D_TEST_CHECK(_suite,
                 d_event_table_init_fixed(NULL, entries, 4u, head, tail, 3u)
                 == D_EVENT_ERR_NULL);
    D_TEST_CHECK(_suite,
                 d_event_table_init_fixed(&table, NULL, 4u, head, tail, 3u)
                 == D_EVENT_ERR_NULL);
    D_TEST_CHECK(_suite,
                 d_event_table_init_fixed(&table, entries, 4u, NULL, tail, 3u)
                 == D_EVENT_ERR_NULL);
    D_TEST_CHECK(_suite,
                 d_event_table_init_fixed(&table, entries, 4u, head, NULL, 3u)
                 == D_EVENT_ERR_NULL);
#endif
    D_TEST_CHECK(_suite,
                 d_event_table_init_fixed(&table, entries, 4u, head, tail, 3u)
                 == D_EVENT_OK);
    D_TEST_CHECK(_suite,
                 ( ((table.flags & D_EVENT_TABLE_FLAG_FIXED) != 0u)         &&
                   ((table.flags & D_EVENT_TABLE_FLAG_OWNS_STORAGE) == 0u)  &&
                   (d_event_table_count(&table) == 0u) ));
    d_event_table_dispose(&table);

#if (D_INTERNAL_EVENT_TABLE_ALLOC == 1)
  #if D_TESTS_ETC_NULLS
    D_TEST_CHECK(_suite,
                 d_event_table_init(NULL, 0u, 0u) == D_EVENT_ERR_NULL);
  #endif
    D_TEST_CHECK(_suite,
                 d_event_table_init(&table, 0u, 0u) == D_EVENT_OK);
    D_TEST_CHECK(_suite,
                 ( (table.capacity == D_EVENT_TABLE_DEFAULT_CAPACITY) &&
                   (table.bucket_count ==
                    d_event_next_prime(D_EVENT_TABLE_DEFAULT_BUCKETS)) ));
    d_event_table_dispose(&table);
    D_TEST_CHECK(_suite,
                 d_event_table_init(&table, 4u, 8u) == D_EVENT_OK);
    D_TEST_CHECK(_suite,
                 ( (table.capacity == 4u) &&
                   (table.bucket_count == 11u) ));
    d_event_table_dispose(&table);
    d_event_table_dispose(&table);
#endif

    d_event_table_dispose(&zeroed);
    d_event_table_dispose(&zeroed);
    D_TEST_CHECK(_suite,
                 d_event_table_count(&zeroed) == 0u);

    return;
}

/*
d_tests_etc_bind
  Binding, unbinding and clearing.
  Tests the following:
  - bind refuses a null table; ids start at 1 and the id out may be null;
    a full fixed arena is D_EVENT_ERR_CAPACITY
  - unbind runs the state_free hook once, and is D_EVENT_ERR_NOT_FOUND for
    an id that is none, or already gone
  - clear_key removes one key's word, running each hook, and says how many;
    clear removes the rest and keeps the storage
*/
static
void
d_tests_etc_bind(
    struct dj_test_suite* _suite
)
{
    struct dj_event_entry entries[4];
    uint32_t              head[3];
    uint32_t              tail[3];
    struct dj_event_table table;
    dj_handler_id         id[4] = { 0u, 0u, 0u, 0u };

    (void)d_test_suite_test(_suite,
                            "binding and clearing");
    (void)d_test_suite_describe(_suite,
                                "ids, a full arena, hooks run once");

    (void)d_event_table_init_fixed(&table, entries, 4u, head, tail, 3u);
#if D_TESTS_ETC_NULLS
    D_TEST_CHECK(_suite,
                 d_event_table_bind(NULL, 1u, d_internal_etc_step(), NULL,
                                    NULL) == D_EVENT_ERR_NULL);
#endif
    D_TEST_CHECK(_suite,
                 d_event_table_bind(&table, 1u, d_internal_etc_step(),
                                    d_internal_etc_free, &id[0])
                 == D_EVENT_OK);
    D_TEST_CHECK(_suite,
                 id[0] == 1u);
    D_TEST_CHECK(_suite,
                 d_event_table_bind(&table, 1u, d_internal_etc_step(),
                                    d_internal_etc_free, NULL)
                 == D_EVENT_OK);
    D_TEST_CHECK(_suite,
                 d_event_table_bind(&table, 2u, d_internal_etc_step(),
                                    d_internal_etc_free, &id[2])
                 == D_EVENT_OK);
    D_TEST_CHECK(_suite,
                 d_event_table_bind(&table, 3u, d_internal_etc_step(),
                                    d_internal_etc_free, &id[3])
                 == D_EVENT_OK);
    D_TEST_CHECK(_suite,
                 d_event_table_bind(&table, 3u, d_internal_etc_step(),
                                    NULL, NULL) == D_EVENT_ERR_CAPACITY);
    D_TEST_CHECK(_suite,
                 ( (d_event_table_count(&table) == 4u)          &&
                   (d_event_table_enabled_count(&table) == 4u)  &&
                   (d_event_table_key_count(&table) == 3u) ));

    // unbind: the hook once; gone, or none, not found
    dj_internal_etc_freed = 0;
    D_TEST_CHECK(_suite,
                 d_event_table_unbind(&table, id[2]) == D_EVENT_OK);
    D_TEST_CHECK(_suite,
                 dj_internal_etc_freed == 1);
    D_TEST_CHECK(_suite,
                 d_event_table_unbind(&table, id[2]) ==
                 D_EVENT_ERR_NOT_FOUND);
    D_TEST_CHECK(_suite,
                 d_event_table_unbind(&table, 0u) == D_EVENT_ERR_NOT_FOUND);
    D_TEST_CHECK(_suite,
                 dj_internal_etc_freed == 1);

    // clear_key: one word, each hook; clear: the rest, storage kept
    dj_internal_etc_freed = 0;
    D_TEST_CHECK(_suite,
                 d_event_table_clear_key(&table, 1u) == 2u);
    D_TEST_CHECK(_suite,
                 dj_internal_etc_freed == 2);
    D_TEST_CHECK(_suite,
                 d_event_table_clear_key(&table, 1u) == 0u);
    dj_internal_etc_freed = 0;
    d_event_table_clear(&table);
    D_TEST_CHECK(_suite,
                 dj_internal_etc_freed == 1);
    D_TEST_CHECK(_suite,
                 ( (d_event_table_count(&table) == 0u)  &&
                   (table.entries == entries)           &&
                   (table.capacity == 4u) ));
    D_TEST_CHECK(_suite,
                 d_event_table_bind(&table, 1u, d_internal_etc_step(), NULL,
                                    NULL) == D_EVENT_OK);
    d_event_table_dispose(&table);

    return;
}

/*
d_tests_etc_mask
  The mask.
  Tests the following:
  - enable and disable are three-way: OK when the state changed,
    D_EVENT_ERR_STATE when it was already so, D_EVENT_ERR_NOT_FOUND for an
    id that is none
  - is_enabled and contains answer for an id that is none as false; the
    enabled count follows the mask
*/
static
void
d_tests_etc_mask(
    struct dj_test_suite* _suite
)
{
    struct dj_event_entry entries[4];
    uint32_t              head[3];
    uint32_t              tail[3];
    struct dj_event_table table;
    dj_handler_id         id = 0u;

    (void)d_test_suite_test(_suite,
                            "the mask");
    (void)d_test_suite_describe(_suite,
                                "three-way: changed, already, not found");

    (void)d_event_table_init_fixed(&table, entries, 4u, head, tail, 3u);
    (void)d_event_table_bind(&table, 7u, d_internal_etc_step(), NULL, &id);

    D_TEST_CHECK(_suite,
                 d_event_table_enable(&table, id) == D_EVENT_ERR_STATE);
    D_TEST_CHECK(_suite,
                 d_event_table_disable(&table, id) == D_EVENT_OK);
    D_TEST_CHECK(_suite,
                 d_event_table_disable(&table, id) == D_EVENT_ERR_STATE);
    D_TEST_CHECK(_suite,
                 ( (!d_event_table_is_enabled(&table, id))  &&
                   (d_event_table_contains(&table, id))     &&
                   (d_event_table_enabled_count(&table) == 0u) ));
    D_TEST_CHECK(_suite,
                 d_event_table_enable(&table, id) == D_EVENT_OK);
    D_TEST_CHECK(_suite,
                 d_event_table_enabled_count(&table) == 1u);
    D_TEST_CHECK(_suite,
                 d_event_table_enable(&table, 99u) == D_EVENT_ERR_NOT_FOUND);
    D_TEST_CHECK(_suite,
                 d_event_table_disable(&table, 99u) == D_EVENT_ERR_NOT_FOUND);
    D_TEST_CHECK(_suite,
                 ( (!d_event_table_is_enabled(&table, 99u)) &&
                   (!d_event_table_contains(&table, 99u)) ));
    d_event_table_dispose(&table);

    return;
}

/*
d_tests_etc_access
  Access and walks.
  Tests the following:
  - first and next walk one key's word in bind order, skipping the other
    keys, and end in D_EVENT_INDEX_NONE; an empty word's first is NONE
  - at is null for an index out of range and for a free slot; find for an
    id that is none
  - count_for and has_entries_for answer for each key
  - for_each and for_each_key count the entries visited, the one they stop
    at included
*/
static
void
d_tests_etc_access(
    struct dj_test_suite* _suite
)
{
    struct dj_event_entry entries[4];
    uint32_t              head[3];
    uint32_t              tail[3];
    struct dj_event_table table;
    dj_handler_id         id[3] = { 0u, 0u, 0u };
    uint32_t              at    = 0u;

    (void)d_test_suite_test(_suite,
                            "access and walks");
    (void)d_test_suite_describe(_suite,
                                "by index; counts; walks that stop");

    (void)d_event_table_init_fixed(&table, entries, 4u, head, tail, 3u);
    (void)d_event_table_bind(&table, 5u, d_internal_etc_step(), NULL, &id[0]);
    (void)d_event_table_bind(&table, 8u, d_internal_etc_step(), NULL, &id[1]);
    (void)d_event_table_bind(&table, 5u, d_internal_etc_step(), NULL, &id[2]);

    // one word, in bind order
    at = d_event_table_first(&table, 5u);
    D_TEST_CHECK(_suite,
                 ( (d_event_table_at(&table, at) != NULL) &&
                   (d_event_table_at(&table, at)->id == id[0]) ));
    at = d_event_table_next(&table, 5u, at);
    D_TEST_CHECK(_suite,
                 ( (d_event_table_at(&table, at) != NULL) &&
                   (d_event_table_at(&table, at)->id == id[2]) ));
    D_TEST_CHECK(_suite,
                 d_event_table_next(&table, 5u, at) == D_EVENT_INDEX_NONE);
    D_TEST_CHECK(_suite,
                 d_event_table_first(&table, 6u) == D_EVENT_INDEX_NONE);

    // a slot never used, one beyond, and an id that is none
    D_TEST_CHECK(_suite,
                 d_event_table_at(&table, 3u) == NULL);
    D_TEST_CHECK(_suite,
                 d_event_table_at(&table, 4u) == NULL);
    D_TEST_CHECK(_suite,
                 d_event_table_at(&table, D_EVENT_INDEX_NONE) == NULL);
    D_TEST_CHECK(_suite,
                 d_event_table_find(&table, 99u) == NULL);
    D_TEST_CHECK(_suite,
                 ( (d_event_table_find(&table, id[1]) != NULL) &&
                   (d_event_table_find(&table, id[1])->key == 8u) ));

    // a slot freed
    at = d_event_table_first(&table, 8u);
    (void)d_event_table_unbind(&table, id[1]);
    D_TEST_CHECK(_suite,
                 d_event_table_at(&table, at) == NULL);

    // the counts
    D_TEST_CHECK(_suite,
                 ( (d_event_table_count_for(&table, 5u) == 2u)  &&
                   (d_event_table_count_for(&table, 8u) == 0u)  &&
                   (d_event_table_has_entries_for(&table, 5u))  &&
                   (!d_event_table_has_entries_for(&table, 8u)) ));

    // walks that stop count the entry they stop at
    dj_internal_etc_seen = 0u;
    D_TEST_CHECK(_suite,
                 d_event_table_for_each(&table, d_internal_etc_two, NULL)
                 == 2u);
    dj_internal_etc_seen = 0u;
    D_TEST_CHECK(_suite,
                 d_event_table_for_each_key(&table, 5u, d_internal_etc_two,
                                            NULL) == 2u);
    dj_internal_etc_seen = 0u;
    D_TEST_CHECK(_suite,
                 d_event_table_for_each_key(&table, 8u, d_internal_etc_two,
                                            NULL) == 0u);
    d_event_table_dispose(&table);

    return;
}

/*
d_tests_etc_walk
  The walk over a whole table.
  Tests the following:
  - in bind order whichever slots were freed, or with
    D_CFG_EVENT_TABLE_ORDERED_ITERATION 0 in the arena's
  - a visitor that unbinds an entry still to come and binds another, which
    takes its slot: neither is visited, and every other entry is, once
  - the next walk visits what the first one's visitor bound
*/
static
void
d_tests_etc_walk(
    struct dj_test_suite* _suite
)
{
    struct dj_event_entry       entries[5];
    uint32_t                    head[3];
    uint32_t                    tail[3];
    struct dj_event_table       table;
    struct dj_internal_etc_walk walk = { NULL, { 0u }, 0u, 0u, 0u };
    dj_handler_id               id[5] = { 0u };

    (void)d_test_suite_test(_suite,
                            "a walk's order");
    (void)d_test_suite_describe(_suite,
                                "slots reused; a visitor that edits");

    (void)d_event_table_init_fixed(&table, entries, 5u, head, tail, 3u);

    // four letters, the first of them unbound, and a fifth in its slot
    for (size_t i = 0u; i < 4u; ++i)
    {
        (void)d_event_table_bind(&table, (dj_event_key)(i + 1u),
                                 d_event_step_skip(), NULL, &id[i]);
    }

    (void)d_event_table_unbind(&table, id[0]);
    (void)d_event_table_bind(&table, 5u, d_event_step_skip(), NULL, &id[4]);
    D_TEST_CHECK(_suite,
                 ( (d_event_table_for_each(&table, d_internal_etc_record,
                                           &walk) == 4u) &&
                   (walk.count == 4u) ));
#if (D_INTERNAL_EVENT_TABLE_ORDERED_ITERATION == 1)
    D_TEST_CHECK(_suite,
                 ( (walk.ids[0] == id[1])  &&
                   (walk.ids[1] == id[2])  &&
                   (walk.ids[2] == id[3])  &&
                   (walk.ids[3] == id[4]) ));
#else
    D_TEST_CHECK(_suite,
                 ( (walk.ids[0] == id[4])  &&
                   (walk.ids[1] == id[1])  &&
                   (walk.ids[2] == id[2])  &&
                   (walk.ids[3] == id[3]) ));
#endif

    // the third letter goes at the first entry, and a new one takes its slot
    walk.table = &table;
    walk.count = 0u;
    walk.drop  = id[2];
    D_TEST_CHECK(_suite,
                 ( (d_event_table_for_each(&table, d_internal_etc_record,
                                           &walk) == 3u)  &&
                   (walk.count == 3u)                     &&
                   (walk.bound > id[4])                   &&
                   (d_event_table_count(&table) == 4u) ));

    // neither the letter that went nor the one that came
    for (size_t i = 0u; i < 3u; ++i)
    {
        D_TEST_CHECK(_suite,
                     ( (walk.ids[i] != id[2])       &&
                       (walk.ids[i] != walk.bound)  &&
                       (walk.ids[i] != walk.ids[(i + 1u) % 3u]) ));
    }

    // the next walk has the one that came
    walk.table = NULL;
    walk.count = 0u;
    D_TEST_CHECK(_suite,
                 d_event_table_for_each(&table, d_internal_etc_record, &walk)
                 == 4u);
    D_TEST_CHECK(_suite,
                 ( (walk.ids[0] == walk.bound)  ||
                   (walk.ids[1] == walk.bound)  ||
                   (walk.ids[2] == walk.bound)  ||
                   (walk.ids[3] == walk.bound) ));
    d_event_table_dispose(&table);

    return;
}

/*
d_tests_etc_merge
  Merge.
  Tests the following:
  - the other table's entries are appended with fresh ids, the mask with
    them, and the other table is left as it was
  - merged entries borrow their state: clearing the merged-into table runs
    no hook for them
  - an empty table merged in changes nothing; a merge past a fixed arena
    is D_EVENT_ERR_CAPACITY and says how far it got
*/
static
void
d_tests_etc_merge(
    struct dj_test_suite* _suite
)
{
#if (D_INTERNAL_EVENT_TABLE_MERGE == 1)
    struct dj_event_entry entries[3];
    uint32_t              head[3];
    uint32_t              tail[3];
    struct dj_event_entry other_entries[4];
    uint32_t              other_head[3];
    uint32_t              other_tail[3];
    struct dj_event_entry empty_entries[1];
    uint32_t              empty_head[1];
    uint32_t              empty_tail[1];
    struct dj_event_table table;
    struct dj_event_table other;
    struct dj_event_table empty;
    dj_handler_id         id     = 0u;
    size_t                merged = 99u;

    (void)d_test_suite_test(_suite,
                            "merge");
    (void)d_test_suite_describe(_suite,
                                "appended, borrowed, partial when full");

    (void)d_event_table_init_fixed(&table, entries, 3u, head, tail, 3u);
    (void)d_event_table_init_fixed(&other, other_entries, 4u, other_head,
                                   other_tail, 3u);
    (void)d_event_table_init_fixed(&empty, empty_entries, 1u, empty_head,
                                   empty_tail, 1u);
    (void)d_event_table_bind(&table, 1u, d_internal_etc_step(), NULL, NULL);
    (void)d_event_table_bind(&other, 1u, d_internal_etc_step(),
                             d_internal_etc_free, &id);
    (void)d_event_table_disable(&other, id);
    (void)d_event_table_bind(&other, 2u, d_internal_etc_step(),
                             d_internal_etc_free, NULL);

  #if D_TESTS_ETC_NULLS
    D_TEST_CHECK(_suite,
                 d_event_table_merge(NULL, &other, &merged) ==
                 D_EVENT_ERR_NULL);
    D_TEST_CHECK(_suite,
                 d_event_table_merge(&table, NULL, &merged) ==
                 D_EVENT_ERR_NULL);
  #endif
    D_TEST_CHECK(_suite,
                 ( (d_event_table_merge(&table, &empty, &merged) ==
                    D_EVENT_OK)    &&
                   (merged == 0u)  &&
                   (d_event_table_count(&table) == 1u) ));
    D_TEST_CHECK(_suite,
                 d_event_table_merge(&table, &other, &merged) == D_EVENT_OK);
    D_TEST_CHECK(_suite,
                 ( (merged == 2u)                               &&
                   (d_event_table_count(&table) == 3u)          &&
                   (d_event_table_count_for(&table, 1u) == 2u)  &&
                   (d_event_table_enabled_count(&table) == 2u) ));
    D_TEST_CHECK(_suite,
                 ( (d_event_table_count(&other) == 2u)   &&
                   (d_event_table_contains(&other, id))  &&
                   (!d_event_table_is_enabled(&other, id)) ));

    // borrowed: no hook runs for a merged entry
    dj_internal_etc_freed = 0;
    d_event_table_clear(&table);
    D_TEST_CHECK(_suite,
                 dj_internal_etc_freed == 0);

    // partial: as far as it got
    (void)d_event_table_bind(&table, 9u, d_internal_etc_step(), NULL, NULL);
    (void)d_event_table_bind(&table, 9u, d_internal_etc_step(), NULL, NULL);
    merged = 99u;
    D_TEST_CHECK(_suite,
                 d_event_table_merge(&table, &other, &merged) ==
                 D_EVENT_ERR_CAPACITY);
    D_TEST_CHECK(_suite,
                 ( (merged == 1u) &&
                   (d_event_table_count(&table) == 3u) ));

    dj_internal_etc_freed = 0;
    d_event_table_dispose(&other);
    D_TEST_CHECK(_suite,
                 dj_internal_etc_freed == 2);
    d_event_table_dispose(&table);
    d_event_table_dispose(&empty);
#else
    (void)d_test_suite_test(_suite,
                            "merge");
    (void)d_test_suite_skip(_suite,
                            "merge is not built (D_CFG_EVENT_TABLE_MERGE 0)");
#endif

    return;
}

/*
d_tests_etc_maintenance
  Statistics and maintenance.
  Tests the following:
  - a zeroed table's statistics are all zero, its load factor 0.0
  - the load factor is the live entries over the buckets
  - rehash and reserve are D_EVENT_ERR_STATE on a fixed table; rehash
    rounds up to a prime and keeps word order; reserve to less than the
    capacity is OK and changes nothing, refuses a null table, and refuses
    a capacity past the index range with D_EVENT_ERR_CAPACITY, before
    anything is allocated
  - the footprint counts owned storage only
*/
static
void
d_tests_etc_maintenance(
    struct dj_test_suite* _suite
)
{
    struct dj_event_entry entries[4];
    uint32_t              head[3];
    uint32_t              tail[3];
    struct dj_event_table fixed;
    struct dj_event_table zeroed;

    memset(&zeroed,
           0,
           sizeof(zeroed));
    (void)d_test_suite_test(_suite,
                            "statistics and maintenance");
    (void)d_test_suite_describe(_suite,
                                "zero, rehash, reserve, footprint");

#if (D_INTERNAL_EVENT_TABLE_STATS == 1)
    {
        const struct dj_event_table_stats stats =
            d_event_table_get_stats(&zeroed);

        D_TEST_CHECK(_suite,
                     ( (stats.total_buckets == 0u)             &&
                       (stats.used_buckets == 0u)              &&
                       (stats.total_entries == 0u)             &&
                       (stats.enabled_entries == 0u)           &&
                       (stats.key_count == 0u)                 &&
                       (stats.max_entries_per_key == 0u)       &&
                       (stats.average_entries_per_key == 0.0)  &&
                       (stats.load_factor == 0.0) ));
    }
#endif
    D_TEST_CHECK(_suite,
                 d_event_table_load_factor(&zeroed) == 0.0);
    D_TEST_CHECK(_suite,
                 d_event_table_footprint(&zeroed) ==
                 sizeof(struct dj_event_table));

    (void)d_event_table_init_fixed(&fixed, entries, 4u, head, tail, 3u);
    (void)d_event_table_bind(&fixed, 1u, d_internal_etc_step(), NULL, NULL);
    (void)d_event_table_bind(&fixed, 2u, d_internal_etc_step(), NULL, NULL);
    (void)d_event_table_bind(&fixed, 3u, d_internal_etc_step(), NULL, NULL);
    D_TEST_CHECK(_suite,
                 d_event_table_load_factor(&fixed) == 1.0);
    D_TEST_CHECK(_suite,
                 d_event_table_footprint(&fixed) ==
                 sizeof(struct dj_event_table));

#if (D_INTERNAL_EVENT_TABLE_ALLOC == 1)
    {
        struct dj_event_table table;
        dj_handler_id         id[3] = { 0u, 0u, 0u };
        uint32_t              at    = 0u;

        D_TEST_CHECK(_suite,
                     d_event_table_rehash(&fixed, 7u) == D_EVENT_ERR_STATE);
        D_TEST_CHECK(_suite,
                     d_event_table_reserve(&fixed, 9u) == D_EVENT_ERR_STATE);
  #if D_TESTS_ETC_NULLS
        D_TEST_CHECK(_suite,
                     d_event_table_reserve(NULL, 9u) == D_EVENT_ERR_NULL);
  #endif

        (void)d_event_table_init(&table, 4u, 3u);
        (void)d_event_table_bind(&table, 4u, d_internal_etc_step(), NULL,
                                 &id[0]);
        (void)d_event_table_bind(&table, 7u, d_internal_etc_step(), NULL,
                                 &id[1]);
        (void)d_event_table_bind(&table, 4u, d_internal_etc_step(), NULL,
                                 &id[2]);

        // rehash: a prime, the word's order kept
        D_TEST_CHECK(_suite,
                     d_event_table_rehash(&table, 20u) == D_EVENT_OK);
        D_TEST_CHECK(_suite,
                     table.bucket_count == 23u);
        at = d_event_table_first(&table, 4u);
        D_TEST_CHECK(_suite,
                     ( (d_event_table_at(&table, at) != NULL)       &&
                       (d_event_table_at(&table, at)->id == id[0])  &&
                       (d_event_table_at(&table,
                                         d_event_table_next(&table, 4u, at))
                        != NULL)                                    &&
                       (d_event_table_at(&table,
                                         d_event_table_next(&table, 4u, at))
                        ->id == id[2]) ));

        // reserve: less is nothing; more grows, keeping the entries; past
        // the index range is refused, and nothing changes
        D_TEST_CHECK(_suite,
                     ( (d_event_table_reserve(&table, 1u) == D_EVENT_OK) &&
                       (table.capacity == 4u) ));
        D_TEST_CHECK(_suite,
                     ( (d_event_table_reserve(&table, 16u) == D_EVENT_OK)  &&
                       (table.capacity >= 16u)                             &&
                       (d_event_table_count(&table) == 3u) ));
  #if (SIZE_MAX > 0xFFFFFFFFu)
        D_TEST_CHECK(_suite,
                     d_event_table_reserve(&table,
                                           (size_t)D_EVENT_INDEX_NONE + 1u)
                     == D_EVENT_ERR_CAPACITY);
        D_TEST_CHECK(_suite,
                     ( (table.capacity >= 16u) &&
                       (d_event_table_count(&table) == 3u) ));
  #endif

        // owned storage counts
        D_TEST_CHECK(_suite,
                     d_event_table_footprint(&table) ==
                     ( sizeof(struct dj_event_table) +
                       (table.capacity * sizeof(struct dj_event_entry)) +
                       (2u * table.bucket_count * sizeof(uint32_t)) ));
        d_event_table_dispose(&table);
    }
#endif

    d_event_table_dispose(&fixed);

    return;
}

#endif  // RE_STD_HAS_INT64

/*
d_tests_event_table_contracts
  The section: event's module, the table's block, each part of the header a
test.
*/
void
d_tests_event_table_contracts(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "event");
    (void)d_test_suite_block(_suite,
                             "the table's contracts");

#if RE_STD_HAS_INT64
    d_tests_etc_init(_suite);
    d_tests_etc_bind(_suite);
    d_tests_etc_mask(_suite);
    d_tests_etc_access(_suite);
    d_tests_etc_walk(_suite);
    d_tests_etc_merge(_suite);
    d_tests_etc_maintenance(_suite);
#endif

    return;
}
