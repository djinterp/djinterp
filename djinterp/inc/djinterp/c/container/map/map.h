/*******************************************************************************
* djinterp [container]                                                     map.h
*
* HOW TO USE
* ----------
*   Include map.h for key-value pair macros: D_KEY_VALUE makes a pair's
* initializer, D_KEY_VALUE_EQ and its key and value forms compare pairs, and the
* sentinel macros mark the end of a list of pairs.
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
* path:      /inc/djinterp/c/container/map/map.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.09.27
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MAP
    ---
    1.  Entry initializers
         1.  D_KEY_VALUE
         2.  D_KEY_VALUE_T
    2.  Entry comparison macros
         1.  D_KEY_VALUE_KEY_EQ
         2.  D_KEY_VALUE_VAL_EQ
         3.  D_KEY_VALUE_EQ
    3.  Key extraction macro
         1.  D_KEY_VALUE_KEY_AS
    4.  Sentinel markers
         1.  D_KEY_VALUE_SENTINEL_KEY
         2.  D_KEY_VALUE_SENTINEL
         3.  D_KEY_VALUE_IS_SENTINEL
*/

#ifndef DJINTERP_C_CONTAINER_MAP_H
#define DJINTERP_C_CONTAINER_MAP_H 1

// std
#include <stddef.h>  // NULL
// djinterp
#include "../../djinterp.h"  // framework root
#include "../container.h"    // dj_merge_conflict_flag, dj_container_batch
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // INT64_MIN


//==============================================================================
// 1.  MAP
//==============================================================================

// 1.1    Entry initializers
//------------------------------------------------------------------------------
// 1.1.1
// D_KEY_VALUE
//   macro: creates a d_key_value initializer from a key and value without any
// type casting.
#define D_KEY_VALUE(_key, _val)                                                \
    {                                                                          \
      .key   = (_key),                                                         \
      .value = (_val)                                                          \
    }

// 1.1.2
// D_KEY_VALUE_T
//   macro: creates a d_key_value initializer from a key and value, casting
// each to the specified types.
#define D_KEY_VALUE_T(_key, _type1, _val, _type2)                              \
    {                                                                          \
      .key   = (_type1)(_key),                                                 \
      .value = (_type2)(_val)                                                  \
    }

// 1.2    Entry comparison macros
//------------------------------------------------------------------------------
// 1.2.1
// D_KEY_VALUE_KEY_EQ
//   macro: evaluates to true if two d_key_value entries have the same key.
#define D_KEY_VALUE_KEY_EQ(_e1, _e2)                                           \
    ((_e1).key == (_e2).key)

// 1.2.2
// D_KEY_VALUE_VAL_EQ
//   macro: evaluates to true if two d_key_value entries have the same value.
#define D_KEY_VALUE_VAL_EQ(_e1, _e2)                                           \
    ((_e1).value == (_e2).value)

// 1.2.3
// D_KEY_VALUE_EQ
//   macro: evaluates to true if two d_key_value entries are equal in both key
// and value.
#define D_KEY_VALUE_EQ(_e1, _e2)                                               \
    ( ((_e1).key == (_e2).key) && ((_e1).value == (_e2).value) )

// 1.3    Key extraction macro
//------------------------------------------------------------------------------
// 1.3.1
// D_KEY_VALUE_KEY_AS
//   macro: extracts the key from a d_key_value entry, cast to the specified
// type.
#define D_KEY_VALUE_KEY_AS(_entry, _type)                                      \
    ((_type)((_entry).key))

// 1.4    Sentinel markers
//------------------------------------------------------------------------------
// 1.4.1
// D_KEY_VALUE_SENTINEL_KEY
//   constant: special key value used to mark the end of static d_key_value
// arrays. uses INT64_MIN to minimize collision with valid keys.
#ifndef D_KEY_VALUE_SENTINEL_KEY
    #define D_KEY_VALUE_SENTINEL_KEY INT64_MIN
#endif  // D_KEY_VALUE_SENTINEL_KEY

// 1.4.2
// D_KEY_VALUE_SENTINEL
//   macro: creates a sentinel d_key_value entry to mark the end of a static
// array.
#define D_KEY_VALUE_SENTINEL                                                   \
    {                                                                          \
      .key   = D_KEY_VALUE_SENTINEL_KEY,                                       \
      .value = NULL                                                            \
    }

// 1.4.3
// D_KEY_VALUE_IS_SENTINEL
//   macro: evaluates to true if a d_key_value entry is the sentinel marker.
#define D_KEY_VALUE_IS_SENTINEL(_entry)                                        \
    ((_entry).key == D_KEY_VALUE_SENTINEL_KEY)


#endif  // DJINTERP_C_CONTAINER_MAP_H
