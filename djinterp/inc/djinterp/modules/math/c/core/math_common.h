/*******************************************************************************
* djinterp [math]                                                  math_common.h
*
* The math module's C kit: what every math kernel is spelled with.
*   The math module is a C core with C++ faces, as memory, color and
* functional are. Every algorithm is written once, here in the C layer, and
* compiled by both languages: a C program calls it, and the C++ faces under
* inc/djinterp/modules/math/cpp/ forward to it rather than restating it.
*
*   A kernel is a header-defined function. Six qualifiers say what kind, the
* first two the root's (djinterp.h and djinterp_cpp.h) and four the module's:
*
*     D_CONSTEXPR_CPP14_INLINE
*                   pure arithmetic: constexpr from C++14 (the bodies are
*                   statements, which C++11's constexpr cannot hold), a
*                   header inline in C and below C++14. The same text is a C
*                   function and a C++ constant-expression function. One
*                   that answers twice, as C's remquo does, stores its
*                   second answer through a pointer it is given: a constant
*                   expression where the object pointed to is the
*                   evaluation's own, as with C++23's std::remquo.
*     D_INLINE      never constexpr: it calls the C library or writes into a
*                   buffer it is given. A header inline in both languages.
*     D_MATH_FN_ENTRY  a function a table points to, as a boxed kind's
*                   entries are, which a call through the table does not
*                   inline: a header inline the compiler is never told it
*                   must inline, as it is told the other two's outside
*                   testing builds. Told so, gcc stops at -Og at a call
*                   through a constant table that it finds the function of.
*     D_MATH_FN_KERNEL  a large kernel of pure arithmetic that many
*                   functions share, as complex_number.h's long double kernels
*                   serve its three families: constexpr from C++14, as
*                   D_CONSTEXPR_CPP14_INLINE is, but never forced inline, so
*                   that a translation unit compiles it once however many
*                   callers it has, where forced it would be compiled into
*                   each.
*     D_MATH_FN_KERNEL_RT  such a large kernel that calls the C library, as
*                   the library bodies of decomp.h's and complex_matrix.h's
*                   eigensolvers do: never constexpr, and never forced inline.
*     D_MATH_FN_COLD  a kernel's rare path, as exp_pure's second and third
*                   phases are: constexpr from C++14, as
*                   D_CONSTEXPR_CPP14_INLINE is, but kept out of line, so that
*                   the common path that calls it, forced inline into its
*                   callers, keeps a small frame, and small.
*
*   In C a header inline is the root's D_INLINE, which is a `static inline`:
* every translation unit that uses a kernel gets its own copy, and no .c file
* is needed for one. In C++ it is an `inline` function with C++ linkage, so
* the two languages never share a symbol and can be linked together freely.
*
*   C has no templates, so a kernel that serves every integer type is written
* once over the widest integer the build can spell - dj_math_imax and
* dj_math_umax, below - and every narrower type reaches it by a conversion
* that loses nothing. That is intmax_t and uintmax_t wherever dstdint.h
* declares them, and long and unsigned long where it cannot (ISO strict C++98
* wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS,
* none of which has a type wider than long for a kernel to miss).
*
*   A target may evaluate float and double wider than their types - a
* 32-bit x87 holds both in its 64-bit registers - and FLT_EVAL_METHOD says
* so. There a value the C library returns can be wider than its type too,
* and a compiler takes a call's result to be of its type; a kernel that
* hands such a result on stores it first, so that it is (section 4).
*
*   A compiler may also fuse a multiply and an add into one instruction,
* rounding once where the text rounds twice: gcc does by default in its GNU
* modes wherever the target has the instruction, and clang under
* -ffp-contract=fast. That is harmless where the product is exact, and where
* a kernel's error bound is proven for both forms, but it breaks the exact
* products that the compensated kernels are built on. So an exact product
* takes its error with an explicit fused multiply-add wherever the target
* has one, and Dekker's split only where it has none, where no compiler can
* fuse; and every generated header tells clang not to fuse at all, where
* clang can be told (section 5).
*
* HOW TO USE
* ----------
*   Every header of the C core includes it first; a caller need not. It gives
* the kernels' qualifiers (the root's D_CONSTEXPR_CPP14_INLINE and D_INLINE,
* through the root header it includes in each language, and the module's
* D_MATH_FN_ENTRY, D_MATH_FN_KERNEL, D_MATH_FN_KERNEL_RT and
* D_MATH_FN_COLD), the widest
* integers (dj_math_imax, dj_math_umax), the family's evaluation widths
* (D_MATH_FLT_EVAL_WIDE and D_MATH_DBL_EVAL_WIDE) and where a target fuses a
* multiply and an add.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It reads the build: the language and
* its level (constexpr kernels from C++14), FLT_EVAL_METHOD for the evaluation
* widths, and the compiler's fused multiply-add macros; djinterp's D_ENV_
* detection gives each.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/math/c/core/math_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KERNEL QUALIFIERS
    -----------------
    1.  Kernel qualifiers
         1.  D_MATH_FN_ENTRY
         2.  D_MATH_FN_KERNEL
         3.  D_MATH_FN_KERNEL_RT
         4.  D_MATH_FN_COLD
2.  WIDEST INTEGERS
    ---------------
    1.  Types
         1.  dj_math_imax
         2.  dj_math_umax
    2.  Limits
         1.  D_MATH_UMAX_MAX
         2.  D_MATH_IMAX_MAX
         3.  D_MATH_IMAX_MIN
3.  SHARED VALUE TYPES
    ------------------
    1.  Ratio
         1.  dj_math_ratio
4.  EVALUATION
    ----------
    1.  Wider than the type
         1.  D_MATH_EVAL_METHOD
         2.  D_MATH_FLT_EVAL_WIDE
         3.  D_MATH_DBL_EVAL_WIDE
         4.  D_MATH_LDBL_EVAL_WIDE
    2.  The double family's refusal
         1.  D_MATH_DBL_REFUSE
    3.  The working type
         1.  dj_internal_math_work
         2.  D_INTERNAL_MATH_WORK
         3.  D_INTERNAL_MATH_WORK_MANT_DIG
             D_INTERNAL_MATH_WORK_MIN_EXP
             D_INTERNAL_MATH_WORK_MAX_EXP
             D_INTERNAL_MATH_WORK_EPSILON
             D_INTERNAL_MATH_WORK_MIN
             D_INTERNAL_MATH_WORK_MAX
5.  FUSED MULTIPLY-ADDS
    -------------------
    1.  Constant evaluation
         1.  D_MATH_CONSTANT_EVALUATED
         2.  D_MATH_RUN_TIME
         3.  D_INTERNAL_MATH_HAS_BIT_CAST
    2.  Each family's fused multiply-add
         1.  D_MATH_FLT_FMA
             D_MATH_FLT_FMA_OF
         2.  D_MATH_DBL_FMA
             D_MATH_DBL_FMA_OF
         3.  D_MATH_LDBL_FMA
             D_MATH_LDBL_FMA_OF
    3.  Telling the compiler not to fuse
         1.  D_MATH_PRAGMA_NO_CONTRACT
6.  OURS OR THE C LIBRARY'S
    -----------------------
    1.  The knob
         1.  D_CFG_MATH_LIBRARY
         2.  D_MATH_OURS
         3.  D_MATH_LIBRARY_EVERYWHERE
    2.  One name's qualifier and levels
         1.  D_MATH_FN_EITHER
         2.  D_MATH_CONSTANT_KERNELS
         3.  D_MATH_CONSTANT_EVALUATION
*/

#ifndef DJINTERP_C_MATH_CORE_MATH_COMMON_H
#define DJINTERP_C_MATH_CORE_MATH_COMMON_H 1

// djinterp
#ifdef __cplusplus
    #include "../../../../cpp/djinterp.hpp"  // framework root
#else
    #include "../../../../c/djinterp.h"  // framework root
#endif  // __cplusplus
// re_std
// intmax_t, uintmax_t, INTMAX_MAX
#include "../../../../../re_std/c/cstdint/dstdint.h"
// FLT_EVAL_METHOD: C99's <float.h>; for C++, re_std's cfloat.hpp, which
// recovers it before C++11 from the compiler's own __FLT_EVAL_METHOD__
#ifdef __cplusplus
    #include "../../../../../re_std/cpp/cfloat/cfloat.hpp"  // FLT_EVAL_METHOD
#else
    #include <float.h>                            // FLT_EVAL_METHOD
#endif  // __cplusplus


//==============================================================================
// 1.  KERNEL QUALIFIERS
//==============================================================================
// A kernel of pure arithmetic, which may store a second answer through a
// pointer as remquo does, takes the root's D_CONSTEXPR_CPP14_INLINE, and one
// that calls the C library or writes into a buffer takes its D_INLINE: the
// C++ spellings come from djinterp.hpp, which the C++ branch above includes,
// and the C ones from djinterp.h. The module's own four, below, are for what
// the root has no word for: a header inline never forced, constexpr from
// C++14 or never, and a rare path kept out of line.

// 1.1    Kernel qualifiers
//------------------------------------------------------------------------------
// 1.1.1
// D_MATH_FN_ENTRY
//   qualifier: a function a table points to, called through it, and never
// forced inline: in C a static inline, so each translation unit has its own
// copy, and in C++ an inline function, so the copies are one.
#ifdef __cplusplus
    #define D_MATH_FN_ENTRY         inline
#else
    #define D_MATH_FN_ENTRY         static D_ENV_COMPILER_INLINE
#endif  // __cplusplus

// 1.1.2
// D_MATH_FN_KERNEL
//   qualifier: a large kernel of pure arithmetic that many functions share,
// never forced inline, so that a translation unit compiles it once: constexpr
// from C++14 when the header is compiled as C++, as D_CONSTEXPR_CPP14_INLINE
// is; in C a static inline, and below C++14 an inline function.
#ifdef __cplusplus
    #define D_MATH_FN_KERNEL        D_CONSTEXPR_CPP14 inline
#else
    #define D_MATH_FN_KERNEL        static D_ENV_COMPILER_INLINE
#endif  // __cplusplus

// 1.1.3
// D_MATH_FN_KERNEL_RT
//   qualifier: a large kernel that calls the C library, so is never
// constexpr, and is never forced inline, so that a translation unit compiles
// it once: in C a static inline, in C++ an inline function.
#ifdef __cplusplus
    #define D_MATH_FN_KERNEL_RT     inline
#else
    #define D_MATH_FN_KERNEL_RT     static D_ENV_COMPILER_INLINE
#endif  // __cplusplus

// 1.1.4
// D_MATH_FN_COLD
//   qualifier: a kernel's rare path, as exp_pure's second and third phases are
// (S489): pure arithmetic, constexpr from C++14 when the header is compiled
// as C++, as D_CONSTEXPR_CPP14_INLINE is, but never inlined, so that the
// common path that calls it, forced inline into each caller, keeps the small
// frame it needs rather than the rare path's. In C a static function, which
// gcc and clang are told may go unused: gcc warns of an inline function told
// never to inline, and both of a static one a translation unit never calls.
// They are told too that it is cold, so that they make it small, keep it apart
// from what is called often and take a branch to it to be unlikely (S819).
#if ( defined(__cplusplus) &&                                                  \
      ( defined(D_ENV_COMPILER_GCC) ||                                         \
        defined(D_ENV_COMPILER_CLANG) ) )
    #define D_MATH_FN_COLD                                                     \
        __attribute__((noinline, cold)) D_CONSTEXPR_CPP14 inline
#elif defined(__cplusplus)
    #define D_MATH_FN_COLD          D_NOINLINE D_CONSTEXPR_CPP14 inline
#elif ( defined(D_ENV_COMPILER_GCC) ||                                         \
        defined(D_ENV_COMPILER_CLANG) )
    #define D_MATH_FN_COLD                                                     \
        __attribute__((noinline, cold, unused)) static
#else
    #define D_MATH_FN_COLD          D_NOINLINE static D_ENV_COMPILER_INLINE
#endif  // __cplusplus


//==============================================================================
// 2.  WIDEST INTEGERS
//==============================================================================
// The widest signed and unsigned integers the build can spell: the types a
// kernel serving every integer type is written over. dstdint.h declares
// intmax_t and its limits only where a 64-bit type exists, so their presence
// is tested by the limit macro.

// 2.1    Types
//------------------------------------------------------------------------------
// 2.1.1
// dj_math_imax
//   type: the widest signed integer the build can spell.
// 2.1.2
// dj_math_umax
//   type: the widest unsigned integer the build can spell.
#if defined(INTMAX_MAX)
    typedef intmax_t                dj_math_imax;
    typedef uintmax_t               dj_math_umax;
#else
    typedef long                    dj_math_imax;
    typedef unsigned long           dj_math_umax;
#endif

// 2.2    Limits
//------------------------------------------------------------------------------
// Spelled as casts rather than as INTMAX_MAX and its kin, which on a 32-bit
// target are `long long` literals that C++ before C++11 rejects; being casts,
// they are not for #if. The minimum assumes two's complement, which C23 and
// C++20 require and every supported target has.
// 2.2.1
// D_MATH_UMAX_MAX
//   constant: the greatest value of dj_math_umax.
#define D_MATH_UMAX_MAX             ((dj_math_umax)-1)

// 2.2.2
// D_MATH_IMAX_MAX
//   constant: the greatest value of dj_math_imax.
#define D_MATH_IMAX_MAX             ((dj_math_imax)(D_MATH_UMAX_MAX >> 1))

// 2.2.3
// D_MATH_IMAX_MIN
//   constant: the least value of dj_math_imax.
#define D_MATH_IMAX_MIN             (-D_MATH_IMAX_MAX - 1)


//==============================================================================
// 3.  SHARED VALUE TYPES
//==============================================================================

// 3.1    Ratio
//------------------------------------------------------------------------------
// 3.1.1
// dj_math_ratio
//   struct: a quotient kept as its two terms, each exact or rounded once, so a
// caller divides in the precision it wants and the result is rounded only once
// more: a C++ face asked for a float divides two floats, not a long double.
struct dj_math_ratio
{
    long double numerator;    // the dividend
    long double denominator;  // the divisor; never 0
};


//==============================================================================
// 4.  EVALUATION
//==============================================================================
// How wide the target evaluates each floating type, from FLT_EVAL_METHOD. A
// 32-bit x87 evaluates float and double in long double (2): there a value held
// in a register carries more than its type, and so can one the C library
// returns - glibc's i386 sqrtf leaves the x87's 64 bits - which a compiler
// takes to be of its type. A kernel that hands on the C library's result
// stores it through a volatile where its type is evaluated wider, so that the
// value is of its type; elsewhere it returns it as it comes.

// 4.1    Wider than the type
//------------------------------------------------------------------------------
// 4.1.1
// D_MATH_EVAL_METHOD
//   constant: FLT_EVAL_METHOD where the build states it, and 0 where it does
// not. -1 is indeterminable; 0 evaluates each type in itself, 1 float and
// double in double, 2 both in long double; C23's 16, 32, 64 and 128 evaluate
// whatever is narrower than _Float16 to _Float128 in that type.
#if defined(FLT_EVAL_METHOD)
    #define D_MATH_EVAL_METHOD      FLT_EVAL_METHOD
#else
    #define D_MATH_EVAL_METHOD      0
#endif

// 4.1.2
// D_MATH_FLT_EVAL_WIDE
//   constant: 1 where the target evaluates float wider than float, or cannot
// say; 0 where it evaluates float in float.
#if ( (D_MATH_EVAL_METHOD == 0)   ||                                           \
      (D_MATH_EVAL_METHOD == 16)  ||                                           \
      (D_MATH_EVAL_METHOD == 32) )
    #define D_MATH_FLT_EVAL_WIDE    0
#else
    #define D_MATH_FLT_EVAL_WIDE    1
#endif

// 4.1.3
// D_MATH_DBL_EVAL_WIDE
//   constant: 1 where the target evaluates double wider than double, or
// cannot say; 0 where it evaluates double in double.
#if ( (D_MATH_EVAL_METHOD == 0)   ||                                           \
      (D_MATH_EVAL_METHOD == 1)   ||                                           \
      (D_MATH_EVAL_METHOD == 16)  ||                                           \
      (D_MATH_EVAL_METHOD == 32)  ||                                           \
      (D_MATH_EVAL_METHOD == 64) )
    #define D_MATH_DBL_EVAL_WIDE    0
#else
    #define D_MATH_DBL_EVAL_WIDE    1
#endif

// 4.1.4
// D_MATH_LDBL_EVAL_WIDE
//   constant: 1 where the target evaluates long double wider than long
// double - C23's 128 with a narrower long double - or cannot say; 0 where
// it evaluates long double in long double, as every method before C23's
// does.
#if ( (D_MATH_EVAL_METHOD < 0) ||                                              \
      ( (D_MATH_EVAL_METHOD == 128) &&                                         \
        (LDBL_MANT_DIG < 113) ) )
    #define D_MATH_LDBL_EVAL_WIDE   1
#else
    #define D_MATH_LDBL_EVAL_WIDE   0
#endif

// 4.2    The double family's refusal
//------------------------------------------------------------------------------
// 4.2.1
// D_MATH_DBL_REFUSE
//   statement: nothing where double is evaluated in double. Where it is
// evaluated wider - a 32-bit x87 - the double family's correctly rounded
// functions and dd.h's pairs cannot keep their bounds, as their exact sums
// and products need each operation rounded to double, so each begins with
// this: for gcc and clang, a call to a function whose error attribute stops
// the build with the fix, -msse2 -mfpmath=sse. It is compiled only where the
// function is, so a translation unit that never calls one still builds.
// _x is the function's argument: the call is made only where _x == _x, so
// that a constant evaluation of a NaN does not reach it and clang does not
// take the function to have no constant value. Elsewhere it is empty, and
// the functions document the bound they lose.
#if ( D_MATH_DBL_EVAL_WIDE && defined(__has_attribute) )
    #if __has_attribute(error)
        #define D_INTERNAL_MATH_DBL_REFUSES 1
    #endif
#endif

#if defined(D_INTERNAL_MATH_DBL_REFUSES)
    extern void
    d_math_double_family_needs_double_evaluated_as_double(void)
        __attribute__((error("double is evaluated wider than double: build "
                             "with -msse2 -mfpmath=sse for the double "
                             "family's correctly rounded functions")));

    #define D_MATH_DBL_REFUSE(_x)                                              \
        if ((_x) == (_x))                                                      \
        {                                                                      \
            d_math_double_family_needs_double_evaluated_as_double();           \
        }
#else
    #define D_MATH_DBL_REFUSE(_x)
#endif

// 4.3    The working type
//------------------------------------------------------------------------------
// The generated kernels are there twice, in long double and in double (S833).
// Float's and double's functions take them in double, some twice as quick as
// in an x87's long double, wherever the target evaluates double in double; and
// where it does not, a 32-bit x87, on which a pair of doubles is not exact, in
// long double. These names say either in one text.

// 4.3.1
// dj_internal_math_work
//   type: what float's and double's kernels compute in.
#if D_MATH_DBL_EVAL_WIDE
    typedef long double dj_internal_math_work;
#else
    typedef double      dj_internal_math_work;
#endif

// 4.3.2
// D_INTERNAL_MATH_WORK
//   macro: a kernel, or a kernel's struct, for that type, from its name less
// the family at its end. A macro, as C has no overloads, and a branch would
// compile both kernels into each function that calls either.
#if D_MATH_DBL_EVAL_WIDE
    #define D_INTERNAL_MATH_WORK(_name)     _name##_ldbl
#else
    #define D_INTERNAL_MATH_WORK(_name)     _name##_dbl
#endif

// 4.3.3
// D_INTERNAL_MATH_WORK_MANT_DIG, D_INTERNAL_MATH_WORK_MIN_EXP,
// D_INTERNAL_MATH_WORK_MAX_EXP, D_INTERNAL_MATH_WORK_EPSILON,
// D_INTERNAL_MATH_WORK_MIN, D_INTERNAL_MATH_WORK_MAX
//   constants: <float.h>'s for that type.
#if D_MATH_DBL_EVAL_WIDE
    #define D_INTERNAL_MATH_WORK_MANT_DIG   LDBL_MANT_DIG
    #define D_INTERNAL_MATH_WORK_MIN_EXP    LDBL_MIN_EXP
    #define D_INTERNAL_MATH_WORK_MAX_EXP    LDBL_MAX_EXP
    #define D_INTERNAL_MATH_WORK_EPSILON    LDBL_EPSILON
    #define D_INTERNAL_MATH_WORK_MIN        LDBL_MIN
    #define D_INTERNAL_MATH_WORK_MAX        LDBL_MAX
#else
    #define D_INTERNAL_MATH_WORK_MANT_DIG   DBL_MANT_DIG
    #define D_INTERNAL_MATH_WORK_MIN_EXP    DBL_MIN_EXP
    #define D_INTERNAL_MATH_WORK_MAX_EXP    DBL_MAX_EXP
    #define D_INTERNAL_MATH_WORK_EPSILON    DBL_EPSILON
    #define D_INTERNAL_MATH_WORK_MIN        DBL_MIN
    #define D_INTERNAL_MATH_WORK_MAX        DBL_MAX
#endif


//==============================================================================
// 5.  FUSED MULTIPLY-ADDS
//==============================================================================
// A fused multiply-add computes a b + c with one rounding. A compiler may
// fuse a multiply and an add of the text on its own: gcc does by default in
// its GNU modes (its default without -std) wherever the target has the
// instruction - every ARM64 and POWER, and x86 with -mfma or a -march that
// has it - and clang under -ffp-contract=fast; clang's default fuses within
// one expression. Fusing is harmless where the product is exact, and where a
// kernel's error bound holds for both forms, but it breaks Veltkamp's split,
// on which Dekker's exact product rests: there the rounding of split * a is
// the point, and a fused split * a - a loses it. Measured: built with gcc
// -std=gnu11 -march=x86-64-v3, chunk 50's compensated double dot was
// correctly rounded on 2,403 of 20,000 dots that cancel, its worst error
// 6.4e13 ulps.
//   So an exact product takes its error, a b - high, with an explicit fused
// multiply-add wherever the target has one, which is exact and gives the
// bits Dekker's product gives; and Dekker's product where the target has
// none, where no compiler can fuse. A constant evaluation takes Dekker's
// product, as an explicit fused multiply-add is no constant expression for
// every compiler, and a constant evaluation never fuses.

// 5.1    Constant evaluation
//------------------------------------------------------------------------------
// 5.1.1
// D_MATH_CONSTANT_EVALUATED
//   macro: true in a C++ constant evaluation, false at run time, by the
// compiler's builtin (gcc from 9, clang from 9, MSVC from 19.25), which every
// language level from C++14 reads. Undefined in C, and in C++ where no
// builtin can tell; there the exact products take Dekker's form throughout.
#if defined(__cplusplus)
    #if defined(__has_builtin)
        #if __has_builtin(__builtin_is_constant_evaluated)
            #define D_MATH_CONSTANT_EVALUATED()                                \
                __builtin_is_constant_evaluated()
        #endif
    #endif
    #if ( !defined(D_MATH_CONSTANT_EVALUATED) &&                               \
          ( ( defined(__GNUC__) && !defined(__clang__) &&                      \
              (__GNUC__ >= 9) ) ||                                             \
            ( defined(_MSC_VER) && (_MSC_VER >= 1925) ) ) )
        #define D_MATH_CONSTANT_EVALUATED()                                    \
            __builtin_is_constant_evaluated()
    #endif
#endif  // __cplusplus

// 5.1.2
// D_MATH_RUN_TIME
//   macro: true where a kernel may take a step that is no constant
// expression, an explicit fused multiply-add: always in C, and in C++
// outside a constant evaluation.
#if defined(D_MATH_CONSTANT_EVALUATED)
    #define D_MATH_RUN_TIME()       (!D_MATH_CONSTANT_EVALUATED())
#else
    #define D_MATH_RUN_TIME()       1
#endif

// 5.1.3
// D_INTERNAL_MATH_HAS_BIT_CAST
//   defined where C++ has gcc's and clang's __builtin_bit_cast, a constant
// expression, by which a double is made from its bits (gcc from 11, clang
// from 9).
#if ( defined(__cplusplus) && defined(__has_builtin) )
    #if __has_builtin(__builtin_bit_cast)
        #define D_INTERNAL_MATH_HAS_BIT_CAST 1
    #endif
#endif

// 5.2    Each family's fused multiply-add
//------------------------------------------------------------------------------
// D_MATH_<F>_FMA is 1 where the target has a fused multiply-add for the
// family that gcc's or clang's builtin compiles to - gcc's __FP_FAST_FMA
// macros, which it defines exactly where it may fuse, and x86's FMA and
// ARM's, which clang names - and the builtin may be called: in C; in C++
// before C++14, where no kernel is a constant expression; and from C++14
// where D_MATH_CONSTANT_EVALUATED can keep it out of a constant evaluation.
// 0 elsewhere, where the exact products take Dekker's form: from C++14 on a
// compiler with no such builtin (gcc before 9, clang before 9), where a
// build that fuses breaks them, as d_math_self_test then says (self_test.h).
// D_MATH_<F>_FMA_OF(a, b, c) is then a b + c, rounded once.

#if ( ( defined(__GNUC__) || defined(__clang__) ) &&                           \
      ( !defined(__cplusplus)           ||                                     \
        !D_ENV_LANG_IS_CPP14_OR_HIGHER  ||                                     \
        defined(D_MATH_CONSTANT_EVALUATED) ) )
    #define D_INTERNAL_MATH_FMA_CALLABLE    1
#else
    #define D_INTERNAL_MATH_FMA_CALLABLE    0
#endif

// 5.2.1
// D_MATH_FLT_FMA
//   constant: 1 where float's fused multiply-add can be called; see above.
#if ( D_INTERNAL_MATH_FMA_CALLABLE &&                                          \
      ( defined(__FP_FAST_FMAF)     ||                                         \
        defined(__FMA__)            ||                                         \
        defined(__ARM_FEATURE_FMA)  ||                                         \
        defined(__aarch64__) ) )
    #define D_MATH_FLT_FMA              1
    #define D_MATH_FLT_FMA_OF(a, b, c)  __builtin_fmaf((a), (b), (c))
#else
    #define D_MATH_FLT_FMA              0
#endif

// 5.2.2
// D_MATH_DBL_FMA
//   constant: 1 where double's fused multiply-add can be called; see above.
#if ( D_INTERNAL_MATH_FMA_CALLABLE &&                                          \
      ( defined(__FP_FAST_FMA)     ||                                          \
        defined(__FMA__)           ||                                          \
        ( defined(__ARM_FEATURE_FMA) && defined(__ARM_FP) &&                   \
          ((__ARM_FP & 8) != 0) )  ||                                          \
        defined(__aarch64__) ) )
    #define D_MATH_DBL_FMA              1
    #define D_MATH_DBL_FMA_OF(a, b, c)  __builtin_fma((a), (b), (c))
#else
    #define D_MATH_DBL_FMA              0
#endif

// 5.2.3
// D_MATH_LDBL_FMA
//   constant: 1 where long double's fused multiply-add can be called: gcc's
// __FP_FAST_FMAL, or a long double that is double where double's can be.
// An x87's long double has none.
#if ( D_INTERNAL_MATH_FMA_CALLABLE &&                                          \
      ( defined(__FP_FAST_FMAL) ||                                             \
        ( D_MATH_DBL_FMA && (LDBL_MANT_DIG == DBL_MANT_DIG) &&                 \
          (LDBL_MAX_EXP == DBL_MAX_EXP) ) ) )
    #define D_MATH_LDBL_FMA             1
    #define D_MATH_LDBL_FMA_OF(a, b, c) __builtin_fmal((a), (b), (c))
#else
    #define D_MATH_LDBL_FMA             0
#endif

// 5.3    Telling the compiler not to fuse
//------------------------------------------------------------------------------
// 5.3.1
// D_MATH_PRAGMA_NO_CONTRACT
//   constant: 1 where the compiler takes C's FP_CONTRACT pragma inside a
// saved and restored state: clang from 11 (Apple's from 12). Each generated
// header then opens with
//     #pragma float_control(push)
//     #pragma STDC FP_CONTRACT OFF
// and closes with #pragma float_control(pop), so that clang fuses nothing in
// it and the including file's state is as it was. clang under
// -ffp-contract=fast ignores the pragma; gcc ignores it everywhere, and
// warns. There the exact products are safe by section 5.2, and the plain
// formulas - the _fast forms among them - follow the build.
#if ( defined(__clang__) &&                                                    \
      ( ( defined(__apple_build_version__) && (__clang_major__ >= 12) ) ||     \
        ( !defined(__apple_build_version__) && (__clang_major__ >= 11) ) ) )
    #define D_MATH_PRAGMA_NO_CONTRACT   1
#else
    #define D_MATH_PRAGMA_NO_CONTRACT   0
#endif


//=============================================================================
// 6.  OURS OR THE C LIBRARY'S
//=============================================================================
// Each function has one name (S536). Most have two bodies: ours, the pure
// arithmetic, a constant expression from C++14 (d_internal_<module>_<rest>
// _pure_<tag>), and the plain one, which calls the C library where it has
// the function (d_internal_<module>_<rest>_lib_<tag>). The public name calls
// the one this knob picks, for the whole program; and in C++, where the
// compiler can tell a constant evaluation (D_MATH_CONSTANT_EVALUATED, gcc
// 9, clang 9 and MSVC 19.25 on), it calls ours there whatever the knob.

// 6.1    The knob

// 6.1.1
// D_CFG_MATH_LIBRARY
//   config: which body each function's name calls. Undefined: each as
// ruling 12 left it, ours for the double sin, cos, tan, exp, exp2, log, log2,
// log10, log1p, expm1 and pow unless double is evaluated wider, the C
// library's elsewhere where it has the function.
// 0: ours everywhere, the same bits on every platform, every name a
// constant expression from C++14; where double is evaluated wider (a 32-bit
// x87), the double family's then refuse to build, as ours do there (4.2):
// build with -msse2 -mfpmath=sse. 1: the C library's wherever it has the
// function.
#if ( defined(D_CFG_MATH_LIBRARY)  &&                                          \
      (D_CFG_MATH_LIBRARY != 0)    &&                                          \
      (D_CFG_MATH_LIBRARY != 1) )
    #error "D_CFG_MATH_LIBRARY is 0 (ours) or 1 (the C library's), or undefined"
#endif

// 6.1.2
// D_MATH_OURS
//   macro: 1 where D_CFG_MATH_LIBRARY is 0, every name calling ours.
#if ( defined(D_CFG_MATH_LIBRARY) && (D_CFG_MATH_LIBRARY == 0) )
    #define D_MATH_OURS                 1
#else
    #define D_MATH_OURS                 0
#endif

// 6.1.3
// D_MATH_LIBRARY_EVERYWHERE
//   macro: 1 where D_CFG_MATH_LIBRARY is 1, every name calling the C
// library's body wherever it has the function.
#if ( defined(D_CFG_MATH_LIBRARY) && (D_CFG_MATH_LIBRARY == 1) )
    #define D_MATH_LIBRARY_EVERYWHERE   1
#else
    #define D_MATH_LIBRARY_EVERYWHERE   0
#endif

// 6.2    One name's qualifier and levels

// 6.2.1
// D_MATH_FN_EITHER
//   qualifier: a name that calls one of two bodies. A constant expression
// from C++14 where it calls ours alone (D_MATH_OURS) or where the compiler
// can tell a constant evaluation; elsewhere a run-time function.
#if ( D_MATH_OURS || defined(D_MATH_CONSTANT_EVALUATED) )
    #define D_MATH_FN_EITHER            D_CONSTEXPR_CPP14_INLINE
#else
    #define D_MATH_FN_EITHER            D_INLINE
#endif

// 6.2.2
// D_MATH_CONSTANT_KERNELS
//   macro: 1 where the pure bodies are constant expressions, so that a C++
// name over them may be one: from C++14, but in a testing build that strips
// constexpr (D_QUAL_CONSTEXPR_IS_STRIPPED), where none is; 0 there, below
// C++14 and in C. Safe in #if.
#if ( D_ENV_LANG_IS_CPP14_OR_HIGHER &&                                        \
      (!D_QUAL_CONSTEXPR_IS_STRIPPED) )
    #define D_MATH_CONSTANT_KERNELS     1
#else
    #define D_MATH_CONSTANT_KERNELS     0
#endif

// 6.2.3
// D_MATH_CONSTANT_EVALUATION
//   macro: 1 where a C++ name may ask std::is_constant_evaluated which body
// to call, the pure one in a constant evaluation and its run-time name
// otherwise: from C++20, where D_MATH_CONSTANT_KERNELS is 1; 0 elsewhere. A
// testing build that strips constexpr calls the run-time name, as the
// question would answer at run time: there no body is a constant expression,
// and GCC refuses a constexpr name over them, or warns that the question is
// always false (S648). Safe in #if.
#if ( D_MATH_CONSTANT_KERNELS &&                                              \
      D_ENV_LANG_IS_CPP20_OR_HIGHER )
    #define D_MATH_CONSTANT_EVALUATION  1
#else
    #define D_MATH_CONSTANT_EVALUATION  0
#endif


#endif  // DJINTERP_C_MATH_CORE_MATH_COMMON_H
