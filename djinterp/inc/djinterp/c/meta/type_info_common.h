/*******************************************************************************
* djinterp [meta]                                             type_info_common.h
*
*   The type-information definitions the C and C++ faces share: the base bit
* layout, the X-macro tables, the constant IDs, the macros that build, modify
* and read a descriptor, the predefined type constants, the extended-info
* structures, user type IDs and the debugging helpers.
*   A base descriptor (dj_type_info16) holds, from its low bit:
*     bits 0-3    the kind flags: PRIMITIVE, POINTER, ARRAY, TYPEDEF,
*                 which combine
*     bits 4-7    the subtype: a primitive's ID (0-15) or a compound kind
*                 (0-5)
*     bits 8-10   context: signed for a primitive, compound data otherwise
*     bit 11      const
*     bit 12      volatile
*     bit 13      reserved
*     bit 14      EXT: extended info follows
*     bit 15      CUSTOM: a custom or framework-defined type
*   A pointer descriptor (dj_type_info32) adds the pointer depth (1-255) in
* bits 16-23 when POINTER is set; bits 24-31 hold a face's extended flags.
* With CUSTOM set, a dj_type_info64 carries a 16-bit user type ID in bits
* 48-63, while the subtype still says the compound's shape, so a descriptor
* can say "user struct #42"; with CUSTOM clear those bits are zero.
*
* HOW TO USE
* ----------
*   Include type_info.h, which includes this header and the face's own:
* D_TYPE_INFO_ constants name the common types, the D_TYPE_MAKE_ and D_TYPE_SET_
* macros build a descriptor, the D_TYPE_IS_ and D_TYPE_GET_ macros read one, and
* D_TYPE_GET_SIZE gives the size of the type it describes.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/meta/type_info_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.12.06
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPE DEFINITIONS
    ----------------
    1.  Types
         1.  dj_type_info16
         2.  dj_type_info32
         3.  dj_type_info_ex
         4.  dj_type_info64
2.  BIT LAYOUT — BASE (BITS 0-15)
    -----------------------------
    1.  Macros
         1.  D_TYPE_KIND_SHIFT
         2.  D_TYPE_KIND_BITS
         3.  D_TYPE_KIND_MASK
         4.  D_TYPE_SUB_SHIFT
         5.  D_TYPE_SUB_BITS
         6.  D_TYPE_SUB_MASK
         7.  D_TYPE_SIGNED_SHIFT
         8.  D_TYPE_SIGNED_BIT
         9.  D_TYPE_CTX0_SHIFT
         10. D_TYPE_CTX0_BIT
         11. D_TYPE_CTX1_SHIFT
         12. D_TYPE_CTX1_BIT
         13. D_TYPE_CTX2_SHIFT
         14. D_TYPE_CTX2_BIT
         15. D_TYPE_CTX_MASK
         16. D_TYPE_CONST_SHIFT
         17. D_TYPE_CONST_BIT
         18. D_TYPE_VOLATILE_SHIFT
         19. D_TYPE_VOLATILE_BIT
         20. D_TYPE_RSV_SHIFT
         21. D_TYPE_RSV_BIT
         22. D_TYPE_EXT_SHIFT
         23. D_TYPE_EXT_BIT
         24. D_TYPE_CUSTOM_SHIFT
         25. D_TYPE_CUSTOM_BIT
3.  BIT LAYOUT — POINTER DEPTH (BITS 16-23)
    ---------------------------------------
    1.  D_TYPE_PTR_DEPTH_SHIFT
    2.  D_TYPE_PTR_DEPTH_BITS
    3.  D_TYPE_PTR_DEPTH_MASK_U64
    4.  D_TYPE_PTR_DEPTH_MAX
4.  BIT LAYOUT — USER TYPE ID (BITS 48-63)
    --------------------------------------
    1.  D_TYPE_USER_ID_SHIFT
    2.  D_TYPE_USER_ID_BITS
    3.  D_TYPE_USER_ID_MASK
    4.  D_TYPE_USER_ID_MAX
5.  X-MACRO TABLES
    --------------
    1.  D_TYPE_KIND_X
    2.  D_TYPE_PRIMITIVE_X
    3.  D_TYPE_COMPOUND_X
6.  CONSTANTS (NO ENUMS)
    --------------------
    1.  Kind bit values (bits 0-3) — each is a single-bit flag
         1.  D_TYPE_PRIMITIVE
         2.  D_TYPE_POINTER
         3.  D_TYPE_ARRAY
         4.  D_TYPE_TYPEDEF
         5.  D_TYPE_KIND_MASK_
         6.  D_TYPE_PRIM_VOID
         7.  D_TYPE_PRIM_BOOL
         8.  D_TYPE_PRIM_CHAR
         9.  D_TYPE_PRIM_SCHAR
         10. D_TYPE_PRIM_UCHAR
         11. D_TYPE_PRIM_SHORT
         12. D_TYPE_PRIM_USHORT
         13. D_TYPE_PRIM_INT
         14. D_TYPE_PRIM_UINT
         15. D_TYPE_PRIM_LONG
         16. D_TYPE_PRIM_ULONG
         17. D_TYPE_PRIM_LLONG
         18. D_TYPE_PRIM_ULLONG
         19. D_TYPE_PRIM_FLOAT
         20. D_TYPE_PRIM_DOUBLE
         21. D_TYPE_PRIM_LDOUBLE
         22. D_TYPE_PRIM_COUNT
    2.  Compound IDs — stored in the subtype nibble when PRIMITIVE is clear
         1.  D_TYPE_NONE
         2.  D_TYPE_STRUCT
         3.  D_TYPE_UNION
         4.  D_TYPE_ENUM
         5.  D_TYPE_FUNCTION
         6.  D_TYPE_CUSTOM
7.  PRIMITIVE SIZE / SIGNED TABLES
    ------------------------------
    1.  dj_internal_type_prim_sizes
    2.  D_TYPE_PRIM_SIGNED_MASK
8.  BUILDER MACROS
    --------------
    1.  D_TYPE_MAKE
    2.  D_TYPE_MAKE_PRIM
    3.  D_TYPE_MAKE_COMPOUND
    4.  D_TYPE_VOID_
    5.  D_TYPE_BOOL_
    6.  D_TYPE_CHAR_
    7.  D_TYPE_SCHAR_
    8.  D_TYPE_UCHAR_
    9.  D_TYPE_SHORT_
    10. D_TYPE_USHORT_
    11. D_TYPE_INT_
    12. D_TYPE_UINT_
    13. D_TYPE_LONG_
    14. D_TYPE_ULONG_
    15. D_TYPE_LLONG_
    16. D_TYPE_ULLONG_
    17. D_TYPE_FLOAT_
    18. D_TYPE_DOUBLE_
    19. D_TYPE_LDOUBLE_
    20. D_TYPE_STRUCT_
    21. D_TYPE_UNION_
    22. D_TYPE_ENUM_
    23. D_TYPE_FUNCTION_
    24. D_TYPE_CUSTOM_
9.  MODIFIER MACROS — BASE (16-BIT)
    -------------------------------
    1.  D_TYPE_SET_ARRAY
    2.  D_TYPE_SET_TYPEDEF
    3.  D_TYPE_SET_EXT
    4.  D_TYPE_SET_CUSTOM
    5.  D_TYPE_SET_FRAMEWORK
    6.  D_TYPE_SET_CONST
    7.  D_TYPE_SET_VOLATILE
10. MODIFIER MACROS — POINTER (32-BIT)
    ----------------------------------
    1.  D_TYPE_MAKE_PTR
    2.  D_TYPE_GET_BASE
    3.  D_TYPE_GET_PTR_DEPTH
    4.  D_TYPE_SET_PTR_DEPTH
    5.  D_TYPE_ADD_PTR
    6.  D_TYPE_SUB_PTR
11. ACCESSORS / TESTS
    -----------------
    1.  Field extractors
         1.  D_TYPE_GET_KIND
         2.  D_TYPE_GET_SUB
         3.  D_TYPE_GET_PRIM
         4.  D_TYPE_GET_COMPOUND
    2.  Kind tests
         1.  D_TYPE_IS_PRIMITIVE
         2.  D_TYPE_IS_POINTER
         3.  D_TYPE_IS_ARRAY
         4.  D_TYPE_IS_TYPEDEF
    3.  Flag tests
         1.  D_TYPE_HAS_EXT
         2.  D_TYPE_IS_CUSTOM
         3.  D_TYPE_IS_FRAMEWORK
    4.  Cv-qualifier tests
         1.  D_TYPE_IS_CONST
         2.  D_TYPE_IS_VOLATILE
         3.  D_TYPE_IS_CV
    5.  Compound test — subtype is nonzero and PRIMITIVE flag is clear
         1.  D_TYPE_IS_COMPOUND
    6.  Individual primitive tests
         1.  D_TYPE_IS_VOID
         2.  D_TYPE_IS_BOOL
         3.  D_TYPE_IS_CHAR
         4.  D_TYPE_IS_CHAR_PLAIN
         5.  D_TYPE_IS_SCHAR
         6.  D_TYPE_IS_UCHAR
         7.  D_TYPE_IS_SHORT
         8.  D_TYPE_IS_USHORT
         9.  D_TYPE_IS_INT
         10. D_TYPE_IS_UINT
         11. D_TYPE_IS_LONG
         12. D_TYPE_IS_ULONG
         13. D_TYPE_IS_LLONG
         14. D_TYPE_IS_ULLONG
         15. D_TYPE_IS_FLOAT
         16. D_TYPE_IS_DOUBLE
         17. D_TYPE_IS_LDOUBLE
    7.  Category tests
         1.  D_TYPE_IS_INTEGER
         2.  D_TYPE_IS_FLOATING
         3.  D_TYPE_IS_SIGNED
         4.  D_TYPE_IS_UNSIGNED
         5.  D_TYPE_IS_INTEGRAL
         6.  D_TYPE_IS_ARITHMETIC
    8.  Compound kind tests
         1.  D_TYPE_IS_STRUCT
         2.  D_TYPE_IS_UNION
         3.  D_TYPE_IS_ENUM
         4.  D_TYPE_IS_FUNCTION
         5.  D_TYPE_IS_CUSTOM_KIND
    9.  C standard classification
         1.  D_TYPE_IS_SCALAR
         2.  D_TYPE_IS_AGGREGATE
         3.  D_TYPE_GET_SIZE
12. PREDEFINED D_TYPE_INFO_*
    ------------------------
    1.  Base primitives
         1.  D_TYPE_INFO_VOID
         2.  D_TYPE_INFO_BOOL
         3.  D_TYPE_INFO_CHAR
         4.  D_TYPE_INFO_SCHAR
         5.  D_TYPE_INFO_UCHAR
         6.  D_TYPE_INFO_SHORT
         7.  D_TYPE_INFO_USHORT
         8.  D_TYPE_INFO_INT
         9.  D_TYPE_INFO_UINT
         10. D_TYPE_INFO_LONG
         11. D_TYPE_INFO_ULONG
         12. D_TYPE_INFO_LLONG
         13. D_TYPE_INFO_ULLONG
         14. D_TYPE_INFO_FLOAT
         15. D_TYPE_INFO_DOUBLE
         16. D_TYPE_INFO_LDOUBLE
    2.  CV variants
         1.  D_TYPE_INFO_CONST_CHAR
         2.  D_TYPE_INFO_CONST_STRING
         3.  D_TYPE_INFO_CONST_STRING_ARRAY
    3.  Arrays (base element, EXT flag set)
         1.  D_TYPE_INFO_CHAR_ARRAY
         2.  D_TYPE_INFO_INT_ARRAY
         3.  D_TYPE_INFO_BOOL_ARRAY
    4.  Pointers (depth=1)
         1.  D_TYPE_INFO_VOID_PTR
         2.  D_TYPE_INFO_BOOL_PTR
         3.  D_TYPE_INFO_CHAR_PTR
         4.  D_TYPE_INFO_INT_PTR
    5.  Arrays of pointers
         1.  D_TYPE_INFO_CHAR_PTR_ARRAY
         2.  D_TYPE_INFO_INT_PTR_ARRAY
         3.  D_TYPE_INFO_BOOL_PTR_ARRAY
         4.  D_TYPE_INFO_VOID_PTR_ARRAY
    6.  Fixed-width aliases — map stdint names to the underlying primitive
         1.  D_TYPE_INFO_INT8
         2.  D_TYPE_INFO_INT16
         3.  D_TYPE_INFO_INT32
         4.  D_TYPE_INFO_INT64
         5.  D_TYPE_INFO_UINT8
         6.  D_TYPE_INFO_UINT16
         7.  D_TYPE_INFO_UINT32
         8.  D_TYPE_INFO_UINT64
    7.  Fixed-width arrays
         1.  D_TYPE_INFO_INT8_ARRAY
         2.  D_TYPE_INFO_INT16_ARRAY
         3.  D_TYPE_INFO_INT32_ARRAY
         4.  D_TYPE_INFO_INT64_ARRAY
         5.  D_TYPE_INFO_UINT8_ARRAY
         6.  D_TYPE_INFO_UINT16_ARRAY
         7.  D_TYPE_INFO_UINT32_ARRAY
         8.  D_TYPE_INFO_UINT64_ARRAY
    8.  Fixed-width pointers (depth=1)
         1.  D_TYPE_INFO_INT8_PTR
         2.  D_TYPE_INFO_INT16_PTR
         3.  D_TYPE_INFO_INT32_PTR
         4.  D_TYPE_INFO_INT64_PTR
         5.  D_TYPE_INFO_UINT8_PTR
         6.  D_TYPE_INFO_UINT16_PTR
         7.  D_TYPE_INFO_UINT32_PTR
         8.  D_TYPE_INFO_UINT64_PTR
    9.  Fixed-width pointer arrays
         1.  D_TYPE_INFO_INT8_PTR_ARRAY
         2.  D_TYPE_INFO_INT16_PTR_ARRAY
         3.  D_TYPE_INFO_INT32_PTR_ARRAY
         4.  D_TYPE_INFO_INT64_PTR_ARRAY
         5.  D_TYPE_INFO_UINT8_PTR_ARRAY
         6.  D_TYPE_INFO_UINT16_PTR_ARRAY
         7.  D_TYPE_INFO_UINT32_PTR_ARRAY
         8.  D_TYPE_INFO_UINT64_PTR_ARRAY
    10. String / string array (const char*, const char**)
         1.  D_TYPE_INFO_STRING
         2.  D_TYPE_INFO_STRING_ARRAY
         3.  D_TYPE_INFO_STRING_PTR_ARRAY
13. COMPOSITE TYPE BUILDERS
    -----------------------
    1.  D_TYPE_PTR_TO
    2.  D_TYPE_ARRAY_OF
    3.  D_TYPE_CONST_OF
    4.  D_TYPE_VOLATILE_OF
    5.  D_TYPE_CV_OF
    6.  D_TYPE_CUSTOM_OF
    7.  D_TYPE_FW
    8.  D_TYPE_PTR_ARRAY
    9.  D_TYPE_CONST_PTR
    10. D_TYPE_PTR_CONST
    11. D_TYPE_TYPEDEF_OF
14. USER TYPE ID (BITS 48-63)
    -------------------------
    1.  D_TYPE_HAS_USER_ID
    2.  D_TYPE_GET_USER_ID
    3.  D_TYPE_SET_USER_ID
    4.  D_TYPE_MAKE_USER
    5.  D_TYPE_MAKE_USER_PTR
    6.  D_TYPE_STRIP_USER_ID
15. EXTENDED INFO STRUCTURES
    ------------------------
    1.  dj_type_array_ext
    2.  dj_type_struct_field
    3.  dj_type_struct_ext
    4.  dj_type_func_ext
16. UTILITY / DEBUG
    ---------------
    1.  Macros
         1.  D_TYPE_STRIP_CV
         2.  D_TYPE_STRIP_PTR
         3.  D_TYPE_STRIP_ALL_PTR
         4.  D_TYPE_BASE
         5.  D_TYPE_EQ
         6.  D_TYPE_EQ_BASE
         7.  D_TYPE_COMPAT
         8.  D_TYPE_TO_BASE
         9.  D_TYPE_TO_PTR
         10. D_TYPE_DUMP_BITS
*/

#ifndef DJINTERP_C_META_TYPE_INFO_COMMON_H
#define DJINTERP_C_META_TYPE_INFO_COMMON_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../env/env.h"  // d_env_print_compiler_info
#include "../djinterp.h"    // framework root
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint16_t, uint32_t,
                                                // uint64_t, UINT32_MAX,
                                                // UINT64_MAX, SIZE_MAX


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64

// in C++ `_Bool` is not a keyword; alias it to `bool` so that the
// X-macro table and size lookup compile in both languages.
#if D_ENV_LANG_USING_CPP
    typedef bool _Bool;
#endif


//==============================================================================
// 1.  TYPE DEFINITIONS
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_type_info16
//   type: 16-bit base type descriptor encoding kind, subtype, signedness,
// cv-qualifiers, and control flags.
typedef uint16_t dj_type_info16;

// 1.1.2
// dj_type_info32
//   type: 32-bit descriptor extending the base with a pointer-depth byte
// in bits 16-23.
typedef uint32_t dj_type_info32;

// 1.1.3
// dj_type_info_ex
//   type: 32-bit extended descriptor; bits 24-31 carry C storage-class
// qualifiers (restrict, atomic, static, extern, inline, noreturn).
typedef uint32_t dj_type_info_ex;

// 1.1.4
// dj_type_info64
//   type: 64-bit full descriptor; bits 32-47 carry C++ modifiers
// (references, constexpr, virtual, etc.), bits 48-63 are reserved for
// user payload.
typedef uint64_t dj_type_info64;


//==============================================================================
// 2.  BIT LAYOUT — BASE (BITS 0-15)
//==============================================================================

// 2.1    Macros
//------------------------------------------------------------------------------
// 2.1.1
// D_TYPE_KIND_SHIFT
//   macro: the kind-flag nibble's position (bits 0-3).
#define D_TYPE_KIND_SHIFT        0u

// 2.1.2
// D_TYPE_KIND_BITS
//   macro: the kind-flag nibble's width, in bits.
#define D_TYPE_KIND_BITS         4u

// 2.1.3
// D_TYPE_KIND_MASK
//   macro: the mask that extracts the kind-flag nibble.
#define D_TYPE_KIND_MASK                                                       \
    ((dj_type_info16)((1u << D_TYPE_KIND_BITS) - 1u))

// 2.1.4
// D_TYPE_SUB_SHIFT
//   macro: the subtype nibble's position (bits 4-7). Holds a primitive ID
// (0-15) or compound kind (0-5).
#define D_TYPE_SUB_SHIFT         4u

// 2.1.5
// D_TYPE_SUB_BITS
//   macro: the subtype nibble's width, in bits.
#define D_TYPE_SUB_BITS          4u

// 2.1.6
// D_TYPE_SUB_MASK
//   macro: the mask that extracts the subtype nibble.
#define D_TYPE_SUB_MASK                                                        \
    ( (dj_type_info16)(((1u << D_TYPE_SUB_BITS) - 1u) << D_TYPE_SUB_SHIFT) )

// 2.1.7
// D_TYPE_SIGNED_SHIFT
//   macro: the position of D_TYPE_SIGNED_BIT, bit 8.
#define D_TYPE_SIGNED_SHIFT      8u

// 2.1.8
// D_TYPE_SIGNED_BIT
//   macro: bit 8 - set when a primitive type is signed. Aliases D_TYPE_CTX0
// because bit 8 doubles as the first context bit for non-primitive types.
#define D_TYPE_SIGNED_BIT        ((dj_type_info16)(1u << D_TYPE_SIGNED_SHIFT))

// 2.1.9
// D_TYPE_CTX0_SHIFT
//   macro: the position of D_TYPE_CTX0_BIT, bit 8.
#define D_TYPE_CTX0_SHIFT        8u

// 2.1.10
// D_TYPE_CTX0_BIT
//   macro: context-specific bit 0 (bit 8).
#define D_TYPE_CTX0_BIT          ((dj_type_info16)(1u << D_TYPE_CTX0_SHIFT))

// 2.1.11
// D_TYPE_CTX1_SHIFT
//   macro: the position of D_TYPE_CTX1_BIT, bit 9.
#define D_TYPE_CTX1_SHIFT        9u

// 2.1.12
// D_TYPE_CTX1_BIT
//   macro: context-specific bit 1 (bit 9).
#define D_TYPE_CTX1_BIT          ((dj_type_info16)(1u << D_TYPE_CTX1_SHIFT))

// 2.1.13
// D_TYPE_CTX2_SHIFT
//   macro: the position of D_TYPE_CTX2_BIT, bit 10.
#define D_TYPE_CTX2_SHIFT        10u

// 2.1.14
// D_TYPE_CTX2_BIT
//   macro: context-specific bit 2 (bit 10).
#define D_TYPE_CTX2_BIT          ((dj_type_info16)(1u << D_TYPE_CTX2_SHIFT))

// 2.1.15
// D_TYPE_CTX_MASK
//   macro: 3-bit mask spanning the context-specific field (bits 8-10).
#define D_TYPE_CTX_MASK          ((dj_type_info16)(0x7u << D_TYPE_CTX0_SHIFT))

// 2.1.16
// D_TYPE_CONST_SHIFT
//   macro: the position of D_TYPE_CONST_BIT, bit 11.
#define D_TYPE_CONST_SHIFT       11u

// 2.1.17
// D_TYPE_CONST_BIT
//   macro: bit 11 - const qualifier.
#define D_TYPE_CONST_BIT         ((dj_type_info16)(1u << D_TYPE_CONST_SHIFT))

// 2.1.18
// D_TYPE_VOLATILE_SHIFT
//   macro: the position of D_TYPE_VOLATILE_BIT, bit 12.
#define D_TYPE_VOLATILE_SHIFT    12u

// 2.1.19
// D_TYPE_VOLATILE_BIT
//   macro: bit 12 - volatile qualifier.
#define D_TYPE_VOLATILE_BIT      ((dj_type_info16)(1u << D_TYPE_VOLATILE_SHIFT))

// 2.1.20
// D_TYPE_RSV_SHIFT
//   macro: the position of D_TYPE_RSV_BIT, bit 13.
#define D_TYPE_RSV_SHIFT         13u

// 2.1.21
// D_TYPE_RSV_BIT
//   macro: bit 13 - reserved for future use.
#define D_TYPE_RSV_BIT           ((dj_type_info16)(1u << D_TYPE_RSV_SHIFT))

// 2.1.22
// D_TYPE_EXT_SHIFT
//   macro: the position of D_TYPE_EXT_BIT, bit 14.
#define D_TYPE_EXT_SHIFT         14u

// 2.1.23
// D_TYPE_EXT_BIT
//   macro: bit 14 - signals that extended info follows.
#define D_TYPE_EXT_BIT           ((dj_type_info16)(1u << D_TYPE_EXT_SHIFT))

// 2.1.24
// D_TYPE_CUSTOM_SHIFT
//   macro: the position of D_TYPE_CUSTOM_BIT, bit 15.
#define D_TYPE_CUSTOM_SHIFT      15u

// 2.1.25
// D_TYPE_CUSTOM_BIT
//   macro: bit 15 - marks a custom or framework-defined type.
#define D_TYPE_CUSTOM_BIT        ((dj_type_info16)(1u << D_TYPE_CUSTOM_SHIFT))


//==============================================================================
// 3.  BIT LAYOUT — POINTER DEPTH (BITS 16-23)
//==============================================================================

// 3.1
// D_TYPE_PTR_DEPTH_SHIFT
//   macro: the pointer-depth byte inside a 32-bit or 64-bit descriptor's
// position.
#define D_TYPE_PTR_DEPTH_SHIFT   16u

// 3.2
// D_TYPE_PTR_DEPTH_BITS
//   macro: the pointer-depth byte inside a 32-bit or 64-bit descriptor's width,
// in bits.
#define D_TYPE_PTR_DEPTH_BITS    8u

// 3.3
// D_TYPE_PTR_DEPTH_MASK_U64
//   macro: 64-bit mask isolating the pointer-depth byte so the same mask
// works on both dj_type_info32 and dj_type_info64.
#define D_TYPE_PTR_DEPTH_MASK_U64 ((uint64_t)0xFFu << D_TYPE_PTR_DEPTH_SHIFT)

// 3.4
// D_TYPE_PTR_DEPTH_MAX
//   constant: maximum encodable pointer depth (8-bit field).
#define D_TYPE_PTR_DEPTH_MAX     255u


//==============================================================================
// 4.  BIT LAYOUT — USER TYPE ID (BITS 48-63)
//==============================================================================

// 4.1
// D_TYPE_USER_ID_SHIFT
//   macro: the user type ID field inside a dj_type_info64's position. Only
// meaningful when the CUSTOM bit (15) is set.
#define D_TYPE_USER_ID_SHIFT     48u

// 4.2
// D_TYPE_USER_ID_BITS
//   macro: the user type ID field inside a dj_type_info64's width, in bits.
#define D_TYPE_USER_ID_BITS      16u

// 4.3
// D_TYPE_USER_ID_MASK
//   macro: 64-bit mask isolating the user type ID field (bits 48-63).
#define D_TYPE_USER_ID_MASK      ((uint64_t)0xFFFFull << D_TYPE_USER_ID_SHIFT)

// 4.4
// D_TYPE_USER_ID_MAX
//   constant: maximum encodable user type ID (16-bit field).
#define D_TYPE_USER_ID_MAX       65535u


//==============================================================================
// 5.  X-MACRO TABLES
//==============================================================================

// 5.1
// D_TYPE_KIND_X
//   x-macro: kind flags.  Each entry is X(name, bit_index); the corresponding
// bit value is (1 << bit_index), stored in the low nibble. Flags are combinable
// (e.g. POINTER | ARRAY).
#define D_TYPE_KIND_X(X)                                                       \
    X(PRIMITIVE,  0)                                                           \
    X(POINTER,    1)                                                           \
    X(ARRAY,      2)                                                           \
    X(TYPEDEF,    3)

// 5.2
// D_TYPE_PRIMITIVE_X
//   x-macro: primitive types.  Each entry is X(name, id, c_type, sizeof_expr,
// is_signed).  IDs 0-15 fit the 4-bit subtype field.
#define D_TYPE_PRIMITIVE_X(X)                                                  \
    X(VOID,     0,  void,               0,                   0)                \
    X(BOOL,     1,  _Bool,              sizeof(_Bool),       0)                \
    X(CHAR,     2,  char,               sizeof(char),        0)                \
    X(SCHAR,    3,  signed char,        sizeof(signed char), 1)                \
    X(UCHAR,    4,  unsigned char,      sizeof(unsigned char),0)               \
    X(SHORT,    5,  short,              sizeof(short),       1)                \
    X(USHORT,   6,  unsigned short,     sizeof(unsigned short),0)              \
    X(INT,      7,  int,                sizeof(int),         1)                \
    X(UINT,     8,  unsigned int,       sizeof(unsigned int),0)                \
    X(LONG,     9,  long,               sizeof(long),        1)                \
    X(ULONG,   10,  unsigned long,      sizeof(unsigned long),0)               \
    X(LLONG,   11,  long long,          sizeof(long long),   1)                \
    X(ULLONG,  12,  unsigned long long, sizeof(unsigned long long),0)          \
    X(FLOAT,   13,  float,              sizeof(float),       1)                \
    X(DOUBLE,  14,  double,             sizeof(double),      1)                \
    X(LDOUBLE, 15,  long double,        sizeof(long double), 1)

// 5.3
// D_TYPE_COMPOUND_X
//   x-macro: compound subtype IDs (used when the PRIMITIVE flag is NOT set).
// Each entry is X(name, id).
#define D_TYPE_COMPOUND_X(X)                                                   \
    X(NONE,      0)                                                            \
    X(STRUCT,    1)                                                            \
    X(UNION,     2)                                                            \
    X(ENUM,      3)                                                            \
    X(FUNCTION,  4)                                                            \
    X(CUSTOM,    5)


//==============================================================================
// 6.  CONSTANTS (NO ENUMS)
//==============================================================================

// 6.1    Kind bit values (bits 0-3) — each is a single-bit flag
//------------------------------------------------------------------------------
// 6.1.1
// D_TYPE_PRIMITIVE
//   constant: the kind bit set when a type is a primitive.
#define D_TYPE_PRIMITIVE   ((dj_type_info16)(1u << 0))

// 6.1.2
// D_TYPE_POINTER
//   constant: the kind bit set when a type is a pointer.
#define D_TYPE_POINTER     ((dj_type_info16)(1u << 1))

// 6.1.3
// D_TYPE_ARRAY
//   constant: the kind bit set when a type is an array.
#define D_TYPE_ARRAY       ((dj_type_info16)(1u << 2))

// 6.1.4
// D_TYPE_TYPEDEF
//   constant: the kind bit set when a type is a typedef.
#define D_TYPE_TYPEDEF     ((dj_type_info16)(1u << 3))

// 6.1.5
// D_TYPE_KIND_MASK_
//   macro: D_TYPE_KIND_MASK by the name the kind tests use.
#define D_TYPE_KIND_MASK_  D_TYPE_KIND_MASK

// 6.1.6
// D_TYPE_PRIM_VOID
//   constant: the primitive ID of void; the primitives' IDs run 0-15.
#define D_TYPE_PRIM_VOID     0u

// 6.1.7
// D_TYPE_PRIM_BOOL
//   constant: the primitive ID of bool.
#define D_TYPE_PRIM_BOOL     1u

// 6.1.8
// D_TYPE_PRIM_CHAR
//   constant: the primitive ID of char.
#define D_TYPE_PRIM_CHAR     2u

// 6.1.9
// D_TYPE_PRIM_SCHAR
//   constant: the primitive ID of signed char.
#define D_TYPE_PRIM_SCHAR    3u

// 6.1.10
// D_TYPE_PRIM_UCHAR
//   constant: the primitive ID of unsigned char.
#define D_TYPE_PRIM_UCHAR    4u

// 6.1.11
// D_TYPE_PRIM_SHORT
//   constant: the primitive ID of short.
#define D_TYPE_PRIM_SHORT    5u

// 6.1.12
// D_TYPE_PRIM_USHORT
//   constant: the primitive ID of unsigned short.
#define D_TYPE_PRIM_USHORT   6u

// 6.1.13
// D_TYPE_PRIM_INT
//   constant: the primitive ID of int.
#define D_TYPE_PRIM_INT      7u

// 6.1.14
// D_TYPE_PRIM_UINT
//   constant: the primitive ID of unsigned int.
#define D_TYPE_PRIM_UINT     8u

// 6.1.15
// D_TYPE_PRIM_LONG
//   constant: the primitive ID of long.
#define D_TYPE_PRIM_LONG     9u

// 6.1.16
// D_TYPE_PRIM_ULONG
//   constant: the primitive ID of unsigned long.
#define D_TYPE_PRIM_ULONG    10u

// 6.1.17
// D_TYPE_PRIM_LLONG
//   constant: the primitive ID of long long.
#define D_TYPE_PRIM_LLONG    11u

// 6.1.18
// D_TYPE_PRIM_ULLONG
//   constant: the primitive ID of unsigned long long.
#define D_TYPE_PRIM_ULLONG   12u

// 6.1.19
// D_TYPE_PRIM_FLOAT
//   constant: the primitive ID of float.
#define D_TYPE_PRIM_FLOAT    13u

// 6.1.20
// D_TYPE_PRIM_DOUBLE
//   constant: the primitive ID of double.
#define D_TYPE_PRIM_DOUBLE   14u

// 6.1.21
// D_TYPE_PRIM_LDOUBLE
//   constant: the primitive ID of long double.
#define D_TYPE_PRIM_LDOUBLE  15u

// 6.1.22
// D_TYPE_PRIM_COUNT
//   constant: total number of primitive type IDs.
#define D_TYPE_PRIM_COUNT    16u

// 6.2    Compound IDs — stored in the subtype nibble when PRIMITIVE is clear
//------------------------------------------------------------------------------
// 6.2.1
// D_TYPE_NONE
//   constant: the compound ID of no compound type.
#define D_TYPE_NONE          0u

// 6.2.2
// D_TYPE_STRUCT
//   constant: the compound ID of a struct.
#define D_TYPE_STRUCT        1u

// 6.2.3
// D_TYPE_UNION
//   constant: the compound ID of a union.
#define D_TYPE_UNION         2u

// 6.2.4
// D_TYPE_ENUM
//   constant: the compound ID of an enum.
#define D_TYPE_ENUM          3u

// 6.2.5
// D_TYPE_FUNCTION
//   constant: the compound ID of a function.
#define D_TYPE_FUNCTION      4u

// 6.2.6
// D_TYPE_CUSTOM
//   constant: the compound ID of a custom type.
#define D_TYPE_CUSTOM        5u


//==============================================================================
// 7.  PRIMITIVE SIZE / SIGNED TABLES
//==============================================================================

// 7.1
// dj_internal_type_prim_sizes
//   constant: byte sizes indexed by primitive ID. LLONG and ULLONG are 0, as
// VOID is, where `long long` does not exist (ISO strict C++98); their IDs stay
// reserved, so every other entry keeps its index.
D_LONG_LONG_DIAG_PUSH
static const uint8_t dj_internal_type_prim_sizes[D_TYPE_PRIM_COUNT] =
{
    0,                          // VOID
    sizeof(_Bool),              // BOOL
    sizeof(char),               // CHAR
    sizeof(signed char),        // SCHAR
    sizeof(unsigned char),      // UCHAR
    sizeof(short),              // SHORT
    sizeof(unsigned short),     // USHORT
    sizeof(int),                // INT
    sizeof(unsigned int),       // UINT
    sizeof(long),               // LONG
    sizeof(unsigned long),      // ULONG
#if D_ENV_HAS_LONG_LONG
    sizeof(long long),          // LLONG
    sizeof(unsigned long long), // ULLONG
#else
    0,                          // LLONG: no `long long` in this build
    0,                          // ULLONG
#endif  // D_ENV_HAS_LONG_LONG
    sizeof(float),              // FLOAT
    sizeof(double),             // DOUBLE
    sizeof(long double)         // LDOUBLE
};
D_LONG_LONG_DIAG_POP

// 7.2
// D_TYPE_PRIM_SIGNED_MASK
//   macro: bitmask with one bit per primitive ID; bit N is set when
// primitive N is signed.
#define D_TYPE_PRIM_SIGNED_MASK                                                \
    ( (uint16_t)                                                               \
      (                                                                        \
         (1u << D_TYPE_PRIM_SCHAR)   |                                         \
         (1u << D_TYPE_PRIM_SHORT)   |                                         \
         (1u << D_TYPE_PRIM_INT)     |                                         \
         (1u << D_TYPE_PRIM_LONG)    |                                         \
         (1u << D_TYPE_PRIM_LLONG)   |                                         \
         (1u << D_TYPE_PRIM_FLOAT)   |                                         \
         (1u << D_TYPE_PRIM_DOUBLE)  |                                         \
         (1u << D_TYPE_PRIM_LDOUBLE)                                           \
    ) )


//==============================================================================
// 8.  BUILDER MACROS
//==============================================================================

// 8.1
// D_TYPE_MAKE
//   macro: build a raw dj_type_info16 from a kind flag set and a 4-bit
// subtype value.
#define D_TYPE_MAKE(kind, subtype)                                             \
    ((dj_type_info16)(                                                         \
        ((dj_type_info16)((kind) & D_TYPE_KIND_MASK)) |                        \
        ((dj_type_info16)(((subtype) & 0x0Fu) << D_TYPE_SUB_SHIFT))            \
    ))

// 8.2
// D_TYPE_MAKE_PRIM
//   macro: build a dj_type_info16 for a primitive, automatically setting
// the PRIMITIVE kind flag, the subtype nibble, and the signed bit from
// D_TYPE_PRIM_SIGNED_MASK.
#define D_TYPE_MAKE_PRIM(prim_id)                                              \
    ( (dj_type_info16)(                                                        \
        D_TYPE_PRIMITIVE |                                                     \
        (((prim_id) & 0x0Fu) << D_TYPE_SUB_SHIFT) |                            \
        (((D_TYPE_PRIM_SIGNED_MASK >> (prim_id)) & 1u) << D_TYPE_SIGNED_SHIFT) \
    ) )

// 8.3
// D_TYPE_MAKE_COMPOUND
//   macro: build a dj_type_info16 for a compound type; PRIMITIVE flag is
// NOT set.
#define D_TYPE_MAKE_COMPOUND(compound_kind)                                    \
    ((dj_type_info16)(((compound_kind) & 0x0Fu) << D_TYPE_SUB_SHIFT))

// 8.4
// D_TYPE_VOID_
//   macro: the type info of void, made by D_TYPE_MAKE_PRIM; one such
// builder for each primitive follows.
#define D_TYPE_VOID_()      D_TYPE_MAKE_PRIM(D_TYPE_PRIM_VOID)

// 8.5
// D_TYPE_BOOL_
//   macro: the type info of bool, made by D_TYPE_MAKE_PRIM.
#define D_TYPE_BOOL_()      D_TYPE_MAKE_PRIM(D_TYPE_PRIM_BOOL)

// 8.6
// D_TYPE_CHAR_
//   macro: the type info of char, made by D_TYPE_MAKE_PRIM.
#define D_TYPE_CHAR_()      D_TYPE_MAKE_PRIM(D_TYPE_PRIM_CHAR)

// 8.7
// D_TYPE_SCHAR_
//   macro: the type info of signed char, made by D_TYPE_MAKE_PRIM.
#define D_TYPE_SCHAR_()     D_TYPE_MAKE_PRIM(D_TYPE_PRIM_SCHAR)

// 8.8
// D_TYPE_UCHAR_
//   macro: the type info of unsigned char, made by D_TYPE_MAKE_PRIM.
#define D_TYPE_UCHAR_()     D_TYPE_MAKE_PRIM(D_TYPE_PRIM_UCHAR)

// 8.9
// D_TYPE_SHORT_
//   macro: the type info of short, made by D_TYPE_MAKE_PRIM.
#define D_TYPE_SHORT_()     D_TYPE_MAKE_PRIM(D_TYPE_PRIM_SHORT)

// 8.10
// D_TYPE_USHORT_
//   macro: the type info of unsigned short, made by D_TYPE_MAKE_PRIM.
#define D_TYPE_USHORT_()    D_TYPE_MAKE_PRIM(D_TYPE_PRIM_USHORT)

// 8.11
// D_TYPE_INT_
//   macro: the type info of int, made by D_TYPE_MAKE_PRIM.
#define D_TYPE_INT_()       D_TYPE_MAKE_PRIM(D_TYPE_PRIM_INT)

// 8.12
// D_TYPE_UINT_
//   macro: the type info of unsigned int, made by D_TYPE_MAKE_PRIM.
#define D_TYPE_UINT_()      D_TYPE_MAKE_PRIM(D_TYPE_PRIM_UINT)

// 8.13
// D_TYPE_LONG_
//   macro: the type info of long, made by D_TYPE_MAKE_PRIM.
#define D_TYPE_LONG_()      D_TYPE_MAKE_PRIM(D_TYPE_PRIM_LONG)

// 8.14
// D_TYPE_ULONG_
//   macro: the type info of unsigned long, made by D_TYPE_MAKE_PRIM.
#define D_TYPE_ULONG_()     D_TYPE_MAKE_PRIM(D_TYPE_PRIM_ULONG)

// 8.15
// D_TYPE_LLONG_
//   macro: the type info of long long, made by D_TYPE_MAKE_PRIM.
#define D_TYPE_LLONG_()     D_TYPE_MAKE_PRIM(D_TYPE_PRIM_LLONG)

// 8.16
// D_TYPE_ULLONG_
//   macro: the type info of unsigned long long, made by D_TYPE_MAKE_PRIM.
#define D_TYPE_ULLONG_()    D_TYPE_MAKE_PRIM(D_TYPE_PRIM_ULLONG)

// 8.17
// D_TYPE_FLOAT_
//   macro: the type info of float, made by D_TYPE_MAKE_PRIM.
#define D_TYPE_FLOAT_()     D_TYPE_MAKE_PRIM(D_TYPE_PRIM_FLOAT)

// 8.18
// D_TYPE_DOUBLE_
//   macro: the type info of double, made by D_TYPE_MAKE_PRIM.
#define D_TYPE_DOUBLE_()    D_TYPE_MAKE_PRIM(D_TYPE_PRIM_DOUBLE)

// 8.19
// D_TYPE_LDOUBLE_
//   macro: the type info of long double, made by D_TYPE_MAKE_PRIM.
#define D_TYPE_LDOUBLE_()   D_TYPE_MAKE_PRIM(D_TYPE_PRIM_LDOUBLE)

// 8.20
// D_TYPE_STRUCT_
//   macro: the type info of a struct, made by D_TYPE_MAKE_COMPOUND; one such
// builder for each compound kind follows.
#define D_TYPE_STRUCT_()    D_TYPE_MAKE_COMPOUND(D_TYPE_STRUCT)

// 8.21
// D_TYPE_UNION_
//   macro: the type info of a union, made by D_TYPE_MAKE_COMPOUND.
#define D_TYPE_UNION_()     D_TYPE_MAKE_COMPOUND(D_TYPE_UNION)

// 8.22
// D_TYPE_ENUM_
//   macro: the type info of an enum, made by D_TYPE_MAKE_COMPOUND.
#define D_TYPE_ENUM_()      D_TYPE_MAKE_COMPOUND(D_TYPE_ENUM)

// 8.23
// D_TYPE_FUNCTION_
//   macro: the type info of a function, made by D_TYPE_MAKE_COMPOUND.
#define D_TYPE_FUNCTION_()  D_TYPE_MAKE_COMPOUND(D_TYPE_FUNCTION)

// 8.24
// D_TYPE_CUSTOM_
//   macro: the type info of a custom type, made by D_TYPE_MAKE_COMPOUND.
#define D_TYPE_CUSTOM_()    D_TYPE_MAKE_COMPOUND(D_TYPE_CUSTOM)


//==============================================================================
// 9.  MODIFIER MACROS — BASE (16-BIT)
//==============================================================================

// 9.1
// D_TYPE_SET_ARRAY
//   macro: info16 with its array kind bit set.
#define D_TYPE_SET_ARRAY(info16)                                               \
    ((dj_type_info16)((info16) | D_TYPE_ARRAY))

// 9.2
// D_TYPE_SET_TYPEDEF
//   macro: info16 with its typedef kind bit set.
#define D_TYPE_SET_TYPEDEF(info16)                                             \
    ((dj_type_info16)((info16) | D_TYPE_TYPEDEF))

// 9.3
// D_TYPE_SET_EXT
//   macro: info16 with its EXT bit set.
#define D_TYPE_SET_EXT(info16)                                                 \
    ((dj_type_info16)((info16) | D_TYPE_EXT_BIT))

// 9.4
// D_TYPE_SET_CUSTOM
//   macro: info16 with its custom bit set.
#define D_TYPE_SET_CUSTOM(info16)                                              \
    ((dj_type_info16)((info16) | D_TYPE_CUSTOM_BIT))

// 9.5
// D_TYPE_SET_FRAMEWORK
//   macro: D_TYPE_SET_CUSTOM by its other name: the framework bit is the custom
// bit.
#define D_TYPE_SET_FRAMEWORK(info16)    D_TYPE_SET_CUSTOM(info16)

// 9.6
// D_TYPE_SET_CONST
//   macro: info16 with its const bit set.
#define D_TYPE_SET_CONST(info16)                                               \
    ((dj_type_info16)((info16) | D_TYPE_CONST_BIT))

// 9.7
// D_TYPE_SET_VOLATILE
//   macro: info16 with its volatile bit set.
#define D_TYPE_SET_VOLATILE(info16)                                            \
    ((dj_type_info16)((info16) | D_TYPE_VOLATILE_BIT))


//==============================================================================
// 10. MODIFIER MACROS — POINTER (32-BIT)
//==============================================================================

// 10.1
// D_TYPE_MAKE_PTR
//   macro: combine a 16-bit base descriptor with a pointer depth (1-255)
// into a dj_type_info32, setting the POINTER kind flag.
#define D_TYPE_MAKE_PTR(base16, depth)                                         \
    ((dj_type_info32)(                                                         \
        ((uint32_t)((base16) & 0xFFFFu)) |                                     \
        (uint32_t)D_TYPE_POINTER |                                             \
        (((uint32_t)((depth) & 0xFFu)) << D_TYPE_PTR_DEPTH_SHIFT)              \
    ))

// 10.2
// D_TYPE_GET_BASE
//   macro: extract the low 16 bits (the base descriptor) from any wider
// descriptor.
#define D_TYPE_GET_BASE(info)                                                  \
    ((dj_type_info16)((info) & 0xFFFFu))

// 10.3
// D_TYPE_GET_PTR_DEPTH
//   macro: return the pointer depth.  Yields 0 when the POINTER flag is
// clear; yields at least 1 when POINTER is set (treats a zero depth byte
// as depth 1 for backward compatibility).
#define D_TYPE_GET_PTR_DEPTH(info)                                             \
    ( (( (info) & D_TYPE_POINTER ) == 0)                                       \
        ? 0u                                                                   \
        : ( (unsigned)(((uint64_t)(info) & D_TYPE_PTR_DEPTH_MASK_U64) >>       \
                       D_TYPE_PTR_DEPTH_SHIFT)                                 \
            ? (unsigned)(((uint64_t)(info) & D_TYPE_PTR_DEPTH_MASK_U64) >>     \
                         D_TYPE_PTR_DEPTH_SHIFT)                               \
            : 1u ) )

// 10.4
// D_TYPE_SET_PTR_DEPTH
//   macro: replace the pointer depth of an existing descriptor.  A depth
// of 0 clears the POINTER flag entirely.
#define D_TYPE_SET_PTR_DEPTH(info, depth)                                      \
    ( ((depth) == 0u)                                                          \
        ? (dj_type_info32)(D_TYPE_GET_BASE(info) &                             \
                           (dj_type_info16)~D_TYPE_POINTER)                    \
        : D_TYPE_MAKE_PTR(D_TYPE_GET_BASE(info), (depth)) )

// 10.5
// D_TYPE_ADD_PTR
//   macro: increment the pointer depth by one, clamping at
// D_TYPE_PTR_DEPTH_MAX.  If the descriptor is not yet a pointer, sets
// depth to 1.
#define D_TYPE_ADD_PTR(info)                                                   \
    ( D_TYPE_IS_POINTER(info)                                                  \
        ? D_TYPE_SET_PTR_DEPTH((info),                                         \
              (D_TYPE_GET_PTR_DEPTH(info) >= D_TYPE_PTR_DEPTH_MAX              \
                  ? D_TYPE_PTR_DEPTH_MAX                                       \
                  : (D_TYPE_GET_PTR_DEPTH(info) + 1u)))                        \
        : D_TYPE_MAKE_PTR(D_TYPE_GET_BASE(info), 1u) )

// 10.6
// D_TYPE_SUB_PTR
//   macro: decrement the pointer depth by one.  When depth reaches zero
// the POINTER flag is cleared.
#define D_TYPE_SUB_PTR(info)                                                   \
    ( (D_TYPE_GET_PTR_DEPTH(info) > 1u)                                        \
        ? D_TYPE_SET_PTR_DEPTH((info), (D_TYPE_GET_PTR_DEPTH(info) - 1u))      \
        : (dj_type_info16)(D_TYPE_GET_BASE(info) &                             \
                           (dj_type_info16)~D_TYPE_POINTER) )


//==============================================================================
// 11. ACCESSORS / TESTS
//==============================================================================

// 11.1   Field extractors
//------------------------------------------------------------------------------
// 11.1.1
// D_TYPE_GET_KIND
//   macro: info's kind bits (bits 0-3).
#define D_TYPE_GET_KIND(info)                                                  \
    ((dj_type_info16)((info) & D_TYPE_KIND_MASK))

// 11.1.2
// D_TYPE_GET_SUB
//   macro: info's subtype nibble (bits 4-7), shifted down.
#define D_TYPE_GET_SUB(info)                                                   \
    ((unsigned)(((info) & D_TYPE_SUB_MASK) >> D_TYPE_SUB_SHIFT))

// 11.1.3
// D_TYPE_GET_PRIM
//   macro: info's primitive ID: its subtype, read as one.
#define D_TYPE_GET_PRIM(info)       D_TYPE_GET_SUB(info)

// 11.1.4
// D_TYPE_GET_COMPOUND
//   macro: info's compound ID: its subtype, read as one.
#define D_TYPE_GET_COMPOUND(info)   D_TYPE_GET_SUB(info)

// 11.2   Kind tests
//------------------------------------------------------------------------------
// 11.2.1
// D_TYPE_IS_PRIMITIVE
//   macro: whether info's primitive kind bit is set.
#define D_TYPE_IS_PRIMITIVE(info)   (((info) & D_TYPE_PRIMITIVE) != 0)

// 11.2.2
// D_TYPE_IS_POINTER
//   macro: whether info's pointer kind bit is set.
#define D_TYPE_IS_POINTER(info)     (((info) & D_TYPE_POINTER) != 0)

// 11.2.3
// D_TYPE_IS_ARRAY
//   macro: whether info's array kind bit is set.
#define D_TYPE_IS_ARRAY(info)       (((info) & D_TYPE_ARRAY) != 0)

// 11.2.4
// D_TYPE_IS_TYPEDEF
//   macro: whether info's typedef kind bit is set.
#define D_TYPE_IS_TYPEDEF(info)     (((info) & D_TYPE_TYPEDEF) != 0)

// 11.3   Flag tests
//------------------------------------------------------------------------------
// 11.3.1
// D_TYPE_HAS_EXT
//   macro: whether info's EXT bit is set.
#define D_TYPE_HAS_EXT(info)        (((info) & D_TYPE_EXT_BIT) != 0)

// 11.3.2
// D_TYPE_IS_CUSTOM
//   macro: whether info's custom bit is set.
#define D_TYPE_IS_CUSTOM(info)      (((info) & D_TYPE_CUSTOM_BIT) != 0)

// 11.3.3
// D_TYPE_IS_FRAMEWORK
//   macro: D_TYPE_IS_CUSTOM by its other name: the framework bit is the custom
// bit.
#define D_TYPE_IS_FRAMEWORK(info)   D_TYPE_IS_CUSTOM(info)

// 11.4   Cv-qualifier tests
//------------------------------------------------------------------------------
// 11.4.1
// D_TYPE_IS_CONST
//   macro: whether info is const-qualified.
#define D_TYPE_IS_CONST(info)       (((info) & D_TYPE_CONST_BIT) != 0)

// 11.4.2
// D_TYPE_IS_VOLATILE
//   macro: whether info is volatile-qualified.
#define D_TYPE_IS_VOLATILE(info)    (((info) & D_TYPE_VOLATILE_BIT) != 0)

// 11.4.3
// D_TYPE_IS_CV
//   macro: whether info is const- or volatile-qualified, or both.
#define D_TYPE_IS_CV(info)                                                     \
    (((info) & (D_TYPE_CONST_BIT | D_TYPE_VOLATILE_BIT)) != 0)

// 11.5   Compound test — subtype is nonzero and PRIMITIVE flag is clear
//------------------------------------------------------------------------------
// 11.5.1
// D_TYPE_IS_COMPOUND
//   macro: whether info is a compound type: not a primitive, and its subtype
// not D_TYPE_NONE.
#define D_TYPE_IS_COMPOUND(info)                                               \
    (!D_TYPE_IS_PRIMITIVE(info) && (D_TYPE_GET_SUB(info) != D_TYPE_NONE))

// 11.6   Individual primitive tests
//------------------------------------------------------------------------------
// 11.6.1
// D_TYPE_IS_VOID
//   macro: whether info is void.
#define D_TYPE_IS_VOID(info)                                                   \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) == D_TYPE_PRIM_VOID)

// 11.6.2
// D_TYPE_IS_BOOL
//   macro: whether info is bool.
#define D_TYPE_IS_BOOL(info)                                                   \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) == D_TYPE_PRIM_BOOL)

// 11.6.3
// D_TYPE_IS_CHAR
//   macro: whether info is one of the three char types.
#define D_TYPE_IS_CHAR(info)                                                   \
    (D_TYPE_IS_PRIMITIVE(info) &&                                              \
     (D_TYPE_GET_PRIM(info) >= D_TYPE_PRIM_CHAR &&                             \
      D_TYPE_GET_PRIM(info) <= D_TYPE_PRIM_UCHAR))

// 11.6.4
// D_TYPE_IS_CHAR_PLAIN
//   macro: whether info is plain char.
#define D_TYPE_IS_CHAR_PLAIN(info)                                             \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) == D_TYPE_PRIM_CHAR)

// 11.6.5
// D_TYPE_IS_SCHAR
//   macro: whether info is signed char.
#define D_TYPE_IS_SCHAR(info)                                                  \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) == D_TYPE_PRIM_SCHAR)

// 11.6.6
// D_TYPE_IS_UCHAR
//   macro: whether info is unsigned char.
#define D_TYPE_IS_UCHAR(info)                                                  \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) == D_TYPE_PRIM_UCHAR)

// 11.6.7
// D_TYPE_IS_SHORT
//   macro: whether info is short.
#define D_TYPE_IS_SHORT(info)                                                  \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) == D_TYPE_PRIM_SHORT)

// 11.6.8
// D_TYPE_IS_USHORT
//   macro: whether info is unsigned short.
#define D_TYPE_IS_USHORT(info)                                                 \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) == D_TYPE_PRIM_USHORT)

// 11.6.9
// D_TYPE_IS_INT
//   macro: whether info is int.
#define D_TYPE_IS_INT(info)                                                    \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) == D_TYPE_PRIM_INT)

// 11.6.10
// D_TYPE_IS_UINT
//   macro: whether info is unsigned int.
#define D_TYPE_IS_UINT(info)                                                   \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) == D_TYPE_PRIM_UINT)

// 11.6.11
// D_TYPE_IS_LONG
//   macro: whether info is long.
#define D_TYPE_IS_LONG(info)                                                   \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) == D_TYPE_PRIM_LONG)

// 11.6.12
// D_TYPE_IS_ULONG
//   macro: whether info is unsigned long.
#define D_TYPE_IS_ULONG(info)                                                  \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) == D_TYPE_PRIM_ULONG)

// 11.6.13
// D_TYPE_IS_LLONG
//   macro: whether info is long long.
#define D_TYPE_IS_LLONG(info)                                                  \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) == D_TYPE_PRIM_LLONG)

// 11.6.14
// D_TYPE_IS_ULLONG
//   macro: whether info is unsigned long long.
#define D_TYPE_IS_ULLONG(info)                                                 \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) == D_TYPE_PRIM_ULLONG)

// 11.6.15
// D_TYPE_IS_FLOAT
//   macro: whether info is float.
#define D_TYPE_IS_FLOAT(info)                                                  \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) == D_TYPE_PRIM_FLOAT)

// 11.6.16
// D_TYPE_IS_DOUBLE
//   macro: whether info is double.
#define D_TYPE_IS_DOUBLE(info)                                                 \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) == D_TYPE_PRIM_DOUBLE)

// 11.6.17
// D_TYPE_IS_LDOUBLE
//   macro: whether info is long double.
#define D_TYPE_IS_LDOUBLE(info)                                                \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) == D_TYPE_PRIM_LDOUBLE)

// 11.7   Category tests
//------------------------------------------------------------------------------
// 11.7.1
// D_TYPE_IS_INTEGER
//   macro: whether info is an integer type, signed char through unsigned long
// long; plain char and bool are not.
#define D_TYPE_IS_INTEGER(info)                                                \
    (D_TYPE_IS_PRIMITIVE(info)                   &&                            \
     D_TYPE_GET_PRIM(info) >= D_TYPE_PRIM_SCHAR  &&                            \
     D_TYPE_GET_PRIM(info) <= D_TYPE_PRIM_ULLONG)

// 11.7.2
// D_TYPE_IS_FLOATING
//   macro: whether info is float, double or long double.
#define D_TYPE_IS_FLOATING(info)                                               \
    (D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_PRIM(info) >= D_TYPE_PRIM_FLOAT)

// 11.7.3
// D_TYPE_IS_SIGNED
//   macro: whether info is a primitive with its signed bit set.
#define D_TYPE_IS_SIGNED(info)                                                 \
    (D_TYPE_IS_PRIMITIVE(info) && (((info) & D_TYPE_SIGNED_BIT) != 0))

// 11.7.4
// D_TYPE_IS_UNSIGNED
//   macro: whether info is a primitive with its signed bit clear.
#define D_TYPE_IS_UNSIGNED(info)                                               \
    (D_TYPE_IS_PRIMITIVE(info) && (((info) & D_TYPE_SIGNED_BIT) == 0))

// 11.7.5
// D_TYPE_IS_INTEGRAL
//   macro: whether info is bool, a char type or an integer type.
#define D_TYPE_IS_INTEGRAL(info)                                               \
    (D_TYPE_IS_BOOL(info) || D_TYPE_IS_CHAR(info) || D_TYPE_IS_INTEGER(info))

// 11.7.6
// D_TYPE_IS_ARITHMETIC
//   macro: whether info is integral or floating.
#define D_TYPE_IS_ARITHMETIC(info)                                             \
    (D_TYPE_IS_INTEGRAL(info) || D_TYPE_IS_FLOATING(info))

// 11.8   Compound kind tests
//------------------------------------------------------------------------------
// 11.8.1
// D_TYPE_IS_STRUCT
//   macro: whether info is a struct.
#define D_TYPE_IS_STRUCT(info)                                                 \
    (!D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_COMPOUND(info) == D_TYPE_STRUCT)

// 11.8.2
// D_TYPE_IS_UNION
//   macro: whether info is a union.
#define D_TYPE_IS_UNION(info)                                                  \
    (!D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_COMPOUND(info) == D_TYPE_UNION)

// 11.8.3
// D_TYPE_IS_ENUM
//   macro: whether info is an enum.
#define D_TYPE_IS_ENUM(info)                                                   \
    (!D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_COMPOUND(info) == D_TYPE_ENUM)

// 11.8.4
// D_TYPE_IS_FUNCTION
//   macro: whether info is a function.
#define D_TYPE_IS_FUNCTION(info)                                               \
    (!D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_COMPOUND(info) == D_TYPE_FUNCTION)

// 11.8.5
// D_TYPE_IS_CUSTOM_KIND
//   macro: whether info is a custom compound type.
#define D_TYPE_IS_CUSTOM_KIND(info)                                            \
    (!D_TYPE_IS_PRIMITIVE(info) && D_TYPE_GET_COMPOUND(info) == D_TYPE_CUSTOM)

// 11.9   C standard classification
//------------------------------------------------------------------------------
// 11.9.1
// D_TYPE_IS_SCALAR
//   macro: whether info is a scalar type, as C defines one: arithmetic, a
// pointer or an enum.
#define D_TYPE_IS_SCALAR(info)                                                 \
    (D_TYPE_IS_ARITHMETIC(info) || D_TYPE_IS_POINTER(info) ||                  \
     D_TYPE_IS_ENUM(info))

// 11.9.2
// D_TYPE_IS_AGGREGATE
//   macro: whether info is an array, a struct or a union.
#define D_TYPE_IS_AGGREGATE(info)                                              \
    (D_TYPE_IS_ARRAY(info) || D_TYPE_IS_STRUCT(info) || D_TYPE_IS_UNION(info))

// 11.9.3
// D_TYPE_GET_SIZE
//   macro: return the byte size of the described type.  Pointers always
// yield sizeof(void*); primitives use the lookup table; compounds fall
// back to sizeof(void*).
#define D_TYPE_GET_SIZE(info)                                                  \
    (D_TYPE_IS_POINTER(info)                                                   \
        ? sizeof(void*)                                                        \
        : (D_TYPE_IS_PRIMITIVE(info)                                           \
            ? dj_internal_type_prim_sizes[D_TYPE_GET_PRIM(info)]               \
            : sizeof(void*)))


//==============================================================================
// 12. PREDEFINED D_TYPE_INFO_*
//==============================================================================

// 12.1   Base primitives
//------------------------------------------------------------------------------
// 12.1.1
// D_TYPE_INFO_VOID
//   constant: the type info of void.
#define D_TYPE_INFO_VOID        D_TYPE_MAKE_PRIM(D_TYPE_PRIM_VOID)

// 12.1.2
// D_TYPE_INFO_BOOL
//   constant: the type info of bool.
#define D_TYPE_INFO_BOOL        D_TYPE_MAKE_PRIM(D_TYPE_PRIM_BOOL)

// 12.1.3
// D_TYPE_INFO_CHAR
//   constant: the type info of char.
#define D_TYPE_INFO_CHAR        D_TYPE_MAKE_PRIM(D_TYPE_PRIM_CHAR)

// 12.1.4
// D_TYPE_INFO_SCHAR
//   constant: the type info of signed char.
#define D_TYPE_INFO_SCHAR       D_TYPE_MAKE_PRIM(D_TYPE_PRIM_SCHAR)

// 12.1.5
// D_TYPE_INFO_UCHAR
//   constant: the type info of unsigned char.
#define D_TYPE_INFO_UCHAR       D_TYPE_MAKE_PRIM(D_TYPE_PRIM_UCHAR)

// 12.1.6
// D_TYPE_INFO_SHORT
//   constant: the type info of short.
#define D_TYPE_INFO_SHORT       D_TYPE_MAKE_PRIM(D_TYPE_PRIM_SHORT)

// 12.1.7
// D_TYPE_INFO_USHORT
//   constant: the type info of unsigned short.
#define D_TYPE_INFO_USHORT      D_TYPE_MAKE_PRIM(D_TYPE_PRIM_USHORT)

// 12.1.8
// D_TYPE_INFO_INT
//   constant: the type info of int.
#define D_TYPE_INFO_INT         D_TYPE_MAKE_PRIM(D_TYPE_PRIM_INT)

// 12.1.9
// D_TYPE_INFO_UINT
//   constant: the type info of unsigned int.
#define D_TYPE_INFO_UINT        D_TYPE_MAKE_PRIM(D_TYPE_PRIM_UINT)

// 12.1.10
// D_TYPE_INFO_LONG
//   constant: the type info of long.
#define D_TYPE_INFO_LONG        D_TYPE_MAKE_PRIM(D_TYPE_PRIM_LONG)

// 12.1.11
// D_TYPE_INFO_ULONG
//   constant: the type info of unsigned long.
#define D_TYPE_INFO_ULONG       D_TYPE_MAKE_PRIM(D_TYPE_PRIM_ULONG)

// 12.1.12
// D_TYPE_INFO_LLONG
//   constant: the type info of long long.
#define D_TYPE_INFO_LLONG       D_TYPE_MAKE_PRIM(D_TYPE_PRIM_LLONG)

// 12.1.13
// D_TYPE_INFO_ULLONG
//   constant: the type info of unsigned long long.
#define D_TYPE_INFO_ULLONG      D_TYPE_MAKE_PRIM(D_TYPE_PRIM_ULLONG)

// 12.1.14
// D_TYPE_INFO_FLOAT
//   constant: the type info of float.
#define D_TYPE_INFO_FLOAT       D_TYPE_MAKE_PRIM(D_TYPE_PRIM_FLOAT)

// 12.1.15
// D_TYPE_INFO_DOUBLE
//   constant: the type info of double.
#define D_TYPE_INFO_DOUBLE      D_TYPE_MAKE_PRIM(D_TYPE_PRIM_DOUBLE)

// 12.1.16
// D_TYPE_INFO_LDOUBLE
//   constant: the type info of long double.
#define D_TYPE_INFO_LDOUBLE     D_TYPE_MAKE_PRIM(D_TYPE_PRIM_LDOUBLE)

// 12.2   CV variants
//------------------------------------------------------------------------------
// 12.2.1
// D_TYPE_INFO_CONST_CHAR
//   constant: the type info of const char.
#define D_TYPE_INFO_CONST_CHAR           D_TYPE_SET_CONST(D_TYPE_INFO_CHAR)

// 12.2.2
// D_TYPE_INFO_CONST_STRING
//   constant: the type info of const char*.
#define D_TYPE_INFO_CONST_STRING                                               \
    D_TYPE_MAKE_PTR(D_TYPE_INFO_CONST_CHAR, 1)

// 12.2.3
// D_TYPE_INFO_CONST_STRING_ARRAY
//   constant: the type info of const char**.
#define D_TYPE_INFO_CONST_STRING_ARRAY                                         \
    D_TYPE_MAKE_PTR(D_TYPE_INFO_CONST_CHAR, 2)

// 12.3   Arrays (base element, EXT flag set)
//------------------------------------------------------------------------------
// 12.3.1
// D_TYPE_INFO_CHAR_ARRAY
//   constant: the type info of an array of char.
#define D_TYPE_INFO_CHAR_ARRAY                                                 \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_CHAR))

// 12.3.2
// D_TYPE_INFO_INT_ARRAY
//   constant: the type info of an array of int.
#define D_TYPE_INFO_INT_ARRAY                                                  \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_INT))

// 12.3.3
// D_TYPE_INFO_BOOL_ARRAY
//   constant: the type info of an array of bool.
#define D_TYPE_INFO_BOOL_ARRAY                                                 \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_BOOL))

// 12.4   Pointers (depth=1)
//------------------------------------------------------------------------------
// 12.4.1
// D_TYPE_INFO_VOID_PTR
//   constant: the type info of void*.
#define D_TYPE_INFO_VOID_PTR             D_TYPE_MAKE_PTR(D_TYPE_INFO_VOID, 1)

// 12.4.2
// D_TYPE_INFO_BOOL_PTR
//   constant: the type info of bool*.
#define D_TYPE_INFO_BOOL_PTR             D_TYPE_MAKE_PTR(D_TYPE_INFO_BOOL, 1)

// 12.4.3
// D_TYPE_INFO_CHAR_PTR
//   constant: the type info of char*.
#define D_TYPE_INFO_CHAR_PTR             D_TYPE_MAKE_PTR(D_TYPE_INFO_CHAR, 1)

// 12.4.4
// D_TYPE_INFO_INT_PTR
//   constant: the type info of int*.
#define D_TYPE_INFO_INT_PTR              D_TYPE_MAKE_PTR(D_TYPE_INFO_INT, 1)

// 12.5   Arrays of pointers
//------------------------------------------------------------------------------
// 12.5.1
// D_TYPE_INFO_CHAR_PTR_ARRAY
//   constant: the type info of an array of char*.
#define D_TYPE_INFO_CHAR_PTR_ARRAY                                             \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_MAKE_PTR(D_TYPE_INFO_CHAR, 1)))

// 12.5.2
// D_TYPE_INFO_INT_PTR_ARRAY
//   constant: the type info of an array of int*.
#define D_TYPE_INFO_INT_PTR_ARRAY                                              \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_MAKE_PTR(D_TYPE_INFO_INT, 1)))

// 12.5.3
// D_TYPE_INFO_BOOL_PTR_ARRAY
//   constant: the type info of an array of bool*.
#define D_TYPE_INFO_BOOL_PTR_ARRAY                                             \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_MAKE_PTR(D_TYPE_INFO_BOOL, 1)))

// 12.5.4
// D_TYPE_INFO_VOID_PTR_ARRAY
//   constant: the type info of an array of void*.
#define D_TYPE_INFO_VOID_PTR_ARRAY                                             \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_MAKE_PTR(D_TYPE_INFO_VOID, 1)))

// 12.6   Fixed-width aliases — map stdint names to the underlying primitive
//------------------------------------------------------------------------------
// 12.6.1
// D_TYPE_INFO_INT8
//   constant: the type info of int8_t, as its underlying primitive.
#define D_TYPE_INFO_INT8                 D_TYPE_INFO_SCHAR

// 12.6.2
// D_TYPE_INFO_INT16
//   constant: the type info of int16_t, as its underlying primitive.
#define D_TYPE_INFO_INT16                D_TYPE_INFO_SHORT

// 12.6.3
// D_TYPE_INFO_INT32
//   constant: the type info of int32_t, as its underlying primitive.
#define D_TYPE_INFO_INT32                D_TYPE_INFO_INT

// 12.6.4
// D_TYPE_INFO_INT64
//   constant: the type info of int64_t, as its underlying primitive.
#define D_TYPE_INFO_INT64                D_TYPE_INFO_LLONG

// 12.6.5
// D_TYPE_INFO_UINT8
//   constant: the type info of uint8_t, as its underlying primitive.
#define D_TYPE_INFO_UINT8                D_TYPE_INFO_UCHAR

// 12.6.6
// D_TYPE_INFO_UINT16
//   constant: the type info of uint16_t, as its underlying primitive.
#define D_TYPE_INFO_UINT16               D_TYPE_INFO_USHORT

// 12.6.7
// D_TYPE_INFO_UINT32
//   constant: the type info of uint32_t, as its underlying primitive.
#define D_TYPE_INFO_UINT32               D_TYPE_INFO_UINT

// 12.6.8
// D_TYPE_INFO_UINT64
//   constant: the type info of uint64_t, as its underlying primitive.
#define D_TYPE_INFO_UINT64               D_TYPE_INFO_ULLONG

// 12.7   Fixed-width arrays
//------------------------------------------------------------------------------
// 12.7.1
// D_TYPE_INFO_INT8_ARRAY
//   constant: the type info of an array of int8_t.
#define D_TYPE_INFO_INT8_ARRAY                                                 \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_INT8))

// 12.7.2
// D_TYPE_INFO_INT16_ARRAY
//   constant: the type info of an array of int16_t.
#define D_TYPE_INFO_INT16_ARRAY                                                \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_INT16))

// 12.7.3
// D_TYPE_INFO_INT32_ARRAY
//   constant: the type info of an array of int32_t.
#define D_TYPE_INFO_INT32_ARRAY                                                \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_INT32))

// 12.7.4
// D_TYPE_INFO_INT64_ARRAY
//   constant: the type info of an array of int64_t.
#define D_TYPE_INFO_INT64_ARRAY                                                \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_INT64))

// 12.7.5
// D_TYPE_INFO_UINT8_ARRAY
//   constant: the type info of an array of uint8_t.
#define D_TYPE_INFO_UINT8_ARRAY                                                \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_UINT8))

// 12.7.6
// D_TYPE_INFO_UINT16_ARRAY
//   constant: the type info of an array of uint16_t.
#define D_TYPE_INFO_UINT16_ARRAY                                               \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_UINT16))

// 12.7.7
// D_TYPE_INFO_UINT32_ARRAY
//   constant: the type info of an array of uint32_t.
#define D_TYPE_INFO_UINT32_ARRAY                                               \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_UINT32))

// 12.7.8
// D_TYPE_INFO_UINT64_ARRAY
//   constant: the type info of an array of uint64_t.
#define D_TYPE_INFO_UINT64_ARRAY                                               \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_UINT64))

// 12.8   Fixed-width pointers (depth=1)
//------------------------------------------------------------------------------
// 12.8.1
// D_TYPE_INFO_INT8_PTR
//   constant: the type info of int8_t*.
#define D_TYPE_INFO_INT8_PTR             D_TYPE_MAKE_PTR(D_TYPE_INFO_INT8, 1)

// 12.8.2
// D_TYPE_INFO_INT16_PTR
//   constant: the type info of int16_t*.
#define D_TYPE_INFO_INT16_PTR            D_TYPE_MAKE_PTR(D_TYPE_INFO_INT16, 1)

// 12.8.3
// D_TYPE_INFO_INT32_PTR
//   constant: the type info of int32_t*.
#define D_TYPE_INFO_INT32_PTR            D_TYPE_MAKE_PTR(D_TYPE_INFO_INT32, 1)

// 12.8.4
// D_TYPE_INFO_INT64_PTR
//   constant: the type info of int64_t*.
#define D_TYPE_INFO_INT64_PTR            D_TYPE_MAKE_PTR(D_TYPE_INFO_INT64, 1)

// 12.8.5
// D_TYPE_INFO_UINT8_PTR
//   constant: the type info of uint8_t*.
#define D_TYPE_INFO_UINT8_PTR            D_TYPE_MAKE_PTR(D_TYPE_INFO_UINT8, 1)

// 12.8.6
// D_TYPE_INFO_UINT16_PTR
//   constant: the type info of uint16_t*.
#define D_TYPE_INFO_UINT16_PTR           D_TYPE_MAKE_PTR(D_TYPE_INFO_UINT16, 1)

// 12.8.7
// D_TYPE_INFO_UINT32_PTR
//   constant: the type info of uint32_t*.
#define D_TYPE_INFO_UINT32_PTR           D_TYPE_MAKE_PTR(D_TYPE_INFO_UINT32, 1)

// 12.8.8
// D_TYPE_INFO_UINT64_PTR
//   constant: the type info of uint64_t*.
#define D_TYPE_INFO_UINT64_PTR           D_TYPE_MAKE_PTR(D_TYPE_INFO_UINT64, 1)

// 12.9   Fixed-width pointer arrays
//------------------------------------------------------------------------------
// 12.9.1
// D_TYPE_INFO_INT8_PTR_ARRAY
//   constant: the type info of an array of int8_t*.
#define D_TYPE_INFO_INT8_PTR_ARRAY                                             \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_INT8_PTR))

// 12.9.2
// D_TYPE_INFO_INT16_PTR_ARRAY
//   constant: the type info of an array of int16_t*.
#define D_TYPE_INFO_INT16_PTR_ARRAY                                            \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_INT16_PTR))

// 12.9.3
// D_TYPE_INFO_INT32_PTR_ARRAY
//   constant: the type info of an array of int32_t*.
#define D_TYPE_INFO_INT32_PTR_ARRAY                                            \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_INT32_PTR))

// 12.9.4
// D_TYPE_INFO_INT64_PTR_ARRAY
//   constant: the type info of an array of int64_t*.
#define D_TYPE_INFO_INT64_PTR_ARRAY                                            \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_INT64_PTR))

// 12.9.5
// D_TYPE_INFO_UINT8_PTR_ARRAY
//   constant: the type info of an array of uint8_t*.
#define D_TYPE_INFO_UINT8_PTR_ARRAY                                            \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_UINT8_PTR))

// 12.9.6
// D_TYPE_INFO_UINT16_PTR_ARRAY
//   constant: the type info of an array of uint16_t*.
#define D_TYPE_INFO_UINT16_PTR_ARRAY                                           \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_UINT16_PTR))

// 12.9.7
// D_TYPE_INFO_UINT32_PTR_ARRAY
//   constant: the type info of an array of uint32_t*.
#define D_TYPE_INFO_UINT32_PTR_ARRAY                                           \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_UINT32_PTR))

// 12.9.8
// D_TYPE_INFO_UINT64_PTR_ARRAY
//   constant: the type info of an array of uint64_t*.
#define D_TYPE_INFO_UINT64_PTR_ARRAY                                           \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_INFO_UINT64_PTR))

// 12.10  String / string array (const char*, const char**)
//------------------------------------------------------------------------------
// 12.10.1
// D_TYPE_INFO_STRING
//   constant: the type info of const char*.
#define D_TYPE_INFO_STRING                                                     \
    D_TYPE_MAKE_PTR(D_TYPE_INFO_CONST_CHAR, 1)

// 12.10.2
// D_TYPE_INFO_STRING_ARRAY
//   constant: the type info of an array of const char*.
#define D_TYPE_INFO_STRING_ARRAY                                               \
    D_TYPE_MAKE_PTR(D_TYPE_INFO_CONST_CHAR, 2)

// 12.10.3
// D_TYPE_INFO_STRING_PTR_ARRAY
//   constant: the type info of an array of const char**.
#define D_TYPE_INFO_STRING_PTR_ARRAY                                           \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_MAKE_PTR(D_TYPE_INFO_CONST_CHAR, 1)))

// size_t — resolved to the correct width at compile time. The 32-bit case
// is asked first, and the 64-bit one as "wider than 32 bits", so no branch a
// target takes reads a literal wider than its size_t: on a 32-bit target
// UINT64_MAX is a `long long` literal, which C++98 rejects even in an #if.
#if ( defined(SIZE_MAX)    &&                                                 \
      defined(UINT32_MAX)  &&                                                 \
      (SIZE_MAX == UINT32_MAX) )

    // D_TYPE_INFO_SIZE_T
    //   constant: the type info of size_t: the fixed-width primitive of its
    // width.
    #define D_TYPE_INFO_SIZE_T           D_TYPE_INFO_UINT32

    // D_TYPE_INFO_SIZE_T_PTR
    //   constant: the type info of size_t*.
    #define D_TYPE_INFO_SIZE_T_PTR       D_TYPE_INFO_UINT32_PTR

    // D_TYPE_INFO_SIZE_T_ARRAY
    //   constant: the type info of an array of size_t.
    #define D_TYPE_INFO_SIZE_T_ARRAY     D_TYPE_INFO_UINT32_ARRAY

    // D_TYPE_INFO_SIZE_T_PTR_ARRAY
    //   constant: the type info of an array of size_t*.
    #define D_TYPE_INFO_SIZE_T_PTR_ARRAY D_TYPE_INFO_UINT32_PTR_ARRAY
#elif ( defined(SIZE_MAX)    &&                                               \
        defined(UINT32_MAX)  &&                                               \
        defined(UINT64_MAX)  &&                                               \
        (SIZE_MAX > UINT32_MAX) )

    // D_TYPE_INFO_SIZE_T
    //   constant: the type info of size_t: the fixed-width primitive of its
    // width.
    #define D_TYPE_INFO_SIZE_T           D_TYPE_INFO_UINT64

    // D_TYPE_INFO_SIZE_T_PTR
    //   constant: the type info of size_t*.
    #define D_TYPE_INFO_SIZE_T_PTR       D_TYPE_INFO_UINT64_PTR

    // D_TYPE_INFO_SIZE_T_ARRAY
    //   constant: the type info of an array of size_t.
    #define D_TYPE_INFO_SIZE_T_ARRAY     D_TYPE_INFO_UINT64_ARRAY

    // D_TYPE_INFO_SIZE_T_PTR_ARRAY
    //   constant: the type info of an array of size_t*.
    #define D_TYPE_INFO_SIZE_T_PTR_ARRAY D_TYPE_INFO_UINT64_PTR_ARRAY
#else
    // fallback: treat as uintptr_t-ish

    // D_TYPE_INFO_SIZE_T
    //   constant: the type info of size_t: the fixed-width primitive of its
    // width.
    #define D_TYPE_INFO_SIZE_T           D_TYPE_INFO_UINT64

    // D_TYPE_INFO_SIZE_T_PTR
    //   constant: the type info of size_t*.
    #define D_TYPE_INFO_SIZE_T_PTR       D_TYPE_INFO_UINT64_PTR

    // D_TYPE_INFO_SIZE_T_ARRAY
    //   constant: the type info of an array of size_t.
    #define D_TYPE_INFO_SIZE_T_ARRAY     D_TYPE_INFO_UINT64_ARRAY

    // D_TYPE_INFO_SIZE_T_PTR_ARRAY
    //   constant: the type info of an array of size_t*.
    #define D_TYPE_INFO_SIZE_T_PTR_ARRAY D_TYPE_INFO_UINT64_PTR_ARRAY
#endif


//==============================================================================
// 13. COMPOSITE TYPE BUILDERS
//==============================================================================

// 13.1
// D_TYPE_PTR_TO
//   macro: base_info with one more level of pointer: D_TYPE_ADD_PTR. It and
// the builders after it compose the modifier macros into common patterns.
#define D_TYPE_PTR_TO(base_info)                                               \
    D_TYPE_ADD_PTR(base_info)

// 13.2
// D_TYPE_ARRAY_OF
//   macro: an array of elem_info: its array kind bit and its EXT bit set.
#define D_TYPE_ARRAY_OF(elem_info)                                             \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(elem_info))

// 13.3
// D_TYPE_CONST_OF
//   macro: info qualified const: D_TYPE_SET_CONST.
#define D_TYPE_CONST_OF(info)                                                  \
    D_TYPE_SET_CONST(info)

// 13.4
// D_TYPE_VOLATILE_OF
//   macro: info qualified volatile: D_TYPE_SET_VOLATILE.
#define D_TYPE_VOLATILE_OF(info)                                               \
    D_TYPE_SET_VOLATILE(info)

// 13.5
// D_TYPE_CV_OF
//   macro: info qualified const and volatile.
#define D_TYPE_CV_OF(info)                                                     \
    D_TYPE_SET_CONST(D_TYPE_SET_VOLATILE(info))

// 13.6
// D_TYPE_CUSTOM_OF
//   macro: info marked custom: D_TYPE_SET_CUSTOM.
#define D_TYPE_CUSTOM_OF(info)                                                 \
    D_TYPE_SET_CUSTOM(info)

// 13.7
// D_TYPE_FW
//   macro: D_TYPE_CUSTOM_OF by its short name: the framework bit is the custom
// bit.
#define D_TYPE_FW(info)                                                        \
    D_TYPE_SET_CUSTOM(info)

// 13.8
// D_TYPE_PTR_ARRAY
//   macro: build an "array of pointers" descriptor.
#define D_TYPE_PTR_ARRAY(elem_info, depth)                                     \
    D_TYPE_SET_EXT(D_TYPE_SET_ARRAY(D_TYPE_MAKE_PTR((elem_info), (depth))))

// 13.9
// D_TYPE_CONST_PTR
//   macro: pointer to const T  (const T *).
#define D_TYPE_CONST_PTR(elem_info)                                            \
    D_TYPE_ADD_PTR(D_TYPE_SET_CONST(elem_info))

// 13.10
// D_TYPE_PTR_CONST
//   macro: const pointer to T  (T * const).
#define D_TYPE_PTR_CONST(elem_info)                                            \
    D_TYPE_SET_CONST(D_TYPE_ADD_PTR(elem_info))

// 13.11
// D_TYPE_TYPEDEF_OF
//   macro: mark a descriptor as a typedef.
#define D_TYPE_TYPEDEF_OF(info)                                                \
    D_TYPE_SET_TYPEDEF(info)


//==============================================================================
// 14. USER TYPE ID (BITS 48-63)
//==============================================================================

// 14.1
// D_TYPE_HAS_USER_ID
//   macro: true when the descriptor carries a user type ID (i.e. the
// CUSTOM bit is set).
#define D_TYPE_HAS_USER_ID(info)                                               \
    (D_TYPE_IS_CUSTOM(D_TYPE_GET_BASE(info)))

// 14.2
// D_TYPE_GET_USER_ID
//   macro: extract the 16-bit user type ID from a dj_type_info64.
// Returns 0 when CUSTOM is not set.
#define D_TYPE_GET_USER_ID(info)                                               \
    ( D_TYPE_HAS_USER_ID(info)                                                 \
        ? (unsigned)(((uint64_t)(info) & D_TYPE_USER_ID_MASK)                  \
                     >> D_TYPE_USER_ID_SHIFT)                                  \
        : 0u )

// 14.3
// D_TYPE_SET_USER_ID
//   macro: set or replace the user type ID on an existing dj_type_info64,
// automatically setting the CUSTOM bit.
#define D_TYPE_SET_USER_ID(info, id)                                           \
    ((dj_type_info64)(                                                         \
        ((uint64_t)(info) & ~D_TYPE_USER_ID_MASK)                              \
        | ((uint64_t)D_TYPE_CUSTOM_BIT)                                        \
        | (((uint64_t)((id) & 0xFFFFu)) << D_TYPE_USER_ID_SHIFT)               \
    ))

// 14.4
// D_TYPE_MAKE_USER
//   macro: build a complete dj_type_info64 for a user-defined compound
// type from scratch.  `compound_kind` is one of D_TYPE_STRUCT,
// D_TYPE_UNION, D_TYPE_ENUM, etc.  `user_id` is the caller's type ID (0-65535).
//   Example:
//     dj_type_info64 my_struct = D_TYPE_MAKE_USER(D_TYPE_STRUCT, 42);
//     dj_type_info64 my_enum   = D_TYPE_MAKE_USER(D_TYPE_ENUM, 7);
#define D_TYPE_MAKE_USER(compound_kind, user_id)                               \
    ((dj_type_info64)(                                                         \
        (uint64_t)D_TYPE_MAKE_COMPOUND(compound_kind)                          \
        | (uint64_t)D_TYPE_CUSTOM_BIT                                          \
        | (((uint64_t)((user_id) & 0xFFFFu)) << D_TYPE_USER_ID_SHIFT)          \
    ))

// 14.5
// D_TYPE_MAKE_USER_PTR
//   macro: build a dj_type_info64 for a pointer to a user-defined compound
// type.  Combines user type ID with pointer depth.
//   Example:
//     dj_type_info64 p = D_TYPE_MAKE_USER_PTR(D_TYPE_STRUCT, 42, 1);
//     // struct #42 *
#define D_TYPE_MAKE_USER_PTR(compound_kind, user_id, depth)                    \
    ((dj_type_info64)(                                                         \
        (uint64_t)D_TYPE_MAKE_COMPOUND(compound_kind)                          \
        | (uint64_t)D_TYPE_CUSTOM_BIT                                          \
        | (uint64_t)D_TYPE_POINTER                                             \
        | (((uint64_t)((depth) & 0xFFu)) << D_TYPE_PTR_DEPTH_SHIFT)            \
        | (((uint64_t)((user_id) & 0xFFFFu)) << D_TYPE_USER_ID_SHIFT)          \
    ))

// 14.6
// D_TYPE_STRIP_USER_ID
//   macro: clear the user type ID field and the CUSTOM bit, yielding the
// underlying compound descriptor.
#define D_TYPE_STRIP_USER_ID(info)                                             \
    ((dj_type_info64)(                                                         \
        (uint64_t)(info) &                                                     \
        ~(D_TYPE_USER_ID_MASK | (uint64_t)D_TYPE_CUSTOM_BIT)                   \
    ))


//==============================================================================
// 15. EXTENDED INFO STRUCTURES
//==============================================================================

// 15.1
// dj_type_array_ext
//   type: variable-length descriptor for multi-dimensional array types.
// The base field carries the ARRAY flag; ndims and dims[] describe the shape.
struct dj_type_array_ext
{
    dj_type_info16 base;     // base info (with ARRAY flag)
    uint8_t        ndims;    // number of dimensions
    uint32_t       dims[1];  // flexible dims (actual length = ndims)
};

// 15.2
// dj_type_struct_field
//   type: per-field record inside a struct descriptor.
struct dj_type_struct_field
{
    uint16_t       offset;  // byte offset within the struct
    uint16_t       size;    // byte size of this field
    dj_type_info16 type;    // type descriptor for the field
};

// 15.3
// dj_type_struct_ext
//   type: variable-length descriptor for struct/union types, carrying
// field layout information.
struct dj_type_struct_ext
{
    dj_type_info16              base;        // base info
    uint16_t                    total_size;  // sizeof the struct
    uint8_t                     nfields;     // number of fields
    struct dj_type_struct_field fields[1];   // flexible (length = nfields)
};

// 15.4
// dj_type_func_ext
//   type: variable-length descriptor for function types, carrying return
// type and parameter list.
struct dj_type_func_ext
{
    dj_type_info16 base;       // base info (compound FUNCTION)
    dj_type_info16 ret_type;   // return type descriptor
    uint8_t        nparam;     // number of parameters
    dj_type_info16 params[1];  // flexible (length = nparam)
};


//==============================================================================
// 16. UTILITY / DEBUG
//==============================================================================

// 16.1   Macros
//------------------------------------------------------------------------------
// 16.1.1
// D_TYPE_STRIP_CV
//   macro: clear both const and volatile bits.
#define D_TYPE_STRIP_CV(info)                                                  \
    ((dj_type_info16)((info) & ~(D_TYPE_CONST_BIT | D_TYPE_VOLATILE_BIT)))

// 16.1.2
// D_TYPE_STRIP_PTR
//   macro: decrement pointer depth by one (alias for D_TYPE_SUB_PTR).
#define D_TYPE_STRIP_PTR(info)        D_TYPE_SUB_PTR(info)

// 16.1.3
// D_TYPE_STRIP_ALL_PTR
//   macro: remove the pointer flag entirely, yielding the base non-pointer
// descriptor.
#define D_TYPE_STRIP_ALL_PTR(info)                                             \
    ((dj_type_info16)(D_TYPE_GET_BASE(info) & (dj_type_info16)~D_TYPE_POINTER))

// 16.1.4
// D_TYPE_BASE
//   macro: extract only the core identity (kind + subtype + signed bit),
// stripping cv-qualifiers and upper flags.
#define D_TYPE_BASE(info)                                                      \
    ((dj_type_info16)((info) &                                                 \
        (D_TYPE_PRIMITIVE | D_TYPE_SUB_MASK | D_TYPE_SIGNED_BIT)))

// 16.1.5
// D_TYPE_EQ
//   macro: whether a and b are the same descriptor, bit for bit.
#define D_TYPE_EQ(a, b)          ((a) == (b))

// 16.1.6
// D_TYPE_EQ_BASE
//   macro: whether a and b agree in their low 16 bits, the base descriptor.
#define D_TYPE_EQ_BASE(a, b)     (((a) & 0xFFFFu) == ((b) & 0xFFFFu))

// 16.1.7
// D_TYPE_COMPAT
//   macro: whether a and b have the same core identity (D_TYPE_BASE),
// qualifiers aside.
#define D_TYPE_COMPAT(a, b)      (D_TYPE_BASE(a) == D_TYPE_BASE(b))

// 16.1.8
// D_TYPE_TO_BASE
//   macro: info narrowed to its 16-bit base descriptor.
#define D_TYPE_TO_BASE(info)     ((dj_type_info16)((info) & 0xFFFFu))

// 16.1.9
// D_TYPE_TO_PTR
//   macro: info as a 32-bit descriptor, which can carry a pointer depth.
#define D_TYPE_TO_PTR(info)      ((dj_type_info32)(info))

// 16.1.10
// D_TYPE_DUMP_BITS
//   macro: initializer list suitable for printf debugging; expands to
// { kind, sub, ptr_depth, signed, const, volatile, ext, custom }.
#define D_TYPE_DUMP_BITS(info)                                                 \
{                                                                              \
    (unsigned)D_TYPE_GET_KIND(info),                                           \
    (unsigned)D_TYPE_GET_SUB(info),                                            \
    (unsigned)D_TYPE_GET_PTR_DEPTH(info),                                      \
    (unsigned)(D_TYPE_IS_PRIMITIVE(info) && D_TYPE_IS_SIGNED(info)),           \
    (unsigned)D_TYPE_IS_CONST(info),                                           \
    (unsigned)D_TYPE_IS_VOLATILE(info),                                        \
    (unsigned)D_TYPE_HAS_EXT(info),                                            \
    (unsigned)D_TYPE_IS_CUSTOM(info)                                           \
}

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_META_TYPE_INFO_COMMON_H
