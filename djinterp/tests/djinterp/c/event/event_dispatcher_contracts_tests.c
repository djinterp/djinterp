/*******************************************************************************
* djinterp [event]                            event_dispatcher_contracts_tests.c
*
*   The event dispatcher's contracts, in DTest's C face:
* event_dispatcher_common.h's functions, each held to its header's words.
* The queue: its fixed and allocating initializers, enqueue and its refusals,
* the payload copied by value and viewed through its slot, the arena as a
* ring, processing a prefix, and what a handler may do to the queue in
* flight - enqueue, which waits for a later call, process, which is refused,
* clear, which keeps the occurrence in flight, and dispose, which is refused.
* The dispatcher: its initializers and the failures that leave nothing half
* made, subscription and the three-way mask, immediate and deferred delivery,
* the trace, staging, merge, and the queries.
*   Each check holds a function to its header's words, so a change that
* breaks a promise fails here by the promise's name.
*
*
* requires:  C17
* path:      /tests/djinterp/c/event/event_dispatcher_contracts_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./event_dispatcher_contracts_tests.h"  // corresponding header

// std
#include <string.h>  // memset, strcmp
// djinterp
#include "../../../../inc/djinterp/c/event/event_dispatcher_common.h"  // facade
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // SIZE_MAX


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// D_TESTS_DISP_KEY_A
//   constant: the first event's key.
#define D_TESTS_DISP_KEY_A  ((dj_event_key)11u)

// D_TESTS_DISP_KEY_B
//   constant: the second event's key.
#define D_TESTS_DISP_KEY_B  ((dj_event_key)12u)

// dj_tests_disp_action
//   enum: what a probe does besides logging, when it runs.
enum dj_tests_disp_action
{
    D_TESTS_DISP_LOG_ONLY = 0,  // log, and pass
    D_TESTS_DISP_CONSUME,       // log, and consume
    D_TESTS_DISP_ENQUEUE,       // log, and queue an occurrence of KEY_B
    D_TESTS_DISP_PROCESS,       // log, and process the queue it runs from
    D_TESTS_DISP_CLEAR,         // log, and clear the queue it runs from
    D_TESTS_DISP_DISPOSE        // log, and dispose of the queue it runs from
};

// dj_tests_disp_log
//   struct: what the probes have seen, as text: each probe's tag, then the
// last digit of its int payload, or '-' for none.
struct dj_tests_disp_log
{
    char   text[64];
    size_t length;
};

// dj_tests_disp_probe
//   struct: a handler's state.
struct dj_tests_disp_probe
{
    struct dj_tests_disp_log*   log;         // where it writes
    char                        tag;         // what it writes first
    enum dj_tests_disp_action   action;      // what else it does
    struct dj_event_dispatcher* dispatcher;  // the one it acts on
    size_t                      nested;      // a nested process's answer
    int                         status;      // a nested call's status
};

// dj_tests_disp_fixture
//   struct: a dispatcher over its own storage: 8 entries in 4 buckets, and a
// queue of 4 slots over 128 bytes.
struct dj_tests_disp_fixture
{
    struct dj_event_entry      entries[8];
    uint32_t                   head[4];
    uint32_t                   tail[4];
#if (D_INTERNAL_EVENT_QUEUE == 1)
    struct dj_event_slot       slots[4];
    uint64_t                   bytes[16];
#endif
    struct dj_event_dispatcher dispatcher;
};

/**
 * @brief Appends a character to a log, while there is room.
 *
 * @param[in,out] _log  the log.
 * @param[in]     _c    the character.
 */
static
void
d_internal_disp_log(
    struct dj_tests_disp_log* _log,
    char                      _c
)
{
    // keep one byte for the terminator
    if (_log->length + 1u < sizeof(_log->text))
    {
        _log->text[_log->length++] = _c;
        _log->text[_log->length]   = '\0';
    }

    return;
}

/**
 * @brief Whether a log reads as given.
 *
 * @param[in] _log   the log.
 * @param[in] _text  the text expected.
 * @return true when they match.
 */
static
bool
d_internal_disp_reads(
    const struct dj_tests_disp_log* _log,
    const char*                     _text
)
{
    return (strcmp(_log->text,
                   _text) == 0);
}

/**
 * @brief Empties a log.
 *
 * @param[out] _log  the log.
 */
static
void
d_internal_disp_reset(
    struct dj_tests_disp_log* _log
)
{
    memset(_log,
           0,
           sizeof(*_log));

    return;
}

/**
 * @brief The probes' step: logs the tag and the payload, then does its
 *        action.
 *
 * @param[in,out] _payload  an int, or null for an empty payload.
 * @param[in]     _state    the probe.
 * @return consume for a consuming probe; pass otherwise.
 */
static
int32_t
d_internal_disp_step(
    void* _payload,
    void* _state
)
{
    struct dj_tests_disp_probe* const probe = _state;
    const int* const                  value = _payload;

    d_internal_disp_log(probe->log,
                        probe->tag);
    d_internal_disp_log(probe->log,
                        (value != NULL)
                            ? (char)('0' + (((*value % 10) + 10) % 10))
                            : '-');

    switch (probe->action)
    {
        case D_TESTS_DISP_CONSUME:
            return (int32_t)D_VERDICT_CONSUME;

#if (D_INTERNAL_EVENT_QUEUE == 1)
        case D_TESTS_DISP_ENQUEUE:
            probe->status = d_event_dispatcher_queue(
                                probe->dispatcher,
                                D_TESTS_DISP_KEY_B,
                                d_event_payload_make(NULL,
                                                     0u,
                                                     0u));
            break;

        case D_TESTS_DISP_PROCESS:
            probe->nested = d_event_dispatcher_process_all(probe->dispatcher,
                                                           NULL);
            break;

        case D_TESTS_DISP_CLEAR:
            d_event_queue_clear(&probe->dispatcher->queue);
            break;

        case D_TESTS_DISP_DISPOSE:
            d_event_queue_dispose(&probe->dispatcher->queue);
            break;
#endif  // D_INTERNAL_EVENT_QUEUE

        default:
            break;
    }

    return (int32_t)D_VERDICT_PASS;
}

/**
 * @brief Makes a probe.
 *
 * @param[out] _probe       the probe.
 * @param[in]  _log         where it writes.
 * @param[in]  _tag         what it writes first.
 * @param[in]  _action      what else it does.
 * @param[in]  _dispatcher  the dispatcher it acts on.
 */
static
void
d_internal_disp_probe(
    struct dj_tests_disp_probe* _probe,
    struct dj_tests_disp_log*   _log,
    char                        _tag,
    enum dj_tests_disp_action   _action,
    struct dj_event_dispatcher* _dispatcher
)
{
    memset(_probe,
           0,
           sizeof(*_probe));
    _probe->log        = _log;
    _probe->tag        = _tag;
    _probe->action     = _action;
    _probe->dispatcher = _dispatcher;

    return;
}

/**
 * @brief Binds a probe for a key.
 *
 * @param[in,out] _dispatcher  the dispatcher.
 * @param[in]     _key         the key.
 * @param[in]     _probe       the probe, borrowed.
 * @return the handler's id; 0 where binding failed.
 */
static
dj_handler_id
d_internal_disp_bind(
    struct dj_event_dispatcher* _dispatcher,
    dj_event_key                _key,
    struct dj_tests_disp_probe* _probe
)
{
    dj_handler_id id = 0u;

    // a failed bind leaves no id
    if (d_event_dispatcher_bind(_dispatcher,
                                _key,
                                d_event_step_make(&d_internal_disp_step,
                                                  _probe),
                                NULL,
                                &id) != D_EVENT_OK)
    {
        return 0u;
    }

    return id;
}

/**
 * @brief Makes a fixture's dispatcher over its own storage.
 *
 * @param[out] _f  the fixture.
 * @return the initializer's status.
 */
static
int
d_internal_disp_init(
    struct dj_tests_disp_fixture* _f
)
{
    memset(_f,
           0,
           sizeof(*_f));

#if (D_INTERNAL_EVENT_QUEUE == 1)
    return d_event_dispatcher_init_fixed(&_f->dispatcher,
                                         _f->entries,
                                         8u,
                                         _f->head,
                                         _f->tail,
                                         4u,
                                         _f->slots,
                                         4u,
                                         (unsigned char*)_f->bytes,
                                         sizeof(_f->bytes));
#else
    return d_event_dispatcher_init_fixed(&_f->dispatcher,
                                         _f->entries,
                                         8u,
                                         _f->head,
                                         _f->tail,
                                         4u);
#endif
}

#if (D_INTERNAL_EVENT_QUEUE == 1)

/**
 * @brief Queues an int occurrence.
 *
 * @param[in,out] _dispatcher  the dispatcher.
 * @param[in]     _key         the key.
 * @param[in]     _value       the int, copied.
 * @return the status.
 */
static
int
d_internal_disp_queue_int(
    struct dj_event_dispatcher* _dispatcher,
    dj_event_key                _key,
    int                         _value
)
{
    return d_event_dispatcher_queue(_dispatcher,
                                    _key,
                                    d_event_payload_make(&_value,
                                                         sizeof(_value),
                                                         1u));
}

/**
 * @brief Queues an empty occurrence.
 *
 * @param[in,out] _dispatcher  the dispatcher.
 * @param[in]     _key         the key.
 * @return the status.
 */
static
int
d_internal_disp_queue_empty(
    struct dj_event_dispatcher* _dispatcher,
    dj_event_key                _key
)
{
    return d_event_dispatcher_queue(_dispatcher,
                                    _key,
                                    d_event_payload_make(NULL,
                                                         0u,
                                                         0u));
}

#endif  // D_INTERNAL_EVENT_QUEUE


//==============================================================================
// 2.  THE QUEUE
//==============================================================================

#if (D_INTERNAL_EVENT_QUEUE == 1)

/*
d_tests_disp_queue_init
  The queue's initializers, disposal and footprint.
  Tests the following:
  - the fixed form refuses a null queue, and null storage it is given room
    in; it takes null storage with no room, is marked fixed, and its
    footprint leaves out the caller's storage
  - a queue with no arena takes empty payloads only
  - the allocating form refuses a null queue, takes its defaults for zero,
    owns its storage and counts it, and refuses a size that would overflow
  - disposal frees what the queue owns and zeroes it; a null queue is
    ignored
*/
static
void
d_tests_disp_queue_init(
    struct dj_test_suite* _suite
)
{
    struct dj_event_queue queue    = { 0 };
    struct dj_event_slot  slots[2];
    unsigned char         bytes[32];
    int                   four     = 4;

    (void)d_test_suite_test(_suite,
                            "queue init");
    (void)d_test_suite_describe(
        _suite,
        "fixed and allocating, their refusals and their footprints");

    D_TEST_CHECK_MSG(_suite,
                     "fixed: null",
                     ( (d_event_queue_init_fixed(NULL, slots, 2u, bytes,
                                                 32u) == D_EVENT_ERR_NULL)  &&
                       (d_event_queue_init_fixed(&queue, NULL, 2u, bytes,
                                                 32u) == D_EVENT_ERR_NULL)  &&
                       (d_event_queue_init_fixed(&queue, slots, 2u, NULL,
                                                 32u) == D_EVENT_ERR_NULL) ),
                     "a null queue, or null storage given room, is "
                     "D_EVENT_ERR_NULL");

    D_TEST_CHECK_MSG(_suite,
                     "fixed",
                     ( (d_event_queue_init_fixed(&queue, slots, 2u, bytes,
                                                 32u) == D_EVENT_OK)  &&
                       (queue.flags == D_EVENT_QUEUE_FLAG_FIXED)      &&
                       (queue.capacity == 2u)                         &&
                       (queue.bytes_size == 32u)                      &&
                       (d_event_queue_is_empty(&queue))               &&
                       (d_event_queue_peek(&queue) == NULL)           &&
                       (d_event_queue_footprint(&queue) ==
                        sizeof(struct dj_event_queue))                &&
                       (d_event_queue_footprint(NULL) == 0u) ),
                     "a fixed queue is empty, marked fixed, and its "
                     "footprint leaves the caller's storage out");

    D_TEST_CHECK_MSG(_suite,
                     "no arena",
                     ( (d_event_queue_init_fixed(&queue, slots, 2u, NULL,
                                                 0u) == D_EVENT_OK)  &&
                       (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(NULL, 0u,
                                                                   0u)) ==
                        D_EVENT_OK)                                  &&
                       (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(&four,
                                                                   4u,
                                                                   1u)) ==
                        D_EVENT_ERR_CAPACITY)                        &&
                       (d_event_queue_pending(&queue) == 1u) ),
                     "a queue with no arena takes empty payloads only");

    D_TEST_CHECK_MSG(_suite,
                     "fixed: no storage",
                     ( (d_event_queue_init_fixed(&queue, NULL, 0u, NULL,
                                                 0u) == D_EVENT_OK)        &&
                       (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(NULL, 0u,
                                                                   0u)) ==
                        D_EVENT_ERR_CAPACITY) ),
                     "a queue with no slots takes nothing, and is "
                     "D_EVENT_ERR_CAPACITY");

#if (D_INTERNAL_EVENT_QUEUE_ALLOC == 1)
    D_TEST_CHECK_MSG(_suite,
                     "allocating",
                     ( (d_event_queue_init(NULL, 0u, 0u) ==
                        D_EVENT_ERR_NULL)                                  &&
                       (d_event_queue_init(&queue, 0u, 0u) == D_EVENT_OK)  &&
                       (queue.capacity == D_EVENT_QUEUE_DEFAULT_CAPACITY)  &&
                       (queue.bytes_size == D_EVENT_QUEUE_DEFAULT_BYTES)   &&
                       (queue.flags == D_EVENT_QUEUE_FLAG_OWNS_STORAGE)    &&
                       (d_event_queue_footprint(&queue) ==
                        ( sizeof(struct dj_event_queue) +
                          (D_EVENT_QUEUE_DEFAULT_CAPACITY *
                           sizeof(struct dj_event_slot)) +
                          D_EVENT_QUEUE_DEFAULT_BYTES )) ),
                     "zero takes the defaults; the queue owns its storage "
                     "and counts it");

    d_event_queue_dispose(&queue);
    d_event_queue_dispose(NULL);
    D_TEST_CHECK_MSG(_suite,
                     "dispose",
                     ( (queue.slots == NULL)   &&
                       (queue.bytes == NULL)   &&
                       (queue.capacity == 0u)  &&
                       (queue.flags == 0u) ),
                     "disposal frees and zeroes; a null queue is ignored");

    D_TEST_CHECK_MSG(_suite,
                     "overflow",
                     ( (d_event_queue_init(&queue, SIZE_MAX, 0u) ==
                        D_EVENT_ERR_ALLOC)    &&
                       (queue.slots == NULL)  &&
                       (queue.capacity == 0u) ),
                     "a slot count whose size would overflow is "
                     "D_EVENT_ERR_ALLOC, and nothing is allocated");
#endif  // D_INTERNAL_EVENT_QUEUE_ALLOC

    return;
}

/*
d_tests_disp_enqueue
  Enqueue, the slot and the payload view.
  Tests the following:
  - a null queue, or a payload with bytes but no data, is D_EVENT_ERR_NULL;
    an empty payload needs no data
  - a payload too large to pad is D_EVENT_ERR_CAPACITY
  - the payload is copied by value, and the head slot names it
  - full slots, or a full arena, refuse the occurrence and change nothing;
    under drop-oldest they drop the oldest occurrence to take it
  - a payload larger than the whole arena is refused under either policy,
    and nothing is dropped for it
  - the view of an empty slot, or of no slot, has no data
*/
static
void
d_tests_disp_enqueue(
    struct dj_test_suite* _suite
)
{
    struct dj_event_queue       queue    = { 0 };
    struct dj_event_slot        slots[2];
    uint64_t                    bytes[4];
    int                         value    = 7;
    unsigned char               big[20];
    unsigned char               huge[40];
    const struct dj_event_slot* slot     = NULL;
    struct dj_event_payload     view     = { 0 };

    (void)d_test_suite_test(_suite,
                            "enqueue");
    (void)d_test_suite_describe(
        _suite,
        "copied by value, refused whole, viewed through its slot");

    memset(big,
           0x11,
           sizeof(big));
    memset(huge,
           0x22,
           sizeof(huge));
    (void)d_event_queue_init_fixed(&queue,
                                   slots,
                                   2u,
                                   (unsigned char*)bytes,
                                   sizeof(bytes));

    D_TEST_CHECK_MSG(_suite,
                     "null",
                     ( (d_event_queue_enqueue(NULL, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(&value,
                                                                   4u,
                                                                   1u)) ==
                        D_EVENT_ERR_NULL)  &&
                       (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(NULL, 4u,
                                                                   1u)) ==
                        D_EVENT_ERR_NULL)  &&
                       (d_event_queue_is_empty(&queue)) ),
                     "a null queue, or bytes without data, is "
                     "D_EVENT_ERR_NULL");
    D_TEST_CHECK_MSG(_suite,
                     "too large to pad",
                     ( (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(&value,
                                                                   SIZE_MAX,
                                                                   1u)) ==
                        D_EVENT_ERR_CAPACITY)  &&
                       (d_event_queue_is_empty(&queue)) ),
                     "a payload too large to pad is D_EVENT_ERR_CAPACITY");

    D_TEST_CHECK_MSG(_suite,
                     "copied",
                     d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                           d_event_payload_make(&value, 4u,
                                                                1u)) ==
                         D_EVENT_OK,
                     "an int occurrence is queued");
    value = 9;
    slot  = d_event_queue_peek(&queue);
    view  = d_event_queue_payload(&queue,
                                  slot);
    D_TEST_CHECK_MSG(_suite,
                     "by value",
                     ( (slot != NULL)                     &&
                       (slot->key == D_TESTS_DISP_KEY_A)  &&
                       (slot->size == 4u)                 &&
                       (slot->arity == 1u)                &&
                       (view.size == 4u)                  &&
                       (view.arity == 1u)                 &&
                       (view.data != NULL)                &&
                       (*(const int*)view.data == 7) ),
                     "the queue holds a copy: the caller's later write does "
                     "not reach it");

    D_TEST_CHECK_MSG(_suite,
                     "empty payload",
                     d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_B,
                                           d_event_payload_make(NULL, 0u,
                                                                3u)) ==
                         D_EVENT_OK,
                     "an empty payload needs no data");

#if (D_INTERNAL_EVENT_QUEUE_OVERFLOW == D_EVENT_QUEUE_OVERFLOW_REJECT)
    D_TEST_CHECK_MSG(_suite,
                     "slots full",
                     ( (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(NULL, 0u,
                                                                   0u)) ==
                        D_EVENT_ERR_CAPACITY)                 &&
                       (d_event_queue_pending(&queue) == 2u)  &&
                       (d_event_queue_peek(&queue) == slot) ),
                     "full slots refuse an occurrence and change nothing");

    (void)d_event_queue_init_fixed(&queue,
                                   slots,
                                   2u,
                                   (unsigned char*)bytes,
                                   sizeof(bytes));
    D_TEST_CHECK_MSG(_suite,
                     "arena full",
                     ( (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(big, 20u,
                                                                   1u)) ==
                        D_EVENT_OK)                           &&
                       (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(&value,
                                                                   1u,
                                                                   1u)) ==
                        D_EVENT_ERR_CAPACITY)                 &&
                       (d_event_queue_pending(&queue) == 1u)  &&
                       (queue.bytes_used == 32u) ),
                     "a full arena refuses an occurrence and changes "
                     "nothing");
#else
    D_TEST_CHECK_MSG(_suite,
                     "slots full",
                     ( (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(NULL, 0u,
                                                                   0u)) ==
                        D_EVENT_OK)                           &&
                       (d_event_queue_pending(&queue) == 2u)  &&
                       (d_event_queue_peek(&queue)->key ==
                        D_TESTS_DISP_KEY_B) ),
                     "full slots drop the oldest occurrence to take the "
                     "new one");

    (void)d_event_queue_init_fixed(&queue,
                                   slots,
                                   2u,
                                   (unsigned char*)bytes,
                                   sizeof(bytes));
    D_TEST_CHECK_MSG(_suite,
                     "arena full",
                     ( (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(big, 20u,
                                                                   1u)) ==
                        D_EVENT_OK)                           &&
                       (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(&value,
                                                                   1u,
                                                                   1u)) ==
                        D_EVENT_OK)                           &&
                       (d_event_queue_pending(&queue) == 1u)  &&
                       (d_event_queue_peek(&queue)->size == 1u) ),
                     "a full arena drops the oldest occurrence to take the "
                     "new one");
#endif  // D_EVENT_QUEUE_OVERFLOW_REJECT

    (void)d_event_queue_init_fixed(&queue,
                                   slots,
                                   2u,
                                   (unsigned char*)bytes,
                                   sizeof(bytes));
    D_TEST_CHECK_MSG(_suite,
                     "larger than the arena",
                     ( (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_B,
                                              d_event_payload_make(NULL, 0u,
                                                                   0u)) ==
                        D_EVENT_OK)                           &&
                       (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(huge,
                                                                   40u,
                                                                   1u)) ==
                        D_EVENT_ERR_CAPACITY)                 &&
                       (d_event_queue_pending(&queue) == 1u)  &&
                       (d_event_queue_peek(&queue)->key ==
                        D_TESTS_DISP_KEY_B) ),
                     "a payload larger than the whole arena is refused, "
                     "under either policy, and nothing is dropped for it");

    view = d_event_queue_payload(&queue,
                                 NULL);
    D_TEST_CHECK_MSG(_suite,
                     "no slot",
                     ( (view.data == NULL)  &&
                       (view.size == 0u)    &&
                       (view.arity == 0u) ),
                     "the view of no slot is empty");

    slot = d_event_queue_peek(&queue);
    view = d_event_queue_payload(NULL,
                                 slot);
    D_TEST_CHECK_MSG(_suite,
                     "no queue",
                     ( (view.data == NULL)  &&
                       (view.size == 0u)    &&
                       (slot != NULL)       &&
                       (view.arity == slot->arity) ),
                     "a slot viewed without its queue has no data, and "
                     "keeps its arity");

    return;
}

/*
d_tests_disp_process
  Processing a prefix.
  Tests the following:
  - occurrences are dispatched in order, up to the most asked for, each
    released after it runs; 0 asks for every one pending
  - the result counts occurrences, handlers and consumes; it may be null
  - a null queue or registry processes nothing, and zeroes the result
  - clearing an idle queue empties it; a null or empty queue is ignored
*/
static
void
d_tests_disp_process(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_disp_fixture f   = { 0 };
    struct dj_tests_disp_log     log = { 0 };
    struct dj_tests_disp_probe   a   = { 0 };
    struct dj_tests_disp_probe   b   = { 0 };
    struct dj_run_result         run = { 0 };

    (void)d_test_suite_test(_suite,
                            "process");
    (void)d_test_suite_describe(
        _suite,
        "a prefix, in order, released as it goes");

    (void)d_internal_disp_init(&f);
    d_internal_disp_probe(&a, &log, 'a', D_TESTS_DISP_LOG_ONLY,
                          &f.dispatcher);
    d_internal_disp_probe(&b, &log, 'b', D_TESTS_DISP_CONSUME,
                          &f.dispatcher);
    (void)d_internal_disp_bind(&f.dispatcher, D_TESTS_DISP_KEY_A, &a);
    (void)d_internal_disp_bind(&f.dispatcher, D_TESTS_DISP_KEY_B, &b);

    (void)d_internal_disp_queue_int(&f.dispatcher, D_TESTS_DISP_KEY_A, 1);
    (void)d_internal_disp_queue_empty(&f.dispatcher, D_TESTS_DISP_KEY_B);
    (void)d_internal_disp_queue_int(&f.dispatcher, D_TESTS_DISP_KEY_A, 3);

    D_TEST_CHECK_MSG(_suite,
                     "a prefix",
                     ( (d_event_dispatcher_process(&f.dispatcher, 2u,
                                                   &run) == 2u)  &&
                       (d_internal_disp_reads(&log, "a1b-"))     &&
                       (run.occurrences == 2u)                   &&
                       (run.handlers_invoked == 2u)              &&
                       (run.consumed_count == 1u)                &&
                       (d_event_dispatcher_pending(&f.dispatcher) ==
                        1u) ),
                     "two occurrences, in order, one consumed, one left");
    D_TEST_CHECK_MSG(_suite,
                     "the rest",
                     ( (d_event_dispatcher_process_all(&f.dispatcher,
                                                       NULL) == 1u)  &&
                       (d_internal_disp_reads(&log, "a1b-a3"))       &&
                       (d_event_dispatcher_pending(&f.dispatcher) ==
                        0u)                                          &&
                       (f.dispatcher.queue.bytes_used == 0u) ),
                     "0 asks for every one pending, the result may be "
                     "null, and the arena is all given back");

    run.occurrences = 99u;
    D_TEST_CHECK_MSG(_suite,
                     "nothing pending",
                     ( (d_event_dispatcher_process(&f.dispatcher, 0u,
                                                   &run) == 0u)  &&
                       (run.occurrences == 0u) ),
                     "an empty queue processes nothing, and zeroes the "
                     "result");

    run.occurrences = 99u;
    D_TEST_CHECK_MSG(_suite,
                     "null",
                     ( (d_event_queue_process(NULL,
                                              &f.dispatcher.registry, 0u,
                                              &run) == 0u)      &&
                       (run.occurrences == 0u)                  &&
                       (d_event_queue_process(&f.dispatcher.queue, NULL,
                                              0u, NULL) == 0u)  &&
                       (d_event_queue_process_all(NULL, NULL,
                                                  NULL) == 0u) ),
                     "a null queue or registry processes nothing");

    (void)d_internal_disp_queue_int(&f.dispatcher, D_TESTS_DISP_KEY_A, 5);
    (void)d_internal_disp_queue_empty(&f.dispatcher, D_TESTS_DISP_KEY_B);
    d_event_queue_clear(&f.dispatcher.queue);
    d_event_queue_clear(&f.dispatcher.queue);
    d_event_queue_clear(NULL);
    D_TEST_CHECK_MSG(_suite,
                     "clear",
                     ( (d_event_dispatcher_pending(&f.dispatcher) == 0u)  &&
                       (f.dispatcher.queue.bytes_used == 0u)              &&
                       (d_event_queue_process_all(&f.dispatcher.queue,
                                                  &f.dispatcher.registry,
                                                  NULL) == 0u)            &&
                       (d_internal_disp_reads(&log, "a1b-a3")) ),
                     "clearing an idle queue drops every occurrence "
                     "undispatched; a null or empty one is ignored");

    d_event_dispatcher_dispose(&f.dispatcher);

    return;
}

/*
d_tests_disp_ring
  The payload arena as a ring.
  Tests the following:
  - when the bytes after the live ones run out, a payload goes to the start
    of the arena, if the bytes released there hold it
  - once the live bytes wrap, a payload goes between their end and the
    first live byte; when that gap is too small, it is refused, or under
    drop-oldest the oldest occurrence makes room
  - every payload reads back as it was queued, in order, and the arena is
    all given back
*/
static
void
d_tests_disp_ring(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_disp_fixture f     = { 0 };
    struct dj_tests_disp_log     log   = { 0 };
    struct dj_tests_disp_probe   a     = { 0 };
    struct dj_event_queue        queue = { 0 };
    struct dj_event_slot         slots[8];
    uint64_t                     bytes[16];
    int                          block[8];
    int                          ok    = 1;

    (void)d_test_suite_test(_suite,
                            "ring");
    (void)d_test_suite_describe(
        _suite,
        "payloads wrap to the start, fill the gap, and read back in order");

    (void)d_internal_disp_init(&f);
    d_internal_disp_probe(&a, &log, 'a', D_TESTS_DISP_LOG_ONLY,
                          &f.dispatcher);
    (void)d_internal_disp_bind(&f.dispatcher, D_TESTS_DISP_KEY_A, &a);
    (void)d_event_queue_init_fixed(&queue,
                                   slots,
                                   8u,
                                   (unsigned char*)bytes,
                                   sizeof(bytes));
    memset(block,
           0,
           sizeof(block));

    // four 32-byte payloads fill the 128-byte arena
    for (int i = 1; i <= 4; ++i)
    {
        block[0] = i;

        // each must fit
        if (d_event_queue_enqueue(&queue,
                                  D_TESTS_DISP_KEY_A,
                                  d_event_payload_make(block,
                                                       sizeof(block),
                                                       1u)) != D_EVENT_OK)
        {
            ok = 0;
        }
    }

    D_TEST_CHECK_MSG(_suite,
                     "full",
                     ( (ok == 1)                            &&
                       (queue.bytes_used == 128u)           &&
                       (d_event_queue_process(&queue,
                                              &f.dispatcher.registry, 2u,
                                              NULL) == 2u)  &&
                       (queue.bytes_head == 64u)            &&
                       (queue.bytes_used == 64u) ),
                     "four payloads fill the arena; two processed free its "
                     "first half");

    block[0] = 5;
    D_TEST_CHECK_MSG(_suite,
                     "to the start",
                     ( (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(
                                                  block, sizeof(block),
                                                  1u)) == D_EVENT_OK)  &&
                       (queue.slots[(queue.head + 2u) % 8u].offset ==
                        0u) ),
                     "with no bytes left after the live ones, a payload "
                     "goes to the start");

    block[0] = 6;
    D_TEST_CHECK_MSG(_suite,
                     "into the gap",
                     ( (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(
                                                  block, sizeof(block),
                                                  1u)) == D_EVENT_OK)  &&
                       (queue.slots[(queue.head + 3u) % 8u].offset ==
                        32u)                                           &&
                       (queue.bytes_used == 128u) ),
                     "once the live bytes wrap, a payload fills the gap "
                     "before the first live byte");

#if (D_INTERNAL_EVENT_QUEUE_OVERFLOW == D_EVENT_QUEUE_OVERFLOW_REJECT)
    D_TEST_CHECK_MSG(_suite,
                     "no gap",
                     ( (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(
                                                  block, 1u, 1u)) ==
                        D_EVENT_ERR_CAPACITY)                          &&
                       (d_event_queue_pending(&queue) == 4u) ),
                     "with the gap closed, a payload is refused");

    D_TEST_CHECK_MSG(_suite,
                     "in order",
                     ( (d_event_queue_process_all(&queue,
                                                  &f.dispatcher.registry,
                                                  NULL) == 4u)        &&
                       (d_internal_disp_reads(&log, "a1a2a3a4a5a6"))  &&
                       (queue.bytes_used == 0u)                       &&
                       (queue.bytes_head == 0u) ),
                     "every payload reads back as queued, in order, and "
                     "the arena is all given back");
#else
    block[0] = 7;
    D_TEST_CHECK_MSG(_suite,
                     "no gap",
                     ( (d_event_queue_enqueue(&queue, D_TESTS_DISP_KEY_A,
                                              d_event_payload_make(
                                                  block, sizeof(block),
                                                  1u)) == D_EVENT_OK)  &&
                       (d_event_queue_pending(&queue) == 4u) ),
                     "with the gap closed, the oldest is dropped to make "
                     "room");

    D_TEST_CHECK_MSG(_suite,
                     "in order",
                     ( (d_event_queue_process_all(&queue,
                                                  &f.dispatcher.registry,
                                                  NULL) == 4u)        &&
                       (d_internal_disp_reads(&log, "a1a2a4a5a6a7"))  &&
                       (queue.bytes_used == 0u)                       &&
                       (queue.bytes_head == 0u) ),
                     "every payload left reads back as queued, in order, "
                     "the one dropped gone, and the arena is all given "
                     "back");
#endif  // D_EVENT_QUEUE_OVERFLOW_REJECT

    d_event_dispatcher_dispose(&f.dispatcher);

    return;
}

/*
d_tests_disp_in_flight
  What a handler may do to the queue it runs from.
  Tests the following:
  - an occurrence it enqueues waits for a later call
  - a process it starts is refused, and processes nothing
  - a clear keeps the occurrence in flight, with an empty payload or not,
    and the process stops after it
  - a dispose is refused: the queue keeps its storage
*/
static
void
d_tests_disp_in_flight(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_disp_fixture f   = { 0 };
    struct dj_tests_disp_log     log = { 0 };
    struct dj_tests_disp_probe   a   = { 0 };
    struct dj_tests_disp_probe   b   = { 0 };
    dj_handler_id                ia  = 0u;
    dj_handler_id                ib  = 0u;

    (void)d_test_suite_test(_suite,
                            "in flight");
    (void)d_test_suite_describe(
        _suite,
        "enqueue waits; process and dispose are refused; clear stops");

    (void)d_internal_disp_init(&f);
    d_internal_disp_probe(&a, &log, 'a', D_TESTS_DISP_ENQUEUE,
                          &f.dispatcher);
    d_internal_disp_probe(&b, &log, 'b', D_TESTS_DISP_LOG_ONLY,
                          &f.dispatcher);
    ia = d_internal_disp_bind(&f.dispatcher, D_TESTS_DISP_KEY_A, &a);
    ib = d_internal_disp_bind(&f.dispatcher, D_TESTS_DISP_KEY_B, &b);

    (void)d_internal_disp_queue_int(&f.dispatcher, D_TESTS_DISP_KEY_A, 1);
    D_TEST_CHECK_MSG(_suite,
                     "enqueue",
                     ( (d_event_dispatcher_process_all(&f.dispatcher,
                                                       NULL) == 1u)  &&
                       (a.status == D_EVENT_OK)                      &&
                       (d_internal_disp_reads(&log, "a1"))           &&
                       (d_event_dispatcher_pending(&f.dispatcher) ==
                        1u)                                          &&
                       (d_event_dispatcher_process_all(&f.dispatcher,
                                                       NULL) == 1u)  &&
                       (d_internal_disp_reads(&log, "a1b-")) ),
                     "an occurrence a handler queues waits for the next "
                     "call");

    d_internal_disp_reset(&log);
    a.action = D_TESTS_DISP_PROCESS;
    a.nested = 99u;
    (void)d_internal_disp_queue_int(&f.dispatcher, D_TESTS_DISP_KEY_A, 2);
    (void)d_internal_disp_queue_empty(&f.dispatcher, D_TESTS_DISP_KEY_B);
    D_TEST_CHECK_MSG(_suite,
                     "process",
                     ( (d_event_dispatcher_process_all(&f.dispatcher,
                                                       NULL) == 2u)  &&
                       (a.nested == 0u)                              &&
                       (d_internal_disp_reads(&log, "a2b-")) ),
                     "a process started in flight is refused; the outer "
                     "one goes on");

    d_internal_disp_reset(&log);
    a.action = D_TESTS_DISP_CLEAR;
    (void)d_internal_disp_queue_int(&f.dispatcher, D_TESTS_DISP_KEY_A, 3);
    (void)d_internal_disp_queue_empty(&f.dispatcher, D_TESTS_DISP_KEY_B);
    (void)d_internal_disp_queue_int(&f.dispatcher, D_TESTS_DISP_KEY_A, 4);
    D_TEST_CHECK_MSG(_suite,
                     "clear",
                     ( (d_event_dispatcher_process_all(&f.dispatcher,
                                                       NULL) == 1u)  &&
                       (d_internal_disp_reads(&log, "a3"))           &&
                       (d_event_dispatcher_pending(&f.dispatcher) ==
                        0u)                                          &&
                       (f.dispatcher.queue.bytes_used == 0u) ),
                     "a clear in flight keeps the occurrence running and "
                     "drops the rest");

    d_internal_disp_reset(&log);
    a.action = D_TESTS_DISP_LOG_ONLY;
    b.action = D_TESTS_DISP_CLEAR;
    (void)d_internal_disp_queue_empty(&f.dispatcher, D_TESTS_DISP_KEY_B);
    (void)d_internal_disp_queue_int(&f.dispatcher, D_TESTS_DISP_KEY_A, 5);
    D_TEST_CHECK_MSG(_suite,
                     "clear, empty in flight",
                     ( (d_event_dispatcher_process_all(&f.dispatcher,
                                                       NULL) == 1u)  &&
                       (d_internal_disp_reads(&log, "b-"))           &&
                       (d_event_dispatcher_pending(&f.dispatcher) ==
                        0u)                                          &&
                       (f.dispatcher.queue.bytes_used == 0u)         &&
                       (d_internal_disp_queue_int(&f.dispatcher,
                                                  D_TESTS_DISP_KEY_A,
                                                  6) == D_EVENT_OK) ),
                     "an empty occurrence in flight holds no bytes, and the "
                     "queue takes new ones after");

    d_internal_disp_reset(&log);
    b.action = D_TESTS_DISP_DISPOSE;
    (void)d_internal_disp_queue_empty(&f.dispatcher, D_TESTS_DISP_KEY_B);
    D_TEST_CHECK_MSG(_suite,
                     "dispose",
                     ( (d_event_dispatcher_process_all(&f.dispatcher,
                                                       NULL) == 2u)  &&
                       (d_internal_disp_reads(&log, "a6b-"))         &&
                       (f.dispatcher.queue.capacity == 4u)           &&
                       (f.dispatcher.queue.slots == f.slots)         &&
                       (d_internal_disp_queue_int(&f.dispatcher,
                                                  D_TESTS_DISP_KEY_A,
                                                  7) == D_EVENT_OK) ),
                     "a dispose in flight is refused: the queue keeps its "
                     "storage");

    (void)ia;
    (void)ib;
    d_event_dispatcher_dispose(&f.dispatcher);

    return;
}

#endif  // D_INTERNAL_EVENT_QUEUE


//==============================================================================
// 3.  THE DISPATCHER
//==============================================================================

/*
d_tests_disp_init
  The dispatcher's initializers.
  Tests the following:
  - a null dispatcher is D_EVENT_ERR_NULL, in both forms
  - a registry that fails is the initializer's failure
  - a queue that fails takes the registry down with it
  - the allocating form owns its storage and counts it; disposal releases
    it; a null dispatcher is ignored
*/
static
void
d_tests_disp_init(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_disp_fixture f = { 0 };
#if (D_INTERNAL_EVENT_TABLE_ALLOC == 1)
    struct dj_event_dispatcher   d = { 0 };
#endif

    (void)d_test_suite_test(_suite,
                            "dispatcher init");
    (void)d_test_suite_describe(
        _suite,
        "nothing left half made");

    D_TEST_CHECK_MSG(_suite,
                     "fixed",
                     ( (d_internal_disp_init(&f) == D_EVENT_OK)  &&
                       (d_event_dispatcher_handler_count(&f.dispatcher) ==
                        0u)                                      &&
                       (d_event_dispatcher_footprint(&f.dispatcher) ==
                        sizeof(struct dj_event_dispatcher))      &&
                       (d_event_dispatcher_footprint(NULL) == 0u) ),
                     "a fixed dispatcher is empty, and its footprint leaves "
                     "the caller's storage out");

#if (D_INTERNAL_EVENT_QUEUE == 1)
    D_TEST_CHECK_MSG(_suite,
                     "fixed: refusals",
                     ( (d_event_dispatcher_init_fixed(NULL, f.entries, 8u,
                                                      f.head, f.tail, 4u,
                                                      f.slots, 4u,
                                                      (unsigned char*)
                                                          f.bytes,
                                                      128u) ==
                        D_EVENT_ERR_NULL)                                  &&
                       (d_event_dispatcher_init_fixed(&f.dispatcher,
                                                      f.entries, 8u,
                                                      f.head, f.tail, 0u,
                                                      f.slots, 4u,
                                                      (unsigned char*)
                                                          f.bytes,
                                                      128u) ==
                        D_EVENT_ERR_NULL) ),
                     "a null dispatcher, or a registry without buckets, is "
                     "D_EVENT_ERR_NULL");
    D_TEST_CHECK_MSG(_suite,
                     "fixed: the queue fails",
                     ( (d_event_dispatcher_init_fixed(&f.dispatcher,
                                                      f.entries, 8u,
                                                      f.head, f.tail, 4u,
                                                      NULL, 4u,
                                                      (unsigned char*)
                                                          f.bytes,
                                                      128u) ==
                        D_EVENT_ERR_NULL)                                  &&
                       (f.dispatcher.registry.table.entries == NULL) ),
                     "a queue that fails takes the registry down with it");
#else
    D_TEST_CHECK_MSG(_suite,
                     "fixed: refusals",
                     ( (d_event_dispatcher_init_fixed(NULL, f.entries, 8u,
                                                      f.head, f.tail,
                                                      4u) ==
                        D_EVENT_ERR_NULL)                                  &&
                       (d_event_dispatcher_init_fixed(&f.dispatcher,
                                                      f.entries, 8u,
                                                      f.head, f.tail,
                                                      0u) ==
                        D_EVENT_ERR_NULL) ),
                     "a null dispatcher, or a registry without buckets, is "
                     "D_EVENT_ERR_NULL");
#endif  // D_INTERNAL_EVENT_QUEUE

#if (D_INTERNAL_EVENT_TABLE_ALLOC == 1)
    D_TEST_CHECK_MSG(_suite,
                     "allocating: refusals",
                     ( (d_event_dispatcher_init(NULL, 0u, 0u, 0u, 0u) ==
                        D_EVENT_ERR_NULL)                                  &&
                       (d_event_dispatcher_init(&d, 0u, SIZE_MAX, 0u,
                                                0u) ==
                        D_EVENT_ERR_ALLOC) ),
                     "a null dispatcher is D_EVENT_ERR_NULL; a registry with "
                     "more buckets than any prime that fits is "
                     "D_EVENT_ERR_ALLOC");

#if (D_INTERNAL_EVENT_QUEUE == 1) && (D_INTERNAL_EVENT_QUEUE_ALLOC == 1)
    D_TEST_CHECK_MSG(_suite,
                     "allocating: the queue fails",
                     ( (d_event_dispatcher_init(&d, 0u, 0u, SIZE_MAX,
                                                0u) ==
                        D_EVENT_ERR_ALLOC)                       &&
                       (d.registry.table.entries == NULL) ),
                     "a queue too large to size takes the registry down "
                     "with it");
#endif

    D_TEST_CHECK_MSG(_suite,
                     "allocating",
                     ( (d_event_dispatcher_init(&d, 0u, 0u, 0u, 0u) ==
                        D_EVENT_OK)                                        &&
                       (d_event_dispatcher_footprint(&d) >
                        sizeof(struct dj_event_dispatcher)) ),
                     "zero takes the defaults, and the footprint counts "
                     "the storage owned");

    d_event_dispatcher_dispose(&d);
    d_event_dispatcher_dispose(NULL);
    D_TEST_CHECK_MSG(_suite,
                     "dispose",
                     ( (d.registry.table.entries == NULL)  &&
                       (d_event_dispatcher_footprint(&d) ==
                        sizeof(struct dj_event_dispatcher)) ),
                     "disposal releases the storage; a null dispatcher is "
                     "ignored");
#endif  // D_INTERNAL_EVENT_TABLE_ALLOC

    return;
}

/*
d_tests_disp_subscription
  Binding, unbinding and the mask.
  Tests the following:
  - bind gives an id the dispatcher contains, enabled; unbind removes it,
    and a second unbind is D_EVENT_ERR_NOT_FOUND
  - enable and disable answer three ways: done, already so, or not found
  - a disabled handler is not run
  - the counts follow; a null dispatcher is D_EVENT_ERR_NULL, contains
    nothing and counts nothing
*/
static
void
d_tests_disp_subscription(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_disp_fixture f      = { 0 };
    struct dj_tests_disp_log     log    = { 0 };
    struct dj_tests_disp_probe   a      = { 0 };
    dj_handler_id                id     = 0u;
    struct dj_dispatch_result    result = { 0 };
    int                          value  = 1;

    (void)d_test_suite_test(_suite,
                            "subscription");
    (void)d_test_suite_describe(
        _suite,
        "bind and unbind, and the three-way mask");

    (void)d_internal_disp_init(&f);
    d_internal_disp_probe(&a, &log, 'a', D_TESTS_DISP_LOG_ONLY,
                          &f.dispatcher);

    D_TEST_CHECK_MSG(_suite,
                     "bind: null",
                     d_event_dispatcher_bind(NULL, D_TESTS_DISP_KEY_A,
                                             d_event_step_make(
                                                 &d_internal_disp_step,
                                                 &a),
                                             NULL, &id) == D_EVENT_ERR_NULL,
                     "a null dispatcher is D_EVENT_ERR_NULL");

    id = d_internal_disp_bind(&f.dispatcher, D_TESTS_DISP_KEY_A, &a);
    D_TEST_CHECK_MSG(_suite,
                     "bound",
                     ( (id != 0u)                                          &&
                       (d_event_dispatcher_contains(&f.dispatcher, id))    &&
                       (d_event_dispatcher_is_enabled(&f.dispatcher, id))  &&
                       (d_event_dispatcher_handler_count(&f.dispatcher) ==
                        1u)                                                &&
                       (d_event_dispatcher_enabled_count(&f.dispatcher) ==
                        1u)                                                &&
                       (d_event_dispatcher_handler_count_for(
                            &f.dispatcher, D_TESTS_DISP_KEY_A) == 1u)      &&
                       (d_event_dispatcher_handler_count_for(
                            &f.dispatcher, D_TESTS_DISP_KEY_B) == 0u) ),
                     "a bound handler is there, enabled, and counted for "
                     "its key");

    D_TEST_CHECK_MSG(_suite,
                     "disable",
                     ( (d_event_dispatcher_disable(&f.dispatcher, id) ==
                        D_EVENT_OK)                                      &&
                       (d_event_dispatcher_disable(&f.dispatcher, id) ==
                        D_EVENT_ERR_STATE)                               &&
                       (!d_event_dispatcher_is_enabled(&f.dispatcher,
                                                       id))              &&
                       (d_event_dispatcher_contains(&f.dispatcher, id))  &&
                       (d_event_dispatcher_enabled_count(&f.dispatcher) ==
                        0u) ),
                     "disable: done, then already so");

    result = d_event_dispatcher_fire(&f.dispatcher, D_TESTS_DISP_KEY_A,
                                     &value);
    D_TEST_CHECK_MSG(_suite,
                     "disabled is not run",
                     ( (result.invoked == 0u)  &&
                       (log.length == 0u) ),
                     "a disabled handler is not run");

    D_TEST_CHECK_MSG(_suite,
                     "enable",
                     ( (d_event_dispatcher_enable(&f.dispatcher, id) ==
                        D_EVENT_OK)         &&
                       (d_event_dispatcher_enable(&f.dispatcher, id) ==
                        D_EVENT_ERR_STATE)  &&
                       (d_event_dispatcher_is_enabled(&f.dispatcher,
                                                      id)) ),
                     "enable: done, then already so");

    D_TEST_CHECK_MSG(_suite,
                     "unbind",
                     ( (d_event_dispatcher_unbind(&f.dispatcher, id) ==
                        D_EVENT_OK)                                       &&
                       (d_event_dispatcher_unbind(&f.dispatcher, id) ==
                        D_EVENT_ERR_NOT_FOUND)                            &&
                       (!d_event_dispatcher_contains(&f.dispatcher, id))  &&
                       (d_event_dispatcher_enable(&f.dispatcher, id) ==
                        D_EVENT_ERR_NOT_FOUND)                            &&
                       (d_event_dispatcher_disable(&f.dispatcher, id) ==
                        D_EVENT_ERR_NOT_FOUND)                            &&
                       (d_event_dispatcher_handler_count(&f.dispatcher) ==
                        0u) ),
                     "unbound, a handler is not found by any of them");

    D_TEST_CHECK_MSG(_suite,
                     "null",
                     ( (d_event_dispatcher_unbind(NULL, id) ==
                        D_EVENT_ERR_NULL)                              &&
                       (d_event_dispatcher_enable(NULL, id) ==
                        D_EVENT_ERR_NULL)                              &&
                       (d_event_dispatcher_disable(NULL, id) ==
                        D_EVENT_ERR_NULL)                              &&
                       (!d_event_dispatcher_contains(NULL, id))        &&
                       (!d_event_dispatcher_is_enabled(NULL, id))      &&
                       (d_event_dispatcher_handler_count(NULL) == 0u)  &&
                       (d_event_dispatcher_enabled_count(NULL) == 0u)  &&
                       (d_event_dispatcher_handler_count_for(
                            NULL, D_TESTS_DISP_KEY_A) == 0u) ),
                     "a null dispatcher is D_EVENT_ERR_NULL, contains "
                     "nothing and counts nothing");

    d_event_dispatcher_dispose(&f.dispatcher);

    return;
}

/*
d_tests_disp_delivery
  Immediate and deferred delivery, and the trace.
  Tests the following:
  - fire runs the word now and reports the handlers and the verdict; a null
    dispatcher gives the empty result
  - queue refuses a null dispatcher; process over a null dispatcher
    processes nothing, and zeroes the result; pending is 0 for it
  - run folds dispatch over a trace in place; over a null dispatcher it
    runs nothing
*/
static
void
d_tests_disp_delivery(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_disp_fixture f      = { 0 };
    struct dj_tests_disp_log     log    = { 0 };
    struct dj_tests_disp_probe   a      = { 0 };
    struct dj_tests_disp_probe   b      = { 0 };
    struct dj_dispatch_result    result = { 0 };
    int                          value  = 4;
#if (D_INTERNAL_EVENT_REGISTRY_RUN == 1)
    int                          trace[3] = { 1, 2, 3 };
    struct dj_run_result         run      = { 0 };
#endif
#if (D_INTERNAL_EVENT_QUEUE == 1)
    struct dj_run_result         zero     = { 0 };
#endif

    (void)d_test_suite_test(_suite,
                            "delivery");
    (void)d_test_suite_describe(
        _suite,
        "now, later, and over a trace");

    (void)d_internal_disp_init(&f);
    d_internal_disp_probe(&a, &log, 'a', D_TESTS_DISP_LOG_ONLY,
                          &f.dispatcher);
    d_internal_disp_probe(&b, &log, 'b', D_TESTS_DISP_CONSUME,
                          &f.dispatcher);
    (void)d_internal_disp_bind(&f.dispatcher, D_TESTS_DISP_KEY_A, &a);
    (void)d_internal_disp_bind(&f.dispatcher, D_TESTS_DISP_KEY_A, &b);

    result = d_event_dispatcher_fire(&f.dispatcher, D_TESTS_DISP_KEY_A,
                                     &value);
    D_TEST_CHECK_MSG(_suite,
                     "fire",
                     ( (result.invoked == 2u)                   &&
                       (D_VERDICT_IS_CONSUMED(result.outcome))  &&
                       (d_internal_disp_reads(&log, "a4b4")) ),
                     "fire runs the word now: two handlers, consumed");

    result = d_event_dispatcher_fire(NULL, D_TESTS_DISP_KEY_A, &value);
    D_TEST_CHECK_MSG(_suite,
                     "fire: null",
                     ( (result.invoked == 0u)                       &&
                       (result.outcome == (int32_t)D_VERDICT_PASS)  &&
                       (d_internal_disp_reads(&log, "a4b4")) ),
                     "a null dispatcher gives the empty result");

#if (D_INTERNAL_EVENT_QUEUE == 1)
    zero.occurrences = 99u;
    D_TEST_CHECK_MSG(_suite,
                     "deferred: null",
                     ( (d_event_dispatcher_queue(NULL, D_TESTS_DISP_KEY_A,
                                                 d_event_payload_make(
                                                     &value, 4u, 1u)) ==
                        D_EVENT_ERR_NULL)        &&
                       (d_event_dispatcher_process(NULL, 0u, &zero) ==
                        0u)                      &&
                       (zero.occurrences == 0u)  &&
                       (d_event_dispatcher_process_all(NULL, NULL) ==
                        0u)                      &&
                       (d_event_dispatcher_pending(NULL) == 0u) ),
                     "a null dispatcher queues nothing and processes "
                     "nothing");
#endif  // D_INTERNAL_EVENT_QUEUE

#if (D_INTERNAL_EVENT_REGISTRY_RUN == 1)
    d_internal_disp_reset(&log);
    b.action = D_TESTS_DISP_LOG_ONLY;
    run      = d_event_dispatcher_run(&f.dispatcher, D_TESTS_DISP_KEY_A,
                                      trace, sizeof(trace[0]), 3u);
    D_TEST_CHECK_MSG(_suite,
                     "run",
                     ( (run.occurrences == 3u)       &&
                       (run.handlers_invoked == 6u)  &&
                       (run.consumed_count == 0u)    &&
                       (d_internal_disp_reads(&log, "a1b1a2b2a3b3")) ),
                     "run dispatches each element of the trace in place");

    run = d_event_dispatcher_run(NULL, D_TESTS_DISP_KEY_A, trace,
                                 sizeof(trace[0]), 3u);
    D_TEST_CHECK_MSG(_suite,
                     "run: null",
                     ( (run.occurrences == 0u)       &&
                       (run.handlers_invoked == 0u)  &&
                       (log.length == 12u) ),
                     "over a null dispatcher, run runs nothing");
#endif  // D_INTERNAL_EVENT_REGISTRY_RUN

    d_event_dispatcher_dispose(&f.dispatcher);

    return;
}

/*
d_tests_disp_staging_and_merge
  Staging a word, and merging registries.
  Tests the following:
  - compile refuses a null dispatcher or word, and stages the enabled
    letters of a key's word
  - merge refuses a null dispatcher on either side and zeroes the count
    asked for; it merges the other's handlers and reports how many, and
    leaves both queues as they were
*/
static
void
d_tests_disp_staging_and_merge(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_disp_fixture f      = { 0 };
    struct dj_tests_disp_fixture other  = { 0 };
    struct dj_tests_disp_log     log    = { 0 };
    struct dj_tests_disp_probe   a      = { 0 };
    struct dj_tests_disp_probe   b      = { 0 };
    dj_handler_id                ib     = 0u;
#if (D_INTERNAL_EVENT_REGISTRY_STAGING == 1)
    struct dj_event_word         word;
#endif
#if (D_INTERNAL_EVENT_DISPATCHER_MERGE == 1)
    size_t                       merged = 0u;
#endif

    (void)d_test_suite_test(_suite,
                            "staging and merge");
    (void)d_test_suite_describe(
        _suite,
        "a word staged once; registries merged, queues not");

    (void)d_internal_disp_init(&f);
    (void)d_internal_disp_init(&other);
    d_internal_disp_probe(&a, &log, 'a', D_TESTS_DISP_LOG_ONLY,
                          &f.dispatcher);
    d_internal_disp_probe(&b, &log, 'b', D_TESTS_DISP_LOG_ONLY,
                          &f.dispatcher);
    (void)d_internal_disp_bind(&f.dispatcher, D_TESTS_DISP_KEY_A, &a);
    ib = d_internal_disp_bind(&f.dispatcher, D_TESTS_DISP_KEY_A, &b);
    (void)d_event_dispatcher_disable(&f.dispatcher, ib);

#if (D_INTERNAL_EVENT_REGISTRY_STAGING == 1)
    memset(&word,
           0,
           sizeof(word));
    D_TEST_CHECK_MSG(_suite,
                     "compile: null",
                     ( (d_event_dispatcher_compile(NULL, D_TESTS_DISP_KEY_A,
                                                   &word) ==
                        D_EVENT_ERR_NULL)                                  &&
                       (d_event_dispatcher_compile(&f.dispatcher,
                                                   D_TESTS_DISP_KEY_A,
                                                   NULL) ==
                        D_EVENT_ERR_NULL) ),
                     "a null dispatcher or word is D_EVENT_ERR_NULL");

#if (D_INTERNAL_EVENT_REGISTRY_STAGING_ALLOC == 1)
    D_TEST_CHECK_MSG(_suite,
                     "compile",
                     ( (d_event_dispatcher_compile(&f.dispatcher,
                                                   D_TESTS_DISP_KEY_A,
                                                   &word) == D_EVENT_OK)  &&
                       (word.count == 1u)                                 &&
                       (word.key == D_TESTS_DISP_KEY_A) ),
                     "the word holds the key's enabled letters: one of "
                     "two");
    d_event_word_dispose(&word);
#endif  // D_INTERNAL_EVENT_REGISTRY_STAGING_ALLOC
#endif  // D_INTERNAL_EVENT_REGISTRY_STAGING

#if (D_INTERNAL_EVENT_DISPATCHER_MERGE == 1)
    (void)d_internal_disp_bind(&other.dispatcher, D_TESTS_DISP_KEY_B, &a);
    (void)d_internal_disp_bind(&other.dispatcher, D_TESTS_DISP_KEY_B, &b);
#if (D_INTERNAL_EVENT_QUEUE == 1)
    (void)d_internal_disp_queue_int(&other.dispatcher, D_TESTS_DISP_KEY_B,
                                    8);
#endif

    merged = 5u;
    D_TEST_CHECK_MSG(_suite,
                     "merge: null",
                     ( (d_event_dispatcher_merge(NULL, &other.dispatcher,
                                                 &merged) ==
                        D_EVENT_ERR_NULL)     &&
                       (merged == 0u)         &&
                       ((merged = 5u) == 5u)  &&
                       (d_event_dispatcher_merge(&f.dispatcher, NULL,
                                                 &merged) ==
                        D_EVENT_ERR_NULL)     &&
                       (merged == 0u)         &&
                       (d_event_dispatcher_merge(&f.dispatcher, NULL,
                                                 NULL) ==
                        D_EVENT_ERR_NULL) ),
                     "a null dispatcher on either side is D_EVENT_ERR_NULL, "
                     "and the count asked for is 0");

    D_TEST_CHECK_MSG(_suite,
                     "merge",
                     ( (d_event_dispatcher_merge(&f.dispatcher,
                                                 &other.dispatcher,
                                                 &merged) == D_EVENT_OK)  &&
                       (merged == 2u)                                     &&
                       (d_event_dispatcher_handler_count(&f.dispatcher) ==
                        4u)                                               &&
                       (d_event_dispatcher_handler_count_for(
                            &f.dispatcher, D_TESTS_DISP_KEY_B) == 2u)     &&
                       (d_event_dispatcher_handler_count(
                            &other.dispatcher) == 2u) ),
                     "the other's two handlers merged in, the other left "
                     "as it was");

#if (D_INTERNAL_EVENT_QUEUE == 1)
    D_TEST_CHECK_MSG(_suite,
                     "queues not merged",
                     ( (d_event_dispatcher_pending(&f.dispatcher) == 0u)  &&
                       (d_event_dispatcher_pending(&other.dispatcher) ==
                        1u) ),
                     "a pending occurrence stays with the dispatcher that "
                     "took it");
#endif  // D_INTERNAL_EVENT_QUEUE
#endif  // D_INTERNAL_EVENT_DISPATCHER_MERGE

    d_event_dispatcher_dispose(&other.dispatcher);
    d_event_dispatcher_dispose(&f.dispatcher);

    return;
}


//==============================================================================
// 4.  THE SECTION
//==============================================================================

/*
d_tests_event_dispatcher_contracts
  The section: event's module, the dispatcher's block, each part of the
  header a test.
*/
void
d_tests_event_dispatcher_contracts(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "event");
    (void)d_test_suite_block(_suite,
                             "the dispatcher's contracts");

#if (D_INTERNAL_EVENT_QUEUE == 1)
    d_tests_disp_queue_init(_suite);
    d_tests_disp_enqueue(_suite);
    d_tests_disp_process(_suite);
    d_tests_disp_ring(_suite);
    d_tests_disp_in_flight(_suite);
#endif  // D_INTERNAL_EVENT_QUEUE
    d_tests_disp_init(_suite);
    d_tests_disp_subscription(_suite);
    d_tests_disp_delivery(_suite);
    d_tests_disp_staging_and_merge(_suite);

    return;
}
