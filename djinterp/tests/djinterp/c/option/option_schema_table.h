/*******************************************************************************
* djinterp [option]                                        option_schema_table.h
*
*   One schema for C and C++ to read (option.h section 3): its keys, its
* table, the storage sized from it, and what C makes of it, a set and a static
* table of cells, for a C++ program to hold its own against.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /tests/djinterp/c/option/option_schema_table.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_OPTION_SCHEMA_TABLE_H
#define DJINTERP_TESTS_C_OPTION_SCHEMA_TABLE_H 1

// djinterp
#include "../../../../inc/djinterp/c/option/option_set.h"  // units under test
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, uint64_t


D_EXTERN_C_BEGIN

// dj_tests_schema_key
//   enum: the schema's keys, in no order.
enum dj_tests_schema_key
{
    D_TESTS_SCHEMA_KEY_TITLE   = 40,
    D_TESTS_SCHEMA_KEY_WIDTH   = 10,
    D_TESTS_SCHEMA_KEY_SMALL   = 30,
    D_TESTS_SCHEMA_KEY_SCALE   = 20,
    D_TESTS_SCHEMA_KEY_VISIBLE = 50,
    D_TESTS_SCHEMA_KEY_AREA    = 60,
    D_TESTS_SCHEMA_KEY_MODE    = 70,
    D_TESTS_SCHEMA_KEY_ABSENT  = 80   // no row has it
};

// dj_tests_schema_title
//   constant: the title's default, one text for both languages, so that the
// pointers to it are the same.
extern const char dj_tests_schema_title[];

// D_TESTS_SCHEMA
//   x-macro: the schema, X(name, key, key's type, value's type, default,
// flags): a pointer, integers of three widths, a real, an enumeration, and a
// key with no value.
#define D_TESTS_SCHEMA(X)                                                      \
    X(title,                                                                   \
      D_TESTS_SCHEMA_KEY_TITLE,                                                \
      enum dj_tests_schema_key,                                                \
      const char*,                                                             \
      dj_tests_schema_title,                                                   \
      D_OPTION_FLAG_NONE)                                                      \
    X(width,                                                                   \
      D_TESTS_SCHEMA_KEY_WIDTH,                                                \
      enum dj_tests_schema_key,                                                \
      int32_t,                                                                 \
      -800,                                                                    \
      D_OPTION_FLAG_NONE)                                                      \
    X(small,                                                                   \
      D_TESTS_SCHEMA_KEY_SMALL,                                                \
      enum dj_tests_schema_key,                                                \
      unsigned char,                                                           \
      7,                                                                       \
      D_OPTION_FLAG_NONE)                                                      \
    X(scale,                                                                   \
      D_TESTS_SCHEMA_KEY_SCALE,                                                \
      enum dj_tests_schema_key,                                                \
      double,                                                                  \
      1.5,                                                                     \
      D_OPTION_FLAG_NONE)                                                      \
    X(visible,                                                                 \
      D_TESTS_SCHEMA_KEY_VISIBLE,                                              \
      enum dj_tests_schema_key,                                                \
      char,                                                                    \
      0,                                                                       \
      D_OPTION_FLAG_UNARY)                                                     \
    X(area,                                                                    \
      D_TESTS_SCHEMA_KEY_AREA,                                                 \
      enum dj_tests_schema_key,                                                \
      uint64_t,                                                                \
      480000u,                                                                 \
      D_OPTION_FLAG_NONE)                                                      \
    X(mode,                                                                    \
      D_TESTS_SCHEMA_KEY_MODE,                                                 \
      enum dj_tests_schema_key,                                                \
      enum dj_tests_schema_key,                                                \
      D_TESTS_SCHEMA_KEY_WIDTH,                                                \
      D_OPTION_FLAG_NONE)

// D_TESTS_SCHEMA_ROWS
//   constant: the schema's rows, counted by hand.
#define D_TESTS_SCHEMA_ROWS  7u

// dj_tests_schema_storage
//   struct: storage for a set of the schema.
D_OPTION_SET_DECLARE_SCHEMA(dj_tests_schema_storage,
                            D_TESTS_SCHEMA);

// D_TESTS_SCHEMA_CELLS
//   constant: how many cells C's static table has.
#define D_TESTS_SCHEMA_CELLS  3u

// dj_tests_schema_cells
//   constant: cells C built at translation time: an int32 at 8, a double at
// 16, and one with no value.
extern const struct dj_option dj_tests_schema_cells[D_TESTS_SCHEMA_CELLS];

/**
 * @brief The schema's set, as C makes it.
 *
 * @param[out] _storage  the set's storage, which must outlive it.
 * @return the set, by value, over the storage.
 */
struct dj_option_set
d_tests_schema_c_set(
    struct dj_tests_schema_storage* _storage
);

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_OPTION_SCHEMA_TABLE_H
