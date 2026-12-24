/*******************************************************************************
* djinterp [event]                              event_registry_contracts_tests.c
*
*   The event registry's contracts, in DTest's C face.
* event_registry_common.h: the fixed and allocating initializers and their
* refusals, a zero bucket count among them; the table's accessors; bind,
* unbind and merge, refusing a null registry; dispatch, which invokes the
* enabled letters in word order, skips the masked ones, stops at the first
* consume and passes the payload untouched, and its occurrence spelling;
* run over a trace in place, an empty one among them; and staging: a
* snapshot of the enabled letters into the caller's steps, refused for
* missing storage, truncated with D_EVENT_ERR_CAPACITY, blind to later
* binds, an allocating snapshot that owns only what it holds, dispose safe
* twice, a word run once and driven over a trace as run is.
*   Each check holds a function to its header's words, so a change that
* breaks a promise fails here by the promise's name.
*
*
* requires:  C17
* path:      /tests/djinterp/c/event/event_registry_contracts_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./event_registry_contracts_tests.h"  // corresponding header

// std
#include <string.h>  // memset
// djinterp
#include "../../../../inc/djinterp/c/event/event_registry_common.h"  // tested

#if RE_STD_HAS_INT64


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// D_TESTS_ERC_NULLS
//   macro: whether null arguments may be passed: not where they assert.
#define D_TESTS_ERC_NULLS  (D_INTERNAL_EVENT_STRICT_ARGS != 1)

// dj_tests_erc_log
//   struct: what the suite's handlers did: the order they ran in, by their
// state's number, and the payload each saw.
struct dj_tests_erc_log
{
    int   order[16];
    void* payload[16];
    int   count;
};

static struct dj_tests_erc_log dj_internal_erc_log;

// dj_internal_erc_names
//   variable: the handlers' states: each its number.
static int dj_internal_erc_names[6] = { 1, 2, 3, 4, 5, 6 };

/**
 * @brief A handler that notes itself and passes.
 *
 * @param[in,out] _payload  the payload, noted.
 * @param[in]     _state    the handler's number.
 * @return pass.
 */
static
int32_t
d_internal_erc_pass(
    void* _payload,
    void* _state
)
{
    if (dj_internal_erc_log.count < 16)
    {
        dj_internal_erc_log.order[dj_internal_erc_log.count]   =
            *(const int*)_state;
        dj_internal_erc_log.payload[dj_internal_erc_log.count] = _payload;
        ++dj_internal_erc_log.count;
    }

    // a payload of an int is counted up, so a run in place shows
    if (_payload != NULL)
    {
        ++*(int*)_payload;
    }

    return (int32_t)D_VERDICT_PASS;
}

/**
 * @brief A handler that notes itself and consumes.
 *
 * @param[in,out] _payload  the payload, noted.
 * @param[in]     _state    the handler's number.
 * @return consume.
 */
static
int32_t
d_internal_erc_consume(
    void* _payload,
    void* _state
)
{
    (void)d_internal_erc_pass(_payload,
                              _state);

    return (int32_t)D_VERDICT_CONSUME;
}

/**
 * @brief A step of the suite's: passing or consuming, numbered.
 *
 * @param[in] _consume  non-zero for one that consumes.
 * @param[in] _number   its number, 1 to 6.
 * @return the step.
 */
static
struct dj_event_step
d_internal_erc_step(
    int _consume,
    int _number
)
{
    return d_event_step_make((_consume != 0) ? d_internal_erc_consume
                                             : d_internal_erc_pass,
                             &dj_internal_erc_names[_number - 1]);
}

/**
 * @brief Clears the log.
 */
static
void
d_internal_erc_clear(void)
{
    memset(&dj_internal_erc_log,
           0,
           sizeof(dj_internal_erc_log));

    return;
}


//==============================================================================
// 2.  THE TESTS
//==============================================================================

/*
d_tests_erc_init
  Creation, and the table.
  Tests the following:
  - init_fixed refuses a null registry, and storage as the table's does: a
    zero bucket count among it
  - init refuses a null registry, and takes the defaults for zeroes
  - the table accessors give the registry's table, and null for null
  - bind and unbind refuse a null registry; unbind an id that is none is
    D_EVENT_ERR_NOT_FOUND
*/
static
void
d_tests_erc_init(
    struct dj_test_suite* _suite
)
{
    struct dj_event_entry    entries[4];
    uint32_t                 head[3];
    uint32_t                 tail[3];
    struct dj_event_registry registry;

    (void)d_test_suite_test(_suite,
                            "creation and binding");
    (void)d_test_suite_describe(_suite,
                                "refusals; the table; bind and unbind");

#if D_TESTS_ERC_NULLS
    D_TEST_CHECK(_suite,
                 d_event_registry_init_fixed(NULL, entries, 4u, head, tail,
                                             3u) == D_EVENT_ERR_NULL);
    D_TEST_CHECK(_suite,
                 d_event_registry_init_fixed(&registry, entries, 4u, head,
                                             tail, 0u) == D_EVENT_ERR_NULL);
    D_TEST_CHECK(_suite,
                 d_event_registry_init(NULL, 0u, 0u) == D_EVENT_ERR_NULL);
    D_TEST_CHECK(_suite,
                 d_event_registry_bind(NULL, 1u, d_event_step_skip(), NULL,
                                       NULL) == D_EVENT_ERR_NULL);
    D_TEST_CHECK(_suite,
                 d_event_registry_unbind(NULL, 1u) == D_EVENT_ERR_NULL);
#endif
    D_TEST_CHECK(_suite,
                 d_event_registry_table(NULL) == NULL);
    D_TEST_CHECK(_suite,
                 d_event_registry_table_const(NULL) == NULL);

    D_TEST_CHECK(_suite,
                 d_event_registry_init_fixed(&registry, entries, 4u, head,
                                             tail, 3u) == D_EVENT_OK);
    D_TEST_CHECK(_suite,
                 ( (d_event_registry_table(&registry) == &registry.table) &&
                   (d_event_registry_table_const(&registry) ==
                    &registry.table) ));
    D_TEST_CHECK(_suite,
                 d_event_registry_bind(&registry, 1u, d_event_step_skip(),
                                       NULL, NULL) == D_EVENT_OK);
    D_TEST_CHECK(_suite,
                 d_event_registry_unbind(&registry, 99u) ==
                 D_EVENT_ERR_NOT_FOUND);
    d_event_registry_dispose(&registry);

#if (D_INTERNAL_EVENT_TABLE_ALLOC == 1)
    D_TEST_CHECK(_suite,
                 d_event_registry_init(&registry, 0u, 0u) == D_EVENT_OK);
    D_TEST_CHECK(_suite,
                 ( (registry.table.capacity ==
                    D_EVENT_TABLE_DEFAULT_CAPACITY) &&
                   (registry.table.bucket_count ==
                    d_event_next_prime(D_EVENT_TABLE_DEFAULT_BUCKETS)) ));
    d_event_registry_dispose(&registry);
#endif

    return;
}

/*
d_tests_erc_dispatch
  Dispatch, the inner fold.
  Tests the following:
  - an empty word: no handler invoked, pass, which is not an error
  - the enabled letters in word order, the masked ones skipped
  - the first consume cuts off the rest, and is the verdict
  - the payload is passed untouched, and may be null
  - the occurrence spelling is the same dispatch
*/
static
void
d_tests_erc_dispatch(
    struct dj_test_suite* _suite
)
{
    struct dj_event_entry      entries[8];
    uint32_t                   head[3];
    uint32_t                   tail[3];
    struct dj_event_registry   registry;
    struct dj_dispatch_result  result;
    struct dj_event_occurrence occurrence;
    dj_handler_id              masked = 0u;
    int                        payload = 0;

    (void)d_test_suite_test(_suite,
                            "dispatch");
    (void)d_test_suite_describe(_suite,
                                "word order, the mask, the first consume");

    (void)d_event_registry_init_fixed(&registry, entries, 8u, head, tail, 3u);

    // an empty word
    d_internal_erc_clear();
    result = d_event_registry_dispatch(&registry, 7u, &payload);
    D_TEST_CHECK(_suite,
                 ( (result.invoked == 0u)                       &&
                   (result.outcome == (int32_t)D_VERDICT_PASS)  &&
                   (!d_dispatch_result_consumed(&result))       &&
                   (dj_internal_erc_log.count == 0) ));

    // 1, 2 (masked), 3, 4 (consumes), 5
    (void)d_event_registry_bind(&registry, 7u, d_internal_erc_step(0, 1),
                                NULL, NULL);
    (void)d_event_registry_bind(&registry, 7u, d_internal_erc_step(0, 2),
                                NULL, &masked);
    (void)d_event_registry_bind(&registry, 8u, d_internal_erc_step(0, 6),
                                NULL, NULL);
    (void)d_event_registry_bind(&registry, 7u, d_internal_erc_step(0, 3),
                                NULL, NULL);
    (void)d_event_registry_bind(&registry, 7u, d_internal_erc_step(1, 4),
                                NULL, NULL);
    (void)d_event_registry_bind(&registry, 7u, d_internal_erc_step(0, 5),
                                NULL, NULL);
    (void)d_event_table_disable(d_event_registry_table(&registry), masked);

    d_internal_erc_clear();
    result = d_event_registry_dispatch(&registry, 7u, &payload);
    D_TEST_CHECK(_suite,
                 ( (result.invoked == 3u)                          &&
                   (result.outcome == (int32_t)D_VERDICT_CONSUME)  &&
                   (d_dispatch_result_consumed(&result)) ));
    D_TEST_CHECK(_suite,
                 ( (dj_internal_erc_log.count == 3)     &&
                   (dj_internal_erc_log.order[0] == 1)  &&
                   (dj_internal_erc_log.order[1] == 3)  &&
                   (dj_internal_erc_log.order[2] == 4) ));
    D_TEST_CHECK(_suite,
                 ( (dj_internal_erc_log.payload[0] == &payload) &&
                   (dj_internal_erc_log.payload[2] == &payload) ));

    // a null payload, an event of arity 0
    d_internal_erc_clear();
    result = d_event_registry_dispatch(&registry, 8u, NULL);
    D_TEST_CHECK(_suite,
                 ( (result.invoked == 1u)                     &&
                   (dj_internal_erc_log.payload[0] == NULL) ));

    // the occurrence spelling
    occurrence = d_event_occurrence_make(7u,
                                         d_event_payload_make(&payload,
                                                              sizeof(payload),
                                                              1u));
    d_internal_erc_clear();
    result = d_event_registry_dispatch_occurrence(&registry, &occurrence);
    D_TEST_CHECK(_suite,
                 ( (result.invoked == 3u)                          &&
                   (result.outcome == (int32_t)D_VERDICT_CONSUME)  &&
                   (dj_internal_erc_log.payload[0] == &payload) ));
    d_event_registry_dispose(&registry);

    return;
}

/*
d_tests_erc_run
  Run, the outer fold.
  Tests the following:
  - each block is dispatched in place, at the stride, and the result counts
    the occurrences, the handlers invoked and the consumes
  - an empty trace runs nothing
*/
static
void
d_tests_erc_run(
    struct dj_test_suite* _suite
)
{
#if (D_INTERNAL_EVENT_REGISTRY_RUN == 1)
    struct dj_event_entry    entries[4];
    uint32_t                 head[3];
    uint32_t                 tail[3];
    struct dj_event_registry registry;
    struct dj_run_result     result;
    int                      trace[6] = { 0, 100, 0, 100, 0, 100 };

    (void)d_test_suite_test(_suite,
                            "run");
    (void)d_test_suite_describe(_suite,
                                "in place, at a stride; an empty trace");

    (void)d_event_registry_init_fixed(&registry, entries, 4u, head, tail, 3u);
    (void)d_event_registry_bind(&registry, 2u, d_internal_erc_step(0, 1),
                                NULL, NULL);
    (void)d_event_registry_bind(&registry, 2u, d_internal_erc_step(1, 2),
                                NULL, NULL);

    // three occurrences, every other int
    d_internal_erc_clear();
    result = d_event_registry_run(&registry, 2u, trace, 2u * sizeof(int), 3u);
    D_TEST_CHECK(_suite,
                 ( (result.occurrences == 3u)       &&
                   (result.handlers_invoked == 6u)  &&
                   (result.consumed_count == 3u) ));
    D_TEST_CHECK(_suite,
                 ( (trace[0] == 2)    &&
                   (trace[2] == 2)    &&
                   (trace[4] == 2)    &&
                   (trace[1] == 100)  &&
                   (trace[3] == 100)  &&
                   (trace[5] == 100) ));

    // an empty trace
    d_internal_erc_clear();
    result = d_event_registry_run(&registry, 2u, trace, sizeof(int), 0u);
    D_TEST_CHECK(_suite,
                 ( (result.occurrences == 0u)       &&
                   (result.handlers_invoked == 0u)  &&
                   (dj_internal_erc_log.count == 0) ));
    d_event_registry_dispose(&registry);
#else
    (void)d_test_suite_test(_suite,
                            "run");
    (void)d_test_suite_skip(_suite,
                            "run is not built (D_CFG_EVENT_REGISTRY_RUN 0)");
#endif

    return;
}

/*
d_tests_erc_staging
  Staging, the fused word.
  Tests the following:
  - compile_into refuses a null registry or word, and steps missing where
    there is room; with no room, an empty word compiles
  - the snapshot is the enabled letters in word order; a word longer than
    the room is D_EVENT_ERR_CAPACITY, holding the prefix that fitted
  - later binds and masks are invisible to it
  - compile allocates exactly the snapshot, owns it, and owns nothing for
    an empty word; dispose is safe on a zeroed word and twice
  - word_size is 0 for null; run_one stops at the first consume, and its
    count out may be null
  - drive over a trace gives run's occurrences and consumes, for a
    registry held fixed; a null word drives nothing
*/
static
void
d_tests_erc_staging(
    struct dj_test_suite* _suite
)
{
#if (D_INTERNAL_EVENT_REGISTRY_STAGING == 1)
    struct dj_event_entry    entries[8];
    uint32_t                 head[3];
    uint32_t                 tail[3];
    struct dj_event_registry registry;
    struct dj_event_step     steps[8];
    struct dj_event_word     word;
    struct dj_event_word     zeroed;
    dj_handler_id            masked  = 0u;
    size_t                   invoked = 99u;
    int                      payload = 0;
    int                      trace[4] = { 0, 0, 0, 0 };

    memset(&zeroed,
           0,
           sizeof(zeroed));
    (void)d_test_suite_test(_suite,
                            "staging");
    (void)d_test_suite_describe(_suite,
                                "a snapshot, truncated, owned, driven");

    (void)d_event_registry_init_fixed(&registry, entries, 8u, head, tail, 3u);

  #if D_TESTS_ERC_NULLS
    D_TEST_CHECK(_suite,
                 d_event_registry_compile_into(NULL, 3u, steps, 4u, &word)
                 == D_EVENT_ERR_NULL);
    D_TEST_CHECK(_suite,
                 d_event_registry_compile_into(&registry, 3u, steps, 4u,
                                               NULL) == D_EVENT_ERR_NULL);
    D_TEST_CHECK(_suite,
                 d_event_registry_compile_into(&registry, 3u, NULL, 4u,
                                               &word) == D_EVENT_ERR_NULL);
  #endif
    D_TEST_CHECK(_suite,
                 ( (d_event_registry_compile_into(&registry, 3u, NULL, 0u,
                                                  &word) == D_EVENT_OK) &&
                   (d_event_word_size(&word) == 0u) ));

    // 1, 2 (masked), 3 (consumes), 4
    (void)d_event_registry_bind(&registry, 3u, d_internal_erc_step(0, 1),
                                NULL, NULL);
    (void)d_event_registry_bind(&registry, 3u, d_internal_erc_step(0, 2),
                                NULL, &masked);
    (void)d_event_registry_bind(&registry, 3u, d_internal_erc_step(1, 3),
                                NULL, NULL);
    (void)d_event_registry_bind(&registry, 3u, d_internal_erc_step(0, 4),
                                NULL, NULL);
    (void)d_event_table_disable(d_event_registry_table(&registry), masked);

    // the enabled letters; and truncated, the prefix
    D_TEST_CHECK(_suite,
                 d_event_registry_compile_into(&registry, 3u, steps, 4u,
                                               &word) == D_EVENT_OK);
    D_TEST_CHECK(_suite,
                 ( (d_event_word_size(&word) == 3u)               &&
                   (steps[0].state == &dj_internal_erc_names[0])  &&
                   (steps[1].state == &dj_internal_erc_names[2])  &&
                   (steps[2].state == &dj_internal_erc_names[3]) ));
    D_TEST_CHECK(_suite,
                 d_event_registry_compile_into(&registry, 3u, steps, 2u,
                                               &word) ==
                 D_EVENT_ERR_CAPACITY);
    D_TEST_CHECK(_suite,
                 ( (d_event_word_size(&word) == 2u)               &&
                   (steps[0].state == &dj_internal_erc_names[0])  &&
                   (steps[1].state == &dj_internal_erc_names[2]) ));
    D_TEST_CHECK(_suite,
                 d_event_word_size(NULL) == 0u);

    // blind to what comes after
    (void)d_event_registry_compile_into(&registry, 3u, steps, 4u, &word);
    (void)d_event_table_enable(d_event_registry_table(&registry), masked);
    (void)d_event_registry_bind(&registry, 3u, d_internal_erc_step(0, 5),
                                NULL, NULL);
    D_TEST_CHECK(_suite,
                 d_event_word_size(&word) == 3u);

    // run once: to the first consume; the count may be unwanted
    d_internal_erc_clear();
    D_TEST_CHECK(_suite,
                 ( (d_event_word_run_one(&word, &payload, &invoked) ==
                    (int32_t)D_VERDICT_CONSUME)         &&
                   (invoked == 2u)                      &&
                   (dj_internal_erc_log.order[0] == 1)  &&
                   (dj_internal_erc_log.order[1] == 3) ));
    D_TEST_CHECK(_suite,
                 d_event_word_run_one(&word, &payload, NULL) ==
                 (int32_t)D_VERDICT_CONSUME);

    // the allocating snapshot
  #if (D_INTERNAL_EVENT_REGISTRY_STAGING_ALLOC == 1)
    {
        struct dj_event_word owned;
        struct dj_event_word none;

        D_TEST_CHECK(_suite,
                     d_event_registry_compile(&registry, 3u, &owned) ==
                     D_EVENT_OK);
        D_TEST_CHECK(_suite,
                     ( (d_event_word_size(&owned) == 5u)                &&
                       ((owned.flags & D_EVENT_WORD_FLAG_OWNS_STORAGE)
                        != 0u) ));
        D_TEST_CHECK(_suite,
                     d_event_registry_compile(&registry, 9u, &none) ==
                     D_EVENT_OK);
        D_TEST_CHECK(_suite,
                     ( (d_event_word_size(&none) == 0u)                 &&
                       ((none.flags & D_EVENT_WORD_FLAG_OWNS_STORAGE)
                        == 0u) ));
    #if D_TESTS_ERC_NULLS
        D_TEST_CHECK(_suite,
                     d_event_registry_compile(NULL, 3u, &none) ==
                     D_EVENT_ERR_NULL);
    #endif
        d_event_word_dispose(&owned);
        d_event_word_dispose(&owned);
        d_event_word_dispose(&none);
    }
  #endif
    d_event_word_dispose(&zeroed);
    d_event_word_dispose(&zeroed);

    // driven as run is, the registry held fixed
  #if (D_INTERNAL_EVENT_REGISTRY_RUN == 1)
    {
        struct dj_drive_result driven;
        struct dj_run_result   ran;

        D_TEST_CHECK(_suite,
                     ( (d_event_registry_compile_into(&registry, 3u, steps, 8u,
                                                      &word) == D_EVENT_OK) &&
                       (d_event_word_size(&word) == 5u) ));
        d_internal_erc_clear();
        driven = d_event_word_drive(&word, trace, sizeof(int), 4u);
        ran    = d_event_registry_run(&registry, 3u, trace, sizeof(int), 4u);
        D_TEST_CHECK(_suite,
                     ( (driven.occurrences == ran.occurrences)        &&
                       (driven.consumed_count == ran.consumed_count)  &&
                       (driven.occurrences == 4u)                     &&
                       (driven.consumed_count == 4u) ));
        D_TEST_CHECK(_suite,
                     ( (trace[0] == 6) &&
                       (trace[3] == 6) ));
    }
  #endif
    {
        const struct dj_drive_result nothing =
            d_event_word_drive(NULL, trace, sizeof(int), 4u);

        D_TEST_CHECK(_suite,
                     ( (nothing.occurrences == 0u) &&
                       (nothing.consumed_count == 0u) ));
    }
    d_event_registry_dispose(&registry);
#else
    (void)d_test_suite_test(_suite,
                            "staging");
    (void)d_test_suite_skip(_suite,
                            "staging is not built");
#endif

    return;
}

/*
d_tests_erc_merge
  Merge.
  Tests the following:
  - a null argument is D_EVENT_ERR_NULL
  - the empty registry is the identity, either side
  - merged letters follow this registry's own in its words
*/
static
void
d_tests_erc_merge(
    struct dj_test_suite* _suite
)
{
#if (D_INTERNAL_EVENT_REGISTRY_MERGE == 1)
    struct dj_event_entry    entries[4];
    uint32_t                 head[3];
    uint32_t                 tail[3];
    struct dj_event_entry    other_entries[4];
    uint32_t                 other_head[3];
    uint32_t                 other_tail[3];
    struct dj_event_registry registry;
    struct dj_event_registry other;
    size_t                   merged = 99u;

    (void)d_test_suite_test(_suite,
                            "merge");
    (void)d_test_suite_describe(_suite,
                                "the empty registry its identity");

    (void)d_event_registry_init_fixed(&registry, entries, 4u, head, tail, 3u);
    (void)d_event_registry_init_fixed(&other, other_entries, 4u, other_head,
                                      other_tail, 3u);
  #if D_TESTS_ERC_NULLS
    D_TEST_CHECK(_suite,
                 d_event_registry_merge(NULL, &other, &merged) ==
                 D_EVENT_ERR_NULL);
    D_TEST_CHECK(_suite,
                 d_event_registry_merge(&registry, NULL, &merged) ==
                 D_EVENT_ERR_NULL);
  #endif

    // empty into empty, then one side empty
    D_TEST_CHECK(_suite,
                 ( (d_event_registry_merge(&registry, &other, &merged) ==
                    D_EVENT_OK)                                          &&
                   (merged == 0u) ));
    (void)d_event_registry_bind(&registry, 4u, d_internal_erc_step(0, 1),
                                NULL, NULL);
    D_TEST_CHECK(_suite,
                 ( (d_event_registry_merge(&registry, &other, &merged) ==
                    D_EVENT_OK)    &&
                   (merged == 0u)  &&
                   (d_event_table_count(&registry.table) == 1u) ));
    (void)d_event_registry_bind(&other, 4u, d_internal_erc_step(0, 2),
                                NULL, NULL);
    D_TEST_CHECK(_suite,
                 ( (d_event_registry_merge(&registry, &other, &merged) ==
                    D_EVENT_OK)                                          &&
                   (merged == 1u) ));

    // this registry's letters first
    d_internal_erc_clear();
    (void)d_event_registry_dispatch(&registry, 4u, NULL);
    D_TEST_CHECK(_suite,
                 ( (dj_internal_erc_log.count == 2)     &&
                   (dj_internal_erc_log.order[0] == 1)  &&
                   (dj_internal_erc_log.order[1] == 2) ));
    d_event_registry_dispose(&registry);
    d_event_registry_dispose(&other);
#else
    (void)d_test_suite_test(_suite,
                            "merge");
    (void)d_test_suite_skip(_suite,
                            "merge is not built");
#endif

    return;
}

#endif  // RE_STD_HAS_INT64

/*
d_tests_event_registry_contracts
  The section: event's module, the registry's block, each part of the header
a test.
*/
void
d_tests_event_registry_contracts(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "event");
    (void)d_test_suite_block(_suite,
                             "the registry's contracts");

#if RE_STD_HAS_INT64
    d_tests_erc_init(_suite);
    d_tests_erc_dispatch(_suite);
    d_tests_erc_run(_suite);
    d_tests_erc_staging(_suite);
    d_tests_erc_merge(_suite);
#endif

    return;
}
