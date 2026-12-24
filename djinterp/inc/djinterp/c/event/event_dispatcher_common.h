/*******************************************************************************
* djinterp [event]                                     event_dispatcher_common.h
*
*   The queue and the facade - the shared C core (tier 0): deferred delivery and
* the unified front end. A queue is a word of pending occurrences q in
* Sigma-hat*; enqueue appends one with its payload copied by value, and process
* folds dispatch over a prefix of that word against the registry read at
* processing time. The dispatcher composes a registry and a queue and is the one
* type most callers name.
*
*   Why the payload is copied: deferral outlives the caller's stack frame. C++
* captured the payload in a shared_ptr; C copies the bytes into the queue's own
* arena. This is the one place the core must know a payload's size rather than
* treating it as opaque, and it is why struct dj_event_payload carries one.
*
*   Re-entrancy: process() fixes its prefix length before invoking anything. An
* occurrence enqueued by a handler during processing lands after that prefix and
* is deferred to a later call - it is never dispatched by the call that
* triggered it. The byte arena is a ring that refuses to overwrite bytes
* belonging to an occurrence still in flight, returning D_EVENT_ERR_CAPACITY
* instead, so a re-entrant enqueue cannot corrupt the occurrence that made it.
*
*   Formal correspondence ("Definition of an Event"): immediate fire   delta_rho
* at once      - d_event_dispatcher_fire
*   queue      q in Sigma-hat*              - struct dj_event_queue
*   enqueue    q . (e,a)  (right concat)    - d_event_queue_enqueue
*   process    fold of delta_rho over q,    - d_event_queue_process
*              rho read at processing time
*   merge      rho (+) rho'                 - d_event_dispatcher_merge
*   fused drive hat-h over a trace          - d_event_word_drive
*
*   Deferral coherence law: for a registry held fixed,
*
*       fire(d, k, a)   ==   queue(d, k, a); process(d, 1)
*
*   in verdict, in invocation count, and in handler side effects and their
*   order. The two paths differ only in when the registry is read, so holding
*   it fixed must collapse the difference. This is a conformance test, not a
*   comment.
*
*   Portable across: C99, C11, C17, C23  /  C++11, C++14, C++17, C++20, C++23,
* C++26
*
* HOW TO USE
* ----------
*   Include event.h rather than this header. A dispatcher composes a registry
* and a queue: bind handlers, fire an occurrence now (d_event_dispatcher_fire),
* or queue it and process later.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The knobs of cfg_event_dispatcher.h - the queue, its default capacities and
* its overflow policy, and merging - each described where it is defined.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/event/event_dispatcher_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RESOLVED CONFIGURATION
    ----------------------
2.  THE QUEUE SLOT
    --------------
3.  THE QUEUE
    ---------
4.  ENQUEUE AND PROCESS
    -------------------
5.  QUEUE STATE
    -----------
6.  THE DISPATCHER, THE FACADE
    --------------------------
    1.  The dispatcher and its life
    2.  Subscription
    3.  Delivery
    4.  Queries
7.  LAYOUT ASSERTIONS
    -----------------
*/

#ifndef DJINTERP_C_EVENT_DISPATCHER_COMMON_H
#define DJINTERP_C_EVENT_DISPATCHER_COMMON_H 1

// std
#include <stddef.h>  // size_t, NULL, offsetof
// djinterp
#include "../djinterp.h"                                // framework root
#include "../../config/c/event/cfg_event_dispatcher.h"  // its knobs
#include "./event_common.h"                             // keys, payloads,
                                                        // verdicts
#include "./event_handler_common.h"                     // dj_event_step
#include "./event_table_common.h"                       // dj_event_entry,
                                                        // dj_event_table
#include "./event_registry_common.h"                    // dj_event_registry,
                                                        // dj_dispatch_result
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t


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
//   reads only; resolved in cfg_event_dispatcher.h.

// D_EVENT_QUEUE_DEFAULT_CAPACITY
//   constant: the slots an allocating queue falls back to when given 0.
#define D_EVENT_QUEUE_DEFAULT_CAPACITY                                        \
    ((size_t)D_INTERNAL_EVENT_QUEUE_DEFAULT_CAPACITY)

// D_EVENT_QUEUE_DEFAULT_BYTES
//   constant: the payload arena an allocating queue falls back to when given 0.
#define D_EVENT_QUEUE_DEFAULT_BYTES                                           \
    ((size_t)D_INTERNAL_EVENT_QUEUE_DEFAULT_BYTES)

// D_EVENT_QUEUE_OVERFLOW_REJECT
//   constant: the overflow policy that refuses the new occurrence. The two
// policies are pinned; D_EVENT_QUEUE_OVERFLOW names the one this build uses.
// Enqueue's contract changes with it, so a caller that must not lose an
// occurrence should check for _REJECT rather than assume it.
#define D_EVENT_QUEUE_OVERFLOW_REJECT       0

// D_EVENT_QUEUE_OVERFLOW_DROP_OLDEST
//   constant: the overflow policy that drops the oldest occurrence to make
// room.
#define D_EVENT_QUEUE_OVERFLOW_DROP_OLDEST  1

// D_EVENT_QUEUE_OVERFLOW
//   constant: the overflow policy this build uses.
#define D_EVENT_QUEUE_OVERFLOW                                                \
    D_INTERNAL_EVENT_QUEUE_OVERFLOW


//==============================================================================
// 2.  THE QUEUE SLOT
//==============================================================================

#if (D_INTERNAL_EVENT_QUEUE == 1)

// dj_event_slot
//   struct: one pending occurrence. The payload lives in the queue's byte
// arena and is named by an OFFSET, not a pointer, so the whole queue is
// relocatable and writable to disk as-is (AGENT_README.md section 8).
struct dj_event_slot
{
    dj_event_key key;
    size_t       offset;   // byte offset into the queue arena
    size_t       size;     // payload size in bytes; 0 for an empty payload
    uint32_t     arity;
    uint32_t     flags;    // reserved; must be 0
};


//==============================================================================
// 3.  THE QUEUE
//==============================================================================

// D_EVENT_QUEUE_FLAG_OWNS_STORAGE
//   constant: set when the queue allocated its own slot and byte arenas.
#define D_EVENT_QUEUE_FLAG_OWNS_STORAGE     ((uint32_t)0x00000001u)

// D_EVENT_QUEUE_FLAG_FIXED
//   constant: set when the arenas are caller-provided and may not grow.
#define D_EVENT_QUEUE_FLAG_FIXED            ((uint32_t)0x00000002u)

// dj_event_queue
//   struct: a ring of pending occurrences over a ring of payload bytes.
// `head` is the next slot to process, `tail` the next to fill.
struct dj_event_queue
{
    unsigned char*        bytes;        // payload arena
    struct dj_event_slot* slots;        // slot ring
    size_t                bytes_size;   // arena capacity, in bytes
    size_t                bytes_head;   // first live byte
    size_t                bytes_used;   // live bytes
    size_t                capacity;     // slot capacity
    size_t                head;         // next slot to process
    size_t                count;        // pending occurrences
    uint32_t              flags;        // D_EVENT_QUEUE_FLAG_*
    uint32_t              reserved;     // must be 0
};

/**
 * @brief Initializes a queue over caller-provided storage.
 *
 * @note No allocation; enqueue past either capacity returns
 *       D_EVENT_ERR_CAPACITY.
 *
 * @param[in,out] _queue       the queue.
 * @param[in,out] _slots       the slots' storage, the caller's.
 * @param[in]     _capacity    the slots _slots holds.
 * @param[in,out] _bytes       the payload arena, the caller's.
 * @param[in]     _bytes_size  the payload arena's bytes; 0 for none, which
 *                             leaves a queue that takes empty payloads only.
 * @return D_EVENT_OK; D_EVENT_ERR_NULL for a null queue, or null storage it is
 *         given room in.
 */
int
d_event_queue_init_fixed(
    struct dj_event_queue* _queue,
    struct dj_event_slot*  _slots,
    size_t                 _capacity,
    unsigned char*         _bytes,
    size_t                 _bytes_size
);

#if (D_INTERNAL_EVENT_QUEUE_ALLOC == 1)

/**
 * @brief Initializes an allocating queue.
 *
 * @note A zero argument selects the corresponding D_EVENT_QUEUE_DEFAULT_*.
 *
 * @param[in,out] _queue       the queue.
 * @param[in]     _capacity    the slots it holds; 0 for the default.
 * @param[in]     _bytes_size  the payload arena's bytes; 0 for the default.
 * @return D_EVENT_OK; D_EVENT_ERR_NULL for a null queue; D_EVENT_ERR_ALLOC
 *         when its storage cannot be had.
 */
int
d_event_queue_init(
    struct dj_event_queue* _queue,
    size_t                 _capacity,
    size_t                 _bytes_size
);

#endif  // D_INTERNAL_EVENT_QUEUE_ALLOC

/**
 * @brief Discards every pending occurrence and frees owned storage.
 *
 * @note Refused while the queue is processing: called from one of its own
 *       handlers it does nothing, since the occurrence in flight lives in the
 *       arena. Such a handler clears the queue instead.
 *
 * @param[in,out] _queue  the queue; null is ignored.
 */
void
d_event_queue_dispose(
    struct dj_event_queue* _queue
);

/**
 * @brief Discards every pending occurrence without dispatching it.
 *
 * @note Storage is retained.
 * @note Called from one of the queue's own handlers, it keeps the occurrence
 *       in flight, whose handlers may still read its payload, and discards
 *       the rest, so the running process stops after it.
 *
 * @param[in,out] _queue  the queue; null is ignored.
 */
void
d_event_queue_clear(
    struct dj_event_queue* _queue
);


//==============================================================================
// 4.  ENQUEUE AND PROCESS
//==============================================================================

/**
 * @brief Appends an occurrence of `_key`, copying `_payload.size` bytes from
 *        `_payload.data` into the queue's arena: the right concatenation
 *        q . (e, a).
 *
 * @note A payload of size 0 is valid and copies nothing.
 * @note The registry is not consulted here: binding happens at processing
 *       time.
 * @note Under D_EVENT_QUEUE_OVERFLOW_DROP_OLDEST a full queue drops its
 *       oldest occurrences until the new one fits - but none while it is
 *       processing, and none for a payload larger than the whole arena, or
 *       for a queue with no slots, which no dropping would make room for.
 *
 * @param[in,out] _queue    the queue.
 * @param[in]     _key      the event's key.
 * @param[in]     _payload  the payload.
 * @return D_EVENT_OK, D_EVENT_ERR_NULL, or D_EVENT_ERR_CAPACITY when either
 *         arena is full. On D_EVENT_ERR_CAPACITY nothing is enqueued.
 */
int
d_event_queue_enqueue(
    struct dj_event_queue*  _queue,
    dj_event_key            _key,
    struct dj_event_payload _payload
);

/**
 * @brief Dispatches up to `_max` pending occurrences against `_registry`, in
 *        order, releasing each as it completes.
 *
 * @note `_max` of 0 means every occurrence pending at entry.
 * @note The prefix length is fixed before any handler runs, so occurrences
 *       enqueued re-entrantly are deferred to a later call.
 * @note `_result_out` may be NULL; when supplied it receives the aggregate
 *       over the processed prefix.
 * @note A handler's own call to process the queue it runs from is refused:
 *       it would dispatch the occurrence in flight a second time.
 *
 * @param[in,out] _queue       the queue.
 * @param[in,out] _registry    the registry.
 * @param[in]     _max         the most occurrences to process; 0 for all
 *                             pending at entry.
 * @param[out]    _result_out  the run's result; null when not wanted.
 * @return the number of occurrences processed.
 */
size_t
d_event_queue_process(
    struct dj_event_queue*    _queue,
    struct dj_event_registry* _registry,
    size_t                    _max,
    struct dj_run_result*     _result_out
);

/**
 * @brief D_event_queue_process with `_max` of 0.
 *
 * @param[in,out] _queue       the queue.
 * @param[in,out] _registry    the registry.
 * @param[out]    _result_out  the run's result; null when not wanted.
 * @return the number of occurrences processed.
 */
size_t
d_event_queue_process_all(
    struct dj_event_queue*    _queue,
    struct dj_event_registry* _registry,
    struct dj_run_result*     _result_out
);


//==============================================================================
// 5.  QUEUE STATE
//==============================================================================

/**
 * @brief The occurrences a queue holds.
 *
 * @param[in] _queue  the queue.
 * @return the number.
 */
D_STATIC_INLINE
size_t
d_event_queue_pending(
    const struct dj_event_queue* _queue
)
{
    return (_queue ? _queue->count : 0u);
}

/**
 * @brief Whether no occurrence is queued.
 *
 * @param[in] _queue  the queue.
 * @return true when none is.
 */
D_STATIC_INLINE
bool
d_event_queue_is_empty(
    const struct dj_event_queue* _queue
)
{
    return (d_event_queue_pending(_queue) == 0u);
}

/**
 * @brief The slot at the head of the queue, or NULL when empty.
 *
 * @note The payload it names is readable through d_event_queue_payload.
 *
 * @param[in] _queue  the queue.
 * @return the head slot; null when the queue is empty.
 */
const struct dj_event_slot*
d_event_queue_peek(
    const struct dj_event_queue* _queue
);

/**
 * @brief Resolves a slot's offset against the queue's arena, yielding a
 *        borrowed payload view.
 *
 * @note Valid until the slot is processed or the queue is cleared.
 *
 * @param[in] _queue  the queue.
 * @param[in] _slot   a slot of the queue.
 * @return the payload view, borrowed.
 */
struct dj_event_payload
d_event_queue_payload(
    const struct dj_event_queue* _queue,
    const struct dj_event_slot*  _slot
);

/**
 * @brief The queue's total byte footprint including owned storage.
 *
 * @param[in] _queue  the queue.
 * @return the bytes, owned storage included.
 */
size_t
d_event_queue_footprint(
    const struct dj_event_queue* _queue
);

#endif  // D_INTERNAL_EVENT_QUEUE


//==============================================================================
// 6.  THE DISPATCHER, THE FACADE
//==============================================================================

// 6.1    The dispatcher and its life
//------------------------------------------------------------------------------
// dj_event_dispatcher
//   struct: the unified front end - a registry composed with a queue. It
// adds no state of its own beyond the two, so a C++ wrapper would add none; the
// C++ DEventDispatcher is not one, but a dispatcher of its own.
//   This is the successor to the pre-core `struct dj_event_handler`. The
// rename is not cosmetic: "handler" now names the STEP primitive, per the
// note, and the facade needed a different word.
//   LAYOUT NOTE: the queue member is present only when deferral is compiled
// in. This is the one knob in the subframework that changes a shared struct,
// and goals section 4 sanctions it - "representation is a policy, not a
// type". Both languages read the same knob, so C and C++ never disagree; two
// differently-configured BUILDS do, which is what D_INTERNAL_EVENT_LAYOUT_ID
// in cfg_event.h exists to stamp and detect.
struct dj_event_dispatcher
{
    struct dj_event_registry registry;

#if (D_INTERNAL_EVENT_QUEUE == 1)
    struct dj_event_queue    queue;
#endif
};

#if (D_INTERNAL_EVENT_QUEUE == 1)
/**
 * @brief Initializes a dispatcher over caller-provided storage for both the
 *        table and the queue. No allocation anywhere.
 *
 * @param[in,out] _dispatcher     the dispatcher.
 * @param[in]     _entries        the entries' storage, the caller's.
 * @param[in]     _capacity       the entries _entries holds.
 * @param[in]     _bucket_head    each bucket's first entry, the caller's
 *                                storage.
 * @param[in]     _bucket_tail    each bucket's last entry, the caller's
 *                                storage.
 * @param[in]     _bucket_count   the buckets _bucket_head and _bucket_tail
 *                                hold.
 * @param[in]     _slots          the slots' storage, the caller's.
 * @param[in]     _slot_capacity  the slots _slots holds.
 * @param[in]     _bytes          the payload arena, the caller's.
 * @param[in]     _bytes_size     the payload arena's bytes.
 * @return D_EVENT_OK; D_EVENT_ERR_NULL for a null argument; else as the
 *         table's and the queue's initializers.
 */
int
d_event_dispatcher_init_fixed(
    struct dj_event_dispatcher* _dispatcher,
    struct dj_event_entry*      _entries,
    size_t                      _capacity,
    uint32_t*                   _bucket_head,
    uint32_t*                   _bucket_tail,
    size_t                      _bucket_count,
    struct dj_event_slot*       _slots,
    size_t                      _slot_capacity,
    unsigned char*              _bytes,
    size_t                      _bytes_size
);

#else
/**
 * @brief Initializes a dispatcher over caller-provided storage for the
 *        table; this build has no queue. No allocation anywhere.
 *
 * @param[in,out] _dispatcher    the dispatcher.
 * @param[in]     _entries       the entries' storage, the caller's.
 * @param[in]     _capacity      the entries _entries holds.
 * @param[in]     _bucket_head   each bucket's first entry, the caller's
 *                               storage.
 * @param[in]     _bucket_tail   each bucket's last entry, the caller's
 *                               storage.
 * @param[in]     _bucket_count  the buckets _bucket_head and _bucket_tail
 *                               hold.
 * @return D_EVENT_OK; D_EVENT_ERR_NULL for a null argument; else as the
 *         table's and the queue's initializers.
 */
int
d_event_dispatcher_init_fixed(
    struct dj_event_dispatcher* _dispatcher,
    struct dj_event_entry*      _entries,
    size_t                      _capacity,
    uint32_t*                   _bucket_head,
    uint32_t*                   _bucket_tail,
    size_t                      _bucket_count
);

#endif

#if (D_INTERNAL_EVENT_TABLE_ALLOC == 1)
/**
 * @brief Initializes an allocating dispatcher. A zero argument selects the
 *        corresponding default.
 *
 * @param[in,out] _dispatcher         the dispatcher.
 * @param[in]     _listener_capacity  the handlers it holds; 0 for the
 *                                    default.
 * @param[in]     _bucket_count       the buckets; 0 for the default.
 * @param[in]     _queue_capacity     the queue's slots; 0 for the default.
 * @param[in]     _queue_bytes        the queue's payload arena; 0 for the
 *                                    default.
 * @return D_EVENT_OK; D_EVENT_ERR_NULL for a null dispatcher;
 *         D_EVENT_ERR_ALLOC when its storage cannot be had.
 */
int
d_event_dispatcher_init(
    struct dj_event_dispatcher* _dispatcher,
    size_t                      _listener_capacity,
    size_t                      _bucket_count,
    size_t                      _queue_capacity,
    size_t                      _queue_bytes
);

#endif

/**
 * @brief Releases the queue and the registry.
 *
 * @param[in,out] _dispatcher  the dispatcher.
 */
void
d_event_dispatcher_dispose(
    struct dj_event_dispatcher* _dispatcher
);

// 6.2    Subscription
//------------------------------------------------------------------------------
/**
 * @brief Binds a handler for `_key`.
 *
 * @note Forwards to the registry.
 *
 * @param[in,out] _dispatcher  the dispatcher.
 * @param[in]     _key         the event's key.
 * @param[in]     _step        the handler's step.
 * @param[in]     _state_free  frees the step's state when the handler goes;
 *                             null for none.
 * @param[out]    _id_out      the handler's id; null when not wanted.
 * @return D_EVENT_OK; D_EVENT_ERR_NULL for a null dispatcher; else as
 *         d_event_registry_bind.
 */
int
d_event_dispatcher_bind(
    struct dj_event_dispatcher* _dispatcher,
    dj_event_key                _key,
    struct dj_event_step        _step,
    fn_free                     _state_free,
    dj_handler_id*              _id_out
);

/**
 * @brief Removes the handler named by `_id`.
 *
 * @param[in,out] _dispatcher  the dispatcher.
 * @param[in]     _id          the handler's id.
 * @return D_EVENT_OK; D_EVENT_ERR_NULL for a null dispatcher; else as
 *         d_event_registry_unbind.
 */
int
d_event_dispatcher_unbind(
    struct dj_event_dispatcher* _dispatcher,
    dj_handler_id               _id
);

/**
 * @brief Flips the mask for `_id`.
 *
 * @note Result convention as for d_event_table_enable.
 *
 * @param[in,out] _dispatcher  the dispatcher.
 * @param[in]     _id          the handler's id.
 * @return D_EVENT_ERR_NULL for a null dispatcher; else as
 *         d_event_table_enable.
 */
int
d_event_dispatcher_enable(
    struct dj_event_dispatcher* _dispatcher,
    dj_handler_id               _id
);

/**
 * @brief Flips the mask off for `_id`.
 *
 * @param[in,out] _dispatcher  the dispatcher.
 * @param[in]     _id          the handler's id.
 * @return D_EVENT_ERR_NULL for a null dispatcher; else as
 *         d_event_table_disable.
 */
int
d_event_dispatcher_disable(
    struct dj_event_dispatcher* _dispatcher,
    dj_handler_id               _id
);

/**
 * @brief True if the handler exists and its mask is on.
 *
 * @param[in] _dispatcher  the dispatcher.
 * @param[in] _id          the handler's id.
 * @return true when the handler exists and its mask is on; false for a null
 *         dispatcher.
 */
bool
d_event_dispatcher_is_enabled(
    const struct dj_event_dispatcher* _dispatcher,
    dj_handler_id                     _id
);

/**
 * @brief True if a handler with `_id` is bound.
 *
 * @param[in] _dispatcher  the dispatcher.
 * @param[in] _id          the handler's id.
 * @return true when a handler with the id is bound; false for a null
 *         dispatcher.
 */
bool
d_event_dispatcher_contains(
    const struct dj_event_dispatcher* _dispatcher,
    dj_handler_id                     _id
);

// 6.3    Delivery
//------------------------------------------------------------------------------
/**
 * @brief Dispatches one occurrence immediately against the current registry.
 *
 * @note Note the changed contract: the pre-core d_event_handler_fire_event
 *       returned ssize_t - 1 for "a listener ran", 0 for "none or disabled",
 *       -1 for a null argument - which conflated a formal outcome with a
 *       mechanical one. It now returns the enriched (count, verdict) result,
 *       and a null argument yields d_dispatch_result_empty(); callers needing
 *       to distinguish a bad argument check their own pointers, which they can
 *       do without dispatching.
 *
 * @param[in,out] _dispatcher  the dispatcher.
 * @param[in]     _key         the event's key.
 * @param[in,out] _payload     the payload.
 * @return the dispatch's result: the handlers invoked and the verdict.
 */
struct dj_dispatch_result
d_event_dispatcher_fire(
    struct dj_event_dispatcher* _dispatcher,
    dj_event_key                _key,
    void*                       _payload
);

#if (D_INTERNAL_EVENT_QUEUE == 1)

/**
 * @brief Defers one occurrence, copying its payload.
 *
 * @param[in,out] _dispatcher  the dispatcher.
 * @param[in]     _key         the event's key.
 * @param[in]     _payload     the payload.
 * @return D_EVENT_OK; D_EVENT_ERR_NULL for a null dispatcher; else as
 *         d_event_queue_enqueue.
 */
int
d_event_dispatcher_queue(
    struct dj_event_dispatcher* _dispatcher,
    dj_event_key                _key,
    struct dj_event_payload     _payload
);

/**
 * @brief Processes up to `_max` deferred occurrences.
 *
 * @note 0 means all pending at entry.
 *
 * @param[in,out] _dispatcher  the dispatcher.
 * @param[in]     _max         the most occurrences to process; 0 for all
 *                             pending at entry.
 * @param[out]    _result_out  the run's result; null when not wanted.
 * @return the number of occurrences processed.
 */
size_t
d_event_dispatcher_process(
    struct dj_event_dispatcher* _dispatcher,
    size_t                      _max,
    struct dj_run_result*       _result_out
);

/**
 * @brief Processes every occurrence pending at entry.
 *
 * @param[in,out] _dispatcher  the dispatcher.
 * @param[out]    _result_out  the run's result; null when not wanted.
 * @return the number of occurrences processed.
 */
size_t
d_event_dispatcher_process_all(
    struct dj_event_dispatcher* _dispatcher,
    struct dj_run_result*       _result_out
);

#endif  // D_INTERNAL_EVENT_QUEUE

#if (D_INTERNAL_EVENT_REGISTRY_RUN == 1)

/**
 * @brief Folds dispatch over a homogeneous trace.
 *
 * @note Trace arguments as for d_event_registry_run.
 *
 * @param[in,out] _dispatcher  the dispatcher.
 * @param[in]     _key         the event's key.
 * @param[in,out] _first       the first occurrence's payload.
 * @param[in]     _stride      the bytes from one occurrence's payload to the
 *                             next.
 * @param[in]     _count       how many.
 * @return the run's result.
 */
struct dj_run_result
d_event_dispatcher_run(
    struct dj_event_dispatcher* _dispatcher,
    dj_event_key                _key,
    void*                       _first,
    size_t                      _stride,
    size_t                      _count
);

#endif  // D_INTERNAL_EVENT_REGISTRY_RUN

#if (D_INTERNAL_EVENT_REGISTRY_STAGING == 1)

/**
 * @brief Stages the static word for `_key` into a fused word.
 *
 * @param[in]  _dispatcher  the dispatcher.
 * @param[in]  _key         the event's key.
 * @param[out] _word_out    the word.
 * @return D_EVENT_OK; D_EVENT_ERR_NULL for a null argument; D_EVENT_ERR_STATE
 *         where compiling is not built; else as d_event_registry_compile.
 */
int
d_event_dispatcher_compile(
    const struct dj_event_dispatcher* _dispatcher,
    dj_event_key                      _key,
    struct dj_event_word*             _word_out
);

#endif  // D_INTERNAL_EVENT_REGISTRY_STAGING

#if (D_INTERNAL_EVENT_DISPATCHER_MERGE == 1)

/**
 * @brief Merges another dispatcher's registry into this one.
 *
 * @note The other's queue is not merged: a pending occurrence belongs to the
 *       dispatcher that accepted it, and moving one would change when it is
 *       delivered.
 *
 * @param[in,out] _dispatcher  the dispatcher.
 * @param[in]     _other       the one merged in, left as it was.
 * @param[out]    _merged_out  how many entries were merged; null when not
 *                             wanted.
 * @return D_EVENT_OK; D_EVENT_ERR_NULL for a null dispatcher on either side,
 *         with the count asked for set to 0; else as d_event_table_merge.
 */
int
d_event_dispatcher_merge(
    struct dj_event_dispatcher*       _dispatcher,
    const struct dj_event_dispatcher* _other,
    size_t*                           _merged_out
);

#endif  // D_INTERNAL_EVENT_DISPATCHER_MERGE

// 6.4    Queries
//------------------------------------------------------------------------------
/**
 * @brief Total bound handlers.
 *
 * @param[in] _dispatcher  the dispatcher.
 * @return the bound handlers.
 */
size_t
d_event_dispatcher_handler_count(
    const struct dj_event_dispatcher* _dispatcher
);

/**
 * @brief Bound handlers whose mask is on.
 *
 * @param[in] _dispatcher  the dispatcher.
 * @return the bound handlers whose mask is on.
 */
size_t
d_event_dispatcher_enabled_count(
    const struct dj_event_dispatcher* _dispatcher
);

/**
 * @brief The length of the word for one key.
 *
 * @param[in] _dispatcher  the dispatcher.
 * @param[in] _key         the event's key.
 * @return the word's length.
 */
size_t
d_event_dispatcher_handler_count_for(
    const struct dj_event_dispatcher* _dispatcher,
    dj_event_key                      _key
);

#if (D_INTERNAL_EVENT_QUEUE == 1)
/**
 * @brief Occurrences awaiting processing.
 *
 * @param[in] _dispatcher  the dispatcher.
 * @return the occurrences pending.
 */
size_t
d_event_dispatcher_pending(
    const struct dj_event_dispatcher* _dispatcher
);

#endif

/**
 * @brief Total byte footprint including owned storage.
 *
 * @param[in] _dispatcher  the dispatcher.
 * @return the bytes, owned storage included.
 */
size_t
d_event_dispatcher_footprint(
    const struct dj_event_dispatcher* _dispatcher
);


//==============================================================================
// 7.  LAYOUT ASSERTIONS
//==============================================================================

#if (D_INTERNAL_EVENT_ASSERT_SIZES == 1)

#if (D_INTERNAL_EVENT_QUEUE == 1)
    D_STATIC_ASSERT(sizeof(struct dj_event_slot) == 32,
                    "dj_event_slot layout drift");
    D_STATIC_ASSERT(sizeof(struct dj_event_queue) == 72,
                    "dj_event_queue layout drift");
    D_STATIC_ASSERT(sizeof(struct dj_event_dispatcher) == 152,
                    "dj_event_dispatcher layout drift");
    D_STATIC_ASSERT(sizeof(struct dj_event_dispatcher) ==
                    ( sizeof(struct dj_event_registry) +
                      sizeof(struct dj_event_queue) ),
                    "the dispatcher must add no state of its own");
#else
    D_STATIC_ASSERT(sizeof(struct dj_event_dispatcher) ==
                    sizeof(struct dj_event_registry),
                    "without deferral the dispatcher is exactly a registry");
#endif

#endif  // D_INTERNAL_EVENT_ASSERT_SIZES

#if (D_INTERNAL_EVENT_ASSERT_LAYOUT == 1)

#if (D_INTERNAL_EVENT_QUEUE == 1)
D_STATIC_ASSERT(offsetof(struct dj_event_slot,
                         key) == 0,
                "dj_event_slot field drift");
D_STATIC_ASSERT(offsetof(struct dj_event_queue,
                         bytes) == 0,
                "dj_event_queue field drift");
#endif
D_STATIC_ASSERT(offsetof(struct dj_event_dispatcher,
                         registry) == 0,
                "dj_event_dispatcher field drift");

#endif  // D_INTERNAL_EVENT_ASSERT_LAYOUT

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_EVENT_DISPATCHER_COMMON_H
