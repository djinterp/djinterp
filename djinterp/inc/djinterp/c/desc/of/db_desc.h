/*******************************************************************************
* djinterp [desc]                                                      db_desc.h
*
*   desc's describers of db's common types (desc's decisions 34, 68, 82 and
* 118): a column to create (struct dj_db_column), a column of a table
* (dj_db_column_info), a table's column list (dj_db_column_list), a name list
* (dj_db_name_list), what a call that has not finished waits for
* (dj_db_pending), and a query's value (dj_db_value), field (dj_db_field)
* and rows (dj_db_rows), each a struct dj_desc_type, so d_desc_units_say
* writes it in prose and d_desc_facts as facts. They are desc's, in
* djinterp_c_desc_of: db includes nothing of desc, and a program that
* describes none of these links none of this.
*   Each describer reads the record's fields and calls none of db's functions,
* so the library needs db's common header and neither db's units nor any
* vendor's client library. A column's and a field's data_type read as
* d_db_type_name names it; the "type" fact is desc's own, the noun. A list's and
* the rows' facts nest their contents a level down: a column list its columns, a
* name list its names, the rows their columns. The rows' values are not among
* their facts: a value is described on its own (d_db_rows_value). None of these
* types holds a lock or a field another thread writes. The fields each describer
* reads are recorded beside it (section 2), and the layout rows check the
* records against the types and the library's build against the caller's
* (desc_of.h).
*
* HOW TO USE
* ----------
*   d_desc_units_say(D_DESC_OF(dj_db_column), &column, ring, layers, 0, put,
* context) writes a column in prose: "a not-null string column named email";
* d_desc_facts(D_DESC_OF(dj_db_rows), &rows, sink) gives a query's counts
* and its columns as facts, as a log record's might.
*
* OPTIONS
* -------
*   desc's own: desc.ring, desc.layers and the rest; desc.db_column.ring and
* its kin, once d_desc_declare has declared the type.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_OF and D_CFG_DESC_OF_DB (cfg_desc_of.h); desc's knobs. The
* value, field and rows describers need db's 64-bit floor, as db's section 5
* does: below it they compile to nothing.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/of/db_desc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DESCRIPTIONS
    ------------
    1.  Columns and lists
         1.  dj_desc_type_dj_db_column
         2.  dj_desc_type_dj_db_column_info
         3.  dj_desc_type_dj_db_column_list
         4.  dj_desc_type_dj_db_name_list
    2.  Waiting
         1.  dj_desc_type_dj_db_pending
    3.  Rows
         1.  dj_desc_type_dj_db_value
         2.  dj_desc_type_dj_db_field
         3.  dj_desc_type_dj_db_rows
2.  RECORDS
    -------
3.  LAYOUT
    ------
*/

#ifndef DJINTERP_C_DESC_OF_DB_DESC_H
#define DJINTERP_C_DESC_OF_DB_DESC_H 1

// std
#include <stddef.h>  // NULL, size_t
// djinterp
#include "./desc_of.h"                            // the layout row, the knobs
#include "../../../modules/db/c/db_common.h"      // the described types
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int64_t


D_EXTERN_C_BEGIN

#if D_INTERNAL_DESC_OF_DB

// D_DB_DESC_ROWS_BUILT
//   constant: 1 when db's section 5 is built, and with it the value's, the
// field's and the rows' describers; else 0.
#if defined(INT64_MAX)
    #define D_DB_DESC_ROWS_BUILT 1
#else
    #define D_DB_DESC_ROWS_BUILT 0
#endif


//==============================================================================
// 1.  DESCRIPTIONS
//==============================================================================

// 1.1    Columns and lists
//------------------------------------------------------------------------------
// 1.1.1
// dj_desc_type_dj_db_column
//   constant: a column to create: "a not-null unique string column named
// email", its noun its type's. Its facts: name, data_type, flags,
// primary_key, auto_increment, not_null, unique, default, size, scale,
// type_sql and key_place.
extern const struct dj_desc_type dj_desc_type_dj_db_column;

// 1.1.2
// dj_desc_type_dj_db_column_info
//   constant: a column of an existing table: "a not-null column named id",
// with its declared type, its place in the primary key and its default in
// the sentence. Its facts: name, declared_type, default, primary_key,
// not_null and generated.
extern const struct dj_desc_type dj_desc_type_dj_db_column_info;

// 1.1.3
// dj_desc_type_dj_db_column_list
//   constant: a table's columns: "a column list with 3 columns", "an empty
// column list". Its facts: count, then its columns a level down, a level
// each, keyed by the column's name.
extern const struct dj_desc_type dj_desc_type_dj_db_column_list;

// 1.1.4
// dj_desc_type_dj_db_name_list
//   constant: a list of names: "a name list with 2 names". Its facts: count,
// then its names a level down, a "name" fact each.
extern const struct dj_desc_type dj_desc_type_dj_db_name_list;

// 1.2    Waiting
//------------------------------------------------------------------------------
// 1.2.1
// dj_desc_type_dj_db_pending
//   constant: what a call that has not finished waits for: "a database wait
// to read with a 500 ms timeout", "an idle database wait". Its facts:
// socket, read, write, timeout, timeout_ms, deadline and state.
extern const struct dj_desc_type dj_desc_type_dj_db_pending;

#if D_DB_DESC_ROWS_BUILT

// 1.3    Rows
//------------------------------------------------------------------------------
// 1.3.1
// dj_desc_type_dj_db_value
//   constant: one value of one row: "an integer equal to 42", "a text value
// with 5 bytes", "a NULL value". Its facts: value_type, value and size; a
// blob's bytes are not a fact, its size is.
extern const struct dj_desc_type dj_desc_type_dj_db_value;

// 1.3.2
// dj_desc_type_dj_db_field
//   constant: one column of a query's rows: "a field named total", its type
// and the vendor's name for it in the sentence. Its facts: name, data_type
// and type_name.
extern const struct dj_desc_type dj_desc_type_dj_db_field;

// 1.3.3
// dj_desc_type_dj_db_rows
//   constant: the rows a query returned: "a query result with 2 rows and 3
// columns", "an empty query result". Its facts: column_count and
// row_count, then its columns a level down, a level each, keyed by the
// field's name.
extern const struct dj_desc_type dj_desc_type_dj_db_rows;

#endif  // D_DB_DESC_ROWS_BUILT

#endif  // D_INTERNAL_DESC_OF_DB

#if D_INTERNAL_DESC_OF_DB


//==============================================================================
// 2.  RECORDS
//==============================================================================
// each described type as its describer knows it, as filesys's are
// (filesys_desc.h): the type's fields, in its order. Every field of each is
// read.

// dj_db_desc_column_record
//   struct: struct dj_db_column as its describer knows it, the fields it
// reads, in its order.
struct dj_db_desc_column_record
{
    const char*     name;
    enum dj_db_type type;
    unsigned        flags;
    const char*     default_sql;
    unsigned        size;
    unsigned        scale;
    const char*     type_sql;
    unsigned        key_place;
};

// dj_db_desc_column_info_record
//   struct: struct dj_db_column_info as its describer knows it, the fields
// it reads, in its order.
struct dj_db_desc_column_info_record
{
    const char* name;
    const char* type;
    const char* default_sql;
    int         primary_key;
    bool        not_null;
    bool        generated;
};

// dj_db_desc_column_list_record
//   struct: struct dj_db_column_list as its describer knows it, the fields
// it reads, in its order.
struct dj_db_desc_column_list_record
{
    size_t                    count;
    struct dj_db_column_info* columns;
};

// dj_db_desc_name_list_record
//   struct: struct dj_db_name_list as its describer knows it, the fields it
// reads, in its order.
struct dj_db_desc_name_list_record
{
    size_t count;
    char** names;
};

// dj_db_desc_pending_record
//   struct: struct dj_db_pending as its describer knows it, the fields it
// reads, in its order.
struct dj_db_desc_pending_record
{
    dj_db_socket socket;
    unsigned     events;
    unsigned     timeout_ms;
    double       deadline;
    unsigned     state;
};

#if D_DB_DESC_ROWS_BUILT
// dj_db_desc_value_record
//   struct: struct dj_db_value as its describer knows it, the fields it
// reads, in its order; its union as one member, as the type has it.
struct dj_db_desc_value_record
{
    enum dj_db_value_type type;
    size_t                size;
    union
    {
        int64_t     integer;
        double      real;
        const char* text;
        const void* blob;
    } as;
};

// dj_db_desc_field_record
//   struct: struct dj_db_field as its describer knows it, the fields it
// reads, in its order.
struct dj_db_desc_field_record
{
    const char*     name;
    enum dj_db_type type;
    const char*     type_name;
};

// dj_db_desc_rows_record
//   struct: struct dj_db_rows as its describer knows it, the fields it reads,
// in its order.
struct dj_db_desc_rows_record
{
    size_t              column_count;
    size_t              row_count;
    struct dj_db_field* columns;
    struct dj_db_value* values;
};
#endif  // D_DB_DESC_ROWS_BUILT

#endif  // D_INTERNAL_DESC_OF_DB


//==============================================================================
// 3.  LAYOUT
//==============================================================================

// D_DB_DESC_ROW
//   macro: the layout row of one field of a described type, by the type's
// tag and its record's.
// A macro, so that it can stand in a static table's initialiser.
#define D_DB_DESC_ROW(type_, record_, field_)                                  \
    D_DESC_OF_LAYOUT_FIELD(type_,                                              \
                           record_,                                            \
                           field_)

/**
 * @brief db's layout rows as the caller is built: each described type's
 *        size, and the offset and width of each field its describer reads,
 *        as recorded and as the type has them.
 *
 * @param[out] _rows  set to the rows, static; null when db's describers are
 *                    not built. May be null.
 * @return the rows' count; 0 when db's describers are not built.
 */
D_INLINE
size_t
d_desc_of_db_layout_here(
    const struct dj_desc_of_layout** _rows
)
{
#if D_INTERNAL_DESC_OF_DB
    static const struct dj_desc_of_layout rows[] =
    {
        D_DESC_OF_LAYOUT_SIZE(dj_db_column,
                              dj_db_desc_column_record),
        D_DB_DESC_ROW(dj_db_column, dj_db_desc_column_record, name),
        D_DB_DESC_ROW(dj_db_column, dj_db_desc_column_record, type),
        D_DB_DESC_ROW(dj_db_column, dj_db_desc_column_record, flags),
        D_DB_DESC_ROW(dj_db_column, dj_db_desc_column_record, default_sql),
        D_DB_DESC_ROW(dj_db_column, dj_db_desc_column_record, size),
        D_DB_DESC_ROW(dj_db_column, dj_db_desc_column_record, scale),
        D_DB_DESC_ROW(dj_db_column, dj_db_desc_column_record, type_sql),
        D_DB_DESC_ROW(dj_db_column, dj_db_desc_column_record, key_place),
        D_DESC_OF_LAYOUT_SIZE(dj_db_column_info,
                              dj_db_desc_column_info_record),
        D_DB_DESC_ROW(dj_db_column_info,
                      dj_db_desc_column_info_record,
                      name),
        D_DB_DESC_ROW(dj_db_column_info,
                      dj_db_desc_column_info_record,
                      type),
        D_DB_DESC_ROW(dj_db_column_info,
                      dj_db_desc_column_info_record,
                      default_sql),
        D_DB_DESC_ROW(dj_db_column_info,
                      dj_db_desc_column_info_record,
                      primary_key),
        D_DB_DESC_ROW(dj_db_column_info,
                      dj_db_desc_column_info_record,
                      not_null),
        D_DB_DESC_ROW(dj_db_column_info,
                      dj_db_desc_column_info_record,
                      generated),
        D_DESC_OF_LAYOUT_SIZE(dj_db_column_list,
                              dj_db_desc_column_list_record),
        D_DB_DESC_ROW(dj_db_column_list,
                      dj_db_desc_column_list_record,
                      count),
        D_DB_DESC_ROW(dj_db_column_list,
                      dj_db_desc_column_list_record,
                      columns),
        D_DESC_OF_LAYOUT_SIZE(dj_db_name_list,
                              dj_db_desc_name_list_record),
        D_DB_DESC_ROW(dj_db_name_list, dj_db_desc_name_list_record, count),
        D_DB_DESC_ROW(dj_db_name_list, dj_db_desc_name_list_record, names),
        D_DESC_OF_LAYOUT_SIZE(dj_db_pending,
                              dj_db_desc_pending_record),
        D_DB_DESC_ROW(dj_db_pending, dj_db_desc_pending_record, socket),
        D_DB_DESC_ROW(dj_db_pending, dj_db_desc_pending_record, events),
        D_DB_DESC_ROW(dj_db_pending, dj_db_desc_pending_record, timeout_ms),
        D_DB_DESC_ROW(dj_db_pending, dj_db_desc_pending_record, deadline),
        D_DB_DESC_ROW(dj_db_pending, dj_db_desc_pending_record, state)
#if D_DB_DESC_ROWS_BUILT
        ,
        D_DESC_OF_LAYOUT_SIZE(dj_db_value,
                              dj_db_desc_value_record),
        D_DB_DESC_ROW(dj_db_value, dj_db_desc_value_record, type),
        D_DB_DESC_ROW(dj_db_value, dj_db_desc_value_record, size),
        D_DB_DESC_ROW(dj_db_value, dj_db_desc_value_record, as),
        D_DESC_OF_LAYOUT_SIZE(dj_db_field,
                              dj_db_desc_field_record),
        D_DB_DESC_ROW(dj_db_field, dj_db_desc_field_record, name),
        D_DB_DESC_ROW(dj_db_field, dj_db_desc_field_record, type),
        D_DB_DESC_ROW(dj_db_field, dj_db_desc_field_record, type_name),
        D_DESC_OF_LAYOUT_SIZE(dj_db_rows,
                              dj_db_desc_rows_record),
        D_DB_DESC_ROW(dj_db_rows, dj_db_desc_rows_record, column_count),
        D_DB_DESC_ROW(dj_db_rows, dj_db_desc_rows_record, row_count),
        D_DB_DESC_ROW(dj_db_rows, dj_db_desc_rows_record, columns),
        D_DB_DESC_ROW(dj_db_rows, dj_db_desc_rows_record, values)
#endif  // D_DB_DESC_ROWS_BUILT
    };

    // the rows, where asked
    if (_rows != NULL)
    {
        *_rows = rows;
    }

    return sizeof(rows) / sizeof(rows[0]);
#else
    // no rows in this build
    if (_rows != NULL)
    {
        *_rows = NULL;
    }

    return 0u;
#endif
}

#undef D_DB_DESC_ROW

/**
 * @brief db's layout rows as the library was built.
 *
 * @param[out] _rows  as d_desc_of_db_layout_here.
 * @return as d_desc_of_db_layout_here.
 */
size_t
d_desc_of_db_layout(
    const struct dj_desc_of_layout** _rows
);

/**
 * @brief Whether the library lays db's described types out as the caller
 *        does, as far as its describers read.
 *
 * @param[out] _index  set to the first row the two differ in; may be null.
 * @return 1 when they agree, or neither has db's describers; else 0.
 */
D_INLINE
int
d_desc_of_db_agrees(
    size_t* _index
)
{
    const struct dj_desc_of_layout* built = NULL;
    const struct dj_desc_of_layout* here  = NULL;
    size_t built_count = d_desc_of_db_layout(&built);
    size_t here_count  = d_desc_of_db_layout_here(&here);

    return d_desc_of_agree(built,
                           built_count,
                           here,
                           here_count,
                           _index);
}

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_OF_DB_DESC_H
