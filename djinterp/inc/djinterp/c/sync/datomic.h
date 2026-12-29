/*******************************************************************************
* djinterp [sync]                                                      datomic.h
*
* Atomic operations, the same on every platform and in both languages: a
* type for each integer width, a pointer and a flag, and the operations C11
* gives them (load, store, exchange, compare-and-exchange, fetch-and-modify),
* each in a plain form, which is sequentially consistent, and an _explicit
* form, which takes an order.
*   Four backends stand behind the one face, chosen once, here. Where C11's
* <stdatomic.h> or C++11's <atomic> is available, the types alias the
* standard's and the functions call it. Elsewhere GCC and Clang use their
* __atomic_* builtins, in any language mode; Windows compilers use the
* Interlocked* functions; and GCC's __sync_* builtins serve compilers older
* than __atomic_*. On the three fallbacks an atomic type is a volatile scalar,
* and the atomicity is the functions', not the type's: such an object is
* touched only through this header's functions.
*   The integer widths' functions are declared, and defined in datomic.c, by
* stamping one macro over D_ATOMIC_INTEGER_TYPES, a table of the widths, so
* every width has the same set and no width's copy can drift. The pointer's
* functions are written out, since a pointer has no arithmetic or bitwise
* operations.
*   The header is C99, C11, C17 and C23, and C++98 through C++26.
*
* HOW TO USE
* ----------
*   Include it. Declare a dj_atomic_* object, give it a value with its
* d_atomic_init_* function, then use the load, store, exchange,
* compare-and-exchange and fetch functions; the _explicit forms take a memory
* order.
*
* OPTIONS
* -------
*   The memory order each _explicit call takes (D_MEMORY_ORDER_RELAXED to
* D_MEMORY_ORDER_SEQ_CST); the plain forms use sequential consistency.
*
* CONFIGURATION
* -------------
*   D_ATOMIC_USE_STDATOMIC, D_ATOMIC_USE_GNU, D_ATOMIC_USE_WINDOWS and
* D_ATOMIC_USE_SYNC pick the backend; each is detected unless defined first.
* Define one to 1 and the ones before it to 0 to force a backend.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/sync/datomic.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.06
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BACKEND
    -------
    1.  Selection
    2.  Includes
2.  TYPES
    -----
    1.  Integer widths
    2.  Pointer and flag
    3.  Memory order
    4.  Initializers
3.  THE INTEGER WIDTHS
    ------------------
    1.  The table
    2.  Declaration stamps
4.  OPERATIONS
    ----------
    1.  Flag
    2.  Initialization
    3.  Load
    4.  Store
    5.  Exchange
    6.  Compare and exchange
    7.  Fetch and modify
    8.  Fences and lock-freedom
*/

#ifndef DJINTERP_C_SYNC_DATOMIC_H
#define DJINTERP_C_SYNC_DATOMIC_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../djinterp.h"                // framework root
#include "../../env/env.h"              // D_ENV_LANG_IS_C11_OR_HIGHER
#include "../../env/c/env_c_lib.h"      // D_ENV_C_HAS_STDATOMIC
#include "../../env/c/env_long_long.h"  // D_ENV_HAS_LONG_LONG
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint8_t to uint64_t


//==============================================================================
// 1.  BACKEND
//==============================================================================

// 1.1    Selection
//------------------------------------------------------------------------------
// D_ATOMIC_USE_STDATOMIC
//   feature: true when C11's or C++11's atomics are available. Reads
// env_c_lib.h's detection first, and checks the language itself for C++.
#ifndef D_ATOMIC_USE_STDATOMIC
    #if defined(D_ENV_C_HAS_STDATOMIC) && D_ENV_C_HAS_STDATOMIC
        #define D_ATOMIC_USE_STDATOMIC 1
    #elif defined(__cplusplus) && (__cplusplus >= 201103L)
        #define D_ATOMIC_USE_STDATOMIC 1
    #elif D_ENV_LANG_IS_C11_OR_HIGHER &&  \
          !defined(__STDC_NO_ATOMICS__)
        #define D_ATOMIC_USE_STDATOMIC 1
    #else
        #define D_ATOMIC_USE_STDATOMIC 0
    #endif
#endif  // D_ATOMIC_USE_STDATOMIC

// D_ATOMIC_USE_GNU
//   feature: true when GCC's or Clang's __atomic_* builtins stand in for C11
// atomics, in any language mode: GCC 4.7 and later, Clang 3.1 and later,
// which define __ATOMIC_SEQ_CST. Loads read without writing, and each order
// is the compiler's to honour (Clang honours a run-time order; GCC takes one
// as seq_cst, which is never weaker).
#ifndef D_ATOMIC_USE_GNU
    #if ( (!D_ATOMIC_USE_STDATOMIC) && defined(__ATOMIC_SEQ_CST) )
        #define D_ATOMIC_USE_GNU 1
    #else
        #define D_ATOMIC_USE_GNU 0
    #endif
#endif  // D_ATOMIC_USE_GNU

// D_ATOMIC_USE_WINDOWS
//   feature: true when Windows' Interlocked* functions stand in for C11
// atomics.
#ifndef D_ATOMIC_USE_WINDOWS
    #if ( (!D_ATOMIC_USE_STDATOMIC) && (!D_ATOMIC_USE_GNU) &&  \
          (defined(_WIN32) || defined(_WIN64)) )
        #define D_ATOMIC_USE_WINDOWS 1
    #else
        #define D_ATOMIC_USE_WINDOWS 0
    #endif
#endif  // D_ATOMIC_USE_WINDOWS

// D_ATOMIC_USE_SYNC
//   feature: true when GCC's __sync_* builtins stand in for C11 atomics: the
// compilers older than the __atomic_* builtins.
#ifndef D_ATOMIC_USE_SYNC
    #if ( (!D_ATOMIC_USE_STDATOMIC) && (!D_ATOMIC_USE_GNU) &&  \
          (!D_ATOMIC_USE_WINDOWS) )
        #define D_ATOMIC_USE_SYNC 1
    #else
        #define D_ATOMIC_USE_SYNC 0
    #endif
#endif  // D_ATOMIC_USE_SYNC

// 1.2    Includes
//------------------------------------------------------------------------------
// the backend's own header, for the types below; C++'s names are brought
// in, so one spelling serves both languages. The Windows backend's types are
// volatile scalars, which need no header: datomic.c includes what its calls
// need
#if D_ATOMIC_USE_STDATOMIC
    #ifdef __cplusplus
        // std
        #include <atomic>  // std::atomic, std::memory_order
        using std::atomic_int;
        using std::atomic_uint;
        using std::atomic_long;
        using std::atomic_ulong;
        using std::atomic_llong;
        using std::atomic_ullong;
        using std::atomic_size_t;
        using std::atomic_flag;
        using std::memory_order;
        using std::memory_order_relaxed;
        using std::memory_order_consume;
        using std::memory_order_acquire;
        using std::memory_order_release;
        using std::memory_order_acq_rel;
        using std::memory_order_seq_cst;
    #else
        // std
        #include <stdatomic.h>  // _Atomic, atomic_*, memory_order
    #endif  // __cplusplus
#endif  // D_ATOMIC_USE_STDATOMIC

// C linkage from here: the backend selection above is macros only, and the
// includes above stay outside the block, since <atomic> holds templates,
// which may not have C linkage
D_EXTERN_C_BEGIN


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    Integer widths
//------------------------------------------------------------------------------
// dj_atomic_int
//   type: the atomic int. On a C11 or C++11 backend it aliases atomic_int; on
// the three fallbacks it is a volatile scalar whose atomicity the operation
// functions supply, as every type below is.
#if D_ATOMIC_USE_STDATOMIC
    typedef atomic_int dj_atomic_int;
#elif D_ATOMIC_USE_WINDOWS
    typedef volatile long dj_atomic_int;
#else
    typedef volatile int dj_atomic_int;
#endif  // D_ATOMIC_USE_STDATOMIC

// dj_atomic_uint
//   type: the atomic unsigned int.
#if D_ATOMIC_USE_STDATOMIC
    typedef atomic_uint dj_atomic_uint;
#elif D_ATOMIC_USE_WINDOWS
    typedef volatile unsigned long dj_atomic_uint;
#else
    typedef volatile unsigned int dj_atomic_uint;
#endif  // D_ATOMIC_USE_STDATOMIC

// dj_atomic_long
//   type: the atomic long.
#if D_ATOMIC_USE_STDATOMIC
    typedef atomic_long dj_atomic_long;
#else
    typedef volatile long dj_atomic_long;
#endif  // D_ATOMIC_USE_STDATOMIC

// dj_atomic_ulong
//   type: the atomic unsigned long.
#if D_ATOMIC_USE_STDATOMIC
    typedef atomic_ulong dj_atomic_ulong;
#else
    typedef volatile unsigned long dj_atomic_ulong;
#endif  // D_ATOMIC_USE_STDATOMIC

// dj_atomic_llong
//   type: the atomic long long, wherever `long long` exists
// (D_ENV_HAS_LONG_LONG): not under ISO strict C++98.
#if D_ENV_HAS_LONG_LONG
D_LONG_LONG_DIAG_PUSH
#if D_ATOMIC_USE_STDATOMIC
    typedef atomic_llong dj_atomic_llong;
#else
    typedef volatile long long dj_atomic_llong;
#endif  // D_ATOMIC_USE_STDATOMIC
D_LONG_LONG_DIAG_POP
#endif  // D_ENV_HAS_LONG_LONG

// dj_atomic_ullong
//   type: the atomic unsigned long long, where dj_atomic_llong exists.
#if D_ENV_HAS_LONG_LONG
D_LONG_LONG_DIAG_PUSH
#if D_ATOMIC_USE_STDATOMIC
    typedef atomic_ullong dj_atomic_ullong;
#else
    typedef volatile unsigned long long dj_atomic_ullong;
#endif  // D_ATOMIC_USE_STDATOMIC
D_LONG_LONG_DIAG_POP
#endif  // D_ENV_HAS_LONG_LONG

// dj_atomic_size_t
//   type: the atomic size_t.
#if D_ATOMIC_USE_STDATOMIC
    typedef atomic_size_t dj_atomic_size_t;
#else
    typedef volatile size_t dj_atomic_size_t;
#endif  // D_ATOMIC_USE_STDATOMIC

// dj_atomic_uint8
//   type: the atomic uint8_t, for a width that is stated rather than inferred.
// The 8- and 16-bit widths serve the atomic counters of those widths
// (util/counter/counter_atomic.h).
#if D_ATOMIC_USE_STDATOMIC
#   ifdef __cplusplus
        typedef std::atomic<uint8_t> dj_atomic_uint8;
#   else
        typedef _Atomic(uint8_t) dj_atomic_uint8;
#   endif  // __cplusplus
#else
    typedef volatile uint8_t dj_atomic_uint8;
#endif  // D_ATOMIC_USE_STDATOMIC

// dj_atomic_uint16
//   type: the atomic uint16_t.
#if D_ATOMIC_USE_STDATOMIC
#   ifdef __cplusplus
        typedef std::atomic<uint16_t> dj_atomic_uint16;
#   else
        typedef _Atomic(uint16_t) dj_atomic_uint16;
#   endif  // __cplusplus
#else
    typedef volatile uint16_t dj_atomic_uint16;
#endif  // D_ATOMIC_USE_STDATOMIC

// dj_atomic_uint32
//   type: the atomic uint32_t.
#if D_ATOMIC_USE_STDATOMIC
#   ifdef __cplusplus
        typedef std::atomic<uint32_t> dj_atomic_uint32;
#   else
        typedef _Atomic(uint32_t) dj_atomic_uint32;
#   endif  // __cplusplus
#else
    typedef volatile uint32_t dj_atomic_uint32;
#endif  // D_ATOMIC_USE_STDATOMIC

// dj_atomic_uint64
//   type: the atomic uint64_t, wherever `long long` exists, as dj_atomic_ullong
// does.
#if D_ENV_HAS_LONG_LONG
#if D_ATOMIC_USE_STDATOMIC
#   ifdef __cplusplus
        typedef std::atomic<uint64_t> dj_atomic_uint64;
#   else
        typedef _Atomic(uint64_t) dj_atomic_uint64;
#   endif  // __cplusplus
#else
    typedef volatile uint64_t dj_atomic_uint64;
#endif  // D_ATOMIC_USE_STDATOMIC
#endif  // D_ENV_HAS_LONG_LONG

// 2.2    Pointer and flag
//------------------------------------------------------------------------------
// D_ATOMIC_PTR_TYPE
//   macro: the atomic form of a pointer to T, on the standard backend alone;
// the fallbacks use dj_atomic_ptr.
#if D_ATOMIC_USE_STDATOMIC
#   ifdef __cplusplus
#       define D_ATOMIC_PTR_TYPE(T) std::atomic<T*>
#   else
#       define D_ATOMIC_PTR_TYPE(T) _Atomic(T*)
#   endif  // __cplusplus
#endif  // D_ATOMIC_USE_STDATOMIC

// dj_atomic_ptr
//   type: an atomic pointer. Declared apart from the integer widths, since it
// has no arithmetic or bitwise operations.
#if D_ATOMIC_USE_STDATOMIC
    typedef D_ATOMIC_PTR_TYPE(void) dj_atomic_ptr;
#else
    typedef volatile void* dj_atomic_ptr;
#endif  // D_ATOMIC_USE_STDATOMIC

// dj_atomic_flag
//   type: the one type lock-free on every backend. Test-and-set and clear are
// its only operations. Its size is its backend's, one byte with C11's atomics
// and four without: a struct that units of both kinds see takes a
// dj_spinlock_t, which has one size in all of them.
#if D_ATOMIC_USE_STDATOMIC
    typedef atomic_flag dj_atomic_flag;
#elif D_ATOMIC_USE_WINDOWS
    typedef struct
    {
        volatile long value;  // 1 while set
    } dj_atomic_flag;
#else
    typedef struct
    {
        volatile int value;  // 1 while set
    } dj_atomic_flag;
#endif  // D_ATOMIC_USE_STDATOMIC

// 2.3    Memory order
//------------------------------------------------------------------------------
// dj_memory_order
//   type: the order every _explicit function takes. It aliases the standard
// memory_order on a C11 or C++11 backend; elsewhere it is an enum of the same
// six orders, in the same order.
#if D_ATOMIC_USE_STDATOMIC
    typedef memory_order dj_memory_order;
#else
    typedef enum
    {
        D_MEMORY_ORDER_RELAXED = 0,
        D_MEMORY_ORDER_CONSUME = 1,
        D_MEMORY_ORDER_ACQUIRE = 2,
        D_MEMORY_ORDER_RELEASE = 3,
        D_MEMORY_ORDER_ACQ_REL = 4,
        D_MEMORY_ORDER_SEQ_CST = 5
    } dj_memory_order;
#endif  // D_ATOMIC_USE_STDATOMIC

#if D_ATOMIC_USE_STDATOMIC
// D_MEMORY_ORDER_RELAXED
//   constant: no ordering: the operation alone is atomic. Spelled here, so no
// caller names the backend's own enumerator.
#   define D_MEMORY_ORDER_RELAXED memory_order_relaxed

// D_MEMORY_ORDER_CONSUME
//   constant: a load whose dependent reads see what the releasing store
// published.
#   define D_MEMORY_ORDER_CONSUME memory_order_consume

// D_MEMORY_ORDER_ACQUIRE
//   constant: a load after which no read or write moves before it.
#   define D_MEMORY_ORDER_ACQUIRE memory_order_acquire

// D_MEMORY_ORDER_RELEASE
//   constant: a store before which no read or write moves after it.
#   define D_MEMORY_ORDER_RELEASE memory_order_release

// D_MEMORY_ORDER_ACQ_REL
//   constant: a read-modify-write that acquires and releases.
#   define D_MEMORY_ORDER_ACQ_REL memory_order_acq_rel

// D_MEMORY_ORDER_SEQ_CST
//   constant: acquire and release, in one total order of every such operation.
#   define D_MEMORY_ORDER_SEQ_CST memory_order_seq_cst
#endif  // D_ATOMIC_USE_STDATOMIC

// 2.4    Initializers
//------------------------------------------------------------------------------
// D_ATOMIC_VAR_INIT
//   macro: an atomic variable's initializer, at its declaration.
// ATOMIC_VAR_INIT is used only below C17: C17 deprecated it (a plain
// initializer is valid since DR 485, and Clang refuses the macro under
// -Werror), and C23 removed it.
#if D_ATOMIC_USE_STDATOMIC && !defined(__cplusplus) && \
    !D_ENV_LANG_IS_C17_OR_HIGHER
    #ifdef ATOMIC_VAR_INIT
        #define D_ATOMIC_VAR_INIT(value) ATOMIC_VAR_INIT(value)
    #else
        #define D_ATOMIC_VAR_INIT(value) (value)
    #endif  // ATOMIC_VAR_INIT
#else
    #define D_ATOMIC_VAR_INIT(value) (value)
#endif  // D_ATOMIC_USE_STDATOMIC

// D_ATOMIC_FLAG_INIT
//   macro: an atomic flag's initializer, clear.
#if D_ATOMIC_USE_STDATOMIC
    #define D_ATOMIC_FLAG_INIT ATOMIC_FLAG_INIT
#else
    #define D_ATOMIC_FLAG_INIT {0}
#endif  // D_ATOMIC_USE_STDATOMIC


//==============================================================================
// 3.  THE INTEGER WIDTHS
//==============================================================================

// 3.1    The table
//------------------------------------------------------------------------------
// D_INTERNAL_ATOMIC_LONG_LONG_TYPES
//   X-macro (internal): D_ATOMIC_INTEGER_TYPES's `long long` rows, and the
// uint64 row, whose type is 64 bits wide on every target. They exist
// wherever `long long` does (D_ENV_HAS_LONG_LONG) and are empty under ISO
// strict C++98, which has no `long long`; the declarations they stamp sit
// between D_LONG_LONG_DIAG_PUSH and _POP.
#if D_ENV_HAS_LONG_LONG
    #define D_INTERNAL_ATOMIC_LONG_LONG_TYPES(X)                              \
        X(llong,  long long,          dj_atomic_llong,  0LL)                   \
        X(ullong, unsigned long long, dj_atomic_ullong, 0ULL)                  \
        X(uint64, uint64_t,           dj_atomic_uint64, (uint64_t)0)
#else
    #define D_INTERNAL_ATOMIC_LONG_LONG_TYPES(X)
#endif  // D_ENV_HAS_LONG_LONG

// D_ATOMIC_INTEGER_TYPES
//   x-macro: invokes X(suffix, value_type, atomic_type, zero_literal) for every
// integer-width atomic type. Pointer atomics are excluded because they lack
// arithmetic and bitwise operations.
#define D_ATOMIC_INTEGER_TYPES(X)                                         \
    X(int,    int,                dj_atomic_int,    0)                     \
    X(uint,   unsigned int,       dj_atomic_uint,   0U)                    \
    X(long,   long,               dj_atomic_long,   0L)                    \
    X(ulong,  unsigned long,      dj_atomic_ulong,  0UL)                   \
    D_INTERNAL_ATOMIC_LONG_LONG_TYPES(X)                                  \
    X(size,   size_t,             dj_atomic_size_t, (size_t)0)             \
    X(uint8,  uint8_t,            dj_atomic_uint8,  (uint8_t)0)            \
    X(uint16, uint16_t,           dj_atomic_uint16, (uint16_t)0)           \
    X(uint32, uint32_t,           dj_atomic_uint32, (uint32_t)0)

// 3.2    Declaration stamps
//------------------------------------------------------------------------------
// D_INTERNAL_ATOMIC_DECL_INIT
//   macro (internal): declares d_atomic_init_<sfx>, which stores _value into an
// atomic object that is not yet shared, with no ordering. Stamped once per
// width by D_ATOMIC_INTEGER_TYPES, in sections 4.2 to 4.7.
#define D_INTERNAL_ATOMIC_DECL_INIT(sfx, vtype, atype, zero)           \
    void  d_atomic_init_##sfx(atype* _obj, vtype _value);

// D_INTERNAL_ATOMIC_DECL_LOAD
//   macro (internal): declares d_atomic_load_<sfx> and its _explicit form,
// which read the object atomically and return its value.
#define D_INTERNAL_ATOMIC_DECL_LOAD(sfx, vtype, atype, zero)           \
    vtype d_atomic_load_##sfx(const atype* _obj);                      \
    vtype d_atomic_load_##sfx##_explicit(const atype* _obj,            \
                                         dj_memory_order _order);

// D_INTERNAL_ATOMIC_DECL_STORE
//   macro (internal): declares d_atomic_store_<sfx> and its _explicit form,
// which write _value atomically.
#define D_INTERNAL_ATOMIC_DECL_STORE(sfx, vtype, atype, zero)          \
    void  d_atomic_store_##sfx(atype* _obj, vtype _value);             \
    void  d_atomic_store_##sfx##_explicit(atype* _obj,                 \
                                          vtype _value,                \
                                          dj_memory_order _order);

// D_INTERNAL_ATOMIC_DECL_EXCHANGE
//   macro (internal): declares d_atomic_exchange_<sfx> and its _explicit form,
// which write _value and return the value it replaced, in one atomic step.
#define D_INTERNAL_ATOMIC_DECL_EXCHANGE(sfx, vtype, atype, zero)       \
    vtype d_atomic_exchange_##sfx(atype* _obj, vtype _value);          \
    vtype d_atomic_exchange_##sfx##_explicit(atype* _obj,              \
                                             vtype _value,             \
                                             dj_memory_order _order);

// D_INTERNAL_ATOMIC_DECL_CAS
//   macro (internal): declares the four compare-and-exchange functions: when
// the object holds *_expected, they write _desired and return true; otherwise
// they copy the object's value into *_expected and return false. The weak forms
// may fail spuriously, so they belong in a loop; the _explicit forms take an
// order for success and one for failure.
#define D_INTERNAL_ATOMIC_DECL_CAS(sfx, vtype, atype, zero)            \
    bool  d_atomic_compare_exchange_strong_##sfx(                       \
              atype* _obj, vtype* _expected, vtype _desired);           \
    bool  d_atomic_compare_exchange_weak_##sfx(                         \
              atype* _obj, vtype* _expected, vtype _desired);           \
    bool  d_atomic_compare_exchange_strong_##sfx##_explicit(            \
              atype* _obj, vtype* _expected, vtype _desired,            \
              dj_memory_order _success, dj_memory_order _failure);        \
    bool  d_atomic_compare_exchange_weak_##sfx##_explicit(              \
              atype* _obj, vtype* _expected, vtype _desired,            \
              dj_memory_order _success, dj_memory_order _failure);

// D_INTERNAL_ATOMIC_DECL_FETCH
//   macro (internal): declares the five fetch-and-modify functions (add, sub,
// or, xor, and) and their _explicit forms: each applies the operation with _arg
// and returns the value before it, in one atomic step.
#define D_INTERNAL_ATOMIC_DECL_FETCH(sfx, vtype, atype, zero)          \
    vtype d_atomic_fetch_add_##sfx(atype* _obj, vtype _arg);           \
    vtype d_atomic_fetch_sub_##sfx(atype* _obj, vtype _arg);           \
    vtype d_atomic_fetch_or_##sfx(atype* _obj, vtype _arg);            \
    vtype d_atomic_fetch_xor_##sfx(atype* _obj, vtype _arg);           \
    vtype d_atomic_fetch_and_##sfx(atype* _obj, vtype _arg);           \
    vtype d_atomic_fetch_add_##sfx##_explicit(atype* _obj,             \
              vtype _arg, dj_memory_order _order);                       \
    vtype d_atomic_fetch_sub_##sfx##_explicit(atype* _obj,             \
              vtype _arg, dj_memory_order _order);                       \
    vtype d_atomic_fetch_or_##sfx##_explicit(atype* _obj,              \
              vtype _arg, dj_memory_order _order);                       \
    vtype d_atomic_fetch_xor_##sfx##_explicit(atype* _obj,             \
              vtype _arg, dj_memory_order _order);                       \
    vtype d_atomic_fetch_and_##sfx##_explicit(atype* _obj,             \
              vtype _arg, dj_memory_order _order);


//==============================================================================
// 4.  OPERATIONS
//==============================================================================

// 4.1    Flag
//------------------------------------------------------------------------------
/**
 * @brief Atomically sets the flag (sequential consistency).
 *
 * @param[in,out] _flag  the atomic flag.
 * @return the previous value of the flag.
 */
bool
d_atomic_flag_test_and_set(
    dj_atomic_flag* _flag
);

/**
 * @brief Atomically sets the flag and returns the previous value.
 *
 * @param[in,out] _flag   the atomic flag.
 * @param[in]     _order  the memory ordering constraint.
 * @return the previous value of the flag.
 */
bool
d_atomic_flag_test_and_set_explicit(
    dj_atomic_flag* _flag,
    dj_memory_order _order
);

/**
 * @brief Atomically clears the flag (sequential consistency).
 *
 * @param[in,out] _flag  the atomic flag.
 */
void
d_atomic_flag_clear(
    dj_atomic_flag* _flag
);

/**
 * @brief Atomically clears the flag.
 *
 * @param[in,out] _flag   the atomic flag.
 * @param[in]     _order  the memory ordering constraint.
 */
void
d_atomic_flag_clear_explicit(
    dj_atomic_flag* _flag,
    dj_memory_order _order
);

// the stamps below spell `long long` for the llong rows
D_LONG_LONG_DIAG_PUSH

// 4.2    Initialization
//------------------------------------------------------------------------------
D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_DECL_INIT)

/**
 * @brief Initializes an atomic pointer (non-atomic - call before sharing).
 *
 * @param[out] _obj    the atomic pointer to initialize.
 * @param[in]  _value  the initial value.
 */
void
d_atomic_init_ptr(
    dj_atomic_ptr* _obj,
    void*          _value
);

// 4.3    Load
//------------------------------------------------------------------------------
D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_DECL_LOAD)

/**
 * @brief Atomically loads a pointer value with sequential consistency.
 *
 * @param[in] _obj  the atomic pointer to read.
 * @return the current value, or `NULL` if `_obj` is `NULL`.
 */
void*
d_atomic_load_ptr(
    const dj_atomic_ptr* _obj
);

/**
 * @brief Atomically loads a pointer value with the specified memory order.
 *
 * @param[in] _obj    the atomic pointer to read.
 * @param[in] _order  the memory ordering constraint.
 * @return the current value, or `NULL` if `_obj` is `NULL`.
 */
void*
d_atomic_load_ptr_explicit(
    const dj_atomic_ptr* _obj,
    dj_memory_order      _order
);

// 4.4    Store
//------------------------------------------------------------------------------
D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_DECL_STORE)

/**
 * @brief Atomically stores a pointer with sequential consistency.
 *
 * @param[out] _obj    the atomic pointer to write.
 * @param[in]  _value  the value to store.
 */
void
d_atomic_store_ptr(
    dj_atomic_ptr* _obj,
    void*          _value
);

/**
 * @brief Atomically stores a pointer value with the specified memory order.
 *
 * @param[out] _obj    the atomic pointer to write.
 * @param[in]  _value  the value to store.
 * @param[in]  _order  the memory ordering constraint.
 */
void
d_atomic_store_ptr_explicit(
    dj_atomic_ptr*  _obj,
    void*           _value,
    dj_memory_order _order
);

// 4.5    Exchange
//------------------------------------------------------------------------------
D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_DECL_EXCHANGE)

/**
 * @brief Atomically exchanges a pointer with sequential consistency.
 *
 * @param[in,out] _obj    the atomic pointer to modify.
 * @param[in]     _value  the new value.
 * @return the previous value, or `NULL` if `_obj` is `NULL`.
 */
void*
d_atomic_exchange_ptr(
    dj_atomic_ptr* _obj,
    void*          _value
);

/**
 * @brief Atomically exchanges a pointer value.
 *
 * @param[in,out] _obj    the atomic pointer to modify.
 * @param[in]     _value  the new value.
 * @param[in]     _order  the memory ordering constraint.
 * @return the previous value, or `NULL` if `_obj` is `NULL`.
 */
void*
d_atomic_exchange_ptr_explicit(
    dj_atomic_ptr*  _obj,
    void*           _value,
    dj_memory_order _order
);

// 4.6    Compare and exchange
//------------------------------------------------------------------------------
D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_DECL_CAS)

/**
 * @brief Strong compare-and-exchange on a pointer (sequential consistency).
 *
 * @param[in,out] _obj       the atomic pointer to modify.
 * @param[in,out] _expected  pointer to the expected value; updated on failure.
 * @param[in]     _desired   the value to store on match.
 * @return `true` if the exchange occurred, `false` otherwise.
 */
bool
d_atomic_compare_exchange_strong_ptr(
    dj_atomic_ptr* _obj,
    void**         _expected,
    void*          _desired
);

/**
 * @brief Weak compare-and-exchange on a pointer (sequential consistency).
 *
 * @param[in,out] _obj       the atomic pointer to modify.
 * @param[in,out] _expected  pointer to the expected value; updated on failure.
 * @param[in]     _desired   the value to store on match.
 * @return `true` if the exchange occurred, `false` otherwise.
 */
bool
d_atomic_compare_exchange_weak_ptr(
    dj_atomic_ptr* _obj,
    void**         _expected,
    void*          _desired
);

/**
 * @brief Atomically performs a strong compare-and-exchange on a pointer.
 *
 * @param[in,out] _obj       the atomic pointer to modify.
 * @param[in,out] _expected  pointer to the expected value; updated on failure.
 * @param[in]     _desired   the value to store on match.
 * @param[in]     _success   memory order on success.
 * @param[in]     _failure   memory order on failure.
 * @return `true` if the exchange occurred, `false` otherwise.
 */
bool
d_atomic_compare_exchange_strong_ptr_explicit(
    dj_atomic_ptr*  _obj,
    void**          _expected,
    void*           _desired,
    dj_memory_order _success,
    dj_memory_order _failure
);

/**
 * @brief Weak compare-and-exchange on a pointer (may spuriously fail on C11;
 *        identical to strong on Windows/__sync_*).
 *
 * @param[in,out] _obj       the atomic pointer to modify.
 * @param[in,out] _expected  pointer to the expected value; updated on failure.
 * @param[in]     _desired   the value to store on match.
 * @param[in]     _success   memory order on success.
 * @param[in]     _failure   memory order on failure.
 * @return `true` if the exchange occurred, `false` otherwise.
 */
bool
d_atomic_compare_exchange_weak_ptr_explicit(
    dj_atomic_ptr*  _obj,
    void**          _expected,
    void*           _desired,
    dj_memory_order _success,
    dj_memory_order _failure
);

// 4.7    Fetch and modify
//------------------------------------------------------------------------------
D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_DECL_FETCH)

D_LONG_LONG_DIAG_POP

// 4.8    Fences and lock-freedom
//------------------------------------------------------------------------------
/**
 * @brief Issues a thread fence with the specified memory order.
 *
 * @param[in] _order  the memory ordering constraint.
 */
void
d_atomic_thread_fence(
    dj_memory_order _order
);

/**
 * @brief Issues a signal fence with the specified memory order.
 *
 * @param[in] _order  the memory ordering constraint.
 */
void
d_atomic_signal_fence(
    dj_memory_order _order
);

/**
 * @brief Reports whether 1-byte atomics are lock-free.
 *
 * @return `true` if 1-byte atomics are lock-free on this platform.
 */
bool
d_atomic_is_lock_free_1(void);

/**
 * @brief Reports whether 2-byte atomics are lock-free.
 *
 * @return `true` if 2-byte atomics are lock-free on this platform.
 */
bool
d_atomic_is_lock_free_2(void);

/**
 * @brief Reports whether 4-byte atomics are lock-free.
 *
 * @return `true` if 4-byte atomics are lock-free on this platform.
 */
bool
d_atomic_is_lock_free_4(void);

/**
 * @brief Reports whether 8-byte atomics are lock-free.
 *
 * @return `true` if 8-byte atomics are lock-free on this platform.
 */
bool
d_atomic_is_lock_free_8(void);

D_EXTERN_C_END


#endif  // DJINTERP_C_SYNC_DATOMIC_H
