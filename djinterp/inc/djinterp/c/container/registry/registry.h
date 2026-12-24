/*******************************************************************************
* djinterp [container]                                                registry.h
*
*   A generic registry for storing and retrieving user-defined row structures
* by string key. The core is a simple array of user-defined structs with a
* separate sorted lookup array containing all keys and aliases for binary
* search access.
*   The user defines their own row structure; the first member MUST be a
* `const char*` key used for lookup.
*
* HOW TO USE
* ----------
*   Include registry.h to store rows a caller defines and find them by key or
* alias: d_registry_new (or _from_array) makes a registry over a row type;
* d_registry_add_rows, d_registry_add_alias and their remove calls change it;
* d_registry_get, d_registry_contains and d_registry_count read it.
*
* OPTIONS
* -------
*   A registry's flags, given when it is made, choose its own behaviour:
* case-insensitive keys, and all-or-nothing or partial batches.
*
* CONFIGURATION
* -------------
*   D_CFG_CONTAINER_BATCH_ATOMIC (cfg_container.h, default 1): a batch of rows
* or aliases that fails partway changes nothing; at 0 it keeps what it added. A
* registry's flags and a call's mode choose for themselves.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/registry/registry.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.12.16
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS AND DEFAULT VALUES
    ----------------------------
2.  KEY EXTRACTION
    --------------
    1.  D_REGISTRY_ROW_KEY
3.  FLAG DEFINITIONS
    ----------------
    1.  dj_registry_flag
    2.  D_REGISTRY_FLAG_DEFAULT
4.  FLAG MANIPULATION MACROS
    ------------------------
    1.  D_REGISTRY_HAS_FLAG
    2.  D_REGISTRY_SET_FLAG
    3.  D_REGISTRY_CLEAR_FLAG
5.  SEMANTIC CHECK MACROS
    ---------------------
    1.  D_REGISTRY_IS_CASE_INSENSITIVE
    2.  D_REGISTRY_IS_FROZEN
    3.  D_REGISTRY_OWNS_ROWS
6.  FUNCTION POINTER TYPES
    ----------------------
    1.  fn_registry_row_free
    2.  fn_registry_row_visitor
    3.  fn_registry_row_predicate
7.  CORE STRUCTURES
    ---------------
    1.  dj_registry_lookup_entry
    2.  dj_registry
    3.  dj_registry_iterator
8.  STATIC TABLE GENERATION MACROS
    ------------------------------
    1.  D_REGISTRY_TABLE
    2.  D_REGISTRY_TABLE_COUNT
    3.  D_REGISTRY_LOOKUP_ENTRY
    4.  D_REGISTRY_LOOKUP_COUNT
    5.  D_REGISTRY_STATIC_INIT
9.  AUTOMATIC LOOKUP GENERATION MACROS
    ----------------------------------
    1.  D_INTERNAL_REGISTRY_KEY_ENTRY
    2.  D_REGISTRY_GEN_LOOKUP_1
    3.  D_REGISTRY_GEN_LOOKUP_2
    4.  D_REGISTRY_GEN_LOOKUP_3
    5.  D_REGISTRY_GEN_LOOKUP_4
    6.  D_REGISTRY_GEN_LOOKUP_5
    7.  D_REGISTRY_GEN_LOOKUP_6
    8.  D_REGISTRY_GEN_LOOKUP_7
    9.  D_REGISTRY_GEN_LOOKUP_8
    10. D_REGISTRY_GEN_LOOKUP_9
    11. D_REGISTRY_GEN_LOOKUP_10
    12. D_REGISTRY_GEN_LOOKUP_11
    13. D_REGISTRY_GEN_LOOKUP_12
    14. D_REGISTRY_GEN_LOOKUP_13
    15. D_REGISTRY_GEN_LOOKUP_14
    16. D_REGISTRY_GEN_LOOKUP_15
    17. D_REGISTRY_GEN_LOOKUP_16
    18. D_REGISTRY_GEN_LOOKUP_17
    19. D_REGISTRY_GEN_LOOKUP_18
    20. D_REGISTRY_GEN_LOOKUP_19
    21. D_REGISTRY_GEN_LOOKUP_20
    22. D_REGISTRY_GEN_LOOKUP_21
    23. D_REGISTRY_GEN_LOOKUP_22
    24. D_REGISTRY_GEN_LOOKUP_23
    25. D_REGISTRY_GEN_LOOKUP_24
    26. D_REGISTRY_GEN_LOOKUP_25
    27. D_REGISTRY_GEN_LOOKUP_26
    28. D_REGISTRY_GEN_LOOKUP_27
    29. D_REGISTRY_GEN_LOOKUP_28
    30. D_REGISTRY_GEN_LOOKUP_29
    31. D_REGISTRY_GEN_LOOKUP_30
    32. D_REGISTRY_GEN_LOOKUP_31
    33. D_REGISTRY_GEN_LOOKUP_32
    34. D_REGISTRY_AUTO_LOOKUP
10. COMPLETE REGISTRY DEFINITION MACROS
    -----------------------------------
    1.  D_REGISTRY_DEFINE_WITH_ALIASES
    2.  D_REGISTRY_INIT
11. ALIAS DEFINITION MACROS
    -----------------------
    1.  D_REGISTRY_ALIAS
12. ROW ACCESS MACROS
    -----------------
    1.  D_REGISTRY_ROW_AT
    2.  D_REGISTRY_GET
    3.  D_REGISTRY_GET_VALUE
    4.  D_REGISTRY_FOREACH
    5.  D_REGISTRY_FOREACH_FILTERED
13. CONSTRUCTOR FUNCTIONS
    ---------------------
    1.  Creation and initialization
         1.  d_registry_new
         2.  d_registry_new_with_capacity
         3.  d_registry_new_copy
         4.  d_registry_new_from_array
14. PRIMARY LOOKUP FUNCTION
    -----------------------
    1.  d_registry_get
15. ROW MANIPULATION FUNCTIONS
    --------------------------
    1.  Adding rows
         1.  d_registry_add
         2.  d_registry_add_rows
         3.  d_registry_add_rows_with
         4.  d_registry_set
    2.  Removing rows
         1.  d_registry_remove
         2.  d_registry_remove_at
         3.  d_registry_clear
16. ALIAS FUNCTIONS
    ---------------
    1.  Insertion and removal
         1.  d_registry_add_alias
         2.  d_registry_add_aliases
         3.  d_registry_add_aliases_with
         4.  d_registry_remove_alias
         5.  d_registry_clear_aliases
         6.  d_registry_alias_count
17. QUERY FUNCTIONS
    ---------------
    1.  Capacity and state queries
         1.  d_registry_contains
         2.  d_registry_index_of
         3.  d_registry_at
         4.  d_registry_count
         5.  d_registry_capacity
         6.  d_registry_is_empty
18. LOOKUP MAINTENANCE FUNCTIONS
    ----------------------------
    1.  d_registry_rebuild_lookup
    2.  d_registry_sort_lookup
19. ITERATOR FUNCTIONS
    ------------------
    1.  Creation and initialization
         1.  d_registry_iterator_new
         2.  d_registry_iterator_filtered
    2.  Capacity and state queries
         1.  d_registry_iterator_has_next
         2.  d_registry_iterator_next
         3.  d_registry_iterator_reset
    3.  Callback-based iteration
         1.  d_registry_foreach
         2.  d_registry_foreach_if
20. UTILITY FUNCTIONS
    -----------------
    1.  Operations
         1.  d_registry_reserve
         2.  d_registry_reserve_lookup
         3.  d_registry_shrink_to_fit
         4.  d_registry_freeze
         5.  d_registry_thaw
    2.  Get all keys (including aliases)
         1.  d_registry_get_all_keys
21. DESTRUCTOR FUNCTIONS
    --------------------
    1.  Destruction
         1.  d_registry_free
22. INTERNAL COMPARISON FUNCTION
    ----------------------------
    1.  d_registry_lookup_compare
    2.  d_registry_lookup_compare_nocase
    3.  d_internal_registry_row
*/

#ifndef DJINTERP_C_CONTAINER_REGISTRY_H
#define DJINTERP_C_CONTAINER_REGISTRY_H 1

// std
#include <ctype.h>   // tolower
#include <stdarg.h>  // va_list, va_start
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // size_t, NULL
#include <string.h>  // strcmp, memset, memcpy (the source's)
// djinterp
#include "../../djinterp.h"        // framework root
#include "../../memory/dmemory.h"  // d_memcpy_s, d_memdup
#include "../container.h"          // dj_container_batch
#include "../container_codes.h"    // dj_container_status_t
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint8_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS AND DEFAULT VALUES
//==============================================================================

#ifndef D_REGISTRY_DEFAULT_CAPACITY
    // D_REGISTRY_DEFAULT_CAPACITY
    //   constant: the default initial capacity for a new registry.
    #define D_REGISTRY_DEFAULT_CAPACITY 32
#endif  // D_REGISTRY_DEFAULT_CAPACITY

#ifndef D_REGISTRY_GROWTH_FACTOR
    // D_REGISTRY_GROWTH_FACTOR
    //   constant: multiplicative factor when growing registry capacity.
    #define D_REGISTRY_GROWTH_FACTOR 2
#endif  // D_REGISTRY_GROWTH_FACTOR


//==============================================================================
// 2.  KEY EXTRACTION
//==============================================================================

// 2.1
// D_REGISTRY_ROW_KEY
//   macro: extracts the key from a row pointer, assuming the first member of
// the row struct is a `const char*`.
#define D_REGISTRY_ROW_KEY(row_ptr)                                            \
    (*((const char* const*)(row_ptr)))


//==============================================================================
// 3.  FLAG DEFINITIONS
//==============================================================================

// 3.1
// dj_registry_flag
//   enum: flags for registry-wide configuration and behavior.
enum dj_registry_flag
{
    D_REGISTRY_FLAG_NONE             = 0x00,
    D_REGISTRY_FLAG_CASE_INSENSITIVE = 0x01,  // key comparisons ignore case
    D_REGISTRY_FLAG_OWNS_ROWS        = 0x02,  // registry frees row memory
    D_REGISTRY_FLAG_STATIC_ROWS      = 0x04,  // rows are static, never free
    D_REGISTRY_FLAG_SORTED           = 0x08,  // rows maintained in key order
    D_REGISTRY_FLAG_FROZEN           = 0x10,  // no modifications allowed
    D_REGISTRY_FLAG_BATCH_ATOMIC     = 0x20,  // a batch is all or nothing
    D_REGISTRY_FLAG_BATCH_PARTIAL    = 0x40   // a batch keeps what it added
};

//   A batch call given D_CONTAINER_BATCH_DEFAULT reads the two batch flags:
// BATCH_ATOMIC, then BATCH_PARTIAL; with neither, the knob
// D_CFG_CONTAINER_BATCH_ATOMIC (cfg_container.h) decides.

// 3.2
// D_REGISTRY_FLAG_DEFAULT
//   constant: default flags for newly created registries.
#define D_REGISTRY_FLAG_DEFAULT  D_REGISTRY_FLAG_NONE


//==============================================================================
// 4.  FLAG MANIPULATION MACROS
//==============================================================================

// 4.1
// D_REGISTRY_HAS_FLAG
//   macro: checks if the registry has a specific flag set.
#define D_REGISTRY_HAS_FLAG(registry, flag)                                    \
    (((registry)->flags & (flag)) == (flag))

// 4.2
// D_REGISTRY_SET_FLAG
//   macro: sets a specific flag on the registry.
#define D_REGISTRY_SET_FLAG(registry, flag)                                    \
    ((registry)->flags |= (flag))

// 4.3
// D_REGISTRY_CLEAR_FLAG
//   macro: clears a specific flag on the registry.
#define D_REGISTRY_CLEAR_FLAG(registry, flag)                                  \
    ((registry)->flags &= ~(flag))


//==============================================================================
// 5.  SEMANTIC CHECK MACROS
//==============================================================================

// 5.1
// D_REGISTRY_IS_CASE_INSENSITIVE
//   macro: checks if the registry uses case-insensitive key comparisons.
#define D_REGISTRY_IS_CASE_INSENSITIVE(registry)                               \
    D_REGISTRY_HAS_FLAG(registry, D_REGISTRY_FLAG_CASE_INSENSITIVE)

// 5.2
// D_REGISTRY_IS_FROZEN
//   macro: checks if the registry is frozen (read-only).
#define D_REGISTRY_IS_FROZEN(registry)                                         \
    D_REGISTRY_HAS_FLAG(registry, D_REGISTRY_FLAG_FROZEN)

// 5.3
// D_REGISTRY_OWNS_ROWS
//   macro: checks if the registry owns (and will free) row memory.
#define D_REGISTRY_OWNS_ROWS(registry)                                         \
    D_REGISTRY_HAS_FLAG(registry, D_REGISTRY_FLAG_OWNS_ROWS)


//==============================================================================
// 6.  FUNCTION POINTER TYPES
//==============================================================================

// 6.1
// fn_registry_row_free
//   typedef: function pointer for freeing a user's row structure.
typedef void (*fn_registry_row_free)(void* _row);

// 6.2
// fn_registry_row_visitor
//   typedef: function pointer for visiting rows during iteration. Return false
// to stop iteration early.
typedef bool (*fn_registry_row_visitor)(void* _row,
                                        void* _context);

// 6.3
// fn_registry_row_predicate
//   typedef: function pointer for filtering rows. Returns true if the row
// matches the predicate.
typedef bool (*fn_registry_row_predicate)(const void* _row,
                                          const void* _context);


//==============================================================================
// 7.  CORE STRUCTURES
//==============================================================================

// 7.1
// dj_registry_lookup_entry
//   struct: internal entry in the lookup array mapping a key or alias string
// to a row index.
struct dj_registry_lookup_entry
{
    const char* key;        // key or alias string
    size_t      row_index;  // index into the rows array
};

// 7.2
// dj_registry
//   struct: the main registry container. Stores user-defined rows in a simple
// array with a separate sorted lookup array for binary search by key/alias.
struct dj_registry
{
    void*                            rows;             // the user row structs
    size_t                           row_size;         // size of a user row
    size_t                           count;            // number of rows
    size_t                           capacity;         // allocated row capacity
    struct dj_registry_lookup_entry* lookup;           // sorted key/alias array
    size_t                           lookup_count;     // entries in lookup
    size_t                           lookup_capacity;  // lookup slots allocated
    uint8_t                          flags;            // registry-wide flags
    fn_registry_row_free             row_free;         // optional destructor
};

// 7.3
// dj_registry_iterator
//   struct: iterator for traversing registry entries with optional filtering.
struct dj_registry_iterator
{
    struct dj_registry*       registry;     // registry being iterated
    size_t                    current;      // current row index
    fn_registry_row_predicate filter;       // optional filter predicate
    const void*               filter_ctx;   // filter context
};


//==============================================================================
// 8.  STATIC TABLE GENERATION MACROS
//==============================================================================

D_ENV_PP_VARIADIC_QUIET_BEGIN

#if D_ENV_PP_HAS_VARIADIC_MACROS
// D_REGISTRY_ROW
//   macro: declares a single row entry for use in D_REGISTRY_TABLE. Usage:
// D_REGISTRY_ROW("key", value1, value2, ...)
#define D_REGISTRY_ROW(...) { __VA_ARGS__ }

// 8.1
// D_REGISTRY_TABLE
//   macro: declares and initializes a static array of row structs. Usage:
// D_REGISTRY_TABLE(my_rows, struct my_row_type,
//       D_REGISTRY_ROW("key1", val1, val2),
//       D_REGISTRY_ROW("key2", val3, val4) );
#define D_REGISTRY_TABLE(name, row_type, ...)                                  \
    static row_type name[] = { __VA_ARGS__ }
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

// 8.2
// D_REGISTRY_TABLE_COUNT
//   macro: gets the count of rows in a static table.
#define D_REGISTRY_TABLE_COUNT(table)                                          \
    (sizeof(table) / sizeof((table)[0]))

// 8.3
// D_REGISTRY_LOOKUP_ENTRY
//   macro: declares a single lookup entry for use in D_REGISTRY_LOOKUP_TABLE.
#define D_REGISTRY_LOOKUP_ENTRY(key_str, idx)                                  \
    { .key = (key_str), .row_index = (idx) }

#if D_ENV_PP_HAS_VARIADIC_MACROS
// D_REGISTRY_LOOKUP_TABLE
//   macro: declares and initializes a static lookup array. Entries should be
// in sorted order by key for binary search. Usage:
// D_REGISTRY_LOOKUP_TABLE(my_lookup,
//       D_REGISTRY_LOOKUP_ENTRY("alias1", 0),
//       D_REGISTRY_LOOKUP_ENTRY("key1", 0),
//       D_REGISTRY_LOOKUP_ENTRY("key2", 1) );
#define D_REGISTRY_LOOKUP_TABLE(name, ...)                                     \
    static struct dj_registry_lookup_entry name[] = { __VA_ARGS__ }
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

// 8.4
// D_REGISTRY_LOOKUP_COUNT
//   macro: gets the count of entries in a static lookup table.
#define D_REGISTRY_LOOKUP_COUNT(lookup)                                        \
    (sizeof(lookup) / sizeof((lookup)[0]))

// 8.5
// D_REGISTRY_STATIC_INIT
//   macro: initializes a dj_registry struct from static tables. Usage: struct
// dj_registry reg = D_REGISTRY_STATIC_INIT(
//       my_rows, sizeof(struct my_row), my_lookup );
#define D_REGISTRY_STATIC_INIT(rows_table, row_sz, lookup_table)               \
    {                                                                          \
        .rows            = (void*)(rows_table),                                \
        .row_size        = (row_sz),                                           \
        .count           = D_REGISTRY_TABLE_COUNT(rows_table),                 \
        .capacity        = D_REGISTRY_TABLE_COUNT(rows_table),                 \
        .lookup          = (lookup_table),                                     \
        .lookup_count    = D_REGISTRY_LOOKUP_COUNT(lookup_table),              \
        .lookup_capacity = D_REGISTRY_LOOKUP_COUNT(lookup_table),              \
        .flags           = D_REGISTRY_FLAG_STATIC_ROWS,                        \
        .row_free        = NULL                                                \
    }


//==============================================================================
// 9.  AUTOMATIC LOOKUP GENERATION MACROS
//==============================================================================

// 9.1
// D_INTERNAL_REGISTRY_KEY_ENTRY
//   macro: internal helper to generate a lookup entry from a row.
#define D_INTERNAL_REGISTRY_KEY_ENTRY(row_table, idx)                          \
    { .key = D_REGISTRY_ROW_KEY(&(row_table)[idx]), .row_index = (idx) }

// 9.2
// D_REGISTRY_GEN_LOOKUP_1
//   macro: the first of a chain of 32: D_REGISTRY_GEN_LOOKUP_<n> expands to a
// comma-separated list of the first `n` key entries of the rows table `t`, each
// stage calling the one below it, so a lookup table of any size up to 32 is
// generated without a variadic recursion helper. This one gives the entry for
// row 0.
#define D_REGISTRY_GEN_LOOKUP_1(t)  D_INTERNAL_REGISTRY_KEY_ENTRY(t, 0)

// 9.3
// D_REGISTRY_GEN_LOOKUP_2
//   macro: the first 2 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_1's, then row 1's.
#define D_REGISTRY_GEN_LOOKUP_2(t)                                             \
    D_REGISTRY_GEN_LOOKUP_1(t),  D_INTERNAL_REGISTRY_KEY_ENTRY(t, 1)

// 9.4
// D_REGISTRY_GEN_LOOKUP_3
//   macro: the first 3 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_2's, then row 2's.
#define D_REGISTRY_GEN_LOOKUP_3(t)                                             \
    D_REGISTRY_GEN_LOOKUP_2(t),  D_INTERNAL_REGISTRY_KEY_ENTRY(t, 2)

// 9.5
// D_REGISTRY_GEN_LOOKUP_4
//   macro: the first 4 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_3's, then row 3's.
#define D_REGISTRY_GEN_LOOKUP_4(t)                                             \
    D_REGISTRY_GEN_LOOKUP_3(t),  D_INTERNAL_REGISTRY_KEY_ENTRY(t, 3)

// 9.6
// D_REGISTRY_GEN_LOOKUP_5
//   macro: the first 5 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_4's, then row 4's.
#define D_REGISTRY_GEN_LOOKUP_5(t)                                             \
    D_REGISTRY_GEN_LOOKUP_4(t),  D_INTERNAL_REGISTRY_KEY_ENTRY(t, 4)

// 9.7
// D_REGISTRY_GEN_LOOKUP_6
//   macro: the first 6 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_5's, then row 5's.
#define D_REGISTRY_GEN_LOOKUP_6(t)                                             \
    D_REGISTRY_GEN_LOOKUP_5(t),  D_INTERNAL_REGISTRY_KEY_ENTRY(t, 5)

// 9.8
// D_REGISTRY_GEN_LOOKUP_7
//   macro: the first 7 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_6's, then row 6's.
#define D_REGISTRY_GEN_LOOKUP_7(t)                                             \
    D_REGISTRY_GEN_LOOKUP_6(t),  D_INTERNAL_REGISTRY_KEY_ENTRY(t, 6)

// 9.9
// D_REGISTRY_GEN_LOOKUP_8
//   macro: the first 8 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_7's, then row 7's.
#define D_REGISTRY_GEN_LOOKUP_8(t)                                             \
    D_REGISTRY_GEN_LOOKUP_7(t),  D_INTERNAL_REGISTRY_KEY_ENTRY(t, 7)

// 9.10
// D_REGISTRY_GEN_LOOKUP_9
//   macro: the first 9 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_8's, then row 8's.
#define D_REGISTRY_GEN_LOOKUP_9(t)                                             \
    D_REGISTRY_GEN_LOOKUP_8(t),  D_INTERNAL_REGISTRY_KEY_ENTRY(t, 8)

// 9.11
// D_REGISTRY_GEN_LOOKUP_10
//   macro: the first 10 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_9's, then row 9's.
#define D_REGISTRY_GEN_LOOKUP_10(t)                                            \
    D_REGISTRY_GEN_LOOKUP_9(t),  D_INTERNAL_REGISTRY_KEY_ENTRY(t, 9)

// 9.12
// D_REGISTRY_GEN_LOOKUP_11
//   macro: the first 11 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_10's, then row 10's.
#define D_REGISTRY_GEN_LOOKUP_11(t)                                            \
    D_REGISTRY_GEN_LOOKUP_10(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 10)

// 9.13
// D_REGISTRY_GEN_LOOKUP_12
//   macro: the first 12 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_11's, then row 11's.
#define D_REGISTRY_GEN_LOOKUP_12(t)                                            \
    D_REGISTRY_GEN_LOOKUP_11(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 11)

// 9.14
// D_REGISTRY_GEN_LOOKUP_13
//   macro: the first 13 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_12's, then row 12's.
#define D_REGISTRY_GEN_LOOKUP_13(t)                                            \
    D_REGISTRY_GEN_LOOKUP_12(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 12)

// 9.15
// D_REGISTRY_GEN_LOOKUP_14
//   macro: the first 14 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_13's, then row 13's.
#define D_REGISTRY_GEN_LOOKUP_14(t)                                            \
    D_REGISTRY_GEN_LOOKUP_13(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 13)

// 9.16
// D_REGISTRY_GEN_LOOKUP_15
//   macro: the first 15 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_14's, then row 14's.
#define D_REGISTRY_GEN_LOOKUP_15(t)                                            \
    D_REGISTRY_GEN_LOOKUP_14(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 14)

// 9.17
// D_REGISTRY_GEN_LOOKUP_16
//   macro: the first 16 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_15's, then row 15's.
#define D_REGISTRY_GEN_LOOKUP_16(t)                                            \
    D_REGISTRY_GEN_LOOKUP_15(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 15)

// 9.18
// D_REGISTRY_GEN_LOOKUP_17
//   macro: the first 17 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_16's, then row 16's.
#define D_REGISTRY_GEN_LOOKUP_17(t)                                            \
    D_REGISTRY_GEN_LOOKUP_16(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 16)

// 9.19
// D_REGISTRY_GEN_LOOKUP_18
//   macro: the first 18 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_17's, then row 17's.
#define D_REGISTRY_GEN_LOOKUP_18(t)                                            \
    D_REGISTRY_GEN_LOOKUP_17(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 17)

// 9.20
// D_REGISTRY_GEN_LOOKUP_19
//   macro: the first 19 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_18's, then row 18's.
#define D_REGISTRY_GEN_LOOKUP_19(t)                                            \
    D_REGISTRY_GEN_LOOKUP_18(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 18)

// 9.21
// D_REGISTRY_GEN_LOOKUP_20
//   macro: the first 20 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_19's, then row 19's.
#define D_REGISTRY_GEN_LOOKUP_20(t)                                            \
    D_REGISTRY_GEN_LOOKUP_19(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 19)

// 9.22
// D_REGISTRY_GEN_LOOKUP_21
//   macro: the first 21 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_20's, then row 20's.
#define D_REGISTRY_GEN_LOOKUP_21(t)                                            \
    D_REGISTRY_GEN_LOOKUP_20(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 20)

// 9.23
// D_REGISTRY_GEN_LOOKUP_22
//   macro: the first 22 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_21's, then row 21's.
#define D_REGISTRY_GEN_LOOKUP_22(t)                                            \
    D_REGISTRY_GEN_LOOKUP_21(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 21)

// 9.24
// D_REGISTRY_GEN_LOOKUP_23
//   macro: the first 23 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_22's, then row 22's.
#define D_REGISTRY_GEN_LOOKUP_23(t)                                            \
    D_REGISTRY_GEN_LOOKUP_22(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 22)

// 9.25
// D_REGISTRY_GEN_LOOKUP_24
//   macro: the first 24 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_23's, then row 23's.
#define D_REGISTRY_GEN_LOOKUP_24(t)                                            \
    D_REGISTRY_GEN_LOOKUP_23(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 23)

// 9.26
// D_REGISTRY_GEN_LOOKUP_25
//   macro: the first 25 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_24's, then row 24's.
#define D_REGISTRY_GEN_LOOKUP_25(t)                                            \
    D_REGISTRY_GEN_LOOKUP_24(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 24)

// 9.27
// D_REGISTRY_GEN_LOOKUP_26
//   macro: the first 26 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_25's, then row 25's.
#define D_REGISTRY_GEN_LOOKUP_26(t)                                            \
    D_REGISTRY_GEN_LOOKUP_25(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 25)

// 9.28
// D_REGISTRY_GEN_LOOKUP_27
//   macro: the first 27 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_26's, then row 26's.
#define D_REGISTRY_GEN_LOOKUP_27(t)                                            \
    D_REGISTRY_GEN_LOOKUP_26(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 26)

// 9.29
// D_REGISTRY_GEN_LOOKUP_28
//   macro: the first 28 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_27's, then row 27's.
#define D_REGISTRY_GEN_LOOKUP_28(t)                                            \
    D_REGISTRY_GEN_LOOKUP_27(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 27)

// 9.30
// D_REGISTRY_GEN_LOOKUP_29
//   macro: the first 29 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_28's, then row 28's.
#define D_REGISTRY_GEN_LOOKUP_29(t)                                            \
    D_REGISTRY_GEN_LOOKUP_28(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 28)

// 9.31
// D_REGISTRY_GEN_LOOKUP_30
//   macro: the first 30 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_29's, then row 29's.
#define D_REGISTRY_GEN_LOOKUP_30(t)                                            \
    D_REGISTRY_GEN_LOOKUP_29(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 29)

// 9.32
// D_REGISTRY_GEN_LOOKUP_31
//   macro: the first 31 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_30's, then row 30's.
#define D_REGISTRY_GEN_LOOKUP_31(t)                                            \
    D_REGISTRY_GEN_LOOKUP_30(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 30)

// 9.33
// D_REGISTRY_GEN_LOOKUP_32
//   macro: the first 32 key entries of the rows table `t`:
// D_REGISTRY_GEN_LOOKUP_31's, then row 31's.
#define D_REGISTRY_GEN_LOOKUP_32(t)                                            \
    D_REGISTRY_GEN_LOOKUP_31(t), D_INTERNAL_REGISTRY_KEY_ENTRY(t, 31)

// 9.34
// D_REGISTRY_AUTO_LOOKUP
//   macro: generates an unsorted lookup table from a rows table. Note: the
// generated lookup is NOT sorted; call d_registry_sort_lookup() or use
// D_REGISTRY_DEFINE for automatic sorting at init. Usage: struct
// dj_registry_lookup_entry my_lookup[] = {
//       D_REGISTRY_AUTO_LOOKUP(my_rows, 5) };
#define D_REGISTRY_AUTO_LOOKUP(rows_table, n)                                  \
    D_CONCAT(D_REGISTRY_GEN_LOOKUP_, n)(rows_table)


//==============================================================================
// 10.  COMPLETE REGISTRY DEFINITION MACROS
//==============================================================================

#if D_ENV_PP_HAS_VARIADIC_MACROS
// D_REGISTRY_DEFINE
//   macro: defines a complete static registry with rows table, lookup table,
// and registry struct. The lookup table will need runtime sorting. Usage:
// D_REGISTRY_DEFINE(my_registry, struct my_row,
//       D_REGISTRY_ROW("zebra", 1, 2),
//       D_REGISTRY_ROW("apple", 3, 4),
//       D_REGISTRY_ROW("mango", 5, 6) ); // Then call:
// d_registry_rebuild_lookup(&my_registry);
#define D_REGISTRY_DEFINE(name, row_type, ...)                                 \
    static row_type D_CONCAT(name, _rows)[] = { __VA_ARGS__ };                 \
    static struct dj_registry_lookup_entry D_CONCAT(name, _lookup)[            \
        D_REGISTRY_TABLE_COUNT(D_CONCAT(name, _rows))];                        \
    static struct dj_registry name = {                                         \
        .rows            = (void*)D_CONCAT(name, _rows),                       \
        .row_size        = sizeof(row_type),                                   \
        .count           = D_REGISTRY_TABLE_COUNT(D_CONCAT(name, _rows)),      \
        .capacity        = D_REGISTRY_TABLE_COUNT(D_CONCAT(name, _rows)),      \
        .lookup          = D_CONCAT(name, _lookup),                            \
        .lookup_count    = 0,                                                  \
        .lookup_capacity = D_REGISTRY_TABLE_COUNT(D_CONCAT(name, _rows)),      \
        .flags           = D_REGISTRY_FLAG_STATIC_ROWS,                        \
        .row_free        = NULL                                                \
    }

// 10.1
// D_REGISTRY_DEFINE_WITH_ALIASES
//   macro: defines a registry with extra capacity for aliases in lookup.
#define D_REGISTRY_DEFINE_WITH_ALIASES(name, row_type, alias_extra, ...)       \
    static row_type D_CONCAT(name, _rows)[] = { __VA_ARGS__ };                 \
    static struct dj_registry_lookup_entry D_CONCAT(name, _lookup)[            \
        D_REGISTRY_TABLE_COUNT(D_CONCAT(name, _rows)) + (alias_extra)];        \
    static struct dj_registry name = {                                         \
        .rows            = (void*)D_CONCAT(name, _rows),                       \
        .row_size        = sizeof(row_type),                                   \
        .count           = D_REGISTRY_TABLE_COUNT(D_CONCAT(name, _rows)),      \
        .capacity        = D_REGISTRY_TABLE_COUNT(D_CONCAT(name, _rows)),      \
        .lookup          = D_CONCAT(name, _lookup),                            \
        .lookup_count    = 0,                                                  \
        .lookup_capacity = D_REGISTRY_TABLE_COUNT(D_CONCAT(name, _rows))       \
                           + (alias_extra),                                    \
        .flags           = D_REGISTRY_FLAG_STATIC_ROWS,                        \
        .row_free        = NULL                                                \
    }
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

// 10.2
// D_REGISTRY_INIT
//   macro: runtime initialization call for a D_REGISTRY_DEFINE'd registry.
// Populates and sorts the lookup table. Usage: D_REGISTRY_INIT(&my_registry);
#define D_REGISTRY_INIT(registry_ptr)                                          \
    d_registry_rebuild_lookup(registry_ptr)


//==============================================================================
// 11.  ALIAS DEFINITION MACROS
//==============================================================================

// 11.1
// D_REGISTRY_ALIAS
//   macro: defines an alias entry to be added at runtime. Usage:
// d_registry_add_alias(&reg, "primary_key", "my_alias");
#define D_REGISTRY_ALIAS(key, alias)                                           \
    { .key = (alias), .row_index = 0 }  // row_index set by add_alias

#if D_ENV_PP_HAS_VARIADIC_MACROS
// D_REGISTRY_ALIASES
//   macro: helper for defining multiple aliases for a key. Usage: const char*
// my_aliases[] = D_REGISTRY_ALIASES("alt1", "alt2", "alt3");
#define D_REGISTRY_ALIASES(...) { __VA_ARGS__, NULL }
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

D_ENV_PP_VARIADIC_QUIET_END


//==============================================================================
// 12.  ROW ACCESS MACROS
//==============================================================================

// 12.1
// D_REGISTRY_ROW_AT
//   macro: gets a pointer to the row at the specified index.
#define D_REGISTRY_ROW_AT(registry, index, row_type)                           \
    ((row_type*)((char*)(registry)->rows + ((index) * (registry)->row_size)))

// 12.2
// D_REGISTRY_GET
//   macro: looks up a row by key and casts it to row_type: the row, or NULL
// when the key is not there or the lookup was called wrongly. d_registry_get
// tells those two apart.
#define D_REGISTRY_GET(registry, key_str, row_type)                            \
    ((row_type*)d_internal_registry_row(registry, key_str))

// 12.3
// D_REGISTRY_GET_VALUE
//   macro: looks up a row by key and returns a specific field value. Evaluates
// to the field's default/zero value if not found.
#define D_REGISTRY_GET_VALUE(registry, key_str, row_type, field)               \
    (D_REGISTRY_GET(registry, key_str, row_type)                               \
        ? D_REGISTRY_GET(registry, key_str, row_type)->field                   \
        : (row_type){0}.field)

// 12.4
// D_REGISTRY_FOREACH
//   macro: iterates over all rows in the registry. Usage:
// D_REGISTRY_FOREACH(&reg, struct my_row, row) {
//       printf("%s\n", row->key); }
#define D_REGISTRY_FOREACH(registry, row_type, var_name)                       \
    for (size_t D_CONCAT(var_name, _idx) = 0;                                  \
         D_CONCAT(var_name, _idx) < (registry)->count;                         \
         D_CONCAT(var_name, _idx)++)                                           \
        for (row_type* var_name = D_REGISTRY_ROW_AT(registry,                  \
                                                    D_CONCAT(var_name, _idx),  \
                                                    row_type);                 \
             var_name != NULL;                                                 \
             var_name = NULL)

// 12.5
// D_REGISTRY_FOREACH_FILTERED
//   macro: iterates over the rows `filter` accepts, in order, declaring
// var_name as a row_type*. A NULL registry iterates over nothing. Usage:
// D_REGISTRY_FOREACH_FILTERED(&reg, is_config_row, NULL, struct my_row, row) {
//       printf("%s\n", row->key); }
#define D_REGISTRY_FOREACH_FILTERED(reg, filter, context, row_type,            \
                                    var_name)                                  \
    for (struct dj_registry_iterator D_CONCAT(var_name, _iter) =               \
             d_registry_iterator_filtered((reg), (filter), (context));         \
         D_CONCAT(var_name, _iter).registry != NULL;                           \
         D_CONCAT(var_name, _iter).registry = NULL)                            \
        for (void* D_CONCAT(var_name, _row) = NULL;                            \
             d_container_yes(d_registry_iterator_next(                         \
                 &D_CONCAT(var_name, _iter), &D_CONCAT(var_name, _row))); )    \
            for (row_type* var_name = (row_type*)D_CONCAT(var_name, _row);     \
                 var_name != NULL;                                             \
                 var_name = NULL)


//==============================================================================
// 13.  CONSTRUCTOR FUNCTIONS
//==============================================================================

// 13.1   Creation and initialization
//------------------------------------------------------------------------------
// 13.1.1
/**
 * @brief Allocates a new registry with the default initial capacity.
 *
 * @param[in]  _row_size  the size in bytes of the user-defined row structure.
 *                        Must be greater than zero.
 * @param[out] _out       receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly allocated
 *         registry; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain; NO_MEMORY if an allocation fails. On
 *         a failure, *_out is NULL.
 */
dj_container_status_t
d_registry_new(
    size_t               _row_size,
    struct dj_registry** _out
);

// 13.1.2
/**
 * @brief Allocates a new registry with the specified initial capacity for both
 *        the row array and the lookup array.
 *
 * @param[in]  _row_size  the size in bytes of the user-defined row structure.
 *                        Must be greater than zero.
 * @param[in]  _capacity  the initial number of rows to pre-allocate. Zero is
 *                        valid and results in an empty registry with no
 *                        pre-allocated storage.
 * @param[out] _out       receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly allocated
 *         registry; NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if
 *         _row_size is 0; NO_MEMORY if an allocation fails. On a failure, *_out
 *         is NULL.
 */
dj_container_status_t
d_registry_new_with_capacity(
    size_t               _row_size,
    size_t               _capacity,
    struct dj_registry** _out
);

// 13.1.3
/**
 * @brief Creates a deep copy of an existing registry. The STATIC_ROWS flag is
 *        cleared on the copy; all other flags are preserved. Row data and
 *        lookup entries are duplicated.
 *
 * @param[in]  _other  the source registry to copy; may be NULL.
 * @param[out] _out    receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly allocated
 *         copy; NULL_ARGUMENT if _other or _out is NULL; INVALID_ARGUMENT if an
 *         argument is outside its domain; NO_MEMORY if an allocation fails. On
 *         a failure, *_out is NULL.
 */
dj_container_status_t
d_registry_new_copy(
    const struct dj_registry* _other,
    struct dj_registry**      _out
);

// 13.1.4
/**
 * @brief Creates a new registry pre-populated with rows copied from a raw
 *        array. The lookup table is automatically rebuilt and sorted after
 *        population.
 *
 * @param[in]  _rows      pointer to the first element of a contiguous array of
 *                        user- defined row structures. May be NULL only when
 *                        _count is 0.
 * @param[in]  _row_size  the size in bytes of each row structure.
 * @param[in]  _count     the number of rows in the array.
 * @param[out] _out       receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly allocated and
 *         populated registry; NULL_ARGUMENT if _out is NULL, or _rows is NULL
 *         with a nonzero _count; INVALID_ARGUMENT if _row_size is 0; NO_MEMORY
 *         if an allocation fails. On a failure, *_out is NULL.
 */
dj_container_status_t
d_registry_new_from_array(
    const void*          _rows,
    size_t               _row_size,
    size_t               _count,
    struct dj_registry** _out
);


//==============================================================================
// 14.  PRIMARY LOOKUP FUNCTION
//==============================================================================

// 14.1
/**
 * @brief Binary searches the lookup array for the given key and returns a
 *        pointer to the matching row. This is the primary access method.
 *
 * @param[in]  _registry  the registry to search; may be NULL.
 * @param[in]  _key       the key (or alias) to look up; may be NULL.
 * @param[out] _out       receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the matching row; NO if
 *         not found; NULL_ARGUMENT if _registry, _key or _out is NULL. On a
 *         failure or NO, *_out is NULL.
 */
dj_container_status_t
d_registry_get(
    const struct dj_registry* _registry,
    const char*               _key,
    void**                    _out
);


//==============================================================================
// 15.  ROW MANIPULATION FUNCTIONS
//==============================================================================

// 15.1   Adding rows
//------------------------------------------------------------------------------
// 15.1.1
/**
 * @brief Adds a new row to the registry. The row is copied into the internal
 *        array and a canonical lookup entry is created for its key. Duplicate
 *        keys are rejected.
 *
 * @param[in,out] _registry  the registry to add the row to; may be NULL.
 * @param[in]     _row       pointer to the user-defined row to copy; may be
 *                           NULL.
 * @return D_CONTAINER_STATUS_OK if the row was added; NULL_ARGUMENT if
 *         _registry or _row is NULL; INVALID_ARGUMENT if the row has no key;
 *         NO_MEMORY if an allocation fails; DUPLICATE if the key or alias is
 *         already there; FROZEN if the registry is frozen.
 */
dj_container_status_t
d_registry_add(
    struct dj_registry* _registry,
    const void*         _row
);

// 15.1.2
/**
 * @brief Adds multiple rows to the registry, as d_registry_add_rows_with does
 *        with D_CONTAINER_BATCH_DEFAULT: all or nothing unless the registry's
 *        flags or the knob D_CFG_CONTAINER_BATCH_ATOMIC say otherwise.
 *
 * @param[in,out] _registry  the registry to add rows to; may be NULL.
 * @param[in]     _rows      pointer to a contiguous array of row structures;
 *                           may be NULL.
 * @param[in]     _count     the number of rows to add.
 * @return D_CONTAINER_STATUS_OK if all rows were added; NULL_ARGUMENT if
 *         _registry is NULL, or _rows is NULL with a nonzero _count;
 *         INVALID_ARGUMENT if a row has no key; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit;
 *         DUPLICATE if a key is already there, or twice in the batch; FROZEN if
 *         the registry is frozen. A failure changes nothing, unless the batch
 *         keeps what it added (D_REGISTRY_FLAG_BATCH_PARTIAL, or the knob at
 *         0).
 */
dj_container_status_t
d_registry_add_rows(
    struct dj_registry* _registry,
    const void*         _rows,
    size_t              _count
);

// 15.1.3
/**
 * @brief Adds multiple rows to the registry, ending a failure partway as _mode
 *        says. All or nothing (D_CONTAINER_BATCH_ATOMIC) checks every row's
 *        key, in the registry and in the batch, and makes room for all of them
 *        before adding any, so a failure changes nothing. One at a time
 *        (D_CONTAINER_BATCH_PARTIAL) adds each row with d_registry_add and
 *        stops at the first that fails, keeping the rows before it.
 *        D_CONTAINER_BATCH_DEFAULT takes the registry's batch flags, then the
 *        knob D_CFG_CONTAINER_BATCH_ATOMIC.
 *
 * @param[in,out] _registry  the registry to add rows to; may be NULL.
 * @param[in]     _rows      pointer to a contiguous array of row structures;
 *                           may be NULL.
 * @param[in]     _count     the number of rows to add.
 * @param[in]     _mode      how a failure partway ends; one of enum
 *                           dj_container_batch.
 * @param[in,out] _added     if not NULL, receives the number of rows added: all
 *                           of them, or, on a failure, 0 all or nothing and the
 *                           rows before the failure one at a time.
 * @return D_CONTAINER_STATUS_OK if all rows were added; NULL_ARGUMENT if
 *         _registry is NULL, or _rows is NULL with a nonzero _count;
 *         INVALID_ARGUMENT if _mode is not a batch mode, or a row has no key;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit; DUPLICATE if a key is already there, or twice in
 *         the batch; FROZEN if the registry is frozen. All or nothing, a
 *         failure changes nothing.
 */
dj_container_status_t
d_registry_add_rows_with(
    struct dj_registry*     _registry,
    const void*             _rows,
    size_t                  _count,
    enum dj_container_batch _mode,
    size_t*                 _added
);

// 15.1.4
/**
 * @brief Overwrites the data of an existing row identified by key. The
 *        canonical key stored in the row is preserved; only non-key fields are
 *        updated.
 *
 * @param[in,out] _registry  the registry containing the row; may be NULL.
 * @param[in]     _key       the key identifying the row to update; may be NULL.
 * @param[in]     _row       pointer to the replacement row data; may be NULL.
 * @return D_CONTAINER_STATUS_OK if the row was found and updated; NO if the key
 *         is not there; NULL_ARGUMENT if _registry, _key or _row is NULL;
 *         FROZEN if the registry is frozen.
 */
dj_container_status_t
d_registry_set(
    struct dj_registry* _registry,
    const char*         _key,
    const void*         _row
);

// 15.2   Removing rows
//------------------------------------------------------------------------------
// 15.2.1
/**
 * @brief Removes the row identified by key. Locates the row via lookup and
 *        delegates to d_registry_remove_at.
 *
 * @param[in,out] _registry  the registry to remove from; may be NULL.
 * @param[in]     _key       the key (or alias) identifying the row; may be
 *                           NULL.
 * @return D_CONTAINER_STATUS_OK if the row was found and removed; NO if the key
 *         is not there; NULL_ARGUMENT if _registry or _key is NULL; INDEX_RANGE
 *         if an index or a range is past the end; FROZEN if the registry is
 *         frozen.
 */
dj_container_status_t
d_registry_remove(
    struct dj_registry* _registry,
    const char*         _key
);

// 15.2.2
/**
 * @brief Removes the row at the specified index. Row destructor is called if
 *        the OWNS_ROWS flag is set. Remaining rows are shifted down and lookup
 *        indices are adjusted accordingly.
 *
 * @param[in,out] _registry  the registry to remove from; may be NULL.
 * @param[in]     _index     the zero-based index of the row to remove.
 * @return D_CONTAINER_STATUS_OK if the row was removed; NULL_ARGUMENT if
 *         _registry is NULL; INDEX_RANGE if an index or a range is past the
 *         end; FROZEN if the registry is frozen.
 */
dj_container_status_t
d_registry_remove_at(
    struct dj_registry* _registry,
    size_t              _index
);

// 15.2.3
/**
 * @brief Removes all rows and lookup entries from the registry without freeing
 *        the underlying arrays. Capacity is preserved for reuse. If the
 *        OWNS_ROWS flag is set, row_free is called for each row before
 *        clearing. A frozen registry is left as it is.
 *
 * @param[in,out] _registry  the registry to clear; may be NULL.
 */
void
d_registry_clear(
    struct dj_registry* _registry
);


//==============================================================================
// 16.  ALIAS FUNCTIONS
//==============================================================================

// 16.1   Insertion and removal
//------------------------------------------------------------------------------
// 16.1.1
/**
 * @brief Adds an alias for an existing row key. The alias is a new lookup entry
 *        pointing to the same row index as the canonical key. The alias must
 *        not already exist as a key or alias.
 *
 * @param[in,out] _registry  the registry to modify; may be NULL.
 * @param[in]     _key       the existing canonical key to alias; may be NULL.
 * @param[in]     _alias     the alias string to add; may be NULL.
 * @return D_CONTAINER_STATUS_OK if the alias was added; NO if the key is not
 *         there; NULL_ARGUMENT if _registry, _key or _alias is NULL; NO_MEMORY
 *         if an allocation fails; DUPLICATE if the key or alias is already
 *         there; FROZEN if the registry is frozen.
 */
dj_container_status_t
d_registry_add_alias(
    struct dj_registry* _registry,
    const char*         _key,
    const char*         _alias
);

// 16.1.2
/**
 * @brief Adds multiple aliases for a single key, as d_registry_add_aliases_with
 *        does with D_CONTAINER_BATCH_DEFAULT: all or nothing unless the
 *        registry's flags or the knob D_CFG_CONTAINER_BATCH_ATOMIC say
 *        otherwise.
 *
 * @param[in,out] _registry  the registry to modify; may be NULL.
 * @param[in]     _key       the canonical key to alias; may be NULL.
 * @param[in]     _aliases   array of alias strings; may be NULL.
 * @param[in]     _count     the number of aliases in the array.
 * @return D_CONTAINER_STATUS_OK if all aliases were added; NO if the key is not
 *         there; NULL_ARGUMENT if _registry, _key or an alias is NULL, or
 *         _aliases is NULL with a nonzero _count; NO_MEMORY if an allocation
 *         fails; OVERFLOW if a size computed from a count does not fit;
 *         DUPLICATE if an alias is already there, or twice in the batch; FROZEN
 *         if the registry is frozen. A failure or NO changes nothing, unless
 *         the batch keeps what it added (D_REGISTRY_FLAG_BATCH_PARTIAL, or the
 *         knob at 0).
 */
dj_container_status_t
d_registry_add_aliases(
    struct dj_registry* _registry,
    const char*         _key,
    const char**        _aliases,
    size_t              _count
);

// 16.1.3
/**
 * @brief Adds multiple aliases for a single key, ending a failure partway as
 *        _mode says. All or nothing (D_CONTAINER_BATCH_ATOMIC) checks the key
 *        and every alias, in the registry and in the batch, and makes room for
 *        all of them before adding any, so a failure changes nothing. One at a
 *        time (D_CONTAINER_BATCH_PARTIAL) adds each alias with
 *        d_registry_add_alias and stops at the first not added, keeping the
 *        aliases before it. D_CONTAINER_BATCH_DEFAULT takes the registry's
 *        batch flags, then the knob D_CFG_CONTAINER_BATCH_ATOMIC.
 *
 * @param[in,out] _registry  the registry to modify; may be NULL.
 * @param[in]     _key       the canonical key to alias; may be NULL.
 * @param[in]     _aliases   array of alias strings; may be NULL.
 * @param[in]     _count     the number of aliases in the array.
 * @param[in]     _mode      how a failure partway ends; one of enum
 *                           dj_container_batch.
 * @param[in,out] _added     if not NULL, receives the number of aliases added:
 *                           all of them, or, on a failure or NO, 0 all or
 *                           nothing and the aliases before the one not added
 *                           one at a time.
 * @return D_CONTAINER_STATUS_OK if all aliases were added; NO if the key is not
 *         there; NULL_ARGUMENT if _registry, _key or an alias is NULL, or
 *         _aliases is NULL with a nonzero _count; INVALID_ARGUMENT if _mode is
 *         not a batch mode; NO_MEMORY if an allocation fails; OVERFLOW if a
 *         size computed from a count does not fit; DUPLICATE if an alias is
 *         already there, or twice in the batch; FROZEN if the registry is
 *         frozen. All or nothing, a failure or NO changes nothing.
 */
dj_container_status_t
d_registry_add_aliases_with(
    struct dj_registry*     _registry,
    const char*             _key,
    const char**            _aliases,
    size_t                  _count,
    enum dj_container_batch _mode,
    size_t*                 _added
);

// 16.1.4
/**
 * @brief Removes an alias entry from the lookup table. Canonical keys cannot be
 *        removed via this function; use d_registry_remove instead.
 *
 * @param[in,out] _registry  the registry to modify; may be NULL.
 * @param[in]     _alias     the alias string to remove; may be NULL.
 * @return D_CONTAINER_STATUS_OK if the alias was found and removed; NO if the
 *         key is not there; NULL_ARGUMENT if _registry or _alias is NULL;
 *         INVALID_ARGUMENT if an argument is outside its domain; FROZEN if the
 *         registry is frozen.
 */
dj_container_status_t
d_registry_remove_alias(
    struct dj_registry* _registry,
    const char*         _alias
);

// 16.1.5
/**
 * @brief Removes all alias entries from the lookup table, keeping only
 *        canonical key entries. The lookup is re-sorted after pruning.
 *
 * @param[in,out] _registry  the registry to modify; may be NULL.
 */
void
d_registry_clear_aliases(
    struct dj_registry* _registry
);

// 16.1.6
/**
 * @brief Counts the number of alias (non-canonical) entries in the lookup
 *        table.
 *
 * @param[in] _registry  the registry to query; may be NULL.
 * @return The number of alias entries, or 0 if _registry is NULL.
 */
size_t
d_registry_alias_count(
    const struct dj_registry* _registry
);


//==============================================================================
// 17.  QUERY FUNCTIONS
//==============================================================================

// 17.1   Capacity and state queries
//------------------------------------------------------------------------------
// 17.1.1
/**
 * @brief Checks whether a key or alias exists in the registry.
 *
 * @param[in] _registry  the registry to search; must not be NULL.
 * @param[in] _key       the key or alias to look up; must not be NULL.
 * @return D_CONTAINER_STATUS_OK if the key or alias is in the registry; NO if
 *         it is not; NULL_ARGUMENT if _registry or _key is NULL.
 */
dj_container_status_t
d_registry_contains(
    const struct dj_registry* _registry,
    const char*               _key
);

// 17.1.2
/**
 * @brief Returns the row index associated with a key or alias.
 *
 * @param[in]  _registry  the registry to search; must not be NULL.
 * @param[in]  _key       the key or alias to look up; must not be NULL.
 * @param[out] _out       receives the row's zero-based index.
 * @return D_CONTAINER_STATUS_OK, with *_out the row's index, if the key or
 *         alias is in the registry; NO if it is not; NULL_ARGUMENT if
 *         _registry, _key or _out is NULL. *_out is 0 unless the status is OK.
 */
dj_container_status_t
d_registry_index_of(
    const struct dj_registry* _registry,
    const char*               _key,
    size_t*                   _out
);

// 17.1.3
/**
 * @brief Returns a pointer to the row at the specified index.
 *
 * @param[in]  _registry  the registry to access; may be NULL.
 * @param[in]  _index     the zero-based row index.
 * @param[out] _out       receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the row; NULL_ARGUMENT
 *         if _registry or _out is NULL; INDEX_RANGE if an index or a range is
 *         past the end. On a failure, *_out is NULL.
 */
dj_container_status_t
d_registry_at(
    const struct dj_registry* _registry,
    size_t                    _index,
    void**                    _out
);

// 17.1.4
/**
 * @brief Returns the number of rows currently stored in the registry.
 *
 * @param[in] _registry  the registry to query; may be NULL.
 * @return The row count, or 0 if _registry is NULL.
 */
size_t
d_registry_count(
    const struct dj_registry* _registry
);

// 17.1.5
/**
 * @brief Returns the current allocated row capacity of the registry.
 *
 * @param[in] _registry  the registry to query; may be NULL.
 * @return The row capacity, or 0 if _registry is NULL.
 */
size_t
d_registry_capacity(
    const struct dj_registry* _registry
);

// 17.1.6
/**
 * @brief Checks whether the registry contains zero rows.
 *
 * @param[in] _registry  the registry to query; may be NULL.
 * @return D_CONTAINER_STATUS_OK if _registry is NULL; NO if not; NULL_ARGUMENT
 *         if _registry is NULL.
 */
dj_container_status_t
d_registry_is_empty(
    const struct dj_registry* _registry
);


//==============================================================================
// 18.  LOOKUP MAINTENANCE FUNCTIONS
//==============================================================================

// 18.1
/**
 * @brief Clears and rebuilds the lookup table from all row keys. Aliases are
 *        dropped; only canonical keys are re-added. The lookup is sorted after
 *        rebuilding.
 *
 * @param[in,out] _registry  the registry whose lookup to rebuild; may be NULL.
 */
void
d_registry_rebuild_lookup(
    struct dj_registry* _registry
);

// 18.2
/**
 * @brief Sorts the lookup array in ascending key order using qsort. The
 *        comparison function is selected based on whether the CASE_INSENSITIVE
 *        flag is set.
 *
 * @param[in,out] _registry  the registry whose lookup array to sort; may be
 *                           NULL.
 */
void
d_registry_sort_lookup(
    struct dj_registry* _registry
);


//==============================================================================
// 19.  ITERATOR FUNCTIONS
//==============================================================================

// 19.1   Creation and initialization
//------------------------------------------------------------------------------
// 19.1.1
/**
 * @brief Creates a new unfiltered iterator starting at row 0.
 *
 * @param[in,out] _registry  the registry to iterate over; may be NULL.
 * @return A dj_registry_iterator value with current set to 0 and no filter.
 */
struct dj_registry_iterator
d_registry_iterator_new(
    struct dj_registry* _registry
);

// 19.1.2
/**
 * @brief Creates a new filtered iterator starting at row 0. Only rows that pass
 *        the predicate function will be yielded by iterator_next.
 *
 * @param[in,out] _registry  the registry to iterate over; may be NULL.
 * @param[in]     _filter    predicate function that must return true for a row
 *                           to be yielded; may be NULL (equivalent to no
 *                           filter).
 * @param[in]     _context   opaque context pointer passed to _filter; may be
 *                           NULL.
 * @return A dj_registry_iterator value with the filter and context stored.
 */
struct dj_registry_iterator
d_registry_iterator_filtered(
    struct dj_registry*       _registry,
    fn_registry_row_predicate _filter,
    const void*               _context
);

// 19.2   Capacity and state queries
//------------------------------------------------------------------------------
// 19.2.1
/**
 * @brief Checks whether the iterator has any remaining rows to yield. For
 *        filtered iterators, this scans ahead to find the next matching row.
 *
 * @param[in] _iter  the iterator to check; may be NULL.
 * @return D_CONTAINER_STATUS_OK if at least one more row can be yielded, false
 *         otherwise; NO if not; NULL_ARGUMENT if _iter is NULL.
 */
dj_container_status_t
d_registry_iterator_has_next(
    const struct dj_registry_iterator* _iter
);

// 19.2.2
/**
 * @brief Advances the iterator and returns the next row. For filtered
 *        iterators, non-matching rows are skipped automatically.
 *
 * @param[in,out] _iter  the iterator to advance; may be NULL.
 * @param[out]    _out   receives the next row, or NULL.
 * @return D_CONTAINER_STATUS_OK, or the failure: NULL_ARGUMENT, or EMPTY when
 *         the iterator is at its end.
 */
dj_container_status_t
d_registry_iterator_next(
    struct dj_registry_iterator* _iter,
    void**                       _out
);

// 19.2.3
/**
 * @brief Resets the iterator's current position back to 0, allowing
 *        re-iteration from the beginning. The filter and context are preserved.
 *
 * @param[in,out] _iter  the iterator to reset; may be NULL.
 */
void
d_registry_iterator_reset(
    struct dj_registry_iterator* _iter
);

// 19.3   Callback-based iteration
//------------------------------------------------------------------------------
// 19.3.1
/**
 * @brief Visits every row in the registry by calling the visitor function. The
 *        visitor may return false to stop iteration early.
 *
 * @param[in,out] _registry  the registry to iterate; may be NULL.
 * @param[in]     _visitor   callback invoked for each row; may be NULL.
 * @param[in,out] _context   opaque context pointer passed to _visitor; may be
 *                           NULL.
 */
void
d_registry_foreach(
    struct dj_registry*     _registry,
    fn_registry_row_visitor _visitor,
    void*                   _context
);

// 19.3.2
/**
 * @brief Visits rows that match a predicate by calling the visitor function. If
 *        the predicate is NULL, all rows are visited. The visitor may return
 *        false to stop iteration early.
 *
 * @param[in,out] _registry   the registry to iterate; may be NULL.
 * @param[in]     _predicate  filter function; rows that return false are
 *                            skipped. May be NULL to visit all rows.
 * @param[in]     _pred_ctx   opaque context for the predicate; may be NULL.
 * @param[in]     _visitor    callback invoked for each matching row; may be
 *                            NULL.
 * @param[in,out] _visit_ctx  opaque context for the visitor; may be NULL.
 */
void
d_registry_foreach_if(
    struct dj_registry*       _registry,
    fn_registry_row_predicate _predicate,
    const void*               _pred_ctx,
    fn_registry_row_visitor   _visitor,
    void*                     _visit_ctx
);


//==============================================================================
// 20.  UTILITY FUNCTIONS
//==============================================================================

// 20.1   Operations
//------------------------------------------------------------------------------
// 20.1.1
/**
 * @brief Ensures the row array has at least _capacity slots. Does not shrink.
 *
 * @param[in,out] _registry  the registry to reserve capacity for; may be NULL.
 * @param[in]     _capacity  the minimum required row capacity.
 * @return D_CONTAINER_STATUS_OK if capacity was already sufficient;
 *         NULL_ARGUMENT if _registry is NULL; NO_MEMORY if an allocation fails;
 *         FROZEN if the registry is frozen.
 */
dj_container_status_t
d_registry_reserve(
    struct dj_registry* _registry,
    size_t              _capacity
);

// 20.1.2
/**
 * @brief Ensures the lookup array has at least _capacity slots. Does not
 *        shrink.
 *
 * @param[in,out] _registry  the registry to reserve lookup capacity for; may be
 *                           NULL.
 * @param[in]     _capacity  the minimum required lookup capacity.
 * @return D_CONTAINER_STATUS_OK if capacity was already sufficient;
 *         NULL_ARGUMENT if _registry is NULL; NO_MEMORY if an allocation fails;
 *         FROZEN if the registry is frozen.
 */
dj_container_status_t
d_registry_reserve_lookup(
    struct dj_registry* _registry,
    size_t              _capacity
);

// 20.1.3
/**
 * @brief Reduces the row and lookup array allocations to exactly match their
 *        current counts.
 *
 * @param[in,out] _registry  the registry to shrink; may be NULL.
 * @return D_CONTAINER_STATUS_OK if shrink succeeded (or no shrinking was
 *         needed); NULL_ARGUMENT if _registry is NULL; NO_MEMORY if an
 *         allocation fails; OVERFLOW if a size computed from a count does not
 *         fit; FROZEN if the registry is frozen.
 */
dj_container_status_t
d_registry_shrink_to_fit(
    struct dj_registry* _registry
);

// 20.1.4
/**
 * @brief Sets the FROZEN flag, preventing all modifications to the registry.
 *
 * @param[in,out] _registry  the registry to freeze; may be NULL.
 * @return D_CONTAINER_STATUS_OK if the flag was set (or was already set);
 *         NULL_ARGUMENT if _registry is NULL.
 */
dj_container_status_t
d_registry_freeze(
    struct dj_registry* _registry
);

// 20.1.5
/**
 * @brief Clears the FROZEN flag, re-enabling modifications to the registry.
 *
 * @param[in,out] _registry  the registry to thaw; may be NULL.
 * @return D_CONTAINER_STATUS_OK if the flag was cleared (or was already clear);
 *         NULL_ARGUMENT if _registry is NULL.
 */
dj_container_status_t
d_registry_thaw(
    struct dj_registry* _registry
);

// 20.2   Get all keys (including aliases)
//------------------------------------------------------------------------------
// 20.2.1
/**
 * @brief Allocates and returns an array of all key strings in the lookup table
 *        (including aliases). The caller is responsible for freeing the
 *        returned array.
 *
 * @param[in]  _registry   the registry to query; may be NULL.
 * @param[out] _out_count  pointer to receive the number of keys; may be NULL.
 * @param[out] _out        receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new array of key
 *         string pointers, or NULL with a count of 0 for an empty registry;
 *         NULL_ARGUMENT if _registry or _out is NULL; NO_MEMORY if an
 *         allocation fails; OVERFLOW if a size computed from a count does not
 *         fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_registry_get_all_keys(
    const struct dj_registry* _registry,
    size_t*                   _out_count,
    const char***             _out
);


//==============================================================================
// 21.  DESTRUCTOR FUNCTIONS
//==============================================================================

// 21.1   Destruction
//------------------------------------------------------------------------------
// 21.1.1
/**
 * @brief Frees a registry and all associated memory. If the OWNS_ROWS flag is
 *        set, row_free is called for each row via d_registry_clear. Static
 *        registries only free the dj_registry struct itself, not the row or
 *        lookup arrays.
 *
 * @param[in,out] _registry  the registry to free; may be NULL.
 */
void
d_registry_free(
    struct dj_registry* _registry
);


//==============================================================================
// 22.  INTERNAL COMPARISON FUNCTION
//==============================================================================

// 22.1
/**
 * @brief Qsort/bsearch comparator for lookup entries using case-sensitive key
 *        comparison.
 *
 * @param[in] _a  pointer to the first dj_registry_lookup_entry.
 * @param[in] _b  pointer to the second dj_registry_lookup_entry.
 * @return Negative if _a < _b, 0 if equal, positive if _a > _b.
 */
int
d_registry_lookup_compare(
    const void* _a,
    const void* _b
);

// 22.2
/**
 * @brief Qsort/bsearch comparator for lookup entries using case-insensitive
 *        (ASCII) key comparison.
 *
 * @param[in] _a  pointer to the first dj_registry_lookup_entry.
 * @param[in] _b  pointer to the second dj_registry_lookup_entry.
 * @return Negative if _a < _b, 0 if equal, positive if _a > _b (ignoring case).
 */
int
d_registry_lookup_compare_nocase(
    const void* _a,
    const void* _b
);

// 22.3
/**
 * @brief D_REGISTRY_GET's lookup: the row for _key, or NULL however the lookup
 *        ends.
 *
 * @note Not part of the API; call d_registry_get.
 *
 * @param[in] _registry  the registry.
 * @param[in] _key       the key or alias.
 * @return the row, or NULL.
 */
D_INLINE
void*
d_internal_registry_row(
    const struct dj_registry* _registry,
    const char*               _key
)
{
    void* row = NULL;

    (void)d_registry_get(_registry,
                         _key,
                         &row);

    return row;
}

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_REGISTRY_H
