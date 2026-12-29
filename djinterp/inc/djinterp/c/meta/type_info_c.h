/*******************************************************************************
* djinterp [meta]                                                  type_info_c.h
*
*   The C face's extensions to the common type information: the extended
* descriptor's qualifier and storage-class bits (24 restrict, 25 _Atomic, 26
* static, 27 extern, 28 inline, 29 _Noreturn), a setter for each, a constant
* for each primitive and each compound kind, and, under C11, type detection
* through _Generic.
*
* HOW TO USE
* ----------
*   Included by type_info.h when compiled as C: D_TYPE_SET_RESTRICT and the
* other setters add C's qualifier and storage-class bits to a descriptor, and,
* under C11, D_TYPE_OF_EXPR and D_TYPE_OF_TYPE give an expression's or a type's
* descriptor through _Generic.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The _Generic detection needs C11, and
* is left out below it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/meta/type_info_c.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.12.06
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BIT LAYOUT — C STORAGE CLASS (BITS 24-31)
    -----------------------------------------
    1.  D_TYPE_RESTRICT_SHIFT
    2.  D_TYPE_RESTRICT_BIT
    3.  D_TYPE_ATOMIC_SHIFT
    4.  D_TYPE_ATOMIC_BIT
    5.  D_TYPE_STATIC_SHIFT
    6.  D_TYPE_STATIC_BIT
    7.  D_TYPE_EXTERN_SHIFT
    8.  D_TYPE_EXTERN_BIT
    9.  D_TYPE_INLINE_SHIFT
    10. D_TYPE_INLINE_BIT
    11. D_TYPE_NORETURN_SHIFT
    12. D_TYPE_NORETURN_BIT
2.  MODIFIER MACROS — C STORAGE CLASS
    ---------------------------------
    1.  D_TYPE_SET_RESTRICT
    2.  D_TYPE_SET_ATOMIC
    3.  D_TYPE_SET_STATIC
    4.  D_TYPE_SET_EXTERN
    5.  D_TYPE_SET_INLINE
    6.  D_TYPE_SET_NORETURN
3.  PREDEFINED TYPE CONSTANTS (FOR _GENERIC)
    ----------------------------------------
    1.  D_TYPE_C_VOID
    2.  D_TYPE_C_BOOL
    3.  D_TYPE_C_CHAR
    4.  D_TYPE_C_SCHAR
    5.  D_TYPE_C_UCHAR
    6.  D_TYPE_C_SHORT
    7.  D_TYPE_C_USHORT
    8.  D_TYPE_C_INT
    9.  D_TYPE_C_UINT
    10. D_TYPE_C_LONG
    11. D_TYPE_C_ULONG
    12. D_TYPE_C_LLONG
    13. D_TYPE_C_ULLONG
    14. D_TYPE_C_FLOAT
    15. D_TYPE_C_DOUBLE
    16. D_TYPE_C_LDOUBLE
    17. D_TYPE_C_STRUCT
    18. D_TYPE_C_UNION
    19. D_TYPE_C_ENUM
    20. D_TYPE_C_FUNCTION
    21. D_TYPE_C_CUSTOM
4.  _GENERIC TYPE DETECTION (C11)
    -----------------------------
    1.  D_TYPE_OF_EXPR
    2.  D_TYPE_OF_TYPE
*/

#ifndef DJINTERP_C_META_TYPE_INFO_C_H
#define DJINTERP_C_META_TYPE_INFO_C_H 1

// djinterp
#include "./type_info_common.h"  // dj_type_info_ex, the shared bits
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64: its floor


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64


//==============================================================================
// 1.  BIT LAYOUT — C STORAGE CLASS (BITS 24-31)
//==============================================================================

// 1.1
// D_TYPE_RESTRICT_SHIFT
//   macro: the position of D_TYPE_RESTRICT_BIT, bit 24.
#define D_TYPE_RESTRICT_SHIFT    24u

// 1.2
// D_TYPE_RESTRICT_BIT
//   macro: bit 24 - C99 `restrict` qualifier.
#define D_TYPE_RESTRICT_BIT      (1ull << D_TYPE_RESTRICT_SHIFT)

// 1.3
// D_TYPE_ATOMIC_SHIFT
//   macro: the position of D_TYPE_ATOMIC_BIT, bit 25.
#define D_TYPE_ATOMIC_SHIFT      25u

// 1.4
// D_TYPE_ATOMIC_BIT
//   macro: bit 25 - C11 `_Atomic` qualifier.
#define D_TYPE_ATOMIC_BIT        (1ull << D_TYPE_ATOMIC_SHIFT)

// 1.5
// D_TYPE_STATIC_SHIFT
//   macro: the position of D_TYPE_STATIC_BIT, bit 26.
#define D_TYPE_STATIC_SHIFT      26u

// 1.6
// D_TYPE_STATIC_BIT
//   macro: bit 26 - `static` storage class.
#define D_TYPE_STATIC_BIT        (1ull << D_TYPE_STATIC_SHIFT)

// 1.7
// D_TYPE_EXTERN_SHIFT
//   macro: the position of D_TYPE_EXTERN_BIT, bit 27.
#define D_TYPE_EXTERN_SHIFT      27u

// 1.8
// D_TYPE_EXTERN_BIT
//   macro: bit 27 - `extern` storage class.
#define D_TYPE_EXTERN_BIT        (1ull << D_TYPE_EXTERN_SHIFT)

// 1.9
// D_TYPE_INLINE_SHIFT
//   macro: the position of D_TYPE_INLINE_BIT, bit 28.
#define D_TYPE_INLINE_SHIFT      28u

// 1.10
// D_TYPE_INLINE_BIT
//   macro: bit 28 - `inline` function specifier.
#define D_TYPE_INLINE_BIT        (1ull << D_TYPE_INLINE_SHIFT)

// 1.11
// D_TYPE_NORETURN_SHIFT
//   macro: the position of D_TYPE_NORETURN_BIT, bit 29.
#define D_TYPE_NORETURN_SHIFT    29u

// 1.12
// D_TYPE_NORETURN_BIT
//   macro: bit 29 - C11 `_Noreturn` function specifier.
#define D_TYPE_NORETURN_BIT      (1ull << D_TYPE_NORETURN_SHIFT)


//==============================================================================
// 2.  MODIFIER MACROS — C STORAGE CLASS
//==============================================================================

// 2.1
// D_TYPE_SET_RESTRICT
//   macro: info with its restrict qualifier bit set.
#define D_TYPE_SET_RESTRICT(info)                                              \
    ((dj_type_info_ex)((info) | (dj_type_info_ex)D_TYPE_RESTRICT_BIT))

// 2.2
// D_TYPE_SET_ATOMIC
//   macro: info with its _Atomic qualifier bit set.
#define D_TYPE_SET_ATOMIC(info)                                                \
    ((dj_type_info_ex)((info) | (dj_type_info_ex)D_TYPE_ATOMIC_BIT))

// 2.3
// D_TYPE_SET_STATIC
//   macro: info with its static storage-class bit set.
#define D_TYPE_SET_STATIC(info)                                                \
    ((dj_type_info_ex)((info) | (dj_type_info_ex)D_TYPE_STATIC_BIT))

// 2.4
// D_TYPE_SET_EXTERN
//   macro: info with its extern storage-class bit set.
#define D_TYPE_SET_EXTERN(info)                                                \
    ((dj_type_info_ex)((info) | (dj_type_info_ex)D_TYPE_EXTERN_BIT))

// 2.5
// D_TYPE_SET_INLINE
//   macro: info with its inline specifier bit set.
#define D_TYPE_SET_INLINE(info)                                                \
    ((dj_type_info_ex)((info) | (dj_type_info_ex)D_TYPE_INLINE_BIT))

// 2.6
// D_TYPE_SET_NORETURN
//   macro: info with its _Noreturn specifier bit set.
#define D_TYPE_SET_NORETURN(info)                                              \
    ((dj_type_info_ex)((info) | (dj_type_info_ex)D_TYPE_NORETURN_BIT))


//==============================================================================
// 3.  PREDEFINED TYPE CONSTANTS (FOR _GENERIC)
//==============================================================================
// One for each row of D_TYPE_PRIMITIVE_X, in its order, then one for each
// compound kind but NONE. Each is its builder's call, so it is a constant
// expression in C as well, and D_TYPE_OF_EXPR's value is one too.

// 3.1
// D_TYPE_C_VOID
//   constant: the type info of void.
#define D_TYPE_C_VOID        D_TYPE_VOID_()

// 3.2
// D_TYPE_C_BOOL
//   constant: the type info of bool.
#define D_TYPE_C_BOOL        D_TYPE_BOOL_()

// 3.3
// D_TYPE_C_CHAR
//   constant: the type info of char.
#define D_TYPE_C_CHAR        D_TYPE_CHAR_()

// 3.4
// D_TYPE_C_SCHAR
//   constant: the type info of signed char.
#define D_TYPE_C_SCHAR       D_TYPE_SCHAR_()

// 3.5
// D_TYPE_C_UCHAR
//   constant: the type info of unsigned char.
#define D_TYPE_C_UCHAR       D_TYPE_UCHAR_()

// 3.6
// D_TYPE_C_SHORT
//   constant: the type info of short.
#define D_TYPE_C_SHORT       D_TYPE_SHORT_()

// 3.7
// D_TYPE_C_USHORT
//   constant: the type info of unsigned short.
#define D_TYPE_C_USHORT      D_TYPE_USHORT_()

// 3.8
// D_TYPE_C_INT
//   constant: the type info of int.
#define D_TYPE_C_INT         D_TYPE_INT_()

// 3.9
// D_TYPE_C_UINT
//   constant: the type info of unsigned int.
#define D_TYPE_C_UINT        D_TYPE_UINT_()

// 3.10
// D_TYPE_C_LONG
//   constant: the type info of long.
#define D_TYPE_C_LONG        D_TYPE_LONG_()

// 3.11
// D_TYPE_C_ULONG
//   constant: the type info of unsigned long.
#define D_TYPE_C_ULONG       D_TYPE_ULONG_()

// 3.12
// D_TYPE_C_LLONG
//   constant: the type info of long long.
#define D_TYPE_C_LLONG       D_TYPE_LLONG_()

// 3.13
// D_TYPE_C_ULLONG
//   constant: the type info of unsigned long long.
#define D_TYPE_C_ULLONG      D_TYPE_ULLONG_()

// 3.14
// D_TYPE_C_FLOAT
//   constant: the type info of float.
#define D_TYPE_C_FLOAT       D_TYPE_FLOAT_()

// 3.15
// D_TYPE_C_DOUBLE
//   constant: the type info of double.
#define D_TYPE_C_DOUBLE      D_TYPE_DOUBLE_()

// 3.16
// D_TYPE_C_LDOUBLE
//   constant: the type info of long double.
#define D_TYPE_C_LDOUBLE     D_TYPE_LDOUBLE_()

// 3.17
// D_TYPE_C_STRUCT
//   constant: the type info of a struct.
#define D_TYPE_C_STRUCT      D_TYPE_STRUCT_()

// 3.18
// D_TYPE_C_UNION
//   constant: the type info of a union.
#define D_TYPE_C_UNION       D_TYPE_UNION_()

// 3.19
// D_TYPE_C_ENUM
//   constant: the type info of an enum.
#define D_TYPE_C_ENUM        D_TYPE_ENUM_()

// 3.20
// D_TYPE_C_FUNCTION
//   constant: the type info of a function.
#define D_TYPE_C_FUNCTION    D_TYPE_FUNCTION_()

// 3.21
// D_TYPE_C_CUSTOM
//   constant: the type info of a custom type.
#define D_TYPE_C_CUSTOM      D_TYPE_CUSTOM_()


//==============================================================================
// 4.  _GENERIC TYPE DETECTION (C11)
//==============================================================================

#if D_ENV_LANG_IS_C11_OR_HIGHER

// 4.1
// D_TYPE_OF_EXPR
//   macro: use C11 _Generic to map an expression's type to the matching
// dj_type_info16 constant at compile time.  Returns 0 for unrecognised types.
#define D_TYPE_OF_EXPR(x) _Generic((x),                                        \
    _Bool:              D_TYPE_C_BOOL,                                         \
    char:               D_TYPE_C_CHAR,                                         \
    signed char:        D_TYPE_C_SCHAR,                                        \
    unsigned char:      D_TYPE_C_UCHAR,                                        \
    short:              D_TYPE_C_SHORT,                                        \
    unsigned short:     D_TYPE_C_USHORT,                                       \
    int:                D_TYPE_C_INT,                                          \
    unsigned int:       D_TYPE_C_UINT,                                         \
    long:               D_TYPE_C_LONG,                                         \
    unsigned long:      D_TYPE_C_ULONG,                                        \
    long long:          D_TYPE_C_LLONG,                                        \
    unsigned long long: D_TYPE_C_ULLONG,                                       \
    float:              D_TYPE_C_FLOAT,                                        \
    double:             D_TYPE_C_DOUBLE,                                       \
    long double:        D_TYPE_C_LDOUBLE,                                      \
    default:            (dj_type_info16)0)

// 4.2
// D_TYPE_OF_TYPE
//   macro: deduce the dj_type_info16 for a type name by casting a zero
// literal and passing it through D_TYPE_OF_EXPR.
#define D_TYPE_OF_TYPE(T)   D_TYPE_OF_EXPR((T)0)

#endif // D_ENV_LANG_IS_C11_OR_HIGHER

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_META_TYPE_INFO_C_H
