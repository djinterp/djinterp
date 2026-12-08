/*******************************************************************************
* djinterp [c][sync]                                                   datomic.h
*
* Cross-platform atomic operations interface.
*   This header provides a unified interface for atomic operations across
* platforms, wrapping C11 stdatomic.h on supported platforms. Without it, GCC
* and Clang use their __atomic_* builtins, in any language mode; Windows
* compilers use Interlocked* functions; and GCC's __sync_* builtins are the
* fallback for compilers older than __atomic_*.
*   Integer-type functions are generated via the D_ATOMIC_INTEGER_TYPES
* X-macro to eliminate per-type code duplication. Pointer atomics (which
* lack arithmetic/bitwise operations) are declared separately.
*
*
* path:      /inc/djinterp/c/sync/datomic.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.06
*                                                            revised: 2026.11.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
I.    PLATFORM DETECTION AND INCLUDES
      -------------------------------

II.   TYPE DEFINITIONS
      ----------------
      1.    Atomic integer types      (dj_atomic_int .. dj_atomic_size_t)
      2.    Atomic pointer and flag   (dj_atomic_ptr, dj_atomic_flag)
      3.    Memory order              (dj_memory_order, D_MEMORY_ORDER_*)
      4.    Initializers              (D_ATOMIC_VAR_INIT, D_ATOMIC_FLAG_INIT)

III.  TYPE REGISTRY AND DECLARATION STAMPS
      ------------------------------------

IV.   ATOMIC FLAG OPERATIONS
      ----------------------

V.    ATOMIC INITIALIZATION
      ---------------------

VI.   ATOMIC LOAD OPERATIONS
      ----------------------

VII.  ATOMIC STORE OPERATIONS
      -----------------------

VIII. ATOMIC EXCHANGE OPERATIONS
      --------------------------

IX.   ATOMIC COMPARE-AND-EXCHANGE
      ---------------------------

X.    ATOMIC FETCH-AND-MODIFY OPERATIONS
      ----------------------------------

XI.   MEMORY ORDERING AND FENCES
      --------------------------
*/

#ifndef DJINTERP_C_SYNC_DATOMIC_H
#define DJINTERP_C_SYNC_DATOMIC_H 1


// I.    Platform detection and includes

// std
#include <stdbool.h>     // for bool
#include <stddef.h>      // for size_t
// djinterp
#include "../djinterp.h"
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // fixed-width types, for users



// D_ATOMIC_USE_STDATOMIC
//   feature: true when C11/C++11 atomics are available.
// Prefers env_c_lib.h detection; falls back to local checks for C++.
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
#endif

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
#endif

// D_ATOMIC_USE_WINDOWS
//   feature: true when we must use Interlocked* functions.
#ifndef D_ATOMIC_USE_WINDOWS
    #if ( (!D_ATOMIC_USE_STDATOMIC) && (!D_ATOMIC_USE_GNU) &&  \
          (defined(_WIN32) || defined(_WIN64)) )
        #define D_ATOMIC_USE_WINDOWS 1
    #else
        #define D_ATOMIC_USE_WINDOWS 0
    #endif
#endif

// D_ATOMIC_USE_SYNC
//   feature: true when we fall back to GCC __sync_* builtins: compilers older
// than the __atomic_* builtins.
#ifndef D_ATOMIC_USE_SYNC
    #if ( (!D_ATOMIC_USE_STDATOMIC) && (!D_ATOMIC_USE_GNU) &&  \
          (!D_ATOMIC_USE_WINDOWS) )
        #define D_ATOMIC_USE_SYNC 1
    #else
        #define D_ATOMIC_USE_SYNC 0
    #endif
#endif


// conditional includes
#if D_ATOMIC_USE_STDATOMIC
    #ifdef __cplusplus
        // std
        #include <atomic>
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
        #include <stdatomic.h>
    #endif
#elif D_ATOMIC_USE_WINDOWS
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    // windows
    #include <windows.h>
    #include <intrin.h>
#endif


// C linkage from here: the backend selection above is macros only, and the
// includes above stay outside the block, since <atomic> holds templates,
// which may not have C linkage
D_EXTERN_C_BEGIN


// II.   Type definitions

// dj_atomic_int / _uint / _long / _ulong / _llong / _ullong / _size_t
//   type: the atomic counterpart of each integer width. On a C11/C++11
// backend these alias the standard atomic_* types; on the __atomic_*,
// Windows and __sync_* fallbacks they are `volatile` scalars whose atomicity
// is supplied by the operation functions rather than the type.

// dj_atomic_uint8 / _uint16 / _uint32 / _uint64
//   type: the atomic counterpart of re_std's uint8_t to uint64_t, for a width
// that is stated rather than inferred. dj_atomic_uint64 exists wherever `long
// long` does, as dj_atomic_ullong does. The 8- and 16-bit widths serve the
// atomic counters of those widths (util/counter/counter_atomic.h).

// dj_atomic_ptr
//   type: an atomic pointer. Declared apart from the integer widths because
// it supports no arithmetic or bitwise operations.

// dj_atomic_flag
//   type: the one type guaranteed lock-free on every backend. Test-and-set
// and clear are its only operations.

// dj_memory_order
//   type: the ordering argument taken by every _explicit function. Aliases
// the standard memory_order on a C11/C++11 backend; elsewhere it is an enum
// with the same six enumerators in the same order.
#if D_ATOMIC_USE_STDATOMIC
    typedef atomic_int     dj_atomic_int;
    typedef atomic_uint    dj_atomic_uint;
    typedef atomic_long    dj_atomic_long;
    typedef atomic_ulong   dj_atomic_ulong;
    typedef atomic_llong   dj_atomic_llong;
    typedef atomic_ullong  dj_atomic_ullong;
    typedef atomic_size_t  dj_atomic_size_t;
    typedef atomic_flag    dj_atomic_flag;
    #ifdef __cplusplus
        typedef std::atomic<uint8_t>  dj_atomic_uint8;
        typedef std::atomic<uint16_t> dj_atomic_uint16;
        typedef std::atomic<uint32_t> dj_atomic_uint32;
        #if D_ENV_HAS_LONG_LONG
            typedef std::atomic<uint64_t> dj_atomic_uint64;
        #endif
    #else
        typedef _Atomic(uint8_t)  dj_atomic_uint8;
        typedef _Atomic(uint16_t) dj_atomic_uint16;
        typedef _Atomic(uint32_t) dj_atomic_uint32;
        #if D_ENV_HAS_LONG_LONG
            typedef _Atomic(uint64_t) dj_atomic_uint64;
        #endif
    #endif

    // D_ATOMIC_PTR_TYPE
    //   macro: spells the atomic form of a pointer to T. Only meaningful on
    // the stdatomic backend; the fallbacks use dj_atomic_ptr directly.
    #ifdef __cplusplus
        #define D_ATOMIC_PTR_TYPE(T) std::atomic<T*>
    #else
        #define D_ATOMIC_PTR_TYPE(T) _Atomic(T*)
    #endif
    typedef D_ATOMIC_PTR_TYPE(void) dj_atomic_ptr;

    typedef memory_order dj_memory_order;

    // D_MEMORY_ORDER_*
    //   macro: the six orderings, spelled so callers never name the
    // backend's own enumerators.
    #define D_MEMORY_ORDER_RELAXED memory_order_relaxed
    #define D_MEMORY_ORDER_CONSUME memory_order_consume
    #define D_MEMORY_ORDER_ACQUIRE memory_order_acquire
    #define D_MEMORY_ORDER_RELEASE memory_order_release
    #define D_MEMORY_ORDER_ACQ_REL memory_order_acq_rel
    #define D_MEMORY_ORDER_SEQ_CST memory_order_seq_cst

#elif D_ATOMIC_USE_WINDOWS
    typedef volatile long               dj_atomic_int;
    typedef volatile unsigned long      dj_atomic_uint;
    typedef volatile long               dj_atomic_long;
    typedef volatile unsigned long      dj_atomic_ulong;
    #if D_ENV_HAS_LONG_LONG
        D_LONG_LONG_DIAG_PUSH
        typedef volatile long long          dj_atomic_llong;
        typedef volatile unsigned long long dj_atomic_ullong;
        D_LONG_LONG_DIAG_POP
    #endif  // `long long`: absent under ISO strict C++98
    typedef volatile size_t             dj_atomic_size_t;
    typedef volatile void*              dj_atomic_ptr;
    typedef volatile uint8_t            dj_atomic_uint8;
    typedef volatile uint16_t           dj_atomic_uint16;
    typedef volatile uint32_t           dj_atomic_uint32;
    #if D_ENV_HAS_LONG_LONG
        typedef volatile uint64_t       dj_atomic_uint64;
    #endif

    typedef struct { volatile long value; } dj_atomic_flag;

    typedef enum {
        D_MEMORY_ORDER_RELAXED = 0,
        D_MEMORY_ORDER_CONSUME = 1,
        D_MEMORY_ORDER_ACQUIRE = 2,
        D_MEMORY_ORDER_RELEASE = 3,
        D_MEMORY_ORDER_ACQ_REL = 4,
        D_MEMORY_ORDER_SEQ_CST = 5
    } dj_memory_order;

#else
    typedef volatile int                dj_atomic_int;
    typedef volatile unsigned int       dj_atomic_uint;
    typedef volatile long               dj_atomic_long;
    typedef volatile unsigned long      dj_atomic_ulong;
    #if D_ENV_HAS_LONG_LONG
        D_LONG_LONG_DIAG_PUSH
        typedef volatile long long          dj_atomic_llong;
        typedef volatile unsigned long long dj_atomic_ullong;
        D_LONG_LONG_DIAG_POP
    #endif  // `long long`: absent under ISO strict C++98
    typedef volatile size_t             dj_atomic_size_t;
    typedef volatile void*              dj_atomic_ptr;
    typedef volatile uint8_t            dj_atomic_uint8;
    typedef volatile uint16_t           dj_atomic_uint16;
    typedef volatile uint32_t           dj_atomic_uint32;
    #if D_ENV_HAS_LONG_LONG
        typedef volatile uint64_t       dj_atomic_uint64;
    #endif

    typedef struct { volatile int value; } dj_atomic_flag;

    typedef enum {
        D_MEMORY_ORDER_RELAXED = 0,
        D_MEMORY_ORDER_CONSUME = 1,
        D_MEMORY_ORDER_ACQUIRE = 2,
        D_MEMORY_ORDER_RELEASE = 3,
        D_MEMORY_ORDER_ACQ_REL = 4,
        D_MEMORY_ORDER_SEQ_CST = 5
    } dj_memory_order;

#endif  // D_ATOMIC_USE_STDATOMIC


// D_ATOMIC_VAR_INIT
//   macro: initialize atomic variable at declaration.
//   ATOMIC_VAR_INIT is used only below C17: C17 deprecated it (a plain
// initializer is valid since DR 485, and Clang refuses the macro under
// -Werror), and C23 removed it.
#if D_ATOMIC_USE_STDATOMIC && !defined(__cplusplus) && \
    !D_ENV_LANG_IS_C17_OR_HIGHER
    #ifdef ATOMIC_VAR_INIT
        #define D_ATOMIC_VAR_INIT(value) ATOMIC_VAR_INIT(value)
    #else
        #define D_ATOMIC_VAR_INIT(value) (value)
    #endif
#else
    #define D_ATOMIC_VAR_INIT(value) (value)
#endif

// D_ATOMIC_FLAG_INIT
//   macro: initialize atomic flag to clear state.
#if D_ATOMIC_USE_STDATOMIC
    #define D_ATOMIC_FLAG_INIT ATOMIC_FLAG_INIT
#else
    #define D_ATOMIC_FLAG_INIT {0}
#endif


// III.  Type registry and declaration stamps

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
//   X-macro: invokes X(suffix, value_type, atomic_type, zero_literal)
// for every integer-width atomic type. Pointer atomics are excluded
// because they lack arithmetic and bitwise operations.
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


// D_INTERNAL_ATOMIC_DECL_*
//   macro: declaration stamps, expanded once per integer width by
// D_ATOMIC_INTEGER_TYPES above. Internal to this header - they are #undef'd
// nowhere only because the header is include-guarded and self-contained.

#define D_INTERNAL_ATOMIC_DECL_INIT(sfx, vtype, atype, zero)           \
    void  d_atomic_init_##sfx(atype* _obj, vtype _value);

#define D_INTERNAL_ATOMIC_DECL_LOAD(sfx, vtype, atype, zero)           \
    vtype d_atomic_load_##sfx(const atype* _obj);                      \
    vtype d_atomic_load_##sfx##_explicit(const atype* _obj,            \
                                         dj_memory_order _order);

#define D_INTERNAL_ATOMIC_DECL_STORE(sfx, vtype, atype, zero)          \
    void  d_atomic_store_##sfx(atype* _obj, vtype _value);             \
    void  d_atomic_store_##sfx##_explicit(atype* _obj,                 \
                                          vtype _value,                \
                                          dj_memory_order _order);

#define D_INTERNAL_ATOMIC_DECL_EXCHANGE(sfx, vtype, atype, zero)       \
    vtype d_atomic_exchange_##sfx(atype* _obj, vtype _value);          \
    vtype d_atomic_exchange_##sfx##_explicit(atype* _obj,              \
                                             vtype _value,             \
                                             dj_memory_order _order);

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


// IV.   Atomic flag operations

bool d_atomic_flag_test_and_set(
    dj_atomic_flag* _flag
);
bool d_atomic_flag_test_and_set_explicit(
    dj_atomic_flag* _flag,
    dj_memory_order _order
);
void d_atomic_flag_clear(
    dj_atomic_flag* _flag
);
void d_atomic_flag_clear_explicit(
    dj_atomic_flag* _flag,
    dj_memory_order _order
);
// the stamps below spell `long long` for the llong rows
D_LONG_LONG_DIAG_PUSH

// V.    Atomic initialization

D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_DECL_INIT)
void               d_atomic_init_ptr(dj_atomic_ptr* _obj,
                                     void*         _value);
// VI.   Atomic load operations

D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_DECL_LOAD)
void*              d_atomic_load_ptr(const dj_atomic_ptr* _obj);
void* d_atomic_load_ptr_explicit(
    const dj_atomic_ptr* _obj,
    dj_memory_order      _order
);
// VII.  Atomic store operations

D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_DECL_STORE)
void               d_atomic_store_ptr(dj_atomic_ptr* _obj,
                                      void*         _value);
void d_atomic_store_ptr_explicit(
    dj_atomic_ptr*  _obj,
    void*           _value,
    dj_memory_order _order
);
// VIII. Atomic exchange operations

D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_DECL_EXCHANGE)
void*              d_atomic_exchange_ptr(dj_atomic_ptr* _obj,
                                         void*         _value);
void* d_atomic_exchange_ptr_explicit(
    dj_atomic_ptr*  _obj,
    void*           _value,
    dj_memory_order _order
);
// IX.   Atomic compare-and-exchange

D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_DECL_CAS)
bool               d_atomic_compare_exchange_strong_ptr(dj_atomic_ptr* _obj,
                                                        void**        _expected,
                                                        void*         _desired);
bool d_atomic_compare_exchange_weak_ptr(
    dj_atomic_ptr* _obj,
    void**         _expected,
    void*          _desired
);
bool d_atomic_compare_exchange_strong_ptr_explicit(
    dj_atomic_ptr*  _obj,
    void**          _expected,
    void*           _desired,
    dj_memory_order _success,
    dj_memory_order _failure
);
bool d_atomic_compare_exchange_weak_ptr_explicit(
    dj_atomic_ptr*  _obj,
    void**          _expected,
    void*           _desired,
    dj_memory_order _success,
    dj_memory_order _failure
);
// X.    Atomic fetch-and-modify operations

D_ATOMIC_INTEGER_TYPES(D_INTERNAL_ATOMIC_DECL_FETCH)

D_LONG_LONG_DIAG_POP


// XI.   Memory ordering and fences

void d_atomic_thread_fence(
    dj_memory_order _order
);
void d_atomic_signal_fence(
    dj_memory_order _order
);
bool d_atomic_is_lock_free_1(void);
bool d_atomic_is_lock_free_2(void);
bool d_atomic_is_lock_free_4(void);
bool d_atomic_is_lock_free_8(void);


D_EXTERN_C_END

#endif  // DJINTERP_C_SYNC_DATOMIC_H
