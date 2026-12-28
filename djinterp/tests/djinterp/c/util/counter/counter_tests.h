/*******************************************************************************
* djinterp [utility]                                             counter_tests.h
*
* The counter family's suite in DTest's C face (modules/test/c/test_suite.h):
* counter.h's types and their unbounded and bounded counters,
* counter_atomic.h's lock-free kind, counter_mutex.h's guarded kind,
* counter_event.h's bindings, and counter.h's interface over any counter, one
* block each.
*   Most tests run once per type: a test X-macro, D_TESTS_COUNTER_TYPES, adds
* each type's limits to counter.h's rows, and a test made from it is a helper
* per type that a row calls for every type in turn, so a failure names the
* type it failed on.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/counter/counter_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FIXTURE
    -------
    1.  The types, with their limits
         1.  D_TESTS_COUNTER_TYPES
         2.  D_TESTS_COUNTER_ATOMIC_TYPES
    2.  Threads
         1.  D_TESTS_COUNTER_THREADS
         2.  d_tests_counter_run_threads (counter_tests_atomic.c)
2.  TESTS
    -----
    1.  The types (counter_tests_type.c)
    2.  Unbounded (counter_tests_unbounded.c)
    3.  Bounded (counter_tests_bounded.c)
    4.  The atomic kind (counter_tests_atomic.c)
    5.  The guarded kind (counter_tests_mutex.c)
    6.  Events (counter_tests_event.c)
    7.  Any counter (counter_tests_ref.c)
3.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_UTIL_COUNTER_TESTS_H
#define DJINTERP_TESTS_C_UTIL_COUNTER_TESTS_H 1

// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
#include "../../../../../inc/djinterp/c/sync/dmutex.h"  // d_thread_*
// tested
#include "../../../../../inc/djinterp/c/util/counter/counter.h"         // plain
#include "../../../../../inc/djinterp/c/util/counter/counter_atomic.h"  // CAS
#include "../../../../../inc/djinterp/c/util/counter/counter_mutex.h"  // locked
#include "../../../../../inc/djinterp/c/util/counter/counter_event.h"  // events
#include "../../../../../inc/djinterp/c/event/event_dispatcher_common.h"  // fire


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURE
//==============================================================================

// 1.1    The types, with their limits
//------------------------------------------------------------------------------
// 1.1.1
// D_TESTS_COUNTER_TYPES
//   x-macro: D_COUNTER_TYPES's rows with each type's least and greatest value,
// a row each: X(suffix, value type, unsigned type, type, arithmetic class, MIN,
// MAX).
#define D_TESTS_COUNTER_TYPES(X)                                              \
    X(u8,  uint8_t,  uint8_t,  D_COUNTER_U8,  32, 0,         UINT8_MAX)       \
    X(i8,  int8_t,   uint8_t,  D_COUNTER_I8,  32, INT8_MIN,  INT8_MAX)        \
    X(u16, uint16_t, uint16_t, D_COUNTER_U16, 32, 0,         UINT16_MAX)      \
    X(i16, int16_t,  uint16_t, D_COUNTER_I16, 32, INT16_MIN, INT16_MAX)       \
    X(u32, uint32_t, uint32_t, D_COUNTER_U32, 32, 0,         UINT32_MAX)      \
    X(i32, int32_t,  uint32_t, D_COUNTER_I32, 32, INT32_MIN, INT32_MAX)       \
    X(u64, uint64_t, uint64_t, D_COUNTER_U64, 64, 0,         UINT64_MAX)      \
    X(i64, int64_t,  uint64_t, D_COUNTER_I64, 64, INT64_MIN, INT64_MAX)

// 1.1.2
// D_TESTS_COUNTER_ATOMIC_TYPES
//   x-macro: the rows of D_TESTS_COUNTER_TYPES this build has an atomic for, as
// D_COUNTER_ATOMIC_TYPES has them, a row each: X(suffix, value type, unsigned
// type, type, arithmetic class, MIN, MAX).
#define D_TESTS_COUNTER_ATOMIC_TYPES(X)                                       \
    X(u8,  uint8_t,  uint8_t,  D_COUNTER_U8,  32, 0,         UINT8_MAX)       \
    X(i8,  int8_t,   uint8_t,  D_COUNTER_I8,  32, INT8_MIN,  INT8_MAX)        \
    X(u16, uint16_t, uint16_t, D_COUNTER_U16, 32, 0,         UINT16_MAX)      \
    X(i16, int16_t,  uint16_t, D_COUNTER_I16, 32, INT16_MIN, INT16_MAX)       \
    X(u32, uint32_t, uint32_t, D_COUNTER_U32, 32, 0,         UINT32_MAX)      \
    X(i32, int32_t,  uint32_t, D_COUNTER_I32, 32, INT32_MIN, INT32_MAX)       \
    D_INTERNAL_TESTS_COUNTER_ATOMIC_TYPES_64(X)

// D_INTERNAL_TESTS_COUNTER_ATOMIC_TYPES_64
//   macro: the 64-bit rows of D_TESTS_COUNTER_ATOMIC_TYPES, where the build has
// a 64-bit atomic; none elsewhere.
#if D_ENV_HAS_LONG_LONG
    #define D_INTERNAL_TESTS_COUNTER_ATOMIC_TYPES_64(X)                       \
        X(u64, uint64_t, uint64_t, D_COUNTER_U64, 64, 0,         UINT64_MAX)  \
        X(i64, int64_t,  uint64_t, D_COUNTER_I64, 64, INT64_MIN, INT64_MAX)
#else
    #define D_INTERNAL_TESTS_COUNTER_ATOMIC_TYPES_64(X)
#endif

// 1.2    Threads
//------------------------------------------------------------------------------
// 1.2.1
// D_TESTS_COUNTER_THREADS
//   constant: how many threads the thread tests run.
#define D_TESTS_COUNTER_THREADS 8

// D_TESTS_COUNTER_STEPS
//   constant: how many steps each of those threads makes.
#define D_TESTS_COUNTER_STEPS 5000

// 1.2.2
// d_tests_counter_run_threads (counter_tests_atomic.c)
/**
 * @brief Runs D_TESTS_COUNTER_THREADS threads of `_work` on `_shared` and waits
 *        for all of them.
 *
 * @param[in]     _work    what each thread runs.
 * @param[in,out] _shared  the state every thread shares.
 * @return true when every thread started and joined.
 */
bool
d_tests_counter_run_threads(
    dj_thread_func_t _work,
    void*            _shared
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    The types (counter_tests_type.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests the enum and the X-macro.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_type_enum(void);

/**
 * @brief Tests the layout.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_type_layout(void);

/**
 * @brief Tests the zero-filled counter.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_type_zero(void);

// 2.2    Unbounded (counter_tests_unbounded.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests init and reset.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_unbounded_init(void);

/**
 * @brief Tests saturation.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_unbounded_limits(void);

/**
 * @brief Tests the movement since the start.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_unbounded_delta(void);

/**
 * @brief Tests ordering.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_unbounded_compare(void);

/**
 * @brief Tests merging.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_unbounded_merge(void);

/**
 * @brief Tests NULL everywhere.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_unbounded_null(void);

// 2.3    Bounded (counter_tests_bounded.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests the zero-filled bounded counter.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_bounded_zero(void);

/**
 * @brief Tests init.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_bounded_init(void);

/**
 * @brief Tests steps within the range.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_bounded_steps(void);

/**
 * @brief Tests a value outside the range.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_bounded_outside(void);

/**
 * @brief Tests merging into a bounded counter.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_bounded_merge(void);

/**
 * @brief Tests NULL everywhere.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_bounded_null(void);

// 2.4    The atomic kind (counter_tests_atomic.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests init and the plain copy.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_atomic_init(void);

/**
 * @brief Tests one thread, the plain counter's behaviour.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_atomic_steps(void);

/**
 * @brief Tests the bounded atomic counter.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_atomic_bounded(void);

/**
 * @brief Tests merging into an atomic counter.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_atomic_merge(void);

/**
 * @brief Tests eight threads at once.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_atomic_threads(void);

/**
 * @brief Tests NULL everywhere.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_atomic_null(void);

// 2.5    The guarded kind (counter_tests_mutex.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests setting up and releasing.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_mutex_lifetime(void);

/**
 * @brief Tests one thread, the plain counter's behaviour.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_mutex_steps(void);

/**
 * @brief Tests the bounded guarded counter.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_mutex_bounded(void);

/**
 * @brief Tests merging into a guarded counter.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_mutex_merge(void);

/**
 * @brief Tests eight threads at once.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_mutex_threads(void);

/**
 * @brief Tests NULL everywhere.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_mutex_null(void);

// 2.6    Events (counter_tests_event.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests the one init function, over every kind.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_event_init(void);

/**
 * @brief Tests counting an event.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_event_counts(void);

/**
 * @brief Tests the operations.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_event_operations(void);

/**
 * @brief Tests INT64_MIN, which has no negation.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_event_extremes(void);

/**
 * @brief Tests one key, every kind.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_event_kinds(void);

/**
 * @brief Tests the edges.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_event_null(void);

// 2.7    Any counter (counter_tests_ref.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests the makers.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_ref_make(void);

/**
 * @brief Tests one sequence, every kind.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_ref_operations(void);

/**
 * @brief Tests 64-bit amounts on narrower types.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_ref_amounts(void);

/**
 * @brief Tests values as sign and magnitude.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_ref_counts(void);

/**
 * @brief Tests any counter into any other.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_ref_merge(void);

/**
 * @brief Tests no counter.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_counter_ref_none(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

// 3.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_tests_counter_type_rows
//   constant: the types block's rows.
static const struct dj_test_case_spec dj_internal_tests_counter_type_rows[] =
{
    { "d_tests_counter_type_enum",
      "a type's bits give its width and sign; the X-macro has every type",
      d_tests_counter_type_enum },
    { "d_tests_counter_type_layout",
      "every field is the type's width, with no padding and no flag",
      d_tests_counter_type_layout },
    { "d_tests_counter_type_zero",
      "a zero-filled counter of each type and form is a counter at 0",
      d_tests_counter_type_zero }
};

// dj_internal_tests_counter_unbounded_rows
//   constant: the unbounded block's rows.
static const struct dj_test_case_spec
dj_internal_tests_counter_unbounded_rows[] =
{
    { "d_tests_counter_unbounded_init",
      "init sets the start and the value; reset returns to the start",
      d_tests_counter_unbounded_init },
    { "d_tests_counter_unbounded_limits",
      "add and sub saturate at the type's limits and report the cut",
      d_tests_counter_unbounded_limits },
    { "d_tests_counter_unbounded_delta",
      "delta is exact, and saturates at the int64_t range for 64 bits",
      d_tests_counter_unbounded_delta },
    { "d_tests_counter_unbounded_compare",
      "three-way by value at the extremes, NULL as 0",
      d_tests_counter_unbounded_compare },
    { "d_tests_counter_unbounded_merge",
      "a merge adds the source's movement, itself and bounded ones included",
      d_tests_counter_unbounded_merge },
    { "d_tests_counter_unbounded_null",
      "every function takes NULL: queries answer 0, operations fail",
      d_tests_counter_unbounded_null }
};

// dj_internal_tests_counter_bounded_rows
//   constant: the bounded block's rows.
static const struct dj_test_case_spec dj_internal_tests_counter_bounded_rows[] =
{
    { "d_tests_counter_bounded_zero",
      "a zero-filled bounded counter spans its type's whole range",
      d_tests_counter_bounded_zero },
    { "d_tests_counter_bounded_init",
      "init keeps a range, refuses a bad one and leaves the counter at 0",
      d_tests_counter_bounded_init },
    { "d_tests_counter_bounded_steps",
      "add and sub stop at the bounds; at_min, at_max and reset follow",
      d_tests_counter_bounded_steps },
    { "d_tests_counter_bounded_outside",
      "a value written outside the bounds by hand does not move",
      d_tests_counter_bounded_outside },
    { "d_tests_counter_bounded_merge",
      "merges from either form are held in the destination's bounds",
      d_tests_counter_bounded_merge },
    { "d_tests_counter_bounded_null",
      "every function takes NULL: queries answer as zero-filled",
      d_tests_counter_bounded_null }
};

// dj_internal_tests_counter_atomic_rows
//   constant: the atomic block's rows.
static const struct dj_test_case_spec dj_internal_tests_counter_atomic_rows[] =
{
    { "d_tests_counter_atomic_init",
      "init and a snapshot reproduce the plain counter, static zero is 0",
      d_tests_counter_atomic_init },
    { "d_tests_counter_atomic_steps",
      "steps, queries and reset behave as the plain counter's, every type",
      d_tests_counter_atomic_steps },
    { "d_tests_counter_atomic_bounded",
      "the bounded atomic counter keeps and refuses as the plain one",
      d_tests_counter_atomic_bounded },
    { "d_tests_counter_atomic_merge",
      "merges from atomic, bounded and plain counters, itself included",
      d_tests_counter_atomic_merge },
    { "d_tests_counter_atomic_threads",
      "eight threads lose no step, and exactly the room left applies whole",
      d_tests_counter_atomic_threads },
    { "d_tests_counter_atomic_null",
      "every function takes NULL: queries answer 0, operations fail",
      d_tests_counter_atomic_null }
};

// dj_internal_tests_counter_mutex_rows
//   constant: the guarded block's rows.
static const struct dj_test_case_spec dj_internal_tests_counter_mutex_rows[] =
{
    { "d_tests_counter_mutex_lifetime",
      "init makes it ready, destroy and a failed init leave it inert",
      d_tests_counter_mutex_lifetime },
    { "d_tests_counter_mutex_steps",
      "steps, queries and reset are the plain counter's, every type",
      d_tests_counter_mutex_steps },
    { "d_tests_counter_mutex_bounded",
      "the bounded guarded counter keeps, refuses and stops at its bounds",
      d_tests_counter_mutex_bounded },
    { "d_tests_counter_mutex_merge",
      "merges from guarded and plain counters, itself included",
      d_tests_counter_mutex_merge },
    { "d_tests_counter_mutex_threads",
      "eight threads lose no step, and exactly the room left applies whole",
      d_tests_counter_mutex_threads },
    { "d_tests_counter_mutex_null",
      "every function takes NULL: queries answer 0, operations fail",
      d_tests_counter_mutex_null }
};

// dj_internal_tests_counter_event_rows
//   constant: the events block's rows.
static const struct dj_test_case_spec dj_internal_tests_counter_event_rows[] =
{
    { "d_tests_counter_event_init",
      "init aims one binding type at a counter of any type and kind",
      d_tests_counter_event_init },
    { "d_tests_counter_event_counts",
      "a bound counter counts its key's firings and no other key's",
      d_tests_counter_event_counts },
    { "d_tests_counter_event_operations",
      "decrement, add by the payload and reset; a NULL payload adds 0",
      d_tests_counter_event_operations },
    { "d_tests_counter_event_extremes",
      "INT64_MIN as an amount, either way, without overflow",
      d_tests_counter_event_extremes },
    { "d_tests_counter_event_kinds",
      "one key fans out to a plain, an atomic and a guarded counter",
      d_tests_counter_event_kinds },
    { "d_tests_counter_event_null",
      "a NULL binding, no counter, or an unknown operation does nothing",
      d_tests_counter_event_null }
};

// dj_internal_tests_counter_ref_rows
//   constant: the any-counter block's rows.
static const struct dj_test_case_spec dj_internal_tests_counter_ref_rows[] =
{
    { "d_tests_counter_ref_make",
      "each kind's _ref carries its table, the counter and its type",
      d_tests_counter_ref_make },
    { "d_tests_counter_ref_operations",
      "add, sub, step and reset act the same on every kind",
      d_tests_counter_ref_operations },
    { "d_tests_counter_ref_amounts",
      "an amount past the type's range is cut and reported",
      d_tests_counter_ref_amounts },
    { "d_tests_counter_ref_counts",
      "value and initial are exact at every extreme; value_i64 saturates",
      d_tests_counter_ref_counts },
    { "d_tests_counter_ref_merge",
      "any counter merges any other, of any type and kind, itself too",
      d_tests_counter_ref_merge },
    { "d_tests_counter_ref_none",
      "no counter, or an unknown type: operations fail, queries answer 0",
      d_tests_counter_ref_none }
};

// dj_internal_tests_counter_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec dj_internal_tests_counter_blocks[] =
{
    { "type",
      "counter.h's types and the layout every kind shares",
      dj_internal_tests_counter_type_rows,
      sizeof(dj_internal_tests_counter_type_rows) /
          sizeof(dj_internal_tests_counter_type_rows[0]) },
    { "unbounded",
      "counter.h's unbounded counters",
      dj_internal_tests_counter_unbounded_rows,
      sizeof(dj_internal_tests_counter_unbounded_rows) /
          sizeof(dj_internal_tests_counter_unbounded_rows[0]) },
    { "bounded",
      "counter.h's bounded counters",
      dj_internal_tests_counter_bounded_rows,
      sizeof(dj_internal_tests_counter_bounded_rows) /
          sizeof(dj_internal_tests_counter_bounded_rows[0]) },
    { "atomic",
      "counter_atomic.h's lock-free counters",
      dj_internal_tests_counter_atomic_rows,
      sizeof(dj_internal_tests_counter_atomic_rows) /
          sizeof(dj_internal_tests_counter_atomic_rows[0]) },
    { "mutex",
      "counter_mutex.h's guarded counters",
      dj_internal_tests_counter_mutex_rows,
      sizeof(dj_internal_tests_counter_mutex_rows) /
          sizeof(dj_internal_tests_counter_mutex_rows[0]) },
    { "event",
      "counter_event.h's handlers, bound on the event core",
      dj_internal_tests_counter_event_rows,
      sizeof(dj_internal_tests_counter_event_rows) /
          sizeof(dj_internal_tests_counter_event_rows[0]) },
    { "ref",
      "counter.h's interface over any counter",
      dj_internal_tests_counter_ref_rows,
      sizeof(dj_internal_tests_counter_ref_rows) /
          sizeof(dj_internal_tests_counter_ref_rows[0]) }
};

// dj_internal_tests_counter_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_counter_module =
{
    "counter",
    "c/util/counter: the typed counters, atomic, guarded, by event and by ref",
    dj_internal_tests_counter_blocks,
    sizeof(dj_internal_tests_counter_blocks) /
    sizeof(dj_internal_tests_counter_blocks[0])
};

/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_counter_spec(void)
{
    return &dj_internal_tests_counter_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_UTIL_COUNTER_TESTS_H
