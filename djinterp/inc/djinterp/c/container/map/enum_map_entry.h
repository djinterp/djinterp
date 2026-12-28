/*******************************************************************************
* djinterp [container]                                          enum_map_entry.h
*
*   Defines the key-value entry structure used by d_enum_map. Each entry maps
* an integer enum key to an arbitrary pointer value.
*
* HOW TO USE
* ----------
*   Include enum_map_entry.h for the entry d_enum_map stores: struct
* dj_enum_map_entry pairs an integer enum key with a pointer value, and
* D_ENUM_ENTRY, D_ENUM_ENTRY_T, D_ENUM_KEY_ENTRY and D_ENUM_ENTRY_STR write an
* entry's initializer.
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
* path:      /inc/djinterp/c/container/map/enum_map_entry.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.11.27
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ENUM MAP ENTRY
    --------------
    1.  dj_enum_map_entry
    2.  D_ENUM_ENTRY
    3.  D_ENUM_ENTRY_T
    4.  D_ENUM_KEY_ENTRY
    5.  D_ENUM_ENTRY_STR
    6.  D_ENUM_ENTRY_INT
    7.  D_ENUM_ENTRY_NULL
    8.  D_ENUM_ENTRY_SELF
    9.  D_ENUM_ENTRY_KEY_EQ
    10. D_ENUM_ENTRY_VAL_EQ
    11. D_ENUM_ENTRY_EQ
    12. D_ENUM_MAP_SENTINEL_KEY
    13. D_ENUM_ENTRY_SENTINEL
    14. D_ENUM_ENTRY_IS_SENTINEL
*/

#ifndef DJINTERP_C_CONTAINER_MAP_ENUM_MAP_ENTRY_H
#define DJINTERP_C_CONTAINER_MAP_ENUM_MAP_ENTRY_H 1

// std
#include <stdarg.h>  // va_list, va_start
#include <stdlib.h>  // NULL
// djinterp
#include "../../djinterp.h"  // framework root
#include "../container.h"    // dj_merge_conflict_flag, dj_container_batch
#include "./map.h"  // D_KEY_VALUE_T, D_KEY_VALUE_KEY_EQ, D_KEY_VALUE_VAL_EQ
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t, intptr_t


//==============================================================================
// 1.  ENUM MAP ENTRY
//==============================================================================

// 1.1
// dj_enum_map_entry
//   struct: a single key-value pair mapping an integer (representing an enum)
// to an arbitrary pointer value.
struct dj_enum_map_entry
{
    int32_t key;       // integer representing enum values
    void*   value;     // associated value
};

// 1.2
// D_ENUM_ENTRY
//   macro: creates a d_key_value initializer from an enum key and a pointer
// value, casting the key to int32_t and the value to void*.
#define D_ENUM_ENTRY(_key, _val)                                               \
    D_KEY_VALUE_T(_key, int32_t, _val, void*)

// 1.3
// D_ENUM_ENTRY_T
//   macro: creates a d_key_value initializer from an enum key and value,
// casting each to the specified types.
#define D_ENUM_ENTRY_T(_key, _type1, _val, _type2)                             \
    D_KEY_VALUE_T(_key, _type1, _val, _type2)

// 1.4
// D_ENUM_KEY_ENTRY
//   macro: legacy alias for D_ENUM_ENTRY.
#define D_ENUM_KEY_ENTRY(_key, _val)                                           \
    D_ENUM_ENTRY(_key, _val)

// 1.5
// D_ENUM_ENTRY_STR
//   macro: creates a d_key_value initializer from an enum key and a string
// literal, casting the key to int and the string to void*.
#define D_ENUM_ENTRY_STR(_key, _str)                                           \
    D_KEY_VALUE_T(_key, int, _str, void*)

// 1.6
// D_ENUM_ENTRY_INT
//   macro: creates a d_key_value initializer from an enum key and an integer
// value. the integer is cast through intptr_t to void*. only use for integers
// that fit in a pointer.
#define D_ENUM_ENTRY_INT(_key, _int_val)                                       \
    D_KEY_VALUE_T(_key, int, (intptr_t)(_int_val), void*)

// 1.7
// D_ENUM_ENTRY_NULL
//   macro: creates a d_key_value initializer from an enum key with a NULL
// value.
#define D_ENUM_ENTRY_NULL(_key)                                                \
    D_KEY_VALUE_T(_key, int, NULL, void*)

// 1.8
// D_ENUM_ENTRY_SELF
//   macro: creates a d_key_value initializer where the value equals the key,
// cast through intptr_t to void*. useful for identity mappings.
#define D_ENUM_ENTRY_SELF(_key)                                                \
    D_KEY_VALUE_T(_key, int, (intptr_t)(_key), void*)

// 1.9
// D_ENUM_ENTRY_KEY_EQ
//   macro: evaluates to true if two enum entries have the same key. delegates
// to D_KEY_VALUE_KEY_EQ.
#define D_ENUM_ENTRY_KEY_EQ(_e1, _e2)                                          \
    D_KEY_VALUE_KEY_EQ(_e1, _e2)

// 1.10
// D_ENUM_ENTRY_VAL_EQ
//   macro: evaluates to true if two enum entries have the same value.
// delegates to D_KEY_VALUE_VAL_EQ.
#define D_ENUM_ENTRY_VAL_EQ(_e1, _e2)                                          \
    D_KEY_VALUE_VAL_EQ(_e1, _e2)

// 1.11
// D_ENUM_ENTRY_EQ
//   macro: evaluates to true if two enum entries are equal in both key and
// value. delegates to D_KEY_VALUE_EQ.
#define D_ENUM_ENTRY_EQ(_e1, _e2)                                              \
    D_KEY_VALUE_EQ(_e1, _e2)

// 1.12
// D_ENUM_MAP_SENTINEL_KEY
//   constant: the key that ends a static array of enum entries: INT32_MIN,
// the least value an entry's int32_t key holds. map.h's generic
// D_KEY_VALUE_SENTINEL_KEY, INT64_MIN, does not fit that key: stored there it
// became 0, a valid enumerator, and no entry ever compared equal to it.
#define D_ENUM_MAP_SENTINEL_KEY                                                \
    INT32_MIN

// 1.13
// D_ENUM_ENTRY_SENTINEL
//   macro: creates the entry that ends a static array of enum entries: the
// sentinel key and a NULL value.
#define D_ENUM_ENTRY_SENTINEL                                                  \
    D_KEY_VALUE_T(D_ENUM_MAP_SENTINEL_KEY, int32_t, NULL, void*)

// 1.14
// D_ENUM_ENTRY_IS_SENTINEL
//   macro: evaluates to true if an enum entry is the sentinel, by its key.
#define D_ENUM_ENTRY_IS_SENTINEL(_entry)                                       \
    ((_entry).key == D_ENUM_MAP_SENTINEL_KEY)


#endif  // DJINTERP_C_CONTAINER_MAP_ENUM_MAP_ENTRY_H
