/*******************************************************************************
* djinterp [option]                                                     option.h
*
* The C face of the option module. Tier 1a - C ergonomics over the tier 0
* core, adding no semantics of its own.
*
* What a face is allowed to be.
*   Everything here expands to a call into `option_common.h` or to a brace
* initialiser for `struct dj_option`. Nothing computes an answer the core does
* not already compute. If a macro below were deleted, every program using it
* could be rewritten by hand against the core - longer, but identical. That
* is the test a face has to pass, and it is the same test the C++ face passes
* by deriving rather than reimplementing.
*
* The schema table is the point of this header.
*   The rest is convenience. A schema (section 3) is the single declaration of
* a key set - its keys, their value types, their defaults, their flags - and
* it is an X-macro, so it can be expanded into an enum, into a cell table,
* into a registry, into CLI binding, and into documentation, from one source.
*
*   This matters beyond ergonomics. The testing roadmap's cvar stage asks for
* exactly this and says why: the C test framework and the C++ option registry
* each grew their own key declaration, and the two now have to be reconciled.
* A schema declared once and read by both languages is the reconciliation, and
* the C macro table is the natural place for it because C++ can expand a C
* macro and C cannot expand a C++ template.
*
*   The archive work reached the same shape from the other direction: fifty
* option fields whose comparison was re-derived by hand at every boundary,
* collapsed into one loop over a knob table. A schema table is that knob table,
* declared rather than discovered.
*
* _Generic is used where it exists and skipped where it does not.
*   The typed constructors below take the value's type as an argument, so they
* work at C99 and in C++. The `_Generic` forms take the value's expression and
* deduce the type, which is nicer and needs C11. Per the Tier law the C11
* forms are absent below C11 rather than broken there, and the C99 forms
* remain the portable path - a caller that uses only those compiles
* everywhere.
*   A type's descriptor is the one thing each dialect asks in its own way: C11
* by `_Generic`, C99 by GCC's and Clang's test of two types, and C++ by a
* trait, in cpp/option/option_schema.hpp, which a C++ file includes beside
* this header. The answer is the same in each. A C99 compiler with neither
* gives 0, not known.
*
* HOW TO USE
* ----------
*   Include option.h for the C face of a cell. D_OPTION_CELL and
* D_OPTION_CELL_UNARY build a cell from a key and a type; a schema table - rows
* of name, key, key type, value type, default and flags - gives its count
* (D_OPTION_SCHEMA_COUNT), an enum of its keys and their names, and, through
* option_set.h, storage sized from it. At C11 the _Generic helpers deduce a
* value's type. A C++ file includes cpp/option/option_schema.hpp instead, which
* includes this.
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
* path:      /inc/djinterp/c/option/option.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.30
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KEY AND TYPE CAPTURE
    --------------------
2.  TYPED CELL CONSTRUCTION
    -----------------------
3.  THE SCHEMA TABLE
    ----------------
4.  TYPE-GENERIC HELPERS (C11+)
    ---------------------------
*/

#ifndef DJINTERP_C_OPTION_H
#define DJINTERP_C_OPTION_H 1

// djinterp
#include "../djinterp.h"        // framework root
#include "../meta/type_info.h"  // dj_type_info16, D_TYPE_OF_TYPE
#include "./option_common.h"    // struct dj_option, D_OPTION_INIT
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  KEY AND TYPE CAPTURE
//==============================================================================

// D_OPTION_KEY
//   macro: widen a key to the core's key representation.
//   Enumeration constants are integral, so this is a cast - but it is a cast
// with a name, and the name is what stops a caller reaching for `(uint64_t)`
// directly and thereby losing the one place a future interning step would
// need to be inserted. A class-type key has no integral value and cannot use
// this macro; see D_OPTION_FLAG_INTERNED_KEY in option_common.h.
#define D_OPTION_KEY(key)               ((uint64_t)(key))

#if ( (!D_ENV_LANG_USING_CPP)         &&                                       \
      (!D_ENV_LANG_IS_C11_OR_HIGHER)  &&                                       \
      ( defined(D_ENV_COMPILER_GCC) ||                                         \
        defined(D_ENV_COMPILER_CLANG) ) )
// D_INTERNAL_OPTION_PRIMITIVES
//   x-macro (internal): each primitive C has, as X(T, ctype, id), its number in
// type_info_common.h's table; T is passed on as it came.
#define D_INTERNAL_OPTION_PRIMITIVES(X, T)                                     \
    X(T, _Bool,              D_TYPE_PRIM_BOOL)                                 \
    X(T, char,               D_TYPE_PRIM_CHAR)                                 \
    X(T, signed char,        D_TYPE_PRIM_SCHAR)                                \
    X(T, unsigned char,      D_TYPE_PRIM_UCHAR)                                \
    X(T, short,              D_TYPE_PRIM_SHORT)                                \
    X(T, unsigned short,     D_TYPE_PRIM_USHORT)                               \
    X(T, int,                D_TYPE_PRIM_INT)                                  \
    X(T, unsigned int,       D_TYPE_PRIM_UINT)                                 \
    X(T, long,               D_TYPE_PRIM_LONG)                                 \
    X(T, unsigned long,      D_TYPE_PRIM_ULONG)                                \
    X(T, long long,          D_TYPE_PRIM_LLONG)                                \
    X(T, unsigned long long, D_TYPE_PRIM_ULLONG)                               \
    X(T, float,              D_TYPE_PRIM_FLOAT)                                \
    X(T, double,             D_TYPE_PRIM_DOUBLE)                               \
    X(T, long double,        D_TYPE_PRIM_LDOUBLE)

// D_INTERNAL_OPTION_TYPE_CASE
//   macro (internal): a primitive as a step of a choice, by GCC's and Clang's
// test of two types, which takes an enumeration for its integer type, as
// _Generic does: its descriptor when T is that primitive, else what follows.
#define D_INTERNAL_OPTION_TYPE_CASE(T, ctype, id)                              \
    (__builtin_types_compatible_p(T, ctype)) ? D_TYPE_MAKE_PRIM(id) :
#endif  // C99, by GCC or Clang

// D_OPTION_TYPE
//   macro: the type descriptor for a TYPE NAME, a constant expression: a
// primitive's own, an enumeration's integer type's, and 0, not known, for a
// pointer or any other type.
//   C11 asks _Generic, C99 GCC's and Clang's test of two types, and C++ the
// trait of cpp/option/option_schema.hpp, which a C++ file includes to use
// this. Where a C99 compiler has neither, every type is 0: a set's check that
// its keys have one type then lets any key by.
#if D_ENV_LANG_USING_CPP
    #define D_OPTION_TYPE(T)                                                   \
        (::djinterp::option_type_info<T>::value)
#elif D_ENV_LANG_IS_C11_OR_HIGHER
    #define D_OPTION_TYPE(T)            D_TYPE_OF_TYPE(T)
#elif defined(D_INTERNAL_OPTION_TYPE_CASE)
    #define D_OPTION_TYPE(T)                                                   \
        ( (dj_type_info16)(                                                    \
            D_INTERNAL_OPTION_PRIMITIVES(D_INTERNAL_OPTION_TYPE_CASE, T)       \
            0) )
#else
    #define D_OPTION_TYPE(T)            ((dj_type_info16)0)
#endif

// D_OPTION_SIZE
//   macro: the slot width a value type needs.
#define D_OPTION_SIZE(T)                ((uint32_t)sizeof(T))

// D_OPTION_ALIGN
//   macro: the alignment a value type needs, a constant expression. Below C11,
// which has no _Alignof, it is what the compiler puts between a byte and the
// type after it; C++ asks the same of a trait in
// cpp/option/option_schema.hpp, since it lets no type be defined in a sizeof.
#if D_ENV_LANG_USING_CPP
    #define D_OPTION_ALIGN(T)                                                  \
        (::djinterp::option_alignment<T>::value)
#elif D_ENV_LANG_IS_C11_OR_HIGHER
    #define D_OPTION_ALIGN(T)           ((uint32_t)_Alignof(T))
#else
    #define D_OPTION_ALIGN(T)                                                  \
        ((uint32_t)(sizeof(struct { char c_; T t_; }) - sizeof(T)))
#endif


//==============================================================================
// 2.  TYPED CELL CONSTRUCTION
//==============================================================================

// D_OPTION_CELL
//   macro: a `struct dj_option` initialiser for a key of type `KT` carrying a
// value of type `VT`, at a given offset. The offset is normally assigned by
// `d_option_set_add`, so this form is for STATIC tables - a schema laid out
// at translation time, which is the C analogue of what the C++ face computes
// from its option pack.
#define D_OPTION_CELL(key, KT, VT, offset)                                     \
    D_OPTION_INIT(D_OPTION_KEY(key),                                           \
                  D_OPTION_TYPE(KT),                                           \
                  D_OPTION_TYPE(VT),                                           \
                  (offset),                                                    \
                  D_OPTION_SIZE(VT),                                           \
                  D_OPTION_FLAG_NONE)

// D_OPTION_CELL_UNARY
//   macro: a presence-only cell - no value, no slot, no width.
#define D_OPTION_CELL_UNARY(key, KT)                                           \
    D_OPTION_INIT(D_OPTION_KEY(key),                                           \
                  D_OPTION_TYPE(KT),                                           \
                  (dj_type_info16)0,                                           \
                  0u,                                                          \
                  0u,                                                          \
                  D_OPTION_FLAG_UNARY)


//==============================================================================
// 3.  THE SCHEMA TABLE
//==============================================================================
//
//   A schema is declared ONCE, as an X-macro, and expanded into whatever a
// given translation unit needs. The contract for the callback is fixed:
//
//     X(NAME, KEY, KEY_TYPE, VALUE_TYPE, DEFAULT, FLAGS)
//
//       NAME        identifier fragment - the key's spelling in generated
//                   symbols. Must be a valid identifier; it is pasted.
//       KEY         the key's value, an integral or enumeration constant.
//       KEY_TYPE    the key's declared type, as a type name.
//       VALUE_TYPE  the value's type, as a type name: a scalar, since the
//                   default is cast to it, and one that a name can follow,
//                   so a typedef for a pointer to a function. It must be a
//                   COMPLETE type in every row, including unary ones: the
//                   emitters apply `sizeof` to this column unconditionally,
//                   and a macro cannot test a type name for being `void`.
//                   Write `char` for a unary key - what makes the row unary
//                   is the FLAGS column, not this one, and the byte is never
//                   used.
//       DEFAULT     the initial value, a constant expression of VALUE_TYPE.
//                   Ignored for a unary key - write 0.
//       FLAGS       D_OPTION_FLAG_* bits, or D_OPTION_FLAG_NONE.
//
//   Declared like this - note that a real schema's rows are joined by
// backslashes, which are omitted here because a `//` comment line ending in a
// backslash IS a line continuation and would swallow the line after it:
//
//     #define WINDOW_OPTIONS(X)
//         X(title,   win_opt_title,   enum win_opt, const char*, "",  0)
//         X(width,   win_opt_width,   enum win_opt, int32_t,     800, 0)
//         X(height,  win_opt_height,  enum win_opt, int32_t,     600, 0)
//         X(visible, win_opt_visible, enum win_opt, char,        0,
//                                                  D_OPTION_FLAG_UNARY)
//
//   ...and then expanded by the emitters in option_set.h, or by any
// consumer of your own - a CLI binder, a help printer, a registry, the
// parity oracle's parseable row. The framework provides emitters; it does not
// require you to use only those.
//
//   DEFAULTS ARE PINNED IN THE SCHEMA AND TAKEN FROM NOWHERE ELSE. The
// archive work settled this the hard way: a default consulted from a backend
// differs between backends and between versions of one backend, which
// reintroduces exactly the environmental parity break the shared core exists
// to remove. The schema is the one place a default is written.

// D_OPTION_SCHEMA_IS_UNARY
//   macro: whether a schema row declares a unary key. The test is on the
// FLAGS column rather than on VALUE_TYPE, because a macro cannot compare a
// type name to `void` - so `D_OPTION_FLAG_UNARY` is what makes a row unary,
// and its VALUE_TYPE is `char`.
#define D_OPTION_SCHEMA_IS_UNARY(flags)                                        \
    ((((uint32_t)(flags)) & D_OPTION_FLAG_UNARY) != 0u)

// D_OPTION_SCHEMA_COUNT_ROW
//   macro: a schema row counted as one, for D_OPTION_SCHEMA_COUNT; used to size
// the storage a set needs, so the storage cannot fall out of step with the
// schema it holds.
#define D_OPTION_SCHEMA_COUNT_ROW(name, key, KT, VT, dflt, flags)    + 1u

// D_OPTION_SCHEMA_COUNT
//   macro: the number of rows in a schema, as a constant expression,
// D_OPTION_SCHEMA_COUNT_ROW counting each.
#define D_OPTION_SCHEMA_COUNT(SCHEMA)                                          \
    ((uint32_t)(0u SCHEMA(D_OPTION_SCHEMA_COUNT_ROW)))

// D_OPTION_SCHEMA_ENUM_ROW
//   macro: a schema row as an enumerator, D_OPTION_KEY_<name>, with a comma
// after it, so the key names and the schema cannot drift apart:
//
//     enum window_key { WINDOW_OPTIONS(D_OPTION_SCHEMA_ENUM_ROW) window_keys };
//
//   The enumeration is for a program's own code. What a cell holds is the key
// widened to 64 bits, never the enumeration, whose size C leaves to the
// compiler; and a key past an int's range has no enumerator before C23.
#define D_OPTION_SCHEMA_ENUM_ROW(name, key, KT, VT, dflt, flags)               \
    D_OPTION_KEY_##name = (key),

// D_OPTION_SCHEMA_NAME_ROW
//   macro: expand a schema into a `const char*` name table, in row order.
// This is what a report, a CLI, and the parity oracle's parseable row all
// need, and having it fall out of the schema is what keeps a renamed key from
// printing under its old spelling.
#define D_OPTION_SCHEMA_NAME_ROW(name, key, KT, VT, dflt, flags)               \
    #name,


//==============================================================================
// 4.  TYPE-GENERIC HELPERS (C11+)
//==============================================================================
//
//   The deduced forms. Absent below C11 rather than degraded, per the Tier
// law; the C99 forms in sections 1 and 2 remain the portable path and every
// macro here has one.

#if D_ENV_LANG_IS_C11_OR_HIGHER

// D_OPTION_TYPE_OF
//   macro: the type descriptor for an EXPRESSION, deduced: what D_OPTION_TYPE
// gives its type. The C99 spelling is D_OPTION_TYPE(T), which names the type
// instead.
#define D_OPTION_TYPE_OF(expr)          D_TYPE_OF_EXPR(expr)

// D_OPTION_CELL_OF
//   macro: a cell for a key and a value EXPRESSION, with the value's type,
// width and descriptor all deduced from it. The C99 spelling is
// D_OPTION_CELL(key, KT, VT, offset).
#define D_OPTION_CELL_OF(key, key_expr, value_expr, offset)                    \
    D_OPTION_INIT(D_OPTION_KEY(key),                                           \
                  D_OPTION_TYPE_OF(key_expr),                                  \
                  D_OPTION_TYPE_OF(value_expr),                                \
                  (offset),                                                    \
                  (uint32_t)sizeof(value_expr),                                \
                  D_OPTION_FLAG_NONE)

#endif  // D_ENV_LANG_IS_C11_OR_HIGHER

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_C_OPTION_H
