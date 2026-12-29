/*******************************************************************************
* djinterp [sync]                                                      datomic.c
*
* The atomic operations of datomic.h, for the backend datomic.h chose: the
* primitives each backend spells differently, the stamps that build every
* integer width's functions from them, and the pointer's, flag's and fences'
* functions, written out.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/sync/datomic.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.06
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../inc/djinterp/c/sync/datomic.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"  // framework root
#if D_ATOMIC_USE_STDATOMIC
    // std
    #include <stdatomic.h>  // atomic_load_explicit, atomic_compare_exchange_*
#elif D_ATOMIC_USE_WINDOWS
    // djinterp
    #include "../../../../inc/djinterp/c/sync/sync_windows.h"  // <windows.h> lean
    // windows
    #include <intrin.h>   // _InterlockedExchange8, _InterlockedAnd8
    #include <windows.h>  // InterlockedCompareExchange64, MemoryBarrier
#endif  // D_ATOMIC_USE_STDATOMIC


//==============================================================================
// 1.  BACKEND PRIMITIVES
//==============================================================================

// D_INTERNAL_ATOMIC_DO_INIT
// D_INTERNAL_ATOMIC_DO_LOAD
// D_INTERNAL_ATOMIC_DO_STORE
// D_INTERNAL_ATOMIC_DO_EXCHANGE
// D_INTERNAL_ATOMIC_DO_FETCH_ADD
// D_INTERNAL_ATOMIC_DO_FETCH_SUB
// D_INTERNAL_ATOMIC_DO_FETCH_OR
// D_INTERNAL_ATOMIC_DO_FETCH_XOR
// D_INTERNAL_ATOMIC_DO_FETCH_AND
//   macros (internal): one atomic primitive each, as the active backend
// spells it: (obj, arg..., vtype). The stamps of section 2 build every
// width's functions from them. On Windows, sizeof(vtype) picks the
// Interlocked function of the width: every branch compiles for every width,
// and the compiler drops the ones of other sizes.
// D_INTERNAL_ATOMIC_LOAD_ORDER
// D_INTERNAL_ATOMIC_STORE_ORDER
// D_INTERNAL_ATOMIC_FAILURE_ORDER
//   macro (internal): on the __atomic_* backend, the order a load, a store or
// a failed compare-and-exchange is given for the one asked for.
#if D_ATOMIC_USE_STDATOMIC

    #define D_INTERNAL_ATOMIC_DO_INIT(obj, val, vtype)                 \
        atomic_init((obj), (val))

    #define D_INTERNAL_ATOMIC_DO_LOAD(obj, order, vtype)               \
        atomic_load_explicit((obj), (order))

    #define D_INTERNAL_ATOMIC_DO_STORE(obj, val, order, vtype)         \
        atomic_store_explicit((obj), (val), (order))

    #define D_INTERNAL_ATOMIC_DO_EXCHANGE(obj, val, order, vtype)      \
        atomic_exchange_explicit((obj), (val), (order))

    #define D_INTERNAL_ATOMIC_DO_FETCH_ADD(obj, arg, order, vtype)     \
        atomic_fetch_add_explicit((obj), (arg), (order))

    #define D_INTERNAL_ATOMIC_DO_FETCH_SUB(obj, arg, order, vtype)     \
        atomic_fetch_sub_explicit((obj), (arg), (order))

    #define D_INTERNAL_ATOMIC_DO_FETCH_OR(obj, arg, order, vtype)      \
        atomic_fetch_or_explicit((obj), (arg), (order))

    #define D_INTERNAL_ATOMIC_DO_FETCH_XOR(obj, arg, order, vtype)     \
        atomic_fetch_xor_explicit((obj), (arg), (order))

    #define D_INTERNAL_ATOMIC_DO_FETCH_AND(obj, arg, order, vtype)     \
        atomic_fetch_and_explicit((obj), (arg), (order))

#elif D_ATOMIC_USE_GNU

    // an order a load can't take (release, acq_rel), or a store can't
    // (consume, acquire, acq_rel), becomes seq_cst, which is never weaker;
    // a failed compare-exchange can't release, so its order drops to the
    // strongest it can take. The enumerators match __ATOMIC_*'s values.
    #define D_INTERNAL_ATOMIC_LOAD_ORDER(order)                        \
        ( ( ((order) == D_MEMORY_ORDER_RELEASE) ||                     \
            ((order) == D_MEMORY_ORDER_ACQ_REL) )                      \
          ? __ATOMIC_SEQ_CST : (int)(order) )

    #define D_INTERNAL_ATOMIC_STORE_ORDER(order)                       \
        ( ( ((order) == D_MEMORY_ORDER_RELAXED) ||                     \
            ((order) == D_MEMORY_ORDER_RELEASE) )                      \
          ? (int)(order) : __ATOMIC_SEQ_CST )

    #define D_INTERNAL_ATOMIC_FAILURE_ORDER(order)                     \
        ( ((order) == D_MEMORY_ORDER_RELEASE) ? __ATOMIC_RELAXED       \
        : ((order) == D_MEMORY_ORDER_ACQ_REL) ? __ATOMIC_ACQUIRE       \
        : (int)(order) )

    #define D_INTERNAL_ATOMIC_DO_INIT(obj, val, vtype)                 \
        __atomic_store_n((obj), (val), __ATOMIC_RELAXED)

    #define D_INTERNAL_ATOMIC_DO_LOAD(obj, order, vtype)               \
        __atomic_load_n((obj), D_INTERNAL_ATOMIC_LOAD_ORDER(order))

    #define D_INTERNAL_ATOMIC_DO_STORE(obj, val, order, vtype)         \
        __atomic_store_n((obj), (val),                                 \
                         D_INTERNAL_ATOMIC_STORE_ORDER(order))

    #define D_INTERNAL_ATOMIC_DO_EXCHANGE(obj, val, order, vtype)      \
        __atomic_exchange_n((obj), (val), (int)(order))

    #define D_INTERNAL_ATOMIC_DO_FETCH_ADD(obj, arg, order, vtype)     \
        __atomic_fetch_add((obj), (arg), (int)(order))

    #define D_INTERNAL_ATOMIC_DO_FETCH_SUB(obj, arg, order, vtype)     \
        __atomic_fetch_sub((obj), (arg), (int)(order))

    #define D_INTERNAL_ATOMIC_DO_FETCH_OR(obj, arg, order, vtype)      \
        __atomic_fetch_or((obj), (arg), (int)(order))

    #define D_INTERNAL_ATOMIC_DO_FETCH_XOR(obj, arg, order, vtype)     \
        __atomic_fetch_xor((obj), (arg), (int)(order))

    #define D_INTERNAL_ATOMIC_DO_FETCH_AND(obj, arg, order, vtype)     \
        __atomic_fetch_and((obj), (arg), (int)(order))

#elif D_ATOMIC_USE_WINDOWS

    // the 8- and 16-bit widths take the _Interlocked intrinsics of their own
    // size (intrin.h); every branch compiles for every width, and only the
    // one of the type's size runs
    #define D_INTERNAL_ATOMIC_DO_INIT(obj, val, vtype)                 \
        (*(obj) = (val))

    #define D_INTERNAL_ATOMIC_DO_LOAD(obj, order, vtype)               \
        ( (sizeof(vtype) == 1)                                         \
          ? (vtype)_InterlockedCompareExchange8(                       \
                (char volatile*)(obj), 0, 0)                           \
          : (sizeof(vtype) == 2)                                       \
          ? (vtype)_InterlockedCompareExchange16(                      \
                (short volatile*)(obj), 0, 0)                          \
          : (sizeof(vtype) <= 4)                                       \
          ? (vtype)InterlockedCompareExchange(                         \
                (long volatile*)(obj), 0, 0)                           \
          : (vtype)InterlockedCompareExchange64(                       \
                (long long volatile*)(obj), 0, 0) )

    #define D_INTERNAL_ATOMIC_DO_EXCHANGE(obj, val, order, vtype)      \
        ( (sizeof(vtype) == 1)                                         \
          ? (vtype)_InterlockedExchange8(                              \
                (char volatile*)(obj), (char)(val))                    \
          : (sizeof(vtype) == 2)                                       \
          ? (vtype)_InterlockedExchange16(                             \
                (short volatile*)(obj), (short)(val))                  \
          : (sizeof(vtype) <= 4)                                       \
          ? (vtype)InterlockedExchange(                                \
                (long volatile*)(obj), (long)(val))                    \
          : (vtype)InterlockedExchange64(                              \
                (long long volatile*)(obj),                            \
                (long long)(val)) )

    #define D_INTERNAL_ATOMIC_DO_STORE(obj, val, order, vtype)         \
        do {                                                           \
            (void)D_INTERNAL_ATOMIC_DO_EXCHANGE(obj, val, order,       \
                                                vtype);                \
        } while (0)

    #define D_INTERNAL_ATOMIC_DO_FETCH_ADD(obj, arg, order, vtype)     \
        ( (sizeof(vtype) == 1)                                         \
          ? (vtype)_InterlockedExchangeAdd8(                           \
                (char volatile*)(obj), (char)(arg))                    \
          : (sizeof(vtype) == 2)                                       \
          ? (vtype)_InterlockedExchangeAdd16(                          \
                (short volatile*)(obj), (short)(arg))                  \
          : (sizeof(vtype) <= 4)                                       \
          ? (vtype)InterlockedExchangeAdd(                             \
                (long volatile*)(obj), (long)(arg))                    \
          : (vtype)InterlockedExchangeAdd64(                           \
                (long long volatile*)(obj),                            \
                (long long)(arg)) )

    #define D_INTERNAL_ATOMIC_DO_FETCH_SUB(obj, arg, order, vtype)     \
        ( (sizeof(vtype) == 1)                                         \
          ? (vtype)_InterlockedExchangeAdd8(                           \
                (char volatile*)(obj), (char)(0u - (unsigned)(arg)))   \
          : (sizeof(vtype) == 2)                                       \
          ? (vtype)_InterlockedExchangeAdd16(                          \
                (short volatile*)(obj),                                \
                (short)(0u - (unsigned)(arg)))                         \
          : (sizeof(vtype) <= 4)                                       \
          ? (vtype)InterlockedExchangeAdd(                             \
                (long volatile*)(obj), -(long)(arg))                   \
          : (vtype)InterlockedExchangeAdd64(                           \
                (long long volatile*)(obj),                            \
                -(long long)(arg)) )

    #define D_INTERNAL_ATOMIC_DO_FETCH_OR(obj, arg, order, vtype)      \
        ( (sizeof(vtype) == 1)                                         \
          ? (vtype)_InterlockedOr8(                                    \
                (char volatile*)(obj), (char)(arg))                    \
          : (sizeof(vtype) == 2)                                       \
          ? (vtype)_InterlockedOr16(                                   \
                (short volatile*)(obj), (short)(arg))                  \
          : (sizeof(vtype) <= 4)                                       \
          ? (vtype)InterlockedOr(                                      \
                (long volatile*)(obj), (long)(arg))                    \
          : (vtype)InterlockedOr64(                                    \
                (long long volatile*)(obj),                            \
                (long long)(arg)) )

    #define D_INTERNAL_ATOMIC_DO_FETCH_XOR(obj, arg, order, vtype)     \
        ( (sizeof(vtype) == 1)                                         \
          ? (vtype)_InterlockedXor8(                                   \
                (char volatile*)(obj), (char)(arg))                    \
          : (sizeof(vtype) == 2)                                       \
          ? (vtype)_InterlockedXor16(                                  \
                (short volatile*)(obj), (short)(arg))                  \
          : (sizeof(vtype) <= 4)                                       \
          ? (vtype)InterlockedXor(                                     \
                (long volatile*)(obj), (long)(arg))                    \
          : (vtype)InterlockedXor64(                                   \
                (long long volatile*)(obj),                            \
                (long long)(arg)) )

    #define D_INTERNAL_ATOMIC_DO_FETCH_AND(obj, arg, order, vtype)     \
        ( (sizeof(vtype) == 1)                                         \
          ? (vtype)_InterlockedAnd8(                                   \
                (char volatile*)(obj), (char)(arg))                    \
          : (sizeof(vtype) == 2)                                       \
          ? (vtype)_InterlockedAnd16(                                  \
                (short volatile*)(obj), (short)(arg))                  \
          : (sizeof(vtype) <= 4)                                       \
          ? (vtype)InterlockedAnd(                                     \
                (long volatile*)(obj), (long)(arg))                    \
          : (vtype)InterlockedAnd64(                                   \
                (long long volatile*)(obj),                            \
                (long long)(arg)) )

#else  /* D_ATOMIC_USE_SYNC */

    #define D_INTERNAL_ATOMIC_DO_INIT(obj, val, vtype)                 \
        (*(obj) = (val))

    // the __sync_* builtins take no order: each is a full barrier, which
    // is never weaker than the order asked for
    #define D_INTERNAL_ATOMIC_DO_LOAD(obj, order, vtype)               \
        ((void)(order), __sync_val_compare_and_swap((vtype*)(obj), 0, 0))

    // __sync_lock_test_and_set is an acquire barrier only, so on ARM or
    // POWER earlier stores could become visible after it: the full barrier
    // before it makes the store a release, and the one after, seq_cst
    #define D_INTERNAL_ATOMIC_DO_STORE(obj, val, order, vtype)         \
        do {                                                           \
            (void)(order);                                             \
            __sync_synchronize();                                      \
            (void)__sync_lock_test_and_set((obj), (val));              \
            __sync_synchronize();                                      \
        } while (0)

    #define D_INTERNAL_ATOMIC_DO_EXCHANGE(obj, val, order, vtype)      \
        ((void)(order), (vtype)__sync_lock_test_and_set((obj), (val)))

    #define D_INTERNAL_ATOMIC_DO_FETCH_ADD(obj, arg, order, vtype)     \
        ((void)(order), __sync_fetch_and_add((obj), (arg)))

    #define D_INTERNAL_ATOMIC_DO_FETCH_SUB(obj, arg, order, vtype)     \
        ((void)(order), __sync_fetch_and_sub((obj), (arg)))

    #define D_INTERNAL_ATOMIC_DO_FETCH_OR(obj, arg, order, vtype)      \
        ((void)(order), __sync_fetch_and_or((obj), (arg)))

    #define D_INTERNAL_ATOMIC_DO_FETCH_XOR(obj, arg, order, vtype)     \
        ((void)(order), __sync_fetch_and_xor((obj), (arg)))

    #define D_INTERNAL_ATOMIC_DO_FETCH_AND(obj, arg, order, vtype)     \
        ((void)(order), __sync_fetch_and_and((obj), (arg)))

#endif  // D_ATOMIC_USE_STDATOMIC


//==============================================================================
// 2.  DEFINITION STAMPS
//==============================================================================
// each stamp defines a width's functions for one row of D_ATOMIC_INTEGER_TYPES,
// (suffix, value_type, atomic_type, zero): the plain form and the _explicit
// one. Section 3 expands each over every row.

// 2.1    Init, load, store and exchange
//------------------------------------------------------------------------------
// D_INTERNAL_ATOMIC_IMPL_INIT
//   macro (internal): defines d_atomic_init_<sfx>.
#define D_INTERNAL_ATOMIC_IMPL_INIT(sfx, vtype, atype, zero)          \
    void                                                               \
    d_atomic_init_##sfx                                                \
    (                                                                  \
        atype* _obj,                                                   \
        vtype  _value                                                  \
    )                                                                  \
    {                                                                  \
        if (_obj)                                                      \
        {                                                              \
            D_INTERNAL_ATOMIC_DO_INIT(_obj, _value, vtype);            \
        }                                                              \
                                                                       \
        return;                                                        \
    }

// D_INTERNAL_ATOMIC_IMPL_LOAD
//   macro (internal): defines d_atomic_load_<sfx> and its _explicit form.
#define D_INTERNAL_ATOMIC_IMPL_LOAD(sfx, vtype, atype, zero)          \
    vtype                                                              \
    d_atomic_load_##sfx##_explicit                                     \
    (                                                                  \
        const atype*   _obj,                                           \
        dj_memory_order _order                                          \
    )                                                                  \
    {                                                                  \
        if (!_obj)                                                     \
        {                                                              \
            return zero;                                               \
        }                                                              \
                                                                       \
        return (vtype)D_INTERNAL_ATOMIC_DO_LOAD(                       \
                          _obj, _order, vtype);                        \
    }                                                                  \
                                                                       \
    vtype                                                              \
    d_atomic_load_##sfx                                                \
    (                                                                  \
        const atype* _obj                                              \
    )                                                                  \
    {                                                                  \
        return d_atomic_load_##sfx##_explicit(                         \
                   _obj,                                               \
                   D_MEMORY_ORDER_SEQ_CST);                            \
    }

// D_INTERNAL_ATOMIC_IMPL_STORE
//   macro (internal): defines d_atomic_store_<sfx> and its _explicit form.
#define D_INTERNAL_ATOMIC_IMPL_STORE(sfx, vtype, atype, zero)         \
    void                                                               \
    d_atomic_store_##sfx##_explicit                                    \
    (                                                                  \
        atype*         _obj,                                           \
        vtype          _value,                                         \
        dj_memory_order _order                                          \
    )                                                                  \
    {                                                                  \
        if (_obj)                                                      \
        {                                                              \
            D_INTERNAL_ATOMIC_DO_STORE(                                \
                _obj, _value, _order, vtype);                          \
        }                                                              \
                                                                       \
        return;                                                        \
    }                                                                  \
                                                                       \
    void                                                               \
    d_atomic_store_##sfx                                               \
    (                                                                  \
        atype* _obj,                                                   \
        vtype  _value                                                  \
    )                                                                  \
    {                                                                  \
        d_atomic_store_##sfx##_explicit(                               \
            _obj,                                                      \
            _value,                                                    \
            D_MEMORY_ORDER_SEQ_CST);                                   \
                                                                       \
        return;                                                        \
    }

// D_INTERNAL_ATOMIC_IMPL_EXCHANGE
//   macro (internal): defines d_atomic_exchange_<sfx> and its _explicit form.
#define D_INTERNAL_ATOMIC_IMPL_EXCHANGE(sfx, vtype, atype, zero)      \
    vtype                                                              \
    d_atomic_exchange_##sfx##_explicit                                 \
    (                                                                  \
        atype*         _obj,                                           \
        vtype          _value,                                         \
        dj_memory_order _order                                          \
    )                                                                  \
    {                                                                  \
        if (!_obj)                                                     \
        {                                                              \
            return zero;                                               \
        }                                                              \
                                                                       \
        return (vtype)D_INTERNAL_ATOMIC_DO_EXCHANGE(                   \
                          _obj, _value, _order, vtype);                \
    }                                                                  \
                                                                       \
    vtype                                                              \
    d_atomic_exchange_##sfx                                            \
    (                                                                  \
        atype* _obj,                                                   \
        vtype  _value                                                  \
    )                                                                  \
    {                                                                  \
        return d_atomic_exchange_##sfx##_explicit(                     \
                   _obj,                                               \
                   _value,                                             \
                   D_MEMORY_ORDER_SEQ_CST);                            \
    }

// 2.2    Fetch and modify
//------------------------------------------------------------------------------
// D_INTERNAL_ATOMIC_IMPL_FETCH
//   macro (internal): defines one fetch-and-modify operation, plain and
// _explicit, from its primitive, for one row.
#define D_INTERNAL_ATOMIC_IMPL_FETCH(do_op, opname,                    \
                                      sfx, vtype, atype, zero)        \
    vtype                                                              \
    d_atomic_fetch_##opname##_##sfx##_explicit                         \
    (                                                                  \
        atype*         _obj,                                           \
        vtype          _arg,                                           \
        dj_memory_order _order                                          \
    )                                                                  \
    {                                                                  \
        if (!_obj)                                                     \
        {                                                              \
            return zero;                                               \
        }                                                              \
                                                                       \
        return (vtype)do_op(_obj, _arg, _order, vtype);                \
    }                                                                  \
                                                                       \
    vtype                                                              \
    d_atomic_fetch_##opname##_##sfx                                    \
    (                                                                  \
        atype* _obj,                                                   \
        vtype  _arg                                                    \
    )                                                                  \
    {                                                                  \
        return d_atomic_fetch_##opname##_##sfx##_explicit(             \
                   _obj,                                               \
                   _arg,                                               \
                   D_MEMORY_ORDER_SEQ_CST);                            \
    }

// D_INTERNAL_ATOMIC_IMPL_FETCH_ADD
//   macro (internal): D_INTERNAL_ATOMIC_IMPL_FETCH bound to add, a stamp
// section 3 expands, as are the four below.
#define D_INTERNAL_ATOMIC_IMPL_FETCH_ADD(sfx, vtype, atype, zero)     \
    D_INTERNAL_ATOMIC_IMPL_FETCH(                                      \
        D_INTERNAL_ATOMIC_DO_FETCH_ADD, add,                           \
        sfx, vtype, atype, zero)

// D_INTERNAL_ATOMIC_IMPL_FETCH_SUB
//   macro (internal): bound to sub.
#define D_INTERNAL_ATOMIC_IMPL_FETCH_SUB(sfx, vtype, atype, zero)     \
    D_INTERNAL_ATOMIC_IMPL_FETCH(                                      \
        D_INTERNAL_ATOMIC_DO_FETCH_SUB, sub,                           \
        sfx, vtype, atype, zero)

// D_INTERNAL_ATOMIC_IMPL_FETCH_OR
//   macro (internal): bound to or.
#define D_INTERNAL_ATOMIC_IMPL_FETCH_OR(sfx, vtype, atype, zero)      \
    D_INTERNAL_ATOMIC_IMPL_FETCH(                                      \
        D_INTERNAL_ATOMIC_DO_FETCH_OR, or,                             \
        sfx, vtype, atype, zero)

// D_INTERNAL_ATOMIC_IMPL_FETCH_XOR
//   macro (internal): bound to xor.
#define D_INTERNAL_ATOMIC_IMPL_FETCH_XOR(sfx, vtype, atype, zero)     \
    D_INTERNAL_ATOMIC_IMPL_FETCH(                                      \
        D_INTERNAL_ATOMIC_DO_FETCH_XOR, xor,                           \
        sfx, vtype, atype, zero)

// D_INTERNAL_ATOMIC_IMPL_FETCH_AND
//   macro (internal): bound to and.
#define D_INTERNAL_ATOMIC_IMPL_FETCH_AND(sfx, vtype, atype, zero)     \
    D_INTERNAL_ATOMIC_IMPL_FETCH(                                      \
        D_INTERNAL_ATOMIC_DO_FETCH_AND, and,                           \
        sfx, vtype, atype, zero)

// 2.3    Compare and exchange
//------------------------------------------------------------------------------
// D_INTERNAL_ATOMIC_IMPL_CAS
//   macro (internal): defines the four compare-and-exchange functions for one
// row. A compare-and-exchange needs a local and a conditional update of
// *_expected, so it is no expression primitive: the stamp is written per
// backend, the standard's alone and the three fallbacks' through
// D_INTERNAL_ATOMIC_DO_CAS.
#if D_ATOMIC_USE_STDATOMIC

#define D_INTERNAL_ATOMIC_IMPL_CAS(sfx, vtype, atype, zero)           \
    bool                                                               \
    d_atomic_compare_exchange_strong_##sfx##_explicit                   \
    (                                                                  \
        atype*         _obj,                                           \
        vtype*         _expected,                                      \
        vtype          _desired,                                       \
        dj_memory_order _success,                                       \
        dj_memory_order _failure                                        \
    )                                                                  \
    {                                                                  \
        if ( (!_obj) || (!_expected) )                                 \
        {                                                              \
            return false;                                              \
        }                                                              \
                                                                       \
        return atomic_compare_exchange_strong_explicit(                 \
                   _obj, _expected, _desired,                          \
                   _success, _failure);                                \
    }                                                                  \
                                                                       \
    bool                                                               \
    d_atomic_compare_exchange_weak_##sfx##_explicit                     \
    (                                                                  \
        atype*         _obj,                                           \
        vtype*         _expected,                                      \
        vtype          _desired,                                       \
        dj_memory_order _success,                                       \
        dj_memory_order _failure                                        \
    )                                                                  \
    {                                                                  \
        if ( (!_obj) || (!_expected) )                                 \
        {                                                              \
            return false;                                              \
        }                                                              \
                                                                       \
        return atomic_compare_exchange_weak_explicit(                   \
                   _obj, _expected, _desired,                          \
                   _success, _failure);                                \
    }                                                                  \
                                                                       \
    bool                                                               \
    d_atomic_compare_exchange_strong_##sfx                              \
    (                                                                  \
        atype* _obj,                                                   \
        vtype* _expected,                                              \
        vtype  _desired                                                \
    )                                                                  \
    {                                                                  \
        return d_atomic_compare_exchange_strong_##sfx##_explicit(       \
                   _obj, _expected, _desired,                          \
                   D_MEMORY_ORDER_SEQ_CST,                             \
                   D_MEMORY_ORDER_SEQ_CST);                            \
    }                                                                  \
                                                                       \
    bool                                                               \
    d_atomic_compare_exchange_weak_##sfx                                \
    (                                                                  \
        atype* _obj,                                                   \
        vtype* _expected,                                              \
        vtype  _desired                                                \
    )                                                                  \
    {                                                                  \
        return d_atomic_compare_exchange_weak_##sfx##_explicit(         \
                   _obj, _expected, _desired,                          \
                   D_MEMORY_ORDER_SEQ_CST,                             \
                   D_MEMORY_ORDER_SEQ_CST);                            \
    }

#else
       /* weak == strong on these backends (no spurious failure)   */

// D_INTERNAL_ATOMIC_DO_CAS
//   macro (internal): one compare-and-exchange on a fallback backend: true on
// a match; otherwise false, with the object's value written to *expected_ptr.
// Only the __atomic_* backend reads the orders.
#if D_ATOMIC_USE_GNU
    #define D_INTERNAL_ATOMIC_DO_CAS(obj, expected_ptr, desired,       \
                                      old_out, vtype, success, failure) \
        do {                                                           \
            vtype d_internal_seen = *(expected_ptr);                   \
                                                                       \
            (void)__atomic_compare_exchange_n(                         \
                (obj), &d_internal_seen, (desired), false,             \
                (int)(success),                                        \
                D_INTERNAL_ATOMIC_FAILURE_ORDER(failure));             \
            *(old_out) = d_internal_seen;                              \
        } while (0)
#elif D_ATOMIC_USE_WINDOWS
    #define D_INTERNAL_ATOMIC_DO_CAS(obj, expected_ptr, desired,       \
                                      old_out, vtype, success, failure) \
        do {                                                           \
            if (sizeof(vtype) == 1)                                    \
            {                                                          \
                *(old_out) = (vtype)_InterlockedCompareExchange8(      \
                                 (char volatile*)(obj),                \
                                 (char)(desired),                      \
                                 (char)*(expected_ptr));               \
            }                                                          \
            else if (sizeof(vtype) == 2)                               \
            {                                                          \
                *(old_out) = (vtype)_InterlockedCompareExchange16(     \
                                 (short volatile*)(obj),               \
                                 (short)(desired),                     \
                                 (short)*(expected_ptr));              \
            }                                                          \
            else if (sizeof(vtype) <= 4)                               \
            {                                                          \
                *(old_out) = (vtype)InterlockedCompareExchange(        \
                                 (long volatile*)(obj),                \
                                 (long)(desired),                      \
                                 (long)*(expected_ptr));               \
            }                                                          \
            else                                                       \
            {                                                          \
                *(old_out) = (vtype)InterlockedCompareExchange64(      \
                                 (long long volatile*)(obj),           \
                                 (long long)(desired),                 \
                                 (long long)*(expected_ptr));          \
            }                                                          \
        } while (0)
#else
    #define D_INTERNAL_ATOMIC_DO_CAS(obj, expected_ptr, desired,       \
                                      old_out, vtype, success, failure) \
        do {                                                           \
            *(old_out) = (vtype)__sync_val_compare_and_swap(           \
                             (obj), *(expected_ptr), (desired));        \
        } while (0)
#endif

#define D_INTERNAL_ATOMIC_IMPL_CAS(sfx, vtype, atype, zero)           \
    bool                                                               \
    d_atomic_compare_exchange_strong_##sfx##_explicit                   \
    (                                                                  \
        atype*         _obj,                                           \
        vtype*         _expected,                                      \
        vtype          _desired,                                       \
        dj_memory_order _success,                                       \
        dj_memory_order _failure                                        \
    )                                                                  \
    {                                                                  \
        vtype old_val;                                                 \
                                                                       \
        (void)_success;                                                \
        (void)_failure;                                                \
                                                                       \
        if ( (!_obj) || (!_expected) )                                 \
        {                                                              \
            return false;                                              \
        }                                                              \
                                                                       \
        D_INTERNAL_ATOMIC_DO_CAS(_obj, _expected, _desired,            \
                                  &old_val, vtype, _success, _failure); \
                                                                       \
        if (old_val == *_expected)                                     \
        {                                                              \
            return true;                                               \
        }                                                              \
                                                                       \
        *_expected = old_val;                                          \
                                                                       \
        return false;                                                  \
    }                                                                  \
                                                                       \
    bool                                                               \
    d_atomic_compare_exchange_weak_##sfx##_explicit                     \
    (                                                                  \
        atype*         _obj,                                           \
        vtype*         _expected,                                      \
        vtype          _desired,                                       \
        dj_memory_order _success,                                       \
        dj_memory_order _failure                                        \
    )                                                                  \
    {                                                                  \
        return d_atomic_compare_exchange_strong_##sfx##_explicit(       \
                   _obj, _expected, _desired,                          \
                   _success, _failure);                                \
    }                                                                  \
                                                                       \
    bool                                                               \
    d_atomic_compare_exchange_strong_##sfx                              \
    (                                                                  \
        atype* _obj,                                                   \
        vtype* _expected,                                              \
        vtype  _desired                                                \
    )                                                                  \
    {                                                                  \
        return d_atomic_compare_exchange_strong_##sfx##_explicit(       \
                   _obj, _expected, _desired,                          \
                   D_MEMORY_ORDER_SEQ_CST,                             \
                   D_MEMORY_ORDER_SEQ_CST);                            \
    }                                                                  \
                                                                       \
    bool                                                               \
    d_atomic_compare_exchange_weak_##sfx                                \
    (                                                                  \
        atype* _obj,                                                   \
        vtype* _expected,                                              \
        vtype  _desired                                                \
    )                                                                  \
    {                                                                  \
        return d_atomic_compare_exchange_strong_##sfx##_explicit(       \
                   _obj, _expected, _desired,                          \
                   D_MEMORY_ORDER_SEQ_CST,                             \
                   D_MEMORY_ORDER_SEQ_CST);                            \
    }

#endif  // D_ATOMIC_USE_STDATOMIC


//==============================================================================
// 3.  THE INTEGER WIDTHS
//==============================================================================
// every stamp of section 2, over every row of D_ATOMIC_INTEGER_TYPES.

D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_IMPL_INIT)
D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_IMPL_LOAD)
D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_IMPL_STORE)
D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_IMPL_EXCHANGE)
D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_IMPL_CAS)
D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_IMPL_FETCH_ADD)
D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_IMPL_FETCH_SUB)
D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_IMPL_FETCH_OR)
D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_IMPL_FETCH_XOR)
D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_IMPL_FETCH_AND)


//==============================================================================
// 4.  THE POINTER
//==============================================================================

/*
d_atomic_init_ptr
  A plain store on the fallbacks, and atomic_init on the standard backend: the
object is not shared yet, so no ordering is needed.
*/
void
d_atomic_init_ptr(
    dj_atomic_ptr* _obj,
    void*         _value
)
{
    if (_obj)
    {
#if D_ATOMIC_USE_STDATOMIC
        atomic_init(_obj,
                    _value);
#else
        *_obj = _value;
#endif
    }

    return;
}

/*
d_atomic_load_ptr_explicit
  Each backend's load, with a NULL object answered first. The __atomic_* backend
gives a load the strongest order it can take for one it cannot; Windows reads
with a compare-exchange of 0 for 0, and the __sync_* backend likewise, both full
barriers.
*/
void*
d_atomic_load_ptr_explicit(
    const dj_atomic_ptr* _obj,
    dj_memory_order      _order
)
{
    if (!_obj)
    {
        return NULL;
    }

#if D_ATOMIC_USE_STDATOMIC
    return atomic_load_explicit((dj_atomic_ptr*)_obj,
                                _order);
#elif D_ATOMIC_USE_GNU
    return __atomic_load_n((void* const volatile*)_obj,
                           D_INTERNAL_ATOMIC_LOAD_ORDER(_order));
#elif D_ATOMIC_USE_WINDOWS
    #if defined(_WIN64)
        return (void*)InterlockedCompareExchange64(
                   (long long volatile*)_obj,
                   0,
                   0);
    #else
        return (void*)(size_t)InterlockedCompareExchange(
                   (long volatile*)_obj,
                   0,
                   0);
    #endif
#else
    (void)_order;

    return (void*)__sync_val_compare_and_swap(
               (void* volatile*)_obj,
               NULL,
               NULL);
#endif
}

/*
d_atomic_load_ptr
  The _explicit form at sequential consistency.
*/
void*
d_atomic_load_ptr(
    const dj_atomic_ptr* _obj
)
{
    return d_atomic_load_ptr_explicit(_obj,
                                      D_MEMORY_ORDER_SEQ_CST);
}

/*
d_atomic_store_ptr_explicit
  Each backend's store, with a NULL object ignored. Windows and the __sync_*
backend store by exchange, which is a full barrier and so never weaker than the
order asked for.
*/
void
d_atomic_store_ptr_explicit(
    dj_atomic_ptr*  _obj,
    void*           _value,
    dj_memory_order _order
)
{
    if (!_obj)
    {
        return;
    }

#if D_ATOMIC_USE_STDATOMIC
    atomic_store_explicit(_obj,
                          _value,
                          _order);
#elif D_ATOMIC_USE_GNU
    __atomic_store_n((void* volatile*)_obj,
                     _value,
                     D_INTERNAL_ATOMIC_STORE_ORDER(_order));
#elif D_ATOMIC_USE_WINDOWS
    #if defined(_WIN64)
        InterlockedExchange64(
            (long long volatile*)_obj,
            (long long)(size_t)_value);
    #else
        InterlockedExchange(
            (long volatile*)_obj,
            (long)(size_t)_value);
    #endif
#else
    // a full barrier first, so the exchange (an acquire barrier only) is a
    // release, as D_INTERNAL_ATOMIC_DO_STORE says
    (void)_order;
    __sync_synchronize();
    (void)__sync_lock_test_and_set(
        (void* volatile*)_obj,
        _value);
    __sync_synchronize();
#endif

    return;
}

/*
d_atomic_store_ptr
  The _explicit form at sequential consistency.
*/
void
d_atomic_store_ptr(
    dj_atomic_ptr* _obj,
    void*          _value
)
{
    d_atomic_store_ptr_explicit(_obj,
                                _value,
                                D_MEMORY_ORDER_SEQ_CST);

    return;
}

/*
d_atomic_exchange_ptr_explicit
  Each backend's exchange, with a NULL object answered first; Windows uses the
pointer-sized InterlockedExchangePointer.
*/
void*
d_atomic_exchange_ptr_explicit(
    dj_atomic_ptr*  _obj,
    void*           _value,
    dj_memory_order _order
)
{
    if (!_obj)
    {
        return NULL;
    }

#if D_ATOMIC_USE_STDATOMIC
    return atomic_exchange_explicit(_obj,
                                    _value,
                                    _order);
#elif D_ATOMIC_USE_GNU
    return __atomic_exchange_n((void* volatile*)_obj,
                               _value,
                               (int)_order);
#elif D_ATOMIC_USE_WINDOWS
    #if defined(_WIN64)
        return (void*)InterlockedExchange64(
                   (long long volatile*)_obj,
                   (long long)(size_t)_value);
    #else
        return (void*)(size_t)InterlockedExchange(
                   (long volatile*)_obj,
                   (long)(size_t)_value);
    #endif
#else
    (void)_order;

    return (void*)__sync_lock_test_and_set(
               (void* volatile*)_obj,
               _value);
#endif
}

/*
d_atomic_exchange_ptr
  The _explicit form at sequential consistency.
*/
void*
d_atomic_exchange_ptr(
    dj_atomic_ptr* _obj,
    void*          _value
)
{
    return d_atomic_exchange_ptr_explicit(
               _obj,
               _value,
               D_MEMORY_ORDER_SEQ_CST);
}

/*
d_atomic_compare_exchange_strong_ptr_explicit
  Each backend's compare-and-exchange. On a fallback the old value is read in
the same step that compares, and copied into *_expected when it differs, so a
caller's loop sees what it raced with.
*/
bool
d_atomic_compare_exchange_strong_ptr_explicit(
    dj_atomic_ptr*  _obj,
    void**          _expected,
    void*           _desired,
    dj_memory_order _success,
    dj_memory_order _failure
)
{
#if !D_ATOMIC_USE_STDATOMIC
    void* old_val = NULL;
#endif

    if ( (!_obj) ||
         (!_expected) )
    {
        return false;
    }

#if D_ATOMIC_USE_STDATOMIC
    return atomic_compare_exchange_strong_explicit(
               _obj,
               _expected,
               _desired,
               _success,
               _failure);
#elif D_ATOMIC_USE_GNU
    (void)old_val;

    return __atomic_compare_exchange_n(
               (void* volatile*)_obj,
               _expected,
               _desired,
               false,
               (int)_success,
               D_INTERNAL_ATOMIC_FAILURE_ORDER(_failure));
#elif D_ATOMIC_USE_WINDOWS
    (void)_success;
    (void)_failure;

    #if defined(_WIN64)
        old_val = (void*)InterlockedCompareExchange64(
                      (long long volatile*)_obj,
                      (long long)(size_t)_desired,
                      (long long)(size_t)*_expected);
    #else
        old_val = (void*)(size_t)InterlockedCompareExchange(
                      (long volatile*)_obj,
                      (long)(size_t)_desired,
                      (long)(size_t)*_expected);
    #endif

    if (old_val == *_expected)
    {
        return true;
    }

    *_expected = old_val;

    return false;
#else
    (void)_success;
    (void)_failure;

    old_val = (void*)__sync_val_compare_and_swap(
                  (void* volatile*)_obj,
                  *_expected,
                  _desired);

    if (old_val == *_expected)
    {
        return true;
    }

    *_expected = old_val;

    return false;
#endif
}

/*
d_atomic_compare_exchange_strong_ptr
  The _explicit form at sequential consistency, for success and failure.
*/
bool
d_atomic_compare_exchange_strong_ptr(
    dj_atomic_ptr* _obj,
    void**         _expected,
    void*          _desired
)
{
    return d_atomic_compare_exchange_strong_ptr_explicit(
               _obj,
               _expected,
               _desired,
               D_MEMORY_ORDER_SEQ_CST,
               D_MEMORY_ORDER_SEQ_CST);
}

/*
d_atomic_compare_exchange_weak_ptr_explicit
  The weak form where the standard and the __atomic_* builtins have one;
elsewhere the strong form, which never fails spuriously and so keeps the weak
form's contract.
*/
bool
d_atomic_compare_exchange_weak_ptr_explicit(
    dj_atomic_ptr*  _obj,
    void**          _expected,
    void*           _desired,
    dj_memory_order _success,
    dj_memory_order _failure
)
{
#if D_ATOMIC_USE_STDATOMIC
    if ( (!_obj) ||
         (!_expected) )
    {
        return false;
    }

    return atomic_compare_exchange_weak_explicit(
               _obj,
               _expected,
               _desired,
               _success,
               _failure);
#elif D_ATOMIC_USE_GNU
    if ( (!_obj) ||
         (!_expected) )
    {
        return false;
    }

    return __atomic_compare_exchange_n(
               (void* volatile*)_obj,
               _expected,
               _desired,
               true,
               (int)_success,
               D_INTERNAL_ATOMIC_FAILURE_ORDER(_failure));
#else
    return d_atomic_compare_exchange_strong_ptr_explicit(
               _obj,
               _expected,
               _desired,
               _success,
               _failure);
#endif
}

/*
d_atomic_compare_exchange_weak_ptr
  The _explicit form at sequential consistency, for success and failure.
*/
bool
d_atomic_compare_exchange_weak_ptr(
    dj_atomic_ptr* _obj,
    void**         _expected,
    void*          _desired
)
{
    return d_atomic_compare_exchange_weak_ptr_explicit(
               _obj,
               _expected,
               _desired,
               D_MEMORY_ORDER_SEQ_CST,
               D_MEMORY_ORDER_SEQ_CST);
}


//==============================================================================
// 5.  THE FLAG
//==============================================================================

/*
d_atomic_flag_test_and_set_explicit
  Each backend's exchange of 1 into the flag, the old value turned into a bool;
a NULL flag answers false.
*/
bool
d_atomic_flag_test_and_set_explicit(
    dj_atomic_flag* _flag,
    dj_memory_order _order
)
{
    if (!_flag)
    {
        return false;
    }

#if D_ATOMIC_USE_STDATOMIC
    return atomic_flag_test_and_set_explicit(_flag,
                                             _order);
#elif D_ATOMIC_USE_GNU
    return (__atomic_exchange_n(&_flag->value,
                                1,
                                (int)_order) != 0);
#elif D_ATOMIC_USE_WINDOWS
    (void)_order;

    return (bool)InterlockedExchange(&_flag->value,
                                     1L);
#else
    (void)_order;

    return (bool)__sync_lock_test_and_set(&_flag->value,
                                          1);
#endif
}

/*
d_atomic_flag_test_and_set
  The _explicit form at sequential consistency.
*/
bool
d_atomic_flag_test_and_set(
    dj_atomic_flag* _flag
)
{
    return d_atomic_flag_test_and_set_explicit(
               _flag,
               D_MEMORY_ORDER_SEQ_CST);
}

/*
d_atomic_flag_clear_explicit
  Each backend's store of 0, with a NULL flag ignored; the __atomic_* backend
gives a store the strongest order it can take for one it cannot.
*/
void
d_atomic_flag_clear_explicit(
    dj_atomic_flag* _flag,
    dj_memory_order _order
)
{
    if (!_flag)
    {
        return;
    }

#if D_ATOMIC_USE_STDATOMIC
    atomic_flag_clear_explicit(_flag,
                               _order);
#elif D_ATOMIC_USE_GNU
    __atomic_store_n(&_flag->value,
                     0,
                     D_INTERNAL_ATOMIC_STORE_ORDER(_order));
#elif D_ATOMIC_USE_WINDOWS
    (void)_order;
    InterlockedExchange(&_flag->value,
                        0L);
#else
    (void)_order;
    __sync_lock_release(&_flag->value);
#endif

    return;
}

/*
d_atomic_flag_clear
  The _explicit form at sequential consistency.
*/
void
d_atomic_flag_clear(
    dj_atomic_flag* _flag
)
{
    d_atomic_flag_clear_explicit(_flag,
                                 D_MEMORY_ORDER_SEQ_CST);

    return;
}


//==============================================================================
// 6.  FENCES AND LOCK-FREEDOM
//==============================================================================

/*
d_atomic_thread_fence
  The standard's fence, or the __atomic_* builtin's; Windows' MemoryBarrier and
__sync_synchronize are full fences, never weaker than the order asked for.
*/
void
d_atomic_thread_fence(
    dj_memory_order _order
)
{
#if D_ATOMIC_USE_STDATOMIC
    atomic_thread_fence(_order);
#elif D_ATOMIC_USE_GNU
    __atomic_thread_fence((int)_order);
#elif D_ATOMIC_USE_WINDOWS
    (void)_order;
    MemoryBarrier();
#else
    (void)_order;
    __sync_synchronize();
#endif

    return;
}

/*
d_atomic_signal_fence
  A compiler barrier: the standard's, the __atomic_* builtin's, Windows'
_ReadWriteBarrier, or an empty asm that clobbers memory.
*/
void
d_atomic_signal_fence(
    dj_memory_order _order
)
{
#if D_ATOMIC_USE_STDATOMIC
    atomic_signal_fence(_order);
#elif D_ATOMIC_USE_GNU
    __atomic_signal_fence((int)_order);
#elif D_ATOMIC_USE_WINDOWS
    (void)_order;
    _ReadWriteBarrier();
#else
    (void)_order;
    __asm__ __volatile__("" : : : "memory");
#endif

    return;
}

/*
d_atomic_is_lock_free_1
  The standard's ATOMIC_CHAR_LOCK_FREE where it is defined, true only when it
says always; the fallbacks are lock-free at this width.
*/
bool
d_atomic_is_lock_free_1(void)
{
#if D_ATOMIC_USE_STDATOMIC
    #ifdef ATOMIC_CHAR_LOCK_FREE
        return (ATOMIC_CHAR_LOCK_FREE == 2);
    #else
        return false;
    #endif
#else
    return true;
#endif
}

/*
d_atomic_is_lock_free_2
  As d_atomic_is_lock_free_1, from ATOMIC_SHORT_LOCK_FREE.
*/
bool
d_atomic_is_lock_free_2(void)
{
#if D_ATOMIC_USE_STDATOMIC
    #ifdef ATOMIC_SHORT_LOCK_FREE
        return (ATOMIC_SHORT_LOCK_FREE == 2);
    #else
        return false;
    #endif
#else
    return true;
#endif
}

/*
d_atomic_is_lock_free_4
  As d_atomic_is_lock_free_1, from ATOMIC_INT_LOCK_FREE.
*/
bool
d_atomic_is_lock_free_4(void)
{
#if D_ATOMIC_USE_STDATOMIC
    #ifdef ATOMIC_INT_LOCK_FREE
        return (ATOMIC_INT_LOCK_FREE == 2);
    #else
        return false;
    #endif
#else
    return true;
#endif
}

/*
d_atomic_is_lock_free_8
  The standard's ATOMIC_LLONG_LOCK_FREE; the __atomic_* builtins' answer for 8
bytes; on Windows, true on a 64-bit target; and on the __sync_* backend, true
when long long is no wider than a pointer.
*/
bool
d_atomic_is_lock_free_8(void)
{
#if D_ATOMIC_USE_STDATOMIC
    #ifdef ATOMIC_LLONG_LOCK_FREE
        return (ATOMIC_LLONG_LOCK_FREE == 2);
    #else
        return false;
    #endif
#elif D_ATOMIC_USE_GNU
    return __atomic_always_lock_free(8,
                                     0);
#elif D_ATOMIC_USE_WINDOWS
    #if defined(_WIN64)
        return true;
    #else
        return false;
    #endif
#else
    return (sizeof(long long) <= sizeof(void*));
#endif
}
