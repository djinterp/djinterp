/*******************************************************************************
* djinterp [container]                                                   table.h
*
*   TIER 1a - the C FACE of the table.  Ergonomics only: macros and generated
* typed wrappers over the tier-0 kernel in table_common.h.  Not one line of
* table semantics lives here, and nothing in this file is required to use the
* table - a caller content to write d_table_set(&t, r, c, &v) never includes
* it.  If a change to this header would change a cell, the change belongs in
* the core instead.
*
*   The module split, following the container subframework's own layout -
* `<mod>.h` beside `<mod>_common.h`, as array.h/array_common.h,
* vector.h/vector_common.h and registry.h/registry_common.h already do. There is
* no umbrella: a consumer includes the face of its own language.
*
*     table_common.h / .c   the kernel.  The only place a table result is
*                           computed.
*     table.h       (this)  the C face - what C code includes.
*     table.hpp             the C++ face - what C++ code includes.
*
*   `_common` marks commonality of any kind - across several modules, across the
* two languages, or both. table_common.h is common in both ways at once: it is
* compiled by C and by C++, and it serves table, fixed_table and the overlay
* siblings from one declaration. vector_common.h is common the other way,
* serving dj_vector and d_vector_s within C. One convention, one meaning.
*
*   C++ DOES NOT INCLUDE THIS FILE.  D_TABLE_PUSH_ROW below is a C99 compound
* literal, which ISO C++ has no equivalent for: including this header from C++
* is quiet (the macro is unexpanded), but USING that macro is an error under
* -pedantic-errors and a non-portable GNU extension without it - measured,
* not assumed.  The C++ face needs none of this: it takes table_common.h's
* statuses, and keeps its cells and its operations itself.
*
*   NO table.c.  Everything here is a macro or a D_INLINE function, and
* D_INLINE is `static inline` in C, so this header exports no external symbol
* and needs no translation unit.
*
*   WHAT C GETS INSTEAD OF TEMPLATES.  C does not get templates, and no macro
* tower should pretend otherwise (goals 11).  What C does get is the same core
* objects and the same algebra over them, plus two conveniences that cost
* nothing at run time:
*
*     D_TABLE_DECLARE_TYPED(prefix, type) generates a family of `static
*   inline`
*                                          wrappers that forward to the kernel
*                                          with the cell size supplied and the
*                                          void* cast away.  Typed at the call
*                                          site, identical machine code.
*     D_TABLE_CELL(t, type, r, c) the same thing for a caller who does
*                                          not want a generated family.
*
*   These GENERATE nothing new.  Every wrapper is one forwarding call, so the
* Cost law holds by inspection: there is no state, no indirection, and (at any
* optimisation level above -O0) no call.
*
*   The allocator is still the caller's. d_table_alloc_stdlib is the one place
* in the module where malloc is named, it is opt-in, and it is a plain value a
* caller passes or does not. A freestanding build turns it off and loses nothing
* but the convenience.
*
*   PORTABILITY:
*   C99 baseline. The _Generic tier (D_TABLE_CELL_SIZE_OF) is C11 and degrades
* to sizeof, which is what it would have computed anyway.
*
* HOW TO USE
* ----------
*   Include table.h for the C face of the table: its macros and generated
* functions declare a typed table over the carrier (table_carrier.h), so a
* caller writes cells, rows and columns by name.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_TABLE_STDLIB_ALLOC (cfg_table.h, default 1) offers the realloc-backed
* allocation strategy; a freestanding build sets it to 0 and supplies its own.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/table/table.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.01
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONFIGURATION
    -------------
2.  D_TABLE_ALLOC_STDLIB
    --------------------
    1.  d_table_internal_stdlib_realloc
    2.  d_table_internal_stdlib_free
    3.  dj_table_alloc
3.  CELL ACCESS MACROS
    ------------------
    1.  D_TABLE_CELL_SIZE_OF
    2.  D_TABLE_EMPTY_OF
    3.  D_TABLE_OVER
    4.  D_TABLE_CELL
    5.  D_TABLE_CELL_CONST
    6.  D_TABLE_AT
    7.  D_TABLE_VALUE
    8.  D_TABLE_ROW_OF
    9.  D_TABLE_PUSH_ROW
4.  D_TABLE_DECLARE_TYPED
    ---------------------
    1.  D_TABLE_DECLARE_TYPED
5.  ITERATION MACROS
    ----------------
    1.  D_TABLE_FOR_EACH_ROW
    2.  D_TABLE_FOR_EACH_COLUMN
    3.  D_TABLE_FOR_EACH_CELL
*/

#ifndef DJINTERP_C_CONTAINER_TABLE_H
#define DJINTERP_C_CONTAINER_TABLE_H 1

// djinterp
#include "./table_common.h"   // dj_table_status
#include "./table_domain.h"   // d_table_index_of, d_table_index_storable
#include "./table_carrier.h"  // dj_table_alloc, d_table_empty_of, d_table_over
#include "./table_layout.h"   // dj_table_layout
#include "./table_overlay.h"  // D_TABLE_RESTRICTION_MULTIPLICITY

#if D_CFG_IS_ON(D_CFG_TABLE_STDLIB_ALLOC)
    // std
    #include <stdlib.h>  // size_t, realloc, free
#endif


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONFIGURATION
//==============================================================================
//   D_CFG_TABLE_STDLIB_ALLOC, which offers the realloc/free strategy below, is
// resolved in config/c/container/table/cfg_table.h (through table_common.h).


//==============================================================================
// 2.  D_TABLE_ALLOC_STDLIB
//==============================================================================

#if D_CFG_IS_ON(D_CFG_TABLE_STDLIB_ALLOC)

// 2.1
/**
 * @brief The reallocate hook of the stdlib strategy.
 *
 * @param[in,out] _context   the strategy's context, unused.
 * @param[in,out] _block     the block; NULL to allocate.
 * @param[in]     _old_size  the block's size now, in bytes.
 * @param[in]     _new_size  the size wanted, in bytes.
 * @return realloc's answer: the block, moved or grown, or NULL when it fails.
 */
D_INLINE
void*
d_table_internal_stdlib_realloc(
    void*  _context,
    void*  _block,
    size_t _old_size,
    size_t _new_size
)
{
    (void)_context;
    (void)_old_size;

    return realloc(_block,
                   _new_size);
}

// 2.2
/**
 * @brief The release hook of the stdlib strategy.
 *
 * @param[in,out] _context  the strategy's context, unused.
 * @param[in,out] _block    the block; NULL does nothing.
 * @param[in]     _size     the block's size, unused.
 */
D_INLINE
void
d_table_internal_stdlib_free(
    void*  _context,
    void*  _block,
    size_t _size
)
{
    (void)_context;
    (void)_size;

    free(_block);

    return;
}

// 2.3
/**
 * @brief The storage strategy backed by realloc and free.
 *
 * @note The one place this module names the standard allocator, and it names it
 *       only because the caller asked for it by writing this call.
 *
 * @return the strategy.
 */
D_NODISCARD D_INLINE
struct dj_table_alloc
d_table_alloc_stdlib(void)
{
    struct dj_table_alloc result = {
        d_table_internal_stdlib_realloc,  // reallocate
        d_table_internal_stdlib_free,     // release
        NULL                              // context
    };

    return result;
}

#endif  // D_CFG_TABLE_STDLIB_ALLOC


//==============================================================================
// 3.  CELL ACCESS MACROS
//==============================================================================

// 3.1
// D_TABLE_CELL_SIZE_OF
//   macro: the cell width to declare a table of _type with. A cast of sizeof,
// so it is a constant expression in every tier.
#define D_TABLE_CELL_SIZE_OF(_type)         sizeof(_type)

// 3.2
// D_TABLE_EMPTY_OF
//   macro: an empty table of _cols columns holding cells of _type.
#define D_TABLE_EMPTY_OF(_type, _cols)                                         \
    d_table_empty_of((size_t)(_cols), D_TABLE_CELL_SIZE_OF(_type))

// 3.3
// D_TABLE_OVER
//   macro: a table of _type laid over the caller's buffer.
#define D_TABLE_OVER(_type, _cells, _rows, _cols)                              \
    d_table_over((void*)(_cells),                                              \
                 (size_t)(_rows),                                              \
                 (size_t)(_cols),                                              \
                 D_TABLE_CELL_SIZE_OF(_type),                                  \
                 (size_t)(_rows))

// 3.4
// D_TABLE_CELL
//   macro: a _type* to the cell at (_r, _c), unchecked. The caller has
// established validity with d_table_contains.
#define D_TABLE_CELL(_table, _type, _r, _c)                                    \
    ((_type*)d_table_cell((_table), (size_t)(_r), (size_t)(_c)))

// 3.5
// D_TABLE_CELL_CONST
//   macro: a const _type* to the cell at (_r, _c), unchecked.
#define D_TABLE_CELL_CONST(_table, _type, _r, _c)                              \
    ((const _type*)d_table_cell_const((_table), (size_t)(_r), (size_t)(_c)))

// 3.6
// D_TABLE_AT
//   macro: a _type* to the cell at (_r, _c), or NULL when the index is outside
// I_T - the checked access, typed.
#define D_TABLE_AT(_table, _type, _r, _c)                                      \
    ((_type*)d_table_at((_table), (size_t)(_r), (size_t)(_c)))

// 3.7
// D_TABLE_VALUE
//   macro: the value of the cell at (_r, _c), unchecked.
#define D_TABLE_VALUE(_table, _type, _r, _c)                                   \
    (*D_TABLE_CELL_CONST((_table), _type, (_r), (_c)))

// 3.8
// D_TABLE_ROW_OF
//   macro: a _type* to the first cell of the rank-1 subtable T[_r].
#define D_TABLE_ROW_OF(_table, _type, _r)                                      \
    ((_type*)d_table_row((_table), (size_t)(_r)))

#if D_ENV_PP_HAS_VARIADIC_MACROS
D_ENV_PP_VARIADIC_QUIET_BEGIN

// 3.9
// D_TABLE_PUSH_ROW
//   macro: append a row written as a braced initialiser, e.g.
//     D_TABLE_PUSH_ROW(&t, int, &alloc, {1, 2, 3}); The width is deduced from
// the literal, so a row of the wrong length is a SHAPE error at run time
// rather than a silent truncation. C99 compound literal; the array's lifetime
// is the enclosing block, which outlives the call.
#define D_TABLE_PUSH_ROW(_table, _type, _alloc, ...)                           \
    d_table_push_row(                                                          \
        (_table),                                                              \
        (const void*)((const _type[])__VA_ARGS__),                             \
        (sizeof((const _type[])__VA_ARGS__) / sizeof(_type)),                  \
        (_alloc))

D_ENV_PP_VARIADIC_QUIET_END
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS


//==============================================================================
// 4.  D_TABLE_DECLARE_TYPED
//==============================================================================

// 4.1
// D_TABLE_DECLARE_TYPED
//   macro: generate a typed wrapper family over the kernel for cells of _type,
// every name carrying _prefix. The generated functions are the C answer to
// what C++ spells DTable<_type>: the same objects, the same algebra, the type
// restored at the call site, and no state of their own.
//
//     D_TABLE_DECLARE_TYPED(d_int_table, int)
//
//     struct dj_table t = d_int_table_empty(3);
//     d_int_table_push(&t, row, 3, &alloc);
//     int v = d_int_table_get(&t, 1, 2); The table is still a struct dj_table
// - the family adds no type, so a typed
// call site and an untyped one interoperate, and the lowered form stays the
// one the interpreter and the wire format already know.
#define D_TABLE_DECLARE_TYPED(_prefix, _type)                                  \
                                                                               \
    D_NODISCARD D_INLINE struct dj_table                                       \
    _prefix##_empty(size_t _cols)                                              \
    {                                                                          \
        return d_table_empty_of(_cols, D_TABLE_CELL_SIZE_OF(_type));           \
    }                                                                          \
                                                                               \
    D_NODISCARD D_INLINE struct dj_table                                       \
    _prefix##_over(_type* _cells,                                              \
                   size_t _rows,                                               \
                   size_t _cols)                                               \
    {                                                                          \
        return d_table_over2((void*)_cells, _rows, _cols,                      \
                             D_TABLE_CELL_SIZE_OF(_type), _rows);              \
    }                                                                          \
                                                                               \
    D_NODISCARD D_INLINE _type                                                 \
    _prefix##_get(const struct dj_table* _table,                               \
                  size_t                _row,                                  \
                  size_t                _col)                                  \
    {                                                                          \
        return *(const _type*)d_table_cell_const(_table, _row, _col);          \
    }                                                                          \
                                                                               \
    D_INLINE enum dj_table_status                                              \
    _prefix##_set(struct dj_table* _table,                                     \
                  size_t          _row,                                        \
                  size_t          _col,                                        \
                  _type           _value)                                      \
    {                                                                          \
        return d_table_set(_table, _row, _col, (const void*)&_value);          \
    }                                                                          \
                                                                               \
    D_NODISCARD D_INLINE _type*                                                \
    _prefix##_at(struct dj_table* _table,                                      \
                 size_t          _row,                                         \
                 size_t          _col)                                         \
    {                                                                          \
        return (_type*)d_table_at(_table, _row, _col);                         \
    }                                                                          \
                                                                               \
    D_NODISCARD D_INLINE _type*                                                \
    _prefix##_row(struct dj_table* _table,                                     \
                  size_t          _row)                                        \
    {                                                                          \
        return (_type*)d_table_row(_table, _row);                              \
    }                                                                          \
                                                                               \
    D_INLINE enum dj_table_status                                              \
    _prefix##_push(struct dj_table*             _table,                        \
                   const _type*                _cells,                         \
                   size_t                      _width,                         \
                   const struct dj_table_alloc* _alloc)                        \
    {                                                                          \
        return d_table_push_row(_table, (const void*)_cells,                   \
                                _width, _alloc);                               \
    }                                                                          \
                                                                               \
    D_INLINE enum dj_table_status                                              \
    _prefix##_fill(struct dj_table* _table,                                    \
                   _type           _value)                                     \
    {                                                                          \
        return d_table_fill(_table, (const void*)&_value);                     \
    }                                                                          \
                                                                               \
    D_NODISCARD D_INLINE const _type*                                          \
    _prefix##_resolve(const struct dj_table*        _table,                    \
                      const struct dj_table_layout* _layout,                   \
                      size_t                       _row,                       \
                      size_t                       _col)                       \
    {                                                                          \
        return (const _type*)d_table_resolve(_table, _layout, _row, _col);     \
    }


//==============================================================================
// 5.  ITERATION MACROS
//==============================================================================

// 5.1
// D_TABLE_FOR_EACH_ROW
//   macro: sweep the rows in order, binding _r to each row index. The row
// order is the first coordinate of the lexicographic order.
#define D_TABLE_FOR_EACH_ROW(_table, _r)                                       \
    for ((_r) = 0; (_r) < (size_t)(_table)->rows; ++(_r))

// 5.2
// D_TABLE_FOR_EACH_COLUMN
//   macro: sweep the columns in order, binding _c to each column index.
#define D_TABLE_FOR_EACH_COLUMN(_table, _c)                                    \
    for ((_c) = 0; (_c) < (size_t)(_table)->cols; ++(_c))

// 5.3
// D_TABLE_FOR_EACH_CELL
//   macro: sweep every atomic position in the table's own order - row-major,
// which is the lexicographic order on multi-indices. Binds _r and _c.
#define D_TABLE_FOR_EACH_CELL(_table, _r, _c)                                  \
    D_TABLE_FOR_EACH_ROW((_table), (_r))                                       \
        D_TABLE_FOR_EACH_COLUMN((_table), (_c))

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_TABLE_H
