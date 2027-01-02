/*******************************************************************************
* djinterp [event]                                                event_common.h
*
*   Event foundations - the shared C core (tier 0): the alphabet layer of the
* event system, declared once in C and compiled by both languages. Defines the
* erasure key set K, the verdict set P = {pass, consume}, the payload block A_e,
* the occurrence pair (e, a), and the two identity scalars (event key
* kappa-image, handler id). Every layout in this file is asserted. The C++ side
* (cpp/event/) keeps types of its own for these; event.h says so.
*
*   This header carries no dependency on the C++ face and no dependency on an
* allocator. It is compilable at the C99 floor.
*
*   Formal correspondence ("Definition of an Event"): alphabet   Sigma
* - the open set of declared event summands
*   event type e                - one summand, named by a dj_event_key
*   erasure    kappa : T_e -> K - d_event_key_of_name / the declared key
*   key set    K                - dj_event_key (uint64_t)
*   payload    A_e              - struct dj_event_payload (bytes + arity)
*   occurrence (e, a)           - struct dj_event_occurrence
*   verdict    P = {pass,consume} - enum dj_verdict; consume is the left zero
*                                    of handler sequencing, whose header is
*                                    event_handler_common.h
*
*   A key here is the hash of the event's name (d_event_key_of_name, FNV-1a-64
* over the declared name, or the hash a build names; ruled 2026.11.12), so it
* is the same in every run, every translation unit and both languages. The C++
* table keys its own handlers by the address of a per-type static instead
* (event_table.hpp's internal::type_key), which differs from run to run and
* means nothing outside the program: output that names an event's key takes it
* from the name, in C++ too.
*
*   Portable across: C99, C11, C17, C23  /  C++11, C++14, C++17, C++20, C++23,
* C++26
*
* HOW TO USE
* ----------
*   Include event.h rather than this header. It defines the identity scalars,
* the verdicts, the payload view and the erasure kappa, and D_EVENT_DECLARE,
* which declares an event's payload block, arity, name and key.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The knobs of cfg_event_common.h it reads - the key policy, the key's hash
* and where it starts, the namespace, the arity ceiling, layout assertions and
* strict arguments - each described where it is defined.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/event/event_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IDENTITY SCALARS
    ----------------
2.  THE VERDICT SET P
    -----------------
3.  THE PAYLOAD
    -----------
4.  THE ERASURE KAPPA
    -----------------
5.  DECLARING A SUMMAND OF SIGMA
    ----------------------------
6.  SIZING CONSTANTS, MOVED
    -----------------------
7.  STATUS CODES
    ------------
8.  LAYOUT ASSERTIONS
    -----------------
*/

#ifndef DJINTERP_C_EVENT_COMMON_H
#define DJINTERP_C_EVENT_COMMON_H 1

// std
#include <stddef.h>  // size_t, NULL, offsetof
// djinterp
#include "../djinterp.h"                            // framework root
#include "../dmacro.h"                              // D_FOR_EACH_INDEXED
#include "../../config/c/event/cfg_event_common.h"  // the knobs, resolved
#include "../util/dhash.h"                          // d_hash_*
#ifdef __cplusplus
    #include "../djinterp_cpp.h"  // C++'s D_CONSTEXPR_INLINE
#endif  // __cplusplus
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // int32_t, uint32_t, uint64_t


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  IDENTITY SCALARS
//==============================================================================

// dj_event_key
//   type: the image of the erasure kappa : T_e -> K. Names one summand of the
// alphabet Sigma. Fixed at 64 bits for byte-level determinacy: the width is
// part of the wire format, so it is not configurable.
typedef uint64_t dj_event_key;

// dj_handler_id
//   type: the named letter of a registry word - the handle returned by bind
// and consumed by unbind, enable, and disable. Zero is the null sentinel.
typedef uint64_t dj_handler_id;

// D_HANDLER_ID_NULL
//   constant: the invalid handler id. bind never returns it; every query
// against it fails.
#define D_HANDLER_ID_NULL           ((dj_handler_id)0)

// D_EVENT_KEY_NONE
//   constant: the key that names no summand of Sigma. Reserved; never
// produced by d_event_key_of_name.
#define D_EVENT_KEY_NONE            ((dj_event_key)0)

// D_EVENT_INDEX_NONE
//   constant: the null entry index in the table's chains. Chains link by
// index rather than by pointer so that a table is relocatable, memcpy-able,
// and fwrite-able.
#define D_EVENT_INDEX_NONE          ((uint32_t)0xFFFFFFFFu)


//==============================================================================
// 2.  THE VERDICT SET P
//==============================================================================
// values are pinned and members that store a verdict are declared int32_t,
// following the pattern established by the archive/compress core: an enum's
// underlying type is implementation-defined in C, and a byte-determinate
// record may not depend on that choice.

// dj_verdict
//   enum: the two-point verdict set P returned by every handler step. `pass`
// lets dispatch continue to the next letter of the effective word; `consume`
// cuts off the remainder for the current occurrence. In the handler monoid
// `consume` is the left zero and the unit `skip` always yields `pass`.
enum dj_verdict
{
    D_VERDICT_PASS    = 0,
    D_VERDICT_CONSUME = 1
};

// D_VERDICT_IS_CONSUMED
//   macro: true if a verdict code halts propagation. Takes the pinned code
// (int32_t) rather than the enum, so it reads a stored member directly.
#define D_VERDICT_IS_CONSUMED(_v)                                              \
    ( (int32_t)(_v) == (int32_t)D_VERDICT_CONSUME )

/**
 * @brief Whether a verdict code halts propagation.
 *
 * @param[in] _verdict  the verdict, D_VERDICT_*.
 * @return true when it does.
 *
 * The function form exists for use as a value; the macro, for a hot loop.
 */
D_CONSTEXPR_INLINE
bool
d_verdict_consumed(
    int32_t _verdict
)
{
    return D_VERDICT_IS_CONSUMED(_verdict);
}


//==============================================================================
// 3.  THE PAYLOAD
//==============================================================================
// the core never interprets payload bytes. Its only obligation is the fibre
// condition: an erased payload is touched only by code selected by its own
// key, which holds because bind and dispatch key by the same kappa. The size
// is carried because the queue must copy the payload by value in order to
// defer it, and a byte copy is the only copy available in C.

// dj_event_payload
//   struct: a view of one occurrence's payload block. `data` is borrowed and
// caller-owned for immediate dispatch; the queue copies the bytes.
//   INVARIANT: the block pointed to by `data` must be a standard-layout
// aggregate whose representation both languages agree on. std::tuple is NOT
// an admissible block: libstdc++ stores its elements in reverse declaration
// order, so a C++ payload lowered as a tuple cannot be read by C.
struct dj_event_payload
{
    void*    data;   // borrowed pointer to the packed payload block
    size_t   size;   // size of the block in bytes; 0 for an empty payload
    uint32_t arity;  // number of value domains the block carries
    uint32_t flags;  // reserved; must be 0
};

// dj_event_occurrence
//   struct: the pair (e, a) - one occurrence of one event type, carrying its
// payload. This is what a queue slot rehydrates to and what dispatch consumes.
struct dj_event_occurrence
{
    dj_event_key            key;
    struct dj_event_payload payload;
};

// D_EVENT_PAYLOAD_EMPTY
//   macro: initializer for the empty payload (arity 0, no bytes). The correct
// argument for an event declared with no value domains.
#define D_EVENT_PAYLOAD_EMPTY                                                  \
    {                                                                          \
        NULL, (size_t)0, (uint32_t)0, (uint32_t)0                              \
    }

/**
 * @brief Builds a payload view over a caller-owned block.
 *
 * @param[in] _data   the block, borrowed.
 * @param[in] _size   the block's bytes; 0 for an empty payload.
 * @param[in] _arity  the value domains the block carries.
 * @return the view, its flags 0.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_event_payload
d_event_payload_make(
    void*    _data,
    size_t   _size,
    uint32_t _arity
)
{
    // its flags are reserved: 0
    const struct dj_event_payload payload = { _data, _size, _arity, 0u };

    return payload;
}

/**
 * @brief Builds an occurrence from a key and a payload view.
 *
 * @param[in] _key      the event's key.
 * @param[in] _payload  the payload view.
 * @return the occurrence.
 */
D_CONSTEXPR_CPP14_INLINE
struct dj_event_occurrence
d_event_occurrence_make(
    dj_event_key            _key,
    struct dj_event_payload _payload
)
{
    const struct dj_event_occurrence occurrence = { _key, _payload };

    return occurrence;
}


//==============================================================================
// 4.  THE ERASURE KAPPA
//==============================================================================
// A content-derived key: a hash of the declared event name, FNV-1a-64 or the
// one D_CFG_EVENT_KEY_HASH names. Deterministic across runs, translation
// units, languages, and byte orders, which the address-of-static form is not.
// Collision-bearing, which is its acknowledged cost: D_CFG_EVENT_KEY_CHECK
// says when a key is checked for one.

// D_EVENT_FNV1A64_OFFSET
//   alias: dhash.h's D_HASH_FNV1A64_BASIS, the FNV-1a 64-bit basis, under the
// name programs outside the framework already use.
#define D_EVENT_FNV1A64_OFFSET  D_HASH_FNV1A64_BASIS

// D_EVENT_FNV1A64_PRIME
//   alias: dhash.h's D_HASH_FNV1A64_PRIME, the FNV-1a 64-bit prime, under the
// name programs outside the framework already use.
#define D_EVENT_FNV1A64_PRIME  D_HASH_FNV1A64_PRIME

#if !defined(D_INTERNAL_EVENT_KEY_HASH_STOCK)
/**
 * @brief The program's own hash, by the name D_CFG_EVENT_KEY_HASH gives it:
 *        folds a text's bytes into a digest, in order, and takes a text in
 *        pieces as it takes it whole. The program defines it.
 *
 * @param[in] _digest  the digest so far; D_CFG_EVENT_KEY_BASIS to begin.
 * @param[in] _text    the text; null folds as the empty one.
 * @return the digest with the text's bytes folded in.
 */
uint64_t
D_CFG_EVENT_KEY_HASH(
    uint64_t    _digest,
    const char* _text
);
#endif  // D_INTERNAL_EVENT_KEY_HASH_STOCK

/**
 * @brief Kappa for a named event summand: the name's hash, FNV-1a-64 unless
 *        D_CFG_EVENT_KEY_HASH names another.
 *
 * @param[in] _name  the event's name.
 * @return the key; never D_EVENT_KEY_NONE.
 *
 * A name that hashes to zero is remapped to 1, so the reserved value stays
 * reserved.
 */
D_INLINE
dj_event_key
d_event_key_of_name(
    const char* _name
)
{
    // a null name has no key
    if (!_name)
    {
        return D_EVENT_KEY_NONE;
    }

    const uint64_t hash = D_CFG_EVENT_KEY_HASH(D_CFG_EVENT_KEY_BASIS,
                                               _name);

    return (dj_event_key)((hash == 0u) ? 1u : hash);
}

/**
 * @brief Maps a key onto a bucket index.
 *
 * @param[in] _key           the event's key.
 * @param[in] _bucket_count  the buckets.
 * @return the bucket's index.
 *
 * It mixes the key's value rather than its bytes, so the bucket assignment is
 * identical on big- and little-endian hosts: a byte-wise hash makes cross-key
 * iteration order platform dependent, and iteration order is observable in a
 * statistics dump.
 */
D_INLINE
size_t
d_event_key_hash(
    dj_event_key _key,
    size_t       _bucket_count
)
{
    // a table with no buckets has no bucket to name
    if (_bucket_count == 0u)
    {
        return 0u;
    }

    // splitmix64, one step from the key: full avalanche, endian independent
    uint64_t state = (uint64_t)_key;

    return (size_t)(d_hash_splitmix64_next(&state) % (uint64_t)_bucket_count);
}

/**
 * @brief The smallest prime greater than or equal to _n, used to size a bucket
 *        array.
 *
 * @note Carried over from the pre-core table unchanged.
 *
 * @param[in] _n  the number to start from.
 * @return the least prime at or above the number.
 */
size_t
d_event_next_prime(
    size_t _n
);


//==============================================================================
// 5.  DECLARING A SUMMAND OF SIGMA
//==============================================================================
//   these macros live in tier 0, not in either face, because what they
// generate is A layout - the packed block that carries A_e - and a layout is
// declared once and compiled by both languages. The C face and the C++ face
// both expand the same macro, so an event declared in one language has the
// same block, the same field offsets, the same arity, and the same key in the
// other.
//   This is the direct fix for the sharpest conformance defect in the
// pre-core module: the C++ face used std::tuple as the lowered payload and
// passed a pointer to it across the erasure boundary. libstdc++ stores tuple
// elements in REVERSE declaration order, so a C reader of those bytes gets the
// fields backwards - and the standard fixes no order at all, so there is no
// correct C reader to write. A generated aggregate has none of that freedom.

//   the tier below is selected in config, not here. cfg_event_common.h owns
// the detection (it probes dmacro's generated D_INTERNAL_INC_ table rather
// than the macro that consumes it) and publishes the answer as
// D_INTERNAL_EVENT_ITERATION_DMACRO. This header only reads it - config
// resolution in a module header is the localization rule's one prohibition.
//
//   The two tiers generate THE SAME MEMBERS - _field_0, _field_1, ... in
// declaration order - so a payload block has one layout regardless of which
// is in force. Only the arity ceiling differs, which is the tier law working
// as intended: a symbol either compiles on a tier or is absent from it, and
// no tier changes what a shared type IS.

// both tiers take the payload types as a variadic list, so without variadic
// macros (ISO strict C++98) neither exists, and D_EVENT_DECLARE with them
#if D_ENV_PP_HAS_VARIADIC_MACROS

// the variadic definitions below are the header's own, so the warning a
// strict build gives for each is quieted here, and only here
D_ENV_PP_VARIADIC_QUIET_BEGIN

#if (D_INTERNAL_EVENT_ITERATION_DMACRO == 1)

    // D_INTERNAL_EVENT_ARITY
    //   macro: number of value domains, via dmacro's counter.
    #define D_INTERNAL_EVENT_ARITY(...)                                        \
        D_VARG_COUNT(__VA_ARGS__)

    // D_INTERNAL_EVENT_FIELD
    //   macro: expands one value domain into a member of the packed block.
    #define D_INTERNAL_EVENT_FIELD(_index, _type)                              \
        _type D_CONCAT(_field_,                                                \
                       _index);

    // D_INTERNAL_EVENT_FIELDS
    //   macro: expands every value domain, via dmacro's indexed iteration.
    #define D_INTERNAL_EVENT_FIELDS(...)                                       \
        D_FOR_EACH_INDEXED(D_INTERNAL_EVENT_FIELD,                             \
                           __VA_ARGS__)

#else

    // D_INTERNAL_EVENT_ARITY_PICK
    //   macro: positional selector for the fallback counter and expander. Its
    // callers end with a 0, so that its ellipsis has an argument for an event
    // of one value too, as C99 asks.
    #define D_INTERNAL_EVENT_ARITY_PICK(                                       \
        _1,                                                                    \
        _2,                                                                    \
        _3,                                                                    \
        _4,                                                                    \
        _5,                                                                    \
        _6,                                                                    \
        _7,                                                                    \
        _8,                                                                    \
        _9,                                                                    \
        _10,                                                                   \
        _11,                                                                   \
        _12,                                                                   \
        _N,                                                                    \
        ...) _N

    // D_INTERNAL_EVENT_ARITY
    //   macro: number of value domains, counted locally.
    #define D_INTERNAL_EVENT_ARITY(...)                                        \
        D_INTERNAL_EVENT_ARITY_PICK(__VA_ARGS__,                               \
                                    12,                                        \
                                    11,                                        \
                                    10,                                        \
                                    9,                                         \
                                    8,                                         \
                                    7,                                         \
                                    6,                                         \
                                    5,                                         \
                                    4,                                         \
                                    3,                                         \
                                    2,                                         \
                                    1,                                         \
                                    0)

    // D_INTERNAL_EVENT_FIELDS_1
    //   macro: expands one value domain into one member. Each of the family
    // expands n domains into n members, named _field_0, _field_1, ... in
    // declaration order - positionally, because A_e is a position-indexed
    // product, and naming the positions after their meaning would put meaning
    // into the notation.
    #define D_INTERNAL_EVENT_FIELDS_1(_t0)                                     \
        _t0 _field_0;

    // D_INTERNAL_EVENT_FIELDS_2
    //   macro: expands 2 value domains into 2 members.
    #define D_INTERNAL_EVENT_FIELDS_2(_t0, _t1)                                \
        D_INTERNAL_EVENT_FIELDS_1(_t0)   _t1  _field_1;

    // D_INTERNAL_EVENT_FIELDS_3
    //   macro: expands 3 value domains into 3 members.
    #define D_INTERNAL_EVENT_FIELDS_3(_t0, _t1, _t2)                           \
        D_INTERNAL_EVENT_FIELDS_2(_t0,                                         \
                                  _t1)   _t2  _field_2;

    // D_INTERNAL_EVENT_FIELDS_4
    //   macro: expands 4 value domains into 4 members.
    #define D_INTERNAL_EVENT_FIELDS_4(_t0, _t1, _t2, _t3)                      \
        D_INTERNAL_EVENT_FIELDS_3(_t0,                                         \
                                  _t1,                                         \
                                  _t2)   _t3  _field_3;

    // D_INTERNAL_EVENT_FIELDS_5
    //   macro: expands 5 value domains into 5 members.
    #define D_INTERNAL_EVENT_FIELDS_5(_t0, _t1, _t2, _t3, _t4)                 \
        D_INTERNAL_EVENT_FIELDS_4(_t0,                                         \
                                  _t1,                                         \
                                  _t2,                                         \
                                  _t3)   _t4  _field_4;

    // D_INTERNAL_EVENT_FIELDS_6
    //   macro: expands 6 value domains into 6 members.
    #define D_INTERNAL_EVENT_FIELDS_6(_t0, _t1, _t2, _t3, _t4, _t5)            \
        D_INTERNAL_EVENT_FIELDS_5(_t0,                                         \
                                  _t1,                                         \
                                  _t2,                                         \
                                  _t3,                                         \
                                  _t4)   _t5  _field_5;

    // D_INTERNAL_EVENT_FIELDS_7
    //   macro: expands 7 value domains into 7 members.
    #define D_INTERNAL_EVENT_FIELDS_7(_t0, _t1, _t2, _t3, _t4, _t5, _t6)       \
        D_INTERNAL_EVENT_FIELDS_6(_t0,                                         \
                                  _t1,                                         \
                                  _t2,                                         \
                                  _t3,                                         \
                                  _t4,                                         \
                                  _t5)  _t6 _field_6;

    // D_INTERNAL_EVENT_FIELDS_8
    //   macro: expands 8 value domains into 8 members.
    #define D_INTERNAL_EVENT_FIELDS_8(_t0, _t1, _t2, _t3, _t4, _t5, _t6, _t7)  \
        D_INTERNAL_EVENT_FIELDS_7(_t0,                                         \
                                  _t1,                                         \
                                  _t2,                                         \
                                  _t3,                                         \
                                  _t4,                                         \
                                  _t5,                                         \
                                  _t6)                                         \
        _t7 _field_7;

    // D_INTERNAL_EVENT_FIELDS_9
    //   macro: expands 9 value domains into 9 members.
    #define D_INTERNAL_EVENT_FIELDS_9(_t0,                                     \
                                      _t1,                                     \
                                      _t2,                                     \
                                      _t3,                                     \
                                      _t4,                                     \
                                      _t5,                                     \
                                      _t6,                                     \
                                      _t7,                                     \
                                      _t8)                                     \
        D_INTERNAL_EVENT_FIELDS_8(_t0,                                         \
                                  _t1,                                         \
                                  _t2,                                         \
                                  _t3,                                         \
                                  _t4,                                         \
                                  _t5,                                         \
                                  _t6,                                         \
                                  _t7)                                         \
        _t8 _field_8;

    // D_INTERNAL_EVENT_FIELDS_10
    //   macro: expands 10 value domains into 10 members.
    #define D_INTERNAL_EVENT_FIELDS_10(_t0,                                    \
                                       _t1,                                    \
                                       _t2,                                    \
                                       _t3,                                    \
                                       _t4,                                    \
                                       _t5,                                    \
                                       _t6,                                    \
                                       _t7,                                    \
                                       _t8,                                    \
                                       _t9)                                    \
        D_INTERNAL_EVENT_FIELDS_9(_t0,                                         \
                                  _t1,                                         \
                                  _t2,                                         \
                                  _t3,                                         \
                                  _t4,                                         \
                                  _t5,                                         \
                                  _t6,                                         \
                                  _t7,                                         \
                                  _t8)                                         \
        _t9 _field_9;

    // D_INTERNAL_EVENT_FIELDS_11
    //   macro: expands 11 value domains into 11 members.
    #define D_INTERNAL_EVENT_FIELDS_11(_t0,                                    \
                                       _t1,                                    \
                                       _t2,                                    \
                                       _t3,                                    \
                                       _t4,                                    \
                                       _t5,                                    \
                                       _t6,                                    \
                                       _t7,                                    \
                                       _t8,                                    \
                                       _t9,                                    \
                                       _t10)                                   \
        D_INTERNAL_EVENT_FIELDS_10(_t0,                                        \
                                   _t1,                                        \
                                   _t2,                                        \
                                   _t3,                                        \
                                   _t4,                                        \
                                   _t5,                                        \
                                   _t6,                                        \
                                   _t7,                                        \
                                   _t8,                                        \
                                   _t9)                                        \
        _t10 _field_10;

    // D_INTERNAL_EVENT_FIELDS_12
    //   macro: expands 12 value domains into 12 members.
    #define D_INTERNAL_EVENT_FIELDS_12(_t0,                                    \
                                       _t1,                                    \
                                       _t2,                                    \
                                       _t3,                                    \
                                       _t4,                                    \
                                       _t5,                                    \
                                       _t6,                                    \
                                       _t7,                                    \
                                       _t8,                                    \
                                       _t9,                                    \
                                       _t10,                                   \
                                       _t11)                                   \
        D_INTERNAL_EVENT_FIELDS_11(_t0,                                        \
                                   _t1,                                        \
                                   _t2,                                        \
                                   _t3,                                        \
                                   _t4,                                        \
                                   _t5,                                        \
                                   _t6,                                        \
                                   _t7,                                        \
                                   _t8,                                        \
                                   _t9,                                        \
                                   _t10)                                       \
        _t11 _field_11;

    // D_INTERNAL_EVENT_FIELDS
    //   macro: selects the expander for the given number of value domains.
    // The selector is positional, so no arithmetic and no token pasting on a
    // computed value is involved.
    #define D_INTERNAL_EVENT_FIELDS(...)                                       \
        D_INTERNAL_EVENT_ARITY_PICK(__VA_ARGS__,                               \
                                    D_INTERNAL_EVENT_FIELDS_12,                \
                                    D_INTERNAL_EVENT_FIELDS_11,                \
                                    D_INTERNAL_EVENT_FIELDS_10,                \
                                    D_INTERNAL_EVENT_FIELDS_9,                 \
                                    D_INTERNAL_EVENT_FIELDS_8,                 \
                                    D_INTERNAL_EVENT_FIELDS_7,                 \
                                    D_INTERNAL_EVENT_FIELDS_6,                 \
                                    D_INTERNAL_EVENT_FIELDS_5,                 \
                                    D_INTERNAL_EVENT_FIELDS_4,                 \
                                    D_INTERNAL_EVENT_FIELDS_3,                 \
                                    D_INTERNAL_EVENT_FIELDS_2,                 \
                                    D_INTERNAL_EVENT_FIELDS_1,                 \
                                    0)(__VA_ARGS__)

#endif  // D_INTERNAL_EVENT_ITERATION_DMACRO

D_ENV_PP_VARIADIC_QUIET_END

#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

// D_EVENT_ARITY_MAX
//   constant: the greatest declarable event arity on this tier, as resolved
// by cfg_event_common.h. Declaring past it fails to compile rather than
// silently dropping members, which is the right failure: a truncated block is
// a different layout, not a smaller one.
#define D_EVENT_ARITY_MAX           D_INTERNAL_EVENT_ARITY_MAX

// D_INTERNAL_EVENT_KEY_EXPR
//   macro: how D_EVENT_DECLARE derives kappa, as selected by
// D_CFG_EVENT_KEY_POLICY and resolved into D_INTERNAL_EVENT_KEY_FROM_NAME by
// cfg_event_common.h.
//   Under the name-hash policy (the default) the key is d_event_key_of_name of
// the declared name - identical in C and C++, across translation units, runs,
// and byte orders, at the cost of admitting collisions. Under the explicit
// policy D_EVENT_DECLARE still compiles and still derives from the name, but
// the house form becomes D_EVENT_DECLARE_KEYED and the project supplies its
// own ids. Neither policy removes a macro.
#if (D_INTERNAL_EVENT_KEY_FROM_NAME == 1)
    #define D_INTERNAL_EVENT_KEY_EXPR(_name)                                   \
        d_event_key_of_name(D_INTERNAL_EVENT_NAME_OF(_name))
#else
    #define D_INTERNAL_EVENT_KEY_EXPR(_name)                                   \
        d_event_key_of_name(D_INTERNAL_EVENT_NAME_OF(_name))
#endif

// D_INTERNAL_EVENT_NAME_OF
//   macro: an event's full name: D_EVENT_NAMESPACE, as it stands where the
// event is declared, then its own. Both must be string literals; anything
// else fails to compile.
#define D_INTERNAL_EVENT_NAME_OF(_name)                                        \
    ("" D_EVENT_NAMESPACE _name "")

// D_EVENT_PAYLOAD_TYPE
//   macro: the packed payload block type of a declared summand. Spelled
// `struct ...` in full, so that being a struct stays visible in C.
#define D_EVENT_PAYLOAD_TYPE(_name)                                            \
    struct D_CONCAT(d_event_payload_,                                          \
                    _name)

// D_INTERNAL_EVENT_IDENTITY
//   macro: a declared summand's name and key, as the functions D_EVENT_NAME
// and D_EVENT_KEY call; the key is the expression given. A source that
// declares an event and calls neither is no fault, so neither warns.
#define D_INTERNAL_EVENT_IDENTITY(_id, _name, _key)                            \
    D_MAYBE_UNUSED D_STATIC_INLINE const char*                                 \
    D_CONCAT(d_event_name_,                                                    \
             _id)(void)                                                        \
    {                                                                          \
        return D_INTERNAL_EVENT_NAME_OF(_name);                                \
    }                                                                          \
                                                                               \
    D_MAYBE_UNUSED D_STATIC_INLINE dj_event_key                                \
    D_CONCAT(d_event_key_,                                                     \
             _id)(void)                                                        \
    {                                                                          \
        return (_key);                                                         \
    }

// D_INTERNAL_EVENT_KEY_GIVEN
//   macro: a key a project gives, as the key's type. A key that is not a
// constant, or is D_EVENT_KEY_NONE's 0, fails to compile
// (D_INTERNAL_EVENT_KEY_CHECKED).
#define D_INTERNAL_EVENT_KEY_GIVEN(_key)  ((dj_event_key)(_key))

// D_INTERNAL_EVENT_KEY_CHECKED
//   macro: refuses, as the program compiles, a given key that names no event.
#define D_INTERNAL_EVENT_KEY_CHECKED(_key)                                     \
    D_STATIC_ASSERT(((dj_event_key)(_key)) != ((dj_event_key)0),               \
                    "an event's key is not 0, D_EVENT_KEY_NONE")

#if D_ENV_PP_HAS_VARIADIC_MACROS
D_ENV_PP_VARIADIC_QUIET_BEGIN

// D_INTERNAL_EVENT_BLOCK
//   macro: a declared summand's packed block, its arity, and its payload's
// view constructor.
#define D_INTERNAL_EVENT_BLOCK(_id, ...)                                       \
    D_EVENT_PAYLOAD_TYPE(_id)                                                  \
    {                                                                          \
        D_INTERNAL_EVENT_FIELDS(__VA_ARGS__)                                   \
    };                                                                         \
                                                                               \
    enum                                                                       \
    {                                                                          \
        D_CONCAT(d_event_arity_,                                               \
                 _id) =                                                        \
            (int)D_INTERNAL_EVENT_ARITY(__VA_ARGS__)                           \
    };                                                                         \
                                                                               \
    D_MAYBE_UNUSED D_STATIC_INLINE struct dj_event_payload                     \
    D_CONCAT(d_event_view_,                                                    \
             _id)(D_EVENT_PAYLOAD_TYPE(_id)* _block)                           \
    {                                                                          \
        return d_event_payload_make(                                           \
            (void*)_block,                                                     \
            sizeof(D_EVENT_PAYLOAD_TYPE(_id)),                                 \
            (uint32_t)D_CONCAT(d_event_arity_,                                 \
                               _id));                                          \
    }

// D_EVENT_DECLARE
//   macro: declares one summand of the alphabet - its packed block, its
// arity, its name, its key, and a view constructor. _id is the C handle the
// generated names use; _name is the event's identity (the event core's
// decision 15), a string literal, the same one the C++ tag gives, and the
// source of its key. A name that is not a string literal fails to compile.
// Usage:
//     D_EVENT_DECLARE(on_resize, "ui.resize", int, int);
//     D_EVENT_PAYLOAD_TYPE(on_resize) block = { 800, 600 };
//     d_event_dispatcher_fire(&dispatcher,
//                             D_EVENT_KEY(on_resize),
//                             &block);
#define D_EVENT_DECLARE(_id, _name, ...)                                       \
    D_INTERNAL_EVENT_BLOCK(_id,                                                \
                           __VA_ARGS__)                                        \
                                                                               \
    D_INTERNAL_EVENT_IDENTITY(_id,                                             \
                              _name,                                           \
                              D_INTERNAL_EVENT_KEY_EXPR(_name))                \
                                                                               \
    typedef int D_CONCAT(d_event_declared_,                                    \
                         _id)

// D_EVENT_DECLARE_KEYED
//   macro: D_EVENT_DECLARE with the key given in place of the name's hash, for
// a project that keeps a list of its events' numbers: the form
// D_CFG_EVENT_KEY_EXPLICIT stands for, in every build. _key is an integer
// constant other than 0; the name is then only what the event is called.
// Nothing checks that two events' keys differ, as the list is the project's.
// Usage:
//     D_EVENT_DECLARE_KEYED(on_resize, "ui.resize", 0x1001u, int, int);
#define D_EVENT_DECLARE_KEYED(_id, _name, _key, ...)                           \
    D_INTERNAL_EVENT_KEY_CHECKED(_key);                                        \
                                                                               \
    D_INTERNAL_EVENT_BLOCK(_id,                                                \
                           __VA_ARGS__)                                        \
                                                                               \
    D_INTERNAL_EVENT_IDENTITY(_id,                                             \
                              _name,                                           \
                              D_INTERNAL_EVENT_KEY_GIVEN(_key))                \
                                                                               \
    typedef int D_CONCAT(d_event_declared_,                                    \
                         _id)
D_ENV_PP_VARIADIC_QUIET_END
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

// D_EVENT_DECLARE_EMPTY
//   macro: declares a summand carrying no payload, and its name, as
// D_EVENT_DECLARE. No block type is generated: C has no zero-sized object,
// and a one-byte placeholder would make an empty payload cost a byte on the
// wire. An empty occurrence is spelled with a NULL data pointer and size 0.
// Usage:
//     D_EVENT_DECLARE_EMPTY(on_close, "ui.close");
#define D_EVENT_DECLARE_EMPTY(_id, _name)                                      \
    enum                                                                       \
    {                                                                          \
        D_CONCAT(d_event_arity_,                                               \
                 _id) = 0                                                      \
    };                                                                         \
                                                                               \
    D_INTERNAL_EVENT_IDENTITY(_id,                                             \
                              _name,                                           \
                              D_INTERNAL_EVENT_KEY_EXPR(_name))                \
                                                                               \
    typedef int D_CONCAT(d_event_declared_,                                    \
                         _id)

// D_EVENT_DECLARE_EMPTY_KEYED
//   macro: D_EVENT_DECLARE_EMPTY with the key given, as
// D_EVENT_DECLARE_KEYED. Usage:
//     D_EVENT_DECLARE_EMPTY_KEYED(on_close, "ui.close", 0x1002u);
#define D_EVENT_DECLARE_EMPTY_KEYED(_id, _name, _key)                          \
    D_INTERNAL_EVENT_KEY_CHECKED(_key);                                        \
                                                                               \
    enum                                                                       \
    {                                                                          \
        D_CONCAT(d_event_arity_,                                               \
                 _id) = 0                                                      \
    };                                                                         \
                                                                               \
    D_INTERNAL_EVENT_IDENTITY(_id,                                             \
                              _name,                                           \
                              D_INTERNAL_EVENT_KEY_GIVEN(_key))                \
                                                                               \
    typedef int D_CONCAT(d_event_declared_,                                    \
                         _id)

#if D_CFG_EVENT_NAME_FROM_TYPE
// D_EVENT_DECLARE_BY_ID, D_EVENT_DECLARE_EMPTY_BY_ID
//   macros: D_EVENT_DECLARE and D_EVENT_DECLARE_EMPTY, the event named by its
// handle's spelling, under D_EVENT_NAMESPACE; with
// D_CFG_EVENT_NAME_FROM_TYPE 1 only. The C++ twin of an event named so is
// D_EVENT_BY_TYPE with a type spelled the same. Usage:
//     D_EVENT_DECLARE_BY_ID(on_resize, int, int);      // "on_resize"
    #if D_ENV_PP_HAS_VARIADIC_MACROS
        D_ENV_PP_VARIADIC_QUIET_BEGIN

        // D_EVENT_DECLARE_BY_ID
        //   macro: D_EVENT_DECLARE, the name the id's text.
        #define D_EVENT_DECLARE_BY_ID(_id, ...)                                \
            D_EVENT_DECLARE(_id,                                               \
                            #_id,                                              \
                            __VA_ARGS__)
        D_ENV_PP_VARIADIC_QUIET_END
    #endif

    // D_EVENT_DECLARE_EMPTY_BY_ID
    //   macro: D_EVENT_DECLARE_EMPTY, the name the id's text.
    #define D_EVENT_DECLARE_EMPTY_BY_ID(_id)                                   \
        D_EVENT_DECLARE_EMPTY(_id,                                             \
                              #_id)
#endif

// D_EVENT_KEY
//   macro: a declared summand's key.
#define D_EVENT_KEY(_name)          D_CONCAT(d_event_key_,                     \
                                             _name)()

// D_EVENT_NAME
//   macro: a declared summand's name.
#define D_EVENT_NAME(_name)         D_CONCAT(d_event_name_,                    \
                                             _name)()

// D_EVENT_ARITY
//   macro: a declared summand's arity.
#define D_EVENT_ARITY(_name)                                                   \
    ((uint32_t)D_CONCAT(d_event_arity_,                                        \
                        _name))

// D_EVENT_PAYLOAD
//   macro: a declared summand's typed view of a payload block.
#define D_EVENT_PAYLOAD(_name, _block)                                         \
    D_CONCAT(d_event_view_,                                                    \
             _name)(_block)


//==============================================================================
// 6.  SIZING CONSTANTS, MOVED
//==============================================================================
//   the table and queue capacities, the rehash threshold, and the growth
// factor used to be literal constants here. They are now knobs, and they live
// with the module that owns them:
//     D_EVENT_TABLE_DEFAULT_CAPACITY, _DEFAULT_BUCKETS, _LOAD_FACTOR_NUM,
//     _LOAD_FACTOR_DEN, _GROWTH_FACTOR   -> event_table_common.h
//     D_EVENT_QUEUE_DEFAULT_CAPACITY, _DEFAULT_BYTES
//                                        -> event_dispatcher_common.h
//   Each is now a read of a D_INTERNAL_* value resolved in config. A default
// living in a module header is a default nobody can override without editing
// the tree, which is the situation the dconfig cascade exists to end.


//==============================================================================
// 7.  STATUS CODES
//==============================================================================
// A formal failure and a mechanical failure are different things and are
// reported differently. D_EVENT_ERR_CAPACITY is mechanical: the arena is
// full. D_EVENT_ERR_KEY is formal: the key names no summand of the alphabet in
// force.

// dj_event_status
//   enum: outcome of a table or queue operation. Pinned values; stored as
// int32_t wherever a record carries one.
enum dj_event_status
{
    D_EVENT_OK           =  0,
    D_EVENT_ERR_NULL     = -1,  // a required argument was NULL
    D_EVENT_ERR_CAPACITY = -2,  // mechanical: arena or bucket array full
    D_EVENT_ERR_ALLOC    = -3,  // mechanical: allocation failed
    D_EVENT_ERR_NOT_FOUND= -4,  // no entry with the given handler id
    D_EVENT_ERR_KEY      = -5,  // formal: key names no summand of Sigma
    D_EVENT_ERR_STATE    = -6   // formal: operation undefined in this state
};

// D_EVENT_STRICT_ARG
//   macro: what every null-argument branch does before it returns
// D_EVENT_ERR_NULL. Under D_CFG_EVENT_STRICT_ARGS it asserts, so a malformed
// call stops at the caller; otherwise it does nothing and the call is
// reported. One spelling, two policies, no per-function #if - the same shape
// as memory's D_MEM_REQUIRE.
#if (D_INTERNAL_EVENT_STRICT_ARGS == 1)
    // std
    #include <assert.h>  // assert

    // D_EVENT_STRICT_ARG
    //   macro: asserts, so a malformed call stops at the caller.
    #define D_EVENT_STRICT_ARG()                                               \
        assert(!"a required argument was NULL (D_CFG_EVENT_STRICT_ARGS)")
#else
    // D_EVENT_STRICT_ARG
    //   macro: nothing; the call is reported.
    #define D_EVENT_STRICT_ARG()  ((void)0)
#endif


//==============================================================================
// 8.  LAYOUT ASSERTIONS
//==============================================================================
// one declaration, asserted in both dialects. The assertions are gated on the
// 64-bit data model rather than being unconditional: on a tier where the model
// differs the sizes differ legitimately, and a hard failure there would breach
// "degrade, never error". The offsets are asserted unconditionally because
// they are model independent.

#if (D_INTERNAL_EVENT_ASSERT_SIZES == 1)

    D_STATIC_ASSERT(sizeof(struct dj_event_payload) == 24,
                    "dj_event_payload layout drift");
    D_STATIC_ASSERT(sizeof(struct dj_event_occurrence) == 32,
                    "dj_event_occurrence layout drift");

#endif  // D_INTERNAL_EVENT_ASSERT_SIZES

#if (D_INTERNAL_EVENT_ASSERT_LAYOUT == 1)

D_STATIC_ASSERT(sizeof(dj_event_key) == 8,
                "dj_event_key must be exactly 64 bits (wire format)");
D_STATIC_ASSERT(sizeof(dj_handler_id) == 8,
                "dj_handler_id must be exactly 64 bits (wire format)");
D_STATIC_ASSERT(offsetof(struct dj_event_payload,
                         data) == 0,
                "dj_event_payload field drift");
D_STATIC_ASSERT(offsetof(struct dj_event_occurrence,
                         key) == 0,
                "dj_event_occurrence field drift");
D_STATIC_ASSERT((int)D_VERDICT_PASS == 0,
                "verdict pass must be 0 (pinned; wire format)");
D_STATIC_ASSERT((int)D_VERDICT_CONSUME == 1,
                "verdict consume must be 1 (pinned; wire format)");

#endif  // D_INTERNAL_EVENT_ASSERT_LAYOUT

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_EVENT_COMMON_H
