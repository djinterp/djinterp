/*******************************************************************************
* djinterp [event]                                       event_registry_common.h
*
*   The registry and its folds - the shared C core (tier 0): the subscription
* layer: a registry rho is a table read as a family of words indexed by kappa.
* This header declares the two folds the note defines - dispatch (the inner fold
* of seq over the masked word, for one occurrence) and run (the outer fold of
* dispatch over a homogeneous trace) - together with their enriched results and
* the staging operation that evaluates a static word once into a single closed
* step.
*
*   Dispatch and the fused word share one fold, d_event_step_fold, rather than
* each carrying its own loop. That is deliberate: the fused/erased coherence
* law says the two paths agree, and the cheapest way to keep a law true is to
* leave only one thing that could break it.
*
*   Formal correspondence ("Definition of an Event"): registry  rho in prod_e
* H_e*  - struct dj_event_registry
*   dispatch  delta_rho           - d_event_registry_dispatch: the inner fold
*                                    of seq over mask_m(rho_e)
*   run       run_rho             - d_event_registry_run: the outer fold over
*                                    a trace
*   enriched dispatch (count, P)  - struct dj_dispatch_result
*   merge     rho (+) rho'        - d_event_registry_merge
*   staging   hat-h, once         - d_event_registry_compile -> dj_event_word
*
*   Snapshot semantics: dispatch folds the word in force at the start of the
* occurrence. A handler that binds or unbinds during its own dispatch does not
* change the word being folded; the edit is visible to the next occurrence.
* compile() takes the snapshot earlier still - at compile time - so a
* dj_event_word is unaffected by every later registry edit. Binding time is the
* whole difference between the two paths, and it is the reason drive() and run()
* are separate calls.
*
*   Portable across: C99, C11, C17, C23  /  C++11, C++14, C++17, C++20, C++23,
* C++26
*
* HOW TO USE
* ----------
*   Include event.h rather than this header. A registry is a table handlers are
* bound in and dispatched through: d_event_registry_dispatch folds a key's word
* over one occurrence, d_event_registry_run over a trace, and the staging
* functions compile a word for the fused path.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The knobs of cfg_event_registry.h - run, staging and merge - each described
* where it is defined.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/event/event_registry_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ENRICHED RESULTS
    ----------------
2.  THE REGISTRY
    ------------
3.  BIND
    ----
4.  DISPATCH, THE INNER FOLD
    ------------------------
5.  RUN, THE OUTER FOLD
    -------------------
6.  STAGING, THE FUSED WORD
    -----------------------
7.  LAYOUT ASSERTIONS
    -----------------
*/

#ifndef DJINTERP_C_EVENT_REGISTRY_COMMON_H
#define DJINTERP_C_EVENT_REGISTRY_COMMON_H 1

// std
#include <stddef.h>  // size_t, NULL, offsetof
// djinterp
#include "../djinterp.h"                              // framework root
#include "../../config/c/event/cfg_event_registry.h"  // the registry's knobs
#include "./event_common.h"                           // keys, payloads,
                                                      // verdicts
#include "./event_handler_common.h"                   // dj_event_step
#include "./event_table_common.h"                     // dj_event_entry,
                                                      // dj_event_table
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // int32_t, uint32_t


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  ENRICHED RESULTS
//==============================================================================

// dj_dispatch_result
//   struct: the result of dispatching one occurrence - the pair
// (count, final verdict). Evaluating dispatch in the product with (N, +)
// counts the letters actually invoked; `outcome` is the verdict of the folded
// word. `outcome` is int32_t carrying a pinned D_VERDICT_* code, not an enum,
// because the record's byte layout is part of the wire format.
struct dj_dispatch_result
{
    size_t  invoked;
    int32_t outcome;
    int32_t reserved;   // must be 0
};

// dj_run_result
//   struct: the aggregate of folding dispatch over a trace.
struct dj_run_result
{
    size_t occurrences;
    size_t handlers_invoked;
    size_t consumed_count;
};

// dj_drive_result
//   struct: the aggregate of driving a trace through a fused word. The fused
// path is deliberately NOT instrumented per handler - that is the erased
// path's role - so only occurrence and consume counts are reported.
struct dj_drive_result
{
    size_t occurrences;
    size_t consumed_count;
};

/**
 * @brief Whether one of an occurrence's handlers consumed it.
 *
 * @param[in] _result  the dispatch's result.
 * @return true when one did.
 */
D_STATIC_INLINE
bool
d_dispatch_result_consumed(
    const struct dj_dispatch_result* _result
)
{
    return ( (_result != NULL) &&
             D_VERDICT_IS_CONSUMED(_result->outcome) );
}

/**
 * @brief The result of dispatching against an empty word: zero invocations,
 *        verdict pass.
 *
 * @return the result.
 *
 * This is what dispatch returns for a key with no handlers, and it is not an
 * error: an alphabet summand with no subscribers is a well-formed state.
 */
D_STATIC_INLINE
struct dj_dispatch_result
d_dispatch_result_empty(void)
{
    struct dj_dispatch_result result;  // filled below before it is read

    result.invoked  = 0u;
    result.outcome  = (int32_t)D_VERDICT_PASS;
    result.reserved = 0;

    return result;
}


//==============================================================================
// 2.  THE REGISTRY
//==============================================================================

// dj_event_registry
//   struct: the registry rho. It is exactly one table; the type exists so
// that "the store" and "the thing you fold" are separately nameable. (The C++
// DEventRegistry does not contain one: it has a set of fields of its own.)
struct dj_event_registry
{
    struct dj_event_table table;
};

/**
 * @brief Initializes a registry over caller-provided table storage.
 *
 * @note No allocation. Arguments as for d_event_table_init_fixed.
 *
 * @param[in,out] _registry      the registry.
 * @param[in,out] _entries       the entries' storage, the caller's.
 * @param[in]     _capacity      the entries it holds.
 * @param[in,out] _bucket_head   each bucket's first entry, the caller's
 *                               storage.
 * @param[in,out] _bucket_tail   each bucket's last entry, the caller's
 *                               storage.
 * @param[in]     _bucket_count  the buckets they hold; at least one.
 * @return D_EVENT_ERR_NULL for a null registry; else as
 *         d_event_table_init_fixed.
 */
int
d_event_registry_init_fixed(
    struct dj_event_registry* _registry,
    struct dj_event_entry*    _entries,
    size_t                    _capacity,
    uint32_t*                 _bucket_head,
    uint32_t*                 _bucket_tail,
    size_t                    _bucket_count
);

/**
 * @brief Initializes an allocating registry.
 *
 * @note A zero argument selects the corresponding default.
 *
 * @param[in,out] _registry      the registry.
 * @param[in]     _capacity      the entries it holds; 0 for the default.
 * @param[in]     _bucket_count  the buckets; 0 for the default.
 * @return D_EVENT_ERR_NULL for a null registry; D_EVENT_ERR_STATE where
 *         allocating is not built; else as d_event_table_init.
 */
int
d_event_registry_init(
    struct dj_event_registry* _registry,
    size_t                    _capacity,
    size_t                    _bucket_count
);

/**
 * @brief Releases the registry's table.
 *
 * @param[in,out] _registry  the registry.
 */
void
d_event_registry_dispose(
    struct dj_event_registry* _registry
);

/**
 * @brief The registry's table.
 *
 * @param[in] _registry  the registry.
 * @return the table.
 */
D_STATIC_INLINE
struct dj_event_table*
d_event_registry_table(
    struct dj_event_registry* _registry
)
{
    return (_registry ? &_registry->table : NULL);
}

/**
 * @brief The registry's table, const.
 *
 * @param[in] _registry  the registry.
 * @return the table.
 */
D_STATIC_INLINE
const struct dj_event_table*
d_event_registry_table_const(
    const struct dj_event_registry* _registry
)
{
    return (_registry ? &_registry->table : NULL);
}


//==============================================================================
// 3.  BIND
//==============================================================================

/**
 * @brief Appends a letter to the word for `_key`.
 *
 * @note Forwards to d_event_table_bind; declared here so that a caller working
 *       against the registry never needs to reach for the table.
 *
 * @param[in,out] _registry    the registry.
 * @param[in]     _key         the event's key.
 * @param[in]     _step        the handler's step.
 * @param[in]     _state_free  frees the step's state when the handler goes;
 *                             null for none.
 * @param[out]    _id_out      the handler's id; null when not wanted.
 * @return D_EVENT_ERR_NULL for a null registry; else as d_event_table_bind.
 */
int
d_event_registry_bind(
    struct dj_event_registry* _registry,
    dj_event_key              _key,
    struct dj_event_step      _step,
    fn_free                   _state_free,
    dj_handler_id*            _id_out
);

/**
 * @brief Removes the letter named by `_id`.
 *
 * @param[in,out] _registry  the registry.
 * @param[in]     _id        the handler's id.
 * @return D_EVENT_ERR_NULL for a null registry; else as d_event_table_unbind.
 */
int
d_event_registry_unbind(
    struct dj_event_registry* _registry,
    dj_handler_id             _id
);

#if (D_INTERNAL_EVENT_REGISTRY_MERGE == 1)

/**
 * @brief Pointwise concatenation rho (+) rho'.
 *
 * @note Forwards to d_event_table_merge; the empty registry is the identity.
 *
 * @param[in,out] _registry    the registry.
 * @param[in]     _other       the one merged in, left as it was.
 * @param[out]    _merged_out  how many entries were merged; null when not
 *                             wanted.
 * @return D_EVENT_ERR_NULL for a null argument; else as d_event_table_merge.
 */
int
d_event_registry_merge(
    struct dj_event_registry*       _registry,
    const struct dj_event_registry* _other,
    size_t*                         _merged_out
);

#endif  // D_INTERNAL_EVENT_REGISTRY_MERGE


//==============================================================================
// 4.  DISPATCH, THE INNER FOLD
//==============================================================================

/**
 * @brief Evaluates the effective word for `_key` over one occurrence.
 *
 * @note Enabled letters are invoked in word order; disabled letters are masked
 *       out and act as skip; the first consume cuts off the remainder.
 * @note `_payload` points at the packed payload block A_e and may be NULL for
 *       an event of arity 0. It is passed through untouched: the core never
 *       reads it.
 *
 * @param[in,out] _registry  the registry.
 * @param[in]     _key       the event's key.
 * @param[in,out] _payload   the payload.
 * @return the dispatch's result: the handlers invoked and the verdict.
 */
struct dj_dispatch_result
d_event_registry_dispatch(
    struct dj_event_registry* _registry,
    dj_event_key              _key,
    void*                     _payload
);

/**
 * @brief Dispatch spelled over an occurrence pair (e, a) rather than a loose
 *        key and pointer.
 *
 * @note Equivalent to d_event_registry_dispatch(r, o->key, o->payload.data).
 *
 * @param[in,out] _registry    the registry.
 * @param[in]     _occurrence  the occurrence.
 * @return the dispatch's result: the handlers invoked and the verdict.
 */
struct dj_dispatch_result
d_event_registry_dispatch_occurrence(
    struct dj_event_registry*         _registry,
    const struct dj_event_occurrence* _occurrence
);


//==============================================================================
// 5.  RUN, THE OUTER FOLD
//==============================================================================

#if (D_INTERNAL_EVENT_REGISTRY_RUN == 1)

/**
 * @brief Folds dispatch over a homogeneous trace of `_key` occurrences.
 *
 * @note The trace is a contiguous array of payload blocks - `_first` is the
 *       base, `_stride` the distance between consecutive blocks, `_count`
 *       their number - which is the C spelling of the C++ [first, last)
 *       iterator pair.
 * @note Each block is dispatched in place, so a handler taking a mutable
 *       payload mutates the caller's array. That differs from the C++ face,
 *       which copied each element per occurrence; the copy is a C++
 *       convenience that requires a copy constructor, so it belongs in the
 *       face and not in the core. A caller wanting per-occurrence isolation
 *       copies into a scratch block and dispatches that.
 *
 * @param[in,out] _registry  the registry.
 * @param[in]     _key       the event's key.
 * @param[in,out] _first     the first occurrence's payload.
 * @param[in]     _stride    the bytes from one occurrence's payload to the
 *                           next.
 * @param[in]     _count     how many.
 * @return the run's result.
 */
struct dj_run_result
d_event_registry_run(
    struct dj_event_registry* _registry,
    dj_event_key              _key,
    void*                     _first,
    size_t                    _stride,
    size_t                    _count
);

#endif  // D_INTERNAL_EVENT_REGISTRY_RUN


//==============================================================================
// 6.  STAGING, THE FUSED WORD
//==============================================================================

#if (D_INTERNAL_EVENT_REGISTRY_STAGING == 1)

// D_EVENT_WORD_FLAG_OWNS_STORAGE
//   constant: set when the word allocated its own step array.
#define D_EVENT_WORD_FLAG_OWNS_STORAGE      ((uint32_t)0x00000001u)

// dj_event_word
//   struct: a static registry word for one key, evaluated once into a single
// closed step (hat-h). Holds a snapshot of the enabled letters, in order,
// taken at compile time; folding it costs no table lookup and no re-reading
// of the registry.
//   A dj_event_word does NOT track the registry. Later binds, unbinds, and
// mask changes are invisible to it. That is the point of staging, and it is
// also the precondition the coherence law attaches to: the law holds for a
// registry held fixed between the snapshot and the runs.
struct dj_event_word
{
    struct dj_event_step* steps;
    size_t                count;
    size_t                capacity;
    dj_event_key          key;
    uint32_t              flags;
    uint32_t              reserved;   // must be 0
};

/**
 * @brief Snapshots the enabled letters of the word for `_key` into
 *        caller-provided step storage.
 *
 * @note No allocation.
 * @note `_steps` must hold `_capacity` steps. If the word is longer than
 *       `_capacity` the snapshot is truncated and D_EVENT_ERR_CAPACITY is
 *       returned with `_word_out` holding the prefix that fitted - a truncated
 *       word is a different word, so this is a mechanical failure the caller
 *       must not ignore.
 *
 * @param[in]     _registry  the registry.
 * @param[in]     _key       the event's key.
 * @param[in,out] _steps     the steps; may be null when _capacity is 0.
 * @param[in]     _capacity  the steps it holds; 0 for none, so that only an
 *                           empty word fits.
 * @param[out]    _word_out  the word.
 * @return D_EVENT_OK, D_EVENT_ERR_NULL, or D_EVENT_ERR_CAPACITY.
 */
int
d_event_registry_compile_into(
    const struct dj_event_registry* _registry,
    dj_event_key                    _key,
    struct dj_event_step*           _steps,
    size_t                          _capacity,
    struct dj_event_word*           _word_out
);

#if (D_INTERNAL_EVENT_REGISTRY_STAGING_ALLOC == 1)

/**
 * @brief As d_event_registry_compile_into, but the word allocates and owns its
 *        step array.
 *
 * @note Release it with d_event_word_dispose.
 *
 * @param[in]  _registry  the registry.
 * @param[in]  _key       the event's key.
 * @param[out] _word_out  the word.
 * @return D_EVENT_OK; D_EVENT_ERR_NULL for a null argument; D_EVENT_ERR_ALLOC
 *         when the word's storage cannot be had.
 */
int
d_event_registry_compile(
    const struct dj_event_registry* _registry,
    dj_event_key                    _key,
    struct dj_event_word*           _word_out
);

#endif  // D_INTERNAL_EVENT_REGISTRY_STAGING_ALLOC

/**
 * @brief Releases a word's step array if it owns one.
 *
 * @note Safe on a zeroed word and safe to call twice.
 *
 * @param[in,out] _word  the word.
 */
void
d_event_word_dispose(
    struct dj_event_word* _word
);

/**
 * @brief The number of letters fused into a word.
 *
 * @param[in] _word  the word.
 * @return the number.
 */
D_STATIC_INLINE
size_t
d_event_word_size(
    const struct dj_event_word* _word
)
{
    return (_word ? _word->count : 0u);
}

/**
 * @brief Folds the snapshotted word over one payload block, stopping at the
 *        first consume.
 *
 * @note `_invoked_out` may be NULL.
 *
 * @param[in]     _word         the word.
 * @param[in,out] _payload      the payload.
 * @param[out]    _invoked_out  how many handlers ran; null when not wanted.
 * @return the pinned verdict code.
 */
int32_t
d_event_word_run_one(
    const struct dj_event_word* _word,
    void*                       _payload,
    size_t*                     _invoked_out
);

/**
 * @brief Runs a homogeneous trace through the fused word as a single loop -
 *        the fused path's outer fold.
 *
 * @note Trace arguments as for d_event_registry_run.
 * @note Coherence law: for a registry rho held fixed - no bind, unbind,
 *       enable, or disable between the snapshot and the runs -
 *     d_event_registry_compile(&rho, k, &w);
 *     d_event_word_drive(&w, first, stride, n).occurrences
 *         == d_event_registry_run(&rho, k, first, stride, n).occurrences
 *     d_event_word_drive(&w, first, stride, n).consumed_count
 *         == d_event_registry_run(&rho, k, first, stride, n).consumed_count
 * @note With identical per-occurrence side effects in identical order. This is
 *       the operational form of the fused/erased coherence proposition and the
 *       contract any fused build must preserve.
 *
 * @param[in]     _word    the word.
 * @param[in,out] _first   the first occurrence's payload.
 * @param[in]     _stride  the bytes from one occurrence's payload to the next.
 * @param[in]     _count   how many.
 * @return the run's result.
 */
struct dj_drive_result
d_event_word_drive(
    const struct dj_event_word* _word,
    void*                       _first,
    size_t                      _stride,
    size_t                      _count
);

#endif  // D_INTERNAL_EVENT_REGISTRY_STAGING


//==============================================================================
// 7.  LAYOUT ASSERTIONS
//==============================================================================

#if (D_INTERNAL_EVENT_ASSERT_SIZES == 1)

    D_STATIC_ASSERT(sizeof(struct dj_dispatch_result) == 16,
                    "dj_dispatch_result layout drift");
#if (D_INTERNAL_EVENT_REGISTRY_RUN == 1)
    D_STATIC_ASSERT(sizeof(struct dj_run_result) == 24,
                    "dj_run_result layout drift");
#endif
#if (D_INTERNAL_EVENT_REGISTRY_STAGING == 1)
    D_STATIC_ASSERT(sizeof(struct dj_drive_result) == 16,
                    "dj_drive_result layout drift");
#endif
    D_STATIC_ASSERT(sizeof(struct dj_event_registry) == 80,
                    "dj_event_registry layout drift");
#if (D_INTERNAL_EVENT_REGISTRY_STAGING == 1)
    D_STATIC_ASSERT(sizeof(struct dj_event_word) == 40,
                    "dj_event_word layout drift");
#endif
    D_STATIC_ASSERT(sizeof(struct dj_event_registry) ==
                    sizeof(struct dj_event_table),
                    "the registry must add no state to the table");

#endif  // D_INTERNAL_EVENT_ASSERT_SIZES

#if (D_INTERNAL_EVENT_ASSERT_LAYOUT == 1)

D_STATIC_ASSERT(offsetof(struct dj_dispatch_result,
                         invoked) == 0,
                "dj_dispatch_result field drift");
D_STATIC_ASSERT(offsetof(struct dj_event_registry,
                         table) == 0,
                "dj_event_registry field drift");
#if (D_INTERNAL_EVENT_REGISTRY_STAGING == 1)
D_STATIC_ASSERT(offsetof(struct dj_event_word,
                         steps) == 0,
                "dj_event_word field drift");
#endif

#endif  // D_INTERNAL_EVENT_ASSERT_LAYOUT

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_EVENT_REGISTRY_COMMON_H
